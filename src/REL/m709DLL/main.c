#define M709DLL_IMPL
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

/* m709DLL is a C++ minigame built on a small engine: a game shell object (derived from a thread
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

/* Virtual call that loads the vtable through the object pointer register. */
#define VCALL(obj, fn) ((obj)->vtbl->fn((obj)))

extern GAMESHELLVTBL ShellBaseVtbl;
extern GAMESHELL *ShellInst;
extern u8 ShellExitNormal;
extern u8 ShellNoFade;
extern s32 ShellTimeA;
extern s32 ShellTimeB;
extern s32 ShellTimeC;

struct M709Vec_s;
struct M709EvMap_s;
struct M709EvNode_s;
extern void ThreadBaseNop(void);
extern s32 ThreadYield(void *thread, s32 arg);
extern void *ThreadObj_ctor(void *thread, s32 stackSize);
extern s32 ThreadResume(void *thread, s32 arg);


/* Timer wrapper object (bss_58): fn_1_1682C builds it with a 0x708 frame MgTimer. */
typedef struct M709Timer_s M709TIMER; /* defined after M709DELEGATE */

/* Small vector of ints used to pick a random slot (VecInsert inserts). */
typedef struct M709IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M709INTVEC;

/* Game state (bss_10). Only the fields used by the sequencer are named. */
typedef struct M709State_s {
    /* 0x000 */ u8 unk0[0x164];
    /* 0x164 */ s32 landed; /* incremented by m784 fn_1_95AC; the sequence waits for 8 */
    /* 0x168 */ s32 count[4];
    /* 0x178 */ s32 flag[4]; /* 0 = candidate for the random pick */
    /* 0x188 */ s32 lastRow[4]; /* row last touched when a group finished */
    /* 0x198 */ s32 picked; /* number of picks made */
    /* 0x19C */ u8 unk19C[0x1AC - 0x19C];
    /* 0x1AC */ u8 rows[4][6][0x24]; /* first word of each row is cleared on a pick */
} M709STATE;

/* Derived game object (size 0x378): shell at +0, thread at +0x30, event broadcaster at +0x368. */
typedef struct M709Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30];
    /* 0x368 */ void *broadcasterVtbl;
    /* 0x36C */ u8 broadcasterFlag;
    /* 0x370 */ void *broadcasterData;
    /* 0x374 */ u8 pad374[4];
} M709GAME;

#define M709_ENTITY_FLAG(st, i) (*((u8 *)(st) + 0x45 + (i) * 0x28))

extern M709TIMER *lbl_1_bss_34;
extern void *GameDataPtr;

/* ===== Slice 0x0-0x2EDC: marker, view/camera, trail and particle classes ===== */

#define M709_MODEL_ATTR_CAMMOT 0x40000002

typedef struct M709Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M709DELEGATE;

/* Assigning a member function pointer copies it through a temporary. */
#define M709_SET_CB(dst, src) \
    do { \
        M709DELEGATE cbTmp = (src); \
        (dst) = cbTmp; \
    } while (0)

/* Message passed to the per-class state handlers; the type is at +4. */
typedef struct M709Msg_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 type;
} M709MSG;

/* Timer wrapper object (bss_58, size 0x2C). The broadcaster base is at +0, the engine base object at +4. */
struct M709Timer_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl0C;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ MGTIMER *timer;
    /* 0x18 */ u8 started; /* set once elapsed passes 270 (the MgTimer is then switched on) */
    /* 0x19 */ u8 unk19;
    /* 0x1C */ f32 elapsed; /* frames/60 since the state started (compared with 270) */
    /* 0x20 */ M709DELEGATE cb;
};

/* Hu3DData[id].hookData is the particle object. */
#define M709_PARTICLE(id) ((HU3D_PARTICLE *)Hu3DData[(s16)(id)].hookData)

/* One entity record of the game state (bss_10 + 0x20 + i * 0x28). */
typedef struct M709Ent_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ u8 unkC[0x10]; /* Vec at +0xC: position the spot marker follows */
    /* 0x1C */ s32 rowId; /* copied from the row the entity last touched */
    /* 0x20 */ s32 camIdx; /* index into the camera bit table */
    /* 0x24 */ u8 hit;
    /* 0x25 */ u8 unk25[3]; /* unk25[0]: set when the player was picked */
} M709ENT; /* size 0x28 */

/* One row record of the game state (bss_10 + 0x19C + slot * 0xD8 + i * 0x24). */
typedef struct M709Row_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ s32 id;
    /* 0x10 */ s32 active; /* the sequencer clears this on a pick */
    /* 0x14 */ s32 timer;
    /* 0x18 */ u32 button; /* pad button that hits this row */
    /* 0x1C */ s32 rowId;
    /* 0x20 */ u8 unk20[4];
} M709ROW; /* size 0x24 */

#define M709_ENT(st, i) ((M709ENT *)((u8 *)(st) + 0x20 + (i) * 0x28))
#define M709_ROW(st, slot, i) ((M709ROW *)((u8 *)(st) + 0x19C + (slot) * 0xD8 + (i) * 0x24))

/* Base class constructors/destructors (other slices). */
extern int printf(const char *fmt, ...);
struct M709Look_s;
struct M709Pose_s;
struct M709Emitter_s;

extern u8 lbl_1_data_E1C[];
extern u8 lbl_1_data_49C[];

/* Model record. The constructors are fn_1_2CB1C (load data file) and fn_1_2CE1C (share another record's
 * data); they are declared here so that C++ code can write `new M709MODELREC(n)`. The C definitions carry the
 * mangled names through the defines below (symbols.txt names them the same way), like OpNew. */
#define OpNew __nw__FUl
#define fn_1_2CB1C __ct__14M709ModelRec_sFl
#define fn_1_2CE1C __ct__14M709ModelRec_sFP14M709ModelRec_s
#define fn_1_10328 __ct__10M709Glow_sFv
#pragma cplusplus on
typedef struct M709ModelRec_s {
    M709ModelRec_s(s32 dataNum);
    M709ModelRec_s(struct M709ModelRec_s *src);
    /* 0x00 */ s16 model;
} M709MODELREC;
#pragma cplusplus reset

/* Scale node of a cell model (fn_1_2D5F4 returns it): only the scale vector is touched. */
typedef struct M709Node_s {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ f32 sx;
    /* 0x2C */ f32 sy;
    /* 0x30 */ f32 sz;
} M709NODE;

/* One cell of the model set grid (0x38 bytes): a model with a velocity, a position and a home position. */
typedef struct M709Cell_s {
    /* 0x00 */ M709MODELREC *mdl;
    /* 0x04 */ Vec vel;
    /* 0x10 */ Vec pos;
    /* 0x1C */ Vec home;
    /* 0x28 */ u8 pad28[0xC];
    /* 0x34 */ M709NODE *node;
} M709CELL;

/* Model set singleton (bss_28, size 0x670): 3 sets of 4 models (rec = camera models) and a 4 x 6 grid with delegate. */
typedef struct M709ModelSet_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ void *vtbl10;
    /* 0x014 */ M709MODELREC *bg;
    /* 0x018 */ M709MODELREC *rec[4];
    /* 0x028 */ M709MODELREC *rec2[4];
    /* 0x038 */ M709MODELREC *marks[4][6];
    /* 0x098 */ u8 pad98[0xF8 - 0x98];
    /* 0x0F8 */ s32 arr[4][2];
    /* 0x118 */ s32 timer;
    /* 0x11C */ M709CELL cells[4][6];
    /* 0x65C */ u8 pad65C[4];
    /* 0x660 */ s32 sound;
    /* 0x664 */ M709DELEGATE cb;
} M709MODELSET;

extern struct M709Stage_s *lbl_1_bss_38;

/* Marker (size 0x78): a textured quad that follows one entity and fades in when it is close to a row. */
typedef struct M709Mark_s {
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
    /* 0x6C */ M709DELEGATE cb;
} M709MARK;


#pragma dont_inline off


#pragma dont_inline off

/* Loads a sprite file from the minigame data. */


/* Runs the delegate stored at +0x6C if one is set (shared tick of the state-machine classes). */


/* Message handler: selects the state delegate from the message type. */


/* Active state: follow the entity, fade in while it is near a row, otherwise fade out. */


/* Fade-out state. */


/* Returns 1 when the entity is within m784 lbl_1_bss_4 of a row of this marker's player. */


/* Draw: a ground-aligned quad with the row texture plus a screen-facing quad. cam is the camera matrix. */


/* Base of the marker class: only the vtable pointers and the sub object are torn down. */


/* Static initializer: gap and size constants shared by the marker draw. */


/* Adjustor thunks: secondary-base entry points that rewind this and tail call the primary. */


/* Loads a sprite file and locks it in memory. */


/* Static initializer for the view constants (0.27240694 rad = 15.6 degrees, 100). */


/* View (size >= 0x20C): the 4 split-screen cameras, their viewport slide-in and a state delegate. */
typedef struct M709View_s {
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
    /* 0x200 */ M709DELEGATE cb;
} M709VIEW;


/* Runs the delegate stored at +0x200 if one is set. */


/* Sets the state delegate (m784 lbl_1_data_94 is the no-op state). */


/* Slide-out state: after the timer runs out, speed the camera motions back up and start the movie check. */


/* Slide state: finish the movie when it is done and keep sliding the viewports. */


/* Message handler: 0 starts the 2 second countdown, 3 stops. */


/* Stops the movie flag once the first model record reports it has finished. */


/* Slides the 4 split-screen widths toward their targets and refreshes the camera aspect ratios. */


/* Release of the view base: clears the singleton. */


/* Trail (size 0x13C): the 4 x 6 row positions copied from the game state, drawn as small green quads. */
typedef struct M709Trail_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ u8 sub10[4];
    /* 0x014 */ void *vtbl14;
    /* 0x018 */ Vec pos[4][6];
    /* 0x138 */ f32 size;
} M709TRAIL;


/* Draw: a flat green quad of half-size this->size at every stored row position. */


/* Particle effect base (size 0x38): one Hu3D particle model; +0x18 is its HU3D_PARTICLE. */
typedef struct M709Particle_s {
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
} M709PARTICLE;

/* Emitter (size 0x9C): particle base plus a state delegate at +0x78 and per-row config. */
struct M709Emitter_s {
    /* 0x00 */ M709PARTICLE p;
    /* 0x40 */ u8 pad40[0x74 - 0x40];
    /* 0x74 */ void *vtbl74;
    /* 0x78 */ M709DELEGATE cb;
    /* 0x84 */ s32 unk84;
    /* 0x88 */ u8 pad88[4];
    /* 0x8C */ s32 cfg;
    /* 0x90 */ s32 index; /* row index inside the player's group */
    /* 0x94 */ s32 group; /* player/camera group */
    /* 0x98 */ s32 flag;
};

typedef struct M709Emitter_s M709EMITTER;


/* Respawns one particle at the row of this emitter: velocity and colour depend on the player group. */


/* ===== Slice 0x2EDC-0x62D4 ===== */

/* Particle class vtable (object +8); entry 0x14 is the per-frame hook. */
typedef struct M709PVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *(*dtor)(void *obj, s32 del);
    /* 0x0C */ void (*tick)(void *obj);
    /* 0x10 */ void (*respawn)(void *obj, HU3D_PARTICLE_DATA *data);
    /* 0x14 */ void (*hook)(void *obj, HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
} M709PVTBL;

#define M709_PVTBL(obj) ((M709PVTBL *)((M709PARTICLE *)(obj))->vtbl)


extern u8 lbl_1_data_424[];
extern u8 lbl_1_data_43C[];

/* Spark effect (classes with vtables data_484/46C/454/43C, size 0x74): sparks fly out from the
 * model position, fade and die; the object deletes itself once they are all dead. */
typedef struct M709Spark_s {
    /* 0x00 */ M709PARTICLE p;
    /* 0x38 */ s32 maxCnt;
    /* 0x3C */ u8 pad3C[0x50 - 0x3C];
    /* 0x50 */ f32 scale; /* particle scale (x100) */
    /* 0x54 */ f32 speed; /* launch speed (x100 per second) */
    /* 0x58 */ u8 pad58[0x60 - 0x58];
    /* 0x60 */ s32 fade; /* alpha lost per frame */
    /* 0x64 */ u8 pad64[4];
    /* 0x68 */ M709DELEGATE cb;
} M709SPARK;

typedef M709SPARK M709BURST;
typedef M709SPARK M709RING;

/* Ring effect (vtable data_424, size 0x8C): particles circle the model, then shoot out in rays. */
typedef struct M709Circle_s {
    /* 0x00 */ M709PARTICLE p;
    /* 0x38 */ u8 pad38[0x68 - 0x38];
    /* 0x68 */ M709DELEGATE cb;
    /* 0x74 */ f32 time;
    /* 0x78 */ f32 duration;
    /* 0x7C */ s32 unk7C;
    /* 0x80 */ s32 alive; /* particles still visible */
    /* 0x84 */ s32 color; /* 1-based row of the colour table */
    /* 0x88 */ u8 started;
} M709CIRCLE;


/* Emitter tick: runs the state delegate at +0x78. */


/* Particle hook: forwards to the owning object's vtable +0x14 (shared by the particle classes). */


/* Emitter per-frame hook: moves every particle, respawns the ones that fell to the ground. */


/* Emitter state: counts down, then re-enables the model and goes idle. */


/* Emitter message handler: message 0 starts a 1.5 second countdown. */


/* Burst constructor. */


/* Burst destructor. */


/* Burst respawn: a new particle somewhere along the row, with a random size and spin. */


/* Burst tick: shows the model unless the row's flag is off, then runs the delegate. */


/* Burst hook: particles grow to the size limit, then shrink and respawn. */


/* Ring constructor. */


/* Ring destructor. */


/* Ring respawn: particle n starts at the angle n * (360 / count) around the centre. */


/* Ring tick: runs the delegate, then deletes itself once the fade finished. */


/* Ring hook: fades in, then out (marking the ring finished), spinning the particles around the centre. */


/* Static initializer of the ring/burst constants. */


/* Sprite load (+lock). */


/* Sprite table (singleton bss_48): a vector of three effect sprites. */
extern M709INTVEC *lbl_1_bss_20;

struct M709Player_s;
struct M709StateObj_s;

/* Sprite table constructor: loads the three effect sprites into the vector. */


/* Vector buffer owners: free the buffer, then the object itself. */


/* Sprite table destructor: also clears the singleton pointer. */


/* Spawns a pair of emitters (sprite 0 and sprite 1 of the table) at a position. */


/* Spawns a burst effect (sprite 2 of the table). */


/* Spawns a ring effect (sprite 2 of the table). */


typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;

extern FILESTUB __files[];
extern int fprintf(FILESTUB *file, const char *fmt, ...);
extern void fn_800F6464(void); /* abort */

#define M709_VEC_MAX 0x3FFFFFFF


#pragma dont_inline off
static u32 VecAllocMax(void)
{
    return M709_VEC_MAX;
}


#pragma dont_inline off
static u32 VecMaxSize2(M709INTVEC *vec)
{
    return VecAllocMax();
}


#pragma dont_inline off
static u32 VecMaxSize(M709INTVEC *vec)
{
    return VecMaxSize2(vec);
}


#pragma dont_inline off
static u32 VecCapacity(M709INTVEC *vec)
{
    return vec->unk0;
}


#pragma dont_inline off
static s32 *VecEnd(M709INTVEC *vec)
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

/* std::vector<int>::insert(pos, n, value): +0 capacity, +4 size, +8 buffer. Errors print to stderr and abort. */


/* Singleton destructors/constructors for the game data holder (bss_5C): two vectors, one at +0 and one at +0xC. */
typedef struct M709GameData_s {
    /* 0x00 */ M709INTVEC vecA;
    /* 0x0C */ M709INTVEC vecB;
} M709GAMEDATA;


/* Sprite load (no lock). */


/* Game data constructor: two empty vectors. */


/* Game data destructor: frees both vectors and clears the singleton. */


/* m784 Game_Setup helpers: allocate and construct the game objects (each registers itself in its singleton). */


/* Game data destructor (trivial variant): clears the singleton. */


/* Static initializer for the game constants. */


extern u8 lbl_1_data_7AC[];
extern void fn_1_313D4(void *thread, s32 del);

/* Derived game object constructor: shell, thread (0x8000 byte stack), broadcaster and the data holder. */


/* Derived game object destructor. */


/* Game vtable 0x0C: seed the random number generator and init the game data. */


/* Game vtable 0x10: hand control to the game thread until it yields, then run the engine updates. */


/* Picks a random slot whose flag is 0 and scores it (and its partner slot + 4) as winners. Returns 1 when a slot
   was picked, else whether the minigame timer finished. */


/* Game thread body (thread vtable 0x0C via thunk): the whole round, then it parks forever. */


#pragma dont_inline off
GAMESHELL *ShellGet(void)
{
    return ShellInst;
}


/* ===== Slice 0x2EDC-0x62D4, part 2 (after the game sequencer) ===== */

void Game_Run(M709GAME *game);


/* Holder pointer wrapper destructor: tears down the game data holder it points to. */


/* Static initializer of the timing and view constants. */


/* Adjustor thunks of the game object's secondary bases. */


/* Game state object (size 0x508): rows of the 4 x 6 grid, per-player counters and the state delegate. */
typedef struct M709StateObj_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ void *vtbl10;
    /* 0x014 */ M709INTVEC vec;
    /* 0x020 */ u8 pad20[0x160 - 0x20];
    /* 0x160 */ s32 unk160;
    /* 0x164 */ s32 landed;
    /* 0x168 */ s32 count[4];
    /* 0x178 */ s32 flag[4];
    /* 0x188 */ s32 aux[4];
    /* 0x198 */ s32 picked;
    /* 0x19C */ u8 rows[0x4FC - 0x19C];
    /* 0x4FC */ M709DELEGATE cb;
} M709STATEOBJ;

/* Game state constructor: registers itself in m784 GameStatePtr, six rows per player. */


/* ===== Slice 0x5864-0x8D64 ===== */


/* Source object of the 8 per-entity records (listed by type 1): only the fields the state copies. */
typedef struct M709EntSrc_s {
    /* 0x00 */ u8 pad0[0x34];
    /* 0x34 */ s32 f34;
    /* 0x38 */ s32 f38;
    /* 0x3C */ u8 pad3C[0xC];
    /* 0x48 */ Vec pos;
    /* 0x54 */ u8 pad54[0xC];
    /* 0x60 */ Vec vel;
} M709ENTSRC;

/* State destructor (primary base of the 0x508 byte state object). */


/* Copies the 8 entity source objects into the state's entity records. */


/* m784 fn_1_6664: placeholder marker, replaced below */

/* Refreshes the entity records from the source objects (same copy as m784 fn_1_6408 without the resets). */


/* Bounds-checked vector element access (prints and aborts when out of range). */


/* Message handler of the state object: message 0 resets every row. */


/* ----- Model set (bss_28, 0x670 bytes) ----- */

extern u8 lbl_1_data_B58[];
extern void __construct_array(void *ptr, void *ctor, void *dtor, u32 size, u32 count);
extern void __destroy_arr(void *ptr, void *dtor, u32 size, u32 count);

#define MDLNEW(dst, id)     do {         M709MODELREC *m_ = OpNew(2);         if (m_ != 0) {             m_ = fn_1_2CB1C((M709MODELREC *)m_, (id));         }         (dst) = m_;     } while (0)


/* Model set destructor (vtable 0x08): clears the singleton. */


/* Runs the delegate stored at +0x664 if one is set. */


/* First state: initialise every cell from the game rows, then idle. */


/* Countdown state: when it runs out, show the marks, start the sounds and go to the move state. */


/* Move state: every cell drifts by its velocity until the first one is above 500. */


/* Reset state: put every cell back at its home position. */


/* Starts the effect for every unused row whose active flag is 0. */


/* Message handler: 0 starts the 1.5 s countdown, 3 goes to the row-start state, 4 stops the sound. */


/* Sets up the cell velocities, home positions and the checkerboard marks from the game rows. */


/* Drag on the scale node: shrinks sz by 2 and grows sy by 6 each frame. */


/* ----- Small functions between the model set and the input controller ----- */

/* Adjustor thunks of the state object's secondary base (-0x10). */


/* State holder release: clears the singleton (same shape as m784 fn_1_1EE4). */


/* Overlay entry: builds the game object and starts the shell. */


extern s32 lbl_1_bss_68;
extern s32 lbl_1_bss_6C;
extern s32 lbl_1_bss_70;

/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */


/* Sprite load (no lock). */


/* Release of the model set base: clears the singleton. */


/* Static initializer for the grid layout constants. */


/* ----- Game row setup (m784 fn_1_6664) and the player controller object (m784 fn_1_81EC, 0x88 bytes) ----- */


#pragma dont_inline off
static inline s32 *VecBegin2(M709INTVEC *v)
{
    return v->data;
}


#pragma dont_inline off
static inline s32 *VecEnd2(M709INTVEC *v)
{
    return v->data + v->count;
}

/* Builds the 4 x 6 grid of rows: shuffles the row ids, jitters the depth once and spawns the emitters. */


struct M709Ctrl_s;
struct M709Player_s;

/* Controller vtable (human 0x2C byte and AI 0x50 byte controllers share the layout). */
typedef struct M709CtrlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct M709Ctrl_s *(*dtor)(struct M709Ctrl_s *ctrl, s16 del);
    /* 0x0C */ void (*msg)(struct M709Ctrl_s *ctrl, M709MSG *msg);
    /* 0x10 */ void (*update)(struct M709Ctrl_s *ctrl, struct M709Player_s *player);
} M709CTRLVTBL;

/* Controller: what the player update reads. The human controller copies the pad each frame; the AI one fills
 * the same fields from its state machine (delegate +0x44). */
typedef struct M709Ctrl_s {
    /* 0x00 */ M709CTRLVTBL *vtbl;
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
    /* 0x44 */ M709DELEGATE cb;
} M709CTRL;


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
typedef struct M709CtrlHolder_s {
    M709CTRL *ctrl;
} M709CTRLHOLDER;


extern f32 fn_1_6008(s32 n);
extern f64 fn_1_5FF4(f64 sec);

/* Static initializer: frame counts and the two start positions (x = -140 / 140, z = 400). */


/* Sprite load (no lock). */


/* Spot marker (size 0x2C): a blue shadow quad under an entity; a model record base at +0x10. */
typedef struct M709Spot_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ M709MODELREC sub10;
    /* 0x12 */ u8 pad12[2];
    /* 0x14 */ void *vtbl14;
    /* 0x18 */ Vec pos;
    /* 0x24 */ s32 index;
    /* 0x28 */ ANIMDATA *anim;
} M709SPOT;

extern u8 lbl_1_data_DF8[];


/* Spot marker destructor. */


/* Tick: follows the entity (second position), one unit above. */


/* Draw: a flat tinted quad of half-size bss_B8 at the stored position. cam is the camera matrix. */


/* Static initializer for the spot constants (the last one is the quad half-size). */


extern u8 lbl_1_data_14A4[];
extern M709DELEGATE lbl_1_data_1474;
extern M709DELEGATE lbl_1_data_1480;

/* Controller base: clears the stick values. */


/* Human controller (0x2C). */


/* Human controller update: copies the stick, sub stick and buttons of the player's pad. */


/* AI controller (0x50): level is the COM skill, index the player, group = index % 4. */


/* AI tick (vtable 0x10): runs the state delegate. */


/* AI state: picks the closest still-active row of its side (rows index/4, +2, +4) as the walk target. */


/* AI state: walks along z toward the target row; within 10 units it stops and goes to the press state. */


/* AI state: once the timer runs out, press the row button (or a random wrong one), then wait again. */


/* AI message handler: 3 picks a new row and restarts the walk, 4 stops. */


/* Picks one of the two rows of its side at random and stores it as the walk target. */


/* Timer wrapper (0x2C): owns a 0x708 frame MgTimer that is switched on 270 (elapsed units) after the start. */


/* True once the MgTimer has run out and the wrapper has started it. */


/* Timer state: counts elapsed up by 1/60 per call; at 270 it starts the MgTimer. */


/* Timer state: stops the MgTimer once (when it was started), then goes back to the idle state. */


/* Timer message handler: 3 enters the counting state, 4 the stop state. */


/* Timer base release: clears the singleton. */


/* ---- Slice 0xBC40-0xEA10: viewport / camera / positional sound helpers (same code as m782DLL) ---- */


/* One entry per camera bit: the range a sound pans over. */
typedef struct M709SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M709SNDVIEW;

/* Value range lo..hi, distance range near..far. */
typedef struct M709Range_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 far;
    /* 0xC */ f32 near;
} M709RANGE;

extern M709SNDVIEW lbl_1_data_16B8[16];
extern M709RANGE lbl_1_data_1778;
extern f32 lbl_1_data_1794[16];

/* First camera whose bit is set in mask. */


/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */


/* Distance to a position -> an eased value in [lo, hi] (squared falloff between near and far). */


/* Maps a -1..1 screen position to lo..hi, clamped. */


/* Sets the distance range table (data_710). */


/* Sets the view entries of every camera bit in mask. */


/* View layouts by player count / split mode. */


/* Volume of a sound for a position seen by the cameras in mask. */


#pragma dont_inline off
f32 M709_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M709SNDVIEW *view)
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


/* Pan and volume of a character voice at a position. */


/* Remembers each camera's fov, then blanks and kills the cameras of mask. */


/* Restores the saved fov of the cameras of mask (when they have none) and sets their aspect. */


/* ---- Slice 0xEA10-0x1186C: split-screen layout, sprite cache (std::map), operator new heap, delegate thunks ---- */

extern u16 lbl_1_data_1788;
extern s32 lbl_1_data_178C;
extern f32 lbl_1_data_1790;
extern f32 lbl_1_data_1794[16];
extern u16 lbl_1_bss_B8;
extern char lbl_1_data_17D8[];
extern char lbl_1_data_17F3[];
extern char lbl_1_data_1810[];
extern char lbl_1_data_181C[];
extern char lbl_1_data_1824[];
extern s32 lbl_1_rodata_1520;
extern s32 lbl_1_rodata_29B0;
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

extern OPHEAP *lbl_1_bss_C8;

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

extern SPRCACHE *lbl_1_bss_C0;

typedef struct M709Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M709LOOK;


/* Fits a 4:3 box: if the span a..b is too narrow for the height, widens it (returns the stored aspect). */


/* max(0, m - a) */

#pragma dont_inline off
f32 Span_Under(f32 a, f32 m)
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

#pragma dont_inline off
f32 Span_Over(f32 b, f32 limit)
{
    f32 r;

    if (b > limit) {
        r = b - limit;
    } else {
        r = 0.0f;
    }
    return r;
}


#pragma dont_inline off
f32 Span_Max(f32 a, f32 b)
{
    f32 r;

    if (a > b) {
        r = a;
    } else {
        r = b;
    }
    return r;
}


#pragma dont_inline off
f32 Span_Clamp(f32 v, f32 lo, f32 hi)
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

/* Sets viewport and scissor of the cameras in mask to the box x0..x1, y0..y1 (640x480 screen).
 * An empty or off-screen box hides the cameras instead. Flags data_4D0 / bss_68 select the margin fit
 * and the 4:3 aspect fit. */


/* Calls fn_1_1C1F4 for every cell of the (nx+1) x (ny+1) grid cut by the xs / ys split lines. */


typedef struct ZeroV_s {
    s32 v;
} ZEROV;


/* ---- 2D split grid helpers (D6F8 wrapper) ---- */


/* ---- Sprite cache: lazily creates the map ---- */


#pragma dont_inline off
static SPRNODE **SprRoot(SPRCACHE *m)
{
    return &m->root;
}


/* Iterator of the sprite cache (std::map::iterator, by value). */
typedef struct SprIter_s {
    SPRNODE *n;
} SPRITER;


#pragma dont_inline off
static SPRPAIR *SprDeref(SPRITER *it)
{
    return &it->n->pair;
}

/* Returns the cached sprite for a data number, loading and locking it on first use. */


/* Preloads a list of sprite data numbers. */


/* Loads one bitmap of a cached sprite into a texture map slot (bmp is clamped to the sprite's range). */


/* Key comparator (std::less<int>). */

#pragma dont_inline off
static u8 SprLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}

/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */


/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */


/* Child deleters of the tree erase. */
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1D8C4(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1D8C4(m, (c)->right); \
    } \
    fn_1_1DD2C(m); \
    fn_1_1E534(m, &(c)->pair); \
    fn_1_1E50C(fn_1_1DD24(m), (c), 1);

#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_1DD2C(m); \
    fn_1_1DD24(m); \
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
    fn_1_1E508(m); \
    fn_1_1E504(&m->root); \
    OpDelete(a);

/* Frees a subtree (post order). The caller checks for null. */


#pragma dont_inline off
static SPRNODE *SprParentOf(SPRNODE *n)
{
    return (SPRNODE *)(n->parent & ~1);
}
#define SPR_PAR(n) SprParentOf(n)
#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))
#define SPR_RED(n) ((n)->parent & 1)

/* Allocates a node under `parent`, links it and rebalances. */


/* Red-black insert fixup. */

#pragma dont_inline off
static u8 SprIsRed(SPRNODE *n)
{
    return (n->parent & 1) != 0;
}


/* Right rotation: the left child moves up. */


/* Left rotation: the right child moves up. */


/* Sprite cache holder release: clears the singleton. */


/* operator delete(allocator, ptr). */


/* operator new: heap 0 for mode 0, otherwise heap 2. */


/* Creates the operator new heap (0x20000 bytes) on first use. */


/* ---- ptmf helpers ---- */


/* Member call thunks. */


/* Binds a ptmf to an object adjustment. */


/* ---- operator new / delete on the free-list heap ---- */


/* Takes a block from the free list: splits it when the remainder can hold a header. */


/* Frees a block and merges it with free neighbours. */


/* Unlinks a block from the free list. */


/* First fit search of the free list. */


/* ---- Camera look-at helpers (M709LOOK: pos, up, target) ---- */

/* Orbits: pitch around the camera's right axis, then yaw around world Y. */


/* ===== Slice 0x1186C-0x146FC: camera look helpers, camera solver, vector templates (same code as m782DLL) ===== */

/* std::vector<T> layout used by the camera solver: capacity, size, buffer. */
typedef struct M709Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M709VEC;

typedef struct M709CamEnt_s {
    /* 0x00 */ Vec a; /* current position */
    /* 0x0C */ Vec b; /* up */
    /* 0x18 */ Vec c; /* current target */
    /* 0x24 */ Vec d; /* goal position */
    /* 0x30 */ Vec e; /* goal target */
} M709CAMENT;

/* Camera solver object (0x78): result, view matrix, two vectors. Built by fn_1_204B8. */
typedef struct M709Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M709VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M709VEC b; /* f32[] sphere radii */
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
} M709SOLVE;

extern f32 lbl_1_rodata_2AA0;
extern f32 lbl_1_rodata_2AA4;
extern f32 lbl_1_rodata_2AA8;

/* Sets the camera pitch to an absolute angle (degrees). */


/* Rolls the up vector around the view direction. */


/* Levels the camera: up = forward x right with right flattened to the ground plane. */


/* Camera basis (rows of the view matrix) into x, y, z. */


/* Camera to world matrix. */


/* Moves the camera by v given in view space. */


/* Translates position and target by d. */


/* Default look: at (0, 0, 5000) looking at the origin, up = +Y. */


/* Moves the camera to pos, dragging the target along. */


/* Moves the camera to lerp(a, b, t), dragging the target along. */


/* Runs the camera solver over a list of targets; returns its result. */


/* Vector buffer owners: free the buffer, then the object itself. */


/* Single target version of fn_1_1FFA4. */


/* Builds the solver state for a look and target list; runs the passes when the list is non-empty. */


/* ---- Slice 0x103CC-0x131C8: camera solver passes, vector templates, char motion wrapper ---- */

extern f32 lbl_1_rodata_2AEC;
extern f32 lbl_1_rodata_2AF0;
extern f32 lbl_1_rodata_2AF4;
extern f64 lbl_1_rodata_2AF8;
extern f32 lbl_1_rodata_2B00;
extern f32 lbl_1_rodata_2B04;
extern f32 lbl_1_rodata_2B08;
extern f32 lbl_1_rodata_2B0C;
extern f32 lbl_1_rodata_2B10;
extern f32 lbl_1_rodata_2B14;
extern f32 lbl_1_rodata_2B18;
extern char lbl_1_data_1838[];
extern char lbl_1_data_184D[];
extern char lbl_1_data_1867[];
extern char lbl_1_data_1884[];


/* A sphere the camera solver has to keep in view: center and radius. */
typedef struct M709Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M709SPHERE;

/* Screen layout the solver fits into: size, margins (left, right, top, bottom), fov and two bias values. */
typedef struct M709Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M709VPORT;


/* Collects the sphere centers and radii into the solver and moves them into view space. */


#pragma dont_inline off
static f32 M709_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}


#pragma dont_inline off
static f32 M709_Min2(f32 a, f32 b)
{
    return M709_Min1(a, b);
}


#pragma dont_inline off
static f32 M709_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}


#pragma dont_inline off
static f32 M709_Max2(f32 a, f32 b)
{
    return M709_Max1(a, b);
}

/* Nearest depth over all spheres (z minus radius), then the projection factors of the layout. */


/* Bounding box (in view space at the nearest depth) of all spheres. */


/* Scale needed on each axis; the larger one is the solver result (the camera distance). */


#pragma dont_inline off
static f32 M709_Clamp01(f32 x)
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


/* Final look: target at the box center and nearest depth, camera result units in front, back to world space. */


/* Default layout: 576x480, 16/40 margins, fov 45 degrees, 0.5 biases. */


/* Applies the layout fov (radians to degrees) and aspect to a camera, keeping its clip planes. */


/* Reads the camera fov into the layout, converted to radians. */


/* vector<T*>(n, value): n copies of *valp. */


/* vector<float>::reserve(n); the elements are moved as plain words. */


/* vector<Vec>::insert(pos, n, value) from the MSL headers. */


/* vector<Vec>::reserve(n). */


/* Element destructor of a trivial type: nothing to do, but the original keeps the pointer in a register. */

#pragma dont_inline off
static Vec *M709_VecDtor(Vec *x)
{
    return x;
}

/* vector<Vec>::clear (Vec has no destructor). */


/* vector<Vec> dtor shape: clear, free the buffer, free the object. */


/* ---- Camera pose / camera motion wrappers ---- */

/* Camera pose: position and orientation quaternion. */
typedef struct M709Pose_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Quaternion q;
} M709POSE;

/* Camera motion object: a model record (s16 handle at +0) with a base object at +4 and a camera motion id. */
typedef struct M709CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} M709CAMMOTION;

/* Char model wrapper: model id, char id, cache of created motions. */
typedef struct M709Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M709VEC motions;
} M709CHAR;

extern char lbl_1_data_18A8[];
extern f32 lbl_1_rodata_2B5C;
extern f32 lbl_1_rodata_2B60;
extern f32 lbl_1_rodata_2B64;
struct M709Vec_s;

/* Sets the look from a pose: up = view Y axis, target = pos minus the view Z axis. */


/* Pose of a look. */


/* Blends two poses (slerp for the orientation, lerp for the position) into a look. */


#pragma dont_inline off
static void M709_BlendLook(M709LOOK *out, M709POSE *a, M709POSE *b, f32 t)
{
    Vec s1;
    Vec s2;
    Vec p;
    Quaternion q;
    Mtx m;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_2B5C - t);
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


/* Camera motion ctor: loads motion data `dataNum`, binds it to camera `bit`. */


/* Progress of the camera motion (time / length), 0 when there is none. */


/* Releases the model once the motion is done. */


/* Char motion wrapper ctor: base model ctor, then an empty motion cache. */


/* Default char wrapper: no model, no char id, empty motion cache. */


/* ===== Slice 0x146FC-0x16FD0: char motion cache, event hub (same code as m782DLL, shifted by 0x2948) ===== */

/* C++ pointer-to-member-function: this adjustment, vtable offset (-1 = non-virtual), function. */
typedef struct M709Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M709PTMF;

/* A ptmf bound to an object (what a member-function functor stores). */
typedef struct M709Bound_s {
    /* 0x0 */ M709PTMF mfn;
    /* 0xC */ void *obj;
} M709BOUND;

/* Functor node (new'd, 0x14 bytes): calls obj->*mfn(arg). */
typedef struct M709Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M709BOUND bound;
} M709FUNCTOR;

/* One entry of the char motion cache: motion key and the created motion id. */
typedef struct M709MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M709MOTENT;

typedef struct M709KillFn_s {
    /* 0x0 */ void (*fn)(s16, u32);
    /* 0x4 */ s16 id;
} M709KILLFN;

/* Camera look with the bit flags the world class keeps behind it. */
typedef struct M709LookEx_s {
    /* 0x00 */ M709LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} M709LOOKEX;


#pragma dont_inline off
static M709MOTENT *M709_MotDtor(M709MOTENT *x)
{
    return x;
}

extern f32 lbl_1_rodata_2BA8;
extern f32 lbl_1_rodata_2C20;
extern char lbl_1_data_2444[];
extern char lbl_1_data_246C[];
extern char lbl_1_data_2489[];
extern char *lbl_1_data_2134[];
extern void *lbl_1_bss_D0;


/* Char motion wrapper dtor: kills every cached motion, closes the data, destroys the cache and base. */


/* Creates the char motion for key and caches it. */


/* Same for a list of keys. */


/* Switches to a motion by key; attr bits 0x40000007 go to the model, the rest (with 0x40000000) to the other. */


/* Blends into the motion for key unless it is already current or being shifted to. */


/* Current motion time, or the shift time minus one frame while blending. */


/* Predicate for the motion cache search: entry key equals the wanted key. */


/* bind2nd(fn, key) as copied around by find_if. */
typedef struct M709Bind_s {
    /* 0x0 */ u8 (*fn)(M709MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M709BIND;


/* Motion id for a key; creates and caches the char motion on first use. */


/* for_each over the motion cache: fn(id, entry->mot). */


/* vector<M709MOTENT>::insert(pos, n, value) from the MSL headers. */


/* vector<M709MOTENT> dtor shape: clear, free the buffer, free the object. */


/* Look holder ctor: flags 0/0/1 and the default look. */


/* Look copy. */


/* World/event class ctor: base, two temporaries, registers itself in bss_80, clears +0x20/+0x24. */


/* Tree-shaped container dtor: erase the root subtree, free the object. */


/* World/event class dtor. */


/* ---- Slice 0x131C8-0x15A50: event hub (map<s32, set<functor *>> plus a delayed event queue) ---- */

/* Listener set node (std::set<M709FUNCTOR *>, 0x10 bytes). */
typedef struct M709FnNode_s {
    /* 0x0 */ struct M709FnNode_s *left;
    /* 0x4 */ struct M709FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M709FUNCTOR *key;
} FNNODE;

/* std::set layout: size, root (also the end() header), begin. The empty comparator byte overlaps begin. */
typedef struct M709FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;

/* map<s32, set>::value_type. */
typedef struct M709EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;

/* Event map node (0x1C bytes). */
typedef struct M709EvNode_s {
    /* 0x0 */ struct M709EvNode_s *left;
    /* 0x4 */ struct M709EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR pair;
} EVNODE;

/* std::map<s32, set> layout: size, root (also end()), comparator byte, begin. */
typedef struct M709EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE *begin;
} EVMAP;

/* An event: key plus two payload words. */
typedef struct M709EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M709EVMSG;

/* A queued event: due time follows the message. */
typedef struct M709QEnt_s {
    /* 0x0 */ M709EVMSG msg;
    /* 0xC */ f32 time;
} M709QENT;

/* The event hub (0x28 bytes, singleton lbl_1_bss_D0). */
typedef struct M709EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M709VEC queue; /* heap of M709QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M709EVHUB;

/* for_each functor: calls fn(element, arg). */
typedef struct M709Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} M709CALLER;

/* Result of set::insert: iterator and "inserted" flag. */
typedef struct M709FnIns_s {
    FNNODE *it;
    u8 ok;
} FNINS;

typedef struct M709EvIns_s {
    EVNODE *it;
    u8 ok;
} EVINS;

extern void *lbl_1_bss_14;
extern void *lbl_1_data_24E0;
extern char lbl_1_data_24A8[];
extern char lbl_1_data_14BB[];
extern char lbl_1_data_14A1[];
extern u8 lbl_1_data_24F0;
extern u8 lbl_1_data_1489;
extern u8 lbl_1_data_148A;
extern u8 lbl_1_data_148B;
extern f64 lbl_1_rodata_2C28;
extern f64 lbl_1_rodata_2C48;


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

/* Signed std::less<s32>. */

#pragma dont_inline off
static u8 EvLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}


#pragma dont_inline off
static u8 EvLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}

/* std::less<T *>. */

#pragma dont_inline off
static u8 FnLess(u8 *self, u32 a, u32 b)
{
    return a < b;
}


#pragma dont_inline off
static u8 FnLessR(u8 *self, M709FUNCTOR **a, M709FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}


/* Event map find: *out = the node holding key, or end() (= &m->root). */


#define IT ((FNNODE **)itp)
#define PARENT_OF(n) ((FNNODE *)(*(u32 *)&(n)->parent & ~1))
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
#define EV_FIRE(hub, mp) \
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
            M709CALLER f; \
            M709CALLER g; \
            M709CALLER ret; \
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


/* Post an event: delayed when delay > 0, else fired immediately. */


/* Listener base dtor: unregister from every key. */


/* Register functor f for event key on the hub. */


/* Add functor f to the set for key, creating the set first when the key is new. */


/* ===== Slice 0x16FD0-0x19E7C: event hub containers (same code as m782DLL 0x14688-0x17534, shifted by 0x2948 / 0x29A0) ===== */
extern u8 lbl_1_data_2500;
extern u8 lbl_1_data_2501;
extern u8 lbl_1_data_2502;
extern u8 lbl_1_data_2503;
extern char lbl_1_data_2519[];
extern char lbl_1_data_2533[];

#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_25934(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_25934(s, (c)->right); \
    } \
    fn_1_27C14(fn_1_25790(s), &(c)->key); \
    fn_1_27BEC(fn_1_25788(s), (c), 1);

#define FN_ERASE2(b) \
    if ((b)->left != 0) { \
        FNNODE *c = (b)->left; \
        FN_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        FNNODE *c = (b)->right; \
        FN_ERASE3(c) \
    } \
    fn_1_25790(s); \
    fn_1_25788(s); \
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
    fn_1_27BDC(s); \
    fn_1_27BD8(&s->root); \
    OpDelete(a);

#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_24FC0(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_24FC0(m, (c)->right); \
    } \
    fn_1_27C40(fn_1_2579C(m), &(c)->pair); \
    fn_1_27C18(fn_1_25794(m), (c), 1);

#define EV_ERASE2(b) \
    if ((b)->left != 0) { \
        EVNODE *c = (b)->left; \
        EV_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        EVNODE *c = (b)->right; \
        EV_ERASE3(c) \
    } \
    fn_1_2579C(m); \
    fn_1_23CAC(&(b)->pair, -1); \
    fn_1_25794(m); \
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
    fn_1_27BE8(m); \
    if (&(a)->pair != 0) { \
        fn_1_27A88(&(a)->pair.set, -1); \
    } \
    fn_1_27BE4(&m->root); \
    OpDelete(a);


#define FN_COPY3(c, s, par, fld) \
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
#define FN_COPY2(p, s, par, fld, ca, cb) \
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
        FN_COPY3(ca, ls, p, left) \
    } \
    if ((s)->right != 0) { \
        FNNODE *rs = (s)->right; \
        FN_COPY3(cb, rs, p, right) \
    } \
    { \
        M709FUNCTOR **kp = &p->key; \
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


/* Holder release: clears the singleton. */


/* Functor base dtor: restores the base vtable. */


/* vector<M709QENT> dtor shape: clear, free the buffer, free the object. */


/* ===== Slice 0x19BD0-0x1CC44: delayed event queue (priority_queue), listener holder, containers ===== */

/* Delayed event queue: vector<M709QENT> plus the comparator byte (std::priority_queue, min-heap on time). */
typedef struct M709PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M709QENT *data;
    /* 0xC */ u8 cmp;
} M709PQ;

extern char lbl_1_data_2504[];
extern char lbl_1_data_254E[];

#pragma dont_inline off
static M709QENT *M709_QEntDtor(M709QENT *x)
{
    return x;
}


#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;

/* greater<>: the entry due earlier is the top. */

#pragma dont_inline off
static u8 QEntGt(M709QENT *a, M709QENT *b)
{
    u32 r = a->time > b->time;

    return r;
}

/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMP(t, s)     (t).msg = (s)->msg;     (t).time = (s)->time;

/* make_heap. */


/* push_heap. */


/* pop_heap. */


/* priority_queue ctor from a vector: copy the elements, then make_heap. */


/* pop: pop_heap then drop the last element. */


/* vector<M709QENT> range construction: allocate and copy [first, last). */


/* vector<M709QENT>::insert(pos, n, value) from the MSL headers. */


/* push: append at the end, then push_heap. */


/* adjust_heap (sift down), the comparator is unused. */


/* Print the message and abort (allocation failure). */


/* ---- engine object registry: per type a list of live objects, plus per-type pre/post tick hooks ---- */

/* Circular list node at +0 of every registered object (sentinel heads are bare 8 byte nodes). */
typedef struct M709LNode_s {
    /* 0x0 */ struct M709LNode_s *next;
    /* 0x4 */ struct M709LNode_s *prev;
} LNODE;

/* Base of every engine object (see fn_1_28E4C): list node, vtable (+8 dtor, +0xC update) and the type key. */
typedef struct M709Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M709OBJ;

typedef struct M709RegPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} REGPAIR;

/* std::map node (0x14 bytes). */
typedef struct M709RegNode_s {
    /* 0x0 */ struct M709RegNode_s *left;
    /* 0x4 */ struct M709RegNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ REGPAIR pair;
} REGNODE;

/* std::map<s32, T>: size, root (+4, also end()), comparator byte, begin. */
typedef struct M709RegMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ REGNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ REGNODE *begin;
} REGMAP;

/* Registry singleton (bss_14, built by fn_1_28F94): type -> list head, type -> pre hook, type -> post hook. */
typedef struct M709Reg_s {
    /* 0x00 */ REGMAP types;
    /* 0x10 */ REGMAP pre;
    /* 0x20 */ REGMAP post;
} M709REG;

typedef struct M709RegIns_s {
    REGNODE *it;
    u8 ok;
} REGINS;

/* Iterator of the type registry (std::map::iterator, by value). */
typedef struct M709RegIter_s {
    /* 0x0 */ REGNODE *n;
} REGITER;

extern M709REG *lbl_1_bss_C;
extern u8 lbl_1_data_258E;
extern u8 lbl_1_data_258F;
extern u8 lbl_1_data_2570[];
extern M709DELEGATE lbl_1_data_2580;

/* Base object ctor: list node, vtable (data_1508), type; registers itself under its type. */


/* Base dtor without the vtable store (the callers have already set theirs). */


/* Base object dtor: reset the vtable, unlink from the type list. */


/* Registry ctor: becomes the singleton, builds the three maps. */


#pragma dont_inline off
static REGNODE **RegRoot(REGMAP *m)
{
    return &m->root;
}

/* std::less<s32>. */

#pragma dont_inline off
static u8 RegLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}

/* Registry dtor: delete every object of every type (their dtors unlink them), free the list heads and the maps. */


/* Map dtor (pre/post maps, FAD0 shape). */


/* Add an object to the list of its type; creates the list (and map entry) the first time. */


/* for_each callback: runs the object update (vtable +0xC). */


/* Tick one type: pre hook, update of every object of the type, post hook. */


/* Per-frame engine tick: runs fn_1_293EC for every type. */


/* Set (fn != 0) or clear the pre hook of a type. */


/* Set (fn != 0) or clear the post hook of a type. */


/* The list head of a type, or NULL. */


/* Number of live objects of a type. */


/* Collects the objects of a type into out (a vector of pointers). */


/* Map dtors: erase the tree, free the map (100E0 / FAD0 shapes). */


/* Map lookup: *out = the node with the key, or end() (&m->root). Same as the sprite cache find. */


/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */


/* map::erase(key): returns 1 if the key was present. */


/* map::insert(pair): returns the node and whether it was new. */

#pragma dont_inline off
static u8 RegLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}


#define REGA_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_2A1C8(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_2A1C8(m, (c)->right); \
    } \
    fn_1_2A630(m); \
    fn_1_2B3B0(m, &(c)->pair); \
    fn_1_2B388(fn_1_2A628(m), (c), 1);

#define REGA_ERASE2(b) \
    if ((b)->left != 0) { \
        REGNODE *c = (b)->left; \
        REGA_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        REGNODE *c = (b)->right; \
        REGA_ERASE3(c) \
    } \
    fn_1_2A630(m); \
    fn_1_2A628(m); \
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
    fn_1_2B37C(m); \
    fn_1_2B378(&m->root); \
    OpDelete(a);

/* Frees a subtree (post order). The caller checks for null. */


#define REGB_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_2A7C8(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_2A7C8(m, (c)->right); \
    } \
    fn_1_2AC30(m); \
    fn_1_2B3DC(m, &(c)->pair); \
    fn_1_2B3B4(fn_1_2AC28(m), (c), 1);

#define REGB_ERASE2(b) \
    if ((b)->left != 0) { \
        REGNODE *c = (b)->left; \
        REGB_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        REGNODE *c = (b)->right; \
        REGB_ERASE3(c) \
    } \
    fn_1_2AC30(m); \
    fn_1_2AC28(m); \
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
    fn_1_2B384(m); \
    fn_1_2B380(&m->root); \
    OpDelete(a);

/* Frees a subtree (post order). The caller checks for null. */


/* ======== Slice 0x1CC44-0x2063C: registry map nodes, intrusive list + merge sort, Hu3D model wrapper ======== */

#include "string.h"
#define STD_DELETE OpDelete
#define STD_NEW OpNew
#include "REL/std_views.h"


extern void *lbl_1_data_25E8[];
extern u8 lbl_1_bss_E8;
extern u8 lbl_1_bss_E9;
extern char lbl_1_data_25C7[];
extern char lbl_1_data_25AD[];
extern u8 lbl_1_data_258C;
extern u8 lbl_1_data_258D;

/* map::insert(pair) for the pre hook map (same shape as fn_1_257A0). */

#pragma dont_inline off
static u8 RegLessR2(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}


/* Allocates a node under `parent`, links it and rebalances (same as fn_1_1DD70). */


/* Erases the node at *it (advances *it to the successor when it is the begin node). */


/* Registry base release: clears the singleton. */


/* ---- intrusive circular list (LNODE) ---- */

/* Circular list is empty (sentinel points at itself). */

#pragma dont_inline off
static u8 LnEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
}

/* for_each over a live list: moves each node to a temp list and back, calling fn(node) in between. */


/* Hook object (the sub10 secondary base): Hu3D hook model id at +0, vtable at +4 (+8 dtor, +0xC draw). */
typedef struct M709Hook_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ void **vtbl;
} M709HOOK;

/* Hu3D hook callback: forwards to the owner's virtual draw (vtbl +0xC). */


/* Unlink (and optionally delete). */


/* Unlink and self-link. */


/* Insert n after pos. */


/* Insert n before pos. */


/* Moves every node of `this` before `other`. */


/* Singly linked view of a list node (merge sort works on the next chain). */
typedef struct M709Lsn_s {
    struct M709Lsn_s *next;
} LSN;

typedef u8 (*LSNCMP)(LSN *, LSN *);


/* list::sort(cmp): sort the next chain, then rebuild the prev links. */


/* Splits the chain in half: returns the second half and terminates the first. */


/* ---- Hu3D model wrapper (M709MODELREC: s16 model id at +0, -1 = none) ---- */


/* Default attributes applied to every new model (set by the two flag setters at the end of this slice). */


/* Maps a character slot (0..4) to its CharModel flag bit. */


/* Copy constructor: link to the source model. */


/* Kills the current model (if any) and takes ownership of id. */


/* Pos, rot, scale from a 0x18-offset block of three Vecs. */


/* Y rotation only. */


/* Ambient colour (R, B, G order as stored). */


/* Collects the name of every HSF object of the model into out (vector of char *). */


/* Same list minus every name in `names`. */


/* Object visibility bits live in the const data (+8) flags. */


/* Hide / show an object (flag bit 0x400 in the object flags; hide also zeroes its scale). */


/* Sets the motion range on the shift motion when one is playing, else on the main motion. */


/* Motion speed (flag: value is in frames, convert to the engine unit) for main, shift and cluster motions. */


/* Shape motion finished? (1 when there is none) */


/* Moves model `dst` to the position of an object of this model. */


/* ======== Slice 0x2063C-0x22D60: vector erase, Mersenne twister RNG, char/pad wrappers, s16 vector (same code as m782DLL) ======== */

/* vector::erase(it): shifts the tail down and returns it. */

#pragma dont_inline off
static void **M709Vec_End2(M709VEC *v)
{
    void ***pd = (void ***)&v->data;

    return *pd + v->count;
}


/* Mersenne twister state: 624 words and the index. */
typedef struct M709MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M709MT;


/* init_genrand. */


/* init_by_array. */


/* genrand_int32. */


/* genrand_int31: the tempered word >> 1. */


/* genrand_real variants (float / double results from one or two tempered words). */


/* ===== Slice 0x1EE4C-0x20F84: char object / pad wrappers, s16 vector, rand wrappers ===== */

/* Char object: GwPlayerConf slot at +0, then the char motion wrapper. */
typedef struct M709CharObj_s {
    /* 0x0 */ s32 slot;
    /* 0x4 */ M709CHAR ch;
} M709CHROBJ;

/* std::vector<s16> layout. */
typedef struct M709S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M709S16VEC;

extern M709MT lbl_1_bss_F0;
extern char lbl_1_data_113B[];
extern char lbl_1_data_111E[];
extern void *memmove(void *dst, const void *src, u32 n);
extern void *memcpy(void *dst, const void *src, u32 n);


#define CHROBJ ((M709CHROBJ *)p)


/* Rumble request (type 0..2) for player *p, only when rumble is enabled. */


/* True when every human player's pad is connected and has rumble. */


/* Vector buffer owners (same shapes as fn_1_131C / 13B0 / 14D0). */


/* Pad readers for the char object's pad (padNo -1 = COM / no pad -> 0). */

#pragma dont_inline off
static s32 M709_ChrIsCom(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}


#pragma dont_inline off
static s32 M709_ChrPad(void *p)
{
    s32 pad;

    if ((u8)M709_ChrIsCom(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}


/* vector<s16>(n, value). */


/* MSL vector<s16>::insert helpers. */

#pragma dont_inline off
static u32 S16V_AllocMax(void)
{
    return 0x7FFFFFFF;
}


#pragma dont_inline off
static u32 S16V_MaxSize2(M709S16VEC *v)
{
    return S16V_AllocMax();
}


#pragma dont_inline off
static u32 S16V_MaxSize(M709S16VEC *v)
{
    return S16V_MaxSize2(v);
}


#pragma dont_inline off
static u32 S16V_Capacity(M709S16VEC *v)
{
    return v->unk0;
}


#pragma dont_inline off
static u16 *S16V_End(M709S16VEC *v)
{
    u16 **p = &v->data;

    return *p + v->count;
}


#pragma dont_inline off
static u16 *S16V_Begin(M709S16VEC *v)
{
    u16 **p = &v->data;

    return *p;
}

/* vector<s16>::insert(pos, n, value). */


/* Game RNG wrappers around the shared Mersenne twister instance bss_A0. */


/* Random integer in 0..n-1 (0 when n == 0). */


/* Random float in [a, b). */


#pragma dont_inline off


/* Data used by code shared with m784 under other labels. */
extern u32 lbl_1_rodata_2DB8[2];
extern struct M709Light_s *lbl_1_bss_10;
extern struct M709TrapMarks_s *lbl_1_bss_30; /* trap markers */
extern char lbl_1_data_2660[];
extern char lbl_1_data_267D[];
extern u8 lbl_1_data_454[];
extern u8 lbl_1_data_46C[];
extern u8 lbl_1_data_484[];

/* Float wrapped into [min, max) (len = max - min); used for the stick angle in [-pi, pi). */
typedef struct M709Wrap_s {
    /* 0x0 */ f32 min;
    /* 0x4 */ f32 max;
    /* 0x8 */ f32 len;
    /* 0xC */ f32 val;
} M709WRAP;

/* Virtual pad of a COM player (size 0x24). */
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

extern const f32 lbl_1_rodata_29F8; /* 0.0f */
extern const f32 lbl_1_rodata_2A08; /* 0.5f */
extern const Vec lbl_1_rodata_29FC; /* {0, 0, 0} */

/* Every source file of the minigame includes a header whose globals are initialized at startup (one copy
 * per file, run from .ctors): a time limit, an angle and three position tables. */
extern s32 lbl_1_bss_18;
extern f32 lbl_1_bss_1C;
extern Vec lbl_1_data_280[4];
extern Vec lbl_1_data_2B0[8];
extern Vec lbl_1_data_310[17];
extern s32 lbl_1_bss_28;
extern f32 lbl_1_bss_2C;
extern Vec lbl_1_data_4F0[4];
extern Vec lbl_1_data_520[8];
extern Vec lbl_1_data_580[17];
extern s32 lbl_1_bss_58;
extern f32 lbl_1_bss_5C;
extern Vec lbl_1_data_7F0[4];
extern Vec lbl_1_data_820[8];
extern Vec lbl_1_data_880[17];
extern s32 lbl_1_bss_60;
extern f32 lbl_1_bss_64;
extern Vec lbl_1_data_9F0[4];
extern Vec lbl_1_data_A20[8];
extern Vec lbl_1_data_A80[17];
extern s32 lbl_1_bss_78;
extern f32 lbl_1_bss_7C;
extern Vec lbl_1_data_B80[4];
extern Vec lbl_1_data_BB0[8];
extern Vec lbl_1_data_C10[17];
extern s32 lbl_1_bss_A0;
extern f32 lbl_1_bss_A4;
extern Vec lbl_1_data_1158[4];
extern Vec lbl_1_data_1188[8];
extern Vec lbl_1_data_11E8[17];
extern s32 lbl_1_bss_A8;
extern f32 lbl_1_bss_AC;
extern Vec lbl_1_data_1318[4];
extern Vec lbl_1_data_1348[8];
extern Vec lbl_1_data_13A8[17];
extern s32 lbl_1_bss_B0;
extern f32 lbl_1_bss_B4;
extern Vec lbl_1_data_14C8[4];
extern Vec lbl_1_data_14F8[8];
extern Vec lbl_1_data_1558[17];

#define M709_HEADER_INIT(timeMax, angle, startPos, doorPos, pathPos) \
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

#define M709_HEADER_SINIT(name, timeMax, angle, startPos, doorPos, pathPos) \
    void name(void) \
    M709_HEADER_INIT(timeMax, angle, startPos, doorPos, pathPos)

/* ----- Player controllers (0x0-0x2158): human pad controller and COM maze runner ----- */

/* std::list node / list (count, then the sentinel node). */
typedef struct M709ListNode_s {
    /* 0x0 */ struct M709ListNode_s *prev;
    /* 0x4 */ struct M709ListNode_s *next;
} M709LISTNODE;

typedef struct M709List_s {
    /* 0x0 */ s32 count;
    /* 0x4 */ M709LISTNODE head;
} M709LIST;

/* One room of a player's maze (0x38 bytes). Doors 0-3 lead to other rooms (NULL = closed). */
typedef struct M709RoomDoor_s {
    /* 0x0 */ struct M709Room_s *dest;
    /* 0x4 */ s32 unk4;
} M709ROOMDOOR;

typedef struct M709Room_s {
    /* 0x00 */ s32 index;
    /* 0x04 */ s32 hintGood; /* door the COM is told is right (-1: none) */
    /* 0x08 */ s32 hintBad; /* door the COM may wrongly take (-1: none) */
    /* 0x0C */ Vec pos;
    /* 0x18 */ M709ROOMDOOR door[4];
} M709ROOM;

/* Runner record of one player in the game state (0x3C bytes). */
typedef struct M709Runner_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec roomPos; /* centre of the room the player stands in */
    /* 0x18 */ M709ROOM *room;
    /* 0x1C */ M709ROOM *prev;
    /* 0x20 */ s32 roomNo;
    /* 0x24 */ s32 prevNo;
    /* 0x28 */ s32 door; /* door last taken */
    /* 0x2C */ s32 unk2C;
    /* 0x30 */ s32 unk30;
    /* 0x34 */ s32 sentBack; /* set when a wrong door threw the player back */
    /* 0x38 */ u8 unk38;
    /* 0x39 */ u8 goal;
    /* 0x3A */ u8 pad3A[2];
} M709RUNNER;

#define M709_ROOMS 45

/* Item placed in a player's maze (0x1C bytes): type 1 sits at a door (doorPos), type 2 on a path. */
typedef struct M709Item_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 radius;
    /* 0x10 */ s32 type;
    /* 0x14 */ s32 slot; /* doorPos index (type 1) or -1 */
    /* 0x18 */ u8 taken;
    /* 0x19 */ u8 pad19[3];
} M709ITEM;

/* Game state (bss_8, 0x5858 bytes, built by fn_1_87F4). */
typedef struct M709Maze_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ M709INTVEC players;
    /* 0x01C */ M709RUNNER runner[4];
    /* 0x10C */ s32 unk10C; /* 99 */
    /* 0x110 */ s32 unk110;
    /* 0x114 */ s32 frame; /* frames since the start */
    /* 0x118 */ u8 unk118;
    /* 0x119 */ u8 pad119[3];
    /* 0x11C */ M709ROOM rooms[4][M709_ROOMS];
    /* 0x287C */ M709ROOM rooms2[4][M709_ROOMS]; /* copy made after the door graph is built */
    /* 0x4FDC */ M709ITEM items[4][12];
    /* 0x551C */ u8 flags[4][16];
    /* 0x555C */ u8 doorUsed[4][8]; /* doorPos slots holding an item */
    /* 0x557C */ s32 kind[4][M709_ROOMS];
    /* 0x584C */ M709DELEGATE cb;
} M709MAZE;

extern M709MAZE *lbl_1_bss_8;

/* Stick and buttons read by the player each frame (written by the controller update). */
typedef struct M709PadIn_s {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 len;
    /* 0x0C */ u32 btnDown;
    /* 0x10 */ u32 btn;
} M709PADIN;

/* Owner of a controller (the player object). */
typedef struct M709CtrlOwner_s {
    /* 0x00 */ u8 pad0[0x1C];
    /* 0x1C */ s32 playerNo;
    /* 0x20 */ u8 pad20[0x44];
    /* 0x64 */ MGPLAYER *player;
} M709CTRLOWNER;

struct M709PCtrl_s;

typedef struct M709PCtrlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct M709PCtrl_s *(*dtor)(struct M709PCtrl_s *ctrl, s16 del);
    /* 0x0C */ void (*update)(struct M709PCtrl_s *ctrl, M709PADIN *in);
    /* 0x10 */ void (*nop)(struct M709PCtrl_s *ctrl);
} M709PCTRLVTBL;

/* Controller base (0x48 bytes). */
typedef struct M709PCtrl_s {
    /* 0x00 */ M709PCTRLVTBL *vtbl;
    /* 0x04 */ M709PADIN in;
    /* 0x18 */ u8 pad18[4];
    /* 0x1C */ MGPLAYER *player; /* COM: pad of this MgPlayer is driven by the virtual pad */
    /* 0x20 */ M709CTRLOWNER *owner;
    /* 0x24 */ M709VPAD vpad;
} M709PCTRL;

/* Human controller (0x4C bytes): copies the real pad. */
typedef struct M709HumanCtrl_s {
    /* 0x00 */ M709PCTRL base;
    /* 0x48 */ s32 padNo;
} M709HUMANCTRL;

/* COM controller (0xC8 bytes): walks the maze room by room; the state is the delegate at +0xBC. */
typedef struct M709ComCtrl_s {
    /* 0x00 */ M709PCTRL base;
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
    /* 0x84 */ M709LIST list;
    /* 0x90 */ Vec ofs;
    /* 0x9C */ u8 pad9C[0xA8 - 0x9C];
    /* 0xA8 */ s32 unkA8[5];
    /* 0xBC */ M709DELEGATE cb;
} M709COMCTRL;

/* Player object (size 0xBC, vtable data_10DC, built by fn_1_114D0): the MgPlayer actor, its controller,
 * motions and the item model held in the hand. State delegate at +0xB0. */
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

extern M709PCTRLVTBL lbl_1_data_26C; /* controller base */
extern M709PCTRLVTBL lbl_1_data_258; /* human controller */
extern u8 lbl_1_data_230[]; /* COM controller, listener part at +0x14 */
extern f32 lbl_1_data_15C[4];
extern f32 lbl_1_data_16C[4];
extern char lbl_1_data_188[];
extern M709DELEGATE lbl_1_data_17C;
extern M709DELEGATE lbl_1_data_1A8;
extern M709DELEGATE lbl_1_data_1B4;
extern M709DELEGATE lbl_1_data_1C0;
extern M709DELEGATE lbl_1_data_1CC;
extern M709DELEGATE lbl_1_data_1D8;
extern M709DELEGATE lbl_1_data_1E4;
extern M709DELEGATE lbl_1_data_1F0;
extern M709DELEGATE lbl_1_data_1FC;
extern s32 lbl_1_rodata_23C[4][2]; /* skill by level: {rooms >= 20, rooms < 20} */
extern s32 lbl_1_rodata_25C[4]; /* seconds before the COM hurries, by level */
extern const Vec lbl_1_rodata_298;
extern const Vec lbl_1_rodata_1D5C;
extern s32 lbl_1_bss_0;
extern f32 lbl_1_bss_4;
extern Vec lbl_1_data_0[4];
extern Vec lbl_1_data_30[8];
extern Vec lbl_1_data_90[17];

inline s16 M709_MdlGet(M709MODELREC *rec)
{
    M709MODELREC *self = rec;

    return (s16)(s32)self->model;
}

static inline M709MAZE *MazeGet1(void)
{
    return lbl_1_bss_8;
}

/* The maze singleton as the original reaches it: an instance getter behind a typed getter (two temps). */
static inline void *M709_MazeInst(void)
{
    return lbl_1_bss_8;
}

static inline M709MAZE *M709_Maze(void)
{
    return (M709MAZE *)M709_MazeInst();
}

extern M709DELEGATE lbl_1_data_3DC;
extern Vec lbl_1_data_3E8; /* scratch velocity of fn_1_2608 */
extern M709DELEGATE lbl_1_data_3F4;
extern M709DELEGATE lbl_1_data_400;
extern M709DELEGATE lbl_1_data_40C;
extern M709DELEGATE lbl_1_data_418;
extern const GXColor lbl_1_rodata_604[4];
extern const GXColor lbl_1_rodata_62C[3];
extern const GXColor lbl_1_rodata_640[4];
extern GXColor lbl_1_rodata_660[5][2]; /* ring colour, ray colour */

/* Body of the particle base constructor fn_1_2158. */
#define M709_PARTICLE_INIT(base, anim, pos, maxCnt) \
    do { \
        s32 baseId; \
        fn_1_28E4C((base), 10); \
        (base)->vtbl = lbl_1_data_49C; \
        (base)->done = 0; \
        baseId = Hu3DParticleCreate((anim), (s16)(maxCnt)); \
        (base)->particle = M709_PARTICLE(baseId); \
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
#define M709_RANDSYM(r) fn_1_307CC(-(r), (r))

/* Deletes a particle object through its virtual destructor. */
#define M709_PDELETE(obj) \
    do { \
        void *self = (obj); \
        if (self != 0) { \
            self = M709_PVTBL(self)->dtor(self, 1); \
        } \
    } while (0)

#pragma cplusplus on
/* C++ view of a particle object (M709PARTICLE): vtable at +0x8. */
class M709ParticleV {
public:
    void *link[2];
    virtual ~M709ParticleV() = 0;
    virtual void unk0C() = 0;
    virtual void respawn(HU3D_PARTICLE_DATA *data) = 0;
    virtual void updateParticles(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx) = 0;
};
#pragma cplusplus reset

extern const s32 lbl_1_rodata_730[6]; /* data numbers of the effect sprite animations */

extern const s32 lbl_1_rodata_A18[4]; /* camera bit of each player's viewport */

/* Globals of the game source file's own header (set by fn_1_7F34). */
extern s32 lbl_1_bss_40; /* 120 */
extern s32 lbl_1_bss_44; /* 210 */
extern s32 lbl_1_bss_48; /* frames to wait after the result is shown */
extern s32 lbl_1_bss_4C;
extern f32 lbl_1_bss_50;
extern Vec lbl_1_data_650[4];
extern Vec lbl_1_data_680[8];
extern Vec lbl_1_data_6E0[17];

extern u8 lbl_1_data_988[]; /* maze state vtable */
extern M709DELEGATE lbl_1_data_94C;
#define M709_OFFSETOF(type, field) ((u32)&((type *)0)->field)

/* Data number of a file in the minigame's data directory. */
#define M709_DATANUM(n) (0x580000 | (n))

/* Owning model pointer (C++ auto_ptr): fn_1_10B50 clears it, fn_1_C6A4 deletes the model. */
#define M709_MDLPTR_DEL(p) \
    do { \
        M709MODELREC *del_ = (p); \
        if (del_ != 0) { \
            if (del_ != 0) { \
                fn_1_2CF80(del_, -1); \
            } \
            OpDelete(del_); \
        } \
    } while (0)

#define M709_MDLPTR_SET(field, val) \
    do { \
        M709MODELREC *val_ = (val); \
        if ((field) != val_) { \
            M709_MDLPTR_DEL(field); \
            (field) = val_; \
        } \
    } while (0)

/* Releases a model record field (the M709_MDLPTR_SET of NULL). */
#define M709_MDLPTR_CLEAR(field)     do {         if ((field) != NULL) {             M709_MDLPTR_DEL(field);             (field) = NULL;         }     } while (0)

/* Loads model file n of the data directory into a new model record. */
#define M709_MDL_LOAD(var, n) \
    do { \
        M709MODELREC *mdl_ = OpNew(sizeof(M709MODELREC)); \
        if (mdl_ != 0) { \
            mdl_ = fn_1_2CB1C(mdl_, M709_DATANUM(n)); \
        } \
        (var) = mdl_; \
    } while (0)

/* One player's lane: six door markers. */
typedef struct M709Lane_s {
    /* 0x00 */ M709MODELREC *mdl[6];
    /* 0x18 */ Vec pos[6];
    /* 0x60 */ u8 flag[6];
    /* 0x66 */ u8 pad66[2];
} M709LANE;

/* Stage singleton (bss_38, size 0x4E4): field models, the four runner models, lanes and the glitter
 * particle. */
typedef struct M709Stage_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ void *vtbl10;
    /* 0x014 */ M709MODELREC *runner[4];
    /* 0x024 */ M709MODELREC *mdl24[4];
    /* 0x034 */ M709MODELREC *mdl34[4];
    /* 0x044 */ M709MODELREC *mdl44[4];
    /* 0x054 */ M709MODELREC *mdl54[4];
    /* 0x064 */ M709MODELREC *mdlB[3][4];
    /* 0x094 */ struct M709Xform_s *doorNode[4][16]; /* door1_L .. door8_R of each player's door model */
    /* 0x194 */ struct M709Xform_s *goalNode[4][2]; /* goal_door_L / goal_door_R */
    /* 0x1B4 */ s32 unk1B4[4];
    /* 0x1C4 */ s32 unk1C4;
    /* 0x1C8 */ s32 doorAngle[4][16]; /* closed angle of each door leaf */
    /* 0x2C8 */ u8 doorOpen[4][16];
    /* 0x308 */ u8 laneFlag[4];
    /* 0x30C */ u8 unk30C[4];
    /* 0x310 */ M709LANE lane[4];
    /* 0x4B0 */ s16 glitterMdl;
    /* 0x4B2 */ u8 pad4B2[2];
    /* 0x4B4 */ ANIMDATA *glitterAnim;
    /* 0x4B8 */ HU3D_PARTICLE *glitter;
    /* 0x4BC */ f32 unk4BC;
    /* 0x4C0 */ s32 unk4C0;
    /* 0x4C4 */ M709DELEGATE cb;
    /* 0x4D0 */ M709MODELREC *field;
    /* 0x4D4 */ M709MODELREC *mdl4D4;
    /* 0x4D8 */ M709MODELREC *mdl4D8;
    /* 0x4DC */ M709MODELREC *mdl4DC;
    /* 0x4E0 */ M709MODELREC *mdl4E0;
} M709STAGE;

/* Transform of a model object (fn_1_2D5F4 returns it): rotation at +0x28. */
typedef struct M709Xform_s {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ Vec rot;
} M709XFORM;

/* Glow billboards (size 0x134, vtables data_E1C/data_DF8): twelve sprites drawn by a model hook. */
#pragma cplusplus on
typedef struct M709Glow_s {
    M709Glow_s();
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ M709HOOK hook;
    /* 0x018 */ Vec pos[12];
    /* 0x0A8 */ GXColor color[12];
    /* 0x0D8 */ f32 size[12]; /* half width, pulses around 75 */
    /* 0x108 */ f32 unk108;
    /* 0x10C */ u8 pad10C[0x130 - 0x10C];
    /* 0x130 */ ANIMDATA *anim;
} M709GLOW;
#pragma cplusplus reset

#define StageGet() (lbl_1_bss_38)

extern u8 lbl_1_data_E3C[]; /* stage vtable */
extern u8 lbl_1_data_DF8[]; /* glow vtable */
extern M709DELEGATE lbl_1_data_CDC;
extern const u32 lbl_1_rodata_1538[4]; /* camera bit of each player */
extern const Vec lbl_1_rodata_17B4[12]; /* glitter positions */
extern const GXColor lbl_1_rodata_196C;

/* Lighting singleton (bss_10, size 0xB4): one spot light over each player's view, the shadow and a
 * local light on the field model. The shadow darkens briefly (flash states 1-4) on an event. */
typedef struct M709Light_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ void *vtbl10;
    /* 0x14 */ M709DELEGATE cb;
    /* 0x20 */ s16 glight[4];
    /* 0x28 */ s16 llightSpot;
    /* 0x2A */ s16 llight;
    /* 0x2C */ Vec pos[4];
    /* 0x5C */ Vec dir[4];
    /* 0x8C */ u8 pad8C[0xC];
    /* 0x98 */ GXColor color[4];
    /* 0xA8 */ s32 state;
    /* 0xAC */ f32 shadowLevel;
    /* 0xB0 */ s32 timer;
} M709LIGHT;

extern M709DELEGATE lbl_1_data_B4C;
extern const Vec lbl_1_rodata_1404;
extern const Vec lbl_1_rodata_1410;
extern const Vec lbl_1_rodata_141C;
extern const Vec lbl_1_rodata_1428;
extern const GXColor lbl_1_rodata_1434;
extern const GXColor lbl_1_rodata_1438;
extern const Vec lbl_1_rodata_146C;
extern const Vec lbl_1_rodata_14AC;
extern const u32 lbl_1_rodata_11A8[]; /* shadow bit of each player */

/* Counts a timer down; true on the frame it reaches zero. */
#define M709_TIMER_TICK(done, t) \
    do { \
        (done) = 0; \
        if ((t) > 0) { \
            if (--(t) == 0) { \
                (done) = 1; \
            } \
        } \
    } while (0)


extern const Vec lbl_1_rodata_D40[M709_ROOMS]; /* room centres */
extern const s32 lbl_1_rodata_104C[M709_ROOMS]; /* room kind */
extern const s32 lbl_1_rodata_F8C[12]; /* item type, layout 0 */
extern const s32 lbl_1_rodata_FBC[12]; /* item type, layout 1 */
extern const s32 lbl_1_rodata_FEC[12]; /* item position index, layout 0 */
extern const s32 lbl_1_rodata_101C[12]; /* item position index, layout 1 */

extern M709DELEGATE lbl_1_data_CE8;
extern M709DELEGATE lbl_1_data_D74;

extern M709DELEGATE lbl_1_data_D98;
extern M709DELEGATE lbl_1_data_DA4;
extern M709DELEGATE lbl_1_data_DB0;
extern M709DELEGATE lbl_1_data_DBC;
extern M709DELEGATE lbl_1_data_DC8;

static inline M709LIGHT *LightGet(void)
{
    return lbl_1_bss_10;
}

extern u8 lbl_1_data_10DC[]; /* player vtable (listener vtable at +0x10) */
extern Vec lbl_1_data_FF4; /* start position (z set by the sinit) */
extern Vec lbl_1_data_1000; /* walk-in target */
extern M709DELEGATE lbl_1_data_100C;
extern M709DELEGATE lbl_1_data_1018;
extern M709DELEGATE lbl_1_data_1024;
extern M709DELEGATE lbl_1_data_1030;
extern M709DELEGATE lbl_1_data_103C;
extern M709DELEGATE lbl_1_data_1048;
extern M709DELEGATE lbl_1_data_1054;
extern M709DELEGATE lbl_1_data_1060;
extern M709DELEGATE lbl_1_data_106C;
extern M709DELEGATE lbl_1_data_1078;
extern M709DELEGATE lbl_1_data_1084;
extern M709DELEGATE lbl_1_data_1090;
extern M709DELEGATE lbl_1_data_109C;
extern M709DELEGATE lbl_1_data_10A8;
extern const u32 lbl_1_rodata_19F8[4]; /* camera bit of each player's viewport */
extern const s32 lbl_1_rodata_1C64[4]; /* door trap sound of each player */
extern const Vec lbl_1_rodata_1C74[5]; /* podium spots */
extern const s32 lbl_1_rodata_1CB0[4][4]; /* podium spot of the n-th winner, by winner count */
extern s32 lbl_1_bss_80;
extern f32 lbl_1_bss_84;
extern s32 lbl_1_bss_88;
extern s32 lbl_1_bss_8C;
extern s32 lbl_1_bss_90;
extern s32 lbl_1_bss_94; /* winners placed on the podium */
extern s32 lbl_1_bss_98; /* losers placed in the line */
extern Vec lbl_1_data_E60[4];
extern Vec lbl_1_data_E90[8];
extern Vec lbl_1_data_EF0[17];

#define M709_ABS(x) ((x) < 0.0f ? -(x) : (x))

/* Split-screen camera object (0xE4 bytes, vtable data_12F0, built by fn_1_1568C): four player cameras. */
typedef struct M709Camera_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ void *vtbl10; /* event listener */
    /* 0x14 */ M709LOOKEX look;
    /* 0x3C */ M709LOOK views[4];
    /* 0xCC */ s32 unkCC;
    /* 0xD0 */ s32 model;
    /* 0xD4 */ u8 padD4[4];
    /* 0xD8 */ M709DELEGATE cb;
} M709CAMERA;

extern u8 lbl_1_data_12F0[];
extern M709DELEGATE lbl_1_data_12B4;
extern M709DELEGATE lbl_1_data_12C0;
extern M709DELEGATE lbl_1_data_12CC;
extern M709DELEGATE lbl_1_data_12D8;
extern M709DELEGATE lbl_1_data_12E4;
extern const u32 lbl_1_rodata_1F40[4]; /* camera bit of each player's viewport */
extern const M709POSE lbl_1_rodata_219C; /* result camera pose */

/* Model with a cache of joint motions loaded from the data directory (0x10 bytes). */
typedef struct M709MdlMot_s {
    /* 0x00 */ M709MODELREC m;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ M709VEC motions; /* M709MOTENT */
} M709MDLMOT;

extern M709DELEGATE lbl_1_data_148C;
extern M709DELEGATE lbl_1_data_1498;

/* Trap marker shown over a player's maze when he steps on a floor trap (0x48 bytes, built by fn_1_17520). */
typedef struct M709TrapMark_s {
    /* 0x00 */ M709MDLMOT base;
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
    /* 0x3C */ M709DELEGATE cb;
} M709TRAPMARK;

/* Owner of the four trap markers (bss_30, 0x20 bytes, vtable data_16A8). */
typedef struct M709TrapMarks_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ M709TRAPMARK *marks[4]; /* owned */
} M709TRAPMARKS;

extern const M709DELEGATE lbl_1_rodata_29A0; /* empty delegate */
extern const u32 lbl_1_rodata_27D4[3]; /* marker motions */
extern const u32 lbl_1_rodata_2558[4]; /* camera bit of each player's viewport */
extern const s32 lbl_1_rodata_27B4[4]; /* trap sound of each player */
extern const f32 lbl_1_rodata_2850[5]; /* angles the marker snaps to */
extern u8 lbl_1_data_16A8[];
extern M709DELEGATE lbl_1_data_1624;
extern M709DELEGATE lbl_1_data_1630;
extern M709DELEGATE lbl_1_data_163C;
extern M709DELEGATE lbl_1_data_1648;
extern M709DELEGATE lbl_1_data_1654;
extern M709DELEGATE lbl_1_data_1660;
extern M709DELEGATE lbl_1_data_166C;
extern M709DELEGATE lbl_1_data_1678;
extern M709DELEGATE lbl_1_data_1684;
extern M709DELEGATE lbl_1_data_1690;
extern M709DELEGATE lbl_1_data_169C;

/* ===== Prototypes (address order) ===== */
void fn_1_0(M709PCTRL *thisP);
M709HUMANCTRL *fn_1_70(M709HUMANCTRL *thisP, M709CTRLOWNER *owner);
void fn_1_10C(M709HUMANCTRL *thisP, M709PADIN *out);
M709COMCTRL *fn_1_370(M709COMCTRL *thisP, M709CTRLOWNER *owner, s32 player, s32 level);
typedef struct M753ListNode_s {
    /* 0x0 */ struct M753ListNode_s *prev;
    /* 0x4 */ struct M753ListNode_s *next;
} M753LISTNODE;

typedef struct M753List_s {
    /* 0x0 */ s32 count;
    /* 0x4 */ M753LISTNODE head;
} M753LIST;

void * fn_1_5CC(M753LIST *thisP, s16 del);
void *fn_1_664(M709LIST *thisP, s16 del);
void fn_1_6F4(M709COMCTRL *thisP, M709PADIN *in);
void fn_1_764(M709COMCTRL *thisP);
void fn_1_790(register M709COMCTRL *thisP);
void fn_1_840(M709COMCTRL *thisP);
void fn_1_844(M709COMCTRL *thisP);
void fn_1_8F4(M709COMCTRL *thisP);
void fn_1_D10(M709COMCTRL *thisP);
void fn_1_FF8(M709COMCTRL *thisP);
void fn_1_FFC(M709COMCTRL *thisP);
void fn_1_116C(M709COMCTRL *thisP, M709MSG *msg);
s32 fn_1_11F8(M709COMCTRL *thisP, s32 roomNo);
void fn_1_12C8(M709COMCTRL *thisP);
void fn_1_13B4(M709COMCTRL *thisP);
M709COMCTRL *fn_1_1458(M709COMCTRL *thisP, s16 del);
M709PCTRL *fn_1_154C(M709PCTRL *thisP, s16 del);
void fn_1_15B0(M709PCTRL *thisP);
M709HUMANCTRL *fn_1_15B4(M709HUMANCTRL *thisP, s16 del);
void *fn_1_162C(M709LIST *thisP, s16 del);
void fn_1_16B4(M709LISTNODE **out, M709LIST *list, M709LISTNODE **first, M709LISTNODE **last);
void fn_1_1790(M709LIST *list);
void fn_1_17C4(void);
s32 fn_1_20B4(s32 frames);
s32 fn_1_2100(s32 minutes);
void fnToFrames(s32 sec);
s32 SecToFrames(s32 sec);
f64 SecToFramesF(f64 sec);
void fn_1_2148(void);
void fn_1_2150(void);
M709PARTICLE *fn_1_2158(M709PARTICLE *thisP, ANIMDATA *anim, Vec *pos, s32 maxCnt);
M709PARTICLE *fn_1_225C(M709PARTICLE *thisP, s16 del);
void fn_1_22D4(void);
void fn_1_22D8(void);
M709SPARK *fn_1_22DC(M709SPARK *thisP, ANIMDATA *anim, Vec *pos, s32 maxCnt, f32 scale, f32 speed, s32 fade);
M709RING *fn_1_257C(M709RING *thisP, s16 del);
void fn_1_2608(M709SPARK *thisP, HU3D_PARTICLE_DATA *data);
void fn_1_2B44(register M709SPARK *thisP);
void fn_1_2BCC(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
void fn_1_2C28(M709SPARK *thisP, HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
M709SPARK *fn_1_2D4C(M709SPARK *thisP, ANIMDATA *anim, Vec *pos, s32 maxCnt, f32 scale, f32 speed);
M709RING *fn_1_2FE0(M709RING *thisP, s16 del);
void fn_1_306C(M709SPARK *thisP, HU3D_PARTICLE_DATA *data);
void fn_1_35E4(register M709SPARK *thisP);
void fn_1_3674(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
void fn_1_36D0(M709SPARK *thisP, HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
M709SPARK *fn_1_37CC(M709SPARK *thisP, ANIMDATA *anim, Vec *pos, s32 maxCnt, f32 scale, f32 speed, s32 fade);
M709RING *fn_1_3A6C(M709RING *thisP, s16 del);
void fn_1_3AF8(M709SPARK *thisP, HU3D_PARTICLE_DATA *data);
void fn_1_40BC(register M709SPARK *thisP);
void fn_1_4144(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
void fn_1_41A0(M709SPARK *thisP, HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
M709SPARK *fn_1_4290(M709SPARK *thisP, ANIMDATA *anim, Vec *pos, s32 maxCnt, f32 scale);
M709BURST *fn_1_4508(M709BURST *thisP, s16 del);
void fn_1_4594(M709SPARK *thisP, HU3D_PARTICLE_DATA *data);
void fn_1_473C(register M709SPARK *thisP);
void fn_1_47C4(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
void fn_1_4820(M709SPARK *thisP, HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
M709CIRCLE *fn_1_4958(M709CIRCLE *thisP, ANIMDATA *anim, Vec *pos, s32 maxCnt, s32 layer, s32 unk7C, f32 duration, s32 color);
void fn_1_4C58(M709CIRCLE *thisP, HU3D_PARTICLE_DATA *data, s16 model, s32 n, s32 color);
M709RING *fn_1_4FCC(M709RING *thisP, s16 del);
void fn_1_5058(register M709CIRCLE *thisP);
void fn_1_5128(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
void fn_1_5184(M709CIRCLE *thisP, HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
void fn_1_5230(M709CIRCLE *thisP, HU3D_PARTICLE_DATA *data);
void fn_1_53B4(M709CIRCLE *thisP, HU3D_PARTICLE_DATA *data);
void fn_1_55F4(void);
void fn_1_55F8(void);
void fn_1_55FC(void);
void fn_1_5600(void);
ANIMDATA *fn_1_5E70(s32 dataNum);
M709INTVEC *fn_1_5EBC(M709INTVEC *thisP);
M709INTVEC *fn_1_5F98(M709INTVEC *thisP, s16 del);
M709INTVEC *fn_1_602C(M709INTVEC *thisP, s16 del);
M709INTVEC *fn_1_60B8(M709INTVEC *thisP, s16 del);
void fn_1_616C(M709INTVEC *mgr, Vec *pos, s32 maxCnt, f32 scale, f32 speed, s32 fade);
void fn_1_6208(M709INTVEC *mgr, Vec *pos, s32 maxCnt, f32 scale, f32 speed);
void fn_1_62A0(M709INTVEC *mgr, Vec *pos, s32 maxCnt, f32 scale, f32 speed, s32 fade);
void fn_1_633C(M709INTVEC *mgr, Vec *pos, s32 maxCnt, f32 scale);
void fn_1_63CC(M709INTVEC *mgr, Vec *pos, s32 maxCnt, s32 layer, s32 unk7C, f32 duration, s32 color);
M709INTVEC *fn_1_6474(M709INTVEC *thisP, s16 del);
void VecInsert(M709INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val);
M709INTVEC *fn_1_68B0(M709INTVEC *thisP, s16 del);
ANIMDATA *fn_1_690C(s32 dataNum);
M709GAMEDATA *fn_1_6950(M709GAMEDATA *thisP);
M709INTVEC *fn_1_69C8(M709INTVEC *thisP, s16 del);
M709INTVEC *fn_1_6A5C(M709INTVEC *thisP, s16 del);
M709INTVEC *fn_1_6AE8(M709INTVEC *thisP, s16 del);
M709INTVEC *fn_1_6B7C(M709INTVEC *thisP, s16 del);
M709GAMEDATA *fn_1_6C08(M709GAMEDATA *thisP, s16 del);
void fn_1_6CF0(void *data);
void fn_1_6D34(void *data);
void fn_1_6D78(void *data);
void fn_1_6DDC(void *data);
void Game_InitE(void *data);
void fn_1_6E64(void *data);
M709GAMEDATA *fn_1_6EA8(M709GAMEDATA *thisP, s16 del);
void fn_1_6F04(void);
M709GAME *fn_1_7774(M709GAME *thisP);
M709GAME *fn_1_7894(M709GAME *thisP, s16 del);
void fn_1_797C(M709GAME *game);
void fn_1_7A24(M709GAME *thisP);
u8 fn_1_7DC4(M709GAME *game);
void fn_1_7E90(void);
void fn_1_7E94(void *thisP, M709MSG *msg);
u8 **fn_1_7EA8(u8 **thisP, s16 del);
void fn_1_7F34(void);
void fn_1_87D4(void);
void fn_1_87DC(void);
void fn_1_87E4(void);
void fn_1_87EC(void);
M709MAZE *fn_1_87F4(M709MAZE *thisP);
M709INTVEC *fn_1_88FC(M709INTVEC *thisP, s16 del);
M709INTVEC *fn_1_8990(M709INTVEC *thisP, s16 del);
M709MAZE *fn_1_8A1C(M709MAZE *thisP, s16 del);
void fn_1_8AF8(M709MAZE *thisP);
void fn_1_8B34(M709MAZE *thisP);
M709INTVEC *fn_1_8CC8(M709INTVEC *thisP, s16 del);
M709INTVEC *fn_1_8D5C(M709INTVEC *thisP, s16 del);
void fn_1_8DE8(M709MAZE *thisP);
M709PLAYER *fn_1_9230(M709MAZE *thisP, u32 i);
void fn_1_9274(void);
void fn_1_9278(void);
void fn_1_927C(void);
void fn_1_9280(M709MAZE *thisP);
void fn_1_A444(M709MAZE *thisP);
void fn_1_A9B8(M709MAZE *thisP, s32 p, s32 item, s32 layout);
s32 *fn_1_AFFC(M709INTVEC *thisP, u32 idx);
void fn_1_B074(void);
void *fn_1_B8E4(void *thisP, s16 del);
M709LIGHT *fn_1_B940(M709LIGHT *thisP);
struct M709Light_s *fn_1_BE60(struct M709Light_s *thisP, s16 del);
void fn_1_BEFC(M709LIGHT *thisP, u8 lower, s32 i, Vec pos);
void fn_1_C0D8(M709LIGHT *thisP, s32 player, s16 model);
void fn_1_C1A4(register M709LIGHT *thisP);
void fn_1_C1F4(M709LIGHT *thisP);
void fn_1_C404(void);
void fn_1_C408(void);
void fn_1_C40C(M709LIGHT *thisP, M709MSG *msg);
void fn_1_C48C(M709LIGHT *thisP, s32 player, Vec *pos);
M709TIMER *fn_1_C648(M709TIMER *thisP, s16 del);
M709MODELREC **fn_1_C6A4(M709MODELREC **thisP, s16 del);
M709MODELREC **fn_1_C720(M709MODELREC **out, M709STAGE *stage, s32 i);
f32 SecToFramesF32(f32 sec);
void fn_1_C790(void);
void fn_1_D000(void);
void fn_1_D008(void);
void ObjectSetup(void);
void fn_1_D068(void);
ANIMDATA *fn_1_D0E8(s32 dataNum);
M709STAGE *fn_1_D12C(M709STAGE *thisP);
M709LANE *fn_1_E2D4(M709LANE *thisP, s16 del);
M709LANE *fn_1_E338(M709LANE *thisP);
void fn_1_E384(s32 *p);
M709STAGE *fn_1_E390(M709STAGE *thisP, s16 del);
void fn_1_E5E0(register M709STAGE *thisP);
void fn_1_E6F8(void);
void fn_1_E6FC(M709STAGE *thisP);
void fn_1_E81C(M709STAGE *thisP);
void fn_1_F648(M709STAGE *thisP);
void fn_1_F6E8(M709STAGE *thisP);
void fn_1_F730(M709STAGE *thisP, s32 p, s32 d);
void fn_1_F7F0(M709STAGE *thisP, M709MSG *msg);
void fn_1_FAD0(M709STAGE *thisP, s32 i);
void fn_1_FB60(M709STAGE *thisP);
void fn_1_FC98(M709STAGE *thisP);
void fn_1_FDB4(M709STAGE *thisP);
void fn_1_102DC(M709STAGE *thisP, M709MODELREC *mdl);
M709GLOW *fn_1_10328(M709GLOW *thisP);
M709SPOT *fn_1_104F8(M709SPOT *thisP, s16 del);
void fn_1_1059C(M709GLOW *thisP);
void fn_1_10668(M709GLOW *thisP, Mtx mtx);
void fn_1_10B50(s32 *p);
M709MODELSET *fn_1_10B5C(M709MODELSET *thisP, s16 del);
M709MARK *fn_1_10BB8(M709MARK *thisP, s16 del);
void fn_1_10C38(void);
void fn_1_114A8(void);
void fn_1_114B0(void);
void fn_1_114B8(void);
void fn_1_114C0(void);
void fn_1_114C8(void);
M709PLAYER *fn_1_114D0(M709PLAYER *thisP, s32 i);
M709PLAYER *fn_1_11B84(M709PLAYER *thisP, s16 del);
M709PCTRL *fn_1_11CC4(M709PLAYER *owner, s32 i);
int fn_1_11D90(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b);
void fn_1_11E04(M709PLAYER *thisP);
void fn_1_11E64(void);
void fn_1_11E68(M709PLAYER *thisP);
void fn_1_12464(M709PLAYER *thisP);
void fn_1_124FC(M709PLAYER *thisP);
void fn_1_128A0(M709PLAYER *thisP);
void fn_1_12C94(M709PLAYER *thisP);
void fn_1_12DE0(M709PLAYER *thisP);
void fn_1_13554(register M709PLAYER *thisP);
void fn_1_136D8(M709PLAYER *thisP);
void fn_1_138C4(M709PLAYER *thisP, u32 mot, u8 force, u8 loop, f32 blend);
void fn_1_139B0(M709PLAYER *thisP, u32 dataNum);
void fn_1_13A24(M709PLAYER *thisP);
void fn_1_13F50(M709PLAYER *thisP);
void fn_1_14048(M709PLAYER *thisP, M709MSG *msg);
M709INTVEC *fn_1_146E4(M709INTVEC *thisP, s16 del);
M709INTVEC *fn_1_14778(M709INTVEC *thisP, s16 del);
M709CTRLHOLDER *fn_1_14804(M709CTRLHOLDER *thisP, s16 del);
M709INTVEC *fn_1_14880(M709INTVEC *thisP, s16 del);
u16 *fn_1_14904(M709S16VEC *thisP, u32 idx);
void fn_1_1497C(M709S16VEC *v, u16 *pos, u32 n, u16 *val);
void fn_1_14D2C(void);
void fn_1_15630(void);
void fn_1_15638(void);
ANIMDATA *fn_1_15640(s32 dataNum);
M709CAMERA *fn_1_1568C(M709CAMERA *thisP);
M709CAMERA *fn_1_1576C(M709CAMERA *thisP, s16 del);
void fn_1_157EC(register M709CAMERA *thisP);
void fn_1_15834(void);
void fn_1_15838(M709CAMERA *thisP);
void fn_1_158A4(void);
void fn_1_159B4(M709CAMERA *thisP);
void fn_1_15B5C(M709CAMERA *thisP);
void fn_1_15DB0(M709CAMERA *thisP, M709MSG *msg);
void fn_1_15F78(M709CAMERA *thisP);
void fn_1_15FAC(void);
void fn_1_1681C(void);
void fn_1_16824(void);
M709TIMER *fn_1_1682C(M709TIMER *thisP);
M709TIMER *fn_1_16944(M709TIMER *thisP, s16 del);
void fn_1_169E8(register M709TIMER *thisP);
void fn_1_16A30(M709TIMER *thisP);
u8 Timer_DoneCheck(M709TIMER *thisP);
void fn_1_16A9C(void);
void fn_1_16AA0(M709TIMER *thisP);
void fn_1_16B20(M709TIMER *thisP);
void fn_1_16B98(M709TIMER *thisP, M709MSG *msg);
M709TIMER *fn_1_16C44(M709TIMER *thisP, s16 del);
void fn_1_16CA0(void);
void fn_1_17510(void);
void fn_1_17518(void);
M709TRAPMARK *fn_1_17520(M709TRAPMARK *thisP, s32 dataNum, s32 playerNo);
void *fn_1_176D0(void *obj, s16 del);
void fn_1_17728(register M709TRAPMARK *thisP);
void fn_1_17770(void);
void fn_1_17774(M709TRAPMARK *thisP);
void fn_1_17874(M709TRAPMARK *thisP);
void fn_1_17908(M709TRAPMARK *thisP);
void fn_1_17A80(M709TRAPMARK *thisP);
void fn_1_17B3C(M709TRAPMARK *thisP);
void fn_1_17C9C(M709TRAPMARK *thisP);
void fn_1_17D0C(M709TRAPMARK *thisP);
void fn_1_17E00(M709TRAPMARK *thisP, u32 mot, u8 loop, f32 blend);
void fn_1_17E90(M709TRAPMARK *thisP, Vec *pos);
M709TRAPMARKS *fn_1_1824C(M709TRAPMARKS *thisP);
M709TRAPMARKS *fn_1_18524(M709TRAPMARKS *thisP, s16 del);
void fn_1_185B8(M709TRAPMARKS *thisP);
void fn_1_18650(M709TRAPMARKS *thisP, s32 p, Vec *pos);
f32 fn_1_186D4(Vec *d);
void fn_1_1872C(f32 *angle);
M709TRAPMARK **fn_1_18810(M709TRAPMARK **p, s16 del);
M709TRAPMARK **fn_1_18884(M709TRAPMARK **p);
void fn_1_188B0(struct M709TrapMark_s **p, struct M709TrapMark_s *mark);
void fn_1_188B8(void);
M709TIMER *fn_1_19128(M709TIMER *thisP, s16 del);
HU3D_CAMERA *fn_1_19184(u16 mask);
M709SNDVIEW *fn_1_191E8(u16 mask);
f32 fn_1_1924C(Vec *pos, Vec *out, HU3D_CAMERA *cam, M709SNDVIEW *view);
s32 fn_1_193A0(f32 dist);
s16 fn_1_19494(f32 *x, s32 *range);
s32 fn_1_19584(s32 id);
void fn_1_195AC(s32 id);
void fn_1_195D4(s32 lo, s32 hi, f32 far, f32 near);
void fn_1_19600(void);
void fn_1_19604(u16 mask, s32 lo, s32 hi, f32 aspect);
void fn_1_19664(s32 layout);
s32 fn_1_19A8C(u16 mask, Vec *pos);
s16 fn_1_19C10(u16 mask, Vec *pos);
void fn_1_19EA8(u16 mask, Vec *pos, s32 *vol, s32 *pan);
void fn_1_1A288(u16 mask, s32 id, Vec *pos);
void fn_1_1A548(u16 mask, s32 id, Vec *pos, u16 delay);
void fn_1_1A810(u16 mask, s32 id, Vec *pos);
void fn_1_1AC08(u16 mask, s32 id, Vec *pos, u16 delay);
s16 fn_1_1B008(u16 mask, s32 id, Vec *pos);
void fn_1_1B2D8(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_1B598(u16 mask, s32 id, Vec *pos);
void fn_1_1B738(u16 mask, s32 charNo, Vec *pos);
void fn_1_1B8D0(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_1BD1C(s32 id, s16 pitch);
void fn_1_1BD54(u16 mask);
void fn_1_1BE78(u16 mask, f32 aspect);
f32 fn_1_1BF44(f32 y0, f32 y1, f32 *a, f32 *b);
void fn_1_1C058(f32 *a, f32 *b, f32 total, f32 m);
void fn_1_1C1F4(u16 mask, s32 x0, s32 x1, s32 y0, s32 y1);
void fn_1_1C978(s32 mode);
void fn_1_1CA78(s32 on);
void fn_1_1CAB4(s32 on);
void fn_1_1CAF0(u16 mask);
void fn_1_1CB10(u16 mask);
void fn_1_1CB34(f32 v);
f32 fn_1_1CB44(f32 h, f32 w);
void fn_1_1CB6C(s32 *xs, s32 *ys, s32 nx, s32 ny);
void fn_1_1CC48(s32 v);
s32 fn_1_1CC58(void);
void fn_1_1CC68(s32 x);
void fn_1_1CCAC(s32 y);
void fn_1_1CCF0(s32 w, s32 h);
void fn_1_1CD28(s32 *xs, s32 nx);
void fn_1_1CD70(s32 *ys, s32 ny);
void fn_1_1CDB8(s32 *xs, s32 *ys, s32 nx, s32 ny);
void fn_1_1CF84(void);
SPRCACHE *fn_1_1D004(SPRCACHE *m, s16 del);
void fn_1_1D088(void);
ANIMDATA *fn_1_1D124(s32 id);
void fn_1_1D1E4(void);
void fn_1_1D264(void);
void fn_1_1D300(s32 *ids, s32 count);
ANIMDATA *fn_1_1D3F0(s32 id);
void fn_1_1D4CC(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
SPRCACHE *fn_1_1D614(SPRCACHE *m, s16 del);
SPRPAIR *fn_1_1D690(SPRCACHE *m, s32 *key);
SPRNODE *fn_1_1D7B8(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_1D8C4(SPRCACHE *m, SPRNODE *n);
void *fn_1_1DD24(SPRCACHE *m);
void *fn_1_1DD2C(void *a);
void fn_1_1DD30(SPRCACHE *m, u8 *cmp, u8 *cmp2);
SPRNODE *fn_1_1DD70(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void fn_1_1DED8(SPRNODE *x, SPRNODE *root);
void fn_1_1E318(SPRNODE *x, SPRNODE **root);
void fn_1_1E3E0(SPRNODE *x, SPRNODE **root);
SPRCACHE *fn_1_1E4A8(SPRCACHE *m, s16 del);
void fn_1_1E504(void *a);
void fn_1_1E508(void *a);
void fn_1_1E50C(void *alloc, void *p, s32 n);
void fn_1_1E534(void *alloc, void *p);
void *fn_1_1E538(s32 size);
void fn_1_1E5BC(void);
s32 fn_1_1E688(M709DELEGATE *m);
u8 fn_1_1E6B8(M709DELEGATE *a, M709DELEGATE *b);
void fn_1_1E6F4(void);
void fn_1_1E728(void);
#pragma cplusplus on
/* A bound member function call `(obj->*fn)()`. */
class M709PtmfObj {};
typedef void (M709PtmfObj::*M709PTMFN0)();
typedef void (M709PtmfObj::*M709PTMFN)(void *);
#pragma cplusplus reset
void __ptmf_scall(...);
void fn_1_1E784(void);
M709DELEGATE *fn_1_1E7AC(s32 adj, M709DELEGATE *src, M709DELEGATE *dst);
void *OpNew(u32 size);
void *fn_1_1E850(u32 size);
void OpDelete(void *ptr);
void fn_1_1E934(void *ptr);
void *fn_1_1E998(OPHEAP *h, HEAPBLK *blk, s32 size);
OPHEAP *fn_1_1EA2C(void *mem, s32 size);
void fn_1_1EA7C(OPHEAP *h, void *p);
void fn_1_1EB60(OPHEAP *h, HEAPBLK *blk);
void fn_1_1EBA4(OPHEAP *h, void *base0, s32 size);
void *fn_1_1EC1C(OPHEAP *h, u32 n);
HEAPBLK *fn_1_1EC84(OPHEAP *h, s32 size);
M709VPAD *fn_1_1ECDC(M709VPAD *o, u16 camBit, f32 v);
void *fn_1_1ED70(void *self, s16 del);
void fn_1_1EDBC(M709VPAD *o, f32 angle);
void fn_1_1EE24(M709VPAD *o, u32 btn);
void fn_1_1EE34(M709VPAD *o, u32 btn);
void fn_1_1EE44(M709VPAD *o);
void fn_1_1EE54(M709VPAD *o);
void fn_1_1EE64(M709VPAD *o);
void fn_1_1EE74(M709VPAD *o, Vec *dir, f32 speed);
void fn_1_1F0A4(M709VPAD *o, MGPLAYER *player);
void fn_1_1F240(M709VPAD *o);
void fn_1_1F28C(M709WRAP *w, f32 t);
f32 fn_1_1F2C8(M709WRAP *w, f32 d);
void fn_1_1F304(M709WRAP *w, f32 target, f64 rate);
f32 fn_1_1F378(M709WRAP *w, f32 t);
f32 fn_1_1F414(M709WRAP *w);
M709WRAP *fn_1_1F41C(M709WRAP *r, f32 a, f32 b, f32 v);
f32 fn_1_1F580(M709WRAP *w, f32 a, f32 b);
void fn_1_1F798(M709LOOK *look, f32 pitch, f32 yaw);
void fn_1_1F85C(M709LOOK *look, f32 pitch);
void fn_1_1FAB4(M709LOOK *look, f32 roll);
void fn_1_1FB20(M709LOOK *look);
void fn_1_1FB7C(M709LOOK *look, Vec *x, Vec *y, Vec *z);
void fn_1_1FC24(M709LOOK *look, Mtx m);
void fn_1_1FC78(M709LOOK *look, Vec *v);
void fn_1_1FCE0(M709LOOK *look, Vec *d);
void fn_1_1FD34(void *p);
void fn_1_1FDC8(M709LOOK *look, Vec *pos);
void fn_1_1FE34(M709LOOK *look, Vec *a, Vec *b, f32 t);
void fn_1_1FEEC(M709CAMENT *e, u16 bit);
void fn_1_1FF2C(M709CAMENT *e, u16 bit);
void fn_1_1FF6C(M709LOOK *look);
f32 fn_1_1FFA4(M709LOOK *look, void *b, M709VEC *list);
M709SOLVE *fn_1_20070(M709SOLVE *s, s16 del);
M709VEC *fn_1_2013C(M709VEC *v, s16 del);
M709VEC *fn_1_201D0(M709VEC *v, s16 del);
f32 fn_1_2025C(M709LOOK *look, void *b, void *target);
M709VEC *fn_1_20398(M709VEC *v, s16 del);
M709VEC *fn_1_2042C(M709VEC *v, s16 del);
void fn_1_204B8(M709SOLVE *s, M709LOOK *look, void *b, M709VEC *arr);
s32 fn_1_20548(M709SOLVE *s, M709LOOK *look, M709VEC *arr);
void fn_1_20710(M709SOLVE *s, void *b);
void fn_1_208B0(M709SOLVE *s);
void fn_1_20B88(M709SOLVE *s);
void fn_1_20C5C(M709SOLVE *s, void *b);
void fn_1_20F6C(M709SOLVE *s, M709LOOK *look);
void fn_1_21034(M709VPORT *v);
void fn_1_210C8(M709VPORT *v, u16 bit);
void fn_1_21140(M709VPORT *v, u16 bit);
void *fn_1_21198(M709VEC *v, s16 del);
void *fn_1_211F8(M709VEC *v, s16 del);
void fn_1_21250(M709VEC *v, u32 n, s32 *valp);
void fn_1_21348(M709VEC *v, u32 n);
void fn_1_2147C(M709VEC *v, Vec *pos, u32 n, Vec *val);
void fn_1_21A70(M709VEC *v, u32 n);
void fn_1_21C94(M709VEC *v);
M709VEC *fn_1_21CF0(M709VEC *v, s16 del);
void fn_1_21D94(M709LOOK *look, M709POSE *pose);
void fn_1_21E34(M709LOOK *look, M709POSE *pose);
void fn_1_21E98(M709LOOK *out, M709POSE *a, M709POSE *b, f32 t);
void fn_1_21FA8(M709LOOK *out, M709LOOK *a, M709LOOK *b, f32 t);
M709CAMMOTION *fn_1_22118(M709CAMMOTION *thisP, s32 dataNum, u16 bit);
M709CAMMOTION *fn_1_221B0(M709CAMMOTION *thisP, s16 del);
void fn_1_22240(M709CAMMOTION *thisP, u16 bit);
void fn_1_222CC(M709CAMMOTION *thisP, u16 bit);
void fn_1_22328(M709CAMMOTION *thisP);
s32 fn_1_2237C(M709CAMMOTION *thisP);
f32 fn_1_223B0(M709CAMMOTION *thisP);
void fn_1_22428(M709CAMMOTION *thisP);
void fn_1_22488(void);
void fn_1_22490(void);
M709MODELREC *fn_1_22498(M709MODELREC *thisP, s16 del);
M709CHAR *fn_1_224F0(M709CHAR *c, s32 id, s32 arg);
void *fn_1_2257C(M709VEC *v, s16 del);
void *fn_1_225DC(M709VEC *v, s16 del);
M709MODELREC *fn_1_22634(M709MODELREC *r, s16 del);
M709CHAR *fn_1_22694(M709CHAR *c);
M709CHAR *fn_1_226EC(M709CHAR *c, s16 del);
void fn_1_22800(M709CHAR *c, s16 del, s32 id);
void fn_1_22844(M709CHAR *c, u32 key);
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

typedef struct M702MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M702MOTENT;

void fn_1_228D4(M702CHAR *c, u32 *keys, s32 n);
void fn_1_2298C(M709CHAR *c, u32 key, u32 attr);
void fn_1_22A5C(void *model, s32 anim, f32 a, f32 b, s32 flags);
void fn_1_22B4C(M709CHAR *c, u32 key, u16 attr);
void fn_1_22B88(M709CHAR *c, f32 time);
f32 fn_1_22BC4(M709CHAR *c);
f32 fn_1_22C30(M709CHAR *c);
u8 fn_1_22C64(M709CHAR *c);
s32 fn_1_22CA8(M709CHAR *c);
void fn_1_22CE4(M709CHAR *c, u32 key);
void fn_1_22D38(M709CHAR *c);
void fn_1_22D80(M709CHAR *c);
u32 fn_1_22DC8(M709MOTENT *e, u32 key);
s16 fn_1_22DDC(M709CHAR *c, u32 key);
void fn_1_22F70(M709MOTENT *it, M709MOTENT *last, M709KILLFN *f);
void fn_1_22FE8(M709VEC *v, M709MOTENT *pos, u32 n, M709MOTENT *val);
M709VEC *fn_1_23620(M709VEC *v, s16 del);
void fn_1_236AC(M709VEC *v);
void fn_1_23708(void);
void fn_1_2370C(void);
void *fn_1_23710(void *p);
void fn_1_23774(void);
void fn_1_23778(M709LOOK *dst, M709LOOK *src);
M709EVHUB *fn_1_237D8(M709EVHUB *p);
void *fn_1_23890(void *p, s16 del);
void *fn_1_238F8(void *p, s16 del);
void *fn_1_23958(void *p, s16 del);
void *fn_1_239B0(void **p, s16 del);
u8 *fn_1_23A34(u8 *p, s16 del);
void fn_1_23B00(EVMAP *m, s32 key, M709FUNCTOR *f);
EVPAIR *fn_1_23CAC(EVPAIR *p, s16 del);
EVPAIR *fn_1_23D40(EVPAIR *p, s16 del);
void fn_1_23DD4(EVMAP *m, M709FUNCTOR *f);
void *fn_1_23E64(void *self);
void *fn_1_23F38(void *self, s16 del);
void EngineUpdateA(void);
void fn_1_2410C(M709EVHUB *hub, M709EVMSG *msg);
s32 fn_1_242D4(M709FUNCTOR *volatile f, void *volatile arg);
void fn_1_24314(M709EVMSG *msg, f32 delay);
void *fn_1_24590(void *p);
void *fn_1_245AC(void *p, s16 del);
void fn_1_24698(void *f, s32 key);
void fn_1_246EC(s32 a, s32 b, s32 *c, f32 delay);
void SeqLog(s32 a, s32 b, f32 delay);
EVMAP *fn_1_24C68(EVMAP *m, s16 del);
FNSET *fn_1_24CE4(FNSET *s, s16 del);
u8 fn_1_24D60(FNSET *s, M709FUNCTOR **key);
EVNODE **fn_1_24DFC(EVNODE **out, EVMAP *m, s32 *key);
void fn_1_24F08(void *itp);
void fn_1_24FC0(EVMAP *m, EVNODE *n);
void *fn_1_25788(void *p);
void *fn_1_25790(void *p);
void *fn_1_25794(void *p);
void *fn_1_2579C(void *p);
EVINS *fn_1_257A0(EVINS *out, EVMAP *m, EVPAIR *pair);
void fn_1_258F4(void *pv, u8 *a, u8 *b);
void fn_1_25934(FNSET *s, FNNODE *n);
FNINS *fn_1_25D94(FNINS *out, FNSET *s, M709FUNCTOR **key);
FNSET *fn_1_25ED0(FNSET *dst, FNSET *src);
void fn_1_25FD4(FNSET *s, u8 *a, u8 *b);
FNNODE **fn_1_26014(FNNODE **out, FNSET *s, M709FUNCTOR **key);
EVNODE *fn_1_260FC(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
FNNODE *fn_1_2623C(FNSET *s, FNNODE *parent, u8 left, u8 upd, M709FUNCTOR **key);
FNNODE *fn_1_26388(FNSET *dst, FNNODE *src);
void fn_1_26A78(u32 *p, u8 red);
void fn_1_26AA4(FNNODE *n, u8 red);
u8 fn_1_26AD0(FNNODE *n);
void fn_1_26B00(u32 *p, u32 v);
void fn_1_26B14(FNSET *s, FNNODE **it);
void fn_1_26C50(FNNODE *z, FNNODE *root);
EVPAIR *fn_1_27A30(EVPAIR *out, s32 key, FNSET *set);
void *fn_1_27A88(void *sv, s16 del);
void *fn_1_27B0C(void *thisP, s16 del);
void *fn_1_27B68(void **thisP, s16 del);
f32 fn_1_27BC0(f32 x);
void fn_1_27BD8(void *p);
void fn_1_27BDC(void *p);
void *fn_1_27BE0(void *p);
void fn_1_27BE4(void *p);
void fn_1_27BE8(void *p);
void fn_1_27BEC(void *alloc, void *p, s32 n);
void fn_1_27C14(void *alloc, void *p);
void fn_1_27C18(void *alloc, void *p, s32 n);
void fn_1_27C40(void *alloc, void *elem);
void fn_1_27C6C(void *alloc, void *dstv, void *srcv);
EVPAIR *fn_1_27CC0(EVPAIR *dst, EVPAIR *src);
FNSET *fn_1_27D0C(FNSET *dst, FNSET *src);
void fn_1_27D48(void *alloc, s32 *dst, s32 *src);
void *fn_1_27D7C(void *alloc, u32 n, void *hint);
M709VEC *fn_1_27DE0(M709VEC *v, s16 del);
void fn_1_27E6C(M709VEC *vp);
void fn_1_27EC8(M709VEC *qv, M709QENT *first, M709QENT *last, u8 *a);
void fn_1_28048(M709VEC *v, M709QENT *pos, u32 n, M709QENT *val);
void fn_1_2874C(M709VEC *qv);
void fn_1_287D0(M709VEC *qv, M709QENT *ent);
M709PQ *fn_1_28864(M709PQ *v, u8 *cmp, M709PQ *src);
void fn_1_28948(M709QENT *first, M709QENT *last, u8 *cmp);
void fn_1_28A70(M709QENT *first, M709QENT *last, u8 *cmp);
void fn_1_28B94(M709QENT *first, M709QENT *last, u8 *cmp);
void fn_1_28D1C(M709QENT *first, s32 len, s32 hole, M709QENT *val, u8 *cmp);
void *fn_1_28E08(s32 size, void *p);
void fn_1_28E10(char *msg);
void *fn_1_28E4C(void *obj, s32 type);
void *fn_1_28ED0(void *obj, s16 del);
void *fn_1_28F28(void *obj, s16 del);
void *fn_1_28F94(M709REG *thisP);
REGMAP *fn_1_29020(REGMAP *m, s16 del);
void *fn_1_290A4(void *obj, s16 del);
void fn_1_292D0(M709REG *reg, M709OBJ *obj);
void fn_1_293B8(void *volatile obj);
void fn_1_293EC(M709REG *reg, REGPAIR *pair);
void EngineUpdateB(void);
void fn_1_29708(s32 key, void (*fn)(void));
void fn_1_29810(s32 key, void (*fn)(void));
LNODE *fn_1_29918(s32 key);
s32 fn_1_299A4(s32 key);
void fn_1_29A98(s32 key, M709INTVEC *out);
REGMAP *fn_1_29BC8(REGMAP *m, s16 del);
REGMAP *fn_1_29C44(REGMAP *m, s16 del);
REGMAP *fn_1_29CC8(REGMAP *m, s16 del);
void fn_1_29D44(REGNODE **out, REGMAP *m, s32 *key);
REGPAIR *fn_1_29E50(REGMAP *m, s32 *key);
u8 fn_1_29F78(REGMAP *m, s32 *key);
void fn_1_2A0BC(REGNODE **out, REGMAP *m, s32 *key);
void fn_1_2A1C8(REGMAP *m, REGNODE *n);
void *fn_1_2A628(REGMAP *m);
void *fn_1_2A630(void *a);
REGINS *fn_1_2A634(REGINS *out, REGMAP *m, REGPAIR *pair);
void fn_1_2A788(REGMAP *m, u8 *cmp, u8 *cmp2);
void fn_1_2A7C8(REGMAP *m, REGNODE *n);
void *fn_1_2AC28(REGMAP *m);
void *fn_1_2AC30(void *a);
REGINS *fn_1_2AC34(REGINS *out, REGMAP *m, REGPAIR *pair);
void fn_1_2AD88(REGMAP *m, u8 *a, u8 *b);
REGNODE *fn_1_2ADC8(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);
REGNODE *fn_1_2AF30(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);
void fn_1_2B098(REGMAP *m, REGNODE **it);
void *fn_1_2B1D4(void *obj, s16 del);
void fn_1_2B230(LNODE *list, void (*fn)(void *obj));
void *fn_1_2B320(void *obj, s16 del);
void fn_1_2B378(void *a);
void fn_1_2B37C(void *a);
void fn_1_2B380(void *a);
void fn_1_2B384(void *a);
void fn_1_2B388(void *alloc, void *p, s32 n);
void fn_1_2B3B0(void *alloc, void *p);
void fn_1_2B3B4(void *alloc, void *p, s32 n);
void fn_1_2B3DC(void *alloc, void *p);
void *fn_1_2B3E0(M709HOOK *thisP);
void *fn_1_2B434(M709HOOK *thisP, s16 del);
void fn_1_2B4A8(HU3D_MODEL *model, Mtx *mtx);
void fn_1_2B4EC(LNODE *n);
void *fn_1_2B4F8(LNODE *n, s16 del);
void fn_1_2B55C(LNODE *n);
void fn_1_2B580(LNODE *n, LNODE *pos);
void fn_1_2B5B0(LNODE *n, LNODE *pos);
void fn_1_2B5E0(LNODE *thisP, LNODE *other);
void fn_1_2B668(LNODE *thisP, LSNCMP cmp);
LSN *fn_1_2B720(LSNCMP cmp, LSN *volatile head);
LSN *fn_1_2BDC8(LSN *a);
LSN *fn_1_2BE1C(LSNCMP cmp, LSN *a, LSN *b);
GAMESHELL *GameShell_ctor(GAMESHELL *thisP);
GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del);
void GameShell_Start(GAMESHELL *shell, s16 objMax, s32 prio);
void GameShell_StartActor(GAMESHELL *shell);
void GameShell_SetNoFade(void);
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
void fn_1_2C860(void);
void GameShell_FadeOutWait(void *thread);
void GameShell_FadeInWait(void *thread);
GAMESHELL *GameShell_Release(GAMESHELL *thisP, s16 del);
void GameShell_InitTimes(void);
void fn_1_2CA00(void);
void fn_1_2CA04(M709MODELREC *thisP);
M709MODELREC *fn_1_2CA80(M709MODELREC *thisP, void *data);
M709MODELREC *fn_1_2CB1C(M709MODELREC *thisP, s32 dataNum);
void fn_1_2CB60(M709MODELREC *thisP, s32 dataNum);
void *fn_1_2CC00(M709MODELREC *thisP, void *fn);
s32 fn_1_2CC9C(s32 n);
M709MODELREC *fn_1_2CD08(M709MODELREC *thisP, s32 charNo, s32 kind);
M709MODELREC *fn_1_2CE1C(M709MODELREC *thisP, M709MODELREC *volatile src);
M709MODELREC *fn_1_2CECC(M709MODELREC *thisP, M709MODELREC *src);
s16 fn_1_2CF80(M709MODELREC *thisP, s16 id);
void fn_1_2CFC8(M709MODELREC *thisP, s32 attr);
void fn_1_2D000(M709MODELREC *thisP, s32 attr);
u32 fn_1_2D038(M709MODELREC *thisP);
void fn_1_2D06C(M709MODELREC *thisP, f32 *src);
void fn_1_2D0E8(M709MODELREC *thisP, Vec *v);
Vec *fn_1_2D130(M709MODELREC *thisP, Vec *v);
void fn_1_2D178(M709MODELREC *thisP, Vec *v);
Vec *fn_1_2D1C0(M709MODELREC *thisP, Vec *v);
void fn_1_2D208(M709MODELREC *thisP, f32 y);
f32 fn_1_2D258(M709MODELREC *thisP);
void fn_1_2D294(M709MODELREC *thisP, Vec *v);
void fn_1_2D2DC(M709MODELREC *thisP, f32 s);
void fn_1_2D324(M709MODELREC *thisP, f32 lvl);
void fn_1_2D35C(M709MODELREC *thisP, s16 layer);
void fn_1_2D394(M709MODELREC *thisP, u16 bit);
u8 fn_1_2D3CC(M709MODELREC *thisP, u16 bit);
void fn_1_2D418(M709MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color);
void fn_1_2D480(M709MODELREC *thisP, u8 dynamicF);
void fn_1_2D4C4(M709MODELREC *thisP, Vec *v);
void fn_1_2D508(M709MODELREC *thisP, void *p);
Mtx *fn_1_2D528(M709MODELREC *thisP);
void fn_1_2D548(M709MODELREC *thisP, Mtx src);
void fn_1_2D5B0(M709MODELREC *thisP, char *objName, Mtx mtx);
M709NODE *fn_1_2D5F4(M709MODELREC *thisP, const char *name);
void fn_1_2D640(M709MODELREC *thisP, M709VEC *out);
void fn_1_2D6EC(M709MODELREC *thisP, M709VEC *out, char *name);
M709INTVEC *fn_1_2D784(M709INTVEC *thisP, s16 del);
M709INTVEC *fn_1_2D818(M709INTVEC *thisP, s16 del);
void fn_1_2D8A4(M709MODELREC *thisP, M709VEC *out, M709VEC *names);
void fn_1_2DA20(M709MODELREC *thisP);
void fn_1_2DA50(M709MODELREC *thisP, char *objName);
void fn_1_2DAB4(M709MODELREC *thisP, char *objName);
void fn_1_2DB18(M709MODELREC *thisP);
void fn_1_2DB48(M709MODELREC *thisP);
void fn_1_2DB78(M709MODELREC *thisP, char *objName);
void fn_1_2DBB0(M709MODELREC *thisP);
void fn_1_2DBE0(M709MODELREC *thisP, char *objName);
void fn_1_2DC44(M709MODELREC *thisP, char *objName);
void fn_1_2DCA4(M709MODELREC *thisP, char *objName);
void fn_1_2DD04(M709MODELREC *thisP, char *objName);
void fn_1_2DD98(M709MODELREC *thisP, char *objName);
Vec *fn_1_2DE2C(M709MODELREC *thisP, char *objName, Vec *out);
void fn_1_2DE7C(M709MODELREC *thisP, f32 t);
void fn_1_2DEB4(M709MODELREC *thisP, f32 t);
void fn_1_2DEEC(M709MODELREC *thisP, f32 t);
void fn_1_2DF24(M709MODELREC *thisP, f32 start, f32 end);
f32 fn_1_2DF9C(M709MODELREC *thisP);
f32 fn_1_2E020(M709MODELREC *thisP);
f32 fn_1_2E054(M709MODELREC *thisP);
f32 fn_1_2E088(M709MODELREC *thisP);
f32 fn_1_2E0BC(M709MODELREC *thisP);
f32 fn_1_2E0F0(M709MODELREC *thisP);
void fn_1_2E124(M709MODELREC *thisP, f32 speed, u8 inFrames);
void fn_1_2E22C(M709MODELREC *thisP, f32 speed, u8 inFrames);
u8 fn_1_2E2CC(M709MODELREC *thisP);
s32 fn_1_2E334(M709MODELREC *thisP);
u8 fn_1_2E45C(M709MODELREC *thisP);
void fn_1_2E4A0(M709MODELREC *thisP);
void fn_1_2E4D0(M709MODELREC *thisP);
void fn_1_2E500(M709MODELREC *thisP, char *objName, u32 attr);
void fn_1_2E540(M709MODELREC *thisP, char *objName, s16 hookModel);
void fn_1_2E580(M709MODELREC *thisP);
void fn_1_2E5B0(M709MODELREC *thisP, char *objName, s16 dst);
void fn_1_2E604(void);
void fn_1_2E618(void);
void **fn_1_2E62C(M709VEC *v, void **it);
M709MDLMOT *fn_1_2E6BC(M709MDLMOT *c, s32 dataNum);
void *fn_1_2E728(void *p, s16 del);
void *fn_1_2E788(void *obj, s16 del);
M709MDLMOT *fn_1_2E7E0(M709MDLMOT *c, M709MODELREC *src);
M709MDLMOT *fn_1_2E84C(M709MDLMOT *c, s16 del);
void fn_1_2E8D8(M709MDLMOT *c, u32 key);
void fn_1_2E974(M709MDLMOT *c, u32 *keys, s32 n);
void fn_1_2EA38(M709MDLMOT *c, u32 key, s32 attr);
void fn_1_2EB2C(M709MDLMOT *c, u32 key, f32 a, f32 b, u32 flags);
void fn_1_2EC40(M709MDLMOT *c, u32 key);
void fn_1_2ECB8(M709MDLMOT *c, u32 key, u32 attr);
void fn_1_2ED88(M709MDLMOT *c, u32 key, u16 attr);
s32 fn_1_2EDC4(M709MDLMOT *c);
u32 fn_1_2EE08(M709MOTENT *e, u32 key);
s16 fn_1_2EE1C(M709MDLMOT *c, u32 key);
void fn_1_2EF98(M709VEC *v, M709MOTENT *pos, u32 n, M709MOTENT *val);
M709VEC *fn_1_2F5D0(M709VEC *v, s16 del);
void fn_1_2F65C(M709VEC *v);
void fn_1_2F6B8(M709MT *r, u32 seed);
void fn_1_2F72C(M709MT *r, u32 *key, u32 len);
u32 fn_1_2F8F0(M709MT *r);
u32 fn_1_2FA7C(M709MT *r);
f32 fn_1_2FC14(M709MT *r);
f32 fn_1_2FDD8(M709MT *r);
f32 fn_1_2FF9C(M709MT *r);
f64 fn_1_30170(M709MT *r);
f32 fn_1_304E8(M709MT *r);
void RandSeed(u32 seed);
s32 RandNext(void);
s32 RandMod(s32 n);
f32 fn_1_3076C(void);
f32 fn_1_30794(f32 scale);
f32 fn_1_307CC(f32 a, f32 b);
void fn_1_3081C(void);

#pragma dont_inline on
#pragma cplusplus on
/* C++ view of M709PCTRL: update() is its second virtual. */
class M709PCtrlV {
public:
    virtual ~M709PCtrlV() = 0;
    virtual void update(M709PADIN *in) = 0;
};

/* Clears the input sample and asks the controller to refill it. */
extern "C" void fn_1_0(M709PCTRL *this_)
{
    this_->in.x = 0.0f;
    this_->in.y = 0.0f;
    this_->in.len = 0.0f;
    ((M709PCtrlV *)this_)->update(&this_->in);
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
M709HUMANCTRL *fn_1_70(M709HUMANCTRL *thisP, M709CTRLOWNER *owner)
{
    M709PCTRL *base = &thisP->base;
    s32 pno;

    base->vtbl = &lbl_1_data_26C;
    base->owner = owner;
    fn_1_1ECDC(&base->vpad, 1, 0.0f);
    thisP->base.vtbl = &lbl_1_data_258;
    pno = owner->playerNo;
    thisP->padNo = GwPlayerConf[pno].padNo;
    return thisP;
}
#pragma dont_inline reset

/* Human controller update: copies stick and buttons of its pad. */
void fn_1_10C(M709HUMANCTRL *thisP, M709PADIN *out)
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

M709COMCTRL *fn_1_370(M709COMCTRL *thisP, M709CTRLOWNER *owner, s32 player, s32 level)
{
    M709PCTRL *base = &thisP->base;
    M709LIST *l0;
    M709LIST *l1;
    f64 x;
    f64 z;
    s32 pno;

    base->vtbl = &lbl_1_data_26C;
    base->owner = owner;
    fn_1_1ECDC(&base->vpad, 1, 0.0f);
    fn_1_24590(&thisP->listener);
    thisP->base.vtbl = (M709PCTRLVTBL *)lbl_1_data_230;
    thisP->listener = lbl_1_data_230 + 0x14;
    thisP->unk64 = 1;
    thisP->level = level;
    thisP->unk7C = 0;
    l0 = &thisP->list;
    l1 = l0;
    fn_1_1790(l1);
    printf(lbl_1_data_188, player, level);
    fn_1_24698(&thisP->listener, 0);
    pno = owner->playerNo;
    thisP->padNo = GwPlayerConf[pno].padNo;
    thisP->player = player;
    thisP->base.player = owner->player;
    thisP->unk4C.x = 0.0f;
    thisP->unk4C.y = 0.0f;
    thisP->unk4C.z = 0.0f;
    thisP->unk60 = 0;
    thisP->unk78 = lbl_1_data_15C[level];
    thisP->delay = lbl_1_data_16C[level];
    thisP->unk7C = 0;
    thisP->wait = 0;
    thisP->skill = lbl_1_rodata_23C[thisP->level][0];
    thisP->mode = 0;
    fn_1_764(thisP);
    z = fn_1_307CC(-400.0f, 250.0f);
    x = fn_1_307CC(-500.0f, 500.0f);
    thisP->ofs.x = x;
    thisP->ofs.y = 0.0f;
    thisP->ofs.z = z;
    M709_SET_CB(thisP->cb, lbl_1_data_17C);
    return thisP;
}

void * fn_1_5CC(M753LIST *thisP, s16 del)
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

                fn_1_16B4((M709LISTNODE * *)(&out), (M709LIST *)thisP, (M709LISTNODE * *)pb, (M709LISTNODE * *)pe);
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
namespace __fn_1_664 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
extern "C" __list_iterator fn_1_16B4(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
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
    void clear() { fn_1_16B4(this, tail().next, end()); }
};
extern "C" __list_iterator fn_1_16B4(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
extern "C" __pointer_list *fn_1_664(__pointer_list *self, s16 mode)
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


/* COM controller update (vtable 0x0C). */
void fn_1_6F4(M709COMCTRL *thisP, M709PADIN *in)
{
    M709MAZE *base;
    M709MAZE *tmp = lbl_1_bss_8;
    M709MAZE *st;
    M709RUNNER * volatile r;

    st = tmp;
    base = st;
    r = &base->runner[thisP->padNo];

    fn_1_790(thisP);
}

void fn_1_764(M709COMCTRL *thisP)
{
    thisP->unkA8[0] = 0;
    thisP->unkA8[1] = 0;
    thisP->unkA8[2] = 0;
    thisP->unkA8[3] = 0;
    thisP->unkA8[4] = 0;
}

/* Feeds the virtual pad, runs the state delegate, reacts to being sent back and updates the mode. */
#pragma cplusplus on
extern "C" void fn_1_790(M709COMCTRL *this_)
{
    M709RUNNER *r;
    M709MAZE *base;
    M709MAZE *tmp = lbl_1_bss_8;
    M709MAZE *st;

    st = tmp;
    base = st;
    r = &base->runner[this_->player];
    fn_1_1F0A4(&this_->base.vpad, this_->base.player);
    if (fn_1_1E688(&this_->cb)) {
        (((M709PtmfObj *)this_)->*(*(M709PTMFN0 *)&this_->cb))();
    }
    if (r->sentBack != 0) {
        fn_1_FFC(this_);
    }
    if (this_->mode != 2) {
        fn_1_12C8(this_);
    }
    fn_1_13B4(this_);
}
#pragma cplusplus reset

/* State: stopped (end of the game). */
void fn_1_840(M709COMCTRL *thisP)
{
}

/* State: start in room 3, coming from the goal side (room 44), then walk. */
void fn_1_844(M709COMCTRL *thisP)
{
    M709MAZE *base;
    M709MAZE *tmp = lbl_1_bss_8;
    M709MAZE *st;
    M709RUNNER *r;

    st = tmp;
    base = st;
    r = &base->runner[thisP->player];

    r->room = &base->rooms[thisP->player][3];
    r->prev = &base->rooms[thisP->player][44];
    M709_SET_CB(thisP->cb, lbl_1_data_1A8);
}

/* State: in the middle of a room, pick a door. */
void fn_1_8F4(M709COMCTRL *thisP)
{
    u8 chosen = 0;
    s32 roll;
    M709MAZE *base;
    M709MAZE *tmp = lbl_1_bss_8;
    M709MAZE *st;
    M709RUNNER *r;
    M709ROOM *room;
    s32 door;

    st = tmp;
    base = st;
    r = &base->runner[thisP->player];
    room = r->room;
    door = fn_1_11F8(thisP, r->roomNo);
    thisP->wait++;
    if (room->door[3].dest != 0 && room != r->prev && thisP->mode != 2) {
        door = 3;
    }
    if (base->rooms[thisP->player][r->roomNo].hintGood != -1) {
        roll = RandNext() % 100;
        if (roll <= thisP->skill) {
            switch (base->rooms[thisP->player][r->roomNo].hintGood) {
                case 0:
                    room = room->door[0].dest;
                    r->door = 0;
                    break;
                case 1:
                    room = room->door[1].dest;
                    r->door = 1;
                    break;
                case 2:
                    room = room->door[2].dest;
                    r->door = 2;
                    break;
                case 3:
                    room = room->door[3].dest;
                    r->door = 3;
                    break;
            }
            base->rooms[thisP->player][r->roomNo].hintGood = -1;
            chosen = 1;
        } else {
            switch (base->rooms[thisP->player][r->roomNo].hintBad) {
                case 0:
                    room = room->door[0].dest;
                    r->door = 0;
                    break;
                case 1:
                    room = room->door[1].dest;
                    r->door = 1;
                    break;
                case 2:
                    room = room->door[2].dest;
                    r->door = 2;
                    break;
                case 3:
                    room = room->door[3].dest;
                    r->door = 3;
                    break;
            }
            base->rooms[thisP->player][r->roomNo].hintBad = -1;
            chosen = 1;
        }
    }
    if (!chosen) {
        switch (door) {
            case 0:
                room = room->door[0].dest;
                r->door = 0;
                break;
            case 1:
                room = room->door[1].dest;
                r->door = 1;
                break;
            case 2:
                room = room->door[2].dest;
                r->door = 2;
                break;
            case 3:
                room = room->door[3].dest;
                r->door = 3;
                break;
        }
    }
    if (room == 0 || room == r->prev) {
        if (thisP->wait >= 100) {
            if (!r->goal) {
                r->prev = r->room;
                r->prevNo = r->roomNo;
                r->room = r->prev;
                r->roomNo = r->room->index;
                thisP->wait = 0;
                M709_SET_CB(thisP->cb, lbl_1_data_1B4);
            } else {
                M709_SET_CB(thisP->cb, lbl_1_data_1C0);
            }
        } else {
            M709_SET_CB(thisP->cb, lbl_1_data_1CC);
        }
    } else {
        r->prev = r->room;
        r->room = room;
        r->prevNo = r->roomNo;
        r->roomNo = r->room->index;
        thisP->wait = 0;
        M709_SET_CB(thisP->cb, lbl_1_data_1D8);
    }
}

/* State: walk to the centre of the current room, then pick a door. */
void fn_1_D10(M709COMCTRL *thisP)
{
    M709MAZE *base;
    M709MAZE *tmp = lbl_1_bss_8;
    M709MAZE *st;
    M709RUNNER *r;

    st = tmp;
    base = st;
    r = &base->runner[thisP->player];
    {
        Vec dir = lbl_1_rodata_298;
        f32 dist = 0.0f;

        dist = sqrt(PSVECSquareDistance(&r->pos, &r->room->pos));
        PSVECSubtract(&r->room->pos, &r->pos, &dir);
        if (0.0f != dir.x || 0.0f != dir.y || 0.0f != dir.z) {
            PSVECNormalize(&dir, &dir);
        }
        PSVECScale(&dir, &dir, 10.0f);
        if (dist <= 120.00001f) {
            M709_SET_CB(thisP->cb, lbl_1_data_1E4);
        } else {
            fn_1_1EE74(&thisP->base.vpad, &dir, 0.1f);
        }
    }
}

void fn_1_FF8(M709COMCTRL *thisP)
{
}

/* Thrown back through a wrong door: close that door in the room it came from and walk back there. */
void fn_1_FFC(M709COMCTRL *thisP)
{
    M709MAZE *base;
    M709MAZE *tmp = lbl_1_bss_8;
    M709MAZE *st;
    M709RUNNER *r;

    st = tmp;
    base = st;
    r = &base->runner[thisP->player];
    switch (r->door) {
        case 0:
            base->rooms[thisP->player][r->prevNo].door[0].dest = NULL;
            break;
        case 1:
            base->rooms[thisP->player][r->prevNo].door[1].dest = NULL;
            break;
        case 2:
            base->rooms[thisP->player][r->prevNo].door[2].dest = NULL;
            break;
        case 3:
            base->rooms[thisP->player][r->prevNo].door[3].dest = NULL;
            break;
    }
    r->prev = r->room;
    r->room = &base->rooms[thisP->player][r->prevNo];
    M709_SET_CB(thisP->cb, lbl_1_data_1F0);
    r->sentBack = 0;
}

/* Event listener (listener vtable 0x0C): message 6 stops the COM. */
void fn_1_116C(M709COMCTRL *thisP, M709MSG *msg)
{
    M709MAZE *maze = M709_Maze();

    /* MATCH HACK */
    switch (msg->type) {
        case 6:
            M709_SET_CB(thisP->cb, lbl_1_data_1FC);
        case 0:
            (void)0;
        case 1:
            (void)0;
        case 2:
            (void)0;
        case 3:
            (void)0;
        case 4:
            (void)0;
        case 5:
            (void)0;
        case 7:
            (void)0;
        case 8:
            (void)0;
        case 9:
            (void)0;
    }
}

/* Random door for the current room: any of 4 at first, later only 3 below room 20. */
s32 fn_1_11F8(M709COMCTRL *thisP, s32 roomNo)
{
    switch (thisP->mode) {
        case 0:
            return RandNext() % 4;
        case 1:
            if (roomNo >= 20) {
                return RandNext() % 4;
            }
            return RandNext() % 3;
        default:
            return RandNext() % 3;
    }
}

/* Mode by elapsed time: a third of the limit makes the COM careful, the full limit makes it hurry. */
void fn_1_12C8(M709COMCTRL *thisP)
{
    M709MAZE *base;
    M709MAZE *tmp = lbl_1_bss_8;
    M709MAZE *st;

    st = tmp;
    base = st;

    if (thisP->mode == 0) {
        if (fn_1_20B4(base->frame) >= lbl_1_rodata_25C[thisP->level] / 3) {
            thisP->mode = 1;
        }
    } else if (thisP->mode == 1) {
        if (fn_1_20B4(base->frame) > lbl_1_rodata_25C[thisP->level]) {
            thisP->mode = 2;
            thisP->skill = 10;
        }
    }
}

/* Skill by depth in the maze while careful. */
void fn_1_13B4(M709COMCTRL *thisP)
{
    M709MAZE *base;
    M709MAZE *tmp = lbl_1_bss_8;
    M709MAZE *st;
    M709RUNNER *r;

    st = tmp;
    base = st;
    r = &base->runner[thisP->player];

    if (thisP->mode == 1) {
        if (r->roomNo >= 20) {
            thisP->skill = lbl_1_rodata_23C[thisP->level][0];
        } else {
            thisP->skill = lbl_1_rodata_23C[thisP->level][1];
        }
    }
}

M709COMCTRL *fn_1_1458(M709COMCTRL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (M709PCTRLVTBL *)lbl_1_data_230;
        thisP->listener = lbl_1_data_230 + 0x14;
        if (&thisP->list != 0) {
            if (&thisP->list != 0) {
                if (&thisP->list != 0) {
                    M709LISTNODE *b;
                    M709LISTNODE *n1;
                    M709LISTNODE *n0;
                    M709LISTNODE **pe;
                    M709LISTNODE **pb;
                    M709LISTNODE *h;
                    M709LISTNODE *end;
                    M709LISTNODE *begin;
                    M709LISTNODE *out;

                    n0 = &thisP->list.head;
                    n1 = n0;
                    end = n1;
                    pe = &end;
                    h = &thisP->list.head;
                    b = h->next;
                    begin = b;
                    pb = &begin;

                    fn_1_16B4(&out, &thisP->list, pb, pe);
                }
            }
        }
        fn_1_245AC(&thisP->listener, 0);
        if (thisP != 0) {
            thisP->base.vtbl = &lbl_1_data_26C;
            fn_1_1ED70(&thisP->base.vpad, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M709PCTRL *fn_1_154C(M709PCTRL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = &lbl_1_data_26C;
        fn_1_1ED70(&thisP->vpad, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_15B0(M709PCTRL *thisP)
{
}

M709HUMANCTRL *fn_1_15B4(M709HUMANCTRL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = &lbl_1_data_258;
        if (thisP != 0) {
            thisP->base.vtbl = &lbl_1_data_26C;
            fn_1_1ED70(&thisP->base.vpad, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_162C {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
extern "C" __list_iterator fn_1_16B4(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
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
    void clear() { fn_1_16B4(this, tail().next, end()); }
};
extern "C" __list_iterator fn_1_16B4(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
extern "C" __pointer_list *fn_1_162C(__pointer_list *self, s16 mode)
{
    if (self) {
        fn_1_16B4(self, self->tail().next, self->end());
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

/* list::erase(first, last). */
#pragma cplusplus on
namespace std {
namespace __fn_1_16B4 {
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
extern "C" __list_iterator fn_1_16B4(__pointer_list *self, __list_iterator first, __list_iterator last)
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


void fn_1_1790(M709LIST *list)
{
    M709LISTNODE *node;
    M709LISTNODE *self;

    list->count = 0;
    node = &list->head;
    self = node;
    self->next = self;
    self->prev = self;
}

/* Static initializer of the COM controller file: the shared header globals and the COM reaction delays. */
#pragma dont_inline on
void fn_1_17C4(void)
{
    M709_HEADER_INIT(lbl_1_bss_0, lbl_1_bss_4, lbl_1_data_0, lbl_1_data_30, lbl_1_data_90)
    lbl_1_data_16C[0] = SecToFramesF(3.0);
    lbl_1_data_16C[1] = SecToFramesF(1.5);
    lbl_1_data_16C[2] = SecToFramesF(1.0);
    lbl_1_data_16C[3] = SecToFramesF(0.1);
}

#pragma dont_inline reset

/* Frames to whole seconds. */
s32 fn_1_20B4(s32 frames)
{
    return frames * (1.0 / 60.0);
}

/* Minutes to frames. */
s32 fn_1_2100(s32 minutes)
{
    return SecToFrames(minutes * 60);
}

#pragma dont_inline on

s32 SecToFrames(s32 sec)
{
    return sec * 60;
}

f64 SecToFramesF(f64 sec)
{
    return 60.0 * sec;
}

asm void fn_1_2148(void)
{
    nofralloc
    subi r3, r3, 0x48
    b fn_1_116C
}

asm void fn_1_2150(void)
{
    nofralloc
    subi r3, r3, 0x48
    b fn_1_1458
}

M709PARTICLE *fn_1_2158(M709PARTICLE *thisP, ANIMDATA *anim, Vec *pos, s32 maxCnt)
{
    s32 id;

    fn_1_28E4C(thisP, 10);
    thisP->vtbl = lbl_1_data_49C;
    thisP->done = 0;
    id = Hu3DParticleCreate(anim, (s16)maxCnt);
    thisP->particle = M709_PARTICLE(id);
    thisP->particle->work = thisP;
    Hu3DParticleBlendModeSet(id, 1);
    Hu3DModelLayerSet(id, 5);
    Hu3DModelCameraSet(id, 1);
    Hu3DModelPosSet(id, pos->x, pos->y, pos->z);
    thisP->model = id;
    thisP->unk2C = 0.0f;
    thisP->unk30 = 0;
    thisP->count = 0;
    return thisP;
}

#pragma dont_inline off

M709PARTICLE *fn_1_225C(M709PARTICLE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_49C;
        thisP->particle->work = NULL;
        Hu3DModelKill(thisP->model);
        fn_1_28F28(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_22D4(void)
{
}

void fn_1_22D8(void)
{
}

#pragma cplusplus on
extern "C" M709SPARK *fn_1_22DC(M709SPARK *this_, ANIMDATA *anim, Vec *pos, s32 maxCnt, f32 scale, f32 speed, s32 fade)
{
    s32 id;
    M709PARTICLE *base = &this_->p;

    M709_PARTICLE_INIT(base, anim, pos, maxCnt);
    this_->p.vtbl = lbl_1_data_484;
    id = (s16)this_->p.model;
    this_->p.particle = M709_PARTICLE(id);
    this_->p.particle->work = this_;
    this_->maxCnt = maxCnt;
    Hu3DParticleHookSet(id, fn_1_2BCC);
    Hu3DParticleBlendModeSet(id, 0);
    Hu3DModelLayerSet(id, 5);
    Hu3DModelPosSet(id, pos->x, pos->y, pos->z);
    Hu3DModelRotSet(id, 10.0f, 0.0f, 0.0f);
    this_->p.unk1C.x = 0.0f;
    this_->p.unk1C.y = 0.0f;
    this_->p.unk1C.z = 0.0f;
    this_->p.unk2C = 0.0f;
    this_->p.unk30 = 0;
    this_->p.count = 0;
    this_->scale = scale;
    this_->speed = speed;
    this_->fade = fade;
    {
        HU3D_PARTICLE_DATA *data = this_->p.particle->data;
        HU3D_PARTICLE_DATA *end = this_->p.particle->data + this_->p.particle->maxCnt;
        s32 n;

        for (n = 0; data != end; data++, n++) {
            ((M709ParticleV *)this_)->respawn(data);
        }
    }
    M709_SET_CB(this_->cb, lbl_1_data_3DC);
    return this_;
}
#pragma cplusplus reset

M709RING *fn_1_257C(M709RING *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->p.vtbl = lbl_1_data_484;
        if (thisP != 0) {
            thisP->p.vtbl = lbl_1_data_49C;
            thisP->p.particle->work = NULL;
            Hu3DModelKill(thisP->p.model);
            fn_1_28F28(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

extern GXColor lbl_1_rodata_5AC;

/* Percent to fraction scale used by the particle setups. */
/* Vector constructor from three components (double parameters, as the original's). */
static inline void M709_VecSetD(Vec *dst, f64 x, f64 y, f64 z)
{
    dst->x = x;
    dst->y = y;
    dst->z = z;
}

static inline f32 M709_Percent(f32 x)
{
    return 100.0f * x;
}

void fn_1_2608(M709SPARK *thisP, HU3D_PARTICLE_DATA *data)
{
    data->time = 0;
    data->parManId = 0;
    data->pos.x = fn_1_307CC(-5.0f, 5.0f);
    data->pos.y = 0.0f;
    data->pos.z = fn_1_307CC(-5.0f, 5.0f);
    lbl_1_data_3E8.x = (1.0 / 60.0) * M709_RANDSYM(M709_Percent(thisP->speed));
    lbl_1_data_3E8.y = (1.0 / 60.0) * fn_1_307CC(0.0f, 100.0f);
    lbl_1_data_3E8.z = (1.0 / 60.0) * M709_RANDSYM(M709_Percent(thisP->speed));
    if (lbl_1_data_3E8.x >= 0.0f && lbl_1_data_3E8.x <= 1.0) {
        lbl_1_data_3E8.x += 2.0;
    }
    if (lbl_1_data_3E8.x < 0.0f && lbl_1_data_3E8.x >= -1.0) {
        lbl_1_data_3E8.x -= 2.0;
    }
    if (lbl_1_data_3E8.y >= 0.0f && lbl_1_data_3E8.y <= 0.2f) {
        lbl_1_data_3E8.y += 1.5f;
    }
    if (lbl_1_data_3E8.z >= 0.0f && lbl_1_data_3E8.z <= 1.0) {
        lbl_1_data_3E8.z += 2.0;
    }
    if (lbl_1_data_3E8.z < 0.0f && lbl_1_data_3E8.z >= -1.0) {
        lbl_1_data_3E8.z -= 2.0;
    }
    data->vel.x = lbl_1_data_3E8.x;
    data->vel.y = lbl_1_data_3E8.y;
    data->vel.z = lbl_1_data_3E8.z;
    data->color.r = lbl_1_rodata_5AC.r;
    data->color.g = lbl_1_rodata_5AC.g;
    data->color.b = lbl_1_rodata_5AC.b;
    data->color.a = lbl_1_rodata_5AC.a;
    data->scale = M709_Percent(thisP->scale);
    data->zRot = 0.017453292f * fn_1_30794(360.0f);
}

#pragma cplusplus on
extern "C" void fn_1_2B44(M709SPARK *this_)
{
    if (fn_1_1E688(&this_->cb)) {
        (((M709PtmfObj *)this_)->*(*(M709PTMFN0 *)&this_->cb))();
    }
    if (this_->p.count == this_->maxCnt) {
        delete (M709ParticleV *)this_;
    }
}
#pragma cplusplus reset


#pragma auto_inline off

#pragma cplusplus on
extern "C" void fn_1_2BCC(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M709ParticleV *obj = (M709ParticleV *)particle->work;

    obj->updateParticles(model, particle, mtx);
}
#pragma cplusplus off

#pragma auto_inline reset

void fn_1_2C28(M709SPARK *thisP, HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    HU3D_PARTICLE_DATA *data = particle->data;
    HU3D_PARTICLE_DATA *end = particle->data + particle->maxCnt;

    for (; data != end; data++) {
        if (data->time != 0) {
            continue;
        }
        PSVECAdd(&data->pos, &data->vel, &data->pos);
        data->color.a -= thisP->fade;
        if (data->color.a < 0xA2) {
            data->vel.x *= 0.96f;
            data->vel.y -= 1.0 / 120.0;
            data->vel.z *= 0.96f;
        }
        if (data->color.a <= thisP->fade) {
            data->time = 1;
            thisP->p.count++;
        }
    }
    DCStoreRangeNoSync(particle->data, particle->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

#pragma cplusplus on
extern "C" M709SPARK *fn_1_2D4C(M709SPARK *this_, ANIMDATA *anim, Vec *pos, s32 maxCnt, f32 scale, f32 speed)
{
    s32 id;
    M709PARTICLE *base = &this_->p;

    M709_PARTICLE_INIT(base, anim, pos, maxCnt);
    this_->p.vtbl = lbl_1_data_46C;
    id = (s16)this_->p.model;
    this_->p.particle = M709_PARTICLE(id);
    this_->p.particle->work = this_;
    Hu3DParticleHookSet(id, fn_1_3674);
    Hu3DParticleBlendModeSet(id, 1);
    Hu3DModelLayerSet(id, 5);
    Hu3DModelPosSet(id, pos->x, pos->y, pos->z);
    Hu3DModelRotSet(id, 20.0f, 0.0f, 0.0f);
    this_->p.unk1C.x = 0.0f;
    this_->p.unk1C.y = 0.0f;
    this_->p.unk1C.z = 0.0f;
    this_->p.unk2C = 0.0f;
    this_->p.unk30 = 0;
    this_->p.count = 0;
    this_->scale = scale;
    this_->speed = speed;
    {
        HU3D_PARTICLE_DATA *data = this_->p.particle->data;
        HU3D_PARTICLE_DATA *end = this_->p.particle->data + this_->p.particle->maxCnt;
        s32 n;

        for (n = 0; data != end; data++, n++) {
            ((M709ParticleV *)this_)->respawn(data);
        }
    }
    M709_SET_CB(this_->cb, lbl_1_data_3F4);
    return this_;
}
#pragma cplusplus reset

M709RING *fn_1_2FE0(M709RING *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->p.vtbl = lbl_1_data_46C;
        if (thisP != 0) {
            thisP->p.vtbl = lbl_1_data_49C;
            thisP->p.particle->work = NULL;
            Hu3DModelKill(thisP->p.model);
            fn_1_28F28(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_306C(M709SPARK *thisP, HU3D_PARTICLE_DATA *data)
{
    Vec vel;
    const GXColor *color;

    data->time = 0;
    data->parManId = (RandNext() & 0xF) + 5;
    M709_VecSetD(&data->pos, fn_1_307CC(-5.0f, 5.0f), fn_1_307CC(-5.0f, 5.0f), fn_1_307CC(-5.0f, 5.0f));
    M709_VecSetD(&vel, (1.0 / 60.0) * M709_RANDSYM(M709_Percent(thisP->speed)),
                 (1.0 / 60.0) * M709_RANDSYM(M709_Percent(thisP->speed)),
                 (1.0 / 60.0) * M709_RANDSYM(M709_Percent(thisP->speed)));
    if (vel.x >= 0.0f && vel.x <= 1.5f) {
        vel.x += 1.0 / 30.0;
    }
    if (vel.x < 0.0f && vel.x >= -1.5f) {
        vel.x -= 1.0 / 30.0;
    }
    if (vel.y >= 0.0f && vel.y <= 1.5f) {
        vel.y += 1.0 / 30.0;
    }
    if (vel.y < 0.0f && vel.y >= -1.5f) {
        vel.y -= 1.0 / 30.0;
    }
    if (vel.z >= 0.0f && vel.z <= 1.5f) {
        vel.z += 1.0 / 30.0;
    }
    if (vel.z < 0.0f && vel.z >= -1.5f) {
        vel.z -= 1.0 / 30.0;
    }
    data->vel.x = vel.x;
    data->vel.y = vel.y;
    data->vel.z = vel.z;
    color = &lbl_1_rodata_604[RandNext() % 4];
    data->color = *color;
    data->scale = M709_Percent(thisP->scale);
    data->zRot = 0.017453292f * fn_1_30794(360.0f);
}

#pragma cplusplus on
extern "C" void fn_1_35E4(M709SPARK *this_)
{
    if (fn_1_1E688(&this_->cb)) {
        (((M709PtmfObj *)this_)->*(*(M709PTMFN0 *)&this_->cb))();
    }
    if (this_->p.done == 1) {
        delete (M709ParticleV *)this_;
    }
    this_->p.count++;
}
#pragma cplusplus reset

#pragma auto_inline off

#pragma cplusplus on
extern "C" void fn_1_3674(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M709ParticleV *obj = (M709ParticleV *)particle->work;

    obj->updateParticles(model, particle, mtx);
}
#pragma cplusplus off

#pragma auto_inline reset

void fn_1_36D0(M709SPARK *thisP, HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    HU3D_PARTICLE_DATA *data = particle->data;
    HU3D_PARTICLE_DATA *end = particle->data + particle->maxCnt;

    for (; data != end; data++) {
        PSVECAdd(&data->pos, &data->vel, &data->pos);
        data->color.a -= 2;
        data->scale += 0.01f;
        if (data->color.b < 0xFF) {
            data->color.b++;
        }
        if (data->color.a < 0xA2) {
            PSVECScale(&data->vel, &data->vel, 0.95f);
        }
        if (data->color.a < 2) {
            thisP->p.done = 1;
        }
    }
    DCStoreRangeNoSync(particle->data, particle->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

#pragma cplusplus on
extern "C" M709SPARK *fn_1_37CC(M709SPARK *this_, ANIMDATA *anim, Vec *pos, s32 maxCnt, f32 scale, f32 speed, s32 fade)
{
    s32 id;
    M709PARTICLE *base = &this_->p;

    M709_PARTICLE_INIT(base, anim, pos, maxCnt);
    this_->p.vtbl = lbl_1_data_454;
    id = (s16)this_->p.model;
    this_->p.particle = M709_PARTICLE(id);
    this_->p.particle->work = this_;
    this_->maxCnt = maxCnt;
    Hu3DParticleHookSet(id, fn_1_4144);
    Hu3DParticleBlendModeSet(id, 0);
    Hu3DModelLayerSet(id, 5);
    Hu3DModelPosSet(id, pos->x, pos->y, pos->z);
    Hu3DModelRotSet(id, 20.0f, 20.0f, 0.0f);
    this_->p.unk1C.x = 0.0f;
    this_->p.unk1C.y = 0.0f;
    this_->p.unk1C.z = 0.0f;
    this_->p.unk2C = 0.0f;
    this_->p.unk30 = 0;
    this_->p.count = 0;
    this_->scale = scale;
    this_->speed = speed;
    this_->fade = fade;
    {
        HU3D_PARTICLE_DATA *data = this_->p.particle->data;
        HU3D_PARTICLE_DATA *end = this_->p.particle->data + this_->p.particle->maxCnt;
        s32 n;

        for (n = 0; data != end; data++, n++) {
            ((M709ParticleV *)this_)->respawn(data);
        }
    }
    M709_SET_CB(this_->cb, lbl_1_data_400);
    return this_;
}
#pragma cplusplus reset

M709RING *fn_1_3A6C(M709RING *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->p.vtbl = lbl_1_data_454;
        if (thisP != 0) {
            thisP->p.vtbl = lbl_1_data_49C;
            thisP->p.particle->work = NULL;
            Hu3DModelKill(thisP->p.model);
            fn_1_28F28(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_3AF8(M709SPARK *thisP, HU3D_PARTICLE_DATA *data)
{
    Vec vel;
    const GXColor *color;

    data->time = 0;
    data->parManId = 0;
    M709_VecSetD(&data->pos, fn_1_307CC(-5.0f, 5.0f), fn_1_307CC(-5.0f, 5.0f), fn_1_307CC(-5.0f, 5.0f));
    M709_VecSetD(&vel, (1.0 / 60.0) * M709_RANDSYM(M709_Percent(thisP->speed / 2.0f)),
                 (1.0 / 60.0) * fn_1_307CC(-M709_Percent(thisP->speed), M709_Percent(2.0f * thisP->speed)),
                 (1.0 / 60.0) * M709_RANDSYM(M709_Percent(thisP->speed / 2.0f)));
    if (vel.x >= 0.0f && vel.x <= 1.0) {
        vel.x += 2.0;
    }
    if (vel.x < 0.0f && vel.x >= -1.0) {
        vel.x -= 2.0;
    }
    if (vel.y >= 0.0f && vel.y <= 1.0) {
        vel.y += 2.0;
    }
    if (vel.y < 0.0f && vel.y >= -1.0) {
        vel.y -= 2.0;
    }
    if (vel.z >= 0.0f && vel.z <= 1.0) {
        vel.z += 2.0;
    }
    if (vel.z < 0.0f && vel.z >= -1.0) {
        vel.z -= 2.0;
    }
    data->vel.x = vel.x;
    data->vel.y = vel.y;
    data->vel.z = vel.z;
    color = &lbl_1_rodata_62C[RandNext() % 3];
    data->color = *color;
    data->scale = M709_Percent(thisP->scale);
    data->zRot = 0.017453292f * fn_1_30794(360.0f);
}

#pragma cplusplus on
extern "C" void fn_1_40BC(M709SPARK *this_)
{
    if (fn_1_1E688(&this_->cb)) {
        (((M709PtmfObj *)this_)->*(*(M709PTMFN0 *)&this_->cb))();
    }
    if (this_->p.count == this_->maxCnt) {
        delete (M709ParticleV *)this_;
    }
}
#pragma cplusplus reset

#pragma auto_inline off

#pragma cplusplus on
extern "C" void fn_1_4144(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M709ParticleV *obj = (M709ParticleV *)particle->work;

    obj->updateParticles(model, particle, mtx);
}
#pragma cplusplus off

#pragma auto_inline reset

void fn_1_41A0(M709SPARK *thisP, HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    HU3D_PARTICLE_DATA *data = particle->data;
    HU3D_PARTICLE_DATA *end = particle->data + particle->maxCnt;

    for (; data != end; data++) {
        if (data->time != 0) {
            continue;
        }
        PSVECAdd(&data->pos, &data->vel, &data->pos);
        data->color.a -= thisP->fade;
        if (data->color.a < 0xA2) {
            PSVECScale(&data->vel, &data->vel, 0.96f);
        }
        if (data->color.a <= thisP->fade) {
            data->time = 1;
            thisP->p.count++;
        }
    }
    DCStoreRangeNoSync(particle->data, particle->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

#pragma cplusplus on
extern "C" M709SPARK *fn_1_4290(M709SPARK *this_, ANIMDATA *anim, Vec *pos, s32 maxCnt, f32 scale)
{
    s32 id;
    M709PARTICLE *base = &this_->p;

    M709_PARTICLE_INIT(base, anim, pos, maxCnt);
    this_->p.vtbl = lbl_1_data_43C;
    id = (s16)this_->p.model;
    this_->p.particle = M709_PARTICLE(id);
    this_->p.particle->work = this_;
    this_->maxCnt = maxCnt;
    Hu3DParticleHookSet(id, fn_1_47C4);
    Hu3DParticleBlendModeSet(id, 1);
    Hu3DModelLayerSet(id, 5);
    Hu3DModelPosSet(id, pos->x, pos->y, pos->z);
    Hu3DModelRotSet(id, 10.0f, 0.0f, 0.0f);
    this_->p.unk2C = 0.0f;
    this_->p.unk30 = 0;
    this_->p.count = 0;
    {
        f32 s = 100.0f * scale;

        this_->scale = s;
    }
    {
        HU3D_PARTICLE_DATA *data = this_->p.particle->data;
        HU3D_PARTICLE_DATA *end = this_->p.particle->data + this_->p.particle->maxCnt;
        s32 n;

        for (n = 0; data != end; data++, n++) {
            ((M709ParticleV *)this_)->respawn(data);
        }
    }
    M709_SET_CB(this_->cb, lbl_1_data_40C);
    return this_;
}
#pragma cplusplus reset

M709BURST *fn_1_4508(M709BURST *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->p.vtbl = lbl_1_data_43C;
        if (thisP != 0) {
            thisP->p.vtbl = lbl_1_data_49C;
            thisP->p.particle->work = NULL;
            Hu3DModelKill(thisP->p.model);
            fn_1_28F28(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_4594(M709SPARK *thisP, HU3D_PARTICLE_DATA *data)
{
    f64 x, y, z;
    f64 vy;
    const GXColor *color;

    data->time = 0;
    data->parManId = 0;
    z = fn_1_307CC(-50.0f, 50.0f);
    y = fn_1_307CC(-50.0f, 50.0f);
    x = fn_1_307CC(-50.0f, 50.0f);
    data->pos.x = x;
    data->pos.y = y;
    data->pos.z = z;
    vy = 3.3333333333333335;
    data->vel.x = 0.0f;
    data->vel.y = vy;
    data->vel.z = 0.0f;
    color = &lbl_1_rodata_640[RandNext() % 4];
    data->color = *color;
    data->scale = 5.0f;
    data->zRot = 0.017453292f * fn_1_30794(360.0f);
}

#pragma cplusplus on
extern "C" void fn_1_473C(M709SPARK *this_)
{
    if (fn_1_1E688(&this_->cb)) {
        (((M709PtmfObj *)this_)->*(*(M709PTMFN0 *)&this_->cb))();
    }
    if (this_->p.count >= this_->maxCnt) {
        delete (M709ParticleV *)this_;
    }
}
#pragma cplusplus reset

#pragma auto_inline off

#pragma cplusplus on
extern "C" void fn_1_47C4(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M709ParticleV *obj = (M709ParticleV *)particle->work;

    obj->updateParticles(model, particle, mtx);
}
#pragma cplusplus off

#pragma auto_inline reset

void fn_1_4820(M709SPARK *thisP, HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    HU3D_PARTICLE_DATA *data = particle->data;
    HU3D_PARTICLE_DATA *end = particle->data + particle->maxCnt;

    for (; data != end; data++) {
        if (data->time <= 1) {
            data->pos.y += data->vel.y;
        }
        if (data->time == 0) {
            data->scale += 1.0;
            if (data->scale >= thisP->scale) {
                data->time = 1;
            }
        }
        if (data->time == 1) {
            data->scale -= 1.0;
            if (data->scale <= 1.0) {
                data->time = 2;
                data->color.a = 0;
                thisP->p.count++;
            }
        }
    }
    DCStoreRangeNoSync(particle->data, particle->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

M709CIRCLE *fn_1_4958(M709CIRCLE *thisP, ANIMDATA *anim, Vec *pos, s32 maxCnt, s32 layer, s32 unk7C, f32 duration, s32 color)
{
    s32 id;
    f32 rot;
    M709PARTICLE *base = &thisP->p;

    M709_PARTICLE_INIT(base, anim, pos, maxCnt);
    thisP->p.vtbl = lbl_1_data_424;
    thisP->time = 0.0f;
    thisP->duration = duration;
    thisP->unk7C = unk7C;
    thisP->alive = maxCnt;
    thisP->color = color;
    thisP->started = 0;
    id = (s16)thisP->p.model;
    thisP->p.particle = M709_PARTICLE(id);
    thisP->p.particle->work = thisP;
    Hu3DParticleHookSet(id, fn_1_5128);
    Hu3DParticleBlendModeSet(id, 1);
    Hu3DModelAttrSet(id, 1);
    Hu3DModelLayerSet(id, layer);
    Hu3DModelPosSet(id, pos->x, pos->y, pos->z);
    rot = fn_1_307CC(0.0f, 360.0f);
    Hu3DModelRotSet(id, 20.0f, rot, 0.0f);
    Hu3DModelCameraSet(id, 1);
    {
        HU3D_PARTICLE_DATA *data = thisP->p.particle->data;
        HU3D_PARTICLE_DATA *end = thisP->p.particle->data + thisP->p.particle->maxCnt;
        s32 n;

        for (n = 0; data != end; data++, n++) {
            fn_1_4C58(thisP, data, id, n, thisP->color);
        }
    }
    thisP->p.unk1C.x = 0.0f;
    thisP->p.unk1C.y = 0.0f;
    thisP->p.unk1C.z = 0.0f;
    thisP->p.unk2C = 0.0f;
    thisP->p.unk30 = 0;
    thisP->p.count = 0;
    M709_SET_CB(thisP->cb, lbl_1_data_418);
    return thisP;
}

/* Particles 0-35 form a ring of radius 50 (accel.x radius, accel.y angle in degrees); 36-47 are rays. */
void fn_1_4C58(M709CIRCLE *thisP, HU3D_PARTICLE_DATA *data, s16 model, s32 n, s32 color)
{
    u8 i = n;

    Hu3DModelAttrReset(model, 1);
    data->time = i;
    data->parManId = 0;
    if (data->time <= 35) {
        data->accel.y = i * 10;
        data->accel.x = 50.0f;
        data->pos.x = data->accel.x * cos(M_PI * data->accel.y / 180.0);
        data->pos.y = 0.0f;
        data->pos.z = data->accel.x * sin(M_PI * data->accel.y / 180.0);
        data->color.r = lbl_1_rodata_660[color - 1][0].r;
        data->color.g = lbl_1_rodata_660[color - 1][0].g;
        data->color.b = lbl_1_rodata_660[color - 1][0].b;
        data->color.a = lbl_1_rodata_660[color - 1][0].a;
        data->scale = 50.0f;
        data->zRot = 0.017453292f * fn_1_30794(360.0f);
    } else {
        data->vel.x = fn_1_307CC(34.0f, 68.0f);
        data->vel.y = 0.0f;
        data->accel.x = 50.0f;
        data->accel.y = (i - 36) * 30;
        data->pos.x = data->accel.x * cos(M_PI * data->accel.y / 180.0);
        data->pos.y = 0.0f;
        data->pos.z = data->accel.x * sin(M_PI * data->accel.y / 180.0);
        data->color.r = lbl_1_rodata_660[color - 1][1].r;
        data->color.g = lbl_1_rodata_660[color - 1][1].g;
        data->color.b = lbl_1_rodata_660[color - 1][1].b;
        data->color.a = lbl_1_rodata_660[color - 1][1].a;
        data->scale = 50.0f;
    }
    data->vel.z = 0.0f;
    i++;
    if (i >= 48) {
        i = 0;
    }
}

M709RING *fn_1_4FCC(M709RING *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->p.vtbl = lbl_1_data_424;
        if (thisP != 0) {
            thisP->p.vtbl = lbl_1_data_49C;
            thisP->p.particle->work = NULL;
            Hu3DModelKill(thisP->p.model);
            fn_1_28F28(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma cplusplus on
extern "C" void fn_1_5058(M709CIRCLE *this_)
{
    if (fn_1_1E688(&this_->cb)) {
        (((M709PtmfObj *)this_)->*(*(M709PTMFN0 *)&this_->cb))();
    }
    if (this_->alive == 0) {
        delete (M709ParticleV *)this_;
    }
    this_->p.count++;
    this_->time += 1.0 / 60.0;
    if (!(this_->duration > this_->time)) {
        this_->started = 1;
        Hu3DModelAttrReset(this_->p.model, 1);
    }
}
#pragma cplusplus reset

#pragma auto_inline off

#pragma cplusplus on
extern "C" void fn_1_5128(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M709ParticleV *obj = (M709ParticleV *)particle->work;

    obj->updateParticles(model, particle, mtx);
}
#pragma cplusplus off

#pragma auto_inline reset

void fn_1_5184(M709CIRCLE *thisP, HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    HU3D_PARTICLE_DATA *data = particle->data;
    HU3D_PARTICLE_DATA *end = particle->data + particle->maxCnt;

    if (thisP->started == 1) {
        for (; data != end; data++) {
            if (data->time <= 35) {
                fn_1_5230(thisP, data);
            } else {
                fn_1_53B4(thisP, data);
            }
        }
    }
    DCStoreRangeNoSync(particle->data, particle->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* Ring particle: widens and fades out; vel.z is set to 1 once it is gone. */
void fn_1_5230(M709CIRCLE *thisP, HU3D_PARTICLE_DATA *data)
{
    if (data->vel.z == 1.0f) {
        return;
    }
    switch (data->parManId) {
    case 0:
        if (data->color.a >= 1) {
            data->color.a--;
        }
        if (data->accel.x <= 400.0f) {
            data->accel.x += 10.0f;
        } else if (data->vel.z == 0.0f) {
            data->color.a = 0;
            data->vel.z = 1.0f;
            thisP->alive--;
        }
        break;
    }
    if (data->accel.y >= 360.0f) {
        data->accel.y = 0.0f;
    }
    data->pos.x = data->accel.x * cos(M_PI * data->accel.y / 180.0);
    data->pos.z = data->accel.x * sin(M_PI * data->accel.y / 180.0);
}

/* Ray particle: fades in up to vel.x, then out (vel.y is the phase) while pulsing in size. */
void fn_1_53B4(M709CIRCLE *thisP, HU3D_PARTICLE_DATA *data)
{
    if (data->vel.z == 1.0f) {
        return;
    }
    if (data->vel.y == 0.0f) {
        data->color.a += 8;
        if (data->color.a >= data->vel.x) {
            data->vel.y = 1.0f;
        }
    } else if (data->vel.y == 1.0f) {
        data->color.a -= 2;
        if (data->color.a <= 2) {
            data->vel.z = 1.0f;
            data->color.a = 0;
            thisP->alive--;
        }
    }
    if (data->accel.x <= 400.0f) {
        data->accel.x += 4.0f;
    }
    if (data->parManId == 0) {
        data->scale += 20.0f;
        if (data->scale >= 100.0f) {
            data->parManId = 1;
        }
    }
    if (data->parManId == 1) {
        data->scale -= 20.0f;
        if (data->scale <= 50.0f) {
            data->parManId = 0;
        }
    }
    data->pos.x = data->accel.x * cos(M_PI * data->accel.y / 180.0);
    data->pos.z = data->accel.x * sin(M_PI * data->accel.y / 180.0);
}

void fn_1_55F4(void)
{
}

void fn_1_55F8(void)
{
}

void fn_1_55FC(void)
{
}

#pragma dont_inline on
M709_HEADER_SINIT(fn_1_5600, lbl_1_bss_18, lbl_1_bss_1C, lbl_1_data_280, lbl_1_data_2B0, lbl_1_data_310)
#pragma dont_inline reset

ANIMDATA *fn_1_5E70(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    HuSprAnimLock(anim);
    return anim;
}

/* Effect manager (bss_20): loads the six particle textures used by the spawn helpers below. */
M709INTVEC *fn_1_5EBC(M709INTVEC *thisP)
{
    M709INTVEC *self;
    M709INTVEC *vec;
    s32 i;

    lbl_1_bss_20 = thisP;
    self = thisP;
    vec = self;
    vec->unk0 = 0;
    vec->count = 0;
    vec->data = 0;
    for (i = 0; i < 6; i++) {
        s32 dataNum = lbl_1_rodata_730[i];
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
        dp = &thisP->data;
        at = *dp + thisP->count;
        VecInsert(thisP, at, 1, (s32 *)&val2);
    }
    return thisP;
}

M709INTVEC *fn_1_5F98(M709INTVEC *thisP, s16 del)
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

M709INTVEC *fn_1_602C(M709INTVEC *thisP, s16 del)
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

M709INTVEC *fn_1_60B8(M709INTVEC *thisP, s16 del)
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
        if (thisP != 0) {
            lbl_1_bss_20 = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Spawns a spark burst (texture 0). */
void fn_1_616C(M709INTVEC *mgr, Vec *pos, s32 maxCnt, f32 scale, f32 speed, s32 fade)
{
    M709SPARK *obj = OpNew(sizeof(M709SPARK));

    if (obj != 0) {
        s32 **dp = &mgr->data;
        s32 *at = *dp;
        s32 *it = at;

        obj = fn_1_22DC(obj, (ANIMDATA *)*it, pos, maxCnt, scale, speed, fade);
    }
}

/* Spawns a glitter cloud (texture 1). */
void fn_1_6208(M709INTVEC *mgr, Vec *pos, s32 maxCnt, f32 scale, f32 speed)
{
    M709SPARK *obj = OpNew(sizeof(M709SPARK));

    if (obj != 0) {
        s32 **dp = &mgr->data;
        s32 *at = *dp + 1;
        s32 *it = at;

        obj = fn_1_2D4C(obj, (ANIMDATA *)*it, pos, maxCnt, scale, speed);
    }
}

/* Spawns a fountain of sparks (texture 0). */
void fn_1_62A0(M709INTVEC *mgr, Vec *pos, s32 maxCnt, f32 scale, f32 speed, s32 fade)
{
    M709SPARK *obj = OpNew(sizeof(M709SPARK));

    if (obj != 0) {
        s32 **dp = &mgr->data;
        s32 *at = *dp;
        s32 *it = at;

        obj = fn_1_37CC(obj, (ANIMDATA *)*it, pos, maxCnt, scale, speed, fade);
    }
}

/* Spawns rising bubbles (texture 4). */
void fn_1_633C(M709INTVEC *mgr, Vec *pos, s32 maxCnt, f32 scale)
{
    M709SPARK *obj = OpNew(sizeof(M709SPARK));

    if (obj != 0) {
        s32 **dp = &mgr->data;
        s32 *at = *dp + 4;
        s32 *it = at;

        obj = fn_1_4290(obj, (ANIMDATA *)*it, pos, maxCnt, scale);
    }
}

/* Spawns the ring-and-rays effect (texture 5). */
void fn_1_63CC(M709INTVEC *mgr, Vec *pos, s32 maxCnt, s32 layer, s32 unk7C, f32 duration, s32 color)
{
    M709CIRCLE *obj = OpNew(sizeof(M709CIRCLE));

    if (obj != 0) {
        s32 **dp = &mgr->data;
        s32 *at = *dp + 5;
        s32 *it = at;

        obj = fn_1_4958(obj, (ANIMDATA *)*it, pos, maxCnt, layer, unk7C, duration, color);
    }
}

M709INTVEC *fn_1_6474(M709INTVEC *thisP, s16 del)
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
void VecInsert(M709INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val)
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
    M709INTVEC *volatile av;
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
        M709INTVEC *volatile vt = vec;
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
        M709INTVEC *volatile cv = vec;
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
        M709INTVEC *volatile ca = vec;
        M709INTVEC *volatile cb;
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
        M709INTVEC *volatile av0 = vec;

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
        M709INTVEC *volatile cp = vec;

        cp->unk0 = cap;
    }
}
#pragma dont_inline on

#pragma dont_inline off
M709INTVEC *fn_1_68B0(M709INTVEC *thisP, s16 del)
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


#pragma dont_inline off
ANIMDATA *fn_1_690C(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    return anim;
}
#pragma dont_inline reset


#pragma dont_inline on

M709GAMEDATA *fn_1_6950(M709GAMEDATA *thisP)
{
    M709GAMEDATA *self;
    M709INTVEC *vecA;
    M709INTVEC *vecB;
    M709INTVEC *vecB2;

    GameDataPtr = thisP;
    self = thisP;
    vecA = &self->vecA;
    vecA->unk0 = 0;
    vecA->count = 0;
    vecA->data = 0;
    vecB = &thisP->vecB;
    vecB2 = vecB;
    vecB2->unk0 = 0;
    vecB2->count = 0;
    vecB2->data = 0;
    return thisP;
}

#pragma dont_inline off

M709INTVEC *fn_1_69C8(M709INTVEC *thisP, s16 del)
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

M709INTVEC *fn_1_6A5C(M709INTVEC *thisP, s16 del)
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

M709INTVEC *fn_1_6AE8(M709INTVEC *thisP, s16 del)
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

M709INTVEC *fn_1_6B7C(M709INTVEC *thisP, s16 del)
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

M709GAMEDATA *fn_1_6C08(M709GAMEDATA *thisP, s16 del)
{
    if (thisP != 0) {
        if (&thisP->vecB != 0) {
            if (&thisP->vecB != 0) {
                if (&thisP->vecB != 0) {
                    s32 *const *p = &thisP->vecB.data;

                    if (*p != 0) {
                        s32 **q = &thisP->vecB.data;
                        s32 *d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        if (thisP != 0) {
            if (thisP != 0) {
                if (thisP != 0) {
                    s32 *const *p = &thisP->vecA.data;

                    if (*p != 0) {
                        s32 **q = &thisP->vecA.data;
                        s32 *d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        if (thisP != 0) {
            GameDataPtr = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Game_Setup helpers: each creates one singleton (the constructors register themselves). */
void fn_1_6CF0(void *data)
{
    M709CAMERA *obj = OpNew(sizeof(M709CAMERA));

    if (obj != 0) {
        obj = fn_1_1568C(obj);
    }
}

void fn_1_6D34(void *data)
{
    M709STAGE *obj = OpNew(sizeof(M709STAGE));

    if (obj != 0) {
        obj = fn_1_D12C(obj);
    }
}

void fn_1_6D78(void *data)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        M709PLAYER *obj = OpNew(sizeof(M709PLAYER));

        if (obj != 0) {
            obj = fn_1_114D0(obj, i);
        }
    }
}

void fn_1_6DDC(void *data)
{
    M709TRAPMARKS *obj = OpNew(sizeof(M709TRAPMARKS));

    if (obj != 0) {
        obj = fn_1_1824C(obj);
    }
}

void Game_InitE(void *data)
{
    void *obj = OpNew(0x2C);

    if (obj != 0) {
        obj = fn_1_1682C(obj);
    }
}

void fn_1_6E64(void *data)
{
    M709LIGHT *obj = OpNew(0xB4);

    if (obj != 0) {
        obj = fn_1_B940(obj);
    }
}

#pragma dont_inline off

M709GAMEDATA *fn_1_6EA8(M709GAMEDATA *thisP, s16 del)
{
    if (thisP != 0) {
        GameDataPtr = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
M709_HEADER_SINIT(fn_1_6F04, lbl_1_bss_28, lbl_1_bss_2C, lbl_1_data_4F0, lbl_1_data_520, lbl_1_data_580)
#pragma dont_inline reset

M709GAME *fn_1_7774(M709GAME *thisP)
{
    s32 i;
    u8 *holder4;
    u8 *holder3;
    u8 *holder2;
    u8 *holder;

    GameShell_ctor(&thisP->shell);
    ThreadObj_ctor(thisP->thread, 0x8000);
    fn_1_24590(&thisP->broadcasterVtbl);
    thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_7AC;
    *(void **)thisP->thread = lbl_1_data_7AC + 0x18;
    thisP->broadcasterVtbl = lbl_1_data_7AC + 0x28;
    thisP->broadcasterFlag = 0;
    holder = OpNew(0x4C);
    if (holder != 0) {
        holder2 = holder;
        fn_1_23E64(holder2);
        fn_1_28F94((M709REG *)(holder2 + 4));
        fn_1_6950((M709GAMEDATA *)(holder2 + 0x34));
        holder3 = holder2;
        holder = holder3;
    }
    holder4 = holder;
    thisP->broadcasterData = holder4;
    fn_1_24698(&thisP->broadcasterVtbl, 0);
    fn_1_19664(3);
    for (i = 0; i < 4; i++) {
        fn_1_19604((u16)lbl_1_rodata_A18[i], 0x30, 0x50, 1.2f);
    }
    return thisP;
}

M709GAME *fn_1_7894(M709GAME *thisP, s16 del)
{
    u8 *holder;

    if (thisP != 0) {
        thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_7AC;
        *(void **)thisP->thread = lbl_1_data_7AC + 0x18;
        thisP->broadcasterVtbl = lbl_1_data_7AC + 0x28;
        if (&thisP->broadcasterData != 0) {
            holder = thisP->broadcasterData;
            if (holder != 0) {
                fn_1_6C08((M709GAMEDATA *)(holder + 0x34), -1);
                fn_1_290A4(holder + 4, -1);
                fn_1_23F38(holder, -1);
                OpDelete(holder);
            }
        }
        fn_1_245AC(&thisP->broadcasterVtbl, 0);
        fn_1_313D4(thisP->thread, 0);
        GameShell_dtor(&thisP->shell, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Builds every game object: effects, timer, maze and the four player runners. */
void fn_1_797C(M709GAME *game)
{
    void *data;
    void *t1;
    void *t2;
    M709MAZE *maze;

    RandSeed(OSGetTick());
    t1 = GameDataPtr;
    t2 = t1;
    data = t2;
    fn_1_6CF0(data);
    fn_1_6D34(data);
    fn_1_6E64(data);
    fn_1_6DDC(data);
    Game_InitE(data);
    fn_1_6D78(data);
    maze = OpNew(sizeof(M709MAZE));
    if (maze != 0) {
        maze = fn_1_87F4(maze);
    }
}

void fn_1_7A24(M709GAME *thisP)
{
    ThreadResume(thisP->thread, 0);
    EngineUpdateA();
    EngineUpdateB();
    MgActorExec();
}

#pragma cplusplus on
/* C++ view of the game object: the thread base sits at +0x30 (the upcast null-checks). */
struct M709GameThread {
    u8 data[0x368 - 0x30];
};
struct M709GameShellBase {
    u8 data[0x30];
};
struct M709GameCpp : M709GameShellBase, M709GameThread {
};

/* Main sequence, run on the game thread: intro, race until somebody reaches the goal or time runs
 * out, then the result jingle and the return to the board. */
extern "C" void Game_Run(M709GAME *game)
{
    M709MAZE *maze;
    s32 se;
    s32 bgm;
    s32 i;
    s32 j;
    s32 k;
    s32 n;
    M709MAZE *tmp;
    M709MAZE *tmp2;

    tmp = lbl_1_bss_8;
    tmp2 = tmp;
    maze = tmp2;
    se = fn_1_19584(0x539);
    WipeFadeIn();
    while ((u8)WipeStatGet()) {
        ThreadYield(game->thread, 0);
    }
    SeqLog(0, 0, 0.0f);
    for (i = 0; i < SecToFrames(4); i++) {
        ThreadYield(game->thread, 0);
    }
    GameShell_FadeOutWait((M709GameThread *)(M709GameCpp *)game);
    SeqLog(0, 1, 0.0f);
    fn_1_195AC(se);
    GameShell_FadeInWait((M709GameThread *)(M709GameCpp *)game);
    SeqLog(0, 2, 0.0f);
    GameShell_MesStart();
    bgm = HuAudBGMPlay(0x38);
    while (!GameShell_MesDone()) {
        ThreadYield(game->thread, 0);
    }
    SeqLog(0, 3, 0.0f);
    while (fn_1_7DC4(game) == 0) {
        ThreadYield(game->thread, 0);
    }
    SeqLog(0, 5, 0.0f);
    SeqLog(0, 6, 0.0f);
    HuAudSStreamFadeOut(bgm, 1000);
    GameShell_MesFinish();
    for (j = 0; j < SecToFramesF(1.0); j++) {
        ThreadYield(game->thread, 0);
    }
    SeqLog(0, 7, 0.0f);
    while (!GameShell_MesDone()) {
        ThreadYield(game->thread, 0);
    }
    if (maze->unk110 != 0) {
        GameShell_FadeOutWait((M709GameThread *)(M709GameCpp *)game);
        SeqLog(0, 8, 0.0f);
        GameShell_FadeInWait((M709GameThread *)(M709GameCpp *)game);
    } else {
        for (k = 0; k < SecToFramesF(2.0); k++) {
            ThreadYield(game->thread, 0);
        }
    }
    SeqLog(0, 9, 0.0f);
    if (maze->unk110 >= 1) {
        HuAudJinglePlay(0x68);
    } else {
        HuAudJinglePlay(0x6A);
    }
    GameShell_ShowResult();
    for (n = 0; n < lbl_1_bss_48; n++) {
        ThreadYield(game->thread, 0);
    }
    GameShell_Finish();
    while (1) {
        ThreadYield(game->thread, -1);
    }
}
#pragma cplusplus reset

/* Race end check: any runner at the goal wins (registered with the shell), otherwise the race ends
 * when the timer runs out. */
u8 fn_1_7DC4(M709GAME *game)
{
    M709MAZE *maze;
    M709TIMER *timer;
    M709MAZE *tmp = lbl_1_bss_8;
    M709MAZE *tmp2;
    M709TIMER *t1;
    M709TIMER *t2;
    u8 done;
    s32 i;

    tmp2 = tmp;
    maze = tmp2;
    t1 = lbl_1_bss_34;
    t2 = t1;
    timer = t2;
    done = 0;
    for (i = 0; i < 4; i++) {
        M709RUNNER *r = &maze->runner[i];

        if (r->goal) {
            maze->unk118 = 1;
            maze->unk10C = i;
            maze->unk110++;
            r->unk38 = 1;
            done = 1;
            GameShell_WinnerAdd(i);
        }
    }
    if (done) {
        return 1;
    }
    return Timer_DoneCheck(timer);
}

void fn_1_7E90(void)
{
}

/* Event broadcaster handler: no events are used. */
void fn_1_7E94(void *thisP, M709MSG *msg)
{
    switch (msg->type) {
    case 0:
        break;
    }
}

u8 **fn_1_7EA8(u8 **thisP, s16 del)
{
    u8 *holder;

    if (thisP != 0) {
        holder = *thisP;
        if (holder != 0) {
            fn_1_6C08((M709GAMEDATA *)(holder + 0x34), -1);
            fn_1_290A4(holder + 4, -1);
            fn_1_23F38(holder, -1);
            OpDelete(holder);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
void fn_1_7F34(void)
{
    lbl_1_bss_40 = 120;
    lbl_1_bss_44 = 210;
    lbl_1_bss_48 = 210;
    M709_HEADER_INIT(lbl_1_bss_4C, lbl_1_bss_50, lbl_1_data_650, lbl_1_data_680, lbl_1_data_6E0)
}
#pragma dont_inline reset

asm void fn_1_87D4(void)
{
    nofralloc
    subi r3, r3, 0x30
    b Game_Run
}

asm void fn_1_87DC(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_7894
}

asm void fn_1_87E4(void)
{
    nofralloc
    subi r3, r3, 0x368
    b fn_1_7E94
}

asm void fn_1_87EC(void)
{
    nofralloc
    subi r3, r3, 0x368
    b fn_1_7894
}

/* Maze state constructor: registers the singleton, builds the rooms and runners. */
M709MAZE *fn_1_87F4(M709MAZE *thisP)
{
    M709INTVEC *vec;
    M709INTVEC *v2;

    fn_1_28E4C(thisP, 7);
    {
        /* downcast from the players base back to the maze */
        u8 *base = (u8 *)&thisP->players;

        if (base != 0) {
            base -= M709_OFFSETOF(M709MAZE, players);
        }
        lbl_1_bss_8 = (M709MAZE *)base;
    }
    thisP->vtbl = lbl_1_data_988;
    v2 = &thisP->players;
    vec = v2;
    vec->unk0 = 0;
    vec->count = 0;
    vec->data = 0;
    fn_1_8B34(thisP);
    fn_1_9280(thisP);
    fn_1_A444(thisP);
    thisP->unk10C = 99;
    thisP->unk110 = 0;
    thisP->frame = 0;
    thisP->unk118 = 0;
    M709_SET_CB(thisP->cb, lbl_1_data_94C);
    return thisP;
}

M709INTVEC *fn_1_88FC(M709INTVEC *thisP, s16 del)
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

M709INTVEC *fn_1_8990(M709INTVEC *thisP, s16 del)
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

M709MAZE *fn_1_8A1C(M709MAZE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_988;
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
            lbl_1_bss_8 = NULL;
        }
        fn_1_28F28(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_8AF8(M709MAZE *thisP)
{
    fn_1_8DE8(thisP);
    thisP->frame++;
}

/* Registers the four player actors and puts every runner in the start room. */
/* Player position getter (returns the vector by value). */
static inline Vec M709_PlayerPos(M709PLAYER *player)
{
    return player->pos;
}

/* vector<T *> accessors: element address, storage reference and end(). */
static inline s32 *M709_IntVecAt(M709INTVEC *vec, s32 i)
{
    return &vec->data[i];
}

static inline M709PLAYER **M709_PlayerVecAt(M709INTVEC *vec, s32 i)
{
    return (M709PLAYER **)M709_IntVecAt(vec, i);
}

static inline s32 **M709_IntVecData(M709INTVEC *vec)
{
    return &vec->data;
}

static inline s32 *M709_IntVecEnd(M709INTVEC *vec)
{
    return *M709_IntVecData(vec) + vec->count;
}

void fn_1_8B34(M709MAZE *thisP)
{
    M709INTVEC list;
    s32 i;
    M709INTVEC *vec;
    s32 j;
    M709INTVEC *v0;
    void *d;

    v0 = &list;
    vec = v0;
    vec->unk0 = 0;
    vec->count = 0;
    vec->data = 0;
    fn_1_29A98(1, &list);
    for (i = 0; i < 4; i++) {
        M709RUNNER *r = &thisP->runner[i];
        Vec pos;
        M709PLAYER *player;

        player = *M709_PlayerVecAt(&list, i);
        pos = M709_PlayerPos(player);

        r->pos.x = pos.x;
        r->pos.y = pos.y;
        r->pos.z = pos.z;
        r->roomPos.x = lbl_1_rodata_D40[0].x;
        r->roomPos.y = lbl_1_rodata_D40[0].y;
        r->roomPos.z = lbl_1_rodata_D40[0].z;
        r->unk38 = 0;
        r->unk2C = player->playerNo;
        r->roomNo = 3;
        r->prevNo = 0;
        r->sentBack = 0;
        r->goal = 0;
        VecInsert(&thisP->players, M709_IntVecEnd(&thisP->players), 1, (s32 *)&player);
        for (j = 0; j < 16; j++) {
            thisP->flags[i][j] = 0;
        }
    }
    if (list.data != 0) {
        d = list.data;
        OpDelete(d);
    }
}

M709INTVEC *fn_1_8CC8(M709INTVEC *thisP, s16 del)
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

M709INTVEC *fn_1_8D5C(M709INTVEC *thisP, s16 del)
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

/* Tracks every runner and snaps its room centre to the room it has entered. */
void fn_1_8DE8(M709MAZE *thisP)
{
    M709INTVEC list;
    M709INTVEC *vec;
    s32 i;
    s32 j;
    M709INTVEC *v0;
    void *d;

    v0 = &list;
    vec = v0;
    vec->unk0 = 0;
    vec->count = 0;
    vec->data = 0;
    fn_1_29A98(1, &list);
    for (i = 0; i < 4; i++) {
        M709RUNNER *r = &thisP->runner[i];
        M709PLAYER **pe;
        M709PLAYER *player;
        M709PLAYER **pe2;
        Vec pos;

        pe = &((M709PLAYER **)list.data)[i];
        pe2 = pe;
        player = *pe2;
        pos = player->pos;

        r->pos.x = pos.x;
        r->pos.y = pos.y;
        r->pos.z = pos.z;
        for (j = 0; j < M709_ROOMS; j++) {
            if (100.0 <= sqrt(PSVECSquareDistance(&r->roomPos, (Vec *)&lbl_1_rodata_D40[j]))
                && 200.0 >= sqrt(PSVECSquareDistance(&r->pos, (Vec *)&lbl_1_rodata_D40[j]))) {
                r->roomPos.x = lbl_1_rodata_D40[j].x;
                r->roomPos.y = lbl_1_rodata_D40[j].y;
                r->roomPos.z = lbl_1_rodata_D40[j].z;
            }
        }
    }
    if (list.data != 0) {
        d = list.data;

        OpDelete(d);
    }
}

#pragma dont_inline on
M709PLAYER *fn_1_9230(M709MAZE *thisP, u32 i)
{
    M709PLAYER **p = (M709PLAYER **)fn_1_AFFC(&thisP->players, i);

    return *p;
}
#pragma dont_inline reset

void fn_1_9274(void)
{
}

void fn_1_9278(void)
{
}

void fn_1_927C(void)
{
}

/* Builds the four identical mazes: room centres, the door graph, then a backup copy. */
#pragma push
#pragma dont_inline off
static void M709_VecSet(Vec *dst, Vec *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

static void M709_VecSetXYZ(Vec *dst, f32 x, f32 y, f32 z)
{
    dst->x = x;
    dst->y = y;
    dst->z = z;
}

static void M709_ColorSet(GXColor *dst, GXColor *src)
{
    dst->r = src->r;
    dst->g = src->g;
    dst->b = src->b;
    dst->a = src->a;
}

static void M709_RoomCopy(M709ROOM *dst, M709ROOM *src)
{
    dst->index = src->index;
    dst->hintGood = src->hintGood;
    dst->hintBad = src->hintBad;
    dst->pos = src->pos;
    dst->door[0].dest = src->door[0].dest;
    dst->door[0].unk4 = src->door[0].unk4;
    dst->door[1].dest = src->door[1].dest;
    dst->door[1].unk4 = src->door[1].unk4;
    dst->door[2].dest = src->door[2].dest;
    dst->door[2].unk4 = src->door[2].unk4;
    dst->door[3].dest = src->door[3].dest;
    dst->door[3].unk4 = src->door[3].unk4;
}
#pragma pop
void fn_1_9280(M709MAZE *thisP)
{
    s32 p;
    s32 j;
    s32 k;

    for (p = 0; p < 4; p++) {
        for (j = 0; j < M709_ROOMS; j++) {
            M709_VecSet(&thisP->rooms[p][j].pos, (Vec *)&lbl_1_rodata_D40[j]);
            thisP->rooms[p][j].index = j;
            thisP->rooms[p][j].hintGood = -1;
            thisP->rooms[p][j].hintBad = -1;
            thisP->kind[p][j] = lbl_1_rodata_104C[j];
        }
        thisP->rooms[p][0].door[0].dest = NULL;
        thisP->rooms[p][0].door[1].dest = &thisP->rooms[p][3];
        thisP->rooms[p][0].door[2].dest = NULL;
        thisP->rooms[p][0].door[3].dest = NULL;
        thisP->rooms[p][1].door[0].dest = NULL;
        thisP->rooms[p][1].door[1].dest = &thisP->rooms[p][8];
        thisP->rooms[p][1].door[2].dest = &thisP->rooms[p][2];
        thisP->rooms[p][1].door[3].dest = NULL;
        thisP->rooms[p][2].door[0].dest = &thisP->rooms[p][1];
        thisP->rooms[p][2].door[1].dest = &thisP->rooms[p][9];
        thisP->rooms[p][2].door[2].dest = &thisP->rooms[p][3];
        thisP->rooms[p][2].door[3].dest = NULL;
        thisP->rooms[p][3].door[0].dest = &thisP->rooms[p][2];
        thisP->rooms[p][3].door[1].dest = &thisP->rooms[p][10];
        thisP->rooms[p][3].door[2].dest = &thisP->rooms[p][4];
        thisP->rooms[p][3].door[3].dest = NULL;
        thisP->rooms[p][4].door[0].dest = &thisP->rooms[p][3];
        thisP->rooms[p][4].door[1].dest = &thisP->rooms[p][6];
        thisP->rooms[p][4].door[2].dest = &thisP->rooms[p][5];
        thisP->rooms[p][4].door[3].dest = NULL;
        thisP->rooms[p][5].door[0].dest = &thisP->rooms[p][4];
        thisP->rooms[p][5].door[1].dest = &thisP->rooms[p][7];
        thisP->rooms[p][5].door[2].dest = NULL;
        thisP->rooms[p][5].door[3].dest = NULL;
        thisP->rooms[p][6].door[0].dest = NULL;
        thisP->rooms[p][6].door[1].dest = &thisP->rooms[p][11];
        thisP->rooms[p][6].door[2].dest = &thisP->rooms[p][7];
        thisP->rooms[p][6].door[3].dest = NULL;
        thisP->rooms[p][7].door[0].dest = &thisP->rooms[p][6];
        thisP->rooms[p][7].door[1].dest = &thisP->rooms[p][15];
        thisP->rooms[p][7].door[2].dest = NULL;
        thisP->rooms[p][7].door[3].dest = &thisP->rooms[p][5];
        thisP->rooms[p][8].door[0].dest = NULL;
        thisP->rooms[p][8].door[1].dest = &thisP->rooms[p][16];
        thisP->rooms[p][8].door[2].dest = NULL;
        thisP->rooms[p][8].door[3].dest = &thisP->rooms[p][1];
        thisP->rooms[p][9].door[0].dest = &thisP->rooms[p][8];
        thisP->rooms[p][9].door[1].dest = NULL;
        thisP->rooms[p][9].door[2].dest = NULL;
        thisP->rooms[p][9].door[3].dest = NULL;
        thisP->rooms[p][10].door[0].dest = NULL;
        thisP->rooms[p][10].door[1].dest = &thisP->rooms[p][13];
        thisP->rooms[p][10].door[2].dest = &thisP->rooms[p][11];
        thisP->rooms[p][10].door[3].dest = &thisP->rooms[p][3];
        thisP->rooms[p][11].door[0].dest = &thisP->rooms[p][10];
        thisP->rooms[p][11].door[1].dest = &thisP->rooms[p][14];
        thisP->rooms[p][11].door[2].dest = NULL;
        thisP->rooms[p][11].door[3].dest = &thisP->rooms[p][6];
        thisP->rooms[p][12].door[0].dest = NULL;
        thisP->rooms[p][12].door[1].dest = &thisP->rooms[p][17];
        thisP->rooms[p][12].door[2].dest = &thisP->rooms[p][13];
        thisP->rooms[p][12].door[3].dest = NULL;
        thisP->rooms[p][13].door[0].dest = &thisP->rooms[p][12];
        thisP->rooms[p][13].door[1].dest = NULL;
        thisP->rooms[p][13].door[2].dest = NULL;
        thisP->rooms[p][13].door[3].dest = NULL;
        thisP->rooms[p][14].door[0].dest = NULL;
        thisP->rooms[p][14].door[1].dest = &thisP->rooms[p][19];
        thisP->rooms[p][14].door[2].dest = &thisP->rooms[p][15];
        thisP->rooms[p][14].door[3].dest = NULL;
        thisP->rooms[p][15].door[0].dest = &thisP->rooms[p][14];
        thisP->rooms[p][15].door[1].dest = &thisP->rooms[p][24];
        thisP->rooms[p][15].door[2].dest = NULL;
        thisP->rooms[p][15].door[3].dest = &thisP->rooms[p][7];
        thisP->rooms[p][16].door[0].dest = NULL;
        thisP->rooms[p][16].door[1].dest = &thisP->rooms[p][20];
        thisP->rooms[p][16].door[2].dest = &thisP->rooms[p][17];
        thisP->rooms[p][16].door[3].dest = NULL;
        thisP->rooms[p][17].door[0].dest = &thisP->rooms[p][16];
        thisP->rooms[p][17].door[1].dest = &thisP->rooms[p][21];
        thisP->rooms[p][17].door[2].dest = NULL;
        thisP->rooms[p][17].door[3].dest = NULL;
        thisP->rooms[p][18].door[0].dest = NULL;
        thisP->rooms[p][18].door[1].dest = &thisP->rooms[p][22];
        thisP->rooms[p][18].door[2].dest = &thisP->rooms[p][19];
        thisP->rooms[p][18].door[3].dest = NULL;
        thisP->rooms[p][19].door[0].dest = &thisP->rooms[p][18];
        thisP->rooms[p][19].door[1].dest = &thisP->rooms[p][23];
        thisP->rooms[p][19].door[2].dest = NULL;
        thisP->rooms[p][19].door[3].dest = NULL;
        thisP->rooms[p][20].door[0].dest = NULL;
        thisP->rooms[p][20].door[1].dest = &thisP->rooms[p][29];
        thisP->rooms[p][20].door[2].dest = &thisP->rooms[p][21];
        thisP->rooms[p][20].door[3].dest = NULL;
        thisP->rooms[p][21].door[0].dest = &thisP->rooms[p][20];
        thisP->rooms[p][21].door[1].dest = &thisP->rooms[p][25];
        thisP->rooms[p][21].door[2].dest = &thisP->rooms[p][22];
        thisP->rooms[p][21].door[3].dest = NULL;
        thisP->rooms[p][22].door[0].dest = &thisP->rooms[p][21];
        thisP->rooms[p][22].door[1].dest = &thisP->rooms[p][26];
        thisP->rooms[p][22].door[2].dest = &thisP->rooms[p][23];
        thisP->rooms[p][22].door[3].dest = NULL;
        thisP->rooms[p][23].door[0].dest = &thisP->rooms[p][22];
        thisP->rooms[p][23].door[1].dest = &thisP->rooms[p][27];
        thisP->rooms[p][23].door[2].dest = &thisP->rooms[p][24];
        thisP->rooms[p][23].door[3].dest = NULL;
        thisP->rooms[p][24].door[0].dest = &thisP->rooms[p][23];
        thisP->rooms[p][24].door[1].dest = &thisP->rooms[p][28];
        thisP->rooms[p][24].door[2].dest = NULL;
        thisP->rooms[p][24].door[3].dest = NULL;
        thisP->rooms[p][25].door[0].dest = NULL;
        thisP->rooms[p][25].door[1].dest = &thisP->rooms[p][30];
        thisP->rooms[p][25].door[2].dest = NULL;
        thisP->rooms[p][25].door[3].dest = &thisP->rooms[p][21];
        thisP->rooms[p][26].door[0].dest = &thisP->rooms[p][25];
        thisP->rooms[p][26].door[1].dest = NULL;
        thisP->rooms[p][26].door[2].dest = NULL;
        thisP->rooms[p][26].door[3].dest = NULL;
        thisP->rooms[p][27].door[0].dest = NULL;
        thisP->rooms[p][27].door[1].dest = &thisP->rooms[p][32];
        thisP->rooms[p][27].door[2].dest = &thisP->rooms[p][28];
        thisP->rooms[p][27].door[3].dest = NULL;
        thisP->rooms[p][28].door[0].dest = &thisP->rooms[p][27];
        thisP->rooms[p][28].door[1].dest = &thisP->rooms[p][36];
        thisP->rooms[p][28].door[2].dest = NULL;
        thisP->rooms[p][28].door[3].dest = &thisP->rooms[p][24];
        thisP->rooms[p][29].door[0].dest = NULL;
        thisP->rooms[p][29].door[1].dest = &thisP->rooms[p][33];
        thisP->rooms[p][29].door[2].dest = &thisP->rooms[p][30];
        thisP->rooms[p][29].door[3].dest = NULL;
        thisP->rooms[p][30].door[0].dest = &thisP->rooms[p][29];
        thisP->rooms[p][30].door[1].dest = &thisP->rooms[p][34];
        thisP->rooms[p][30].door[2].dest = NULL;
        thisP->rooms[p][30].door[3].dest = NULL;
        thisP->rooms[p][31].door[0].dest = NULL;
        thisP->rooms[p][31].door[1].dest = &thisP->rooms[p][38];
        thisP->rooms[p][31].door[2].dest = &thisP->rooms[p][32];
        thisP->rooms[p][31].door[3].dest = NULL;
        thisP->rooms[p][32].door[0].dest = &thisP->rooms[p][31];
        thisP->rooms[p][32].door[1].dest = NULL;
        thisP->rooms[p][32].door[2].dest = NULL;
        thisP->rooms[p][32].door[3].dest = NULL;
        thisP->rooms[p][33].door[0].dest = NULL;
        thisP->rooms[p][33].door[1].dest = &thisP->rooms[p][39];
        thisP->rooms[p][33].door[2].dest = &thisP->rooms[p][34];
        thisP->rooms[p][33].door[3].dest = NULL;
        thisP->rooms[p][34].door[0].dest = &thisP->rooms[p][33];
        thisP->rooms[p][34].door[1].dest = &thisP->rooms[p][37];
        thisP->rooms[p][34].door[2].dest = NULL;
        thisP->rooms[p][34].door[3].dest = &thisP->rooms[p][30];
        thisP->rooms[p][35].door[0].dest = NULL;
        thisP->rooms[p][35].door[1].dest = &thisP->rooms[p][42];
        thisP->rooms[p][35].door[2].dest = &thisP->rooms[p][36];
        thisP->rooms[p][35].door[3].dest = NULL;
        thisP->rooms[p][36].door[0].dest = &thisP->rooms[p][35];
        thisP->rooms[p][36].door[1].dest = &thisP->rooms[p][43];
        thisP->rooms[p][36].door[2].dest = NULL;
        thisP->rooms[p][36].door[3].dest = NULL;
        thisP->rooms[p][37].door[0].dest = NULL;
        thisP->rooms[p][37].door[1].dest = &thisP->rooms[p][40];
        thisP->rooms[p][37].door[2].dest = &thisP->rooms[p][38];
        thisP->rooms[p][37].door[3].dest = &thisP->rooms[p][34];
        thisP->rooms[p][38].door[0].dest = &thisP->rooms[p][37];
        thisP->rooms[p][38].door[1].dest = &thisP->rooms[p][41];
        thisP->rooms[p][38].door[2].dest = NULL;
        thisP->rooms[p][38].door[3].dest = NULL;
        thisP->rooms[p][39].door[0].dest = NULL;
        thisP->rooms[p][39].door[1].dest = NULL;
        thisP->rooms[p][39].door[2].dest = &thisP->rooms[p][40];
        thisP->rooms[p][39].door[3].dest = NULL;
        thisP->rooms[p][40].door[0].dest = NULL;
        thisP->rooms[p][40].door[1].dest = NULL;
        thisP->rooms[p][40].door[2].dest = &thisP->rooms[p][41];
        thisP->rooms[p][40].door[3].dest = &thisP->rooms[p][37];
        thisP->rooms[p][41].door[0].dest = NULL;
        thisP->rooms[p][41].door[1].dest = &thisP->rooms[p][44];
        thisP->rooms[p][41].door[2].dest = NULL;
        thisP->rooms[p][41].door[3].dest = &thisP->rooms[p][38];
        thisP->rooms[p][42].door[0].dest = &thisP->rooms[p][41];
        thisP->rooms[p][42].door[1].dest = NULL;
        thisP->rooms[p][42].door[2].dest = NULL;
        thisP->rooms[p][42].door[3].dest = NULL;
        thisP->rooms[p][43].door[0].dest = &thisP->rooms[p][42];
        thisP->rooms[p][43].door[1].dest = NULL;
        thisP->rooms[p][43].door[2].dest = NULL;
        thisP->rooms[p][43].door[3].dest = NULL;
        thisP->rooms[p][44].door[0].dest = NULL;
        thisP->rooms[p][44].door[1].dest = NULL;
        thisP->rooms[p][44].door[2].dest = NULL;
        thisP->rooms[p][44].door[3].dest = NULL;
        for (k = 0; k < 4; k++) {
            M709_RoomCopy(&thisP->rooms2[k][p], &thisP->rooms[k][p]);
        }
    }
}

/* Places the twelve items of each maze, choosing one of two layouts per item at random. */
void fn_1_A444(M709MAZE *thisP)
{
    s32 p;
    s32 k;
    s32 i;
    s32 layout;
    s32 q;

    for (q = 0; q < 4; q++) {
        for (k = 0; k < 8; k++) {
            thisP->doorUsed[q][k] = 0;
        }
    }
    for (i = 0; i < 12; i++) {
        layout = RandNext() % 2;
        for (p = 0; p < 4; p++) {
            switch (layout) {
            case 0:
                switch (lbl_1_rodata_F8C[i]) {
                case 1: {
                    Vec *pos = &lbl_1_data_820[lbl_1_rodata_FEC[i]];

                    M709_VecSet(&thisP->items[p][i].pos, pos);
                    thisP->items[p][i].radius = 200.0f;
                    thisP->items[p][i].type = lbl_1_rodata_F8C[i];
                    thisP->items[p][i].slot = lbl_1_rodata_FEC[i];
                    thisP->doorUsed[p][lbl_1_rodata_FEC[i]] = 1;
                    thisP->items[p][i].slot = lbl_1_rodata_FEC[i];
                    fn_1_A9B8(thisP, p, i, layout);
                    break;
                }
                case 2: {
                    Vec *pos = &lbl_1_data_880[lbl_1_rodata_FEC[i]];

                    M709_VecSet(&thisP->items[p][i].pos, pos);
                    thisP->items[p][i].radius = 150.0f;
                    thisP->items[p][i].type = lbl_1_rodata_F8C[i];
                    thisP->items[p][i].slot = -1;
                    fn_1_A9B8(thisP, p, i, layout);
                    break;
                }
                }
                break;
            case 1:
                switch (lbl_1_rodata_FBC[i]) {
                case 1: {
                    Vec *pos = &lbl_1_data_820[lbl_1_rodata_101C[i]];

                    M709_VecSet(&thisP->items[p][i].pos, pos);
                    thisP->items[p][i].radius = 200.0f;
                    thisP->items[p][i].type = lbl_1_rodata_FBC[i];
                    thisP->doorUsed[p][lbl_1_rodata_101C[i]] = 1;
                    thisP->items[p][i].slot = lbl_1_rodata_101C[i];
                    fn_1_A9B8(thisP, p, i, layout);
                    break;
                }
                case 2: {
                    Vec *pos = &lbl_1_data_880[lbl_1_rodata_101C[i]];

                    M709_VecSet(&thisP->items[p][i].pos, pos);
                    thisP->items[p][i].radius = 150.0f;
                    thisP->items[p][i].type = lbl_1_rodata_FBC[i];
                    thisP->items[p][i].slot = -1;
                    fn_1_A9B8(thisP, p, i, layout);
                    break;
                }
                }
                break;
            }
            thisP->items[p][i].taken = 0;
        }
    }
}

/* Item i of a maze tells the COM which door of the nearby rooms is right (hintGood) and which
 * one is a trap (hintBad), depending on the layout chosen for that item. */
void fn_1_A9B8(M709MAZE *thisP, s32 p, s32 item, s32 layout)
{
    switch (item) {
    case 0:
        if (layout == 0) {
            thisP->rooms[p][2].hintGood = 0;
            thisP->rooms[p][2].hintBad = 1;
        } else if (layout == 1) {
            thisP->rooms[p][2].hintGood = 1;
            thisP->rooms[p][2].hintBad = 0;
        }
        break;
    case 1:
        if (layout == 0) {
            thisP->rooms[p][4].hintGood = 1;
            thisP->rooms[p][4].hintBad = 2;
        } else if (layout == 1) {
            thisP->rooms[p][4].hintGood = 1;
            thisP->rooms[p][6].hintGood = 2;
            thisP->rooms[p][4].hintBad = 2;
            thisP->rooms[p][7].hintBad = 1;
        }
        break;
    case 2:
        if (layout == 0) {
            thisP->rooms[p][10].hintGood = 1;
            thisP->rooms[p][11].hintGood = 0;
            thisP->rooms[p][10].hintBad = 2;
            thisP->rooms[p][11].hintBad = 1;
        } else if (layout == 1) {
            thisP->rooms[p][10].hintGood = 2;
            thisP->rooms[p][11].hintGood = 1;
            thisP->rooms[p][10].hintBad = 1;
            thisP->rooms[p][11].hintBad = 0;
        }
        break;
    case 3:
        if (layout == 0) {
            thisP->rooms[p][16].hintGood = 1;
            thisP->rooms[p][17].hintGood = 0;
            thisP->rooms[p][16].hintBad = 2;
            thisP->rooms[p][17].hintBad = 1;
        } else if (layout == 1) {
            thisP->rooms[p][16].hintGood = 2;
            thisP->rooms[p][17].hintGood = 1;
            thisP->rooms[p][16].hintBad = 1;
            thisP->rooms[p][17].hintBad = 0;
        }
        break;
    case 4:
        if (layout == 0) {
            thisP->rooms[p][19].hintGood = 0;
            thisP->rooms[p][19].hintBad = 1;
        } else if (layout == 1) {
            thisP->rooms[p][19].hintGood = 1;
            thisP->rooms[p][23].hintGood = 1;
            thisP->rooms[p][19].hintBad = 1;
            thisP->rooms[p][23].hintBad = 2;
        }
        break;
    case 5:
        if (layout == 0) {
            thisP->rooms[p][14].hintGood = 2;
            thisP->rooms[p][14].hintBad = 1;
        } else if (layout == 1) {
            thisP->rooms[p][14].hintGood = 2;
            thisP->rooms[p][15].hintGood = 1;
            thisP->rooms[p][14].hintBad = 1;
            thisP->rooms[p][15].hintBad = 0;
        }
        break;
    case 6:
        if (layout == 0) {
            thisP->rooms[p][20].hintGood = 1;
            thisP->rooms[p][21].hintGood = 0;
            thisP->rooms[p][20].hintBad = 2;
            thisP->rooms[p][21].hintBad = 1;
        } else if (layout == 1) {
            thisP->rooms[p][20].hintGood = 2;
            thisP->rooms[p][21].hintGood = 1;
            thisP->rooms[p][20].hintBad = 1;
            thisP->rooms[p][21].hintBad = 2;
        }
        break;
    case 7:
        if (layout == 0) {
            thisP->rooms[p][27].hintGood = 1;
            thisP->rooms[p][28].hintGood = 0;
            thisP->rooms[p][27].hintBad = 2;
            thisP->rooms[p][28].hintBad = 1;
        } else if (layout == 1) {
            thisP->rooms[p][27].hintGood = 2;
            thisP->rooms[p][28].hintGood = 1;
            thisP->rooms[p][27].hintBad = 1;
            thisP->rooms[p][28].hintBad = 0;
        }
        break;
    case 8:
        if (layout == 0) {
            thisP->rooms[p][29].hintGood = 1;
            thisP->rooms[p][30].hintGood = 0;
            thisP->rooms[p][29].hintBad = 2;
            thisP->rooms[p][30].hintBad = 1;
        } else if (layout == 1) {
            thisP->rooms[p][29].hintGood = 2;
            thisP->rooms[p][30].hintGood = 1;
            thisP->rooms[p][29].hintBad = 1;
            thisP->rooms[p][30].hintBad = 0;
        }
        break;
    case 9:
        if (layout == 0) {
            thisP->rooms[p][33].hintGood = 1;
            thisP->rooms[p][34].hintGood = 0;
            thisP->rooms[p][33].hintBad = 2;
            thisP->rooms[p][34].hintBad = 1;
        } else if (layout == 1) {
            thisP->rooms[p][22].hintGood = 1;
            thisP->rooms[p][22].hintBad = 2;
        }
        break;
    case 10:
        if (layout == 0) {
            thisP->rooms[p][37].hintGood = 1;
            thisP->rooms[p][38].hintGood = 0;
            thisP->rooms[p][37].hintBad = 2;
            thisP->rooms[p][38].hintBad = 1;
        } else if (layout == 1) {
            thisP->rooms[p][37].hintGood = 2;
            thisP->rooms[p][38].hintGood = 1;
            thisP->rooms[p][37].hintBad = 1;
            thisP->rooms[p][38].hintBad = 0;
        }
        break;
    case 11:
        if (layout == 0) {
            thisP->rooms[p][36].hintGood = 0;
            thisP->rooms[p][36].hintBad = 1;
        } else if (layout == 1) {
            thisP->rooms[p][36].hintGood = 1;
            thisP->rooms[p][36].hintBad = 0;
        }
        break;
    }
}

s32 *fn_1_AFFC(M709INTVEC *thisP, u32 idx)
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

#pragma dont_inline on
M709_HEADER_SINIT(fn_1_B074, lbl_1_bss_58, lbl_1_bss_5C, lbl_1_data_7F0, lbl_1_data_820, lbl_1_data_880)
#pragma dont_inline reset

void *fn_1_B8E4(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_8 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma cplusplus on
/* Classes with the message listener as second base at +0x10 (stage, lighting): the constructor casts the
 * listener back to the object to register the singleton. */
struct M709ListenerBase {
    void *vtbl10;
};
struct M709ObjHead10 {
    u8 head[0x10];
};
struct M709ListenerObj : M709ObjHead10, M709ListenerBase { };

/* Owning model pointer slots (C++ auto_ptr members): fn_1_10B50 clears one, fn_1_C6A4 deletes its model. */
inline void M709_MdlDelete(M709MODELREC *p)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_2CF80(p, -1);
        }
        OpDelete(p);
    }
}

/* auto_ptr destructor */
inline void M709_MdlPtrDtor(M709MODELREC **self)
{
    if (*self != 0) {
        if (*self != 0) {
            fn_1_2CF80(*self, -1);
        }
        OpDelete(*self);
    }
}

/* auto_ptr::reset */
inline void M709_MdlReset(M709MODELREC **pp, M709MODELREC *val)
{
    if (*pp != val) {
        M709_MdlDelete(*pp);
        *pp = val;
    }
}

/* auto_ptr::get on a slot reached through another object's pointer (`obj->slot.get()`): the reference keeps the
 * member access, so `obj` counts as dereferenced. */
inline M709MODELREC *M709_MdlPtrOf(M709MODELREC *const &slot) { return slot; }

/* auto_ptr::get */
inline M709MODELREC *M709_MdlPtr(M709MODELREC *const *pp) { return *pp; }

/* Hu3D model id of a record, and of the record a pointer slot holds. */
inline s16 M709_MdlId(M709MODELREC *rec) { return (s16)(s32)rec->model; }
inline s16 M709_MdlPtrId(M709MODELREC *const *pp) { return (s16)(s32)(*pp)->model; }

/* Singletons as the original reaches them: an instance getter behind a typed getter. */
inline void *M709_LightInst(void) { return lbl_1_bss_10; }
inline M709LIGHT *M709_Light(void) { return (M709LIGHT *)M709_LightInst(); }
inline void *M709_StageInst(void) { return lbl_1_bss_38; }
inline M709STAGE *M709_Stage(void) { return (M709STAGE *)M709_StageInst(); }

/* Frame counter store. */
inline void M709_FramesSet(s32 *timer, s32 frames) { *timer = frames; }
#pragma cplusplus reset

#pragma cplusplus on
extern "C" M709LIGHT *fn_1_B940(M709LIGHT *this_)
{
    s32 i;
    M709STAGE *stage;

    fn_1_28E4C(this_, 9);
    lbl_1_bss_10 = (M709LIGHT *)static_cast<M709ListenerObj *>((M709ListenerBase *)&this_->vtbl10);
    fn_1_24590(&this_->vtbl10);
    this_->vtbl = lbl_1_data_B58;
    this_->vtbl10 = lbl_1_data_B58 + 0x10;
    this_->state = 0;
    this_->shadowLevel = 0.4f;
    M709_FramesSet(&this_->timer, SecToFramesF32(0.0f));
    fn_1_24698(&this_->vtbl10, 0);
    for (i = 0; i < 4; i++) {
        this_->color[i].r = 0xFF;
        this_->color[i].g = 0xFF;
        this_->color[i].b = 0xC0;
        this_->color[i].a = 0xFF;
        M709_VecSetXYZ(&this_->pos[i], 0.0f, 0.0f, 0.0f);
        M709_VecSetXYZ(&this_->dir[i], 0.0f, -1.0f, 0.0f);
        this_->glight[i] = Hu3DGLightCreateV(&this_->pos[i], &this_->dir[i], &this_->color[i]);
        Hu3DGLightSpotSet(this_->glight[i], 45.0f, GX_SP_COS);
        Hu3DGLightStaticSet(this_->glight[i], 1);
    }
    {
        Vec eye = lbl_1_rodata_1404;
        Vec target;
        Vec dir;
        Vec shadowPos;
        Vec up;

        eye.y = 4500.0f;
        eye.z = 0.0f;
        target = lbl_1_rodata_1410;
        target.z = 0.0f;
        PSVECSubtract(&target, &eye, &dir);
        PSVECNormalize(&dir, &dir);
        Hu3DShadowMultiCreate(45.0f, 1000.0f, 8000.0f, 15);
        PSVECScale(&dir, &shadowPos, -2500.0f);
        PSVECAdd(&shadowPos, &target, &shadowPos);
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        Hu3DShadowMultiPosSet(&shadowPos, &up, &target, 15);
        Hu3DShadowMultiColSet(0, 0, 0, 15);
        Hu3DShadowMultiSizeSet(0x80, 15);
        Hu3DShadowMultiTPLvlSet(this_->shadowLevel, 15);
    }
    stage = M709_Stage();
    {
        Vec pos = lbl_1_rodata_141C;
        Vec dir;
        GXColor unused;
        GXColor color;

        pos.x = 0.0f;
        pos.y = 2000.0f;
        pos.z = 3800.0f;
        dir = lbl_1_rodata_1428;
        unused = lbl_1_rodata_1434;
        color = lbl_1_rodata_1438;
        M709_FramesSet(&this_->timer, SecToFramesF32(0.5f));
        this_->llight = Hu3DLLightCreateV(M709_MdlId(M709_MdlPtrOf(stage->field)), &pos, &dir, &color);
        Hu3DLLightInfinitytSet(M709_MdlId(M709_MdlPtrOf(stage->field)), this_->llight);
        Hu3DLLightStaticSet(M709_MdlId(M709_MdlPtrOf(stage->field)), this_->llight, 1);
    }
    M709_SET_CB(this_->cb, lbl_1_data_B4C);
    return this_;
}
#pragma cplusplus reset

struct M709Light_s *fn_1_BE60(struct M709Light_s *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_B58;
        thisP->vtbl10 = lbl_1_data_B58 + 0x10;
        fn_1_245AC(&thisP->vtbl10, 0);
        if ((u8 *)thisP + 0x10 != 0) {
            lbl_1_bss_10 = NULL;
        }
        fn_1_28F28(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Height of the shadow camera over a spot light (a constant getter: the sum keeps its source order). */
static inline f32 M709_ShadowHeight(void)
{
    return 1500.0f;
}

#pragma auto_inline off
/* Moves player i's spot light (and the shadow) over pos; lower drops it 50 units. */
void fn_1_BEFC(M709LIGHT *thisP, u8 lower, s32 i, Vec pos)
{
    Vec unused = lbl_1_rodata_146C;
    Vec shadowPos;
    Vec up;

    M709_VecSet(&thisP->pos[i], &pos);
    if (lower) {
        thisP->pos[i].z -= 50.0f;
    }
    Hu3DGLightPosSetV(thisP->glight[i], &thisP->pos[i], &thisP->dir[i]);
    up.x = 0.0f;
    up.y = -1.0f;
    up.z = 0.0f;
    M709_VecSetD(&shadowPos, thisP->pos[i].x, thisP->pos[i].y + M709_ShadowHeight(), 1.0f + thisP->pos[i].z);
    Hu3DShadowMultiPosSet(&shadowPos, &up, &thisP->pos[i], lbl_1_rodata_11A8[i]);
}
#pragma auto_inline reset

/* Removes the other players' spot lights from a model of player `player`. */
#pragma auto_inline off
void fn_1_C0D8(M709LIGHT *thisP, s32 player, s16 model)
{
    s16 bits[4][3] = { { 1, 2, 3 }, { 0, 2, 3 }, { 0, 1, 3 }, { 0, 1, 2 } };
    s32 i;

    for (i = 0; i < 3; i++) {
        Hu3DModelLightBitReset(model, (int)bits[player][i]); // MATCH HACK
    }
}
#pragma auto_inline reset

#pragma cplusplus on
extern "C" void fn_1_C1A4(M709LIGHT *this_)
{
    if (fn_1_1E688(&this_->cb)) {
        (((M709PtmfObj *)this_)->*(*(M709PTMFN0 *)&this_->cb))();
    }
    fn_1_C1F4(this_);
}
#pragma cplusplus reset

/* Shadow flash: three short darkening pulses, then the shadow fades back to its normal level. */
void fn_1_C1F4(M709LIGHT *thisP)
{
    u8 done1;
    u8 done2;
    u8 done3;
    s32 wait1;
    s32 wait2;
    s32 wait3;

    switch (thisP->state) {
    case 0:
        break;
    case 1:
        M709_TIMER_TICK(done1, thisP->timer);
        if (done1) {
            thisP->shadowLevel = 0.6f;
            wait1 = SecToFramesF32(0.3f);
            thisP->timer = wait1;
            thisP->state = 2;
        }
        break;
    case 2:
        M709_TIMER_TICK(done2, thisP->timer);
        if (done2) {
            thisP->shadowLevel = 0.6f;
            wait2 = SecToFramesF32(0.2f);
            thisP->timer = wait2;
            thisP->state = 3;
        }
        break;
    case 3:
        M709_TIMER_TICK(done3, thisP->timer);
        if (done3) {
            thisP->shadowLevel = 0.6f;
            wait3 = SecToFramesF32(0.2f);
            thisP->timer = wait3;
            thisP->state = 4;
        }
        break;
    }
    if (thisP->shadowLevel >= 0.4f) {
        thisP->shadowLevel -= 0.01f;
        if (thisP->shadowLevel < 0.4f) {
            thisP->shadowLevel = 0.4f;
        }
    }
    Hu3DShadowMultiTPLvlSet(thisP->shadowLevel, 15);
}

void fn_1_C404(void)
{
}

void fn_1_C408(void)
{
}

void fn_1_C40C(M709LIGHT *thisP, M709MSG *msg)
{
    s32 wait;
    M709STAGE *tmp = lbl_1_bss_38;
    M709STAGE *st;
    M709STAGE *stage;

    st = tmp;
    stage = st;
    switch (msg->type) {
    case 0:
        thisP->state = 1;
        wait = SecToFramesF32(0.7f);
        thisP->timer = wait;
        break;
    }
}

/* Points the field's local light at pos. The stage models are fetched through an owning pointer
 * (fn_1_C720), so each fetched runner model is deleted again. */
void fn_1_C48C(M709LIGHT *thisP, s32 player, Vec *pos)
{
    M709STAGE *stage = M709_Stage();
    M709MAZE *maze = M709_Maze();
    Vec dir = lbl_1_rodata_14AC;
    M709MODELREC *mdl1;
    M709MODELREC *mdl2;
    M709MODELREC *mdl3;

    fn_1_C720(&mdl1, stage, player);
    Hu3DLLightSpotSet(M709_MdlId(M709_MdlPtr(&mdl1)), thisP->llightSpot, 45.0f, 2);
    M709_MdlPtrDtor(&mdl1);
    fn_1_C720(&mdl2, stage, player);
    Hu3DLLightStaticSet(M709_MdlId(M709_MdlPtr(&mdl2)), thisP->llightSpot, 1);
    M709_MdlPtrDtor(&mdl2);
    fn_1_C720(&mdl3, stage, 0);
    Hu3DLLightPosSetV(M709_MdlId(M709_MdlPtr(&mdl3)), thisP->llightSpot, pos, &dir);
    M709_MdlPtrDtor(&mdl3);
}

M709TIMER *fn_1_C648(M709TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_10 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M709MODELREC **fn_1_C6A4(M709MODELREC **thisP, s16 del)
{
    if (thisP != 0) {
        M709_MDLPTR_DEL(*thisP);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Takes ownership of runner model i of the stage (auto_ptr copy). */
/* auto_ptr::release, and the reference an auto_ptr assignment returns. */
static inline M709MODELREC *M709_MdlPtrRelease(M709MODELREC **pp)
{
    M709MODELREC *mdl = *pp;

    *pp = 0;
    return mdl;
}

static inline M709MODELREC **M709_MdlPtrSelf(M709MODELREC **p)
{
    return p;
}

M709MODELREC **fn_1_C720(M709MODELREC **out, M709STAGE *stage, s32 i)
{
    M709MODELREC **ret;

    *out = M709_MdlPtrRelease(&stage->runner[i]);
    ret = M709_MdlPtrSelf(out);
    (void)ret; // MATCH HACK
    return out;
}

#pragma dont_inline on

f32 SecToFramesF32(f32 sec)
{
    return 60.0f * sec;
}

#pragma dont_inline on
M709_HEADER_SINIT(fn_1_C790, lbl_1_bss_60, lbl_1_bss_64, lbl_1_data_9F0, lbl_1_data_A20, lbl_1_data_A80)
#pragma dont_inline reset

#pragma dont_inline off

asm void fn_1_D000(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_C40C
}

asm void fn_1_D008(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_BE60
}

#pragma dont_inline on
void ObjectSetup(void)
{
    M709GAME *game = OpNew(0x378);
    GAMESHELL *shell;

    if (game != 0) {
        game = fn_1_7774(game);
    }
    shell = &game->shell;
    GameShell_StartActor(shell);
}
#pragma dont_inline reset

void fn_1_D068(void)
{
    lbl_1_bss_68 = SecToFrames(2);
    lbl_1_bss_6C = (s32)SecToFramesF(3.5);
    lbl_1_bss_70 = (s32)SecToFramesF(3.5);
}

ANIMDATA *fn_1_D0E8(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    return anim;
}

#pragma cplusplus on
extern "C" M709STAGE *fn_1_D12C(M709STAGE *this_)
{
    fn_1_28E4C(this_, 6);
    lbl_1_bss_38 = (M709STAGE *)static_cast<M709ListenerObj *>((M709ListenerBase *)&this_->vtbl10);
    fn_1_24590(&this_->vtbl10);
    this_->vtbl = lbl_1_data_E3C;
    this_->vtbl10 = lbl_1_data_E3C + 0x10;
    __construct_array(this_->runner, fn_1_10B50, fn_1_C6A4, sizeof(M709MODELREC *), 4);
    __construct_array(this_->mdl24, fn_1_10B50, fn_1_C6A4, sizeof(M709MODELREC *), 4);
    __construct_array(this_->mdl34, fn_1_10B50, fn_1_C6A4, sizeof(M709MODELREC *), 4);
    __construct_array(this_->mdl44, fn_1_10B50, fn_1_C6A4, sizeof(M709MODELREC *), 4);
    __construct_array(this_->mdl54, fn_1_10B50, fn_1_C6A4, sizeof(M709MODELREC *), 4);
    __construct_array(this_->mdlB, fn_1_10B50, fn_1_C6A4, sizeof(M709MODELREC *), 12);
    __construct_array(this_->unk1B4, fn_1_E384, 0, sizeof(s32), 4);
    this_->unk1C4 = 0;
    __construct_array(this_->lane, fn_1_E338, fn_1_E2D4, sizeof(M709LANE), 4);
    this_->unk4C0 = 0;
    this_->field = 0;
    this_->mdl4D4 = 0;
    this_->mdl4D8 = 0;
    this_->mdl4DC = 0;
    this_->mdl4E0 = 0;
    fn_1_24698(&this_->vtbl10, 0);

    M709MODELREC *door1 = new M709MODELREC(M709_DATANUM(1));
    M709MODELREC *door2 = new M709MODELREC(M709_DATANUM(2));
    M709MODELREC *door3 = new M709MODELREC(M709_DATANUM(3));
    M709MODELREC *door4 = new M709MODELREC(M709_DATANUM(4));
    M709_MdlReset(&this_->field, new M709MODELREC(M709_DATANUM(5)));
    M709_MdlReset(&this_->mdl4D4, new M709MODELREC(M709_DATANUM(6)));
    M709_MdlReset(&this_->mdl4E0, new M709MODELREC(M709_DATANUM(10)));
    fn_1_2CFC8(door1, 1);
    fn_1_2CFC8(door2, 1);
    fn_1_2CFC8(door3, 1);
    fn_1_2CFC8(door4, 1);
    fn_1_2D35C(door1, 1);
    fn_1_2D35C(door2, 1);
    fn_1_2D35C(door3, 1);
    fn_1_2D35C(door4, 1);
    fn_1_2D35C(M709_MdlPtr(&this_->field), 5);
    fn_1_2D35C(M709_MdlPtr(&this_->mdl4D4), 1);
    fn_1_2D35C(M709_MdlPtr(&this_->mdl4E0), 5);
    fn_1_2DB48(M709_MdlPtr(&this_->field));
    fn_1_2CFC8(M709_MdlPtr(&this_->mdl4E0), 0x40000001);
    Hu3DModelCameraInfoSet(M709_MdlId(M709_MdlPtr(&this_->field)), 15);
    fn_1_2D394(door1, 15);
    fn_1_2D394(door2, 15);
    fn_1_2D394(door3, 15);
    fn_1_2D394(door4, 15);
    fn_1_2D394(M709_MdlPtr(&this_->field), 1);
    fn_1_2D394(M709_MdlPtr(&this_->mdl4D4), 1);
    fn_1_2D394(M709_MdlPtr(&this_->mdl4E0), 1);

    Vec lanePos = { 0.0f, 0.0f, 0.0f };
    lanePos.y = 1000.0f;
    lanePos.z = 1600.0f;
    for (s32 i = 0; i < 4; i++) {
        M709LANE *lane = &this_->lane[i];

        for (s32 j = 0; j < 6; j++) {
            M709_MdlReset(&lane->mdl[j], new M709MODELREC(M709_DATANUM(0x12)));
            fn_1_2D35C(M709_MdlPtr(&lane->mdl[j]), 1);
            fn_1_2CFC8(M709_MdlPtr(&lane->mdl[j]), 1);
            fn_1_2D394(M709_MdlPtr(&lane->mdl[j]), lbl_1_rodata_1538[i]);
            M709_VecSet(&lane->pos[j], &lanePos);
            fn_1_2D0E8(M709_MdlPtr(&lane->mdl[j]), &lane->pos[j]);
            lane->flag[j] = 0;
        }
        this_->laneFlag[i] = 0;
    }

    /* collision models: the four door sets, then the 24 lane markers */
    s16 colMdl[28] = {
        M709_MdlPtrId(&door1),
        M709_MdlPtrId(&door2),
        M709_MdlPtrId(&door3),
        M709_MdlPtrId(&door4),
        M709_MdlId(M709_MdlPtr(&this_->lane[0].mdl[0])),
        M709_MdlId(M709_MdlPtr(&this_->lane[0].mdl[1])),
        M709_MdlId(M709_MdlPtr(&this_->lane[0].mdl[2])),
        M709_MdlId(M709_MdlPtr(&this_->lane[0].mdl[3])),
        M709_MdlId(M709_MdlPtr(&this_->lane[0].mdl[4])),
        M709_MdlId(M709_MdlPtr(&this_->lane[0].mdl[5])),
        M709_MdlId(M709_MdlPtr(&this_->lane[1].mdl[0])),
        M709_MdlId(M709_MdlPtr(&this_->lane[1].mdl[1])),
        M709_MdlId(M709_MdlPtr(&this_->lane[1].mdl[2])),
        M709_MdlId(M709_MdlPtr(&this_->lane[1].mdl[3])),
        M709_MdlId(M709_MdlPtr(&this_->lane[1].mdl[4])),
        M709_MdlId(M709_MdlPtr(&this_->lane[1].mdl[5])),
        M709_MdlId(M709_MdlPtr(&this_->lane[2].mdl[0])),
        M709_MdlId(M709_MdlPtr(&this_->lane[2].mdl[1])),
        M709_MdlId(M709_MdlPtr(&this_->lane[2].mdl[2])),
        M709_MdlId(M709_MdlPtr(&this_->lane[2].mdl[3])),
        M709_MdlId(M709_MdlPtr(&this_->lane[2].mdl[4])),
        M709_MdlId(M709_MdlPtr(&this_->lane[2].mdl[5])),
        M709_MdlId(M709_MdlPtr(&this_->lane[3].mdl[0])),
        M709_MdlId(M709_MdlPtr(&this_->lane[3].mdl[1])),
        M709_MdlId(M709_MdlPtr(&this_->lane[3].mdl[2])),
        M709_MdlId(M709_MdlPtr(&this_->lane[3].mdl[3])),
        M709_MdlId(M709_MdlPtr(&this_->lane[3].mdl[4])),
        M709_MdlId(M709_MdlPtr(&this_->lane[3].mdl[5])),
    };
    MgActorColMapInit(colMdl, 28, 40);
    for (s32 i = 0; i < 4; i++) {
        MgActorColMapMaskSet(i, 15 << (i * 4));
    }
    for (s32 i = 0; i < 6; i++) {
        MgActorColMapMaskSet(i + 4, 0x1111);
        MgActorColMapMaskSet(i + 10, 0x2222);
        MgActorColMapMaskSet(i + 16, 0x4444);
        MgActorColMapMaskSet(i + 22, 0x8888);
    }

    this_->glitterAnim = fn_1_D0E8(M709_DATANUM(0x1F));
    s32 id = Hu3DParticleCreate(this_->glitterAnim, 6);
    Hu3DParticleBlendModeSet(id, 1);
    Hu3DModelLayerSet(id, 5);
    Hu3DModelCameraSet(id, 15);
    Hu3DModelPosSet(id, 0.0f, 0.0f, 0.0f);
    this_->glitter = M709_PARTICLE(id);
    this_->glitterMdl = id;
    GXColor color = { 0xFF, 0x94, 0x20, 0x60 };
    HU3D_PARTICLE_DATA *data = this_->glitter->data;
    HU3D_PARTICLE_DATA *end = this_->glitter->data + this_->glitter->maxCnt;
    for (s32 n = 0; data != end; data++, n++) {
        data->pos.x = 0.0f;
        data->pos.y = 0.0f;
        data->pos.z = 0.0f;
        data->vel.x = 0.0f;
        data->vel.y = 0.0f;
        data->vel.z = 0.0f;
        data->pos.x = lbl_1_rodata_17B4[n].x;
        data->pos.y = lbl_1_rodata_17B4[n].y;
        data->pos.z = lbl_1_rodata_17B4[n].z;
        data->color = color;
        data->scale = 43.0f;
        data->zRot = 0.0f;
    }
    this_->unk4BC = 0.0f;
    this_->unk1C4 = 0;

    new M709GLOW;

    Vec runnerPos = { 0.0f, 0.0f, 0.0f };
    M709MODELREC *runner = new M709MODELREC(M709_DATANUM(0xB));
    for (s32 i = 0; i < 4; i++) {
        M709_MdlReset(&this_->runner[i], new M709MODELREC(runner));
        fn_1_2DB48(M709_MdlPtr(&this_->runner[i]));
        fn_1_2D394(M709_MdlPtr(&this_->runner[i]), lbl_1_rodata_1538[i]);
        fn_1_2D35C(M709_MdlPtr(&this_->runner[i]), 1);
        fn_1_2CFC8(M709_MdlPtr(&this_->runner[i]), 0x4000);
        fn_1_2D4C4(M709_MdlPtr(&this_->runner[i]), &runnerPos);
        if (i != 0) {
            fn_1_2CFC8(M709_MdlPtr(&this_->runner[i]), 1);
        }
    }
    fn_1_102DC(this_, runner);
    M709_SET_CB(this_->cb, lbl_1_data_CDC);
    return this_;
}
#pragma cplusplus reset

M709LANE *fn_1_E2D4(M709LANE *thisP, s16 del)
{
    if (thisP != 0) {
        __destroy_arr(thisP, fn_1_C6A4, sizeof(M709MODELREC *), 6);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M709LANE *fn_1_E338(M709LANE *thisP)
{
    __construct_array(thisP, fn_1_10B50, fn_1_C6A4, sizeof(M709MODELREC *), 6);
    return thisP;
}

void fn_1_E384(s32 *p)
{
    *p = 0;
}

M709STAGE *fn_1_E390(M709STAGE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_E3C;
        thisP->vtbl10 = lbl_1_data_E3C + 0x10;
        if (&thisP->mdl4E0 != 0) {
            M709_MDLPTR_DEL(thisP->mdl4E0);
        }
        if (&thisP->mdl4DC != 0) {
            M709_MDLPTR_DEL(thisP->mdl4DC);
        }
        if (&thisP->mdl4D8 != 0) {
            M709_MDLPTR_DEL(thisP->mdl4D8);
        }
        if (&thisP->mdl4D4 != 0) {
            M709_MDLPTR_DEL(thisP->mdl4D4);
        }
        if (&thisP->field != 0) {
            M709_MDLPTR_DEL(thisP->field);
        }
        __destroy_arr(thisP->lane, fn_1_E2D4, sizeof(M709LANE), 4);
        __destroy_arr(thisP->mdlB, fn_1_C6A4, sizeof(M709MODELREC *), 12);
        __destroy_arr(thisP->mdl54, fn_1_C6A4, sizeof(M709MODELREC *), 4);
        __destroy_arr(thisP->mdl44, fn_1_C6A4, sizeof(M709MODELREC *), 4);
        __destroy_arr(thisP->mdl34, fn_1_C6A4, sizeof(M709MODELREC *), 4);
        __destroy_arr(thisP->mdl24, fn_1_C6A4, sizeof(M709MODELREC *), 4);
        __destroy_arr(thisP->runner, fn_1_C6A4, sizeof(M709MODELREC *), 4);
        fn_1_245AC(&thisP->vtbl10, 0);
        if (&thisP->vtbl10 != 0) {
            lbl_1_bss_38 = NULL;
        }
        fn_1_28F28(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma cplusplus on
extern "C" void fn_1_E5E0(M709STAGE *this_)
{
    f32 scale;
    HU3D_PARTICLE_DATA *data;
    HU3D_PARTICLE_DATA *end;
    s32 n;

    if (fn_1_1E688(&this_->cb)) {
        (((M709PtmfObj *)this_)->*(*(M709PTMFN0 *)&this_->cb))();
    }
    this_->unk4BC += 6.283185307179586 / SecToFramesF32(0.3f);
    scale = 43.0 + 100.0 * (0.02f * sin(this_->unk4BC));
    data = this_->glitter->data;
    end = this_->glitter->data + this_->glitter->maxCnt;
    for (n = 0; data != end; data++, n++) {
        data->scale = scale;
    }
}
#pragma cplusplus reset

void fn_1_E6F8(void)
{
}

/* Opening: waits for the gate motions, then sets the stage up for the race. */
void fn_1_E6FC(M709STAGE *thisP)
{
    switch (thisP->unk4C0) {
    case 0:
        if (70.0f <= Hu3DMotionTimeGet(M709_MdlId(M709_MdlPtr(&thisP->mdl4D4)))) {
            fn_1_19584(0x53A);
            thisP->unk4C0 = 1;
        }
        break;
    case 1:
        if (100.0f <= Hu3DMotionTimeGet(M709_MdlId(M709_MdlPtr(&thisP->mdl4E0)))) {
            fn_1_19584(0x537);
            thisP->unk4C0 = 2;
        }
        break;
    case 2:
        M709_SET_CB(thisP->cb, lbl_1_data_CE8);
        break;
    }
}

#pragma cplusplus on
/* Gives every player its own copies of the maze models and finds the door leaves. */
extern "C" void fn_1_E81C(M709STAGE *this_)
{
    M709MODELREC *doors = new M709MODELREC(M709_DATANUM(0xC));
    M709MODELREC *tpl34 = new M709MODELREC(M709_DATANUM(9));
    M709MODELREC *tpl44 = new M709MODELREC(M709_DATANUM(0xD));
    M709MODELREC *goal = new M709MODELREC(M709_DATANUM(0xE));
    M709MODELREC *tplB0 = new M709MODELREC(M709_DATANUM(0xF));
    M709MODELREC *tplB1 = new M709MODELREC(M709_DATANUM(0x10));
    M709MODELREC *tplB2 = new M709MODELREC(M709_DATANUM(0x11));
    M709MAZE *maze = M709_Maze();
    const char *names[16] = { "door1_L", "door1_R", "door2_L", "door2_R", "door3_L", "door3_R", "door4_L", "door4_R",
                              "door5_L", "door5_R", "door6_L", "door6_R", "door7_L", "door7_R", "door8_L", "door8_R" };
    Vec hidden = { 0.0f, 0.0f, 0.0f };
    Vec small = { 0.2f, 0.2f, 0.2f };
    Vec goalScale = { 0.3f, 0.3f, 0.3f };
    M709LIGHT *light = M709_Light();

    for (s32 i = 0; i < 4; i++) {
        M709_MdlReset(&this_->mdl24[i], new M709MODELREC(doors));
        M709_MdlReset(&this_->mdl34[i], new M709MODELREC(tpl34));
        M709_MdlReset(&this_->mdl44[i], new M709MODELREC(tpl44));
        M709_MdlReset(&this_->mdl54[i], new M709MODELREC(goal));
        M709_MdlReset(&this_->mdlB[0][i], new M709MODELREC(tplB0));
        M709_MdlReset(&this_->mdlB[1][i], new M709MODELREC(tplB1));
        M709_MdlReset(&this_->mdlB[2][i], new M709MODELREC(tplB2));
        fn_1_C0D8(light, i, M709_MdlId(M709_MdlPtr(&this_->runner[i])));
        if (i != 0) {
            fn_1_2D000(M709_MdlPtr(&this_->runner[i]), 1);
        }
        fn_1_C0D8(light, i, M709_MdlId(M709_MdlPtr(&this_->mdl24[i])));
        fn_1_2D394(M709_MdlPtr(&this_->mdl24[i]), lbl_1_rodata_1538[i]);
        fn_1_2CFC8(M709_MdlPtr(&this_->mdl24[i]), 0x40000001);
        fn_1_2D35C(M709_MdlPtr(&this_->mdl24[i]), 1);
        fn_1_2CFC8(M709_MdlPtr(&this_->mdl24[i]), 0x4000);
        fn_1_2D4C4(M709_MdlPtr(&this_->mdl24[i]), &small);
        fn_1_C0D8(light, i, M709_MdlId(M709_MdlPtr(&this_->mdl34[i])));
        fn_1_2D394(M709_MdlPtr(&this_->mdl34[i]), lbl_1_rodata_1538[i]);
        fn_1_2D35C(M709_MdlPtr(&this_->mdl34[i]), 4);
        fn_1_2CFC8(M709_MdlPtr(&this_->mdl34[i]), 0x4000);
        fn_1_2D4C4(M709_MdlPtr(&this_->mdl34[i]), &hidden);
        fn_1_C0D8(light, i, M709_MdlId(M709_MdlPtr(&this_->mdl44[i])));
        fn_1_2D394(M709_MdlPtr(&this_->mdl44[i]), lbl_1_rodata_1538[i]);
        fn_1_2D35C(M709_MdlPtr(&this_->mdl44[i]), 1);
        fn_1_2CFC8(M709_MdlPtr(&this_->mdl44[i]), 0x4000);
        fn_1_2D4C4(M709_MdlPtr(&this_->mdl44[i]), &hidden);
        this_->unk30C[i] = 0;
        fn_1_C0D8(light, i, M709_MdlId(M709_MdlPtr(&this_->mdl54[i])));
        fn_1_2D394(M709_MdlPtr(&this_->mdl54[i]), lbl_1_rodata_1538[i]);
        fn_1_2CFC8(M709_MdlPtr(&this_->mdl54[i]), 0x40000001);
        fn_1_2D35C(M709_MdlPtr(&this_->mdl54[i]), 1);
        fn_1_2CFC8(M709_MdlPtr(&this_->mdl54[i]), 0x4000);
        fn_1_2D4C4(M709_MdlPtr(&this_->mdl54[i]), &goalScale);
        for (s32 k = 0; k < 3; k++) {
            fn_1_C0D8(light, i, M709_MdlId(M709_MdlPtr(&this_->mdlB[k][i])));
            fn_1_2D394(M709_MdlPtr(&this_->mdlB[k][i]), lbl_1_rodata_1538[i]);
            fn_1_2CFC8(M709_MdlPtr(&this_->mdlB[k][i]), 0x40000001);
            fn_1_2D35C(M709_MdlPtr(&this_->mdlB[k][i]), 1);
            fn_1_2CFC8(M709_MdlPtr(&this_->mdlB[k][i]), 0x4000);
        }
        M709_FramesSet(&this_->unk1B4[i], SecToFramesF32(0.0f));
        this_->goalNode[i][0] = (M709XFORM *)fn_1_2D5F4(M709_MdlPtr(&this_->mdl54[i]), "goal_door_L");
        this_->goalNode[i][1] = (M709XFORM *)fn_1_2D5F4(M709_MdlPtr(&this_->mdl54[i]), "goal_door_R");
        this_->goalNode[i][0]->rot.y = 0.0f;
        this_->goalNode[i][1]->rot.y = 0.0f;
        for (s32 j = 0; j < 8; j++) {
            this_->doorNode[i][j * 2] = (M709XFORM *)fn_1_2D5F4(M709_MdlPtr(&this_->mdl24[i]), names[j * 2]);
            this_->doorNode[i][j * 2 + 1] = (M709XFORM *)fn_1_2D5F4(M709_MdlPtr(&this_->mdl24[i]), names[j * 2 + 1]);
            this_->doorOpen[i][j * 2] = 0;
            this_->doorOpen[i][j * 2 + 1] = 0;
            this_->doorAngle[i][j * 2] = this_->doorNode[i][j * 2]->rot.y - 90.0f;
            this_->doorAngle[i][j * 2 + 1] = 90.0f + this_->doorNode[i][j * 2 + 1]->rot.y;
        }
    }
    fn_1_2D000(M709_MdlPtr(&this_->mdl24[0]), 1);
    fn_1_102DC(this_, doors);
    fn_1_102DC(this_, tpl34);
    fn_1_102DC(this_, tpl44);
    fn_1_102DC(this_, goal);
    fn_1_102DC(this_, tplB0);
    fn_1_102DC(this_, tplB1);
    fn_1_102DC(this_, tplB2);
    M709_SET_CB(this_->cb, lbl_1_data_D74);
}
#pragma cplusplus reset

/* Race state: open the doors players have unlocked and run the ambient door animation. */
void fn_1_F648(M709STAGE *thisP)
{
    M709MAZE *maze;
    M709MAZE *m1;
    M709MAZE *m2;
    s32 i;
    s32 j;

    m1 = lbl_1_bss_8;
    m2 = m1;
    maze = m2;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 8; j++) {
            if (maze->flags[i][j * 2]) {
                fn_1_F730(thisP, i, j * 2);
            }
        }
    }
    fn_1_FB60(thisP);
}

/* After the race: swing the goal gates open. */
void fn_1_F6E8(M709STAGE *thisP)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        fn_1_FAD0(thisP, i);
    }
}

/* Swings door leaf pair d of player p open by 12 degrees a frame. */
void fn_1_F730(M709STAGE *thisP, s32 p, s32 d)
{
    if (thisP->doorAngle[p][d] < thisP->doorNode[p][d]->rot.y) {
        thisP->doorNode[p][d]->rot.y -= 12.0f;
        thisP->doorNode[p][d + 1]->rot.y += 12.0f;
    }
}

/* Stage event handler. */
void fn_1_F7F0(M709STAGE *thisP, M709MSG *msg)
{
    M709MAZE *maze;
    s32 i;
    s32 wait;
    M709MAZE *tmp;
    M709MAZE *st;

    tmp = lbl_1_bss_8;
    st = tmp;
    maze = st;
    switch (msg->type) {
    case 0:
        M709_SET_CB(thisP->cb, lbl_1_data_D98);
        break;
    case 1:
        M709_MDLPTR_CLEAR(thisP->field);
        M709_MDLPTR_CLEAR(thisP->mdl4D4);
        M709_MDLPTR_CLEAR(thisP->mdl4E0);
        wait = SecToFramesF32(fn_1_307CC(5.0f, 10.0f));
        thisP->unk1C4 = wait;
        fn_1_FC98(thisP);
        M709_SET_CB(thisP->cb, lbl_1_data_DA4);
        break;
    case 3:
        M709_SET_CB(thisP->cb, lbl_1_data_DB0);
        break;
    case 7:
        for (i = 0; i < 4; i++) {
            M709RUNNER *r = &maze->runner[i];

            if (r->unk38) {
                fn_1_19584(0x53B);
                thisP->laneFlag[i] = 1;
            }
        }
        M709_SET_CB(thisP->cb, lbl_1_data_DBC);
        break;
    case 8:
        if (maze->unk110 != 0) {
            fn_1_FDB4(thisP);
        }
        M709_SET_CB(thisP->cb, lbl_1_data_DC8);
        break;
    }
}

/* Opens player i's goal gate half a degree a frame up to 90 degrees. */
void fn_1_FAD0(M709STAGE *thisP, s32 i)
{
    if (thisP->laneFlag[i]) {
        thisP->goalNode[i][0]->rot.y += 0.5f;
        thisP->goalNode[i][1]->rot.y -= 0.5f;
        if (thisP->goalNode[i][0]->rot.y >= 90.0f) {
            thisP->laneFlag[i] = 0;
        }
    }
}

/* Frame countdown: true on the frame the counter reaches zero. */
static inline u8 M709_FramesTick(s32 *timer)
{
    u8 done = 0;

    if (*timer > 0) {
        if (--*timer == 0) {
            done = 1;
        }
    }
    return done;
}

static inline u8 M709_FramesDone(s32 *timer)
{
    return M709_FramesTick(timer);
}

/* Every 5-10 seconds restarts the finished ambient motions and plays a sound. */
void fn_1_FB60(M709STAGE *thisP)
{
    s32 i;

    if (M709_FramesDone(&thisP->unk1C4)) {
        for (i = 0; i < 4; i++) {
            if (Hu3DMotionEndCheck(M709_MdlId(M709_MdlPtr(&thisP->mdl44[i])))) {
                Hu3DMotionTimeSet(M709_MdlId(M709_MdlPtr(&thisP->mdl44[i])), 0.0f);
                Hu3DModelAttrReset(M709_MdlId(M709_MdlPtr(&thisP->mdl44[i])), 0x40000002);
            }
        }
        fn_1_19584(0x538);
        M709_FramesSet(&thisP->unk1C4, SecToFramesF32(fn_1_307CC(5.0f, 10.0f)));
    }
}

/* Puts the lane markers on the door items of each maze (at most six per player). */
void fn_1_FC98(M709STAGE *thisP)
{
    M709MAZE *base;
    M709MAZE *tmp = lbl_1_bss_8;
    M709MAZE *st;
    s32 p;
    s32 n;
    s32 k;

    st = tmp;
    base = st;
    for (p = 0; p < 4; p++) {
        n = 0;
        for (k = 0; k < 12; k++) {
            M709ITEM *item = &base->items[p][k];

            if (item->type == 1 && n < 6) {
                M709MODELREC *mdl;

                M709_VecSet(&thisP->lane[p].pos[n], &item->pos);
                mdl = thisP->lane[p].mdl[n];
                fn_1_2D0E8(mdl, &thisP->lane[p].pos[n]);
                n++;
            }
        }
    }
}

/* Result scene: removes the maze models and shows the winners on the podium models. */
#pragma cplusplus on
extern "C" void fn_1_FDB4(M709STAGE *this_)
{
    M709MAZE *maze = M709_Maze();

    M709_MdlReset(&this_->mdl4D8, new M709MODELREC(M709_DATANUM(7)));
    M709_MdlReset(&this_->mdl4DC, new M709MODELREC(M709_DATANUM(8)));
    fn_1_2CFC8(M709_MdlPtr(&this_->mdl4D8), 1);
    fn_1_2CFC8(M709_MdlPtr(&this_->mdl4DC), 1);
    fn_1_2D35C(M709_MdlPtr(&this_->mdl4D8), 1);
    fn_1_2D35C(M709_MdlPtr(&this_->mdl4DC), 1);
    fn_1_2DB48(M709_MdlPtr(&this_->mdl4D8));
    fn_1_2CFC8(M709_MdlPtr(&this_->mdl4D8), 0x40000001);
    fn_1_2D394(M709_MdlPtr(&this_->mdl4D8), 15);
    fn_1_2D394(M709_MdlPtr(&this_->mdl4DC), 15);
    for (s32 i = 0; i < 4; i++) {
        M709RUNNER *r = &maze->runner[i];

        M709_MdlReset(&this_->mdl24[i], 0);
        M709_MdlReset(&this_->mdl34[i], 0);
        M709_MdlReset(&this_->mdl44[i], 0);
        M709_MdlReset(&this_->mdlB[0][i], 0);
        M709_MdlReset(&this_->mdlB[1][i], 0);
        M709_MdlReset(&this_->mdlB[2][i], 0);
        if (!r->unk38) {
            fn_1_2CFC8(M709_MdlPtr(&this_->runner[i]), 1);
        } else {
            Vec scale = { 0.4f, 0.4f, 0.4f };

            Hu3DModelRotSet(M709_MdlId(M709_MdlPtr(&this_->runner[i])), 0.0f, 180.0f, 0.0f);
            fn_1_2D000(M709_MdlPtr(&this_->mdl4D8), 1);
            fn_1_2D000(M709_MdlPtr(&this_->mdl4DC), 1);
            fn_1_2D394(M709_MdlPtr(&this_->mdl4D8), lbl_1_rodata_1538[i]);
            fn_1_2D394(M709_MdlPtr(&this_->mdl4DC), lbl_1_rodata_1538[i]);
            fn_1_2D4C4(M709_MdlPtr(&this_->runner[i]), &scale);
        }
    }
}
#pragma cplusplus reset

/* Deletes the template runner model once the four copies are made (auto_ptr passed by value). */
void fn_1_102DC(M709STAGE *thisP, M709MODELREC *mdl)
{
    if (mdl != 0) {
        if (mdl != 0) {
            fn_1_2CF80(mdl, -1);
        }
        OpDelete(mdl);
    }
}

M709GLOW *fn_1_10328(M709GLOW *thisP)
{
    s32 i;
    GXColor color;

    {
        M709GLOW *base = thisP;

        fn_1_28E4C(base, 10);
        fn_1_2B3E0(&base->hook);
        base->vtbl = lbl_1_data_E1C;
        base->hook.vtbl = (void **)(lbl_1_data_E1C + 0x10);
    }
    thisP->vtbl = lbl_1_data_DF8;
    thisP->hook.vtbl = (void **)(lbl_1_data_DF8 + 0x10);
    thisP->unk108 = 0.0f;
    {
        ANIMDATA *a0 = HuSprAnimRead(HuDataSelHeapReadNum(M709_DATANUM(0x1F), 0x10000000, 2));
        ANIMDATA *a1 = a0;
        ANIMDATA *a2 = a1;

        thisP->anim = a2;
    }
    color = lbl_1_rodata_196C;
    for (i = 6; i < 12; i++) {
        M709_VecSet(&thisP->pos[i], (Vec *)&lbl_1_rodata_17B4[i]);
        thisP->size[i] = 90.0f;
        M709_ColorSet(&thisP->color[i], &color);
    }
    fn_1_2D35C((M709MODELREC *)&thisP->hook, 5);
    return thisP;
}

M709SPOT *fn_1_104F8(M709SPOT *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_DF8;
        thisP->vtbl14 = lbl_1_data_DF8 + 0x10;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_E1C;
            thisP->vtbl14 = lbl_1_data_E1C + 0x10;
            fn_1_2B434((struct M709Hook_s *)&thisP->sub10, 0);
            fn_1_28F28(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_1059C(M709GLOW *thisP)
{
    f32 size;
    s32 i;

    thisP->unk108 += 6.283185307179586 / SecToFramesF32(0.3f);
    size = 75.0 + 100.0 * (0.025f * sin(thisP->unk108));
    for (i = 6; i < 12; i++) {
        thisP->size[i] = size;
    }
}

/* Model hook: draws glow sprites 6-11 as flat textured quads. */
void fn_1_10668(M709GLOW *thisP, Mtx mtx)
{
    Mtx trans;
    Mtx m;
    GXColor color2;
    s32 i;

    for (i = 6; i < 12; i++) {
        PSMTXTrans(trans, thisP->pos[i].x, thisP->pos[i].y, thisP->pos[i].z);
        PSMTXRotRad(m, 'x', 1.5707964f);
        PSMTXConcat(trans, m, m);
        PSMTXConcat(mtx, m, m);
        GXLoadPosMtxImm(m, GX_PNMTX0);
        GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
        HuSprTexLoad(thisP->anim, 0, 0, GX_CLAMP, GX_CLAMP, GX_LINEAR);
        GXSetCullMode(GX_CULL_NONE);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
        GXSetZCompLoc(GX_TRUE);
        GXSetAlphaUpdate(GX_TRUE);
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
        color2 = thisP->color[i];
        GXSetTevColor(GX_TEVREG0, color2);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_A0, GX_CA_TEXA, GX_CA_ZERO);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
        GXSetNumTexGens(1);
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
        GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(-thisP->size[i], 0.0f, thisP->size[i]);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition3f32(thisP->size[i], 0.0f, thisP->size[i]);
        GXTexCoord2f32(1.0f, 0.0f);
        GXPosition3f32(thisP->size[i], 0.0f, -thisP->size[i]);
        GXTexCoord2f32(1.0f, 1.0f);
        GXPosition3f32(-thisP->size[i], 0.0f, -thisP->size[i]);
        GXTexCoord2f32(0.0f, 1.0f);
    }
}

void fn_1_10B50(s32 *p)
{
    *p = 0;
}

M709MODELSET *fn_1_10B5C(M709MODELSET *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_38 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M709MARK *fn_1_10BB8(M709MARK *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_E1C;
        thisP->vtbl14 = lbl_1_data_E1C + 0x10;
        fn_1_2B434((struct M709Hook_s *)thisP->sub10, 0);
        fn_1_28F28(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
M709_HEADER_SINIT(fn_1_10C38, lbl_1_bss_78, lbl_1_bss_7C, lbl_1_data_B80, lbl_1_data_BB0, lbl_1_data_C10)
#pragma dont_inline reset

asm void fn_1_114A8(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_F7F0
}

asm void fn_1_114B0(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_E390
}

asm void fn_1_114B8(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_10BB8
}

asm void fn_1_114C0(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_10668
}

asm void fn_1_114C8(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_104F8
}

#pragma cplusplus on
/* vector<u16> constructor (the motion list): the base class constructor clears the three words. */
inline void M709_S16VecBaseCtor(M709S16VEC *self)
{
    self->unk0 = 0;
    self->count = 0;
    self->data = 0;
}
inline void M709_S16VecCtor(M709S16VEC *vec)
{
    M709S16VEC *base = vec;

    M709_S16VecBaseCtor(base);
}

/* auto_ptr constructor from a pointer. */
inline void M709_MdlPtrInit(M709MODELREC **pp, M709MODELREC *val) { *pp = val; }

/* auto_ptr<controller>::get, and the height of a player's spot light (a constant getter keeps `y + h` in
 * source order). */
inline M709PCTRL *M709_CtrlPtr(M709PCTRL *const *pp) { return *pp; }
inline f64 M709_SpotHeight(void) { return 350.0; }

/* auto_ptr<controller>::reset: the controller has a virtual destructor. */
inline void M709_CtrlReset(M709PCTRL **pp, M709PCTRL *val)
{
    if (*pp != val) {
        delete (M709PCtrlV *)*pp;
        *pp = val;
    }
}

extern "C" M709PLAYER *fn_1_114D0(M709PLAYER *this_, s32 i)
{
    MGACTOR_PARAM param;
    M709LIGHT *light;

    fn_1_28E4C(this_, 1);
    fn_1_24590(&this_->vtbl10);
    this_->vtbl = lbl_1_data_10DC;
    this_->vtbl10 = lbl_1_data_10DC + 0x10;
    this_->colMask = 0x10011 << i;
    this_->playerNo = i;
    this_->unk28 = RandMod(200);
    this_->unk3C = 0;
    this_->ctrl = 0;
    this_->mot = -1;
    M709_S16VecCtor(&this_->motions);
    M709_MdlPtrInit(&this_->item, new M709MODELREC(M709_DATANUM(0x17)));
    this_->wait = 0;
    M709_FramesSet(&this_->timer, SecToFramesF32(0.0f));
    this_->unk88 = 0;
    this_->lowerLight = 0;
    this_->itemHook = CharModelItemHookGet(GwPlayerConf[this_->playerNo].charNo, 16, 0);
    this_->unk90 = 0;
    this_->unkAC = 0.0f;
    this_->grp = GwPlayerConf[this_->playerNo].grp;
    fn_1_24698(&this_->vtbl10, 0);
    M709_SET_CB(this_->cb, lbl_1_data_100C);
    param.height = 150.0f;
    param.radius = 90.0f;
    param.param = this_->grp;
    param.type = 0;
    param.attr = 0;
    param.correctHookParam = 0;
    param.narrowHook = fn_1_11D90;
    param.correctHook = 0;
    {
        u32 motDataNum[17] = { 0xAA0070, 0xAA0071, 0xAA0072, 0xB00003, 0xB00004, 0xB00006, 0xB00007, 0xB00008, 0xB0000A,
                               0xB00009, 0xB0000D, 0xB0000E, 0xB00010, 0xB00011, 0xB00015, 0xB00015, 0 };

        this_->player = MgPlayerCreate(i, &param, 16, lbl_1_rodata_19F8[this_->playerNo], 1, motDataNum);
    }
    this_->model = this_->player->actor->mdlId;
    this_->charNo = this_->player->charNo;
    Hu3DModelLayerSet(this_->model, 3);
    CharEffectLayerSet(3);
    Hu3DModelCameraSet(this_->model, lbl_1_rodata_19F8[this_->playerNo]);
    MgActorColMaskSet(this_->player->actor, this_->colMask);
    Hu3DModelShadowSet(this_->model);
    if (this_->playerNo != 0) {
        Hu3DModelAttrSet(this_->model, 1);
    }
    Hu3DModelAttrSet(this_->model, 0x40000);
    this_->pos.x = 0.0f;
    this_->pos.y = 0.0f;
    this_->pos.z = 0.0f;
    this_->unk4C.x = 0.0f;
    this_->unk4C.y = 0.0f;
    this_->unk4C.z = 0.0f;
    this_->pos.x = lbl_1_data_FF4.x;
    this_->pos.y = lbl_1_data_FF4.y;
    this_->pos.z = lbl_1_data_FF4.z;
    this_->rotY = 180.0f;
    this_->itemType = 0;
    this_->introState = 0;
    this_->exitState = 0;
    this_->enterState = 0;
    this_->spawnState = 0;
    this_->trapState = 0;
    this_->trapDir = 0;
    MgActorPosSetHit(this_->player, &this_->pos);
    Hu3DModelPosSetV(this_->model, &this_->pos);
    Hu3DModelRotSet(this_->model, 0.0f, 180.0f, 0.0f);
    MgActorRotYSet(this_->player->actor, this_->rotY);
    MgPlayerAttrSet(this_->player, 1);
    M709_CtrlReset(&this_->ctrl, fn_1_11CC4(this_, i));
    this_->motions.count = 0;
    fn_1_139B0(this_, 0xB00000);
    fn_1_139B0(this_, 0xAA0070);
    fn_1_139B0(this_, 0xAA0071);
    fn_1_139B0(this_, 0xB00002);
    fn_1_139B0(this_, 0xAA0072);
    fn_1_139B0(this_, 0xB0000E);
    fn_1_139B0(this_, 0xAA0078);
    fn_1_139B0(this_, 0xB0001A);
    fn_1_139B0(this_, 0xB0001C);
    fn_1_139B0(this_, 0xAA0031);
    fn_1_139B0(this_, 0xB00006);
    fn_1_139B0(this_, 0xAA0058);
    fn_1_139B0(this_, 0xAA006B);
    fn_1_139B0(this_, 0xAA003C);
    CharMotionDataClose(this_->charNo);
    MgPlayerDespawnSet(this_->player->actor);
    light = M709_Light();
    fn_1_C0D8(light, this_->playerNo, this_->model);
    fn_1_2D35C(M709_MdlPtr(&this_->item), 3);
    fn_1_2D394(M709_MdlPtr(&this_->item), lbl_1_rodata_19F8[this_->playerNo]);
    fn_1_2CFC8(M709_MdlPtr(&this_->item), 0x40000001);
    fn_1_2D2DC(M709_MdlPtr(&this_->item), 1.0f);
    Hu3DModelHookSet(this_->model, this_->itemHook, M709_MdlId(M709_MdlPtr(&this_->item)));
    fn_1_C0D8(light, this_->playerNo, M709_MdlId(M709_MdlPtr(&this_->item)));
    Hu3DModelScaleSet(this_->model, 0.9f, 0.9f, 0.9f);
    return this_;
}
#pragma cplusplus reset

#pragma cplusplus on
extern "C" M709PLAYER *fn_1_11B84(M709PLAYER *this_, s16 del)
{
    if (this_ != 0) {
        this_->vtbl = lbl_1_data_10DC;
        this_->vtbl10 = lbl_1_data_10DC + 0x10;
        MgPlayerColDisable(this_->player->actor);
        if (&this_->item != 0) {
            M709_MDLPTR_DEL(this_->item);
        }
        if (&this_->motions != 0) {
            if (&this_->motions != 0) {
                if (&this_->motions != 0) {
                    u16 *const *p = &this_->motions.data;

                    if (*p != 0) {
                        u16 **q = &this_->motions.data;
                        u16 *d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        if (&this_->ctrl != 0) {
            delete (M709PCtrlV *)this_->ctrl;
        }
        fn_1_245AC(&this_->vtbl10, 0);
        fn_1_28F28(this_, 0);
        if (del > 0) {
            OpDelete(this_);
        }
    }
    return this_;
}
#pragma cplusplus reset

/* Creates the controller of player i: the COM maze runner or the human pad reader. */
M709PCTRL *fn_1_11CC4(M709PLAYER *owner, s32 i)
{
    if (GwPlayerConf[i].iscom) {
        M709COMCTRL *com = OpNew(sizeof(M709COMCTRL));

        if (com != 0) {
            com = fn_1_370(com, (M709CTRLOWNER *)owner, i, GwPlayerConf[i].dif);
        }
        return (M709PCTRL *)com;
    } else {
        M709HUMANCTRL *human = OpNew(sizeof(M709HUMANCTRL));

        if (human != 0) {
            human = fn_1_70(human, (M709CTRLOWNER *)owner);
        }
        return (M709PCTRL *)human;
    }
}

/* Narrow collision hook: counts player-player bumps. */
int fn_1_11D90(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b)
{
    M709MAZE *maze;
    M709PLAYER *player;
    M709MAZE *m1;
    M709MAZE *m2;

    if (b->type != 0) {
        return 0;
    }
    m1 = lbl_1_bss_8;
    m2 = m1;
    maze = m2;
    player = fn_1_9230(maze, b->paramB);
    fn_1_11E04(player);
    return 1;
}

#pragma dont_inline on
void fn_1_11E04(M709PLAYER *thisP)
{
    thisP->unk90++;
    if (thisP->unk90 >= thisP->unk28) {
        thisP->unk28 = RandMod(100);
        thisP->unk90 = 0;
        thisP->unk3C = 1;
    }
}
#pragma dont_inline reset

void fn_1_11E64(void)
{
}

/* Intro: walk to the gate, wait 2.5 seconds, then walk to the maze entrance. */
void fn_1_11E68(M709PLAYER *thisP)
{
    M709MAZE *maze;
    M709RUNNER *r;
    s32 wait;
    M709MAZE *tmp = lbl_1_bss_8;
    M709MAZE *tmp2;
    Vec dir;
    u8 done;

    tmp2 = tmp;
    maze = tmp2;
    r = &maze->runner[thisP->playerNo];
    dir = lbl_1_rodata_1D5C;

    switch (thisP->introState) {
    case 0:
        PSVECSubtract(&lbl_1_data_1000, &thisP->pos, &dir);
        if (dir.x != 0.0f || dir.y != 0.0f || dir.z != 0.0f) {
            PSVECNormalize(&dir, &dir);
        }
        PSVECScale(&dir, &dir, 7.0f);
        PSVECAdd(&thisP->pos, &dir, &thisP->pos);
        Hu3DModelPosSetV(thisP->model, &thisP->pos);
        if (50.0 >= sqrt(PSVECSquareDistance(&thisP->pos, &lbl_1_data_1000))) {
            wait = SecToFramesF32(2.5f);
            thisP->wait = wait;
            fn_1_138C4(thisP, 1, 0, 0, 8.0f);
            thisP->introState = 1;
        }
        break;
    case 1:
        M709_TIMER_TICK(done, thisP->wait);
        if (done) {
            fn_1_138C4(thisP, 2, 0, 0, 8.0f);
            thisP->introState = 2;
        }
        break;
    case 2: {
        Vec target = { 0.0f, 0.0f, 0.0f };

        PSVECSubtract(&target, &thisP->pos, &dir);
        if (dir.x != 0.0f || dir.y != 0.0f || dir.z != 0.0f) {
            PSVECNormalize(&dir, &dir);
        }
        PSVECScale(&dir, &dir, 5.0f);
        PSVECAdd(&thisP->pos, &dir, &thisP->pos);
        Hu3DModelPosSetV(thisP->model, &thisP->pos);
        if (50.0 >= sqrt(PSVECSquareDistance(&thisP->pos, &target))) {
            fn_1_138C4(thisP, 1, 0, 0, 8.0f);
            thisP->introState = 0;
            M709_SET_CB(thisP->cb, lbl_1_data_1018);
        }
        break;
    }
    }
}

/* Race: picks up items, checks the goal and follows the actor. */
void fn_1_12464(M709PLAYER *thisP)
{
    M709MAZE *maze;
    M709MAZE *m1;
    M709MAZE *m2;
    M709RUNNER *r;

    m1 = lbl_1_bss_8;
    m2 = m1;
    maze = m2;
    r = &maze->runner[thisP->playerNo];
    fn_1_13A24(thisP);
    fn_1_13F50(thisP);
    MgActorPosGet(thisP->player->actor, &thisP->pos);
    MgActorRotYGet(thisP->player->actor, &thisP->rotY);
}

/* Goal reached: wait, then run out of the maze (towards z = -6000). */
void fn_1_124FC(M709PLAYER *thisP)
{
    M709MAZE *maze;
    M709MAZE *m1;
    M709MAZE *m2;
    M709RUNNER *r;
    u8 done;

    m1 = lbl_1_bss_8;
    m2 = m1;
    maze = m2;
    r = &maze->runner[thisP->playerNo];
    switch (thisP->exitState) {
    case 0:
        M709_TIMER_TICK(done, thisP->wait);
        if (done) {
            fn_1_138C4(thisP, 3, 0, 0, 8.0f);
            thisP->exitState = 1;
        }
        break;
    case 1: {
        Vec dir = { 0.0f, 0.0f, 0.0f };
        Vec target = { 0.0f, 0.0f, 0.0f };

        target.z = -6000.0f;
        PSVECSubtract(&target, &thisP->pos, &dir);
        if (dir.x != 0.0f || dir.y != 0.0f || dir.z != 0.0f) {
            PSVECNormalize(&dir, &dir);
        }
        PSVECScale(&dir, &dir, 10.0f);
        PSVECAdd(&thisP->pos, &dir, &thisP->pos);
        Hu3DModelPosSetV(thisP->model, &thisP->pos);
        if (50.0 >= sqrt(PSVECSquareDistance(&thisP->pos, &target))) {
            CharModelHookDustCreate(thisP->charNo, thisP->itemHook);
            fn_1_138C4(thisP, 0, 0, 0, 8.0f);
            thisP->exitState = 0;
            M709_SET_CB(thisP->cb, lbl_1_data_1024);
        }
        break;
    }
    }
}

/* Result scene: run in from z = 3200 to z = 3800. */
void fn_1_128A0(M709PLAYER *thisP)
{
    M709MAZE *maze;
    M709MAZE *m1;
    M709MAZE *m2;
    M709RUNNER *r;

    m1 = lbl_1_bss_8;
    m2 = m1;
    maze = m2;
    r = &maze->runner[thisP->playerNo];
    switch (thisP->enterState) {
    case 0: {
        Vec start = { 0.0f, 0.0f, 0.0f };

        start.z = 3200.0f;
        thisP->pos.x = start.x;
        thisP->pos.y = start.y;
        thisP->pos.z = start.z;
        Hu3DModelPosSetV(thisP->model, &thisP->pos);
        Hu3DModelRotSet(thisP->model, 0.0f, 0.0f, 0.0f);
        fn_1_138C4(thisP, 3, 0, 0, 8.0f);
        thisP->enterState = 1;
        break;
    }
    case 1: {
        Vec dir = { 0.0f, 0.0f, 0.0f };
        Vec target = { 0.0f, 0.0f, 0.0f };

        target.z = 3800.0f;
        PSVECSubtract(&target, &thisP->pos, &dir);
        if (dir.x != 0.0f || dir.y != 0.0f || dir.z != 0.0f) {
            PSVECNormalize(&dir, &dir);
        }
        PSVECScale(&dir, &dir, 10.0f);
        PSVECAdd(&thisP->pos, &dir, &thisP->pos);
        Hu3DModelPosSetV(thisP->model, &thisP->pos);
        if (50.0 >= sqrt(PSVECSquareDistance(&thisP->pos, &target))) {
            fn_1_138C4(thisP, 0, 0, 0, 8.0f);
            thisP->enterState = 0;
            M709_SET_CB(thisP->cb, lbl_1_data_1030);
        }
        break;
    }
    }
}

/* Door trap hit: knocked down for 1.5 seconds, then respawn where the player stands. */
void fn_1_12C94(M709PLAYER *thisP)
{
    u8 done;
    s32 wait;

    switch (thisP->spawnState) {
    case 0:
        wait = SecToFramesF32(1.5f);
        thisP->wait = wait;
        fn_1_138C4(thisP, 6, 0, 0, 8.0f);
        thisP->spawnState = 1;
        break;
    case 1:
        M709_TIMER_TICK(done, thisP->wait);
        if (done) {
            fn_1_138C4(thisP, 1, 0, 0, 8.0f);
            MgPlayerSpawn(thisP->player, &thisP->pos);
            MgPlayerAttrReset(thisP->player, 1);
            thisP->spawnState = 0;
            M709_SET_CB(thisP->cb, lbl_1_data_103C);
        }
        break;
    }
}

/* Floor trap: fall, turn to face the room centre and walk back into it. */
void fn_1_12DE0(M709PLAYER *thisP)
{
    M709RUNNER *r;
    u8 done;
    M709MAZE *maze;
    s16 pan;
    M709MAZE *tmp;
    M709MAZE *tmp2;

    tmp = lbl_1_bss_8;
    tmp2 = tmp;
    maze = tmp2;
    r = &maze->runner[thisP->playerNo];
    {
        f32 fromRot[4] = { 180.0f, 270.0f, 0.0f, 90.0f };
        f32 toRot[4] = { 0.0f, 90.0f, 180.0f, 270.0f };

        switch (thisP->trapState) {
        case 0:
            M709_TIMER_TICK(done, thisP->wait);
            if (done) {
                if (GwPlayerConf[thisP->playerNo].iscom == 0) {
                    omVibrate(thisP->playerNo, 45, 7, 3);
                }
                pan = fn_1_19C10(lbl_1_rodata_19F8[thisP->playerNo], &thisP->pos);
                CharFXPlayPan(thisP->charNo, 0x204, pan);
                fn_1_138C4(thisP, 7, 0, 1, 8.0f);
                thisP->trapState = 1;
            }
            break;
        case 1: {
            Vec dir = { 0.0f, 0.0f, 0.0f };

            if (Hu3DMotionEndCheck(thisP->model)) {
                if (100.0f <= r->pos.x - r->roomPos.x) {
                    thisP->trapDir = 3;
                }
                if (-100.0f >= r->pos.x - r->roomPos.x) {
                    thisP->trapDir = 1;
                }
                if (100.0f <= r->pos.z - r->roomPos.z) {
                    thisP->trapDir = 2;
                }
                if (-100.0f >= r->pos.z - r->roomPos.z) {
                    thisP->trapDir = 0;
                }
                thisP->rotY = fromRot[thisP->trapDir];
                MgActorRotYSet(thisP->player->actor, thisP->rotY);
                MgActorPosSetRaw(thisP->player->actor, &thisP->pos);
                Hu3DModelPosSetV(thisP->model, &thisP->pos);
                Hu3DModelRotSet(thisP->model, 0.0f, thisP->rotY, 0.0f);
                PSVECSubtract(&r->roomPos, &thisP->pos, &dir);
                if (dir.x != 0.0f || dir.y != 0.0f || dir.z != 0.0f) {
                    PSVECNormalize(&dir, &dir);
                }
                fn_1_138C4(thisP, 8, 0, 0, 8.0f);
                thisP->trapState = 2;
            }
            break;
        }
        case 2: {
            Vec dir = { 0.0f, 0.0f, 0.0f };
            f32 step;
            f32 left;
            f32 range;
            f32 absLeft;
            f32 absStep;

            range = toRot[thisP->trapDir] - fromRot[thisP->trapDir];
            step = range / 10.0f;
            left = toRot[thisP->trapDir] - thisP->rotY;

            if (left < 0.0f) {
                absLeft = -left;
            } else {
                absLeft = left;
            }
            if (step < 0.0f) {
                absStep = -step;
            } else {
                absStep = step;
            }
            if (absLeft > absStep) {
                thisP->rotY += step;
            } else {
                thisP->rotY = toRot[thisP->trapDir];
            }
            PSVECSubtract(&r->roomPos, &thisP->pos, &dir);
            if (dir.x != 0.0f || dir.y != 0.0f || dir.z != 0.0f) {
                PSVECNormalize(&dir, &dir);
            }
            PSVECScale(&dir, &dir, 10.0f);
            PSVECAdd(&thisP->pos, &dir, &thisP->pos);
            MgActorRotYSet(thisP->player->actor, thisP->rotY);
            MgActorPosSetHit(thisP->player, &thisP->pos);
            Hu3DModelPosSetV(thisP->model, &thisP->pos);
            Hu3DModelRotSet(thisP->model, 0.0f, thisP->rotY, 0.0f);
            if (30.000002f >= sqrt(PSVECSquareDistance(&thisP->pos, &r->roomPos))) {
                thisP->trapState = 3;
            }
            break;
        }
        case 3:
            MgPlayerAttrReset(thisP->player, 1);
            MgPlayerSpawn(thisP->player, &thisP->pos);
            fn_1_138C4(thisP, 1, 0, 0, 8.0f);
            thisP->trapState = 0;
            M709_SET_CB(thisP->cb, lbl_1_data_1048);
            break;
        }
    }
}

/* Per-frame update: controller, state, spot light and the collision group of the maze third. */
#pragma cplusplus on
extern "C" void fn_1_13554(M709PLAYER *this_)
{
    M709LIGHT *light = M709_Light();
    M709PCTRL *ctrl = M709_CtrlPtr(&this_->ctrl);
    Vec lightPos = { 0.0f, 0.0f, 0.0f };

    lightPos.x = this_->pos.x;
    lightPos.y = this_->pos.y + M709_SpotHeight();
    lightPos.z = this_->pos.z;
    fn_1_0(ctrl);
    if (fn_1_1E688(&this_->cb)) {
        (((M709PtmfObj *)this_)->*(*(M709PTMFN0 *)&this_->cb))();
    }
    fn_1_BEFC(light, this_->lowerLight, this_->playerNo, lightPos);
    if (this_->pos.z >= 1000.0f) {
        this_->colMask = 0x10011 << this_->playerNo;
    } else if (this_->pos.z <= -1000.0f) {
        this_->colMask = (0x10011 << this_->playerNo) << 8;
    } else {
        this_->colMask = (0x10011 << this_->playerNo) << 4;
    }
    MgActorColMaskSet(this_->player->actor, this_->colMask);
}
#pragma cplusplus reset

/* Result scene placement: winners on the podium, the others in a line behind it. */
void fn_1_136D8(M709PLAYER *thisP)
{
    M709MAZE *maze;
    M709RUNNER *r;
    s32 losers;
    M709MAZE *m1;
    M709MAZE *m2;

    m1 = lbl_1_bss_8;
    m2 = m1;
    maze = m2;
    r = &maze->runner[thisP->playerNo];
    losers = 3 - maze->unk110;
    if (r->unk38) {
        const Vec *spot = &lbl_1_rodata_1C74[lbl_1_rodata_1CB0[maze->unk110][lbl_1_bss_94]];

        thisP->pos.x = spot->x;
        thisP->pos.y = spot->y;
        thisP->pos.z = spot->z;
        lbl_1_bss_94++;
    } else {
        f64 lineX = -90.0 * losers + 180.0 * lbl_1_bss_98;

        thisP->pos.x = lineX;
        thisP->pos.y = 270.0f;
        thisP->pos.z = -300.0f;
        lbl_1_bss_98++;
    }
    Hu3DModelPosSetV(thisP->model, &thisP->pos);
    M709_SET_CB(thisP->cb, lbl_1_data_1054);
}

static inline s16 *M709_MotAt(M709S16VEC *vec, u32 i)
{
    return (s16 *)fn_1_14904(vec, i);
}

void fn_1_138C4(M709PLAYER *thisP, u32 mot, u8 force, u8 loop, f32 blend)
{
    if (thisP->mot != mot || force != 0) {
        s16 id;

        id = *M709_MotAt(&thisP->motions, mot);

        CharModelAttrSet(thisP->charNo, 0x40000002);
        if (force == 1) {
            CharMotionSet(thisP->charNo, id);
        } else {
            CharMotionShiftSet(thisP->charNo, id, 0.0f, blend, loop == 0 ? 0x40000001 : 0);
        }
        CharMotionSpeedSet(thisP->charNo, 1.0f);
        thisP->mot = mot;
    }
}

void fn_1_139B0(M709PLAYER *thisP, u32 dataNum)
{
    s16 mot = CharMotionCreate(thisP->charNo, dataNum);
    u16 **pd = &thisP->motions.data;
    u16 *end = *pd + thisP->motions.count;

    fn_1_1497C(&thisP->motions, end, 1, (u16 *)&mot);
}

/* Item pickup: door items (type 1) knock the player back and open the door, floor traps (type 2) drop him. */
void fn_1_13A24(M709PLAYER *thisP)
{
    M709MAZE *maze;
    M709RUNNER *r;
    s32 unused;
    s32 k;
    s32 wait;
    M709MAZE *tmp;
    M709MAZE *st;
    M709TRAPMARKS *marks;
    M709TRAPMARKS *marks2;

    tmp = lbl_1_bss_8;
    st = tmp;
    maze = st;
    r = &maze->runner[thisP->playerNo];
    unused = 0;
    {
        f32 angle[4] = { 0.0f, 90.0f, 180.0f, 270.0f };
        Vec hitRot = { 0.0f, 0.0f, 0.0f };

        for (k = 0; k < 12; k++) {
            M709ITEM *item = &maze->items[thisP->playerNo][k];

            if (item->radius >= sqrt(PSVECSquareDistance(&thisP->pos, &item->pos))) {
                thisP->itemType = item->type;
                switch (thisP->itemType) {
                case 0:
                    break;
                case 1: {
                    Vec hitPos = r->pos;

                    hitPos.y += 100.0f;
                    MgPlayerAttrSet(thisP->player, 1);
                    MgPlayerDespawnSet(thisP->player->actor);
                    item->type = 0;
                    r->sentBack = 1;
                    maze->flags[thisP->playerNo][item->slot * 2] = 1;
                    fn_1_19584(lbl_1_rodata_1C64[thisP->playerNo]);
                    if (GwPlayerConf[thisP->playerNo].iscom == 0) {
                        omVibrate(thisP->playerNo, 45, 7, 3);
                    }
                    switch (item->slot) {
                    case 5:
                    case 6:
                        if (r->pos.x <= item->pos.x) {
                            hitRot.y = 90.0f;
                            hitPos.x += 50.0f;
                        } else {
                            hitRot.y = 270.0f;
                            hitPos.x -= 50.0f;
                        }
                        break;
                    default:
                        if (r->pos.z <= item->pos.z) {
                            hitRot.y = 0.0f;
                            hitPos.z += 50.0f;
                        } else {
                            hitRot.y = 180.0f;
                            hitPos.z -= 50.0f;
                        }
                        break;
                    }
                    CharEffectHitCreate(lbl_1_rodata_19F8[thisP->playerNo], &hitPos, &hitRot);
                    M709_SET_CB(thisP->cb, lbl_1_data_1060);
                    break;
                }
                case 2:
                    MgPlayerAttrSet(thisP->player, 1);
                    MgPlayerDespawnSet(thisP->player->actor);
                    r->sentBack = 2;
                    wait = SecToFramesF32(0.5f);
                    thisP->wait = wait;
                    marks = lbl_1_bss_30;
                    marks2 = marks;
                    fn_1_18650(marks2, thisP->playerNo, &item->pos);
                    thisP->trapState = 0;
                    M709_SET_CB(thisP->cb, lbl_1_data_106C);
                    break;
                }
            }
        }
    }
}

/* Distance before the last room's centre that counts as the goal (a constant getter keeps `z + range` in
 * source order). */
static inline f32 M709_GoalRange(void)
{
    return 100.0f;
}

/* Goal check (one player per frame): reaching the last room ends the race for that player. */
void fn_1_13F50(M709PLAYER *thisP)
{
    M709MAZE *maze;
    M709RUNNER *r;
    s32 frame;
    M709MAZE *tmp;
    M709MAZE *tmp2;

    tmp = lbl_1_bss_8;
    tmp2 = tmp;
    maze = tmp2;
    r = &maze->runner[thisP->playerNo];
    frame = maze->frame;
    if (frame % 4 == thisP->playerNo && r->pos.z <= maze->rooms[thisP->playerNo][M709_ROOMS - 1].pos.z + M709_GoalRange()) {
        r->goal = 1;
        r->unk38 = 1;
        maze->unk110++;
        M709_SET_CB(thisP->cb, lbl_1_data_1078);
    }
}

/* Event handler. */
void fn_1_14048(M709PLAYER *thisP, M709MSG *msg)
{
    M709MAZE *maze = M709_Maze();
    M709RUNNER *r = &maze->runner[thisP->playerNo];
    M709LIGHT *light = M709_Light();
    Vec unused = { 0.0f, 0.0f, 0.0f };

    switch (msg->type) {
    case 0:
        if (thisP->playerNo == 0) {
            thisP->lowerLight = 1;
            fn_1_138C4(thisP, 2, 0, 0, 8.0f);
            M709_FramesSet(&thisP->timer, SecToFramesF32(0.7f));
            M709_SET_CB(thisP->cb, lbl_1_data_1084);
        }
        break;
    case 1:
        thisP->lowerLight = 0;
        fn_1_138C4(thisP, 1, 0, 0, 8.0f);
        M709_VecSet(&thisP->pos, &lbl_1_data_E60[thisP->playerNo]);
        MgActorPosSetHit(thisP->player, &thisP->pos);
        Hu3DModelPosSetV(thisP->model, &thisP->pos);
        MgActorRotYSet(thisP->player->actor, thisP->rotY);
        MgPlayerSpawn(thisP->player, &thisP->pos);
        Hu3DModelAttrReset(thisP->model, 1);
        M709_SET_CB(thisP->cb, lbl_1_data_1090);
        break;
    case 3:
        MgPlayerAttrReset(thisP->player, 1);
        break;
    case 6:
        MgPlayerDespawnSet(thisP->player->actor);
        MgPlayerAttrSet(thisP->player, 1);
        if (maze->unk110 != 0) {
            if (r->unk38) {
                CharModelHookDustCreate(thisP->charNo, thisP->itemHook);
                fn_1_138C4(thisP, 0, 0, 0, 16.0f);
                M709_FramesSet(&thisP->wait, SecToFramesF32(2.0f));
            } else {
                fn_1_138C4(thisP, 1, 0, 0, 16.0f);
            }
        } else {
            CharModelHookDustCreate(thisP->charNo, thisP->itemHook);
            fn_1_138C4(thisP, 0, 0, 0, 16.0f);
        }
        M709_SET_CB(thisP->cb, lbl_1_data_109C);
        break;
    case 8:
        if (maze->unk110 != 0) {
            if (!r->unk38) {
                Hu3DModelAttrSet(thisP->model, 1);
            } else {
                M709_SET_CB(thisP->cb, lbl_1_data_10A8);
            }
        }
        break;
    case 9:
        if (maze->runner[thisP->playerNo].unk38) {
            fn_1_138C4(thisP, 10, 0, 1, 8.0f);
        } else {
            fn_1_138C4(thisP, 9, 0, 1, 8.0f);
        }
        break;
    }
}

M709INTVEC *fn_1_146E4(M709INTVEC *thisP, s16 del)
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

M709INTVEC *fn_1_14778(M709INTVEC *thisP, s16 del)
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
class M709CtrlV {
public:
    virtual ~M709CtrlV();
};
#pragma cplusplus reset

#pragma auto_inline off

#pragma cplusplus on
extern "C" M709CTRLHOLDER *fn_1_14804(M709CTRLHOLDER *self, s16 del)
{
    if (self != 0) {
        delete (M709CtrlV *)self->ctrl;
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus off

#pragma auto_inline reset

M709INTVEC *fn_1_14880(M709INTVEC *thisP, s16 del)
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

u16 *fn_1_14904(M709S16VEC *thisP, u32 idx)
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

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1497C {
extern "C" char lbl_1_data_113B[];
extern "C" char lbl_1_data_111E[];
extern "C" void fn_1_1497C(__vector<u16, lbl_1_data_113B> *self, u16 *position, u32 count, const u16 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_111E);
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


/* Static init of the player source file: the shared header globals, then its own timings and positions. */
#pragma dont_inline on
#pragma dont_inline reset

#pragma dont_inline on
/* Static init of the player source file: the shared header globals, then its own timings and positions. */
void fn_1_14D2C(void)
{
    M709_HEADER_INIT(lbl_1_bss_80, lbl_1_bss_84, lbl_1_data_E60, lbl_1_data_E90, lbl_1_data_EF0)
    lbl_1_bss_88 = SecToFrames(2);
    lbl_1_bss_8C = SecToFramesF(3.5);
    lbl_1_bss_90 = SecToFramesF(3.5);
    lbl_1_data_FF4.z = 4350.0f;
    lbl_1_data_1000.z = 3800.0f;
}
#pragma dont_inline reset


asm void fn_1_15630(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_14048
}

asm void fn_1_15638(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_11B84
}

ANIMDATA *fn_1_15640(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    HuSprAnimLock(anim);
    return anim;
}

M709CAMERA *fn_1_1568C(M709CAMERA *thisP)
{
    fn_1_28E4C(thisP, 8);
    fn_1_24590(&thisP->vtbl10);
    thisP->vtbl = lbl_1_data_12F0;
    thisP->vtbl10 = lbl_1_data_12F0 + 0x10;
    fn_1_23710(&thisP->look);
    thisP->unkCC = 0;
    thisP->model = -1;
    M709_SET_CB(thisP->cb, lbl_1_data_12B4);
    fn_1_24698(&thisP->vtbl10, 0);
    Hu3DCameraCreate(15);
    Hu3DBGColorSet(0, 0, 0);
    fn_1_21D94(&thisP->look.look, (M709POSE *)&lbl_1_rodata_219C);
    return thisP;
}

M709CAMERA *fn_1_1576C(M709CAMERA *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_12F0;
        thisP->vtbl10 = lbl_1_data_12F0 + 0x10;
        fn_1_245AC(&thisP->vtbl10, 0);
        fn_1_28F28(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma cplusplus on
extern "C" void fn_1_157EC(M709CAMERA *this_)
{
    if (fn_1_1E688(&this_->cb)) {
        (((M709PtmfObj *)this_)->*(*(M709PTMFN0 *)&this_->cb))();
    }
}
#pragma cplusplus reset

void fn_1_15834(void)
{
}

void fn_1_15838(M709CAMERA *thisP)
{
    Hu3DModelKill(thisP->model);
    M709_SET_CB(thisP->cb, lbl_1_data_12C0);
}

/* Four quarter-screen viewports, one per player. */
void fn_1_158A4(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        s32 x = (i % 2) * 321;
        s32 y = (i / 2) * 241;

        Hu3DCameraPerspectiveSet(lbl_1_rodata_1F40[i], 45.0f, 1.0f, 7000.0f, 1.2f);
        fn_1_1CAF0(lbl_1_rodata_1F40[i]);
        fn_1_1C1F4(lbl_1_rodata_1F40[i], x, 319, y, 239);
    }
    fn_1_1CCF0(320, 240);
    fn_1_1CC48(2);
}

/* Race camera offsets over a runner (constant getters: the height is a real argument, `z + back` keeps its
 * source order). */
static inline f64 M709_CamHeight(void)
{
    return 600.0;
}

static inline f32 M709_CamBack(void)
{
    return 600.0f;
}

/* Race: every camera looks down on its runner from 600 above and 600 behind. */
void fn_1_159B4(M709CAMERA *thisP)
{
    M709MAZE *maze;
    s32 i;

    maze = M709_Maze();

    for (i = 0; i < 4; i++) {
        M709RUNNER *r = &maze->runner[i];
        Vec pos = { 0.0f, 0.0f, 0.0f };
        Vec up = { 0.0f, 1.0f, 0.0f };
        Vec target = { 0.0f, 0.0f, 0.0f };

        M709_VecSetD(&pos, r->pos.x, M709_CamHeight(), r->pos.z + M709_CamBack());
        M709_VecSetD(&target, r->pos.x, 0.0f, r->pos.z - 100.0f);

        Hu3DCameraPosSetV(lbl_1_rodata_1F40[i], &pos, &up, &target);
    }
}

/* Result: full-screen view for the winners' cameras, the others are switched off. */
void fn_1_15B5C(M709CAMERA *thisP)
{
    M709MAZE *maze;
    M709MAZE *tmp;
    M709MAZE *tmp2;
    M709STAGE *stage;
    M709STAGE *stmp;
    M709STAGE *stmp2;
    s32 i;
    s32 i2;

    tmp = lbl_1_bss_8;
    tmp2 = tmp;
    maze = tmp2;
    stmp = lbl_1_bss_38;
    stmp2 = stmp;
    stage = stmp2;

    for (i = 0; i < 4; i++) {
        M709RUNNER *r = &maze->runner[i];

        if (!r->unk38) {
            Hu3DCameraViewportSet(lbl_1_rodata_1F40[i], 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
            Hu3DCameraScissorSet(lbl_1_rodata_1F40[i], 0, 0, 0, 0);
        } else {
            Hu3DCameraViewportSet(lbl_1_rodata_1F40[i], 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
            Hu3DCameraScissorSet(lbl_1_rodata_1F40[i], 0, 0, 640, 480);
        }
    }
    for (i2 = 0; i2 < 4; i2++) {
        fn_1_1FD34(&thisP->views[i2]);
        fn_1_21D94(&thisP->views[i2], (M709POSE *)&lbl_1_rodata_219C);
        fn_1_1FEEC((M709CAMENT *)&thisP->views[i2], lbl_1_rodata_1F40[i2]);
    }
    Hu3DModelCameraInfoSet(M709_MdlGet(stage->mdl4D8), 15);
    M709_SET_CB(thisP->cb, lbl_1_data_12CC);
}

/* Event handler. */
void fn_1_15DB0(M709CAMERA *thisP, M709MSG *msg)
{
    M709MAZE *maze;

    maze = M709_Maze();

    switch (msg->type) {
    case 0:
        break;
    case 1:
        fn_1_158A4();
        M709_SET_CB(thisP->cb, lbl_1_data_12D8);
        break;
    case 8:
        if (maze->unk110 != 0) {
            M709_SET_CB(thisP->cb, lbl_1_data_12E4);
        }
        break;
    }
}

void fn_1_15F78(M709CAMERA *thisP)
{
    Hu3DModelKill(thisP->model);
}

#pragma dont_inline on
M709_HEADER_SINIT(fn_1_15FAC, lbl_1_bss_A0, lbl_1_bss_A4, lbl_1_data_1158, lbl_1_data_1188, lbl_1_data_11E8)
#pragma dont_inline reset

asm void fn_1_1681C(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_15DB0
}

asm void fn_1_16824(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_1576C
}

M709TIMER *fn_1_1682C(M709TIMER *thisP)
{
    M709TIMER *t;

    fn_1_24590(thisP);
    t = (M709TIMER *)((u8 *)thisP + 4);
    if (t != 0) {
        t = (M709TIMER *)((u8 *)t - 4);
    }
    lbl_1_bss_34 = t;
    fn_1_28E4C((u8 *)thisP + 4, 0);
    thisP->vtbl = lbl_1_data_14A4;
    thisP->vtbl0C = lbl_1_data_14A4 + 0x10;
    thisP->started = 0;
    thisP->unk19 = 0;
    thisP->elapsed = 0.0f;
    fn_1_24698(thisP, 0);
    thisP->timer = MgTimerCreate(0);
    MgTimerParamSet(thisP->timer, 0x708, 0, 0);
    MgTimerBackColorSet(thisP->timer, 0, 0, 0);
    M709_SET_CB(thisP->cb, lbl_1_data_1474);
    return thisP;
}

M709TIMER *fn_1_16944(M709TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_14A4;
        thisP->vtbl0C = lbl_1_data_14A4 + 0x10;
        MgTimerKill(thisP->timer);
        fn_1_28F28((u8 *)thisP + 4, 0);
        if ((u8 *)thisP + 4 != 0) {
            lbl_1_bss_34 = NULL;
        }
        fn_1_245AC(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma cplusplus on
extern "C" void fn_1_169E8(M709TIMER *this_)
{
    if (fn_1_1E688(&this_->cb)) {
        (((M709PtmfObj *)this_)->*(*(M709PTMFN0 *)&this_->cb))();
    }
}
#pragma cplusplus reset

void fn_1_16A30(M709TIMER *thisP)
{
    thisP->started = 0;
    thisP->unk19 = 1;
}

u8 Timer_DoneCheck(M709TIMER *thisP)
{
    u8 ret = 0;

    if (MgTimerDoneCheck(thisP->timer) && thisP->started) {
        ret = 1;
    }
    return ret;
}

void fn_1_16A9C(void)
{
}

void fn_1_16AA0(M709TIMER *thisP)
{
    thisP->elapsed += 0.016666666666666666;
    if (thisP->elapsed >= 270.0f && !thisP->started) {
        thisP->started = 1;
        MgTimerModeOnSet(thisP->timer, 1);
    }
}

void fn_1_16B20(M709TIMER *thisP)
{
    if (thisP->started) {
        if (thisP->timer->stopF == 0) {
            thisP->timer->stopF = 1;
            thisP->timer->mode = 1;
        }
    }
    M709_SET_CB(thisP->cb, lbl_1_data_1480);
}

/* Event handler: 3 stops the clock, 6 switches to the end state. */
void fn_1_16B98(M709TIMER *thisP, M709MSG *msg)
{
    switch (msg->type) {
    case 3:
        thisP->started = 0;
        thisP->unk19 = 1;
        M709_SET_CB(thisP->cb, lbl_1_data_148C);
        break;
    case 6:
        M709_SET_CB(thisP->cb, lbl_1_data_1498);
        break;
    }
}

M709TIMER *fn_1_16C44(M709TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_34 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
M709_HEADER_SINIT(fn_1_16CA0, lbl_1_bss_A8, lbl_1_bss_AC, lbl_1_data_1318, lbl_1_data_1348, lbl_1_data_13A8)
#pragma dont_inline reset

asm void fn_1_17510(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_169E8
}

asm void fn_1_17518(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_16944
}

/* Shows the marker to its player's camera only. */
static inline void M709_MarkCameraSet(M709TRAPMARK *mark)
{
    Hu3DModelCameraSet(M709_MdlId(&mark->base.m), lbl_1_rodata_2558[mark->playerNo]);
}

M709TRAPMARK *fn_1_17520(M709TRAPMARK *thisP, s32 dataNum, s32 playerNo)
{
    fn_1_2E6BC(&thisP->base, dataNum);
    thisP->playerNo = playerNo;
    thisP->mot = -1;
    thisP->active = 0;
    thisP->scale = 0.0f;
    thisP->wait = 0.0f;
    thisP->rotY = 0.0f;
    thisP->rotTarget = 0.0f;
    thisP->rotDir = 0.0f;
    thisP->cb = lbl_1_rodata_29A0;
    thisP->pos.x = 0.0f;
    thisP->pos.y = 0.0f;
    thisP->pos.z = 0.0f;
    fn_1_2E974(&thisP->base, (u32 *)lbl_1_rodata_27D4, 3);
    fn_1_2CFC8(&thisP->base.m, 1);
    fn_1_2D35C(&thisP->base.m, 3);
    M709_MarkCameraSet(thisP);
    M709_SET_CB(thisP->cb, lbl_1_data_1624);
    fn_1_17E00(thisP, M709_DATANUM(0x14), 1, 8.0f);
    return thisP;
}

void *fn_1_176D0(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_2E84C((M709MDLMOT *)obj, 0);
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

#pragma cplusplus on
extern "C" void fn_1_17728(M709TRAPMARK *this_)
{
    if (fn_1_1E688(&this_->cb)) {
        (((M709PtmfObj *)this_)->*(*(M709PTMFN0 *)&this_->cb))();
    }
}
#pragma cplusplus reset

void fn_1_17770(void)
{
}

/* Grows in, then plays the pop motion. */
void fn_1_17774(M709TRAPMARK *thisP)
{
    s16 mdl;

    if (thisP->scale < 1.0f) {
        thisP->scale += 0.05;
        if (thisP->scale > 1.0f) {
            thisP->scale = 1.0f;
            M709_SET_CB(thisP->cb, lbl_1_data_1630);
            fn_1_17E00(thisP, M709_DATANUM(0x16), 0, 8.0f);
        }
    }
    mdl = (s16)(s32)thisP->base.m.model;
    Hu3DModelScaleSet(mdl, thisP->scale, thisP->scale, thisP->scale);
}

/* Appears at full size and falls while spinning. */
void fn_1_17874(M709TRAPMARK *thisP)
{
    s16 mdl;

    thisP->scale = 1.0f;
    mdl = (s16)(s32)thisP->base.m.model;
    Hu3DModelScaleSet(mdl, thisP->scale, thisP->scale, thisP->scale);
    M709_SET_CB(thisP->cb, lbl_1_data_163C);
}

/* Rises from below the floor while growing. */
void fn_1_17908(M709TRAPMARK *thisP)
{
    s16 mdl;

    if (thisP->scale < 1.0f) {
        thisP->scale += 0.016666666666666666;
        if (thisP->scale > 1.0f) {
            thisP->scale = 1.0f;
        }
    }
    if (thisP->pos.y < 100.0f) {
        thisP->pos.y += 3.3333333333333335;
        if (thisP->pos.y > 100.0f) {
            thisP->pos.y = 100.0f;
        }
    }
    if (1.0f == thisP->scale && 100.0f == thisP->pos.y) {
        M709_SET_CB(thisP->cb, lbl_1_data_1648);
    }
    fn_1_2D0E8(&thisP->base.m, &thisP->pos);
    mdl = (s16)(s32)thisP->base.m.model;
    Hu3DModelScaleSet(mdl, thisP->scale, thisP->scale, thisP->scale);
}

/* Waits for the pop motion, then loops the idle motion. */
static inline s16 M709_MdlMotModel(M709MDLMOT *mm)
{
    return (s16)(s32)mm->m.model;
}

void fn_1_17A80(M709TRAPMARK *thisP)
{
    s16 model = M709_MdlMotModel(&thisP->base);

    if (thisP->mot == M709_DATANUM(0x16) && Hu3DMotionEndCheck(model) == 1) {
        fn_1_17E00(thisP, M709_DATANUM(0x14), 1, 8.0f);
        M709_SET_CB(thisP->cb, lbl_1_data_1654);
    }
}

/* Absolute value (double). */
static inline f64 M709_AbsD(f64 x)
{
    return fabs(x);
}

/* Falls to 100 above the floor, then spins until it faces rotTarget again. */
void fn_1_17B3C(M709TRAPMARK *thisP)
{
    if (thisP->pos.y > 100.0f) {
        thisP->pos.y -= 16.666666666666668;
        if (thisP->pos.y < 100.0f) {
            thisP->pos.y = 100.0f;
        }
    } else {
        if (M709_AbsD(thisP->rotY - thisP->rotTarget) < 360.0) {
            thisP->rotY += 18.0 * thisP->rotDir;
        } else {
            thisP->rotY = thisP->rotTarget;
            M709_SET_CB(thisP->cb, lbl_1_data_1660);
        }
    }
    fn_1_2D0E8(&thisP->base.m, &thisP->pos);
    fn_1_2D208(&thisP->base.m, thisP->rotY);
}

void fn_1_17C9C(M709TRAPMARK *thisP)
{
    if ((thisP->wait -= 1.0f) > 0.0f) {
        return;
    }
    M709_SET_CB(thisP->cb, lbl_1_data_166C);
}

/* Shrinks away and hides. */
void fn_1_17D0C(M709TRAPMARK *thisP)
{
    s16 mdl;

    if (thisP->scale > 0.0f) {
        thisP->scale -= 0.08333333333333333;
        if (thisP->scale < 0.0f) {
            thisP->scale = 0.0f;
            M709_SET_CB(thisP->cb, lbl_1_data_1678);
            thisP->active = 0;
            fn_1_2CFC8(&thisP->base.m, 1);
        }
    }
    mdl = (s16)(s32)thisP->base.m.model;
    Hu3DModelScaleSet(mdl, thisP->scale, thisP->scale, thisP->scale);
}

void fn_1_17E00(M709TRAPMARK *thisP, u32 mot, u8 loop, f32 blend)
{
    if (thisP->mot != mot) {
        fn_1_2EB2C(&thisP->base, mot, blend, 0.0f, loop == 0 ? 0 : 0x40000001);
        thisP->mot = mot;
    }
}

/* Shows the marker over pos with one of three random entrances, turned towards the runner. */
void fn_1_17E90(M709TRAPMARK *thisP, Vec *pos)
{
    s32 kind = RandNext() % 3;
    M709MAZE *maze;
    Vec runner;
    Vec d;

    if (kind == 0) {
        thisP->wait = 90.0f;
        M709_SET_CB(thisP->cb, lbl_1_data_1684);
        M709_VecSetD(&thisP->pos, pos->x, 100.0f + pos->y, pos->z);
    } else if (kind == 1) {
        thisP->wait = 90.0f;
        M709_SET_CB(thisP->cb, lbl_1_data_1690);
        M709_VecSetD(&thisP->pos, pos->x, 500.0f + pos->y, pos->z);
        if (RandNext() % 2 == 0) {
            thisP->rotDir = 1.0f;
        } else {
            thisP->rotDir = -1.0f;
        }
    } else {
        thisP->wait = 90.0f;
        M709_SET_CB(thisP->cb, lbl_1_data_169C);
        M709_VecSetD(&thisP->pos, pos->x, pos->y - 100.0f, pos->z);
    }
    fn_1_2D0E8(&thisP->base.m, &thisP->pos);
    maze = M709_Maze();
    runner = maze->runner[thisP->playerNo].pos;
    PSVECSubtract(&runner, pos, &d);
    thisP->rotY = fn_1_186D4(&d);
    fn_1_1872C(&thisP->rotY);
    fn_1_2D208(&thisP->base.m, thisP->rotY);
    thisP->rotTarget = thisP->rotY;
    thisP->scale = 0.0f;
    Hu3DModelScaleSet(M709_MdlId(&thisP->base.m), thisP->scale, thisP->scale, thisP->scale);
    fn_1_2D000(&thisP->base.m, 1);
    fn_1_17E00(thisP, M709_DATANUM(0x14), 1, 8.0f);
    thisP->active = 1;
}

#pragma cplusplus on
/* auto_ptr<trap marker>: reset deletes the old marker (its destructor is fn_1_176D0). */
inline void M709_MarkReset(M709TRAPMARK **pp, M709TRAPMARK *val)
{
    if (*pp != val) {
        fn_1_176D0(*pp, 1);
        *pp = val;
    }
}
inline M709TRAPMARK *M709_MarkPtr(M709TRAPMARK *const *pp) { return *pp; }

/* Builds the marker of player i and takes the other players' spot lights off it. */
inline void M709_MarkCreate(M709TRAPMARKS *self, M709LIGHT *light, s32 i)
{
    M709TRAPMARK *mark = (M709TRAPMARK *)OpNew(sizeof(M709TRAPMARK));

    if (mark != 0) {
        mark = fn_1_17520(mark, M709_DATANUM(0x13), i);
    }
    M709_MarkReset(&self->marks[i], mark);
    fn_1_C0D8(light, i, M709_MdlId(&M709_MarkPtr(&self->marks[i])->base.m));
}

extern "C" M709TRAPMARKS *fn_1_1824C(M709TRAPMARKS *this_)
{
    lbl_1_bss_30 = this_;
    fn_1_28E4C(this_, 3);
    this_->vtbl = lbl_1_data_16A8;
    __construct_array(this_->marks, fn_1_18884, fn_1_18810, sizeof(M709TRAPMARK *), 4);
    M709LIGHT *light = M709_Light();
    for (s32 i = 0; i < 4; i++) {
        M709_MarkCreate(this_, light, i);
    }
    return this_;
}
#pragma cplusplus reset

M709TRAPMARKS *fn_1_18524(M709TRAPMARKS *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_16A8;
        __destroy_arr(thisP->marks, fn_1_18810, sizeof(M709TRAPMARK *), 4);
        fn_1_28F28(thisP, 0);
        if (thisP != 0) {
            lbl_1_bss_30 = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

static inline M709TRAPMARK *TrapMarkGet(M709TRAPMARKS *marks, s32 i)
{
    return marks->marks[i];
}

static inline u8 TrapMarkActive(M709TRAPMARK *mark)
{
    return mark->active;
}

#pragma cplusplus on
extern "C" void fn_1_185B8(M709TRAPMARKS *this_)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (TrapMarkActive(TrapMarkGet(this_, i)) != 0) {
            register M709TRAPMARK *mark = TrapMarkGet(this_, i);

            if (fn_1_1E688(&mark->cb)) {
                (((M709PtmfObj *)mark)->*(*(M709PTMFN0 *)&mark->cb))();
            }
        }
    }
}
#pragma cplusplus reset

/* Floor trap of player p went off at pos. */
void fn_1_18650(M709TRAPMARKS *thisP, s32 p, Vec *pos)
{
    void *m;

    if (!(p >= 0 && p < 4)) {
        return;
    }
    m = thisP->marks[p];
    fn_1_17E90(m, pos);
    fn_1_19584(lbl_1_rodata_27B4[p]);
}

/* Heading in degrees of the direction d. */
f32 fn_1_186D4(Vec *d)
{
    return 180.0 * atan2(d->x, d->z) / 3.141592653589793;
}

/* Snaps an angle to the nearest of 0, 90, -90, 180 and -180 degrees. */
void fn_1_1872C(f32 *angle)
{
    f32 best = 360.0f;
    f32 res = *angle;
    s32 i;

    for (i = 0; i < 5; i++) {
        f32 d = fabs(*angle - lbl_1_rodata_2850[i]);

        if (!(best < d)) {
            best = d;
            res = lbl_1_rodata_2850[i];
        }
    }
    *angle = res;
}

M709TRAPMARK **fn_1_18810(M709TRAPMARK **p, s16 del)
{
    if (p != 0) {
        M709TRAPMARK *mark = *p;

        if (mark != 0) {
            fn_1_2E84C(&mark->base, 0);
            OpDelete(mark);
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

M709TRAPMARK **fn_1_18884(M709TRAPMARK **p)
{
    fn_1_188B0(p, 0);
}

#pragma dont_inline on

void fn_1_188B0(struct M709TrapMark_s **p, struct M709TrapMark_s *mark)
{
    *p = mark;
}

#pragma dont_inline on
M709_HEADER_SINIT(fn_1_188B8, lbl_1_bss_B0, lbl_1_bss_B4, lbl_1_data_14C8, lbl_1_data_14F8, lbl_1_data_1558)
#pragma dont_inline reset

#pragma dont_inline off

M709TIMER *fn_1_19128(M709TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_30 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

HU3D_CAMERA *fn_1_19184(u16 mask)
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

M709SNDVIEW *fn_1_191E8(u16 mask)
{
    s32 i;
    M709SNDVIEW *v;

    v = lbl_1_data_16B8;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_16B8;
}

f32 fn_1_1924C(Vec *pos, Vec *out, HU3D_CAMERA *cam, M709SNDVIEW *view)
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

s32 fn_1_193A0(f32 dist)
{
    M709RANGE *r = &lbl_1_data_1778;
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

#pragma dont_inline off
s16 fn_1_19494(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}
#pragma dont_inline reset

s32 fn_1_19584(s32 id)
{
    return HuAudFXPlay(id);
}

void fn_1_195AC(s32 id)
{
    HuAudFXStop(id);
}

void fn_1_195D4(s32 lo, s32 hi, f32 far, f32 near)
{
    M709RANGE *r = &lbl_1_data_1778;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}

void fn_1_19600(void)
{
}

void fn_1_19604(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M709SNDVIEW *v;
    s32 i;

    v = lbl_1_data_16B8;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}

void fn_1_19664(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_19604(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_19604(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_19604(1, 0x30, 0x40, 0.59999996f);
        fn_1_19604(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_19604(5, 0x30, 0x40, 1.2f);
        fn_1_19604(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_19604(1, 0x30, 0x38, 0.29999998f);
        fn_1_19604(2, 0x38, 0x40, 0.29999998f);
        fn_1_19604(4, 0x40, 0x48, 0.29999998f);
        fn_1_19604(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}

s32 fn_1_19A8C(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_19184(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_193A0(PSVECMag(&d));
}

#pragma dont_inline off
s16 fn_1_19C10(u16 mask, Vec *pos)
{
    M709SNDVIEW *view = fn_1_191E8(mask);
    Vec out;

    M709_Proj(pos, &out, fn_1_19184(mask), view);
    return fn_1_19494(&out.x, (s32 *)view);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_19EA8(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M709SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_191E8(mask);
    dist = M709_Proj(pos, &out, fn_1_19184(mask), view);
    *vol = (s16)fn_1_193A0(dist);
    *pan = fn_1_19494(&out.x, (s32 *)view);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1A288(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_19C10(mask, pos));
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1A548(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_19C10(mask, pos), delay);
}
#pragma dont_inline reset

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1A810 {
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
extern "C" CameraSoundParam lbl_1_data_16B8[16];
extern "C" SoundVolumeCurve lbl_1_data_1778;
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
    CameraSoundParam *param = lbl_1_data_16B8;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_16B8;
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
    SoundVolumeCurve *param = &lbl_1_data_1778;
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
extern "C" void fn_1_1A810(u16 mask, s32 id, const Vec *source)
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
namespace __fn_1_1AC08 {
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
extern "C" CameraSoundParam lbl_1_data_16B8[16];
extern "C" SoundVolumeCurve lbl_1_data_1778;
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
    CameraSoundParam *param = lbl_1_data_16B8;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_16B8;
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
    SoundVolumeCurve *param = &lbl_1_data_1778;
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
extern "C" void fn_1_1AC08(u16 mask, s32 id, const Vec *source, u16 delay)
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
s16 fn_1_1B008(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_19C10(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1B2D8(u16 mask, s32 charNo, Vec *pos)
{
    CharModelVoicePanSet(charNo, fn_1_19C10(mask, pos));
}
#pragma dont_inline reset

s32 fn_1_1B598(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_19184(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_193A0(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}

void fn_1_1B738(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_19184(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_193A0(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1B8D0 {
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
extern "C" CameraSoundParam lbl_1_data_16B8[16];
extern "C" SoundVolumeCurve lbl_1_data_1778;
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
    CameraSoundParam *param = lbl_1_data_16B8;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_16B8;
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
    SoundVolumeCurve *param = &lbl_1_data_1778;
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
extern "C" void fn_1_1B8D0(u16 mask, s32 character, const Vec *source)
{
    CharModelVoicePanSet(character, soundPanAt(mask, source));
    CharModelVoiceVolSet(character, soundVolumeAt(mask, source));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

#pragma dont_inline on

s32 fn_1_1BD1C(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}

#pragma dont_inline off

void fn_1_1BD54(u16 mask)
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
                lbl_1_data_1794[i] = fov;
            }
        }
        i++;
        bit <<= 1;
    }
    Hu3DCameraViewportSet(mask, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(mask, 0, 0, 0, 0);
    Hu3DCameraKill(mask);
}

void fn_1_1BE78(u16 mask, f32 aspect)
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
                fov = lbl_1_data_1794[i];
            }
            Hu3DCameraPerspectiveSet(bit, fov, near, far, aspect);
        }
        i++;
        bit <<= 1;
    }
}

f32 fn_1_1BF44(f32 y0, f32 y1, f32 *a, f32 *b)
{
    f32 h = y1 - y0;
    f32 w = *b - *a;

    if (480.0f * h > 640.0f * w) {
        w = (480.0f * h) / 640.0f - w;
        *a = *a - w / 2;
        *b = *b + w / 2;
        return lbl_1_data_1790;
    }
    return fn_1_1CB44(h, w);
}

void fn_1_1C058(f32 *a, f32 *b, f32 total, f32 m)
{
    f32 lo = *a;
    f32 hi = *b;
    f32 margin = m;
    f32 limit = total - m;
    f32 under = (lo < margin) ? margin - lo : 0.0f;
    f32 over = (hi > limit) ? hi - limit : 0.0f;
    f32 shift = (under > over) ? under : over;

    lo = ((lo < margin) ? margin : ((lo > limit) ? limit : lo)) - shift;
    hi = shift + ((hi < margin) ? margin : ((hi > limit) ? limit : hi));
    *a = lo;
    *b = hi;
}
#undef Span_FIT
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

void fn_1_1C1F4(u16 mask, s32 x0, s32 x1, s32 y0, s32 y1)
{
    f32 wf;
    f32 hf;
    f32 aspect;
    f32 x0f;
    f32 x1f;
    f32 y0f;
    f32 y1f;

    if (x1 <= x0 || y1 <= y0 || x1 <= 0 || y1 <= 0 || x0 >= 640 || y0 >= 480) {
        fn_1_1BD54(mask);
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
    aspect = lbl_1_data_1790;
    if ((lbl_1_data_1788 & mask) != 0) {
        fn_1_1C058(&x0f, &x1f, 640.0f, 17.777779f);
        fn_1_1C058(&y0f, &y1f, 480.0f, 40.0f);
    }
    if ((lbl_1_bss_B8 & mask) != 0) {
        aspect = fn_1_1BF44(x0f, x1f, &y0f, &y1f);
    }
    Hu3DCameraViewportSet(mask, x0f, y0f, x1f - x0f, y1f - y0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(mask, x0, y0, (u32)wf, (u32)hf);
    fn_1_1BE78(mask, aspect);
}

#pragma dont_inline on

void fn_1_1C978(s32 mode)
{
    fn_1_1CC48(2);
    switch (mode) {
    case 0:
        fn_1_1CA78(1);
        fn_1_1CB34(2.057143f);
        fn_1_1CAF0(1);
        fn_1_1CB10(2);
        break;
    case 1:
        fn_1_1CA78(1);
        fn_1_1CB34(0.6333333f);
        fn_1_1CAF0(1);
        fn_1_1CB10(2);
        break;
    case 2:
        fn_1_1CA78(1);
        fn_1_1CB34(1.0857143f);
        fn_1_1CAF0(1);
        fn_1_1CB10(14);
        break;
    case 3:
        fn_1_1CA78(0);
        fn_1_1CB34(0.3f);
        fn_1_1CAF0(1);
        fn_1_1CB10(14);
        break;
    }
}

void fn_1_1CA78(s32 on)
{
    s32 v;

    if (on != 0) {
        v = 0xFFFF;
    } else {
        v = 0;
    }
    lbl_1_data_1788 = v;
}

void fn_1_1CAB4(s32 on)
{
    s32 v;

    if (on != 0) {
        v = 0xFFFF;
    } else {
        v = 0;
    }
    lbl_1_bss_B8 = v;
}

void fn_1_1CAF0(u16 mask)
{
    lbl_1_bss_B8 |= mask;
}

void fn_1_1CB10(u16 mask)
{
    lbl_1_bss_B8 &= ~mask;
}

void fn_1_1CB34(f32 v)
{
    lbl_1_data_1790 = v;
}

f32 fn_1_1CB44(f32 h, f32 w)
{
    return (276480.0f * h) / (307200.0f * w);
}

void fn_1_1CB6C(s32 *xs, s32 *ys, s32 nx, s32 ny)
{
    u16 mask = 1;
    s32 n = 0;
    s32 i;
    s32 j;

    for (j = 0; j < ny; j++) {
        for (i = 0; i < nx; i++) {
            s32 x0 = xs[i * 2];
            s32 x1 = xs[i * 2 + 1];
            s32 y0 = ys[j * 2];
            s32 y1 = ys[j * 2 + 1];

            fn_1_1C1F4(mask, x0, x1, y0, y1);
            if (++n >= 16) {
                return;
            }
            mask <<= 1;
        }
    }
}

void fn_1_1CC48(s32 v)
{
    lbl_1_data_178C = v;
}

s32 fn_1_1CC58(void)
{
    return lbl_1_data_178C;
}

void fn_1_1CC68(s32 x)
{
    ZEROV zero = { 0 };

    fn_1_1CDB8(&x, &zero.v, 1, 0);
}

void fn_1_1CCAC(s32 y)
{
    ZEROV zero = { 0 };

    fn_1_1CDB8(&zero.v, &y, 0, 1);
}

void fn_1_1CCF0(s32 w, s32 h)
{
    fn_1_1CDB8(&w, &h, 1, 1);
}

void fn_1_1CD28(s32 *xs, s32 nx)
{
    ZEROV zero = { 0 };

    fn_1_1CDB8(xs, &zero.v, nx, 0);
}

void fn_1_1CD70(s32 *ys, s32 ny)
{
    ZEROV zero = { 0 };

    fn_1_1CDB8(&zero.v, ys, 0, ny);
}

void fn_1_1CDB8(s32 *xs, s32 *ys, s32 nx, s32 ny)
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

    half = lbl_1_data_178C / 2;
    rest = lbl_1_data_178C - half;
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
            s32 y1, y0, x1, x0;
            x0 = xe[k * 2];
            x1 = xe[k * 2 + 1];
            y0 = ye[j * 2];
            y1 = ye[j * 2 + 1];

            fn_1_1C1F4(bit, x0, x1, y0, y1);
            if (++cnt >= 16) {
                return;
            }
            bit <<= 1;
        }
    }
}

void fn_1_1CF84(void)
{
    SPRCACHE *p;
    SPRCACHE *n;
    SPRCACHE *r;
    SPRCACHE *q;
    SPRCACHE *m;
    u8 t1;
    u8 t0;

    m = lbl_1_bss_C0;
    if (m == 0) {
        n = OpNew(0x10);
        if (n != 0) {
            p = n;
            lbl_1_bss_C0 = p;
            q = p;
            fn_1_1DD30(q, &t0, &t1);
            r = p;
            n = r;
        }
    }
}

#pragma dont_inline off

SPRCACHE *fn_1_1D004(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1D8C4(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

void fn_1_1D088(void)
{
    SPRCACHE *t = lbl_1_bss_C0;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_1D8C4(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_C0 = NULL;
        }
        OpDelete(m);
    }
}

ANIMDATA *fn_1_1D124(s32 id)
{
    SPRCACHE *m;
    ANIMDATA *anim;
    SPRPAIR *pr;
    ANIMDATA **vp;
    SPRNODE **er;
    SPRCACHE *a = lbl_1_bss_C0;
    SPRCACHE *b = a;
    SPRITER cur;
    SPRITER it;
    SPRITER end;

    m = b;
    fn_1_1D7B8(&it.n, m, &id);
    cur = it;
    er = SprRoot(m);
    end.n = (SPRNODE *)er;
    if (cur.n != end.n) {
        pr = &cur.n->pair;
        return pr->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    vp = (ANIMDATA **)&(REGPAIR *)fn_1_1D690((SPRCACHE *)((REGMAP *)m), (s32 *)&id)->val;
    *vp = anim;
    HuSprAnimLock(anim);
    return anim;
}

#pragma dont_inline on

void fn_1_1D1E4(void)
{
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *m;

    m = lbl_1_bss_C0;
    if (m == 0) {
        u8 cmp[2];

        n = OpNew(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_C0 = self;
            base = self;
            fn_1_1DD30(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off

void fn_1_1D264(void)
{
    SPRCACHE *t = lbl_1_bss_C0;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_1D8C4(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_C0 = NULL;
        }
        OpDelete(m);
    }
}

typedef struct M783TIter_s {
    SPRNODE *n;
} M709TIT;

void fn_1_1D300(s32 *ids, s32 count)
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
        a = lbl_1_bss_C0;
        b = a;
        m = b;
        m2 = m;
        fn_1_1D7B8(&it.n, m2, &k);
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
            vp = &fn_1_1D690(m3, &k)->val;
            vp2 = vp;
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}

ANIMDATA *fn_1_1D3F0(s32 id)
{
    M709TIT end;
    M709TIT it;
    M709TIT cur;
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
        SPRCACHE *a = lbl_1_bss_C0;
        SPRCACHE *b = a;

        m = b;
    }
    m2 = m;
    (struct M783TNode_s *)fn_1_1D7B8((SPRNODE * *)(&it.n), (SPRCACHE *)m2, &k);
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
            ANIMDATA **vp = (ANIMDATA **)&(struct M783TPair_s *)fn_1_1D690((SPRCACHE *)m3, &k)->val;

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
namespace __fn_1_1D4CC {
struct ANIMDATA {
    s16 bankNum;
    s16 patNum;
    s16 bmpNum;
};
typedef pair<const s32, ANIMDATA *> __anim_entry;
typedef __tree<__anim_entry, __map_compare<s32, __anim_entry> > __anim_map;
extern "C" __iterator fn_1_1D7B8(__anim_map *self, const s32 &key);
extern "C" __anim_entry &fn_1_1D690(__anim_map *self, const s32 &key);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" ANIMDATA *HuSprAnimRead(void *data);
extern "C" void HuSprAnimLock(ANIMDATA *anim);
extern "C" void HuSprTexLoad(ANIMDATA *anim, s16 bmp, s16 texMap, s32 wrapS, s32 wrapT, s32 filter);
struct AnimCache {
    __anim_map entries;
    __iterator find(const s32 &key) { return fn_1_1D7B8(&entries, key); }
    __iterator end() { return entries.end(); }
    ANIMDATA *&operator[](const s32 &key) { return fn_1_1D690(&entries, key).second; }
};
extern "C" AnimCache *lbl_1_bss_C0;
inline AnimCache *animCache()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_C0;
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
extern "C" void fn_1_1D4CC(s32 id, s32 bitmap, s32 texMap, s32 wrapS, s32 wrapT)
{
    ANIMDATA *anim = readAnim(id);
    s32 index = bitmap < 0 ? 0 : (bitmap >= anim->bmpNum ? anim->bmpNum - 1 : bitmap);
    HuSprTexLoad(anim, index, texMap, wrapS, wrapT, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

SPRCACHE *fn_1_1D614(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1D8C4(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_1D690 {
extern "C" __int_map::node *fn_1_1DD70(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_1D690(__int_map *self, const s32 &key)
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
        return fn_1_1DD70(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_1D7B8 {
extern "C" __iterator fn_1_1D7B8(__int_map *self, const s32 &key)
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
#undef SPR_ERASE3

#undef SPR_ERASE2

#undef SPR_ERASE1


void fn_1_1D8C4(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1D8C4(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D8C4(m, (c)->right);      }      fn_1_1E534(fn_1_1DD2C(m), &(c)->pair);      fn_1_1E50C(fn_1_1DD24((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1D8C4(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D8C4(m, (c)->right);      }      fn_1_1E534(fn_1_1DD2C(m), &(c)->pair);      fn_1_1E50C(fn_1_1DD24((SPRCACHE *)m), (c), 1);      }      fn_1_1DD2C(m);      fn_1_1DD24((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1D8C4(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D8C4(m, (c)->right);      }      fn_1_1E534(fn_1_1DD2C(m), &(c)->pair);      fn_1_1E50C(fn_1_1DD24((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1D8C4(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D8C4(m, (c)->right);      }      fn_1_1E534(fn_1_1DD2C(m), &(c)->pair);      fn_1_1E50C(fn_1_1DD24((SPRCACHE *)m), (c), 1);      }      fn_1_1DD2C(m);      fn_1_1DD24((SPRCACHE *)m);      OpDelete(b);      }      fn_1_1E508(m);      fn_1_1E504(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1D8C4(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D8C4(m, (c)->right);      }      fn_1_1E534(fn_1_1DD2C(m), &(c)->pair);      fn_1_1E50C(fn_1_1DD24((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1D8C4(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D8C4(m, (c)->right);      }      fn_1_1E534(fn_1_1DD2C(m), &(c)->pair);      fn_1_1E50C(fn_1_1DD24((SPRCACHE *)m), (c), 1);      }      fn_1_1DD2C(m);      fn_1_1DD24((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1D8C4(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D8C4(m, (c)->right);      }      fn_1_1E534(fn_1_1DD2C(m), &(c)->pair);      fn_1_1E50C(fn_1_1DD24((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1D8C4(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D8C4(m, (c)->right);      }      fn_1_1E534(fn_1_1DD2C(m), &(c)->pair);      fn_1_1E50C(fn_1_1DD24((SPRCACHE *)m), (c), 1);      }      fn_1_1DD2C(m);      fn_1_1DD24((SPRCACHE *)m);      OpDelete(b);      }      fn_1_1E508(m);      fn_1_1E504(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

void *fn_1_1DD24(SPRCACHE *m)
{
    return &m->root;
}

void *fn_1_1DD2C(void *a)
{
    return a;
}

void fn_1_1DD30(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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
#undef SPR_PAR
#define SPR_PAR(n) SprParentOf(n)
#undef SPR_PARR
#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))
#undef SPR_RED
#define SPR_RED(n) ((n)->parent & 1)

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1DD70 {
extern "C" char lbl_1_data_17F3[];
extern "C" void fn_1_1DED8(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_17D8[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_17F3> __map_lbl_1_data_17F3;
extern "C" __map_lbl_1_data_17F3::node *fn_1_1DD70(__map_lbl_1_data_17F3 *self, __map_lbl_1_data_17F3::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_17D8);
    }
    __map_lbl_1_data_17F3::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_1DED8(added, self->root());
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
namespace __fn_1_1DED8 {
extern "C" void fn_1_1E3E0(__node_base *p, __node_base *&root);
extern "C" void fn_1_1E318(__node_base *p, __node_base *&root);
extern "C" void fn_1_1DED8(__node_base *p, __node_base *root)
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
                    fn_1_1E3E0(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_1E318(p->parent->parent, root);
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
                    fn_1_1E318(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_1E3E0(p->parent->parent, root);
            }
        }
    }
    root->set_color(black);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void fn_1_1E318(SPRNODE *x, SPRNODE **root)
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

void fn_1_1E3E0(SPRNODE *x, SPRNODE **root)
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

SPRCACHE *fn_1_1E4A8(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        lbl_1_bss_C0 = NULL;
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

void fn_1_1E504(void *a)
{
}

void fn_1_1E508(void *a)
{
}

void fn_1_1E50C(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_1E534(void *alloc, void *p)
{
}

void *fn_1_1E538(s32 size)
{
    void *p;

    switch (lbl_1_rodata_29B0) {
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

void fn_1_1E5BC(void)
{
    if (lbl_1_bss_C8 == 0) {
        s32 size = lbl_1_rodata_1520;
        void *mem;

        switch (lbl_1_rodata_29B0) {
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

            lbl_1_bss_C8 = fn_1_1EA2C(m2, size);
        }
    }
}

#pragma optimization_level 4

/* Delegate "is set" test (0 when adj, vidx and fn are all zero). */
asm s32 fn_1_1E688(M709DELEGATE *m)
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

/* Delegate inequality test (0 when adj, vidx and fn all match). */
asm u8 fn_1_1E6B8(M709DELEGATE *a, M709DELEGATE *b)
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

asm void fn_1_1E6F4(void)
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

asm void fn_1_1E728(void)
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

asm void __ptmf_scall(...)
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

asm void fn_1_1E784(void)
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

M709DELEGATE *fn_1_1E7AC(s32 adj, M709DELEGATE *src, M709DELEGATE *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}

void *OpNew(u32 size)
{
    void *p;

    if (lbl_1_bss_C8 == 0) {
        fn_1_1E5BC();
    }
    p = fn_1_1EC1C(lbl_1_bss_C8, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_1810, lbl_1_data_181C, 0x20);
    return p;
}

void *fn_1_1E850(u32 size)
{
    void *p;

    if (lbl_1_bss_C8 == 0) {
        fn_1_1E5BC();
    }
    p = fn_1_1EC1C(lbl_1_bss_C8, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_1810, lbl_1_data_181C, 0x20);
    return p;
}

void OpDelete(void *ptr)
{
    lbl_1_bss_C8 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_1824, lbl_1_data_181C, 0x26);
    fn_1_1EA7C(lbl_1_bss_C8, ptr);
}

void fn_1_1E934(void *ptr)
{
    lbl_1_bss_C8 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_1824, lbl_1_data_181C, 0x26);
    fn_1_1EA7C(lbl_1_bss_C8, ptr);
}

void *fn_1_1E998(OPHEAP *h, HEAPBLK *blk, s32 size)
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

OPHEAP *fn_1_1EA2C(void *mem, s32 size)
{
    OPHEAP *h = mem;

    size -= 0xC;
    fn_1_1EBA4(h, (u8 *)h + 0xC, size);
    return h;
}

void fn_1_1EA7C(OPHEAP *h, void *p)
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
        fn_1_1EB60(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_1EB60(h, blk);
    }
}

void fn_1_1EB60(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}

void fn_1_1EBA4(OPHEAP *h, void *base0, s32 size)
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

void *fn_1_1EC1C(OPHEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_1E998(h, fn_1_1EC84(h, n), n);
}

HEAPBLK *fn_1_1EC84(OPHEAP *h, s32 size)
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

/* ----- COM virtual pad (0x1ECDC-0x1F798): steers a wrapped stick angle and feeds MgPlayerPadSet ----- */
M709VPAD *fn_1_1ECDC(M709VPAD *o, u16 camBit, f32 v)
{
    o->camBit = (u16)camBit;
    fn_1_1F41C(&o->angle, -3.1415927f, 3.1415927f, v);
    o->stkX = 0.0f;
    o->stkY = 0.0f;
    o->btnDown = 0;
    o->btn = 0;
    return o;
}

void *fn_1_1ED70(void *self, s16 del)
{
    if (self) {
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

/* Resets the pad to the given stick angle with no input. */
void fn_1_1EDBC(M709VPAD *o, f32 angle)
{
    fn_1_1F28C(&o->angle, angle);
    o->stkX = 0.0f;
    o->stkY = 0.0f;
    o->btnDown = 0;
    o->btn = 0;
}

void fn_1_1EE24(M709VPAD *o, u32 btn)
{
    o->btn |= btn;
}

void fn_1_1EE34(M709VPAD *o, u32 btn)
{
    o->btnDown |= btn;
}

void fn_1_1EE44(M709VPAD *o)
{
    o->btnDown |= PAD_BUTTON_B;
}

void fn_1_1EE54(M709VPAD *o)
{
    o->btnDown |= PAD_BUTTON_A;
}

void fn_1_1EE64(M709VPAD *o)
{
    o->btn |= PAD_BUTTON_A;
}

/* Steers the stick toward the world direction dir (seen from the pad's camera) at the given turn speed. */
typedef struct M709Head_s M709HEAD;

struct M709Head_s {
    /* 0x00 */ u16 id;
    /* 0x04 */ f32 ang[4];
    /* 0x14 */ f32 stkX;
    /* 0x18 */ f32 stkY;
    /* 0x1C */ s32 btnDown;
    /* 0x20 */ s32 btn;
};

#pragma dont_inline off


#pragma dont_inline on
/* Steers the stick toward the world direction dir (seen from the pad's camera) at the given turn speed. */
void fn_1_1EE74(M709VPAD *o, Vec *dir, f32 speed)
{
    Vec v = lbl_1_rodata_29FC;
    Vec pos;
    Vec up;
    Vec target;
    Mtx mtx;
    f32 angle;
    f32 k;
    f32 diff;
    f32 t;
    f32 absDiff;
    f32 mag;
    f32 len;
    f32 rate;

    v.x = dir->x;
    v.z = dir->z;
    Hu3DCameraPosGet(o->camBit, &pos, &up, &target);
    target.y = pos.y;
    C_MTXLookAt(mtx, &pos, &up, &target);
    PSMTXMultVecSR(mtx, &v, &v);
    angle = atan2(v.x, v.z);
    diff = fn_1_1F2C8(&o->angle, angle) / 2.0f;
    t = __fabsf(diff);
    absDiff = t;
    k = 1.0 - absDiff / 3.141592653589793;
    mag = PSVECMag(&v);
    len = k * mag;
    if (speed < 0.1f) {
        rate = 0.1f;
    } else if (speed > 1.0f) {
        rate = 1.0f;
    } else {
        rate = speed;
    }
    fn_1_1F304(&o->angle, angle, rate);
    o->stkX = len * sin(fn_1_1F414(&o->angle));
    o->stkY = -len * cos(fn_1_1F414(&o->angle));
}
#pragma dont_inline reset

#pragma dont_inline reset

/* Writes the virtual stick and buttons into the player's pad, then lets the stick decay. */
void fn_1_1F0A4(M709VPAD *o, MGPLAYER *player)
{
    f32 cx;
    f32 x;
    f32 cy;
    f32 y;
    s32 ix;
    s32 iy;

    x = o->stkX / 10.0f;
    if (x < -1.0f) {
        cx = -1.0f;
    } else if (x > 1.0f) {
        cx = 1.0f;
    } else {
        cx = x;
    }
    ix = 56.0f * cx;
    y = o->stkY / 10.0f;
    if (y < -1.0f) {
        cy = -1.0f;
    } else if (y > 1.0f) {
        cy = 1.0f;
    } else {
        cy = y;
    }
    iy = 56.0f * cy;
    MgPlayerPadSet(player, ix, iy, o->btnDown, o->btn | o->btnDown);
    fn_1_1F240(o);
}

void fn_1_1F240(M709VPAD *o)
{
    o->stkX *= 0.9;
    o->stkY *= 0.9;
    o->btnDown = 0;
    o->btn = 0;
}

void fn_1_1F28C(M709WRAP *w, f32 t)
{
    w->val = fn_1_1F378(w, t);
}

f32 fn_1_1F2C8(M709WRAP *w, f32 d)
{
    return fn_1_1F580(w, w->val, d);
}

void fn_1_1F304(M709WRAP *w, f32 target, f64 rate)
{
    f32 d = fn_1_1F580(w, w->val, target);

    w->val = fn_1_1F378(w, w->val + rate * d);
}

f32 fn_1_1F378(M709WRAP *w, f32 t)
{
    if (t < w->min) {
        return w->max - (f32)fmod(w->min - t, w->len);
    } else if (t >= w->max) {
        return w->min + (f32)fmod(t - w->max, w->len);
    }
    return t;
}

f32 fn_1_1F414(M709WRAP *w)
{
    return w->val;
}

M709WRAP *fn_1_1F41C(M709WRAP *r, f32 a, f32 b, f32 v)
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

/* Signed shortest distance from a to b on the wrapped range. */
f32 fn_1_1F580(M709WRAP *w, f32 a, f32 b)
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
    if (d < lbl_1_rodata_29F8) {
        t = -d;
    } else {
        t = d;
    }
    ad = t;
    if (ad < w->len * lbl_1_rodata_2A08) {
        r = d;
    } else {
        r = (w->len - ad) * ((d < lbl_1_rodata_29F8) ? 1 : -1);
    }
    return r;
}

void fn_1_1F798(M709LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_1FB7C(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

#pragma dont_inline off

void fn_1_1F85C(M709LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_1FB7C(look, &x, &y, &z);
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

void fn_1_1FAB4(M709LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}

void fn_1_1FB20(M709LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_1FB7C(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}

void fn_1_1FB7C(M709LOOK *look, Vec *x, Vec *y, Vec *z)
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

void fn_1_1FC24(M709LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}

void fn_1_1FC78(M709LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_1FCE0(look, &d);
}

void fn_1_1FCE0(M709LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}

void fn_1_1FD34(void *p)
{
#define LK ((M709LOOK *)p)
    LK->up.x = lbl_1_rodata_2AA0;
    LK->up.y = lbl_1_rodata_2AA4;
    LK->up.z = lbl_1_rodata_2AA0;
    LK->pos.x = lbl_1_rodata_2AA0;
    LK->pos.y = lbl_1_rodata_2AA0;
    LK->pos.z = lbl_1_rodata_2AA8;
    LK->target.x = lbl_1_rodata_2AA0;
    LK->target.y = lbl_1_rodata_2AA0;
    LK->target.z = lbl_1_rodata_2AA0;
#undef LK
}

void fn_1_1FDC8(M709LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}

void fn_1_1FE34(M709LOOK *look, Vec *a, Vec *b, f32 t)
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

void fn_1_1FEEC(M709CAMENT *e, u16 bit)
{
    Hu3DCameraPosSetV(bit, &e->a, &e->b, &e->c);
}

void fn_1_1FF2C(M709CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}

void fn_1_1FF6C(M709LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}

f32 fn_1_1FFA4(M709LOOK *look, void *b, M709VEC *list)
{
    M709SOLVE s;
    M709SOLVE *sp = &s;
    M709VEC *va = &sp->a;
    M709VEC *va2 = va;
    M709VEC *vb;
    M709VEC *vb2;
    f32 res;

    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_204B8(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        OpDelete(d);
    }
    fn_1_21CF0(&s.a, 0);
    return res;
}

M709SOLVE *fn_1_20070(M709SOLVE *s, s16 del)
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
                fn_1_21CF0(&s->a, 0);
            }
        }
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}

M709VEC *fn_1_2013C(M709VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            if (v != 0) {
                void *const *p = &v->data;

                if (*p != 0) {
                    void **q = &v->data;
                    void *d = *q;

                    OpDelete(d);
                }
            }
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

M709VEC *fn_1_201D0(M709VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            void *const *p = &v->data;

            if (*p != 0) {
                void **q = &v->data;
                void *d = *q;

                OpDelete(d);
            }
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

f32 fn_1_2025C(M709LOOK *look, void *b, void *target)
{
    M709SOLVE s;
    M709VEC list;
    M709VEC *lp = &list;
    M709VEC *lp2;
    M709SOLVE *sp;
    M709VEC *va;
    M709VEC *va2;
    M709VEC *vb;
    M709VEC *vb2;
    void *d2;
    void *d;
    f32 ret;
    f32 res2;
    f32 res;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_21250(lp2, 1, (s32 *)&target);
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
    fn_1_204B8(&s, look, b, &list);
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;
        OpDelete(d);
    }
    fn_1_21CF0(&s.a, 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;
        OpDelete(d2);
    }
    return ret;
}

M709VEC *fn_1_20398(M709VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            if (v != 0) {
                void *const *p = &v->data;

                if (*p != 0) {
                    void **q = &v->data;
                    void *d = *q;

                    OpDelete(d);
                }
            }
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

M709VEC *fn_1_2042C(M709VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            void *const *p = &v->data;

            if (*p != 0) {
                void **q = &v->data;
                void *d = *q;

                OpDelete(d);
            }
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void fn_1_204B8(M709SOLVE *s, M709LOOK *look, void *b, M709VEC *arr)
{
    if (fn_1_20548(s, look, arr) > 0) {
        fn_1_20710(s, b);
        fn_1_208B0(s);
        fn_1_20B88(s);
        fn_1_20C5C(s, b);
        fn_1_20F6C(s, look);
    }
}

s32 fn_1_20548(M709SOLVE *s, M709LOOK *look, M709VEC *arr)
{
    f32 r;
    M709SPHERE **volatile ptmp;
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
    M709SPHERE *sp;
    M709SPHERE ***pd;
    M709SPHERE **pp;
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
    fn_1_21C94(&s->a);
    s->b.count = 0;
    fn_1_21A70(&s->a, cnt);
    fn_1_21348(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M709SPHERE ***)&arr->data;
        ptmp = (M709SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_2AEC) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_2147C(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        VecInsert((M709INTVEC *)&s->b, (s32 *)dstB, 1, (s32 *)&r);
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

#pragma cplusplus on
namespace std {
namespace __fn_1_20710 {
extern "C" double tan(double x);
extern "C" const f32 lbl_1_rodata_2AF0; /* one half */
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
extern "C" void fn_1_20710(CameraFitter *self, CameraPerspective *perspective)
{
    s32 centerCount = self->centers.size();
    self->targetDepth = self->centers[0].z - self->radii[0];
    for (s32 index = 1; index < centerCount; ++index) {
        self->targetDepth = cameraMin(self->targetDepth, self->centers[index].z - self->radii[index]);
    }
    self->aspect = perspective->width / perspective->height;
    self->halfFovTangent = tan(perspective->fovRadians * lbl_1_rodata_2AF0);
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
static void **M751_VecBegin(M709VEC *v)
{
    return &v->data;
}
static f32 *M751_F32Ref(f32 *p)
{
    return p;
}
#pragma optimization_level reset
void fn_1_208B0(M709SOLVE *s)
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
        if (dz < lbl_1_rodata_2AEC) {
            continue;
        }
        pr = &s->b.data;
        qv = (f32 *)*pr + i;
        ex = s->halfW * dz + *M751_F32Ref(qv);
        qv2 = (f32 *)*M751_VecBegin(&s->b) + i;
        ey = s->halfH * dz + *M751_F32Ref(qv2);
        s->xmin = M709_Min2(s->xmin, p->x - ex);
        s->xmax = M709_Max2(s->xmax, p->x + ex);
        s->ymax = M709_Max2(s->ymax, p->y + ey);
        s->ymin = M709_Min2(s->ymin, p->y - ey);
    }
}
#pragma optimization_level 0
#pragma optimization_level reset

void fn_1_20B88(M709SOLVE *s)
{

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M709_Max2(s->sx, s->sy);
}

void fn_1_20C5C(M709SOLVE *s, void *b)
{
#define vp ((M709VPORT *)b)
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
        k = M709_Clamp01(vp->biasY);
        s->ymax = s->ymax + (1.0 - k) * extra;
        s->ymin = s->ymin - k * extra;
    } else if (s->sy > s->sx) {
        f32 extra;
        f32 k;

        s->sy = s->ymax - s->ymin;
        s->sx = s->sy * (mx / my);
        extra = s->sx - (s->xmax - s->xmin);
        k = M709_Clamp01(vp->biasX);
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

void fn_1_20F6C(M709SOLVE *s, M709LOOK *look)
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

void fn_1_21034(M709VPORT *v)
{
    v->w = lbl_1_rodata_2B00;
    v->h = lbl_1_rodata_2B04;
    v->mLeft = lbl_1_rodata_2B08;
    v->mRight = lbl_1_rodata_2B08;
    v->mTop = lbl_1_rodata_2B0C;
    v->mBottom = lbl_1_rodata_2B0C;
    v->fov = lbl_1_rodata_2B10;
    v->biasX = lbl_1_rodata_2AF0;
    v->biasY = lbl_1_rodata_2AF0;
}

void fn_1_210C8(M709VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_2B14 * v->fov, near, far, v->w / v->h);
}

void fn_1_21140(M709VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_2B18 * v->fov;
}

#pragma dont_inline off

void *fn_1_21198(M709VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_21CF0(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_211F8(M709VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_21CF0(v, 0);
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
namespace __fn_1_21250 {
extern "C" char lbl_1_data_184D[];
extern "C" char lbl_1_data_1838[];
extern "C" void fn_1_21250(__vector<u32, lbl_1_data_184D> *self, u32 count, const u32 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_1838);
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
namespace __fn_1_21348 {
extern "C" char lbl_1_data_184D[];
extern "C" char lbl_1_data_1884[];
extern "C" void fn_1_21348(__vector<u32, lbl_1_data_184D> *self, u32 count)
{
    if (count <= self->capacity_ref()) {
        return;
    }
    if (count > self->max_size()) {
        __msl_error(lbl_1_data_1884);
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
namespace __fn_1_2147C {
extern "C" char lbl_1_data_184D[];
extern "C" char lbl_1_data_1867[];
extern "C" void fn_1_2147C(__vector<__vec3, lbl_1_data_184D> *self, __vec3 *position, u32 count, const __vec3 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_1867);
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
            __vector<__vec3, lbl_1_data_184D> temporary(self->allocator_ref());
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

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_21A70 {
extern "C" char lbl_1_data_184D[];
extern "C" char lbl_1_data_1884[];
extern "C" void fn_1_21A70(__vector<__vec3, lbl_1_data_184D> *self, u32 count)
{
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_1884);
        }
        __vector<__vec3, lbl_1_data_184D> temporary(self->allocator_ref());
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

#pragma cplusplus on
namespace std {
namespace __fn_1_21C94 {
extern "C" void fn_1_21C94(__vector<__vec3> *self)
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

#pragma cplusplus on
namespace std {
namespace __fn_1_21CF0 {
extern "C" __vector<__vec3> *fn_1_21CF0(__vector<__vec3> *self, s16 flags)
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

void fn_1_21D94(M709LOOK *look, M709POSE *pose)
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

void fn_1_21E34(M709LOOK *look, M709POSE *pose)
{
    Mtx m;

    fn_1_1FC24(look, m);
    pose->pos.x = look->pos.x;
    pose->pos.y = look->pos.y;
    pose->pos.z = look->pos.z;
    C_QUATMtx(&pose->q, m);
}

void fn_1_21E98(M709LOOK *out, M709POSE *a, M709POSE *b, f32 t)
{
    Mtx m;
    Quaternion q;
    Vec p;
    Vec s1;
    Vec s2;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_2B5C - t);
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

void fn_1_21FA8(M709LOOK *out, M709LOOK *a, M709LOOK *b, f32 t)
{
    M709POSE pa;
    M709POSE pb;

    fn_1_21E34(a, &pa);
    fn_1_21E34(b, &pb);
    M709_BlendLook(out, &pa, &pb, t);
}

#pragma dont_inline on

M709CAMMOTION *fn_1_22118(M709CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_28E4C(thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_18A8;
    thisP->vtbl = lbl_1_data_18A8 + 8;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_22240(thisP, bit);
    fn_1_2CFC8((M709MODELREC *)thisP, 0x40000002);
    return thisP;
}

M709CAMMOTION *fn_1_221B0(M709CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_18A8;
        thisP->vtbl = lbl_1_data_18A8 + 8;
        Hu3DMotionKill(thisP->motion);
        fn_1_28F28(thisP->base, 0);
        if (thisP != 0) {
            fn_1_2CF80((M709MODELREC *)thisP, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_22240(M709CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_2CF80((M709MODELREC *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_2D35C((M709MODELREC *)thisP, 0);
    fn_1_2E124((M709MODELREC *)thisP, lbl_1_rodata_2B60, 1);
}

void fn_1_222CC(M709CAMMOTION *thisP, u16 bit)
{
    s16 m;

    if ((u8)fn_1_2237C(thisP)) {
        m = (s16)(s32)((M709MODELREC *)thisP)->model;
        Hu3DCameraMotionOn(m, bit);
    }
}

void fn_1_22328(M709CAMMOTION *thisP)
{
    s16 m;

    if ((u8)fn_1_2237C(thisP)) {
        m = (s16)(s32)((M709MODELREC *)thisP)->model;
        Hu3DCameraMotionOff(m);
    }
}

s32 fn_1_2237C(M709CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}

f32 fn_1_223B0(M709CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return lbl_1_rodata_2B64;
    }
    return fn_1_2DF9C((M709MODELREC *)thisP) / fn_1_2E088((M709MODELREC *)thisP);
}

void fn_1_22428(M709CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_2E2CC((M709MODELREC *)thisP)) {
        fn_1_2CF80((M709MODELREC *)thisP, -1);
    }
}

asm void fn_1_22488(void)
{
    nofralloc
    subi r3, r3, 4
    b fn_1_22428
}

asm void fn_1_22490(void)
{
    nofralloc
    subi r3, r3, 4
    b fn_1_221B0
}

M709MODELREC *fn_1_22498(M709MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_2CF80((M709MODELREC *)thisP, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M709CHAR *fn_1_224F0(M709CHAR *c, s32 id, s32 arg)
{
    fn_1_2CD08((M709MODELREC *)c, id, arg);
    c->id = id;
    {
        M709VEC *m1 = &c->motions;
        M709VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    CharMotionDataClose((s16)c->id);
    return c;
}

#pragma dont_inline off

void *fn_1_2257C(M709VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_23620(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_225DC(M709VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_23620(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

M709MODELREC *fn_1_22634(M709MODELREC *r, s16 del)
{
    if (r != 0) {
        if (r != 0) {
            fn_1_2CF80((M709MODELREC *)r, -1);
        }
        if (del > 0) {
            OpDelete(r);
        }
    }
    return r;
}

#pragma dont_inline on

M709CHAR *fn_1_22694(M709CHAR *c)
{
    M709CHAR *self = c;

    self->model = -1;
    c->id = -1;
    {
        M709VEC *m1 = &c->motions;
        M709VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return c;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_226EC {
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
extern "C" void fn_1_22F70(MotionRecord *first, MotionRecord *last, MotionCleanup cleanup);
extern "C" void fn_1_23620(RecordList<MotionRecord> *self, s16 mode);
extern "C" void fn_1_2CF80(void *self, s16 mode);
extern "C" void CharMotionKill(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
extern "C" MotionOwner *fn_1_226EC(MotionOwner *self, s16 mode)
{
    if (self) {
        fn_1_22F70(self->motions.begin(), self->motions.end(), bind1st(ptr_fun(CharMotionKill), self->charNo));
        CharMotionDataClose(self->charNo);
        if (&self->motions) {
            if (&self->motions) {
                fn_1_23620(&self->motions, 0);
            }
        }
        if (self) {
            if (self) {
                fn_1_2CF80(self, -1);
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

void fn_1_22800(M709CHAR *c, s16 del, s32 id)
{
    fn_1_2CF80((M709MODELREC *)c, del);
    c->id = id;
}

void fn_1_22844(M709CHAR *c, u32 key)
{
    void **pd;
    s16 mot;
    u32 k2;
    s16 m2;
    M709MOTENT *pos;
    M709MOTENT ent;

    mot = CharMotionCreate((s16)c->id, key);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M709MOTENT *)*pd + c->motions.count;
    fn_1_22FE8(&c->motions, pos, 1, &ent);
    CharMotionDataClose((s16)c->id);
}

#pragma dont_inline off
void fn_1_228D4(M702CHAR *c, u32 *keys, s32 n)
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
        fn_1_22FE8((M709VEC *)(&c->motions), (M709MOTENT *)pos, 1, (M709MOTENT *)(&ent));
        CharMotionDataClose((s16)c->id);
    }
}
#pragma dont_inline on

void fn_1_2298C(M709CHAR *c, u32 key, u32 attr)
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
    mot = fn_1_22DDC(c, key);
    if (mot != cur) {
        CharMotionSet((s16)c->id, (s16)mot);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_2D000((M709MODELREC *)c, resetBits);
        fn_1_2CFC8((M709MODELREC *)c, setBits);
    }
}

void fn_1_22A5C(void *model, s32 anim, f32 a, f32 b, s32 flags)
{
#define c ((M709CHAR *)model)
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
    mot = fn_1_22DDC(c, anim);
    if (mot != target) {
        CharModelAttrSet((s16)c->id, 0x40000002);
        CharMotionShiftSet((s16)c->id, (s16)mot, b, a, flags);
    }
#undef c
}

void fn_1_22B4C(M709CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_22DDC(c, key), attr);
}

void fn_1_22B88(M709CHAR *c, f32 time)
{
    CharMotionTimeSet((s16)c->id, time);
}

f32 fn_1_22BC4(M709CHAR *c)
{
    if (CharMotionShiftIDGet((s16)c->id) >= 0) {
        return CharMotionShiftTimeGet((s16)c->id) - lbl_1_rodata_2BA8;
    }
    return CharMotionTimeGet((s16)c->id);
}

f32 fn_1_22C30(M709CHAR *c)
{
    return CharMotionMaxTimeGet((s16)c->id);
}

u8 fn_1_22C64(M709CHAR *c)
{
    return CharMotionEndCheck((s16)c->id) != 0;
}

s32 fn_1_22CA8(M709CHAR *c)
{
    return CharMotionShiftIDGet((s16)c->id) < 0;
}

void fn_1_22CE4(M709CHAR *c, u32 key)
{
    s16 model = (s16)(s32)((M709MODELREC *)c)->model;

    Hu3DMotionOverlaySet(model, fn_1_22DDC(c, key));
}

void fn_1_22D38(M709CHAR *c)
{
    CharModelAttrReset((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 1);
}

void fn_1_22D80(M709CHAR *c)
{
    CharModelAttrSet((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 0);
}

u32 fn_1_22DC8(M709MOTENT *e, u32 key)
{
    return e->key == key;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_22DDC {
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

extern "C" void fn_1_22FE8(RecordList<MotionRecord> *self, MotionRecord *position, u32 number, const MotionRecord &value);
extern "C" u8 fn_1_22DC8(const MotionRecord &record, u32 dataNum);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_2444[];
extern "C" const char *lbl_1_data_2134[];
extern "C" s16 CharMotionCreate(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
template <> inline void RecordList<MotionRecord>::push_back(const MotionRecord &value) { fn_1_22FE8(this, end(), 1, value); }
inline void createCharacterMotion(MotionOwner *character, u32 dataNum)
{
    s16 motionId = CharMotionCreate(character->charNo, dataNum);
    character->motions.push_back(make_pair(dataNum, s16(motionId)));
    CharMotionDataClose(character->charNo);
}
extern "C" s16 fn_1_22DDC(MotionOwner *character, u32 dataNum)
{
    MotionRecord *record = character->motions.begin();
    MotionRecord *last = character->motions.end();
    record = find_if(record, last, bind_second(record_test(fn_1_22DC8), dataNum));
    if (record == last) {
        printf(lbl_1_data_2444, lbl_1_data_2134[u16(dataNum)]);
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

void fn_1_22F70(M709MOTENT *it, M709MOTENT *last, M709KILLFN *f)
{
    volatile s32 mot;
    s16 id;

    for (; it != last; it++) {
        mot = it->mot;
        id = (s16)(s32)f->id;
        f->fn(id, mot);
    }
}

#define M709_MOTENT_CONSTRUCT(P, S, ta, tb, tc, td, R) \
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

void fn_1_22FE8(M709VEC *v, M709MOTENT *volatile pos, u32 n, M709MOTENT *val)
{
    M709MOTENT *val2;
    M709MOTENT *end;
    M709MOTENT *p;
    M709MOTENT *p1;
    M709MOTENT *q1;
    M709MOTENT *q2;
    M709MOTENT *pf;
    M709MOTENT *r19;
    M709MOTENT *r18;
    M709MOTENT *r17;
    M709MOTENT *q;
    M709VEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M709MOTENT *volatile pe;
    volatile u32 newCount;
    M709MOTENT *volatile oldEnd;
    volatile u32 kk;
    M709VEC *volatile vp;
    M709VEC *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M709MOTENT *volatile bs;
    M709MOTENT *volatile bd;


    M709MOTENT *volatile rl1;
    M709MOTENT *volatile rl2;
    M709MOTENT *volatile rl3;
    void *volatile dl;
    M709MOTENT *volatile t_c0;
    M709MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M709VEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M709VEC *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M709MOTENT *volatile t_90;
    M709MOTENT *volatile t_8c;
    M709MOTENT *volatile t_88;
    M709MOTENT *volatile t_84;
    M709MOTENT *volatile t_80;
    M709MOTENT *volatile t_7c;
    M709MOTENT *volatile t_78;
    M709MOTENT *volatile t_74;
    M709MOTENT *volatile t_70;
    M709MOTENT *volatile t_6c;
    M709MOTENT *volatile t_68;
    M709MOTENT *volatile t_64;
    M709MOTENT *volatile t_60;
    M709VEC *volatile t_5c;
    M709VEC *volatile t_58;
    M709VEC *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M709MOTENT *volatile t_44;
    void **volatile t_40;
    M709MOTENT *volatile t_3c;
    M709MOTENT *volatile t_38;
    M709MOTENT *volatile t_34;
    M709MOTENT *volatile t_30;
    M709MOTENT *volatile t_2c;
    M709MOTENT *volatile t_28;
    M709MOTENT *volatile t_24;
    M709MOTENT *volatile t_20;
    M709MOTENT *volatile t_1c;
    M709MOTENT *volatile t_18;
    M709MOTENT *volatile t_14;
    M709MOTENT *volatile t_10;
    M709MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_246C);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = &v->data;
        t_90 = (M709MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                M709_MOTENT_CONSTRUCT(p1, val, t_8c, t_88, t_84, t_80, r19);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                M709_MOTENT_CONSTRUCT(p1, q1, t_7c, t_78, t_74, t_70, r18);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                M709_MOTENT_CONSTRUCT(pe, q2, t_6c, t_68, t_64, t_60, r17);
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
            fprintf(&__files[2], lbl_1_data_2489);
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
        t_3c = (M709MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            M709_MOTENT_CONSTRUCT(p, q, t_38, t_34, t_30, t_2c, rl1);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            M709_MOTENT_CONSTRUCT(p, val, t_28, t_24, t_20, t_1c, rl2);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            M709_MOTENT_CONSTRUCT(p, q, t_18, t_14, t_10, t_0c, rl3);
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
        fn_1_236AC(&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            OpDelete(dl);
        }
    }
}

M709VEC *fn_1_23620(M709VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_236AC(v);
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
namespace __fn_1_236AC {
extern "C" void fn_1_236AC(__vector<__words<2> > *self)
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

void fn_1_23708(void)
{
}

void fn_1_2370C(void)
{
}

void *fn_1_23710(void *p)
{
#define P ((M709LOOKEX *)p)
    P->f0 = 0;
    P->f1 = 0;
    P->f2 = 1;
    fn_1_1FD34(p);
    return p;
#undef P
}

void fn_1_23774(void)
{
}

void fn_1_23778(M709LOOK *dst, M709LOOK *src)
{
    M709LOOK *self = dst;

    self->pos = src->pos;
    self->up = src->up;
    self->target = src->target;
}

M709EVHUB *fn_1_237D8(M709EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M709VEC vec;
    M709EVHUB *self = p;
    M709VEC *v1;
    M709VEC *v2;

    fn_1_258F4(self, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_28864((M709PQ *)&p->queue, &t2, (M709PQ *)&vec);
    fn_1_27DE0(&vec, 0);
    lbl_1_bss_D0 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_2C20;
    return p;
}

#pragma dont_inline off

void *fn_1_23890(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_27DE0(p, 0);
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

void *fn_1_238F8(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_27DE0(p, 0);
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

void *fn_1_23958(void *p, s16 del)
{
    if (p != 0) {
        fn_1_27DE0(p, 0);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

#pragma dont_inline on

void *fn_1_239B0(void **p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            void **r = p + 1;
            void **r1 = r;

            if (*r1 != 0) {
                void **q = p + 1;
                void **q1 = q;

                fn_1_24FC0((struct M709EvMap_s *)p, (struct M709EvNode_s *)*q1);
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

u8 *fn_1_23A34(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_D0 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_27DE0((M709VEC *)(p + 0x10), 0);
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

                    fn_1_24FC0((struct M709EvMap_s *)p, (struct M709EvNode_s *)*q1);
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
namespace __fn_1_23B00 {
extern "C" void fn_1_25934(__ptr_set *self, void *node);
struct __listener_less {
    __listener_less() {}
};
extern "C" void fn_1_25FD4(void *self, const __listener_less &compare, const allocator<u32> &alloc);
extern "C" void fn_1_25ED0(void *self, const void *other);
extern "C" pair<__iterator, bool> fn_1_25D94(void *self, const u32 &value);
struct __set_iterator {
    __iterator cursor;
    __set_iterator(const __iterator &p) : cursor(p) {}
};
struct ReceiverTree {
    u32 words[3];
    __ptr_set &tree() { return reinterpret_cast<__ptr_set &>(*this); }
    ReceiverTree() { fn_1_25FD4(this, __listener_less(), allocator<u32>()); }
    ReceiverTree(const ReceiverTree &other) { fn_1_25ED0(this, &other); }
    ~ReceiverTree()
    {
        if (tree().root()) {
            fn_1_25934(&tree(), tree().root());
        }
    }
};
struct EventReceivers {
    ReceiverTree entries;
    EventReceivers() : entries() {}
    pair<__set_iterator, bool> insert(const u32 &value)
    {
        pair<__iterator, bool> result = fn_1_25D94(&entries, value);
        return pair<__set_iterator, bool>(result.first, result.second);
    }
};
typedef pair<const s32, EventReceivers> __channel;
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
extern "C" pair<s32, EventReceivers> fn_1_27A30(s32 channel, EventReceivers receivers);
extern "C" __iterator fn_1_24DFC(__channel_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_257A0(__channel_map *self, const __channel &value);
struct CEventBroadcaster : __channel_map {
    __iterator find(const s32 &key) { return fn_1_24DFC(this, key); }
    pair<__iterator, bool> insert(const __channel &value) { return fn_1_257A0(this, value); }
};
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_23B00(CEventBroadcaster *self, s32 channel, u32 listener)
{
    __iterator position = self->find(channel);
    if (position == self->end()) {
        position = self->insert(fn_1_27A30(channel, EventReceivers())).first;
    }
    __channel_of(position).second.insert(listener);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

EVPAIR *fn_1_23CAC(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_25934(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

EVPAIR *fn_1_23D40(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_25934(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

void fn_1_23DD4(EVMAP *m, M709FUNCTOR *f)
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
        fn_1_24D60(s, &f);
        fn_1_24F08(&it);
    }
}

void *fn_1_23E64(void *self)
{
    M709EVHUB *hub;

    lbl_1_bss_14 = self;
    hub = OpNew(sizeof(M709EVHUB));
    if (hub != 0) {
        M709EVHUB *h = hub;
        M709VEC vec;
        u8 t2;
        u8 t1;
        u8 t0;
        M709EVHUB *h3;
        M709EVHUB *h2;
        M709VEC *v;
        M709VEC *v2;

        h2 = h;
        fn_1_258F4((SPRCACHE *)h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_28864((M709PQ *)&h->queue, &t2, (M709PQ *)&vec);
        fn_1_27DE0(&vec, 0);
        lbl_1_bss_D0 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_2C20;
        h3 = h;
        hub = h3;
    }
    return self;
}

void *fn_1_23F38(void *self, s16 del)
{
    if (self != 0) {
        M709EVHUB *tmp = lbl_1_bss_D0;
        M709EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_D0 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_27DE0(&hub->queue, 0);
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

                        fn_1_24FC0((struct M709EvMap_s *)hub, *q1);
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

void EngineUpdateA(void)
{
    M709EVHUB *tmp = lbl_1_bss_D0;
    M709EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M709VEC *q;

        t = fn_1_27BC0((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M709QENT *e1 = (M709QENT *)*dp;
            M709QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_2410C(hub, (M709EVMSG *)e);
            fn_1_2874C(q);
        }
    }
}
#undef EV_FIRE
#pragma dont_inline off
#define EV_FIRE(hub, mp) \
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
            M709CALLER f; \
            M709CALLER g; \
            M709CALLER ret; \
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
#pragma dont_inline reset


#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_2410C {
extern "C" void fn_1_24F08(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_242D4(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_24A8[];
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_24F08(cursor.position);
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
extern "C" __iterator fn_1_24DFC(__channel_map *self, const s32 &key);
extern "C" void fn_1_2410C(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_24DFC(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_242D4), packet));
            return;
        }
    }
    printf(lbl_1_data_24A8, packet.channel);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

#pragma cplusplus on
class M709FunctorV {
public:
    virtual ~M709FunctorV() = 0;
    virtual void receive(void *packet) = 0;
};
#pragma cplusplus reset

#pragma dont_inline off

#pragma cplusplus on
extern "C" s32 fn_1_242D4(M709FUNCTOR *volatile f, void *volatile arg) /* MATCH HACK */
{
    ((M709FunctorV *)f)->receive(arg);
    return 0;
}
#pragma cplusplus off

#pragma dont_inline on

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_24314 {
extern "C" void fn_1_24F08(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_242D4(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_24A8[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_287D0(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_D0;
extern "C" const f32 lbl_1_rodata_2C20;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_24F08(cursor.position);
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
extern "C" __iterator fn_1_24DFC(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_24DFC(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_242D4), packet));
            return;
        }
    }
    printf(lbl_1_data_24A8, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_D0; }
extern "C" void fn_1_24314(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_2C20) {
            fn_1_287D0(&owner->queue, EventEntry(packet, owner->current_time + delay));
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

/* Listener base constructor: returns `this` like every constructor. */
void *fn_1_24590(void *p)
{
    *(void **)p = &lbl_1_data_24F0;
    *(void **)p = &lbl_1_data_24E0;
    return p;
}

void *fn_1_245AC(void *p, s16 del)
{
#define self ((M709FUNCTOR *)p)
    M709EVHUB *hub;
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    M709EVHUB *tmp;
    EVNODE *e0;
    EVPAIR *pr;

    if (self != 0) {

        self->vtbl = (void *)&lbl_1_data_24E0;
        tmp = lbl_1_bss_D0;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile e1;
            EVNODE *volatile b;
            EVNODE *volatile end;
            EVNODE *it;
            M709FUNCTOR *fp;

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
                fn_1_24D60(s, &fp);
                fn_1_24F08(&it);
            }
        }
        if (self != 0) {
            self->vtbl = (void *)&lbl_1_data_24F0;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return p;
#undef self
}

void (*M720AnimVec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}
void fn_1_24698(void *f, s32 key)
{
    M709EVHUB *hub;
    M709EVHUB *tmp = lbl_1_bss_D0;

    hub = tmp;
    fn_1_23B00(&hub->map, key, (M709FUNCTOR *)f);
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_246EC {
extern "C" void fn_1_24F08(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_242D4(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_24A8[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_287D0(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_D0;
extern "C" const f32 lbl_1_rodata_2C20;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_24F08(cursor.position);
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
extern "C" __iterator fn_1_24DFC(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_24DFC(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_242D4), packet));
            return;
        }
    }
    printf(lbl_1_data_24A8, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_D0; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_2C20) {
            fn_1_287D0(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_246EC(s32 channel, u32 value, void *context, f32 delay)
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
extern "C" void fn_1_24F08(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_242D4(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_24A8[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_287D0(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_D0;
extern "C" const f32 lbl_1_rodata_2C20;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_24F08(cursor.position);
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
extern "C" __iterator fn_1_24DFC(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_24DFC(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_242D4), packet));
            return;
        }
    }
    printf(lbl_1_data_24A8, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_D0; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_2C20) {
            fn_1_287D0(&owner->queue, EventEntry(packet, owner->current_time + delay));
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

EVMAP *fn_1_24C68(EVMAP *m, s16 del)
{
    if (m != 0) {
        EVNODE **p = EvRoot(m);

        if (*p != 0) {
            EVNODE **q = EvRoot(m);

            fn_1_24FC0(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

FNSET *fn_1_24CE4(FNSET *s, s16 del)
{
    if (s != 0) {
        FNNODE **p = FnRoot(s);

        if (*p != 0) {
            FNNODE **q = FnRoot(s);

            fn_1_25934(s, *q);
        }
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}

#pragma dont_inline on
#undef IT

u8 fn_1_24D60(FNSET *s, M709FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_26014(&tmp, s, key);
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

        fn_1_26B14(s, px);
    }
    return 1;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_24DFC {
extern "C" __iterator fn_1_24DFC(__int_map *self, const s32 &key)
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
#undef PARENT_OF
#define PARENT_OF(n) ((FNNODE *)(*(u32 *)&(n)->parent & ~1))

#pragma dont_inline off
void fn_1_24F08(void *itp)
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
#undef FN_ERASE3

#undef FN_ERASE2

#undef FN_ERASE1

#undef EV_ERASE3

#undef EV_ERASE2

#undef EV_ERASE1


#pragma dont_inline off
/* EVMAP subtree erase (post order). */
#define FNX_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_25934(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_25934(s, (c)->right); \
    } \
    fn_1_27C14(fn_1_25790(s), &(c)->key); \
    fn_1_27BEC(fn_1_25788(s), (c), 1);

/* MATCH HACK */
#define FNX_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        FNX_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        FNX_ERASE3(C1) \
    } \
    fn_1_25790(s); \
    (void)(b); \
    fn_1_25788(s); \
    OpDelete(b);

#define FNX_ERASE1(a, B0, B1, C0, C1, C2, C3) \
    if ((a)->left != 0) { \
        B0 = (a)->left; \
        FNX_ERASE2(B0, C0, C1) \
    } \
    if ((a)->right != 0) { \
        B1 = (a)->right; \
        FNX_ERASE2(B1, C2, C3) \
    } \
    fn_1_27BDC(s); \
    (void)(a); \
    fn_1_27BD8(&s->root); \
    OpDelete(a);

#define EVX_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_24FC0(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_24FC0(m, (c)->right); \
    } \
    fn_1_27C40(fn_1_2579C(m), &(c)->pair); \
    fn_1_27C18(fn_1_25794(m), (c), 1);

#define EVX_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        EVX_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        EVX_ERASE3(C1) \
    } \
    fn_1_2579C(m); \
    fn_1_23CAC(&(b)->pair, -1); \
    fn_1_25794(m); \
    OpDelete(b);

#define EVX_ERASE1(a, B0, B1, C0, C1, C2, C3) \
    if ((a)->left != 0) { \
        B0 = (a)->left; \
        EVX_ERASE2(B0, C0, C1) \
    } \
    if ((a)->right != 0) { \
        B1 = (a)->right; \
        EVX_ERASE2(B1, C2, C3) \
    } \
    fn_1_27BE8(m); \
    if (&(a)->pair != 0) { \
        fn_1_27A88(&(a)->pair.set, -1); \
    } \
    fn_1_27BE4(&m->root); \
    OpDelete(a);

#define s (&n->pair.set)
void fn_1_24FC0(EVMAP *m, EVNODE *n)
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
        EVX_ERASE1(a, lb0, lb1, lc0, lc1, lc2, lc3)
    }
    if (n->right != 0) {
        EVNODE *a = n->right;
        EVX_ERASE1(a, rb0, rb1, rc0, rc1, rc2, rc3)
    }
    t18 = m;
    if (&n->pair != 0) {
        if (&n->pair.set != 0) {
            if (&n->pair.set != 0) {
                t14 = &(&n->pair.set)->root;
                t10 = t14;
                if (*t10 != 0) {
                    tc = fn_1_27BE0(&(&n->pair.set)->root);
                    t8 = (FNNODE **)tc;
                    root = *t8;
                    FNX_ERASE1(root, fb0, fb1, fc0, fc1, fc2, fc3)
                }
            }
        }
    }
    OpDelete(n);
}
#undef s
#undef FNX_ERASE1
#undef FNX_ERASE2
#undef FNX_ERASE3
#undef EVX_ERASE1
#undef EVX_ERASE2
#undef EVX_ERASE3
#pragma dont_inline reset

void *fn_1_25788(void *p)
{
    return (u8 *)p + 4;
}

void *fn_1_25790(void *p)
{
    return p;
}

void *fn_1_25794(void *p)
{
    return (u8 *)p + 4;
}

void *fn_1_2579C(void *p)
{
    return p;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_257A0 {
extern "C" const bool lbl_1_data_2502;
extern "C" const bool lbl_1_data_2503;
extern "C" __int_map::node *fn_1_260FC(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_257A0(__int_map *self, const __int_pair &value)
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
        p = fn_1_260FC(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_2502);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_2503);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on

void fn_1_258F4(void *pv, u8 *a, u8 *b)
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

void fn_1_25934(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_25934(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_25934(s, (c)->right);      }      fn_1_27C14(fn_1_25790(s), &(c)->key);      fn_1_27BEC(fn_1_25788(s), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_25934(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_25934(s, (c)->right);      }      fn_1_27C14(fn_1_25790(s), &(c)->key);      fn_1_27BEC(fn_1_25788(s), (c), 1);      }      fn_1_25790(s);      fn_1_25788(s);      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_25934(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_25934(s, (c)->right);      }      fn_1_27C14(fn_1_25790(s), &(c)->key);      fn_1_27BEC(fn_1_25788(s), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_25934(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_25934(s, (c)->right);      }      fn_1_27C14(fn_1_25790(s), &(c)->key);      fn_1_27BEC(fn_1_25788(s), (c), 1);      }      fn_1_25790(s);      fn_1_25788(s);      OpDelete(b);      }      fn_1_27BDC(s);      fn_1_27BD8(&s->root);      OpDelete(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_25934(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_25934(s, (c)->right);      }      fn_1_27C14(fn_1_25790(s), &(c)->key);      fn_1_27BEC(fn_1_25788(s), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_25934(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_25934(s, (c)->right);      }      fn_1_27C14(fn_1_25790(s), &(c)->key);      fn_1_27BEC(fn_1_25788(s), (c), 1);      }      fn_1_25790(s);      fn_1_25788(s);      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_25934(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_25934(s, (c)->right);      }      fn_1_27C14(fn_1_25790(s), &(c)->key);      fn_1_27BEC(fn_1_25788(s), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_25934(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_25934(s, (c)->right);      }      fn_1_27C14(fn_1_25790(s), &(c)->key);      fn_1_27BEC(fn_1_25788(s), (c), 1);      }      fn_1_25790(s);      fn_1_25788(s);      OpDelete(b);      }      fn_1_27BDC(s);      fn_1_27BD8(&s->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_25D94 {
extern "C" const bool lbl_1_data_2500;
extern "C" const bool lbl_1_data_2501;
extern "C" __ptr_set::node *fn_1_2623C(__ptr_set *self, __ptr_set::node *parent, bool left, bool first, const u32 &value);
extern "C" pair<__iterator, bool> fn_1_25D94(__ptr_set *self, const u32 &value)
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
        p = fn_1_2623C(self, static_cast<__ptr_set::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_2500);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_2501);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


#pragma dont_inline on

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_25ED0 {
extern "C" __ptr_set::node *fn_1_26388(__ptr_set *self, const __ptr_set::node *p);
extern "C" __ptr_set *fn_1_25ED0(__ptr_set *self, const __ptr_set &other)
{
    self->allocation_count.second_ = other.allocation_count.second_;
    self->node_root.second_ = other.node_root.second_;
    self->ordering_first.second_ = other.ordering_first.second_;
    if (other.root() != 0) {
        self->root() = fn_1_26388(self, other.root());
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

void fn_1_25FD4(FNSET *s, u8 *a, u8 *b)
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
namespace __fn_1_26014 {
extern "C" __iterator fn_1_26014(__ptr_set *self, const u32 &key)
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
namespace __fn_1_260FC {
extern "C" char lbl_1_data_2519[];
extern "C" void fn_1_1DED8(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_2533[];
struct __event_pair {
    s32 first;
    __ptr_set second;
};
extern "C" void fn_1_27C6C(void *self, __event_pair *storage, const __event_pair &value);
typedef __tree<__event_pair, __map_compare<s32, __event_pair >, lbl_1_data_2519> __map_lbl_1_data_2519;
extern "C" __map_lbl_1_data_2519::node *fn_1_260FC(__map_lbl_1_data_2519 *self, __map_lbl_1_data_2519::node *parent, bool left, bool first, const __event_pair &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_2533);
    }
    __map_lbl_1_data_2519::node *added = self->node_alloc().allocate(1);
    fn_1_27C6C(&self->alloc(), &added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_1DED8(added, self->root());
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
namespace __fn_1_2623C {
extern "C" char lbl_1_data_2519[];
extern "C" void fn_1_1DED8(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_2533[];
typedef __tree<u32, less<u32>, lbl_1_data_2519> __set_lbl_1_data_2519;
extern "C" __set_lbl_1_data_2519::node *fn_1_2623C(__set_lbl_1_data_2519 *self, __set_lbl_1_data_2519::node *parent, bool left, bool first, const u32 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_2533);
    }
    __set_lbl_1_data_2519::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_1DED8(added, self->root());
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
#pragma dont_inline off
#define FN_COPY3(c, s, par, fld) \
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
#pragma dont_inline reset

#undef FN_COPY2
#pragma dont_inline off
#define FN_COPY2(p, s, par, fld, ca, cb) \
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
        FN_COPY3(ca, ls, p, left) \
    } \
    if ((s)->right != 0) { \
        FNNODE *rs = (s)->right; \
        FN_COPY3(cb, rs, p, right) \
    } \
    { \
        M709FUNCTOR **kp = &p->key; \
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
#pragma dont_inline reset


FNNODE *fn_1_26388(FNSET *dst, FNNODE *src)
{
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M709FUNCTOR **volatile vb0;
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
    M709FUNCTOR **volatile v80;
    M709FUNCTOR **volatile v7c;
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
    M709FUNCTOR **volatile v50;
    M709FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M709FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M709FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M709FUNCTOR **volatile v10;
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
        fprintf(&__files[2], lbl_1_data_2519);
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
            fn_1_28E10(lbl_1_data_2519);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_27D7C(fn_1_25788(dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_26388(dst, ls1->left);
                fn_1_26B00(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_26388(dst, ls1->right);
                fn_1_26B00(&c3a->right->parent, (u32)c3a);
            }
            fn_1_27D48(fn_1_25790(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_26AA4(c3a, fn_1_26AD0(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_27D7C(fn_1_25788(dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_26388(dst, ls2->left);
                fn_1_26B00(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_26388(dst, ls2->right);
                fn_1_26B00(&c3b->right->parent, (u32)c3b);
            }
            fn_1_27D48(fn_1_25790(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_26AA4(c3b, fn_1_26AD0(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_25790(dst);
        if ((v80 = fn_1_28E08(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M709FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_26AD0(s2a);
        v2c = v78 = p2a;
        fn_1_26A78(&v78->parent, v0b != 0);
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
            fn_1_28E10(lbl_1_data_2519);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_27D7C(fn_1_25788(dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_26388(dst, ls3->left);
                fn_1_26B00(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_26388(dst, ls3->right);
                fn_1_26B00(&c3c->right->parent, (u32)c3c);
            }
            fn_1_27D48(fn_1_25790(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_26AA4(c3c, fn_1_26AD0(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_27D7C(fn_1_25788(dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_26388(dst, ls4->left);
                fn_1_26B00(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_26388(dst, ls4->right);
                fn_1_26B00(&c3d->right->parent, (u32)c3d);
            }
            fn_1_27D48(fn_1_25790(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_26AA4(c3d, fn_1_26AD0(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_25790(dst);
        if ((v50 = fn_1_28E08(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M709FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_26AD0(s2b);
        v14 = v48 = p2b;
        fn_1_26A78(&v48->parent, v0a != 0);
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

void fn_1_26A78(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}

void fn_1_26AA4(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}

u8 fn_1_26AD0(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}

void fn_1_26B00(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_26B14 {
extern "C" void fn_1_26C50(__node_base *removed, __node_base *root);
extern "C" void fn_1_26B14(__ptr_set *self, __iterator p)
{
    __ptr_set::node *victim = static_cast<__ptr_set::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__ptr_set::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_26C50(victim, self->root());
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
namespace __fn_1_26C50 {
extern "C" void fn_1_26C50(__node_base *removed, __node_base *root)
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

EVPAIR *fn_1_27A30(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_25ED0(dst, set);
    return self;
}

#pragma dont_inline off

void *fn_1_27A88(void *sv, s16 del)
{
#define S ((FNSET *)sv)
    if (S != 0) {
        if (S != 0) {
            FNNODE **p = FnRoot(S);

            if (*p != 0) {
                FNNODE **q = FnRoot(S);

                fn_1_25934(S, *q);
            }
        }
        if (del > 0) {
            OpDelete(S);
        }
    }
    return S;
#undef S
}

#pragma dont_inline on

void *fn_1_27B0C(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_14 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_27B68(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_24F0;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

f32 fn_1_27BC0(f32 x)
{
    return lbl_1_rodata_2C48 * x;
}

void fn_1_27BD8(void *p)
{
}

void fn_1_27BDC(void *p)
{
}

void *fn_1_27BE0(void *p)
{
    return p;
}

void fn_1_27BE4(void *p)
{
}

void fn_1_27BE8(void *p)
{
}

void fn_1_27BEC(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_27C14(void *alloc, void *p)
{
}

void fn_1_27C18(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_27C40(void *alloc, void *elem)
{
    fn_1_23CAC(elem, -1);
}

void fn_1_27C6C(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_27CC0(p, srcv);
    }
}

EVPAIR *fn_1_27CC0(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_27D0C(&dst->set, &src->set);
    return dst;
}

FNSET *fn_1_27D0C(FNSET *dst, FNSET *src)
{
    fn_1_25ED0(dst, src);
    return dst;
}

void fn_1_27D48(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}

void *fn_1_27D7C(void *alloc, u32 n, void *hint)
{
    void *p = OpNew(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_2519);
        fn_800F6464();
    }
    return p;
}

M709VEC *fn_1_27DE0(M709VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_27E6C(v);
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
namespace __fn_1_27E6C {
extern "C" void fn_1_27E6C(__vector<__words<4> > *self)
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

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_27EC8 {
extern "C" char lbl_1_data_2504[];
extern "C" char lbl_1_data_2519[];
extern "C" void fn_1_27EC8(__vector<EventEntry, lbl_1_data_2519> *self, const EventEntry *first, const EventEntry *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (self->size_ > self->max_size()) {
        __msl_error(lbl_1_data_2504);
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

#pragma cplusplus on
namespace std {
namespace __fn_1_28048 {
extern "C" char lbl_1_data_2519[];
extern "C" char lbl_1_data_254E[];
extern "C" void fn_1_28048(__vector<EventEntry, lbl_1_data_2519> *self, EventEntry *position, u32 count, const EventEntry &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_254E);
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
            __vector<EventEntry, lbl_1_data_2519> temporary(self->allocator_ref());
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

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_2874C {
struct __queue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_28A70(EventEntry *first, EventEntry *last, less<EventEntry> compare);
extern "C" void fn_1_2874C(__queue *self)
{
    fn_1_28A70(self->c.begin(), self->c.end(), self->comp);
    self->c.pop_back();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

void fn_1_287D0(M709VEC *qv, M709QENT *ent)
{
#define Q ((M709PQ *)qv)
    M709QENT **pd = &Q->data;
    M709QENT *end = *pd + Q->count;
    u8 c;
    u8 *pc;
    M709QENT **pd2;
    M709QENT *last;
    M709QENT **pd3;
    M709QENT *first;

    fn_1_28048(qv, end, 1, ent);
    c = Q->cmp;
    pc = &c;
    pd2 = &Q->data;
    last = *pd2 + Q->count;
    pd3 = &Q->data;
    first = *pd3;
    fn_1_28948(first, last, pc);
#undef Q
}

M709PQ *fn_1_28864(M709PQ *v, u8 *volatile cmp, M709PQ *src) // MATCH HACK
{
    M709QENT **pd1;
    M709QENT **pd2;
    M709QENT **pd3;
    M709QENT **pd4;
    M709PQ *self = v;
    M709PQ *self2 = self;
    M709PQ *srcv = src;
    M709PQ *volatile src2 = srcv;
    u8 *pc1;
    M709QENT *last;
    M709QENT *first;
    u8 *pc2;
    M709QENT *mlast;
    M709QENT *mfirst;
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
    fn_1_27EC8((M709VEC *)self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = &v->data;
    mlast = *pd3 + v->count;
    pd4 = &v->data;
    mfirst = *pd4;
    fn_1_28B94(mfirst, mlast, pc2);
    return v;
}

#pragma dont_inline off

void fn_1_28948(M709QENT *first, M709QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M709QENT *pp;
    M709QENT *cp;

    if (n >= 2) {
        n--;
        parent = (n - 1) / 2;
        pp = first + parent;
        cp = first + n;
        if (QEntGt(pp, cp)) {
            M709QENT tmp;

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

void fn_1_28A70(M709QENT *first, M709QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    M709QENT t2;
    M709QENT t1;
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
            fn_1_28D1C(first, n, 0, &t2, pc);
        }
    }
}
#undef QENT_TMP
#define QENT_TMP(t, s)     (t).msg = (s)->msg;     (t).time = (s)->time;

static inline void M702HeapAdjust(M709QENT *first, s32 len, s32 hole, M709QENT *val, u8 cmp)
{
    u8 *pc = &cmp;

    fn_1_28D1C(first, len, hole, val, pc);
}
void fn_1_28B94(M709QENT *first, M709QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M709QENT *pp;
    M709QENT *cr;
    M709QENT *cl;
    s32 ci;
    s32 child;
    M709QENT *cp;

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
                M709QENT tmp;

                (tmp).msg = (pp)->msg; (tmp).time = (pp)->time;
                (pp)->msg.key = (cp)->msg.key;     (pp)->msg.b = (cp)->msg.b;     (pp)->msg.c = (cp)->msg.c;     (pp)->time = (cp)->time;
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

#pragma dont_inline off

void fn_1_28D1C(M709QENT *first, s32 len, s32 hole, M709QENT *val, u8 *cmp)
{
    M709QENT *dst = first + hole;
    s32 child = (hole + 1) * 2;
    M709QENT *cp;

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

void *fn_1_28E08(s32 size, void *p)
{
    return p;
}

void fn_1_28E10(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}

void *fn_1_28E4C(void *obj, s32 type)
{
    M709OBJ *base = ((M709OBJ *)obj);
    M709REG *tmp;
    M709REG *reg;

    fn_1_2B4EC((LNODE *)base);
    ((M709OBJ *)obj)->vtbl = (void **)lbl_1_data_2570;
    ((M709OBJ *)obj)->type = type;
    tmp = lbl_1_bss_C;
    reg = tmp;
    fn_1_292D0(reg, ((M709OBJ *)obj));
    return ((M709OBJ *)obj);
}

void *fn_1_28ED0(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_2B4F8((LNODE *)obj, 0);
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

void *fn_1_28F28(void *obj, s16 del)
{
    if (obj != 0) {
        ((M709OBJ *)obj)->vtbl = (void **)lbl_1_data_2570;
        if (obj != 0) {
            fn_1_2B4F8((LNODE *)((LNODE *)obj), 0);
        }
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

void *fn_1_28F94(M709REG *thisP)
{
    M709REG *self;
    REGMAP *pre;
    REGMAP *post;
    u8 types[2];
    u8 preCmp[2];
    u8 postCmp[2];

    lbl_1_bss_C = thisP;
    self = thisP;
    fn_1_2A788(&self->types, &types[0], &types[1]);
    pre = &thisP->pre;
    fn_1_2AD88(pre, &preCmp[0], &preCmp[1]);
    post = &thisP->post;
    fn_1_2AD88(post, &postCmp[0], &postCmp[1]);
    return thisP;
}

#pragma dont_inline off

REGMAP *fn_1_29020(REGMAP *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            REGNODE **p = RegRoot(m);

            if (*p != 0) {
                REGNODE **q = RegRoot(m);

                fn_1_2A7C8(m, *q);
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

#pragma cplusplus on
namespace std {
namespace __fn_1_290A4 {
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
extern "C" void fn_1_24F08(const __node_base *&position);
extern "C" void fn_1_2B4F8(Node *self, s16 mode);
extern "C" void fn_1_2A7C8(__hook_map *self, void *node);
extern "C" void fn_1_2A1C8(__group_map *self, void *node);
extern "C" GameObjectManager *fn_1_290A4(GameObjectManager *self, s16 mode)
{
    if (self) {
        __iterator position = self->groups.begin();
        __iterator finish = self->groups.end();
        for (; !(position == finish); fn_1_24F08(position.position)) {
            GameObjectGroup *group = __group_of(position).second;
            while (!group->empty()) {
                delete group->back();
            }
            GameObjectGroup *old = __group_of(position).second;
            if (old) {
                fn_1_2B4F8(old, 0);
                STD_DELETE(old);
            }
        }
        if (&self->postUpdate) {
            if (&self->postUpdate) {
                if (self->postUpdate.root()) {
                    fn_1_2A7C8(&self->postUpdate, self->postUpdate.root());
                }
            }
        }
        if (&self->preUpdate) {
            if (&self->preUpdate) {
                if (self->preUpdate.root()) {
                    fn_1_2A7C8(&self->preUpdate, self->preUpdate.root());
                }
            }
        }
        if (&self->groups) {
            if (&self->groups) {
                if (self->groups.entries.root()) {
                    fn_1_2A1C8(&self->groups.entries, self->groups.entries.root());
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

void fn_1_292D0(M709REG *reg, M709OBJ *obj)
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
    fn_1_29D44(&found.n, &reg->types, &key);
    it = found;
    e1 = (REGNODE **)&reg->types.root;
    e2 = (REGNODE *)e1;
    end = e2;
    if (it.n == end) {
        head = OpNew(8);
        if (head != 0) {
            h2 = head;
            fn_1_2B4EC(h2);
            h3 = h2;
            head = h3;
        }
        hv = head;
        kt2 = obj->type;
        tmpk = kt2;
        pair.key = tmpk;
        pair.val = hv;
        fn_1_2A634(&ins, &reg->types, &pair);
        pi = &ins;
        it.n = pi->it;
    }
    pp = &it.n->pair;
    lst = (LNODE *)pp->val;
    (void)obj; // MATCH HACK
    fn_1_2B5B0((LNODE *)obj, lst);
}

#pragma cplusplus on
class M709ObjV {
public:
    void *link[2];
    virtual ~M709ObjV() = 0;
    virtual void update() = 0;
};
#pragma cplusplus reset

#pragma dont_inline off

#pragma cplusplus on
extern "C" void fn_1_293B8(void *volatile obj) /* MATCH HACK */
{
    ((M709ObjV *)obj)->update();
}
#pragma cplusplus off

#pragma dont_inline on

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_293EC {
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
extern "C" __iterator fn_1_2A0BC(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_29E50(__hook_map *self, const s32 &key);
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
    __const_iterator find(const s32 &key) const { return fn_1_2A0BC(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_29E50(this, key).second; }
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
extern "C" s32 fn_1_299A4(s32 category);
extern "C" void fn_1_293B8(GameObject *object);
extern "C" void fn_1_2B230(GameObjectGroup *group, void (*callback)(GameObject *));
extern "C" void fn_1_293EC(GameObjectManager *self, const __group_entry &entry)
{
    s32 category = entry.first;
    if (fn_1_299A4(category) == 0) {
        return;
    }
    if (self->preUpdate.count(category) != 0) {
        self->preUpdate[category]();
    }
    fn_1_2B230(entry.second, fn_1_293B8);
    if (self->postUpdate.count(category) != 0) {
        self->postUpdate[category]();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

#pragma cplusplus on
extern "C" void EngineUpdateB(void)
{
    /* stack objects, highest slot first: for_each(types.begin(), types.end(), bind(&Registry::update, reg)) with
       every functor and iterator copy in memory */
    M709BOUND ret;
    M709BOUND bc;
    M709BOUND b;
    M709PTMF m3;
    M709PTMF m1;
    M709PTMF m2;
    REGNODE *i;
    REGNODE *bvar;
    REGNODE *volatile last2;
    REGNODE *last;
    M709REG *volatile t1;
    M709REG *volatile t2;
    M709PTMF *volatile pm3;
    M709BOUND *volatile pb1;
    M709BOUND *volatile pb2;
    REGNODE *volatile e1;
    REGNODE **volatile pl;
    REGNODE **volatile pbv;
    REGPAIR *volatile kp;
    M709REG *reg;
    M709BOUND *rb1;
    M709BOUND *rb3;
    REGNODE **rl1;
    REGNODE **rl2;
    REGNODE **pd;
    REGNODE **rv1;
    REGNODE **rv2;
    M709REG *rg2;
    M709REG *rg3;
    REGPAIR *kr;
    M709REG *rg1;
    void *o;
    REGNODE *e;
    REGNODE *b0;

    t1 = lbl_1_bss_C;
    t2 = t1;
    reg = t2;
    m1 = *(M709PTMF *)&lbl_1_data_2580;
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
        (((M709PtmfObj *)o)->*(*(M709PTMFN *)&bc.mfn))(kr);
        fn_1_24F08(&i);
    }
    ret.mfn = bc.mfn;
    ret.obj = bc.obj;
}
#pragma cplusplus reset

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_29708 {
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
extern "C" __iterator fn_1_2A0BC(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_29E50(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_29F78(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_2AC34(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_2AC34(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_2A0BC(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_29E50(this, key).second; }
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
extern "C" void fn_1_29708(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_29F78(&manager->preUpdate, category);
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
namespace __fn_1_29810 {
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
extern "C" __iterator fn_1_2A0BC(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_29E50(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_29F78(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_2AC34(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_2AC34(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_2A0BC(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_29E50(this, key).second; }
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
extern "C" void fn_1_29810(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_29F78(&manager->postUpdate, category);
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

LNODE *fn_1_29918(s32 key)
{
    M709REG *reg;
    REGPAIR *pp;
    REGNODE *e1;
    M709REG *tmp;
    M709REG *tmp2;
    REGNODE *e2;
    REGNODE *volatile it;
    REGNODE *found;
    REGNODE *volatile end;

    tmp = lbl_1_bss_C;
    tmp2 = tmp;
    reg = tmp2;
    fn_1_29D44(&found, &reg->types, &key);
    it = found;
    e2 = (REGNODE *)&reg->types.root;
    e1 = e2;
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
namespace __fn_1_299A4 {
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
extern "C" __iterator fn_1_29D44(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_29D44(&entries, key); }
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
extern "C" s32 fn_1_299A4(s32 category)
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

void fn_1_29A98(s32 key, M709INTVEC *out)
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
    M709REG *tmp3;
    LNODE *q2;
    REGPAIR *pp;
    s32 **pd;
    LNODE *hd2;
    M709REG *reg;
    M709REG *r23;
    REGNODE *e2;
    M709REG *tmp;
    M709REG *tmp2;
    REGNODE *e1;

    out->count = 0;
    keyc = key;
    tmp = lbl_1_bss_C;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_29D44(&found, &reg->types, &keyc);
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

REGMAP *fn_1_29BC8(REGMAP *m, s16 del)
{
    if (m != 0) {
        REGNODE **p = RegRoot(m);

        if (*p != 0) {
            REGNODE **q = RegRoot(m);

            fn_1_2A7C8(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

REGMAP *fn_1_29C44(REGMAP *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            REGNODE **p = RegRoot(m);

            if (*p != 0) {
                REGNODE **q = RegRoot(m);

                fn_1_2A1C8(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

REGMAP *fn_1_29CC8(REGMAP *m, s16 del)
{
    if (m != 0) {
        REGNODE **p = RegRoot(m);

        if (*p != 0) {
            REGNODE **q = RegRoot(m);

            fn_1_2A1C8(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_29D44 {
extern "C" __iterator fn_1_29D44(__int_map *self, const s32 &key)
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
namespace __fn_1_29E50 {
extern "C" __int_map::node *fn_1_2AF30(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_29E50(__int_map *self, const s32 &key)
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
        return fn_1_2AF30(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


u8 fn_1_29F78(REGMAP *m, s32 *key)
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
    fn_1_2B098(m, &pit->n);
    return 1;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_2A0BC {
extern "C" __iterator fn_1_2A0BC(__int_map *self, const s32 &key)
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
#undef REGA_ERASE3

#undef REGA_ERASE2

#undef REGA_ERASE1


void fn_1_2A1C8(REGMAP *m, REGNODE *volatile n)
{
    if (n->left != 0) {
        REGNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          REGNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          REGNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2A1C8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2A1C8(m, (c)->right);      }      fn_1_2B3B0(fn_1_2A630(m), &(c)->pair);      fn_1_2B388(fn_1_2A628((REGMAP *)m), (c), 1);      }      if ((b)->right != 0) {          REGNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2A1C8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2A1C8(m, (c)->right);      }      fn_1_2B3B0(fn_1_2A630(m), &(c)->pair);      fn_1_2B388(fn_1_2A628((REGMAP *)m), (c), 1);      }      fn_1_2A630(m);      fn_1_2A628((REGMAP *)m);      OpDelete(b);      }      if ((a)->right != 0) {          REGNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          REGNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2A1C8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2A1C8(m, (c)->right);      }      fn_1_2B3B0(fn_1_2A630(m), &(c)->pair);      fn_1_2B388(fn_1_2A628((REGMAP *)m), (c), 1);      }      if ((b)->right != 0) {          REGNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2A1C8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2A1C8(m, (c)->right);      }      fn_1_2B3B0(fn_1_2A630(m), &(c)->pair);      fn_1_2B388(fn_1_2A628((REGMAP *)m), (c), 1);      }      fn_1_2A630(m);      fn_1_2A628((REGMAP *)m);      OpDelete(b);      }      fn_1_2B37C(m);      fn_1_2B378(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        REGNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          REGNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          REGNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2A1C8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2A1C8(m, (c)->right);      }      fn_1_2B3B0(fn_1_2A630(m), &(c)->pair);      fn_1_2B388(fn_1_2A628((REGMAP *)m), (c), 1);      }      if ((b)->right != 0) {          REGNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2A1C8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2A1C8(m, (c)->right);      }      fn_1_2B3B0(fn_1_2A630(m), &(c)->pair);      fn_1_2B388(fn_1_2A628((REGMAP *)m), (c), 1);      }      fn_1_2A630(m);      fn_1_2A628((REGMAP *)m);      OpDelete(b);      }      if ((a)->right != 0) {          REGNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          REGNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2A1C8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2A1C8(m, (c)->right);      }      fn_1_2B3B0(fn_1_2A630(m), &(c)->pair);      fn_1_2B388(fn_1_2A628((REGMAP *)m), (c), 1);      }      if ((b)->right != 0) {          REGNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2A1C8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2A1C8(m, (c)->right);      }      fn_1_2B3B0(fn_1_2A630(m), &(c)->pair);      fn_1_2B388(fn_1_2A628((REGMAP *)m), (c), 1);      }      fn_1_2A630(m);      fn_1_2A628((REGMAP *)m);      OpDelete(b);      }      fn_1_2B37C(m);      fn_1_2B378(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

void *fn_1_2A628(REGMAP *m)
{
    return &m->root;
}

void *fn_1_2A630(void *a)
{
    return a;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_2A634 {
extern "C" const bool lbl_1_data_258E;
extern "C" const bool lbl_1_data_258F;
extern "C" __int_map::node *fn_1_2ADC8(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_2A634(__int_map *self, const __int_pair &value)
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
        p = fn_1_2ADC8(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_258E);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_258F);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void fn_1_2A788(REGMAP *m, u8 *cmp, u8 *cmp2)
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
#undef REGB_ERASE3

#undef REGB_ERASE2

#undef REGB_ERASE1


void fn_1_2A7C8(REGMAP *m, REGNODE *volatile n)
{
    if (n->left != 0) {
        REGNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          REGNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          REGNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2A7C8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2A7C8(m, (c)->right);      }      fn_1_2B3DC(fn_1_2AC30(m), &(c)->pair);      fn_1_2B3B4(fn_1_2AC28((REGMAP *)m), (c), 1);      }      if ((b)->right != 0) {          REGNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2A7C8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2A7C8(m, (c)->right);      }      fn_1_2B3DC(fn_1_2AC30(m), &(c)->pair);      fn_1_2B3B4(fn_1_2AC28((REGMAP *)m), (c), 1);      }      fn_1_2AC30(m);      fn_1_2AC28((REGMAP *)m);      OpDelete(b);      }      if ((a)->right != 0) {          REGNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          REGNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2A7C8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2A7C8(m, (c)->right);      }      fn_1_2B3DC(fn_1_2AC30(m), &(c)->pair);      fn_1_2B3B4(fn_1_2AC28((REGMAP *)m), (c), 1);      }      if ((b)->right != 0) {          REGNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2A7C8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2A7C8(m, (c)->right);      }      fn_1_2B3DC(fn_1_2AC30(m), &(c)->pair);      fn_1_2B3B4(fn_1_2AC28((REGMAP *)m), (c), 1);      }      fn_1_2AC30(m);      fn_1_2AC28((REGMAP *)m);      OpDelete(b);      }      fn_1_2B384(m);      fn_1_2B380(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        REGNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          REGNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          REGNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2A7C8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2A7C8(m, (c)->right);      }      fn_1_2B3DC(fn_1_2AC30(m), &(c)->pair);      fn_1_2B3B4(fn_1_2AC28((REGMAP *)m), (c), 1);      }      if ((b)->right != 0) {          REGNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2A7C8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2A7C8(m, (c)->right);      }      fn_1_2B3DC(fn_1_2AC30(m), &(c)->pair);      fn_1_2B3B4(fn_1_2AC28((REGMAP *)m), (c), 1);      }      fn_1_2AC30(m);      fn_1_2AC28((REGMAP *)m);      OpDelete(b);      }      if ((a)->right != 0) {          REGNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          REGNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2A7C8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2A7C8(m, (c)->right);      }      fn_1_2B3DC(fn_1_2AC30(m), &(c)->pair);      fn_1_2B3B4(fn_1_2AC28((REGMAP *)m), (c), 1);      }      if ((b)->right != 0) {          REGNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2A7C8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2A7C8(m, (c)->right);      }      fn_1_2B3DC(fn_1_2AC30(m), &(c)->pair);      fn_1_2B3B4(fn_1_2AC28((REGMAP *)m), (c), 1);      }      fn_1_2AC30(m);      fn_1_2AC28((REGMAP *)m);      OpDelete(b);      }      fn_1_2B384(m);      fn_1_2B380(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

void *fn_1_2AC28(REGMAP *m)
{
    return &m->root;
}

void *fn_1_2AC30(void *a)
{
    return a;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_2AC34 {
extern "C" const bool lbl_1_data_258C;
extern "C" const bool lbl_1_data_258D;
extern "C" __int_map::node *fn_1_2AF30(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_2AC34(__int_map *self, const __int_pair &value)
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
        p = fn_1_2AF30(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_258C);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_258D);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void fn_1_2AD88(REGMAP *m, u8 *a, u8 *b)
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

#pragma cplusplus on
namespace std {
namespace __fn_1_2ADC8 {
extern "C" char lbl_1_data_25AD[];
extern "C" void fn_1_1DED8(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_25C7[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_25AD> __map_lbl_1_data_25AD;
extern "C" __map_lbl_1_data_25AD::node *fn_1_2ADC8(__map_lbl_1_data_25AD *self, __map_lbl_1_data_25AD::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_25C7);
    }
    __map_lbl_1_data_25AD::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_1DED8(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_2AF30 {
extern "C" char lbl_1_data_25AD[];
extern "C" void fn_1_1DED8(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_25C7[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_25AD> __map_lbl_1_data_25AD;
extern "C" __map_lbl_1_data_25AD::node *fn_1_2AF30(__map_lbl_1_data_25AD *self, __map_lbl_1_data_25AD::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_25C7);
    }
    __map_lbl_1_data_25AD::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_1DED8(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_2B098 {
extern "C" void fn_1_26C50(__node_base *removed, __node_base *root);
extern "C" void fn_1_2B098(__int_map *self, __iterator p)
{
    __int_map::node *victim = static_cast<__int_map::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__int_map::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_26C50(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void *fn_1_2B1D4(void *obj, s16 del)
{
    if (obj != 0) {
        lbl_1_bss_C = NULL;
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

void fn_1_2B230(LNODE *list, void (*fn)(void *obj))
{
    u8 e1 = 0;
    u8 e2;

    if (list->next == list && list->next == list->prev) {
        e1 = 1;
    }
    if (e1 == 0) {
        LNODE tmp;
        LNODE *t = &tmp;

        fn_1_2B4EC(t);
        fn_1_2B5E0(list, &tmp);
        goto check;
    body: {
        LNODE *a = tmp.next;
        LNODE *b = a;
        LNODE *n = b;

        fn_1_2B55C(n);
        fn_1_2B5B0(n, list);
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
        fn_1_2B4F8(&tmp, 0);
    }
}

void *fn_1_2B320(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_2B4F8((LNODE *)obj, 0);
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

void fn_1_2B378(void *a)
{
}

void fn_1_2B37C(void *a)
{
}

void fn_1_2B380(void *a)
{
}

void fn_1_2B384(void *a)
{
}

void fn_1_2B388(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_2B3B0(void *alloc, void *p)
{
}

void fn_1_2B3B4(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_2B3DC(void *alloc, void *p)
{
}

void *fn_1_2B3E0(M709HOOK *thisP)
{

    fn_1_2CC00((M709MODELREC *)thisP, fn_1_2B4A8);
    thisP->vtbl = lbl_1_data_25E8;
    fn_1_2D508((M709MODELREC *)thisP, thisP);
    return thisP;
}

void *fn_1_2B434(M709HOOK *thisP, s16 del)
{

    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_25E8;
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_2CF80((M709MODELREC *)thisP, -1);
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
namespace __fn_1_2B4A8 {
struct HookOwner {
    u32 word;
    virtual ~HookOwner();
    virtual void draw(f32 (*matrix)[4]);
};
struct HU3D_MODEL {
    u8 pad0[0x120];
    HookOwner *hookData;
};
extern "C" void fn_1_2B4A8(HU3D_MODEL *model, f32 (*matrix)[4])
{
    model->hookData->draw(matrix);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


void fn_1_2B4EC(LNODE *n)
{

    n->next = n;
    n->prev = n;
}

void *fn_1_2B4F8(LNODE *n, s16 del)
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

void fn_1_2B55C(LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}

void fn_1_2B580(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}

void fn_1_2B5B0(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}

void fn_1_2B5E0(LNODE *thisP, LNODE *other)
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

void fn_1_2B668(LNODE *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->prev->next = NULL;
        n = fn_1_2B720(cmp, (LSN *)thisP->next);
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

LSN * fn_1_2B720(LSNCMP cmp, LSN *head)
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
    second = fn_1_2BDC8(first);
    first = fn_1_2B720(cmp, first);
    second = fn_1_2B720(cmp, second);
    return fn_1_2BE1C(cmp, first, second);
}

#pragma dont_inline on

LSN *fn_1_2BDC8(LSN *a)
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

LSN *fn_1_2BE1C(LSNCMP cmp, LSN *a, LSN *b)
{
    struct { LSN *next; LSN *prev; } head;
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

#pragma dont_inline off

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
            GAMESHELL *s = ShellInst;
            GAMESHELL *s2 = s;
            GAMESHELL *s3 = s2;
            s32 i;

            for (i = 0; i < 8; i++) {
                s32 player = s3->winner[i];

                if (player >= 0 && !_CheckFlag(0x10010)) {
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

#pragma dont_inline off

#pragma cplusplus on
class GameShellV {
public:
    virtual ~GameShellV() = 0;
    virtual void setup(OMOBJMAN *objman) = 0;
    virtual void update() = 0;
    virtual void onExit() = 0;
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
    omOvlReturnEx(ShellExitNormal == 0 ? 1 : shell->retHis, 1);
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
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 i;

    s = ShellInst;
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
    GAMESHELL *s = ShellInst;
    GAMESHELL *s2 = s;
    GAMESHELL *shell = s2;

    shell->mesId = GMesCreate(2, 0);
}

void GameShell_MesFinish(void)
{
    GAMESHELL *s = ShellInst;
    GAMESHELL *s2 = s;
    GAMESHELL *shell = s2;

    shell->mesId = GMesCreate(2, 1);
}

#pragma dont_inline on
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
#pragma dont_inline off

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
    if (!_CheckFlag(0x10010)) {
        GAMESHELL *s = ShellInst;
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
    ShellExitNormal = 1;
    omSysExitReq = 1;
}

void fn_1_2C860(void)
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

GAMESHELL *GameShell_Release(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        ShellInst = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void GameShell_InitTimes(void)
{
    ShellTimeA = SecToFrames(2);
    ShellTimeB = (s32)SecToFramesF(3.5);
    ShellTimeC = (s32)SecToFramesF(3.5);
}

void fn_1_2CA00(void)
{
}

void fn_1_2CA04(M709MODELREC *thisP)
{
    if (lbl_1_bss_E8 != 0) {
        fn_1_2CFC8(thisP, 0x4000);
    }
    if (lbl_1_bss_E9 != 0) {
        fn_1_2CFC8(thisP, 0x40000040);
        fn_1_2CFC8(thisP, 0x40000001);
    }
}

M709MODELREC *fn_1_2CA80(M709MODELREC *thisP, void *data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->model = id;
    fn_1_2CA04(thisP);
    return thisP;
}

M709MODELREC *fn_1_2CB1C(M709MODELREC *thisP, s32 dataNum)
{

    thisP->model = -1;
    fn_1_2CB60(thisP, dataNum);
    return thisP;
}

void fn_1_2CB60(M709MODELREC *thisP, s32 dataNum)
{
    fn_1_2CF80(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_2CA04(thisP);
}

void *fn_1_2CC00(M709MODELREC *thisP, void *fn)
{
    s16 id = Hu3DHookFuncCreate(fn);

    thisP->model = id;
    fn_1_2CA04(thisP);
    return thisP;
}

s32 fn_1_2CC9C(s32 n)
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

M709MODELREC *fn_1_2CD08(M709MODELREC *thisP, s32 charNo, s32 kind)
{
    s16 id = CharModelCreate(charNo, fn_1_2CC9C(kind));

    thisP->model = id;
    fn_1_2CA04(thisP);
    return thisP;
}

M709MODELREC *fn_1_2CE1C(M709MODELREC *thisP, M709MODELREC *volatile src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_2CA04(thisP);
    return thisP;
}

M709MODELREC *fn_1_2CECC(M709MODELREC *thisP, M709MODELREC *src)
{
    s16 link;
    s16 id = (s16)src->model;
    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_2CA04(thisP);
    return thisP;
}

s16 fn_1_2CF80(M709MODELREC *thisP, s16 id)
{

    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    return thisP->model = id;
}

#pragma dont_inline on
void fn_1_2CFC8(M709MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrSet(thisP->model, attr);
}

void fn_1_2D000(M709MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrReset(thisP->model, attr);
}
#pragma dont_inline reset

u32 fn_1_2D038(M709MODELREC *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->model);
}

void fn_1_2D06C(M709MODELREC *thisP, f32 *src)
{
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}

void fn_1_2D0E8(M709MODELREC *thisP, Vec *v)
{

    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}

Vec *fn_1_2D130(M709MODELREC *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}

void fn_1_2D178(M709MODELREC *thisP, Vec *v)
{

    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}

Vec *fn_1_2D1C0(M709MODELREC *thisP, Vec *v)
{
    Hu3DModelRotGet((s16)thisP->model, v);
    return v;
}

void fn_1_2D208(M709MODELREC *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->model, 0.0f, y, 0.0f);
}

f32 fn_1_2D258(M709MODELREC *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}

void fn_1_2D294(M709MODELREC *thisP, Vec *v)
{

    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
}

void fn_1_2D2DC(M709MODELREC *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->model, s, s, s);
}

void fn_1_2D324(M709MODELREC *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->model, lvl);
}

void fn_1_2D35C(M709MODELREC *thisP, s16 layer)
{

    Hu3DModelLayerSet(thisP->model, layer);
}

void fn_1_2D394(M709MODELREC *thisP, u16 bit)
{

    Hu3DModelCameraSet(thisP->model, bit);
}

u8 fn_1_2D3CC(M709MODELREC *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}

void fn_1_2D418(M709MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)thisP->model, objName);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}

void fn_1_2D480(M709MODELREC *thisP, u8 dynamicF)
{
    Hu3DModelLightInfoSet(thisP->model, (u8)!dynamicF);
}

void fn_1_2D4C4(M709MODELREC *thisP, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[thisP->model];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}

void fn_1_2D508(M709MODELREC *thisP, void *p)
{

    Hu3DData[thisP->model].hookData = p;
}

Mtx *fn_1_2D528(M709MODELREC *thisP)
{
    return &Hu3DData[thisP->model].mtx;
}

void fn_1_2D548(M709MODELREC *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->model].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);

}

void fn_1_2D5B0(M709MODELREC *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}

M709NODE *fn_1_2D5F4(M709MODELREC *thisP, const char *name)
{
    M709NODE *obj = (M709NODE *)Hu3DModelObjPtrGet((s16)thisP->model, (char *)name);

    return obj;
}

void fn_1_2D640(M709MODELREC *thisP, M709VEC *out)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            void **pd = (void **)&out->data;
            void **at = (void **)((u8 *)*pd + out->count * 4);

            VecInsert((M709INTVEC *)out, (s32 *)at, 1, (s32 *)obj);
        }
    }
}

void fn_1_2D6EC(M709MODELREC *thisP, M709VEC *out, char *name)
{
    M709VEC tmp;
    M709VEC *a = &tmp;
    M709VEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_21250(b, 1, (s32 *)&name);
    fn_1_2D8A4(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        OpDelete(d);
    }
}

M709INTVEC *fn_1_2D784(M709INTVEC *thisP, s16 del)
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

M709INTVEC *fn_1_2D818(M709INTVEC *thisP, s16 del)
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
namespace __fn_1_2D8A4 {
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
extern "C" u32 *fn_1_2E62C(WordList *self, u32 *position);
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
        return reinterpret_cast<iterator>(fn_1_2E62C(&words, reinterpret_cast<u32 *>(position)));
    }
};
extern "C" void fn_1_2D8A4(s16 *model, NameList *found, NameList *names)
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

void fn_1_2DA20(M709MODELREC *thisP)
{

    Hu3DModelShadowSet(thisP->model);
}

void fn_1_2DA50(M709MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}

void fn_1_2DAB4(M709MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}

void fn_1_2DB18(M709MODELREC *thisP)
{
    Hu3DModelShadowReset(thisP->model);
}

void fn_1_2DB48(M709MODELREC *thisP)
{

    Hu3DModelShadowMapSet(thisP->model);
}

void fn_1_2DB78(M709MODELREC *thisP, char *objName)
{
    Hu3DModelShadowMapObjSet(thisP->model, objName);
}

void fn_1_2DBB0(M709MODELREC *thisP)
{
    Hu3DModelShadowMapReset(thisP->model);
}

void fn_1_2DBE0(M709MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}

void fn_1_2DC44(M709MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}

void fn_1_2DCA4(M709MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}

void fn_1_2DD04(M709MODELREC *thisP, char *objName)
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

void fn_1_2DD98(M709MODELREC *thisP, char *objName)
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

Vec *fn_1_2DE2C(M709MODELREC *thisP, char *objName, Vec *out)
{

    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}

void fn_1_2DE7C(M709MODELREC *thisP, f32 t)
{
    Hu3DMotionTimeSet(thisP->model, t);
}

void fn_1_2DEB4(M709MODELREC *thisP, f32 t)
{
    Hu3DMotionOverlayTimeSet(thisP->model, t);
}

void fn_1_2DEEC(M709MODELREC *thisP, f32 t)
{
    Hu3DMotionShapeTimeSet(thisP->model, t);
}

void fn_1_2DF24(M709MODELREC *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}

f32 fn_1_2DF9C(M709MODELREC *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - 1.0f;
    }
    return t;
}

f32 fn_1_2E020(M709MODELREC *thisP)
{
    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}

f32 fn_1_2E054(M709MODELREC *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}

f32 fn_1_2E088(M709MODELREC *thisP)
{

    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}

f32 fn_1_2E0BC(M709MODELREC *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}

f32 fn_1_2E0F0(M709MODELREC *thisP)
{
    return Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
}

void fn_1_2E124(M709MODELREC *thisP, f32 speed, u8 inFrames)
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

void fn_1_2E22C(M709MODELREC *thisP, f32 speed, u8 inFrames)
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

u8 fn_1_2E2CC(M709MODELREC *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}

s32 fn_1_2E334(M709MODELREC *thisP)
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

u8 fn_1_2E45C(M709MODELREC *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}

void fn_1_2E4A0(M709MODELREC *thisP)
{
    Hu3DMotionCalc(thisP->model);
}

void fn_1_2E4D0(M709MODELREC *thisP)
{
    Hu3DMotionOverlayReset(thisP->model);
}

void fn_1_2E500(M709MODELREC *thisP, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(thisP->model, objName, attr);
}

void fn_1_2E540(M709MODELREC *thisP, char *objName, s16 hookModel)
{
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}

void fn_1_2E580(M709MODELREC *thisP)
{
    Hu3DModelHookReset(thisP->model);
}

void fn_1_2E5B0(M709MODELREC *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}

void fn_1_2E604(void)
{
    lbl_1_bss_E8 = 1;
}

void fn_1_2E618(void)
{
    lbl_1_bss_E9 = 1;
}

void **fn_1_2E62C(M709VEC *v, void **it)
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
M709MDLMOT *fn_1_2E6BC(M709MDLMOT *c, s32 dataNum)
{
    fn_1_2CB1C(&c->m, dataNum);
    {
        M709VEC *m1 = &c->motions;
        M709VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return c;
}

void *fn_1_2E728(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_2F5D0(p, 0);
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

void *fn_1_2E788(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_2F5D0((M709VEC *)obj, 0);
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

M709MDLMOT *fn_1_2E7E0(M709MDLMOT *c, M709MODELREC *src)
{
    fn_1_2CECC(&c->m, src);
    {
        M709VEC *m1 = &c->motions;
        M709VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return c;
}

M709MDLMOT *fn_1_2E84C(M709MDLMOT *c, s16 del)
{
    if (c != 0) {
        if (&c->motions != 0) {
            if (&c->motions != 0) {
                fn_1_2F5D0(&c->motions, 0);
            }
        }
        if (c != 0) {
            if (c != 0) {
                fn_1_2CF80(&c->m, -1);
            }
        }
        if (del > 0) {
            OpDelete(c);
        }
    }
    return c;
}
#pragma dont_inline reset

/* Loads the joint motion of data file key and caches it. */
void fn_1_2E8D8(M709MDLMOT *c, u32 key)
{
    void **pd;
    void *d;
    s16 mot;
    u32 k2;
    s16 m2;
    s16 mid;
    M709MOTENT *pos;
    M709MOTENT ent;

    d = HuDataSelHeapReadNum(key, 0x10000000, 2);
    mid = (s16)c->m.model;
    mot = Hu3DJointMotion(mid, d);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M709MOTENT *)*pd + c->motions.count;
    fn_1_2EF98(&c->motions, pos, 1, &ent);
}

/* Loads n joint motions. */
void fn_1_2E974(M709MDLMOT *c, u32 *keys, s32 n)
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
        M709MOTENT *pos;
        M709MOTENT ent;

        d = HuDataSelHeapReadNum(key, 0x10000000, 2);
        mid = (s16)c->m.model;
        mot = Hu3DJointMotion(mid, d);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M709MOTENT *)*pd + c->motions.count;
        fn_1_2EF98(&c->motions, pos, 1, &ent);
    }
}

/* Switches to motion key (unless it is already playing) with the given loop/stop attributes. */
void fn_1_2EA38(M709MDLMOT *c, u32 key, s32 attr)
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
    mot = fn_1_2EE1C(c, key);
    if (mot != cur) {
        e1 = (s16)(s32)c->m.model;
        Hu3DMotionSet(e1, (s16)mot);
        e2 = (s16)(s32)c->m.model;
        Hu3DMotionSpeedSet(e2, 1.0f);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_2D000(&c->m, resetBits);
        fn_1_2CFC8(&c->m, setBits);
    }
}

/* Blends into motion key over b frames (start time a). */
void fn_1_2EB2C(M709MDLMOT *c, u32 key, f32 a, f32 b, u32 flags)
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
    mot = fn_1_2EE1C(c, key);
    if (mot != target) {
        fn_1_2CFC8(&c->m, 0x40000002);
        e3 = (s16)(s32)c->m.model;
        Hu3DMotionShiftSet(e3, (s16)mot, b, a, flags);
        e4 = (s16)(s32)c->m.model;
        Hu3DMotionShiftSpeedSet(e4, 1.0f);
    }
}

void fn_1_2EC40(M709MDLMOT *c, u32 key)
{
    s16 mdl = (s16)(s32)c->m.model;
    s16 mdl2;

    Hu3DMotionOverlaySet(mdl, fn_1_2EE1C(c, key));
    mdl2 = (s16)(s32)c->m.model;
    Hu3DMotionOverlaySpeedSet(mdl2, 1.0f);
}

#pragma dont_inline on
void fn_1_2ECB8(M709MDLMOT *c, u32 key, u32 attr)
{
    s16 mdl = (s16)(s32)c->m.model;
    s16 mdl2;

    Hu3DMotionShapeSet(mdl, fn_1_2EE1C(c, key));
    mdl2 = (s16)(s32)c->m.model;
    Hu3DMotionShapeSpeedSet(mdl2, 1.0f);
    fn_1_2D000(&c->m, 0x400001C0);
    fn_1_2CFC8(&c->m, attr & 0x400001C0);
    if (((attr & ~0x40000000U) & 0x40000100U) != 0) {
        fn_1_2DEEC(&c->m, fn_1_2E0F0(&c->m));
    }
}


void fn_1_2ED88(M709MDLMOT *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_2EE1C(c, key), attr);
}

/* True when no motion blend is running. */
s32 fn_1_2EDC4(M709MDLMOT *volatile c) /* MATCH HACK */
{
    s16 mdl = (s16)(s32)c->m.model;

    return Hu3DMotionShiftIDGet(mdl) < 0;
}

u32 fn_1_2EE08(M709MOTENT *e, u32 key)
{
    return e->key == key;
}

/* Motion id of data file key, loading it on first use. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_2EE1C {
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

extern "C" void fn_1_2EF98(RecordList<MotionRecord> *self, MotionRecord *position, u32 number, const MotionRecord &value);
extern "C" u8 fn_1_2EE08(const MotionRecord &record, u32 dataNum);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" s16 Hu3DJointMotion(s16 model, void *data);
struct MotionModel {
    s16 model;
    s16 modelId() { return s32(model); }
    RecordList<MotionRecord> motions;
};
template <> inline void RecordList<MotionRecord>::push_back(const MotionRecord &value) { fn_1_2EF98(this, end(), 1, value); }
inline void createModelMotion(MotionModel *owner, u32 dataNum)
{
    void *data = HuDataSelHeapReadNum(dataNum, 0x10000000, 2);
    s16 motionId = Hu3DJointMotion(owner->modelId(), data);
    owner->motions.push_back(make_pair(dataNum, s16(motionId)));
}
extern "C" s16 fn_1_2EE1C(MotionModel *owner, u32 dataNum)
{
    MotionRecord *record = owner->motions.begin();
    MotionRecord *last = owner->motions.end();
    record = find_if(record, last, bind_second(record_test(fn_1_2EE08), dataNum));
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

void fn_1_2EF98(M709VEC *v, M709MOTENT *volatile pos, u32 n, M709MOTENT *val)
{
    M709MOTENT *val2;
    M709MOTENT *end;
    M709MOTENT *p;
    M709MOTENT *p1;
    M709MOTENT *q1;
    M709MOTENT *q2;
    M709MOTENT *pf;
    M709MOTENT *r19;
    M709MOTENT *r18;
    M709MOTENT *r17;
    M709MOTENT *q;
    M709VEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M709MOTENT *volatile pe;
    volatile u32 newCount;
    M709MOTENT *volatile oldEnd;
    volatile u32 kk;
    M709VEC *volatile vp;
    M709VEC *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M709MOTENT *volatile bs;
    M709MOTENT *volatile bd;


    M709MOTENT *volatile rl1;
    M709MOTENT *volatile rl2;
    M709MOTENT *volatile rl3;
    void *volatile dl;
    M709MOTENT *volatile t_c0;
    M709MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M709VEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M709VEC *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M709MOTENT *volatile t_90;
    M709MOTENT *volatile t_8c;
    M709MOTENT *volatile t_88;
    M709MOTENT *volatile t_84;
    M709MOTENT *volatile t_80;
    M709MOTENT *volatile t_7c;
    M709MOTENT *volatile t_78;
    M709MOTENT *volatile t_74;
    M709MOTENT *volatile t_70;
    M709MOTENT *volatile t_6c;
    M709MOTENT *volatile t_68;
    M709MOTENT *volatile t_64;
    M709MOTENT *volatile t_60;
    M709VEC *volatile t_5c;
    M709VEC *volatile t_58;
    M709VEC *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M709MOTENT *volatile t_44;
    void **volatile t_40;
    M709MOTENT *volatile t_3c;
    M709MOTENT *volatile t_38;
    M709MOTENT *volatile t_34;
    M709MOTENT *volatile t_30;
    M709MOTENT *volatile t_2c;
    M709MOTENT *volatile t_28;
    M709MOTENT *volatile t_24;
    M709MOTENT *volatile t_20;
    M709MOTENT *volatile t_1c;
    M709MOTENT *volatile t_18;
    M709MOTENT *volatile t_14;
    M709MOTENT *volatile t_10;
    M709MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_2660);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = &v->data;
        t_90 = (M709MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                M709_MOTENT_CONSTRUCT(p1, val, t_8c, t_88, t_84, t_80, r19);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                M709_MOTENT_CONSTRUCT(p1, q1, t_7c, t_78, t_74, t_70, r18);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                M709_MOTENT_CONSTRUCT(pe, q2, t_6c, t_68, t_64, t_60, r17);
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
            fprintf(&__files[2], lbl_1_data_267D);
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
        t_3c = (M709MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            M709_MOTENT_CONSTRUCT(p, q, t_38, t_34, t_30, t_2c, rl1);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            M709_MOTENT_CONSTRUCT(p, val, t_28, t_24, t_20, t_1c, rl2);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            M709_MOTENT_CONSTRUCT(p, q, t_18, t_14, t_10, t_0c, rl3);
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
        fn_1_2F65C(&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            OpDelete(dl);
        }
    }
}

M709VEC *fn_1_2F5D0(M709VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_2F65C(v);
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
namespace __fn_1_2F65C {
extern "C" void fn_1_2F65C(__vector<__words<2> > *self)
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

void fn_1_2F6B8(M709MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}

void fn_1_2F72C(M709MT *r, u32 *key, u32 len)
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

u32 fn_1_2F8F0(M709MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_2DB8[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_2DB8[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_2DB8[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}

u32 fn_1_2FA7C(M709MT *r)
{
    return fn_1_2F8F0(r) >> 1;
}

f32 fn_1_2FC14(M709MT *r)
{
    return fn_1_2F8F0(r) * 2.3283064e-10f;
}

f32 fn_1_2FDD8(M709MT *r)
{
    return fn_1_2F8F0(r) * 2.3283064e-10f;
}

f32 fn_1_2FF9C(M709MT *r)
{
    return (0.5f + fn_1_2F8F0(r)) * 2.3283064e-10f;
}

f64 fn_1_30170(M709MT *r)
{
    u32 a = fn_1_2F8F0(r) >> 5;
    u32 b = fn_1_2F8F0(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}

f32 fn_1_304E8(M709MT *r)
{
    u32 v = fn_1_2F8F0(r) >> 9;

    return v * 1.1920929e-7f;
}

#pragma dont_inline on

void RandSeed(u32 seed)
{
    fn_1_2F6B8(&lbl_1_bss_F0, seed);
}

s32 RandNext(void)
{
    return fn_1_2FA7C(&lbl_1_bss_F0);
}

s32 RandMod(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_2FA7C(&lbl_1_bss_F0) % n;
    }
    return r;
}

f32 fn_1_3076C(void)
{
    return fn_1_304E8(&lbl_1_bss_F0);
}

f32 fn_1_30794(f32 scale)
{
    return scale * fn_1_30170(&lbl_1_bss_F0);
}

f32 fn_1_307CC(f32 a, f32 b)
{
    return a + (b - a) * fn_1_2FC14(&lbl_1_bss_F0);
}

void fn_1_3081C(void)
{
    fn_1_2F6B8(&lbl_1_bss_F0, 5489);
}

#pragma dont_inline off
