#define M753DLL_IMPL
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
/* m784DLL is a C++ minigame built on a small engine: a game shell object (derived from a thread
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
struct M753Vec_s;
struct M753EvMap_s;
struct M753EvNode_s;
/* Timer wrapper object (bss_58): fn_1_B798 builds it with a 0x708 frame MgTimer. */
typedef struct M753Timer_s M753TIMER; /* defined after M753DELEGATE */
/* Small vector of ints used to pick a random slot (VecInsert inserts). */
typedef struct M753IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M753INTVEC;
/* Game state (bss_10). Only the fields used by the sequencer are named. */
typedef struct M753State_s {
    /* 0x000 */ u8 unk0[0x164];
    /* 0x164 */ s32 landed; /* incremented by fn_1_95AC; the sequence waits for 8 */
    /* 0x168 */ s32 count[4];
    /* 0x178 */ s32 flag[4]; /* 0 = candidate for the random pick */
    /* 0x188 */ s32 lastRow[4]; /* row last touched when a group finished */
    /* 0x198 */ s32 picked; /* number of picks made */
    /* 0x19C */ u8 unk19C[0x1AC - 0x19C];
    /* 0x1AC */ u8 rows[4][6][0x24]; /* first word of each row is cleared on a pick */
} M753STATE;
/* Derived game object (size 0x378): shell at +0, thread at +0x30, event broadcaster at +0x368. */
typedef struct M753Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30];
    /* 0x368 */ void *broadcasterVtbl;
    /* 0x36C */ u8 broadcasterFlag;
    /* 0x370 */ void *broadcasterData;
    /* 0x374 */ s32 winnerEnt; /* entity index of the winner, -1 initially */
} M753GAME;
#define M753_ENTITY_FLAG(st, i) (*((u8 *)(st) + 0x45 + (i) * 0x28))
/* ===== Slice 0x0-0x2EDC: marker, view/camera, trail and particle classes ===== */
#define M753_MODEL_ATTR_CAMMOT 0x40000002
typedef struct M753Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M753DELEGATE;
/* Assigning a member function pointer copies it through a temporary. */
#define M753_SET_CB(dst, src) \
    do { \
        M753DELEGATE cbTmp = (src); \
        (dst) = cbTmp; \
    } while (0)
/* Message passed to the per-class state handlers; the type is at +4. */
typedef struct M753Msg_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 type;
} M753MSG;
/* Timer wrapper object (bss_58, size 0x2C). The broadcaster base is at +0, the engine base object at +4. */
struct M753Timer_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl0C;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ MGTIMER *timer;
    /* 0x18 */ u8 started; /* set once elapsed passes 270 (the MgTimer is then switched on) */
    /* 0x19 */ u8 unk19;
    /* 0x1C */ f32 elapsed; /* frames/60 since the state started (compared with 270) */
    /* 0x20 */ M753DELEGATE cb;
};
/* Hu3DData[id].hookData is the particle object. */
#define M753_PARTICLE(id) ((HU3D_PARTICLE *)Hu3DData[(s16)(id)].hookData)
/* One entity record of the game state (bss_10 + 0x20 + i * 0x28). */
typedef struct M753Ent_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ u8 unkC[0x10]; /* Vec at +0xC: position the spot marker follows */
    /* 0x1C */ s32 rowId; /* copied from the row the entity last touched */
    /* 0x20 */ s32 camIdx; /* index into the camera bit table */
    /* 0x24 */ u8 hit;
    /* 0x25 */ u8 unk25[3]; /* unk25[0]: set when the player was picked */
} M753ENT; /* size 0x28 */
/* One row record of the game state (bss_10 + 0x19C + slot * 0xD8 + i * 0x24). */
typedef struct M753Row_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ s32 id;
    /* 0x10 */ s32 active; /* the sequencer clears this on a pick */
    /* 0x14 */ s32 timer;
    /* 0x18 */ u32 button; /* pad button that hits this row */
    /* 0x1C */ s32 rowId;
    /* 0x20 */ u8 unk20[4];
} M753ROW; /* size 0x24 */
#define M753_ENT(st, i) ((M753ENT *)((u8 *)(st) + 0x20 + (i) * 0x28))
#define M753_ROW(st, slot, i) ((M753ROW *)((u8 *)(st) + 0x19C + (slot) * 0xD8 + (i) * 0x24))
struct M753Look_s;
struct M753Pose_s;
struct M753Emitter_s;
typedef struct M753ModelRec_s {
    /* 0x00 */ s16 model;
} M753MODELREC;
/* Scale node of a cell model (fn_1_1F604 returns it): only the scale vector is touched. */
typedef struct M753Node_s {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ f32 sx;
    /* 0x2C */ f32 sy;
    /* 0x30 */ f32 sz;
} M753NODE;
/* One cell of the model set grid (0x38 bytes): a model with a velocity, a position and a home position. */
typedef struct M753Cell_s {
    /* 0x00 */ M753MODELREC *mdl;
    /* 0x04 */ Vec vel;
    /* 0x10 */ Vec pos;
    /* 0x1C */ Vec home;
    /* 0x28 */ u8 pad28[0xC];
    /* 0x34 */ M753NODE *node;
} M753CELL;
/* Model set singleton (bss_28, size 0x670): 3 sets of 4 models (rec = camera models) and a 4 x 6 grid with delegate. */
typedef struct M753ModelSet_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ void *vtbl10;
    /* 0x014 */ M753MODELREC *bg;
    /* 0x018 */ M753MODELREC *rec[4];
    /* 0x028 */ M753MODELREC *rec2[4];
    /* 0x038 */ M753MODELREC *marks[4][6];
    /* 0x098 */ u8 pad98[0xF8 - 0x98];
    /* 0x0F8 */ s32 arr[4][2];
    /* 0x118 */ s32 timer;
    /* 0x11C */ M753CELL cells[4][6];
    /* 0x65C */ u8 pad65C[4];
    /* 0x660 */ s32 sound;
    /* 0x664 */ M753DELEGATE cb;
} M753MODELSET;
/* Marker (size 0x78): a textured quad that follows one entity and fades in when it is close to a row. */
typedef struct M753Mark_s {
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
    /* 0x6C */ M753DELEGATE cb;
} M753MARK;
/* View (size >= 0x20C): the 4 split-screen cameras, their viewport slide-in and a state delegate. */
typedef struct M753View_s {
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
    /* 0x200 */ M753DELEGATE cb;
} M753VIEW;
/* Trail (size 0x13C): the 4 x 6 row positions copied from the game state, drawn as small green quads. */
typedef struct M753Trail_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ u8 sub10[4];
    /* 0x014 */ void *vtbl14;
    /* 0x018 */ Vec pos[4][6];
    /* 0x138 */ f32 size;
} M753TRAIL;
/* Particle effect base (size 0x40): one Hu3D particle model; +0x18 is its HU3D_PARTICLE. */
typedef struct M753Particle_s {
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
} M753PARTICLE;
/* Emitter (size 0x9C): particle base plus a state delegate at +0x78 and per-row config. */
struct M753Emitter_s {
    /* 0x00 */ M753PARTICLE p;
    /* 0x40 */ u8 pad40[0x74 - 0x40];
    /* 0x74 */ void *vtbl74;
    /* 0x78 */ M753DELEGATE cb;
    /* 0x84 */ s32 unk84;
    /* 0x88 */ u8 pad88[4];
    /* 0x8C */ s32 cfg;
    /* 0x90 */ s32 index; /* row index inside the player's group */
    /* 0x94 */ s32 group; /* player/camera group */
    /* 0x98 */ s32 flag;
};
typedef struct M753Emitter_s M753EMITTER;
/* ===== Slice 0x2EDC-0x62D4 ===== */
/* Particle class vtable (object +8); entry 0x14 is the per-frame hook. */
typedef struct M753PVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *(*dtor)(void *obj, s32 del);
    /* 0x0C */ void (*tick)(void *obj);
    /* 0x10 */ void (*respawn)(void *obj, HU3D_PARTICLE_DATA *data);
    /* 0x14 */ void (*hook)(void *obj, HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
} M753PVTBL;
#define M753_PVTBL(obj) ((M753PVTBL *)((M753PARTICLE *)(obj))->vtbl)
struct M753Ring_s;
/* Burst particle effect (derived from the particle base): sparkles that grow and shrink over a row. */
typedef struct M753Burst_s {
    /* 0x00 */ M753PARTICLE p;
    /* 0x40 */ s32 unk40;
    /* 0x44 */ s32 maxCnt;
    /* 0x48 */ s32 group; /* player/camera group */
    /* 0x4C */ s32 index; /* row index inside the group */
    /* 0x50 */ u8 pad50[0x64 - 0x50];
    /* 0x64 */ f32 size; /* upper bound of the particle scale */
    /* 0x68 */ u8 pad68[0x74 - 0x68];
    /* 0x74 */ M753DELEGATE cb;
} M753BURST;
/* Ring particle effect: particles circle around the centre and fade out (size 0x80). */
typedef struct M753Ring_s {
    /* 0x00 */ M753PARTICLE p;
    /* 0x40 */ s32 unk40;
    /* 0x44 */ s32 maxCnt;
    /* 0x48 */ s32 group;
    /* 0x4C */ u8 pad4C[0x64 - 0x4C];
    /* 0x64 */ f32 unk64;
    /* 0x68 */ f32 radius; /* step along the circle per frame */
    /* 0x6C */ u8 pad6C[0x74 - 0x6C];
    /* 0x74 */ M753DELEGATE cb;
} M753RING;
struct M753Player_s;
struct M753StateObj_s;
typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;
#define M753_VEC_MAX 0x3FFFFFFF
/* Singleton destructors/constructors for the game data holder (bss_5C): two vectors, one at +0 and one at +0xC. */
typedef struct M753GameData_s {
    /* 0x00 */ M753INTVEC vecA;
    /* 0x0C */ M753INTVEC vecB;
} M753GAMEDATA;
/* Game state object (size 0x508): rows of the 4 x 6 grid, per-player counters and the state delegate. */
typedef struct M753StateObj_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ void *vtbl10;
    /* 0x014 */ M753INTVEC vec;
    /* 0x020 */ u8 pad20[0x160 - 0x20];
    /* 0x160 */ s32 unk160;
    /* 0x164 */ s32 landed;
    /* 0x168 */ s32 count[4];
    /* 0x178 */ s32 flag[4];
    /* 0x188 */ s32 aux[4];
    /* 0x198 */ s32 picked;
    /* 0x19C */ u8 rows[0x4FC - 0x19C];
    /* 0x4FC */ M753DELEGATE cb;
} M753STATEOBJ;
/* Source object of the 8 per-entity records (listed by type 1): only the fields the state copies. */
typedef struct M753EntSrc_s {
    /* 0x00 */ u8 pad0[0x34];
    /* 0x34 */ s32 f34;
    /* 0x38 */ s32 f38;
    /* 0x3C */ u8 pad3C[0xC];
    /* 0x48 */ Vec pos;
    /* 0x54 */ u8 pad54[0xC];
    /* 0x60 */ Vec vel;
} M753ENTSRC;
#define MDLNEW(dst, id)     do {         M753MODELREC *m_ = OpNew(2);         if (m_ != 0) {             m_ = fn_1_1EB2C((M753MODELREC *)m_, (id));         }         (dst) = m_;     } while (0)
struct M753Ctrl_s;
/* Controller vtable (human 0x2C byte and AI 0x50 byte controllers share the layout). */
typedef struct M753CtrlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct M753Ctrl_s *(*dtor)(struct M753Ctrl_s *ctrl, s16 del);
    /* 0x0C */ void (*msg)(struct M753Ctrl_s *ctrl, M753MSG *msg);
    /* 0x10 */ void (*update)(struct M753Ctrl_s *ctrl, struct M753Player_s *player);
} M753CTRLVTBL;
/* Controller: what the player update reads. The human controller copies the pad each frame; the AI one fills
 * the same fields from its state machine (delegate +0x44). */
typedef struct M753Ctrl_s {
    /* 0x00 */ M753CTRLVTBL *vtbl;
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
    /* 0x44 */ M753DELEGATE cb;
} M753CTRL;
/* Player controller object (size 0x88): a character model, an input source and a state delegate. */
typedef struct M753Player_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ u8 inp[4];
    /* 0x14 */ M753MODELREC chr; /* character model handle: first field is the Hu3D id */
    /* 0x16 */ u8 pad16[0x28 - 0x16];
    /* 0x28 */ void *vtbl28;
    /* 0x2C */ M753CTRL *ctrl; /* AI (0x50) or human (0x2C) controller with a virtual destructor */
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
    /* 0x6C */ M753MODELREC *mdl;
    /* 0x70 */ char *hookA;
    /* 0x74 */ char *hookB;
    /* 0x78 */ s32 timer;
    /* 0x7C */ M753DELEGATE cb;
} M753PLAYER;
/* Holder of a controller pointer: deletes the controller, then itself. */
typedef struct M753CtrlHolder_s {
    M753CTRL *ctrl;
} M753CTRLHOLDER;
/* Spot marker (size 0x2C): a blue shadow quad under an entity; a model record base at +0x10. */
typedef struct M753Spot_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ M753MODELREC sub10;
    /* 0x12 */ u8 pad12[2];
    /* 0x14 */ void *vtbl14;
    /* 0x18 */ Vec pos;
    /* 0x24 */ s32 index;
    /* 0x28 */ ANIMDATA *anim;
} M753SPOT;
/* One entry per camera bit: the range a sound pans over. */
typedef struct M753SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M753SNDVIEW;
/* Value range lo..hi, distance range near..far. */
typedef struct M753Range_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 far;
    /* 0xC */ f32 near;
} M753RANGE;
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
typedef struct M753Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M753LOOK;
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
        fn_1_10390(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_10390(m, (c)->right); \
    } \
    fn_1_107F8(m); \
    fn_1_11000(m, &(c)->pair); \
    fn_1_10FD8(fn_1_107F0(m), (c), 1);
#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_107F8(m); \
    fn_1_107F0(m); \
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
    fn_1_10FD4(m); \
    fn_1_10FD0(&m->root); \
    OpDelete(a);
#define SPR_PAR(n) SprParentOf(n)
#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))
#define SPR_RED(n) ((n)->parent & 1)
/* ===== Slice 0x1186C-0x146FC: camera look helpers, camera solver, vector templates (same code as m782DLL) ===== */
/* std::vector<T> layout used by the camera solver: capacity, size, buffer. */
typedef struct M753Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M753VEC;
typedef struct M753CamEnt_s {
    /* 0x00 */ Vec a; /* current position */
    /* 0x0C */ Vec b; /* up */
    /* 0x18 */ Vec c; /* current target */
    /* 0x24 */ Vec d; /* goal position */
    /* 0x30 */ Vec e; /* goal target */
} M753CAMENT;
/* Camera solver object (0x78): result, view matrix, two vectors. Built by fn_1_124C8. */
typedef struct M753Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M753VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M753VEC b; /* f32[] sphere radii */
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
} M753SOLVE;
/* A sphere the camera solver has to keep in view: center and radius. */
typedef struct M753Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M753SPHERE;
/* Screen layout the solver fits into: size, margins (left, right, top, bottom), fov and two bias values. */
typedef struct M753Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M753VPORT;
/* ---- Camera pose / camera motion wrappers ---- */
/* Camera pose: position and orientation quaternion. */
typedef struct M753Pose_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Quaternion q;
} M753POSE;
/* Camera motion object: a model record (s16 handle at +0) with a base object at +4 and a camera motion id. */
typedef struct M753CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} M753CAMMOTION;
/* Char model wrapper: model id, char id, cache of created motions. */
typedef struct M753Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M753VEC motions;
} M753CHAR;
/* ===== Slice 0x146FC-0x16FD0: char motion cache, event hub (same code as m782DLL, shifted by 0x2948) ===== */
/* C++ pointer-to-member-function: this adjustment, vtable offset (-1 = non-virtual), function. */
typedef struct M753Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M753PTMF;
/* A ptmf bound to an object (what a member-function functor stores). */
typedef struct M753Bound_s {
    /* 0x0 */ M753PTMF mfn;
    /* 0xC */ void *obj;
} M753BOUND;
/* Functor node (new'd, 0x14 bytes): calls obj->*mfn(arg). */
typedef struct M753Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M753BOUND bound;
} M753FUNCTOR;
/* One entry of the char motion cache: motion key and the created motion id. */
typedef struct M753MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M753MOTENT;
typedef struct M753KillFn_s {
    /* 0x0 */ void (*fn)(s16, u32);
    /* 0x4 */ s16 id;
} M753KILLFN;
/* Camera look with the bit flags the world class keeps behind it. */
typedef struct M753LookEx_s {
    /* 0x00 */ M753LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} M753LOOKEX;
/* bind2nd(fn, key) as copied around by find_if. */
typedef struct M753Bind_s {
    /* 0x0 */ u8 (*fn)(M753MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M753BIND;
/* Listener set node (std::set<M753FUNCTOR *>, 0x10 bytes). */
typedef struct M753FnNode_s {
    /* 0x0 */ struct M753FnNode_s *left;
    /* 0x4 */ struct M753FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M753FUNCTOR *key;
} FNNODE;
/* std::set layout: size, root (also the end() header), begin. The empty comparator byte overlaps begin. */
typedef struct M753FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;
/* map<s32, set>::value_type. */
typedef struct M753EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;
/* Event map node (0x1C bytes). */
typedef struct M753EvNode_s {
    /* 0x0 */ struct M753EvNode_s *left;
    /* 0x4 */ struct M753EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR pair;
} EVNODE;
/* std::map<s32, set> layout: size, root (also end()), comparator byte, begin. */
typedef struct M753EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE *begin;
} EVMAP;
/* An event: key plus two payload words. */
typedef struct M753EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M753EVMSG;
/* A queued event: due time follows the message. */
typedef struct M753QEnt_s {
    /* 0x0 */ M753EVMSG msg;
    /* 0xC */ f32 time;
} M753QENT;
/* The event hub (0x28 bytes, singleton lbl_1_bss_E8). */
typedef struct M753EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M753VEC queue; /* heap of M753QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M753EVHUB;
/* for_each functor: calls fn(element, arg). */
typedef struct M753Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} M753CALLER;
/* Result of set::insert: iterator and "inserted" flag. */
typedef struct M753FnIns_s {
    FNNODE *it;
    u8 ok;
} FNINS;
typedef struct M753EvIns_s {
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
        fn_1_16E0C(&tmp, &(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        end = e0; \
        if (it != end && (it->pair.set.size != 0)) { \
            FNSET *set = &it->pair.set; \
            M753CALLER f; \
            M753CALLER g; \
            M753CALLER ret; \
            FNNODE *i; \
            FNNODE *i0; \
            FNNODE *last; \
            \
            f.fn = (void *)fn_1_162E4; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_16F18(kp); \
            } \
            ret = g; \
        } else { \
            printf(lbl_1_data_1440, (mp)->key); \
        } \
    }
#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_17944(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_17944(s, (c)->right); \
    } \
    fn_1_19C24(fn_1_177A0(s), &(c)->key); \
    fn_1_19BFC(fn_1_17798(s), (c), 1);
#define FN_ERASE2(b) \
    if ((b)->left != 0) { \
        FNNODE *c = (b)->left; \
        FN_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        FNNODE *c = (b)->right; \
        FN_ERASE3(c) \
    } \
    fn_1_177A0(s); \
    fn_1_17798(s); \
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
    fn_1_19BEC(s); \
    fn_1_19BE8(&s->root); \
    OpDelete(a);
#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_16FD0(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_16FD0(m, (c)->right); \
    } \
    fn_1_19C50(fn_1_177AC(m), &(c)->pair); \
    fn_1_19C28(fn_1_177A4(m), (c), 1);
#define EV_ERASE2(b) \
    if ((b)->left != 0) { \
        EVNODE *c = (b)->left; \
        EV_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        EVNODE *c = (b)->right; \
        EV_ERASE3(c) \
    } \
    fn_1_177AC(m); \
    fn_1_15CBC(&(b)->pair, -1); \
    fn_1_177A4(m); \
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
    fn_1_19BF8(m); \
    if (&(a)->pair != 0) { \
        fn_1_19A98(&(a)->pair.set, -1); \
    } \
    fn_1_19BF4(&m->root); \
    OpDelete(a);
#define FN_COPY3(c, s, par, fld) \
    c = fn_1_19D8C(fn_1_17798(dst), 1, 0); \
    c->right = c->left = 0; \
    if ((s)->left != 0) { \
        c->left = fn_1_18398(dst, (s)->left); \
        fn_1_18B10(&c->left->parent, (u32)c); \
    } \
    if ((s)->right != 0) { \
        c->right = fn_1_18398(dst, (s)->right); \
        fn_1_18B10(&c->right->parent, (u32)c); \
    } \
    fn_1_19D58(fn_1_177A0(dst), (s32 *)&c->key, (s32 *)&(s)->key); \
    fn_1_18AB4(c, fn_1_18AE0(s)); \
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
            fn_1_1AE20(lbl_1_data_14B1); \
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
        M753FUNCTOR **kp = &p->key; \
        fn_1_177A0(dst); \
        kp = fn_1_1AE18(4, kp); \
        if (kp != 0) { \
            *kp = (s)->key; \
        } \
    } \
    { \
        u8 red = fn_1_18AE0(s); \
        fn_1_18A88(&p->parent, red != 0); \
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
/* Delayed event queue: vector<M753QENT> plus the comparator byte (std::priority_queue, min-heap on time). */
typedef struct M753PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M753QENT *data;
    /* 0xC */ u8 cmp;
} M753PQ;
#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;
/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMP(t, s)     (t).msg = (s)->msg;     (t).time = (s)->time;
/* ---- engine object registry: per type a list of live objects, plus per-type pre/post tick hooks ---- */
/* Circular list node at +0 of every registered object (sentinel heads are bare 8 byte nodes). */
typedef struct M753LNode_s {
    /* 0x0 */ struct M753LNode_s *next;
    /* 0x4 */ struct M753LNode_s *prev;
} LNODE;
/* Base of every engine object (see fn_1_1AE5C): list node, vtable (+8 dtor, +0xC update) and the type key. */
typedef struct M753Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M753OBJ;
typedef struct M753RegPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} REGPAIR;
/* std::map node (0x14 bytes). */
typedef struct M753RegNode_s {
    /* 0x0 */ struct M753RegNode_s *left;
    /* 0x4 */ struct M753RegNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ REGPAIR pair;
} REGNODE;
/* std::map<s32, T>: size, root (+4, also end()), comparator byte, begin. */
typedef struct M753RegMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ REGNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ REGNODE *begin;
} REGMAP;
/* map<s32, T>::iterator */
typedef struct M753RegIter_s {
    /* 0x0 */ REGNODE *n;
} REGITER;
/* Registry singleton (bss_14, built by fn_1_1AFA4): type -> list head, type -> pre hook, type -> post hook. */
typedef struct M753Reg_s {
    /* 0x00 */ REGMAP types;
    /* 0x10 */ REGMAP pre;
    /* 0x20 */ REGMAP post;
} M753REG;
typedef struct M753RegIns_s {
    REGNODE *it;
    u8 ok;
} REGINS;
#define REGA_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1C1D8(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1C1D8(m, (c)->right); \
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
        fn_1_1C7D8(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1C7D8(m, (c)->right); \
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
/* ======== Slice 0x1CC44-0x2063C: registry map nodes, intrusive list + merge sort, Hu3D model wrapper ======== */
#include "string.h"
#define STD_DELETE OpDelete
#define STD_NEW OpNew
#include "REL/std_views.h"
/* Hook object (the sub10 secondary base): Hu3D hook model id at +0, vtable at +4 (+8 dtor, +0xC draw). */
typedef struct M753Hook_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ void **vtbl;
} M753HOOK;
/* Singly linked view of a list node (merge sort works on the next chain). */
typedef struct M753Lsn_s {
    struct M753Lsn_s *next;
} LSN;
typedef u8 (*LSNCMP)(LSN *, LSN *);
/* Mersenne twister state: 624 words and the index. */
typedef struct M753MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M753MT;
/* ===== Slice 0x1EE4C-0x20F84: char object / pad wrappers, s16 vector, rand wrappers ===== */
/* Char object: GwPlayerConf slot at +0, then the char motion wrapper. */
typedef struct M753CharObj_s {
    /* 0x0 */ s32 slot;
    /* 0x4 */ M753CHAR ch;
} M753CHROBJ;
/* std::vector<s16> layout. */
typedef struct M753S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M753S16VEC;
#define CHROBJ ((M753CHROBJ *)p)
#include "string.h"
#define STD_DELETE OpDelete
#define STD_NEW OpNew
#include "REL/std_views.h"
struct M753World_s;
struct M753RaceTimer_s;
/* Derived game object (size 0x378): shell at +0, game thread at +0x30, world at +0x368. */
typedef struct M753Game_sB {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30]; /* thread object (thread.c), runs Game_Run */
    /* 0x368 */ struct M753World_s *world;
    /* 0x36C */ s32 winSide; /* winning screen half 0/1, -1 = nobody finished */
    /* 0x370 */ struct M753RaceTimer_s *timer;
    /* 0x374 */ u8 pad374[4];
} M753GAMEB;
/* Hu3DData[id].hookData is the particle object. */
#define M753_ATTR_DISPOFF 1 /* Hu3D model attribute: hidden */
#define MDLNEWB(dst, id)     do {         M753MODELREC *m_ = OpNew(2);         if (m_ != 0) {             m_ = fn_1_277A0((M753MODELREC *)m_, (id));         }         (dst) = m_;     } while (0)
/* Child deleters of the tree erase. */
#define SPR_ERASE3B(c) \
    if ((c)->left != 0) { \
        fn_1_18C90(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_18C90(m, (c)->right); \
    } \
    fn_1_190F8(m); \
    fn_1_19900(m, &(c)->pair); \
    fn_1_198D8(fn_1_190F0(m), (c), 1);
#define SPR_ERASE2B(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3B(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3B(c) \
    } \
    fn_1_190F8(m); \
    fn_1_190F0(m); \
    OpDelete(b);
#define SPR_ERASE1B(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2B(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2B(b) \
    } \
    fn_1_198D4(m); \
    fn_1_198D0(&m->root); \
    OpDelete(a);
/* Fire an event now: call every functor registered for its key. */
#define EV_FIREB(hub, mp) \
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
            M753CALLER f; \
            M753CALLER g; \
            M753CALLER ret; \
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
#define FN_ERASE3B(c) \
    if ((c)->left != 0) { \
        fn_1_1F5E4(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1F5E4(s, (c)->right); \
    } \
    fn_1_2186C(fn_1_1F440(s), &(c)->key); \
    fn_1_21844(fn_1_1F438(s), (c), 1);
#define FN_ERASE2B(b) \
    if ((b)->left != 0) { \
        FNNODE *c = (b)->left; \
        FN_ERASE3B(c) \
    } \
    if ((b)->right != 0) { \
        FNNODE *c = (b)->right; \
        FN_ERASE3B(c) \
    } \
    fn_1_1F440(s); \
    fn_1_1F438(s); \
    OpDelete(b);
#define FN_ERASE1B(a) \
    if ((a)->left != 0) { \
        FNNODE *b = (a)->left; \
        FN_ERASE2B(b) \
    } \
    if ((a)->right != 0) { \
        FNNODE *b = (a)->right; \
        FN_ERASE2B(b) \
    } \
    fn_1_21834(s); \
    fn_1_21830(&s->root); \
    OpDelete(a);
#define EV_ERASE3B(c) \
    if ((c)->left != 0) { \
        fn_1_1EC70(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1EC70(m, (c)->right); \
    } \
    fn_1_21898(fn_1_1F44C(m), &(c)->pair); \
    fn_1_21870(fn_1_1F444(m), (c), 1);
#define EV_ERASE2B(b) \
    if ((b)->left != 0) { \
        EVNODE *c = (b)->left; \
        EV_ERASE3B(c) \
    } \
    if ((b)->right != 0) { \
        EVNODE *c = (b)->right; \
        EV_ERASE3B(c) \
    } \
    fn_1_1F44C(m); \
    fn_1_1D95C(&(b)->pair, -1); \
    fn_1_1F444(m); \
    OpDelete(b);
#define EV_ERASE1B(a) \
    if ((a)->left != 0) { \
        EVNODE *b = (a)->left; \
        EV_ERASE2B(b) \
    } \
    if ((a)->right != 0) { \
        EVNODE *b = (a)->right; \
        EV_ERASE2B(b) \
    } \
    fn_1_21840(m); \
    if (&(a)->pair != 0) { \
        fn_1_21738(&(a)->pair.set, -1); \
    } \
    fn_1_2183C(&m->root); \
    OpDelete(a);
#define FN_COPY3B(c, s, par, fld) \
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
#define FN_COPY2B(p, s, par, fld, ca, cb) \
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
        FN_COPY3B(ca, ls, p, left) \
    } \
    if ((s)->right != 0) { \
        FNNODE *rs = (s)->right; \
        FN_COPY3B(cb, rs, p, right) \
    } \
    { \
        M753FUNCTOR **kp = &p->key; \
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
#define REGA_ERASE3B(c) \
    if ((c)->left != 0) { \
        fn_1_24AF0(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_24AF0(m, (c)->right); \
    } \
    fn_1_1C640(m); \
    fn_1_1D3C0(m, &(c)->pair); \
    fn_1_1D398(fn_1_1C638(m), (c), 1);
#define REGA_ERASE2B(b) \
    if ((b)->left != 0) { \
        REGNODE *c = (b)->left; \
        REGA_ERASE3B(c) \
    } \
    if ((b)->right != 0) { \
        REGNODE *c = (b)->right; \
        REGA_ERASE3B(c) \
    } \
    fn_1_1C640(m); \
    fn_1_1C638(m); \
    OpDelete(b);
#define REGA_ERASE1B(a) \
    if ((a)->left != 0) { \
        REGNODE *b = (a)->left; \
        REGA_ERASE2B(b) \
    } \
    if ((a)->right != 0) { \
        REGNODE *b = (a)->right; \
        REGA_ERASE2B(b) \
    } \
    fn_1_1D38C(m); \
    fn_1_1D388(&m->root); \
    OpDelete(a);
#define REGB_ERASE3B(c) \
    if ((c)->left != 0) { \
        fn_1_250F0(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_250F0(m, (c)->right); \
    } \
    fn_1_1CC40(m); \
    fn_1_1D3EC(m, &(c)->pair); \
    fn_1_1D3C4(fn_1_1CC38(m), (c), 1);
#define REGB_ERASE2B(b) \
    if ((b)->left != 0) { \
        REGNODE *c = (b)->left; \
        REGB_ERASE3B(c) \
    } \
    if ((b)->right != 0) { \
        REGNODE *c = (b)->right; \
        REGB_ERASE3B(c) \
    } \
    fn_1_1CC40(m); \
    fn_1_1CC38(m); \
    OpDelete(b);
#define REGB_ERASE1B(a) \
    if ((a)->left != 0) { \
        REGNODE *b = (a)->left; \
        REGB_ERASE2B(b) \
    } \
    if ((a)->right != 0) { \
        REGNODE *b = (a)->right; \
        REGB_ERASE2B(b) \
    } \
    fn_1_1D394(m); \
    fn_1_1D390(&m->root); \
    OpDelete(a);
/* The listener map is the same std::map<s32, T *> instantiation as the sprite cache. */
typedef SPRPAIR TREEPAIR;
typedef SPRNODE TREENODE;
typedef SPRCACHE TREE;
/* Event listener that owns a map of handler objects (vtable data_1530; base vtable data_14B0). */
typedef struct M753Listener_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ TREE *map;
} M753LISTENER;
/* Event broadcaster: listener whose map holds functors keyed by event type. */
typedef struct M753FVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ M753FUNCTOR *(*dtor)(M753FUNCTOR *f, s16 del);
    /* 0xC */ void (*call)(M753FUNCTOR *f, s32 *ev);
} M753FVTBL;
/* Simple polymorphic object: only a vtable. */
typedef struct M753VtblObj_s {
    /* 0x00 */ void *vtbl;
} M753VTBLOBJ;
/* Resource holder (singleton bss_C, built by fn_1_5110): sprite animations loaded at setup. */
typedef struct M753Res_s {
    /* 0x00 */ void *vtbl; /* listener, data_130 */
    /* 0x04 */ M753INTVEC anims; /* ANIMDATA *, see fn_1_5110 */
    /* 0x10 */ M753INTVEC models;
} M753RES;
/* Small particle effect (0x20 bytes): one Hu3D particle model whose work pointer is this object. */
typedef struct M753Fx_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ ANIMDATA *anim;
    /* 0x08 */ HU3D_PARTICLE *particle;
    /* 0x0C */ Vec pos;
    /* 0x18 */ u8 active;
    /* 0x19 */ u8 stop; /* stop respawning; the effect switches itself off when every particle died */
    /* 0x1C */ f32 scale;
} M753FX;
#define M753_RES_ANIM(dst, idx) \
    { \
        M753RES *r0 = lbl_1_bss_C; \
        M753RES *r1 = r0; \
        M753RES *r2 = r1; \
        ANIMDATA ***pd = (ANIMDATA ***)&r2->anims.data; \
        ANIMDATA **at = *pd + (idx); \
        ANIMDATA **at2 = at; \
        ANIMDATA *a = *at2; \
        (dst) = a; \
    }
/* Camera slot of the game camera rig (0x58 bytes). */
typedef struct M753CamSlot_s {
    /* 0x00 */ Vec pos; /* current eye (M753CAMENT layout up to 0x3C) */
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target; /* current look-at */
    /* 0x24 */ Vec goalPos;
    /* 0x30 */ Vec goalTarget;
    /* 0x3C */ u8 pad3C[0x48 - 0x3C];
    /* 0x48 */ Vec vp; /* viewport x, y and width (the width slides when a half closes) */
    /* 0x54 */ u8 pad54[4];
} M753CAMSLOT;
/* Game camera rig (singleton bss_18, built by fn_1_B030): two camera slots and a listener. */
typedef struct M753CamRig_s {
    /* 0x00 */ M753OBJ obj;
    /* 0x10 */ M753CAMSLOT slot[2];
    /* 0xB8 */ u8 padB8[0xC0 - 0xB8];
    /* 0xC0 */ f32 unkC0;
    /* 0xC4 */ u8 unkC4;
    /* 0xC8 */ M753LISTENER listener;
    /* 0xD0 */ M753DELEGATE state;
} M753CAMRIG;
/* Ring of mist particles around a point (engine object, type 6; vtable data_D8). */
typedef struct M753FxObj_s {
    /* 0x00 */ M753OBJ obj;
    /* 0x10 */ s16 model;
    /* 0x14 */ ANIMDATA *anim;
    /* 0x18 */ HU3D_PARTICLE *particle;
    /* 0x1C */ Vec pos;
    /* 0x28 */ Vec rot;
    /* 0x34 */ Vec size; /* z: ring radius in metres, also the particle count / 32 */
    /* 0x40 */ u8 active;
    /* 0x41 */ u8 stop;
    /* 0x44 */ s32 cam;
} M753FXOBJ;
/* Water ripple decal (engine object, type 6; vtable data_C8): a textured quad that grows and fades in 1 second. */
typedef struct M753Ripple_s {
    /* 0x00 */ M753OBJ obj;
    /* 0x10 */ M753MODELREC rec; /* hook model drawn by fn_1_3278 */
    /* 0x14 */ ANIMDATA *anim;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec rot;
    /* 0x30 */ u8 active;
    /* 0x34 */ f32 t; /* 0..1 over one second */
    /* 0x38 */ f32 alpha; /* starting opacity */
} M753RIPPLE;
/* Expanding wave rings (engine object, type 6; vtable data_B8): three phase-shifted rings drawn by fn_1_3B24. */
typedef struct M753Rings_s {
    /* 0x00 */ M753OBJ obj;
    /* 0x10 */ M753MODELREC rec;
    /* 0x14 */ ANIMDATA *anim;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec rot;
    /* 0x30 */ Vec size; /* z scales the ring radius */
    /* 0x3C */ s32 cam;
    /* 0x40 */ f32 t[3]; /* ring phases 0..1 */
} M753RINGS;
/* Spray particle effect (0x28 bytes, res anim 6, 0x40 particles). */
typedef struct M753Spray_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ ANIMDATA *anim;
    /* 0x08 */ HU3D_PARTICLE *particle;
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec vel;
    /* 0x24 */ u8 active;
    /* 0x25 */ u8 stop;
} M753SPRAY;
/* Blob shadow decal (engine object, type 6; vtable data_A8): flat textured square under a character. */
typedef struct M753Shadow_s {
    /* 0x00 */ M753OBJ obj;
    /* 0x10 */ M753MODELREC rec;
    /* 0x14 */ ANIMDATA *anim;
    /* 0x18 */ Vec pos;
    /* 0x24 */ f32 size; /* half width */
} M753SHADOW;
/* Input snapshot filled by a controller each frame (pad copy for humans, steering for COM). */
typedef struct M753Input_s {
    /* 0x00 */ f32 stickX;
    /* 0x04 */ f32 stickY;
    /* 0x08 */ f32 stickMag;
    /* 0x0C */ f32 trigL; /* analog L, 0..1 */
    /* 0x10 */ f32 trigR; /* analog R, 0..1 */
    /* 0x14 */ u32 btnDown;
    /* 0x18 */ u32 btn;
} M753INPUT;
/* Rigid body of a racer's boat (0x1A4 bytes, vtable data_5AC): box of the given size and mass, integrated
 * once per frame with gravity and linear damping. */
typedef struct M753Body_s {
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
} M753BODY;
/* Racer (engine object type 2, 0x30C bytes, vtable data_59C, built by fn_1_DFF0): the player rowing a
 * two-paddle boat; the boat is a rigid body pushed at the two paddle points. */
typedef struct M753Racer_s {
    /* 0x000 */ M753OBJ obj;
    /* 0x010 */ s32 slot; /* char object: GwPlayerConf slot, then the char */
    /* 0x014 */ M753CHAR ch;
    /* 0x028 */ s16 charNo;
    /* 0x02C */ s32 player;
    /* 0x030 */ s32 side; /* screen half */
    /* 0x034 */ struct M753Pad_s *pad;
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
    /* 0x0C4 */ M753BODY body;
    /* 0x268 */ u8 stopped; /* no more physics (goal view) */
    /* 0x269 */ u8 canRow;
    /* 0x26A */ u8 nearGoal; /* past z -400: z is clamped there */
    /* 0x26B */ u8 isCom;
    /* 0x26C */ u8 landed;
    /* 0x270 */ s32 rowSe;
    /* 0x274 */ f32 rowVol;
    /* 0x278 */ u8 splashed;
    /* 0x27C */ COLBODY_PARAM colParam;
    /* 0x2AC */ M753MODELREC *boat;
    /* 0x2B0 */ M753FX *wake[2];
    /* 0x2B8 */ M753RIPPLE *ripple[8];
    /* 0x2D8 */ M753SHADOW *shadow;
    /* 0x2DC */ M753SHADOW *goalShadow;
    /* 0x2E0 */ s32 rippleIdx;
    /* 0x2E4 */ f32 rippleTimer;
    /* 0x2E8 */ f32 paddle[2]; /* paddle strength per side */
    /* 0x2F0 */ M753LISTENER listener;
    /* 0x2F8 */ M753DELEGATE state;
    /* 0x304 */ s32 stateNo;
    /* 0x308 */ s32 mot;
} M753RACER;
/* Controller vtable: rtti, dtor, read(ctrl, out), unused slot. */
typedef struct M753PadVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *(*dtor)(void *ctrl, s16 del);
    /* 0x0C */ void (*read)(void *ctrl, M753INPUT *in);
    /* 0x10 */ void (*unk10)(void);
} M753PADVTBL;
/* Controller base (vtable data_70) and the human pad controller (vtable data_5C, 0x30 bytes). */
typedef struct M753Pad_s {
    /* 0x00 */ M753PADVTBL *vtbl;
    /* 0x04 */ M753INPUT in;
    /* 0x20 */ u8 pad20[8];
    /* 0x28 */ M753RACER *racer;
    /* 0x2C */ s32 padNo; /* human: pad port; COM: difficulty */
} M753PAD;
/* COM controller (vtable data_48): steers towards the course line picked by fn_1_829C. */
typedef struct M753ComPad_s {
    /* 0x00 */ M753PADVTBL *vtbl;
    /* 0x04 */ M753INPUT in;
    /* 0x20 */ u8 pad20[8];
    /* 0x28 */ M753RACER *racer;
    /* 0x2C */ s32 dif;
    /* 0x30 */ s32 lastPoint; /* course point id it is steering at, -1 at start */
    /* 0x34 */ f32 jitter; /* random sideways offset re-rolled per point */
    /* 0x38 */ f32 timer; /* seconds, re-rolls gain each second */
    /* 0x3C */ f32 gain; /* trigger strength */
    /* 0x40 */ M753DELEGATE state; /* fn_1_714 (idle) or fn_1_7BC (drive) */
    /* 0x4C */ s32 stateNo;
    /* 0x50 */ M753LISTENER listener; /* event 2 starts driving, 3 stops */
} M753COMPAD;
/* Event delivered to listeners: key (0 setup, 2 go, ...), sub type and value. */
typedef struct M753Event_s {
    /* 0x00 */ s32 key;
    /* 0x04 */ s32 type;
    /* 0x08 */ s32 value;
} M753EVENT;
/* MgTimer wrapper (timer.c): owns one MgTimer. */
typedef struct M753MgTimer_s {
    /* 0x0 */ MGTIMER *mg;
} M753MGTIMER;
/* Race clock (engine object type 0, singleton bss_24, 0x20 bytes, vtable data_6B8): a count-up MgTimer with the
 * saved record, plus a 30 s countdown that is switched on after 270 s of racing. */
typedef struct M753RaceTimer_s {
    /* 0x00 */ M753OBJ obj;
    /* 0x10 */ M753MGTIMER timeout;
    /* 0x14 */ u8 timeoutOn;
    /* 0x18 */ MGTIMER *clock;
    /* 0x1C */ s32 record; /* best time in frames (GWMgRecord 9) */
} M753RACETIMER;
/* Engine world (0x50 bytes, owned by the game at +0x368): event hub, object registry and resources. */
typedef struct M753World_s {
    /* 0x00 */ u8 hub[4];
    /* 0x04 */ u8 registry[0x34 - 0x4];
    /* 0x34 */ M753RES res;
} M753WORLD;
/* abs() as a macro: the argument is evaluated twice. */
#define M753_ABS(x) ((x) < 0 ? -(x) : (x))
/* Model with a motion list (0x10 bytes): model record and the loaded motion ids (fn_1_29340). */
typedef struct M753MotMdl_s {
    /* 0x00 */ M753MODELREC rec;
    /* 0x04 */ M753INTVEC motions;
} M753MOTMDL;
/* Starter NPC (engine object type 4, 0x5C bytes, vtable data_238): character at the start line holding an item
 * (model 0x810018 hooked to "itemhook_R"); reacts to events 1, 2, 4 (race start) and 5 (result). */
typedef struct M753Starter_s {
    /* 0x00 */ M753OBJ obj;
    /* 0x10 */ M753MOTMDL mdl;
    /* 0x20 */ Vec pos;
    /* 0x2C */ Vec rot;
    /* 0x38 */ s32 mot; /* current motion file, -1 none */
    /* 0x3C */ f32 timer; /* seconds */
    /* 0x40 */ M753MODELREC item;
    /* 0x44 */ M753SHADOW *shadow;
    /* 0x48 */ M753LISTENER listener;
    /* 0x50 */ M753DELEGATE state;
} M753STARTER;
/* Course: per screen half the racer it follows; the point tables are in rodata, one per difficulty. */
typedef struct M753Course_s {
    /* 0x0 */ void *racer[2];
} M753COURSE;
/* Bind obj to a member function constant and register it on a listener under key. */
#define M753_LISTEN(reg, ptmf, self, key, fn) \
    { \
        M753DELEGATE m = (ptmf); \
        M753DELEGATE m2 = m; \
        M753DELEGATE m3 = m2; \
        M753DELEGATE *p3 = &m3; \
        M753BOUND b; \
        M753BOUND *pb; \
        M753BOUND *pb2; \
        M753BOUND *pb3; \
        *(M753DELEGATE *)&b.mfn = m3; \
        pb = &b; \
        b.obj = (self); \
        pb2 = &b; \
        pb3 = &b; \
        fn((reg), (void *)pb3, (key)); \
    }
/* std::vector<bool>: capacity and size in bits, packed 32 bit words. */
typedef struct M753BitVec_s {
    /* 0x0 */ u32 cap;
    /* 0x4 */ u32 size;
    /* 0x8 */ u32 *data;
} M753BITVEC;
/* vector<bool> iterator / reference: owner and bit index. */
typedef struct M753BitRef_s {
    /* 0x0 */ void *owner;
    /* 0x4 */ u32 idx;
} M753BITREF;
/* std::vector<Vec>. */
typedef struct M753VecVec_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ Vec *data;
} M753VECVEC;
/* Spectator spots (singleton bss_28, engine type 1, 0x44 bytes, vtable data_2C0): one per object of the layout
 * model 0x810005, with per screen half a bit telling whether a spectator stands there. */
typedef struct M753Spots_s {
    /* 0x00 */ M753OBJ obj;
    /* 0x10 */ M753MODELREC *tmpl; /* hidden spectator model 0x810019, cloned by every spectator */
    /* 0x14 */ M753VECVEC pos;
    /* 0x20 */ M753VECVEC rot;
    /* 0x2C */ M753BITVEC taken[2];
} M753SPOTS;
/* Spectator (engine type 4, 0x64 bytes, vtable data_2B0): stands on the free spot ahead of its camera, turns to
 * the racer and cheers when it comes close; two per screen half. */
typedef struct M753Fan_s {
    /* 0x00 */ M753OBJ obj;
    /* 0x10 */ M753MOTMDL mdl;
    /* 0x20 */ Vec pos;
    /* 0x2C */ Vec rot;
    /* 0x38 */ s32 idx;
    /* 0x3C */ s32 side;
    /* 0x40 */ s32 spot; /* current spot, -1 none */
    /* 0x44 */ s32 mot;
    /* 0x48 */ f32 unk48;
    /* 0x4C */ M753SHADOW *shadow;
    /* 0x50 */ M753LISTENER listener;
    /* 0x58 */ M753DELEGATE state;
} M753FAN;
/* std::vector<u8>. */
typedef struct M753ByteVec_s {
    /* 0x0 */ u32 cap;
    /* 0x4 */ u32 size;
    /* 0x8 */ u8 *data;
} M753BYTEVEC;
/* Screen grab (0x48 bytes, hook class, vtable data_428): copies one screen half into a 320x240 RGB565 texture. */
typedef struct M753Grab_s {
    /* 0x00 */ M753OBJ obj;
    /* 0x10 */ M753HOOK hook;
    /* 0x18 */ GXTexObj tex;
    /* 0x38 */ M753BYTEVEC buf;
    /* 0x44 */ s32 side;
} M753GRAB;
/* Course path (singleton bss_4, 0x4C bytes, vtable data_418): collision map plus the 18 center line points
 * and the downhill push of each segment. */
typedef struct M753Path_s {
    /* 0x00 */ M753OBJ obj;
    /* 0x10 */ M753MODELREC rec;
    /* 0x14 */ M753VECVEC pts;
    /* 0x20 */ M753VECVEC push;
    /* 0x2C */ u8 pad2C[0x48 - 0x2C];
    /* 0x48 */ u8 unk48;
} M753PATH;
/* Water surface of one screen half (0x24 bytes, vtable data_408): refraction of the screen grab. */
typedef struct M753Water_s {
    /* 0x00 */ M753OBJ obj;
    /* 0x10 */ M753MODELREC rec;
    /* 0x14 */ M753GRAB *grab;
    /* 0x18 */ s32 side;
    /* 0x1C */ f32 scrollA;
    /* 0x20 */ f32 scrollB;
} M753WATER;
/* Start gate (0x2C bytes, vtable data_3F8): opens on event 2 (go) and closes again after 3 s. */
typedef struct M753Gate_s {
    /* 0x00 */ M753OBJ obj;
    /* 0x10 */ M753MODELREC rec;
    /* 0x14 */ M753LISTENER listener;
    /* 0x1C */ f32 t;
    /* 0x20 */ M753DELEGATE state;
} M753GATE;
#define M753_MOTATTR_PAUSE 0x40000002
#define M753_MOTATTR_REV 0x40000004
#define M753_MOT_ROW 0xAA005A /* rowing */
#define M753_MOT_GOAL 0xAA005B /* crossed the line */
#define M753_MOT_LOSE 0xAA0031
#define M753_MOT_STAND 0xB00000
#define M753_MOT_WIN 0xB0001F
/* Leaping fish (engine object type 4, 0x9C bytes, vtable data_634), one per screen half on model 0x810010:
 * jumps once at the intro, then swims down the course ahead of the camera and respawns behind it. */
typedef struct M753Fish_s {
    /* 0x00 */ M753OBJ obj;
    /* 0x10 */ M753MOTMDL mdl;
    /* 0x20 */ Vec pos;
    /* 0x2C */ Vec rot;
    /* 0x38 */ s32 mot;
    /* 0x3C */ s32 side;
    /* 0x40 */ f32 t;
    /* 0x44 */ f32 wait;
    /* 0x48 */ M753SHADOW *shadow;
    /* 0x4C */ Vec base; /* goal view: bob around here */
    /* 0x58 */ s32 bobDir;
    /* 0x5C */ f32 bobVel;
    /* 0x60 */ M753FX *splash;
    /* 0x64 */ u8 splashed;
    /* 0x68 */ f32 jumpT;
    /* 0x6C */ s32 phase;
    /* 0x70 */ f32 vy;
    /* 0x74 */ Vec goalRot;
    /* 0x80 */ f32 shadowDrop;
    /* 0x84 */ f32 airTime;
    /* 0x88 */ M753DELEGATE state;
    /* 0x94 */ M753LISTENER listener;
} M753FISH;
/* Progress HUD (engine object type 0, singleton bss_20, 0x68 bytes, vtable data_6A8): a course bar with one
 * marker per racer, grown in 3 s after setup and hidden at the goal. */
typedef struct M753Prog_s {
    /* 0x00 */ M753OBJ obj;
    /* 0x10 */ Vec spr[3]; /* sprite positions: bar, marker of side 0, marker of side 1 */
    /* 0x34 */ ANIMDATA *anim[3];
    /* 0x40 */ f32 scale;
    /* 0x44 */ f32 unk44;
    /* 0x48 */ f32 unk48;
    /* 0x4C */ f32 t;
    /* 0x50 */ s32 grp;
    /* 0x54 */ M753LISTENER listener;
    /* 0x5C */ M753DELEGATE state;
} M753PROG;
/* Predicate of the std::sort partitions: compare against the value at pivot. */
typedef struct M753PivotPred_s {
    /* 0x0 */ u8 less; /* empty std::less<int> */
    /* 0x4 */ s32 *pivot;
} M753PIVOTPRED;
#define M753_SWAP(a, b) \
    { \
        s32 t_ = (a); \
        (a) = (b); \
        (b) = t_; \
    }
struct M753Emitter_sB;
/* Draw: a flat green quad of half-size this->size at every stored row position. */
/* Particle effect base (size 0x38): one Hu3D particle model; +0x18 is its HU3D_PARTICLE. */
typedef struct M753Particle_sB {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ s16 model;
    /* 0x12 */ u8 pad12[6];
    /* 0x18 */ HU3D_PARTICLE *particle;
    /* 0x1C */ Vec unk1C;
    /* 0x28 */ u8 done; /* set by the hook when every particle has faded out */
    /* 0x29 */ u8 pad29[3];
    /* 0x2C */ f32 unk2C;
    /* 0x30 */ s32 unk30;
    /* 0x34 */ s32 count; /* dead particles (or frames, depending on the class) */
} M753PARTICLEB;
/* Emitter (size 0x9C): particle base plus a state delegate at +0x78 and per-row config. */
struct M753Emitter_sB {
    /* 0x00 */ M753PARTICLEB p;
    /* 0x40 */ u8 pad40[0x74 - 0x40];
    /* 0x74 */ void *vtbl74;
    /* 0x78 */ M753DELEGATE cb;
    /* 0x84 */ s32 unk84;
    /* 0x88 */ u8 pad88[4];
    /* 0x8C */ s32 cfg;
    /* 0x90 */ s32 index; /* row index inside the player's group */
    /* 0x94 */ s32 group; /* player/camera group */
    /* 0x98 */ s32 flag;
};
typedef struct M753Emitter_sB M753EMITTERB;
#define M753_PVTBLB(obj) ((M753PVTBL *)((M753PARTICLEB *)(obj))->vtbl)
/* Spark effect (classes with vtables data_484/46C/454/43C, size 0x74): sparks fly out from the
 * model position, fade and die; the object deletes itself once they are all dead. */
typedef struct M753Spark_s {
    /* 0x00 */ M753PARTICLEB p;
    /* 0x38 */ s32 maxCnt;
    /* 0x3C */ u8 pad3C[0x50 - 0x3C];
    /* 0x50 */ f32 scale; /* particle scale (x100) */
    /* 0x54 */ f32 speed; /* launch speed (x100 per second) */
    /* 0x58 */ u8 pad58[0x60 - 0x58];
    /* 0x60 */ s32 fade; /* alpha lost per frame */
    /* 0x64 */ u8 pad64[4];
    /* 0x68 */ M753DELEGATE cb;
} M753SPARK;
typedef M753SPARK M753BURSTB;
typedef M753SPARK M753RINGB;
/* Ring effect (vtable data_424, size 0x8C): particles circle the model, then shoot out in rays. */
typedef struct M753Circle_s {
    /* 0x00 */ M753PARTICLEB p;
    /* 0x38 */ u8 pad38[0x68 - 0x38];
    /* 0x68 */ M753DELEGATE cb;
    /* 0x74 */ f32 time;
    /* 0x78 */ f32 duration;
    /* 0x7C */ s32 unk7C;
    /* 0x80 */ s32 alive; /* particles still visible */
    /* 0x84 */ s32 color; /* 1-based row of the colour table */
    /* 0x88 */ u8 started;
} M753CIRCLE;
struct M753Player_sB;
#define MDLNEWBB(dst, id)     do {         M753MODELREC *m_ = OpNew(2);         if (m_ != 0) {             m_ = fn_1_2CB1C((M753MODELREC *)m_, (id));         }         (dst) = m_;     } while (0)
/* Builds the 4 x 6 grid of rows: shuffles the row ids, jitters the depth once and spawns the emitters. */
struct M753Ctrl_sB;
/* Controller vtable (human 0x2C byte and AI 0x50 byte controllers share the layout). */
typedef struct M753CtrlVtbl_sB {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct M753Ctrl_sB *(*dtor)(struct M753Ctrl_sB *ctrl, s16 del);
    /* 0x0C */ void (*msg)(struct M753Ctrl_sB *ctrl, M753MSG *msg);
    /* 0x10 */ void (*update)(struct M753Ctrl_sB *ctrl, struct M753Player_sB *player);
} M753CTRLVTBLB;
/* Controller: what the player update reads. The human controller copies the pad each frame; the AI one fills
 * the same fields from its state machine (delegate +0x44). */
typedef struct M753Ctrl_sB {
    /* 0x00 */ M753CTRLVTBLB *vtbl;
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
    /* 0x44 */ M753DELEGATE cb;
} M753CTRLB;
/* Player controller destructor: deletes the controller, then the base parts. */
/* Hit state: when the timer runs out, spawn the hit effect (up to 3 times), then go to the cool-down state. */
/* Cool-down state: plays the next motion when the timer runs out. */
/* Waits for the motion to finish, then plays the idle motion. */
/* Idle state: when the controller reports an input, start the next motion. */
/* Per-frame update: runs both controller updates and moves the model to the player's position. */
/* ===== Slice 0x8D64-0xBC40: player movement, controllers (human / AI), spot marker, timer wrapper ===== */
/* Movement: reads the stick of the controller, turns the model toward it and walks along z (the line of rows). */
/* Idle state of a hit: when the controller presses the row's button, hit the row and start the hit state. */
/* Waits for the idle motion to finish (the group's win pose), then returns to the idle state. */
/* Per-frame tick (vtable 0x0C): runs the state delegate, polls the controller, refreshes the hook position. */
/* Message handler (vtable 0x10 slot via thunk A100). */
/* Holder of a controller pointer: deletes the controller, then itself. */
typedef struct M753CtrlHolder_sB {
    M753CTRLB *ctrl;
} M753CTRLHOLDERB;
/* Moves the span a..b inside m..(total - m): pushes it back by the largest overshoot at either end. */
#define Span_FITB(A, B, LO, HI)                                                                     \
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
/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
/* Child deleters of the tree erase. */
#define SPR_ERASE3BB(c) \
    if ((c)->left != 0) { \
        fn_1_1D8C4(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1D8C4(m, (c)->right); \
    } \
    fn_1_1DD2C(m); \
    fn_1_1E534(m, &(c)->pair); \
    fn_1_1E50C(fn_1_1DD24(m), (c), 1);
#define SPR_ERASE2BB(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3BB(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3BB(c) \
    } \
    fn_1_1DD2C(m); \
    fn_1_1DD24(m); \
    OpDelete(b);
#define SPR_ERASE1BB(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2BB(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2BB(b) \
    } \
    fn_1_1E508(m); \
    fn_1_1E504(&m->root); \
    OpDelete(a);
#define SPR_PARB(n) SprParentOf(n)
#define SPR_PARRB(n) ((SPRNODE *)((n)->parent & ~1))
#define SPR_REDB(n) ((n)->parent & 1)
/* Event map find: *out = the node holding key, or end() (= &m->root). */
#define ITB ((FNNODE **)itp)
#define PARENT_OFB(n) ((FNNODE *)(*(u32 *)&(n)->parent & ~1))
/* Tree iterator ++ (works for both node types). */
/* Remove a functor from a listener set; true if it was there. */
/* Event map dtor (clears the tree, frees the map). */
/* Listener set dtor. */
/* map<s32, set>::value_type dtor (two identical copies). */
/* Remove a listener functor from every key's set. */
/* Hub holder ctor: registers itself in bss_4 and news the event hub (bss_80). */
/* Hub holder dtor. */
/* Per-frame: advance the hub clock and fire every queued event that is due. */
/* Calls the functor's vfunc 3. */
/* Fire an event now: call every functor registered for its key. */
#define EV_FIREBB(hub, mp) \
    { \
        EVNODE *it; \
        EVNODE *tmp; \
        EVNODE *end; \
        EVNODE *e0; \
        \
        fn_1_24DFC(&tmp, &(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        end = e0; \
        if (it != end && (it->pair.set.size != 0)) { \
            FNSET *set = &it->pair.set; \
            M753CALLER f; \
            M753CALLER g; \
            M753CALLER ret; \
            FNNODE *i; \
            FNNODE *i0; \
            FNNODE *last; \
            \
            f.fn = (void *)fn_1_242D4; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_24F08(kp); \
            } \
            ret = g; \
        } else { \
            printf(lbl_1_data_24A8, (mp)->key); \
        } \
    }
#define FN_ERASE3BB(c) \
    if ((c)->left != 0) { \
        fn_1_25934(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_25934(s, (c)->right); \
    } \
    fn_1_27C14(fn_1_25790(s), &(c)->key); \
    fn_1_27BEC(fn_1_25788(s), (c), 1);
#define FN_ERASE2BB(b) \
    if ((b)->left != 0) { \
        FNNODE *c = (b)->left; \
        FN_ERASE3BB(c) \
    } \
    if ((b)->right != 0) { \
        FNNODE *c = (b)->right; \
        FN_ERASE3BB(c) \
    } \
    fn_1_25790(s); \
    fn_1_25788(s); \
    OpDelete(b);
#define FN_ERASE1BB(a) \
    if ((a)->left != 0) { \
        FNNODE *b = (a)->left; \
        FN_ERASE2BB(b) \
    } \
    if ((a)->right != 0) { \
        FNNODE *b = (a)->right; \
        FN_ERASE2BB(b) \
    } \
    fn_1_27BDC(s); \
    fn_1_27BD8(&s->root); \
    OpDelete(a);
#define EV_ERASE3BB(c) \
    if ((c)->left != 0) { \
        fn_1_24FC0(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_24FC0(m, (c)->right); \
    } \
    fn_1_27C40(fn_1_2579C(m), &(c)->pair); \
    fn_1_27C18(fn_1_25794(m), (c), 1);
#define EV_ERASE2BB(b) \
    if ((b)->left != 0) { \
        EVNODE *c = (b)->left; \
        EV_ERASE3BB(c) \
    } \
    if ((b)->right != 0) { \
        EVNODE *c = (b)->right; \
        EV_ERASE3BB(c) \
    } \
    fn_1_2579C(m); \
    fn_1_23CAC(&(b)->pair, -1); \
    fn_1_25794(m); \
    OpDelete(b);
#define EV_ERASE1BB(a) \
    if ((a)->left != 0) { \
        EVNODE *b = (a)->left; \
        EV_ERASE2BB(b) \
    } \
    if ((a)->right != 0) { \
        EVNODE *b = (a)->right; \
        EV_ERASE2BB(b) \
    } \
    fn_1_27BE8(m); \
    if (&(a)->pair != 0) { \
        fn_1_27A88(&(a)->pair.set, -1); \
    } \
    fn_1_27BE4(&m->root); \
    OpDelete(a);
#define FN_COPY3BB(c, s, par, fld) \
    c = fn_1_27D7C(fn_1_25788(dst), 1, 0); \
    c->right = c->left = 0; \
    if ((s)->left != 0) { \
        c->left = fn_1_26388(dst, (s)->left); \
        fn_1_26B00(&c->left->parent, (u32)c); \
    } \
    if ((s)->right != 0) { \
        c->right = fn_1_26388(dst, (s)->right); \
        fn_1_26B00(&c->right->parent, (u32)c); \
    } \
    fn_1_27D48(fn_1_25790(dst), (s32 *)&c->key, (s32 *)&(s)->key); \
    fn_1_26AA4(c, fn_1_26AD0(s)); \
    { \
        FNNODE *t = c; \
        u32 *q; \
        par->fld = t; \
        q = &par->fld->parent; \
        *q = (u32)par | (*q & 1); \
    }
/* Copy a level 2 node (children are level 3). */
#define FN_COPY2BB(p, s, par, fld, ca, cb) \
    { \
        FNNODE *tmp = OpNew(0x10); \
        if (tmp == 0) { \
            fn_1_28E10(lbl_1_data_2519); \
        } \
        p = tmp; \
    } \
    p->right = p->left = 0; \
    if ((s)->left != 0) { \
        FNNODE *ls = (s)->left; \
        FN_COPY3BB(ca, ls, p, left) \
    } \
    if ((s)->right != 0) { \
        FNNODE *rs = (s)->right; \
        FN_COPY3BB(cb, rs, p, right) \
    } \
    { \
        M753FUNCTOR **kp = &p->key; \
        fn_1_25790(dst); \
        kp = fn_1_28E08(4, kp); \
        if (kp != 0) { \
            *kp = (s)->key; \
        } \
    } \
    { \
        u8 red = fn_1_26AD0(s); \
        fn_1_26A78(&p->parent, red != 0); \
    } \
    { \
        FNNODE *t = p; \
        u32 *q; \
        par->fld = t; \
        q = &par->fld->parent; \
        *q = (u32)par | (*q & 1); \
    }
#define RB_PARB(n) ((FNNODE *)((n)->parent & ~1u))
#define RB_REDB(n) (((n)->parent & 1) != 0)
#define RB_SETPARB(n, p) ((n)->parent = (u32)(p) | ((n)->parent & 1))
#define RB_SETREDB(n) ((n)->parent |= 1)
#define RB_SETBLKB(n) ((n)->parent &= ~1u)
/* Left rotation around xp (w = xp->right). */
#define RB_ROTLB(xp, w) \
    (xp)->right = (w)->left; \
    if ((w)->left != 0) { \
        RB_SETPARB((w)->left, xp); \
    } \
    RB_SETPARB(w, RB_PARB(xp)); \
    if ((xp) == RB_PARB(xp)->left) { \
        RB_PARB(xp)->left = (w); \
    } else { \
        RB_PARB(xp)->right = (w); \
    } \
    (w)->left = (xp); \
    RB_SETPARB(xp, w);
/* Right rotation around xp (w = xp->left). */
#define RB_ROTRB(xp, w) \
    (xp)->left = (w)->right; \
    if ((w)->right != 0) { \
        RB_SETPARB((w)->right, xp); \
    } \
    RB_SETPARB(w, RB_PARB(xp)); \
    if ((xp) == RB_PARB(xp)->right) { \
        RB_PARB(xp)->right = (w); \
    } else { \
        RB_PARB(xp)->left = (w); \
    } \
    (w)->right = (xp); \
    RB_SETPARB(xp, w);
/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMPB(t, s)     (t).msg = (s)->msg;     (t).time = (s)->time;
#define REGA_ERASE3BB(c) \
    if ((c)->left != 0) { \
        fn_1_2A1C8(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_2A1C8(m, (c)->right); \
    } \
    fn_1_2A630(m); \
    fn_1_2B3B0(m, &(c)->pair); \
    fn_1_2B388(fn_1_2A628(m), (c), 1);
#define REGA_ERASE2BB(b) \
    if ((b)->left != 0) { \
        REGNODE *c = (b)->left; \
        REGA_ERASE3BB(c) \
    } \
    if ((b)->right != 0) { \
        REGNODE *c = (b)->right; \
        REGA_ERASE3BB(c) \
    } \
    fn_1_2A630(m); \
    fn_1_2A628(m); \
    OpDelete(b);
#define REGA_ERASE1BB(a) \
    if ((a)->left != 0) { \
        REGNODE *b = (a)->left; \
        REGA_ERASE2BB(b) \
    } \
    if ((a)->right != 0) { \
        REGNODE *b = (a)->right; \
        REGA_ERASE2BB(b) \
    } \
    fn_1_2B37C(m); \
    fn_1_2B378(&m->root); \
    OpDelete(a);
/* Frees a subtree (post order). The caller checks for null. */
#define REGB_ERASE3BB(c) \
    if ((c)->left != 0) { \
        fn_1_2A7C8(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_2A7C8(m, (c)->right); \
    } \
    fn_1_2AC30(m); \
    fn_1_2B3DC(m, &(c)->pair); \
    fn_1_2B3B4(fn_1_2AC28(m), (c), 1);
#define REGB_ERASE2BB(b) \
    if ((b)->left != 0) { \
        REGNODE *c = (b)->left; \
        REGB_ERASE3BB(c) \
    } \
    if ((b)->right != 0) { \
        REGNODE *c = (b)->right; \
        REGB_ERASE3BB(c) \
    } \
    fn_1_2AC30(m); \
    fn_1_2AC28(m); \
    OpDelete(b);
#define REGB_ERASE1BB(a) \
    if ((a)->left != 0) { \
        REGNODE *b = (a)->left; \
        REGB_ERASE2BB(b) \
    } \
    if ((a)->right != 0) { \
        REGNODE *b = (a)->right; \
        REGB_ERASE2BB(b) \
    } \
    fn_1_2B384(m); \
    fn_1_2B380(&m->root); \
    OpDelete(a);
/* Frees a subtree (post order). The caller checks for null. */
/* ======== Slice 0x1CC44-0x2063C: registry map nodes, intrusive list + merge sort, Hu3D model wrapper ======== */
#include "string.h"
#define STD_DELETE OpDelete
#define STD_NEW OpNew
#include "REL/std_views.h"
/* Float wrapped into [min, max) (len = max - min); used for the stick angle in [-pi, pi). */
typedef struct M753Wrap_s {
    /* 0x0 */ f32 min;
    /* 0x4 */ f32 max;
    /* 0x8 */ f32 len;
    /* 0xC */ f32 val;
} M753WRAP;
/* Virtual pad of a COM player (size 0x24). */
typedef struct M753VPad_s {
    /* 0x00 */ u16 camBit; /* camera used to turn world directions into stick directions */
    /* 0x04 */ M753WRAP angle; /* current stick angle */
    /* 0x14 */ f32 stkX; /* -10..10 */
    /* 0x18 */ f32 stkY;
    /* 0x1C */ u32 btnDown; /* buttons pressed this frame */
    /* 0x20 */ u32 btn; /* buttons held */
} M753VPAD;
#define M753_WRAP(out, w, t) \
    do { \
        if ((t) < (w)->min) { \
            (out) = (w)->max - (f32)fmod((w)->min - (t), (w)->len); \
        } else if ((t) >= (w)->max) { \
            (out) = (w)->min + (f32)fmod((t) - (w)->max, (w)->len); \
        } else { \
            (out) = (t); \
        } \
    } while (0)
#define M753_HEADER_INIT(timeMax, angle, startPos, doorPos, pathPos) \
    { \
        timeMax = fn_1_2100(60); \
        angle = 0.27240694f; \
        startPos[0].x = 0.0f; \
        startPos[0].y = 0.0f; \
        startPos[0].z = 3400.0f; \
        startPos[1].x = 0.0f; \
        startPos[1].y = 0.0f; \
        startPos[1].z = 3400.0f; \
        startPos[2].x = 0.0f; \
        startPos[2].y = 0.0f; \
        startPos[2].z = 3400.0f; \
        startPos[3].x = 0.0f; \
        startPos[3].y = 0.0f; \
        startPos[3].z = 3400.0f; \
        doorPos[0].x = 0.0f; \
        doorPos[0].y = 0.0f; \
        doorPos[0].z = 1600.0f; \
        doorPos[1].x = -1000.0f; \
        doorPos[1].y = 0.0f; \
        doorPos[1].z = 2400.0f; \
        doorPos[2].x = -500.0f; \
        doorPos[2].y = 0.0f; \
        doorPos[2].z = -700.0f; \
        doorPos[3].x = 1000.0f; \
        doorPos[3].y = 0.0f; \
        doorPos[3].z = 2600.0f; \
        doorPos[4].x = 1000.0f; \
        doorPos[4].y = 0.0f; \
        doorPos[4].z = -400.0f; \
        doorPos[5].x = 1500.0f; \
        doorPos[5].y = 0.0f; \
        doorPos[5].z = -2100.0f; \
        doorPos[6].x = 500.0f; \
        doorPos[6].y = 0.0f; \
        doorPos[6].z = 700.0f; \
        doorPos[7].x = -2000.0f; \
        doorPos[7].y = 0.0f; \
        doorPos[7].z = -2200.0f; \
        pathPos[0].x = -2000.0f; \
        pathPos[0].y = 0.0f; \
        pathPos[0].z = 2500.0f; \
        pathPos[1].x = 1500.0f; \
        pathPos[1].y = 0.0f; \
        pathPos[1].z = 2300.0f; \
        pathPos[2].x = 1000.0f; \
        pathPos[2].y = 0.0f; \
        pathPos[2].z = 1400.0f; \
        pathPos[3].x = -2000.0f; \
        pathPos[3].y = 0.0f; \
        pathPos[3].z = 350.0f; \
        pathPos[4].x = -1000.0f; \
        pathPos[4].y = 0.0f; \
        pathPos[4].z = 350.0f; \
        pathPos[5].x = 1500.0f; \
        pathPos[5].y = 0.0f; \
        pathPos[5].z = 1100.0f; \
        pathPos[6].x = 2000.0f; \
        pathPos[6].y = 0.0f; \
        pathPos[6].z = 600.0f; \
        pathPos[7].x = -2000.0f; \
        pathPos[7].y = 0.0f; \
        pathPos[7].z = -550.0f; \
        pathPos[8].x = -1000.0f; \
        pathPos[8].y = 0.0f; \
        pathPos[8].z = -350.0f; \
        pathPos[9].x = 0.0f; \
        pathPos[9].y = 0.0f; \
        pathPos[9].z = -350.0f; \
        pathPos[10].x = 1000.0f; \
        pathPos[10].y = 0.0f; \
        pathPos[10].z = -1000.0f; \
        pathPos[11].x = 2000.0f; \
        pathPos[11].y = 0.0f; \
        pathPos[11].z = -1400.0f; \
        pathPos[12].x = -2000.0f; \
        pathPos[12].y = 0.0f; \
        pathPos[12].z = -1500.0f; \
        pathPos[13].x = -1000.0f; \
        pathPos[13].y = 0.0f; \
        pathPos[13].z = -1500.0f; \
        pathPos[14].x = -1000.0f; \
        pathPos[14].y = 0.0f; \
        pathPos[14].z = -2600.0f; \
        pathPos[15].x = 0.0f; \
        pathPos[15].y = 0.0f; \
        pathPos[15].z = -2600.0f; \
        pathPos[16].x = 2000.0f; \
        pathPos[16].y = 0.0f; \
        pathPos[16].z = -2600.0f; \
    }
#define M753_HEADER_SINIT(name, timeMax, angle, startPos, doorPos, pathPos) \
    void name(void) \
    M753_HEADER_INIT(timeMax, angle, startPos, doorPos, pathPos)
/* ----- Player controllers (0x0-0x2158): human pad controller and COM maze runner ----- */
/* std::list node / list (count, then the sentinel node). */
typedef struct M753ListNode_s {
    /* 0x0 */ struct M753ListNode_s *prev;
    /* 0x4 */ struct M753ListNode_s *next;
} M753LISTNODE;
typedef struct M753List_s {
    /* 0x0 */ s32 count;
    /* 0x4 */ M753LISTNODE head;
} M753LIST;
/* One room of a player's maze (0x38 bytes). Doors 0-3 lead to other rooms (NULL = closed). */
typedef struct M753RoomDoor_s {
    /* 0x0 */ struct M753Room_s *dest;
    /* 0x4 */ s32 unk4;
} M753ROOMDOOR;
typedef struct M753Room_s {
    /* 0x00 */ s32 index;
    /* 0x04 */ s32 hintGood; /* door the COM is told is right (-1: none) */
    /* 0x08 */ s32 hintBad; /* door the COM may wrongly take (-1: none) */
    /* 0x0C */ Vec pos;
    /* 0x18 */ M753ROOMDOOR door[4];
} M753ROOM;
/* Runner record of one player in the game state (0x3C bytes). */
typedef struct M753Runner_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec roomPos; /* centre of the room the player stands in */
    /* 0x18 */ M753ROOM *room;
    /* 0x1C */ M753ROOM *prev;
    /* 0x20 */ s32 roomNo;
    /* 0x24 */ s32 prevNo;
    /* 0x28 */ s32 door; /* door last taken */
    /* 0x2C */ s32 unk2C;
    /* 0x30 */ s32 unk30;
    /* 0x34 */ s32 sentBack; /* set when a wrong door threw the player back */
    /* 0x38 */ u8 unk38;
    /* 0x39 */ u8 goal;
    /* 0x3A */ u8 pad3A[2];
} M753RUNNER;
#define M753_ROOMS 45
/* Item placed in a player's maze (0x1C bytes): type 1 sits at a door (doorPos), type 2 on a path. */
typedef struct M753Item_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 radius;
    /* 0x10 */ s32 type;
    /* 0x14 */ s32 slot; /* doorPos index (type 1) or -1 */
    /* 0x18 */ u8 taken;
    /* 0x19 */ u8 pad19[3];
} M753ITEM;
/* Game state (bss_8, 0x5858 bytes, built by fn_1_87F4). */
typedef struct M753Maze_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ M753INTVEC players;
    /* 0x01C */ M753RUNNER runner[4];
    /* 0x10C */ s32 unk10C; /* 99 */
    /* 0x110 */ s32 unk110;
    /* 0x114 */ s32 frame; /* frames since the start */
    /* 0x118 */ u8 unk118;
    /* 0x119 */ u8 pad119[3];
    /* 0x11C */ M753ROOM rooms[4][M753_ROOMS];
    /* 0x287C */ M753ROOM rooms2[4][M753_ROOMS]; /* copy made after the door graph is built */
    /* 0x4FDC */ M753ITEM items[4][12];
    /* 0x551C */ u8 flags[4][16];
    /* 0x555C */ u8 doorUsed[4][8]; /* doorPos slots holding an item */
    /* 0x557C */ s32 kind[4][M753_ROOMS];
    /* 0x584C */ M753DELEGATE cb;
} M753MAZE;
/* Stick and buttons read by the player each frame (written by the controller update). */
typedef struct M753PadIn_s {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 len;
    /* 0x0C */ u32 btnDown;
    /* 0x10 */ u32 btn;
} M753PADIN;
/* Owner of a controller (the player object). */
typedef struct M753CtrlOwner_s {
    /* 0x00 */ u8 pad0[0x1C];
    /* 0x1C */ s32 playerNo;
    /* 0x20 */ u8 pad20[0x44];
    /* 0x64 */ MGPLAYER *player;
} M753CTRLOWNER;
struct M753PCtrl_s;
typedef struct M753PCtrlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct M753PCtrl_s *(*dtor)(struct M753PCtrl_s *ctrl, s16 del);
    /* 0x0C */ void (*update)(struct M753PCtrl_s *ctrl, M753PADIN *in);
    /* 0x10 */ void (*nop)(struct M753PCtrl_s *ctrl);
} M753PCTRLVTBL;
/* Controller base (0x48 bytes). */
typedef struct M753PCtrl_s {
    /* 0x00 */ M753PCTRLVTBL *vtbl;
    /* 0x04 */ M753PADIN in;
    /* 0x18 */ u8 pad18[4];
    /* 0x1C */ MGPLAYER *player; /* COM: pad of this MgPlayer is driven by the virtual pad */
    /* 0x20 */ M753CTRLOWNER *owner;
    /* 0x24 */ M753VPAD vpad;
} M753PCTRL;
/* Human controller (0x4C bytes): copies the real pad. */
typedef struct M753HumanCtrl_s {
    /* 0x00 */ M753PCTRL base;
    /* 0x48 */ s32 padNo;
} M753HUMANCTRL;
/* COM controller (0xC8 bytes): walks the maze room by room; the state is the delegate at +0xBC. */
typedef struct M753ComCtrl_s {
    /* 0x00 */ M753PCTRL base;
    /* 0x48 */ void *listener; /* event listener (vtable at data_230 + 0x14) */
    /* 0x4C */ Vec unk4C;
    /* 0x58 */ s32 padNo;
    /* 0x5C */ s32 player; /* runner index */
    /* 0x60 */ s32 unk60;
    /* 0x64 */ s32 unk64;
    /* 0x68 */ s32 wait; /* frames spent deciding in the current room */
    /* 0x6C */ s32 skill; /* percent chance to follow the right hint */
    /* 0x70 */ s32 mode; /* 0: early, 1: later (rooms >= 20 matter), 2: hurry (after the time limit) */
    /* 0x74 */ s32 level; /* COM difficulty */
    /* 0x78 */ f32 unk78;
    /* 0x7C */ s32 unk7C;
    /* 0x80 */ f32 delay;
    /* 0x84 */ M753LIST list;
    /* 0x90 */ Vec ofs;
    /* 0x9C */ u8 pad9C[0xA8 - 0x9C];
    /* 0xA8 */ s32 unkA8[5];
    /* 0xBC */ M753DELEGATE cb;
} M753COMCTRL;
/* Player object (size 0xBC, vtable data_10DC, built by fn_1_114D0): the MgPlayer actor, its controller,
 * motions and the item model held in the hand. State delegate at +0xB0. */
typedef struct M753Player_sB {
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
    /* 0x68 */ M753PCTRL *ctrl; /* owned */
    /* 0x6C */ u32 mot; /* current motion slot (-1: none) */
    /* 0x70 */ M753S16VEC motions;
    /* 0x7C */ M753MODELREC *item;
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
    /* 0xB0 */ M753DELEGATE cb;
} M753PLAYERB;
/* Body of the particle base constructor fn_1_2158. */
#define M753_PARTICLE_INIT(base, anim, pos, maxCnt) \
    do { \
        s32 baseId; \
        fn_1_28E4C((base), 10); \
        (base)->vtbl = lbl_1_data_49C; \
        (base)->done = 0; \
        baseId = Hu3DParticleCreate((anim), (s16)(maxCnt)); \
        (base)->particle = M753_PARTICLE(baseId); \
        (base)->particle->work = (base); \
        Hu3DParticleBlendModeSet(baseId, 1); \
        Hu3DModelLayerSet(baseId, 5); \
        Hu3DModelCameraSet(baseId, 1); \
        Hu3DModelPosSet(baseId, (pos)->x, (pos)->y, (pos)->z); \
        (base)->model = baseId; \
        (base)->unk2C = 0.0f; \
        (base)->unk30 = 0; \
        (base)->count = 0; \
    } while (0)
/* Random value in [-r, r]. */
#define M753_RANDSYM(r) fn_1_307CC(-(r), (r))
/* Deletes a particle object through its virtual destructor. */
#define M753_PDELETE(obj) \
    do { \
        void *self = (obj); \
        if (self != 0) { \
            self = M753_PVTBLB(self)->dtor(self, 1); \
        } \
    } while (0)
#define M753_OFFSETOF(type, field) ((u32)&((type *)0)->field)
/* Data number of a file in the minigame's data directory. */
#define M753_DATANUM(n) (0x580000 | (n))
/* Owning model pointer (C++ auto_ptr): fn_1_10B50 clears it, fn_1_C6A4 deletes the model. */
#define M753_MDLPTR_DEL(p) \
    do { \
        M753MODELREC *del_ = (p); \
        if (del_ != 0) { \
            if (del_ != 0) { \
                fn_1_2CF80(del_, -1); \
            } \
            OpDelete(del_); \
        } \
    } while (0)
#define M753_MDLPTR_SET(field, val) \
    do { \
        M753MODELREC *val_ = (val); \
        if ((field) != val_) { \
            M753_MDLPTR_DEL(field); \
            (field) = val_; \
        } \
    } while (0)
/* Loads model file n of the data directory into a new model record. */
#define M753_MDL_LOAD(var, n) \
    do { \
        M753MODELREC *mdl_ = OpNew(sizeof(M753MODELREC)); \
        if (mdl_ != 0) { \
            mdl_ = fn_1_2CB1C(mdl_, M753_DATANUM(n)); \
        } \
        (var) = mdl_; \
    } while (0)
/* One player's lane: six door markers. */
typedef struct M753Lane_s {
    /* 0x00 */ M753MODELREC *mdl[6];
    /* 0x18 */ Vec pos[6];
    /* 0x60 */ u8 flag[6];
    /* 0x66 */ u8 pad66[2];
} M753LANE;
/* Stage singleton (bss_38, size 0x4E4): field models, the four runner models, lanes and the glitter
 * particle. */
typedef struct M753Stage_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ void *vtbl10;
    /* 0x014 */ M753MODELREC *runner[4];
    /* 0x024 */ M753MODELREC *mdl24[4];
    /* 0x034 */ M753MODELREC *mdl34[4];
    /* 0x044 */ M753MODELREC *mdl44[4];
    /* 0x054 */ M753MODELREC *mdl54[4];
    /* 0x064 */ M753MODELREC *mdlB[3][4];
    /* 0x094 */ struct M753Xform_s *doorNode[4][16]; /* door1_L .. door8_R of each player's door model */
    /* 0x194 */ struct M753Xform_s *goalNode[4][2]; /* goal_door_L / goal_door_R */
    /* 0x1B4 */ s32 unk1B4[4];
    /* 0x1C4 */ s32 unk1C4;
    /* 0x1C8 */ s32 doorAngle[4][16]; /* closed angle of each door leaf */
    /* 0x2C8 */ u8 doorOpen[4][16];
    /* 0x308 */ u8 laneFlag[4];
    /* 0x30C */ u8 unk30C[4];
    /* 0x310 */ M753LANE lane[4];
    /* 0x4B0 */ s16 glitterMdl;
    /* 0x4B2 */ u8 pad4B2[2];
    /* 0x4B4 */ ANIMDATA *glitterAnim;
    /* 0x4B8 */ HU3D_PARTICLE *glitter;
    /* 0x4BC */ f32 unk4BC;
    /* 0x4C0 */ s32 unk4C0;
    /* 0x4C4 */ M753DELEGATE cb;
    /* 0x4D0 */ M753MODELREC *field;
    /* 0x4D4 */ M753MODELREC *mdl4D4;
    /* 0x4D8 */ M753MODELREC *mdl4D8;
    /* 0x4DC */ M753MODELREC *mdl4DC;
    /* 0x4E0 */ M753MODELREC *mdl4E0;
} M753STAGE;
/* Transform of a model object (fn_1_2D5F4 returns it): rotation at +0x28. */
typedef struct M753Xform_s {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ Vec rot;
} M753XFORM;
/* Glow billboards (size 0x134, vtables data_E1C/data_DF8): twelve sprites drawn by a model hook. */
typedef struct M753Glow_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ M753HOOK hook;
    /* 0x018 */ Vec pos[12];
    /* 0x0A8 */ GXColor color[12];
    /* 0x0D8 */ f32 size[12]; /* half width, pulses around 75 */
    /* 0x108 */ f32 unk108;
    /* 0x10C */ u8 pad10C[0x130 - 0x10C];
    /* 0x130 */ ANIMDATA *anim;
} M753GLOW;
#define StageGet() (lbl_1_bss_38)
/* Lighting singleton (bss_10, size 0xB4): one spot light over each player's view, the shadow and a
 * local light on the field model. The shadow darkens briefly (flash states 1-4) on an event. */
typedef struct M753Light_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ void *vtbl10;
    /* 0x14 */ M753DELEGATE cb;
    /* 0x20 */ s16 glight[4];
    /* 0x28 */ s16 llightSpot;
    /* 0x2A */ s16 llight;
    /* 0x2C */ Vec pos[4];
    /* 0x5C */ Vec dir[4];
    /* 0x98 */ GXColor color[4];
    /* 0xA8 */ s32 state;
    /* 0xAC */ f32 shadowLevel;
    /* 0xB0 */ s32 timer;
} M753LIGHT;
/* Counts a timer down; true on the frame it reaches zero. */
#define M753_TIMER_TICK(done, t) \
    do { \
        (done) = 0; \
        if ((t) > 0) { \
            if (--(t) == 0) { \
                (done) = 1; \
            } \
        } \
    } while (0)
#define M753_ABSB(x) ((x) < 0.0f ? -(x) : (x))
/* Split-screen camera object (0xE4 bytes, vtable data_12F0, built by fn_1_1568C): four player cameras. */
typedef struct M753Camera_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ void *vtbl10; /* event listener */
    /* 0x14 */ M753LOOKEX look;
    /* 0x3C */ M753LOOK views[4];
    /* 0xCC */ s32 unkCC;
    /* 0xD0 */ s32 model;
    /* 0xD4 */ u8 padD4[4];
    /* 0xD8 */ M753DELEGATE cb;
} M753CAMERA;
/* Model with a cache of joint motions loaded from the data directory (0x10 bytes). */
typedef struct M753MdlMot_s {
    /* 0x00 */ M753MODELREC m;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ M753VEC motions; /* M753MOTENT */
} M753MDLMOT;
/* Trap marker shown over a player's maze when he steps on a floor trap (0x48 bytes, built by fn_1_17520). */
typedef struct M753TrapMark_s {
    /* 0x00 */ M753MDLMOT base;
    /* 0x10 */ s32 playerNo;
    /* 0x14 */ u32 mot; /* current motion data number (-1: none) */
    /* 0x18 */ u8 active;
    /* 0x19 */ u8 pad19[3];
    /* 0x1C */ f32 scale;
    /* 0x20 */ f32 wait; /* frames left before shrinking away */
    /* 0x24 */ Vec pos;
    /* 0x30 */ f32 rotY;
    /* 0x34 */ f32 rotTarget;
    /* 0x38 */ f32 rotDir; /* +1 or -1: spin direction */
    /* 0x3C */ M753DELEGATE cb;
} M753TRAPMARK;
/* Owner of the four trap markers (bss_30, 0x20 bytes, vtable data_16A8). */
typedef struct M753TrapMarks_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ M753TRAPMARK *marks[4]; /* owned */
} M753TRAPMARKS;
struct M753Light_s *fn_1_BE60(struct M753Light_s *thisP, s16 del);

extern f32 SecToFramesF32(f32 sec);
extern s32 SecToFrames(s32 sec);
void VecInsert(M753INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val);
extern void Game_InitD(void *data);
extern void *OpNew(u32 size); /* operator new */
extern void OpDelete(void *obj); /* operator delete */
extern void EngineUpdateA(void);
extern void SeqLog(s32 a, s32 b, f32 c);
extern void EngineUpdateB(void);
extern GAMESHELL *GameShell_ctor(GAMESHELL *thisP);
extern GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del);
extern void GameShell_Start(GAMESHELL *shell, s32 objMax, s32 prio);
extern void GameShell_StartActor(GAMESHELL *shell);
extern void GameShell_SetNoFade(void);
extern void GameShell_ObjFunc(OMOBJ *obj);
extern void GameShell_IsFinal(GAMESHELL *shell);
extern void GameShell_ExitObjFunc(OMOBJ *obj);
extern void GameShell_WinnerAdd(s32 player);
extern s32 GameShell_IsWinner(s32 player);
extern void GameShell_MesStart(void);
extern void GameShell_MesFinish(void);
u8 GameShell_MesDone(void);
extern void GameShell_ShowResult(void);
extern void GameShell_ShowRecord(s32 record);
extern void WipeFadeIn(void);
extern void WipeFadeOut(void);
extern void GameShell_Finish(void);
extern void GameShell_FadeOutWait(void *thread);
extern void GameShell_FadeInWait(void *thread);
extern void RandSeed(u32 seed);
extern s32 RandNext(void);
extern s32 RandMod(s32 n);
extern void fn_1_750(void *thisP, M753MSG *msg);
extern void *fn_1_8B4C(u8 *thisP, s16 del);
extern void fn_1_5140(u8 *thisP, M753MSG *msg);
extern M753GAME *fn_1_11C(M753GAME *thisP, s16 del);
extern void fn_1_74C(void);
extern u8 **fn_1_770(u8 **thisP, s16 del);
extern void fn_1_1224(void);
extern void *fn_1_18A0(void **thisP, s16 del);
extern M753INTVEC *fn_1_1C0C(M753INTVEC *thisP, s16 del);
extern M753INTVEC *fn_1_1CA0(M753INTVEC *thisP, s16 del);
extern M753INTVEC *fn_1_1FC4(M753INTVEC *thisP, s16 del);
extern M753INTVEC *fn_1_2058(M753INTVEC *thisP, s16 del);
extern void fn_1_2204(void);
extern void fn_1_2208(void);
extern void fn_1_220C(void);
extern M753INTVEC *fn_1_2210(M753INTVEC *thisP, s16 del);
extern M753VIEW *fn_1_2818(M753VIEW *thisP, s16 del);
extern void *fn_1_2DAC(M753VEC *v, s16 del);
extern void *fn_1_2E0C(M753VEC *v, s16 del);
extern void fn_1_2F28(void);
extern void fn_1_3680(void);
extern M753VIEW *fn_1_3CFC(M753VIEW *thisP, s16 del);
extern struct M753Vec_s *fn_1_4404(struct M753Vec_s *v, s16 del);
extern void fn_1_44FC(M753VEC *v);
extern ANIMDATA *fn_1_4784(s32 dataNum);
extern M753INTVEC *fn_1_4CB8(M753INTVEC *thisP, s16 del);
extern M753INTVEC *fn_1_4D4C(M753INTVEC *thisP, s16 del);
extern void fn_1_4F94(void);
extern void fn_1_4F98(void);
extern void fn_1_513C(void);
extern M753INTVEC *fn_1_5A84(M753INTVEC *thisP, s16 del);
extern M753INTVEC *fn_1_5B18(M753INTVEC *thisP, s16 del);
extern void fn_1_5D00(void);
extern M753MODELREC *fn_1_60B4(M753MODELREC *r, s16 del);
extern M753INTVEC *fn_1_6774(M753INTVEC *thisP, s16 del);
extern M753VIEW *fn_1_6A6C(M753VIEW *thisP, s16 del);
extern M753MARK *fn_1_6AC8(M753MARK *thisP, s16 del);
extern ANIMDATA *fn_1_6B48(s32 dataNum);
extern void fn_1_6ED4(void);
extern void fn_1_6ED8(void);
extern void fn_1_7280(void);
extern M753VIEW *fn_1_74C8(M753VIEW *thisP, s16 del);
extern void fn_1_7CD8(M753MARK *thisP);
extern void fn_1_7DC0(void);
extern void fn_1_7E90(void);
extern void fn_1_7E94(void);
extern void fn_1_7E98(void);
extern void fn_1_8C44(void);
extern ANIMDATA *fn_1_8E54(s32 dataNum);
extern M753INTVEC *fn_1_9044(M753INTVEC *thisP, s16 del);
extern M753INTVEC *fn_1_90D8(M753INTVEC *thisP, s16 del);
extern M753INTVEC *fn_1_9164(M753INTVEC *thisP, s16 del);
extern M753INTVEC *fn_1_91F8(M753INTVEC *thisP, s16 del);
extern M753VIEW *fn_1_9B2C(M753VIEW *thisP, s16 del);
extern void fn_1_AF6C(void);
extern M753INTVEC *fn_1_BE74(M753INTVEC *thisP, s16 del);
extern M753INTVEC *fn_1_BF08(M753INTVEC *thisP, s16 del);
extern M753INTVEC *fn_1_BF94(M753INTVEC *thisP, s16 del);
extern M753CTRLHOLDER *fn_1_C440(M753CTRLHOLDER *thisP, s16 del);
extern void fn_1_CB90(void);
extern ANIMDATA *fn_1_CBA4(s32 dataNum);
extern M753VIEW *fn_1_CDC0(M753VIEW *thisP, s16 del);
extern void *fn_1_D498(M753VEC *v, s16 del);
extern void *fn_1_D4F8(M753VEC *v, s16 del);
extern M753INTVEC *fn_1_D550(M753INTVEC *thisP, s16 del);
extern M753INTVEC *fn_1_D5E4(M753INTVEC *thisP, s16 del);
extern void fn_1_D790(void);
extern void fn_1_EF94(void);
extern struct M753Vec_s *fn_1_11144(struct M753Vec_s *v, s16 del);
extern M753VIEW *fn_1_113EC(M753VIEW *thisP, s16 del);
extern M753TRAIL *fn_1_115C8(M753TRAIL *thisP, s16 del);
extern void fn_1_1166C(void);
extern M753PARTICLE *fn_1_12348(M753PARTICLE *thisP, s16 del);
extern void fn_1_123C0(void);
extern void fn_1_14E48(void);
extern HU3D_CAMERA *fn_1_16320(u16 mask);
extern M753SNDVIEW *fn_1_16384(u16 mask);
extern f32 fn_1_163E8(Vec *pos, Vec *out, HU3D_CAMERA *cam, M753SNDVIEW *view);
extern s32 fn_1_1653C(f32 dist);
extern s16 fn_1_16630(f32 *x, s32 *range);
extern s32 fn_1_16720(s32 id);
extern void fn_1_16770(s32 a, s32 b, f32 c, f32 d);
extern void fn_1_1679C(void);
extern void fn_1_167A0(u16 a, s32 b, s32 c, f32 d);
extern s32 fn_1_16C28(u16 mask, Vec *pos);
extern s16 fn_1_16DAC(u16 mask, Vec *pos);
extern void fn_1_17044(u16 mask, Vec *pos, s32 *vol, s32 *pan);
extern void fn_1_17424(u16 mask, s32 id, Vec *pos);
extern void fn_1_176E4(u16 mask, s32 id, Vec *pos, u16 delay);
extern void fn_1_179AC(u16 a, s32 b, Vec *pos);
extern void fn_1_17DA4(u16 mask, s32 id, Vec *pos, u16 delay);
extern s16 fn_1_181A4(u16 mask, s32 id, Vec *pos);
extern void fn_1_18474(u16 mask, s32 id, Vec *pos);
extern s32 fn_1_18734(u16 mask, s32 id, Vec *pos);
extern void fn_1_188D4(u16 mask, s32 charNo, Vec *pos);
extern void fn_1_18A6C(u16 mask, s32 charNo, Vec *pos);
extern s32 fn_1_18EB8(s32 id, s16 pitch);
extern void fn_1_18EF0(void);
extern SPRCACHE *fn_1_18F70(SPRCACHE *m, s16 del);
extern void fn_1_18FF4(void);
extern ANIMDATA *fn_1_19090(s32 id);
extern void fn_1_19150(void);
extern void fn_1_191D0(void);
extern void fn_1_1926C(s32 *ids, s32 count);
extern ANIMDATA *fn_1_1935C(s32 id);
extern void fn_1_19438(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
extern SPRCACHE *fn_1_19580(SPRCACHE *m, s16 del);
extern SPRPAIR *fn_1_195FC(SPRCACHE *m, s32 *key);
extern SPRNODE *fn_1_19724(SPRNODE **out, SPRCACHE *m, s32 *key);
extern void fn_1_19830(FNSET *s, FNNODE *n);
extern void *fn_1_19C90(void *p);
extern void *fn_1_19C98(void *p);
extern void fn_1_19C9C(SPRCACHE *m, u8 *cmp, u8 *cmp2);
extern SPRNODE *fn_1_19CDC(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
extern void fn_1_19E44(SPRNODE *x, SPRNODE *root);
extern void fn_1_1A284(SPRNODE *x, SPRNODE **root);
extern void fn_1_1A34C(SPRNODE *x, SPRNODE **root);
extern M753VIEW *fn_1_1A414(M753VIEW *thisP, s16 del);
extern void fn_1_1A470(void *p);
extern void fn_1_1A474(void *p);
extern void fn_1_1A478(void *alloc, void *node, s32 n);
extern void fn_1_1A4A0(void *alloc, void *elem);
extern s32 fn_1_1A5F4(M753DELEGATE *cb); /* delegate is set */
extern u8 fn_1_1A624(M753DELEGATE *a, M753DELEGATE *b);
extern M753DELEGATE *fn_1_1A718(s32 adj, M753DELEGATE *src, M753DELEGATE *dst);
extern void *fn_1_1A7BC(u32 size); /* operator new */
extern void fn_1_1A8A0(void *obj); /* operator delete */
extern void *fn_1_1A904(OPHEAP *h, HEAPBLK *blk, s32 size);
extern OPHEAP *fn_1_1A998(void *mem, s32 size);
extern void fn_1_1A9E8(OPHEAP *h, void *p);
extern void fn_1_1AACC(OPHEAP *h, HEAPBLK *blk);
extern void fn_1_1AB10(OPHEAP *h, void *base, s32 size);
extern void *fn_1_1AB88(OPHEAP *h, u32 n);
extern HEAPBLK *fn_1_1ABF0(OPHEAP *h, s32 size);
extern void fn_1_1B704(M753LOOK *look, f32 pitch, f32 yaw);
extern void fn_1_1B7C8(M753LOOK *look, f32 pitch);
extern void fn_1_1BA20(M753LOOK *look, f32 roll);
extern void fn_1_1BA8C(M753LOOK *look);
extern void fn_1_1BAE8(M753LOOK *look, Vec *x, Vec *y, Vec *z);
extern void fn_1_1BB90(M753LOOK *look, Mtx m);
extern void fn_1_1BBE4(M753LOOK *look, Vec *v);
extern void fn_1_1BC4C(M753LOOK *look, Vec *d);
extern void fn_1_1BCA0(void *p);
extern void fn_1_1BD34(M753LOOK *look, Vec *pos);
extern void fn_1_1BDA0(M753LOOK *look, Vec *a, Vec *b, f32 t);
extern void fn_1_1BE58(M753CAMENT *e, u16 bit);
extern void fn_1_1BE98(M753CAMENT *e, u16 bit);
extern void fn_1_1BED8(M753LOOK *look);
extern f32 fn_1_1BF10(M753LOOK *look, void *b, M753VEC *list);
extern M753SOLVE *fn_1_1BFDC(M753SOLVE *s, s16 del);
extern f32 fn_1_1C0A8(M753LOOK *look, void *b, void *target);
extern M753INTVEC *fn_1_1C1E4(M753INTVEC *thisP, s16 del);
extern M753INTVEC *fn_1_1C278(M753INTVEC *thisP, s16 del);
extern void fn_1_1C304(M753SOLVE *s, M753LOOK *look, void *b, M753VEC *arr);
extern void fn_1_1C55C(M753SOLVE *s, void *b);
extern void fn_1_1C6FC(M753SOLVE *s);
extern void fn_1_1C9D4(M753SOLVE *s);
extern void fn_1_1CAA8(M753SOLVE *s, void *b);
extern void fn_1_1CDB8(M753SOLVE *s, M753LOOK *look);
extern void fn_1_1CE80(M753VPORT *v);
extern void fn_1_1CF14(M753VPORT *v, u16 bit);
extern void fn_1_1CF8C(M753VPORT *v, u16 bit);
extern void fn_1_1D434(struct M753Look_s *look, struct M753Pose_s *pose);
extern void fn_1_1D4D4(M753LOOK *look, M753POSE *pose);
extern void fn_1_1D538(M753LOOK *out, M753POSE *a, M753POSE *b, f32 t);
extern void fn_1_1D648(M753LOOK *out, M753LOOK *a, M753LOOK *b, f32 t);
extern M753CAMMOTION *fn_1_1D7B8(M753CAMMOTION *thisP, s32 dataNum, u16 bit);
extern M753CAMMOTION *fn_1_1D850(M753CAMMOTION *thisP, s16 del);
extern void fn_1_1D8E0(M753CAMMOTION *thisP, u16 bit);
extern void fn_1_1D96C(M753CAMMOTION *thisP, u16 bit);
extern void fn_1_1D9C8(M753CAMMOTION *thisP);
extern s32 fn_1_1DA1C(M753CAMMOTION *thisP);
extern void fn_1_1DAC8(M753CAMMOTION *thisP);
extern M753MODELREC *fn_1_1DB38(M753MODELREC *thisP, s16 del);
extern void fn_1_1DB90(void);
extern void fn_1_1DB94(void);
extern void *fn_1_1DB98(void *obj);
extern void fn_1_1DBFC(void);
extern void fn_1_1DC00(M753LOOK *dst, M753LOOK *src);
extern void *fn_1_1DC60(struct M753EvHub_s *p);
extern void *fn_1_1DD18(void *p, s16 del);
extern void *fn_1_1DD80(M753VEC *v, s16 del);
extern void *fn_1_1DDE0(M753VEC *v, s16 del);
extern SPRCACHE *fn_1_1DE38(SPRCACHE *m, s16 del);
extern u8 *fn_1_1DEBC(u8 *p, s16 del);
extern void fn_1_1DF88(EVMAP *m, s32 key, M753FUNCTOR *f);
extern EVPAIR *fn_1_1E134(EVPAIR *p, s16 del);
extern EVPAIR *fn_1_1E1C8(EVPAIR *p, s16 del);
extern void fn_1_1E25C(EVMAP *m, M753FUNCTOR *f);
extern void *fn_1_1E2EC(void *obj);
extern void *fn_1_1E3C0(void *obj, s16 del);
extern void fn_1_1E594(M753EVHUB *hub, M753EVMSG *msg);
extern s32 fn_1_1E75C(M753FUNCTOR *f, void *arg);
extern void fn_1_1E79C(M753EVMSG *msg, f32 delay);
extern void fn_1_1EA18(void *obj);
extern void *fn_1_1EA34(void *obj, s16 del);
extern void fn_1_1EB20(void *obj, s32 arg);
extern void fn_1_1EB74(s32 a, s32 b, s32 *c, f32 delay);
extern SPRCACHE *fn_1_1F0F0(SPRCACHE *m, s16 del);
extern SPRCACHE *fn_1_1F16C(SPRCACHE *m, s16 del);
extern u8 fn_1_1F1E8(FNSET *s, M753FUNCTOR **key);
extern EVNODE **fn_1_1F284(EVNODE **out, EVMAP *m, s32 *key);
extern void fn_1_1F390(void *itp);
extern void fn_1_1F448(struct M753EvMap_s *m, struct M753EvNode_s *n);
extern void *fn_1_1FC10(void *p);
extern void *fn_1_1FC18(void *p);
extern void *fn_1_1FC1C(void *p);
extern void *fn_1_1FC24(void *p);
extern EVINS *fn_1_1FC28(EVINS *out, EVMAP *m, EVPAIR *pair);
extern void fn_1_1FD7C(void *pv, u8 *a, u8 *b);
extern void fn_1_1FDBC(FNSET *s, FNNODE *n);
extern FNINS *fn_1_2021C(FNINS *out, FNSET *s, M753FUNCTOR **key);
extern FNSET *fn_1_20358(FNSET *dst, FNSET *src);
extern void fn_1_2045C(FNSET *s, u8 *a, u8 *b);
extern FNNODE **fn_1_2049C(FNNODE **out, FNSET *s, M753FUNCTOR **key);
extern EVNODE *fn_1_20584(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
extern FNNODE *fn_1_206C4(FNSET *s, FNNODE *parent, u8 left, u8 upd, M753FUNCTOR **key);
extern FNNODE *fn_1_20810(FNSET *dst, FNNODE *src);
extern void fn_1_20F00(u32 *p, u8 red);
extern void fn_1_20F2C(FNNODE *n, u8 red);
extern u8 fn_1_20F58(FNNODE *n);
extern void fn_1_20F88(u32 *p, u32 v);
extern void fn_1_20F9C(FNSET *s, FNNODE **it);
extern void fn_1_210D8(FNNODE *z, FNNODE *root);
extern EVPAIR *fn_1_21EB8(EVPAIR *out, s32 key, FNSET *set);
extern void *fn_1_21F10(void *set, s16 del);
extern M753VIEW *fn_1_21F94(M753VIEW *thisP, s16 del);
extern void fn_1_22008(void *p);
extern void fn_1_2200C(void *p);
extern void *fn_1_22010(void *p);
extern void fn_1_22014(void *p);
extern void fn_1_22018(void *p);
extern void fn_1_2201C(void *alloc, void *node, s32 n);
extern void fn_1_22044(void *alloc, void *elem);
extern void fn_1_22048(void *alloc, void *node, s32 n);
extern void fn_1_22070(void *alloc, void *elem);
extern void fn_1_2209C(void *alloc, void *dst, void *src);
extern EVPAIR *fn_1_220F0(EVPAIR *dst, EVPAIR *src);
extern FNSET *fn_1_2213C(FNSET *dst, FNSET *src);
extern void fn_1_22178(void *alloc, s32 *dst, s32 *src);
extern void *fn_1_221AC(void *alloc, u32 n, void *hint);
extern M753VEC *fn_1_22210(M753VEC *v, s16 del);
extern void fn_1_2229C(M753VEC *v);
extern void fn_1_222F8(M753VEC *q, M753QENT *first, M753QENT *last, u8 *a);
extern void fn_1_22478(M753VEC *q, M753QENT *pos, u32 n, M753QENT *val);
extern void fn_1_22B7C(M753VEC *q);
extern void fn_1_22C00(M753VEC *q, M753QENT *ent);
extern struct M753PQ_s *fn_1_22C94(struct M753PQ_s *v, u8 *volatile cmp, struct M753PQ_s *src);
extern void fn_1_22D78(M753QENT *first, M753QENT *last, u8 *cmp);
extern void fn_1_22EA0(M753QENT *first, M753QENT *last, u8 *cmp);
extern void fn_1_22FC4(M753QENT *first, M753QENT *last, u8 *cmp);
extern void fn_1_2314C(M753QENT *first, s32 len, s32 hole, M753QENT *val, u8 *cmp);
extern void *fn_1_23238(s32 size, void *p);
extern void fn_1_23240(char *msg);
extern SPRCACHE *fn_1_23600(SPRCACHE *m, s16 del);
extern void fn_1_23684(void *alloc, void *node, s32 n);
extern void fn_1_236AC(void *alloc, void *elem);
extern SPRCACHE *fn_1_236B0(SPRCACHE *m, s16 del);
extern void fn_1_2385C(FNSET *s, FNNODE *n);
extern void *fn_1_23CBC(void *p);
extern void *fn_1_23CC4(void *p);
extern void fn_1_23D9C(SPRCACHE *m, u8 *cmp, u8 *cmp2);
extern SPRNODE *fn_1_23DDC(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
extern void fn_1_23F44(void *p);
extern void fn_1_23F48(void *p);
extern void *fn_1_23F4C(void *obj, s32 type);
extern void *fn_1_23FD0(M753VEC *v, s16 del);
extern void *fn_1_24028(void *obj, s16 del);
extern void *fn_1_24094(M753REG *thisP);
extern SPRCACHE *fn_1_24120(SPRCACHE *m, s16 del);
extern void *fn_1_241A4(void *obj, s16 del);
extern void fn_1_243D0(M753REG *reg, M753OBJ *obj);
extern void fn_1_244B8(void *obj);
extern void fn_1_244EC(M753REG *reg, REGPAIR *pair);
extern void fn_1_24808(s32 key, void (*fn)(void));
extern void fn_1_24910(s32 key, void (*fn)(void));
extern LNODE *fn_1_24A18(s32 key);
extern s32 fn_1_24AA4(s32 key);
extern void fn_1_24B98(s32 type, M753INTVEC *out);
extern SPRCACHE *fn_1_24CC8(SPRCACHE *m, s16 del);
extern SPRCACHE *fn_1_24D44(SPRCACHE *m, s16 del);
extern SPRCACHE *fn_1_24DC8(SPRCACHE *m, s16 del);
extern void fn_1_24E44(REGNODE **out, REGMAP *m, s32 *key);
extern REGPAIR *fn_1_24F50(REGMAP *m, s32 *key);
extern u8 fn_1_25078(REGMAP *m, s32 *key);
extern void fn_1_251BC(REGNODE **out, REGMAP *m, s32 *key);
extern void fn_1_252C8(FNSET *s, FNNODE *n);
extern void *fn_1_25728(void *p);
extern void *fn_1_25730(void *p);
extern REGINS *fn_1_25734(REGINS *out, REGMAP *m, REGPAIR *pair);
extern void fn_1_25888(REGMAP *m, u8 *cmp, u8 *cmp2);
extern void fn_1_258C8(FNSET *s, FNNODE *n);
extern void *fn_1_25D28(void *p);
extern void *fn_1_25D30(void *p);
extern REGINS *fn_1_25D34(REGINS *out, REGMAP *m, REGPAIR *pair);
extern void fn_1_25E88(REGMAP *m, u8 *a, u8 *b);
extern REGNODE *fn_1_25EC8(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);
extern REGNODE *fn_1_26030(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);
extern void fn_1_26198(REGMAP *m, REGNODE **it);
extern M753VIEW *fn_1_262D4(M753VIEW *thisP, s16 del);
extern void fn_1_26330(LNODE *list, void (*fn)(void *obj));
extern void *fn_1_26420(M753VEC *v, s16 del);
extern void fn_1_26478(void *p);
extern void fn_1_2647C(void *p);
extern void fn_1_26480(void *p);
extern void fn_1_26484(void *p);
extern void fn_1_26488(void *alloc, void *node, s32 n);
extern void fn_1_264B0(void *alloc, void *elem);
extern void fn_1_264B4(void *alloc, void *node, s32 n);
extern void fn_1_264DC(void *alloc, void *elem);
extern void *fn_1_264E0(struct M753Hook_s *obj);
extern void *fn_1_26534(struct M753Hook_s *obj, s16 del);
extern void fn_1_265A8(HU3D_MODEL *model, Mtx *mtx);
extern void fn_1_265EC(LNODE *node);
extern void *fn_1_265F8(LNODE *node, s16 del);
extern void fn_1_2665C(LNODE *n);
extern void fn_1_26680(LNODE *n, LNODE *pos);
extern void fn_1_266B0(LNODE *obj, LNODE *head);
extern void fn_1_266E0(LNODE *thisP, LNODE *other);
extern void fn_1_26768(LNODE *thisP, LSNCMP cmp);
extern LSN *fn_1_26820(LSNCMP cmp, LSN *head);
extern LSN *fn_1_26EC8(LSN *a);
extern LSN *fn_1_26F1C(LSNCMP cmp, LSN *a, LSN *b);
extern void fn_1_27960(void);
extern M753VIEW *fn_1_27A24(M753VIEW *thisP, s16 del);
extern void fn_1_27A80(void);
extern void fn_1_27B00(void);
extern void fn_1_27B04(M753MODELREC *thisP);
extern M753MODELREC *fn_1_27B80(M753MODELREC *thisP, void *data);
extern M753MODELREC *fn_1_27C1C(M753MODELREC *rec, s32 id);
extern void fn_1_27C60(M753MODELREC *thisP, s32 dataNum);
extern void *fn_1_27D00(M753MODELREC *thisP, void *fn);
extern s32 fn_1_27D9C(s32 n);
extern M753MODELREC *fn_1_27E08(M753MODELREC *c, s32 id, s32 arg);
extern M753MODELREC *fn_1_27F1C(M753MODELREC *rec, M753MODELREC *src);
extern M753MODELREC *fn_1_27FCC(M753MODELREC *thisP, M753MODELREC *src);
s16 fn_1_28080(M753MODELREC *thisP, s16 id);
extern void fn_1_280C8(M753MODELREC *rec, s32 flags);
extern void fn_1_28100(M753MODELREC *rec, s32 flags);
extern u32 fn_1_28138(M753MODELREC *thisP);
extern void fn_1_2816C(M753MODELREC *thisP, f32 *src);
extern void fn_1_281E8(M753MODELREC *rec, Vec *pos);
extern Vec *fn_1_28230(M753MODELREC *thisP, Vec *v);
extern void fn_1_28278(M753MODELREC *rec, Vec *pos);
extern Vec *fn_1_282C0(M753MODELREC *thisP, Vec *v);
extern void fn_1_28308(M753MODELREC *thisP, f32 y);
extern f32 fn_1_28358(M753MODELREC *thisP);
extern void fn_1_28394(M753MODELREC *rec, Vec *pos);
extern void fn_1_283DC(M753MODELREC *thisP, f32 s);
extern void fn_1_28424(M753MODELREC *thisP, f32 lvl);
extern void fn_1_2845C(struct M753ModelRec_s *obj, s16 n);
extern void fn_1_28494(struct M753ModelRec_s *obj, u16 bit);
extern u8 fn_1_284CC(M753MODELREC *thisP, u16 bit);
extern void fn_1_28518(M753MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color);
extern void fn_1_28580(M753MODELREC *rec, u8 n);
extern void fn_1_285C4(M753MODELREC *thisP, Vec *v);
extern void fn_1_28608(M753MODELREC *thisP, void *p);
extern Mtx *fn_1_28628(M753MODELREC *thisP);
extern void fn_1_28648(M753MODELREC *thisP, Mtx src);
extern void fn_1_286B0(M753MODELREC *thisP, char *objName, Mtx mtx);
extern M753NODE *fn_1_286F4(M753MODELREC *rec, const char *name);
extern void fn_1_28740(M753MODELREC *thisP, M753VEC *out);
extern void fn_1_287EC(M753MODELREC *thisP, M753VEC *out, char *name);
extern M753INTVEC *fn_1_28884(M753INTVEC *thisP, s16 del);
extern M753INTVEC *fn_1_28918(M753INTVEC *thisP, s16 del);
extern void fn_1_289A4(M753MODELREC *thisP, M753VEC *out, M753VEC *names);
extern void fn_1_28B20(M753MODELREC *chr);
extern void fn_1_28B50(M753MODELREC *thisP, char *objName);
extern void fn_1_28BB4(M753MODELREC *thisP, char *objName);
extern void fn_1_28C18(M753MODELREC *chr);
extern void fn_1_28C48(M753MODELREC *chr);
extern void fn_1_28CB0(M753MODELREC *chr);
extern void fn_1_28CE0(M753MODELREC *thisP, char *objName);
extern void fn_1_28D44(M753MODELREC *thisP, char *objName);
extern void fn_1_28DA4(M753MODELREC *thisP, char *objName);
extern void fn_1_28E04(M753MODELREC *thisP, char *objName);
extern void fn_1_28E98(M753MODELREC *thisP, char *objName);
extern Vec *fn_1_28F2C(M753MODELREC *chr, char *hook, Vec *out);
extern void fn_1_28F7C(M753MODELREC *thisP, f32 lvl);
extern void fn_1_28FB4(M753MODELREC *thisP, f32 lvl);
extern void fn_1_28FEC(M753MODELREC *thisP, f32 lvl);
extern void fn_1_29024(M753MODELREC *thisP, f32 start, f32 end);
extern f32 fn_1_2909C(M753MODELREC *obj);
extern f32 fn_1_29120(M753MODELREC *thisP);
extern f32 fn_1_29154(M753MODELREC *thisP);
extern f32 fn_1_29188(M753MODELREC *thisP);
extern f32 fn_1_291BC(M753MODELREC *thisP);
f32 fn_1_291F0(M753MODELREC *thisP);
extern f32 fn_1_291F0(M753MODELREC *thisP);
extern u8 fn_1_293CC(struct M753ModelRec_s *obj);
extern s32 fn_1_29434(M753MODELREC *thisP);
extern u8 fn_1_2955C(M753MODELREC *thisP);
extern void fn_1_295A0(M753MODELREC *chr);
extern void fn_1_295D0(M753MODELREC *chr);
extern void fn_1_29600(M753MODELREC *thisP, char *objName, u32 attr);
extern void fn_1_29640(M753MODELREC *thisP, char *objName, s16 hookModel);
extern void fn_1_29680(M753MODELREC *chr);
extern void fn_1_296B0(M753MODELREC *thisP, char *objName, s16 dst);
extern void fn_1_29704(void);
extern void fn_1_29718(void);
extern void **fn_1_2972C(M753VEC *v, void **it);
extern void *fn_1_29828(M753VEC *v, s16 del);
extern void *fn_1_29888(M753VEC *v, s16 del);
extern u32 fn_1_29F08(M753MOTENT *e, u32 key);
extern void fn_1_2A098(M753VEC *v, M753MOTENT *volatile pos, u32 n, M753MOTENT *val);
extern struct M753Vec_s *fn_1_2A6D0(struct M753Vec_s *v, s16 del);
extern void fn_1_2A75C(M753VEC *v);
extern void fn_1_2A7B8(M753MT *r, u32 seed);
extern void fn_1_2A82C(M753MT *r, u32 *key, u32 len);
extern f32 fn_1_2B86C(void);
extern f32 fn_1_2B894(f32 range);
extern f32 lbl_1_rodata_D0;
extern f32 lbl_1_rodata_D4;
extern f32 fn_1_2B8CC(f32 lo, f32 hi);
extern void fn_1_2B91C(void);
extern int fprintf(FILESTUB *file, const char *fmt, ...);
extern void fn_800F6464(void); /* abort */
extern FILESTUB __files[];
extern struct M753ClockObj_s *fn_1_CBE8(struct M753ClockObj_s *thisP);
extern void __msl_assertion_failed(const char *cond, const char *file, s32 line);
extern OPHEAP *lbl_1_bss_150;
extern char lbl_1_data_AE4[];
extern char lbl_1_data_AD8[];
extern void fn_1_1A528(void);
extern char lbl_1_data_AEC[];
extern f32 fn_1_21FF0(f32 x);
extern void *lbl_1_bss_158;
extern int printf(const char *fmt, ...);
extern char lbl_1_data_B90[];
extern f32 lbl_1_rodata_D38;
extern M753DELEGATE lbl_1_data_CA0;
extern M753REG *lbl_1_bss_20;
extern void __ptmf_scall(void);
extern GAMESHELLVTBL ShellBaseVtbl;
extern GAMESHELL *ShellInst;
extern void ThreadBaseNop(void);
extern u8 ShellNoFade;
extern u8 ShellExitNormal;
extern s32 ShellTimeB;
extern s32 ThreadYield(void *thread, s32 arg);
extern M753MT lbl_1_bss_178;
extern u32 fn_1_2AB7C(M753MT *r);
extern u8 lbl_1_data_54[];
extern M753GAMEDATA *fn_1_9284(M753GAMEDATA *thisP, s16 del);
extern void Game_Run(M753GAME *game);
extern u8 lbl_1_data_140;
extern void *lbl_1_bss_1C; /* view singleton */
extern void *lbl_1_bss_78; /* view singleton */
struct M753Course5194_s;
extern struct M753Course5194_s *fn_1_4DD8(struct M753Course5194_s *thisP, s16 del);
extern void fn_1_5D04(struct M753Grab_s *thisP, Mtx mtx);
extern M753GRAB *fn_1_5BA4(M753GRAB *thisP, s16 del);
extern void *lbl_1_bss_A0; /* view singleton */
extern u8 lbl_1_data_380[];
extern void *lbl_1_bss_48; /* view singleton */
struct M753CamRigR1_s;
extern void fn_1_7310(struct M753CamRigR1_s *thisP, M753MSG *msg);
extern M753MARK *fn_1_6DE0(M753MARK *thisP, s16 del);
struct M753ComB_s;
extern void fn_1_7D2C(struct M753ComB_s *thisP);
extern void *lbl_1_bss_28; /* view singleton */
extern void fn_1_A6F8(u8 *thisP, M753MSG *msg);
extern void *fn_1_A084(u8 *thisP, s16 del);
extern void *lbl_1_bss_24; /* view singleton */
extern void fn_1_1123C(M753VEC *v);
extern void *lbl_1_bss_64; /* view singleton */
extern u8 lbl_1_data_9A8[];
extern u8 lbl_1_data_998[];
extern void fn_1_11670(M753TRAIL *thisP, Mtx mtx);
extern M753SNDVIEW lbl_1_data_9D0[16];
extern M753RANGE lbl_1_data_A90;
extern SPRCACHE *lbl_1_bss_148;
extern char lbl_1_data_AA0[];
extern char lbl_1_data_ABB[];
extern f32 lbl_1_rodata_C00;
extern f32 lbl_1_rodata_C08;
extern f32 lbl_1_rodata_C04;
extern void fn_1_1CFE4(M753VEC *v, u32 n, s32 *valp);
extern s32 fn_1_1C394(M753SOLVE *s, M753LOOK *look, M753VEC *arr);
extern f32 lbl_1_rodata_C4C;
extern f32 lbl_1_rodata_C60;
extern f32 lbl_1_rodata_C64;
extern f32 lbl_1_rodata_C6C;
extern f32 lbl_1_rodata_C70;
extern f32 lbl_1_rodata_C68;
extern f32 lbl_1_rodata_C50;
extern f32 lbl_1_rodata_C74;
extern f32 lbl_1_rodata_C78;
extern f32 lbl_1_rodata_CBC;
extern char lbl_1_data_B70[];
extern f32 lbl_1_rodata_CC0;
extern void fn_1_29224(M753MODELREC *thisP, f32 speed, u8 inFrames);
extern void *lbl_1_bss_2C;
extern void *lbl_1_data_BC8;
extern u8 lbl_1_data_BDA;
extern u8 lbl_1_data_BDB;
extern u8 lbl_1_data_BD8;
extern u8 lbl_1_data_BD9;
extern char lbl_1_data_BF1[];
extern char lbl_1_data_C0B[];
extern char lbl_1_data_BDC[];
extern char lbl_1_data_C26[];
extern char lbl_1_data_C58[];
extern char lbl_1_data_C73[];
extern u8 lbl_1_data_C90[];
extern u8 lbl_1_data_CAE;
extern u8 lbl_1_data_CAF;
extern u8 lbl_1_data_CAC;
extern u8 lbl_1_data_CAD;
extern char lbl_1_data_CE7[];
extern char lbl_1_data_CCD[];
extern void *lbl_1_data_D08[];
extern s32 lbl_1_bss_168;
extern f64 SecToFramesF(f64 sec);
extern s32 lbl_1_bss_160;
extern u8 lbl_1_bss_170;
extern u8 lbl_1_bss_171;
extern char lbl_1_data_D80[];
extern char lbl_1_data_D9D[];
extern f32 fn_1_2B5E8(M753MT *r);
extern f64 fn_1_2B270(M753MT *r);
extern f32 fn_1_2AD14(M753MT *r);
extern f32 fn_1_9EC(f32 a, f32 b, f32 t);
extern f32 fn_1_AF0(Vec *v);
void fn_1_E74(M753STARTER *thisP, u32 mot, u8 loop, f32 start, f32 shift);
extern void fn_1_17F0(M753LISTENER *reg, M753BOUND *src, s32 key);
extern M753VTBLOBJ *fn_1_18F8(M753VTBLOBJ *thisP, s16 del);
extern void fn_1_1964(register void *this0, register s32 *a1);
extern f32 fn_1_2874(f32 a, f32 b, f32 t);
extern f32 fn_1_2978(Vec *v);
extern Vec fn_1_2F2C(M753SPOTS *thisP, s32 i);
extern Vec fn_1_2F70(M753SPOTS *thisP, s32 i);
extern void fn_1_3D58(M753LISTENER *reg, M753BOUND *src, s32 key);
extern void fn_1_3E08(register void *this0, register s32 *a1);
extern void fn_1_3E54(M753VECVEC *v, Vec *pos, u32 n, Vec *val);
extern M753VTBLOBJ *fn_1_4490(M753VTBLOBJ *thisP, s16 del);
extern M753RIPPLE *fn_1_6114(M753RIPPLE *thisP, s16 del);
extern void fn_1_619C(void *thisP, s32 model, f32 r, f32 g, f32 b);
extern void fn_1_634C(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat);
extern f32 fn_1_CF70(f32 a, f32 b, f32 t);
extern f32 fn_1_D074(Vec *v);
extern M753VTBLOBJ *fn_1_111D0(M753VTBLOBJ *thisP, s16 del);
extern void fn_1_11448(M753LISTENER *reg, M753BOUND *src, s32 key);
extern void fn_1_114F8(register void *this0, register s32 *a1);
extern void fn_1_1169C(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
extern M753FX *fn_1_11890(M753FX *thisP, s16 del);
extern void fn_1_118F0(M753FX *thisP, HU3D_PARTICLE_DATA *d);
extern void fn_1_11E24(M753FX *thisP, Vec *pos, f32 scale);
extern void fn_1_11E98(M753FX *thisP, Vec *pos);
extern void fn_1_120A0(M753FX *thisP);
extern void fn_1_120AC(M753FX *thisP, s32 cam);
extern void fn_1_120F0(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
extern void fn_1_123C4(M753FXOBJ *thisP, HU3D_PARTICLE_DATA *d);
extern void fn_1_12BA4(M753FXOBJ *thisP);
extern void fn_1_12BB0(M753FXOBJ *thisP, s32 cam);
extern void fn_1_12BEC(HU3D_MODEL *model, Mtx mtx);
extern M753RIPPLE *fn_1_12CF8(M753RIPPLE *thisP, s16 del);
extern void fn_1_12D80(M753RIPPLE *thisP, Vec *pos, Vec *rot, f32 alpha);
extern void fn_1_12DD8(M753RIPPLE *thisP, s32 cam);
extern void fn_1_12E10(M753RIPPLE *thisP);
extern void fn_1_13364(HU3D_MODEL *model, Mtx mtx);
extern M753RIPPLE *fn_1_134FC(M753RIPPLE *thisP, s16 del);
extern void fn_1_136E8(M753RINGS *thisP, Mtx cam);
extern void fn_1_13BA4(HU3D_MODEL *model, Mtx mtx);
extern M753RIPPLE *fn_1_13CC8(M753RIPPLE *thisP, s16 del);
extern void fn_1_13DB4(M753RIPPLE *thisP, s32 cam);
extern void fn_1_14344(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
extern M753FX *fn_1_14530(M753FX *thisP, s16 del);
extern void fn_1_14590(M753FX *thisP, HU3D_PARTICLE_DATA *d);
extern void fn_1_14968(M753FX *thisP, Vec *pos, f32 scale);
extern void fn_1_14BC4(HU3D_MODEL *model, Mtx mtx);
extern M753RIPPLE *fn_1_14D24(M753RIPPLE *thisP, s16 del);
extern void fn_1_14DAC(M753SHADOW *thisP, Vec *pos);
extern void fn_1_14DC8(M753RIPPLE *thisP, s32 cam);
extern void fn_1_14E4C(M753SHADOW *thisP, u8 show);
extern void fn_1_15414(s32 *out, s32 n);
extern void fn_1_154C8(s32 *out);
extern void fn_1_155A4(s32 *out);
extern void fn_1_15680(s32 *out);
extern void fn_1_1575C(s32 *out);
extern void fn_1_15818(s32 *first, s32 *last);
extern void fn_1_15A7C(s32 *a, s32 *b, s32 *c);
extern s32 *fn_1_15B6C(s32 *first, s32 *last, M753PIVOTPRED *pred);
extern s32 *fn_1_15E98(s32 *first, s32 *last, M753PIVOTPRED *pred);
extern void fn_1_16280(s32 *first, s32 *last);
extern void fn_1_16800(s32 layout);
extern void fn_1_1D0DC(M753VEC *v, u32 n);
extern void fn_1_1D210(M753VEC *v, u32 n);
extern M753LISTENER *fn_1_2327C(M753LISTENER *self, s32 key);
extern M753LISTENER *fn_1_23310(M753LISTENER *self, s16 del);
extern void fn_1_23450(M753LISTENER *self, void *obj, s32 key);
extern void fn_1_234B8(M753LISTENER *b, s32 *ev);
extern void *fn_1_23560(void **pp, s16 del);
extern void fn_1_2372C(TREENODE **out, TREE *m, s32 *key);
extern void fn_1_237C4(TREENODE **out, TREE *m, s32 *key);
extern void fn_1_23CC8(TREENODE **out, TREE *m, TREEPAIR *pair);
extern void fn_1_2932C(M753MODELREC *thisP, f32 speed, u8 inFrames);
extern M753MOTMDL *fn_1_297BC(M753MOTMDL *thisP, s32 volatile file);
extern M753MOTMDL *fn_1_2994C(M753MOTMDL *thisP, s16 del);
extern void fn_1_299D8(M753MOTMDL *thisP, u32 key);
extern void fn_1_29A74(M753MOTMDL *thisP, s32 *files, s32 n);
extern void fn_1_29B38(M753MOTMDL *thisP, u32 volatile key, u32 attr);
extern void fn_1_29C2C(M753MOTMDL *thisP, s32 volatile file, f32 volatile shift, f32 volatile start, u32 volatile attr);
extern void fn_1_29D40(M753MOTMDL *thisP, u32 volatile key);
typedef struct M751IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M751INTVEC;

typedef struct M751ModelRec_s {
    /* 0x00 */ s16 model;
} M751MODELREC;

typedef struct M751MotMdl_s {
    /* 0x00 */ M751MODELREC rec;
    /* 0x04 */ M751INTVEC motions;
} M751MOTMDL;

void fn_1_29DB8(M751MOTMDL *thisP, u32 volatile key, u32 attr);
extern s32 fn_1_29EC4(M753MOTMDL *volatile thisP);
extern s16 fn_1_29F1C(M753MOTMDL *c, u32 volatile key);
extern void *lbl_1_data_130[];
extern void *lbl_1_data_2DC[];
extern u8 lbl_1_data_35C[];
extern void *lbl_1_data_34C[];
struct M753WaterFx_s;
extern void fn_1_638C(struct M753WaterFx_s *thisP, HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat);
extern void *lbl_1_data_91C[];
extern void fn_1_11AA0(M753FX *thisP, Mtx mtx);
extern void fn_1_125B4(struct M753FxObj_s *thisP, Mtx mtx);
extern void fn_1_12E6C(M753RIPPLE *thisP, Mtx cam);
extern void *lbl_1_data_988[];
extern void *lbl_1_data_978[];
struct M753Wave_s;
extern void fn_1_13E64(struct M753Wave_s *thisP, Mtx cam);
extern void *lbl_1_data_968[];
extern void fn_1_1475C(M753FX *thisP, Mtx mtx);
struct M753Shadow_s;
extern void fn_1_14EA8(struct M753Shadow_s *thisP, Mtx cam);
extern void *lbl_1_data_958[];
extern s32 lbl_1_bss_140;
extern s8 lbl_1_bss_144;
extern char lbl_1_data_B15[];
extern char lbl_1_data_B00[];
extern char lbl_1_data_B4C[];
extern f64 lbl_1_rodata_D60;
extern void *lbl_1_data_C48[];
extern void ObjectSetup(void);
extern void fn_1_2AC(M753GAME *thisP);
extern M753MAZE *fn_1_1D2C(M753MAZE *thisP, s16 del);
typedef struct M784IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M784INTVEC;

s32 fn_1_21C0(M753MAZE *thisP, s32 i);
extern void fn_1_77E0(M753PCTRL *thisP);
extern void fn_1_78EC(M753HUMANCTRL *thisP, M753PADIN *out);
extern M753PCTRL *fn_1_8BE0(M753PCTRL *thisP, s16 del);
extern M753HUMANCTRL *fn_1_8C48(M753HUMANCTRL *thisP, s16 del);
extern int fn_1_BD7C(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b);
extern u16 *fn_1_C018(M753S16VEC *thisP, u32 idx);
extern void fn_1_C090(M753S16VEC *v, u16 *pos, u32 n, u16 *val);
extern void *fn_1_C4BC(M753LIST *thisP, s16 del);
extern void *fn_1_C554(M753LIST *thisP, s16 del);
extern M753MODELREC **fn_1_C5E4(M753MODELREC **thisP, s16 del);
extern void *fn_1_C660(M753LIST *thisP, s16 del);
extern void fn_1_C6E8(M753LISTNODE **out, M753LIST *list, M753LISTNODE **first, M753LISTNODE **last);
extern void fn_1_C7C4(M753LIST *list);
extern void *fn_1_1A4A4(s32 size);
extern M753VPAD *fn_1_1AC48(M753VPAD *o, u16 camBit, f32 v);
extern void *fn_1_1ACDC(void *self, s16 del);
extern void fn_1_1AD28(M753VPAD *o, f32 angle);
extern void fn_1_1AD90(M753VPAD *o, u32 btn);
extern void fn_1_1ADA0(M753VPAD *o, u32 btn);
extern void fn_1_1ADB0(M753VPAD *o);
extern void fn_1_1ADC0(M753VPAD *o);
extern void fn_1_1ADD0(M753VPAD *o);
extern void fn_1_1ADE0(M753VPAD *o, Vec *dir, f32 speed);
extern void fn_1_1B010(M753VPAD *o, MGPLAYER *player);
extern void fn_1_1B1AC(M753VPAD *o);
extern void fn_1_1B1F8(M753WRAP *w, f32 t);
extern f32 fn_1_1B234(M753WRAP *w, f32 d);
extern void fn_1_1B270(M753WRAP *w, f32 target, f64 rate);
extern f32 fn_1_1B2E4(M753WRAP *w, f32 t);
extern f32 fn_1_1B380(M753WRAP *w);
extern M753WRAP *fn_1_1B388(M753WRAP *r, f32 a, f32 b, f32 v);
extern f32 fn_1_1B4EC(M753WRAP *w, f32 a, f32 b);
extern u32 fn_1_2A9F0(M753MT *r);
extern f32 fn_1_2AED8(M753MT *r);
extern f32 fn_1_2B09C(M753MT *r);
extern M753GAME *fn_1_0(M753GAME *thisP);
extern f32 lbl_1_rodata_20;
extern f32 lbl_1_rodata_24;
extern f32 lbl_1_rodata_28;
extern s32 ThreadResume(void *thread, s32 arg);
extern u8 lbl_1_data_184[]; /* maze state vtable */
extern s32 *fn_1_2294(M753INTVEC *thisP, u32 idx);
extern M753PCTRLVTBL lbl_1_data_594; /* controller base */
extern M753PCTRLVTBL lbl_1_data_580; /* human controller */
struct M753ComB_s;
extern void fn_1_7E9C(struct M753ComB_s *thisP, M753MSG *msg);
extern void fn_1_BDF0(M753PLAYERB *thisP);
extern char lbl_1_data_776[];
extern void *memmove(void *dst, const void *src, u32 n);
extern void *memcpy(void *dst, const void *src, u32 n);
extern char lbl_1_data_793[];
extern s32 lbl_1_rodata_B10;
extern const Vec lbl_1_rodata_B5C; /* {0, 0, 0} */
extern const f32 lbl_1_rodata_B68; /* 0.5f */
extern const f32 lbl_1_rodata_B58; /* 0.0f */
extern u32 lbl_1_rodata_F10[2];

static u32 H_VecAllocMax(void)
{
    return M753_VEC_MAX;
}

static u32 H_VecMaxSize2(M753INTVEC *vec)
{
    return H_VecAllocMax();
}

static u32 H_VecMaxSize(M753INTVEC *vec)
{
    return H_VecMaxSize2(vec);
}

static u32 H_VecCapacity(M753INTVEC *vec)
{
    return vec->unk0;
}

static s32 *H_VecEnd(M753INTVEC *vec)
{
    s32 **p = &vec->data;

    return *p + vec->count;
}

static s32 *H_VecCopyBackward(s32 *first, s32 *last, s32 *result)
{
    while (last > first) {
        last--;
        result--;
        *result = *last;
    }
    return result;
}

static void H_VecFill(s32 *dst, s32 n, s32 *val)
{
    while (n != 0) {
        *dst = *val;
        dst++;
        n--;
    }
}

static GAMESHELL *H_ShellGet(void)
{
    return ShellInst;
}

#pragma dont_inline off
static f32 H_M753_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M753SNDVIEW *view)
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

static SPRNODE **H_SprRoot(SPRCACHE *m)
{
    return &m->root;
}

static SPRPAIR *H_SprDeref(SPRITER *it)
{
    return &it->n->pair;
}

static u8 H_SprLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}

static SPRNODE *H_SprParentOf(SPRNODE *n)
{
    return (SPRNODE *)(n->parent & ~1);
}

static u8 H_SprIsRed(SPRNODE *n)
{
    return (n->parent & 1) != 0;
}

#pragma dont_inline on
static void *H_OpNew(u32 size)
{
    void *p;

    if (lbl_1_bss_150 == 0) {
        fn_1_1A528();
    }
    p = fn_1_1AB88(lbl_1_bss_150, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_AD8, lbl_1_data_AE4, 0x20);
    return p;
}

#pragma dont_inline off
static f32 H_M753_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}

static f32 H_M753_Min2(f32 a, f32 b)
{
    return H_M753_Min1(a, b);
}

static f32 H_M753_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}

static f32 H_M753_Max2(f32 a, f32 b)
{
    return H_M753_Max1(a, b);
}

static f32 H_M753_Clamp01(f32 x)
{
    if (x < 0.0f) {
        return 0.0f;
    }
    if (x > 1.0f) {
        return 1.0f;
    }
    return x;
}

static Vec *H_M753_VecDtor(Vec *x)
{
    return x;
}

static void H_M753_BlendLook(M753LOOK *out, M753POSE *a, M753POSE *b, f32 t)
{
    Vec s1;
    Vec s2;
    Vec p;
    Quaternion q;
    Mtx m;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_CBC - t);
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

static M753MOTENT *H_M753_MotDtor(M753MOTENT *x)
{
    return x;
}

static EVNODE **H_EvRoot(EVMAP *m)
{
    return &m->root;
}

static FNNODE **H_FnRoot(FNSET *s)
{
    return &s->root;
}

static u8 H_EvLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 H_FnLessR(u8 *self, M753FUNCTOR **a, M753FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}

static M753QENT *H_M753_QEntDtor(M753QENT *x)
{
    return x;
}

static u8 H_QEntGt(M753QENT *a, M753QENT *b)
{
    u32 r = a->time > b->time;

    return r;
}

static REGNODE **H_RegRoot(REGMAP *m)
{
    return &m->root;
}

static u8 H_RegLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}

static u8 H_RegLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}

#pragma dont_inline reset
static REGNODE *H_fn_1_1CDD8(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair)
{
    REGNODE *n;
    REGNODE *n2;
    REGNODE *n3;
    s32 maxn = -1;

    if ((u32)m->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_CE7);
        fn_800F6464();
    }
    n = H_OpNew(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_CCD);
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        REGPAIR *volatile dst = &n3->pair;

        if (dst != 0) {
            REGPAIR *d2 = dst;

            d2->key = pair->key;
            d2->val = pair->val;
        }
    }
    n3->right = NULL;
    n3->left = NULL;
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

        fn_1_19E44((SPRNODE *)n3, (SPRNODE *)*rp);
    }
    if (upd != 0) {
        REGNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

static u8 H_LnEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
}

static TREENODE **H2_TRoot(TREE *m)
{
    return &m->root;
}

static u8 H2_TLess(u8 *volatile self, s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 H2_MapLess(u8 *self, s32 *a, s32 *b)
{
    u8 *volatile s = self;

    return *a < *b;
}

static void H2_fn_1_15C00(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M753SNDVIEW *v;
    s32 i;

    v = lbl_1_data_9D0;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}

#pragma dont_inline off
static u16 *H3_S16V_Begin(M753S16VEC *v)
{
    u16 **p = &v->data;

    return *p;
}

static inline M753MAZE *H3_MazeGet1(void)
{
    return lbl_1_bss_1C;
}

#pragma dont_inline reset
extern void *fn_1_2C4D4(void *thread, s16 del);
M753GAME *fn_1_11C(M753GAME *thisP, s16 del)
{
    u8 *holder;

    if (thisP != 0) {
        thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_54;
        *(void **)thisP->thread = lbl_1_data_54 + 0x18;
        thisP->broadcasterVtbl = lbl_1_data_54 + 0x28;
        if (&thisP->broadcasterData != 0) {
            holder = thisP->broadcasterData;
            if (holder != 0) {
                fn_1_9284((M753GAMEDATA *)&((M753WORLD *)holder)->res, -1);
                fn_1_241A4(((M753WORLD *)holder)->registry, -1);
                fn_1_1E3C0(holder, -1);
                OpDelete(holder);
            }
        }
        fn_1_1EA34(&thisP->broadcasterVtbl, 0);
        fn_1_2C4D4(thisP->thread, 0);
        GameShell_dtor(&thisP->shell, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
void fn_1_2AC(M753GAME *thisP)
{
    ThreadResume(thisP->thread, 0);
    EngineUpdateA();
    EngineUpdateB();
    MgActorExec();
}

#pragma dont_inline reset
void fn_1_74C(void)
{
}

u8 **fn_1_770(u8 **thisP, s16 del)
{
    u8 *holder;

    if (thisP != 0) {
        holder = *thisP;
        if (holder != 0) {
            fn_1_9284((M753GAMEDATA *)&((M753WORLD *)holder)->res, -1);
            fn_1_241A4(((M753WORLD *)holder)->registry, -1);
            fn_1_1E3C0(holder, -1);
            OpDelete(holder);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
f32 SecToFramesF32(f32 sec)
{
    return 60.0f * sec;
}

s32 SecToFrames(s32 sec)
{
    return sec * 60;
}

#pragma dont_inline reset
asm void fn_1_9CC(void)
{
    nofralloc
    subi r3, r3, 0x30
    b Game_Run
}

asm void fn_1_9D4(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_11C
}

asm void fn_1_9DC(void)
{
    nofralloc
    subi r3, r3, 0x368
    b fn_1_750
}

asm void fn_1_9E4(void)
{
    nofralloc
    subi r3, r3, 0x368
    b fn_1_11C
}

f32 fn_1_9EC(f32 a, f32 b, f32 t)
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

f32 fn_1_AF0(Vec *v)
{
    return 180.0 * atan2(v->x, v->z) / 3.141592653589793;
}

void fn_1_E74(M753STARTER *thisP, u32 mot, u8 loop, f32 start, f32 shift)
{
    if (thisP->mot != mot) {
        fn_1_29C2C((M753MOTMDL *)(&thisP->mdl), mot, shift, start, !loop ? 0 : 0x40000001);
        thisP->mot = mot;
    }
}

void fn_1_1224(void)
{
}

#pragma dont_inline on
void fn_1_17F0(M753LISTENER *reg, M753BOUND *src, s32 key)
{
    M753FUNCTOR *o = OpNew(sizeof(M753FUNCTOR));

    if (o != 0) {
        M753FUNCTOR *a = o;
        M753FUNCTOR *b;

        a->vtbl = &lbl_1_data_140;
        a->vtbl = lbl_1_data_130;
        *(M753DELEGATE *)&a->bound.mfn = *(M753DELEGATE *)&src->mfn;
        a->bound.obj = src->obj;
        b = a;
        o = b;
    }
    fn_1_23450(reg, o, key);
}

void *fn_1_18A0(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_140;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M753VTBLOBJ *fn_1_18F8(M753VTBLOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_130;
        if (thisP != 0) {
            thisP->vtbl = &lbl_1_data_140;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_1964(register void *this0, register s32 *a1)
{
    register void *thisP = this0;
    s32 *arg = a1;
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
M753INTVEC *fn_1_1C0C(M753INTVEC *thisP, s16 del)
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

M753INTVEC *fn_1_1CA0(M753INTVEC *thisP, s16 del)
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

M753MAZE *fn_1_1D2C(M753MAZE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_184;
        if (&thisP->players != 0) {
            if (&thisP->players != 0) {
                if (&thisP->players != 0) {
                    s32 *const *p = &thisP->players.data;

                    if (*p != 0) {
                        s32 **q = &thisP->players.data;
                        s32 *d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        if (&thisP->players != 0) {
            lbl_1_bss_1C = NULL;
        }
        fn_1_24028(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M753INTVEC *fn_1_1FC4(M753INTVEC *thisP, s16 del)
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

M753INTVEC *fn_1_2058(M753INTVEC *thisP, s16 del)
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
s32 fn_1_21C0(M753MAZE *thisP, s32 i)
{
    s32 *p = (s32 *)fn_1_2294((M753INTVEC *)((M784INTVEC *)(((u8 *)thisP) + 0x10)), i);

    return *p;
}
#pragma dont_inline on

#pragma dont_inline reset
#pragma dont_inline on
void fn_1_2204(void)
{
}
#pragma dont_inline reset


#pragma dont_inline on
void fn_1_2208(void)
{
}
#pragma dont_inline reset


#pragma dont_inline on
void fn_1_220C(void)
{
}
#pragma dont_inline reset


#pragma dont_inline on
M753INTVEC *fn_1_2210(M753INTVEC *thisP, s16 del)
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


void VecInsert(M753INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val)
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
    M753INTVEC *volatile av;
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
        M753INTVEC *volatile vt = vec;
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
        M753INTVEC *volatile cv = vec;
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
        M753INTVEC *volatile ca = vec;
        M753INTVEC *volatile cb;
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
        M753INTVEC *volatile av0 = vec;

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
        M753INTVEC *volatile cp = vec;

        cp->unk0 = cap;
    }
}

#pragma dont_inline on
M753VIEW *fn_1_2818(M753VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_1C = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset


#pragma dont_inline on
f32 fn_1_2874(f32 a, f32 b, f32 t)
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
#pragma dont_inline reset


#pragma dont_inline on
f32 fn_1_2978(Vec *v)
{
    return 180.0 * atan2(v->x, v->z) / 3.141592653589793;
}
#pragma dont_inline reset


#pragma dont_inline off
#undef fn_1_4404
#define fn_1_4404(a0, a1) ((void *)fn_1_4404((void *)(a0), a1))
void *fn_1_2DAC(M753VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_4404(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#undef fn_1_4404


#undef fn_1_4404
#define fn_1_4404(a0, a1) ((void *)fn_1_4404((void *)(a0), a1))
void *fn_1_2E0C(M753VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_4404(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#undef fn_1_4404


#pragma dont_inline reset
#pragma dont_inline on
void fn_1_2F28(void)
{
}
#pragma dont_inline reset


#pragma dont_inline on
Vec fn_1_2F2C(M753SPOTS *thisP, s32 i)
{
    Vec **pd = &thisP->pos.data;
    Vec *p = *pd + i;

    return *p;
}
#pragma dont_inline reset


#pragma dont_inline on
Vec fn_1_2F70(M753SPOTS *thisP, s32 i)
{
    Vec **pd = &thisP->rot.data;
    Vec *p = *pd + i;

    return *p;
}
#pragma dont_inline reset


#pragma dont_inline on
void fn_1_3680(void)
{
}
#pragma dont_inline reset


#pragma dont_inline on
M753VIEW *fn_1_3CFC(M753VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_78 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset


#pragma dont_inline on
void fn_1_3D58(M753LISTENER *reg, M753BOUND *src, s32 key)
{
    M753FUNCTOR *o = OpNew(sizeof(M753FUNCTOR));

    if (o != 0) {
        M753FUNCTOR *a = o;
        M753FUNCTOR *b;

        a->vtbl = &lbl_1_data_140;
        a->vtbl = lbl_1_data_2DC;
        *(M753DELEGATE *)&a->bound.mfn = *(M753DELEGATE *)&src->mfn;
        a->bound.obj = src->obj;
        b = a;
        o = b;
    }
    fn_1_23450(reg, o, key);
}

void fn_1_3E08(register void *this0, register s32 *a1)
{
    register void *thisP = this0;
    s32 *arg = a1;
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
void fn_1_3E54(M753VECVEC *v, Vec *pos, u32 n, Vec *volatile val) // MATCH HACK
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
    M753VECVEC *volatile owner;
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
    M753VECVEC *volatile v64;
    u32 volatile m60;
    u32 volatile m5c;
    u32 volatile m58;
    M753VECVEC *volatile v54;
    u32 volatile cap50;
    Vec **volatile p4c;
    Vec *volatile p48;
    Vec *volatile a44;
    Vec *volatile a40;
    Vec *volatile a3c;
    M753VECVEC *volatile o38;
    M753VECVEC *volatile v34;
    M753VECVEC *volatile v30;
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
        if ((M753VECVEC *)&tmp != v) {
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
        fn_1_44FC((M753VEC *)&tmp);
        if (tmp.data != 0) {
            d78 = tmp.data;
            OpDelete(d78);
        }
    }
}

#pragma dont_inline on
M753VEC *fn_1_4404(M753VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_44FC(v);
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

M753VTBLOBJ *fn_1_4490(M753VTBLOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_2DC;
        if (thisP != 0) {
            thisP->vtbl = &lbl_1_data_140;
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
namespace __fn_1_44FC {
extern "C" void fn_1_44FC(__vector<__vec3> *self)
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

extern void *fn_1_1E2EC(void *obj);
extern void *fn_1_24094(M753REG *thisP);
extern M753GAME *fn_1_2C458(void *thread, s32 stack);
extern GAMESHELL *fn_1_26FC8(GAMESHELL *thisP);
extern M753INTVEC *fn_1_8E98(M753INTVEC *thisP);

static void H_IntVecInit(M753INTVEC *v)
{
    M753INTVEC *p = v;

    p->unk0 = 0;
    p->count = 0;
    p->data = 0;
}

static ANIMDATA *H_AnimLoad(s32 id)
{
    return HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, 2));
}

static inline s32 **H_VecData(M753INTVEC *v)
{
    return &v->data;
}

static inline s32 *H_VecEnd2(M753INTVEC *v)
{
    return *H_VecData(v) + v->count;
}

static void H_VecPush2(M753INTVEC *v, s32 val)
{
    VecInsert(v, H_VecEnd2(v), 1, &val);
}

/* The animation as the vector's element type. */
static inline ANIMDATA *H_AnimPtr(ANIMDATA *a)
{
    return a;
}

static inline s32 H_AnimKey(ANIMDATA *a)
{
    return (s32)H_AnimPtr(a);
}

static void H_AnimPush(M753INTVEC *v, ANIMDATA *a)
{
    H_VecPush2(v, H_AnimKey(a));
}

/* Stage data holder: three vectors (the first holds the three sprite animations 0x830017..0x830019). */
#pragma dont_inline off
M753INTVEC *fn_1_8E98(M753INTVEC *thisP)
{
    lbl_1_bss_28 = thisP;
    {
        M753INTVEC *a = thisP;

        H_IntVecInit(a);
    }
    {
        M753INTVEC *b = thisP + 1;

        H_IntVecInit(b);
    }
    {
        M753INTVEC *c = thisP + 2;

        H_IntVecInit(c);
    }
    H_AnimPush(thisP, HuSprAnimRead(HuDataSelHeapReadNum(0x830017, 0x10000000, 2)));
    H_AnimPush(thisP, HuSprAnimRead(HuDataSelHeapReadNum(0x830018, 0x10000000, 2)));
    H_AnimPush(thisP, HuSprAnimRead(HuDataSelHeapReadNum(0x830019, 0x10000000, 2)));
    return thisP;
}
#pragma dont_inline on

/* M753GAME constructor: shell base, game thread, event broadcaster, game data holder (0x58 bytes). */
M753GAME *fn_1_0(M753GAME *thisP)
{
    u8 *h;
    u8 *holder;
    u8 *w;
    u8 *t;

    GameShell_ctor(&thisP->shell);
    fn_1_2C458(thisP->thread, 0x8000);
    fn_1_1EA18(&thisP->broadcasterVtbl);
    thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_54;
    *(void **)thisP->thread = lbl_1_data_54 + 0x18;
    thisP->broadcasterVtbl = lbl_1_data_54 + 0x28;
    thisP->broadcasterFlag = 0;
    holder = OpNew(0x58);
    if (holder != 0) {
        h = holder;
        fn_1_1E2EC(h);
        fn_1_24094((M753REG *)(h + 4));
        fn_1_8E98((M753INTVEC *)(h + 0x34));
        {
            t = h;
            holder = t;
        }
    }
    {
        w = holder;
        thisP->broadcasterData = w;
    }
    thisP->winnerEnt = -1;
    fn_1_1EB20(&thisP->broadcasterVtbl, 0);
    fn_1_167A0(1, 0x30, 0x50, lbl_1_rodata_20);
    fn_1_16770(0x68, 0x7F, lbl_1_rodata_24, lbl_1_rodata_28);
    return thisP;
}

#pragma dont_inline off
#pragma dont_inline on
void ObjectSetup(void)
{
    M753GAME *game = OpNew(0x378);
    GAMESHELL *shell;

    if (game != 0) {
        game = fn_1_0(game);
    }
    shell = &game->shell;
    GameShell_StartActor(shell);
}

#pragma dont_inline reset
ANIMDATA *fn_1_4784(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    return anim;
}

M753INTVEC *fn_1_4CB8(M753INTVEC *thisP, s16 del)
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

M753INTVEC *fn_1_4D4C(M753INTVEC *thisP, s16 del)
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

void fn_1_4F94(void)
{
}

void fn_1_4F98(void)
{
}

void fn_1_513C(void)
{
}

M753INTVEC *fn_1_5A84(M753INTVEC *thisP, s16 del)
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

M753INTVEC *fn_1_5B18(M753INTVEC *thisP, s16 del)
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

#undef fn_1_26534
#define fn_1_26534(a0, a1) fn_1_26534((void *)(a0), a1)
M753GRAB *fn_1_5BA4(M753GRAB *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_35C;
        thisP->hook.vtbl = (void **)(lbl_1_data_35C + 0x10);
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
            thisP->obj.vtbl = (void **)lbl_1_data_380;
            thisP->hook.vtbl = (void **)(lbl_1_data_380 + 0x10);
            fn_1_26534(&thisP->hook, 0);
            fn_1_24028(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#undef fn_1_26534


void fn_1_5D00(void)
{
}

#pragma dont_inline off
M753MODELREC *fn_1_60B4(M753MODELREC *r, s16 del)
{
    if (r != 0) {
        if (r != 0) {
            fn_1_28080((M753MODELREC *)r, -1);
        }
        if (del > 0) {
            OpDelete(r);
        }
    }
    return r;
}

#pragma dont_inline reset
#undef fn_1_28080
#define fn_1_28080(a0, a1) fn_1_28080((void *)(a0), a1)
M753RIPPLE *fn_1_6114(M753RIPPLE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_34C;
        if (&thisP->rec != 0) {
            if (&thisP->rec != 0) {
                fn_1_28080(&thisP->rec, -1);
            }
        }
        fn_1_24028(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#undef fn_1_28080


void fn_1_619C(void *thisP, s32 model, f32 r, f32 g, f32 b)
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

void fn_1_634C(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat)
{
    fn_1_638C(drawObj->model->hookData, drawObj, mat);
}

M753INTVEC *fn_1_6774(M753INTVEC *thisP, s16 del)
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

asm void fn_1_6A44(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_5140
}

asm void fn_1_6A4C(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_4DD8
}

asm void fn_1_6A54(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_6AC8
}

asm void fn_1_6A5C(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_5D04
}

asm void fn_1_6A64(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_5BA4
}

M753VIEW *fn_1_6A6C(M753VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_A0 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M753MARK *fn_1_6AC8(M753MARK *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_380;
        thisP->vtbl14 = lbl_1_data_380 + 0x10;
        fn_1_26534((struct M753Hook_s *)thisP->sub10, 0);
        fn_1_24028(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

ANIMDATA *fn_1_6B48(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    HuSprAnimLock(anim);
    return anim;
}

void fn_1_6ED4(void)
{
}

void fn_1_6ED8(void)
{
}

void fn_1_7280(void)
{
}

M753VIEW *fn_1_74C8(M753VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_48 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

asm void fn_1_77D0(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_7310
}

asm void fn_1_77D8(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_6DE0
}

#pragma dont_inline on
#pragma cplusplus on
/* C++ view of M753PCTRL: update() (vtable 0xC) is its second virtual. */
class M753PCtrlV {
public:
    virtual ~M753PCtrlV() = 0;
    virtual void update(M753PADIN *in) = 0;
};

extern "C" void fn_1_77E0(M753PCTRL *ctrl)
{
    ctrl->in.x = 0.0f;
    ctrl->in.y = 0.0f;
    ctrl->in.len = 0.0f;
    ((M753PCtrlV *)ctrl)->update(&ctrl->in);
}
#pragma cplusplus reset

#pragma dont_inline reset
void fn_1_78EC(M753HUMANCTRL *thisP, M753PADIN *out)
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

void fn_1_7CD8(M753MARK *thisP)
{
    fn_1_7D2C((struct M753ComB_s *)thisP);
}

void fn_1_7DC0(void)
{
}

void fn_1_7E90(void)
{
}

void fn_1_7E94(void)
{
}

void fn_1_7E98(void)
{
}

M753PCTRL *fn_1_8BE0(M753PCTRL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = &lbl_1_data_594;
        fn_1_1ACDC(&thisP->vpad, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_8C44(void)
{
}

M753HUMANCTRL *fn_1_8C48(M753HUMANCTRL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = &lbl_1_data_580;
        if (thisP != 0) {
            thisP->base.vtbl = &lbl_1_data_594;
            fn_1_1ACDC(&thisP->base.vpad, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
asm void fn_1_8E44(void)
{
    nofralloc
    subi r3, r3, 0x48
    b fn_1_7E9C
}

asm void fn_1_8E4C(void)
{
    nofralloc
    subi r3, r3, 0x48
    b fn_1_8B4C
}

#pragma dont_inline reset
ANIMDATA *fn_1_8E54(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    return anim;
}

M753INTVEC *fn_1_9044(M753INTVEC *thisP, s16 del)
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

M753INTVEC *fn_1_90D8(M753INTVEC *thisP, s16 del)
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

M753INTVEC *fn_1_9164(M753INTVEC *thisP, s16 del)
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

M753INTVEC *fn_1_91F8(M753INTVEC *thisP, s16 del)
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
void Game_InitD(void *data)
{
    void *obj = OpNew(0xC);

    if (obj != 0) {
        obj = fn_1_CBE8(obj);
    }
}

#pragma dont_inline reset
M753VIEW *fn_1_9B2C(M753VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_28 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_AF6C(void)
{
}

#pragma dont_inline on
int fn_1_BD7C(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b)
{
    M753MAZE *maze;
    M753PLAYER *player;
    M753MAZE *m1;
    M753MAZE *m2;

    if (b->type != 0) {
        return 0;
    }
    m1 = lbl_1_bss_1C;
    m2 = m1;
    maze = m2;
    player = (M753PLAYER *)fn_1_21C0(maze, b->paramB);
    fn_1_BDF0((M753PLAYERB *)player);
    return 1;
}

#pragma dont_inline reset
M753INTVEC *fn_1_BE74(M753INTVEC *thisP, s16 del)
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

M753INTVEC *fn_1_BF08(M753INTVEC *thisP, s16 del)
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

M753INTVEC *fn_1_BF94(M753INTVEC *thisP, s16 del)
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

/* vector<u16>::at. Defined after its callers in the original (address order). */
#pragma dont_inline on
u16 *fn_1_C018(M753S16VEC *thisP, u32 idx)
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
#pragma dont_inline reset

#pragma cplusplus on
namespace std {
namespace __fn_1_C090 {
extern "C" char lbl_1_data_793[];
extern "C" char lbl_1_data_776[];
extern "C" void fn_1_C090(__vector<u16, lbl_1_data_793> *self, u16 *position, u32 count, const u16 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_776);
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

#pragma cplusplus on
class M753CtrlV {
public:
    virtual ~M753CtrlV();
};
#pragma cplusplus reset

#pragma auto_inline off

#pragma cplusplus on
extern "C" M753CTRLHOLDER *fn_1_C440(M753CTRLHOLDER *self, s16 del)
{
    if (self != 0) {
        delete (M753CtrlV *)self->ctrl;
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus off

#pragma auto_inline reset

void *fn_1_C4BC(M753LIST *thisP, s16 del)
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

                fn_1_C6E8(&out, thisP, pb, pe);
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
namespace __fn_1_C554 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
extern "C" __list_iterator fn_1_C6E8(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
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
    void clear() { fn_1_C6E8(this, tail().next, end()); }
};
extern "C" __list_iterator fn_1_C6E8(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
extern "C" __pointer_list *fn_1_C554(__pointer_list *self, s16 mode)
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

#undef M753_MDLPTR_DEL
#define M753_MDLPTR_DEL(p) \
    do { \
        M753MODELREC *del_ = (p); \
        if (del_ != 0) { \
            if (del_ != 0) { \
                fn_1_28080(del_, -1); \
            } \
            OpDelete(del_); \
        } \
    } while (0)
#undef fn_1_28080
#define fn_1_28080(a0, a1) fn_1_28080((void *)(a0), a1)
M753MODELREC **fn_1_C5E4(M753MODELREC **thisP, s16 del)
{
    if (thisP != 0) {
        M753_MDLPTR_DEL(*thisP);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#undef M753_MDLPTR_DEL
#undef fn_1_28080


#pragma cplusplus on
namespace std {
namespace __fn_1_C660 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
extern "C" __list_iterator fn_1_C6E8(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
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
    void clear() { fn_1_C6E8(this, tail().next, end()); }
};
extern "C" __list_iterator fn_1_C6E8(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
extern "C" __pointer_list *fn_1_C660(__pointer_list *self, s16 mode)
{
    if (self) {
        fn_1_C6E8(self, self->tail().next, self->end());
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

#pragma cplusplus on
namespace std {
namespace __fn_1_C6E8 {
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
extern "C" __list_iterator fn_1_C6E8(__pointer_list *self, __list_iterator first, __list_iterator last)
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


void fn_1_C7C4(M753LIST *list)
{
    M753LISTNODE *node;
    M753LISTNODE *self;

    list->count = 0;
    node = &list->head;
    self = node;
    self->next = self;
    self->prev = self;
}

void fn_1_CB90(void)
{
}

asm void fn_1_CB94(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_A6F8
}

asm void fn_1_CB9C(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_A084
}

ANIMDATA *fn_1_CBA4(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    return anim;
}

M753VIEW *fn_1_CDC0(M753VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_24 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

f32 fn_1_CF70(f32 a, f32 b, f32 t)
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

f32 fn_1_D074(Vec *v)
{
    return 180.0 * atan2(v->x, v->z) / 3.141592653589793;
}

#pragma dont_inline off
#undef fn_1_11144
#define fn_1_11144(a0, a1) ((void *)fn_1_11144((void *)(a0), a1))
void *fn_1_D498(M753VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_11144(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#undef fn_1_11144


#undef fn_1_11144
#define fn_1_11144(a0, a1) ((void *)fn_1_11144((void *)(a0), a1))
void *fn_1_D4F8(M753VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_11144(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#undef fn_1_11144


#pragma dont_inline reset
M753INTVEC *fn_1_D550(M753INTVEC *thisP, s16 del)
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

M753INTVEC *fn_1_D5E4(M753INTVEC *thisP, s16 del)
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

void fn_1_D790(void)
{
}

void fn_1_EF94(void)
{
}

#pragma dont_inline on
M753VEC *fn_1_11144(M753VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_1123C(v);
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

M753VTBLOBJ *fn_1_111D0(M753VTBLOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_91C;
        if (thisP != 0) {
            thisP->vtbl = &lbl_1_data_140;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline reset
M753VIEW *fn_1_113EC(M753VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_64 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* ===== Obstacle step (placed before the helpers it must call out of line) ===== */
extern f32 lbl_1_rodata_8CC;
extern f32 lbl_1_rodata_934;
extern f32 lbl_1_rodata_8E8;
extern f32 lbl_1_rodata_8C8;
extern f32 lbl_1_rodata_920;
extern f32 lbl_1_rodata_900;
extern f32 lbl_1_rodata_8AC;
extern f32 lbl_1_rodata_92C;
extern f32 lbl_1_rodata_880;
extern f32 lbl_1_rodata_884;
extern f32 lbl_1_rodata_888;
extern f32 lbl_1_rodata_950;
extern f32 lbl_1_rodata_8D8;
extern f32 lbl_1_rodata_8DC;
extern f32 lbl_1_rodata_974;
extern f32 lbl_1_rodata_978;
extern f32 lbl_1_rodata_968;
extern f32 lbl_1_rodata_96C;
extern f32 lbl_1_rodata_970;
extern f64 lbl_1_rodata_878;
extern f64 lbl_1_rodata_890;
extern f64 lbl_1_rodata_898;
extern f64 lbl_1_rodata_948;
extern f64 lbl_1_rodata_958;
extern f64 lbl_1_rodata_960;
extern s32 lbl_1_data_87C[];
extern M753DELEGATE lbl_1_data_888;
extern void *lbl_1_bss_64;
extern void *lbl_1_bss_A0;
extern void *lbl_1_bss_28;
extern Vec fn_1_993C(u8 *thisP, s32 i);
extern f32 fn_1_9980(u8 *thisP, s32 i);
extern void *fn_1_99BC(u8 *thisP);
extern void fn_1_14E08(u8 *thisP, s32 v);
extern void fn_1_14E00(u8 *thisP, f32 v);
extern void fn_1_120E8(u8 *thisP, f32 v);
extern void fn_1_13D50(u8 *thisP, f32 *a, f32 *b, f32 v);
extern u8 fn_1_531C(struct M753Course5194_s *course, Vec *pos, f32 radius, Vec *out, u8 flag);
/* One 0x1C byte record per obstacle (lane factor and start position). */
typedef struct M753ObstInfo_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ f32 unk4;
    /* 0x08 */ f32 unk8;
    /* 0x0C */ s32 idx;
    /* 0x10 */ Vec pos;
} M753OBSTINFO;

/* Obstacle (engine type 2, vtable data_8C4, size 0xE0): a model copy with a shadow, six wave rings and two effects.
 * Only one obstacle at a time is the active one (fn_1_E964). */
typedef struct M753Obst_s {
    /* 0x00 */ M753OBJ obj;
    /* 0x10 */ M753MOTMDL mdl;
    /* 0x20 */ Vec pos;
    /* 0x2C */ Vec rot;
    /* 0x38 */ Vec v38;
    /* 0x44 */ Vec v44;
    /* 0x50 */ f32 scale;
    /* 0x54 */ s32 mot;
    /* 0x58 */ f32 f58;
    /* 0x5C */ f32 f5c;
    /* 0x60 */ f32 f60;
    /* 0x64 */ M753SHADOW *shadow;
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
    /* 0x8C */ f32 f8C;
    /* 0x90 */ s32 s90;
    /* 0x94 */ f32 f94;
    /* 0x98 */ struct M753Wave_s *ring[6];
    /* 0xB0 */ s32 sB0;
    /* 0xB4 */ f32 fB4;
    /* 0xB8 */ M753FX *fx;
    /* 0xBC */ M753FX *fx2;
    /* 0xC0 */ M753DELEGATE state;
    /* 0xCC */ M753DELEGATE stateNext;
    /* 0xD8 */ M753LISTENER listener;
} M753OBST;

/* Obstacle manager (singleton bss_64, engine type 2, vtable data_8D4): 14 obstacles, 5 of one kind and 9 of the other. */
typedef struct M753ObstSet_s {
    /* 0x00 */ M753OBJ obj;
    /* 0x10 */ M753MODELREC tmpl; /* model 0x830012, template copied by every obstacle */
    /* 0x14 */ M753INTVEC objs;
    /* 0x20 */ M753VEC infos;
} M753OBSTSET;

/* Floating point classification (NaN and infinity checks). */
#define M753_HI(x) (*(int *)&(x))
static s32 M753FpClassify(f32 value)
{
    switch (M753_HI(value) & 0x7F800000) {
        case 0x7F800000:
            if ((M753_HI(value) & 0x007FFFFF) != 0) {
                return 1;
            }
            return 2;
        case 0:
            if ((M753_HI(value) & 0x007FFFFF) != 0) {
                return 5;
            }
            return 3;
    }
    return 4;
}
#define M753_ISNAN(x) (M753FpClassify(x) == 1)
#define M753_ISINF(x) (M753FpClassify(x) == 2)

extern f64 lbl_1_rodata_878;
extern f32 lbl_1_rodata_950;
extern f64 lbl_1_rodata_960;
extern f32 lbl_1_rodata_884;
extern f32 lbl_1_rodata_888;
extern f64 lbl_1_rodata_890;
extern f64 lbl_1_rodata_898;
extern f64 lbl_1_rodata_948;
extern f64 lbl_1_rodata_958;
extern f32 lbl_1_rodata_968;
extern f32 lbl_1_rodata_96C;
extern f32 lbl_1_rodata_970;
extern f32 lbl_1_rodata_974;
extern f32 lbl_1_rodata_978;
extern M753DELEGATE lbl_1_data_888;


extern void fn_1_D8D4(M753OBSTSET *thisP, s32 j);

/* Member getters of the C++ original. */
static inline u8 M753_ObstActive(M753OBST *o)
{
    return o->active;
}

static inline f32 M753_ObstScale(M753OBST *o)
{
    return o->scale;
}

static inline Vec M753_ObstPos(M753OBST *o)
{
    return o->pos;
}

static inline void M753_ObstSetPos(M753OBST *o, Vec *p)
{
    o->pos.x = p->x;
    o->pos.y = p->y;
    o->pos.z = p->z;
}

static inline f32 M753_VecMag(Vec *v)
{
    return PSVECMag(v);
}

static inline void M753_VecScale(Vec *v, f32 s)
{
    PSVECScale(v, v, s);
}

static inline void *M753_ViewInstance(void)
{
    return lbl_1_bss_28;
}

static inline u8 *M753_View(void)
{
    return (u8 *)M753_ViewInstance();
}

static inline s32 **M753_IntVecData(M753INTVEC *v)
{
    return &v->data;
}

static inline s32 *M753_IntVecSlot(M753INTVEC *v, s32 i)
{
    return *M753_IntVecData(v) + i;
}

static inline M753OBST **M753_ObstSlot(M753INTVEC *v, s32 i)
{
    return (M753OBST **)M753_IntVecSlot(v, i);
}

/* Pushes obstacle j out of the static stage spheres (position vector bss_28 + 0x14, radii + 0x20). */
#pragma dont_inline off
void fn_1_DC60(M753OBSTSET *thisP, s32 j)
{
    M753OBST *a;
    s32 i;
    u8 *res;
    s32 n;

    res = M753_View();
    n = (s32)fn_1_99BC(res);
    a = *M753_ObstSlot(&thisP->objs, j);
    if (M753_ObstActive(a) != 0) {
        f32 ra = lbl_1_rodata_8CC * M753_ObstScale(a);
        Vec pa = M753_ObstPos(a);

        for (i = 0; i < n; i++) {
            f32 rb = fn_1_9980(res, i);
            Vec pb = fn_1_993C(res, i);
            Vec A;
            Vec B;
            Vec d;
            f32 dist;
            f32 lim;

            A = pa;
            B = pb;
            PSVECSubtract(&A, &B, &d);
            dist = M753_VecMag(&d);
            lim = ra + rb;
            if (M753_ISNAN(dist) || M753_ISINF(dist)) {
                continue;
            }
            if (dist >= lim) {
                continue;
            }
            M753_VecScale(&d, (lim - dist) / dist);
            PSVECAdd(&d, &pa, &pa);
            M753_ObstSetPos(a, &pa);
        }
    }
}
#pragma dont_inline reset

/* Singleton getters used by the functions below. */
static inline void *M753_CourseInstance(void)
{
    return lbl_1_bss_A0;
}

static inline struct M753Course5194_s *M753_Course(void)
{
    return (struct M753Course5194_s *)M753_CourseInstance();
}

static inline void *M753_ObstSetInst(void)
{
    return lbl_1_bss_64;
}

static inline M753OBSTSET *M753_ObstSetGet(void)
{
    return (M753OBSTSET *)M753_ObstSetInst();
}

/* Declarations for the obstacle constructor. */
struct M753ModelMots_s;
struct M753MotObj_s;
struct M753Wave_s;
extern u8 lbl_1_data_120[];
extern u8 lbl_1_data_284[];
extern u8 lbl_1_data_8C4[];
extern M753DELEGATE lbl_1_data_810;
extern M753DELEGATE lbl_1_data_81C;
extern M753DELEGATE lbl_1_data_828;
extern u32 lbl_1_rodata_8A0[];
extern f32 lbl_1_rodata_8EC;
extern f32 lbl_1_rodata_904;
extern f32 lbl_1_rodata_908;
extern f32 lbl_1_rodata_90C;
extern f32 lbl_1_rodata_910;
extern struct M753ModelMots_s *fn_1_298E0(struct M753ModelMots_s *m, M753MODELREC *src);
extern void fn_1_EC28(struct M753MotObj_s *thisP, u32 mot, u8 loop);
extern M753FX *fn_1_116E0(M753FX *thisP, s32 cam);
extern M753SHADOW *fn_1_14BFC(M753SHADOW *thisP, s32 cam, f32 size, s32 layer);
extern struct M753Wave_s *fn_1_13BDC(struct M753Wave_s *thisP);
extern void fn_1_13DF4(u8 *thisP);
extern M753FX *fn_1_14388(M753FX *thisP);
extern u8 fn_1_E964(M753OBST *thisP);
extern void fn_1_F04C(M753OBST *thisP, s32 type);

/* Listener registration as the C++ original built it (same shape as m751 / m761). */
static inline M753DELEGATE *M753_PtmfSet(M753DELEGATE *dst, M753DELEGATE f)
{
    *dst = f;
    return dst;
}

#define M753_LISTEN3(lst, dlg, self, key, fn) \
    do { \
        M753BOUND b; \
        M753DELEGATE m3; \
        M753DELEGATE m = (dlg); \
        M753BOUND *pb; \
        M753DELEGATE *p3; \
        M753BOUND *pb2; \
        M753BOUND *pb3; \
        M753_PtmfSet(&m3, m); \
        p3 = &m3; \
        *(M753DELEGATE *)&b.mfn = m3; \
        pb = &b; \
        b.obj = (self); \
        pb2 = &b; \
        pb3 = &b; \
        (void)p3; /* MATCH HACK */ \
        (void)pb; \
        (void)pb; \
        (void)pb2; \
        fn((lst), (void *)pb3, (key)); \
    } while (0)

/* Obstacle constructor: copies the template model, builds a shadow, six wave rings and two effects. */
#pragma dont_inline off
M753OBST *fn_1_E420(M753OBST *thisP, M753MODELREC *tmpl, s32 idx, s32 type, s32 parity)
{
    s32 i;

    fn_1_23F4C(thisP, 2);
    fn_1_298E0((struct M753ModelMots_s *)&thisP->mdl, tmpl);
    thisP->obj.vtbl = (void **)lbl_1_data_8C4;
    thisP->mot = -1;
    thisP->idx = idx;
    thisP->active = 0;
    thisP->type = type;
    thisP->s74 = 0;
    thisP->parity = parity;
    thisP->b84 = 0;
    thisP->b85 = 0;
    thisP->s90 = 0;
    fn_1_2327C(&thisP->listener, 0);
    M753_LISTEN3(&thisP->listener, lbl_1_data_810, thisP, 2, fn_1_11448);
    M753_LISTEN3(&thisP->listener, lbl_1_data_81C, thisP, 9, fn_1_11448);
    thisP->pos.x = lbl_1_rodata_880;
    thisP->pos.y = lbl_1_rodata_880;
    thisP->pos.z = lbl_1_rodata_880;
    thisP->rot.x = lbl_1_rodata_880;
    thisP->rot.y = lbl_1_rodata_880;
    thisP->rot.z = lbl_1_rodata_880;
    thisP->v38.x = lbl_1_rodata_880;
    thisP->v38.y = lbl_1_rodata_880;
    thisP->v38.z = lbl_1_rodata_880;
    thisP->v44.x = lbl_1_rodata_880;
    thisP->v44.y = lbl_1_rodata_880;
    thisP->v44.z = lbl_1_rodata_880;
    thisP->scale = lbl_1_rodata_900;
    thisP->f8C = lbl_1_rodata_8CC * thisP->scale;
    fn_1_28100(&thisP->mdl.rec, 1);
    fn_1_28B20(&thisP->mdl.rec);
    fn_1_2845C(&thisP->mdl.rec, 1);
    fn_1_281E8(&thisP->mdl.rec, &thisP->pos);
    fn_1_28278(&thisP->mdl.rec, &thisP->rot);
    fn_1_28494(&thisP->mdl.rec, 1);
    fn_1_29A74(&thisP->mdl, (s32 *)lbl_1_rodata_8A0, 2);
    fn_1_EC28((struct M753MotObj_s *)thisP, 0x830014, 1);
    fn_1_28F7C(&thisP->mdl.rec, fn_1_2B894(lbl_1_rodata_904));
    thisP->f58 = lbl_1_rodata_880;
    thisP->f5c = (f32)thisP->idx;
    thisP->f60 = lbl_1_rodata_880;
    thisP->f78 = lbl_1_rodata_900;
    thisP->f94 = lbl_1_rodata_908;
    {
        M753FX *fx = OpNew(0x20);

        if (fx != 0) {
            fx = fn_1_116E0(fx, 0);
        }
        thisP->fx = fx;
    }
    fn_1_11E98(thisP->fx, &thisP->pos);
    {
        M753SHADOW *sh = OpNew(0x30);

        if (sh != 0) {
            sh = fn_1_14BFC(sh, 1, lbl_1_rodata_8EC, 0);
        }
        thisP->shadow = sh;
    }
    fn_1_14E00((u8 *)thisP->shadow, lbl_1_rodata_880);
    for (i = 0; i < 6; i++) {
        struct M753Wave_s *rp = OpNew(0x44);

        if (rp != 0) {
            rp = fn_1_13BDC(rp);
        }
        thisP->ring[i] = rp;
        fn_1_13DF4((u8 *)thisP->ring[i]);
    }
    thisP->sB0 = 0;
    thisP->fB4 = lbl_1_rodata_880;
    {
        M753FX *fx2 = OpNew(0x20);

        if (fx2 != 0) {
            fx2 = fn_1_14388(fx2);
        }
        thisP->fx2 = fx2;
    }
    if (type == 0) {
        thisP->f88 = lbl_1_rodata_90C;
    } else {
        thisP->f88 = lbl_1_rodata_910;
    }
    fn_1_280C8(&thisP->mdl.rec, 1);
    M753_SET_CB(thisP->state, lbl_1_data_828);
    if (fn_1_E964(thisP) == 0) {
        fn_1_F04C(thisP, thisP->type);
    }
    return thisP;
}
#pragma dont_inline reset

/* Look-at character (vtable data_120, size 0x60): motion model 0x830009 at +0x10 and a blob shadow. */
typedef struct M753Npc_s {
    /* 0x00 */ M753OBJ obj;
    /* 0x10 */ M753MOTMDL mdl;
    /* 0x20 */ Vec pos;
    /* 0x2C */ Vec rot;
    /* 0x38 */ s32 mot;
    /* 0x3C */ f32 t;
    /* 0x40 */ f32 u;
    /* 0x44 */ M753SHADOW *shadow;
    /* 0x48 */ u8 frozen;
    /* 0x49 */ u8 pad49[3];
    /* 0x4C */ M753LISTENER listener;
    /* 0x54 */ M753DELEGATE state;
} M753NPC;

extern M753DELEGATE lbl_1_data_C0;
extern M753DELEGATE lbl_1_data_CC;
extern M753DELEGATE lbl_1_data_D8;
extern u32 lbl_1_rodata_90[];
extern f32 lbl_1_rodata_A8;
extern f32 lbl_1_rodata_C8;
extern f32 lbl_1_rodata_CC;

#pragma dont_inline off
M753NPC *fn_1_B48(M753NPC *thisP, Vec *pos, Vec *rot)
{
    fn_1_23F4C(thisP, 2);
    fn_1_297BC(&thisP->mdl, 0x830009);
    thisP->obj.vtbl = (void **)lbl_1_data_120;
    thisP->pos = *pos;
    thisP->rot = *rot;
    thisP->mot = -1;
    thisP->frozen = 0;
    fn_1_2327C(&thisP->listener, 0);
    M753_LISTEN3(&thisP->listener, lbl_1_data_C0, thisP, 9, fn_1_17F0);
    M753_LISTEN3(&thisP->listener, lbl_1_data_CC, thisP, 10, fn_1_17F0);
    fn_1_280C8(&thisP->mdl.rec, 0x4000);
    fn_1_2845C(&thisP->mdl.rec, 7);
    fn_1_281E8(&thisP->mdl.rec, &thisP->pos);
    fn_1_28278(&thisP->mdl.rec, &thisP->rot);
    fn_1_28494(&thisP->mdl.rec, 1);
    fn_1_29A74(&thisP->mdl, (s32 *)lbl_1_rodata_90, 4);
    fn_1_E74((M753STARTER *)thisP, 0x83000A, 1, lbl_1_rodata_A8, lbl_1_rodata_C8);
    fn_1_E74((M753STARTER *)thisP, 0x83000B, 1, lbl_1_rodata_A8, lbl_1_rodata_C8);
    {
        M753SHADOW *s = OpNew(0x30);

        if (s != 0) {
            s = fn_1_14BFC(s, 1, lbl_1_rodata_CC, 0);
        }
        thisP->shadow = s;
    }
    fn_1_14DAC(thisP->shadow, &thisP->pos);
    fn_1_14E08((u8 *)thisP->shadow, 5);
    thisP->t = lbl_1_rodata_A8;
    thisP->u = lbl_1_rodata_D0 + fn_1_2B894(lbl_1_rodata_D4);
    M753_SET_CB(thisP->state, lbl_1_data_D8);
    return thisP;
}
#pragma dont_inline reset

/* Spectator on a spot (vtable data_284, size 0x68): model cloned from the spot template, with a blob shadow. */
typedef struct M753Spect_s {
    /* 0x00 */ M753OBJ obj;
    /* 0x10 */ M753MOTMDL mdl;
    /* 0x20 */ Vec pos;
    /* 0x2C */ Vec rot;
    /* 0x38 */ s32 idx;
    /* 0x3C */ s32 mot;
    /* 0x40 */ u8 pad40[4];
    /* 0x44 */ M753SHADOW *shadow;
    /* 0x48 */ f32 unk48;
    /* 0x4C */ f32 unk4C;
    /* 0x50 */ u8 unk50;
    /* 0x51 */ u8 alt;
    /* 0x52 */ u8 pad52[2];
    /* 0x54 */ M753LISTENER listener;
    /* 0x5C */ M753DELEGATE state;
} M753SPECT;
extern void fn_1_3348(M753SPECT *thisP, u32 mot, u8 loop, f32 start, f32 shift);

extern M753DELEGATE lbl_1_data_218;
extern M753DELEGATE lbl_1_data_224;
extern M753DELEGATE lbl_1_data_230;
extern M753DELEGATE lbl_1_data_23C;
extern u32 lbl_1_rodata_188[];
extern f32 lbl_1_rodata_1A0;
extern f32 lbl_1_rodata_1E4;
extern f32 lbl_1_rodata_1E8;
extern f32 lbl_1_rodata_1EC;
extern f32 lbl_1_rodata_1F0;
extern f32 lbl_1_rodata_1F4;

#pragma dont_inline off
M753SPECT *fn_1_2FB4(M753SPECT *thisP, M753MODELREC *tmpl, s32 idx, Vec *pos, Vec *rot, u8 alt)
{
    fn_1_23F4C(thisP, 2);
    fn_1_298E0((struct M753ModelMots_s *)&thisP->mdl, tmpl);
    thisP->obj.vtbl = (void **)lbl_1_data_284;
    thisP->pos = *pos;
    thisP->rot = *rot;
    thisP->idx = idx;
    thisP->mot = -1;
    thisP->alt = alt;
    fn_1_2327C(&thisP->listener, 0);
    M753_LISTEN3(&thisP->listener, lbl_1_data_218, thisP, 9, fn_1_3D58);
    M753_LISTEN3(&thisP->listener, lbl_1_data_224, thisP, 10, fn_1_3D58);
    fn_1_28100(&thisP->mdl.rec, 1);
    fn_1_28494(&thisP->mdl.rec, 1);
    fn_1_2845C(&thisP->mdl.rec, 7);
    fn_1_281E8(&thisP->mdl.rec, &thisP->pos);
    fn_1_28278(&thisP->mdl.rec, &thisP->rot);
    fn_1_29A74(&thisP->mdl, (s32 *)lbl_1_rodata_188, 3);
    {
        M753SHADOW *s = OpNew(0x30);

        if (s != 0) {
            s = fn_1_14BFC(s, 1, lbl_1_rodata_1E4, 7);
        }
        thisP->shadow = s;
    }
    fn_1_14DAC(thisP->shadow, &thisP->pos);
    fn_1_14E08((u8 *)thisP->shadow, 5);
    thisP->unk4C = lbl_1_rodata_1A0;
    thisP->unk48 = lbl_1_rodata_1E8 + fn_1_2B894(lbl_1_rodata_1EC);
    if (thisP->alt == 0) {
        thisP->unk50 = 0;
        fn_1_3348(thisP, 0x83000F, 1, fn_1_2B894(lbl_1_rodata_1F0), lbl_1_rodata_1F4);
        M753_SET_CB(thisP->state, lbl_1_data_230);
    } else {
        fn_1_3348(thisP, 0x830010, 1, fn_1_2B894(lbl_1_rodata_1F0), lbl_1_rodata_1F4);
        M753_SET_CB(thisP->state, lbl_1_data_23C);
    }
    return thisP;
}
#pragma dont_inline reset

/* Course scene (singleton bss_A0, engine type 3, vtable data_3A0, 0x68 bytes): the course models, the shadow camera and
 * the collision map; the node positions of model 0x830003 are collected in three vectors. */
typedef struct M753Course5194_s {
    /* 0x00 */ M753OBJ obj;
    /* 0x10 */ void *vtbl10;
    /* 0x14 */ M753MODELREC *mdl14;
    /* 0x18 */ M753MODELREC *mdl18;
    /* 0x1C */ M753MODELREC *nodes; /* model whose object transforms are recorded */
    /* 0x20 */ M753MODELREC *mdl20;
    /* 0x24 */ M753MODELREC *col0; /* collision model 0 */
    /* 0x28 */ M753MODELREC *col1;
    /* 0x2C */ M753VECVEC vecA;
    /* 0x38 */ M753VECVEC vecB;
    /* 0x44 */ M753VECVEC vecC;
    /* 0x50 */ M753INTVEC objs; /* HSF_OBJECT pointers */
    /* 0x5C */ M753DELEGATE cb;
} M753COURSE5194;

extern void fn_1_5194(struct M753Course5194_s *thisP);
extern u8 lbl_1_data_3A0[];
extern Vec lbl_1_rodata_298;
extern Vec lbl_1_rodata_2A4;
extern s16 lbl_1_rodata_2B0[2];
extern f32 lbl_1_rodata_2B4;
extern f32 lbl_1_rodata_2B8;
extern f32 lbl_1_rodata_2BC;
extern f32 lbl_1_rodata_2C0;
extern f32 lbl_1_rodata_2C4;
extern f32 lbl_1_rodata_2C8;
extern f32 lbl_1_rodata_2CC;
extern M753DELEGATE lbl_1_data_318;

static inline Vec **M753_VecVecData(M753VECVEC *v)
{
    return &v->data;
}

static inline s32 M753_IntVecSize(M753INTVEC *v)
{
    return v->count;
}

static inline HSF_OBJECT **M753_NodeSlot(M753INTVEC *v, s32 i)
{
    return (HSF_OBJECT **)M753_IntVecSlot(v, i);
}

static inline Vec *M753_VecVecSlot(M753VECVEC *v, s32 i)
{
    return *M753_VecVecData(v) + i;
}

static inline s32 M753_VecVecSize(M753VECVEC *v)
{
    return v->count;
}

static inline Vec *M753_VecVecEnd(M753VECVEC *v)
{
    return *M753_VecVecData(v) + v->count;
}

static inline void M753_VecVecBaseInit(M753VECVEC *v)
{
    v->cap = 0;
    v->count = 0;
    v->data = NULL;
}

static inline void M753_VecVecInit(M753VECVEC *v)
{
    M753VECVEC *base = v;

    M753_VecVecBaseInit(base);
}

static inline void M753_IntVecBaseInit(M753INTVEC *v)
{
    v->unk0 = 0;
    v->count = 0;
    v->data = NULL;
}

static inline void M753_IntVecInit(M753INTVEC *v)
{
    M753INTVEC *base = v;

    M753_IntVecBaseInit(base);
}

static inline s16 M753_ModelRecId(M753MODELREC *m)
{
    return (s32)m->model; // MATCH HACK
}

static inline s16 M753_ModelId(M753MODELREC *m)
{
    return M753_ModelRecId(m);
}

#pragma dont_inline off
M753COURSE5194 *fn_1_47C8(M753COURSE5194 *thisP)
{
    Vec lightPos;
    Vec camPos;
    Vec dir;
    Vec shadowPos;
    Vec up;
    COL_ATTRPARAM attr;
    s32 i;
    M753DELEGATE v5c;

    fn_1_23F4C(thisP, 3);
    fn_1_1EA18(&thisP->vtbl10);
    {
        M753COURSE5194 *s = (M753COURSE5194 *)&thisP->mdl14;

        if (s != 0) {
            s = (M753COURSE5194 *)((u8 *)s - 0x14);
        }
        lbl_1_bss_A0 = s;
    }
    thisP->obj.vtbl = (void **)lbl_1_data_3A0;
    thisP->vtbl10 = lbl_1_data_3A0 + 0x10;
    M753_VecVecInit(&thisP->vecA);
    M753_VecVecInit(&thisP->vecB);
    M753_VecVecInit(&thisP->vecC);
    M753_IntVecInit(&thisP->objs);
    lightPos = lbl_1_rodata_298;
    camPos = lbl_1_rodata_2A4;
    PSVECSubtract(&camPos, &lightPos, &dir);
    PSVECNormalize(&dir, &dir);
    Hu3DShadowCreate(lbl_1_rodata_2B4, lbl_1_rodata_2B8, lbl_1_rodata_2BC);
    PSVECScale(&dir, &shadowPos, lbl_1_rodata_2C0);
    PSVECAdd(&shadowPos, &camPos, &shadowPos);
    up.x = lbl_1_rodata_2C4;
    up.y = lbl_1_rodata_2C8;
    up.z = lbl_1_rodata_2C4;
    Hu3DShadowPosSet(&shadowPos, &up, &camPos);
    Hu3DShadowColSet(0, 0, 0x40);
    Hu3DShadowSizeSet(0xC0);
    Hu3DShadowTPLvlSet(lbl_1_rodata_2CC);
    fn_1_1EB20(&thisP->vtbl10, 0);
    {
        M753MODELREC *m = OpNew(2);

        if (m != 0) {
            m = fn_1_27C1C(m, 0x830000);
        }
        thisP->mdl14 = m;
    }
    fn_1_2845C(thisP->mdl14, 0);
    fn_1_28494(thisP->mdl14, 1);
    fn_1_28580(thisP->mdl14, 0);
    {
        M753MODELREC *m = OpNew(2);

        if (m != 0) {
            m = fn_1_27C1C(m, 0x830001);
        }
        thisP->mdl18 = m;
    }
    fn_1_2845C(thisP->mdl18, 4);
    fn_1_28494(thisP->mdl18, 1);
    {
        M753MODELREC *m = OpNew(2);

        if (m != 0) {
            m = fn_1_27C1C(m, 0x830003);
        }
        thisP->nodes = m;
    }
    fn_1_2845C(thisP->nodes, 5);
    fn_1_28494(thisP->nodes, 1);
    fn_1_28C48(thisP->nodes);
    fn_1_280C8(thisP->nodes, 0x40000001);
    fn_1_5194(thisP);
    {
        M753MODELREC *m = OpNew(2);

        if (m != 0) {
            m = fn_1_27C1C(m, 0x830004);
        }
        thisP->mdl20 = m;
    }
    fn_1_2845C(thisP->mdl20, 7);
    fn_1_28494(thisP->mdl20, 1);
    fn_1_280C8(thisP->mdl20, 0x4000);
    {
        M753MODELREC *m = OpNew(2);

        if (m != 0) {
            m = fn_1_27C1C(m, 0x830005);
        }
        thisP->col0 = m;
    }
    fn_1_280C8(thisP->col0, 1);
    {
        M753MODELREC *m = OpNew(2);

        if (m != 0) {
            m = fn_1_27C1C(m, 0x830006);
        }
        thisP->col1 = m;
    }
    fn_1_280C8(thisP->col1, 1);
    {
        s16 ids[2] = { 0, 0 };

        ids[0] = M753_ModelId(thisP->col0);
        ids[1] = M753_ModelId(thisP->col1);
        MgActorColMapInit(ids, 2, 0x28);
        for (i = 0; i < 2; i++) {
            MgActorColMapMaskSet(i, 0x1F);
        }
        attr.type = 1;
        attr.speed = lbl_1_rodata_2C8;
        attr.yDeviate = lbl_1_rodata_2C4;
        attr.maxDot = lbl_1_rodata_2C8;
        attr.attr = 0;
        MgActorColMapAttrParamSet(&attr, 1);
        v5c = lbl_1_data_318;
        thisP->cb = v5c;
    }
    return thisP;
}
#pragma dont_inline reset

extern f32 lbl_1_rodata_914;
extern f32 lbl_1_rodata_938;
extern s8 lbl_1_bss_12A;
extern M753DELEGATE lbl_1_data_864[2];
extern M753DELEGATE lbl_1_data_84C;
extern M753DELEGATE lbl_1_data_858;
extern f32 lbl_1_rodata_8B0;
extern f32 lbl_1_rodata_8B4;
extern f32 lbl_1_rodata_8BC;
extern f32 lbl_1_rodata_8B8;
extern f32 lbl_1_rodata_8C4;
extern f32 lbl_1_rodata_938;
extern f32 lbl_1_rodata_8D0;

typedef struct M753RacerHead_s {
    /* 0x00 */ u8 pad0[0x1C];
    /* 0x1C */ Vec pos;
    /* 0x28 */ u8 pad28[0x26];
    /* 0x4E */ u8 bounce; /* set once the race is decided: obstacles bounce off the racer */
} M753RACERHEAD;

static inline u8 M753_RacerBounce(M753RACERHEAD *p)
{
    return p->bounce;
}

static inline Vec M753_RacerPos(M753RACERHEAD *p)
{
    return p->pos;
}

/* Vec = (x, y, z) from doubles. */
static inline void M753_VecSetD(Vec *v, f64 x, f64 y, f64 z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

/* Race state singleton (bss_1C) as the maze view. */
static inline void *M753_MazeInstance(void)
{
    return lbl_1_bss_1C;
}

static inline M753MAZE *M753_Maze(void)
{
    return (M753MAZE *)M753_MazeInstance();
}

/* Per-type set-up of an obstacle: lane colour, scale, random start position, and (while running) follows a player. */
#pragma dont_inline off
void fn_1_F04C(M753OBST *thisP, s32 type)
{
    if (lbl_1_bss_12A == 0) {
        lbl_1_data_864[0] = lbl_1_data_84C;
        lbl_1_data_864[1] = lbl_1_data_858;
        lbl_1_bss_12A = 1;
    }
    thisP->stateNext = *(M753DELEGATE *)&lbl_1_data_864[type / 2];
    switch (type) {
        case 0:
        case 1:
            break;
        case 2:
        case 3:
            thisP->v44.y = lbl_1_rodata_914 * thisP->f78;
            thisP->f94 = lbl_1_rodata_908;
            if (type == 3) {
                thisP->f94 = lbl_1_rodata_938;
            }
            break;
    }
    thisP->f60 = lbl_1_rodata_880;
    thisP->s80 = 0;
    if ((type & 1) == 0) {
        M753_VecSetD(&thisP->pos, lbl_1_rodata_8B8 + lbl_1_rodata_8AC * fn_1_2B894(lbl_1_rodata_8BC), 0.0f,
            lbl_1_rodata_8AC * fn_1_2B8CC(lbl_1_rodata_8B0, lbl_1_rodata_8B4));
    } else {
        M753_VecSetD(&thisP->pos, lbl_1_rodata_8C4 - lbl_1_rodata_8AC * fn_1_2B894(lbl_1_rodata_8BC), 0.0f,
            lbl_1_rodata_8AC * fn_1_2B8CC(lbl_1_rodata_8B0, lbl_1_rodata_8B4));
    }
    thisP->s90++;
    if (thisP->b85 != 0 && thisP->s74 != 0) {
        s32 rem;
        M753MAZE *maze;
        M753RACERHEAD *pb;

        rem = (s32)(lbl_1_rodata_8D8 * (f32)thisP->s90) % 14;
        if (rem == thisP->idx) {
            maze = M753_Maze();
            pb = (M753RACERHEAD *)fn_1_21C0(maze, (u32)(thisP->idx & 1));
            {
                Vec dst = M753_RacerPos(pb);

                thisP->pos.z = dst.z;
            }
        }
    }
}
#pragma dont_inline reset

/* ===== Obstacle: wait state before it comes back ===== */
extern M753DELEGATE lbl_1_data_8AC;
extern void fn_1_F04C(M753OBST *thisP, s32 type);
#pragma dont_inline off
/* Counts the respawn delay (f58 against f5c); then reactivates the obstacle and rolls its next lane and start. */
void fn_1_10340(M753OBST *thisP)
{
    thisP->f58 = thisP->f58 + lbl_1_rodata_960;
    if (!(thisP->f58 < thisP->f5c)) {
        thisP->f58 = lbl_1_rodata_880;
        thisP->f5c = fn_1_2B894(lbl_1_rodata_8D8);
        thisP->active = 1;
        fn_1_28100(&thisP->mdl.rec, 1);
        if (thisP->s74 == 1) {
            thisP->type = thisP->type + 2;
        }
        thisP->s74 = thisP->s74 + 1;
        fn_1_F04C(thisP, thisP->type);
        M753_SET_CB(thisP->state, lbl_1_data_8AC);
    }
}
#pragma dont_inline reset

/* Spectator spots (singleton bss_78, engine type 3, vtable data_294): one spectator per object of the layout model
 * 0x830008 plus two fixed ones, all standing on a template model (0x83000E, hidden). */
typedef struct M753Spots29D0_s {
    /* 0x00 */ M753OBJ obj;
    /* 0x10 */ M753MODELREC *tmpl;
    /* 0x14 */ M753VECVEC pos;
    /* 0x20 */ M753VECVEC rot;
} M753SPOTS29D0;

/* The two fixed spectator positions. */
typedef struct M753VecPair_s {
    Vec v[2];
} M753VECPAIR;
extern M753VECPAIR lbl_1_rodata_1C0;
extern Vec lbl_1_rodata_1D8;
extern f32 lbl_1_rodata_1A0;
extern u8 lbl_1_data_294[];

#pragma dont_inline off
M753SPOTS29D0 *fn_1_29D0(M753SPOTS29D0 *thisP)
{
    M753MODELREC *layout;
    HSF_DATA *hsf;
    HSF_OBJECT *obj;
    s32 n;
    s32 idx;
    s32 i;
    M753VECPAIR fixedPos;
    Vec pos;
    Vec rot;
    Vec scale;
    Vec fixedRot;

    lbl_1_bss_78 = thisP;
    fn_1_23F4C(thisP, 3);
    thisP->obj.vtbl = (void **)lbl_1_data_294;
    M753_VecVecInit(&thisP->pos);
    M753_VecVecInit(&thisP->rot);
    {
        M753MODELREC *m = OpNew(sizeof(M753MODELREC));

        if (m != 0) {
            m = fn_1_27C1C(m, 0x83000E);
        }
        thisP->tmpl = m;
    }
    fn_1_280C8(thisP->tmpl, M753_ATTR_DISPOFF);
    {
        M753MODELREC *m = OpNew(sizeof(M753MODELREC));

        if (m != 0) {
            m = fn_1_27C1C(m, 0x830008);
        }
        layout = m;
    }
    hsf = Hu3DData[M753_ModelRecId(layout)].hsf;
    obj = hsf->object;
    idx = 0;
    fixedPos = lbl_1_rodata_1C0;
    fixedRot = lbl_1_rodata_1D8;
    for (i = 0; i < 2; i++) {
        M753SPECT *o = OpNew(0x68);

        if (o != 0) {
            o = fn_1_2FB4(o, thisP->tmpl, idx, &fixedPos.v[i], &fixedRot, 1);
        }
        (void)o; // MATCH HACK
        idx++;
    }
    for (n = 0; n < hsf->objectNum; n++, obj++) {
        if (lbl_1_rodata_1A0 == obj->mesh.base.pos.x && lbl_1_rodata_1A0 == obj->mesh.base.pos.z) {
            continue;
        }
        M753_VecSetD(&pos, obj->mesh.base.pos.x, obj->mesh.base.pos.y, obj->mesh.base.pos.z);
        M753_VecSetD(&scale, obj->mesh.base.scale.x, obj->mesh.base.scale.y, obj->mesh.base.scale.z);
        M753_VecSetD(&rot, obj->mesh.base.rot.x, obj->mesh.base.rot.y, obj->mesh.base.rot.z);
        fn_1_3E54(&thisP->pos, M753_VecVecEnd(&thisP->pos), 1, &pos);
        fn_1_3E54(&thisP->rot, M753_VecVecEnd(&thisP->rot), 1, &rot);
        {
            M753SPECT *o = OpNew(0x68);

            if (o != 0) {
                o = fn_1_2FB4(o, thisP->tmpl, idx, &pos, &rot, 0);
            }
            (void)o; // MATCH HACK
            idx++;
        }
    }
    if (layout != 0) {
        if (layout != 0) {
            fn_1_28080(layout, -1);
        }
        OpDelete(layout);
    }
    return thisP;
}
#pragma dont_inline reset

extern u8 lbl_1_data_8D4[];
extern f32 lbl_1_rodata_880;
extern f32 lbl_1_rodata_8A8;
extern f32 lbl_1_rodata_8AC;
extern f32 lbl_1_rodata_8B0;
extern f32 lbl_1_rodata_8B4;
extern f32 lbl_1_rodata_8B8;
extern f32 lbl_1_rodata_8BC;
extern f32 lbl_1_rodata_8C0;
extern f32 lbl_1_rodata_8C4;
extern f32 lbl_1_rodata_8C8;
extern f32 lbl_1_rodata_8CC;
extern f32 lbl_1_rodata_8D0;
extern void fn_1_10904(M753OBST *thisP, Vec *pos, Vec *rot, f32 scale);
extern void fn_1_10A90(M753VEC *v, M753OBSTINFO *pos, u32 n, M753OBSTINFO *val);

static inline void M753_InfoVecBaseInit(M753VEC *v)
{
    v->unk0 = 0;
    v->count = 0;
    v->data = NULL;
}

static inline void M753_InfoVecInit(M753VEC *v)
{
    M753VEC *base = v;

    M753_InfoVecBaseInit(base);
}

static inline s32 *M753_IntVecEnd(M753INTVEC *v)
{
    return *M753_IntVecData(v) + v->count;
}

static inline M753OBSTINFO **M753_InfoVecData(M753VEC *v)
{
    return (M753OBSTINFO **)&v->data;
}

static inline M753OBSTINFO *M753_InfoVecSlot(M753VEC *v, s32 i)
{
    return *M753_InfoVecData(v) + i;
}

static inline M753OBSTINFO *M753_InfoVecEnd(M753VEC *v)
{
    return *M753_InfoVecData(v) + v->count;
}

#pragma dont_inline off
void *fn_1_D0CC(M753OBSTSET *thisP)
{
    s32 i;
    s32 k;
    s32 type;
    M753OBST *o;
    Vec pos;
    Vec rot;
    M753OBSTINFO info;
    double fx;
    double fz;
    double fx2;
    double fz2;
    f32 lane;

    lbl_1_bss_64 = thisP;
    fn_1_23F4C(thisP, 2);
    thisP->obj.vtbl = (void **)lbl_1_data_8D4;
    fn_1_27C1C(&thisP->tmpl, 0x830012);
    M753_IntVecInit(&thisP->objs);
    M753_InfoVecInit(&thisP->infos);
    fn_1_280C8(&thisP->tmpl, 1);
    k = 0;
    for (i = 0; i < 14; i++) {
        s32 split = 5; /* the first five obstacles are of kind 0 */

        type = i < split ? 0 : 1;
        {
            M753OBST *m = OpNew(0xE0);

            if (m != 0) {
                m = fn_1_E420(m, &thisP->tmpl, i, type, k & 1);
            }
            o = m;
        }
        k++;
        if (type == 0) {
            rot.x = lbl_1_rodata_880;
            rot.y = lbl_1_rodata_8A8;
            rot.z = lbl_1_rodata_880;
            fz = lbl_1_rodata_8AC * fn_1_2B8CC(lbl_1_rodata_8B0, lbl_1_rodata_8B4);
            fx = lbl_1_rodata_8B8 + lbl_1_rodata_8AC * fn_1_2B894(lbl_1_rodata_8BC);
            pos.x = fx;
            pos.y = lbl_1_rodata_880;
            pos.z = fz;
        } else {
            rot.x = lbl_1_rodata_880;
            rot.y = lbl_1_rodata_8C0;
            rot.z = lbl_1_rodata_880;
            fz2 = lbl_1_rodata_8AC * fn_1_2B8CC(lbl_1_rodata_8B0, lbl_1_rodata_8B4);
            fx2 = lbl_1_rodata_8C4 - lbl_1_rodata_8AC * fn_1_2B894(lbl_1_rodata_8BC);
            pos.x = fx2;
            pos.y = lbl_1_rodata_880;
            pos.z = fz2;
        }
        lane = lbl_1_rodata_8C8 + (f32)(i % 3);
        fn_1_10904(o, &pos, &rot, lane);
        VecInsert(&thisP->objs, M753_IntVecEnd(&thisP->objs), 1, (s32 *)&o);
        info.unk0 = 0;
        info.pos.x = pos.x;
        info.pos.y = pos.y;
        info.pos.z = pos.z;
        info.unk4 = lbl_1_rodata_8CC * lane;
        info.unk8 = lbl_1_rodata_880;
        fn_1_10A90(&thisP->infos, M753_InfoVecEnd(&thisP->infos), 1, &info);
    }
    return thisP;
}
#pragma dont_inline reset

/* Game data singleton (bss_28): two vectors of ring/ripple positions follow the base object. */
typedef struct M753Stage9614_s {
    /* 0x00 */ u8 pad0[0xC];
    /* 0x0C */ M753VECVEC vecA;
    /* 0x18 */ M753INTVEC vecB; /* floats, stored through the int vector */
} M753STAGE9614;

typedef struct M753F32Pair_s {
    f32 v[2];
} M753F32PAIR;

extern f32 lbl_1_rodata_650;
extern M753VECPAIR lbl_1_rodata_630;
extern M753F32PAIR lbl_1_rodata_648;
extern M753FXOBJ *fn_1_12134(M753FXOBJ *thisP, s32 cam, Vec *pos, Vec *size, Vec *rot);
extern M753RINGS *fn_1_1339C(M753RINGS *thisP, s32 cam, Vec *pos, Vec *rot, Vec *size);

#pragma dont_inline off
/* Creates the water rings and ripples for every object of the layout model 0x830007, then fills the two vectors. */
void fn_1_9614(M753STAGE9614 *thisP)
{
    M753MODELREC *layout;
    HSF_DATA *hsf;
    HSF_OBJECT *obj;
    s32 n;
    s32 i;
    s32 k;
    M753VECPAIR arrA;
    Vec pos;
    Vec rot;
    Vec scale;
    M753F32PAIR arrB;

    {
        M753MODELREC *m = OpNew(sizeof(M753MODELREC));

        if (m != 0) {
            m = fn_1_27C1C(m, 0x830007);
        }
        layout = m;
    }
    hsf = Hu3DData[M753_ModelRecId(layout)].hsf;
    obj = hsf->object;
    for (n = 0; n < hsf->objectNum; n++, obj++) {
        if (lbl_1_rodata_650 == obj->mesh.base.pos.x && lbl_1_rodata_650 == obj->mesh.base.pos.z) {
            continue;
        }
        M753_VecSetD(&pos, obj->mesh.base.pos.x, obj->mesh.base.pos.y, obj->mesh.base.pos.z);
        M753_VecSetD(&scale, obj->mesh.base.scale.x, obj->mesh.base.scale.y, obj->mesh.base.scale.z);
        M753_VecSetD(&rot, obj->mesh.base.rot.x, obj->mesh.base.rot.y, obj->mesh.base.rot.z);
        for (i = 0; i < 2; i++) {
            {
                M753FXOBJ *o = OpNew(0x48);

                if (o != 0) {
                    o = fn_1_12134(o, i, &pos, &scale, &rot);
                }
                (void)o; // MATCH HACK
            }
            {
                M753RINGS *o = OpNew(0x4C);

                if (o != 0) {
                    o = fn_1_1339C(o, i, &pos, &rot, &scale);
                }
                (void)o; // MATCH HACK
            }
        }
    }
    if (layout != 0) {
        if (layout != 0) {
            fn_1_28080(layout, -1);
        }
        OpDelete(layout);
    }
    arrA = lbl_1_rodata_630;
    arrB = lbl_1_rodata_648;
    for (k = 0; k < 2; k++) {
        fn_1_3E54(&thisP->vecA, M753_VecVecEnd(&thisP->vecA), 1, &arrA.v[k]);
        VecInsert(&thisP->vecB, M753_IntVecEnd(&thisP->vecB), 1, (s32 *)&arrB.v[k]);
    }
}
#pragma dont_inline reset

extern f64 lbl_1_rodata_A0;
extern f32 lbl_1_rodata_AC;
extern f32 lbl_1_rodata_B0;
extern f64 lbl_1_rodata_B8;
extern f64 lbl_1_rodata_C0;
extern f32 lbl_1_rodata_D8;
extern f32 lbl_1_rodata_DC;
#pragma dont_inline off
/* Per-frame: runs the state delegate, then turns towards the middle of the two racers. */
void fn_1_F7C(register M753NPC *thisP)
{
    Vec mid;
    Vec d;
    M753MAZE *maze;
    f32 yaw;
    f32 cur;
    f32 delta;
    f32 turn;
    f32 res;
    s32 i;

    if (fn_1_1A5F4(&thisP->state)) {
        asm {
            opword 0x7FE3FB78
            addi r12, thisP, 0x54
            bl __ptmf_scall
            nop
        }
    }
    if (thisP->frozen == 1) {
        mid.x = lbl_1_rodata_A8;
        mid.y = lbl_1_rodata_A8;
        mid.z = lbl_1_rodata_A8;
        maze = M753_Maze();
        for (i = 0; i < 2; i++) {
            M753RACERHEAD *p = (M753RACERHEAD *)fn_1_21C0(maze, i);
            Vec pt = M753_RacerPos(p);

            pt.y = lbl_1_rodata_A8;
            PSVECAdd(&mid, &pt, &mid);
        }
        PSVECScale(&mid, &mid, lbl_1_rodata_D8);
        PSVECSubtract(&mid, &thisP->pos, &d);
        PSVECNormalize(&d, &d);
        yaw = lbl_1_rodata_B8 * atan2(d.x, d.z) / lbl_1_rodata_C0;
        cur = thisP->rot.y;
        delta = fmod(yaw - cur, lbl_1_rodata_A0);
        if (delta < lbl_1_rodata_A8) {
            delta += lbl_1_rodata_AC;
        }
        if (delta > lbl_1_rodata_B0) {
            delta -= lbl_1_rodata_AC;
        }
        turn = fmod(cur + lbl_1_rodata_DC * delta, lbl_1_rodata_A0);
        if (turn < lbl_1_rodata_A8) {
            turn += lbl_1_rodata_AC;
        }
        res = turn;
        thisP->rot.y = res;
    }
    fn_1_14DAC(thisP->shadow, &thisP->pos);
    fn_1_281E8(&thisP->mdl.rec, &thisP->pos);
    fn_1_28278(&thisP->mdl.rec, &thisP->rot);
}
#pragma dont_inline reset

extern f64 lbl_1_rodata_198;
extern f32 lbl_1_rodata_1A4;
extern f32 lbl_1_rodata_1A8;
extern f64 lbl_1_rodata_1B0;
extern f64 lbl_1_rodata_1B8;
extern f32 lbl_1_rodata_1F8;
#pragma dont_inline off
/* Per-frame: runs the state delegate, then turns towards the racer of its screen half. */
void fn_1_3450(register M753SPECT *thisP)
{
    M753MAZE *maze;
    f32 yaw;
    f32 cur;
    f32 delta;
    f32 turn;
    f32 res;

    if (fn_1_1A5F4(&thisP->state)) {
        asm {
            opword 0x7FE3FB78
            addi r12, thisP, 0x5C
            bl __ptmf_scall
            nop
        }
    }
    if (thisP->unk50 == 1 && thisP->alt == 1) {
        M753RACERHEAD *p;

        maze = M753_Maze();
        p = (M753RACERHEAD *)fn_1_21C0(maze, thisP->idx & 1);
        {
            Vec eye = M753_RacerPos(p);
            Vec d;

            PSVECSubtract(&eye, &thisP->pos, &d);
            yaw = lbl_1_rodata_1B0 * atan2(d.x, d.z) / lbl_1_rodata_1B8;
            cur = thisP->rot.y;
            delta = fmod(yaw - cur, lbl_1_rodata_198);
            if (delta < lbl_1_rodata_1A0) {
                delta += lbl_1_rodata_1A4;
            }
            if (delta > lbl_1_rodata_1A8) {
                delta -= lbl_1_rodata_1A4;
            }
            turn = fmod(cur + lbl_1_rodata_1F8 * delta, lbl_1_rodata_198);
            if (turn < lbl_1_rodata_1A0) {
                turn += lbl_1_rodata_1A4;
            }
            res = turn;
            thisP->rot.y = res;
        }
    }
    fn_1_14DAC(thisP->shadow, &thisP->pos);
    fn_1_281E8(&thisP->mdl.rec, &thisP->pos);
    fn_1_28278(&thisP->mdl.rec, &thisP->rot);
}
#pragma dont_inline reset

/* Refracting water surface (draw hook fn_1_634C): screen grab, two textures and two scroll offsets. */
typedef struct M753WaterFx_s {
    /* 0x00 */ M753OBJ obj;
    /* 0x10 */ M753MODELREC rec;
    /* 0x14 */ M753GRAB *grab;
    /* 0x18 */ ANIMDATA *texA;
    /* 0x1C */ ANIMDATA *texB;
    /* 0x20 */ s32 side;
    /* 0x24 */ f32 scrollA;
    /* 0x28 */ f32 scrollB;
} M753WATERFX;

extern s8 lbl_1_data_348;
extern void fn_1_67F8(M753VEC *v, u32 size, s8 *val); /* vector<s8>::resize(n, value), defined later as a template */
/* The buffer pointer of the grab's byte vector. */
static inline u8 *M753_ByteVecData(M753BYTEVEC *self)
{
    u8 **pd = &self->data;

    return *pd;
}

/* vector<s8>(n, value): empty base, then the fill constructor body. */
static inline void M753_ByteVecCtor(M753BYTEVEC *self, u32 n, s8 *val)
{
    M753BYTEVEC *v0 = self;
    M753BYTEVEC *v = v0;

    v->cap = 0;
    v->size = 0;
    v->data = NULL;
    fn_1_67F8((M753VEC *)v, n, val);
}

/* Screen grab constructor (0x48 bytes, vtable data_35C): allocates the 320x240 RGB565 buffer and inits the texture. */
#pragma dont_inline off
M753GRAB *fn_1_591C(M753GRAB *thisP, s32 side)
{
    M753GRAB *base = thisP;

    fn_1_23F4C(base, 3);
    fn_1_264E0(&base->hook);
    base->obj.vtbl = (void **)lbl_1_data_380;
    base->hook.vtbl = (void **)(lbl_1_data_380 + 0x10);
    thisP->obj.vtbl = (void **)lbl_1_data_35C;
    thisP->hook.vtbl = (void **)(lbl_1_data_35C + 0x10);
    M753_ByteVecCtor(&thisP->buf, GXGetTexBufferSize(320, 240, GX_TF_RGB565, GX_FALSE, 0), &lbl_1_data_348);
    thisP->side = side;
    fn_1_28494((M753MODELREC *)&thisP->hook, 1);
    fn_1_2845C((M753MODELREC *)&thisP->hook, 3);
    GXInitTexObj(&thisP->tex, M753_ByteVecData(&thisP->buf), 320, 240, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&thisP->tex, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    return thisP;
}

/* Water surface constructor (vtable data_34C): model 0x830002, a screen grab and two textures. */
M753WATERFX *fn_1_5E1C(M753WATERFX *thisP, s32 side)
{
    u8 *p;
    M753GRAB *grab;
    M753GRAB *built;
    ANIMDATA *a;
    ANIMDATA *b;

    fn_1_23F4C(thisP, 3);
    fn_1_27C1C(&thisP->rec, 0x830002);
    thisP->obj.vtbl = (void **)lbl_1_data_34C;
    grab = OpNew(sizeof(M753GRAB));
    if (grab != 0) {
        M753GRAB *obj = grab;

        fn_1_591C(obj, side);
        built = obj;
        grab = built;
    }
    thisP->grab = grab;
    thisP->side = side;
    thisP->scrollA = 0.0f;
    thisP->scrollB = 0.0f;
    a = HuSprAnimRead(HuDataSelHeapReadNum(0x830015, 0x10000000, 2));
    {
        ANIMDATA *volatile ta = a; // MATCH HACK
        ANIMDATA *volatile tb = ta; // MATCH HACK

        thisP->texA = tb;
    }
    b = HuSprAnimRead(HuDataSelHeapReadNum(0x830016, 0x10000000, 2));
    {
        ANIMDATA *volatile ta = b; // MATCH HACK
        ANIMDATA *volatile tb = ta; // MATCH HACK

        thisP->texB = tb;
    }
    fn_1_2845C(&thisP->rec, 3);
    fn_1_28494(&thisP->rec, 1);
    fn_1_28608(&thisP->rec, thisP);
    p = (u8 *)thisP;
    if (p != 0) {
        p += 0x10;
    }
    Hu3DModelMatHookSet(M753_ModelId((M753MODELREC *)(p = p)), fn_1_634C); // MATCH HACK
    return thisP;
}
#pragma dont_inline reset

extern f32 lbl_1_rodata_928;
extern f32 lbl_1_rodata_92C;

static inline void M753_VecCopy3(Vec *dst, Vec *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

/* Stores the record of obstacle `idx` in the manager's table. */
static inline void M753_ObstSetInfo(M753OBSTSET *set, s32 idx, M753OBSTINFO info)
{
    M753OBSTINFO *e = M753_InfoVecSlot(&set->infos, idx);

    e->unk0 = info.unk0;
    M753_VecCopy3(&e->pos, &info.pos);
    e->unk4 = info.unk4;
    e->unk8 = info.unk8;
    e->idx = info.idx;
}

#pragma dont_inline off
/* Per-frame: runs the state delegate, publishes the obstacle to the manager's info table and moves the model. */
void fn_1_ED8C(register M753OBST *thisP)
{
    M753OBSTINFO info;
    M753OBSTSET *set;
    s32 mode;

    if (fn_1_1A5F4(&thisP->state)) {
        asm {
            opword 0x7FE3FB78
            addi r12, thisP, 0xC0
            bl __ptmf_scall
            nop
        }
    }
    mode = 0;
    switch (thisP->type) {
        case 0:
        case 1:
            mode = 1;
            break;
        case 2:
            if (thisP->pos.x > lbl_1_rodata_928) {
                mode = 2;
            } else {
                mode = 1;
            }
            break;
        case 3:
            if (thisP->pos.x < lbl_1_rodata_92C) {
                mode = 2;
            } else {
                mode = 1;
            }
            break;
    }
    info.unk0 = mode;
    info.pos.x = thisP->pos.x;
    info.pos.y = thisP->pos.y;
    info.pos.z = thisP->pos.z;
    info.unk4 = lbl_1_rodata_8CC * thisP->scale;
    info.unk8 = fabs(thisP->pos.x);
    info.idx = thisP->idx;
    set = M753_ObstSetGet();
    M753_ObstSetInfo(set, thisP->idx, info);
    fn_1_281E8(&thisP->mdl.rec, &thisP->pos);
    fn_1_28278(&thisP->mdl.rec, &thisP->rot);
}
#pragma dont_inline reset

/* ===== End of the functions placed in front of the engine wrappers (insertion point) ===== */

/* Turns the angle `cur` a tenth of the way toward `yaw` (degrees, result in 0..360). */
static inline void M753_TurnToward(M753OBST *o, Vec *d)
{
    f32 out;
    f32 yaw;
    f32 cur;
    f32 delta;
    f32 turn;

    yaw = lbl_1_rodata_890 * atan2(d->x, d->z) / lbl_1_rodata_898;
    cur = o->rot.y;
    delta = fmod(yaw - cur, lbl_1_rodata_878);
    if (delta < lbl_1_rodata_880) {
        delta += lbl_1_rodata_884;
    }
    if (delta > lbl_1_rodata_888) {
        delta -= lbl_1_rodata_884;
    }
    turn = fmod(cur + lbl_1_rodata_950 * delta, lbl_1_rodata_878);
    if (turn < lbl_1_rodata_880) {
        turn += lbl_1_rodata_884;
    }
    out = turn;
    o->rot.y = out;
}

/* Bounces the obstacle off the course collision: damps the vertical speed and plays a landing sound by size. */
#pragma dont_inline off
void fn_1_F430(M753OBST *thisP)
{
    struct M753Course5194_s *c;
    s32 ix;
    s32 snd;
    Vec hitPos;

    c = M753_Course();
    if (fn_1_531C(c, &thisP->pos, thisP->f8C, &hitPos, 0) == 1) {
        thisP->v44.y = lbl_1_rodata_8E8 * -thisP->v44.y;
        thisP->pos.y = hitPos.y;
        ix = (s32)(thisP->scale - lbl_1_rodata_8C8);
        snd = fn_1_16720(lbl_1_data_87C[ix]);
        fn_1_18734(1, snd, &thisP->pos);
    }
}

/* Per-frame obstacle update: separates it from the others and the static spheres, bounces it off the course, turns it
 * toward its travel direction, and drives the shadow, rings and splash effect. Deactivates it once it is out of its lane. */
#pragma dont_inline off
void fn_1_F508(register M753OBST *thisP)
{
    Vec look = thisP->pos;
    M753OBSTSET *set = M753_ObstSetGet();
    Vec d;
    Vec sp;
    Vec fxp;
    f32 f31;
    f32 f29;

    fn_1_D8D4(set, thisP->idx);
    if (fn_1_1A5F4(&thisP->stateNext)) {
        asm {
            opword 0x7FE3FB78
            addi r12, thisP, 0xCC
            bl __ptmf_scall
            nop
        }
    }
    if (fabs(thisP->pos.x) < lbl_1_rodata_948 && thisP->pos.y > lbl_1_rodata_934) {
        fn_1_F430(thisP);
        fn_1_28B20(&thisP->mdl.rec);
    } else {
        fn_1_28C18(&thisP->mdl.rec);
    }
    fn_1_DC60(set, thisP->idx);
    PSVECSubtract(&thisP->pos, &look, &d);
    M753_TurnToward(thisP, &d);
    sp = thisP->pos;
    if (thisP->pos.y <= lbl_1_rodata_920) {
        sp.y = thisP->pos.y - lbl_1_rodata_920;
        fn_1_14E08((u8 *)thisP->shadow, 0);
        fn_1_2845C(&thisP->mdl.rec, 1);
    } else {
        sp.y = lbl_1_rodata_880;
        fn_1_14E08((u8 *)thisP->shadow, 4);
        fn_1_2845C(&thisP->mdl.rec, 7);
    }
    fn_1_14DAC(thisP->shadow, &sp);
    f31 = lbl_1_rodata_900 - thisP->pos.y / lbl_1_rodata_8AC;
    if (f31 < lbl_1_rodata_880) {
        f31 = lbl_1_rodata_880;
    }
    if (f31 > lbl_1_rodata_900) {
        f31 = lbl_1_rodata_900;
    }
    if (fabs(thisP->pos.x) > lbl_1_rodata_958) {
        f31 = lbl_1_rodata_880;
    }
    f29 = lbl_1_rodata_900 - thisP->pos.y / lbl_1_rodata_92C;
    if (f29 < lbl_1_rodata_880) {
        f29 = lbl_1_rodata_880;
    }
    if (f29 > lbl_1_rodata_900) {
        f29 = lbl_1_rodata_900;
    }
    if (fabs(thisP->pos.x) > lbl_1_rodata_958) {
        f29 = lbl_1_rodata_880;
    }
    fn_1_14E00((u8 *)thisP->shadow, f29);
    thisP->fB4 = thisP->fB4 + lbl_1_rodata_960;
    if (thisP->fB4 > lbl_1_rodata_968) {
        fn_1_13D50((u8 *)thisP->ring[thisP->sB0], (f32 *)&thisP->pos, (f32 *)&thisP->rot, f31);
        thisP->sB0++;
        thisP->sB0 = thisP->sB0 % 6;
        thisP->fB4 = lbl_1_rodata_880;
    }
    fxp = thisP->pos;
    fxp.x = fxp.x + lbl_1_rodata_8AC * fn_1_2B8CC(lbl_1_rodata_96C, lbl_1_rodata_970);
    fn_1_11E24(thisP->fx, &fxp, lbl_1_rodata_900);
    fn_1_120E8((u8 *)thisP->fx, f31);
    if ((thisP->type & 1) == 0) {
        if (thisP->pos.x > lbl_1_rodata_974) {
            return;
        }
    } else {
        if (thisP->pos.x < lbl_1_rodata_978) {
            return;
        }
    }
    thisP->active = 0;
    fn_1_280C8(&thisP->mdl.rec, 1);
    M753_SET_CB(thisP->state, lbl_1_data_888);
}
#pragma dont_inline reset


#pragma dont_inline on
void fn_1_11448(M753LISTENER *reg, M753BOUND *src, s32 key)
{
    M753FUNCTOR *o = OpNew(sizeof(M753FUNCTOR));

    if (o != 0) {
        M753FUNCTOR *a = o;
        M753FUNCTOR *b;

        a->vtbl = &lbl_1_data_140;
        a->vtbl = lbl_1_data_91C;
        *(M753DELEGATE *)&a->bound.mfn = *(M753DELEGATE *)&src->mfn;
        a->bound.obj = src->obj;
        b = a;
        o = b;
    }
    fn_1_23450(reg, o, key);
}

void fn_1_114F8(register void *this0, register s32 *a1)
{
    register void *thisP = this0;
    s32 *arg = a1;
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
M753TRAIL *fn_1_115C8(M753TRAIL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_9A8;
        thisP->vtbl14 = lbl_1_data_9A8 + 0x10;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_380;
            thisP->vtbl14 = lbl_1_data_380 + 0x10;
            fn_1_26534((struct M753Hook_s *)thisP->sub10, 0);
            fn_1_24028(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_1166C(void)
{
}

void fn_1_11670(M753TRAIL *thisP, Mtx mtx)
{
    GXLoadPosMtxImm(mtx, 0);
}

void fn_1_1169C(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M753FX *fx = particle->work;

    fn_1_11AA0(fx, mtx);
}

M753FX *fn_1_11890(M753FX *thisP, s16 del)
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

#undef fn_1_2B894
#define fn_1_2B894(a0) fn_1_2B894(a0)
#undef fn_1_2B8CC
#define fn_1_2B8CC(a0, a1) fn_1_2B8CC(a0, a1)
void fn_1_118F0(M753FX *thisP, HU3D_PARTICLE_DATA *d)
{
    s32 seed;

    d->time = 0;
    d->parManId = (RandNext() & 0xF) + 10;
    d->vel.x = 0.0f;
    d->vel.y = (150.0f + fn_1_2B894(200.0f)) * (1.0 / 60.0);
    d->vel.z = 0.0f;
    d->accel.x = 200.0f * thisP->scale;
    d->pos.x = thisP->pos.x;
    d->pos.y = thisP->pos.y;
    d->pos.z = thisP->pos.z;
    d->pos.x += 100.0f * fn_1_2B8CC(-0.2f, 0.2f);
    d->pos.z += 100.0f * fn_1_2B8CC(-0.2f, 0.2f);
    d->scale = 100.0f * (0.2f + fn_1_2B894(0.2f));
    d->zRot = 0.017453292f * fn_1_2B894(360.0f);
    seed = RandNext();
    d->color.a = 0;
}
#undef fn_1_2B894
#undef fn_1_2B8CC


void fn_1_11E24(M753FX *thisP, Vec *pos, f32 scale)
{
    thisP->pos.x = pos->x;
    thisP->pos.y = pos->y;
    thisP->pos.z = pos->z;
    thisP->active = 1;
    thisP->stop = 0;
    thisP->scale = scale;
    Hu3DModelAttrReset(thisP->model, M753_ATTR_DISPOFF);
}

void fn_1_11E98(M753FX *thisP, Vec *pos)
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
        fn_1_118F0(thisP, d);
        d->color.a = RandNext();
    }
}

void fn_1_120A0(M753FX *thisP)
{
    thisP->stop = 1;
}

void fn_1_120AC(M753FX *thisP, s32 cam)
{
    Hu3DModelCameraSet(thisP->model, cam);
}

void fn_1_120F0(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    struct M753FxObj_s *fx = particle->work;

    fn_1_125B4(fx, mtx);
}

M753PARTICLE *fn_1_12348(M753PARTICLE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_998;
        thisP->particle->work = NULL;
        Hu3DModelKill(thisP->model);
        fn_1_24028(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_123C0(void)
{
}

#undef fn_1_2B894
#define fn_1_2B894(a0) fn_1_2B894(a0)
void fn_1_123C4(M753FXOBJ *thisP, HU3D_PARTICLE_DATA *d)
{
    s32 seed;
    f32 r;
    f32 a;

    d->time = 0;
    d->parManId = (RandNext() & 0xF) + 10;
    d->vel.x = 0.0f;
    d->vel.y = (150.0f + fn_1_2B894(200.0f)) * (1.0 / 60.0);
    d->vel.z = fn_1_2B894(100.0f) * (1.0 / 60.0);
    r = 100.0f * thisP->size.z;
    a = M_PI * (30.0f + fn_1_2B894(120.0f)) / 180.0;
    d->pos.x = r * cos(a);
    d->pos.y = 0.0f;
    d->pos.z = r * sin(a);
    d->scale = 0.5f * thisP->size.z * (100.0f * (0.4f + fn_1_2B894(0.2f)));
    d->zRot = 0.017453292f * fn_1_2B894(360.0f);
    seed = RandNext();
    d->color.a = 0;
}
#undef fn_1_2B894


void fn_1_12BA4(M753FXOBJ *thisP)
{
    thisP->stop = 1;
}

void fn_1_12BB0(M753FXOBJ *thisP, s32 cam)
{
    Hu3DModelCameraSet(thisP->model, cam);
}

void fn_1_12BEC(HU3D_MODEL *model, Mtx mtx)
{
    fn_1_12E6C(model->hookData, mtx);
}

#undef fn_1_28080
#define fn_1_28080(a0, a1) fn_1_28080((void *)(a0), a1)
M753RIPPLE *fn_1_12CF8(M753RIPPLE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_988;
        if (&thisP->rec != 0) {
            if (&thisP->rec != 0) {
                fn_1_28080(&thisP->rec, -1);
            }
        }
        fn_1_24028(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#undef fn_1_28080


void fn_1_12D80(M753RIPPLE *thisP, Vec *pos, Vec *rot, f32 alpha)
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

#undef fn_1_28494
#define fn_1_28494(a0, a1) fn_1_28494((void *)(a0), a1)
void fn_1_12DD8(M753RIPPLE *thisP, s32 cam)
{
    fn_1_28494(&thisP->rec, cam);
}
#undef fn_1_28494


void fn_1_12E10(M753RIPPLE *thisP)
{
    if (thisP->active) {
        thisP->t += 1.0 / 60.0;
        if (!(thisP->t < 1.0f)) {
            thisP->t = 0.0f;
            thisP->active = 0;
        }
    }
}

#undef fn_1_136E8
#define fn_1_136E8(a0, a1) fn_1_136E8((void *)(a0), a1)
void fn_1_13364(HU3D_MODEL *model, Mtx mtx)
{
    fn_1_136E8(model->hookData, mtx);
}
#undef fn_1_136E8


#undef fn_1_28080
#define fn_1_28080(a0, a1) fn_1_28080((void *)(a0), a1)
M753RIPPLE *fn_1_134FC(M753RIPPLE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_978;
        if (&thisP->rec != 0) {
            if (&thisP->rec != 0) {
                fn_1_28080(&thisP->rec, -1);
            }
        }
        fn_1_24028(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#undef fn_1_28080


void fn_1_136E8(M753RINGS *thisP, Mtx cam)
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

void fn_1_13BA4(HU3D_MODEL *model, Mtx mtx)
{
    fn_1_13E64(model->hookData, mtx);
}

#undef fn_1_28080
#define fn_1_28080(a0, a1) fn_1_28080((void *)(a0), a1)
M753RIPPLE *fn_1_13CC8(M753RIPPLE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_968;
        if (&thisP->rec != 0) {
            if (&thisP->rec != 0) {
                fn_1_28080(&thisP->rec, -1);
            }
        }
        fn_1_24028(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#undef fn_1_28080


#undef fn_1_28494
#define fn_1_28494(a0, a1) fn_1_28494((void *)(a0), a1)
void fn_1_13DB4(M753RIPPLE *thisP, s32 cam)
{
    fn_1_28494(&thisP->rec, cam);
}
#undef fn_1_28494


void fn_1_14344(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M753FX *fx = particle->work;

    fn_1_1475C(fx, mtx);
}

M753FX *fn_1_14530(M753FX *thisP, s16 del)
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

#undef fn_1_2B894
#define fn_1_2B894(a0) fn_1_2B894(a0)
#undef fn_1_2B8CC
#define fn_1_2B8CC(a0, a1) fn_1_2B8CC(a0, a1)
void fn_1_14590(M753FX *thisP, HU3D_PARTICLE_DATA *d)
{
    s32 seed;
    f32 scale;

    d->time = 0;
    d->parManId = (RandNext() & 7) + 3;
    d->vel.x = (100.0f * fn_1_2B8CC(-2.0f, 2.0f)) * (1.0 / 60.0);
    d->vel.y = (150.0f + fn_1_2B894(200.0f)) * (1.0 / 60.0);
    d->vel.z = (100.0f * fn_1_2B8CC(-2.0f, 2.0f)) * (1.0 / 60.0);
    scale = thisP->scale;
    PSVECScale(&d->vel, &d->vel, scale);
    d->pos.x = thisP->pos.x;
    d->pos.y = thisP->pos.y;
    d->pos.z = thisP->pos.z;
    d->pos.y = 0.0f;
    d->scale = thisP->scale * (100.0f * (0.4f + fn_1_2B894(0.4f)));
    d->zRot = 0.017453292f * fn_1_2B894(360.0f);
    seed = RandNext();
    d->color.a = 0;
}
#undef fn_1_2B894
#undef fn_1_2B8CC


void fn_1_14968(M753FX *thisP, Vec *pos, f32 scale)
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
    Hu3DModelAttrReset(thisP->model, M753_ATTR_DISPOFF);
    for (i = 0; i < particle->maxCnt; i++, d++) {
        fn_1_14590(thisP, d);
        d->color.a = RandNext();
    }
}

void fn_1_14BC4(HU3D_MODEL *model, Mtx mtx)
{
    fn_1_14EA8(model->hookData, mtx);
}

#undef fn_1_28080
#define fn_1_28080(a0, a1) fn_1_28080((void *)(a0), a1)
M753RIPPLE *fn_1_14D24(M753RIPPLE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_958;
        if (&thisP->rec != 0) {
            if (&thisP->rec != 0) {
                fn_1_28080(&thisP->rec, -1);
            }
        }
        fn_1_24028(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#undef fn_1_28080


/* Blob shadow position. */
void fn_1_14DAC(M753SHADOW *thisP, Vec *pos)
{
    thisP->pos.x = pos->x;
    thisP->pos.y = pos->y;
    thisP->pos.z = pos->z;
}

#undef fn_1_28494
#define fn_1_28494(a0, a1) fn_1_28494((void *)(a0), a1)
void fn_1_14DC8(M753RIPPLE *thisP, s32 cam)
{
    fn_1_28494(&thisP->rec, cam);
}
#undef fn_1_28494


void fn_1_14E48(void)
{
}

#undef fn_1_280C8
#define fn_1_280C8(a0, a1) fn_1_280C8((void *)(a0), a1)
#undef fn_1_28100
#define fn_1_28100(a0, a1) fn_1_28100((void *)(a0), a1)
void fn_1_14E4C(M753SHADOW *thisP, u8 show)
{
    if (show == 1) {
        fn_1_28100(&thisP->rec, M753_ATTR_DISPOFF);
    } else {
        fn_1_280C8(&thisP->rec, M753_ATTR_DISPOFF);
    }
}
#undef fn_1_280C8
#undef fn_1_28100


asm void fn_1_15404(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_11670
}

asm void fn_1_1540C(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_115C8
}

void fn_1_15414(s32 *out, s32 n)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < n; i++) {
        out[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_15818(out, out + n);
    for (j = 0; j < n; j++) {
        out[j] &= 7;
    }
    for (k = 0; k < n; k++) {
    }
}

void fn_1_154C8(s32 *out)
{
    s32 order[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        order[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_15818(order, order + 4);
    for (j = 0; j < 4; j++) {
        order[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 2; l++) {
        out[l] = order[l];
    }
}

void fn_1_155A4(s32 *out)
{
    s32 order[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        order[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_15818(order, order + 4);
    for (j = 0; j < 4; j++) {
        order[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = order[l];
    }
}

void fn_1_15680(s32 *out)
{
    s32 order[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        order[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_15818(order, order + 4);
    for (j = 0; j < 4; j++) {
        order[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = order[l];
    }
}

void fn_1_1575C(s32 *out)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 8; i++) {
        out[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_15818(out, out + 8);
    for (j = 0; j < 8; j++) {
        out[j] &= 7;
    }
    for (k = 0; k < 8; k++) {
    }
}

#pragma cplusplus on
namespace std {
namespace __fn_1_15818 {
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
extern "C" void fn_1_16280(s32 *first, s32 *last);
extern "C" void fn_1_15A7C(s32 *first, s32 *second, s32 *third);
extern "C" s32 *fn_1_15B6C(s32 *first, s32 *last, const before_pivot &pred);
extern "C" s32 *fn_1_15E98(s32 *first, s32 *last, const not_after_pivot &pred);
extern "C" s32 lbl_1_bss_140;
extern "C" s8 lbl_1_bss_144;
extern "C" void fn_1_15818(s32 *first, s32 *last)
{
    for (;;) {
        s32 length = last - first;
        if (length <= 1) {
            return;
        }
        if (length <= 20) {
            fn_1_16280(first, last);
            return;
        }
        if (!lbl_1_bss_144) { /* the static sample offset is set on the first use */
            lbl_1_bss_140 = -4;
            lbl_1_bss_144 = 1;
        }
        s32 *left = first + (length / 4 + lbl_1_bss_140 % 5);
        if (++lbl_1_bss_140 >= 5) {
            lbl_1_bss_140 = -4;
        }
        const s32 cycle = 5;
        s32 *right = first + (length * 3 / 4 + lbl_1_bss_140 % cycle);
        if (++lbl_1_bss_140 >= 5) {
            lbl_1_bss_140 = -4;
        }
        s32 *pivot = last - 1;
        fn_1_15A7C(left, right, pivot);
        sort_less before;
        left = fn_1_15B6C(first, pivot, before_pivot(before, *pivot));
        if (left == first) {
            iter_swap(left, pivot);
            ++left;
            sort_less after;
            left = fn_1_15E98(left, last, not1(after_pivot(after, *first)));
            first = left;
        } else if (left - first < last - left) {
            fn_1_15818(first, left);
            first = left;
        } else {
            fn_1_15818(left, last);
            last = left;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


#define M783_SWAP(a, b)     \
    {                       \
        s32 swapTmp = *(a); \
        *(a) = *(b);        \
        *(b) = swapTmp;     \
    }
void fn_1_15A7C(s32 *a, s32 *b, s32 *c)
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

#pragma cplusplus on
namespace std {
namespace __fn_1_15B6C {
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
extern "C" s32 *fn_1_15B6C(s32 *first, s32 *last, const before_pivot &pred)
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

#pragma cplusplus on
namespace std {
namespace __fn_1_15E98 {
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
extern "C" s32 *fn_1_15E98(s32 *first, s32 *last, const not_after_pivot &pred)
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


void fn_1_16280(s32 *first, s32 *last)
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
                    M753_SWAP(*p, *first);
                }
            }
        }
    }
}

#pragma dont_inline off
HU3D_CAMERA *fn_1_16320(u16 mask)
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

M753SNDVIEW *fn_1_16384(u16 mask)
{
    s32 i;
    M753SNDVIEW *v;

    v = lbl_1_data_9D0;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_9D0;
}

f32 fn_1_163E8(Vec *pos, Vec *out, HU3D_CAMERA *cam, M753SNDVIEW *view)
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

s32 fn_1_1653C(f32 dist)
{
    M753RANGE *r = &lbl_1_data_A90;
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

s16 fn_1_16630(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}

s32 fn_1_16720(s32 id)
{
    return HuAudFXPlay(id);
}

void fn_1_16770(s32 lo, s32 hi, f32 far, f32 near)
{
    M753RANGE *r = &lbl_1_data_A90;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}

#pragma dont_inline reset
void fn_1_1679C(void)
{
}

#pragma dont_inline off
void fn_1_167A0(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M753SNDVIEW *v;
    s32 i;

    v = lbl_1_data_9D0;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}

#pragma dont_inline reset
void fn_1_16800(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_167A0(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_167A0(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_167A0(1, 0x30, 0x40, 0.59999996f);
        fn_1_167A0(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_167A0(5, 0x30, 0x40, 1.2f);
        fn_1_167A0(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_167A0(1, 0x30, 0x38, 0.29999998f);
        fn_1_167A0(2, 0x38, 0x40, 0.29999998f);
        fn_1_167A0(4, 0x40, 0x48, 0.29999998f);
        fn_1_167A0(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}

#pragma dont_inline off
s32 fn_1_16C28(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_16320(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_1653C(PSVECMag(&d));
}

f32 M784_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M753SNDVIEW *view)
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
s16 fn_1_16DAC(u16 mask, Vec *pos)
{
    M753SNDVIEW *view = (M753SNDVIEW *)fn_1_16384(mask);
    Vec out;

    M784_Proj(pos, &out, (HU3D_CAMERA *)fn_1_16320(mask), view);
    return fn_1_16630(&out.x, (s32 *)view);
}

void fn_1_17044(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M753SNDVIEW *view;
    Vec out;
    f32 dist;

    view = (M753SNDVIEW *)fn_1_16384(mask);
    dist = M784_Proj(pos, &out, (HU3D_CAMERA *)fn_1_16320(mask), view);
    *vol = (s16)fn_1_1653C(dist);
    *pan = fn_1_16630(&out.x, (s32 *)view);
}

void fn_1_17424(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_16DAC(mask, pos));
}

void fn_1_176E4(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_16DAC(mask, pos), delay);
}

#pragma cplusplus on
namespace std {
namespace __fn_1_179AC {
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
extern "C" CameraSoundParam lbl_1_data_9D0[16];
extern "C" SoundVolumeCurve lbl_1_data_A90;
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
    CameraSoundParam *param = lbl_1_data_9D0;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_9D0;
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
    SoundVolumeCurve *param = &lbl_1_data_A90;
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
extern "C" void fn_1_179AC(u16 mask, s32 id, const Vec *source)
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
namespace __fn_1_17DA4 {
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
extern "C" CameraSoundParam lbl_1_data_9D0[16];
extern "C" SoundVolumeCurve lbl_1_data_A90;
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
    CameraSoundParam *param = lbl_1_data_9D0;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_9D0;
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
    SoundVolumeCurve *param = &lbl_1_data_A90;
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
extern "C" void fn_1_17DA4(u16 mask, s32 id, const Vec *source, u16 delay)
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

s16 fn_1_181A4(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_16DAC(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}

void fn_1_18474(u16 mask, s32 id, Vec *pos)
{
    CharModelVoicePanSet(id, fn_1_16DAC(mask, pos));
}

s32 fn_1_18734(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_16320(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_1653C(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}

void fn_1_188D4(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_16320(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_1653C(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}

#pragma cplusplus on
namespace std {
namespace __fn_1_18A6C {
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
extern "C" CameraSoundParam lbl_1_data_9D0[16];
extern "C" SoundVolumeCurve lbl_1_data_A90;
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
    CameraSoundParam *param = lbl_1_data_9D0;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_9D0;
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
    SoundVolumeCurve *param = &lbl_1_data_A90;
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
extern "C" void fn_1_18A6C(u16 mask, s32 character, const Vec *source)
{
    CharModelVoicePanSet(character, soundPanAt(mask, source));
    CharModelVoiceVolSet(character, soundVolumeAt(mask, source));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
s32 fn_1_18EB8(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}

void fn_1_18EF0(void)
{
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *self;
    SPRCACHE *m = lbl_1_bss_148;

    if (m == 0) {
        SPRCACHE *n = OpNew(0x10);
        u8 cmp[2];

        if (n != 0) {
            self = n;

            lbl_1_bss_148 = self;
            base = self;
            fn_1_19C9C(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
#undef fn_1_19830
#define fn_1_19830(a0, a1) fn_1_19830((void *)(a0), (void *)(a1))
SPRCACHE *fn_1_18F70(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = H_SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = H_SprRoot(m);

                fn_1_19830(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#undef fn_1_19830


#undef fn_1_19830
#define fn_1_19830(a0, a1) fn_1_19830((void *)(a0), (void *)(a1))
void fn_1_18FF4(void)
{
    SPRCACHE *t = lbl_1_bss_148;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = H_SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = H_SprRoot(m);

                    fn_1_19830(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_148 = NULL;
        }
        OpDelete(m);
    }
}
#undef fn_1_19830


ANIMDATA *fn_1_19090(s32 id)
{
    SPRCACHE *m;
    ANIMDATA *anim;
    SPRPAIR *pr;
    ANIMDATA **vp;
    SPRNODE **er;
    SPRCACHE *a = lbl_1_bss_148;
    SPRCACHE *b = a;
    SPRITER cur;
    SPRITER it;
    SPRITER end;

    m = b;
    fn_1_19724(&it.n, m, &id);
    cur = it;
    er = H_SprRoot(m);
    end.n = (SPRNODE *)er;
    if (cur.n != end.n) {
        pr = &cur.n->pair;
        return pr->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    vp = (ANIMDATA **)&fn_1_195FC(m, &id)->val;
    *vp = anim;
    HuSprAnimLock(anim);
    return anim;
}

#pragma dont_inline on
void fn_1_19150(void)
{
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *self;
    SPRCACHE *m = lbl_1_bss_148;

    if (m == 0) {
        SPRCACHE *n = OpNew(0x10);
        u8 cmp[2];

        if (n != 0) {
            self = n;

            lbl_1_bss_148 = self;
            base = self;
            fn_1_19C9C(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
#undef fn_1_19830
#define fn_1_19830(a0, a1) fn_1_19830((void *)(a0), (void *)(a1))
void fn_1_191D0(void)
{
    SPRCACHE *t = lbl_1_bss_148;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = H_SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = H_SprRoot(m);

                    fn_1_19830(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_148 = NULL;
        }
        OpDelete(m);
    }
}
#undef fn_1_19830


void fn_1_1926C(s32 *ids, s32 count)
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
        a = lbl_1_bss_148;
        b = a;
        m = b;
        m2 = m;
        fn_1_19724(&it.n, m2, &k);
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
            vp = &fn_1_195FC(m3, &k)->val;
            vp2 = vp;
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}

ANIMDATA *fn_1_1935C(s32 id)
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
        SPRCACHE *a = lbl_1_bss_148;
        SPRCACHE *b = a;

        m = b;
    }
    m2 = m;
    fn_1_19724(&it.n, m2, &k);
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
            ANIMDATA **vp = (ANIMDATA **)&fn_1_195FC(m3, &k)->val;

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
namespace __fn_1_19438 {
struct ANIMDATA {
    s16 bankNum;
    s16 patNum;
    s16 bmpNum;
};
typedef pair<const s32, ANIMDATA *> __anim_entry;
typedef __tree<__anim_entry, __map_compare<s32, __anim_entry> > __anim_map;
extern "C" __iterator fn_1_19724(__anim_map *self, const s32 &key);
extern "C" __anim_entry &fn_1_195FC(__anim_map *self, const s32 &key);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" ANIMDATA *HuSprAnimRead(void *data);
extern "C" void HuSprAnimLock(ANIMDATA *anim);
extern "C" void HuSprTexLoad(ANIMDATA *anim, s16 bmp, s16 texMap, s32 wrapS, s32 wrapT, s32 filter);
struct AnimCache {
    __anim_map entries;
    __iterator find(const s32 &key) { return fn_1_19724(&entries, key); }
    __iterator end() { return entries.end(); }
    ANIMDATA *&operator[](const s32 &key) { return fn_1_195FC(&entries, key).second; }
};
extern "C" AnimCache *lbl_1_bss_148;
inline AnimCache *animCache()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_148;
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
extern "C" void fn_1_19438(s32 id, s32 bitmap, s32 texMap, s32 wrapS, s32 wrapT)
{
    ANIMDATA *anim = readAnim(id);
    s32 index = bitmap < 0 ? 0 : (bitmap >= anim->bmpNum ? anim->bmpNum - 1 : bitmap);
    HuSprTexLoad(anim, index, texMap, wrapS, wrapT, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#undef fn_1_19830
#define fn_1_19830(a0, a1) fn_1_19830((void *)(a0), (void *)(a1))
SPRCACHE *fn_1_19580(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = H_SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = H_SprRoot(m);

            fn_1_19830(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#undef fn_1_19830


#pragma cplusplus on
namespace std {
namespace __fn_1_195FC {
extern "C" __int_map::node *fn_1_19CDC(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_195FC(__int_map *self, const s32 &key)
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
        return fn_1_19CDC(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_19724 {
extern "C" __iterator fn_1_19724(__int_map *self, const s32 &key)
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
#undef FN_ERASE3
#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_19830(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_19830(s, (c)->right); \
    } \
    fn_1_1A4A0(fn_1_19C98(s), &(c)->key); \
    fn_1_1A478(fn_1_19C90(s), (c), 1);
#undef FN_ERASE2
#define FN_ERASE2(b) \
    if ((b)->left != 0) { \
        FNNODE *c = (b)->left; \
        FN_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        FNNODE *c = (b)->right; \
        FN_ERASE3(c) \
    } \
    fn_1_19C98(s); \
    fn_1_19C90(s); \
    OpDelete(b);
#undef FN_ERASE1
#define FN_ERASE1(a) \
    if ((a)->left != 0) { \
        FNNODE *b = (a)->left; \
        FN_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        FNNODE *b = (a)->right; \
        FN_ERASE2(b) \
    } \
    fn_1_1A474(s); \
    fn_1_1A470(&s->root); \
    OpDelete(a);
void fn_1_19830(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_19830(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_19830(s, (c)->right);      }      fn_1_1A4A0(fn_1_19C98(s), &(c)->key);      fn_1_1A478(fn_1_19C90((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_19830(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_19830(s, (c)->right);      }      fn_1_1A4A0(fn_1_19C98(s), &(c)->key);      fn_1_1A478(fn_1_19C90((void *)((FNSET *)s)), (c), 1);      }      fn_1_19C98(s);      fn_1_19C90((void *)((FNSET *)s));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_19830(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_19830(s, (c)->right);      }      fn_1_1A4A0(fn_1_19C98(s), &(c)->key);      fn_1_1A478(fn_1_19C90((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_19830(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_19830(s, (c)->right);      }      fn_1_1A4A0(fn_1_19C98(s), &(c)->key);      fn_1_1A478(fn_1_19C90((void *)((FNSET *)s)), (c), 1);      }      fn_1_19C98(s);      fn_1_19C90((void *)((FNSET *)s));      OpDelete(b);      }      fn_1_1A474(s);      fn_1_1A470(&s->root);      OpDelete(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_19830(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_19830(s, (c)->right);      }      fn_1_1A4A0(fn_1_19C98(s), &(c)->key);      fn_1_1A478(fn_1_19C90((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_19830(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_19830(s, (c)->right);      }      fn_1_1A4A0(fn_1_19C98(s), &(c)->key);      fn_1_1A478(fn_1_19C90((void *)((FNSET *)s)), (c), 1);      }      fn_1_19C98(s);      fn_1_19C90((void *)((FNSET *)s));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_19830(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_19830(s, (c)->right);      }      fn_1_1A4A0(fn_1_19C98(s), &(c)->key);      fn_1_1A478(fn_1_19C90((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_19830(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_19830(s, (c)->right);      }      fn_1_1A4A0(fn_1_19C98(s), &(c)->key);      fn_1_1A478(fn_1_19C90((void *)((FNSET *)s)), (c), 1);      }      fn_1_19C98(s);      fn_1_19C90((void *)((FNSET *)s));      OpDelete(b);      }      fn_1_1A474(s);      fn_1_1A470(&s->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}
#undef FN_ERASE3
#undef FN_ERASE2
#undef FN_ERASE1


void *fn_1_19C90(void *p)
{
    return (u8 *)p + 4;
}

void *fn_1_19C98(void *p)
{
    return p;
}

void fn_1_19C9C(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

#pragma cplusplus on
namespace std {
namespace __fn_1_19CDC {
extern "C" char lbl_1_data_ABB[];
extern "C" void fn_1_19E44(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_AA0[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_ABB> __map_lbl_1_data_ABB;
extern "C" __map_lbl_1_data_ABB::node *fn_1_19CDC(__map_lbl_1_data_ABB *self, __map_lbl_1_data_ABB::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_AA0);
    }
    __map_lbl_1_data_ABB::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_19E44(added, self->root());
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
namespace __fn_1_19E44 {
extern "C" void fn_1_1A34C(__node_base *p, __node_base *&root);
extern "C" void fn_1_1A284(__node_base *p, __node_base *&root);
extern "C" void fn_1_19E44(__node_base *p, __node_base *root)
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
                    fn_1_1A34C(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_1A284(p->parent->parent, root);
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
                    fn_1_1A284(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_1A34C(p->parent->parent, root);
            }
        }
    }
    root->set_color(black);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#undef SPR_PARR
#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))
void fn_1_1A284(SPRNODE *x, SPRNODE **root)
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
#undef SPR_PARR


#undef SPR_PARR
#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))
void fn_1_1A34C(SPRNODE *x, SPRNODE **root)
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
#undef SPR_PARR


#pragma dont_inline reset
M753VIEW *fn_1_1A414(M753VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_148 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
void fn_1_1A470(void *p)
{
}

void fn_1_1A474(void *p)
{
}

void fn_1_1A478(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_1A4A0(void *alloc, void *p)
{
}

void *fn_1_1A4A4(s32 size)
{
    void *p;

    switch (lbl_1_rodata_B10) {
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

#pragma optimization_level 4
#pragma dont_inline off
/* Delegate is-set test. */
asm s32 fn_1_1A5F4(M753DELEGATE *m)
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

/* Delegate inequality test: return !(a->adj == b->adj && a->vidx == b->vidx && a->fn == b->fn). */
asm u8 fn_1_1A624(M753DELEGATE *a, M753DELEGATE *b)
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

#pragma optimization_level reset
asm void fn_1_1A660(void)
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

asm void fn_1_1A694(void)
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

asm void fn_1_1A6F0(void)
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

M753DELEGATE *fn_1_1A718(s32 adj, M753DELEGATE *src, M753DELEGATE *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}

void *OpNew(u32 size)
{
    void *p;

    if (lbl_1_bss_150 == 0) {
        fn_1_1A528();
    }
    p = fn_1_1AB88(lbl_1_bss_150, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_AD8, lbl_1_data_AE4, 0x20);
    return p;
}

void *fn_1_1A7BC(u32 size)
{
    void *p;

    if (lbl_1_bss_150 == 0) {
        fn_1_1A528();
    }
    p = fn_1_1AB88(lbl_1_bss_150, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_AD8, lbl_1_data_AE4, 0x20);
    return p;
}

void OpDelete(void *ptr)
{
    lbl_1_bss_150 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_AEC, lbl_1_data_AE4, 0x26);
    fn_1_1A9E8(lbl_1_bss_150, ptr);
}

void fn_1_1A8A0(void *ptr)
{
    lbl_1_bss_150 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_AEC, lbl_1_data_AE4, 0x26);
    fn_1_1A9E8(lbl_1_bss_150, ptr);
}

void *fn_1_1A904(OPHEAP *h, HEAPBLK *blk, s32 size)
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

OPHEAP *fn_1_1A998(void *mem, s32 size)
{
    OPHEAP *h = mem;

    size -= 0xC;
    fn_1_1AB10(h, (u8 *)h + 0xC, size);
    return h;
}

void fn_1_1A9E8(OPHEAP *h, void *p)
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
        fn_1_1AACC(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_1AACC(h, blk);
    }
}

void fn_1_1AACC(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}

void fn_1_1AB10(OPHEAP *h, void *base0, s32 size)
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

void *fn_1_1AB88(OPHEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_1A904(h, fn_1_1ABF0(h, n), n);
}

HEAPBLK *fn_1_1ABF0(OPHEAP *h, s32 size)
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

M753VPAD *fn_1_1AC48(M753VPAD *o, u16 camBit, f32 v)
{
    o->camBit = (u16)camBit;
    fn_1_1B388(&o->angle, -3.1415927f, 3.1415927f, v);
    o->stkX = 0.0f;
    o->stkY = 0.0f;
    o->btnDown = 0;
    o->btn = 0;
    return o;
}

void *fn_1_1ACDC(void *self, s16 del)
{
    if (self) {
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

void fn_1_1AD28(M753VPAD *o, f32 angle)
{
    fn_1_1B1F8(&o->angle, angle);
    o->stkX = 0.0f;
    o->stkY = 0.0f;
    o->btnDown = 0;
    o->btn = 0;
}

void fn_1_1AD90(M753VPAD *o, u32 btn)
{
    o->btn |= btn;
}

void fn_1_1ADA0(M753VPAD *o, u32 btn)
{
    o->btnDown |= btn;
}

void fn_1_1ADB0(M753VPAD *o)
{
    o->btnDown |= PAD_BUTTON_B;
}

void fn_1_1ADC0(M753VPAD *o)
{
    o->btnDown |= PAD_BUTTON_A;
}

void fn_1_1ADD0(M753VPAD *o)
{
    o->btn |= PAD_BUTTON_A;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1ADE0 {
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
extern "C" f32 fn_1_1B234(Heading *self, f32 angle);
extern "C" void fn_1_1B270(Heading *self, f32 angle, f32 rate);
extern "C" f32 fn_1_1B380(Heading *self);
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
extern "C" void fn_1_1ADE0(PadControl *self, const Vec *direction, f32 rate)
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
    halfAngle = fn_1_1B234(&self->heading, angle) / 2.0f;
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
    fn_1_1B270(&self->heading, angle, adjustedAmount);
    self->stickX = radius * sin(fn_1_1B380(&self->heading));
    self->stickY = -radius * cos(fn_1_1B380(&self->heading));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

extern f32 lbl_1_rodata_B8C;
extern f32 lbl_1_rodata_B84;

void fn_1_1B010(M753VPAD *o, MGPLAYER *player)
{
    f32 x;
    f32 x0;
    f32 y;
    f32 y0;
    s32 sx;
    s32 sy;

    x0 = o->stkX / 10.0f;
    if (x0 < -1.0f) {
        x = -1.0f;
    } else if (x0 > 1.0f) {
        x = 1.0f;
    } else {
        x = x0;
    }
    sx = 56.0f * x;
    y0 = o->stkY / 10.0f;
    if (y0 < -1.0f) {
        y = -1.0f;
    } else if (y0 > 1.0f) {
        y = 1.0f;
    } else {
        y = y0;
    }
    sy = 56.0f * y;
    MgPlayerPadSet(player, sx, sy, o->btnDown, o->btn | o->btnDown);
    fn_1_1B1AC(o);
}

void fn_1_1B1AC(M753VPAD *o)
{
    o->stkX *= 0.9;
    o->stkY *= 0.9;
    o->btnDown = 0;
    o->btn = 0;
}

void fn_1_1B1F8(M753WRAP *w, f32 t)
{
    w->val = fn_1_1B2E4(w, t);
}

f32 fn_1_1B234(M753WRAP *w, f32 d)
{
    return fn_1_1B4EC(w, w->val, d);
}

void fn_1_1B270(M753WRAP *w, f32 target, f64 rate)
{
    f32 d = fn_1_1B4EC(w, w->val, target);

    w->val = fn_1_1B2E4(w, w->val + rate * d);
}

f32 fn_1_1B2E4(M753WRAP *w, f32 t)
{
    if (t < w->min) {
        return w->max - (f32)fmod(w->min - t, w->len);
    } else if (t >= w->max) {
        return w->min + (f32)fmod(t - w->max, w->len);
    }
    return t;
}

f32 fn_1_1B380(M753WRAP *w)
{
    return w->val;
}

M753WRAP *fn_1_1B388(M753WRAP *r, f32 a, f32 b, f32 v)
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

#undef M753_WRAP
#define M753_WRAP(out, w, t) \
    do { \
        if ((t) < (w)->min) { \
            (out) = (w)->max - (f32)fmod((w)->min - (t), (w)->len); \
        } else if ((t) >= (w)->max) { \
            (out) = (w)->min + (f32)fmod((t) - (w)->max, (w)->len); \
        } else { \
            (out) = (t); \
        } \
    } while (0)
f32 fn_1_1B4EC(M753WRAP *w, f32 a, f32 b)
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
    if (d < lbl_1_rodata_B58) {
        t = -d;
    } else {
        t = d;
    }
    ad = t;
    if (ad < w->len * lbl_1_rodata_B68) {
        r = d;
    } else {
        r = (w->len - ad) * ((d < lbl_1_rodata_B58) ? 1 : -1);
    }
    return r;
}
#undef M753_WRAP


void fn_1_1B704(M753LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_1BAE8(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

#pragma dont_inline off
void fn_1_1B7C8(M753LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_1BAE8(look, &x, &y, &z);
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
void fn_1_1BA20(M753LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}

void fn_1_1BA8C(M753LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_1BAE8(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}

void fn_1_1BAE8(M753LOOK *look, Vec *x, Vec *y, Vec *z)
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

void fn_1_1BB90(M753LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}

void fn_1_1BBE4(M753LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_1BC4C(look, &d);
}

void fn_1_1BC4C(M753LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}

void fn_1_1BCA0(void *p)
{
#define LK ((M753LOOK *)p)
    LK->up.x = lbl_1_rodata_C00;
    LK->up.y = lbl_1_rodata_C04;
    LK->up.z = lbl_1_rodata_C00;
    LK->pos.x = lbl_1_rodata_C00;
    LK->pos.y = lbl_1_rodata_C00;
    LK->pos.z = lbl_1_rodata_C08;
    LK->target.x = lbl_1_rodata_C00;
    LK->target.y = lbl_1_rodata_C00;
    LK->target.z = lbl_1_rodata_C00;
#undef LK
}

void fn_1_1BD34(M753LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}

void fn_1_1BDA0(M753LOOK *look, Vec *a, Vec *b, f32 t)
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

void fn_1_1BE58(M753CAMENT *e, u16 bit)
{
    Hu3DCameraPosSetV(bit, &e->a, &e->b, &e->c);
}

void fn_1_1BE98(M753CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}

void fn_1_1BED8(M753LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}

#undef fn_1_4404
#define fn_1_4404(a0, a1) ((void *)fn_1_4404((void *)(a0), a1))
f32 fn_1_1BF10(M753LOOK *look, void *b, M753VEC *list)
{
    M753SOLVE s;
    M753SOLVE *sp = &s;
    M753VEC *va = &sp->a;
    M753VEC *va2 = va;
    M753VEC *vb;
    M753VEC *vb2;
    f32 res;

    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_1C304(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        OpDelete(d);
    }
    fn_1_4404(&s.a, 0);
    return res;
}
#undef fn_1_4404


#undef fn_1_4404
#define fn_1_4404(a0, a1) ((void *)fn_1_4404((void *)(a0), a1))
M753SOLVE *fn_1_1BFDC(M753SOLVE *s, s16 del)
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
                fn_1_4404(&s->a, 0);
            }
        }
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}
#undef fn_1_4404


#undef fn_1_4404
#define fn_1_4404(a0, a1) ((void *)fn_1_4404((void *)(a0), a1))
f32 fn_1_1C0A8(M753LOOK *look, void *b, void *target)
{
    M753SOLVE s;
    M753VEC list;
    M753VEC *lp = &list;
    M753VEC *lp2;
    M753SOLVE *sp;
    M753VEC *va;
    M753VEC *va2;
    M753VEC *vb;
    M753VEC *vb2;
    f32 ret;
    f32 res2;
    f32 res;
    void *d2;
    void *d;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_1CFE4(lp2, 1, (s32 *)&target);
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
    fn_1_1C304(&s, look, b, &list);
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;

        OpDelete(d);
    }
    fn_1_4404(&s.a, 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;

        OpDelete(d2);
    }
    return ret;
}
#undef fn_1_4404


#pragma dont_inline reset
M753INTVEC *fn_1_1C1E4(M753INTVEC *thisP, s16 del)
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

M753INTVEC *fn_1_1C278(M753INTVEC *thisP, s16 del)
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
/* Collects the sphere centers and radii into the solver and moves them into view space. */
s32 fn_1_1C394(M753SOLVE *s, M753LOOK *look, M753VEC *arr)
{
    f32 r;
    M753SPHERE **volatile ptmp;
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
    M753SPHERE *sp;
    M753SPHERE ***pd;
    M753SPHERE **pp;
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
    fn_1_44FC((M753VEC *)(&s->a));
    s->b.count = 0;
    fn_1_1D210(&s->a, cnt);
    fn_1_1D0DC((M753VEC *)(&s->b), cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M753SPHERE ***)&arr->data;
        ptmp = (M753SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_C4C) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_3E54((M753VECVEC *)(&s->a), dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        VecInsert((M753INTVEC *)((M753INTVEC *)&s->b), (s32 *)dstB, 1, (s32 *)&r);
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

#pragma dont_inline on
void fn_1_1C304(M753SOLVE *s, M753LOOK *look, void *b, M753VEC *arr)
{
    if (fn_1_1C394(s, look, arr) > 0) {
        fn_1_1C55C(s, b);
        fn_1_1C6FC(s);
        fn_1_1C9D4(s);
        fn_1_1CAA8(s, b);
        fn_1_1CDB8(s, look);
    }
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1C55C {
extern "C" double tan(double x);
extern "C" const f32 lbl_1_rodata_C50; /* one half */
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
extern "C" void fn_1_1C55C(CameraFitter *self, CameraPerspective *perspective)
{
    s32 centerCount = self->centers.size();
    self->targetDepth = self->centers[0].z - self->radii[0];
    for (s32 index = 1; index < centerCount; ++index) {
        self->targetDepth = cameraMin(self->targetDepth, self->centers[index].z - self->radii[index]);
    }
    self->aspect = perspective->width / perspective->height;
    self->halfFovTangent = tan(perspective->fovRadians * lbl_1_rodata_C50);
    self->horizontalSlope = self->aspect * (self->halfFovTangent *
        ((perspective->width - (perspective->marginLeft + perspective->marginRight)) / perspective->width));
    self->verticalSlope = self->halfFovTangent *
        ((perspective->height - (perspective->marginTop + perspective->marginBottom)) / perspective->height);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma optimization_level 0
#pragma optimization_level reset

#pragma cplusplus on
namespace std {
namespace __fn_1_1C6FC {
struct Vec3 {
    f32 x;
    f32 y;
    f32 z;
};
template <class T> struct __span {
    u32 capacity;
    u32 size_;
    T *data;
    T *&storage() { return data; }
    u32 size() const { return size_; }
    T &operator[](u32 index) { return storage()[index]; }
};
struct __float_span : __span<u32> {
    f32 &operator[](u32 index) { return reinterpret_cast<f32 &>(__span<u32>::operator[](index)); }
};
struct CameraFitter {
    f32 distance;
    f32 view[3][4];
    __span<Vec3> centers;
    __float_span radii;
    f32 targetDepth;
    f32 aspect;
    f32 halfFovTangent;
    f32 horizontalSlope;
    f32 verticalSlope;
    f32 left;
    f32 right;
    f32 top;
    f32 bottom;
};
template <class T> inline T cameraMin(T first, T second) { return first < second ? first : second; }
template <class T> inline T cameraMax(T first, T second) { return first > second ? first : second; }
extern "C" void fn_1_1C6FC(CameraFitter *self)
{
    s32 centerCount = self->centers.size();
    self->left = self->centers[0].x;
    self->right = self->centers[0].x;
    self->top = self->centers[0].y;
    self->bottom = self->centers[0].y;
    for (s32 index = 0; index < centerCount; ++index) {
        Vec3 &center = self->centers[index];
        f32 depth = center.z - self->targetDepth;
        if (!(depth < 0.0f)) {
            f32 horizontalRadius = self->horizontalSlope * depth + self->radii[index];
            f32 verticalRadius = self->verticalSlope * depth + self->radii[index];
            self->left = cameraMin(self->left, center.x - horizontalRadius);
            self->right = cameraMax(self->right, center.x + horizontalRadius);
            self->top = cameraMax(self->top, center.y + verticalRadius);
            self->bottom = cameraMin(self->bottom, center.y - verticalRadius);
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma optimization_level 0
#pragma optimization_level reset

static f32 M784_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}
static f32 M784_Max2(f32 a, f32 b)
{
    return M784_Max1(a, b);
}
void fn_1_1C9D4(M753SOLVE *s)
{
    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M784_Max2(s->sx, s->sy);
}

void fn_1_1CAA8(M753SOLVE *s, void *b)
{
#define vp ((M753VPORT *)b)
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
        k = H_M753_Clamp01(vp->biasY);
        s->ymax = s->ymax + (1.0 - k) * extra;
        s->ymin = s->ymin - k * extra;
    } else if (s->sy > s->sx) {
        f32 extra;
        f32 k;

        s->sy = s->ymax - s->ymin;
        s->sx = s->sy * (mx / my);
        extra = s->sx - (s->xmax - s->xmin);
        k = H_M753_Clamp01(vp->biasX);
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
void fn_1_1CDB8(M753SOLVE *s, M753LOOK *look)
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

void fn_1_1CE80(M753VPORT *v)
{
    v->w = lbl_1_rodata_C60;
    v->h = lbl_1_rodata_C64;
    v->mLeft = lbl_1_rodata_C68;
    v->mRight = lbl_1_rodata_C68;
    v->mTop = lbl_1_rodata_C6C;
    v->mBottom = lbl_1_rodata_C6C;
    v->fov = lbl_1_rodata_C70;
    v->biasX = lbl_1_rodata_C50;
    v->biasY = lbl_1_rodata_C50;
}

void fn_1_1CF14(M753VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_C74 * v->fov, near, far, v->w / v->h);
}

void fn_1_1CF8C(M753VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_C78 * v->fov;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1CFE4 {
extern "C" char lbl_1_data_B15[];
extern "C" char lbl_1_data_B00[];
extern "C" void fn_1_1CFE4(__vector<u32, lbl_1_data_B15> *self, u32 count, const u32 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_B00);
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

#pragma cplusplus on
namespace std {
namespace __fn_1_1D0DC {
extern "C" char lbl_1_data_B15[];
extern "C" char lbl_1_data_B4C[];
extern "C" void fn_1_1D0DC(__vector<u32, lbl_1_data_B15> *self, u32 count)
{
    if (count <= self->capacity_ref()) {
        return;
    }
    if (count > self->max_size()) {
        __msl_error(lbl_1_data_B4C);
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

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1D210 {
extern "C" char lbl_1_data_B15[];
extern "C" char lbl_1_data_B4C[];
extern "C" void fn_1_1D210(__vector<__vec3, lbl_1_data_B15> *self, u32 count)
{
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_B4C);
        }
        __vector<__vec3, lbl_1_data_B15> temporary(self->allocator_ref());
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

void fn_1_1D434(M753LOOK *look, M753POSE *pose)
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
void fn_1_1D4D4(M753LOOK *look, M753POSE *pose)
{
    Mtx m;

    fn_1_1BB90(look, m);
    pose->pos.x = look->pos.x;
    pose->pos.y = look->pos.y;
    pose->pos.z = look->pos.z;
    C_QUATMtx(&pose->q, m);
}

void fn_1_1D538(M753LOOK *out, M753POSE *a, M753POSE *b, f32 t)
{
    Mtx m;
    Quaternion q;
    Vec p;
    Vec s1;
    Vec s2;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_CBC - t);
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

void fn_1_1D648(M753LOOK *out, M753LOOK *a, M753LOOK *b, f32 t)
{
    M753POSE pa;
    M753POSE pb;

    fn_1_1D4D4(a, &pa);
    fn_1_1D4D4(b, &pb);
    H_M753_BlendLook(out, &pa, &pb, t);
}

#pragma dont_inline on
M753CAMMOTION *fn_1_1D7B8(M753CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_23F4C(thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_B70;
    thisP->vtbl = lbl_1_data_B70 + 8;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_1D8E0(thisP, bit);
    fn_1_280C8((M753MODELREC *)thisP, 0x40000002);
    return thisP;
}

M753CAMMOTION *fn_1_1D850(M753CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_B70;
        thisP->vtbl = lbl_1_data_B70 + 8;
        Hu3DMotionKill(thisP->motion);
        fn_1_24028(thisP->base, 0);
        if (thisP != 0) {
            fn_1_28080((M753MODELREC *)thisP, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_1D8E0(M753CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_28080((M753MODELREC *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_2845C((M753MODELREC *)thisP, 0);
    fn_1_29224((M753MODELREC *)thisP, lbl_1_rodata_CC0, 1);
}

void fn_1_1D96C(M753CAMMOTION *thisP, u16 bit)
{
    if ((u8)fn_1_1DA1C(thisP)) {
        s16 m = (s16)(s32)((M751MODELREC *)thisP)->model;

        Hu3DCameraMotionOn(m, bit);
    }
}

void fn_1_1D9C8(M753CAMMOTION *thisP)
{
    if ((u8)fn_1_1DA1C(thisP)) {
        s16 m = (s16)(s32)((M751MODELREC *)thisP)->model;

        Hu3DCameraMotionOff(m);
    }
}

s32 fn_1_1DA1C(M753CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}

void fn_1_1DAC8(M753CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_293CC((M753MODELREC *)thisP)) {
        fn_1_28080((M753MODELREC *)thisP, -1);
    }
}

#pragma dont_inline reset
asm void fn_1_1DB28(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_1DAC8
}

asm void fn_1_1DB30(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_1D850
}

#pragma dont_inline on
M753MODELREC *fn_1_1DB38(M753MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_28080((M753MODELREC *)thisP, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline reset
void fn_1_1DB90(void)
{
}

void fn_1_1DB94(void)
{
}

#pragma dont_inline on
void *fn_1_1DB98(void *p)
{
#define P ((M753LOOKEX *)p)
    P->f0 = 0;
    P->f1 = 0;
    P->f2 = 1;
    fn_1_1BCA0(p);
    return p;
#undef P
}

#pragma dont_inline reset
void fn_1_1DBFC(void)
{
}

#pragma dont_inline on
void fn_1_1DC00(M753LOOK *dst, M753LOOK *src)
{
    M753LOOK *self = dst;

    self->pos = src->pos;
    self->up = src->up;
    self->target = src->target;
}

void *fn_1_1DC60(M753EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M753VEC vec;
    M753EVHUB *self = p;
    M753VEC *v1;
    M753VEC *v2;

    fn_1_1FD7C(&self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_22C94((struct M753PQ_s *)&p->queue, &t2, (struct M753PQ_s *)&vec);
    fn_1_22210(&vec, 0);
    lbl_1_bss_158 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_D38;
    return p;
}

#pragma dont_inline off
void *fn_1_1DD18(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_22210(p, 0);
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

#undef fn_1_22210
#define fn_1_22210(a0, a1) fn_1_22210(a0, a1)
void *fn_1_1DD80(M753VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_22210(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#undef fn_1_22210


#undef fn_1_22210
#define fn_1_22210(a0, a1) fn_1_22210(a0, a1)
void *fn_1_1DDE0(M753VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_22210(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#undef fn_1_22210


#undef fn_1_1F448
#define fn_1_1F448(a0, a1) fn_1_1F448((void *)(a0), (void *)(a1))
SPRCACHE *fn_1_1DE38(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = H_SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = H_SprRoot(m);

                fn_1_1F448(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#undef fn_1_1F448


#pragma dont_inline on
u8 *fn_1_1DEBC(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_158 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_22210((M753VEC *)(p + 0x10), 0);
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

                    fn_1_1F448((struct M753EvMap_s *)p, (struct M753EvNode_s *)*q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1DF88 {
extern "C" void fn_1_1FDBC(__ptr_set *self, void *node);
struct __listener_less {
    __listener_less() {}
};
extern "C" void fn_1_2045C(void *self, const __listener_less &compare, const allocator<u32> &alloc);
extern "C" void fn_1_20358(void *self, const void *other);
extern "C" pair<__iterator, bool> fn_1_2021C(void *self, const u32 &value);
struct __set_iterator {
    __iterator cursor;
    __set_iterator(const __iterator &p) : cursor(p) {}
};
struct ReceiverTree {
    u32 words[3];
    __ptr_set &tree() { return reinterpret_cast<__ptr_set &>(*this); }
    ReceiverTree() { fn_1_2045C(this, __listener_less(), allocator<u32>()); }
    ReceiverTree(const ReceiverTree &other) { fn_1_20358(this, &other); }
    ~ReceiverTree()
    {
        if (tree().root()) {
            fn_1_1FDBC(&tree(), tree().root());
        }
    }
};
struct EventReceivers {
    ReceiverTree entries;
    EventReceivers() : entries() {}
    pair<__set_iterator, bool> insert(const u32 &value)
    {
        pair<__iterator, bool> result = fn_1_2021C(&entries, value);
        return pair<__set_iterator, bool>(result.first, result.second);
    }
};
typedef pair<const s32, EventReceivers> __channel;
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
extern "C" pair<s32, EventReceivers> fn_1_21EB8(s32 channel, EventReceivers receivers);
extern "C" __iterator fn_1_1F284(__channel_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1FC28(__channel_map *self, const __channel &value);
struct CEventBroadcaster : __channel_map {
    __iterator find(const s32 &key) { return fn_1_1F284(this, key); }
    pair<__iterator, bool> insert(const __channel &value) { return fn_1_1FC28(this, value); }
};
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_1DF88(CEventBroadcaster *self, s32 channel, u32 listener)
{
    __iterator position = self->find(channel);
    if (position == self->end()) {
        position = self->insert(fn_1_21EB8(channel, EventReceivers())).first;
    }
    __channel_of(position).second.insert(listener);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

EVPAIR *fn_1_1E134(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_1FDBC(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

EVPAIR *fn_1_1E1C8(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_1FDBC(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

void fn_1_1E25C(EVMAP *m, M753FUNCTOR *f)
{
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    EVNODE *e0;
    EVPAIR *pr;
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
        pr = &it->pair;
        s = &pr->set;

        fn_1_1F1E8(s, &f);
        fn_1_1F390(&it);
    }
}

void *fn_1_1E2EC(void *self)
{
    M753EVHUB *hub;

    lbl_1_bss_2C = self;
    hub = OpNew(sizeof(M753EVHUB));
    if (hub != 0) {
        M753EVHUB *h = hub;
        M753VEC vec;
        u8 t2;
        u8 t1;
        u8 t0;
        M753EVHUB *h3;
        M753EVHUB *h2;
        M753VEC *v;
        M753VEC *v2;

        h2 = h;
        fn_1_1FD7C((SPRCACHE *)h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_22C94((struct M753PQ_s *)((M753VEC *)&h->queue), &t2, (struct M753PQ_s *)(&vec));
        fn_1_22210(&vec, 0);
        lbl_1_bss_158 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_D38;
        h3 = h;
        hub = h3;
    }
    return self;
}

void *fn_1_1E3C0(void *self, s16 del)
{
    if (self != 0) {
        M753EVHUB *tmp = lbl_1_bss_158;
        M753EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_158 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_22210(&hub->queue, 0);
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

                        fn_1_1F448((struct M753EvMap_s *)hub, *q1);
                    }
                }
            }
            OpDelete(hub);
        }
        if (self != 0) {
            lbl_1_bss_2C = NULL;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

void EngineUpdateA(void)
{
    M753EVHUB *tmp = lbl_1_bss_158;
    M753EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M753VEC *q;

        t = fn_1_21FF0((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M753QENT *e1 = (M753QENT *)*dp;
            M753QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_1E594(hub, (M753EVMSG *)e);
            fn_1_22B7C(q);
        }
    }
}

#undef EV_FIRE
#define EV_FIRE(hub, mp) \
    { \
        EVNODE *it; \
        EVNODE *tmp; \
        EVNODE *end; \
        EVNODE *e0; \
        \
        fn_1_1F284(&tmp, &(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        end = e0; \
        if (it != end && (it->pair.set.size != 0)) { \
            FNSET *set = &it->pair.set; \
            M753CALLER f; \
            M753CALLER g; \
            M753CALLER ret; \
            FNNODE *i; \
            FNNODE *i0; \
            FNNODE *last; \
            \
            f.fn = (void *)fn_1_1E75C; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_1F390(kp); \
            } \
            ret = g; \
        } else { \
            printf(lbl_1_data_B90, (mp)->key); \
        } \
    }
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1E594 {
extern "C" void fn_1_1F390(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_1E75C(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_B90[];
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_1F390(cursor.position);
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
extern "C" __iterator fn_1_1F284(__channel_map *self, const s32 &key);
extern "C" void fn_1_1E594(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_1F284(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_1E75C), packet));
            return;
        }
    }
    printf(lbl_1_data_B90, packet.channel);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset
#undef EV_FIRE


#pragma cplusplus on
class M753FunctorV {
public:
    virtual ~M753FunctorV() = 0;
    virtual void receive(void *packet) = 0;
};
#pragma cplusplus reset

#pragma dont_inline off

#pragma cplusplus on
extern "C" s32 fn_1_1E75C(M753FUNCTOR *f, void *arg)
{
    ((M753FunctorV *)f)->receive(arg);
    return 0;
}
#pragma cplusplus off

#pragma dont_inline on


#undef EV_FIRE
#define EV_FIRE(hub, mp) \
    { \
        EVNODE *it; \
        EVNODE *tmp; \
        EVNODE *end; \
        EVNODE *e0; \
        \
        fn_1_1F284(&tmp, &(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        end = e0; \
        if (it != end && (it->pair.set.size != 0)) { \
            FNSET *set = &it->pair.set; \
            M753CALLER f; \
            M753CALLER g; \
            M753CALLER ret; \
            FNNODE *i; \
            FNNODE *i0; \
            FNNODE *last; \
            \
            f.fn = (void *)fn_1_1E75C; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_1F390(kp); \
            } \
            ret = g; \
        } else { \
            printf(lbl_1_data_B90, (mp)->key); \
        } \
    }
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1E79C {
extern "C" void fn_1_1F390(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_1E75C(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_B90[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_22C00(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_158;
extern "C" const f32 lbl_1_rodata_D38;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_1F390(cursor.position);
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
extern "C" __iterator fn_1_1F284(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_1F284(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_1E75C), packet));
            return;
        }
    }
    printf(lbl_1_data_B90, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_158; }
extern "C" void fn_1_1E79C(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_D38) {
            fn_1_22C00(&owner->queue, EventEntry(packet, owner->current_time + delay));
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
#undef EV_FIRE


void fn_1_1EA18(void *p)
{
    *(void **)p = &lbl_1_data_140;
    *(void **)p = &lbl_1_data_BC8;
}

typedef struct M784EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M753VEC queue; /* heap of M784QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M784EVHUB;

void *fn_1_1EA34(void *p, s16 del)
{
    M784EVHUB *hub;
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    M784EVHUB *tmp;
    EVNODE *e0;
    EVPAIR *pr;
#define self ((M753FUNCTOR *)p)
    if (self != 0) {
        self->vtbl = &lbl_1_data_BC8;
        tmp = lbl_1_bss_158;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile e1;
            EVNODE *volatile b;
            EVNODE *volatile end;
            EVNODE *it;
            M753FUNCTOR *fp;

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

                fn_1_1F1E8(s, &fp);
                fn_1_1F390(&it);
            }
        }
        if (self != 0) {
            self->vtbl = &lbl_1_data_140;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return p;
#undef self
}

void (*M782Vec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}
void fn_1_1EB20(void *f, s32 key)
{
    M753EVHUB *hub;
    M753EVHUB *tmp = lbl_1_bss_158;

    hub = tmp;
    fn_1_1DF88((EVMAP *)(&hub->map), key, (M753FUNCTOR *)f);
}

#undef EV_FIRE
#define EV_FIRE(hub, mp) \
    { \
        EVNODE *it; \
        EVNODE *tmp; \
        EVNODE *end; \
        EVNODE *e0; \
        \
        fn_1_1F284(&tmp, &(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        end = e0; \
        if (it != end && (it->pair.set.size != 0)) { \
            FNSET *set = &it->pair.set; \
            M753CALLER f; \
            M753CALLER g; \
            M753CALLER ret; \
            FNNODE *i; \
            FNNODE *i0; \
            FNNODE *last; \
            \
            f.fn = (void *)fn_1_1E75C; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_1F390(kp); \
            } \
            ret = g; \
        } else { \
            printf(lbl_1_data_B90, (mp)->key); \
        } \
    }
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1EB74 {
extern "C" void fn_1_1F390(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_1E75C(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_B90[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_22C00(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_158;
extern "C" const f32 lbl_1_rodata_D38;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_1F390(cursor.position);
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
extern "C" __iterator fn_1_1F284(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_1F284(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_1E75C), packet));
            return;
        }
    }
    printf(lbl_1_data_B90, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_158; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_D38) {
            fn_1_22C00(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_1EB74(s32 channel, u32 value, void *context, f32 delay)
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
#undef EV_FIRE


#undef EV_FIRE
#define EV_FIRE(hub, mp) \
    { \
        EVNODE *it; \
        EVNODE *tmp; \
        EVNODE *end; \
        EVNODE *e0; \
        \
        fn_1_1F284(&tmp, &(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        end = e0; \
        if (it != end && (it->pair.set.size != 0)) { \
            FNSET *set = &it->pair.set; \
            M753CALLER f; \
            M753CALLER g; \
            M753CALLER ret; \
            FNNODE *i; \
            FNNODE *i0; \
            FNNODE *last; \
            \
            f.fn = (void *)fn_1_1E75C; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_1F390(kp); \
            } \
            ret = g; \
        } else { \
            printf(lbl_1_data_B90, (mp)->key); \
        } \
    }
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __SeqLog {
extern "C" void fn_1_1F390(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_1E75C(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_B90[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_22C00(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_158;
extern "C" const f32 lbl_1_rodata_D38;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_1F390(cursor.position);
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
extern "C" __iterator fn_1_1F284(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_1F284(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_1E75C), packet));
            return;
        }
    }
    printf(lbl_1_data_B90, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_158; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_D38) {
            fn_1_22C00(&owner->queue, EventEntry(packet, owner->current_time + delay));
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
#undef EV_FIRE


#pragma dont_inline off
#undef fn_1_1F448
#define fn_1_1F448(a0, a1) fn_1_1F448((void *)(a0), (void *)(a1))
SPRCACHE *fn_1_1F0F0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = H_SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = H_SprRoot(m);

            fn_1_1F448(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#undef fn_1_1F448


#undef fn_1_1FDBC
#define fn_1_1FDBC(a0, a1) fn_1_1FDBC((void *)(a0), (void *)(a1))
SPRCACHE *fn_1_1F16C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = H_SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = H_SprRoot(m);

            fn_1_1FDBC(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#undef fn_1_1FDBC


#pragma dont_inline on
u8 fn_1_1F1E8(FNSET *s, M753FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_2049C(&tmp, s, key);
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

        fn_1_20F9C(s, px);
    }
    return 1;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1F284 {
extern "C" __iterator fn_1_1F284(__int_map *self, const s32 &key)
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
#undef IT
#define IT ((FNNODE **)itp)
#pragma dont_inline off
void fn_1_1F390(void *itp)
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
#pragma dont_inline on
#undef IT


#undef FN_ERASE3
#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1FDBC(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1FDBC(s, (c)->right); \
    } \
    fn_1_22044(fn_1_1FC18(s), &(c)->key); \
    fn_1_2201C(fn_1_1FC10(s), (c), 1);
#undef FN_ERASE2
#define FN_ERASE2(b) \
    if ((b)->left != 0) { \
        FNNODE *c = (b)->left; \
        FN_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        FNNODE *c = (b)->right; \
        FN_ERASE3(c) \
    } \
    fn_1_1FC18(s); \
    fn_1_1FC10(s); \
    OpDelete(b);
#undef FN_ERASE1
#define FN_ERASE1(a) \
    if ((a)->left != 0) { \
        FNNODE *b = (a)->left; \
        FN_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        FNNODE *b = (a)->right; \
        FN_ERASE2(b) \
    } \
    fn_1_2200C(s); \
    fn_1_22008(&s->root); \
    OpDelete(a);
#undef EV_ERASE3
#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1F448(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1F448(m, (c)->right); \
    } \
    fn_1_22070(fn_1_1FC24(m), &(c)->pair); \
    fn_1_22048(fn_1_1FC1C(m), (c), 1);
#undef EV_ERASE2
#define EV_ERASE2(b) \
    if ((b)->left != 0) { \
        EVNODE *c = (b)->left; \
        EV_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        EVNODE *c = (b)->right; \
        EV_ERASE3(c) \
    } \
    fn_1_1FC24(m); \
    fn_1_1E134(&(b)->pair, -1); \
    fn_1_1FC1C(m); \
    OpDelete(b);
#undef EV_ERASE1
#define EV_ERASE1(a) \
    if ((a)->left != 0) { \
        EVNODE *b = (a)->left; \
        EV_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        EVNODE *b = (a)->right; \
        EV_ERASE2(b) \
    } \
    fn_1_22018(m); \
    if (&(a)->pair != 0) { \
        fn_1_21F10(&(a)->pair.set, -1); \
    } \
    fn_1_22014(&m->root); \
    OpDelete(a);
#pragma dont_inline off
#pragma optimization_level 0
#undef s
#undef FN_ERASE1
#undef FN_ERASE2
#undef FN_ERASE3
#undef EV_ERASE1
#undef EV_ERASE2
#undef EV_ERASE3
/* EVMAP subtree erase (post order). */
#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1FDBC(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1FDBC(s, (c)->right); \
    } \
    fn_1_22044(fn_1_1FC18(s), &(c)->key); \
    fn_1_2201C(fn_1_1FC10(s), (c), 1);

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
    fn_1_1FC18(s); \
    (void)(b); \
    fn_1_1FC10(s); \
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
    fn_1_2200C(s); \
    (void)(a); \
    fn_1_22008(&s->root); \
    OpDelete(a);

#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1F448(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1F448(m, (c)->right); \
    } \
    fn_1_22070(fn_1_1FC24(m), &(c)->pair); \
    fn_1_22048(fn_1_1FC1C(m), (c), 1);

#define EV_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        EV_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        EV_ERASE3(C1) \
    } \
    fn_1_1FC24(m); \
    fn_1_1E134(&(b)->pair, -1); \
    fn_1_1FC1C(m); \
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
    fn_1_22018(m); \
    if (&(a)->pair != 0) { \
        fn_1_21F10((void *)(&(a)->pair.set), -1); \
    } \
    fn_1_22014(&m->root); \
    OpDelete(a);

#define s (&n->pair.set)
void fn_1_1F448(EVMAP *m, EVNODE *n)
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
                    tc = fn_1_22010(&(&n->pair.set)->root);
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
#undef FN_ERASE3
#undef FN_ERASE2
#undef FN_ERASE1
#undef EV_ERASE3
#undef EV_ERASE2
#undef EV_ERASE1


void *fn_1_1FC10(void *p)
{
    return (u8 *)p + 4;
}

void *fn_1_1FC18(void *p)
{
    return p;
}

void *fn_1_1FC1C(void *p)
{
    return (u8 *)p + 4;
}

void *fn_1_1FC24(void *p)
{
    return p;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1FC28 {
extern "C" const bool lbl_1_data_BDA;
extern "C" const bool lbl_1_data_BDB;
extern "C" __int_map::node *fn_1_20584(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1FC28(__int_map *self, const __int_pair &value)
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
        p = fn_1_20584(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_BDA);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_BDB);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
void fn_1_1FD7C(void *pv, u8 *a, u8 *b)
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

#undef FN_ERASE3

#undef FN_ERASE2

#undef FN_ERASE1

void fn_1_1FDBC(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1FDBC(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1FDBC(s, (c)->right);      }      fn_1_22044(fn_1_1FC18(s), &(c)->key);      fn_1_2201C(fn_1_1FC10((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1FDBC(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1FDBC(s, (c)->right);      }      fn_1_22044(fn_1_1FC18(s), &(c)->key);      fn_1_2201C(fn_1_1FC10((void *)((FNSET *)s)), (c), 1);      }      fn_1_1FC18(s);      fn_1_1FC10((void *)((FNSET *)s));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1FDBC(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1FDBC(s, (c)->right);      }      fn_1_22044(fn_1_1FC18(s), &(c)->key);      fn_1_2201C(fn_1_1FC10((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1FDBC(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1FDBC(s, (c)->right);      }      fn_1_22044(fn_1_1FC18(s), &(c)->key);      fn_1_2201C(fn_1_1FC10((void *)((FNSET *)s)), (c), 1);      }      fn_1_1FC18(s);      fn_1_1FC10((void *)((FNSET *)s));      OpDelete(b);      }      fn_1_2200C(s);      fn_1_22008(&s->root);      OpDelete(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1FDBC(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1FDBC(s, (c)->right);      }      fn_1_22044(fn_1_1FC18(s), &(c)->key);      fn_1_2201C(fn_1_1FC10((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1FDBC(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1FDBC(s, (c)->right);      }      fn_1_22044(fn_1_1FC18(s), &(c)->key);      fn_1_2201C(fn_1_1FC10((void *)((FNSET *)s)), (c), 1);      }      fn_1_1FC18(s);      fn_1_1FC10((void *)((FNSET *)s));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1FDBC(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1FDBC(s, (c)->right);      }      fn_1_22044(fn_1_1FC18(s), &(c)->key);      fn_1_2201C(fn_1_1FC10((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1FDBC(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1FDBC(s, (c)->right);      }      fn_1_22044(fn_1_1FC18(s), &(c)->key);      fn_1_2201C(fn_1_1FC10((void *)((FNSET *)s)), (c), 1);      }      fn_1_1FC18(s);      fn_1_1FC10((void *)((FNSET *)s));      OpDelete(b);      }      fn_1_2200C(s);      fn_1_22008(&s->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}
#undef FN_ERASE3
#undef FN_ERASE2
#undef FN_ERASE1


#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_2021C {
extern "C" const bool lbl_1_data_BD8;
extern "C" const bool lbl_1_data_BD9;
extern "C" __ptr_set::node *fn_1_206C4(__ptr_set *self, __ptr_set::node *parent, bool left, bool first, const u32 &value);
extern "C" pair<__iterator, bool> fn_1_2021C(__ptr_set *self, const u32 &value)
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
        p = fn_1_206C4(self, static_cast<__ptr_set::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_BD8);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_BD9);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


#pragma dont_inline on
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_20358 {
extern "C" __ptr_set::node *fn_1_20810(__ptr_set *self, const __ptr_set::node *p);
extern "C" __ptr_set *fn_1_20358(__ptr_set *self, const __ptr_set &other)
{
    self->allocation_count.second_ = other.allocation_count.second_;
    self->node_root.second_ = other.node_root.second_;
    self->ordering_first.second_ = other.ordering_first.second_;
    if (other.root() != 0) {
        self->root() = fn_1_20810(self, other.root());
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

void fn_1_2045C(FNSET *s, u8 *a, u8 *b)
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

#pragma cplusplus on
namespace std {
namespace __fn_1_2049C {
extern "C" __iterator fn_1_2049C(__ptr_set *self, const u32 &key)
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
namespace __fn_1_20584 {
extern "C" char lbl_1_data_BF1[];
extern "C" void fn_1_19E44(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_C0B[];
struct __event_pair {
    s32 first;
    __ptr_set second;
};
extern "C" void fn_1_2209C(void *self, __event_pair *storage, const __event_pair &value);
typedef __tree<__event_pair, __map_compare<s32, __event_pair >, lbl_1_data_BF1> __map_lbl_1_data_BF1;
extern "C" __map_lbl_1_data_BF1::node *fn_1_20584(__map_lbl_1_data_BF1 *self, __map_lbl_1_data_BF1::node *parent, bool left, bool first, const __event_pair &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_C0B);
    }
    __map_lbl_1_data_BF1::node *added = self->node_alloc().allocate(1);
    fn_1_2209C(&self->alloc(), &added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_19E44(added, self->root());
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
namespace __fn_1_206C4 {
extern "C" char lbl_1_data_BF1[];
extern "C" void fn_1_19E44(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_C0B[];
typedef __tree<u32, less<u32>, lbl_1_data_BF1> __set_lbl_1_data_BF1;
extern "C" __set_lbl_1_data_BF1::node *fn_1_206C4(__set_lbl_1_data_BF1 *self, __set_lbl_1_data_BF1::node *parent, bool left, bool first, const u32 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_C0B);
    }
    __set_lbl_1_data_BF1::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_19E44(added, self->root());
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

#undef FN_COPY3
#define FN_COPY3(c, s, par, fld) \
    c = fn_1_221AC(fn_1_1FC10(dst), 1, 0); \
    c->right = c->left = 0; \
    if ((s)->left != 0) { \
        c->left = fn_1_20810(dst, (s)->left); \
        fn_1_20F88(&c->left->parent, (u32)c); \
    } \
    if ((s)->right != 0) { \
        c->right = fn_1_20810(dst, (s)->right); \
        fn_1_20F88(&c->right->parent, (u32)c); \
    } \
    fn_1_22178(fn_1_1FC18(dst), (s32 *)&c->key, (s32 *)&(s)->key); \
    fn_1_20F2C(c, fn_1_20F58(s)); \
    { \
        FNNODE *t = c; \
        u32 *q; \
        par->fld = t; \
        q = &par->fld->parent; \
        *q = (u32)par | (*q & 1); \
    }
#undef FN_COPY2
#define FN_COPY2(p, s, par, fld, ca, cb) \
    { \
        FNNODE *tmp = OpNew(0x10); \
        if (tmp == 0) { \
            fn_1_23240(lbl_1_data_BF1); \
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
        M753FUNCTOR **kp = &p->key; \
        fn_1_1FC18(dst); \
        kp = fn_1_23238(4, kp); \
        if (kp != 0) { \
            *kp = (s)->key; \
        } \
    } \
    { \
        u8 red = fn_1_20F58(s); \
        fn_1_20F00(&p->parent, red != 0); \
    } \
    { \
        FNNODE *t = p; \
        u32 *q; \
        par->fld = t; \
        q = &par->fld->parent; \
        *q = (u32)par | (*q & 1); \
    }
FNNODE *fn_1_20810(FNSET *dst, FNNODE *src)
{
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M753FUNCTOR **volatile vb0;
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
    M753FUNCTOR **volatile v80;
    M753FUNCTOR **volatile v7c;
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
    M753FUNCTOR **volatile v50;
    M753FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M753FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M753FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M753FUNCTOR **volatile v10;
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
        fprintf(&__files[2], lbl_1_data_BF1);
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
            fn_1_23240(lbl_1_data_BF1);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_221AC(fn_1_1FC10(dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_20810(dst, ls1->left);
                fn_1_20F88(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_20810(dst, ls1->right);
                fn_1_20F88(&c3a->right->parent, (u32)c3a);
            }
            fn_1_22178(fn_1_1FC18(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_20F2C(c3a, fn_1_20F58(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_221AC(fn_1_1FC10(dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_20810(dst, ls2->left);
                fn_1_20F88(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_20810(dst, ls2->right);
                fn_1_20F88(&c3b->right->parent, (u32)c3b);
            }
            fn_1_22178(fn_1_1FC18(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_20F2C(c3b, fn_1_20F58(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_1FC18(dst);
        if ((v80 = fn_1_23238(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M753FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_20F58(s2a);
        v2c = v78 = p2a;
        fn_1_20F00(&v78->parent, v0b != 0);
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
            fn_1_23240(lbl_1_data_BF1);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_221AC(fn_1_1FC10(dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_20810(dst, ls3->left);
                fn_1_20F88(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_20810(dst, ls3->right);
                fn_1_20F88(&c3c->right->parent, (u32)c3c);
            }
            fn_1_22178(fn_1_1FC18(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_20F2C(c3c, fn_1_20F58(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_221AC(fn_1_1FC10(dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_20810(dst, ls4->left);
                fn_1_20F88(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_20810(dst, ls4->right);
                fn_1_20F88(&c3d->right->parent, (u32)c3d);
            }
            fn_1_22178(fn_1_1FC18(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_20F2C(c3d, fn_1_20F58(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_1FC18(dst);
        if ((v50 = fn_1_23238(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M753FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_20F58(s2b);
        v14 = v48 = p2b;
        fn_1_20F00(&v48->parent, v0a != 0);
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
#undef FN_COPY3
#undef FN_COPY2


void fn_1_20F00(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}

void fn_1_20F2C(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}

u8 fn_1_20F58(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}

void fn_1_20F88(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_20F9C {
extern "C" void fn_1_210D8(__node_base *removed, __node_base *root);
extern "C" void fn_1_20F9C(__ptr_set *self, __iterator p)
{
    __ptr_set::node *victim = static_cast<__ptr_set::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__ptr_set::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_210D8(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on

#undef RB_PAR
#define RB_PAR(n) ((FNNODE *)((n)->parent & ~1u))
#undef RB_RED
#define RB_RED(n) (((n)->parent & 1) != 0)
#undef RB_SETPAR
#define RB_SETPAR(n, p) ((n)->parent = (u32)(p) | ((n)->parent & 1))
#undef RB_SETRED
#define RB_SETRED(n) ((n)->parent |= 1)
#undef RB_SETBLK
#define RB_SETBLK(n) ((n)->parent &= ~1u)
#undef RB_ROTL

#undef RB_ROTR

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_210D8 {
extern "C" void fn_1_210D8(__node_base *removed, __node_base *root)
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
#undef RB_PAR
#undef RB_RED
#undef RB_SETPAR
#undef RB_SETRED
#undef RB_SETBLK
#undef RB_ROTL
#undef RB_ROTR


EVPAIR *fn_1_21EB8(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_20358(dst, set);
    return self;
}

#pragma dont_inline off
void *fn_1_21F10(void *sv, s16 del)
{
#define S ((FNSET *)sv)
    if (S != 0) {
        if (S != 0) {
            FNNODE **p = H_FnRoot(S);

            if (*p != 0) {
                FNNODE **q = H_FnRoot(S);

                fn_1_1FDBC(S, *q);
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
M753VIEW *fn_1_21F94(M753VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_2C = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
f32 fn_1_21FF0(f32 x)
{
    return lbl_1_rodata_D60 * x;
}

void fn_1_22008(void *p)
{
}

void fn_1_2200C(void *p)
{
}

void *fn_1_22010(void *p)
{
    return p;
}

void fn_1_22014(void *p)
{
}

void fn_1_22018(void *p)
{
}

void fn_1_2201C(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_22044(void *alloc, void *p)
{
}

void fn_1_22048(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_22070(void *alloc, void *elem)
{
    fn_1_1E134(elem, -1);
}

void fn_1_2209C(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_220F0(p, srcv);
    }
}

EVPAIR *fn_1_220F0(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_2213C(&dst->set, &src->set);
    return dst;
}

FNSET *fn_1_2213C(FNSET *dst, FNSET *src)
{
    fn_1_20358(dst, src);
    return dst;
}

void fn_1_22178(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}

void *fn_1_221AC(void *alloc, u32 n, void *hint)
{
    void *p = OpNew(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_BF1);
        fn_800F6464();
    }
    return p;
}

M753VEC *fn_1_22210(M753VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_2229C(v);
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

#pragma cplusplus on
namespace std {
namespace __fn_1_2229C {
extern "C" void fn_1_2229C(__vector<__words<4> > *self)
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
#undef QENT_COPY
#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_222F8 {
extern "C" char lbl_1_data_BDC[];
extern "C" char lbl_1_data_BF1[];
extern "C" void fn_1_222F8(__vector<EventEntry, lbl_1_data_BF1> *self, const EventEntry *first, const EventEntry *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (self->size_ > self->max_size()) {
        __msl_error(lbl_1_data_BDC);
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
#undef QENT_COPY


#undef QENT_COPY
#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_22478 {
extern "C" char lbl_1_data_BF1[];
extern "C" char lbl_1_data_C26[];
extern "C" void fn_1_22478(__vector<EventEntry, lbl_1_data_BF1> *self, EventEntry *position, u32 count, const EventEntry &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_C26);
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
            __vector<EventEntry, lbl_1_data_BF1> temporary(self->allocator_ref());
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
#undef QENT_COPY


#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_22B7C {
struct __queue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_22EA0(EventEntry *first, EventEntry *last, less<EventEntry> compare);
extern "C" void fn_1_22B7C(__queue *self)
{
    fn_1_22EA0(self->c.begin(), self->c.end(), self->comp);
    self->c.pop_back();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

void fn_1_22C00(M753VEC *qv, M753QENT *volatile ent)
{
#define Q ((M753PQ *)((M753VEC *)qv))
    M753QENT **pd = &Q->data;
    M753QENT *end = *pd + Q->count;
    u8 c;
    u8 *pc;
    M753QENT **pd2;
    M753QENT *last;
    M753QENT **pd3;
    M753QENT *first;

    fn_1_22478(((M753VEC *)qv), end, 1, ((M753QENT *)ent));
    c = Q->cmp;
    pc = &c;
    pd2 = &Q->data;
    last = *pd2 + Q->count;
    pd3 = &Q->data;
    first = *pd3;
    fn_1_22D78(first, last, pc);
#undef Q
}

M753PQ *fn_1_22C94(M753PQ *v, u8 *volatile cmp, M753PQ *src)
{
    M753QENT **pd1;
    M753QENT **pd2;
    M753QENT **pd3;
    M753QENT **pd4;
    M753PQ *self = v;
    M753PQ *self2 = self;
    M753PQ *srcv = src;
    M753PQ *volatile src2 = srcv;
    u8 *pc1;
    M753QENT *last;
    M753QENT *first;
    u8 *pc2;
    M753QENT *mlast;
    M753QENT *mfirst;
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
    fn_1_222F8((M753VEC *)self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = &v->data;
    mlast = *pd3 + v->count;
    pd4 = &v->data;
    mfirst = *pd4;
    fn_1_22FC4(mfirst, mlast, pc2);
    return v;
}

#pragma dont_inline off
#undef QENT_COPY
#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;
#undef QENT_TMP
#define QENT_TMP(t, s)     (t).msg = (s)->msg;     (t).time = (s)->time;
static u8 QEntGt(M753QENT *a, M753QENT *b)
{
    u32 r = a->time > b->time;

    return r;
}
void fn_1_22D78(M753QENT *first, M753QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M753QENT *pp;
    M753QENT *cp;

    if (n >= 2) {
        n--;
        parent = (n - 1) / 2;
        pp = first + parent;
        cp = first + n;
        if (QEntGt(pp, cp)) {
            M753QENT tmp;

            (tmp).msg = (cp)->msg;      (tmp).time = (cp)->time;
            do {
                (cp)->msg.key = (pp)->msg.key;      (cp)->msg.b = (pp)->msg.b;      (cp)->msg.c = (pp)->msg.c;      (cp)->time = (pp)->time;
                cp = pp;
                if (cp == first) {
                    break;
                }
                parent--;
                parent /= 2;
                pp = first + parent;
            } while (QEntGt(pp, &tmp));
            (cp)->msg.key = (&tmp)->msg.key;      (cp)->msg.b = (&tmp)->msg.b;      (cp)->msg.c = (&tmp)->msg.c;      (cp)->time = (&tmp)->time;
        }
    }
}
#undef QENT_COPY
#undef QENT_TMP


#undef QENT_COPY
#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;
#undef QENT_TMP
#define QENT_TMP(t, s)     (t).msg = (s)->msg;     (t).time = (s)->time;
void fn_1_22EA0(M753QENT *first, M753QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    M753QENT t2;
    M753QENT t1;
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
            fn_1_2314C(first, n, 0, &t2, pc);
        }
    }
}
#undef QENT_COPY
#undef QENT_TMP


#undef QENT_COPY
#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;
#undef QENT_TMP
#define QENT_TMP(t, s)     (t).msg = (s)->msg;     (t).time = (s)->time;
static inline void H_HeapAdjust(M753QENT *first, s32 len, s32 hole, M753QENT *val, u8 cmp)
{
    u8 *pc = &cmp;

    fn_1_2314C(first, len, hole, val, pc);
}

void fn_1_22FC4(M753QENT *first, M753QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M753QENT *pp;
    M753QENT *cr;
    M753QENT *cl;
    s32 ci;
    s32 child;
    M753QENT *cp;

    if (n >= 2) {
        parent = (n - 2) / 2;
        pp = first + parent;
        ci = (parent + 1) * 2;
        cr = first + ci;
        cl = cr - 1;
        child = ci;
        cp = cr;
        if (ci == n || H_QEntGt(cr, cl)) {
            child--;
            cp = cl;
        }
        for (;;) {
            if (H_QEntGt(pp, cp)) {
                M753QENT tmp;

                QENT_TMP(tmp, pp)
                QENT_COPY(pp, cp)
                H_HeapAdjust(first, n, child, &tmp, *cmp);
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
            if (H_QEntGt(cr, cl)) {
                child--;
                cp = cl;
            }
        }
    }
}
#undef QENT_COPY
#undef QENT_TMP


#pragma dont_inline on
#undef QENT_COPY
#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;
#pragma dont_inline off
void fn_1_2314C(M753QENT *first, s32 len, s32 hole, M753QENT *val, u8 *cmp)
{
    M753QENT *dst = first + hole;
    s32 child = (hole + 1) * 2;
    M753QENT *cp;

    while (child <= len) {
        cp = first + child;
        if (child == len || QEntGt(cp, cp - 1)) {
            child--;
            cp--;
        }
        if (QEntGt(val, cp)) {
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
#undef QENT_COPY


void *fn_1_23238(s32 size, void *p)
{
    return p;
}

void fn_1_23240(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}

#undef fn_1_1EA18
#define fn_1_1EA18(a0) fn_1_1EA18(a0)
#undef fn_1_1EB20
#define fn_1_1EB20(a0, a1) fn_1_1EB20(a0, a1)
M753LISTENER *fn_1_2327C(M753LISTENER *self, s32 key)
{
    fn_1_1EA18(self);
    self->vtbl = lbl_1_data_C48;
    {
        void *p = OpNew(sizeof(TREE));
        void *mp;

        if (p != 0) {
            u8 cb;
            u8 ca;
            TREE *t = p;
            TREE *res;
            TREE *base = t;

            fn_1_23D9C(base, &ca, &cb);
            res = t;
            p = res;
        }
        mp = p;
        self->map = mp;
    }
    fn_1_1EB20(self, key);
    return self;
}
#undef fn_1_1EA18
#undef fn_1_1EB20


#undef fn_1_1EA34
#define fn_1_1EA34(a0, a1) fn_1_1EA34(a0, a1)
#undef fn_1_2385C
#define fn_1_2385C(a0, a1) fn_1_2385C((void *)(a0), (void *)(a1))
#undef fn_1_2385C
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_23310 {
struct Callback {
    virtual ~Callback();
    virtual void call(const s32 *event);
};
typedef pair<const s32, Callback *> __callback_entry;
typedef __tree<__callback_entry, __map_compare<s32, __callback_entry> > __callback_map;
/* M753LISTENER seen as the framework's event broadcaster. */
struct Registry {
    void *vtable;
    __callback_map *map;
    __callback_map &callbacks() { return *map; }
};
inline __callback_entry &__callback_of(const __iterator &p)
{
    return static_cast<__callback_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_1F390(const __node_base *&position);
extern "C" void *lbl_1_data_C48[];
extern "C" void fn_1_2385C(__callback_map *self, void *node);
extern "C" void fn_1_1EA34(Registry *self, s16 mode);
extern "C" Registry *fn_1_23310(Registry *self, s16 mode)
{
    if (self) {
        self->vtable = lbl_1_data_C48;
        __callback_map &map = self->callbacks();
        __iterator position = map.begin();
        __iterator finish = map.end();
        for (; !(position == finish); fn_1_1F390(position.position)) {
            delete __callback_of(position).second;
        }
        if (&self->map) {
            __callback_map *old = self->map;
            if (old) {
                if (old) {
                    if (old) {
                        if (old->root()) {
                            fn_1_2385C(old, old->root());
                        }
                    }
                }
                OpDelete(old);
            }
        }
        fn_1_1EA34(self, 0);
        if (mode > 0) {
            OpDelete(self);
        }
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#define fn_1_2385C(a0, a1) fn_1_2385C((void *)(a0), (void *)(a1))
#undef fn_1_1EA34
#undef fn_1_2385C


#pragma dont_inline reset
void fn_1_23450(M753LISTENER *self, void *obj, s32 key)
{
    TREEPAIR pair;
    TREENODE *res;
    TREE *m;
    TREE *t;

    pair.key = key;
    pair.val = obj;
    t = self->map;
    m = t;
    fn_1_23CC8(&res, m, &pair);
}

#pragma dont_inline on
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_234B8 {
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
extern "C" void fn_1_1F390(const __node_base *&position);
extern "C" __iterator fn_1_2372C(__callback_map *self, const s32 &key);
extern "C" __iterator fn_1_237C4(__callback_map *self, const s32 &key);
extern "C" void fn_1_234B8(Registry *self, const s32 *event)
{
    __callback_map &map = self->callbacks();
    __iterator position = fn_1_2372C(&map, event[1]);
    __iterator finish = fn_1_237C4(&map, event[1]);
    for (; !(position == finish); fn_1_1F390(position.position)) {
        __callback_of(position).second->call(event);
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

#pragma dont_inline reset
#undef fn_1_2385C
#define fn_1_2385C(a0, a1) fn_1_2385C((void *)(a0), (void *)(a1))
static SPRNODE **SprRoot(SPRCACHE *m)
{
    return &m->root;
}
void *fn_1_23560(void **pp, s16 del)
{
    if (pp != 0) {
        SPRCACHE *m = *pp;

        if (m != 0) {
            if (m != 0) {
                if (m != 0) {
                    SPRNODE **p = SprRoot(m);

                    if (*p != 0) {
                        SPRNODE **q = SprRoot(m);

                        fn_1_2385C((FNSET *)m, (FNNODE *)(*q));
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
#undef fn_1_2385C


#pragma dont_inline off
#undef fn_1_2385C
#define fn_1_2385C(a0, a1) fn_1_2385C((void *)(a0), (void *)(a1))
SPRCACHE *fn_1_23600(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = H_SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = H_SprRoot(m);

                fn_1_2385C(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#undef fn_1_2385C


#pragma dont_inline on
void fn_1_23684(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_236AC(void *alloc, void *p)
{
}

#pragma dont_inline off
#undef fn_1_2385C
#define fn_1_2385C(a0, a1) fn_1_2385C((void *)(a0), (void *)(a1))
SPRCACHE *fn_1_236B0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = H_SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = H_SprRoot(m);

            fn_1_2385C(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#undef fn_1_2385C


#pragma dont_inline reset
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_2372C {
extern "C" __iterator fn_1_2372C(__int_map *self, const s32 &key)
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

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_237C4 {
extern "C" __iterator fn_1_237C4(__int_map *self, const s32 &key)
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
#undef FN_ERASE3
#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_2385C(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_2385C(s, (c)->right); \
    } \
    fn_1_236AC(fn_1_23CC4(s), &(c)->key); \
    fn_1_23684(fn_1_23CBC(s), (c), 1);
#undef FN_ERASE2
#define FN_ERASE2(b) \
    if ((b)->left != 0) { \
        FNNODE *c = (b)->left; \
        FN_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        FNNODE *c = (b)->right; \
        FN_ERASE3(c) \
    } \
    fn_1_23CC4(s); \
    fn_1_23CBC(s); \
    OpDelete(b);
#undef FN_ERASE1
#define FN_ERASE1(a) \
    if ((a)->left != 0) { \
        FNNODE *b = (a)->left; \
        FN_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        FNNODE *b = (a)->right; \
        FN_ERASE2(b) \
    } \
    fn_1_23F48(s); \
    fn_1_23F44(&s->root); \
    OpDelete(a);
void fn_1_2385C(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2385C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_2385C(s, (c)->right);      }      fn_1_236AC(fn_1_23CC4(s), &(c)->key);      fn_1_23684(fn_1_23CBC((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2385C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_2385C(s, (c)->right);      }      fn_1_236AC(fn_1_23CC4(s), &(c)->key);      fn_1_23684(fn_1_23CBC((void *)((FNSET *)s)), (c), 1);      }      fn_1_23CC4(s);      fn_1_23CBC((void *)((FNSET *)s));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2385C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_2385C(s, (c)->right);      }      fn_1_236AC(fn_1_23CC4(s), &(c)->key);      fn_1_23684(fn_1_23CBC((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2385C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_2385C(s, (c)->right);      }      fn_1_236AC(fn_1_23CC4(s), &(c)->key);      fn_1_23684(fn_1_23CBC((void *)((FNSET *)s)), (c), 1);      }      fn_1_23CC4(s);      fn_1_23CBC((void *)((FNSET *)s));      OpDelete(b);      }      fn_1_23F48(s);      fn_1_23F44(&s->root);      OpDelete(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2385C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_2385C(s, (c)->right);      }      fn_1_236AC(fn_1_23CC4(s), &(c)->key);      fn_1_23684(fn_1_23CBC((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2385C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_2385C(s, (c)->right);      }      fn_1_236AC(fn_1_23CC4(s), &(c)->key);      fn_1_23684(fn_1_23CBC((void *)((FNSET *)s)), (c), 1);      }      fn_1_23CC4(s);      fn_1_23CBC((void *)((FNSET *)s));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2385C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_2385C(s, (c)->right);      }      fn_1_236AC(fn_1_23CC4(s), &(c)->key);      fn_1_23684(fn_1_23CBC((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2385C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_2385C(s, (c)->right);      }      fn_1_236AC(fn_1_23CC4(s), &(c)->key);      fn_1_23684(fn_1_23CBC((void *)((FNSET *)s)), (c), 1);      }      fn_1_23CC4(s);      fn_1_23CBC((void *)((FNSET *)s));      OpDelete(b);      }      fn_1_23F48(s);      fn_1_23F44(&s->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}
#undef FN_ERASE3
#undef FN_ERASE2
#undef FN_ERASE1


void *fn_1_23CBC(void *p)
{
    return (u8 *)p + 4;
}

void *fn_1_23CC4(void *p)
{
    return p;
}

#pragma dont_inline reset
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_23CC8 {
extern "C" __int_map::node *fn_1_23DDC(__int_map *self, __node_base *parent, bool left, bool leftmost, const __int_pair &value);
extern "C" __iterator fn_1_23CC8(__int_map *self, const __int_pair &value)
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
    return fn_1_23DDC(self, parent, left, leftmost, value);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

#pragma dont_inline on
void fn_1_23D9C(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

#pragma cplusplus on
namespace std {
namespace __fn_1_23DDC {
extern "C" char lbl_1_data_C73[];
extern "C" void fn_1_19E44(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_C58[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_C73> __map_lbl_1_data_C73;
extern "C" __map_lbl_1_data_C73::node *fn_1_23DDC(__map_lbl_1_data_C73 *self, __map_lbl_1_data_C73::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_C58);
    }
    __map_lbl_1_data_C73::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_19E44(added, self->root());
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

void fn_1_23F44(void *p)
{
}

void fn_1_23F48(void *p)
{
}

void *fn_1_23F4C(void *obj, s32 type)
{
    M753OBJ *base = ((M753OBJ *)obj);
    M753REG *tmp;
    M753REG *reg;

    fn_1_265EC((LNODE *)base);
    ((M753OBJ *)obj)->vtbl = (void **)lbl_1_data_C90;
    ((M753OBJ *)obj)->type = type;
    tmp = lbl_1_bss_20;
    reg = tmp;
    fn_1_243D0(reg, ((M753OBJ *)obj));
    return ((M753OBJ *)obj);
}

#pragma dont_inline off
#undef fn_1_265F8
#define fn_1_265F8(a0, a1) ((void *)fn_1_265F8((void *)(a0), a1))
void *fn_1_23FD0(M753VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_265F8(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#undef fn_1_265F8


#pragma dont_inline on
void *fn_1_24028(void *obj, s16 del)
{
    if (obj != 0) {
        ((M753OBJ *)obj)->vtbl = (void **)lbl_1_data_C90;
        if (obj != 0) {
            fn_1_265F8((LNODE *)obj, 0);
        }
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

/* Registry singleton (bss_20): type -> list head, type -> pre hook, type -> post hook. */
void *fn_1_24094(M753REG *thisP)
{
    M753REG *self;
    REGMAP *pre;
    REGMAP *post;
    u8 types[2];
    u8 preCmp[2];
    u8 postCmp[2];

    lbl_1_bss_20 = thisP;
    self = thisP;
    fn_1_25888(&self->types, &types[0], &types[1]);
    pre = &thisP->pre;
    fn_1_25E88(pre, &preCmp[0], &preCmp[1]);
    post = &thisP->post;
    fn_1_25E88(post, &postCmp[0], &postCmp[1]);
    return thisP;
}

#pragma dont_inline off
#undef fn_1_258C8
#define fn_1_258C8(a0, a1) fn_1_258C8((void *)(a0), (void *)(a1))
SPRCACHE *fn_1_24120(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = H_SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = H_SprRoot(m);

                fn_1_258C8(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#undef fn_1_258C8


#pragma dont_inline on
#undef fn_1_252C8
#define fn_1_252C8(a0, a1) fn_1_252C8((void *)(a0), (void *)(a1))
#undef fn_1_258C8
#define fn_1_258C8(a0, a1) fn_1_258C8((void *)(a0), (void *)(a1))
#undef fn_1_252C8
#undef fn_1_258C8
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_241A4 {
struct Node {
    Node *link0;
    Node *link4;
};
struct GameObject : Node {
    virtual ~GameObject();
    virtual void update() = 0;
};
struct GameObjectGroup : Node {
    Node *getPrevious() { return link4; }
    GameObject *back() { return static_cast<GameObject *>(getPrevious()); }
    bool empty() const { return link0 == this && link0 == link4; }
};
typedef pair<const s32, GameObjectGroup *> __group_entry;
typedef __tree<__group_entry, __map_compare<s32, __group_entry> > __group_map;
typedef void (*Hook)();
typedef pair<const s32, Hook> __hook_entry;
typedef __tree<__hook_entry, __map_compare<s32, __hook_entry> > __hook_map;
struct GroupMap {
    __group_map entries;
    __iterator begin() { return entries.begin(); }
    __iterator end() { return entries.end(); }
};
struct HookMap : __hook_map {};
/* The engine registry (M753REG) seen as the framework's GameObjectManager. */
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
};
extern "C" GameObjectManager *lbl_1_bss_20;
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void OpDelete(void *p);
extern "C" void fn_1_1F390(const __node_base *&position);
extern "C" void fn_1_265F8(Node *self, s16 mode);
extern "C" void fn_1_258C8(__hook_map *self, void *node);
extern "C" void fn_1_252C8(__group_map *self, void *node);
extern "C" GameObjectManager *fn_1_241A4(GameObjectManager *self, s16 mode)
{
    if (self) {
        __iterator position = self->groups.begin();
        __iterator finish = self->groups.end();
        for (; !(position == finish); fn_1_1F390(position.position)) {
            GameObjectGroup *group = __group_of(position).second;
            while (!group->empty()) {
                delete group->back();
            }
            GameObjectGroup *old = __group_of(position).second;
            if (old) {
                fn_1_265F8(old, 0);
                OpDelete(old);
            }
        }
        if (&self->postUpdate) {
            if (&self->postUpdate) {
                if (self->postUpdate.root()) {
                    fn_1_258C8(&self->postUpdate, self->postUpdate.root());
                }
            }
        }
        if (&self->preUpdate) {
            if (&self->preUpdate) {
                if (self->preUpdate.root()) {
                    fn_1_258C8(&self->preUpdate, self->preUpdate.root());
                }
            }
        }
        if (&self->groups) {
            if (&self->groups) {
                if (self->groups.entries.root()) {
                    fn_1_252C8(&self->groups.entries, self->groups.entries.root());
                }
            }
        }
        if (self) {
            lbl_1_bss_20 = 0;
        }
        if (mode > 0) {
            OpDelete(self);
        }
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#undef fn_1_252C8
#undef fn_1_258C8


void fn_1_243D0(M753REG *reg, M753OBJ *obj)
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
    fn_1_24E44(&found.n, &reg->types, &key);
    it = found;
    e1 = &reg->types.root;
    e2 = (REGNODE *)e1;
    end = e2;
    if (it.n == end) {
        head = OpNew(8);
        if (head != 0) {
            h2 = head;
            fn_1_265EC(h2);
            h3 = h2;
            head = h3;
        }
        hv = head;
        kt2 = obj->type;
        tmpk = kt2;
        pair.key = tmpk;
        pair.val = hv;
        fn_1_25734(&ins, &reg->types, &pair);
        pi = &ins;
        it.n = pi->it;
    }
    pp = &it.n->pair;
    lst = (LNODE *)pp->val;
    (void)obj; // MATCH HACK
    fn_1_266B0((LNODE *)obj, lst);
}

#pragma cplusplus on
class M753ObjV {
public:
    void *link[2];
    virtual ~M753ObjV() = 0;
    virtual void update() = 0;
};
#pragma cplusplus reset

#pragma dont_inline off

#pragma cplusplus on
extern "C" void fn_1_244B8(void *obj)
{
    ((M753ObjV *)obj)->update();
}
#pragma cplusplus off

#pragma dont_inline on

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_244EC {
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
extern "C" __iterator fn_1_251BC(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_24F50(__hook_map *self, const s32 &key);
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
    __const_iterator find(const s32 &key) const { return fn_1_251BC(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_24F50(this, key).second; }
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
extern "C" s32 fn_1_24AA4(s32 category);
extern "C" void fn_1_244B8(GameObject *object);
extern "C" void fn_1_26330(GameObjectGroup *group, void (*callback)(GameObject *));
extern "C" void fn_1_244EC(GameObjectManager *self, const __group_entry &entry)
{
    s32 category = entry.first;
    if (fn_1_24AA4(category) == 0) {
        return;
    }
    if (self->preUpdate.count(category) != 0) {
        self->preUpdate[category]();
    }
    fn_1_26330(entry.second, fn_1_244B8);
    if (self->postUpdate.count(category) != 0) {
        self->postUpdate[category]();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

/* Per-frame engine tick: runs the registry's per-type handler for every registered type (ported from m751DLL). */
#pragma dont_inline on
#pragma cplusplus on
struct M753Cls;
typedef void (M753Cls::*M753PMFARG)(void *);

void EngineUpdateB(void)
{
    M753BOUND b3;
    M753BOUND b2;
    M753BOUND b;
    M753DELEGATE m3;
    M753DELEGATE m1;
    M753DELEGATE m2;
    REGNODE *volatile it;
    REGNODE *volatile it0;
    REGNODE *volatile end;
    REGNODE *volatile end0;
    M753REG *volatile t1;
    M753REG *volatile t2;
    M753DELEGATE *volatile pm3;
    M753BOUND *volatile pb0;
    M753BOUND *volatile pb1;
    REGNODE *volatile e0;
    REGNODE *volatile *volatile pe1;
    REGNODE *volatile *volatile pi1;
    REGPAIR *volatile pp0;
    M753REG *reg;
    M753BOUND *pb;
    M753BOUND *pb2;
    REGNODE *volatile *pe;
    REGNODE *volatile *pe2;
    REGNODE **pbeg;
    REGNODE *volatile *pi;
    REGNODE *volatile *pi2;
    M753REG *ra;
    M753REG *rb;
    REGPAIR *pp;
    M753REG *rc;
    void *o;
    REGNODE *e1;
    REGNODE *b0;

    t1 = lbl_1_bss_20;
    t2 = t1;
    reg = t2;
    m1 = *(M753DELEGATE *)&lbl_1_data_CA0;
    m2 = m1;
    m3 = m2;
    pm3 = &m3;
    rc = reg;
    *(M753DELEGATE *)&b.mfn = m3;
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
        (((M753Cls *)o)->*(*(M753PMFARG *)&b2.mfn))(pp);
        fn_1_1F390((void *)&it);
    }
    b3.mfn = b2.mfn;
    b3.obj = b2.obj;
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_24808 {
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
extern "C" __iterator fn_1_251BC(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_24F50(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_25078(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_25D34(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_25D34(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_251BC(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_24F50(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_20;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_20;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_24808(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_25078(&manager->preUpdate, category);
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

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_24910 {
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
extern "C" __iterator fn_1_251BC(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_24F50(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_25078(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_25D34(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_25D34(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_251BC(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_24F50(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_20;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_20;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_24910(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_25078(&manager->postUpdate, category);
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

LNODE *fn_1_24A18(s32 key)
{
    M753REG *reg;
    REGPAIR *pp;
    REGNODE *e1;
    M753REG *a;
    M753REG *b;
    REGNODE *e0;
    REGNODE *volatile it;
    REGNODE *found;
    REGNODE *volatile end;

    a = lbl_1_bss_20;
    b = a;
    reg = b;
    fn_1_24E44(&found, &reg->types, &key);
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

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_24AA4 {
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
extern "C" __iterator fn_1_24E44(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_24E44(&entries, key); }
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
extern "C" GameObjectManager *lbl_1_bss_20;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_20;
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
extern "C" s32 fn_1_24AA4(s32 category)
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

void fn_1_24B98(s32 key, M753INTVEC *out)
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
    M753REG *tmp3;
    LNODE *q2;
    REGPAIR *pp;
    s32 **pd;
    LNODE *hd2;
    M753REG *reg;
    M753REG *r23;
    REGNODE *e2;
    M753REG *tmp;
    M753REG *tmp2;
    REGNODE *e1;

    out->count = 0;
    keyc = key;
    tmp = lbl_1_bss_20;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_24E44(&found, &reg->types, &keyc);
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
#undef fn_1_258C8
#define fn_1_258C8(a0, a1) fn_1_258C8((void *)(a0), (void *)(a1))
SPRCACHE *fn_1_24CC8(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = H_SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = H_SprRoot(m);

            fn_1_258C8(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#undef fn_1_258C8


#undef fn_1_252C8
#define fn_1_252C8(a0, a1) fn_1_252C8((void *)(a0), (void *)(a1))
SPRCACHE *fn_1_24D44(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = H_SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = H_SprRoot(m);

                fn_1_252C8(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#undef fn_1_252C8


#undef fn_1_252C8
#define fn_1_252C8(a0, a1) fn_1_252C8((void *)(a0), (void *)(a1))
SPRCACHE *fn_1_24DC8(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = H_SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = H_SprRoot(m);

            fn_1_252C8(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#undef fn_1_252C8


#pragma cplusplus on
namespace std {
namespace __fn_1_24E44 {
extern "C" __iterator fn_1_24E44(__int_map *self, const s32 &key)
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

#pragma cplusplus on
namespace std {
namespace __fn_1_24F50 {
extern "C" __int_map::node *fn_1_26030(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_24F50(__int_map *self, const s32 &key)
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
        return fn_1_26030(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


u8 fn_1_25078(REGMAP *m, s32 *key)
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
    fn_1_26198(m, &pit->n);
    return 1;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_251BC {
extern "C" __iterator fn_1_251BC(__int_map *self, const s32 &key)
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
#undef FN_ERASE3
#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_252C8(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_252C8(s, (c)->right); \
    } \
    fn_1_264B0(fn_1_25730(s), &(c)->key); \
    fn_1_26488(fn_1_25728(s), (c), 1);
#undef FN_ERASE2
#define FN_ERASE2(b) \
    if ((b)->left != 0) { \
        FNNODE *c = (b)->left; \
        FN_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        FNNODE *c = (b)->right; \
        FN_ERASE3(c) \
    } \
    fn_1_25730(s); \
    fn_1_25728(s); \
    OpDelete(b);
#undef FN_ERASE1
#define FN_ERASE1(a) \
    if ((a)->left != 0) { \
        FNNODE *b = (a)->left; \
        FN_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        FNNODE *b = (a)->right; \
        FN_ERASE2(b) \
    } \
    fn_1_2647C(s); \
    fn_1_26478(&s->root); \
    OpDelete(a);
void fn_1_252C8(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_252C8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_252C8(s, (c)->right);      }      fn_1_264B0(fn_1_25730(s), &(c)->key);      fn_1_26488(fn_1_25728((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_252C8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_252C8(s, (c)->right);      }      fn_1_264B0(fn_1_25730(s), &(c)->key);      fn_1_26488(fn_1_25728((void *)((FNSET *)s)), (c), 1);      }      fn_1_25730(s);      fn_1_25728((void *)((FNSET *)s));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_252C8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_252C8(s, (c)->right);      }      fn_1_264B0(fn_1_25730(s), &(c)->key);      fn_1_26488(fn_1_25728((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_252C8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_252C8(s, (c)->right);      }      fn_1_264B0(fn_1_25730(s), &(c)->key);      fn_1_26488(fn_1_25728((void *)((FNSET *)s)), (c), 1);      }      fn_1_25730(s);      fn_1_25728((void *)((FNSET *)s));      OpDelete(b);      }      fn_1_2647C(s);      fn_1_26478(&s->root);      OpDelete(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_252C8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_252C8(s, (c)->right);      }      fn_1_264B0(fn_1_25730(s), &(c)->key);      fn_1_26488(fn_1_25728((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_252C8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_252C8(s, (c)->right);      }      fn_1_264B0(fn_1_25730(s), &(c)->key);      fn_1_26488(fn_1_25728((void *)((FNSET *)s)), (c), 1);      }      fn_1_25730(s);      fn_1_25728((void *)((FNSET *)s));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_252C8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_252C8(s, (c)->right);      }      fn_1_264B0(fn_1_25730(s), &(c)->key);      fn_1_26488(fn_1_25728((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_252C8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_252C8(s, (c)->right);      }      fn_1_264B0(fn_1_25730(s), &(c)->key);      fn_1_26488(fn_1_25728((void *)((FNSET *)s)), (c), 1);      }      fn_1_25730(s);      fn_1_25728((void *)((FNSET *)s));      OpDelete(b);      }      fn_1_2647C(s);      fn_1_26478(&s->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}
#undef FN_ERASE3
#undef FN_ERASE2
#undef FN_ERASE1


void *fn_1_25728(void *p)
{
    return (u8 *)p + 4;
}

void *fn_1_25730(void *p)
{
    return p;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_25734 {
extern "C" const bool lbl_1_data_CAE;
extern "C" const bool lbl_1_data_CAF;
extern "C" __int_map::node *fn_1_25EC8(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_25734(__int_map *self, const __int_pair &value)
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
        p = fn_1_25EC8(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_CAE);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_CAF);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void fn_1_25888(REGMAP *m, u8 *cmp, u8 *cmp2)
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

#pragma dont_inline on
#undef FN_ERASE3
#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_258C8(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_258C8(s, (c)->right); \
    } \
    fn_1_264DC(fn_1_25D30(s), &(c)->key); \
    fn_1_264B4(fn_1_25D28(s), (c), 1);
#undef FN_ERASE2
#define FN_ERASE2(b) \
    if ((b)->left != 0) { \
        FNNODE *c = (b)->left; \
        FN_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        FNNODE *c = (b)->right; \
        FN_ERASE3(c) \
    } \
    fn_1_25D30(s); \
    fn_1_25D28(s); \
    OpDelete(b);
#undef FN_ERASE1
#define FN_ERASE1(a) \
    if ((a)->left != 0) { \
        FNNODE *b = (a)->left; \
        FN_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        FNNODE *b = (a)->right; \
        FN_ERASE2(b) \
    } \
    fn_1_26484(s); \
    fn_1_26480(&s->root); \
    OpDelete(a);
void fn_1_258C8(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_258C8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_258C8(s, (c)->right);      }      fn_1_264DC(fn_1_25D30(s), &(c)->key);      fn_1_264B4(fn_1_25D28((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_258C8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_258C8(s, (c)->right);      }      fn_1_264DC(fn_1_25D30(s), &(c)->key);      fn_1_264B4(fn_1_25D28((void *)((FNSET *)s)), (c), 1);      }      fn_1_25D30(s);      fn_1_25D28((void *)((FNSET *)s));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_258C8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_258C8(s, (c)->right);      }      fn_1_264DC(fn_1_25D30(s), &(c)->key);      fn_1_264B4(fn_1_25D28((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_258C8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_258C8(s, (c)->right);      }      fn_1_264DC(fn_1_25D30(s), &(c)->key);      fn_1_264B4(fn_1_25D28((void *)((FNSET *)s)), (c), 1);      }      fn_1_25D30(s);      fn_1_25D28((void *)((FNSET *)s));      OpDelete(b);      }      fn_1_26484(s);      fn_1_26480(&s->root);      OpDelete(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_258C8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_258C8(s, (c)->right);      }      fn_1_264DC(fn_1_25D30(s), &(c)->key);      fn_1_264B4(fn_1_25D28((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_258C8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_258C8(s, (c)->right);      }      fn_1_264DC(fn_1_25D30(s), &(c)->key);      fn_1_264B4(fn_1_25D28((void *)((FNSET *)s)), (c), 1);      }      fn_1_25D30(s);      fn_1_25D28((void *)((FNSET *)s));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_258C8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_258C8(s, (c)->right);      }      fn_1_264DC(fn_1_25D30(s), &(c)->key);      fn_1_264B4(fn_1_25D28((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_258C8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_258C8(s, (c)->right);      }      fn_1_264DC(fn_1_25D30(s), &(c)->key);      fn_1_264B4(fn_1_25D28((void *)((FNSET *)s)), (c), 1);      }      fn_1_25D30(s);      fn_1_25D28((void *)((FNSET *)s));      OpDelete(b);      }      fn_1_26484(s);      fn_1_26480(&s->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}
#undef FN_ERASE3
#undef FN_ERASE2
#undef FN_ERASE1


void *fn_1_25D28(void *p)
{
    return (u8 *)p + 4;
}

void *fn_1_25D30(void *p)
{
    return p;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_25D34 {
extern "C" const bool lbl_1_data_CAC;
extern "C" const bool lbl_1_data_CAD;
extern "C" __int_map::node *fn_1_26030(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_25D34(__int_map *self, const __int_pair &value)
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
        p = fn_1_26030(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_CAC);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_CAD);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset
void fn_1_25E88(REGMAP *m, u8 *a, u8 *b)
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

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_25EC8 {
extern "C" char lbl_1_data_CCD[];
extern "C" void fn_1_19E44(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_CE7[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_CCD> __map_lbl_1_data_CCD;
extern "C" __map_lbl_1_data_CCD::node *fn_1_25EC8(__map_lbl_1_data_CCD *self, __map_lbl_1_data_CCD::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_CE7);
    }
    __map_lbl_1_data_CCD::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_19E44(added, self->root());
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
namespace __fn_1_26030 {
extern "C" char lbl_1_data_CCD[];
extern "C" void fn_1_19E44(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_CE7[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_CCD> __map_lbl_1_data_CCD;
extern "C" __map_lbl_1_data_CCD::node *fn_1_26030(__map_lbl_1_data_CCD *self, __map_lbl_1_data_CCD::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_CE7);
    }
    __map_lbl_1_data_CCD::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_19E44(added, self->root());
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
namespace __fn_1_26198 {
extern "C" void fn_1_210D8(__node_base *removed, __node_base *root);
extern "C" void fn_1_26198(__int_map *self, __iterator p)
{
    __int_map::node *victim = static_cast<__int_map::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__int_map::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_210D8(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

M753VIEW *fn_1_262D4(M753VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_20 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_26330 {
struct Node {
    Node *link0;
    Node *link4;
    bool empty() const
    {
        bool result = false;
        if (link0 == this && link0 == link4) {
            result = true;
        }
        return result;
    }
};
struct GameObject;
extern "C" void fn_1_265EC(Node *self);
extern "C" void fn_1_266E0(Node *self, Node *other);
extern "C" void fn_1_2665C(GameObject *self);
extern "C" void fn_1_266B0(GameObject *self, Node *group);
extern "C" void fn_1_265F8(Node *self, s16 mode);
struct GameObject : Node {
    virtual ~GameObject();
};
struct GameObjectGroup : Node {
    GameObjectGroup() { Node *self = this; fn_1_265EC(self); }
    ~GameObjectGroup() { fn_1_265F8(this, 0); }
    Node *first_node() { return link0; }
    GameObject *front() { return static_cast<GameObject *>(first_node()); }
};
extern "C" void fn_1_26330(GameObjectGroup *group, void (*callback)(GameObject *))
{
    if (!group->empty()) {
        GameObjectGroup pending;
        fn_1_266E0(group, &pending);
        while (!pending.empty()) {
            GameObject *object = pending.front();
            fn_1_2665C(object);
            fn_1_266B0(object, group);
            callback(object);
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

void fn_1_26330(LNODE *list, void (*fn)(void *obj))
{
    if ((u8)(list->next == list && list->next == list->prev) == 0) {
        LNODE tmp;
        LNODE *t = &tmp;

        fn_1_265EC(t);
        fn_1_266E0(list, &tmp);
        while ((u8)(tmp.next == &tmp && tmp.next == tmp.prev) == 0) {
            LNODE *a = tmp.next;
            LNODE *b = a;
            LNODE *n = b;

            fn_1_2665C(n);
            fn_1_266B0(n, list);
            fn(n);
        }
        fn_1_265F8(&tmp, 0);
    }
}

#pragma dont_inline off
#undef fn_1_265F8
#define fn_1_265F8(a0, a1) ((void *)fn_1_265F8((void *)(a0), a1))
void *fn_1_26420(M753VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_265F8(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#undef fn_1_265F8


#pragma dont_inline on
void fn_1_26478(void *p)
{
}

void fn_1_2647C(void *p)
{
}

void fn_1_26480(void *p)
{
}

void fn_1_26484(void *p)
{
}

void fn_1_26488(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_264B0(void *alloc, void *p)
{
}

void fn_1_264B4(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_264DC(void *alloc, void *p)
{
}

#pragma dont_inline reset
void *fn_1_264E0(M753HOOK *thisP)
{

    fn_1_27D00((M753MODELREC *)thisP, fn_1_265A8);
    thisP->vtbl = lbl_1_data_D08;
    fn_1_28608((M753MODELREC *)thisP, thisP);
    return thisP;
}

void *fn_1_26534(M753HOOK *thisP, s16 del)
{

    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_D08;
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_28080((M753MODELREC *)thisP, -1);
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
namespace __fn_1_265A8 {
struct HookOwner {
    u32 word;
    virtual ~HookOwner();
    virtual void draw(f32 (*matrix)[4]);
};
struct HU3D_MODEL {
    u8 pad0[0x120];
    HookOwner *hookData;
};
extern "C" void fn_1_265A8(HU3D_MODEL *model, f32 (*matrix)[4])
{
    model->hookData->draw(matrix);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void fn_1_265EC(LNODE *n)
{

    n->next = n;
    n->prev = n;
}

void *fn_1_265F8(LNODE *n, s16 del)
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

void fn_1_2665C(LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}

void fn_1_26680(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}

void fn_1_266B0(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}

void fn_1_266E0(LNODE *thisP, LNODE *other)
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

void fn_1_26768(LNODE *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->prev->next = NULL;
        n = fn_1_26820(cmp, (LSN *)thisP->next);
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

LSN * fn_1_26820(LSNCMP cmp, LSN *head)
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
    second = (LSN *)fn_1_26EC8(first);
    first = fn_1_26820(cmp, first);
    second = fn_1_26820(cmp, second);
    return (LSN *)fn_1_26F1C(cmp, first, second);
}

#pragma dont_inline on
LSN *fn_1_26EC8(LSN *a)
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

LSN *fn_1_26F1C(LSNCMP cmp, LSN *a, LSN *b)
{
    M753OBJ head;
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

#pragma cplusplus on
extern "C" void GameShell_StartActor(GAMESHELL *shell)
{
    OMOBJMAN *objman = MgActorObjectSetup();

    ((GameShellV *)shell)->Setup(objman);
    omAddObjEx(objman, 0, 0, 0, -1, GameShell_ObjFunc);
}
#pragma cplusplus off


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
        GAMESHELL *shell = H_ShellGet();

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
    GAMESHELL *shell = H_ShellGet();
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
    GAMESHELL *a = ShellInst;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 0);
}

void GameShell_MesFinish(void)
{
    GAMESHELL *a = ShellInst;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 1);
}

u8 GameShell_MesDone(void)
{
    GAMESHELL *a = ShellInst;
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
        GAMESHELL *a = ShellInst;
        GAMESHELL *b = a;
        GAMESHELL *shell = b;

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

void fn_1_27960(void)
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

M753VIEW *fn_1_27A24(M753VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        ShellInst = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_27A80(void)
{
    lbl_1_bss_160 = SecToFrames(2);
    ShellTimeB = (s32)SecToFramesF(3.5);
    lbl_1_bss_168 = (s32)SecToFramesF(3.5);
}

void fn_1_27B00(void)
{
}

void fn_1_27B04(M753MODELREC *thisP)
{
    if (lbl_1_bss_170 != 0) {
        fn_1_280C8(thisP, 0x4000);
    }
    if (lbl_1_bss_171 != 0) {
        fn_1_280C8(thisP, 0x40000040);
        fn_1_280C8(thisP, 0x40000001);
    }
}

M753MODELREC *fn_1_27B80(M753MODELREC *thisP, void *data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->model = id;
    fn_1_27B04(thisP);
    return thisP;
}

M753MODELREC *fn_1_27C1C(M753MODELREC *thisP, s32 dataNum)
{

    thisP->model = -1;
    fn_1_27C60(thisP, dataNum);
    return thisP;
}

void fn_1_27C60(M753MODELREC *thisP, s32 dataNum)
{
    fn_1_28080(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_27B04(thisP);
}

void *fn_1_27D00(M753MODELREC *thisP, void *fn)
{
    s16 id = Hu3DHookFuncCreate(fn);

    thisP->model = id;
    fn_1_27B04(thisP);
    return thisP;
}

s32 fn_1_27D9C(s32 n)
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

M753MODELREC *fn_1_27E08(M753MODELREC *thisP, s32 charNo, s32 kind)
{
    s16 id = CharModelCreate(charNo, fn_1_27D9C(kind));

    thisP->model = id;
    fn_1_27B04(thisP);
    return thisP;
}

M753MODELREC *fn_1_27F1C(M753MODELREC *thisP, M753MODELREC *volatile src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_27B04(thisP);
    return thisP;
}

M753MODELREC *fn_1_27FCC(M753MODELREC *thisP, M753MODELREC *src)
{
    s16 link;
    s16 id = (s16)src->model;
    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_27B04(thisP);
    return thisP;
}

s16 fn_1_28080(M753MODELREC *thisP, s16 id)
{

    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    return thisP->model = id;
}

void fn_1_280C8(M753MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrSet(thisP->model, attr);
}

void fn_1_28100(M753MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrReset(thisP->model, attr);
}

u32 fn_1_28138(M753MODELREC *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->model);
}

void fn_1_2816C(M753MODELREC *thisP, f32 *src)
{
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}

void fn_1_281E8(M753MODELREC *thisP, Vec *v)
{

    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}

Vec *fn_1_28230(M753MODELREC *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}

void fn_1_28278(M753MODELREC *thisP, Vec *v)
{

    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}

Vec *fn_1_282C0(M753MODELREC *thisP, Vec *v)
{
    Hu3DModelRotGet((s16)thisP->model, v);
    return v;
}

void fn_1_28308(M753MODELREC *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->model, 0.0f, y, 0.0f);
}

f32 fn_1_28358(M753MODELREC *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}

void fn_1_28394(M753MODELREC *thisP, Vec *v)
{

    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
}

void fn_1_283DC(M753MODELREC *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->model, s, s, s);
}

void fn_1_28424(M753MODELREC *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->model, lvl);
}

void fn_1_2845C(M753MODELREC *thisP, s16 layer)
{

    Hu3DModelLayerSet(thisP->model, layer);
}

void fn_1_28494(M753MODELREC *thisP, u16 bit)
{

    Hu3DModelCameraSet(thisP->model, bit);
}

u8 fn_1_284CC(M753MODELREC *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}

void fn_1_28518(M753MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)thisP->model, objName);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}

void fn_1_28580(M753MODELREC *thisP, u8 dynamicF)
{
    Hu3DModelLightInfoSet(thisP->model, (u8)!dynamicF);
}

void fn_1_285C4(M753MODELREC *thisP, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[thisP->model];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}

void fn_1_28608(M753MODELREC *thisP, void *p)
{

    Hu3DData[thisP->model].hookData = p;
}

Mtx *fn_1_28628(M753MODELREC *thisP)
{
    return &Hu3DData[thisP->model].mtx;
}

void fn_1_28648(M753MODELREC *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->model].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);

}

void fn_1_286B0(M753MODELREC *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}

M753NODE *fn_1_286F4(M753MODELREC *thisP, const char *name)
{
    M753NODE *obj = (M753NODE *)Hu3DModelObjPtrGet((s16)thisP->model, (char *)name);

    return obj;
}

void fn_1_28740(M753MODELREC *thisP, M753VEC *out)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            void **pd = (void **)&out->data;
            void **at = (void **)((u8 *)*pd + out->count * 4);

            VecInsert((M753INTVEC *)out, (s32 *)at, 1, (s32 *)obj);
        }
    }
}

void fn_1_287EC(M753MODELREC *thisP, M753VEC *out, char *name)
{
    M753VEC tmp;
    M753VEC *a = &tmp;
    M753VEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_1CFE4(b, 1, (s32 *)&name);
    fn_1_289A4(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        OpDelete(d);
    }
}

M753INTVEC *fn_1_28884(M753INTVEC *thisP, s16 del)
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

M753INTVEC *fn_1_28918(M753INTVEC *thisP, s16 del)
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
namespace std {
namespace __fn_1_289A4 {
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
extern "C" u32 *fn_1_2972C(WordList *self, u32 *position);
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
        return reinterpret_cast<iterator>(fn_1_2972C(&words, reinterpret_cast<u32 *>(position)));
    }
};
extern "C" void fn_1_289A4(s16 *model, NameList *found, NameList *names)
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

void fn_1_28B20(M753MODELREC *thisP)
{

    Hu3DModelShadowSet(thisP->model);
}

void fn_1_28B50(M753MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}

void fn_1_28BB4(M753MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}

void fn_1_28C18(M753MODELREC *thisP)
{

    Hu3DModelShadowReset(thisP->model);
}

void fn_1_28C48(M753MODELREC *thisP)
{

    Hu3DModelShadowMapSet(thisP->model);
}

void fn_1_28CB0(M753MODELREC *thisP)
{

    Hu3DModelShadowMapReset(thisP->model);
}

void fn_1_28CE0(M753MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}

void fn_1_28D44(M753MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}

void fn_1_28DA4(M753MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}

void fn_1_28E04(M753MODELREC *thisP, char *objName)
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

void fn_1_28E98(M753MODELREC *thisP, char *objName)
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

Vec *fn_1_28F2C(M753MODELREC *thisP, char *objName, Vec *out)
{

    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}

void fn_1_28F7C(M753MODELREC *thisP, f32 lvl)
{
    Hu3DMotionTimeSet(thisP->model, lvl);
}

void fn_1_28FB4(M753MODELREC *thisP, f32 lvl)
{
    Hu3DMotionOverlayTimeSet(thisP->model, lvl);
}

void fn_1_28FEC(M753MODELREC *thisP, f32 lvl)
{
    Hu3DMotionShapeTimeSet(thisP->model, lvl);
}

void fn_1_29024(M753MODELREC *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}

f32 fn_1_2909C(M753MODELREC *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - 1.0f;
    }
    return t;
}

f32 fn_1_29120(M753MODELREC *thisP)
{
    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}

f32 fn_1_29154(M753MODELREC *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}

f32 fn_1_29188(M753MODELREC *thisP)
{
    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}

f32 fn_1_291BC(M753MODELREC *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}

f32 fn_1_291F0(M753MODELREC *thisP)
{
    return Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
}

void fn_1_29224(M753MODELREC *thisP, f32 speed, u8 inFrames)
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

void fn_1_2932C(M753MODELREC *thisP, f32 speed, u8 inFrames)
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

u8 fn_1_293CC(M753MODELREC *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}

s32 fn_1_29434(M753MODELREC *thisP)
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

u8 fn_1_2955C(M753MODELREC *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}

void fn_1_295A0(M753MODELREC *thisP)
{

    Hu3DMotionCalc(thisP->model);
}

void fn_1_295D0(M753MODELREC *thisP)
{

    Hu3DMotionOverlayReset(thisP->model);
}

void fn_1_29600(M753MODELREC *thisP, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(thisP->model, objName, attr);
}

void fn_1_29640(M753MODELREC *thisP, char *objName, s16 hookModel)
{
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}

void fn_1_29680(M753MODELREC *thisP)
{

    Hu3DModelHookReset(thisP->model);
}

void fn_1_296B0(M753MODELREC *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}

void fn_1_29704(void)
{
    lbl_1_bss_170 = 1;
}

void fn_1_29718(void)
{
    lbl_1_bss_171 = 1;
}

#pragma dont_inline off
void **fn_1_2972C(M753VEC *v, void **it)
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
#undef fn_1_27C1C
#define fn_1_27C1C(a0, a1) ((void *)fn_1_27C1C((void *)(a0), a1))
M753MOTMDL *fn_1_297BC(M753MOTMDL *thisP, s32 volatile file)
{
    fn_1_27C1C(&thisP->rec, file);
    {
        M753INTVEC *a = &thisP->motions;
        M753INTVEC *v = a;

        v->unk0 = 0;
        v->count = 0;
        v->data = NULL;
    }
    return thisP;
}
#undef fn_1_27C1C


#pragma dont_inline off
#undef fn_1_2A6D0
#define fn_1_2A6D0(a0, a1) ((void *)fn_1_2A6D0((void *)(a0), a1))
void *fn_1_29828(M753VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_2A6D0(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#undef fn_1_2A6D0


#undef fn_1_2A6D0
#define fn_1_2A6D0(a0, a1) ((void *)fn_1_2A6D0((void *)(a0), a1))
void *fn_1_29888(M753VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_2A6D0(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#undef fn_1_2A6D0


#pragma dont_inline reset
#undef fn_1_2A6D0
#define fn_1_2A6D0(a0, a1) ((void *)fn_1_2A6D0((void *)(a0), a1))
#undef fn_1_28080
#define fn_1_28080(a0, a1) fn_1_28080((void *)(a0), a1)
M753MOTMDL *fn_1_2994C(M753MOTMDL *thisP, s16 del)
{
    if (thisP != 0) {
        if (&thisP->motions != 0) {
            if (&thisP->motions != 0) {
                fn_1_2A6D0((M753VEC *)&thisP->motions, 0);
            }
        }
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_28080(&thisP->rec, -1);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#undef fn_1_2A6D0
#undef fn_1_28080


#undef fn_1_2A098
#define fn_1_2A098(a0, a1, a2, a3) fn_1_2A098((void *)(a0), a1, a2, a3)
#pragma dont_inline on
void fn_1_299D8(M753MOTMDL *thisP, u32 key)
{
    void **pd;
    void *d;
    s16 mot;
    u32 k2;
    s16 m2;
    s16 mid;
    M753MOTENT *pos;
    M753MOTENT ent;

    d = HuDataSelHeapReadNum(key, 0x10000000, 2);
    mid = (s16)thisP->rec.model;
    mot = Hu3DJointMotion(mid, d);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = (void **)&thisP->motions.data;
    pos = (M753MOTENT *)*pd + thisP->motions.count;
    fn_1_2A098((M753VEC *)&thisP->motions, (void *)pos, 1, (void *)(&ent));
}
#pragma dont_inline off
#undef fn_1_2A098


#undef fn_1_2A098
#define fn_1_2A098(a0, a1, a2, a3) fn_1_2A098((void *)(a0), a1, a2, a3)
#pragma dont_inline on
void fn_1_29A74(M753MOTMDL *thisP, s32 *files, s32 n)
{
    s32 *end = files + n;
    s32 *p;

    for (p = files; p != end; p++) {
        u32 key = *p;
        s16 mot;
        M753MOTENT ent;
        void *d;
        u32 k2;
        void **pd;
        s16 m2;
        s16 mid;
        M753MOTENT *pos;

        d = HuDataSelHeapReadNum(key, 0x10000000, 2);
        mid = (s16)thisP->rec.model;
        mot = Hu3DJointMotion(mid, d);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = (void **)&thisP->motions.data;
        pos = (M753MOTENT *)*pd + thisP->motions.count;
        fn_1_2A098((M753VEC *)&thisP->motions, pos, 1, &ent);
    }
}
#pragma dont_inline reset

#undef fn_1_2A098


#undef fn_1_28100
#define fn_1_28100(a0, a1) fn_1_28100((void *)(a0), a1)
#undef fn_1_280C8
#define fn_1_280C8(a0, a1) fn_1_280C8((void *)(a0), a1)
#pragma dont_inline on
void fn_1_29B38(M753MOTMDL *thisP, u32 volatile key, u32 attr)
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
    mot = fn_1_29F1C(thisP, key);
    if (mot != cur) {
        e1 = (s16)(s32)thisP->rec.model;
        Hu3DMotionSet(e1, (s16)mot);
        e2 = (s16)(s32)thisP->rec.model;
        Hu3DMotionSpeedSet(e2, 1.0f);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_28100((M753MODELREC *)(&thisP->rec), resetBits);
        fn_1_280C8((M753MODELREC *)(&thisP->rec), setBits);
    }
}
#pragma dont_inline off
#undef fn_1_28100
#undef fn_1_280C8


#undef fn_1_280C8
#define fn_1_280C8(a0, a1) fn_1_280C8((void *)(a0), a1)
#pragma dont_inline on
void fn_1_29C2C(M753MOTMDL *thisP, s32 volatile file, f32 volatile shift, f32 volatile start, u32 volatile attr)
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
    mot = fn_1_29F1C(thisP, file);
    if (mot != target) {
        fn_1_280C8((M753MODELREC *)(&thisP->rec), 0x40000002);
        e3 = (s16)(s32)thisP->rec.model;
        Hu3DMotionShiftSet(e3, (s16)mot, start, shift, attr);
        e4 = (s16)(s32)thisP->rec.model;
        Hu3DMotionShiftSpeedSet(e4, 1.0f);
    }
}
#pragma dont_inline off
#undef fn_1_280C8


#pragma dont_inline on
void fn_1_29D40(M753MOTMDL *thisP, u32 volatile key)
{
    {
        s16 mdl = (s16)(s32)thisP->rec.model;

        Hu3DMotionOverlaySet(mdl, fn_1_29F1C(thisP, key));
    }
    {
        s16 mdl = (s16)(s32)thisP->rec.model;

        Hu3DMotionOverlaySpeedSet(mdl, 1.0f);
    }
}
#pragma dont_inline reset


#undef fn_1_28100
#define fn_1_28100(a0, a1) fn_1_28100((void *)(a0), a1)
#undef fn_1_280C8
#define fn_1_280C8(a0, a1) fn_1_280C8((void *)(a0), a1)
#undef fn_1_28FEC
#define fn_1_28FEC(a0, a1) fn_1_28FEC((void *)(a0), a1)
#pragma dont_inline on
void fn_1_29DB8(M751MOTMDL *thisP, u32 volatile key, u32 attr)
{
    s16 id1 = (s16)(s32)thisP->rec.model;
    s16 id2;

    Hu3DMotionShapeSet(id1, fn_1_29F1C((M753MOTMDL *)thisP, key));
    id2 = (s16)(s32)thisP->rec.model;
    Hu3DMotionShapeSpeedSet(id2, 1.0f);
    fn_1_28100((M753MODELREC *)(&thisP->rec), 0x400001C0);
    fn_1_280C8((M753MODELREC *)(&thisP->rec), attr & 0x400001C0);
    if ((attr & ~0x40000000) & 0x40000100) {
        fn_1_28FEC((M753MODELREC *)(&thisP->rec), fn_1_291F0((M753MODELREC *)(&thisP->rec)));
    }
}
#pragma dont_inline off
#undef fn_1_28100
#undef fn_1_280C8
#undef fn_1_28FEC


#pragma dont_inline on
s32 fn_1_29EC4(M753MOTMDL *volatile thisP)
{
    s16 mdl = (s16)(s32)thisP->rec.model;

    return Hu3DMotionShiftIDGet(mdl) < 0;
}
#pragma dont_inline reset


#pragma dont_inline on
u32 fn_1_29F08(M753MOTENT *e, u32 key)
{
    return e->key == key;
}

#pragma dont_inline reset
#undef fn_1_29F08
#define fn_1_29F08(a0, a1) fn_1_29F08((void *)(a0), a1)
#undef fn_1_2A098
#define fn_1_2A098(a0, a1, a2, a3) fn_1_2A098((void *)(a0), a1, a2, a3)
#pragma dont_inline on
s16 fn_1_29F1C(M753MOTMDL *c, u32 volatile key)
{
    /* stack objects, highest slot first */
    M753BIND b2;
    M753BIND b1;
    M753MOTENT ent;
    u8 (*volatile fnslot)(M753MOTENT *, u32);
    u32 volatile kslot;
    M753MOTENT *volatile first0;
    M753MOTENT *volatile last0;
    M753MOTENT *volatile pos0;
    s16 volatile motslot;
    struct {
        s16 v;
    } midslot; /* the model id, kept in a stack object */
    M753MOTENT *first;
    M753MOTENT *it;
    M753MOTENT *last;
    u32 k2;
    M753MOTENT **pd1;
    M753MOTENT **pd2;
    M753MOTENT **pd3;
    M753MOTENT **pd4;
    M753MOTENT *back;
    u32 k1;
    M753MOTENT *found;
    s16 mot;
    void *d;
    u32 arg;

    pd1 = (M753MOTENT **)&c->motions.data;
    first0 = *pd1;
    first = first0;
    pd2 = (M753MOTENT **)&c->motions.data;
    last0 = *pd2 + c->motions.count;
    last = last0;
    fnslot = (u8 (*)(M753MOTENT *, u32))fn_1_29F08;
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
        midslot.v = (s16)c->rec.model;
        mot = Hu3DJointMotion(midslot.v, d);
        motslot = (s16)mot;
        kslot = k2;
        ent.key = kslot;
        ent.mot = (s16)motslot;
        pd3 = (M753MOTENT **)&c->motions.data;
        pos0 = *pd3 + c->motions.count;
        fn_1_2A098((M753VEC *)&c->motions, pos0, 1, &ent);
        pd4 = (M753MOTENT **)&c->motions.data;
        back = *pd4 + c->motions.count - 1;
        return back->mot;
    }
    return (s16)(s32)first->mot;
}
#pragma dont_inline reset

#undef fn_1_29F08
#undef fn_1_2A098


#pragma dont_inline on
#define M753_MOTENT_CONSTRUCT(P, S, ta, tb, tc, td, R) \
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

/* vector<M753MOTENT>::insert(pos, n, value) from the MSL headers. */
/* vector<M753MOTENT>::insert(pos, n, value) from the MSL headers. */
void fn_1_2A098(M753VEC *v, M753MOTENT *volatile pos, u32 n, M753MOTENT *val)
{
    M753MOTENT *val2;
    M753MOTENT *end;
    M753MOTENT *p;
    M753MOTENT *p1;
    M753MOTENT *q1;
    M753MOTENT *q2;
    M753MOTENT *pf;
    M753MOTENT *r19;
    M753MOTENT *r18;
    M753MOTENT *r17;
    M753MOTENT *q;
    M753VEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M753MOTENT *volatile pe;
    volatile u32 newCount;
    M753MOTENT *volatile oldEnd;
    volatile u32 kk;
    M753VEC *volatile vp;
    M753VEC *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M753MOTENT *volatile bs;
    M753MOTENT *volatile bd;


    M753MOTENT *volatile rl1;
    M753MOTENT *volatile rl2;
    M753MOTENT *volatile rl3;
    void *volatile dl;
    M753MOTENT *volatile t_c0;
    M753MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M753VEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M753VEC *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M753MOTENT *volatile t_90;
    M753MOTENT *volatile t_8c;
    M753MOTENT *volatile t_88;
    M753MOTENT *volatile t_84;
    M753MOTENT *volatile t_80;
    M753MOTENT *volatile t_7c;
    M753MOTENT *volatile t_78;
    M753MOTENT *volatile t_74;
    M753MOTENT *volatile t_70;
    M753MOTENT *volatile t_6c;
    M753MOTENT *volatile t_68;
    M753MOTENT *volatile t_64;
    M753MOTENT *volatile t_60;
    M753VEC *volatile t_5c;
    M753VEC *volatile t_58;
    M753VEC *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M753MOTENT *volatile t_44;
    void **volatile t_40;
    M753MOTENT *volatile t_3c;
    M753MOTENT *volatile t_38;
    M753MOTENT *volatile t_34;
    M753MOTENT *volatile t_30;
    M753MOTENT *volatile t_2c;
    M753MOTENT *volatile t_28;
    M753MOTENT *volatile t_24;
    M753MOTENT *volatile t_20;
    M753MOTENT *volatile t_1c;
    M753MOTENT *volatile t_18;
    M753MOTENT *volatile t_14;
    M753MOTENT *volatile t_10;
    M753MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_D80);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = &v->data;
        t_90 = (M753MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                M753_MOTENT_CONSTRUCT(p1, val, t_8c, t_88, t_84, t_80, r19);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                M753_MOTENT_CONSTRUCT(p1, q1, t_7c, t_78, t_74, t_70, r18);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                M753_MOTENT_CONSTRUCT(pe, q2, t_6c, t_68, t_64, t_60, r17);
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
            fprintf(&__files[2], lbl_1_data_D9D);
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
        t_3c = (M753MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            M753_MOTENT_CONSTRUCT(p, q, t_38, t_34, t_30, t_2c, rl1);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            M753_MOTENT_CONSTRUCT(p, val, t_28, t_24, t_20, t_1c, rl2);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            M753_MOTENT_CONSTRUCT(p, q, t_18, t_14, t_10, t_0c, rl3);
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
        fn_1_2A75C(&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            OpDelete(dl);
        }
    }
}
#undef M753_MOTENT_CONSTRUCT

M753VEC *fn_1_2A6D0(M753VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_2A75C(v);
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

#pragma cplusplus on
namespace std {
namespace __fn_1_2A75C {
extern "C" void fn_1_2A75C(__vector<__words<2> > *self)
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
void fn_1_2A7B8(M753MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}

void fn_1_2A82C(M753MT *r, u32 *key, u32 len)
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
u32 fn_1_2A9F0(M753MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_F10[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_F10[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_F10[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}

u32 fn_1_2AB7C(M753MT *r)
{
    return fn_1_2A9F0(r) >> 1;
}

f32 fn_1_2AD14(M753MT *r)
{
    return fn_1_2A9F0(r) * 2.3283064e-10f;
}

f32 fn_1_2AED8(M753MT *r)
{
    return fn_1_2A9F0(r) * 2.3283064e-10f;
}

f32 fn_1_2B09C(M753MT *r)
{
    return (0.5f + fn_1_2A9F0(r)) * 2.3283064e-10f;
}

f64 fn_1_2B270(M753MT *r)
{
    u32 a = fn_1_2A9F0(r) >> 5;
    u32 b = fn_1_2A9F0(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}

f32 fn_1_2B5E8(M753MT *r)
{
    u32 v = fn_1_2A9F0(r) >> 9;

    return v * 1.1920929e-7f;
}

#pragma dont_inline on
void RandSeed(u32 seed)
{
    fn_1_2A7B8(&lbl_1_bss_178, seed);
}

s32 RandNext(void)
{
    return fn_1_2AB7C(&lbl_1_bss_178);
}

s32 RandMod(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_2AB7C(&lbl_1_bss_178) % n;
    }
    return r;
}

f32 fn_1_2B86C(void)
{
    return fn_1_2B5E8(&lbl_1_bss_178);
}

f32 fn_1_2B894(f32 scale)
{
    return scale * fn_1_2B270(&lbl_1_bss_178);
}

f32 fn_1_2B8CC(f32 a, f32 b)
{
    return a + (b - a) * fn_1_2AD14(&lbl_1_bss_178);
}

void fn_1_2B91C(void)
{
    fn_1_2A7B8(&lbl_1_bss_178, 5489);
}

#pragma dont_inline reset

/* ===== m753-specific functions (hand written) ===== */

extern s32 lbl_1_bss_80;
extern s32 lbl_1_bss_84;
extern s32 lbl_1_bss_88;

s32 *fn_1_2294(M753INTVEC *thisP, u32 idx)
{
    if (idx >= thisP->count) {
        fprintf(&__files[2], "vector::at index out of range");
        fn_800F6464();
    }
    {
        s32 **dp = &thisP->data;

        return *dp + idx;
    }
}

void fn_1_4704(void)
{
    lbl_1_bss_80 = SecToFrames(2);
    lbl_1_bss_84 = (s32)SecToFramesF(3.5);
    lbl_1_bss_88 = (s32)SecToFramesF(3.5);
}

void fn_1_16748(s32 id)
{
    HuAudFXStop(id);
}

#pragma dont_inline on
f32 fn_1_1DA50(M753CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return 0.0f;
    }
    return fn_1_2909C((M753MODELREC *)thisP) / fn_1_29188((M753MODELREC *)thisP);
}

#pragma dont_inline reset
void fn_1_28C78(M753MODELREC *thisP, char *objName)
{
    Hu3DModelShadowMapObjSet(thisP->model, objName);
}

extern u8 fn_1_2CEE0(void *p);
u8 fn_1_CD24(u8 *thisP)
{
    return fn_1_2CEE0(thisP + 4);
}

struct M753CamRigR1_s;
extern void *fn_1_6B94(struct M753CamRigR1_s *p);
void fn_1_9390(void *data)
{
    void *obj = OpNew(0xF0);

    if (obj != 0) {
        obj = fn_1_6B94(obj);
    }
}


extern u8 lbl_1_data_120[];
extern u8 lbl_1_data_284[];
extern u8 lbl_1_data_480[];

/* Destructors of three classes with the same layout: vtable at +8, listener at +0x4C/+0x54, motion model at +0x10. */
void *fn_1_F00(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)(thisP + 8) = lbl_1_data_120;
        fn_1_23310((M753LISTENER *)(thisP + 0x4C), -1);
        fn_1_2994C((M753MOTMDL *)(thisP + 0x10), 0);
        fn_1_24028(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_33D4(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)(thisP + 8) = lbl_1_data_284;
        fn_1_23310((M753LISTENER *)(thisP + 0x54), -1);
        fn_1_2994C((M753MOTMDL *)(thisP + 0x10), 0);
        fn_1_24028(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M753MARK *fn_1_6DE0(M753MARK *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)((u8 *)thisP + 8) = lbl_1_data_480;
        *(void **)((u8 *)thisP + 0x10) = lbl_1_data_480 + 0x10;
        fn_1_1EA34((u8 *)thisP + 0x10, 0);
        fn_1_24028(thisP, 0);
        if (thisP != 0) {
            lbl_1_bss_48 = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


/* Static initialisers: a header with four camera constants and two small vectors tables is included nine times. */
extern f32 lbl_1_bss_38;
extern f32 lbl_1_bss_3C;
extern f32 lbl_1_bss_40;
extern f32 lbl_1_bss_44;
extern f32 lbl_1_data_98[6];
extern f32 lbl_1_data_B0[4];

/* Each translation unit's static initializer sets its own copy of the shared header constants (four floats, a
 * Vec[2] and a f32[4]). */
#define M753_INIT_CONSTS(b0, b1, b2, b3, v, r) \
    do { \
        b0 = 0.27240694f; \
        b1 = 60.000004f; \
        b2 = -1000.0f; \
        b3 = 300.0f; \
        v[0] = 0.0f; \
        v[1] = 500.0f; \
        v[2] = -200.0f; \
        v[3] = 0.0f; \
        v[4] = 500.0f; \
        v[5] = 200.0f; \
        r[0] = 500.0f; \
        r[1] = 700.0f; \
        r[2] = 1000.0f; \
        r[3] = 1500.0f; \
    } while (0)

extern f32 lbl_1_bss_38;
extern f32 lbl_1_bss_3C;
extern f32 lbl_1_bss_40;
extern f32 lbl_1_bss_44;
extern f32 lbl_1_data_98[6];
extern f32 lbl_1_data_B0[4];
extern f32 lbl_1_bss_50;
extern f32 lbl_1_bss_54;
extern f32 lbl_1_bss_58;
extern f32 lbl_1_bss_5C;
extern f32 lbl_1_data_150[6];
extern f32 lbl_1_data_168[4];
extern f32 lbl_1_bss_68;
extern f32 lbl_1_bss_6C;
extern f32 lbl_1_bss_70;
extern f32 lbl_1_bss_74;
extern f32 lbl_1_data_1F0[6];
extern f32 lbl_1_data_208[4];
extern f32 lbl_1_bss_90;
extern f32 lbl_1_bss_94;
extern f32 lbl_1_bss_98;
extern f32 lbl_1_bss_9C;
extern f32 lbl_1_data_2F0[6];
extern f32 lbl_1_data_308[4];
extern f32 lbl_1_bss_A8;
extern f32 lbl_1_bss_AC;
extern f32 lbl_1_bss_B0;
extern f32 lbl_1_bss_B4;
extern f32 lbl_1_data_410[6];
extern f32 lbl_1_data_428[4];
extern f32 lbl_1_bss_D0;
extern f32 lbl_1_bss_D4;
extern f32 lbl_1_bss_D8;
extern f32 lbl_1_bss_DC;
extern f32 lbl_1_data_5A8[6];
extern f32 lbl_1_data_5C0[4];
extern f32 lbl_1_bss_108;
extern f32 lbl_1_bss_10C;
extern f32 lbl_1_bss_110;
extern f32 lbl_1_bss_114;
extern f32 lbl_1_data_7B0[6];
extern f32 lbl_1_data_7C8[4];
extern f32 lbl_1_bss_118;
extern f32 lbl_1_bss_11C;
extern f32 lbl_1_bss_120;
extern f32 lbl_1_bss_124;
extern f32 lbl_1_data_7E8[6];
extern f32 lbl_1_data_800[4];
extern f32 lbl_1_bss_130;
extern f32 lbl_1_bss_134;
extern f32 lbl_1_bss_138;
extern f32 lbl_1_bss_13C;
extern f32 lbl_1_data_930[6];
extern f32 lbl_1_data_948[4];
void fn_1_11298(void) { M753_INIT_CONSTS(lbl_1_bss_118, lbl_1_bss_11C, lbl_1_bss_120, lbl_1_bss_124, lbl_1_data_7E8, lbl_1_data_800); }
void fn_1_152B0(void) { M753_INIT_CONSTS(lbl_1_bss_130, lbl_1_bss_134, lbl_1_bss_138, lbl_1_bss_13C, lbl_1_data_930, lbl_1_data_948); }
void fn_1_19B0(void) { M753_INIT_CONSTS(lbl_1_bss_38, lbl_1_bss_3C, lbl_1_bss_40, lbl_1_bss_44, lbl_1_data_98, lbl_1_data_B0); }
void fn_1_26C4(void) { M753_INIT_CONSTS(lbl_1_bss_50, lbl_1_bss_54, lbl_1_bss_58, lbl_1_bss_5C, lbl_1_data_150, lbl_1_data_168); }
void fn_1_4558(void) { M753_INIT_CONSTS(lbl_1_bss_68, lbl_1_bss_6C, lbl_1_bss_70, lbl_1_bss_74, lbl_1_data_1F0, lbl_1_data_208); }
void fn_1_68F0(void) { M753_INIT_CONSTS(lbl_1_bss_90, lbl_1_bss_94, lbl_1_bss_98, lbl_1_bss_9C, lbl_1_data_2F0, lbl_1_data_308); }
void fn_1_767C(void) { M753_INIT_CONSTS(lbl_1_bss_A8, lbl_1_bss_AC, lbl_1_bss_B0, lbl_1_bss_B4, lbl_1_data_410, lbl_1_data_428); }
void fn_1_99D8(void) { M753_INIT_CONSTS(lbl_1_bss_D0, lbl_1_bss_D4, lbl_1_bss_D8, lbl_1_bss_DC, lbl_1_data_5A8, lbl_1_data_5C0); }
void fn_1_CE1C(void) { M753_INIT_CONSTS(lbl_1_bss_108, lbl_1_bss_10C, lbl_1_bss_110, lbl_1_bss_114, lbl_1_data_7B0, lbl_1_data_7C8); }

/* Per-section static initialisers (constant tables). */
extern s32 lbl_1_bss_0;
extern f32 lbl_1_bss_10;
extern f32 lbl_1_bss_14;
extern f32 lbl_1_bss_18;
extern s32 lbl_1_bss_4;
extern s32 lbl_1_bss_8;
extern f32 lbl_1_bss_C;
extern f32 lbl_1_data_0[6];
extern f32 lbl_1_data_18[4];
extern f32 lbl_1_bss_B8;
extern f32 lbl_1_bss_BC;
extern f32 lbl_1_bss_C0;
extern f32 lbl_1_bss_C4;
extern f32 lbl_1_bss_C8;
extern f32 lbl_1_bss_CC;
extern f32 lbl_1_data_4A8[6];
extern f32 lbl_1_data_4C0[4];
extern f32 lbl_1_bss_104;
extern f32 lbl_1_bss_E0;
extern f32 lbl_1_bss_E4;
extern f32 lbl_1_bss_E8;
extern f32 lbl_1_bss_EC;
extern s32 lbl_1_bss_F0;
extern s32 lbl_1_bss_F4;
extern s32 lbl_1_bss_F8;
extern f32 lbl_1_data_608[6];
extern f32 lbl_1_data_620[16];
extern f32 lbl_1_data_660[6];
extern f32 lbl_1_data_678[6];
extern f32 lbl_1_data_690[6];

void fn_1_824(void)
{
    lbl_1_bss_0 = SecToFrames(2);
    lbl_1_bss_4 = 210;
    lbl_1_bss_8 = 210;
    lbl_1_bss_C = 0.27240694f;
    lbl_1_bss_10 = 60.000004f;
    lbl_1_bss_14 = -1000.0f;
    lbl_1_bss_18 = 300.0f;
    lbl_1_data_0[0] = 0.0f;
    lbl_1_data_0[1] = 500.0f;
    lbl_1_data_0[2] = -200.0f;
    lbl_1_data_0[3] = 0.0f;
    lbl_1_data_0[4] = 500.0f;
    lbl_1_data_0[5] = 200.0f;
    lbl_1_data_18[0] = 500.0f;
    lbl_1_data_18[1] = 700.0f;
    lbl_1_data_18[2] = 1000.0f;
    lbl_1_data_18[3] = 1500.0f;
}

void fn_1_8CC0(void)
{
    lbl_1_bss_B8 = 0.27240694f;
    lbl_1_bss_BC = 60.000004f;
    lbl_1_bss_C0 = -1000.0f;
    lbl_1_bss_C4 = 300.0f;
    lbl_1_data_4A8[0] = 0.0f;
    lbl_1_data_4A8[1] = 500.0f;
    lbl_1_data_4A8[2] = -200.0f;
    lbl_1_data_4A8[3] = 0.0f;
    lbl_1_data_4A8[4] = 500.0f;
    lbl_1_data_4A8[5] = 200.0f;
    lbl_1_data_4C0[0] = 500.0f;
    lbl_1_data_4C0[1] = 700.0f;
    lbl_1_data_4C0[2] = 1000.0f;
    lbl_1_data_4C0[3] = 1500.0f;
    lbl_1_bss_C8 = 100.0f;
    lbl_1_bss_CC = 1000.0f;
}

void fn_1_C7F8(void)
{
    lbl_1_bss_E0 = 0.27240694f;
    lbl_1_bss_E4 = 60.000004f;
    lbl_1_bss_E8 = -1000.0f;
    lbl_1_bss_EC = 300.0f;
    lbl_1_data_608[0] = 0.0f;
    lbl_1_data_608[1] = 500.0f;
    lbl_1_data_608[2] = -200.0f;
    lbl_1_data_608[3] = 0.0f;
    lbl_1_data_608[4] = 500.0f;
    lbl_1_data_608[5] = 200.0f;
    lbl_1_data_620[0] = 500.0f;
    lbl_1_data_620[1] = 700.0f;
    lbl_1_data_620[2] = 1000.0f;
    lbl_1_data_620[3] = 1500.0f;
    lbl_1_bss_F0 = SecToFrames(2);
    lbl_1_bss_F4 = (s32)SecToFramesF(3.5);
    lbl_1_bss_F8 = (s32)SecToFramesF(3.5);
    lbl_1_data_660[0] = 0.0f;
    lbl_1_data_660[1] = 450.0f;
    lbl_1_data_660[2] = -400.0f;
    lbl_1_data_660[3] = 0.0f;
    lbl_1_data_660[4] = 450.0f;
    lbl_1_data_660[5] = -200.0f;
    lbl_1_data_678[0] = 0.0f;
    lbl_1_data_678[1] = 469.99997f;
    lbl_1_data_678[2] = -700.0f;
    lbl_1_data_678[3] = 0.0f;
    lbl_1_data_678[4] = 485.0f;
    lbl_1_data_678[5] = 100.0f;
    lbl_1_data_690[0] = -150.0f;
    lbl_1_data_690[1] = 500.0f;
    lbl_1_data_690[2] = 700.0f;
    lbl_1_data_690[3] = 150.0f;
    lbl_1_data_690[4] = 500.0f;
    lbl_1_data_690[5] = 700.0f;
    lbl_1_bss_104 = 100.0f;
}


f64 SecToFramesF(f64 sec)
{
    return 60.0 * sec;
}

/* Message handlers of small objects: the engine passes the object and a message with the type at +4. */
void fn_1_750(void *thisP, M753MSG *msg)
{
    switch (msg->type) {
        case 4:
        case 9:
            break;
    }
}

extern M753DELEGATE lbl_1_data_33C;
void fn_1_5140(u8 *thisP, M753MSG *msg)
{
    switch (msg->type) {
        case 9:
            M753_SET_CB(*(M753DELEGATE *)(thisP + 0x5C), lbl_1_data_33C);
            break;
    }
}


void fn_1_3348(M753SPECT *thisP, u32 mot, u8 loop, f32 start, f32 shift)
{
    if (thisP->mot != mot) {
        fn_1_29C2C(&thisP->mdl, mot, shift, start, !loop ? 0 : 0x40000001);
        thisP->mot = mot;
    }
}

u32 fn_1_7124(u8 *thisP)
{
    return *(s32 *)(thisP + 0x98) > *(s32 *)(thisP + 0x94);
}

extern void fn_1_7648(f32 *thisP, f32 a, f32 b, s32 mode);
void fn_1_7604(f32 *thisP, f32 b, s32 mode)
{
    fn_1_7648(thisP, thisP[2], b, mode);
}

void fn_1_7648(f32 *thisP, f32 a, f32 b, s32 mode)
{
    *(s32 *)thisP = mode;
    *(s32 *)(thisP + 1) = 0;
    if (mode == 0) {
        thisP[2] = b;
        thisP[3] = b;
        thisP[4] = b;
    } else {
        thisP[2] = a;
        thisP[3] = a;
        thisP[4] = b;
    }
}

void fn_1_7D00(s32 *thisP)
{
    thisP[0x94 / 4] = 0;
    thisP[0x98 / 4] = 0;
    thisP[0x9C / 4] = 0;
    thisP[0xA0 / 4] = 0;
    thisP[0xA4 / 4] = 0;
}


extern void fn_1_9390(void *data);
extern void fn_1_93D4(void *data);
extern void fn_1_947C(void *data);
extern void fn_1_94F4(void *data);
struct M753Stage9614_s;
extern void fn_1_9614(struct M753Stage9614_s *data);
struct M753RaceState_s;
extern struct M753RaceState_s *fn_1_1B04(struct M753RaceState_s *obj);

#pragma dont_inline on
void fn_1_204(M753GAME *game)
{
    void *data;
    void *t1;
    void *t2;
    void *obj;

    RandSeed(OSGetTick());
    t1 = lbl_1_bss_28;
    t2 = t1;
    data = t2;
    fn_1_9390(data);
    fn_1_93D4(data);
    fn_1_947C(data);
    fn_1_94F4(data);
    Game_InitD(data);
    fn_1_9614(data);
    obj = OpNew(0x8C);
    if (obj != 0) {
        obj = fn_1_1B04(obj);
    }
}
#pragma dont_inline reset

extern void *fn_1_2CB98(void *obj, s16 del);
extern u8 lbl_1_data_7D8[];

void *fn_1_CC98(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_7D8;
        fn_1_2CB98(thisP + 4, -1);
        if (thisP + 4 != 0) {
            lbl_1_bss_24 = NULL;
        }
        fn_1_1EA34(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M753GAMEDATA *fn_1_9284(M753GAMEDATA *thisP, s16 del)
{
    if (thisP != 0) {
        if ((u8 *)thisP + 0x18 != 0) {
            if ((u8 *)thisP + 0x18 != 0) {
                if ((u8 *)thisP + 0x18 != 0) {
                    s32 *const *p = (s32 *const *)((u8 *)thisP + 0x20);

                    if (*p != 0) {
                        s32 **q = (s32 **)((u8 *)thisP + 0x20);
                        s32 *d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        if ((u8 *)thisP + 0xC != 0) {
            if ((u8 *)thisP + 0xC != 0) {
                fn_1_4404((struct M753Vec_s *)((u8 *)thisP + 0xC), 0);
            }
        }
        if (thisP != 0) {
            if (thisP != 0) {
                if (thisP != 0) {
                    s32 *const *p = (s32 *const *)((u8 *)thisP + 8);

                    if (*p != 0) {
                        s32 **q = (s32 **)((u8 *)thisP + 8);
                        s32 *d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        if (thisP != 0) {
            lbl_1_bss_28 = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


/* m753 game logic: two entities (state + 0x1C + i * 0x28, flag byte at +0x24 of each, player
 * index at +0x10 of the entity record). Game_Run is the body of the game thread. */
extern u8 fn_1_5D8(M753GAME *game);
extern void fn_1_678(M753GAME *game);
extern u8 fn_1_CD24(u8 *timer);
extern void GameShell_WinnerAdd(s32 player);
extern int printf(const char *fmt, ...);
extern u8 lbl_1_data_28[];
extern void *lbl_1_bss_24;

#pragma dont_inline on
void Game_Run(M753GAME *game)
{
    u8 *t1;
    u8 *t2;
    s32 i;
    s32 j;
    s32 k;
    u8 *state;
    s32 snd;
    s32 bgm;
    void *s1;
    void *s2;

    s1 = lbl_1_bss_1C;
    s2 = s1;
    state = s2;
    snd = fn_1_16720(0x68B);
    WipeFadeIn();
    while ((u8)WipeStatGet()) {
        ThreadYield(game->thread, 0);
    }
    SeqLog(0, 0, 0.0f);
    for (i = 0; (f64)i < SecToFramesF(2.0); i++) {
        ThreadYield(game->thread, 0);
    }
    SeqLog(0, 2, 0.0f);
    for (j = 0; (f32)j < SecToFramesF32(2.0f); j++) {
        ThreadYield(game->thread, 0);
    }
    SeqLog(0, 1, 0.0f);
    SeqLog(0, 3, 0.0f);
    GameShell_MesStart();
    bgm = HuAudBGMPlay(0x3A);
    while (!(u8)GameShell_MesDone()) {
        ThreadYield(game->thread, 0);
    }
    SeqLog(0, 4, 0.0f);
    while (!fn_1_5D8(game)) {
        ThreadYield(game->thread, 0);
    }
    SeqLog(0, 8, 0.0f);
    HuAudSStreamFadeOut(bgm, 1000);
    GameShell_MesFinish();
    while (!(u8)GameShell_MesDone()) {
        ThreadYield(game->thread, 0);
    }
    /* upcast to the thread base (null stays null) */
    t1 = (u8 *)game;
    if (t1 != 0) {
        t1 += 0x30;
    }
    GameShell_FadeOutWait(t1);
    SeqLog(0, 9, 0.0f);
    t2 = (u8 *)game;
    if (t2 != 0) {
        t2 += 0x30;
    }
    GameShell_FadeInWait(t2);
    fn_1_678(game);
    fn_1_1EB74(0, 10, &game->winnerEnt, 0.0f);
    if (*(s32 *)(state + 0x78) == 1) {
        HuAudJinglePlay(0x68);
    } else {
        HuAudJinglePlay(0x6A);
    }
    GameShell_ShowResult();
    for (k = 0; k < lbl_1_bss_8; k++) {
        ThreadYield(game->thread, 0);
    }
    fn_1_16748(snd);
    GameShell_Finish();
    while (1) {
        ThreadYield(game->thread, -1);
    }
}

/* Entity records of the game state (bss_1C), as the state struct embeds them. */
typedef struct M753EntState_s {
    /* 0x00 */ u8 pad0[0x1C];
    /* 0x1C */ M753ENT ent[2];
    /* 0x6C */ u8 pad6C[0xC];
    /* 0x78 */ s32 winCount;
} M753ENTSTATE;

u8 fn_1_5D8(M753GAME *game)
{
    s32 i;
    M753ENTSTATE *state;
    u8 hit;
    void *timer;
    void *s1;
    void *s2;
    void *t1;
    void *t2;

    s1 = lbl_1_bss_1C;
    s2 = s1;
    state = s2;
    t1 = lbl_1_bss_24;
    t2 = t1;
    timer = t2;
    hit = 0;
    for (i = 0; i < 2; i++) {
        if (state->ent[i].hit != 0) {
            hit = 1;
        }
    }
    if (hit) {
        return 1;
    }
    return fn_1_CD24(timer);
}

/* Game state singleton as bytes. */
static inline void *M753_StateInstance(void)
{
    return lbl_1_bss_1C;
}

static inline u8 *M753_StateBytes(void)
{
    return (u8 *)M753_StateInstance();
}

#pragma dont_inline off
void fn_1_678(M753GAME *game)
{
    M753ENTSTATE *state;
    s32 e;
    s32 i;
    u8 *ent;
    s32 flagged;

    flagged = 0;
    state = (M753ENTSTATE *)M753_StateBytes();
    for (i = 0; i < 2; i++) {
        if (state->ent[i].hit == 0) {
            flagged++;
        }
    }
    if (flagged != 2) {
        printf((char *)lbl_1_data_28);
        for (e = 0; e < 2; e++) {
            ent = (u8 *)state + 0x1C + e * 0x28;
            if (ent[0x24] == 0) {
                extern void GameShell_WinnerAdd(s32 player); /* shell code: another source file of the original */

                GameShell_WinnerAdd(*(s32 *)(ent + 0x10));
                *&game->winnerEnt = e;
                state->winCount = state->winCount + 1;
                break;
            }
        }
    }
}
#pragma dont_inline on
#pragma dont_inline reset


struct M753Course5194_s;
extern void fn_1_577C(struct M753Course5194_s *p);
extern void fn_1_5844(struct M753Course5194_s *p);
struct M753CamRigR1_s;
extern void fn_1_6EDC(struct M753CamRigR1_s *p);
extern u8 lbl_1_data_558[];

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

extern f32 lbl_1_rodata_2C8;

void fn_1_62B8(f32 *thisP)
{
    thisP[9] = thisP[9] - 0.01f;
    if (thisP[9] < 0.0f) {
        thisP[9] = thisP[9] + lbl_1_rodata_2C8;
    }
    thisP[10] = thisP[10] - 0.01f;
    if (thisP[10] < 0.0f) {
        thisP[10] = thisP[10] + lbl_1_rodata_2C8;
    }
}

#pragma dont_inline on
void fn_1_4F3C(register u8 *thisP)
{
    fn_1_577C((struct M753Course5194_s *)thisP);
    if (fn_1_1A5F4((M753DELEGATE *)(thisP + 0x5C))) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x5C
            bl __ptmf_scall
            nop
        }
    }
    fn_1_5844((struct M753Course5194_s *)thisP);
}

void fn_1_6E78(register u8 *thisP)
{
    if (fn_1_1A5F4((M753DELEGATE *)(thisP + 0xE4))) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0xE4
            bl __ptmf_scall
            nop
        }
    }
    if (thisP[0xE0] != 0) {
        fn_1_6EDC((struct M753CamRigR1_s *)thisP);
    }
}
#pragma dont_inline reset

f32 fn_1_7454(u8 *thisP, Vec *target)
{
    Vec v;

    PSVECSubtract((Vec *)(thisP + 0x38), target, &v);
    PSVECNormalize(&v, &v);
    return 180.0 * atan2(v.x, v.z) / 3.141592653589793;
}

void *fn_1_8B4C(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_558;
        *(void **)(thisP + 0x48) = lbl_1_data_558 + 0x14;
        fn_1_1EA34(thisP + 0x48, 0);
        if (thisP != 0) {
            *(void **)thisP = (void *)&lbl_1_data_594;
            fn_1_1ACDC(thisP + 0x24, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Player object fields its controllers read (the full class is handled through byte offsets elsewhere). */
typedef struct M753CtrlPlayer_s {
    /* 0x00 */ u8 pad0[0x38];
    /* 0x38 */ s32 idx; /* player index */
} M753CTRLPLAYER;

void *fn_1_7850(M753HUMANCTRL *thisP, M753CTRLPLAYER *owner)
{
    M753PCTRL *base = &thisP->base;
    s32 idx;

    base->vtbl = (M753PCTRLVTBL *)&lbl_1_data_594;
    base->owner = (M753CTRLOWNER *)owner;
    fn_1_1AC48(&base->vpad, 1, 0.0f);
    thisP->base.vtbl = (M753PCTRLVTBL *)&lbl_1_data_580;
    idx = owner->idx;
    thisP->padNo = GwPlayerConf[idx].padNo;
    return thisP;
}


struct M753Course5194_s;
extern struct M753Course5194_s *fn_1_47C8(struct M753Course5194_s *p);
struct M753WaterFx_s;
extern struct M753WaterFx_s *fn_1_5E1C(struct M753WaterFx_s *p, s32 arg);
extern u8 *fn_1_9B88(u8 *p, s32 index, s32 arg);

/* Creates the two stage objects (0x68 and 0x2C bytes) after setting the background and fog. */
void fn_1_93D4(void *data)
{
    void *stage;
    void *extra;

    Hu3DBGColorSet(0, 0, 0);
    Hu3DFogSet(3200.0f, 12000.0f, 0xFF, 0xFF, 0xFF);
    stage = OpNew(0x68);
    if (stage != 0) {
        stage = fn_1_47C8(stage);
    }
    extra = OpNew(0x2C);
    if (extra != 0) {
        extra = fn_1_5E1C(extra, 0);
    }
}

/* Creates the two player objects (0xC0 bytes each). */
#pragma dont_inline on
void fn_1_947C(void *data)
{
    s32 slot[2];
    s32 i;
    void *obj;

    fn_1_154C8(slot);
    for (i = 0; i < 2; i++) {
        obj = OpNew(0xC0);
        if (obj != 0) {
            obj = fn_1_9B88(obj, i, slot[i]);
        }
    }
}

#pragma dont_inline reset
Vec fn_1_993C(u8 *thisP, s32 i)
{
    Vec **p = (Vec **)(thisP + 0x14);
    Vec *e = *p + i;

    return *e;
}

f32 fn_1_9980(u8 *thisP, s32 i)
{
    f32 **p = (f32 **)(thisP + 0x20);
    f32 *e = *p + i;
    f32 *e2 = e;

    return *e2;
}

void *fn_1_99BC(u8 *thisP)
{
    void *p = *(void **)(thisP + 0x10);

    return p;
}


/* Trivial setters. */
void fn_1_120E8(u8 *thisP, f32 v) { *(f32 *)(thisP + 0x1C) = v; }
void fn_1_13DEC(u8 *thisP, f32 v) { *(f32 *)(thisP + 0x30) = v; }
void fn_1_13DF4(u8 *thisP) { *(u8 *)(thisP + 0x40) = 1; }
void fn_1_13E00(u8 *thisP, f32 v) { *(f32 *)(thisP + 0x3C) = v; }
void fn_1_14E00(u8 *thisP, f32 v) { *(f32 *)(thisP + 0x28) = v; }
void fn_1_14E40(u8 *thisP, u8 v) { *(u8 *)(thisP + 0x2C) = v; }
void fn_1_14EA0(u8 *thisP, f32 v) { *(f32 *)(thisP + 0x24) = v; }

#define M753_B424_OBJ(thisP) (*(u8 **)(*(u8 **)((thisP) + 0xA8) + 0x3C))
void fn_1_B424(u8 *thisP)
{
    *(f32 *)(M753_B424_OBJ(thisP) + 0x70) += *(f32 *)(M753_B424_OBJ(thisP) + 0x6C);
}

#pragma dont_inline on
void fn_1_14E08(u8 *thisP, s32 v)
{
    fn_1_2845C((struct M753ModelRec_s *)(thisP + 0x10), (s16)v);
}
#pragma dont_inline reset

void fn_1_A684(u8 *thisP, s32 file)
{
    s16 mot = CharMotionCreate(*(s16 *)(thisP + 0x76), file);
    u16 **pd = (u16 **)(thisP + 0xBC);
    u16 *pos = *pd + *(s32 *)(thisP + 0xB8);

    fn_1_C090((M753S16VEC *)(thisP + 0xB4), pos, 1, (u16 *)&mot);
}


/* Entity animation counter: after 20 frames the entity's done flag is set. */
void fn_1_BDF0(M753PLAYERB *self)
{
    u8 *state;
    void *s1;
    void *s2;
    u8 *ent;

    s1 = lbl_1_bss_1C;
    s2 = s1;
    state = s2;

    ent = state + 0x1C + *(s32 *)((u8 *)self + 0x3C) * 0x28;
    if (ent[0x25] == 0) {
        *(s32 *)(ent + 0x1C) = *(s32 *)(ent + 0x1C) + 1;
        if (*(s32 *)(ent + 0x1C) >= 20) {
            *(s32 *)(ent + 0x1C) = 0;
            ent[0x25] = 1;
        }
    }
}

extern void fn_1_2CD94(void *p, s32 arg);
extern void fn_1_2CE48(void *p);
void fn_1_CD50(u8 *thisP, M753MSG *msg)
{
    switch (msg->type) {
        case 3:
            break;
        case 4:
            fn_1_2CD94(thisP + 4, 1);
            break;
        case 8:
            fn_1_2CE48(thisP + 4);
            break;
    }
}

void fn_1_D794(u8 *thisP, s32 index, u8 *src)
{
    u8 **pd = (u8 **)(thisP + 0x28);
    u8 *dst = *pd + index * 0x1C;
    u8 *d = dst;

    *(s32 *)(d + 0x0) = *(s32 *)(src + 0x0);
    *(f32 *)(d + 0x10) = *(f32 *)(src + 0x10);
    *(f32 *)(d + 0x14) = *(f32 *)(src + 0x14);
    *(f32 *)(d + 0x18) = *(f32 *)(src + 0x18);
    *(f32 *)(d + 0x4) = *(f32 *)(src + 0x4);
    *(f32 *)(d + 0x8) = *(f32 *)(src + 0x8);
    *(s32 *)(d + 0xC) = *(s32 *)(src + 0xC);
}

#pragma dont_inline on
M753OBSTINFO fn_1_D804(u8 *thisP, s32 index)
{
    u8 **pd = (u8 **)(thisP + 0x28);
    M753OBSTINFO *e = (M753OBSTINFO *)(*pd + index * 0x1C);

    return *e;
}
#pragma dont_inline reset

/* Position of entry index. */
Vec *fn_1_D868(Vec *volatile out, M753OBSTSET *thisP, s32 index) // MATCH HACK
{
    M753OBST *obj;
    M753OBST ***pp;
    M753OBST **e2;
    Vec *volatile *po; // MATCH HACK
    M753OBST **e;

    pp = (M753OBST ***)&thisP->objs.data;
    e = *pp + index;
    e2 = e;
    obj = *e2;
    *out = obj->pos;
    po = &out;
    return *po;
}

extern f64 lbl_1_rodata_940;
void fn_1_F3E4(f32 *thisP)
{
    if (thisP[9] < lbl_1_rodata_880) {
        thisP[9] = (f32)(thisP[9] + lbl_1_rodata_940);
    } else {
        thisP[9] = lbl_1_rodata_880;
    }
}


#pragma dont_inline on
void fn_1_13610(u8 *thisP)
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

void fn_1_1367C(u8 *thisP)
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

void fn_1_29E88(M753MOTMDL *thisP, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_29F1C(thisP, key), attr);
}
#pragma dont_inline reset

void fn_1_13D50(u8 *thisP, f32 *a, f32 *b, f32 v)
{
    if (thisP[0x40] != 0) {
        *(f32 *)(thisP + 0x18) = a[0];
        *(f32 *)(thisP + 0x1C) = a[1];
        *(f32 *)(thisP + 0x20) = a[2];
        *(f32 *)(thisP + 0x1C) = *(f32 *)(thisP + 0x1C) - 20.0f;
        *(f32 *)(thisP + 0x24) = b[0];
        *(f32 *)(thisP + 0x28) = b[1];
        *(f32 *)(thisP + 0x2C) = b[2];
        *(f32 *)(thisP + 0x3C) = v;
        thisP[0x34] = 1;
    }
}

extern f64 lbl_1_rodata_9B8;
extern f32 lbl_1_rodata_A20;
void fn_1_13E08(u8 *thisP)
{
    if (thisP[0x34] != 0) {
        *(f32 *)(thisP + 0x38) = (f32)(*(f32 *)(thisP + 0x38) + lbl_1_rodata_9B8);
        if (!(*(f32 *)(thisP + 0x38) < lbl_1_rodata_A20)) {
            *(f32 *)(thisP + 0x38) = 0.0f;
            thisP[0x34] = 0;
        }
    }
}

/* ===== Job r1p1 ===== */
#pragma dont_inline on
extern s32 lbl_1_rodata_270;

/* Creates the operator new heap on first use. */
void fn_1_1A528(void)
{
    if (lbl_1_bss_150 == 0) {
        s32 size = lbl_1_rodata_270;
        void *mem;

        switch (lbl_1_rodata_B10) {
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
            lbl_1_bss_150 = fn_1_1A998(m2, size);
        }
    }
}

/* Eased time ramp (0x14 bytes, built by fn_1_7648): `total` frames, `step` counts up; value goes from `a` to `b`. */
typedef struct M753Ramp_s {
    /* 0x00 */ s32 total;
    /* 0x04 */ s32 step;
    /* 0x08 */ f32 value;
    /* 0x0C */ f32 a;
    /* 0x10 */ f32 b;
} M753RAMP;
/* Camera blend object (new'd with 0xF0 bytes; bss_48 holds the singleton): moves a Hu3D camera between two poses. */
typedef struct M753CamRigR1_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 pad0C[4];
    /* 0x10 */ void *vtbl10;
    /* 0x14 */ u8 pad14[0x38 - 0x14];
    /* 0x38 */ M753LOOK look;
    /* 0x5C */ M753LOOKEX cam; /* camera state pushed to Hu3D camera 1 */
    /* 0x84 */ s32 unk84;
    /* 0x88 */ s32 unk88;
    /* 0x8C */ u8 pad8C[4];
    /* 0x90 */ s32 unk90;
    /* 0x94 */ M753RAMP ramp; /* eased 0..1 time */
    /* 0xA8 */ M753POSE from;
    /* 0xC4 */ M753POSE to;
    /* 0xE0 */ u8 unkE0;
    /* 0xE4 */ M753DELEGATE state;
} M753CAMRIGR1;

extern M753POSE lbl_1_rodata_408[2]; /* camera poses: start, end */
extern M753DELEGATE lbl_1_data_438;
extern f32 lbl_1_rodata_45C;
extern f32 lbl_1_rodata_460;
extern f32 lbl_1_rodata_464;
extern f32 lbl_1_rodata_468;
extern f32 lbl_1_rodata_46C;
extern f32 lbl_1_rodata_470;
extern f32 lbl_1_rodata_474;
extern f32 lbl_1_rodata_478;
extern void *lbl_1_bss_48;

/* Camera blend constructor: registers itself in bss_48, loads the two poses, creates Hu3D camera 1 and sets the viewport. */
void *fn_1_6B94(M753CAMRIGR1 *thisP)
{
    M753DELEGATE v;

    lbl_1_bss_48 = thisP;
    fn_1_23F4C(thisP, 5);
    fn_1_1EA18(&thisP->vtbl10);
    thisP->vtbl = lbl_1_data_480;
    thisP->vtbl10 = lbl_1_data_480 + 0x10;
    fn_1_1DB98(&thisP->cam);
    thisP->unk84 = 0;
    thisP->unk88 = -1;
    thisP->unk90 = 0;
    fn_1_7604((f32 *)&thisP->ramp, lbl_1_rodata_45C, 0);
    thisP->from = lbl_1_rodata_408[0];
    thisP->to = thisP->from;
    thisP->unkE0 = 1;
    v = lbl_1_data_438;
    thisP->state = v;
    fn_1_1EB20(&thisP->vtbl10, 0);
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, lbl_1_rodata_460, lbl_1_rodata_464, lbl_1_rodata_468, lbl_1_rodata_46C);
    Hu3DCameraViewportSet(1, lbl_1_rodata_45C, lbl_1_rodata_45C, lbl_1_rodata_470, lbl_1_rodata_474, lbl_1_rodata_45C, lbl_1_rodata_478);
    Hu3DCameraScissorSet(1, 0, 0, 640, 480);
    Hu3DBGColorSet(0, 0, 0);
    fn_1_1D434(&thisP->look, &lbl_1_rodata_408[0]);
    fn_1_1D434(&thisP->cam.look, &lbl_1_rodata_408[1]);
    fn_1_1BE58((M753CAMENT *)&thisP->look, 1);
    return thisP;
}

extern char lbl_1_data_3FB[];
extern char lbl_1_data_3E1[];

/* std::vector<s8>(n, value) fill constructor body. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_67F8 {
extern "C" char lbl_1_data_3E1[];
extern "C" char lbl_1_data_3FB[];
extern "C" void fn_1_67F8(__vector<s8, lbl_1_data_3E1> *self, u32 count, const s8 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_3FB);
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

/* Model record with a vector of motions behind it (size 0x10). */
typedef struct M753ModelMots_s {
    /* 0x00 */ M753MODELREC m;
    /* 0x04 */ M753VEC motions;
} M753MODELMOTS;

M753MODELMOTS *fn_1_298E0(M753MODELMOTS *m, M753MODELREC *src)
{
    fn_1_27FCC(&m->m, src);
    {
        M753VEC *m1 = &m->motions;
        M753VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return m;
}

/* Object holding a motion model at +0x10 and its current motion file at +0x54. */
typedef struct M753MotObj_s {
    /* 0x00 */ M753OBJ obj;
    /* 0x10 */ M753MOTMDL mdl;
    /* 0x20 */ u8 pad20[0x54 - 0x20];
    /* 0x54 */ s32 mot;
} M753MOTOBJ;

extern f32 lbl_1_rodata_924;
extern f32 lbl_1_rodata_880;
extern f32 lbl_1_rodata_A4C;
extern f32 lbl_1_rodata_9B0;
extern f32 lbl_1_rodata_A20;
extern f32 lbl_1_rodata_A38;
extern f64 lbl_1_rodata_9E8;

/* Switches to motion file `mot` (looping when `loop`) unless it is already playing. */
void fn_1_EC28(M753MOTOBJ *thisP, u32 mot, u8 loop)
{
    if (thisP->mot != mot) {
        fn_1_29C2C(&thisP->mdl, mot, lbl_1_rodata_924, lbl_1_rodata_880, !loop ? 0 : 0x40000001);
        thisP->mot = mot;
    }
}

/* Sprite anim `idx` of the stage anim table (bss_28). */
typedef struct M753StageAnims_s {
    /* 0x00 */ M753INTVEC anims;
} M753STAGEANIMS;
#define M753_STAGE_ANIM(dst, idx) \
    { \
        M753STAGEANIMS *r2; \
        M753STAGEANIMS *r0; \
        M753STAGEANIMS *r1; \
        ANIMDATA ***pd; \
        ANIMDATA **at; \
        ANIMDATA **at2; \
        ANIMDATA *a; \
        r0 = lbl_1_bss_28; \
        r1 = r0; \
        r2 = r1; \
        pd = (ANIMDATA ***)&r2->anims.data; \
        at = *pd + (idx); \
        at2 = at; \
        a = *at2; \
        (dst) = a; \
    }

/* Wave decal (engine object, type 7; vtable data_968). */
typedef struct M753Wave_s {
    /* 0x00 */ M753OBJ obj;
    /* 0x10 */ M753MODELREC rec;
    /* 0x14 */ ANIMDATA *anim;
    /* 0x18 */ u8 pad18[0x30 - 0x18];
    /* 0x30 */ f32 unk30;
    /* 0x34 */ u8 unk34;
    /* 0x38 */ f32 unk38;
    /* 0x3C */ f32 unk3C;
    /* 0x40 */ u8 unk40;
} M753WAVE;

M753WAVE *fn_1_13BDC(M753WAVE *thisP)
{
    fn_1_23F4C(thisP, 7);
    fn_1_27D00(&thisP->rec, fn_1_13BA4);
    thisP->obj.vtbl = (void **)lbl_1_data_968;
    thisP->unk30 = lbl_1_rodata_A4C;
    thisP->unk34 = 0;
    thisP->unk38 = lbl_1_rodata_9B0;
    thisP->unk3C = lbl_1_rodata_9B0;
    thisP->unk40 = 0;
    M753_STAGE_ANIM(thisP->anim, 1);
    fn_1_28608(&thisP->rec, thisP);
    fn_1_2845C(&thisP->rec, 5);
    fn_1_28494(&thisP->rec, 1);
    return thisP;
}

M753RIPPLE *fn_1_12C24(M753RIPPLE *thisP, s32 cam)
{
    fn_1_23F4C(thisP, 7);
    fn_1_27D00(&thisP->rec, fn_1_12BEC);
    thisP->obj.vtbl = (void **)lbl_1_data_988;
    thisP->active = 0;
    thisP->t = lbl_1_rodata_9B0;
    thisP->alpha = lbl_1_rodata_9B0;
    M753_STAGE_ANIM(thisP->anim, 1);
    fn_1_28608(&thisP->rec, thisP);
    fn_1_2845C(&thisP->rec, 1);
    fn_1_28494(&thisP->rec, 1);
    return thisP;
}

M753RINGS *fn_1_1339C(M753RINGS *thisP, s32 cam, Vec *pos, Vec *rot, Vec *size)
{
    s32 i;

    fn_1_23F4C(thisP, 7);
    fn_1_27D00(&thisP->rec, fn_1_13364);
    thisP->obj.vtbl = (void **)lbl_1_data_978;
    thisP->pos = *pos;
    thisP->rot = *rot;
    thisP->size = *size;
    thisP->cam = cam;
    M753_STAGE_ANIM(thisP->anim, 1);
    fn_1_28608(&thisP->rec, thisP);
    fn_1_2845C(&thisP->rec, 5);
    fn_1_28494(&thisP->rec, 1);
    for (i = 0; i < 3; i++) {
        thisP->t[i] = lbl_1_rodata_A38 * i;
    }
    return thisP;
}

/* Shadow of a racer (vtable data_958); size at +0x24 is the half width. */
M753SHADOW *fn_1_14BFC(M753SHADOW *thisP, s32 cam, f32 size, s32 layer)
{
    fn_1_23F4C(thisP, 7);
    fn_1_27D00(&thisP->rec, fn_1_14BC4);
    thisP->obj.vtbl = (void **)lbl_1_data_958;
    thisP->size = size;
    *(f32 *)((u8 *)thisP + 0x28) = lbl_1_rodata_A20;
    *((u8 *)thisP + 0x2C) = 0;
    M753_STAGE_ANIM(thisP->anim, 2);
    fn_1_28100(&thisP->rec, 1);
    fn_1_280C8(&thisP->rec, 0x4000);
    thisP->pos.x = lbl_1_rodata_9B0;
    thisP->pos.y = lbl_1_rodata_9B0;
    thisP->pos.z = lbl_1_rodata_9B0;
    fn_1_28608(&thisP->rec, thisP);
    fn_1_2845C(&thisP->rec, (s16)layer);
    fn_1_28494(&thisP->rec, (u16)cam);
    return thisP;
}

/* M753_LISTEN variant that copies the delegate through a pointer (m761 style). */
#define M753_LISTEN2(lst, dlg, self, key, fn) \
    do { \
        M753DELEGATE m = (dlg); \
        M753DELEGATE m2 = m; \
        M753DELEGATE m3 = m2; \
        M753DELEGATE *p3 = &m3; \
        M753BOUND b; \
        M753BOUND *pb; \
        M753BOUND *pb2; \
        M753BOUND *pb3; \
        *(M753DELEGATE *)&b.mfn = *p3; \
        pb = &b; \
        b.obj = (self); \
        pb2 = &b; \
        pb3 = &b; \
        fn((lst), (void *)pb3, (key)); \
    } while (0)


extern GXColor lbl_1_rodata_3A4;
extern f32 lbl_1_rodata_3A8[2][3];
extern f32 lbl_1_rodata_3C0[2][3];
extern f32 lbl_1_rodata_384;
extern f32 lbl_1_rodata_394;
extern f32 lbl_1_rodata_2C4;

void fn_1_638C(M753WATERFX *thisP, HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat)
{
    Mtx trans;
    Mtx tex;
    Mtx proj;
    HU3D_CAMERA *cam;

    {
        M753GRAB *grab = thisP->grab;
        GXTexObj *a = &grab->tex;
        GXTexObj *t = a;

        GXLoadTexObj(t, GX_TEXMAP0);
    }
    HuSprTexLoad(thisP->texA, 0, GX_TEXMAP1, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    HuSprTexLoad(thisP->texB, 0, GX_TEXMAP3, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    GXSetTevColor(GX_TEVREG0, lbl_1_rodata_3A4);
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
    C_MTXLightPerspective(proj, cam->fov, cam->aspect, lbl_1_rodata_384, lbl_1_rodata_394, lbl_1_rodata_384, lbl_1_rodata_384);
    PSMTXConcat(proj, drawObj->matrix, tex);
    GXLoadTexMtxImm(tex, GX_TEXMTX0, GX_MTX3x4);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_POS, GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
    PSMTXTrans(trans, lbl_1_rodata_2C4, thisP->scrollA, lbl_1_rodata_2C4);
    GXLoadTexMtxImm(trans, GX_TEXMTX1, GX_MTX2x4);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX1, GX_FALSE, GX_PTIDENTITY);
    PSMTXTrans(trans, thisP->scrollB, thisP->scrollB, lbl_1_rodata_2C4);
    GXLoadTexMtxImm(trans, GX_TEXMTX2, GX_MTX2x4);
    GXSetTexCoordGen2(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX2, GX_FALSE, GX_PTIDENTITY);
    GXSetNumIndStages(1);
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD2, GX_TEXMAP3);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetIndTexMtx(GX_ITM_1, lbl_1_rodata_3A8, 0);
    GXSetIndTexMtx(GX_ITM_2, lbl_1_rodata_3C0, 0);
    GXSetTevIndWarp(GX_TEVSTAGE0, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_1);
    GXSetTevIndWarp(GX_TEVSTAGE1, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_2);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
}

extern s8 lbl_1_data_348;

#pragma dont_inline reset

#pragma dont_inline off
void fn_1_12950(M753FXOBJ *thisP, Vec *pos)
{
    HU3D_PARTICLE *particle = thisP->particle;
    HU3D_PARTICLE_DATA *d = particle->data;
    s32 i;

    thisP->active = 1;
    thisP->stop = 0;
    thisP->pos.x = pos->x;
    thisP->pos.y = pos->y;
    thisP->pos.z = pos->z;
    Hu3DModelAttrReset(thisP->model, M753_ATTR_DISPOFF);
    for (i = 0; i < particle->maxCnt; i++, d++) {
        fn_1_123C4(thisP, d);
        d->color.a = RandNext();
    }
}
#pragma dont_inline on

M753FXOBJ *fn_1_12134(M753FXOBJ *thisP, s32 cam, Vec *pos, Vec *size, Vec *rot)
{
    s32 id;
    s32 cnt;

    fn_1_23F4C(thisP, 7);
    thisP->obj.vtbl = (void **)lbl_1_data_998;
    thisP->pos = *pos;
    thisP->rot = *rot;
    thisP->size = *size;
    thisP->active = 0;
    thisP->stop = 0;
    thisP->cam = cam;
    {
        M753STAGEANIMS *res;
        M753STAGEANIMS *r0 = lbl_1_bss_28;
        M753STAGEANIMS *r1 = r0;

        res = r1;
        cnt = 32.0f * thisP->size.z;
        if (cnt > 0x40) {
            cnt = 0x40;
        }
        {
            ANIMDATA ***pd = (ANIMDATA ***)&res->anims.data;
            ANIMDATA **at = *pd + 0;
            ANIMDATA **at2 = at;
            ANIMDATA *a = *at2;

            thisP->anim = a;
        }
    }
    id = Hu3DParticleCreate(thisP->anim, cnt);
    thisP->model = (s16)id;
    thisP->particle = Hu3DData[(s16)id].hookData;
    thisP->particle->work = thisP;
    Hu3DParticleHookSet(id, fn_1_120F0);
    Hu3DParticleColSet(id, 0xE0, 0xFF, 0xFF);
    Hu3DParticleTPLvlSet(id, 0.0f);
    Hu3DParticleBlendModeSet(id, 0);
    Hu3DParticleHookSet(id, fn_1_120F0);
    Hu3DModelLayerSet(id, 5);
    Hu3DModelCameraSet(id, 1);
    Hu3DModelPosSetV(id, &thisP->pos);
    Hu3DModelRotSetV(id, &thisP->rot);
    thisP->active = 1;
    thisP->stop = 0;
    Hu3DModelAttrReset(id, M753_ATTR_DISPOFF);
    thisP->rot.x = rot->x;
    thisP->rot.y = rot->y;
    thisP->rot.z = rot->z;
    fn_1_12950(thisP, pos);
    return thisP;
}

extern f32 lbl_1_bss_130;

/* Particle hook of the mist ring: fades, grows and respawns every particle; switches the model off when idle. */
#pragma dont_inline off
void fn_1_125B4(M753FXOBJ *thisP, Mtx mtx)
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
                fn_1_123C4(thisP, d);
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
            d->vel.y -= lbl_1_bss_130;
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
            Hu3DModelAttrSet(thisP->model, M753_ATTR_DISPOFF);
        }
    }
}
#pragma dont_inline on

/* Ripple decal draw: textured quad that grows and fades. */
void fn_1_12E6C(M753RIPPLE *thisP, Mtx cam)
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
            GXColor color = { 0xFF, 0xFF, 0xFF, 0x00 };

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


#pragma dont_inline off
/* Particle hook of the burst effect: fades in, rises, shrinks out and respawns. */
void fn_1_11AA0(M753FX *thisP, Mtx mtx)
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
                fn_1_118F0(thisP, d);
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
            d->vel.y -= lbl_1_bss_130;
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
            Hu3DModelAttrSet(thisP->model, M753_ATTR_DISPOFF);
        }
    }
}

#pragma dont_inline on

/* Result clock (engine object type 0, singleton bss_24, vtable data_7D8, 0xC bytes): wraps a 30 s MgTimer. */
typedef struct M753ClockObj_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ M753MGTIMER timeout;
    /* 0x08 */ u8 timeoutOn;
} M753CLOCKOBJ;

extern void *fn_1_2CB00(M753MGTIMER *t, s32 arg);
extern void fn_1_2CBEC(M753MGTIMER *t, s32 frames, s32 a, s32 b);
extern void fn_1_2CCA4(M753MGTIMER *t, s32 mode, s32 on);
extern u8 lbl_1_data_7D8[];

M753CLOCKOBJ *fn_1_CBE8(M753CLOCKOBJ *thisP)
{
    fn_1_1EA18(thisP);
    {
        M753MGTIMER *t = &thisP->timeout;

        if (t != 0) {
            t = (M753MGTIMER *)((u8 *)t - 4);
        }
        lbl_1_bss_24 = t;
    }
    thisP->vtbl = lbl_1_data_7D8;
    fn_1_2CB00(&thisP->timeout, 0);
    thisP->timeoutOn = 0;
    fn_1_1EB20(thisP, 0);
    fn_1_2CBEC(&thisP->timeout, SecToFrames(30), 0, 0);
    fn_1_2CCA4(&thisP->timeout, 1, 0);
    return thisP;
}

/* Burst effect constructor (0x30 particles, res anim 0). */
M753FX *fn_1_116E0(M753FX *thisP, s32 cam)
{
    s32 id;

    thisP->active = 0;
    thisP->stop = 0;
    thisP->scale = lbl_1_rodata_9B0;
    M753_STAGE_ANIM(thisP->anim, 0);
    id = Hu3DParticleCreate(thisP->anim, 0x30);
    thisP->particle = Hu3DData[(s16)id].hookData;
    thisP->particle->work = thisP;
    Hu3DParticleHookSet(id, fn_1_1169C);
    Hu3DParticleColSet(id, 0xE0, 0xFF, 0xFF);
    Hu3DParticleTPLvlSet(id, lbl_1_rodata_9B0);
    Hu3DParticleBlendModeSet(id, 0);
    Hu3DParticleHookSet(id, fn_1_1169C);
    Hu3DModelLayerSet(id, 5);
    Hu3DModelCameraSet(id, 1);
    Hu3DModelPosSet(id, lbl_1_rodata_9B0, lbl_1_rodata_9B0, lbl_1_rodata_9B0);
    Hu3DModelRotSet(id, lbl_1_rodata_9B0, lbl_1_rodata_9B0, lbl_1_rodata_9B0);
    thisP->pos.x = lbl_1_rodata_9B0;
    thisP->pos.y = lbl_1_rodata_9B0;
    thisP->pos.z = lbl_1_rodata_9B0;
    thisP->model = id;
    return thisP;
}

M753FX *fn_1_14388(M753FX *thisP)
{
    s32 id;

    thisP->active = 0;
    M753_STAGE_ANIM(thisP->anim, 0);
    id = Hu3DParticleCreate(thisP->anim, 0x20);
    thisP->particle = Hu3DData[(s16)id].hookData;
    thisP->particle->work = thisP;
    Hu3DParticleHookSet(id, fn_1_14344);
    Hu3DParticleColSet(id, 0xE0, 0xFF, 0xFF);
    Hu3DParticleTPLvlSet(id, lbl_1_rodata_9B0);
    Hu3DParticleBlendModeSet(id, 0);
    Hu3DParticleHookSet(id, fn_1_14344);
    Hu3DModelLayerSet(id, 5);
    Hu3DModelCameraSet(id, 1);
    Hu3DModelPosSet(id, lbl_1_rodata_9B0, lbl_1_rodata_9B0, lbl_1_rodata_9B0);
    Hu3DModelRotSet(id, lbl_1_rodata_9B0, lbl_1_rodata_9B0, lbl_1_rodata_9B0);
    thisP->pos.x = lbl_1_rodata_9B0;
    thisP->pos.y = lbl_1_rodata_9B0;
    thisP->pos.z = lbl_1_rodata_9B0;
    thisP->scale = lbl_1_rodata_A20;
    thisP->model = id;
    return thisP;
}
#pragma dont_inline on

extern f32 lbl_1_rodata_A28;
extern f32 lbl_1_rodata_A2C;
extern f32 lbl_1_rodata_9D4;
extern f32 lbl_1_rodata_9C8;
extern GXColor lbl_1_rodata_A50;

/* Wave decal draw: quad that slides forward while it fades. */
#pragma dont_inline off
void fn_1_13E64(M753WAVE *thisP, Mtx cam)
{
    Mtx mT;
    Mtx mS;
    Mtx mR;
    f32 alpha;
    f32 s;
    f32 off;
    f32 half;

    if (thisP->unk40) {
        if (thisP->unk34) {
            alpha = 255.0f * (1.0f - thisP->unk38) * thisP->unk3C;
            if (alpha <= lbl_1_rodata_9B0) {
                return;
            }
            off = lbl_1_rodata_9C8 * thisP->unk38;
            PSMTXTrans(mT, *(f32 *)((u8 *)thisP + 0x18), *(f32 *)((u8 *)thisP + 0x1C), *(f32 *)((u8 *)thisP + 0x20) + off);
            s = lbl_1_rodata_A20 + lbl_1_rodata_A2C * thisP->unk38;
            PSMTXScale(mS, s, lbl_1_rodata_A20, s);
            PSMTXRotRad(mR, 'y', lbl_1_rodata_9D4 * *(f32 *)((u8 *)thisP + 0x28));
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
        half = thisP->unk30;
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXWGFifo.f32 = -half;
        GXWGFifo.f32 = lbl_1_rodata_9B0;
        GXWGFifo.f32 = -half;
        GXWGFifo.f32 = lbl_1_rodata_9B0;
        GXWGFifo.f32 = lbl_1_rodata_A20;
        GXWGFifo.f32 = half;
        GXWGFifo.f32 = lbl_1_rodata_9B0;
        GXWGFifo.f32 = -half;
        GXWGFifo.f32 = lbl_1_rodata_A20;
        GXWGFifo.f32 = lbl_1_rodata_A20;
        GXWGFifo.f32 = half;
        GXWGFifo.f32 = lbl_1_rodata_9B0;
        GXWGFifo.f32 = half;
        GXWGFifo.f32 = lbl_1_rodata_A20;
        GXWGFifo.f32 = lbl_1_rodata_9B0;
        GXWGFifo.f32 = -half;
        GXWGFifo.f32 = lbl_1_rodata_9B0;
        GXWGFifo.f32 = half;
        GXWGFifo.f32 = lbl_1_rodata_9B0;
        GXWGFifo.f32 = lbl_1_rodata_9B0;
        }
    }
}
#pragma dont_inline on

extern GXColor lbl_1_rodata_A5C;

/* Shadow draw: textured square under the racer, optionally depth tested, alpha scaled by a field. */
#pragma dont_inline off
void fn_1_14EA8(M753SHADOW *thisP, Mtx cam)
{
    Mtx m;
    f32 s;

    PSMTXTrans(m, thisP->pos.x, thisP->pos.y, thisP->pos.z);
    PSMTXConcat(cam, m, m);
    GXLoadPosMtxImm(m, 0);
    HuSprTexLoad(thisP->anim, 0, 0, 0, 0, 1);
    if (*((u8 *)thisP + 0x2C) == 0) {
        GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    } else {
        GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    }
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
        GXColor color = lbl_1_rodata_A5C;

        color.a = color.a * *(f32 *)((u8 *)thisP + 0x28);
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
    GXWGFifo.f32 = lbl_1_rodata_9B0;
    GXWGFifo.f32 = -s;
    GXWGFifo.f32 = lbl_1_rodata_9B0;
    GXWGFifo.f32 = lbl_1_rodata_9B0;
    GXWGFifo.f32 = s;
    GXWGFifo.f32 = lbl_1_rodata_9B0;
    GXWGFifo.f32 = -s;
    GXWGFifo.f32 = lbl_1_rodata_A20;
    GXWGFifo.f32 = lbl_1_rodata_9B0;
    GXWGFifo.f32 = s;
    GXWGFifo.f32 = lbl_1_rodata_9B0;
    GXWGFifo.f32 = s;
    GXWGFifo.f32 = lbl_1_rodata_A20;
    GXWGFifo.f32 = lbl_1_rodata_A20;
    GXWGFifo.f32 = -s;
    GXWGFifo.f32 = lbl_1_rodata_9B0;
    GXWGFifo.f32 = s;
    GXWGFifo.f32 = lbl_1_rodata_9B0;
    GXWGFifo.f32 = lbl_1_rodata_A20;
}

#pragma dont_inline on

extern f32 lbl_1_rodata_9E4;
extern f32 lbl_1_rodata_9DC;
extern f32 lbl_1_rodata_9E0;
extern f32 lbl_1_rodata_A58;

#pragma dont_inline off
void fn_1_1475C(M753FX *thisP, Mtx mtx)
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
            d->vel.y += lbl_1_rodata_9E4 * -lbl_1_bss_130;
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
            Hu3DModelAttrSet(thisP->model, M753_ATTR_DISPOFF);
        }
    }
}

#pragma dont_inline on

/* Vec = (x, y, z) through double temporaries. */
#define M753_VecSet(vp, X, Y, Z)     do {         double vx;         double vy;         double vz;         vz = (Z);         vy = (Y);         vx = (X);         (vp)->x = vx;         (vp)->y = vy;         (vp)->z = vz;     } while (0)

#pragma dont_inline on

#pragma dont_inline on


extern f32 lbl_1_rodata_880;
extern f32 lbl_1_rodata_8AC;
extern f32 lbl_1_rodata_8EC;
extern f32 lbl_1_rodata_900;
extern f32 lbl_1_rodata_8CC;
extern f32 lbl_1_rodata_920;
extern f32 lbl_1_rodata_908;

/* Places an obstacle: position, rotation and scale, with its shadow and rings following. */
void fn_1_10904(M753OBST *thisP, Vec *pos, Vec *rot, f32 scale)
{
    s32 i;

    if (thisP->s74 == 0) {
        thisP->pos.x = pos->x;
        thisP->pos.y = pos->y;
        thisP->pos.z = pos->z;
        thisP->rot.x = rot->x;
        thisP->rot.y = rot->y;
        thisP->rot.z = rot->z;
        thisP->scale = scale;
        thisP->f8C = lbl_1_rodata_8CC * thisP->scale;
        thisP->f78 = lbl_1_rodata_900;
        fn_1_283DC(&thisP->mdl.rec, scale);
        fn_1_14EA0((u8 *)thisP->shadow, lbl_1_rodata_8EC * scale);
        {
            Vec v = thisP->pos;

            v.y -= lbl_1_rodata_920;
            fn_1_14DAC(thisP->shadow, &v);
        }
        {
            f32 ringScale = lbl_1_rodata_8CC * scale;

            if (ringScale > lbl_1_rodata_8AC) {
                ringScale = lbl_1_rodata_8AC;
            }
            for (i = 0; i < 6; i++) {
                fn_1_13DEC((u8 *)thisP->ring[i], ringScale);
            }
        }
    }
}

extern u8 lbl_1_bss_128;
extern s8 lbl_1_bss_129;
extern f32 lbl_1_rodata_914;
extern f32 lbl_1_rodata_8D8;
extern f32 lbl_1_rodata_8C8;
extern f32 lbl_1_rodata_918;
extern f32 lbl_1_rodata_91C;
extern M753DELEGATE lbl_1_data_834;
extern M753DELEGATE lbl_1_data_840;

/* Tries to make this obstacle the active one; only one may be active (gate in bss_128). Returns 1 on success. */
u8 fn_1_E964(M753OBST *thisP)
{
    s32 i;
    f32 ringScale;

    if (lbl_1_bss_129 == 0) {
        lbl_1_bss_128 = 0;
        lbl_1_bss_129 = 1;
    }
    if (lbl_1_bss_128 == 1) {
        return 0;
    }
    if (thisP->type != 1) {
        return 0;
    }
    lbl_1_bss_128 = 1;
    thisP->type = 3;
    thisP->v44.y = lbl_1_rodata_914 * thisP->f78;
    thisP->f58 = lbl_1_rodata_880;
    thisP->f5c = fn_1_2B894(lbl_1_rodata_8D8);
    thisP->active = 1;
    thisP->s74 = 2;
    thisP->pos.x = lbl_1_rodata_918;
    thisP->pos.y = lbl_1_rodata_880;
    thisP->pos.z = lbl_1_rodata_91C;
    fn_1_28100(&thisP->mdl.rec, 1);
    thisP->f60 = lbl_1_rodata_880;
    thisP->s80 = 0;
    thisP->f94 = lbl_1_rodata_8C8;
    thisP->scale = lbl_1_rodata_8C8;
    thisP->f8C = lbl_1_rodata_8CC * thisP->scale;
    thisP->f78 = lbl_1_rodata_900;
    fn_1_283DC(&thisP->mdl.rec, thisP->scale);
    fn_1_14EA0((u8 *)thisP->shadow, lbl_1_rodata_8EC * thisP->scale);
    {
        Vec v = thisP->pos;

        v.y -= lbl_1_rodata_920;
        fn_1_14DAC(thisP->shadow, &v);
    }
    ringScale = lbl_1_rodata_8CC * thisP->scale;
    if (ringScale > lbl_1_rodata_8AC) {
        ringScale = lbl_1_rodata_8AC;
    }
    for (i = 0; i < 6; i++) {
        fn_1_13DEC((u8 *)thisP->ring[i], ringScale);
    }
    thisP->stateNext = lbl_1_data_834;
    M753_SET_CB(thisP->state, lbl_1_data_840);
    return 1;
}


extern u8 lbl_1_data_8C4[];
extern M753DELEGATE lbl_1_data_810;
extern M753DELEGATE lbl_1_data_81C;
extern M753DELEGATE lbl_1_data_828;
extern u32 lbl_1_rodata_8A0[];
extern f32 lbl_1_rodata_904;
extern f32 lbl_1_rodata_90C;
extern f32 lbl_1_rodata_910;
extern f32 lbl_1_rodata_8A8;
extern f32 lbl_1_rodata_8C0;


extern u8 lbl_1_data_8D4[];
extern f32 lbl_1_rodata_8CC;
extern f32 lbl_1_rodata_8D0;
extern char lbl_1_data_8E4[];
extern char lbl_1_data_901[];
extern void *lbl_1_bss_64;

extern void fn_1_10A90(M753VEC *v, M753OBSTINFO *pos, u32 n, M753OBSTINFO *val);


extern Vec lbl_1_rodata_618;
extern Vec lbl_1_rodata_624;

void fn_1_94F4(void *data)
{
    M753SPOTS29D0 *spots;
    M753OBSTSET *obst;
    M753NPC *npc;
    Vec va;
    Vec vb;

    spots = OpNew(0x2C);
    if (spots != 0) {
        spots = fn_1_29D0(spots);
    }
    obst = OpNew(0x2C);
    if (obst != 0) {
        obst = fn_1_D0CC(obst);
    }
    va = lbl_1_rodata_618;
    vb = lbl_1_rodata_624;
    npc = OpNew(0x60);
    if (npc != 0) {
        npc = fn_1_B48(npc, &va, &vb);
    }
}

extern M753DELEGATE lbl_1_data_50C;
extern f32 lbl_1_rodata_4F0;

/* COM controller (vtable data_558, size 0xB4): the steering controller of a computer player. */
void *fn_1_7B50(u8 *thisP, u8 *owner, s32 a, s32 dif)
{
    u8 *t = thisP;

    *(void **)t = (void *)&lbl_1_data_594;
    *(u8 **)(t + 0x20) = owner;
    fn_1_1AC48((M753VPAD *)(t + 0x24), 1, lbl_1_rodata_4F0);
    fn_1_1EA18(thisP + 0x48);
    *(void **)thisP = lbl_1_data_558;
    *(void **)(thisP + 0x48) = lbl_1_data_558 + 0x14;
    *(s32 *)(thisP + 0x7C) = 0;
    *(s32 *)(thisP + 0x80) = 0;
    thisP[0x84] = 1;
    thisP[0x85] = 0;
    thisP[0x86] = 0;
    *(s32 *)(thisP + 0x88) = dif;
    *(s32 *)(thisP + 0x8C) = 0;
    *(s32 *)(thisP + 0x90) = 0;
    fn_1_1EB20(thisP + 0x48, 0);
    {
        s32 slot = *(s32 *)(owner + 0x38);

        *(s32 *)(thisP + 0x70) = GwPlayerConf[slot].padNo;
    }
    *(s32 *)(thisP + 0x74) = a;
    *(void **)(thisP + 0x1C) = *(void **)(owner + 0xA8);
    *(f32 *)(thisP + 0x4C) = lbl_1_rodata_4F0;
    *(f32 *)(thisP + 0x50) = lbl_1_rodata_4F0;
    *(f32 *)(thisP + 0x54) = lbl_1_rodata_4F0;
    fn_1_7D00((s32 *)thisP);
    M753_SET_CB(*(M753DELEGATE *)(thisP + 0xA8), lbl_1_data_50C);
    return thisP;
}

/* Creates the controller of a player: a COM steering controller or the human pad controller. */
void *fn_1_A260(u8 *thisP, s32 idx)
{
    if (GwPlayerConf[idx].iscom != 0) {
        void *o = OpNew(0xB4);

        if (o != 0) {
            o = fn_1_7B50(o, thisP, *(s32 *)(thisP + 0x3C), GwPlayerConf[idx].dif);
        }
        return o;
    } else {
        void *o = OpNew(0x4C);

        if (o != 0) {
            o = fn_1_7850(o, (M753CTRLPLAYER *)thisP);
        }
        return o;
    }
}

#pragma dont_inline off
/* vector<M753OBSTINFO>::insert(pos, n, value) from the MSL headers. The element is assigned member by member (its
 * position is a class with its own operator=) and copy-constructed as a block. */
#pragma cplusplus on
namespace std {
namespace __fn_1_10A90 {
extern "C" char lbl_1_data_8E4[];
extern "C" char lbl_1_data_901[];
struct ObstInfo {
    s32 unk0;
    f32 unk4;
    f32 unk8;
    s32 idx;
    __words<3> pos;
    ObstInfo &operator=(const ObstInfo &other)
    {
        unk0 = other.unk0;
        unk4 = other.unk4;
        unk8 = other.unk8;
        idx = other.idx;
        pos = other.pos;
        return *this;
    }
};
template <> inline void __vector<ObstInfo, lbl_1_data_901>::clear() { ::fn_1_1123C((M753VEC *)this); }
extern "C" void fn_1_10A90(__vector<ObstInfo, lbl_1_data_901> *self, ObstInfo *position, u32 count, const ObstInfo &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_8E4);
        }
        if (self->size_ + count <= self->capacity()) {
            ObstInfo *last = self->end();
            u32 tail = last - position;
            const ObstInfo *source = &value;
            if (count > tail) {
                ObstInfo *out = last;
                while (count > tail) {
                    self->allocator_ref().construct(out, value);
                    ++out;
                    --count;
                    ++self->size_;
                }
                ObstInfo *in = position;
                while (in < last) {
                    self->allocator_ref().construct(out, *in);
                    ++in;
                    ++out;
                    ++self->size_;
                }
            } else {
                ObstInfo *in = last - count;
                ObstInfo *out = last;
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
            __vector<ObstInfo, lbl_1_data_901> temporary(self->allocator_ref());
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
            ObstInfo *out = temporary.storage_ref();
            ObstInfo *in = self->begin();
            ObstInfo *last = self->end();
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
/* Empties a vector of 0x1C byte records (the elements need no destructor). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1123C {
extern "C" void fn_1_1123C(__vector<__words<7> > *self)
{
    __words<7> *first = self->storage_ref();
    __words<7> *last = first + self->size_;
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


/* Records the current position of the first 15 objects of the node model (twice) and the object pointers. */
#pragma dont_inline off
void fn_1_5194(M753COURSE5194 *thisP)
{
    s16 id = M753_ModelId(thisP->nodes);
    HSF_DATA *hsf;
    HSF_OBJECT *obj;
    void *constData; /* read from the first object and never used */
    s32 i;
    Vec p;

    hsf = Hu3DData[id].hsf;
    obj = hsf->object;
    constData = obj->constData;
    Hu3DMotionCalc(id);
    for (i = 0; i < 15; i++, obj++) {
        M753_VecSetD(&p, obj->mesh.curr.pos.x, obj->mesh.curr.pos.y, obj->mesh.curr.pos.z);
        fn_1_3E54(&thisP->vecA, M753_VecVecEnd(&thisP->vecA), 1, &p);
        fn_1_3E54(&thisP->vecB, M753_VecVecEnd(&thisP->vecB), 1, &p);
        VecInsert(&thisP->objs, M753_IntVecEnd(&thisP->objs), 1, (s32 *)&obj);
        Hu3DMotionNoMotSet(id, obj->name, 0x220);
    }
}
#pragma dont_inline reset


typedef void *(*M753DTORFN)(void *, s32);
extern u8 lbl_1_data_734[];
extern M753DELEGATE lbl_1_data_6A8;
extern f32 lbl_1_rodata_71C;
extern f32 lbl_1_rodata_720;
extern f64 lbl_1_rodata_728;
extern f64 lbl_1_rodata_730;
extern f32 lbl_1_bss_E4;

/* Racer object (engine type 1, vtable data_734, 0xC0 bytes): the MgPlayer actor with its motions, controller and effects. */
#pragma cplusplus on
/* C++ view of an object with its vptr at +0 (slot 0 = vtable + 8: the virtual destructor). */
struct M753VObj0 {
    virtual M753VObj0 *vdtor(s16 del);
};

extern "C" u8 *fn_1_9B88(u8 *self, s32 slot, s32 pad)
{
    MGACTOR_PARAM param;
    void *ctrl;
    s32 i;
    Vec *home;
    M753INTVEC *v2;
    M753LIST *l1;
    M753INTVEC *v1;
    M753LIST *l2;

    fn_1_23F4C(self, 1);
    fn_1_1EA18(self + 0x10);
    *(void **)(self + 8) = lbl_1_data_734;
    *(void **)(self + 0x10) = lbl_1_data_734 + 0x10;
    *(s32 *)(self + 0x14) = 0;
    *(s32 *)(self + 0x18) = 0;
    {
        l1 = (M753LIST *)(self + 0x28);
        l2 = l1;

        fn_1_C7C4(l2);
    }
    *(s32 *)(self + 0x38) = pad;
    *(s32 *)(self + 0x3C) = slot;
    *(s32 *)(self + 0x40) = 0;
    *(s32 *)(self + 0x44) = 1;
    *(s32 *)(self + 0x48) = 0x1E;
    self[0x4D] = 1;
    self[0x4E] = 0;
    *(s32 *)(self + 0x50) = 0;
    *(s32 *)(self + 0xAC) = 0;
    *(s32 *)(self + 0xB0) = -1;
    {
        v1 = (M753INTVEC *)(self + 0xB4);
        v2 = v1;

        v2->unk0 = 0;
        v2->count = 0;
        v2->data = 0;
    }
    *(s32 *)(self + 0x78) = GwPlayerConf[*(s32 *)(self + 0x38)].charNo;
    fn_1_1EB20(self + 0x10, 0);
    M753_SET_CB(*(M753DELEGATE *)(self + 0x68), lbl_1_data_6A8);
    param.height = lbl_1_rodata_71C;
    param.radius = lbl_1_bss_E4;
    param.param = *(s32 *)(self + 0x3C);
    param.type = 0;
    param.attr = 0;
    param.correctHookParam = 0;
    param.narrowHook = fn_1_BD7C;
    param.correctHook = 0;
    *(MGPLAYER **)(self + 0xA8) = MgPlayerCreate(pad, &param, 4, 1, 0x23, 0);
    *(s16 *)(self + 0x74) = *(s32 *)((u8 *)(*(MGPLAYER **)(self + 0xA8))->actor + 4);
    *(s16 *)(self + 0x76) = *(s16 *)((u8 *)(*(MGPLAYER **)(self + 0xA8)) + 2);
    Hu3DModelShadowSet(*(s16 *)(self + 0x74));
    Hu3DModelLayerSet(*(s16 *)(self + 0x74), 7);
    CharEffectLayerSet(7);
    CharModelVoiceFlagSet(*(s32 *)(self + 0x78), 1);
    Hu3DModelCameraSet(*(s16 *)(self + 0x74), 1);
    *(f32 *)(self + 0x90) = lbl_1_rodata_720;
    *(f32 *)(self + 0x94) = lbl_1_rodata_720;
    *(f32 *)(self + 0x98) = lbl_1_rodata_720;
    {
        home = &((Vec *)lbl_1_data_660)[*(s32 *)(self + 0x3C)];

        *(f32 *)(self + 0x1C) = home->x;
        *(f32 *)(self + 0x20) = home->y;
        *(f32 *)(self + 0x24) = home->z;
    }
    *(f32 *)(self + 0x88) = lbl_1_rodata_728 * (f64)*(s32 *)(self + 0x3C);
    *(s32 *)(self + 0x7C) = 0;
    MgActorPosSetHit(*(MGPLAYER **)(self + 0xA8), (HuVecF *)(self + 0x1C));
    Hu3DModelPosSetV(*(s16 *)(self + 0x74), (Vec *)(self + 0x1C));
    Hu3DModelRotSet(*(s16 *)(self + 0x74), lbl_1_rodata_720, *(f32 *)(self + 0x88), lbl_1_rodata_720);
    MgActorRotYSet(*(MGACTOR **)(*(u8 **)(self + 0xA8) + 0x3C), *(f32 *)(self + 0x88));
    MgPlayerVibrateCreate(*(MGPLAYER **)(self + 0xA8));
    MgPlayerDespawnSet(*(MGACTOR **)(*(u8 **)(self + 0xA8) + 0x3C));
    MgPlayerAttrSet(*(MGPLAYER **)(self + 0xA8), 1);
    ctrl = fn_1_A260(self, pad);
    if (*(void **)(self + 0xAC) != ctrl) {
        M753VObj0 *old = *(M753VObj0 **)(self + 0xAC);

        if (old != 0) {
            old = old->vdtor(1);
        }
        *(void **)(self + 0xAC) = ctrl;
    }
    *(s32 *)(self + 0xB8) = 0;
    fn_1_A684(self, 0xB00000);
    fn_1_A684(self, 0xB00001);
    fn_1_A684(self, 0xB00002);
    fn_1_A684(self, 0xB00003);
    fn_1_A684(self, 0xB00004);
    fn_1_A684(self, 0xB00017);
    fn_1_A684(self, 0xAA0020);
    fn_1_A684(self, 0xB00022);
    fn_1_A684(self, 0xAA0031);
    fn_1_A684(self, 0xB0001F);
    fn_1_A684(self, 0xB00018);
    fn_1_A684(self, 0xB0001B);
    MgActorColMaskSet(*(MGACTOR **)(*(u8 **)(self + 0xA8) + 0x3C), 0x1F);
    CharMotionDataClose(*(s16 *)(self + 0x76));
    MgPlayerColAttrSet(*(MGPLAYER **)(self + 0xA8), 0x200);
    MgPlayerColAttrSet(*(MGPLAYER **)(self + 0xA8), 0x10);
    MgPlayerColAttrSet(*(MGPLAYER **)(self + 0xA8), 2);
    MgPlayerColAttrSet(*(MGPLAYER **)(self + 0xA8), 0x40);
    MgPlayerColAttrSet(*(MGPLAYER **)(self + 0xA8), 0x80);
    for (i = 0; i < 3; i++) {
        u8 *fx = (u8 *)OpNew(0x3C);

        if (fx != 0) {
            fx = (u8 *)fn_1_12C24((M753RIPPLE *)fx, 1);
        }
        *(u8 **)(self + 0x54 + i * 4) = fx;
    }
    *(s32 *)(self + 0x60) = 0;
    *(f32 *)(self + 0x64) = lbl_1_rodata_720;
    CharModelStepSet(*(s16 *)(self + 0x76), 1);
    return self;
}
#pragma cplusplus reset

/* ===== Job r1p2 ===== */
/* Actor registered with the object registry (key 1); only the fields the state copies are named. */
typedef struct M753RegActor_s {
    /* 0x00 */ u8 pad0[0x1C];
    /* 0x1C */ Vec pos;
    /* 0x28 */ u8 pad28[0x10];
    /* 0x38 */ s32 unk38;
    /* 0x3C */ s32 unk3C;
    /* 0x40 */ u8 pad40[0x38];
    /* 0x78 */ s32 unk78;
    /* 0x7C */ u8 pad7C[0x2C];
    /* 0xA8 */ s32 id;
} M753REGACTOR;
/* One competitor of the small state object (0x28 bytes). */
typedef struct M753Rec_s {
    /* 0x00 */ s32 id;
    /* 0x04 */ Vec pos;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ u8 hit;
    /* 0x25 */ u8 unk25;
    /* 0x26 */ u8 pad26[2];
} M753REC;
/* Game state (bss_1C, 0x8C bytes) built by fn_1_1B04. */
typedef struct M753RaceState_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ M753INTVEC actors;
    /* 0x1C */ M753REC rec[2];
    /* 0x6C */ s32 unk6C;
    /* 0x70 */ s32 unk70;
    /* 0x74 */ s32 unk74;
    /* 0x78 */ s32 unk78;
    /* 0x7C */ u8 unk7C;
    /* 0x7D */ u8 unk7D;
    /* 0x7E */ u8 pad7E[2];
    /* 0x80 */ M753DELEGATE cb;
} M753RACESTATE;
extern M753DELEGATE lbl_1_data_178;
extern void fn_1_1E44(M753RACESTATE *thisP);

/* Getters of the registered actor. */
static inline M753REGACTOR **M753_ActorSlot(M753INTVEC *v, s32 i)
{
    return (M753REGACTOR **)M753_IntVecSlot(v, i);
}

static inline s32 M753_ActorIdRaw(M753REGACTOR *a)
{
    return a->id;
}

static inline s32 M753_ActorId(M753REGACTOR *a)
{
    return M753_ActorIdRaw(a);
}

static inline Vec M753_ActorPos(M753REGACTOR *a)
{
    return a->pos;
}

static inline s32 M753_Actor38Raw(M753REGACTOR *a)
{
    return a->unk38;
}

static inline s32 M753_Actor38(M753REGACTOR *a)
{
    return M753_Actor38Raw(a);
}

static inline s32 M753_Actor3CRaw(M753REGACTOR *a)
{
    return a->unk3C;
}

static inline s32 M753_Actor3C(M753REGACTOR *a)
{
    return M753_Actor3CRaw(a);
}

static inline void M753_Delete(void *p)
{
    OpDelete(p);
}

/* Position of the actor a list slot refers to (the slot is passed by reference, so the actor is only read inside). */
#pragma cplusplus on
static inline Vec M753_SlotActorPos(M753REGACTOR *const &slot)
{
    return M753_ActorPos(slot);
}
#pragma cplusplus reset

#pragma dont_inline off
void fn_1_1E44(M753RACESTATE *thisP)
{
    M753INTVEC list;
    M753REGACTOR *actor;
    Vec pos;
    s32 i;

    M753_IntVecInit(&list);
    fn_1_24B98(1, &list);
    for (i = 0; i < 2; i++) {
        M753REC *rec = &thisP->rec[i];

        actor = *M753_ActorSlot(&list, i);
        rec->id = M753_ActorId(actor);
        pos = M753_SlotActorPos(actor);
        M753_VecCopy3(&rec->pos, &pos);
        rec->hit = 0;
        rec->unk10 = M753_Actor38(actor);
        rec->unk18 = M753_Actor3C(actor);
        rec->unk14 = actor->unk78;
        rec->unk25 = 0;
        rec->unk1C = 0;
        rec->unk20 = 0;
        VecInsert(&thisP->actors, M753_IntVecEnd(&thisP->actors), 1, (s32 *)&actor);
    }
    if (list.data != 0) {
        M753_Delete(list.data);
    }
}
#pragma dont_inline reset

M753RACESTATE *fn_1_1B04(M753RACESTATE *thisP)
{
    M753INTVEC *base;
    M753INTVEC *vec;
    M753INTVEC *vec2;

    fn_1_23F4C(thisP, 4);
    base = &thisP->actors;
    if (base != 0) {
        base = (M753INTVEC *)((u8 *)base - 0x10);
    }
    lbl_1_bss_1C = base;
    thisP->vtbl = lbl_1_data_184;
    vec2 = &thisP->actors;
    vec = vec2;
    vec->unk0 = 0;
    vec->count = 0;
    vec->data = 0;
    fn_1_1E44(thisP);
    thisP->unk6C = 99;
    thisP->unk70 = 0;
    thisP->unk74 = 0;
    thisP->unk78 = 0;
    thisP->unk7D = 0;
    thisP->unk7C = 0;
    M753_SET_CB(thisP->cb, lbl_1_data_178);
    return thisP;
}

/* ===== Look-at character (M753NPC) state handlers ===== */
extern M753DELEGATE lbl_1_data_E4;
extern M753DELEGATE lbl_1_data_F0;
extern M753DELEGATE lbl_1_data_FC;
extern M753DELEGATE lbl_1_data_108;
extern M753DELEGATE lbl_1_data_114;
extern f64 lbl_1_rodata_A0;
extern f32 lbl_1_rodata_AC;
extern f32 lbl_1_rodata_B0;
extern f64 lbl_1_rodata_B8;
extern f64 lbl_1_rodata_C0;
extern f32 lbl_1_rodata_C8;
extern f32 lbl_1_rodata_D0;
extern f32 lbl_1_rodata_D4;
extern f32 lbl_1_rodata_D8;
extern f32 lbl_1_rodata_DC;
extern f64 lbl_1_rodata_E0;
extern f32 lbl_1_rodata_E8;
extern f32 lbl_1_rodata_EC;
extern f64 lbl_1_rodata_F0;
extern f32 lbl_1_rodata_F8;
extern Vec lbl_1_rodata_FC;
extern Vec lbl_1_rodata_108;
/* Plays a looping motion on the NPC unless it is already the current one. */
#define M753_NPC_MOT(thisP, m, shift, start) \
    do { \
        if ((thisP)->mot != (m)) { \
            fn_1_29C2C(&(thisP)->mdl, (m), (shift), (start), 0x40000001); \
            (thisP)->mot = (m); \
        } \
    } while (0)
/* Message of the NPC listener: the argument pointer is at +8. */
typedef struct M753NpcMsg_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 type;
    /* 0x08 */ s32 *arg;
} M753NPCMSG;
#pragma dont_inline on

/* Walks along -z until the stop line, then waits for a random time. pos.z is the walk position. */
void fn_1_1228(M753NPC *thisP)
{
    f32 start;

    thisP->pos.z = thisP->pos.z + lbl_1_rodata_E0;
    if (!(thisP->pos.z < lbl_1_rodata_E8)) {
        thisP->frozen = 1;
        thisP->pos.z = lbl_1_rodata_E8;
        thisP->t = lbl_1_rodata_A8;
        thisP->u = lbl_1_rodata_D0 + fn_1_2B894(lbl_1_rodata_D4);
        start = fn_1_2B894(lbl_1_rodata_EC);
        M753_NPC_MOT(thisP, 0x83000A, lbl_1_rodata_C8, start);
        M753_SET_CB(thisP->state, lbl_1_data_E4);
    }
}

void fn_1_1370(M753NPC *thisP)
{
    thisP->t = thisP->t + lbl_1_rodata_F0;
    if (!(thisP->t < lbl_1_rodata_F8)) {
        thisP->t = lbl_1_rodata_A8;
        M753_NPC_MOT(thisP, 0x83000A, lbl_1_rodata_C8, lbl_1_rodata_A8);
        M753_SET_CB(thisP->state, lbl_1_data_F0);
    }
}

void fn_1_1460(M753NPC *thisP)
{
    thisP->t = thisP->t + lbl_1_rodata_F0;
    if (!(thisP->t < thisP->u)) {
        thisP->t = lbl_1_rodata_A8;
        thisP->u = lbl_1_rodata_D0 + fn_1_2B894(lbl_1_rodata_D4);
        M753_NPC_MOT(thisP, 0x83000D, lbl_1_rodata_C8, lbl_1_rodata_A8);
        M753_SET_CB(thisP->state, lbl_1_data_FC);
    }
}

/* Listener message 9: put the NPC back at its start and face the stage. */
void fn_1_156C(M753NPC *thisP)
{
    Vec p = lbl_1_rodata_FC;
    Vec at = lbl_1_rodata_108;
    Vec d;
    f32 yaw;

    thisP->pos.x = p.x;
    thisP->pos.y = p.y;
    thisP->pos.z = p.z;
    PSVECSubtract(&at, &thisP->pos, &d);
    PSVECNormalize(&d, &d);
    yaw = lbl_1_rodata_B8 * atan2(d.x, d.z) / lbl_1_rodata_C0;
    thisP->rot.x = lbl_1_rodata_A8;
    thisP->rot.y = (f32)(f64)yaw;
    thisP->rot.z = lbl_1_rodata_A8;
    fn_1_281E8(&thisP->mdl.rec, &thisP->pos);
    fn_1_28278(&thisP->mdl.rec, &thisP->rot);
    fn_1_14DAC(thisP->shadow, &thisP->pos);
    thisP->frozen = 0;
    M753_NPC_MOT(thisP, 0x83000A, lbl_1_rodata_A8, lbl_1_rodata_A8);
    M753_SET_CB(thisP->state, lbl_1_data_108);
}

/* Listener message 10 (argument != -1): switch to the second motion. */
void fn_1_1720(M753NPC *thisP, M753NPCMSG *msg)
{
    s32 v = *msg->arg;

    if (v != -1) {
        M753_NPC_MOT(thisP, 0x83000D, lbl_1_rodata_C8, lbl_1_rodata_A8);
        M753_SET_CB(thisP->state, lbl_1_data_114);
    }
}
#pragma dont_inline reset

/* Race state: refresh the racer positions from the registry actors (key 1). */
#pragma dont_inline off
void fn_1_20E4(M753RACESTATE *thisP)
{
    M753INTVEC list;
    Vec pos;
    s32 i;

    M753_IntVecInit(&list);
    fn_1_24B98(1, &list);
    for (i = 0; i < 2; i++) {
        M753REC *rec = &thisP->rec[i];
        M753REGACTOR *actor = *M753_ActorSlot(&list, i);

        pos = M753_ActorPos(actor);
        M753_VecCopy3(&rec->pos, &pos);
    }
    if (list.data != 0) {
        M753_Delete(list.data);
    }
}
#pragma dont_inline reset

/* Race state update (vtable data_184): refresh the positions and count the frame. */
void fn_1_1E08(M753RACESTATE *thisP)
{
    fn_1_20E4(thisP);
    thisP->unk70 = thisP->unk70 + 1;
}

M753SPOTS29D0 *fn_1_2E64(M753SPOTS29D0 *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_294;
        if (&thisP->rot != 0) {
            if (&thisP->rot != 0) {
                fn_1_4404((M753VEC *)&thisP->rot, 0);
            }
        }
        if (&thisP->pos != 0) {
            if (&thisP->pos != 0) {
                fn_1_4404((M753VEC *)&thisP->pos, 0);
            }
        }
        fn_1_24028(thisP, 0);
        if (thisP != 0) {
            lbl_1_bss_78 = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* ===== Spectator (M753SPECT) state handlers ===== */
extern M753DELEGATE lbl_1_data_248;
extern M753DELEGATE lbl_1_data_254;
extern M753DELEGATE lbl_1_data_260;
extern M753DELEGATE lbl_1_data_26C;
extern M753DELEGATE lbl_1_data_278;
extern f64 lbl_1_rodata_198;
extern f32 lbl_1_rodata_1A4;
extern f32 lbl_1_rodata_1A8;
extern f64 lbl_1_rodata_1B0;
extern f64 lbl_1_rodata_1B8;
extern f32 lbl_1_rodata_1E8;
extern f32 lbl_1_rodata_1EC;
extern f32 lbl_1_rodata_1F0;
extern f32 lbl_1_rodata_1F4;
extern f32 lbl_1_rodata_1F8;
extern f64 lbl_1_rodata_200;
extern f32 lbl_1_rodata_208;
extern f64 lbl_1_rodata_210;
extern f32 lbl_1_rodata_218;
typedef struct M753Vec3_s {
    Vec v[3];
} M753VEC3;
extern M753VEC3 lbl_1_rodata_21C;
extern Vec lbl_1_rodata_240;
#pragma dont_inline on

/* Walks (pos.z is the walk position) until the stop line, then idles with a random wait. */
void fn_1_3684(M753SPECT *thisP)
{
    f32 start;

    thisP->pos.z = thisP->pos.z + lbl_1_rodata_200;
    if (!(thisP->pos.z > lbl_1_rodata_208)) {
        thisP->pos.z = lbl_1_rodata_208;
        thisP->unk4C = lbl_1_rodata_1A0;
        thisP->unk48 = lbl_1_rodata_1E8 + fn_1_2B894(lbl_1_rodata_1EC);
        start = fn_1_2B894(lbl_1_rodata_1F0);
        M753_NPC_MOT(thisP, 0x83000F, lbl_1_rodata_1F4, start);
        M753_SET_CB(thisP->state, lbl_1_data_248);
    }
}

void fn_1_37C4(M753SPECT *thisP)
{
    f32 start;

    thisP->unk4C = thisP->unk4C + lbl_1_rodata_210;
    if (!(thisP->unk4C < thisP->unk48)) {
        thisP->unk4C = lbl_1_rodata_1A0;
        thisP->unk48 = lbl_1_rodata_1E8 + fn_1_2B894(lbl_1_rodata_1EC);
        start = fn_1_2B894(lbl_1_rodata_1F0);
        M753_NPC_MOT(thisP, 0x830011, lbl_1_rodata_1F4, start);
        M753_SET_CB(thisP->state, lbl_1_data_254);
    }
}

void fn_1_38EC(M753SPECT *thisP)
{
    f32 start;

    thisP->unk4C = thisP->unk4C + lbl_1_rodata_210;
    if (!(thisP->unk4C < lbl_1_rodata_218)) {
        thisP->unk4C = lbl_1_rodata_1A0;
        start = fn_1_2B894(lbl_1_rodata_1F0);
        M753_NPC_MOT(thisP, 0x83000F, lbl_1_rodata_1F4, start);
        M753_SET_CB(thisP->state, lbl_1_data_260);
    }
}

/* Listener message (spot index < 3): place the spectator on its spot and face the stage. */
void fn_1_39F8(M753SPECT *thisP)
{
    M753VEC3 pts = lbl_1_rodata_21C;
    Vec at = lbl_1_rodata_240;
    Vec d;
    f32 yaw;
    f32 start;

    if (thisP->idx < 3) {
        Vec *p = &pts.v[thisP->idx];

        thisP->pos.x = p->x;
        thisP->pos.y = p->y;
        thisP->pos.z = p->z;
        PSVECSubtract(&at, &thisP->pos, &d);
        PSVECNormalize(&d, &d);
        yaw = lbl_1_rodata_1B0 * atan2(d.x, d.z) / lbl_1_rodata_1B8;
        thisP->rot.x = lbl_1_rodata_1A0;
        thisP->rot.y = (f32)(f64)yaw;
        thisP->rot.z = lbl_1_rodata_1A0;
        fn_1_14DAC(thisP->shadow, &thisP->pos);
        thisP->unk50 = 0;
        start = fn_1_2B894(lbl_1_rodata_1F0);
        M753_NPC_MOT(thisP, 0x83000F, lbl_1_rodata_1A0, start);
        M753_SET_CB(thisP->state, lbl_1_data_26C);
    }
}

/* Listener message (argument != -1, spot index < 3): start cheering. */
void fn_1_3C04(M753SPECT *thisP, M753NPCMSG *msg)
{
    s32 v = *msg->arg;
    f32 start;

    if (v != -1 && thisP->idx < 3) {
        start = fn_1_2B894(lbl_1_rodata_1F0);
        M753_NPC_MOT(thisP, 0x830011, lbl_1_rodata_1F4, start);
        M753_SET_CB(thisP->state, lbl_1_data_278);
    }
}
#pragma dont_inline reset

/* ===== Course scene (M753COURSE5194) methods ===== */
extern M753DELEGATE lbl_1_data_324;
extern char lbl_1_data_330[];
extern Vec lbl_1_rodata_2D0;
extern Vec lbl_1_rodata_2DC;
extern f32 lbl_1_rodata_2E8;
extern f32 lbl_1_rodata_38C;
extern f32 lbl_1_rodata_390;
#pragma dont_inline on
M753COURSE5194 *fn_1_4DD8(M753COURSE5194 *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_3A0;
        thisP->vtbl10 = lbl_1_data_3A0 + 0x10;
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
        if (&thisP->vecC != 0) {
            if (&thisP->vecC != 0) {
                fn_1_4404((M753VEC *)&thisP->vecC, 0);
            }
        }
        if (&thisP->vecB != 0) {
            if (&thisP->vecB != 0) {
                fn_1_4404((M753VEC *)&thisP->vecB, 0);
            }
        }
        if (&thisP->vecA != 0) {
            if (&thisP->vecA != 0) {
                fn_1_4404((M753VEC *)&thisP->vecA, 0);
            }
        }
        if (&thisP->mdl14 != 0) {
            lbl_1_bss_A0 = NULL;
        }
        fn_1_1EA34(&thisP->vtbl10, 0);
        fn_1_24028(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Copies the world position of each recorded object into the position vector. */
#pragma dont_inline off
void fn_1_577C(M753COURSE5194 *thisP)
{
    s32 n = M753_VecVecSize(&thisP->vecB);
    s32 i;

    for (i = 0; i < n; i++) {
        HSF_OBJECT *obj = *M753_NodeSlot(&thisP->objs, i);
        Vec *dst = M753_VecVecSlot(&thisP->vecB, i);

        M753_VecSetD(dst, obj->mesh.curr.pos.x, obj->mesh.curr.pos.y, obj->mesh.curr.pos.z);
    }
}
#pragma dont_inline reset

/* Springs each recorded object back towards its recorded position. */
void fn_1_5844(M753COURSE5194 *thisP)
{
    s32 n;
    s32 n0 = thisP->objs.count;
    s32 i;

    n = n0;

    for (i = 0; i < n; i++) {
        s32 **pd = (s32 **)&thisP->objs.data;
        s32 *e = *pd + i;
        s32 *e2 = e;
        u8 *obj = (u8 *)*e2;
        Vec **pv;
        Vec *d1;
        Vec *src;
        Vec v;

        *(f32 *)(obj + 0x54) = *(f32 *)(obj + 0x54) + lbl_1_rodata_38C * -*(f32 *)(obj + 0x54);
        pv = &thisP->vecA.data;
        d1 = *pv + i;
        src = d1;
        v.x = src->x;
        v.y = src->y;
        v.z = src->z;
        *(f32 *)(obj + 0x44) = *(f32 *)(obj + 0x44) + lbl_1_rodata_390 * (v.y - *(f32 *)(obj + 0x44));
    }
}

/* State entered on the first message: aim the shadow camera and hide the water model's parts. */
void fn_1_4F9C(M753COURSE5194 *thisP)
{
    Vec camPos = lbl_1_rodata_2D0;
    Vec lightPos = lbl_1_rodata_2DC;
    Vec dir;
    Vec shadowPos;
    Vec up;
    M753DELEGATE cbTmp;

    PSVECSubtract(&lightPos, &camPos, &dir);
    PSVECNormalize(&dir, &dir);
    Hu3DShadowCreate(lbl_1_rodata_2B4, lbl_1_rodata_2B8, lbl_1_rodata_2BC);
    PSVECScale(&dir, &shadowPos, lbl_1_rodata_2E8);
    PSVECAdd(&shadowPos, &lightPos, &shadowPos);
    up.x = lbl_1_rodata_2C4;
    up.y = lbl_1_rodata_2C8;
    up.z = lbl_1_rodata_2C4;
    Hu3DShadowPosSet(&shadowPos, &up, &lightPos);
    Hu3DShadowColSet(0, 0, 0x40);
    Hu3DShadowSizeSet(0xC0);
    Hu3DShadowTPLvlSet(lbl_1_rodata_2CC);
    fn_1_28C48(thisP->mdl14);
    fn_1_28CE0(thisP->mdl14, lbl_1_data_330);
    fn_1_28C48(thisP->mdl18);
    fn_1_2845C(thisP->mdl18, 0);
    cbTmp = lbl_1_data_324;
    thisP->cb = cbTmp;
}

/* Draw hook of the screen grab: projects the grab camera onto the texture and copies the screen half. */
void fn_1_5D04(M753GRAB *thisP, Mtx mtx)
{
    HU3D_CAMERA *cam;
    Mtx tm;
    Mtx proj;

    GXLoadPosMtxImm(mtx, GX_PNMTX0);
    cam = &Hu3DCamera[thisP->side];
    GXSetNumTexGens(1);
    C_MTXLightPerspective(proj, cam->fov, cam->aspect, lbl_1_rodata_384, lbl_1_rodata_394, lbl_1_rodata_384, lbl_1_rodata_384);
    PSMTXConcat(proj, mtx, tm);
    GXLoadTexMtxImm(tm, GX_TEXMTX0, GX_MTX3x4);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_POS, GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
    GXSetTexCopySrc(0, 0, 640, 480);
    GXSetTexCopyDst(320, 240, GX_TF_RGB565, GX_TRUE);
    {
        u8 **pd = &thisP->buf.data;
        u8 *d0 = *pd;
        u8 *d = d0;

        GXCopyTex(d, GX_FALSE);
    }
}
#pragma dont_inline reset

/* ===== Camera blend (M753CAMRIGR1) methods ===== */
extern M753DELEGATE lbl_1_data_444;
extern M753DELEGATE lbl_1_data_450;
extern M753DELEGATE lbl_1_data_45C;
extern M753DELEGATE lbl_1_data_468;
extern M753DELEGATE lbl_1_data_474;
extern f64 lbl_1_rodata_480;
extern f64 lbl_1_rodata_488;
extern f64 lbl_1_rodata_490;
#define M753_POSE_SET(dst, src) \
    do { \
        (dst).pos = (src).pos; \
        (dst).q = (src).q; \
    } while (0)
#define M753_CAMRIG_ENT(thisP) ((M753LOOK *)((u8 *)(thisP) + 0x14))
#pragma dont_inline on
/* Advances the ramp by one frame and returns its value. */
f32 fn_1_7524(M753RAMP *thisP)
{
    f32 v = thisP->value;

    if (thisP->step <= thisP->total) {
        f64 num;
        f64 t;

        num = (f64)(thisP->step = thisP->step + 1);
        t = num / (f64)(thisP->total + 1);
        v = thisP->a * (1.0 - t) + thisP->b * t;
        thisP->value = v;
    }
    return v;
}

#pragma cplusplus on
/* Square of a value taken by reference (the argument expression lives in a stack temporary). */
static inline f64 M753_Sq(const f64 &x)
{
    return x * x;
}
#pragma cplusplus reset

#pragma dont_inline off
/* Per-frame blend: ease-in squared cosine, pushed into the Hu3D camera. */
void fn_1_6EDC(M753CAMRIGR1 *thisP)
{
    extern void fn_1_1D538(M753LOOK *out, M753POSE *a, M753POSE *b, f32 t); /* camera code: another source file */
    f64 t = M753_Sq(lbl_1_rodata_480 - cos(lbl_1_rodata_488 * fn_1_7524(&thisP->ramp))) / 4.0;

    fn_1_1D538(M753_CAMRIG_ENT(thisP), &thisP->from, &thisP->to, t);
    fn_1_1BE58((M753CAMENT *)M753_CAMRIG_ENT(thisP), 1);
}
#pragma dont_inline on

/* Starts a blend from the current pose to `to` over `sec` seconds. */
void fn_1_6FA4(M753CAMRIGR1 *thisP, M753POSE *to, f32 sec)
{
    fn_1_1D4D4(M753_CAMRIG_ENT(thisP), &thisP->from);
    M753_POSE_SET(thisP->to, *to);
    fn_1_7648((f32 *)&thisP->ramp, lbl_1_rodata_45C, lbl_1_rodata_478, (s32)SecToFramesF32(sec));
}

/* Starts a blend from the current pose to preset pose `idx`. */
void fn_1_7054(M753CAMRIGR1 *thisP, s32 idx, f32 sec)
{
    fn_1_1D4D4(M753_CAMRIG_ENT(thisP), &thisP->from);
    M753_POSE_SET(thisP->to, lbl_1_rodata_408[idx]);
    fn_1_7648((f32 *)&thisP->ramp, lbl_1_rodata_45C, lbl_1_rodata_478, (s32)SecToFramesF32(sec));
}

/* Counts down unk90; when it reaches 0 starts the blend to preset pose 1. */
void fn_1_7144(M753CAMRIGR1 *thisP)
{
    u8 fire = 0;

    if (thisP->unk90 > 0) {
        if (--thisP->unk90 == 0) {
            fire = 1;
        }
    }
    if (fire) {
        fn_1_1D4D4(M753_CAMRIG_ENT(thisP), &thisP->from);
        M753_POSE_SET(thisP->to, lbl_1_rodata_408[1]);
        fn_1_7648((f32 *)&thisP->ramp, lbl_1_rodata_45C, lbl_1_rodata_478, (s32)SecToFramesF32(lbl_1_rodata_46C));
        if (thisP->ramp.step > thisP->ramp.total) {
            M753_SET_CB(thisP->state, lbl_1_data_444);
        }
    }
}

/* Jumps to preset pose 2. */
void fn_1_7284(M753CAMRIGR1 *thisP)
{
    M753_POSE_SET(thisP->to, lbl_1_rodata_408[2]);
    M753_SET_CB(thisP->state, lbl_1_data_450);
}
#pragma dont_inline reset

/* Camera blend message handler (vtable data_480): 0 start, 4 stop, 9 resume. */
extern f32 lbl_1_rodata_498;
static inline void M753_CamRigSetWait(M753CAMRIGR1 *thisP, s32 frames)
{
    thisP->unk90 = frames;
}

#pragma dont_inline off
void fn_1_7310(M753CAMRIGR1 *thisP, M753MSG *msg)
{
    switch (msg->type) {
        case 0:
            M753_CamRigSetWait(thisP, (s32)SecToFramesF32(lbl_1_rodata_498));
            M753_SET_CB(thisP->state, lbl_1_data_45C);
            break;
        case 4:
            thisP->unkE0 = 0;
            M753_SET_CB(thisP->state, lbl_1_data_468);
            break;
        case 9:
            thisP->unkE0 = 1;
            M753_SET_CB(thisP->state, lbl_1_data_474);
            break;
    }
}
#pragma dont_inline reset

/* ===== COM controller of the race (0xB4 bytes) ===== */
/* COM controller: steers the racer towards `dir`; the state is the delegate at +0xA8. */
typedef struct M753ComB_s {
    /* 0x00 */ M753PCTRL base;
    /* 0x48 */ void *listener; /* event listener (vtable at data_558 + 0x14) */
    /* 0x4C */ Vec dir;
    /* 0x58 */ Vec target; /* position of the racer's entity */
    /* 0x64 */ Vec aim; /* random wander target */
    /* 0x70 */ s32 padNo;
    /* 0x74 */ s32 racer; /* entity index */
    /* 0x78 */ s32 unk78;
    /* 0x7C */ s32 unk7C;
    /* 0x80 */ s32 unk80;
    /* 0x84 */ u8 unk84;
    /* 0x85 */ u8 unk85;
    /* 0x86 */ u8 unk86;
    /* 0x87 */ u8 pad87;
    /* 0x88 */ s32 dif;
    /* 0x8C */ s32 wait;
    /* 0x90 */ s32 unk90;
    /* 0x94 */ s32 unk94[5];
    /* 0xA8 */ M753DELEGATE cb;
} M753COMB;
extern M753DELEGATE lbl_1_data_518;
extern M753DELEGATE lbl_1_data_524;
extern f32 lbl_1_rodata_510;
extern Vec lbl_1_rodata_514;
extern Vec lbl_1_rodata_520;
extern Vec lbl_1_rodata_52C;
extern f32 lbl_1_rodata_538;
extern void fn_1_7FF8(M753COMB *thisP);

#pragma dont_inline on
void fn_1_7D2C(register M753COMB *thisP)
{
    thisP->unk94[0] = 0;
    thisP->unk94[1] = 0;
    thisP->unk94[2] = 0;
    thisP->unk94[3] = 0;
    thisP->unk94[4] = 0;
    fn_1_1B010(&thisP->base.vpad, thisP->base.player);
    if (fn_1_1A5F4(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0xA8
            bl __ptmf_scall
            nop
        }
    }
    fn_1_1ADE0(&thisP->base.vpad, &thisP->dir, lbl_1_rodata_510);
}

/* State: builds the steering inputs for the racer's current position and runs the decision. */
void fn_1_7DC4(M753COMB *thisP)
{
    void *c;
    void *a = lbl_1_bss_1C;
    void *b = a;
    M753REC *rec;
    Vec v0;
    Vec v1;

    c = b;
    rec = &((M753RACESTATE *)c)->rec[thisP->racer];
    v0 = lbl_1_rodata_514;
    v1 = lbl_1_rodata_520;

    v1.x = rec->pos.x;
    v1.z = rec->pos.z;
    {
        Vec v2 = lbl_1_rodata_52C;

        fn_1_7FF8(thisP);
    }
}

extern f32 lbl_1_rodata_4E0[4];
extern Vec lbl_1_data_4D0[];
extern Vec lbl_1_rodata_53C;
extern Vec lbl_1_rodata_548;
extern Vec lbl_1_rodata_554;
extern Vec lbl_1_rodata_560;
extern f32 lbl_1_rodata_56C;
extern f32 lbl_1_rodata_570;
extern f64 lbl_1_rodata_578;
extern f32 lbl_1_rodata_580;
extern f32 lbl_1_rodata_584;
extern f32 lbl_1_rodata_588;
extern f32 lbl_1_rodata_58C;
extern f32 lbl_1_rodata_590;
extern f32 lbl_1_rodata_594;
extern f32 lbl_1_rodata_598;
extern f32 lbl_1_rodata_59C;
extern f32 lbl_1_rodata_5A0;
extern f32 lbl_1_rodata_5A4;
extern f32 lbl_1_rodata_5A8;
extern f64 lbl_1_rodata_5B0;
extern f32 lbl_1_rodata_4F0;
extern M753OBSTINFO fn_1_D804(u8 *thisP, s32 index);
extern f32 fn_1_2B8CC(f32 a, f32 b);
extern void fn_1_1ADC0(M753VPAD *o);

#pragma dont_inline off
/* COM decision per frame: after a skill dependent delay it steers away from the nearest active obstacle
 * (the record kind 2 within 500 units), otherwise it wanders to random points on the course. */
static inline f32 M753_RandScaled(f32 v)
{
    return lbl_1_rodata_5A4 * v;
}

static inline void *M753_RaceStateInstance(void)
{
    return lbl_1_bss_1C;
}

static inline M753RACESTATE *M753_RaceState(void)
{
    return (M753RACESTATE *)M753_RaceStateInstance();
}

static inline void *M753_ObstSetInstance(void)
{
    return lbl_1_bss_64;
}

static inline u8 *M753_ObstSetBytes(void)
{
    return (u8 *)M753_ObstSetInstance();
}

static inline M753OBSTSET *M753_ObstSet(void)
{
    return (M753OBSTSET *)M753_ObstSetInstance();
}

void fn_1_7FF8(M753COMB *thisP)
{
    M753REC *rec;
    s32 i;
    u8 flag;
    M753RACESTATE *st;
    s32 cnt;
    s32 sel;
    f32 best;
    f32 unused;
    Vec out;
    Vec tmp;

    st = M753_RaceState();
    rec = &st->rec[thisP->racer];
    best = lbl_1_rodata_56C;
    unused = lbl_1_rodata_570;
    sel = 0;
    cnt = 0;
    flag = 0;
    out = lbl_1_rodata_53C;
    tmp = lbl_1_rodata_548;
    if (thisP->unk86 == 0) {
        if (lbl_1_rodata_578 * st->unk70 >= lbl_1_rodata_4E0[thisP->dif]) {
            flag = 0;
            thisP->unk86 = 1;
        }
    }
    if (thisP->unk86 == 0) {
        for (i = 0; i < 14; i++) {
            u8 *c1 = M753_ObstSetBytes();
            M753OBSTINFO w = fn_1_D804(c1, i);
            f32 dist = sqrt(PSVECSquareDistance(&w.pos, &rec->pos));

            if (w.unk0 == 2 && !(dist >= lbl_1_rodata_580)) {
                cnt++;
                if (best > dist) {
                    best = dist;
                    sel = i;
                    rec->unk20 = sel;
                    thisP->unk90 = i;
                    flag = 1;
                    thisP->unk84 = 0;
                    thisP->unk85 = 0;
                }
            }
        }
    }
    if (flag) {
        s32 idx = 0;
        u8 *c2 = M753_ObstSetBytes();
        M753OBSTINFO w = fn_1_D804(c2, sel);

        PSVECSubtract(&rec->pos, &w.pos, &out);
        PSVECAdd(&out, &lbl_1_data_4D0[idx], &out);
        PSVECNormalize(&out, &out);
        if (w.pos.z > rec->pos.z) {
            if (rec->pos.z < lbl_1_rodata_584) {
                out.z += lbl_1_rodata_538;
            } else {
                out.z -= lbl_1_rodata_538;
            }
        } else {
            if (rec->pos.z > lbl_1_rodata_588) {
                out.z -= lbl_1_rodata_538;
            } else {
                out.z += lbl_1_rodata_538;
            }
        }
        if (rec->pos.x + out.x >= lbl_1_rodata_58C) {
            out.x = lbl_1_rodata_590;
        }
        if (rec->pos.x + out.x <= lbl_1_rodata_594) {
            out.x = lbl_1_rodata_538;
        }
        PSVECNormalize(&out, &out);
        PSVECScale(&out, &out, lbl_1_rodata_598);
    } else {
        Vec step = lbl_1_rodata_554;
        Vec cur = lbl_1_rodata_560;

        cur.x = rec->pos.x;
        cur.z = rec->pos.z;
        if (rec->unk25 != 0) {
            f64 rx;
            f64 rz = M753_RandScaled(fn_1_2B8CC(lbl_1_rodata_59C, lbl_1_rodata_5A0));

            rx = M753_RandScaled(fn_1_2B8CC(lbl_1_rodata_5A8, lbl_1_rodata_5A0));

            thisP->aim.x = rx;
            thisP->aim.y = lbl_1_rodata_4F0;
            thisP->aim.z = rz;
            rec->unk25 = 0;
            thisP->unk85 = 1;
        }
        if (thisP->unk85 == 0) {
            f64 rx;
            f64 rz = M753_RandScaled(fn_1_2B8CC(lbl_1_rodata_59C, lbl_1_rodata_5A0));

            rx = M753_RandScaled(fn_1_2B8CC(lbl_1_rodata_5A8, lbl_1_rodata_5A0));

            thisP->aim.x = rx;
            thisP->aim.y = lbl_1_rodata_4F0;
            thisP->aim.z = rz;
            thisP->unk85 = 1;
        } else {
            PSVECSubtract(&thisP->aim, &cur, &step);
            PSVECNormalize(&step, &step);
            PSVECScale(&step, &step, lbl_1_rodata_598);
            if (sqrt(PSVECSquareDistance(&cur, &thisP->aim)) < lbl_1_rodata_5B0) {
                step.x = lbl_1_rodata_4F0;
                step.y = lbl_1_rodata_4F0;
                step.z = lbl_1_rodata_4F0;
                thisP->unk85 = 0;
            }
            out.x = step.x;
            out.y = step.y;
            out.z = step.z;
        }
    }
    if (flag && cnt >= 1) {
        fn_1_1ADC0(&thisP->base.vpad);
    }
    thisP->dir.x = out.x;
    thisP->dir.y = out.y;
    thisP->dir.z = out.z;
}
static inline void M753_CombSetWait(M753COMB *thisP, s32 frames)
{
    thisP->wait = frames;
}

#pragma dont_inline off
/* Message handler: 0 latch the racer position, 4 wait one second, 9 stand still. */
void fn_1_7E9C(M753COMB *thisP, M753MSG *msg)
{
    M753RACESTATE *st = M753_RaceState();

    switch (msg->type) {
        case 0:
            M753_VecCopy3(&thisP->target, &st->rec[thisP->racer].pos);
            break;
        case 4:
            M753_CombSetWait(thisP, (s32)SecToFramesF32(lbl_1_rodata_538));
            M753_SET_CB(thisP->cb, lbl_1_data_518);
            break;
        case 9:
            thisP->dir.x = lbl_1_rodata_4F0;
            thisP->dir.y = lbl_1_rodata_4F0;
            thisP->dir.z = lbl_1_rodata_4F0;
            M753_SET_CB(thisP->cb, lbl_1_data_524);
            /* fall through: the remaining messages do nothing */
        case 1:
            (void)0; // MATCH HACK
        case 2:
            (void)0;
        case 3:
            (void)0;
        case 5:
            (void)0;
        case 6:
            (void)0;
        case 7:
            (void)0;
        case 8:
            (void)0;
    }
}
#pragma dont_inline on
#pragma dont_inline reset

/* ===== Obstacle separation ===== */
extern f32 lbl_1_rodata_8D8;
extern f32 lbl_1_rodata_8DC;
#pragma dont_inline off
/* Pushes obstacle j apart from every other active obstacle it overlaps (each moves half of the overlap). */
void fn_1_D8D4(M753OBSTSET *thisP, s32 j)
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
    M753OBST *a;
    M753OBST *b;
    s32 i;
    M753OBST ***pd;
    M753OBST **pp;
    Vec *pt;
    M753OBST ***pd2;
    M753OBST **qq;
    Vec *pt2;
    M753OBST **p0;
    u8 act;
    M753OBST **q0;
    u8 act2;
    f32 dist;
    f32 lim;
    f32 ra;
    f32 rb;
    f32 sc;
    f32 sc2;
    f32 mag;

    pd = (M753OBST ***)&thisP->objs.data;
    p0 = *pd + j;
    pp = p0;
    a = *pp;
    act = a->active;
    if (act != 0) {
        sc = a->scale;
        ra = lbl_1_rodata_8CC * sc;
        t0 = a->pos;
        pt = &t0;
        pa = *pt;
        for (i = 0; i < 14; i++) {
            if (j != i) {
                pd2 = (M753OBST ***)&thisP->objs.data;
                q0 = *pd2 + i;
                qq = q0;
                b = *qq;
                act2 = b->active;
                if (act2 != 0) {
                    sc2 = b->scale;
                    rb = lbl_1_rodata_8CC * sc2;
                    t1 = b->pos;
                    pt2 = &t1;
                    pb = *pt2;
                    A = pa;
                    B = pb;
                    PSVECSubtract(&A, &B, &d);
                    mag = PSVECMag(&d);
                    dist = mag;
                    lim = ra + rb;
                    if (M753_ISNAN(dist) || M753_ISINF(dist)) {
                        continue;
                    }
                    if (dist >= lim) {
                        continue;
                    }
                    PSVECScale(&d, &d, (lim - dist) / dist);
                    PSVECScale(&d, &h1, lbl_1_rodata_8D8);
                    PSVECScale(&d, &h2, lbl_1_rodata_8DC);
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

#pragma dont_inline reset

/* ===== Obstacle destructor, trail constructor, ring scroll ===== */
extern M753DELEGATE lbl_1_data_8B8;
extern f64 lbl_1_rodata_A40;
#pragma dont_inline on
#pragma cplusplus on
/* C++ view of an engine object for its virtual destructor (vptr at +8, slot 0 = vtable + 8). */
struct M753VObj8 {
    LNODE node;
    virtual M753VObj8 *vdtor(s16 del);
};

extern "C" M753OBST *fn_1_ECBC(M753OBST *self, s16 del)
{
    s32 i;

    if (self != 0) {
        self->obj.vtbl = (void **)lbl_1_data_8C4;
        for (i = 0; i < 6; i++) {
            M753VObj8 *o = (M753VObj8 *)self->ring[i];

            if (o != 0) {
                o = o->vdtor(1);
            }
        }
        fn_1_23310(&self->listener, -1);
        fn_1_2994C(&self->mdl, 0);
        fn_1_24028(self, 0);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset

/* Obstacle: while waiting (s74 == 0) the state is the idle one. */
void fn_1_1079C(M753OBST *thisP)
{
    if (thisP->s74 == 0) {
        M753_SET_CB(thisP->state, lbl_1_data_8B8);
    }
}

M753TRAIL *fn_1_11544(M753TRAIL *thisP)
{
    M753TRAIL *base = thisP;

    fn_1_23F4C(base, 7);
    fn_1_264E0((struct M753Hook_s *)base->sub10);
    base->vtbl = lbl_1_data_380;
    base->vtbl14 = lbl_1_data_380 + 0x10;
    thisP->vtbl = lbl_1_data_9A8;
    thisP->vtbl14 = lbl_1_data_9A8 + 0x10;
    return thisP;
}

/* Scrolls the three ring phases and wraps them at 1. */
void fn_1_13584(M753RINGS *thisP)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        thisP->t[i] += lbl_1_rodata_A40;
        if (thisP->t[i] > lbl_1_rodata_A20) {
            thisP->t[i] -= lbl_1_rodata_A20;
        }
    }
}
#pragma dont_inline reset

/* ===== Obstacle per-frame methods ===== */
extern f32 lbl_1_rodata_8E8;
extern f32 lbl_1_rodata_8C8;
extern f32 lbl_1_rodata_928;
extern f32 lbl_1_rodata_92C;
extern f32 lbl_1_rodata_930;
extern f32 lbl_1_rodata_934;
extern s32 lbl_1_data_87C[];
extern u8 fn_1_531C(struct M753Course5194_s *course, Vec *pos, f32 radius, Vec *out, u8 flag);
#pragma dont_inline on

/* Clamps the obstacle into the lane (z limits grow with its radius f8C); returns 1 when z was clamped. */
u8 fn_1_EF98(M753OBST *thisP)
{
    u8 hit = 0;

    if (thisP->pos.z < lbl_1_rodata_930 + thisP->f8C) {
        thisP->pos.z = lbl_1_rodata_930 + thisP->f8C;
        hit = 1;
    }
    if (thisP->pos.z > lbl_1_rodata_934 - thisP->f8C) {
        thisP->pos.z = lbl_1_rodata_934 - thisP->f8C;
        hit = 1;
    }
    if (thisP->pos.y < -thisP->f8C) {
        thisP->pos.y = -thisP->f8C;
    }
    return hit;
}

#pragma dont_inline reset
/* ===== Racer (0xC0 bytes, vtable data_734) ===== */
#pragma dont_inline on
#pragma cplusplus on
extern "C" void *fn_1_A084(u8 *self, s16 del)
{
    if (self != 0) {
        u8 *model;
        s32 i;
        M753LISTNODE *end;
        M753LISTNODE *begin;
        M753LISTNODE *out;

        *(void **)(self + 8) = lbl_1_data_734;
        *(void **)(self + 0x10) = lbl_1_data_734 + 0x10;
        for (i = 0; i < 3; i++) {
            M753VObj8 *fx = *(M753VObj8 **)(self + 0x54 + i * 4);

            if (fx != 0) {
                fx = fx->vdtor(1);
            }
        }
        MgPlayerColDisable(*(MGACTOR **)(*(u8 **)(self + 0xA8) + 0x3C));
        if ((M753INTVEC *)(self + 0xB4) != 0) {
            if ((M753INTVEC *)(self + 0xB4) != 0) {
                if ((M753INTVEC *)(self + 0xB4) != 0) {
                    s32 *const *p = &((M753INTVEC *)(self + 0xB4))->data;

                    if (*p != 0) {
                        s32 **q = &((M753INTVEC *)(self + 0xB4))->data;
                        s32 *d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        if ((void **)(self + 0xAC) != 0) {
            M753VObj0 *ctrl = *(M753VObj0 **)(self + 0xAC);

            if (ctrl != 0) {
                ctrl = ctrl->vdtor(1);
            }
        }
        if ((M753LIST *)(self + 0x28) != 0) {
            if ((M753LIST *)(self + 0x28) != 0) {
                if ((M753LIST *)(self + 0x28) != 0) {
                    M753LISTNODE *hh;
                    M753LISTNODE *b;
                    M753LISTNODE *e;
                    M753LISTNODE *h;
                    M753LISTNODE **pe;
                    M753LISTNODE **pb;

                    h = &((M753LIST *)(self + 0x28))->head;
                    e = h;
                    end = e;
                    pe = &end;
                    hh = &((M753LIST *)(self + 0x28))->head;
                    b = hh->next;
                    begin = b;
                    pb = &begin;
                    fn_1_C6E8(&out, (M753LIST *)(self + 0x28), pb, pe);
                }
            }
        }
        if ((u8 **)(self + 0x14) != 0) {
            model = *(u8 **)(self + 0x14);
            if (model != 0) {
                if (model != 0) {
                    fn_1_28080((M753MODELREC *)model, -1);
                }
                OpDelete(model);
            }
        }
        fn_1_1EA34(self + 0x10, 0);
        fn_1_24028(self, 0);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset
#pragma dont_inline reset

extern Vec lbl_1_rodata_794;
extern f32 lbl_1_rodata_754;
#pragma dont_inline on
/* Respawn: puts the racer at its position and clears the player's motion and rotation state. */
void fn_1_B25C(u8 *thisP)
{
    Vec zero = lbl_1_rodata_794;

    MgActorPosSetHit(*(MGPLAYER **)(thisP + 0xA8), (HuVecF *)(thisP + 0x1C));
    MgActorPosSet(*(MGACTOR **)(*(u8 **)(thisP + 0xA8) + 0x3C), (HuVecF *)(thisP + 0x1C));
    Hu3DModelPosSetV(*(s16 *)(thisP + 0x74), (Vec *)(thisP + 0x1C));
    Hu3DModelRotSet(*(s16 *)(thisP + 0x74), lbl_1_rodata_720, *(f32 *)(thisP + 0x88), lbl_1_rodata_720);
    MgActorRotYSet(*(MGACTOR **)(*(u8 **)(thisP + 0xA8) + 0x3C), *(f32 *)(thisP + 0x88));
    MgPlayerModeAttrReset(*(MGPLAYER **)(thisP + 0xA8), 0x1F);
    MgPlayerAttrReset(*(MGPLAYER **)(thisP + 0xA8), 0x304);
    Hu3DModelScaleSet(*(s16 *)(thisP + 0x74), lbl_1_rodata_754, lbl_1_rodata_754, lbl_1_rodata_754);
    Hu3DModelAttrReset(*(s16 *)(thisP + 0x74), 1);
    (*(u8 **)(thisP + 0xA8))[0x12] = 0;
    *(f32 *)(*(u8 **)(thisP + 0xA8) + 0x14) = lbl_1_rodata_720;
    *(f32 *)(*(u8 **)(thisP + 0xA8) + 0x18) = lbl_1_rodata_720;
    *(f32 *)(*(u8 **)(*(u8 **)(thisP + 0xA8) + 0x3C) + 0x68) = lbl_1_rodata_720;
    *(f32 *)(*(u8 **)(*(u8 **)(thisP + 0xA8) + 0x3C) + 0x70) = lbl_1_rodata_720;
    *(f32 *)(*(u8 **)(*(u8 **)(thisP + 0xA8) + 0x3C) + 0x38) = lbl_1_rodata_720;
    {
        Vec *d = (Vec *)(*(u8 **)(*(u8 **)(thisP + 0xA8) + 0x3C) + 0x20);

        d->x = zero.x;
        d->y = zero.y;
        d->z = zero.z;
    }
    {
        Vec *d = (Vec *)(*(u8 **)(*(u8 **)(thisP + 0xA8) + 0x3C) + 0x2C);

        d->x = zero.x;
        d->y = zero.y;
        d->z = zero.z;
    }
}
#pragma dont_inline reset

/* ===== Racer dust puffs ===== */
extern Vec lbl_1_rodata_738;
extern f32 lbl_1_rodata_744;
extern f64 lbl_1_rodata_748;
extern f32 lbl_1_rodata_750;
extern f32 lbl_1_rodata_774;
#pragma dont_inline on
/* Emits a puff behind position `pos` every 0.2 s, cycling through the three effect slots. */
void fn_1_A32C(u8 *thisP, Vec *pos)
{
    Vec p = *pos;
    Vec back = lbl_1_rodata_738;
    Vec out;
    Mtx m;

    PSMTXRotRad(m, 'y', lbl_1_rodata_744 * *(f32 *)(thisP + 0x94));
    PSMTXMultVec(m, &back, &out);
    PSVECAdd(&p, &out, &out);
    *(f32 *)(thisP + 0x64) = *(f32 *)(thisP + 0x64) + lbl_1_rodata_748;
    if (*(f32 *)(thisP + 0x64) > lbl_1_rodata_750) {
        fn_1_12D80(*(M753RIPPLE **)(thisP + 0x54 + *(s32 *)(thisP + 0x60) * 4), &p, (Vec *)(thisP + 0x90), lbl_1_rodata_754);
        *(s32 *)(thisP + 0x60) = *(s32 *)(thisP + 0x60) + 1;
        *(s32 *)(thisP + 0x60) = *(s32 *)(thisP + 0x60) % 3;
        *(f32 *)(thisP + 0x64) = lbl_1_rodata_720;
    }
}

/* Falling racer: damps the height, then spawns the same puffs while the counter at +0x48 runs down. */
void fn_1_AF70(u8 *thisP)
{
    Vec ofs; /* the rotated offset; the puff is spawned at the racer position itself */
    Vec back;
    Vec p;
    Mtx m;

    *(f32 *)(thisP + 0x20) = *(f32 *)(thisP + 0x20) + lbl_1_rodata_774 * -*(f32 *)(thisP + 0x20);
    Hu3DModelPosSetV(*(s16 *)(thisP + 0x74), (Vec *)(thisP + 0x1C));
    if (*(s32 *)(thisP + 0x48) > 0) {
        p = *(Vec *)(thisP + 0x1C);
        back = lbl_1_rodata_738;
        PSMTXRotRad(m, 'y', lbl_1_rodata_744 * *(f32 *)(thisP + 0x94));
        PSMTXMultVec(m, &back, &ofs);
        PSVECAdd(&p, &ofs, &ofs);
        *(f32 *)(thisP + 0x64) = *(f32 *)(thisP + 0x64) + lbl_1_rodata_748;
        if (*(f32 *)(thisP + 0x64) > lbl_1_rodata_750) {
            fn_1_12D80(*(M753RIPPLE **)(thisP + 0x54 + *(s32 *)(thisP + 0x60) * 4), &p, (Vec *)(thisP + 0x90), lbl_1_rodata_754);
            *(s32 *)(thisP + 0x60) = *(s32 *)(thisP + 0x60) + 1;
            *(s32 *)(thisP + 0x60) = *(s32 *)(thisP + 0x60) % 3;
            *(f32 *)(thisP + 0x64) = lbl_1_rodata_720;
        }
        *(s32 *)(thisP + 0x48) = *(s32 *)(thisP + 0x48) - 1;
    }
}
#pragma dont_inline reset

extern u8 fn_1_DF5C(M753OBSTSET *thisP, u8 *pl, M753OBSTINFO *out);

/* ===== Racer motion and fall state ===== */
extern f64 lbl_1_rodata_778;
extern f64 lbl_1_rodata_780;
extern f32 lbl_1_rodata_788;
extern f32 lbl_1_rodata_78C;
extern f32 lbl_1_rodata_790;
extern M753DELEGATE lbl_1_data_710;
#pragma dont_inline off
static inline s16 *M753_MotionAt(u8 *thisP, u32 idx)
{
    return (s16 *)fn_1_C018((M753S16VEC *)(thisP + 0xB4), idx);
}

/* Switches the racer's character motion to entry `idx` of its motion list (mode 1: no blend). */
void fn_1_A598(u8 *thisP, u32 idx, u8 mode, u8 loop, f32 shift)
{
    if (*(u32 *)(thisP + 0xB0) != idx || mode != 0) {
        s16 mot;
        mot = *M753_MotionAt(thisP, idx);

        CharModelAttrSet(*(s16 *)(thisP + 0x76), 0x40000002);
        if (mode == 1) {
            CharMotionSet(*(s16 *)(thisP + 0x76), mot);
        } else {
            CharMotionShiftSet(*(s16 *)(thisP + 0x76), mot, lbl_1_rodata_720, shift, loop == 0 ? 0x40000001 : 0);
        }
        CharMotionSpeedSet(*(s16 *)(thisP + 0x76), lbl_1_rodata_754);
        *(u32 *)(thisP + 0xB0) = idx;
    }
}
#pragma dont_inline on

/* Fall state: spins and sinks the racer; once low enough the state switches to the finished one. */
void fn_1_B0F4(u8 *thisP)
{
    *(f32 *)(thisP + 0x88) = *(f32 *)(thisP + 0x88) + lbl_1_rodata_778;
    *(f32 *)(thisP + 0x20) = *(f32 *)(thisP + 0x20) + lbl_1_rodata_780;
    *(f32 *)(thisP + 0x1C) = *(f32 *)(thisP + 0x1C) + lbl_1_rodata_748 * (lbl_1_rodata_788 * (lbl_1_rodata_78C * (f32)*(s32 *)(thisP + 0x44)));
    MgActorPosSetRaw(*(MGACTOR **)(*(u8 **)(thisP + 0xA8) + 0x3C), (HuVecF *)(thisP + 0x1C));
    Hu3DModelPosSetV(*(s16 *)(thisP + 0x74), (Vec *)(thisP + 0x1C));
    MgActorRotYSet(*(MGACTOR **)(*(u8 **)(thisP + 0xA8) + 0x3C), *(f32 *)(thisP + 0x88));
    Hu3DModelRotSet(*(s16 *)(thisP + 0x74), lbl_1_rodata_720, *(f32 *)(thisP + 0x88), lbl_1_rodata_720);
    if (!(*(f32 *)(thisP + 0x20) < lbl_1_rodata_790)) {
        M753_SET_CB(*(M753DELEGATE *)(thisP + 0x68), lbl_1_data_710);
    }
}
#pragma dont_inline reset

/* ===== COM controller: edge test ===== */
typedef struct M753F4_s {
    f32 v[4];
} M753F4;
extern M753F4 lbl_1_rodata_5C0;
extern f32 lbl_1_rodata_5D0;
extern f32 lbl_1_rodata_5D4;
extern f32 lbl_1_rodata_5D8;
extern f32 lbl_1_rodata_5DC;
extern f32 lbl_1_rodata_5E0;
#pragma dont_inline on
/* Looks ahead along `dir`; returns which course edge (1 z-, 2 x-, 3 z+, 4 x+) the racer would leave through, 0 for none. */
s32 fn_1_89BC(M753COMB *thisP, Vec *dir)
{
    void *c;
    void *a = lbl_1_bss_1C;
    void *b = a;
    M753REC *rec;
    Vec d;
    Vec q;
    s32 res;
    M753F4 lim;

    c = b;
    rec = &((M753RACESTATE *)c)->rec[thisP->racer];
    d = *dir;
    q = rec->pos;
    res = 0;
    lim = lbl_1_rodata_5C0;

    lim.v[0] = lbl_1_rodata_5D0;
    lim.v[1] = lbl_1_rodata_5D4;
    lim.v[2] = lbl_1_rodata_5D8;
    lim.v[3] = lbl_1_rodata_5DC;
    PSVECScale(&d, &d, lbl_1_rodata_5E0);
    PSVECAdd(&q, &d, &q);
    if (q.z < lim.v[0]) {
        res = 1;
        return res;
    }
    if (q.x < lim.v[1]) {
        res = 2;
        return res;
    }
    if (q.z > lim.v[2]) {
        res = 3;
        return res;
    }
    if (q.x > lim.v[3]) {
        res = 4;
        return res;
    }
    return res;
}
#pragma dont_inline reset

/* ===== Obstacle manager destructor ===== */
#pragma dont_inline on
M753OBSTSET *fn_1_D670(M753OBSTSET *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_8D4;
        if (&thisP->infos != 0) {
            if (&thisP->infos != 0) {
                fn_1_11144(&thisP->infos, 0);
            }
        }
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
        if (&thisP->tmpl != 0) {
            if (&thisP->tmpl != 0) {
                fn_1_28080(&thisP->tmpl, -1);
            }
        }
        fn_1_24028(thisP, 0);
        if (thisP != 0) {
            lbl_1_bss_64 = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

/* ===== Obstacle step and reset ===== */
extern f64 lbl_1_rodata_940;
extern void fn_1_13DEC(u8 *thisP, f32 v);
extern void fn_1_14E40(u8 *thisP, u8 v);
extern void fn_1_14EA0(u8 *thisP, f32 v);
#pragma dont_inline on
/* Moves the obstacle sideways by f88 * f78, lets it fall back to the ground and keeps it inside the lane. */
void fn_1_FEAC(M753OBST *thisP)
{
    u8 hit;

    thisP->pos.x = thisP->pos.x + thisP->f88 * thisP->f78;
    if (thisP->pos.y < lbl_1_rodata_880) {
        thisP->pos.y = thisP->pos.y + lbl_1_rodata_940;
    } else {
        thisP->pos.y = lbl_1_rodata_880;
    }
    hit = 0;
    if (thisP->pos.z < lbl_1_rodata_930 + thisP->f8C) {
        thisP->pos.z = lbl_1_rodata_930 + thisP->f8C;
        hit = 1;
    }
    if (thisP->pos.z > lbl_1_rodata_934 - thisP->f8C) {
        thisP->pos.z = lbl_1_rodata_934 - thisP->f8C;
        hit = 1;
    }
    if (thisP->pos.y < -thisP->f8C) {
        thisP->pos.y = -thisP->f8C;
    }
}

/* Resets the obstacle to a fresh size: type drops by 2, rotation clears, scale is 1 to 1.5. */
void fn_1_107EC(M753OBST *thisP)
{
    f32 sc;
    s32 i;

    thisP->type = thisP->type - 2;
    thisP->pos.y = lbl_1_rodata_880;
    thisP->rot.x = lbl_1_rodata_880;
    thisP->rot.y = lbl_1_rodata_880;
    thisP->rot.z = lbl_1_rodata_880;
    sc = lbl_1_rodata_900 + fn_1_2B894(lbl_1_rodata_8D8);
    fn_1_14EA0((u8 *)thisP->shadow, lbl_1_rodata_8EC * sc);
    fn_1_14E40((u8 *)thisP->shadow, 1);
    for (i = 0; i < 6; i++) {
        fn_1_13DEC((u8 *)thisP->ring[i], lbl_1_rodata_8CC * sc);
    }
    fn_1_283DC(&thisP->mdl.rec, sc);
    thisP->b85 = 1;
}
#pragma dont_inline reset

/* ===== Obstacle / racer collision ===== */
extern f32 lbl_1_rodata_8AC;
extern f64 lbl_1_rodata_8E0;
extern f64 lbl_1_rodata_8F0;
extern f32 lbl_1_rodata_8F8;
extern f32 lbl_1_rodata_8FC;
extern u8 fn_1_E0E8(M753OBSTSET *world, M753OBST *ob, M753RACERHEAD *pl);
#pragma dont_inline on
#pragma dont_inline on
#pragma dont_inline reset

/* ===== Course collision probe ===== */
extern f64 lbl_1_rodata_368;
extern f32 lbl_1_rodata_370;
extern f32 lbl_1_rodata_374;
extern f32 lbl_1_rodata_378;
extern f32 lbl_1_rodata_37C;
extern f32 lbl_1_rodata_380;
extern f32 lbl_1_rodata_388;
extern s32 lbl_1_rodata_2EC[][2];
#define M753_HSF_STRIDE 0x144
/* Vector accessors of the course scene. */
#pragma dont_inline off
/* Tests a point against the movable course nodes (objects 1 and 6 are skipped). On a hit the node is pushed (flag 0:
 * tilt by side; flag 1: sink by the point) and *out gets the contact position; returns 1 on a hit. */
u8 fn_1_531C(M753COURSE5194 *thisP, Vec *pos, f32 radius, Vec *out, u8 flag)
{
    s32 n;
    HSF_OBJECT *base;
    s32 i;

    out->x = pos->x;
    out->y = pos->y;
    out->z = pos->z;
    n = M753_IntVecSize(&thisP->objs);
    base = *M753_NodeSlot(&thisP->objs, 0);
    for (i = 0; i < n; i++) {
        Mtx mt;
        Mtx m;
        Vec d;
        Vec rp;
        Vec cur;
        HSF_OBJECT *obj;
        Vec *vp;

        if (i == 1 || i == 6) {
            continue;
        }
        obj = *M753_NodeSlot(&thisP->objs, i);
        vp = M753_VecVecSlot(&thisP->vecA, i);
        rp.x = vp->x;
        rp.y = vp->y;
        rp.z = vp->z;
        M753_VecSet(&cur, obj->mesh.curr.rot.x, obj->mesh.curr.rot.y, obj->mesh.curr.rot.z);
        PSVECSubtract(&rp, pos, &d);
        if (!(fabs(d.y) < lbl_1_rodata_368)) {
            continue;
        }
        PSMTXRotRad(m, 'Y', lbl_1_rodata_370 * cur.y);
        PSMTXTranspose(m, mt);
        PSMTXMultVec(mt, &d, &d);
        if (!(fabs(d.z) <= lbl_1_rodata_374 + radius)) {
            continue;
        }
        if (!(fabs(d.x) <= lbl_1_rodata_378 + radius)) {
            continue;
        }
        if (flag == 0) {
            s32 j;

            if (d.x < lbl_1_rodata_2C4) {
                obj->mesh.curr.rot.z = lbl_1_rodata_37C;
            } else {
                obj->mesh.curr.rot.z = lbl_1_rodata_380;
            }
            for (j = 0; j < 2; j++) {
                s32 k = lbl_1_rodata_2EC[i][j];

                if (k != 0) {
                    base[k].mesh.curr.rot.z = lbl_1_rodata_384 * obj->mesh.curr.rot.z;
                }
            }
        } else {
            s32 j;

            obj->mesh.curr.pos.y = rp.y - lbl_1_rodata_388;
            for (j = 0; j < 2; j++) {
                s32 k = lbl_1_rodata_2EC[i][j];

                if (k != 0) {
                    Vec q = *M753_VecVecSlot(&thisP->vecA, k);

                    base[k].mesh.curr.pos.y = q.y - lbl_1_rodata_380;
                }
            }
            {
                Vec e = *M753_VecVecSlot(&thisP->vecB, i);

                out->x = obj->mesh.curr.pos.x - e.x;
            }
        }
        out->y = lbl_1_rodata_374 + obj->mesh.curr.pos.y;
        return 1;
    }
    return 0;
}
#pragma dont_inline reset

extern f32 lbl_1_rodata_758;
/* The racer's controller. */
static inline M753PCTRL *M753_RacerCtrl(u8 *thisP)
{
    return *(M753PCTRL **)(thisP + 0xAC);
}

#pragma dont_inline off
/* Racer per-frame (vtable data_734): controller update, state delegate, position/rotation from the actor, then the
 * course probe pushes the racer sideways. */
void fn_1_A474(register u8 *thisP)
{
    M753RACESTATE *state = M753_RaceState();
    M753PCTRL *q = M753_RacerCtrl(thisP);
    M753COURSE5194 *course;
    Vec out;

    fn_1_77E0(q);
    if (fn_1_1A5F4((M753DELEGATE *)(thisP + 0x68))) {
        asm {
            opword 0x7FE3FB78
            addi r12, thisP, 0x68
            bl __ptmf_scall
            nop
        }
    }
    if (state->rec[*(s32 *)(thisP + 0x3C)].hit == 0) {
        MgActorPosGet(*(MGACTOR **)(*(u8 **)(thisP + 0xA8) + 0x3C), (HuVecF *)(thisP + 0x1C));
    }
    MgActorRotYGet(*(MGACTOR **)(*(u8 **)(thisP + 0xA8) + 0x3C), (f32 *)(thisP + 0x88));
    course = M753_Course();
    if (thisP[0x4D] != 0) {
        if (fn_1_531C(course, (Vec *)(thisP + 0x1C), lbl_1_rodata_758, &out, 1)) {
            *(f32 *)(thisP + 0x1C) = *(f32 *)(thisP + 0x1C) + out.x;
            MgActorPosSetRaw(*(MGACTOR **)(*(u8 **)(thisP + 0xA8) + 0x3C), (HuVecF *)(thisP + 0x1C));
            Hu3DModelPosSetV(*(s16 *)(thisP + 0x74), (Vec *)(thisP + 0x1C));
        }
    }
}
#pragma dont_inline reset

/* ===== Racer message handler (vtable data_734) ===== */
extern M753DELEGATE lbl_1_data_6B4;
extern M753DELEGATE lbl_1_data_6C0;
extern M753DELEGATE lbl_1_data_6CC;
extern f32 lbl_1_rodata_75C;
extern f32 lbl_1_rodata_760;
/* Plays entry idx of the racer's motion list and records it at +0xB0. */
#define M753_ENT_MOTION(thisP, idx, shift, attr) \
    do { \
        s16 *e_ = (s16 *)fn_1_C018((M753S16VEC *)((thisP) + 0xB4), (idx)); \
        s16 id_ = *e_; \
        CharModelAttrSet(*(s16 *)((thisP) + 0x76), 0x40000002); \
        CharMotionShiftSet(*(s16 *)((thisP) + 0x76), id_, lbl_1_rodata_720, (shift), (attr)); \
        CharMotionSpeedSet(*(s16 *)((thisP) + 0x76), lbl_1_rodata_754); \
        *(s32 *)((thisP) + 0xB0) = (idx); \
    } while (0)
/* Hands the racer over to its next state handler (the delegate at +0x68). */
static inline void M753_SetState(u8 *thisP, M753DELEGATE *state)
{
    M753DELEGATE cb = *state;

    *(M753DELEGATE *)(thisP + 0x68) = cb;
}

static inline void M753_SetWait50(u8 *thisP, s32 frames)
{
    *(s32 *)(thisP + 0x50) = frames;
}

static inline void M753_SetWait18(u8 *thisP, s32 frames)
{
    *(s32 *)(thisP + 0x18) = frames;
}

#pragma dont_inline off
void fn_1_A6F8(u8 *thisP, M753MSG *msg)
{
    M753RACESTATE *state = M753_RaceState();
    M753REC *rec = &state->rec[*(s32 *)(thisP + 0x3C)];

    switch ((u32)msg->type) {
        case 0:
            fn_1_A598(thisP, 5, 0, 0, 8.0f);
            M753_SetWait50(thisP, (s32)SecToFramesF32(lbl_1_rodata_760));
            M753_SetState(thisP, &lbl_1_data_6B4);
            break;
        case 4:
            MgPlayerSpawn(*(MGPLAYER **)(thisP + 0xA8), (HuVecF *)(thisP + 0x1C));
            MgPlayerAttrReset(*(MGPLAYER **)(thisP + 0xA8), 1);
            MgActorColMaskSet(*(MGACTOR **)(*(u8 **)(thisP + 0xA8) + 0x3C), 0xFF00FF);
            M753_SetState(thisP, &lbl_1_data_6C0);
            break;
        case 8:
            state->unk7C = 1;
            MgPlayerAttrSet(*(MGPLAYER **)(thisP + 0xA8), 1);
            if (state->rec[*(s32 *)(thisP + 0x3C)].hit == 0) {
                thisP[0x4E] = 1;
            }
            break;
        case 9: {
            Vec home = ((Vec *)lbl_1_data_690)[*(s32 *)(thisP + 0x3C)];

            M753_SetWait18(thisP, (s32)SecToFramesF32(lbl_1_rodata_754));
            thisP[0x4D] = 0;
            MgPlayerDespawnSet(*(MGACTOR **)(*(u8 **)(thisP + 0xA8) + 0x3C));
            fn_1_B25C(thisP);
            Hu3DModelLayerSet(*(s16 *)(thisP + 0x74), 7);
            Hu3DModelPosSetV(*(s16 *)(thisP + 0x74), &home);
            Hu3DModelRotSet(*(s16 *)(thisP + 0x74), lbl_1_rodata_720, lbl_1_rodata_720, lbl_1_rodata_720);
            Hu3DModelShadowSet(*(s16 *)(thisP + 0x74));
            fn_1_A598(thisP, 0, 0, 0, 0.0f);
            M753_SetState(thisP, &lbl_1_data_6CC);
            break;
        }
        case 10:
            if (!rec->hit && state->unk7D != 0) {
                fn_1_A598(thisP, 9, 0, 1, 8.0f);
            } else {
                fn_1_A598(thisP, 8, 0, 1, 8.0f);
            }
            break;
    }
}
#pragma dont_inline reset

/* ===== Racer fall / hit state (state data_6C0) ===== */
extern M753DELEGATE lbl_1_data_71C;
extern M753DELEGATE lbl_1_data_728;
extern f32 lbl_1_rodata_7A0;
#pragma dont_inline off
/* Per frame: falling into the water (y <= 0) or touching an obstacle makes the racer eliminated: the entity flag
 * is set, the player is despawned and put back at the origin, and the racer plays the hit motion (6 water, 0xB obstacle). */
/* Puts the eliminated racer back in place: stops the actor, clears the stun and the two push forces. */
static inline void M753_RacerKnockOut(u8 *thisP)
{
    Vec home;
    Vec *pb;
    Vec *pa;

    home = lbl_1_rodata_794;
    MgActorPosSetHit(*(MGPLAYER **)(thisP + 0xA8), (HuVecF *)(thisP + 0x1C));
    MgActorPosSet((*(MGPLAYER **)(thisP + 0xA8))->actor, (HuVecF *)(thisP + 0x1C));
    Hu3DModelPosSetV(*(s16 *)(thisP + 0x74), (Vec *)(thisP + 0x1C));
    Hu3DModelRotSet(*(s16 *)(thisP + 0x74), lbl_1_rodata_720, *(f32 *)(thisP + 0x88), lbl_1_rodata_720);
    MgActorRotYSet((*(MGPLAYER **)(thisP + 0xA8))->actor, *(f32 *)(thisP + 0x88));
    MgPlayerModeAttrReset(*(MGPLAYER **)(thisP + 0xA8), 0x1F);
    MgPlayerAttrReset(*(MGPLAYER **)(thisP + 0xA8), 0x304);
    Hu3DModelScaleSet(*(s16 *)(thisP + 0x74), lbl_1_rodata_754, lbl_1_rodata_754, lbl_1_rodata_754);
    Hu3DModelAttrReset(*(s16 *)(thisP + 0x74), 1);
    (*(MGPLAYER **)(thisP + 0xA8))->stunType = 0;
    (*(MGPLAYER **)(thisP + 0xA8))->stunAngle = lbl_1_rodata_720;
    (*(MGPLAYER **)(thisP + 0xA8))->stunTime = lbl_1_rodata_720;
    (*(MGPLAYER **)(thisP + 0xA8))->actor->rotY = lbl_1_rodata_720;
    (*(MGPLAYER **)(thisP + 0xA8))->actor->velY = lbl_1_rodata_720;
    (*(MGPLAYER **)(thisP + 0xA8))->actor->terminalVelY = lbl_1_rodata_720;
    pa = &(*(MGPLAYER **)(thisP + 0xA8))->actor->forceA;
    pa->x = home.x;
    pa->y = home.y;
    pa->z = home.z;
    pb = &(*(MGPLAYER **)(thisP + 0xA8))->actor->forceB;
    pb->x = home.x;
    pb->y = home.y;
    pb->z = home.z;
}

static inline void M753_RacerReset(u8 *thisP)
{
    M753_RacerKnockOut(thisP);
}

void fn_1_B448(u8 *thisP)
{
    M753RACESTATE *state = M753_RaceState();

    if (*(f32 *)(thisP + 0x20) <= lbl_1_rodata_720) {
        Vec saved;

        omVibrate((s16)*(s32 *)(thisP + 0x38), 0x14, 0x14, 0);
        fn_1_179AC(1, 0x697, (Vec *)(thisP + 0x1C));
        state->rec[*(s32 *)(thisP + 0x3C)].hit = 1;
        saved = *(Vec *)(thisP + 0x1C);
        MgPlayerDespawnSet((*(MGPLAYER **)(thisP + 0xA8))->actor);
        M753_RacerReset(thisP);
        fn_1_A598(thisP, 6, 0, 0, 8.0f);
        state->unk7D = 1;
        Hu3DModelLayerSet(*(s16 *)(thisP + 0x74), 3);
        M753_SetState(thisP, &lbl_1_data_71C);
    }
    if (*(f32 *)(thisP + 0x20) <= lbl_1_rodata_7A0) {
        Hu3DModelShadowReset(*(s16 *)(thisP + 0x74));
    }
    {
        M753OBSTSET *c1 = M753_ObstSet();
        M753OBSTINFO out;

        if (fn_1_DF5C(c1, thisP, &out) && thisP[0x4E] == 0) {
            Vec hit = out.pos;
            Vec hit2;

            PSVECSubtract((Vec *)(thisP + 0x1C), &hit, &hit);
            hit2 = out.pos;
            if (*(f32 *)(thisP + 0x1C) < hit2.x) {
                *(s32 *)(thisP + 0x44) = -1;
            }
            omVibrate((s16)*(s32 *)(thisP + 0x38), 0x14, 0x14, 0);
            state->rec[*(s32 *)(thisP + 0x3C)].hit = 1;
            MgPlayerDespawnSet((*(MGPLAYER **)(thisP + 0xA8))->actor);
            MgPlayerAttrSet(*(MGPLAYER **)(thisP + 0xA8), 1);
            M753_RacerReset(thisP);
            Hu3DModelLayerSet(*(s16 *)(thisP + 0x74), 2);
            state->unk7D = 1;
            fn_1_A598(thisP, 0xB, 0, 0, 8.0f);
            M753_SetState(thisP, &lbl_1_data_728);
        }
    }
}
#pragma dont_inline reset

extern u8 fn_1_BAB4(u8 *thisP, Vec *target);
/* ===== Racer finish walk (state data_6B4) ===== */
extern M753DELEGATE lbl_1_data_704;
extern f32 lbl_1_rodata_764[3];
extern f32 lbl_1_rodata_76C;
extern f32 lbl_1_rodata_770;
/* Facing angle per racer once it is back home. */
typedef struct M753FaceTbl_s {
    f32 yaw[2];
} M753FACETBL;

/* Counts the wait at +0x50 down; true on the frame it reaches zero. */
static inline u8 M753_WaitTick(u8 *thisP)
{
    return *(s32 *)(thisP + 0x50) > 0 && --*(s32 *)(thisP + 0x50) == 0;
}

static inline s32 M753_Abs(s32 v)
{
    if (v < 0) {
        return -v;
    } else {
        return v;
    }
}

#pragma dont_inline off
/* Finish sequence by phase (+0x40): 0 cheer, 1 idle, 2 walk home, 3 turn to face the stage (then despawn). */
void fn_1_AB68(u8 *thisP)
{
    switch (*(s32 *)(thisP + 0x40)) {
        case 0: {
            if (M753_WaitTick(thisP)) {
                omVibrate(*(s32 *)(thisP + 0x38), 0x14, 7, 3);
                fn_1_A598(thisP, 10, 0, 1, 8.0f);
                M753_SetWait50(thisP, (s32)SecToFramesF32(lbl_1_rodata_76C));
                *(s32 *)(thisP + 0x40) = 1;
            }
            break;
        }
        case 1: {
            if (M753_WaitTick(thisP)) {
                fn_1_A598(thisP, 2, 0, 0, 8.0f);
                *(s32 *)(thisP + 0x40) = 2;
            }
            break;
        }
        case 2: {
            Vec home = ((Vec *)lbl_1_data_678)[*(s32 *)(thisP + 0x3C)];

            if (fn_1_BAB4(thisP, &home)) {
                *(s32 *)(thisP + 0x40) = 3;
            }
            break;
        }
        case 3: {
            M753FACETBL tbl = *(M753FACETBL *)lbl_1_rodata_764;
            s32 diff;

            diff = (s32)(tbl.yaw[*(s32 *)(thisP + 0x3C)] - *(f32 *)(thisP + 0x88));
            if (M753_Abs(diff) >= 6) {
                if (diff > 0) {
                    *(f32 *)(thisP + 0x88) = *(f32 *)(thisP + 0x88) + lbl_1_rodata_770;
                }
                if (diff < 0) {
                    *(f32 *)(thisP + 0x88) = *(f32 *)(thisP + 0x88) - lbl_1_rodata_770;
                }
                Hu3DModelRotSet(*(s16 *)(thisP + 0x74), lbl_1_rodata_720, *(f32 *)(thisP + 0x88), lbl_1_rodata_720);
                MgActorRotYSet(*(MGACTOR **)(*(u8 **)(thisP + 0xA8) + 0x3C), *(f32 *)(thisP + 0x88));
            } else {
                *(f32 *)(thisP + 0x88) = tbl.yaw[*(s32 *)(thisP + 0x3C)];
                *(s32 *)(thisP + 0x40) = 4;
                fn_1_A598(thisP, 0, 0, 0, 8.0f);
                MgPlayerDespawnSet(*(MGACTOR **)(*(u8 **)(thisP + 0xA8) + 0x3C));
                M753_SetState(thisP, &lbl_1_data_704);
            }
            break;
        }
    }
}
#pragma dont_inline reset

/* ===== Racer: walk towards a target ===== */
extern f64 lbl_1_rodata_7B8;
extern f64 lbl_1_rodata_7C0;
extern f64 lbl_1_rodata_7C8;
extern f32 lbl_1_rodata_7D0;
#pragma dont_inline off
/* Moves the racer one step (7D0 units) towards `target`, facing it; returns 1 when closer than 50 units. */
u8 fn_1_BAB4(u8 *thisP, Vec *target)
{
    Vec dir;
    f32 yaw;

    if (sqrt(PSVECSquareDistance(target, (Vec *)(thisP + 0x1C))) < lbl_1_rodata_7B8) {
        return 1;
    }
    dir = *(Vec *)(thisP + 0x1C);
    PSVECSubtract(target, &dir, &dir);
    if (PSVECSquareMag(&dir) == lbl_1_rodata_720) {
        return 0;
    }
    PSVECNormalize(&dir, &dir);
    yaw = lbl_1_rodata_7C0 * (atan2(dir.x, dir.z) / lbl_1_rodata_7C8);
    PSVECScale(&dir, &dir, lbl_1_rodata_7D0);
    PSVECAdd((Vec *)(thisP + 0x1C), &dir, (Vec *)(thisP + 0x1C));
    MgActorPosSetRaw(*(MGACTOR **)(*(u8 **)(thisP + 0xA8) + 0x3C), (HuVecF *)(thisP + 0x1C));
    Hu3DModelPosSetV(*(s16 *)(thisP + 0x74), (Vec *)(thisP + 0x1C));
    MgActorRotYSet(*(MGACTOR **)(*(u8 **)(thisP + 0xA8) + 0x3C), yaw);
    Hu3DModelRotSet(*(s16 *)(thisP + 0x74), lbl_1_rodata_720, yaw, lbl_1_rodata_720);
    return 0;
}
#pragma dont_inline reset

/* ===== Obstacle against racer (after the racer code, as in the original: fn_1_B448 calls fn_1_DF5C) ===== */
/* The record's assignment operator (member by member; the position is a block copy). */
static inline void M753_InfoAssign(M753OBSTINFO *dst, M753OBSTINFO *src)
{
    dst->unk0 = src->unk0;
    dst->unk4 = src->unk4;
    dst->unk8 = src->unk8;
    dst->idx = src->idx;
    dst->pos = src->pos;
}

#pragma dont_inline off
/* Finds the first active obstacle in the near field that touches the racer; copies its info record to *out. */
u8 fn_1_DF5C(M753OBSTSET *thisP, u8 *pl, M753OBSTINFO *out)
{
    s32 i;

    for (i = 0; i < 14; i++) {
        M753OBST *o = *M753_ObstSlot(&thisP->objs, i);

        if (M753_ObstActive(o) != 0) {
            M753OBSTINFO info = *M753_InfoVecSlot(&thisP->infos, i);

            if (info.unk0 == 2) {
                if (!(fabs(info.pos.x) > lbl_1_rodata_8E0)) {
                    if (fn_1_E0E8(thisP, o, (M753RACERHEAD *)pl)) {
                        M753_InfoAssign(out, M753_InfoVecSlot(&thisP->infos, i));
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}
#pragma dont_inline off
/* Pushes the obstacle out of the racer (a bounce when the racer is flagged at +0x4E); returns 1 on contact. */
u8 fn_1_E0E8(M753OBSTSET *world, M753OBST *ob, M753RACERHEAD *pl)
{
    f32 r = lbl_1_rodata_8CC * (lbl_1_rodata_8E8 * M753_ObstScale(ob));
    f32 lim = lbl_1_rodata_8EC + r;
    Vec ppos = M753_RacerPos(pl);
    Vec opc = M753_ObstPos(ob);
    Vec d;
    f32 dist;

    ppos.y = ppos.y + lbl_1_rodata_8EC;
    PSVECSubtract(&ppos, &opc, &d);
    dist = M753_VecMag(&d);
    if (M753_ISNAN(dist) || M753_ISINF(dist)) {
        return 0;
    }
    if (dist >= lim) {
        return 0;
    }
    if (M753_RacerBounce(pl) == 1) {
        M753_VecScale(&d, -((lim - dist) / dist));
        PSVECAdd(&d, &opc, &opc);
        if (fabs(d.z) < lbl_1_rodata_8F0) {
            opc.z = opc.z + lbl_1_rodata_8AC * fn_1_2B8CC(lbl_1_rodata_8F8, lbl_1_rodata_8FC);
        }
        M753_ObstSetPos(ob, &opc);
    }
    return 1;
}
#pragma dont_inline reset

/* ===== Obstacle: bouncing state machine (vtable data_8B8/834) ===== */
extern f64 lbl_1_rodata_960;
extern f32 lbl_1_rodata_97C;
extern f32 lbl_1_rodata_950;
extern f32 lbl_1_rodata_914;
extern f32 lbl_1_bss_118;
extern s32 lbl_1_data_894[];
extern s32 lbl_1_data_8A0[];
#pragma dont_inline on
void fn_1_FFBC(M753OBST *thisP)
{
    f32 vy0;
    u8 hit;
    s32 na;
    s32 nb;

    if (thisP->b85 == 1) {
        thisP->pos.x = thisP->pos.x + thisP->f88 * thisP->f78;
        return;
    }
    switch (thisP->s80) {
        case 0:
            if (thisP->pos.y < lbl_1_rodata_880) {
                thisP->pos.y = thisP->pos.y + lbl_1_rodata_940;
            } else {
                thisP->pos.y = lbl_1_rodata_880;
            }
            thisP->f60 = thisP->f60 + lbl_1_rodata_960;
            if (thisP->f60 < thisP->f94) {
                break;
            }
            na = (s32)(thisP->scale - lbl_1_rodata_8C8);
            fn_1_179AC(1, lbl_1_data_894[na], &thisP->pos);
            thisP->s80++;
        case 1:
            vy0 = thisP->v44.y;
            thisP->v44.y = thisP->v44.y - lbl_1_bss_118;
            vy0 = lbl_1_rodata_8D8 * (thisP->v44.y + vy0);
            thisP->pos.y = thisP->pos.y + vy0;
            if (thisP->v44.y > lbl_1_rodata_880) {
                thisP->v38.x = lbl_1_rodata_97C;
            } else {
                thisP->v38.x = lbl_1_rodata_904;
            }
            if (thisP->b84 == 0 && thisP->pos.y < lbl_1_rodata_880) {
                fn_1_14968(thisP->fx2, &thisP->pos, thisP->scale);
                thisP->b84 = 1;
            }
            if (thisP->pos.y > -thisP->f8C) {
                break;
            }
            nb = (s32)(thisP->scale - lbl_1_rodata_8C8);
            fn_1_179AC(1, lbl_1_data_8A0[nb], &thisP->pos);
            thisP->v38.x = lbl_1_rodata_880;
            thisP->b84 = 0;
            thisP->v44.y = lbl_1_rodata_914 * thisP->f78;
            thisP->f60 = lbl_1_rodata_880;
            thisP->s80 = 0;
            break;
    }
    thisP->rot.x = thisP->rot.x + lbl_1_rodata_950 * (thisP->v38.x - thisP->rot.x);
    thisP->pos.x = thisP->pos.x + thisP->f88 * thisP->f78;
    hit = 0;
    if (thisP->pos.z < lbl_1_rodata_930 + thisP->f8C) {
        thisP->pos.z = lbl_1_rodata_930 + thisP->f8C;
        hit = 1;
    }
    if (thisP->pos.z > lbl_1_rodata_934 - thisP->f8C) {
        thisP->pos.z = lbl_1_rodata_934 - thisP->f8C;
        hit = 1;
    }
    if (thisP->pos.y < -thisP->f8C) {
        thisP->pos.y = -thisP->f8C;
    }
}
#pragma dont_inline reset

