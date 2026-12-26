#define M735DLL_IMPL /* charman.h: CharModelVoicePanSet / CharModelVoiceVolSet take an int charNo here */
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

/* Virtual call that loads the vtable through the object pointer register. */
#define VCALL(obj, fn) ((obj)->vtbl->fn((obj)))


struct M784Vec_s;
struct M784EvMap_s;
struct M784EvNode_s;


/* Timer wrapper object (bss_58): fn_1_B798 builds it with a 0x708 frame MgTimer. */
typedef struct M784Timer_s M784TIMER; /* defined after M784DELEGATE */

/* Small vector of ints used to pick a random slot (fn_1_4B94 inserts). */
typedef struct M784IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M784INTVEC;

/* Game state (bss_10). Only the fields used by the sequencer are named. */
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

/* Derived game object (size 0x378): shell at +0, thread at +0x30, event broadcaster at +0x368. */
typedef struct M784Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30];
    /* 0x368 */ void *broadcasterVtbl;
    /* 0x36C */ u8 broadcasterFlag;
    /* 0x370 */ void *broadcasterData;
    /* 0x374 */ u8 pad374[4];
} M784GAME;

#define M784_ENTITY_FLAG(st, i) (*((u8 *)(st) + 0x45 + (i) * 0x28))


/* ===== Slice 0x0-0x2EDC: marker, view/camera, trail and particle classes ===== */

#define M784_MODEL_ATTR_CAMMOT 0x40000002

typedef struct M784Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M784DELEGATE;

/* Assigning a member function pointer copies it through a temporary. */
#define M784_SET_CB(dst, src) \
    do { \
        M784DELEGATE cbTmp = (src); \
        (dst) = cbTmp; \
    } while (0)

/* Message passed to the per-class state handlers; the type is at +4. */
typedef struct M784Msg_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 type;
} M784MSG;

/* Timer wrapper object (bss_58, size 0x2C). The broadcaster base is at +0, the engine base object at +4. */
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

/* Hu3DData[id].hookData is the particle object. */
#define M784_PARTICLE(id) ((HU3D_PARTICLE *)Hu3DData[(s16)(id)].hookData)

/* One entity record of the game state (bss_10 + 0x20 + i * 0x28). */
typedef struct M784Ent_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ u8 unkC[0x10]; /* Vec at +0xC: position the spot marker follows */
    /* 0x1C */ s32 rowId; /* copied from the row the entity last touched */
    /* 0x20 */ s32 camIdx; /* index into the camera bit table */
    /* 0x24 */ u8 hit;
    /* 0x25 */ u8 unk25[3]; /* unk25[0]: set when the player was picked */
} M784ENT; /* size 0x28 */

/* One row record of the game state (bss_10 + 0x19C + slot * 0xD8 + i * 0x24). */
typedef struct M784Row_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ s32 id;
    /* 0x10 */ s32 active; /* the sequencer clears this on a pick */
    /* 0x14 */ s32 timer;
    /* 0x18 */ u32 button; /* pad button that hits this row */
    /* 0x1C */ s32 rowId;
    /* 0x20 */ u8 unk20[4];
} M784ROW; /* size 0x24 */

#define M784_ENT(st, i) ((M784ENT *)((u8 *)(st) + 0x20 + (i) * 0x28))
#define M784_ROW(st, slot, i) ((M784ROW *)((u8 *)(st) + 0x19C + (slot) * 0xD8 + (i) * 0x24))

/* Base class constructors/destructors (other slices). */
extern int printf(const char *fmt, ...);
struct M784Look_s;
struct M784Pose_s;
struct M784Emitter_s;


typedef struct M784ModelRec_s {
    /* 0x00 */ s16 model;
} M784MODELREC;

/* Scale node of a cell model (fn_1_1F604 returns it): only the scale vector is touched. */
typedef struct M784Node_s {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ f32 sx;
    /* 0x2C */ f32 sy;
    /* 0x30 */ f32 sz;
} M784NODE;

/* One cell of the model set grid (0x38 bytes): a model with a velocity, a position and a home position. */
typedef struct M784Cell_s {
    /* 0x00 */ M784MODELREC *mdl;
    /* 0x04 */ Vec vel;
    /* 0x10 */ Vec pos;
    /* 0x1C */ Vec home;
    /* 0x28 */ u8 pad28[0xC];
    /* 0x34 */ M784NODE *node;
} M784CELL;

/* Model set singleton (bss_28, size 0x670): 3 sets of 4 models (rec = camera models) and a 4 x 6 grid with delegate. */
typedef struct M784ModelSet_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ void *vtbl10;
    /* 0x014 */ M784MODELREC *bg;
    /* 0x018 */ M784MODELREC *rec[4];
    /* 0x028 */ M784MODELREC *rec2[4];
    /* 0x038 */ M784MODELREC *marks[4][6];
    /* 0x098 */ u8 pad98[0xF8 - 0x98];
    /* 0x0F8 */ s32 arr[4][2];
    /* 0x118 */ s32 timer;
    /* 0x11C */ M784CELL cells[4][6];
    /* 0x65C */ u8 pad65C[4];
    /* 0x660 */ s32 sound;
    /* 0x664 */ M784DELEGATE cb;
} M784MODELSET;


/* Marker (size 0x78): a textured quad that follows one entity and fades in when it is close to a row. */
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


/* Loads a sprite file from the minigame data. */


/* Runs the delegate stored at +0x6C if one is set (shared tick of the state-machine classes). */

/* Message handler: selects the state delegate from the message type. */


/* Active state: follow the entity, fade in while it is near a row, otherwise fade out. */

/* Fade-out state. */


/* Returns 1 when the entity is within lbl_1_bss_4 of a row of this marker's player. */

/* Draw: a ground-aligned quad with the row texture plus a screen-facing quad. cam is the camera matrix. */

/* Base of the marker class: only the vtable pointers and the sub object are torn down. */

/* Static initializer: gap and size constants shared by the marker draw. */

/* Adjustor thunks: secondary-base entry points that rewind this and tail call the primary. */


/* Loads a sprite file and locks it in memory. */

/* Static initializer for the view constants (0.27240694 rad = 15.6 degrees, 100). */


/* View (size >= 0x20C): the 4 split-screen cameras, their viewport slide-in and a state delegate. */
typedef struct M784View_s {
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
    /* 0x200 */ M784DELEGATE cb;
} M784VIEW;


/* Runs the delegate stored at +0x200 if one is set. */


/* Sets the state delegate (lbl_1_data_94 is the no-op state). */

/* Slide-out state: after the timer runs out, speed the camera motions back up and start the movie check. */


/* Slide state: finish the movie when it is done and keep sliding the viewports. */


/* Message handler: 0 starts the 2 second countdown, 3 stops. */

/* Stops the movie flag once the first model record reports it has finished. */

/* Slides the 4 split-screen widths toward their targets and refreshes the camera aspect ratios. */

/* Release of the view base: clears the singleton. */


/* Trail (size 0x13C): the 4 x 6 row positions copied from the game state, drawn as small green quads. */
typedef struct M784Trail_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ u8 sub10[4];
    /* 0x014 */ void *vtbl14;
    /* 0x018 */ Vec pos[4][6];
    /* 0x138 */ f32 size;
} M784TRAIL;


/* Draw: a flat green quad of half-size this->size at every stored row position. */


/* Particle effect base (size 0x40): one Hu3D particle model; +0x18 is its HU3D_PARTICLE. */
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

/* Emitter (size 0x9C): particle base plus a state delegate at +0x78 and per-row config. */
struct M784Emitter_s {
    /* 0x00 */ M784PARTICLE p;
    /* 0x40 */ u8 pad40[0x74 - 0x40];
    /* 0x74 */ void *vtbl74;
    /* 0x78 */ M784DELEGATE cb;
    /* 0x84 */ s32 unk84;
    /* 0x88 */ u8 pad88[4];
    /* 0x8C */ s32 cfg;
    /* 0x90 */ s32 index; /* row index inside the player's group */
    /* 0x94 */ s32 group; /* player/camera group */
    /* 0x98 */ s32 flag;
};

typedef struct M784Emitter_s M784EMITTER;


/* Respawns one particle at the row of this emitter: velocity and colour depend on the player group. */


/* ===== Slice 0x2EDC-0x62D4 ===== */

/* Particle class vtable (object +8); entry 0x14 is the per-frame hook. */
typedef struct M784PVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *(*dtor)(void *obj, s32 del);
    /* 0x0C */ void (*tick)(void *obj);
    /* 0x10 */ void (*respawn)(void *obj, HU3D_PARTICLE_DATA *data);
    /* 0x14 */ void (*hook)(void *obj, HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
} M784PVTBL;

#define M784_PVTBL(obj) ((M784PVTBL *)((M784PARTICLE *)(obj))->vtbl)

struct M784Ring_s;


/* Burst particle effect (derived from the particle base): sparkles that grow and shrink over a row. */
typedef struct M784Burst_s {
    /* 0x00 */ M784PARTICLE p;
    /* 0x40 */ s32 unk40;
    /* 0x44 */ s32 maxCnt;
    /* 0x48 */ s32 group; /* player/camera group */
    /* 0x4C */ s32 index; /* row index inside the group */
    /* 0x50 */ u8 pad50[0x64 - 0x50];
    /* 0x64 */ f32 size; /* upper bound of the particle scale */
    /* 0x68 */ u8 pad68[0x74 - 0x68];
    /* 0x74 */ M784DELEGATE cb;
} M784BURST;

/* Ring particle effect: particles circle around the centre and fade out (size 0x80). */
typedef struct M784Ring_s {
    /* 0x00 */ M784PARTICLE p;
    /* 0x40 */ s32 unk40;
    /* 0x44 */ s32 maxCnt;
    /* 0x48 */ s32 group;
    /* 0x4C */ u8 pad4C[0x64 - 0x4C];
    /* 0x64 */ f32 unk64;
    /* 0x68 */ f32 radius; /* step along the circle per frame */
    /* 0x6C */ u8 pad6C[0x74 - 0x6C];
    /* 0x74 */ M784DELEGATE cb;
} M784RING;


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

struct M784Player_s;
struct M784StateObj_s;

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
typedef struct M783Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M783VEC;

int fprintf(void *file, const char *format, ...);
extern void fn_800F6464(void); /* abort */

#define M784_VEC_MAX 0x3FFFFFFF


/* std::vector<int>::insert(pos, n, value): +0 capacity, +4 size, +8 buffer. Errors print to stderr and abort. */

/* Singleton destructors/constructors for the game data holder (bss_5C): two vectors, one at +0 and one at +0xC. */
typedef struct M784GameData_s {
    /* 0x00 */ M784INTVEC vecA;
    /* 0x0C */ M784INTVEC vecB;
} M784GAMEDATA;


/* Sprite load (no lock). */

/* Game data constructor: two empty vectors. */


/* Game data destructor: frees both vectors and clears the singleton. */

/* Game_Setup helpers: allocate and construct the game objects (each registers itself in its singleton). */


/* Game data destructor (trivial variant): clears the singleton. */


/* Static initializer for the game constants. */


/* Derived game object constructor: shell, thread (0x8000 byte stack), broadcaster and the data holder. */

/* Derived game object destructor. */

/* Game vtable 0x0C: seed the random number generator and init the game data. */

/* Game vtable 0x10: hand control to the game thread until it yields, then run the engine updates. */

/* Picks a random slot whose flag is 0 and scores it (and its partner slot + 4) as winners. Returns 1 when a slot
   was picked, else whether the minigame timer finished. */

/* Game thread body (thread vtable 0x0C via thunk): the whole round, then it parks forever. */


/* ===== Slice 0x2EDC-0x62D4, part 2 (after the game sequencer) ===== */


/* Holder pointer wrapper destructor: tears down the game data holder it points to. */

/* Static initializer of the timing and view constants. */


/* Adjustor thunks of the game object's secondary bases. */


/* Game state object (size 0x508): rows of the 4 x 6 grid, per-player counters and the state delegate. */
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

/* Game state constructor: registers itself in GameStatePtr, six rows per player. */


/* ===== Slice 0x5864-0x8D64 ===== */


/* Source object of the 8 per-entity records (listed by type 1): only the fields the state copies. */
typedef struct M784EntSrc_s {
    /* 0x00 */ u8 pad0[0x34];
    /* 0x34 */ s32 f34;
    /* 0x38 */ s32 f38;
    /* 0x3C */ u8 pad3C[0xC];
    /* 0x48 */ Vec pos;
    /* 0x54 */ u8 pad54[0xC];
    /* 0x60 */ Vec vel;
} M784ENTSRC;

/* State destructor (primary base of the 0x508 byte state object). */


/* Copies the 8 entity source objects into the state's entity records. */


/* fn_1_6664: placeholder marker, replaced below */

/* Refreshes the entity records from the source objects (same copy as fn_1_6408 without the resets). */

/* Bounds-checked vector element access (prints and aborts when out of range). */


/* Message handler of the state object: message 0 resets every row. */


/* ----- Model set (bss_28, 0x670 bytes) ----- */

extern void *__construct_array(void *ptr, void *ctor, void *dtor, u32 count, u32 size);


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


/* State holder release: clears the singleton (same shape as fn_1_1EE4). */

/* Overlay entry: builds the game object and starts the shell. */


/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */

/* Sprite load (no lock). */


/* Release of the model set base: clears the singleton. */


/* Static initializer for the grid layout constants. */

/* ----- Game row setup (fn_1_6664) and the player controller object (fn_1_81EC, 0x88 bytes) ----- */


/* Builds the 4 x 6 grid of rows: shuffles the row ids, jitters the depth once and spawns the emitters. */

struct M784Ctrl_s;
struct M784Player_s;

/* Controller vtable (human 0x2C byte and AI 0x50 byte controllers share the layout). */
typedef struct M784CtrlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct M784Ctrl_s *(*dtor)(struct M784Ctrl_s *ctrl, s16 del);
    /* 0x0C */ void (*msg)(struct M784Ctrl_s *ctrl, M784MSG *msg);
    /* 0x10 */ void (*update)(struct M784Ctrl_s *ctrl, struct M784Player_s *player);
} M784CTRLVTBL;

/* Controller: what the player update reads. The human controller copies the pad each frame; the AI one fills
 * the same fields from its state machine (delegate +0x44). */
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

/* Player controller object (size 0x88): a character model, an input source and a state delegate. */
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
typedef struct M784CtrlHolder_s {
    M784CTRL *ctrl;
} M784CTRLHOLDER;


/* Static initializer: frame counts and the two start positions (x = -140 / 140, z = 400). */


/* Sprite load (no lock). */

/* Spot marker (size 0x2C): a blue shadow quad under an entity; a model record base at +0x10. */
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


/* Spot marker destructor. */

/* Tick: follows the entity (second position), one unit above. */

/* Draw: a flat tinted quad of half-size bss_B8 at the stored position. cam is the camera matrix. */

/* Static initializer for the spot constants (the last one is the quad half-size). */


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
typedef struct M784SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M784SNDVIEW;

/* Value range lo..hi, distance range near..far. */
typedef struct M784Range_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 far;
    /* 0xC */ f32 near;
} M784RANGE;


/* First camera whose bit is set in mask. */


/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */

/* Distance to a position -> an eased value in [lo, hi] (squared falloff between near and far). */

/* Maps a -1..1 screen position to lo..hi, clamped. */


/* Sets the distance range table (data_710). */


/* Sets the view entries of every camera bit in mask. */

/* View layouts by player count / split mode. */

/* Volume of a sound for a position seen by the cameras in mask. */


/* Volume and pan of a sound at a position, written to *vol and *pan. */


/* Pan and volume of a character voice at a position. */


/* Remembers each camera's fov, then blanks and kills the cameras of mask. */

/* Restores the saved fov of the cameras of mask (when they have none) and sets their aspect. */

/* ---- Slice 0xEA10-0x1186C: split-screen layout, sprite cache (std::map), operator new heap, delegate thunks ---- */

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


typedef struct M784Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M784LOOK;


/* Fits a 4:3 box: if the span a..b is too narrow for the height, widens it (returns the stored aspect). */

/* max(0, m - a) */

/* max(0, b - limit) */


/* Moves the span a..b inside m..(total - m): pushes it back by the largest overshoot at either end. */


/* Sets viewport and scissor of the cameras in mask to the box x0..x1, y0..y1 (640x480 screen).
 * An empty or off-screen box hides the cameras instead. Flags data_4D0 / bss_68 select the margin fit
 * and the 4:3 aspect fit. */


/* Calls fn_1_ECC0 for every cell of the (nx+1) x (ny+1) grid cut by the xs / ys split lines. */


typedef struct ZeroV_s {
    s32 v;
} ZEROV;


/* ---- 2D split grid helpers (D6F8 wrapper) ---- */


/* ---- Sprite cache: lazily creates the map ---- */


/* Iterator of the sprite cache (std::map::iterator, by value). */
typedef struct SprIter_s {
    SPRNODE *n;
} SPRITER;


/* Returns the cached sprite for a data number, loading and locking it on first use. */


/* Preloads a list of sprite data numbers. */


/* Loads one bitmap of a cached sprite into a texture map slot (bmp is clamped to the sprite's range). */


/* Key comparator (std::less<int>). */

/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */


/* Child deleters of the tree erase. */


/* Frees a subtree (post order). The caller checks for null. */


#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))
#define SPR_RED(n) ((n)->parent & 1)

/* Allocates a node under `parent`, links it and rebalances. */

/* Red-black insert fixup. */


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

/* ---- Camera look-at helpers (M784LOOK: pos, up, target) ---- */

/* Orbits: pitch around the camera's right axis, then yaw around world Y. */


/* ===== Slice 0x1186C-0x146FC: camera look helpers, camera solver, vector templates (same code as m782DLL) ===== */

/* std::vector<T> layout used by the camera solver: capacity, size, buffer. */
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

/* Camera solver object (0x78): result, view matrix, two vectors. Built by fn_1_124C8. */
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


/* Single target version of fn_1_11FB4. */


/* Builds the solver state for a look and target list; runs the passes when the list is non-empty. */

/* ---- Slice 0x103CC-0x131C8: camera solver passes, vector templates, char motion wrapper ---- */


/* A sphere the camera solver has to keep in view: center and radius. */
typedef struct M784Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M784SPHERE;

/* Screen layout the solver fits into: size, margins (left, right, top, bottom), fov and two bias values. */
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


/* Collects the sphere centers and radii into the solver and moves them into view space. */


/* Nearest depth over all spheres (z minus radius), then the projection factors of the layout. */

/* Bounding box (in view space at the nearest depth) of all spheres. */

/* Scale needed on each axis; the larger one is the solver result (the camera distance). */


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

/* vector<Vec>::clear (Vec has no destructor). */

/* vector<Vec> dtor shape: clear, free the buffer, free the object. */


/* ---- Camera pose / camera motion wrappers ---- */

/* Camera pose: position and orientation quaternion. */
typedef struct M784Pose_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Quaternion q;
} M784POSE;

/* Camera motion object: a model record (s16 handle at +0) with a base object at +4 and a camera motion id. */
typedef struct M784CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} M784CAMMOTION;

/* Char model wrapper: model id, char id, cache of created motions. */
typedef struct M784Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M784VEC motions;
} M784CHAR;

struct M784Vec_s;

/* Sets the look from a pose: up = view Y axis, target = pos minus the view Z axis. */

/* Pose of a look. */

/* Blends two poses (slerp for the orientation, lerp for the position) into a look. */


/* Blends two looks. */


/* Camera motion ctor: loads motion data `dataNum`, binds it to camera `bit`. */


/* Progress of the camera motion (time / length), 0 when there is none. */

/* Releases the model once the motion is done. */


/* Char motion wrapper ctor: base model ctor, then an empty motion cache. */


/* Default char wrapper: no model, no char id, empty motion cache. */

/* ===== Slice 0x146FC-0x16FD0: char motion cache, event hub (same code as m782DLL, shifted by 0x2948) ===== */

/* C++ pointer-to-member-function: this adjustment, vtable offset (-1 = non-virtual), function. */
typedef struct M784Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M784PTMF;

/* A ptmf bound to an object (what a member-function functor stores). */
typedef struct M784Bound_s {
    /* 0x0 */ M784PTMF mfn;
    /* 0xC */ void *obj;
} M784BOUND;

/* Functor node (new'd, 0x14 bytes): calls obj->*mfn(arg). */
typedef struct M784Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M784BOUND bound;
} M784FUNCTOR;

/* One entry of the char motion cache: motion key and the created motion id. */
typedef struct M784MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M784MOTENT;

typedef struct M784KillFn_s {
    /* 0x0 */ void (*fn)(s16, u32);
    /* 0x4 */ s16 id;
} M784KILLFN;

/* Camera look with the bit flags the world class keeps behind it. */
typedef struct M784LookEx_s {
    /* 0x00 */ M784LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} M784LOOKEX;


/* Char motion wrapper dtor: kills every cached motion, closes the data, destroys the cache and base. */


/* Creates the char motion for key and caches it. */

/* Same for a list of keys. */

/* Switches to a motion by key; attr bits 0x40000007 go to the model, the rest (with 0x40000000) to the other. */

/* Blends into the motion for key unless it is already current or being shifted to. */


/* Current motion time, or the shift time minus one frame while blending. */


/* Predicate for the motion cache search: entry key equals the wanted key. */

/* bind2nd(fn, key) as copied around by find_if. */
typedef struct M784Bind_s {
    /* 0x0 */ u8 (*fn)(M784MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M784BIND;


/* Motion id for a key; creates and caches the char motion on first use. */

/* for_each over the motion cache: fn(id, entry->mot). */

/* vector<M784MOTENT>::insert(pos, n, value) from the MSL headers. */

/* vector<M784MOTENT> dtor shape: clear, free the buffer, free the object. */


/* Look holder ctor: flags 0/0/1 and the default look. */


/* Look copy. */

/* World/event class ctor: base, two temporaries, registers itself in bss_80, clears +0x20/+0x24. */


/* Tree-shaped container dtor: erase the root subtree, free the object. */

/* World/event class dtor. */

/* ---- Slice 0x131C8-0x15A50: event hub (map<s32, set<functor *>> plus a delayed event queue) ---- */

/* Listener set node (std::set<M784FUNCTOR *>, 0x10 bytes). */
typedef struct M784FnNode_s {
    /* 0x0 */ struct M784FnNode_s *left;
    /* 0x4 */ struct M784FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M784FUNCTOR *key;
} FNNODE;

/* std::set layout: size, root (also the end() header), begin. The empty comparator byte overlaps begin. */
typedef struct M784FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;

/* map<s32, set>::value_type. */
typedef struct M784EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;

/* Event map node (0x1C bytes). */
typedef struct M784EvNode_s {
    /* 0x0 */ struct M784EvNode_s *left;
    /* 0x4 */ struct M784EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR pair;
} EVNODE;

/* std::map<s32, set> layout: size, root (also end()), comparator byte, begin. */
typedef struct M784EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE *begin;
} EVMAP;

/* An event: key plus two payload words. */
typedef struct M784EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M784EVMSG;

/* A queued event: due time follows the message. */
typedef struct M784QEnt_s {
    /* 0x0 */ M784EVMSG msg;
    /* 0xC */ f32 time;
} M784QENT;

/* The event hub (0x28 bytes, singleton lbl_1_bss_E8). */
typedef struct M784EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M784VEC queue; /* heap of M784QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M784EVHUB;

/* for_each functor: calls fn(element, arg). */
typedef struct M784Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} M784CALLER;

/* Result of set::insert: iterator and "inserted" flag. */
typedef struct M784FnIns_s {
    FNNODE *it;
    u8 ok;
} FNINS;

typedef struct M784EvIns_s {
    EVNODE *it;
    u8 ok;
} EVINS;


/* Signed std::less<s32>. */


/* std::less<T *>. */


/* Event map find: *out = the node holding key, or end() (= &m->root). */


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


/* Post an event: delayed when delay > 0, else fired immediately. */


/* Listener base dtor: unregister from every key. */

/* Register functor f for event key on the hub. */


/* Add functor f to the set for key, creating the set first when the key is new. */


/* ===== Slice 0x16FD0-0x19E7C: event hub containers (same code as m782DLL 0x14688-0x17534, shifted by 0x2948 / 0x29A0) ===== */


/* Copy a level 2 node (children are level 3). */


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


/* vector<M784QENT> dtor shape: clear, free the buffer, free the object. */


/* ===== Slice 0x19BD0-0x1CC44: delayed event queue (priority_queue), listener holder, containers ===== */

/* Delayed event queue: vector<M784QENT> plus the comparator byte (std::priority_queue, min-heap on time). */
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

/* greater<>: the entry due earlier is the top. */

/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMP(t, s)     (t).msg = (s)->msg;     (t).time = (s)->time;

/* make_heap. */

/* push_heap. */

/* pop_heap. */


/* priority_queue ctor from a vector: copy the elements, then make_heap. */

/* pop: pop_heap then drop the last element. */

/* vector<M784QENT> range construction: allocate and copy [first, last). */

/* vector<M784QENT>::insert(pos, n, value) from the MSL headers. */


/* push: append at the end, then push_heap. */

/* adjust_heap (sift down), the comparator is unused. */


/* Print the message and abort (allocation failure). */

/* ---- engine object registry: per type a list of live objects, plus per-type pre/post tick hooks ---- */

/* Circular list node at +0 of every registered object (sentinel heads are bare 8 byte nodes). */
typedef struct M784LNode_s {
    /* 0x0 */ struct M784LNode_s *next;
    /* 0x4 */ struct M784LNode_s *prev;
} LNODE;

/* Base of every engine object (see fn_1_1AE5C): list node, vtable (+8 dtor, +0xC update) and the type key. */
typedef struct M784Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M784OBJ;

typedef struct M784RegPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} REGPAIR;

/* std::map node (0x14 bytes). */
typedef struct M784RegNode_s {
    /* 0x0 */ struct M784RegNode_s *left;
    /* 0x4 */ struct M784RegNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ REGPAIR pair;
} REGNODE;

/* std::map<s32, T>: size, root (+4, also end()), comparator byte, begin. */
typedef struct M784RegMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ REGNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ REGNODE *begin;
} REGMAP;

/* Registry singleton (bss_14, built by fn_1_1AFA4): type -> list head, type -> pre hook, type -> post hook. */
typedef struct M784Reg_s {
    /* 0x00 */ REGMAP types;
    /* 0x10 */ REGMAP pre;
    /* 0x20 */ REGMAP post;
} M784REG;

typedef struct M784RegIns_s {
    REGNODE *it;
    u8 ok;
} REGINS;


/* Base object ctor: list node, vtable (data_1508), type; registers itself under its type. */

/* Base dtor without the vtable store (the callers have already set theirs). */

/* Base object dtor: reset the vtable, unlink from the type list. */

/* Registry ctor: becomes the singleton, builds the three maps. */


/* std::less<s32>. */

/* Registry dtor: delete every object of every type (their dtors unlink them), free the list heads and the maps. */

/* Map dtor (pre/post maps, FAD0 shape). */

/* Add an object to the list of its type; creates the list (and map entry) the first time. */

/* for_each callback: runs the object update (vtable +0xC). */

/* Tick one type: pre hook, update of every object of the type, post hook. */

/* Per-frame engine tick: runs fn_1_1B3FC for every type. */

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


/* Frees a subtree (post order). The caller checks for null. */


/* Frees a subtree (post order). The caller checks for null. */

/* ======== Slice 0x1CC44-0x2063C: registry map nodes, intrusive list + merge sort, Hu3D model wrapper ======== */

#include "string.h"
#define STD_DELETE OpDelete
#define STD_NEW __nw__FUl
#include "REL/std_views.h"


/* map::insert(pair) for the pre hook map (same shape as fn_1_177B0). */


/* Allocates a node under `parent`, links it and rebalances (same as fn_1_1083C). */


/* Erases the node at *it (advances *it to the successor when it is the begin node). */

/* Registry base release: clears the singleton. */

/* ---- intrusive circular list (LNODE) ---- */

/* Circular list is empty (sentinel points at itself). */

/* for_each over a live list: moves each node to a temp list and back, calling fn(node) in between. */


/* Hook object (the sub10 secondary base): Hu3D hook model id at +0, vtable at +4 (+8 dtor, +0xC draw). */
typedef struct M784Hook_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ void **vtbl;
} M784HOOK;

/* Hu3D hook callback: forwards to the owner's virtual draw (vtbl +0xC). */


/* Unlink (and optionally delete). */

/* Unlink and self-link. */

/* Insert n after pos. */

/* Insert n before pos. */

/* Moves every node of `this` before `other`. */

/* Singly linked view of a list node (merge sort works on the next chain). */
typedef struct M784Lsn_s {
    struct M784Lsn_s *next;
} LSN;

typedef u8 (*LSNCMP)(LSN *, LSN *);


/* list::sort(cmp): sort the next chain, then rebuild the prev links. */

/* Splits the chain in half: returns the second half and terminates the first. */


/* ---- Hu3D model wrapper (M784MODELREC: s16 model id at +0, -1 = none) ---- */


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


/* Mersenne twister state: 624 words and the index. */
typedef struct M784MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M784MT;


/* init_genrand. */

/* init_by_array. */

/* genrand_int32. */

/* genrand_int31: the tempered word >> 1. */

/* genrand_real variants (float / double results from one or two tempered words). */


/* ===== Slice 0x1EE4C-0x20F84: char object / pad wrappers, s16 vector, rand wrappers ===== */

/* Char object: GwPlayerConf slot at +0, then the char motion wrapper. */
typedef struct M784CharObj_s {
    /* 0x0 */ s32 slot;
    /* 0x4 */ M784CHAR ch;
} M784CHROBJ;

/* std::vector<s16> layout. */
typedef struct M784S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M784S16VEC;

extern void *memmove(void *dst, const void *src, u32 n);
extern void *memcpy(void *dst, const void *src, u32 n);


#define CHROBJ ((M784CHROBJ *)p)


/* Rumble request (type 0..2) for player *p, only when rumble is enabled. */

/* True when every human player's pad is connected and has rumble. */

/* Vector buffer owners (same shapes as fn_1_131C / 13B0 / 14D0). */


/* Pad readers for the char object's pad (padNo -1 = COM / no pad -> 0). */


/* vector<s16>(n, value). */

/* MSL vector<s16>::insert helpers. */


/* vector<s16>::insert(pos, n, value). */

/* Game RNG wrappers around the shared Mersenne twister instance bss_A0. */


/* Random integer in 0..n-1 (0 when n == 0). */


/* Random float in [a, b). */

/* ===== hand written types ===== */
/* ===== m735 specific types ===== */

/* One of the 4 player records of the game state (state + 0x34 + i * 0x34). */
typedef struct M735Player_s {
    /* 0x00 */ MGPLAYER *mgPlayer;
    /* 0x04 */ Vec pos;
    /* 0x10 */ s32 playerNo; /* GwPlayer index */
    /* 0x14 */ s32 team; /* 0..3; 0-1 and 2-3 are the two sides */
    /* 0x18 */ s32 side; /* 0 or 1: the pair the player belongs to */
    /* 0x1C */ s32 charNo;
    /* 0x20 */ s32 active;
    /* 0x24 */ s32 spot; /* index into the state's spot flags, -1 when none */
    /* 0x28 */ s32 idle;
    /* 0x2C */ s32 idleMax;
    /* 0x30 */ u8 winner;
    /* 0x31 */ u8 unk31[3];
} M735PLAYER; /* size 0x34 */

/* One of the 4 spot slots of the game state (state + 0x2EC + i * 0x20). */
typedef struct M735SpotSlot_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec dir;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ f32 radius;
} M735SPOTSLOT;

/* Game state singleton (bss_14); only the fields used by the sequencer are named. */
typedef struct M735State_s {
    /* 0x000 */ u8 unk0[0x34];
    /* 0x034 */ M735PLAYER player[4];
    /* 0x104 */ u8 unk104[4];
    /* 0x108 */ s32 winCount; /* number of winners found; 2 selects the first jingle */
    /* 0x10C */ s32 unk10C;
    /* 0x110 */ s32 spotSide[16]; /* which side owns each spot (copy of the spots object's table) */
    /* 0x150 */ s32 unk150;
    /* 0x154 */ s32 phase; /* the sequence waits for 4 */
    /* 0x158 */ u8 spotUsed[16];
    /* 0x168 */ u8 unk168;
    /* 0x169 */ u8 decided;
    /* 0x16A */ u8 unk16A[0x2EC - 0x16A];
    /* 0x2EC */ M735SPOTSLOT spot[4];
    /* 0x36C */ s32 startTimer;
    /* 0x370 */ u8 itemList[0xC];
    /* 0x37C */ s32 score[2]; /* per side */
} M735STATE;

/* Derived game object (size 0x378): shell at +0, thread at +0x30, event broadcaster at +0x368. */
typedef struct M735Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30];
    /* 0x368 */ void *broadcasterVtbl;
    /* 0x36C */ u8 broadcasterFlag;
    /* 0x36D */ u8 timerActive; /* start delay running */
    /* 0x36E */ u8 pad36E[2];
    /* 0x370 */ s32 timer; /* frames left of the start delay */
    /* 0x374 */ u8 *data; /* 0x38 byte holder object */
} M735GAME;

/* Node of the global destructor chain (static objects register themselves here). */
typedef struct M735DtorNode_s {
    /* 0x00 */ struct M735DtorNode_s *next;
    /* 0x04 */ void *dtor;
    /* 0x08 */ void *object;
} M735DTORNODE;

/* Entry of a motion list: data number and the created joint motion. */
typedef struct M735MotEntry_s {
    /* 0x0 */ s32 dataNum;
    /* 0x4 */ s16 motion;
    /* 0x6 */ s16 pad;
} M735MOTENTRY;

typedef struct ScoreBox_s SCOREBOX; /* defined in scorebox.c */

/* ===== generated prototypes ===== */
void fn_1_570(M784MARK *thisP);
void fn_1_5C4(u8 *thisP);
void fn_1_1799C(u8 *o, Vec *dir, f32 speed);
void fn_1_17BCC(u8 *o, MGPLAYER *player);
void *fn_1_658();
void *fn_1_65C();
void *fn_1_BE4();
void *fn_1_C9C();
void *fn_1_135C();
ANIMDATA *fn_1_18E4(s32 dataNum);
void fn_1_1928(s32 n);
GAMESHELL *fn_1_1C3C(GAMESHELL *thisP, s16 del);
void *fn_1_2908();
u8 **fn_1_2AF8(u8 **thisP, s16 del);
f32 SecToFramesF32(f32 sec);
f64 SecToFramesF(f64 sec);
s32 SecToFrames(s32 sec);
void fn_1_30FC(...);
void fn_1_3104(...);
void fn_1_310C(...);
void fn_1_3114(...);
ANIMDATA *fn_1_311C(s32 dataNum);
void *fn_1_3624(M784VEC *v, s16 del);
void *fn_1_3684(M784VEC *v, s16 del);
M784TRAIL *fn_1_45DC(M784TRAIL *thisP, s16 del);
void *fn_1_4680();
void fn_1_4684(M784SPOT *thisP, Mtx cam);
void *fn_1_4AB4();
M784MARK *fn_1_4AB8(M784MARK *thisP, s16 del);
void fn_1_552C(...);
void fn_1_5534(...);
void fn_1_553C(...);
void fn_1_5544(M784VEC *v, Vec *pos, u32 n, Vec *val);
void fn_1_5B38(M784VEC *v);
M784VEC *fn_1_5B94(M784VEC *vec, s16 del);
M784INTVEC *fn_1_6420(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_64B4(M784INTVEC *thisP, s16 del);
void *fn_1_68B8();
void *fn_1_6A8C();
void *fn_1_6A90();
void *fn_1_6A94();
M784INTVEC *fn_1_6B20(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_6BB4(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_6C40(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_6CD4(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_6D60(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_6DF4(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_7514(M784INTVEC *thisP, s16 del);
s32 *fn_1_7598(M784INTVEC *thisP, u32 idx);
void VecInsert(M784INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val);
GAMESHELL *fn_1_79C8(GAMESHELL *thisP, s16 del);
void *fn_1_9614();
void fn_1_A02C(void);
ANIMDATA *fn_1_A0AC(s32 dataNum);
M784INTVEC *fn_1_A54C(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_A5E0(M784INTVEC *thisP, s16 del);
M784STATEOBJ *fn_1_A66C(M784STATEOBJ *thisP, s16 del);
void *fn_1_A7AC();
void *fn_1_A7B0();
void *fn_1_A7B4();
GAMESHELL *fn_1_A858(GAMESHELL *thisP, s16 del);
void fn_1_ADB0(...);
void fn_1_ADB8(...);
M784MARK *fn_1_B10C(M784MARK *thisP, s16 del);
void fn_1_B280(M784MARK *thisP);
void *fn_1_B2A8();
void fn_1_B2AC(u8 *thisP);
void *fn_1_B834();
void fn_1_BD34(...);
void fn_1_BD3C(...);
void fn_1_BD44(...);
void fn_1_BD4C(...);
u8 *fn_1_C2DC(u8 *thisP, s16 del);
void fn_1_C7E4(u8 *thisP, M784MSG *msg);
M784INTVEC *fn_1_E690(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_E724(M784INTVEC *thisP, s16 del);
M784CTRLHOLDER *fn_1_E7B0(M784CTRLHOLDER *thisP, s16 del);
M784INTVEC *fn_1_E82C(M784INTVEC *thisP, s16 del);
void fn_1_E928(M784S16VEC *v, u16 *pos, u32 n, u16 *val);
void *fn_1_ECD8();
void fn_1_ECDC(...);
void fn_1_ECE4(...);
ANIMDATA *fn_1_F668(s32 dataNum);
void *fn_1_F988();
void *fn_1_F9F8();
void *fn_1_F9FC();
void *fn_1_FA00();
void *fn_1_FA04();
void fn_1_FF38(...);
void fn_1_FF40(...);
ANIMDATA *fn_1_FF48(s32 dataNum);
void *fn_1_10118();
void *fn_1_1011C();
u8 Timer_DoneCheck(M784TIMER *timer);
void fn_1_10200(u8 *thisP, M784MSG *msg);
void *fn_1_10784();
GAMESHELL *fn_1_10894(GAMESHELL *thisP, s16 del);
GAMESHELL *fn_1_108F0(GAMESHELL *thisP, s16 del);
void *fn_1_1094C(void *obj, s16 del);
void *fn_1_109B8(M784VEC *v, s16 del);
void *fn_1_10A10();
M784CTRLHOLDER *fn_1_10A14(M784CTRLHOLDER *thisP, s16 del);
void fn_1_10ABC(M784CHROBJ *o, s32 slot);
void fn_1_10FC0(...);
void fn_1_10FC8(...);
void fn_1_10FD0(...);
void fn_1_10FD8(...);
HU3D_CAMERA *fn_1_12E54(u16 mask);
M784SNDVIEW *fn_1_12EB8(u16 mask);
f32 fn_1_12F1C(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view);
s32 fn_1_13070(f32 dist);
s16 fn_1_13164(f32 *x, s32 *range);
s32 fn_1_13254(s32 id);
void fn_1_1327C(s32 id);
void fn_1_132A4(s32 a, s32 b, f32 c, f32 d);
void *fn_1_132D0();
void fn_1_132D4(u16 a, s32 b, s32 c, f32 d);
void fn_1_13334(s32 n);
s32 fn_1_1375C(u16 mask, Vec *pos);
s16 fn_1_138E0(u16 mask, Vec *pos);
void fn_1_13B78(u16 mask, Vec *pos, s32 *vol, s32 *pan);
void fn_1_13F58(u16 mask, s32 id, Vec *pos);
void fn_1_14218(u16 mask, s32 id, Vec *pos, u16 delay);
void fn_1_144E0(u16 a, s32 b, Vec *pos);
void fn_1_148D8(u16 mask, s32 id, Vec *pos, u16 delay);
s16 fn_1_14CD8(u16 mask, s32 id, Vec *pos);
void fn_1_14FA8(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_15268(u16 mask, s32 id, Vec *pos);
void fn_1_15408(u16 mask, s32 charNo, Vec *pos);
void fn_1_155A0(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_159EC(s32 id, s16 pitch);
void fn_1_15A24(void);
SPRCACHE *fn_1_15AA4(SPRCACHE *m, s16 del);
void fn_1_15B28(void);
ANIMDATA *fn_1_15BC4(s32 id);
void fn_1_15C84(void);
void fn_1_15D04(void);
void fn_1_15DA0(s32 *ids, s32 count);
ANIMDATA *fn_1_15E90(s32 id);
void fn_1_15F6C(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
SPRCACHE *fn_1_160B4(SPRCACHE *m, s16 del);
SPRPAIR *fn_1_16130(SPRCACHE *m, s32 *key);
SPRNODE *fn_1_16258(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_16364(SPRCACHE *m, SPRNODE *n);
void *fn_1_167C4(SPRCACHE *m);
void *fn_1_167CC();
void fn_1_167D0(SPRCACHE *m, u8 *cmp, u8 *cmp2);
SPRNODE *fn_1_16810(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void fn_1_16978(SPRNODE *x, SPRNODE *root);
void fn_1_16DB8(SPRNODE *x, SPRNODE **root);
void fn_1_16E80(SPRNODE *x, SPRNODE **root);
GAMESHELL *fn_1_16F48(GAMESHELL *thisP, s16 del);
void *fn_1_16FA4();
void *fn_1_16FA8();
void fn_1_16FAC(void *alloc, void *p, s32 n);
void *fn_1_16FD4();
void *fn_1_16FD8(s32 size);
void fn_1_1705C(void);
s32 fn_1_171B0(M784DELEGATE *m);

u8 fn_1_171E0(M784DELEGATE *a, M784DELEGATE *b);
void fn_1_1721C(...);
void fn_1_17250(...);
#pragma cplusplus on
/* A bound member function call `(obj->*fn)()`. */
class M735PtmfObj {};
typedef void (M735PtmfObj::*M735PTMFN0)();
typedef void (M735PtmfObj::*M735PTMFN)(void *);
#pragma cplusplus reset
void __ptmf_scall(...);
void fn_1_172AC(...);
M784DELEGATE *fn_1_172D4(s32 adj, M784DELEGATE *src, M784DELEGATE *dst);
/* OpNew is the module's `operator new(unsigned long)`: it carries the mangled name so C++ `new` expressions call it. */
#define OpNew __nw__FUl
void *OpNew(u32 size);
void *OpNewArr(u32 size);
void OpDelete(void *obj);
void OpDeleteArr(void *obj);
void *fn_1_174C0(OPHEAP *h, HEAPBLK *blk, s32 size);
OPHEAP *fn_1_17554(void *mem, s32 size);
void fn_1_175A4(OPHEAP *h, void *p);
void fn_1_17688(OPHEAP *h, HEAPBLK *blk);
void fn_1_176CC(OPHEAP *h, void *base, s32 size);
void *fn_1_17744(OPHEAP *h, u32 n);
HEAPBLK *fn_1_177AC(OPHEAP *h, s32 size);
void fn_1_17DF0(M784LOOK *look, f32 pitch, f32 yaw);
void fn_1_17EB4(M784LOOK *look, f32 pitch);
void fn_1_1810C(M784LOOK *look, f32 roll);
void fn_1_18178(M784LOOK *look);
void fn_1_181D4(M784LOOK *look, Vec *x, Vec *y, Vec *z);
void fn_1_1827C(M784LOOK *look, Mtx m);
void fn_1_182D0(M784LOOK *look, Vec *v);
void fn_1_18338(M784LOOK *look, Vec *d);
void fn_1_1838C(void *p);
void fn_1_18420(M784LOOK *look, Vec *pos);
void fn_1_1848C(M784LOOK *look, Vec *a, Vec *b, f32 t);
void fn_1_18544(M784CAMENT *e, u16 bit);
void fn_1_18584(M784CAMENT *e, u16 bit);
void fn_1_185C4(M784LOOK *look);
f32 fn_1_185FC(M784LOOK *look, void *b, M784VEC *list);
M784SOLVE *fn_1_186C8(M784SOLVE *s, s16 del);
M784INTVEC *fn_1_18794(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_18828(M784INTVEC *thisP, s16 del);
f32 fn_1_188B4(M784LOOK *look, void *b, void *target);
M784INTVEC *fn_1_189F0(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_18A84(M784INTVEC *thisP, s16 del);
void fn_1_18B10(M784SOLVE *s, M784LOOK *look, void *b, M784VEC *arr);
s32 fn_1_18BA0(M784SOLVE *s, M784LOOK *look, M784VEC *arr);
void fn_1_18D68(M784SOLVE *s, void *b);
void fn_1_18F08(M784SOLVE *s);
void fn_1_191E0(M784SOLVE *s);
void fn_1_192B4(M784SOLVE *s, void *b);
void fn_1_195C4(M784SOLVE *s, M784LOOK *look);
void fn_1_1968C(M784VPORT *v);
void fn_1_19720(M784VPORT *v, u16 bit);
void fn_1_19798(M784VPORT *v, u16 bit);
void fn_1_197F0(M784VEC *v, u32 n, s32 *valp);
void fn_1_198E8(M784VEC *v, u32 n);
void fn_1_19A1C(M784VEC *v, u32 n);
void fn_1_19C40(struct M784Look_s *look, struct M784Pose_s *pose);
void fn_1_19CE0(M784LOOK *look, M784POSE *pose);
void fn_1_19D44(M784LOOK *out, M784POSE *a, M784POSE *b, f32 t);
void fn_1_19E54(M784LOOK *out, M784LOOK *a, M784LOOK *b, f32 t);
M784CAMMOTION *fn_1_19FC4(M784CAMMOTION *thisP, s32 dataNum, u16 bit);
M784CAMMOTION *fn_1_1A05C(M784CAMMOTION *thisP, s16 del);
void fn_1_1A0EC(M784CAMMOTION *thisP, u16 bit);
void fn_1_1A178(M784CAMMOTION *thisP, u16 bit);
void fn_1_1A1D4(M784CAMMOTION *thisP);
s32 fn_1_1A228(M784CAMMOTION *thisP);
f32 fn_1_1A25C(M784CAMMOTION *thisP);
void fn_1_1A2D4(M784CAMMOTION *thisP);
void fn_1_1A334(...);
void fn_1_1A33C(...);
M784MODELREC *fn_1_1A344(M784MODELREC *thisP, s16 del);
M784CHAR *fn_1_1A39C(M784CHAR *c, s32 id, s32 arg);
void *fn_1_1A428(M784VEC *v, s16 del);
void *fn_1_1A488(M784VEC *v, s16 del);
M784MODELREC *fn_1_1A4E0(M784MODELREC *r, s16 del);
M784CHAR *fn_1_1A540(M784CHAR *c);
M784CHAR *fn_1_1A598(M784CHAR *c, s16 del);
void fn_1_1A6AC(M784CHAR *c, s16 del, s32 id);
void fn_1_1A6F0(M784CHAR *c, u32 key);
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

void fn_1_1A780(CHAR *c, u32 *keys, s32 n);
void fn_1_1A838(M784CHAR *c, u32 key, u32 attr);
void fn_1_1A908(void *chr, s32 id, f32 a, f32 b, s32 flags);
void fn_1_1A9F8(M784CHAR *c, u32 key, u16 attr);
void fn_1_1AA34(M784CHAR *c, f32 time);
f32 fn_1_1AA70(M784CHAR *c);
f32 fn_1_1AADC(M784CHAR *c);
u8 fn_1_1AB10(M784CHAR *c);
s32 fn_1_1AB54(M784CHAR *c);
void fn_1_1AB90(M784CHAR *c, u32 key);
void fn_1_1ABE4(M784CHAR *c);
void fn_1_1AC2C(M784CHAR *c);
u32 fn_1_1AC74(M784MOTENT *e, u32 key);
s16 fn_1_1AC88(struct M784Char_s *c, u32 key);
void fn_1_1AE1C(M784MOTENT *first, M784MOTENT *last, M784KILLFN *fn);
typedef struct M735Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M735VEC;

struct M735Vec_s;

typedef struct M737MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M735MOTENT;


void fn_1_1AE94(M784VEC *v, M784MOTENT *pos, u32 n, M784MOTENT *val);
struct M784Vec_s *fn_1_1B4CC(struct M784Vec_s *v, s16 del);
void fn_1_1B558(M784VEC *v);
void *fn_1_1B5B4();
void *fn_1_1B5B8();
void *fn_1_1B5BC(void *obj);
void *fn_1_1B620();
void fn_1_1B624(M784LOOK *dst, M784LOOK *src);
typedef struct M737EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M735EVMSG;

typedef struct M737QEnt_s {
    /* 0x0 */ M735EVMSG msg;
    /* 0xC */ f32 time;
} M735QENT;

typedef struct M737EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M735VEC queue; /* heap of M735QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M735EVHUB;

typedef struct M737PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M735QENT *data;
    /* 0xC */ u8 cmp;
} M735PQ;


M784EVHUB *fn_1_1B684(M784EVHUB *p);
void *fn_1_1B73C(void *p, s16 del);
void *fn_1_1B7A4(M784VEC *v, s16 del);
void *fn_1_1B804(M784VEC *v, s16 del);
SPRCACHE *fn_1_1B85C(SPRCACHE *m, s16 del);
u8 *fn_1_1B8E0(u8 *p, s16 del);
void fn_1_1B9AC(EVMAP *m, s32 key, M784FUNCTOR *f);
EVPAIR *fn_1_1BB58(EVPAIR *p, s16 del);
EVPAIR *fn_1_1BBEC(EVPAIR *p, s16 del);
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

void fn_1_1BC80(EVMAP *m, M737FUNCTOR *f);
void *fn_1_1BD10(void *obj);
void *fn_1_1BDE4(void *obj, s16 del);
void EngineUpdateA(void);
void fn_1_1BFB8(M784EVHUB *hub, M784EVMSG *msg);
s32 fn_1_1C180(M784FUNCTOR *f, void *arg);
void fn_1_1C1C0(M784EVMSG *msg, f32 delay);
void fn_1_1C43C(void *obj);
void *fn_1_1C458(void *obj, s16 del);
void fn_1_1C544(void *obj, s32 arg);
void fn_1_1C598(s32 a, s32 b, s32 *c, f32 delay);
void SeqLog(s32 a, s32 b, f32 c);
SPRCACHE *fn_1_1CB14(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_1CB90(SPRCACHE *m, s16 del);
u8 fn_1_1CC0C(FNSET *s, M784FUNCTOR **key);
SPRNODE *fn_1_1CCA8(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_1CDB4(void *itp);
void fn_1_1CE6C(struct M784EvMap_s *m, struct M784EvNode_s *n);
void *fn_1_1D634(SPRCACHE *m);
void *fn_1_1D63C();
void *fn_1_1D640(SPRCACHE *m);
void *fn_1_1D648();
EVINS *fn_1_1D64C(EVINS *out, EVMAP *m, EVPAIR *pair);
void fn_1_1D7A0(SPRCACHE *m, u8 *cmp, u8 *cmp2);
void fn_1_1D7E0(SPRCACHE *m, SPRNODE *n);
FNINS *fn_1_1DC40(FNINS *out, FNSET *s, M784FUNCTOR **key);
FNSET *fn_1_1DD7C(FNSET *dst, FNSET *src);
void fn_1_1DE80(FNSET *s, u8 *a, u8 *b);
FNNODE **fn_1_1DEC0(FNNODE **out, FNSET *s, M784FUNCTOR **key);
EVNODE *fn_1_1DFA8(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
FNNODE *fn_1_1E0E8(FNSET *s, FNNODE *parent, u8 left, u8 upd, M784FUNCTOR **key);
FNNODE *fn_1_1E234(FNSET *dst, FNNODE *src);
void fn_1_1E924(u32 *p, u8 red);
void fn_1_1E950(FNNODE *n, u8 red);
u8 fn_1_1E97C(FNNODE *n);
void fn_1_1E9AC(u32 *p, u32 v);
void fn_1_1E9C0(FNSET *s, FNNODE **it);
void fn_1_1EAFC(FNNODE *z, FNNODE *root);
EVPAIR *fn_1_1F8DC(EVPAIR *out, s32 key, FNSET *set);
SPRCACHE *fn_1_1F934(SPRCACHE *m, s16 del);
GAMESHELL *fn_1_1F9B8(GAMESHELL *thisP, s16 del);
void *fn_1_1FA14(void **thisP, s16 del);
f32 fn_1_1FA6C(f32 x);
void *fn_1_1FA84();
void *fn_1_1FA88();
void *fn_1_1FA8C();
void *fn_1_1FA90();
void *fn_1_1FA94();
void fn_1_1FA98(void *alloc, void *p, s32 n);
void *fn_1_1FAC0();
void fn_1_1FAC4(void *alloc, void *p, s32 n);
void fn_1_1FAEC(void *alloc, void *elem);
void fn_1_1FB18(void *alloc, void *dst, void *src);
EVPAIR *fn_1_1FB6C(EVPAIR *dst, EVPAIR *src);
FNSET *fn_1_1FBB8(FNSET *dst, FNSET *src);
void fn_1_1FBF4(void *alloc, s32 *dst, s32 *src);
void *fn_1_1FC28(void *alloc, u32 n, void *hint);
struct M784Vec_s *fn_1_1FC8C(struct M784Vec_s *v, s16 del);
void fn_1_1FD18(M784VEC *v);
void fn_1_1FD74(M784VEC *q, M784QENT *first, M784QENT *last, u8 *a);
void fn_1_1FEF4(M784VEC *q, M784QENT *pos, u32 n, M784QENT *val);
void fn_1_205F8(M784VEC *q);
void fn_1_2067C(M735VEC *q, M735QENT *ent);
void * fn_1_20710(M784PQ *v, u8 *volatile cmp, M784PQ *src);
void fn_1_207F4(M784QENT *first, M784QENT *last, u8 *cmp);
void fn_1_2091C(M784QENT *first, M784QENT *last, u8 *cmp);
void fn_1_20A40(M784QENT *first, M784QENT *last, u8 *cmp);
void fn_1_20BC8(M784QENT *first, s32 len, s32 hole, M784QENT *val, u8 *cmp);
void *fn_1_20CB4(s32 size, void *p);
void fn_1_20CBC(char *msg);
void *fn_1_20CF8(void *obj, s32 type);
void *fn_1_20D7C(M784VEC *v, s16 del);
void *fn_1_20DD4(void *obj, s16 del);
void *fn_1_20E40(void *obj);
SPRCACHE *fn_1_20ECC(SPRCACHE *m, s16 del);
void *fn_1_20F50(void *obj, s16 del);
typedef struct TreePair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} TREEPAIR;

typedef struct SprNode_s_781 SPRNODE_781;

struct SprNode_s_781 {
    /* 0x00 */ SPRNODE_781 *left;
    /* 0x04 */ SPRNODE_781 *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ TREEPAIR pair;
};

typedef struct SprCache_s_781 {
    /* 0x00 */ s32 size;
    /* 0x04 */ SPRNODE_781 *root;
    /* 0x08 */ u8 cmp;
    /* 0x0C */ SPRNODE_781 *begin;
} SPRCACHE_781;

typedef struct M782ObjVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ void *(*dtor)(void *obj, s16 del);
    /* 0xC */ void (*vf3)(void *obj);
} M782OBJVTBL;

typedef struct M782Obj_s {
    /* 0x00 */ LNODE link;
    /* 0x08 */ M782OBJVTBL *vtbl;
    /* 0x0C */ s32 key;
} M782OBJ;

typedef struct M782Reg_s {
    /* 0x00 */ REGMAP objs;
    /* 0x10 */ REGMAP pre;
    /* 0x20 */ REGMAP post;
} M782REG;

void fn_1_2117C(M782REG *reg, M782OBJ *obj);
void fn_1_21264(void *obj);
void fn_1_21298(M784REG *reg, REGPAIR *pair);
void EngineUpdateB(void);
void fn_1_215B4(s32 key, void (*fn)(void));
void fn_1_216BC(s32 key, void (*fn)(void));
LNODE *fn_1_217C4(s32 key);
s32 fn_1_21850(s32 key);
void fn_1_21944(s32 type, M784INTVEC *out);
SPRCACHE *fn_1_21A74(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_21AF0(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_21B74(SPRCACHE *m, s16 del);
SPRNODE *fn_1_21BF0(SPRNODE **out, SPRCACHE *m, s32 *key);
SPRPAIR *fn_1_21CFC(SPRCACHE *m, s32 *key);
u8 fn_1_21E24(REGMAP *m, s32 *key);
SPRNODE *fn_1_21F68(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_22074(SPRCACHE *m, SPRNODE *n);
void *fn_1_224D4(SPRCACHE *m);
void *fn_1_224DC();
EVINS *fn_1_224E0(EVINS *out, EVMAP *m, EVPAIR *pair);
void fn_1_22634(SPRCACHE *m, u8 *cmp, u8 *cmp2);
void fn_1_22674(SPRCACHE *m, SPRNODE *n);
void *fn_1_22AD4(SPRCACHE *m);
void *fn_1_22ADC();
EVINS *fn_1_22AE0(EVINS *out, EVMAP *m, EVPAIR *pair);
void fn_1_22C34(SPRCACHE *m, u8 *cmp, u8 *cmp2);
SPRNODE *fn_1_22C74(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
SPRNODE *fn_1_22DDC(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void fn_1_22F44(REGMAP *m, REGNODE **it);
GAMESHELL *fn_1_23080(GAMESHELL *thisP, s16 del);
void fn_1_230DC(LNODE *list, void (*fn)(void *obj));
void *fn_1_231CC(M784VEC *v, s16 del);
void *fn_1_23224();
void *fn_1_23228();
void *fn_1_2322C();
void *fn_1_23230();
void fn_1_23234(void *alloc, void *p, s32 n);
void *fn_1_2325C();
void fn_1_23260(void *alloc, void *p, s32 n);
void *fn_1_23288();
void *fn_1_2328C(struct M784Hook_s *obj);
void *fn_1_232E0(struct M784Hook_s *obj, s16 del);
void fn_1_23354(HU3D_MODEL *model, Mtx *mtx);
SPRCACHE *fn_1_23B48(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_23F84(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_24000(SPRCACHE *m, s16 del);
SPRNODE *fn_1_2407C(SPRNODE **out, SPRCACHE *m, s32 *key);
SPRNODE *fn_1_24188(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_24294(SPRCACHE *m, SPRNODE *n);
void *fn_1_246F4(SPRCACHE *m);
void *fn_1_246FC();
EVINS *fn_1_24700(EVINS *out, EVMAP *m, EVPAIR *pair);
void fn_1_24854(SPRCACHE *m, u8 *cmp, u8 *cmp2);
void fn_1_24894(SPRCACHE *m, SPRNODE *n);
void *fn_1_24CF4(SPRCACHE *m);
void *fn_1_24CFC();
EVINS *fn_1_24D00(EVINS *out, EVMAP *m, EVPAIR *pair);
void fn_1_24E54(SPRCACHE *m, u8 *cmp, u8 *cmp2);
SPRNODE *fn_1_24E94(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
SPRNODE *fn_1_24FFC(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
GAMESHELL *fn_1_25164(GAMESHELL *thisP, s16 del);
void *fn_1_25258();
void *fn_1_2525C();
void *fn_1_25260();
void *fn_1_25264();
void fn_1_25268(void *alloc, void *p, s32 n);
void *fn_1_25290();
void fn_1_25294(void *alloc, void *p, s32 n);
void *fn_1_252BC();
void fn_1_252C0(LNODE *node);
void *fn_1_252CC(LNODE *node, s16 del);
void fn_1_25330(LNODE *n);
void fn_1_25354(LNODE *n, LNODE *pos);
void fn_1_25384(LNODE *obj, LNODE *head);
void fn_1_253B4(LNODE *thisP, LNODE *other);
void fn_1_2543C(LNODE *thisP, LSNCMP cmp);
LSN *fn_1_254F4(LSNCMP cmp, LSN *head);
LSN *fn_1_25B9C(LSN *a);
LSN *fn_1_25BF0(LSNCMP cmp, LSN *a, LSN *b);
s32 fn_1_25EF8(void);
void *fn_1_25F60(M784VEC *v, s16 del);
GAMESHELL *GameShell_ctor(GAMESHELL *thisP);
GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del);
void GameShell_Start(GAMESHELL *shell, s16 objMax, s32 prio);
void GameShell_StartActor(GAMESHELL *shell);
void fn_1_26230(void);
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
void *fn_1_26950();
void GameShell_FadeOutWait(void *thread);
void GameShell_FadeInWait(void *thread);
GAMESHELL *fn_1_26A14(GAMESHELL *thisP, s16 del);
void fn_1_26A70(void);
void *fn_1_26AF0();
void fn_1_26AF4(M784MODELREC *thisP);
M784MODELREC *fn_1_26B70(M784MODELREC *thisP, void *data);
M784MODELREC *fn_1_26C0C(M784MODELREC *rec, s32 id);
void fn_1_26C50(M784MODELREC *thisP, s32 dataNum);
void *fn_1_26CF0(M784MODELREC *thisP, void *fn);
s32 fn_1_26D8C(s32 n);
M784MODELREC *fn_1_26DF8(M784MODELREC *c, s32 id, s32 arg);
M784MODELREC *fn_1_26F0C(M784MODELREC *rec, M784MODELREC *src);
M784MODELREC *fn_1_26FBC(M784MODELREC *thisP, M784MODELREC *src);

s16 fn_1_27070(M784MODELREC *rec, s16 id);
void fn_1_270B8(M784MODELREC *rec, s32 flags);
void fn_1_270F0(M784MODELREC *rec, s32 flags);
u32 fn_1_27128(M784MODELREC *thisP);
void fn_1_2715C(M784MODELREC *thisP, f32 *src);
void fn_1_271D8(M784MODELREC *rec, Vec *pos);
Vec *fn_1_27220(M784MODELREC *thisP, Vec *v);
void fn_1_27268(M784MODELREC *chr, Vec *rot);
Vec *fn_1_272B0(M784MODELREC *thisP, Vec *v);
void fn_1_272F8(M784MODELREC *thisP, f32 y);
f32 fn_1_27348(M784MODELREC *thisP);
void fn_1_27384(M784MODELREC *rec, Vec *v);
void fn_1_273CC(M784MODELREC *thisP, f32 s);
void fn_1_27414(M784MODELREC *thisP, f32 lvl);
void fn_1_2744C(struct M784ModelRec_s *obj, s16 n);
void fn_1_27484(struct M784ModelRec_s *obj, u16 bit);
u8 fn_1_274BC(M784MODELREC *thisP, u16 bit);
void fn_1_27508(M784MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color);
void fn_1_27570(M784MODELREC *rec, u8 n);
void fn_1_275B4(M784MODELREC *thisP, Vec *v);
void fn_1_275F8(M784MODELREC *thisP, void *p);
Mtx *fn_1_27618(M784MODELREC *thisP);
void fn_1_27638(M784MODELREC *thisP, Mtx src);
void fn_1_276A0(M784MODELREC *thisP, char *objName, Mtx mtx);
M784NODE *fn_1_276E4(M784MODELREC *rec, const char *name);
typedef struct M737IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M735INTVEC;

typedef struct M737ModelRec_s {
    /* 0x00 */ s16 model;
} M735MODELREC;

void fn_1_27730(M735MODELREC *thisP, M735VEC *out);
void fn_1_277DC(M784MODELREC *thisP, M784VEC *out, char *name);
M784INTVEC *fn_1_27874(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_27908(M784INTVEC *thisP, s16 del);
void fn_1_27994(M784MODELREC *thisP, M784VEC *out, M784VEC *names);
void fn_1_27B10(M784MODELREC *chr);
void fn_1_27B40(M784MODELREC *thisP, char *objName);
void fn_1_27BA4(M784MODELREC *thisP, char *objName);
void fn_1_27C08(M784MODELREC *thisP);
void fn_1_27C38(M784MODELREC *rec);
void fn_1_27C68(M784MODELREC *thisP, char *objName);
void fn_1_27CA0(M784MODELREC *thisP);
void fn_1_27CD0(M784MODELREC *thisP, char *objName);
void fn_1_27D34(M784MODELREC *thisP, char *objName);
void fn_1_27D94(M784MODELREC *thisP, char *objName);
void fn_1_27DF4(M784MODELREC *thisP, char *objName);
void fn_1_27E88(M784MODELREC *thisP, char *objName);
Vec *fn_1_27F1C(M784MODELREC *chr, char *hook, Vec *out);
void fn_1_27F6C(M784MODELREC *thisP, f32 t);
void fn_1_27FA4(M784MODELREC *thisP, f32 t);
void fn_1_27FDC(M784MODELREC *thisP, f32 t);
void fn_1_28014(M784MODELREC *thisP, f32 start, f32 end);
f32 fn_1_2808C(M784MODELREC *obj);
f32 fn_1_28110(M784MODELREC *thisP);
f32 fn_1_28144(M784MODELREC *thisP);
f32 fn_1_28178(M784MODELREC *obj);
f32 fn_1_281AC(M784MODELREC *thisP);
f32 fn_1_281E0(M784MODELREC *thisP);
void fn_1_28214(M784MODELREC *obj, f32 v, u8 n);
void fn_1_2831C(M784MODELREC *thisP, f32 speed, u8 inFrames);
u8 fn_1_283BC(struct M784ModelRec_s *obj);
s32 fn_1_28424(M784MODELREC *thisP);
u8 fn_1_2854C(M784MODELREC *thisP);
void fn_1_28590(M784MODELREC *thisP);
void fn_1_285C0(M784MODELREC *thisP);
void fn_1_285F0(M784MODELREC *thisP, char *objName, u32 attr);
void fn_1_28630(M784MODELREC *thisP, char *objName, s16 hookModel);
void fn_1_28670(M784MODELREC *thisP);
void fn_1_286A0(M784MODELREC *thisP, char *objName, s16 dst);
void fn_1_286F4(void);
void fn_1_28708(void);
void **fn_1_2871C(M784VEC *v, void **it);
void *fn_1_28818(M784VEC *v, s16 del);
void *fn_1_28878(M784VEC *v, s16 del);
void fn_1_28E78(M784CHAR *c, u32 key, u16 attr);
u32 fn_1_28EF8(M784MOTENT *e, u32 key);
typedef struct M737Char_s {
    /* 0x00 */ M735MODELREC m;
    /* 0x04 */ M735VEC motions;
} M735CHAR;

typedef struct M735MotModel_s M735MOTMODEL;

typedef struct M708Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M708VEC;

struct M708Vec_s;

typedef struct M708MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M708MOTENT;

struct M735MotModel_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ M708VEC motions; /* M708MOTENT[] */
    /* 0x10 */ s32 chr; /* character index (sound base) */
    /* 0x14 */ u8 flag14 : 1;
    u8 flag14b : 1;
    u8 f14c : 6;
    /* 0x15 */ u8 pad15[3];
    /* 0x18 */ s32 timer;
};

typedef struct M708Bind_s {
    /* 0x0 */ u8 (*fn)(M708MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M735BIND;

s16 fn_1_28F0C(M735MOTMODEL *c, u32 volatile key);


/* Model with a motion cache (vector<M784MOTENT>): the model id at +0, the cache at +4. */

/* find_if predicate bound to its key */
typedef struct M735MotBind_s {
    /* 0x0 */ u8 (*fn)(M784MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M735MOTBIND;


extern f32 lbl_1_rodata_1068;
void fn_1_29088(M784VEC *v, M784MOTENT *pos, u32 n, M784MOTENT *val);
struct M784Vec_s *fn_1_296C0(struct M784Vec_s *v, s16 del);
void fn_1_2974C(M784VEC *v);
void fn_1_297A8(M784MT *r, u32 seed);
void fn_1_2981C(M784MT *r, u32 *key, u32 len);
u32 fn_1_299E0(M784MT *r);
u32 fn_1_29B6C(M784MT *r);
f32 fn_1_29D04(M784MT *r);
f32 fn_1_29EC8(M784MT *r);
f32 fn_1_2A08C(M784MT *r);
f64 fn_1_2A260(M784MT *r);
f32 fn_1_2A5D8(M784MT *r);
void RandSeed(u32 seed);
s32 fn_1_2A7D8(void);
s32 RandMod(s32 n);
s32 fn_1_2A85C(void);
f32 fn_1_2A884(f32 range);
f32 fn_1_2A8BC(f32 lo, f32 hi);
void fn_1_2A90C(void);
void ThreadBaseNop(void);
s32 ThreadYield(void *thread, s32 arg);
extern GAMESHELL *lbl_1_bss_14;
/* The game state singleton getter. */
static inline void *M735StateInstance(void)
{
    return lbl_1_bss_14;
}
static inline u8 *M735StateGet(void)
{
    return (u8 *)M735StateInstance();
}
extern GAMESHELL *lbl_1_bss_14C;
/* The camera layer holder singleton getter. */
static inline void *M735LayerHolderInstance(void)
{
    return lbl_1_bss_14C;
}
static inline u8 *M735LayerHolderGet(void)
{
    return (u8 *)M735LayerHolderInstance();
}
extern SPRCACHE *lbl_1_bss_178;
extern M784REG *lbl_1_bss_18;
extern OPHEAP *lbl_1_bss_180;
extern void *lbl_1_bss_190;
extern s32 lbl_1_bss_1B4;
extern s32 lbl_1_bss_1B8;
extern s32 lbl_1_bss_1BC;
extern void *lbl_1_bss_1C;
extern s32 lbl_1_bss_1C0;
extern u8 lbl_1_bss_1C4;
extern u8 lbl_1_bss_1C5;
extern u8 lbl_1_bss_1C8;
extern u8 lbl_1_bss_1C9;
extern M784MT lbl_1_bss_1D0;
extern M784STATE *lbl_1_bss_34;
extern GAMESHELL *lbl_1_bss_38;
extern GAMESHELL *lbl_1_bss_3C;
extern GAMESHELL *lbl_1_bss_40;
extern GAMESHELL *lbl_1_bss_68;
extern f32 lbl_1_bss_88;
extern s32 lbl_1_bss_C8;
extern s32 lbl_1_bss_CC;
extern s32 lbl_1_bss_D0;
extern M784RANGE lbl_1_data_1098;
extern char lbl_1_data_10A8[];
extern char lbl_1_data_10C3[];
extern char lbl_1_data_10E0[];
extern char lbl_1_data_10EC[];
extern char lbl_1_data_10F4[];
extern char lbl_1_data_1108[];
extern char lbl_1_data_111D[];
extern char lbl_1_data_1154[];
extern char lbl_1_data_1178[];
extern char *lbl_1_data_1A04[];
extern char lbl_1_data_1D14[];
extern char lbl_1_data_1D3C[];
extern char lbl_1_data_1D59[];
extern char lbl_1_data_1D78[];
extern void *lbl_1_data_1DB0;
extern u8 lbl_1_data_1DC0;
extern u8 lbl_1_data_1DD0;
extern u8 lbl_1_data_1DD1;
extern u8 lbl_1_data_1DD2;
extern u8 lbl_1_data_1DD3;
extern char lbl_1_data_1DD4[];
extern char lbl_1_data_1DE9[];
extern char lbl_1_data_1E03[];
extern char lbl_1_data_1E1E[];
extern u8 lbl_1_data_1E40[];
extern M784DELEGATE lbl_1_data_1E50;
extern u8 lbl_1_data_1E5C;
extern u8 lbl_1_data_1E5D;
extern u8 lbl_1_data_1E5E;
extern u8 lbl_1_data_1E5F;
extern char lbl_1_data_1E7D[];
extern char lbl_1_data_1E97[];
extern void *lbl_1_data_1EB8[];
extern u8 lbl_1_data_1EC8;
extern u8 lbl_1_data_1EC9;
extern u8 lbl_1_data_1ECA;
extern u8 lbl_1_data_1ECB;
extern char lbl_1_data_1ECC[];
extern char lbl_1_data_1EE6[];
extern GAMESHELLVTBL lbl_1_data_1F08;
extern char lbl_1_data_1F70[];
extern char lbl_1_data_1F8D[];
extern u8 lbl_1_data_4E8[];
extern u8 lbl_1_data_50C[];
extern char lbl_1_data_550[];
extern char lbl_1_data_56D[];
extern u8 lbl_1_data_9B4[];
extern u8 lbl_1_data_AB0[];
extern char lbl_1_data_D22[];
extern char lbl_1_data_D3F[];
extern u8 lbl_1_data_F90[];
extern M784SNDVIEW lbl_1_data_FD8[16];
extern u32 lbl_1_rodata_10A8[2];
extern s32 lbl_1_rodata_6A0;
extern s32 lbl_1_rodata_CA0;
extern f32 lbl_1_rodata_D90;
extern f32 lbl_1_rodata_D94;
extern f32 lbl_1_rodata_D98;
extern f32 lbl_1_rodata_DDC;
extern f32 lbl_1_rodata_DE0;
extern f32 lbl_1_rodata_DE4;
extern f64 lbl_1_rodata_DE8;
extern f32 lbl_1_rodata_DF0;
extern f32 lbl_1_rodata_DF4;
extern f32 lbl_1_rodata_DF8;
extern f32 lbl_1_rodata_DFC;
extern f32 lbl_1_rodata_E00;
extern f32 lbl_1_rodata_E04;
extern f32 lbl_1_rodata_E08;
extern f32 lbl_1_rodata_E4C;
extern f32 lbl_1_rodata_E50;
extern f32 lbl_1_rodata_E54;
extern f32 lbl_1_rodata_E98;
extern f32 lbl_1_rodata_F10;
extern f64 lbl_1_rodata_F18;
extern f64 lbl_1_rodata_F38;
/* ===== hand written prototypes ===== */
extern s32 lbl_1_bss_50;
extern u8 lbl_1_data_184[];
extern u8 lbl_1_data_358[];
extern u8 *fn_1_A0F0(u8 *obj);
struct M735Spots_s;
struct M735Spots_s *fn_1_ADC0(struct M735Spots_s *thisP);
extern u8 *fn_1_BE04(u8 *obj, s32 slot, s32 *arg);
u8 *fn_1_102F0(u8 *thisP);
extern u8 *fn_1_F7A8(u8 *obj);
void *fn_1_7A24(u8 *thisP, s32 slot);
void *fn_1_5D14(u8 *thisP);
extern void fn_1_1B8C(void *data);
extern u8 lbl_1_data_170[];
extern u8 lbl_1_data_E2C[];
extern u8 lbl_1_data_F2C[];
extern f32 lbl_1_bss_0;
extern f32 lbl_1_bss_100;
extern f32 lbl_1_bss_10;
extern f32 lbl_1_bss_138;
extern f32 lbl_1_bss_13C;
extern f32 lbl_1_bss_140;
extern f32 lbl_1_bss_144;
extern f32 lbl_1_bss_148;
extern f32 lbl_1_bss_150;
extern f32 lbl_1_bss_154;
extern f32 lbl_1_bss_158;
extern f32 lbl_1_bss_15C;
extern f32 lbl_1_bss_160;
extern f32 lbl_1_bss_4;
extern f32 lbl_1_bss_8;
extern f32 lbl_1_bss_90;
extern f32 lbl_1_bss_94;
extern f32 lbl_1_bss_98;
extern f32 lbl_1_bss_9C;
extern f32 lbl_1_bss_A0;
extern f32 lbl_1_bss_C;
extern f32 lbl_1_bss_D8;
extern f32 lbl_1_bss_DC;
extern f32 lbl_1_bss_E0;
extern f32 lbl_1_bss_E4;
extern f32 lbl_1_bss_E8;
extern f32 lbl_1_bss_F0;
extern f32 lbl_1_bss_F4;
extern f32 lbl_1_bss_F8;
extern f32 lbl_1_bss_FC;
extern f32 lbl_1_data_0[48];
extern f32 lbl_1_data_588[48];
extern f32 lbl_1_data_8E8[48];
extern f32 lbl_1_data_D60[48];
extern f32 lbl_1_data_E60[48];
extern f32 lbl_1_bss_20;
extern f32 lbl_1_bss_24;
extern f32 lbl_1_bss_28;
extern f32 lbl_1_bss_2C;
extern f32 lbl_1_bss_30;
extern f32 lbl_1_bss_70;
extern f32 lbl_1_bss_74;
extern f32 lbl_1_bss_78;
extern f32 lbl_1_bss_7C;
extern f32 lbl_1_bss_80;
extern f32 lbl_1_bss_84;
extern f32 lbl_1_bss_88;
extern f32 lbl_1_bss_A8;
extern f32 lbl_1_bss_AC;
extern f32 lbl_1_bss_B0;
extern f32 lbl_1_bss_B4;
extern f32 lbl_1_bss_B8;
extern f32 lbl_1_bss_BC;
extern f32 lbl_1_bss_C0;
extern f32 lbl_1_data_198[48];
extern f32 lbl_1_data_258[16];
extern f32 lbl_1_data_398[48];
extern f32 lbl_1_data_6C0[48];
extern f32 lbl_1_data_7B0[12];
extern f32 lbl_1_data_7E0[12];
extern f32 lbl_1_data_810[12];
extern f32 lbl_1_bss_54;
extern f32 lbl_1_bss_58;
extern f32 lbl_1_bss_5C;
extern f32 lbl_1_bss_60;
extern f32 lbl_1_bss_64;
extern f32 lbl_1_data_298[48];
extern s32 lbl_1_bss_48;
extern s32 lbl_1_bss_4C;
extern f32 lbl_1_bss_108;
extern f32 lbl_1_bss_10C;
extern f32 lbl_1_bss_110;
extern f32 lbl_1_bss_114;
extern f32 lbl_1_bss_118;
extern s32 lbl_1_bss_11C;
extern s32 lbl_1_bss_120;
extern s32 lbl_1_bss_124;
extern f32 lbl_1_bss_130;
extern f32 lbl_1_data_AE8[54];
extern s32 lbl_1_rodata_978[2];
extern f32 lbl_1_rodata_980;
extern u8 lbl_1_data_C44[];
extern s32 lbl_1_rodata_984[4];
extern u8 lbl_1_data_C50[];
extern u8 lbl_1_data_C5C[];
extern u8 lbl_1_data_C8C[];
extern f32 lbl_1_rodata_9A0;
extern f32 lbl_1_rodata_954;
extern f32 lbl_1_rodata_898[];
extern f32 lbl_1_rodata_994;
extern u8 lbl_1_data_C68[];
extern u8 lbl_1_data_C98[];
extern f32 lbl_1_rodata_99C;
extern f32 lbl_1_rodata_9A4;
extern f32 lbl_1_data_BC0[12];
extern f32 lbl_1_data_BF0[12];
extern M735DTORNODE *lbl_1_bss_188;
SPRCACHE * fn_1_23BCC(SPRCACHE *m, s16 del);

extern u8 lbl_1_data_13C[];
extern u8 lbl_1_data_8C4[];
extern f32 lbl_1_bss_C0;
extern u8 lbl_1_data_D04[];
extern void fn_1_D490(u8 *thisP);
void fn_1_40D0(u8 *thisP, M784MSG *msg);
u8 *fn_1_3788(u8 *thisP, s16 del);
void fn_1_7E54(u8 *thisP, M784MSG *msg);
extern u8 lbl_1_data_858[];
extern u8 lbl_1_data_864[];
extern u8 lbl_1_rodata_5CC[];
extern f32 lbl_1_rodata_5D8;
extern f32 lbl_1_rodata_5DC;
extern f32 lbl_1_rodata_578;
extern f32 lbl_1_rodata_5FC;
extern u8 lbl_1_data_87C[];
extern u8 lbl_1_data_888[];
extern u8 lbl_1_data_894[];
extern u8 lbl_1_rodata_600[];
extern f32 lbl_1_rodata_604;
extern f64 lbl_1_rodata_5A0;
extern f32 lbl_1_rodata_608;
extern f32 lbl_1_rodata_820;
extern u8 lbl_1_data_8A0[];
extern u8 lbl_1_data_8AC[];
extern u8 lbl_1_data_124[];
extern u8 lbl_1_data_130[];
extern u8 lbl_1_data_148[];
extern u8 lbl_1_data_C80[];
extern u8 lbl_1_data_494[];
extern u8 lbl_1_data_F68[];
extern u8 lbl_1_data_F90[];
extern u8 lbl_1_data_F44[];
extern char lbl_1_data_FA8[0x15];
extern char lbl_1_data_FBD[0x1B];
extern void __destroy_arr(void *arr, void *dtor, u32 size, u32 count);
extern u8 lbl_1_data_470[];
extern u8 lbl_1_data_C74[];
extern u8 lbl_1_bss_1A0[];
extern u8 lbl_1_bss_1AC[];
extern s32 lbl_1_bss_1B4;
void fn_1_23700(s16 layer);
extern void fn_1_23700(s16 layer);
void fn_1_234B4(SPRCACHE *holder, s32 cam, s32 layer, void *rec);
extern void fn_1_23870(u8 *map);
extern void fn_1_23954(u8 *map, s32 mask);
extern void fn_1_23A58(u8 *m);

/* list node links */
typedef struct M735Link_s {
    /* 0x0 */ struct M735Link_s *prev;
    /* 0x4 */ struct M735Link_s *next;
} M735LINK;

/* list iterator (by-value struct) */
typedef struct M735Lit_s {
    /* 0x0 */ u8 *node;
} M735LIT;

/* list<void *> of the camera layer registry: count, then the sentinel node */
typedef struct M735RecNode_s {
    /* 0x0 */ struct M735RecNode_s *prev;
    /* 0x4 */ struct M735RecNode_s *next;
    /* 0x8 */ void *val;
} M735RECNODE;

typedef struct M735RecHead_s {
    /* 0x0 */ struct M735RecHead_s *prev;
    /* 0x4 */ struct M735RecHead_s *next;
} M735RECHEAD;

typedef struct M735RecList_s {
    /* 0x0 */ s32 count;
    /* 0x4 */ M735RECHEAD head;
} M735RECLIST;

/* path walker (fn_1_11538 gets the walker at the caller's this + 0x28) */
typedef struct M735Walk_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ u8 unk0C[0xC];
    /* 0x18 */ f32 step;
    /* 0x1C */ f32 heading;
    /* 0x20 */ M735RECLIST path;
} M735WALK;

extern s32 fn_1_23DDC(M735RECNODE **volatile out, M735RECLIST *list, M735RECNODE **volatile pos, void **val);
extern s32 fn_1_ECEC(M735RECNODE **volatile out, M735RECLIST *list, M735RECNODE **volatile pos, void **val);
void fn_1_E31C(u8 *thisP);
extern u8 lbl_1_bss_16A;
extern u8 lbl_1_bss_169;
extern void fn_1_11BAC(u8 **out, u8 *list, u8 *elem);
extern u8 lbl_1_bss_198;
extern u8 lbl_1_bss_134;
extern u8 lbl_1_data_8B8[];
extern f32 lbl_1_bss_10C;
extern f32 lbl_1_data_780[12];
extern u8 lbl_1_data_118[];
extern u8 lbl_1_data_CB0[];
extern f32 lbl_1_bss_BC;
u8 *fn_1_370(u8 *thisP, u8 *owner, s32 a, s32 dif);
extern u8 lbl_1_rodata_468[];
extern void fn_1_1234C(s32 *first, s32 *last);
extern u8 lbl_1_data_4A0[];
extern u8 lbl_1_data_4B8[];
void fn_1_28B28(M735CHAR *c, u32 key, s32 attr);
void fn_1_28C1C(M735CHAR *c, u32 key, f32 a, f32 b, u32 flags);


extern void fn_1_28DA8(M735CHAR *c, u32 key, u32 attr);
extern u8 lbl_1_data_F38[];
extern u8 lbl_1_data_E38[];
extern f32 lbl_1_data_9D8[48];
extern Vec lbl_1_rodata_9D8;
extern u8 lbl_1_data_AA4[];
extern u8 lbl_1_bss_168;
extern s32 fn_1_2A800(s32 n);
void fn_1_11868(u8 *list, u8 **pos, u8 *first, u8 *last, u8 *flag);
extern SCOREBOX *ScoreBox_Ctor(SCOREBOX *box, s32 w, s32 h);
extern SCOREBOX *ScoreBox_Dtor(SCOREBOX *box, s16 del);

static void M784_BlendLook(M784LOOK *out, M784POSE *a, M784POSE *b, f32 t);
void fn_1_598(u8 *thisP);
u8 *fn_1_12F8(u8 *thisP, s16 del);
u8 *fn_1_1938(u8 *thisP, s16 del);
void fn_1_199C(void *data);
void fn_1_19E0(void *data);
void fn_1_1A4C(void *data);
void fn_1_1ABC(void *data);
void fn_1_1B28(void *data);
M735GAME *fn_1_229C(M735GAME *thisP);
M735GAME *fn_1_23D8(M735GAME *thisP, s16 del);
void fn_1_24C0(M735GAME *game);
void fn_1_2560(M735GAME *game);
void fn_1_25F0(M735GAME *game);
u8 fn_1_2894(M735GAME *game);
void fn_1_290C(M735GAME *game, s32 *msg);
void fn_1_29D4(M735GAME *game);
u8 *fn_1_1360(u8 *thisP, s16 del);
void fn_1_4460(u8 *thisP);
void fn_1_4B38(u8 *thisP, f32 dt, f64 scale);
f32 fn_1_4D9C(u8 *thisP, f32 dt);
void fn_1_61D8(u8 *thisP);
s32 fn_1_6A48(u8 *state, s32 index);
void fn_1_6FE4(u8 *thisP);
void fn_1_7F2C(u8 *thisP, Vec *v);
void fn_1_9040(u8 *thisP);
void fn_1_A764(u8 *thisP);
void fn_1_A80C(u8 *unused, u8 *obj);
void fn_1_B6B8(u8 *src);
struct M735Spots_s;
void fn_1_B724(struct M735Spots_s *thisP, s32 i);
s32 fn_1_C4E8(u8 *thisP, s32 *msg);
void fn_1_C770(u8 *thisP, s32 dataNum);
void fn_1_D3D8(u8 *thisP);
void fn_1_D418(u8 *thisP);
u8 *fn_1_E614(u8 *thisP, s16 del);
void fn_1_F940(u8 *thisP);
void fn_1_F98C(u8 *thisP);
/* object owning a Hu3D model id at +0x40 (fn_1_FA08 kills it) */
typedef struct M735ModelOwner_s {
    /* 0x00 */ u8 unk00[0x40];
    /* 0x40 */ s32 model;
} M735MODELOWNER;
void fn_1_FA08(M735MODELOWNER *thisP);
void fn_1_10788(u8 *thisP);
void fn_1_13D8(void);
void fn_1_7018(void);
void fn_1_A8B4(void);
void fn_1_B838(void);
void fn_1_FA3C(void);
void fn_1_10AC4(void);
void fn_1_4FF0(void);
void fn_1_9618(void);
void fn_1_1C98(void);
void fn_1_2BAC(void);
void fn_1_EEF8(void);
f32 fn_1_11290(u8 *thisP);
#pragma cplusplus on
extern "C" bool fn_1_11298(M735WALK *self); /* C++ bool: returned without a u8 mask */
#pragma cplusplus reset
void fn_1_17128(void *object, void *dtor, M735DTORNODE *node);
void fn_1_17150(void);
typedef struct FRange_s {
    /* 0x0 */ f32 min;
    /* 0x4 */ f32 max;
    /* 0x8 */ f32 len;
    /* 0xC */ f32 val;
} FRANGE;

typedef struct AngleObj_s {
    /* 0x00 */ u16 id;
    /* 0x04 */ FRANGE range;
    /* 0x14 */ f32 f14;
    /* 0x18 */ f32 f18;
    /* 0x1C */ u32 btnDown;
    /* 0x20 */ u32 btn;
} ANGLEOBJ;


u8 *fn_1_17804(u8 *thisP, u16 id, f32 start);
void fn_1_178E4(u8 *thisP, f32 angle);
void fn_1_17D68(u8 *thisP);
void fn_1_17DB4(u8 *thisP, f32 v);
void fn_1_23398(void);
void fn_1_233DC(void);
void fn_1_23F50(u8 *thisP);
void fn_1_10FC(u8 *thisP);
typedef struct M753ListNode_s {
    /* 0x0 */ struct M753ListNode_s *prev;
    /* 0x4 */ struct M753ListNode_s *next;
} M753LISTNODE;

typedef struct M753List_s {
    /* 0x0 */ s32 count;
    /* 0x4 */ M753LISTNODE head;
} M753LIST;

void * fn_1_5F00(M753LIST *thisP, s16 del);
u8 *fn_1_5F98(u8 *thisP, s16 del);
u8 *fn_1_6A98(u8 *thisP, s16 del);
typedef struct M702ListNode_s {
    /* 0x0 */ struct M702ListNode_s *prev;
    /* 0x4 */ struct M702ListNode_s *next;
} M735LISTNODE;

typedef struct M702List_s {
    /* 0x0 */ s32 count;
    /* 0x4 */ M735LISTNODE head;
} M735LIST;

struct M735Part_s;

struct M735PartNode_s;

typedef struct M735Part_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec vel;
    /* 0x18 */ f32 scale;
} M735PART;

typedef struct M735PartNode_s {
    /* 0x00 */ struct M735PartNode_s *prev;
    /* 0x04 */ struct M735PartNode_s *next;
    /* 0x08 */ M735PART part;
} M735PARTNODE;

typedef M735LIST M735PARTLIST;

void fn_1_6F5C(M735PARTNODE **out, M735PARTLIST *list, M735PARTNODE **it);
u8 *fn_1_7CCC(u8 *thisP, s16 del);
void fn_1_0(u8 *thisP);
/* Controller owner (player object): only the fields the controllers read. */
typedef struct M735CtrlOwner_s {
    /* 0x00 */ u8 unk0[0x18];
    /* 0x18 */ s32 idx;
    /* 0x1C */ s32 level;
} M735CTRLOWNER;
u8 *fn_1_70(u8 *thisP, M735CTRLOWNER *owner);
void fn_1_922C(u8 *thisP);
void fn_1_C5F4(u8 *thisP);
void fn_1_CA54(u8 *thisP);
typedef struct S16Vec_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ u32 size;
    /* 0x8 */ s16 *data;
} S16VEC;

s16 * fn_1_E8B0(S16VEC *v, u32 idx);
struct M735ScoreObj_s;
void fn_1_107CC(struct M735ScoreObj_s *thisP);
void fn_1_10A90(void *p);
u8 *fn_1_10FE0(u8 *thisP);
void * fn_1_1107C(M753LIST *thisP, s16 del);
u8 *fn_1_11114(u8 *thisP, s16 del);
u8 *fn_1_111A4(u8 *thisP, Vec *pos, f32 size);
void fn_1_11234(M735WALK *thisP, f32 x);
void ObjectSetup(void);
void fn_1_18D4(...);
void fn_1_18DC(...);
void fn_1_551C(...);
void fn_1_5524(...);
void fn_1_9FC4(...);
void fn_1_9FCC(...);
f32 fn_1_4B94(u8 *thisP, f32 v);
u8 *fn_1_4C38(u8 *thisP, f32 a, f32 b, f32 start);
typedef struct M726Wrap_s {
    /* 0x0 */ f32 min;
    /* 0x4 */ f32 max;
    /* 0x8 */ f32 len;
    /* 0xC */ f32 val;
} M726WRAP;

f32 fn_1_4DD8(M726WRAP *w, f32 a, f32 b);
u8 *fn_1_1264(u8 *thisP, s16 del);
void fn_1_CA0(u8 *thisP, s32 *msg);
void fn_1_D098(u8 *thisP);
void fn_1_3D40(u8 *thisP);
u8 *fn_1_10058(u8 *thisP, s16 del);
u8 *fn_1_10688(u8 *thisP, s16 del);
u8 *fn_1_36DC(u8 *thisP, s16 del);
void fn_1_3978(u8 *thisP);
/* Player object fields the state handlers touch. */
typedef struct M735PlayerObj_s {
    /* 0x00 */ u8 unk0[0x84];
    /* 0x84 */ s32 timer;
    /* 0x88 */ u8 unk88[0x14];
    /* 0x9C */ M784DELEGATE state;
} M735PLAYEROBJ;
void fn_1_CFF0(M735PLAYEROBJ *thisP);
void fn_1_1794C(u8 *thisP, u32 bits);
void fn_1_1795C(u8 *thisP, u32 bits);
void fn_1_1796C(u8 *thisP);
void fn_1_1797C(u8 *thisP);
void fn_1_1798C(u8 *thisP);
void fn_1_1073C(u8 *thisP);
void fn_1_11A74(u8 *thisP, u8 *first, u8 *last);
void fn_1_11B78(u8 *thisP, u8 *owner);
u8 *fn_1_287AC(u8 *thisP, s32 pad);
u8 *fn_1_288D0(u8 *thisP, u8 *src);
typedef struct ModelRec_s {
    /* 0x0 */ s16 model;
} MODELREC;

s32 fn_1_28EB4(MODELREC *volatile thisP);
void fn_1_25F08(void);
void fn_1_25DC0(void);
void fn_1_28D30(M735CHAR *c, u32 key);
u8 *fn_1_23C78(u8 *thisP, s16 del);
typedef struct M702BufOwner_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ void *buf;
} M735BUFOWNER;

M735BUFOWNER * fn_1_251C0(M735BUFOWNER *thisP, s16 del);
void fn_1_25C9C(s32 slot);
u8 fn_1_25D34(void);
u8 *fn_1_23670(u8 *thisP, s16 del);
void fn_1_23418(s32 slot, s32 cam, s32 a, s32 b);
u8 *fn_1_2893C(u8 *thisP, s16 del);
void fn_1_289C8(M735CHAR *c, u32 key);
void fn_1_28A64(M735CHAR *c, const u32 *keys, s32 n);
void fn_1_8F94(u8 *thisP);
void fn_1_B78C(struct M735Spots_s *thisP, s32 i, s32 flag);
u8 fn_1_BD54(f32 *a, f32 *b);
u8 fn_1_E020(u8 *thisP);
void fn_1_BE8(u8 *thisP);
struct M735ComCtrl_s;
void fn_1_119C(struct M735ComCtrl_s *thisP);
void fn_1_760(u8 *thisP);
/* COM pad controller (0xA8 bytes, fn_1_370): fields the slot pickers read. */
typedef struct M735ComCtrl_s {
    /* 0x00 */ u8 unk0[0x5C];
    /* 0x5C */ s32 slot;
    /* 0x60 */ u8 unk60[0xC];
    /* 0x6C */ s32 dif;
} M735COMCTRL;
s32 fn_1_D6C(M735COMCTRL *thisP);
void fn_1_DB58(u8 *thisP);
void fn_1_D978(u8 *thisP);
void fn_1_90B4(u8 *thisP);
void fn_1_B1CC(u8 *thisP);
void *fn_1_C41C(u8 *owner, s32 slot);
void fn_1_6540(u8 *state);
void fn_1_67B8(u8 *thisP);
void fn_1_68BC(u8 *thisP);
void fn_1_6970(u8 *thisP);
void fn_1_11F48(s32 *keys, s32 n);
void fn_1_12DB4(s32 *first, s32 *last);
void fn_1_3DEC(u8 *thisP);
/* The runner object (fn_1_3DEC family): a motion model at +0x10 and the state delegate at +0x84. */
typedef struct M735Runner_s {
    /* 0x00 */ u8 unk0[0x10];
    /* 0x10 */ u8 model[0x18];
    /* 0x28 */ Vec pos;
    /* 0x34 */ u8 unk34[0x34];
    /* 0x68 */ f32 radius;
    /* 0x6C */ u8 unk6C[0x18];
    /* 0x84 */ M784DELEGATE cb;
} M735RUNNER;
void fn_1_400C(M735RUNNER *thisP);
M735BUFOWNER * fn_1_EE60(M735BUFOWNER *thisP, s16 del);
M735BUFOWNER * fn_1_11EB0(M735BUFOWNER *thisP, s16 del);
u8 *fn_1_117E0(u8 *thisP, s16 del);
u8 **fn_1_5C38(u8 **out, u8 *list, u8 **first, u8 **last);
u8 **fn_1_6E80(u8 **out, u8 *list, u8 **first, u8 **last);
u8 **fn_1_23D00(u8 **out, u8 *list, u8 **first, u8 **last);
f32 fn_1_4C30(u8 *thisP);
u8 *fn_1_17898(u8 *thisP, s16 del);
void fn_1_11A40(u8 *thisP);
f32 fn_1_11D30(f32 x);
u8 *fn_1_23AF4(u8 *thisP);
/* object holding a model record pointer at +0x20 (fn_1_A7B8) */
typedef struct M735RecOwner_s {
    /* 0x00 */ u8 unk00[0x20];
    /* 0x20 */ M784MODELREC *model;
} M735RECOWNER;
void fn_1_A7B8(M735RECOWNER *thisP, M784MSG *msg);
void fn_1_10840(u8 *thisP, s32 *msg);
void fn_1_121B4(s32 *out);
struct M735WalkerView_s;
u8 fn_1_E0C8(struct M735WalkerView_s *thisP);
u8 *fn_1_F8BC(u8 *thisP, s16 del);
void fn_1_B624(struct M735Spots_s *thisP, s32 *msg);
void fn_1_C55C(u8 *thisP);
void fn_1_11338(void *thisP, void *src);
void fn_1_11D70(M784VEC *v, u32 n, Vec *val);
#pragma cplusplus on
extern "C" bool fn_1_11538(void *self);
#pragma cplusplus reset
u8 **fn_1_119B8(u8 **out, u8 *list, u8 **it);
u8 *fn_1_FF8C(u8 *thisP);
void fn_1_10120(u8 *thisP);
void fn_1_11AE4(s32 *count, u8 **pos, u8 *src);

/* ===== functions ===== */
/* static VecAllocMax */
static u32 VecAllocMax(void)
{
    return M784_VEC_MAX;
}

/* static VecMaxSize2 */
static u32 VecMaxSize2(M784INTVEC *vec)
{
    return VecAllocMax();
}

/* static VecMaxSize */
static u32 VecMaxSize(M784INTVEC *vec)
{
    return VecMaxSize2(vec);
}

/* static VecCapacity */
static u32 VecCapacity(M784INTVEC *vec)
{
    return vec->unk0;
}

/* static VecEnd */
static s32 *VecEnd(M784INTVEC *vec)
{
    s32 **p = &vec->data;

    return *p + vec->count;
}

/* static VecCopyBackward */
static s32 *VecCopyBackward(s32 *first, s32 *last, s32 *result)
{
    while (last > first) {
        last--;
        result--;
        *result = *last;
    }
    return result;
}

/* static VecFill */
static void VecFill(s32 *dst, s32 n, s32 *val)
{
    while (n != 0) {
        *dst = *val;
        dst++;
        n--;
    }
}

/* static VecBegin2 */
static inline s32 *VecBegin2(M784INTVEC *v)
{
    return v->data;
}

/* static VecEnd2 */
static inline s32 *VecEnd2(M784INTVEC *v)
{
    return v->data + v->count;
}

/* static SprRoot */
static SPRNODE **SprRoot(SPRCACHE *m)
{
    return &m->root;
}

/* static SprDeref */
static SPRPAIR *SprDeref(SPRITER *it)
{
    return &it->n->pair;
}

/* static SprLess */
static u8 SprLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}

/* static SprParentOf */
static SPRNODE *SprParentOf(SPRNODE *n)
{
    return (SPRNODE *)(n->parent & ~1);
}

/* static SprIsRed */
static u8 SprIsRed(SPRNODE *n)
{
    return (n->parent & 1) != 0;
}

/* static M784_Min1 */
static f32 M784_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}

/* static M784_Min2 */
static f32 M784_Min2(f32 a, f32 b)
{
    return M784_Min1(a, b);
}

/* static M784_Max1 */
static f32 M784_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}

/* static M784_Max2 */
static f32 M784_Max2(f32 a, f32 b)
{
    return M784_Max1(a, b);
}

/* static M784_Clamp01 */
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

/* static M784_VecDtor */
static Vec *M784_VecDtor(Vec *x)
{
    return x;
}

/* static M784_MotDtor */
static M784MOTENT *M784_MotDtor(M784MOTENT *x)
{
    return x;
}

/* static EvRoot */
static EVNODE **EvRoot(EVMAP *m)
{
    return &m->root;
}

/* static FnRoot */
static FNNODE **FnRoot(FNSET *s)
{
    return &s->root;
}

/* static EvLess */
static u8 EvLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}

/* static EvLessR */
static u8 EvLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}

/* static FnLess */
static u8 FnLess(u8 *self, u32 a, u32 b)
{
    return a < b;
}

/* static FnLessR */
static u8 FnLessR(u8 *self, M784FUNCTOR **a, M784FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}

/* static M784_QEntDtor */
static M784QENT *M784_QEntDtor(M784QENT *x)
{
    return x;
}

/* static QEntGt */
static u8 QEntGt(M784QENT *a, M784QENT *b)
{
    u32 r = a->time > b->time;

    return r;
}

/* static RegRoot */
static REGNODE **RegRoot(REGMAP *m)
{
    return &m->root;
}

/* static RegLess */
static u8 RegLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}

/* static RegLessR */
static u8 RegLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}

/* static RegLessR2 */
static u8 RegLessR2(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}

/* static LnEmpty */
static u8 LnEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
}

/* static M784Vec_End2 */
static void **M784Vec_End2(M784VEC *v)
{
    void ***pd = (void ***)&v->data;

    return *pd + v->count;
}

/* static M784_ChrIsCom */
static s32 M784_ChrIsCom(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}

/* static M784_ChrPad */
static s32 M784_ChrPad(void *p)
{
    s32 pad;

    if ((u8)M784_ChrIsCom(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}

/* static S16V_AllocMax */
static u32 S16V_AllocMax(void)
{
    return 0x7FFFFFFF;
}

/* static S16V_MaxSize2 */
static u32 S16V_MaxSize2(M784S16VEC *v)
{
    return S16V_AllocMax();
}

/* static S16V_MaxSize */
static u32 S16V_MaxSize(M784S16VEC *v)
{
    return S16V_MaxSize2(v);
}

/* static S16V_Capacity */
static u32 S16V_Capacity(M784S16VEC *v)
{
    return v->unk0;
}

/* static S16V_End */
static u16 *S16V_End(M784S16VEC *v)
{
    u16 **p = &v->data;

    return *p + v->count;
}

/* static S16V_Begin */
static u16 *S16V_Begin(M784S16VEC *v)
{
    u16 **p = &v->data;

    return *p;
}

/* static M784_BlendLook */
#pragma dont_inline off
static void M784_BlendLook(M784LOOK *out, M784POSE *a, M784POSE *b, f32 t)
{
    Vec s1;
    Vec s2;
    Vec p;
    Quaternion q;
    Mtx m;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, 1.0f - t);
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

/* Pad state handed to a player controller. */
typedef struct M735PadIn_s {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 len;
    /* 0x0C */ s32 btnDown;
    /* 0x10 */ s32 btn;
} M735PADIN;

/* fn_1_0 @ 0x0 */
/* Clears the three words at +4 (a position) and calls virtual slot 3 with it. */
#pragma cplusplus on
/* C++ view of the controller: getInput() is its second virtual (vtable +0xC). */
class M735CtrlInV {
public:
    virtual ~M735CtrlInV() = 0;
    virtual void getInput(u8 *in) = 0;
};

extern "C" void fn_1_0(u8 *ctrl)
{
    *(f32 *)(ctrl + 4) = 0.0f;
    *(f32 *)(ctrl + 8) = 0.0f;
    *(f32 *)(ctrl + 0xC) = 0.0f;
    ((M735CtrlInV *)ctrl)->getInput(ctrl + 4);
}
#pragma cplusplus reset

/* fn_1_70 @ 0x70 */
/* Per-player controller constructor: owner at +0x20, angle tracker at +0x24, pad number from GwPlayerConf. */
u8 *fn_1_70(u8 *thisP, M735CTRLOWNER *owner)
{
    u8 *base = thisP;
    s32 idx;

    *(void **)base = lbl_1_data_184;
    *(M735CTRLOWNER **)(base + 0x20) = owner;
    fn_1_17804(base + 0x24, 1, 0.0f);
    *(void **)thisP = lbl_1_data_170;
    idx = owner->idx;
    *(s32 *)(thisP + 0x48) = GwPlayerConf[idx].padNo;
    return thisP;
}

/* fn_1_10C (m709 twin fn_1_10C) */
/* Human controller update: copies stick and buttons of its pad. */
#pragma dont_inline off
void fn_1_10C(u8 *thisP, M735PADIN *out)
{
    s32 pad = *(s32 *)(thisP + 0x48);
    f32 x = HuPadStkXf[pad];
    f32 y = HuPadStkYf[pad];
    f64 len = sqrt(x * x + y * y);

    out->x = x;
    out->y = y;
    out->len = len;
    out->btnDown = HuPadBtnDown[pad];
    out->btn = HuPadBtn[pad];
}
#pragma dont_inline reset

extern f32 lbl_1_rodata_60;
extern f32 lbl_1_rodata_80;
extern f32 lbl_1_rodata_84;
extern f32 lbl_1_rodata_88;
extern f32 lbl_1_rodata_8C;
extern u8 lbl_1_data_C0[];
extern u8 lbl_1_data_CC[];
/* fn_1_370 @ 0x370 */
/* Controller constructor: owner at +0x20, angle tracker at +0x24, pad number from GwPlayerConf, player and level, two random
 * offsets from fn_1_2A8BC, then the delegate from data_C0. */
u8 *fn_1_370(u8 *thisP, u8 *owner, s32 a, s32 dif)
{
    u8 *base = thisP;
    s32 slot;
    f64 rx;
    f64 rz;
    Vec v;

    *(void **)base = lbl_1_data_184;
    *(u8 **)(base + 0x20) = owner;
    fn_1_17804(base + 0x24, 1, lbl_1_rodata_60);
    fn_1_1C43C(thisP + 0x48);
    *(void **)thisP = lbl_1_data_148;
    *(void **)(thisP + 0x48) = lbl_1_data_148 + 0x14;
    *(s32 *)(thisP + 0x64) = 1;
    *(s32 *)(thisP + 0x6C) = dif;
    fn_1_1C544(thisP + 0x48, 0);
    slot = *(s32 *)(owner + 0x18);
    *(s32 *)(thisP + 0x58) = GwPlayerConf[slot].padNo;
    *(s32 *)(thisP + 0x5C) = a;
    *(s32 *)(thisP + 0x1C) = *(s32 *)(owner + 0x68);
    printf(((char *)lbl_1_data_CC), *(s32 *)(thisP + 0x58), *(s32 *)(thisP + 0x5C));
    *(f32 *)(thisP + 0x4C) = lbl_1_rodata_60;
    *(f32 *)(thisP + 0x50) = lbl_1_rodata_60;
    *(f32 *)(thisP + 0x54) = lbl_1_rodata_60;
    *(s32 *)(thisP + 0x60) = 0;
    *(s32 *)(thisP + 0x68) = 0;
    fn_1_598(thisP);
    rz = fn_1_2A8BC(lbl_1_rodata_80, lbl_1_rodata_84);
    rx = fn_1_2A8BC(lbl_1_rodata_88, lbl_1_rodata_8C);
    *(f32 *)(thisP + 0x70) = rx;
    *(f32 *)(thisP + 0x74) = lbl_1_rodata_60;
    *(f32 *)(thisP + 0x78) = rz;
    v = (*(Vec *)lbl_1_data_C0);
    *(Vec *)(thisP + 0x9C) = v;
    return thisP;
}

/* fn_1_570 (m784 twin fn_1_580) */
void fn_1_570(M784MARK *thisP)
{
    fn_1_5C4((u8 *)thisP);
}

/* fn_1_598 @ 0x598 */
/* Clears the five result words at +0x88 of a controller. */
void fn_1_598(u8 *thisP)
{
    *(s32 *)(thisP + 0x88) = 0;
    *(s32 *)(thisP + 0x8C) = 0;
    *(s32 *)(thisP + 0x90) = 0;
    *(s32 *)(thisP + 0x94) = 0;
    *(s32 *)(thisP + 0x98) = 0;
}

/* fn_1_5C4 @ 0x5C4 */
/* Controller step: clears the five result words at +0x88, sends the pad state to the player and runs the state delegate. */
void fn_1_5C4(register u8 *thisP)
{
    *(s32 *)(thisP + 0x88) = 0;
    *(s32 *)(thisP + 0x8C) = 0;
    *(s32 *)(thisP + 0x90) = 0;
    *(s32 *)(thisP + 0x94) = 0;
    *(s32 *)(thisP + 0x98) = 0;
    fn_1_17BCC(thisP + 0x24, *(MGPLAYER **)(thisP + 0x1C));
    fn_1_1799C(thisP + 0x24, (Vec *)(thisP + 0x4C), 0.1f);
    if (fn_1_171B0((M784DELEGATE *)(thisP + 0x9C)) != 0) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x9C
            bl __ptmf_scall
            nop
        }
    }
}

/* fn_1_658 (m784 twin fn_1_1290) */
void *fn_1_658(a) void *a;
{
    return a;
}

/* fn_1_65C (m784 twin fn_1_1290) */
void *fn_1_65C(a) void *a;
{
    return a;
}

/* fn_1_660 @ 0x660 */
extern u8 lbl_1_data_E8[];
extern u8 lbl_1_rodata_94[];
/* Stores the slot picked by fn_1_D6C in the player entry (+0x24) and this+0x68, then loads that slot's spot vector and the default delegate. */
#pragma dont_inline off
void fn_1_660(u8 *thisP)
{
    u8 *state = M735StateGet();
    Vec pos;
    M784DELEGATE cb;
    f32 *p;

    *(s32 *)(thisP + 0x68) = fn_1_D6C((M735COMCTRL *)thisP);
    *(s32 *)(state + *(s32 *)(thisP + 0x5C) * 0x34 + 0x58) = *(s32 *)(thisP + 0x68);
    pos = *(Vec *)lbl_1_rodata_94;
    p = (f32 *)((u8 *)lbl_1_data_0 + *(s32 *)(thisP + 0x68) * 12);
    pos.x = p[0];
    pos.y = p[1];
    pos.z = p[2];
    *(f32 *)(thisP + 0x70) = pos.x;
    *(f32 *)(thisP + 0x74) = pos.y;
    *(f32 *)(thisP + 0x78) = pos.z;
    cb = *(M784DELEGATE *)lbl_1_data_E8;
    *(M784DELEGATE *)(thisP + 0x9C) = cb;
}
#pragma dont_inline reset

/* fn_1_760 @ 0x760 */
extern u8 lbl_1_data_F4[];
extern u8 lbl_1_data_100[];
extern u8 lbl_1_data_10C[];
extern u8 lbl_1_rodata_A0[];
extern f32 lbl_1_rodata_20[];
/* COM controller step: walks toward the target, raises the "arrived" or "far" events and picks the next action. */
void fn_1_760(u8 *thisP)
{
    void *t1 = lbl_1_bss_14;
    void *t2 = t1;
    u8 *state = t2;
    u8 *entry = state + *(s32 *)(thisP + 0x5C) * 0x34 + 0x34;
    s32 slotNo = *(s32 *)(thisP + 0x5C);
    s32 team = *(s32 *)(entry + 0x14);
    Vec pos = *(Vec *)(thisP + 0x70);
    Vec target = *(Vec *)(entry + 4);
    Vec dir = *(Vec *)lbl_1_rodata_A0;
    f32 dist = 0.0f;
    s32 r = 0;

    dist = sqrt(PSVECSquareDistance(&pos, &target));
    PSVECSubtract(&pos, &target, &dir);
    PSVECNormalize(&dir, &dir);
    PSVECScale(&dir, (Vec *)(thisP + 0x4C), 28.0f / 3.0f);
    if (dist >= 300.0f) {
        fn_1_119C((M735COMCTRL *)thisP);
    }
    if (*(u8 *)(entry + 0x31) != 0) {
        fn_1_1796C(thisP + 0x24);
        *(u8 *)(entry + 0x31) = 0;
    }
    if (*(f32 *)(entry + 8) <= -500.0f) {
        fn_1_10FC(thisP);
    }
    if (dist <= 60.0f) {
        *(f32 *)(thisP + 0x4C) = 0.0f;
        *(f32 *)(thisP + 0x50) = 0.0f;
        *(f32 *)(thisP + 0x54) = 0.0f;
        if (*(s32 *)(thisP + 0x6C) <= 1) {
            r = fn_1_2A7D8() % 100;
        }
        if (30.0f + lbl_1_rodata_20[*(s32 *)(thisP + 0x6C)] >= (f32)r) {
            if (*(s32 *)(state + 0x110 + *(s32 *)(entry + 0x24) * 4) != *(s32 *)(entry + 0x18)) {
                M784DELEGATE cbTmp = *(M784DELEGATE *)lbl_1_data_F4;

                *(M784DELEGATE *)(thisP + 0x9C) = cbTmp;
            } else {
                M784DELEGATE cbTmp = *(M784DELEGATE *)lbl_1_data_100;

                *(M784DELEGATE *)(thisP + 0x9C) = cbTmp;
            }
        } else {
            M784DELEGATE cbTmp = *(M784DELEGATE *)lbl_1_data_10C;

            *(M784DELEGATE *)(thisP + 0x9C) = cbTmp;
        }
        *(u8 *)(state + *(s32 *)(entry + 0x24) + 0x158) = 0;
        *(s32 *)(entry + 0x24) = -1;
    }
}

/* fn_1_BE4 (m784 twin fn_1_1290) */
void *fn_1_BE4(a) void *a;
{
    return a;
}

/* fn_1_BE8 @ 0xBE8 */
/* Idle state: marks the pad controller, and when the player touches attribute 0x200 releases the slot and switches
 * the state delegate to data_118. */
void fn_1_BE8(u8 *thisP)
{
    u8 *entry;
    u8 *state;
    void *t1;
    void *t2;

    t1 = lbl_1_bss_14;
    t2 = t1;
    state = t2;
    entry = state + *(s32 *)(thisP + 0x5C) * 0x34 + 0x34;
    fn_1_1797C(thisP + 0x24);
    if ((u16)MgPlayerColAttrCheck(*(MGPLAYER **)entry, 0x200) != 0) {
        M784DELEGATE cbTmp;

        fn_1_10FC(thisP);
        cbTmp = *(M784DELEGATE *)lbl_1_data_118;
        *(M784DELEGATE *)(thisP + 0x9C) = cbTmp;
    }
}

/* fn_1_C9C (m784 twin fn_1_1290) */
void *fn_1_C9C(a) void *a;
{
    return a;
}

/* fn_1_CA0 @ 0xCA0 */
/* Message handler: type 3 loads the data_124 vector at +0x9C; type 4 clears +0x4C..+0x54 and loads data_130. */
void fn_1_CA0(u8 *thisP, s32 *msg)
{
    switch (msg[1]) {
    case 3: {
        Vec v = *(Vec *)lbl_1_data_124;

        *(Vec *)(thisP + 0x9C) = v;
        break;
    }
    case 4: {
        Vec v;

        *(f32 *)(thisP + 0x4C) = 0.0f;
        *(f32 *)(thisP + 0x50) = 0.0f;
        *(f32 *)(thisP + 0x54) = 0.0f;
        v = *(Vec *)lbl_1_data_130;
        *(Vec *)(thisP + 0x9C) = v;
        break;
    }
    }
}

/* fn_1_D6C @ 0xD6C */
extern f32 lbl_1_rodata_CC;
extern Vec lbl_1_rodata_C0;

/* Picks the free slot (0..15) whose spot is nearest to the entry, or a random one when the roll fails. */
#pragma cplusplus on
extern "C" s32 fn_1_D6C(M735COMCTRL *ctrl)
{
    s32 i;
    u8 *state;
    s32 best;
    M735PLAYER *entry;
    s32 found;
    s32 roll;
    f32 bestDist;
    f32 d;
    f64 sq;
    f64 a;
    u8 *p;
    Vec v;
    Vec tgt;
    u8 *t1 = (u8 *)lbl_1_bss_14;
    u8 *t2 = t1;

    state = t2;
    entry = (M735PLAYER *)(state + ctrl->slot * 0x34 + 0x34);
    roll = fn_1_2A7D8() % 100;
    best = 0;
    bestDist = lbl_1_rodata_CC;
    d = 0.0f;
    v = lbl_1_rodata_C0;
    found = 0;
    if ((f32)roll <= lbl_1_rodata_20[ctrl->dif]) {
        for (i = 0; i < 16; i++) {
            p = state + i * 0x18 + 0x16C;
            if (entry->side != *(s32 *)(state + i * 4 + 0x110)) {
                tgt = *(Vec *)((u8 *)lbl_1_data_0 + i * 12);
                sq = sqrt(PSVECSquareDistance(&entry->pos, &tgt));
                a = fabs(sq);
                d = a;
                if (*(u8 *)(state + i + 0x158) == 0 && d < bestDist) {
                    best = i;
                    bestDist = d;
                    if ((u8)found == 0) {
                        found = 1;
                    }
                }
            }
        }
        if ((u8)found != 0) {
            *(u8 *)(state + best + 0x158) = 1;
            return best;
        }
    }
    return fn_1_2A7D8() % 16;
}
#pragma cplusplus reset

/* fn_1_10FC @ 0x10FC */
/* Releases the slot this controller occupied: clears the slot's flag byte, marks the entry unused and resets the
 * stored position from a constant. */
void fn_1_10FC(u8 *thisP)
{
    void *t1 = lbl_1_bss_14;
    void *t2 = t1;
    M735STATE *state = t2;
    M735PLAYER *entry = &state->player[*(s32 *)(thisP + 0x5C)];
    Vec v;

    state->spotUsed[entry->spot] = 0;
    entry->spot = -1;
    v = *(Vec *)lbl_1_data_13C;
    *(Vec *)(thisP + 0x9C) = v;
}

/* fn_1_119C @ 0x119C */
/* Idle timer: counts +0x28 up to +0x2C, then keeps the bit set for 8 more frames and rolls a new threshold
 * in 0..179. */
void fn_1_119C(M735COMCTRL *thisP)
{
    u8 *entry;
    u8 *state;
    void *t1;
    void *t2;
    s32 volatile done; // MATCH HACK

    t1 = lbl_1_bss_14;
    t2 = t1;
    state = t2;
    entry = state + thisP->slot * 0x34 + 0x34;
    done = 0;
    (*(s32 *)(entry + 0x28))++;
    if (*(s32 *)(entry + 0x28) >= *(s32 *)(entry + 0x2C)) {
        fn_1_1797C((u8 *)thisP + 0x24);
        if (*(s32 *)(entry + 0x28) >= *(s32 *)(entry + 0x2C) + 8) {
            *(s32 *)(entry + 0x28) = 0;
            *(s32 *)(entry + 0x2C) = fn_1_2A7D8() % 180;
        }
    }
}

/* fn_1_1264 @ 0x1264 */
/* Destructor: derived vtable data_148, secondary base at +0x48, then the base class part. */
u8 *fn_1_1264(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_148;
        *(void **)(thisP + 0x48) = lbl_1_data_148 + 0x14;
        fn_1_1C458(thisP + 0x48, 0);
        if (thisP != 0) {
            *(void **)thisP = lbl_1_data_184;
            fn_1_17898(thisP + 0x24, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_12F8 @ 0x12F8 */
/* Base object destructor: restores the base vtable, runs the member dtor at +0x24, deletes. */
u8 *fn_1_12F8(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_184;
        fn_1_17898(thisP + 0x24, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_135C (m784 twin fn_1_1290) */
void *fn_1_135C(a) void *a;
{
    return a;
}

/* fn_1_1360 @ 0x1360 */
/* Derived controller destructor: sets the derived vtable, then the base one, runs the member dtor, deletes. */
u8 *fn_1_1360(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_170;
        if (thisP != 0) {
            *(void **)thisP = lbl_1_data_184;
            fn_1_17898(thisP + 0x24, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_13D8 @ 0x13D8 */
void fn_1_13D8(void)
{
    lbl_1_bss_0 = 0.27240694f;
    lbl_1_bss_4 = 150.0f;
    lbl_1_bss_8 = 30.000002f;
    lbl_1_bss_C = 100.0f;
    lbl_1_data_0[0] = 0.0f;
    lbl_1_data_0[1] = 0.0f;
    lbl_1_data_0[2] = -692.3f;
    lbl_1_data_0[3] = 176.7f;
    lbl_1_data_0[4] = 0.0f;
    lbl_1_data_0[5] = -515.5f;
    lbl_1_data_0[6] = 353.5f;
    lbl_1_data_0[7] = 0.0f;
    lbl_1_data_0[8] = -338.7f;
    lbl_1_data_0[9] = 530.3f;
    lbl_1_data_0[10] = 0.0f;
    lbl_1_data_0[11] = -162.0f;
    lbl_1_data_0[12] = -176.7f;
    lbl_1_data_0[13] = 0.0f;
    lbl_1_data_0[14] = -515.5f;
    lbl_1_data_0[15] = 0.0f;
    lbl_1_data_0[16] = 0.0f;
    lbl_1_data_0[17] = -338.7f;
    lbl_1_data_0[18] = 176.7f;
    lbl_1_data_0[19] = 0.0f;
    lbl_1_data_0[20] = -162.0f;
    lbl_1_data_0[21] = 353.5f;
    lbl_1_data_0[22] = 0.0f;
    lbl_1_data_0[23] = 14.7f;
    lbl_1_data_0[24] = -353.5f;
    lbl_1_data_0[25] = 0.0f;
    lbl_1_data_0[26] = -338.7f;
    lbl_1_data_0[27] = -176.7f;
    lbl_1_data_0[28] = 0.0f;
    lbl_1_data_0[29] = -162.0f;
    lbl_1_data_0[30] = 0.0f;
    lbl_1_data_0[31] = 0.0f;
    lbl_1_data_0[32] = 14.7f;
    lbl_1_data_0[33] = 176.7f;
    lbl_1_data_0[34] = 0.0f;
    lbl_1_data_0[35] = 191.5f;
    lbl_1_data_0[36] = -530.3f;
    lbl_1_data_0[37] = 0.0f;
    lbl_1_data_0[38] = -162.0f;
    lbl_1_data_0[39] = -353.5f;
    lbl_1_data_0[40] = 0.0f;
    lbl_1_data_0[41] = 14.7f;
    lbl_1_data_0[42] = -176.7f;
    lbl_1_data_0[43] = 0.0f;
    lbl_1_data_0[44] = 191.5f;
    lbl_1_data_0[45] = 0.0f;
    lbl_1_data_0[46] = 0.0f;
    lbl_1_data_0[47] = 368.30002f;
    lbl_1_bss_10 = 140.0f;
}

/* fn_1_18D4 @ 0x18D4 */
/* Secondary base thunk: this -= 0x48, tail call. */
asm void fn_1_18D4(...)
{
    nofralloc
    subi r3, r3, 0x48
    b fn_1_CA0
}

/* fn_1_18DC @ 0x18DC */
asm void fn_1_18DC(...)
{
    nofralloc
    subi r3, r3, 0x48
    b fn_1_1264
}

/* fn_1_18E4 (m784 twin fn_1_0) */
ANIMDATA *fn_1_18E4(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    return anim;
}

/* fn_1_1928 (m784 twin fn_1_F714) */
#pragma dont_inline on
void fn_1_1928(s32 v)
{
    lbl_1_bss_40 = (GAMESHELL *)v;
}

/* fn_1_1938 @ 0x1938 */
/* Singleton destructor (clears the singleton pointer). */
u8 *fn_1_1938(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            lbl_1_bss_40 = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_199C @ 0x199C */
void fn_1_199C(void *data)
{
    void *obj = OpNew(0x54);

    if (obj != 0) {
        obj = fn_1_F7A8(obj);
    }
}

/* fn_1_19E0 @ 0x19E0 */
void fn_1_19E0(void *data)
{
    void *a = OpNew(0x40);
    void *b;

    if (a != 0) {
        a = fn_1_A0F0(a);
    }
    b = OpNew(0x1A8);
    if (b != 0) {
        b = fn_1_ADC0(b);
    }
}

/* fn_1_1A4C @ 0x1A4C */
/* Creates one controller (0xA8 bytes) per player, passing the player order table. */
void fn_1_1A4C(void *data)
{
    s32 order[4];
    s32 i;

    fn_1_121B4(order);
    for (i = 0; i < 4; i++) {
        void *obj = OpNew(0xA8);

        if (obj != 0) {
            obj = fn_1_BE04(obj, i, order);
        }
    }
}

/* fn_1_1ABC @ 0x1ABC */
void fn_1_1ABC(void *data)
{
    void *a = OpNew(0x1C);
    void *b;

    if (a != 0) {
        a = fn_1_FF8C(a);
    }
    b = OpNew(0x30);
    if (b != 0) {
        b = fn_1_102F0(b);
    }
}

/* fn_1_1B28 @ 0x1B28 */
void fn_1_1B28(void *data)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        void *obj = OpNew(0xA0);

        if (obj != 0) {
            obj = fn_1_7A24(obj, i);
        }
    }
}

/* fn_1_1C3C (m784 twin GameShell_Release) */
#pragma dont_inline reset
GAMESHELL *fn_1_1C3C(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_40 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

extern f32 lbl_1_rodata_168[];
u8 *fn_1_3160(u8 *thisP, Vec *pos, f32 yaw, s32 team);
/* fn_1_1B8C @ 0x1B8C */
/* Spawns five 0x90-byte objects: each starts at its spot from data_258 with the yaw from rodata_168 and slot index. */
#pragma push
#pragma dont_inline on
void fn_1_1B8C(void *data)
{
    s32 i;
    u8 *obj;
    Vec pos;
    Vec *pp;

    for (i = 0; i < 5; i++) {
        obj = OpNew(0x90);
        if (obj != 0) {
            pos = *(Vec *)((u8 *)lbl_1_data_258 + i * 12);
            pp = &pos;
            obj = fn_1_3160(obj, pp, lbl_1_rodata_168[i], i);
        }
    }
}
#pragma pop


/* fn_1_1C98 @ 0x1C98 */
void fn_1_1C98(void)
{
    lbl_1_bss_20 = 0.27240694f;
    lbl_1_bss_24 = 150.0f;
    lbl_1_bss_28 = 30.000002f;
    lbl_1_bss_2C = 100.0f;
    lbl_1_data_198[0] = 0.0f;
    lbl_1_data_198[1] = 0.0f;
    lbl_1_data_198[2] = -692.3f;
    lbl_1_data_198[3] = 176.7f;
    lbl_1_data_198[4] = 0.0f;
    lbl_1_data_198[5] = -515.5f;
    lbl_1_data_198[6] = 353.5f;
    lbl_1_data_198[7] = 0.0f;
    lbl_1_data_198[8] = -338.7f;
    lbl_1_data_198[9] = 530.3f;
    lbl_1_data_198[10] = 0.0f;
    lbl_1_data_198[11] = -162.0f;
    lbl_1_data_198[12] = -176.7f;
    lbl_1_data_198[13] = 0.0f;
    lbl_1_data_198[14] = -515.5f;
    lbl_1_data_198[15] = 0.0f;
    lbl_1_data_198[16] = 0.0f;
    lbl_1_data_198[17] = -338.7f;
    lbl_1_data_198[18] = 176.7f;
    lbl_1_data_198[19] = 0.0f;
    lbl_1_data_198[20] = -162.0f;
    lbl_1_data_198[21] = 353.5f;
    lbl_1_data_198[22] = 0.0f;
    lbl_1_data_198[23] = 14.7f;
    lbl_1_data_198[24] = -353.5f;
    lbl_1_data_198[25] = 0.0f;
    lbl_1_data_198[26] = -338.7f;
    lbl_1_data_198[27] = -176.7f;
    lbl_1_data_198[28] = 0.0f;
    lbl_1_data_198[29] = -162.0f;
    lbl_1_data_198[30] = 0.0f;
    lbl_1_data_198[31] = 0.0f;
    lbl_1_data_198[32] = 14.7f;
    lbl_1_data_198[33] = 176.7f;
    lbl_1_data_198[34] = 0.0f;
    lbl_1_data_198[35] = 191.5f;
    lbl_1_data_198[36] = -530.3f;
    lbl_1_data_198[37] = 0.0f;
    lbl_1_data_198[38] = -162.0f;
    lbl_1_data_198[39] = -353.5f;
    lbl_1_data_198[40] = 0.0f;
    lbl_1_data_198[41] = 14.7f;
    lbl_1_data_198[42] = -176.7f;
    lbl_1_data_198[43] = 0.0f;
    lbl_1_data_198[44] = 191.5f;
    lbl_1_data_198[45] = 0.0f;
    lbl_1_data_198[46] = 0.0f;
    lbl_1_data_198[47] = 368.30002f;
    lbl_1_bss_30 = 140.0f;
    lbl_1_data_258[0] = -1350.0f;
    lbl_1_data_258[2] = 0.0f;
    lbl_1_data_258[5] = -1350.0f;
    lbl_1_data_258[6] = 1350.0f;
    lbl_1_data_258[8] = 0.0f;
    lbl_1_data_258[9] = -1350.0f;
    lbl_1_data_258[10] = -970.0f;
    lbl_1_data_258[11] = 0.0f;
    lbl_1_data_258[12] = 1350.0f;
    lbl_1_data_258[13] = -1940.0f;
    lbl_1_data_258[14] = 0.0f;
}

/* fn_1_229C @ 0x229C */
/* Game object constructor: shell base, game thread (0x8000 byte stack), broadcaster, and the 0x38 byte holder. */
M735GAME *fn_1_229C(M735GAME *thisP)
{
    u8 *obj;
    u8 *holder;
    s32 frames;
    u8 *owned;
    u8 *built;

    GameShell_ctor(&thisP->shell);
    ThreadCtor((void *)thisP->thread, 0x8000);
    fn_1_1C43C(&thisP->broadcasterVtbl);
    thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_358;
    *(void **)thisP->thread = lbl_1_data_358 + 0x18;
    thisP->broadcasterVtbl = lbl_1_data_358 + 0x28;
    thisP->broadcasterFlag = 0;
    thisP->timerActive = 0;
    frames = SecToFramesF32(0.0f);
    thisP->timer = frames;
    /* this->data = new Holder. */
    holder = OpNew(0x38);
    if (holder != 0) {
        obj = holder;
        fn_1_1BD10(obj);
        fn_1_20E40(obj + 4);
        fn_1_1928((s32)(obj + 0x34));
        built = obj;
        holder = built;
    }
    owned = holder;
    thisP->data = owned;
    fn_1_1C544(&thisP->broadcasterVtbl, 0);
    fn_1_132D4(1, 0x30, 0x50, 1.2f);
    fn_1_132A4(0x68, 0x7F, 6000.0f, 1.0f);
    return thisP;
}

/* fn_1_23D8 @ 0x23D8 */
/* Game object destructor. */
M735GAME *fn_1_23D8(M735GAME *thisP, s16 del)
{
    if (thisP != 0) {
        u8 *holder;

        thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_358;
        *(void **)thisP->thread = lbl_1_data_358 + 0x18;
        thisP->broadcasterVtbl = lbl_1_data_358 + 0x28;
        if (&thisP->data != 0) {
            holder = thisP->data;
            if (holder != 0) {
                fn_1_1938(holder + 0x34, -1);
                fn_1_20F50(holder + 4, -1);
                fn_1_1BDE4(holder, -1);
                OpDelete(holder);
            }
        }
        fn_1_1C458(&thisP->broadcasterVtbl, 0);
        ThreadDtor((void *)thisP->thread, 0);
        GameShell_dtor(&thisP->shell, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_24C0 @ 0x24C0 */
/* Setup (shell vtable 0x0C): seeds the RNG from the tick counter and creates the game objects. */
void fn_1_24C0(M735GAME *game)
{
    void *t1;
    void *t2;
    void *data;

    RandSeed(OSGetTick());
    t1 = lbl_1_bss_40;
    t2 = t1;
    data = t2;
    fn_1_199C(data);
    fn_1_19E0(data);
    fn_1_1A4C(data);
    fn_1_1B28(data);
    fn_1_1B8C(data);
    {
        void *obj = OpNew(0x390);

        if (obj != 0) {
            obj = fn_1_5D14(obj);
        }
    }
}

/* fn_1_2560 @ 0x2560 */
/* Per-frame update (shell vtable 0x10): runs the game thread, the engine and the start delay. */
void fn_1_2560(M735GAME *game)
{
    ThreadResume((void *)game->thread, 0);
    EngineUpdateA();
    EngineUpdateB();
    MgActorExec();
    if (game->timerActive != 0) {
        u8 fired = 0;

        if (game->timer > 0) {
            if (--game->timer == 0) {
                fired = 1;
            }
        }
        if (fired) {
            game->timerActive = 0;
        }
    }
}


#pragma dont_inline reset
/* fn_1_25F0 @ 0x25F0 */
/* Game thread body: intro, start message, play until the round ends, finish message, result, then exit. */
#pragma dont_inline off
void fn_1_25F0(M735GAME *game)
{
    M735STATE *state = (M735STATE *)M735StateGet();
    s32 i;
    s32 i2;
    s32 j;
    s32 bgm;

    WipeFadeIn();
    while ((u8)WipeStatGet()) {
        ThreadYield((void *)game->thread, 0);
    }
    SeqLog(0, 0, 0.0f);
    for (i = 0; (f32)i < SecToFramesF32(4.0f); i++) {
        ThreadYield((void *)game->thread, 0);
    }
    SeqLog(0, 1, 0.0f);
    SeqLog(0, 2, 0.0f);
    GameShell_MesStart();
    bgm = HuAudBGMPlay(0x3B);
    while (!GameShell_MesDone()) {
        ThreadYield((void *)game->thread, 0);
    }
    SeqLog(0, 3, 0.0f);
    while (!fn_1_2894(game)) {
        ThreadYield((void *)game->thread, 0);
    }
    SeqLog(0, 4, 0.0f);
    HuAudSStreamFadeOut(bgm, 1000);
    GameShell_MesFinish();
    while (!GameShell_MesDone()) {
        ThreadYield((void *)game->thread, 0);
    }
    while (state->phase != 4) {
        ThreadYield((void *)game->thread, 0);
    }
    SeqLog(0, 5, 0.0f);
    for (i2 = 0; (f64)i2 < SecToFramesF(2.0); i2++) {
        ThreadYield((void *)game->thread, 0);
    }
    SeqLog(0, 6, 0.0f);
    if (state->winCount == 2) {
        HuAudJinglePlay(0x68);
    } else {
        HuAudJinglePlay(0x6A);
    }
    GameShell_ShowResult();
    for (j = 0; j < lbl_1_bss_50; j++) {
        ThreadYield((void *)game->thread, 0);
    }
    GameShell_Finish();
    while (1) {
        ThreadYield((void *)game->thread, -1);
    }
}


#pragma dont_inline reset

#pragma dont_inline on
/* fn_1_2894 @ 0x2894 */
/* Round end test: true when the match timer (bss_3C) is done. */
u8 fn_1_2894(M735GAME *game)
{
    void *t3;
    u8 done;
    void *s1;
    void *s2;
    void *volatile state; // MATCH HACK
    void *t1;
    void *t2;

    s1 = lbl_1_bss_14;
    s2 = s1;
    state = s2;
    t1 = lbl_1_bss_3C;
    t2 = t1;
    t3 = t2;
    done = 0;
    if (done) {
        return 1;
    }
    return Timer_DoneCheck(t3);
}

/* fn_1_2908 (m784 twin fn_1_1290) */
void *fn_1_2908(a) void *a;
{
    return a;
}

/* fn_1_290C @ 0x290C */
/* Event handler (broadcaster message): 0 starts the 2 s delay, 2 plays sound 0x609, 3 spawns the result objects,
 * 5 decides the winners. */
/* The singleton at bss_40. */
static inline void *M735ResultInstance(void)
{
    return lbl_1_bss_40;
}
static inline u8 *M735ResultGet(void)
{
    return (u8 *)M735ResultInstance();
}
#pragma dont_inline off
void fn_1_290C(M735GAME *game, s32 *msg)
{
    void *data;
    s32 frames;

    switch (msg[1]) {
    case 0:
        frames = SecToFramesF32(2.0f);
        game->timer = frames;
        game->timerActive = 1;
        break;
    case 2:
        fn_1_13254(0x609);
        break;
    case 3:
        data = M735ResultGet();
        fn_1_1ABC(data);
        break;
    case 5:
        fn_1_29D4(game);
        break;
    }
}
#pragma dont_inline reset

/* fn_1_29D4 @ 0x29D4 */
/* Winner decision: the side with the higher score (state +0x37C vs +0x380) wins; its players are added to
 * the shell winner list. */
#pragma dont_inline off
void fn_1_29D4(M735GAME *game)
{
    M735STATE *state = (M735STATE *)M735StateGet();
    s32 i;
    s32 i2;

    state->decided = 0;
    if (state->score[0] > state->score[1]) {
        for (i = 0; i < 4; i++) {
            M735PLAYER *p = &state->player[i];

            if (p->team < 2) {
                state->player[p->team].winner = 1;
                state->decided = 1;
                state->winCount++;
                GameShell_WinnerAdd(p->playerNo);
            }
        }
    } else if (state->score[0] < state->score[1]) {
        for (i2 = 0; i2 < 4; i2++) {
            M735PLAYER *p = &state->player[i2];

            if (p->team >= 2) {
                state->player[p->team].winner = 1;
                state->decided = 1;
                state->winCount++;
                GameShell_WinnerAdd(p->playerNo);
            }
        }
    }
}
#pragma dont_inline reset

/* fn_1_2AF8 (m784 twin fn_1_5EB8) */
u8 **fn_1_2AF8(u8 **thisP, s16 del)
{
    u8 *holder;

    if (thisP != 0) {
        holder = *thisP;
        if (holder != 0) {
            fn_1_1938((M784GAMEDATA *)(holder + 0x34), -1);
            fn_1_20F50(holder + 4, -1);
            fn_1_1BDE4(holder, -1);
            OpDelete(holder);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* SecToFramesF32 (m784 twin SecToFramesF32) */
#pragma dont_inline on
f32 SecToFramesF32(f32 sec)
{
    return 60.0f * sec;
}

/* SecToFramesF (m784 twin SecToFramesF) */
f64 SecToFramesF(f64 sec)
{
    return 60.0 * sec;
}

/* fn_1_2BAC @ 0x2BAC */
void fn_1_2BAC(void)
{
    lbl_1_bss_48 = SecToFrames(2);
    lbl_1_bss_4C = 210;
    lbl_1_bss_50 = 210;
    lbl_1_bss_54 = 0.27240694f;
    lbl_1_bss_58 = 150.0f;
    lbl_1_bss_5C = 30.000002f;
    lbl_1_bss_60 = 100.0f;
    lbl_1_data_298[0] = 0.0f;
    lbl_1_data_298[1] = 0.0f;
    lbl_1_data_298[2] = -692.3f;
    lbl_1_data_298[3] = 176.7f;
    lbl_1_data_298[4] = 0.0f;
    lbl_1_data_298[5] = -515.5f;
    lbl_1_data_298[6] = 353.5f;
    lbl_1_data_298[7] = 0.0f;
    lbl_1_data_298[8] = -338.7f;
    lbl_1_data_298[9] = 530.3f;
    lbl_1_data_298[10] = 0.0f;
    lbl_1_data_298[11] = -162.0f;
    lbl_1_data_298[12] = -176.7f;
    lbl_1_data_298[13] = 0.0f;
    lbl_1_data_298[14] = -515.5f;
    lbl_1_data_298[15] = 0.0f;
    lbl_1_data_298[16] = 0.0f;
    lbl_1_data_298[17] = -338.7f;
    lbl_1_data_298[18] = 176.7f;
    lbl_1_data_298[19] = 0.0f;
    lbl_1_data_298[20] = -162.0f;
    lbl_1_data_298[21] = 353.5f;
    lbl_1_data_298[22] = 0.0f;
    lbl_1_data_298[23] = 14.7f;
    lbl_1_data_298[24] = -353.5f;
    lbl_1_data_298[25] = 0.0f;
    lbl_1_data_298[26] = -338.7f;
    lbl_1_data_298[27] = -176.7f;
    lbl_1_data_298[28] = 0.0f;
    lbl_1_data_298[29] = -162.0f;
    lbl_1_data_298[30] = 0.0f;
    lbl_1_data_298[31] = 0.0f;
    lbl_1_data_298[32] = 14.7f;
    lbl_1_data_298[33] = 176.7f;
    lbl_1_data_298[34] = 0.0f;
    lbl_1_data_298[35] = 191.5f;
    lbl_1_data_298[36] = -530.3f;
    lbl_1_data_298[37] = 0.0f;
    lbl_1_data_298[38] = -162.0f;
    lbl_1_data_298[39] = -353.5f;
    lbl_1_data_298[40] = 0.0f;
    lbl_1_data_298[41] = 14.7f;
    lbl_1_data_298[42] = -176.7f;
    lbl_1_data_298[43] = 0.0f;
    lbl_1_data_298[44] = 191.5f;
    lbl_1_data_298[45] = 0.0f;
    lbl_1_data_298[46] = 0.0f;
    lbl_1_data_298[47] = 368.30002f;
    lbl_1_bss_64 = 140.0f;
}

/* SecToFrames (m784 twin SecToFrames) */
s32 SecToFrames(s32 sec)
{
    return sec * 60;
}

/* fn_1_30FC (m784 twin fn_1_6010) */
#pragma dont_inline reset
asm void fn_1_30FC(...)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_25F0
}

/* fn_1_3104 (m784 twin fn_1_6010) */
asm void fn_1_3104(...)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_23D8
}

/* fn_1_310C (m784 twin fn_1_6020) */
asm void fn_1_310C(...)
{
    nofralloc
    subi r3, r3, 0x368
    b fn_1_290C
}

/* fn_1_3114 (m784 twin fn_1_6020) */
asm void fn_1_3114(...)
{
    nofralloc
    subi r3, r3, 0x368
    b fn_1_23D8
}

/* fn_1_311C (m784 twin fn_1_0) */
ANIMDATA *fn_1_311C(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    return anim;
}

/* fn_1_3160 @ 0x3160 */
extern u8 lbl_1_data_52C[];
extern u8 lbl_1_data_464[];
extern f32 lbl_1_rodata_384;
extern f32 lbl_1_rodata_388;
extern f32 lbl_1_rodata_38C;
extern f32 lbl_1_rodata_390;
extern f32 lbl_1_rodata_394;
extern f32 lbl_1_rodata_398;
extern f32 lbl_1_rodata_39C;
extern f32 lbl_1_rodata_3A0;
extern f32 lbl_1_rodata_364[];
extern f32 lbl_1_rodata_314[][4];
extern s32 lbl_1_rodata_2F8[];
extern Vec lbl_1_rodata_378;
extern f32 lbl_1_bss_84;
u8 *fn_1_44DC(u8 *thisP, Vec *pos, s32 team);
struct M735Runner_s;
void fn_1_42AC(struct M735Runner_s *thisP, M784VEC *list, f32 a, f32 b);
/* Orbiting object constructor: model, ring of points (vector at +0x78) and the delegate. */
u8 *fn_1_3160(u8 *thisP, Vec *pos, f32 yaw, s32 team)
{
    s32 r;
    M784VEC *v1;
    M784VEC *v2;
    u8 *p;
    Vec rot;

    fn_1_20CF8(thisP, 2);
    fn_1_287AC(thisP + 0x10, 0x710005);
    fn_1_1C43C(thisP + 0x20);
    *(void **)(thisP + 8) = lbl_1_data_52C;
    *(void **)(thisP + 0x20) = lbl_1_data_52C + 0x10;
    p = OpNew(0x2C);
    if (p != 0) {
        Vec tmp = *pos;
        Vec *tp = &tmp;

        p = fn_1_44DC(p, tp, team);
    }
    *(u8 **)(thisP + 0x24) = p;
    fn_1_111A4(thisP + 0x28, pos, lbl_1_rodata_384);
    fn_1_4C38(thisP + 0x54, lbl_1_rodata_384, lbl_1_rodata_388, lbl_1_rodata_38C);
    *(f32 *)(thisP + 0x64) = lbl_1_rodata_38C;
    *(f32 *)(thisP + 0x68) = lbl_1_bss_84;
    *(s32 *)(thisP + 0x6C) = team;
    *(u8 *)(thisP + 0x70) = 0;
    *(s32 *)(thisP + 0x74) = 0;
    v1 = (M784VEC *)(thisP + 0x78);
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = 0;
    rot = lbl_1_rodata_378;
    rot.y = yaw;
    fn_1_1C544(thisP + 0x20, 0);
    if (*(s32 *)(thisP + 0x6C) >= 3) {
        *(f32 *)(thisP + 0x68) = *(f32 *)(thisP + 0x68) - lbl_1_rodata_390;
    }
    fn_1_5B38((M784VEC *)(thisP + 0x78));
    *(f32 *)(thisP + 0x64) = yaw;
    fn_1_28A64(thisP + 0x10, lbl_1_rodata_2F8, 7);
    fn_1_270F0((M784MODELREC *)(thisP + 0x10), 0x40000002);
    fn_1_270B8((M784MODELREC *)(thisP + 0x10), 0x40000001);
    fn_1_28B28(thisP + 0x10, 0x710006, 0x40000001);
    fn_1_2744C((struct M784ModelRec_s *)(thisP + 0x10), 2);
    fn_1_11234((M735WALK *)(thisP + 0x28), lbl_1_rodata_364[*(s32 *)(thisP + 0x6C)]);
    fn_1_271D8((M784MODELREC *)(thisP + 0x10), (Vec *)(thisP + 0x28));
    fn_1_27268((M784MODELREC *)(thisP + 0x10), &rot);
    if (*(s32 *)(thisP + 0x6C) == 1) {
        r = fn_1_2A7D8() % 2;
        switch (r) {
        case 0:
            fn_1_42AC((M735RUNNER *)thisP, (M784VEC *)(thisP + 0x78), lbl_1_rodata_394, lbl_1_rodata_398);
            fn_1_42AC((M735RUNNER *)thisP, (M784VEC *)(thisP + 0x78), lbl_1_rodata_39C, lbl_1_rodata_3A0);
            fn_1_42AC((M735RUNNER *)thisP, (M784VEC *)(thisP + 0x78), lbl_1_rodata_314[*(s32 *)(thisP + 0x6C)][0], lbl_1_rodata_314[*(s32 *)(thisP + 0x6C)][1]);
            fn_1_42AC((M735RUNNER *)thisP, (M784VEC *)(thisP + 0x78), lbl_1_rodata_314[*(s32 *)(thisP + 0x6C)][2], lbl_1_rodata_314[*(s32 *)(thisP + 0x6C)][3]);
            break;
        default:
            fn_1_42AC((M735RUNNER *)thisP, (M784VEC *)(thisP + 0x78), lbl_1_rodata_314[*(s32 *)(thisP + 0x6C)][0], lbl_1_rodata_314[*(s32 *)(thisP + 0x6C)][1]);
            fn_1_42AC((M735RUNNER *)thisP, (M784VEC *)(thisP + 0x78), lbl_1_rodata_314[*(s32 *)(thisP + 0x6C)][2], lbl_1_rodata_314[*(s32 *)(thisP + 0x6C)][3]);
            fn_1_42AC((M735RUNNER *)thisP, (M784VEC *)(thisP + 0x78), lbl_1_rodata_394, lbl_1_rodata_398);
            fn_1_42AC((M735RUNNER *)thisP, (M784VEC *)(thisP + 0x78), lbl_1_rodata_39C, lbl_1_rodata_3A0);
            break;
        }
    } else {
        fn_1_42AC((M735RUNNER *)thisP, (M784VEC *)(thisP + 0x78), lbl_1_rodata_314[*(s32 *)(thisP + 0x6C)][0], lbl_1_rodata_314[*(s32 *)(thisP + 0x6C)][1]);
        fn_1_42AC((M735RUNNER *)thisP, (M784VEC *)(thisP + 0x78), lbl_1_rodata_314[*(s32 *)(thisP + 0x6C)][2], lbl_1_rodata_314[*(s32 *)(thisP + 0x6C)][3]);
    }
    {
        M784DELEGATE cbTmp = *(M784DELEGATE *)lbl_1_data_464;

        *(M784DELEGATE *)(thisP + 0x84) = cbTmp;
    }
    return thisP;
}

/* fn_1_3624 (m784 twin fn_1_131A8) */
#pragma dont_inline off
void *fn_1_3624(M784VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_5B94(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* fn_1_3684 (m784 twin fn_1_13208) */
void *fn_1_3684(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_5B94(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* fn_1_36DC @ 0x36DC */
/* Destructor of an object that owns a list at +0x20 (count at +0x20, sentinel at +0x24): clears it and deletes. */
u8 *fn_1_36DC(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP + 0x20 != 0) {
            if (thisP + 0x20 != 0) {
                if (thisP + 0x20 != 0) {
                    u8 *h;
                    u8 *b;
                    u8 *n1;
                    u8 *n0;
                    u8 *end;
                    u8 **pe;
                    u8 *begin;
                    u8 **pb;
                    u8 *res;

                    n0 = thisP + 0x24;
                    n1 = n0;
                    end = n1;
                    pe = &end;
                    h = thisP + 0x24;
                    b = *(u8 **)(h + 4);
                    begin = b;
                    pb = &begin;
                    fn_1_5C38(&res, thisP + 0x20, pb, pe);
                }
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

extern u8 lbl_1_data_52C[];
/* fn_1_3788 @ 0x3788 */
/* Destructor: vtables at +8 and +0x20, two nested lists (+0x78 and the erase of +0x48), then the sub objects at +0x10 and +0x20. */
u8 *fn_1_3788(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        u8 *endp; u8 *firstp; u8 *res;

        *(void **)(thisP + 8) = lbl_1_data_52C;
        *(void **)(thisP + 0x20) = lbl_1_data_52C + 0x10;
        if (thisP + 0x78 != 0) {
            if (thisP + 0x78 != 0) {
                fn_1_5B94((M784VEC *)(thisP + 0x78), 0);
            }
        }
        if (thisP + 0x28 != 0) {
            if (thisP + 0x48 != 0) {
                if (thisP + 0x48 != 0) {
                    if (thisP + 0x48 != 0) {
                        u8 *f0; u8 *f1; u8 *e1; u8 *e0; u8 **pe; u8 **pf;

                        e0 = thisP + 0x4C; e1 = e0;
                        endp = e1; pe = &endp;
                        f0 = thisP + 0x4C; f1 = *(u8 **)(f0 + 4);
                        firstp = f1; pf = &firstp;
                        fn_1_5C38(&res, thisP + 0x48, pf, pe);
                    }
                }
            }
        }
        fn_1_1C458(thisP + 0x20, 0);
        fn_1_2893C(thisP + 0x10, 0);
        fn_1_20DD4(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

extern Vec lbl_1_rodata_3A4;
extern f32 lbl_1_rodata_3B0;

/* fn_1_38A4 @ 0x38A4 */
/* Per-frame sync: builds a point over the walker at +0x28 (offset 3B0 on y), fires the delegate at +0x84 if one is
 * set, runs the walker update fn_1_4460 and copies the point into the Vec at +0x18 of the object at +0x24. */
#pragma cplusplus on
extern "C" void fn_1_38A4(u8 *obj)
{
    Vec v;
    Vec tmp;
    u8 *cam;

    v = lbl_1_rodata_3A4;
    v.x = *(f32 *)(obj + 0x28);
    v.y = *(f32 *)(obj + 0x2c) + lbl_1_rodata_3B0;
    v.z = *(f32 *)(obj + 0x30);
    if (fn_1_171B0((M784DELEGATE *)(obj + 0x84)) != 0) {
        (((M735PtmfObj *)obj)->*(*(M735PTMFN0 *)(obj + 0x84)))();
    }
    fn_1_4460(obj);
    tmp = v;
    cam = *(u8 **)(obj + 0x24);
    *(f32 *)(cam + 0x18) = tmp.x;
    *(f32 *)(cam + 0x1C) = tmp.y;
    *(f32 *)(cam + 0x20) = tmp.z;
}
#pragma cplusplus reset

/* fn_1_3978 @ 0x3978 */
/* State: runs the sub task at +0x28 when it is idle; while the phase at +0x6C is below 3 counts down +0x74 and
 * switches the state delegate (+0x84) to data_470 at zero. */
void fn_1_3978(u8 *thisP)
{
    if (fn_1_11298((M735WALK *)(thisP + 0x28))) {
        fn_1_11338(thisP + 0x28, thisP + 0x78);
    }
    if (*(s32 *)(thisP + 0x6C) < 3) {
        u8 done = 0;

        if (*(s32 *)(thisP + 0x74) > 0) {
            if (--(*(s32 *)(thisP + 0x74)) == 0) {
                done = 1;
            }
        }
        if (done) {
            M784DELEGATE cbTmp = *(M784DELEGATE *)lbl_1_data_470;

            *(M784DELEGATE *)(thisP + 0x84) = cbTmp;
        }
    }
}

extern Vec lbl_1_rodata_3B4;
extern M784DELEGATE lbl_1_data_47C;

/* fn_1_3A40 @ 0x3A40 */
/* Aim reset: turns the direction from the origin to the Vec at +0x28 into a heading in degrees (+0x64), sets the
 * flag at +0x70 and the frame count at +0x74 (1 s), starts motion 0x710006 on the model at +0x10 and resets the
 * delegate at +0x84 to the default. */
extern f64 lbl_1_rodata_3C0;
extern f64 lbl_1_rodata_3C8;
extern f32 lbl_1_rodata_3D0;
extern f64 lbl_1_rodata_3C0;
extern f64 lbl_1_rodata_3C8;
void fn_1_3A40(u8 *thisP)
{
    Vec dir; Vec ref; Vec out; f32 ang; s32 fr;

    dir = *(Vec *)(thisP + 0x28);
    ref = *(Vec *)((u8 *)&lbl_1_rodata_3B4);
    ang = lbl_1_rodata_384;
    PSVECSubtract(&ref, &dir, &dir);
    if (lbl_1_rodata_384 != dir.x || lbl_1_rodata_384 != dir.y || lbl_1_rodata_384 != dir.z) {
        PSVECNormalize(&dir, &dir);
    }
    ang = lbl_1_rodata_3C0 * (atan2(dir.x, dir.z) / lbl_1_rodata_3C8);
    *(f32 *)(thisP + 0x64) = ang;
    *(u8 *)(thisP + 0x70) = 1;
    fr = (s32)SecToFramesF32(lbl_1_rodata_3D0);
    *(s32 *)(thisP + 0x74) = fr;
    fn_1_28B28(thisP + 0x10, 0x710006, 0x40000001);
    out = *(Vec *)((u8 *)&lbl_1_data_47C);
    *(Vec *)(thisP + 0x84) = out;
}

extern f32 lbl_1_rodata_3D4;
extern f32 lbl_1_rodata_3D8;
extern f32 lbl_1_rodata_3DC;
extern M784DELEGATE lbl_1_data_488;

/* fn_1_3BD4 @ 0x3BD4 */
/* Countdown tick of the aim reset (+0x74 frames): when the count runs out, starts one of two motions picked by
 * fn_1_2A7D8() % 2, sets a new frame count from fn_1_2A8BC and resets the delegate at +0x84 to data_488. */
#pragma push
#pragma dont_inline on
void fn_1_3BD4(u8 *thisP)
{
    s32 fire = 0;
    s32 sel;
    s32 frames;

    if (*(s32 *)(thisP + 0x74) > 0) {
        if (--*(s32 *)(thisP + 0x74) == 0) {
            fire = 1;
        }
    }
    if ((u8)fire != 0) {
        sel = fn_1_2A7D8() % 2;
        switch (sel) {
        case 0:
            fn_1_28C1C((M735MOTMODEL *)(thisP + 0x10), 0x710009, lbl_1_rodata_3D4, lbl_1_rodata_3D4, 0x40000001);
            break;
        case 1:
            fn_1_28C1C((M735MOTMODEL *)(thisP + 0x10), 0x71000A, lbl_1_rodata_3D4, lbl_1_rodata_3D4, 0x40000001);
            break;
        }
        frames = (s32)SecToFramesF32(fn_1_2A8BC(lbl_1_rodata_3D8, lbl_1_rodata_3DC));
        *(s32 *)(thisP + 0x74) = frames;
        {
            Vec v = (*(Vec *)&lbl_1_data_488);

            *(Vec *)(thisP + 0x84) = v;
        }
    }
}
#pragma pop

/* fn_1_3D40 @ 0x3D40 */
/* State: when the countdown at +0x74 ends, sets model attribute 0x40000001 and switches the state delegate. */
void fn_1_3D40(u8 *thisP)
{
    u8 done = 0;

    if (*(s32 *)(thisP + 0x74) > 0) {
        if (--(*(s32 *)(thisP + 0x74)) == 0) {
            done = 1;
        }
    }
    if (done) {
        M784DELEGATE cbTmp;

        fn_1_270F0((M784MODELREC *)(thisP + 0x10), 0x40000001);
        cbTmp = *(M784DELEGATE *)lbl_1_data_494;
        *(M784DELEGATE *)(thisP + 0x84) = cbTmp;
    }
}

/* fn_1_3DEC @ 0x3DEC */
/* State: when the model is valid, starts a random delay of 3 to 5 seconds, plays motion
 * 0x710007 (flags 0x40000001) and switches the state delegate to data_4A0. */
void fn_1_3DEC(u8 *thisP)
{
    if (fn_1_283BC((M784MODELREC *)(thisP + 0x10))) {
        M784DELEGATE cbTmp;
        s32 frames;

        frames = SecToFramesF32(fn_1_2A8BC(3.0f, 5.0f));
        *(s32 *)(thisP + 0x74) = frames;
        thisP[0x70] = 0;
        fn_1_28B28(thisP + 0x10, 0x710007, 0x40000001);
        cbTmp = *(M784DELEGATE *)lbl_1_data_4A0;
        *(M784DELEGATE *)(thisP + 0x84) = cbTmp;
    }
}

extern Vec lbl_1_rodata_3E4;
extern M784DELEGATE lbl_1_data_4AC;

/* fn_1_3EB8 @ 0x3EB8 */
/* Aim reset without a timer: the same heading as fn_1_3A40 (+0x64, from the direction to the Vec at +0x28), flag
 * +0x70 set, and the delegate at +0x84 reset to the default data_4AC. */
void fn_1_3EB8(u8 *thisP)
{
    Vec dir; Vec ref; Vec out; f32 ang;

    dir = *(Vec *)(thisP + 0x28);
    ref = *(Vec *)((u8 *)&lbl_1_rodata_3E4);
    ang = lbl_1_rodata_384;
    PSVECSubtract(&ref, &dir, &dir);
    if (lbl_1_rodata_384 != dir.x || lbl_1_rodata_384 != dir.y || lbl_1_rodata_384 != dir.z) {
        PSVECNormalize(&dir, &dir);
    }
    ang = lbl_1_rodata_3C0 * (atan2(dir.x, dir.z) / lbl_1_rodata_3C8);
    *(f32 *)(thisP + 0x64) = ang;
    *(u8 *)(thisP + 0x70) = 1;
    out = *(Vec *)((u8 *)&lbl_1_data_4AC);
    *(Vec *)(thisP + 0x84) = out;
}

/* fn_1_400C @ 0x400C */
/* State: if the round was decided (state +0x169) plays motion 0x71000B once, then switches to data_4B8. */
#pragma dont_inline off
void fn_1_400C(M735RUNNER *thisP)
{
    u8 *state = M735StateGet();
    M784DELEGATE cbTmp;

    if (state[0x169] != 0) {
        fn_1_28C1C(thisP->model, 0x71000B, 8.0f, 8.0f, 0);
    }
    cbTmp = *(M784DELEGATE *)lbl_1_data_4B8;
    thisP->cb = cbTmp;
}
#pragma dont_inline reset

extern f32 lbl_1_rodata_3E0;
extern M784DELEGATE lbl_1_data_4C4;
extern M784DELEGATE lbl_1_data_4D0;
extern M784DELEGATE lbl_1_data_4DC;

/* fn_1_40D0 @ 0x40D0 */
/* State handler (message type at +4). Type 3 starts motion 0x710007 (state at +0x6C <= 2) or 0x710008, sets the frame
 * count from fn_2A8BC, appends the list at +0x78 to the walker at +0x28 and resets the delegate to data_4C4. Type 4
 * starts motion 0x710006 and sets the delegate to data_4D0, type 6 sets it to data_4DC; both only while the state at
 * +0x6C is <= 2. Type 5 does nothing. */
void fn_1_40D0(u8 *thisP, M784MSG *msg)
{
    s32 frames;

    switch (msg->type) {
    case 3:
        if (*(s32 *)(thisP + 0x6C) <= 2) {
            fn_1_28B28((M735MOTMODEL *)(thisP + 0x10), 0x710007, 0x40000001);
        } else {
            fn_1_28B28((M735MOTMODEL *)(thisP + 0x10), 0x710008, 0x40000001);
        }
        frames = (s32)SecToFramesF32(fn_1_2A8BC(lbl_1_rodata_3DC, lbl_1_rodata_3E0));
        *(s32 *)(thisP + 0x74) = frames;
        fn_1_11338(thisP + 0x28, thisP + 0x78);
        M784_SET_CB(*(M784DELEGATE *)(thisP + 0x84), lbl_1_data_4C4);
        break;
    case 4:
        if (*(s32 *)(thisP + 0x6C) <= 2) {
            fn_1_28C1C((M735MOTMODEL *)(thisP + 0x10), 0x710006, lbl_1_rodata_3D4, lbl_1_rodata_3D4, 0x40000001);
            M784_SET_CB(*(M784DELEGATE *)(thisP + 0x84), lbl_1_data_4D0);
        }
        break;
    case 6:
        if (*(s32 *)(thisP + 0x6C) <= 2) {
            M784_SET_CB(*(M784DELEGATE *)(thisP + 0x84), lbl_1_data_4DC);
        }
        break;
    default:
        break;
    }
}

/* fn_1_42AC @ 0x42AC */
extern Vec lbl_1_data_458;
/* Appends 65 points of an arc (angles a..b in degrees) around the center to the vector. */
extern f64 lbl_1_rodata_3F0;
extern f64 lbl_1_rodata_3F8;
/* Blend of two values at step i of 64. */
static inline f32 M735Blend64(const f32 *a, const f32 *b, s32 i)
{
    return (1.0 - i / 64.0) * *a + (i / 64.0) * *b;
}
#pragma dont_inline off
void fn_1_42AC(M735RUNNER *thisP, M784VEC *list, f32 a, f32 b)
{
    Vec p; s32 i; f32 rad; Vec *end; u8 **pd;

    p.x = thisP->pos.x;
    p.y = thisP->pos.y;
    p.z = thisP->pos.z;
    for (i = 0; i <= 0x40; i++) {
        rad = lbl_1_rodata_3C8 * M735Blend64(&a, &b, i) / lbl_1_rodata_3C0;
        p.x = lbl_1_data_458.x + thisP->radius * cos(rad);
        p.z = lbl_1_data_458.z + thisP->radius * sin(rad);
        pd = (u8 **)&list->data;
        end = (Vec *)(*pd + list->count * 0xC);
        fn_1_5544(list, end, 1, &p);
    }
}
#pragma dont_inline reset

/* fn_1_44DC @ 0x44DC */
/* Ring marker constructor: base classes, vtables, position, team, and its sprite model layer. */
u8 *fn_1_44DC(u8 *thisP, Vec *pos, s32 team)
{
    u8 *o = thisP;
    u8 *m;
    u8 *m2;
    ANIMDATA *a1;
    ANIMDATA *a2;
    ANIMDATA *a3;
    s16 mdl;
    s16 mdl2;

    fn_1_20CF8(o, 2);
    fn_1_2328C((struct M784Hook_s *)(o + 0x10));
    *(void **)(o + 8) = lbl_1_data_50C;
    *(void **)(o + 0x14) = lbl_1_data_50C + 0x10;
    *(void **)(thisP + 8) = lbl_1_data_4E8;
    *(void **)(thisP + 0x14) = lbl_1_data_4E8 + 0x10;
    *(Vec *)(thisP + 0x18) = *pos;
    *(s32 *)(thisP + 0x24) = team;
    a1 = HuSprAnimRead(HuDataSelHeapReadNum(0x710012, 0x10000000, 2));
    a2 = a1;
    a3 = a2;
    *(ANIMDATA **)(thisP + 0x28) = a3;
    m = thisP;
    if (m != 0) {
        m += 0x10;
    }
    m2 = m;
    mdl = (s32)*(s16 *)m2;
    mdl2 = mdl;
    Hu3DModelLayerSet(mdl2, 2);
    return thisP;
}

/* fn_1_4460 @ 0x4460 */
/* Per-frame update of a model with an eased float: refreshes the target when idle, eases +0xC toward it and moves
 * the model. */
void fn_1_4460(u8 *thisP)
{
    if (thisP[0x70] == 0) {
        fn_1_11538(thisP + 0x28);
        *(f32 *)(thisP + 0x64) = fn_1_11290(thisP + 0x28);
    }
    fn_1_4B38(thisP + 0x54, *(f32 *)(thisP + 0x64), 0.1);
    fn_1_271D8((M784MODELREC *)(thisP + 0x10), (Vec *)(thisP + 0x28));
    fn_1_272F8((M784MODELREC *)(thisP + 0x10), fn_1_4C30(thisP + 0x54));
}

/* fn_1_45DC (m784 twin fn_1_20D8) */
#pragma dont_inline reset
M784TRAIL *fn_1_45DC(M784TRAIL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_4E8;
        thisP->vtbl14 = lbl_1_data_4E8 + 0x10;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_50C;
            thisP->vtbl14 = lbl_1_data_50C + 0x10;
            fn_1_232E0((struct M784Hook_s *)thisP->sub10, 0);
            fn_1_20DD4(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_4680 (m784 twin fn_1_1290) */
void *fn_1_4680(a) void *a;
{
    return a;
}

/* fn_1_4684 (m784 twin fn_1_A3C8) */
void fn_1_4684(M784SPOT *thisP, Mtx cam)
{
    Mtx m1;
    Mtx m2;

    PSMTXTrans(m1, thisP->pos.x, thisP->pos.y, thisP->pos.z);
    PSMTXRotRad(m2, 'x', 0.0f);
    PSMTXConcat(m1, m2, m2);
    PSMTXConcat(cam, m2, m2);
    GXLoadPosMtxImm(m2, 0);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    HuSprTexLoad(thisP->anim, 0, 0, 0, 0, 1);
    GXSetCullMode(GX_CULL_NONE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetZCompLoc(GX_TRUE);
    GXSetAlphaUpdate(GX_TRUE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    {
        GXColor color = { 0x00, 0x00, 0x20, 0xA0 };

        GXSetTevColor(GX_TEVREG0, color);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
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
        GXWGFifo.f32 = -lbl_1_bss_88;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = lbl_1_bss_88;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = lbl_1_bss_88;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = lbl_1_bss_88;
        GXWGFifo.f32 = 1.0f;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = lbl_1_bss_88;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = -lbl_1_bss_88;
        GXWGFifo.f32 = 1.0f;
        GXWGFifo.f32 = 1.0f;
        GXWGFifo.f32 = -lbl_1_bss_88;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = -lbl_1_bss_88;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = 1.0f;
    }
}

/* fn_1_4AB4 (m784 twin fn_1_1290) */
void *fn_1_4AB4(a) void *a;
{
    return a;
}

/* fn_1_4AB8 (m784 twin fn_1_1210) */
M784MARK *fn_1_4AB8(M784MARK *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_50C;
        thisP->vtbl14 = lbl_1_data_50C + 0x10;
        fn_1_232E0((struct M784Hook_s *)thisP->sub10, 0);
        fn_1_20DD4(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_4B38 @ 0x4B38 */
/* Eased value: value += scale * step(dt), clamped by fn_1_4B94. */
void fn_1_4B38(u8 *thisP, f32 dt, f64 scale)
{
    *(f32 *)(thisP + 0xC) = fn_1_4B94(thisP, *(f32 *)(thisP + 0xC) + scale * fn_1_4D9C(thisP, dt));
}

/* fn_1_4B94 @ 0x4B94 */
/* Wraps a value into the range [min, max) of a wrapping range object (min +0, max +4, span +8). */
typedef struct M737Wrap_s {
    /* 0x0 */ f32 min;
    /* 0x4 */ f32 max;
    /* 0x8 */ f32 len;
    /* 0xC */ f32 val;
} M735WRAP;

#pragma dont_inline on

/* fn_1_4B94 @ 0x4B94 */
/* Wraps a value into the range [min, max) of a wrapping range object (min +0, max +4, span +8). */
f32 fn_1_4B94(u8 *thisP, f32 v)
{
    if (v < *(f32 *)(thisP + 0)) {
        return *(f32 *)(thisP + 4) - (f32)fmod(*(f32 *)(thisP + 0) - v, *(f32 *)(thisP + 8));
    }
    if (v >= *(f32 *)(thisP + 4)) {
        return *(f32 *)(thisP + 0) + (f32)fmod(v - *(f32 *)(thisP + 4), *(f32 *)(thisP + 8));
    }
    return v;
}
#pragma dont_inline off


#pragma dont_inline reset
/* fn_1_4C30 @ 0x4C30 */
f32 fn_1_4C30(u8 *thisP)
{
    return *(f32 *)(thisP + 0xC);
}


/* fn_1_4C38 @ 0x4C38 */
/* Wrapping range constructor: orders the two bounds, stores the span and the wrapped start value at +0xC. */
#pragma dont_inline on
u8 * fn_1_4C38(u8 *thisP, f32 a, f32 b, f32 start)
{
    f32 lo = a < b ? a : b;
    f32 hi;
    f32 val;

    ((M735WRAP *)thisP)->min = lo;
    hi = a > b ? a : b;
    ((M735WRAP *)thisP)->max = hi;
    ((M735WRAP *)thisP)->len = ((M735WRAP *)thisP)->max - ((M735WRAP *)thisP)->min;
    if (start < ((M735WRAP *)thisP)->min) {
        val = ((M735WRAP *)thisP)->max - (f32)fmod(((M735WRAP *)thisP)->min - start, ((M735WRAP *)thisP)->len);
    } else if (start >= ((M735WRAP *)thisP)->max) {
        val = ((M735WRAP *)thisP)->min + (f32)fmod(start - ((M735WRAP *)thisP)->max, ((M735WRAP *)thisP)->len);
    } else {
        val = start;
    }
    ((M735WRAP *)thisP)->val = val;
    return ((M735WRAP *)thisP);
}
#pragma dont_inline off


#pragma dont_inline reset
/* fn_1_4D9C @ 0x4D9C */
f32 fn_1_4D9C(u8 *thisP, f32 dt)
{
    return fn_1_4DD8(thisP, *(f32 *)(thisP + 0xC), dt);
}


/* fn_1_4DD8 @ 0x4DD8 */
/* Shortest signed distance from `from` to `to` on the wrapping range. */
extern f32 lbl_1_rodata_418;
extern f32 lbl_1_rodata_384;
#pragma dont_inline on
f32 fn_1_4DD8(M726WRAP *w, f32 a, f32 b)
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
    if (d < lbl_1_rodata_384) {
        t = -d;
    } else {
        t = d;
    }
    ad = t;
    if (ad < w->len * lbl_1_rodata_418) {
        r = d;
    } else {
        r = (w->len - ad) * ((d < lbl_1_rodata_384) ? 1 : -1);
    }
    return r;
}
#pragma dont_inline off


#pragma dont_inline reset
/* fn_1_4FF0 @ 0x4FF0 */
void fn_1_4FF0(void)
{
    lbl_1_bss_70 = 0.27240694f;
    lbl_1_bss_74 = 150.0f;
    lbl_1_bss_78 = 30.000002f;
    lbl_1_bss_7C = 100.0f;
    lbl_1_data_398[0] = 0.0f;
    lbl_1_data_398[1] = 0.0f;
    lbl_1_data_398[2] = -692.3f;
    lbl_1_data_398[3] = 176.7f;
    lbl_1_data_398[4] = 0.0f;
    lbl_1_data_398[5] = -515.5f;
    lbl_1_data_398[6] = 353.5f;
    lbl_1_data_398[7] = 0.0f;
    lbl_1_data_398[8] = -338.7f;
    lbl_1_data_398[9] = 530.3f;
    lbl_1_data_398[10] = 0.0f;
    lbl_1_data_398[11] = -162.0f;
    lbl_1_data_398[12] = -176.7f;
    lbl_1_data_398[13] = 0.0f;
    lbl_1_data_398[14] = -515.5f;
    lbl_1_data_398[15] = 0.0f;
    lbl_1_data_398[16] = 0.0f;
    lbl_1_data_398[17] = -338.7f;
    lbl_1_data_398[18] = 176.7f;
    lbl_1_data_398[19] = 0.0f;
    lbl_1_data_398[20] = -162.0f;
    lbl_1_data_398[21] = 353.5f;
    lbl_1_data_398[22] = 0.0f;
    lbl_1_data_398[23] = 14.7f;
    lbl_1_data_398[24] = -353.5f;
    lbl_1_data_398[25] = 0.0f;
    lbl_1_data_398[26] = -338.7f;
    lbl_1_data_398[27] = -176.7f;
    lbl_1_data_398[28] = 0.0f;
    lbl_1_data_398[29] = -162.0f;
    lbl_1_data_398[30] = 0.0f;
    lbl_1_data_398[31] = 0.0f;
    lbl_1_data_398[32] = 14.7f;
    lbl_1_data_398[33] = 176.7f;
    lbl_1_data_398[34] = 0.0f;
    lbl_1_data_398[35] = 191.5f;
    lbl_1_data_398[36] = -530.3f;
    lbl_1_data_398[37] = 0.0f;
    lbl_1_data_398[38] = -162.0f;
    lbl_1_data_398[39] = -353.5f;
    lbl_1_data_398[40] = 0.0f;
    lbl_1_data_398[41] = 14.7f;
    lbl_1_data_398[42] = -176.7f;
    lbl_1_data_398[43] = 0.0f;
    lbl_1_data_398[44] = 191.5f;
    lbl_1_data_398[45] = 0.0f;
    lbl_1_data_398[46] = 0.0f;
    lbl_1_data_398[47] = 368.30002f;
    lbl_1_bss_80 = 140.0f;
    lbl_1_bss_84 = 1400.0f;
    lbl_1_bss_88 = 60.000004f;
}


/* fn_1_551C @ 0x551C */
asm void fn_1_551C(...)
{
    nofralloc
    subi r3, r3, 0x20
    b fn_1_40D0
}


/* fn_1_5524 @ 0x5524 */
asm void fn_1_5524(...)
{
    nofralloc
    subi r3, r3, 0x20
    b fn_1_3788
}


/* fn_1_552C (m784 twin fn_1_12F8) */
asm void fn_1_552C(...)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_4AB8
}


/* fn_1_5534 (m784 twin fn_1_12F8) */
asm void fn_1_5534(...)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_4684
}


/* fn_1_553C (m784 twin fn_1_12F8) */
asm void fn_1_553C(...)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_45DC
}


/* fn_1_5544 (m784 twin fn_1_1348C) */
#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_5544 {
extern "C" char lbl_1_data_56D[];
extern "C" char lbl_1_data_550[];
extern "C" void fn_1_5544(__vector<__vec3, lbl_1_data_56D> *self, __vec3 *position, u32 count, const __vec3 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_550);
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
            __vector<__vec3, lbl_1_data_56D> temporary(self->allocator_ref());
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


/* fn_1_5B38 (m784 twin fn_1_13CA4) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_5B38 {
extern "C" void fn_1_5B38(__vector<__vec3> *self)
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

/* fn_1_5B94 (m784 twin fn_1_13D00) */
#pragma cplusplus on
namespace std {
namespace __fn_1_5B94 {
extern "C" __vector<__vec3> *fn_1_5B94(__vector<__vec3> *self, s16 flags)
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

/* fn_1_5C38 @ 0x5C38 */
/* List erase of the range [*first, *last): unlinks the nodes, deletes them one by one, decrements the count
 * at +0 of the list and returns the iterator to the end of the range in *out. */
#pragma cplusplus on
namespace std {
namespace __fn_1_5C38 {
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
extern "C" __list_iterator fn_1_5C38(__pointer_list *self, __list_iterator first, __list_iterator last)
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


extern u8 lbl_1_data_654[];
extern u8 lbl_1_data_648[];
extern f32 lbl_1_rodata_4B8;
void fn_1_622C(u8 *thisP);
void fn_1_65F4(M735STATE *thisP);
/* fn_1_5D14 @ 0x5D14 */
/* Game state constructor: singleton pointer bss_14, three zeroed lists (+0x10, +0x1C, +0x28), the item list at +0x370 (fn_1_6FE4),
 * the start tables (fn_1_622C, fn_1_6540, fn_1_65F4), the counters, the timer at +0x36C, the list erase of +0x370 and both
 * scores at +0x37C/+0x380 set to 8. */
#pragma cplusplus on
namespace std {
namespace __fn_1_5D14 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
extern "C" __list_iterator fn_1_6E80(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
struct __pointer_list {
    u32 count;
    __link anchor;
    __link &tail() { return anchor; }
    __link *end() { return &tail(); }
    void clear() { fn_1_6E80(this, tail().next, end()); }
};
#pragma dont_inline off
extern "C" void *fn_1_5D14(u8 *obj)
{
    M784INTVEC *v0;
    M784INTVEC *v1;
    M784INTVEC *v2;
    u8 *l0;
    s32 frames;
    u8 *l1;
    s32 i;

    fn_1_20CF8(obj, 4);
    {
        u8 *p = obj + 0x10;

        if (p != 0) {
            p -= 0x10;
        }
        lbl_1_bss_14 = (GAMESHELL *)p;
    }
    *(void **)(obj + 8) = lbl_1_data_654;
    v0 = (M784INTVEC *)(obj + 0x10);
    {
        M784INTVEC *w = v0;

        w->unk0 = 0;
        w->count = 0;
        w->data = 0;
    }
    v1 = (M784INTVEC *)(obj + 0x1C);
    {
        M784INTVEC *w = v1;

        w->unk0 = 0;
        w->count = 0;
        w->data = 0;
    }
    v2 = (M784INTVEC *)(obj + 0x28);
    {
        M784INTVEC *w = v2;

        w->unk0 = 0;
        w->count = 0;
        w->data = 0;
    }
    *(s32 *)(obj + 0x36C) = 0;
    l0 = obj + 0x370;
    l1 = l0;
    fn_1_6FE4(l1);
    fn_1_622C(obj);
    fn_1_6540(obj);
    fn_1_65F4((M735STATE *)obj);
    *(s32 *)(obj + 0x104) = 99;
    *(s32 *)(obj + 0x108) = 0;
    *(s32 *)(obj + 0x10C) = 0;
    *(s32 *)(obj + 0x150) = 0;
    *(s32 *)(obj + 0x154) = 0;
    frames = SecToFramesF32(1.0f);
    *(s32 *)(obj + 0x36C) = frames;
    ((__pointer_list *)(obj + 0x370))->clear();
    *(u8 *)(obj + 0x169) = 0;
    *(u8 *)(obj + 0x168) = 0;
    for (i = 0; i < 2; i++) {
        *(s32 *)(obj + 0x37C + i * 4) = 8;
    }
    M784_SET_CB(*(M784DELEGATE *)(obj + 0x384), (*(M784DELEGATE *)lbl_1_data_648));
    return obj;
}
#pragma dont_inline reset
class __done;
}
}
#pragma cplusplus reset

/* fn_1_5F00 @ 0x5F00 */
/* List destructor: erases every node ([first, sentinel)), then deletes the list. */
void * fn_1_5F00(M753LIST *thisP, s16 del)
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

                fn_1_6E80(&out, thisP, pb, pe);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_5F98 @ 0x5F98 */
#pragma cplusplus on
namespace std {
namespace __fn_1_5F98 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
extern "C" __list_iterator fn_1_6E80(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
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
    void clear() { fn_1_6E80(this, tail().next, end()); }
};
extern "C" __list_iterator fn_1_6E80(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
extern "C" __pointer_list *fn_1_5F98(__pointer_list *self, s16 mode)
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


/* fn_1_61D8 @ 0x61D8 */
/* One simulation step of a game object (the five sub steps), then counts the frame. */
void fn_1_61D8(u8 *thisP)
{
    fn_1_67B8(thisP);
    fn_1_68B8(thisP);
    fn_1_68BC(thisP);
    fn_1_6970(thisP);
    (*(s32 *)(thisP + 0x10C))++;
}

/* fn_1_622C @ 0x622C */
/* Takes the four actors from fn_1_21944(1): copies each actor's state into the slot entry at +0x34 + id*0x34 (id at +0x1C)
 * and appends the actor to the vector at +0x10. */
/* The walker object's fields its getters read. */
typedef struct M735WalkerView_s {
    /* 0x00 */ u8 unk0[0x1C];
    /* 0x1C */ s32 slot;
    /* 0x20 */ u8 unk20[0x24];
    /* 0x44 */ Vec pos;
    /* 0x50 */ u8 unk50[0x18];
    /* 0x68 */ MGPLAYER *mgPlayer;
    /* 0x6C */ u8 unk6C[0x28];
    /* 0x94 */ s32 unk94;
} M735WALKERVIEW;
void fn_1_622C(u8 *thisP)
{
    M784INTVEC list;
    Vec p;
    u8 *volatile actor;
    s32 volatile c1;
    s32 volatile c2;
    s32 volatile e1;
    s32 volatile e2;
    s32 volatile f1;
    s32 volatile f2;
    s32 volatile g1;
    s32 volatile g2;
    s32 *volatile posv;
    u8 *rec;
    s32 i;
    M735WALKERVIEW *a1;
    M735WALKERVIEW *a2;
    M735WALKERVIEW *a4;
    M735WALKERVIEW *a5;
    M735WALKERVIEW *a3;
    u8 **pb;
    s32 *pv;
    s32 id;
    M784INTVEC *lp;
    u8 *a6;
    u8 **pa;
    M784INTVEC *lp2;

    lp = &list;
    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = 0;
    fn_1_21944(1, &list);
    for (i = 0; i < 4; i++) {
        pa = (u8 **)list.data + i;
        pb = pa;
        actor = *pb;
        a1 = (M735WALKERVIEW *)actor;
        c1 = a1->slot;
        c2 = c1;
        id = c2;
        rec = thisP + 0x34 + id * 0x34;
        a2 = (M735WALKERVIEW *)actor;
        e1 = (s32)a2->mgPlayer;
        e2 = e1;
        *(s32 *)rec = e2;
        a3 = (M735WALKERVIEW *)actor;
        p = a3->pos;
        *(f32 *)(rec + 4) = p.x;
        *(f32 *)(rec + 8) = p.y;
        *(f32 *)(rec + 0xC) = p.z;
        rec[0x30] = 0;
        rec[0x31] = actor[0x40];
        *(s32 *)(rec + 0x10) = *(s32 *)(actor + 0x18);
        *(s32 *)(rec + 0x18) = *(s32 *)(actor + 0x24);
        a4 = (M735WALKERVIEW *)actor;
        f1 = a4->slot;
        f2 = f1;
        *(s32 *)(rec + 0x14) = f2;
        *(s32 *)(rec + 0x1C) = *(s32 *)(actor + 0x28);
        *(s32 *)(rec + 0x24) = -1;
        a5 = (M735WALKERVIEW *)actor;
        g1 = a5->unk94;
        g2 = g1;
        *(s32 *)(rec + 0x20) = g2;
        *(s32 *)(rec + 0x28) = 0;
        rec[0x32] = 0;
        *(s32 *)(rec + 0x2C) = fn_1_2A7D8() % 180;
        pv = (s32 *)(thisP + 0x18);
        posv = (s32 *)(*(u8 **)pv + *(s32 *)(thisP + 0x14) * 4);
        VecInsert((M784INTVEC *)(thisP + 0x10), posv, 1, (s32 *)&actor);
    }
    if (list.data != 0) {
        a6 = (u8 *)list.data;
        OpDelete(a6);
    }
}

extern f32 lbl_1_rodata_4BC;
/* fn_1_65F4 @ 0x65F4 */
/* Takes the four actors from fn_1_21944(5): writes each actor's position pair into the slot array at +0x2EC (stride 0x20)
 * and appends the slot to the vector at +0x28. */
/* The spot object's fields its getters read. */
typedef struct M735SpotView_s {
    /* 0x00 */ u8 unk0[0x40];
    /* 0x40 */ f32 radius;
    /* 0x44 */ u8 unk44[8];
    /* 0x4C */ Vec pos;
    /* 0x58 */ u8 unk58[0x30];
    /* 0x88 */ Vec dir;
} M735SPOTVIEW;
static inline void M735VecSet(Vec *v, f32 x, f32 y, f32 z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}
#pragma dont_inline off
void fn_1_65F4(M735STATE *thisP)
{
    M784INTVEC list;
    Vec p1;
    Vec p2;
    u8 *actor;
    s32 i;
    M735SPOTSLOT *rec;
    M784INTVEC *lp2;
    M735SPOTVIEW *a3;
    M735SPOTVIEW *a1;
    M735SPOTVIEW *a2;
    u8 **pb;
    s32 *pv;
    M784INTVEC *lp;
    s32 *a6;
    u8 **pa;
    s32 *pos;
    f32 f1;
    f32 f2;

    lp = &list;
    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = 0;
    fn_1_21944(5, &list);
    for (i = 0; i < 4; i++) {
        rec = &thisP->spot[i];
        pa = (u8 **)list.data + i;
        pb = pa;
        actor = *pb;
        M735VecSet(&thisP->spot[i].pos, 0.0f, 0.0f, 0.0f);
        a1 = (M735SPOTVIEW *)actor;
        p1 = a1->pos;
        rec->pos.x = p1.x;
        rec->pos.y = p1.y;
        rec->pos.z = p1.z;
        a2 = (M735SPOTVIEW *)actor;
        p2 = a2->dir;
        rec->dir.x = p2.x;
        rec->dir.y = p2.y;
        rec->dir.z = p2.z;
        a3 = (M735SPOTVIEW *)actor;
        f1 = a3->radius;
        f2 = f1;
        rec->radius = f2;
        rec->unk18 = 0;
        pv = (s32 *)((u8 *)thisP + 0x30);
        pos = (s32 *)(*(u8 **)pv + *(s32 *)((u8 *)thisP + 0x2C) * 4);
        VecInsert((M784INTVEC *)((u8 *)thisP + 0x28), pos, 1, (s32 *)&actor);
    }
    if (list.data != 0) {
        a6 = list.data;
        OpDelete(a6);
    }
}
#pragma dont_inline reset

/* fn_1_6420 (m784 twin fn_1_46BC) */
#pragma dont_inline reset
#pragma dont_inline reset
M784INTVEC *fn_1_6420(M784INTVEC *thisP, s16 del)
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

/* fn_1_64B4 (m784 twin fn_1_4750) */
M784INTVEC *fn_1_64B4(M784INTVEC *thisP, s16 del)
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

/* fn_1_6028 @ 0x6028 */
/* State destructor: erases the item list at +0x370 (fn_1_6E80), frees the data of the vectors at +0x10, +0x1C and
 * +0x28 (M784VEC data at +8 of each), clears bss_14, runs fn_1_20DD4 and deletes the object when del > 0. The
 * repeated `x != 0` tests are the nested null checks of the generated destructor. */
#pragma push
#pragma dont_inline off
u8 *fn_1_6028(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        u8 *endp; u8 *firstp; u8 *res;
        M735LINK *f0; u8 **a; u8 **b; u8 **a2; u8 **b2; u8 **a3; u8 **b3;
        u8 *d; u8 *d2; u8 *d3; u8 *f1; u8 *e1; u8 *e0; u8 **pe; u8 **pf;

        *(void **)(thisP + 8) = (void *)lbl_1_data_654;
        if (thisP + 0x370 != 0) {
            if (thisP + 0x370 != 0) {
                if (thisP + 0x370 != 0) {
                    e0 = thisP + 0x374; e1 = e0;
                    endp = e1; pe = &endp;
                    f0 = (M735LINK *)(thisP + 0x374); f1 = (u8 *)f0->next;
                    firstp = f1; pf = &firstp;
                    fn_1_6E80(&res, thisP + 0x370, pf, pe);
                }
            }
        }
        if (thisP + 0x28 != 0) {
            if (thisP + 0x28 != 0) {
                if (thisP + 0x28 != 0) {
                    a = (u8 **)(thisP + 0x30);
                    if (*a != 0) {
                        b = (u8 **)(thisP + 0x30);
                        d = *b;
                        OpDelete(d);
                    }
                }
            }
        }
        if (thisP + 0x1C != 0) {
            if (thisP + 0x1C != 0) {
                if (thisP + 0x1C != 0) {
                    a2 = (u8 **)(thisP + 0x24);
                    if (*a2 != 0) {
                        b2 = (u8 **)(thisP + 0x24);
                        d2 = *b2;
                        OpDelete(d2);
                    }
                }
            }
        }
        if (thisP + 0x10 != 0) {
            if (thisP + 0x10 != 0) {
                if (thisP + 0x10 != 0) {
                    a3 = (u8 **)(thisP + 0x18);
                    if (*a3 != 0) {
                        b3 = (u8 **)(thisP + 0x18);
                        d3 = *b3;
                        OpDelete(d3);
                    }
                }
            }
        }
        if (thisP + 0x10 != 0) {
            lbl_1_bss_14 = 0;
        }
        fn_1_20DD4(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma pop

/* fn_1_6540 @ 0x6540 */
/* Initializes the 16 item records of the game state (+0x16C, 0x18 each) from the position table data_588, the
 * kind table at rodata_468, and clears their flag bytes (+0x158). */
void fn_1_6540(u8 *state)
{
    s32 i;

    for (i = 0; i < 16; i++) {
        u8 *e = state + i * 0x18 + 0x16C;

        *(f32 *)(e + 0) = ((Vec *)lbl_1_data_588)[i].x;
        *(f32 *)(e + 4) = ((Vec *)lbl_1_data_588)[i].y;
        *(f32 *)(e + 8) = ((Vec *)lbl_1_data_588)[i].z;
        *(f32 *)(e + 0x14) = 0.0f;
        *(s32 *)(e + 0x10) = lbl_1_rodata_468[i];
        ((M735STATE *)state)->spotUsed[i] = 0;
    }
}

/* fn_1_67B8 @ 0x67B8 */
/* Collects the player actors (type 1), copies their positions into the player records and counts the active ones. */
void fn_1_67B8(u8 *thisP)
{
    M784INTVEC l;
    M784INTVEC *pl2;
    s32 i;
    u8 *ent;
    u8 *obj;
    s32 **pp2;
    s32 idx2;
    M784INTVEC *pl;
    s32 *d;
    s32 **pp;
    s32 idx;
    Vec v;

    pl = &l;
    pl2 = pl;
    pl2->unk0 = 0;
    pl2->count = 0;
    *(s32 *)&pl2->data = 0;
    fn_1_21944(1, &l);
    *(s32 *)(thisP + 0x154) = 0;
    for (i = 0; i < 4; i++) {
        pp = (s32 **)(l.data + i);
        pp2 = pp;
        obj = *(u8 **)pp2;
        idx = *(s32 *)(obj + 0x1C);
        idx2 = idx;
        ent = (u8 *)(idx2 * 0x34 + 0x34);
        ent = thisP + (s32)ent;
        v = *(Vec *)(obj + 0x44);
        *(f32 *)(ent + 4) = v.x;
        *(f32 *)(ent + 8) = v.y;
        *(f32 *)(ent + 0xC) = v.z;
        if (ent[0x32] != 0) {
            (*(s32 *)(thisP + 0x154))++;
        }
    }
    if (l.data != 0) {
        d = l.data;
        OpDelete(d);
    }
}

/* fn_1_68B8 (m784 twin fn_1_1290) */
void *fn_1_68B8(a) void *a;
{
    return a;
}

/* fn_1_68BC @ 0x68BC */
/* Collects the type 5 actors and walks the four 0x20 byte records at +0x2EC (no further use yet). */
void fn_1_68BC(u8 *volatile thisP)
{
    M784INTVEC list;
    M784INTVEC *lp;
    M784INTVEC *lq;
    u8 *volatile rec;
    u8 *volatile actor;
    s32 *d;
    u8 **pp;
    u8 **pq;
    s32 i;

    lp = &list;
    lq = lp;
    lq->unk0 = 0;
    lq->count = 0;
    lq->data = 0;
    fn_1_21944(5, &list);
    for (i = 0; i < 4; i++) {
        rec = thisP + i * 0x20 + 0x2EC;
        pp = (u8 **)(list.data + i);
        pq = pp;
        actor = *pq;
    }
    if (list.data != 0) {
        d = list.data;
        OpDelete(d);
    }
}

/* fn_1_6970 @ 0x6970 */
/* Counts the start delay (+0x36C) down; when it reaches 0 sets the entry of player +0x374 and re-arms the delay. */
void fn_1_6970(u8 *thisP)
{
    M735PLAYER *rec;
    u32 *a;
    u8 *b;
    u8 *c;
    u8 *m;
    s32 slot;
    s32 t;
    s32 o;
    s32 *kp;
    s32 k;
    u8 **pe;
    u8 done;

    a = (u32 *)(thisP + 0x370);
    if (*a != 0) {
        done = 0;
        if (*(s32 *)(thisP + 0x36C) > 0) {
            if (--*(s32 *)(thisP + 0x36C) == 0) {
                done = 1;
            }
        }
        if (done != 0) {
            b = thisP + 0x374;
            c = *(u8 **)(b + 4) + 8;
            slot = *(s32 *)c;
            rec = (M735PLAYER *)(thisP + slot * 0x34 + 0x34);
            rec->active = 1;
            t = (s32)SecToFramesF32(1.0f);
            *(s32 *)(thisP + 0x36C) = t;
            m = thisP + 0x374;
            o = *(s32 *)(m + 4);
            k = o;
            kp = &k;
            fn_1_6F5C(&pe, thisP + 0x370, (u8 **)kp);
        }
    }
}

/* fn_1_6A48 @ 0x6A48 */
/* Element lookup in the int vector at state + 0x10. */
s32 fn_1_6A48(u8 *state, s32 index)
{
    s32 *p = fn_1_7598((M784INTVEC *)(state + 0x10), index);

    return *p;
}

/* fn_1_6A8C (m784 twin fn_1_1290) */
void *fn_1_6A8C(a) void *a;
{
    return a;
}

/* fn_1_6A90 (m784 twin fn_1_1290) */
void *fn_1_6A90(a) void *a;
{
    return a;
}

/* fn_1_6A94 (m784 twin fn_1_1290) */
void *fn_1_6A94(a) void *a;
{
    return a;
}

/* fn_1_6A98 @ 0x6A98 */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_6A98 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
extern "C" __list_iterator fn_1_6E80(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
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
    void clear() { fn_1_6E80(this, tail().next, end()); }
};
extern "C" __list_iterator fn_1_6E80(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
extern "C" __pointer_list *fn_1_6A98(__pointer_list *self, s16 mode)
{
    if (self) {
        fn_1_6E80(self, self->tail().next, self->end());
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

/* fn_1_6B20 (m784 twin fn_1_46BC) */
M784INTVEC *fn_1_6B20(M784INTVEC *thisP, s16 del)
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

/* fn_1_6BB4 (m784 twin fn_1_4750) */
M784INTVEC *fn_1_6BB4(M784INTVEC *thisP, s16 del)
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

/* fn_1_6C40 (m784 twin fn_1_46BC) */
M784INTVEC *fn_1_6C40(M784INTVEC *thisP, s16 del)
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

/* fn_1_6CD4 (m784 twin fn_1_4750) */
M784INTVEC *fn_1_6CD4(M784INTVEC *thisP, s16 del)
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

/* fn_1_6D60 (m784 twin fn_1_46BC) */
M784INTVEC *fn_1_6D60(M784INTVEC *thisP, s16 del)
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

/* fn_1_6DF4 (m784 twin fn_1_4750) */
M784INTVEC *fn_1_6DF4(M784INTVEC *thisP, s16 del)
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

/* fn_1_6E80 @ 0x6E80 */
/* List erase of the range [*first, *last): unlinks the nodes, deletes them one by one, decrements the count
 * at +0 of the list and returns the iterator to the end of the range in *out. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_6E80 {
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
extern "C" __list_iterator fn_1_6E80(__pointer_list *self, __list_iterator first, __list_iterator last)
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

/* fn_1_6F5C @ 0x6F5C */
/* List erase of one node (doubly linked, count at +0 of the list): advances the iterator and returns it. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_6F5C {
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
extern "C" __list_iterator fn_1_6F5C(__pointer_list *self, __list_iterator position)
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

#pragma dont_inline reset

/* fn_1_6FE4 @ 0x6FE4 */
/* Empty circular list: count 0, sentinel node (+4) pointing at itself. */
void fn_1_6FE4(u8 *thisP)
{
    u8 *node;
    u8 *n2;

    *(s32 *)thisP = 0;
    node = thisP + 4;
    n2 = node;
    *(u8 **)(n2 + 4) = n2;
    *(u8 **)n2 = n2;
}

/* fn_1_7018 @ 0x7018 */
void fn_1_7018(void)
{
    lbl_1_bss_90 = 0.27240694f;
    lbl_1_bss_94 = 150.0f;
    lbl_1_bss_98 = 30.000002f;
    lbl_1_bss_9C = 100.0f;
    lbl_1_data_588[0] = 0.0f;
    lbl_1_data_588[1] = 0.0f;
    lbl_1_data_588[2] = -692.3f;
    lbl_1_data_588[3] = 176.7f;
    lbl_1_data_588[4] = 0.0f;
    lbl_1_data_588[5] = -515.5f;
    lbl_1_data_588[6] = 353.5f;
    lbl_1_data_588[7] = 0.0f;
    lbl_1_data_588[8] = -338.7f;
    lbl_1_data_588[9] = 530.3f;
    lbl_1_data_588[10] = 0.0f;
    lbl_1_data_588[11] = -162.0f;
    lbl_1_data_588[12] = -176.7f;
    lbl_1_data_588[13] = 0.0f;
    lbl_1_data_588[14] = -515.5f;
    lbl_1_data_588[15] = 0.0f;
    lbl_1_data_588[16] = 0.0f;
    lbl_1_data_588[17] = -338.7f;
    lbl_1_data_588[18] = 176.7f;
    lbl_1_data_588[19] = 0.0f;
    lbl_1_data_588[20] = -162.0f;
    lbl_1_data_588[21] = 353.5f;
    lbl_1_data_588[22] = 0.0f;
    lbl_1_data_588[23] = 14.7f;
    lbl_1_data_588[24] = -353.5f;
    lbl_1_data_588[25] = 0.0f;
    lbl_1_data_588[26] = -338.7f;
    lbl_1_data_588[27] = -176.7f;
    lbl_1_data_588[28] = 0.0f;
    lbl_1_data_588[29] = -162.0f;
    lbl_1_data_588[30] = 0.0f;
    lbl_1_data_588[31] = 0.0f;
    lbl_1_data_588[32] = 14.7f;
    lbl_1_data_588[33] = 176.7f;
    lbl_1_data_588[34] = 0.0f;
    lbl_1_data_588[35] = 191.5f;
    lbl_1_data_588[36] = -530.3f;
    lbl_1_data_588[37] = 0.0f;
    lbl_1_data_588[38] = -162.0f;
    lbl_1_data_588[39] = -353.5f;
    lbl_1_data_588[40] = 0.0f;
    lbl_1_data_588[41] = 14.7f;
    lbl_1_data_588[42] = -176.7f;
    lbl_1_data_588[43] = 0.0f;
    lbl_1_data_588[44] = 191.5f;
    lbl_1_data_588[45] = 0.0f;
    lbl_1_data_588[46] = 0.0f;
    lbl_1_data_588[47] = 368.30002f;
    lbl_1_bss_A0 = 140.0f;
}

/* fn_1_7514 (m784 twin fn_1_4B10) */
M784INTVEC *fn_1_7514(M784INTVEC *thisP, s16 del)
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

/* fn_1_7598 (m784 twin fn_1_6C50) */
s32 *fn_1_7598(M784INTVEC *thisP, u32 idx)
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

/* VecInsert (m784 twin VecInsert) */
void VecInsert(M784INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val)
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
        M784INTVEC *volatile cp = vec;

        cp->unk0 = cap;
    }
}

/* fn_1_79C8 (m784 twin GameShell_Release) */
GAMESHELL *fn_1_79C8(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_14 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

extern f32 lbl_1_rodata_56C;
extern f32 lbl_1_rodata_570;
extern f32 lbl_1_rodata_574;
extern f32 lbl_1_rodata_578;
extern s32 lbl_1_rodata_560[];
extern u8 lbl_1_data_840[];
extern char lbl_1_data_84C[];
/* fn_1_7A24 @ 0x7A24 */
/* Model object constructor (one of the per-slot objects of fn_1_1B28): vtables at +8 and +0x20, model record at +0x10,
 * timers at +0x24/+0x28/+0x2C (frames), the position from data_780[slot], the delegate from data_840. */
void *fn_1_7A24(u8 *thisP, s32 slot)
{
    s32 t0;
    s32 t1;
    f32 *p;
    M784DELEGATE cbTmp;

    fn_1_20CF8(thisP, 5);
    fn_1_287AC(thisP + 0x10, 0x71000D);
    fn_1_1C43C(thisP + 0x20);
    *(void **)(thisP + 8) = lbl_1_data_8C4;
    *(void **)(thisP + 0x20) = lbl_1_data_8C4 + 0x10;
    t0 = (s32)SecToFramesF32(lbl_1_rodata_56C);
    *(s32 *)(thisP + 0x24) = t0;
    *(s32 *)(thisP + 0x28) = (s32)lbl_1_bss_BC;
    t1 = (s32)SecToFramesF32(lbl_1_rodata_570);
    *(s32 *)(thisP + 0x2C) = t1;
    *(s32 *)(thisP + 0x38) = slot;
    *(f32 *)(thisP + 0x40) = lbl_1_rodata_570;
    *(f32 *)(thisP + 0x44) = lbl_1_rodata_574;
    *(f32 *)(thisP + 0x48) = lbl_1_rodata_578;
    thisP[0x80] = 0;
    thisP[0x81] = 1;
    fn_1_1C544(thisP + 0x20, 0);
    fn_1_28A64(thisP + 0x10, lbl_1_rodata_560, 3);
    fn_1_270F0((M784MODELREC *)(thisP + 0x10), 0x40000002);
    fn_1_270B8((M784MODELREC *)(thisP + 0x10), 0x40000001);
    fn_1_28B28(thisP + 0x10, 0x71000E, 0x40000001);
    fn_1_2744C((struct M784ModelRec_s *)(thisP + 0x10), 2);
    p = (f32 *)((u8 *)lbl_1_data_780 + *(s32 *)(thisP + 0x38) * 0xC);
    *(f32 *)(thisP + 0x4C) = p[0];
    *(f32 *)(thisP + 0x50) = p[1];
    *(f32 *)(thisP + 0x54) = p[2];
    *(s32 *)(thisP + 0x3C) = 0;
    fn_1_271D8((M784MODELREC *)(thisP + 0x10), (Vec *)(thisP + 0x4C));
    fn_1_2744C((struct M784ModelRec_s *)(thisP + 0x10), 2);
    fn_1_270B8((M784MODELREC *)(thisP + 0x10), 1);
    fn_1_270F0((M784MODELREC *)(thisP + 0x10), 0x40000002);
    fn_1_270B8((M784MODELREC *)(thisP + 0x10), 0x40000001);
    *(M784NODE **)(thisP + 0x84) = fn_1_276E4((M784MODELREC *)(thisP + 0x10), lbl_1_data_84C);
    *(f32 *)(thisP + 0x88) = (*(f32 **)(thisP + 0x84))[7];
    *(f32 *)(thisP + 0x8C) = (*(f32 **)(thisP + 0x84))[8];
    *(f32 *)(thisP + 0x90) = (*(f32 **)(thisP + 0x84))[9];
    *(f32 *)(thisP + 0x58) = lbl_1_rodata_570;
    *(f32 *)(thisP + 0x5C) = lbl_1_rodata_570;
    *(f32 *)(thisP + 0x60) = lbl_1_rodata_570;
    cbTmp = *(M784DELEGATE *)lbl_1_data_840;
    *(M784DELEGATE *)(thisP + 0x94) = cbTmp;
    return thisP;
}

/* fn_1_7CCC @ 0x7CCC */
/* Destructor of a class with a secondary base at +0x20 and a member list at +0x10. */
u8 *fn_1_7CCC(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)(thisP + 8) = lbl_1_data_8C4;
        *(void **)(thisP + 0x20) = lbl_1_data_8C4 + 0x10;
        fn_1_1C458(thisP + 0x20, 0);
        fn_1_2893C(thisP + 0x10, 0);
        fn_1_20DD4(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_7F48(u8 *thisP);
/* Walker object fields fn_1_92BC reads. */
typedef struct M735Walker_s {
    /* 0x00 */ u8 unk0[0x10];
    /* 0x10 */ M784MODELREC model;
    /* 0x12 */ u8 unk12[0x26];
    /* 0x38 */ s32 idx;
    /* 0x3C */ u8 unk3C[0x10];
    /* 0x4C */ Vec pos;
} M735WALKER;
void fn_1_92BC(M735WALKER *thisP);

/* fn_1_7D58 @ 0x7D58 */
/* Per-frame update of the walker object: runs the delegate at +0x94 when set, steps (fn_1_7F48) while the flag at
 * +0x80 is set, runs fn_1_9040 and fn_1_92BC, copies the model Vec at +0x1C of the object at +0x84 to +0x88, and
 * writes the position (+0x4C) and the velocity (+0x88) into this player's slot in bss_14 (+0x2EC / +0x2F8). */
#pragma cplusplus on
extern "C" void fn_1_7D58(u8 *obj)
{
    void *t1 = lbl_1_bss_14;
    void *t2 = t1;
    u8 *state;
    u8 *e;
    u8 *ev;

    state = (u8 *)t2;
    if (fn_1_171B0((M784DELEGATE *)(obj + 0x94)) != 0) {
        (((M735PtmfObj *)obj)->*(*(M735PTMFN0 *)(obj + 0x94)))();
    }
    if (*(u8 *)(obj + 0x80) != 0) {
        fn_1_7F48(obj);
    }
    fn_1_9040(obj);
    fn_1_92BC((M735WALKER *)obj);
    *(f32 *)(obj + 0x88) = *(f32 *)(*(u8 **)(obj + 0x84) + 0x1C);
    *(f32 *)(obj + 0x8C) = *(f32 *)(*(u8 **)(obj + 0x84) + 0x20);
    *(f32 *)(obj + 0x90) = *(f32 *)(*(u8 **)(obj + 0x84) + 0x24);
    e = state + *(s32 *)(obj + 0x3C) * 0x20 + 0x2EC;
    *(f32 *)(e + 0) = *(f32 *)(obj + 0x4C);
    *(f32 *)(e + 4) = *(f32 *)(obj + 0x50);
    *(f32 *)(e + 8) = *(f32 *)(obj + 0x54);
    ev = state + *(s32 *)(obj + 0x3C) * 0x20 + 0x2F8;
    *(f32 *)(ev + 0) = *(f32 *)(obj + 0x88);
    *(f32 *)(ev + 4) = *(f32 *)(obj + 0x8C);
    *(f32 *)(ev + 8) = *(f32 *)(obj + 0x90);
}
#pragma cplusplus reset

/* fn_1_7E54 @ 0x7E54 */
/* Message handler of the walker object (fn_1_9FC4 enters with this - 0x20). Type 0 stores the team of the player
 * whose index is at +0x38 (from bss_14) to +0x3C and copies that team's start position (lbl_1_data_780) to +0x4C.
 * Type 3 copies the 12 byte table lbl_1_data_858 to +0x94. Other types do nothing. */
void fn_1_7E54(u8 *thisP, M784MSG *msg)
{
    f32 *p;
    u8 *state;
    void *t1 = lbl_1_bss_14;
    void *t2 = t1;
    Vec v;

    state = t2;
    switch (msg->type) {
    case 0:
        *(s32 *)(thisP + 0x3C) = ((M735STATE *)state)->player[*(s32 *)(thisP + 0x38)].team;
        p = (f32 *)((u8 *)lbl_1_data_780 + *(s32 *)(thisP + 0x3C) * 12);
        *(f32 *)(thisP + 0x4C) = p[0];
        *(f32 *)(thisP + 0x50) = p[1];
        *(f32 *)(thisP + 0x54) = p[2];
        break;
    case 3:
        v = *(Vec *)lbl_1_data_858;
        *(Vec *)(thisP + 0x94) = v;
        break;
    }
}

/* fn_1_7F2C @ 0x7F2C */
void fn_1_7F2C(u8 *thisP, Vec *v)
{
    *(f32 *)(thisP + 0x58) = v->x;
    *(f32 *)(thisP + 0x5C) = v->y;
    *(f32 *)(thisP + 0x60) = v->z;
}

extern Vec lbl_1_rodata_57C;
extern Vec lbl_1_rodata_588;
extern Vec lbl_1_rodata_594;
extern f32 lbl_1_rodata_5C8;
extern f64 lbl_1_rodata_5B8;
extern f64 lbl_1_rodata_5C0;
void fn_1_9178(u8 *thisP, f32 target);


#pragma dont_inline off
/* fn_1_7F48 @ 0x7F48 */
/* Steering step: the target is the walker copy at +0x58 (distance dist from the object at +0x4C). Turns the heading
 * toward it (+0x40 eased by fn_1_9178), moves +0x4C along the heading, updates the model at +0x10 and the player
 * slot at bss_14 + 0x308 + idx * 0x20. Flag +0x81 = dist >= +0x48, +0x80 cleared when dist <= 5C8. */
void fn_1_7F48(u8 *thisP)
{
    Vec pos;
    Vec goal;
    Vec dir;
    Vec vb;
    Vec vc;
    f32 dist;
    u8 *st3;
    u8 *st;
    u8 *st2;

    pos = *(Vec *)(thisP + 0x4C);
    goal = *(Vec *)(thisP + 0x58);
    dir = *(Vec *)((u8 *)&lbl_1_rodata_57C);
    vb = *(Vec *)((u8 *)&lbl_1_rodata_588);
    vc = *(Vec *)((u8 *)&lbl_1_rodata_594);
    dist = (f32)sqrt(PSVECSquareDistance(&pos, &goal));
    st = (u8 *)lbl_1_bss_14;
    st2 = st;
    st3 = st2;
    if (dist >= *(f32 *)(thisP + 0x48)) {
        thisP[0x81] = 1;
    } else {
        thisP[0x81] = 0;
    }
    PSVECSubtract(&goal, &pos, &dir);
    if (lbl_1_rodata_570 != dir.x || lbl_1_rodata_570 != dir.y || lbl_1_rodata_570 != dir.z) {
        PSVECNormalize(&dir, &dir);
    }
    vb.y = lbl_1_rodata_5B8 * (atan2(dir.x, dir.z) / lbl_1_rodata_5C0);
    fn_1_9178(thisP, vb.y);
    vc.y = *(f32 *)(thisP + 0x40);
    PSVECScale(&dir, &dir, *(f32 *)(thisP + 0x44));
    PSVECAdd((Vec *)(thisP + 0x4C), &dir, (Vec *)(thisP + 0x4C));
    fn_1_90B4(thisP);
    fn_1_271D8((M784MODELREC *)(thisP + 0x10), (Vec *)(thisP + 0x4C));
    fn_1_27268((M784MODELREC *)(thisP + 0x10), &vc);
    *(f32 *)(thisP + 0x40) = vc.y;
    *(f32 *)(st3 + *(s32 *)(thisP + 0x3C) * 0x20 + 0x308) = vc.y;
    if (dist <= lbl_1_rodata_5C8) {
        thisP[0x80] = 0;
    }
}
#pragma dont_inline reset
/* fn_1_82F0 @ 0x82F0 */
/* Sets the walker's two Vec fields: +0x58 from a Vec built from lbl_1_rodata_5CC with x and z = fn_1_2A8BC(5D8, 5DC)
 * and y = lbl_1_rodata_578, and +0x94 from the table lbl_1_data_864. */
void fn_1_82F0(u8 *thisP)
{
    Vec a;
    Vec b;
    Vec c;

    a = *(Vec *)lbl_1_rodata_5CC;
    a.x = fn_1_2A8BC(lbl_1_rodata_5D8, lbl_1_rodata_5DC);
    a.y = lbl_1_rodata_578;
    a.z = fn_1_2A8BC(lbl_1_rodata_5D8, lbl_1_rodata_5DC);
    b = a;
    *(f32 *)(thisP + 0x58) = b.x;
    *(f32 *)(thisP + 0x5C) = b.y;
    *(f32 *)(thisP + 0x60) = b.z;
    c = *(Vec *)lbl_1_data_864;
    *(Vec *)(thisP + 0x94) = c;
}

/* fn_1_83F0 @ 0x83F0 */
extern u8 lbl_1_data_870[];
extern Vec lbl_1_rodata_5E0;
extern f32 lbl_1_rodata_570;
extern f32 lbl_1_rodata_5EC;
extern f32 lbl_1_rodata_5F0;
extern f32 lbl_1_rodata_5F4;
extern f32 lbl_1_rodata_5F8;
/* Picks the corner facing the target when it is far away and starts the move there. */
#pragma dont_inline off
void fn_1_83F0(u8 *thisP)
{
    s32 q;
    u8 *state;
    u8 *entry;
    void *t1 = lbl_1_bss_14;
    void *t2 = t1;
    Vec pos;
    Vec dir;
    f32 dist;

    state = t2;
    entry = state + *(s32 *)(thisP + 0x3C) * 0x34 + 0x34;
    if (*(s32 *)(state + *(s32 *)(thisP + 0x3C) * 0x34 + 0x54) == 1) {
        pos = *(Vec *)(entry + 4);
        dist = sqrt(PSVECSquareDistance(&pos, (Vec *)(thisP + 0x4C)));
        q = 0;
        dir = lbl_1_rodata_5E0;
        if (dist >= lbl_1_rodata_5EC) {
            if (pos.x >= lbl_1_rodata_570 && pos.z <= lbl_1_rodata_5F0) {
                q = 0;
            }
            if (pos.x < lbl_1_rodata_570 && pos.z <= lbl_1_rodata_5F0) {
                q = 1;
            }
            if (pos.x < lbl_1_rodata_570 && pos.z > lbl_1_rodata_5F0) {
                q = 2;
            }
            if (pos.x >= lbl_1_rodata_570 && pos.z > lbl_1_rodata_5F0) {
                q = 3;
            }
            PSVECSubtract((Vec *)((u8 *)lbl_1_data_810 + q * 12), &pos, &dir);
            if (lbl_1_rodata_570 != dir.x && lbl_1_rodata_570 != dir.y && dir.z != lbl_1_rodata_570) {
                PSVECNormalize(&dir, &dir);
            }
            PSVECScale(&dir, &dir, lbl_1_rodata_5EC);
            PSVECAdd(&pos, &dir, &pos);
        }
        fn_1_270F0((M784MODELREC *)(thisP + 0x10), 1);
        *(u8 *)(thisP + 0x82) = 1;
        *(s32 *)(thisP + 0x28) = (s32)lbl_1_bss_BC;
        *(f32 *)(thisP + 0x4C) = pos.x;
        *(f32 *)(thisP + 0x50) = pos.y;
        *(f32 *)(thisP + 0x54) = pos.z;
        *(f32 *)(thisP + 0x48) = lbl_1_rodata_5F4;
        fn_1_28C1C(thisP + 0x10, 0x710010, lbl_1_rodata_5F8, lbl_1_rodata_5F8, 0x40000001);
        fn_1_271D8((M784MODELREC *)(thisP + 0x10), (Vec *)(thisP + 0x4C));
        {
            M784DELEGATE cbTmp = *(M784DELEGATE *)lbl_1_data_870;

            *(M784DELEGATE *)(thisP + 0x94) = cbTmp;
        }
    }
}

#pragma dont_inline reset

/* fn_1_886C @ 0x886C */
/* Walker setup: +0x58 is the Vec at +0x4C with y replaced by lbl_1_rodata_5FC, +0x80 is set, +0x2C is (s32)lbl_1_bss_C0,
 * player slot (idx = +0x3C) at bss_14 gets 2, and +0x94 is the table lbl_1_data_87C. */
void fn_1_886C(u8 *thisP)
{
    u8 *state;
    void *t1 = lbl_1_bss_14;
    void *t2 = t1;
    Vec a;
    Vec b;
    Vec c;

    state = t2;
    a = *(Vec *)(thisP + 0x4C);
    a.y = lbl_1_rodata_5FC;
    b = a;
    *(f32 *)(thisP + 0x58) = b.x;
    *(f32 *)(thisP + 0x5C) = b.y;
    *(f32 *)(thisP + 0x60) = b.z;
    *(u8 *)(thisP + 0x80) = 1;
    *(s32 *)(thisP + 0x2C) = (s32)lbl_1_bss_C0;
    *(s32 *)(state + *(s32 *)(thisP + 0x3C) * 0x34 + 0x54) = 2;
    c = *(Vec *)lbl_1_data_87C;
    *(Vec *)(thisP + 0x94) = c;
}

/* fn_1_896C @ 0x896C */
/* Walker update when +0x80 is clear: +0x58 is the Vec at player[idx] (bss_14, +0x38) and the walker's
 * slot value is 3, +0x80 is set, +0x94 is the table lbl_1_data_888. */
void fn_1_896C(u8 *thisP)
{
    u8 *state;
    Vec a;
    Vec b;
    Vec c;

    if (*(u8 *)(thisP + 0x80) == 0) {
        void *t1 = lbl_1_bss_14;
        void *t2 = t1;

        state = t2;
        a = *(Vec *)(state + *(s32 *)(thisP + 0x3C) * 0x34 + 0x38);
        b = a;
        *(f32 *)(thisP + 0x58) = b.x;
        *(f32 *)(thisP + 0x5C) = b.y;
        *(f32 *)(thisP + 0x60) = b.z;
        *(u8 *)(thisP + 0x80) = 1;
        *(s32 *)(state + *(s32 *)(thisP + 0x3C) * 0x34 + 0x54) = 3;
        c = *(Vec *)lbl_1_data_888;
        *(Vec *)(thisP + 0x94) = c;
    }
}

#pragma dont_inline off
typedef struct { u8 b[4]; } M735ORDER;

/* fn_1_8A5C @ 0x8A5C */
/* Walker target pick when +0x80 is clear: scans the four table entries (0x18 bytes at bss_14 +0x16C + k * 0x18, in the
 * order of lbl_1_rodata_600) and keeps the nearest by sqrt of PSVECSquareDistance to +0x4C. Then +0x58 is that entry's
 * Vec with y = lbl_1_rodata_5FC, +0x80 and +0x81 are set, +0x44 = lbl_1_rodata_574, the team's slot at bss_14 is 4 and
 * +0x94 is the table lbl_1_data_894. */
void fn_1_8A5C(u8 *thisP)
{
    u8 *state;
    s32 i;
    s32 k;
    u8 *e;
    u8 order[4];
    f32 d2;
    f32 best;
    f32 d;
    Vec a;
    Vec b;
    Vec c;

    if (*(u8 *)(thisP + 0x80) == 0) {
        void *t1 = lbl_1_bss_14;
        void *t2 = t1;

        state = t2;
        *(M735ORDER *)order = *(M735ORDER *)lbl_1_rodata_600;
        k = 0;
        best = lbl_1_rodata_604;
        *(f32 *)(thisP + 0x48) = lbl_1_rodata_578;
        for (i = 0; i < 4; i++) {
            e = state + order[i] * 0x18 + 0x16C;
            d2 = PSVECSquareDistance((Vec *)e, (Vec *)(thisP + 0x4C));
            d = sqrt(d2);
            if (best > d) {
                best = d;
                k = order[i];
            }
        }
        a = *(Vec *)(state + k * 0x18 + 0x16C);
        a.y = lbl_1_rodata_5FC;
        b = a;
        *(f32 *)(thisP + 0x58) = b.x;
        *(f32 *)(thisP + 0x5C) = b.y;
        *(f32 *)(thisP + 0x60) = b.z;
        *(u8 *)(thisP + 0x80) = 1;
        *(u8 *)(thisP + 0x81) = 1;
        *(f32 *)(thisP + 0x44) = lbl_1_rodata_574;
        *(s32 *)(state + *(s32 *)(thisP + 0x3C) * 0x34 + 0x54) = 4;
        c = *(Vec *)lbl_1_data_894;
        *(Vec *)(thisP + 0x94) = c;
    }
}

/* fn_1_8D88 @ 0x8D88 */
/* Walker reset when +0x80 is clear: the team's slot at bss_14 is 0, +0x24 is the frame count of lbl_1_rodata_608 (seconds)
 * and +0x94 is the table lbl_1_data_8A0. */
void fn_1_8D88(u8 *thisP)
{
    u8 *state;
    s32 frames;
    Vec c;

    if (*(u8 *)(thisP + 0x80) == 0) {
        void *t1 = lbl_1_bss_14;
        void *t2 = t1;

        state = t2;
        *(s32 *)(state + *(s32 *)(thisP + 0x3C) * 0x34 + 0x54) = 0;
        frames = (s32)SecToFramesF32(lbl_1_rodata_608);
        *(s32 *)(thisP + 0x24) = frames;
        c = *(Vec *)lbl_1_data_8A0;
        *(Vec *)(thisP + 0x94) = c;
    }
}

#pragma dont_inline reset
/* fn_1_8E44 @ 0x8E44 */
/* Walker start: +0x58 is the Vec at +0x4C with the team's start position from lbl_1_data_7B0, +0x80 and +0x81 are set,
 * +0x44 = lbl_1_rodata_574, fn_1_28C1C runs motion 0x71000E at +0x10 and +0x94 is the table lbl_1_data_8AC. */
void fn_1_8E44(u8 *thisP)
{
    f32 *tab;
    u8 *state;
    void *t1 = lbl_1_bss_14;
    void *t2 = t1;
    Vec a;
    Vec b;
    Vec c;

    state = t2;
    a = *(Vec *)(thisP + 0x4C);
    tab = (f32 *)((u8 *)lbl_1_data_7B0 + *(s32 *)(thisP + 0x3C) * 0xC);
    a.x = tab[0];
    a.y = tab[1];
    a.z = tab[2];
    b = a;
    *(f32 *)(thisP + 0x58) = b.x;
    *(f32 *)(thisP + 0x5C) = b.y;
    *(f32 *)(thisP + 0x60) = b.z;
    *(u8 *)(thisP + 0x80) = 1;
    *(u8 *)(thisP + 0x81) = 1;
    *(f32 *)(thisP + 0x44) = lbl_1_rodata_574;
    fn_1_28C1C((M735MOTMODEL *)(thisP + 0x10), 0x71000E, lbl_1_rodata_5F8, lbl_1_rodata_5F8, 0x40000001);
    c = *(Vec *)lbl_1_data_8AC;
    *(Vec *)(thisP + 0x94) = c;
}

/* fn_1_8F94 @ 0x8F94 */
/* State: while idle, copies the spawn position for the current slot (+0x3C) from data_780, sets model attribute 1
 * and switches the state delegate. */
void fn_1_8F94(u8 *thisP)
{
    if (thisP[0x80] == 0) {
        f32 *p = (f32 *)((u8 *)lbl_1_data_780 + *(s32 *)(thisP + 0x3C) * 0xC);
        M784DELEGATE cbTmp;

        *(f32 *)(thisP + 0x4C) = p[0];
        *(f32 *)(thisP + 0x50) = p[1];
        *(f32 *)(thisP + 0x54) = p[2];
        fn_1_270B8((M784MODELREC *)(thisP + 0x10), 1);
        cbTmp = *(M784DELEGATE *)lbl_1_data_8B8;
        *(M784DELEGATE *)(thisP + 0x94) = cbTmp;
    }
}

/* fn_1_9040 @ 0x9040 */
/* Pulsing value at +0x44: rises toward 30 while active, falls toward 3 otherwise. */
void fn_1_9040(u8 *thisP)
{
    if (thisP[0x81] != 0) {
        if (*(f32 *)(thisP + 0x44) < 30.0f) {
            *(f32 *)(thisP + 0x44) += 0.3f;
        }
    } else {
        if (*(f32 *)(thisP + 0x44) > 3.0f) {
            *(f32 *)(thisP + 0x44) = *(f32 *)(thisP + 0x44) - 0.5f;
        }
    }
}

/* fn_1_90B4 @ 0x90B4 */
/* Bobbing value at +0x50: moves up or down by a step depending on the flag at +0x82; the flag toggles every time
 * the countdown at +0x28 ends (reloaded from bss_BC). */
void fn_1_90B4(u8 *thisP)
{
    u8 done;

    if (thisP[0x82] != 0) {
        *(f32 *)(thisP + 0x50) += 1.0f;
    } else {
        *(f32 *)(thisP + 0x50) = *(f32 *)(thisP + 0x50) - 1.0f;
    }
    done = 0;
    if (*(s32 *)(thisP + 0x28) > 0) {
        if (--(*(s32 *)(thisP + 0x28)) == 0) {
            done = 1;
        }
    }
    if (done) {
        if (thisP[0x82] != 0) {
            thisP[0x82] = 0;
        } else {
            thisP[0x82] = 1;
        }
        *(s32 *)(thisP + 0x28) = (s32)lbl_1_bss_BC;
    }
}

extern f32 lbl_1_rodata_618;

/* fn_1_9178 @ 0x9178 */
/* Steps the value at +0x40 toward target by lbl_1_rodata_618 (the step), or snaps it to target when the distance is
 * below the step. */
void fn_1_9178(u8 *thisP, f32 target)
{
    f32 d;
    f32 mag;

    d = *(f32 *)(thisP + 0x40) - target;
    if (d < lbl_1_rodata_570) {
        mag = -d;
    } else {
        mag = d;
    }
    if (mag < lbl_1_rodata_618) {
        *(f32 *)(thisP + 0x40) = target;
    } else if (*(f32 *)(thisP + 0x40) >= target) {
        *(f32 *)(thisP + 0x40) = *(f32 *)(thisP + 0x40) - lbl_1_rodata_618;
    } else {
        *(f32 *)(thisP + 0x40) = *(f32 *)(thisP + 0x40) + lbl_1_rodata_618;
    }
}

/* fn_1_922C @ 0x922C */
/* Counts down the timer at +0x2C; at zero it is reloaded from bss_C0 and message 0x60A is sent. */
void fn_1_922C(u8 *thisP)
{
    u8 fired = 0;

    if (*(s32 *)(thisP + 0x2C) > 0) {
        if (--(*(s32 *)(thisP + 0x2C)) == 0) {
            fired = 1;
        }
    }
    if (fired) {
        *(s32 *)(thisP + 0x2C) = (s32)lbl_1_bss_C0;
        fn_1_144E0(1, 0x60A, thisP + 0x4C);
    }
}

/* fn_1_9614 (m784 twin fn_1_1290) */
void *fn_1_9614(a) void *a;
{
    return a;
}

extern Vec lbl_1_rodata_628;
extern Vec lbl_1_rodata_61C;
extern f32 lbl_1_rodata_614;
extern f32 lbl_1_rodata_634;
extern f64 lbl_1_rodata_638;


#pragma dont_inline off
/* fn_1_92BC @ 0x92BC */
/* Separation step over the four entries of the state list (bss_14 + 0x2EC + i * 0x20, skipping this's own index at
 * +0x38): entries closer than 634 * bss_B4 (and not much closer than 638) push this away; the summed push moves
 * the Vec at +0x4C and the model at +0x10 is updated. */
void fn_1_92BC(M735WALKER *thisP)
{
    void *t1 = lbl_1_bss_14;
    void *t2 = t1;
    u8 *state;
    s32 i;
    f32 k;
    f32 g;
    Vec acc;
    Vec pos;
    Vec push;
    Vec *e;
    f32 dist;

    state = (u8 *)t2;
    acc = lbl_1_rodata_61C;
    pos = thisP->pos;
    for (i = 0; i < 4; i++) {
        if (i == thisP->idx) {
            continue;
        }
        e = (Vec *)(state + i * 0x20 + 0x2EC);
        push = lbl_1_rodata_628;
        k = lbl_1_rodata_570;
        g = lbl_1_rodata_614;
        dist = sqrt(PSVECSquareDistance((Vec *)(state + thisP->idx * 0x20 + 0x2EC), e));
        if (dist >= lbl_1_rodata_634 * lbl_1_bss_B4 || dist <= lbl_1_rodata_638) {
            continue;
        }
        k = (lbl_1_rodata_634 * lbl_1_bss_B4 - dist) / 2.0f;
        PSVECSubtract((Vec *)(state + thisP->idx * 0x20 + 0x2EC), e, &push);
        PSVECNormalize(&push, &push);
        PSVECScale(&push, &push, k * g);
        PSVECAdd(&push, &acc, &acc);
    }
    PSVECAdd(&pos, &acc, &pos);
    fn_1_271D8(&thisP->model, &pos);
}
#pragma dont_inline reset
/* fn_1_9618 @ 0x9618 */
void fn_1_9618(void)
{
    lbl_1_bss_A8 = 0.27240694f;
    lbl_1_bss_AC = 150.0f;
    lbl_1_bss_B0 = 30.000002f;
    lbl_1_bss_B4 = 100.0f;
    lbl_1_data_6C0[0] = 0.0f;
    lbl_1_data_6C0[1] = 0.0f;
    lbl_1_data_6C0[2] = -692.3f;
    lbl_1_data_6C0[3] = 176.7f;
    lbl_1_data_6C0[4] = 0.0f;
    lbl_1_data_6C0[5] = -515.5f;
    lbl_1_data_6C0[6] = 353.5f;
    lbl_1_data_6C0[7] = 0.0f;
    lbl_1_data_6C0[8] = -338.7f;
    lbl_1_data_6C0[9] = 530.3f;
    lbl_1_data_6C0[10] = 0.0f;
    lbl_1_data_6C0[11] = -162.0f;
    lbl_1_data_6C0[12] = -176.7f;
    lbl_1_data_6C0[13] = 0.0f;
    lbl_1_data_6C0[14] = -515.5f;
    lbl_1_data_6C0[15] = 0.0f;
    lbl_1_data_6C0[16] = 0.0f;
    lbl_1_data_6C0[17] = -338.7f;
    lbl_1_data_6C0[18] = 176.7f;
    lbl_1_data_6C0[19] = 0.0f;
    lbl_1_data_6C0[20] = -162.0f;
    lbl_1_data_6C0[21] = 353.5f;
    lbl_1_data_6C0[22] = 0.0f;
    lbl_1_data_6C0[23] = 14.7f;
    lbl_1_data_6C0[24] = -353.5f;
    lbl_1_data_6C0[25] = 0.0f;
    lbl_1_data_6C0[26] = -338.7f;
    lbl_1_data_6C0[27] = -176.7f;
    lbl_1_data_6C0[28] = 0.0f;
    lbl_1_data_6C0[29] = -162.0f;
    lbl_1_data_6C0[30] = 0.0f;
    lbl_1_data_6C0[31] = 0.0f;
    lbl_1_data_6C0[32] = 14.7f;
    lbl_1_data_6C0[33] = 176.7f;
    lbl_1_data_6C0[34] = 0.0f;
    lbl_1_data_6C0[35] = 191.5f;
    lbl_1_data_6C0[36] = -530.3f;
    lbl_1_data_6C0[37] = 0.0f;
    lbl_1_data_6C0[38] = -162.0f;
    lbl_1_data_6C0[39] = -353.5f;
    lbl_1_data_6C0[40] = 0.0f;
    lbl_1_data_6C0[41] = 14.7f;
    lbl_1_data_6C0[42] = -176.7f;
    lbl_1_data_6C0[43] = 0.0f;
    lbl_1_data_6C0[44] = 191.5f;
    lbl_1_data_6C0[45] = 0.0f;
    lbl_1_data_6C0[46] = 0.0f;
    lbl_1_data_6C0[47] = 368.30002f;
    lbl_1_bss_B8 = 140.0f;
    lbl_1_bss_BC = 18.0f;
    lbl_1_bss_C0 = 12.0f;
    lbl_1_data_780[0] = -1500.0f;
    lbl_1_data_780[1] = 500.0f;
    lbl_1_data_780[2] = -338.7f;
    lbl_1_data_780[3] = 1500.0f;
    lbl_1_data_780[4] = 500.0f;
    lbl_1_data_780[5] = -338.7f;
    lbl_1_data_780[6] = -1500.0f;
    lbl_1_data_780[7] = 500.0f;
    lbl_1_data_780[8] = 14.7f;
    lbl_1_data_780[9] = 1500.0f;
    lbl_1_data_780[10] = 500.0f;
    lbl_1_data_780[11] = 14.7f;
    lbl_1_data_7B0[0] = -1500.0f;
    lbl_1_data_7B0[1] = 2000.0f;
    lbl_1_data_7B0[2] = -338.7f;
    lbl_1_data_7B0[3] = 1500.0f;
    lbl_1_data_7B0[4] = 2000.0f;
    lbl_1_data_7B0[5] = -338.7f;
    lbl_1_data_7B0[6] = -1500.0f;
    lbl_1_data_7B0[7] = 2000.0f;
    lbl_1_data_7B0[8] = 14.7f;
    lbl_1_data_7B0[9] = 1500.0f;
    lbl_1_data_7B0[10] = 2000.0f;
    lbl_1_data_7B0[11] = 14.7f;
    lbl_1_data_7E0[0] = -276.69998f;
    lbl_1_data_7E0[1] = 500.0f;
    lbl_1_data_7E0[2] = -338.7f;
    lbl_1_data_7E0[3] = 276.69998f;
    lbl_1_data_7E0[4] = 500.0f;
    lbl_1_data_7E0[5] = -338.7f;
    lbl_1_data_7E0[6] = -276.69998f;
    lbl_1_data_7E0[7] = 500.0f;
    lbl_1_data_7E0[8] = 14.7f;
    lbl_1_data_7E0[9] = 276.69998f;
    lbl_1_data_7E0[10] = 500.0f;
    lbl_1_data_7E0[11] = 14.7f;
    lbl_1_data_810[0] = 500.0f;
    lbl_1_data_810[1] = -2500.0f;
    lbl_1_data_810[2] = -600.0f;
    lbl_1_data_810[3] = -600.0f;
    lbl_1_data_810[4] = -2500.0f;
    lbl_1_data_810[5] = -600.0f;
    lbl_1_data_810[6] = -600.0f;
    lbl_1_data_810[7] = -2500.0f;
    lbl_1_data_810[8] = 300.0f;
    lbl_1_data_810[9] = 500.0f;
    lbl_1_data_810[10] = -2500.0f;
    lbl_1_data_810[11] = 300.0f;
}

/* fn_1_9FC4 @ 0x9FC4 */
asm void fn_1_9FC4(...)
{
    nofralloc
    subi r3, r3, 0x20
    b fn_1_7E54
}

/* fn_1_9FCC @ 0x9FCC */
asm void fn_1_9FCC(...)
{
    nofralloc
    subi r3, r3, 0x20
    b fn_1_7CCC
}

/* ObjectSetup @ 0x9FD4 */
/* Entry point of the overlay: creates the game object and registers it with the object manager. */
void ObjectSetup(void)
{
    M735GAME *game = OpNew(0x378);
    M735GAME *obj;

    if (game != 0) {
        game = fn_1_229C(game);
    }
    obj = game;
    GameShell_StartActor((GAMESHELL *)obj);
}

/* fn_1_A02C (m784 twin GameShell_InitTimes) */
void fn_1_A02C(void)
{
    lbl_1_bss_C8 = SecToFrames(2);
    lbl_1_bss_CC = (s32)SecToFramesF(3.5);
    lbl_1_bss_D0 = (s32)SecToFramesF(3.5);
}

/* fn_1_A0AC (m784 twin fn_1_0) */
ANIMDATA *fn_1_A0AC(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    return anim;
}

/* Model id of a model record. */
#pragma dont_inline off
inline s16 M735RecModel(M784MODELREC *rec)
{
    return (s32)rec->model; // MATCH HACK
}

/* fn_1_A0F0 @ 0xA0F0 */
extern u8 lbl_1_data_9B4[];
extern u8 lbl_1_data_9A8[];
extern Vec lbl_1_rodata_708;
extern Vec lbl_1_rodata_714;
extern f32 lbl_1_rodata_728;
extern f32 lbl_1_rodata_72C;
extern f32 lbl_1_rodata_730;
extern f32 lbl_1_rodata_734;
extern f32 lbl_1_rodata_738;
extern f32 lbl_1_rodata_73C;
extern f32 lbl_1_rodata_740;
/* Stage object constructor: creates the five stage models (+0x20..+0x30), the shadow camera and the collision map. */
u8 *fn_1_A0F0(u8 *thisP)
{
    u8 *p;
    M784VEC *lp;
    M784VEC *lq;
    M784MODELREC *m0;
    M784MODELREC *m1;
    M784MODELREC *m2;
    M784MODELREC *m3;
    M784MODELREC *m4;
    Vec a;
    Vec b;
    Vec c;
    Vec d;
    Vec up;

    fn_1_20CF8(thisP, 3);
    p = thisP + 0x10;
    if (p != 0) {
        p -= 0x10;
    }
    lbl_1_bss_34 = (M784STATE *)p;
    fn_1_1C43C(thisP + 0x10);
    *(void **)(thisP + 8) = lbl_1_data_9B4;
    *(void **)(thisP + 0x10) = lbl_1_data_9B4 + 0x10;
    lp = (M784VEC *)(thisP + 0x14);
    lq = lp;
    lq->unk0 = 0;
    lq->count = 0;
    lq->data = 0;
    fn_1_1C544(thisP + 0x10, 0);
    m0 = OpNew(2);
    if (m0 != 0) {
        m0 = fn_1_26C0C(m0, 0x710000);
    }
    *(M784MODELREC **)(thisP + 0x20) = m0;
    m1 = OpNew(2);
    if (m1 != 0) {
        m1 = fn_1_26C0C(m1, 0x710001);
    }
    *(M784MODELREC **)(thisP + 0x24) = m1;
    m2 = OpNew(2);
    if (m2 != 0) {
        m2 = fn_1_26C0C(m2, 0x710002);
    }
    *(M784MODELREC **)(thisP + 0x28) = m2;
    m3 = OpNew(2);
    if (m3 != 0) {
        m3 = fn_1_26C0C(m3, 0x710003);
    }
    *(M784MODELREC **)(thisP + 0x2C) = m3;
    m4 = OpNew(2);
    if (m4 != 0) {
        m4 = fn_1_26C0C(m4, 0x710004);
    }
    *(M784MODELREC **)(thisP + 0x30) = m4;
    fn_1_2744C(*(struct M784ModelRec_s **)(thisP + 0x20), 1);
    fn_1_2744C(*(struct M784ModelRec_s **)(thisP + 0x24), 0);
    fn_1_2744C(*(struct M784ModelRec_s **)(thisP + 0x28), 1);
    fn_1_2744C(*(struct M784ModelRec_s **)(thisP + 0x2C), 1);
    fn_1_2744C(*(struct M784ModelRec_s **)(thisP + 0x30), 1);
    fn_1_27484(*(struct M784ModelRec_s **)(thisP + 0x20), 1);
    fn_1_27484(*(struct M784ModelRec_s **)(thisP + 0x24), 1);
    fn_1_27484(*(struct M784ModelRec_s **)(thisP + 0x28), 1);
    fn_1_27484(*(struct M784ModelRec_s **)(thisP + 0x2C), 1);
    fn_1_27484(*(struct M784ModelRec_s **)(thisP + 0x30), 1);
    fn_1_270B8(*(M784MODELREC **)(thisP + 0x28), 1);
    fn_1_270B8(*(M784MODELREC **)(thisP + 0x2C), 1);
    fn_1_270B8(*(M784MODELREC **)(thisP + 0x30), 1);
    fn_1_27570(*(M784MODELREC **)(thisP + 0x20), 1);
    fn_1_270B8(*(M784MODELREC **)(thisP + 0x20), 0x40000002);
    Hu3DModelCameraInfoSet(M735RecModel(*(M784MODELREC **)(thisP + 0x20)), 1);
    a = lbl_1_rodata_708;
    b = lbl_1_rodata_714;
    PSVECSubtract(&b, &a, &c);
    PSVECNormalize(&c, &c);
    Hu3DShadowCreate(lbl_1_rodata_728, lbl_1_rodata_72C, lbl_1_rodata_730);
    PSVECScale(&c, &d, lbl_1_rodata_734);
    PSVECAdd(&d, &b, &d);
    up.x = lbl_1_rodata_738;
    up.y = lbl_1_rodata_73C;
    up.z = lbl_1_rodata_738;
    Hu3DShadowPosSet((HuVecF *)&d, (HuVecF *)&up, (HuVecF *)&b);
    Hu3DShadowColSet(0, 0, 0x40);
    Hu3DShadowSizeSet(0xC0);
    Hu3DShadowTPLvlSet(lbl_1_rodata_740);
    {
        struct { s16 id[3]; } ids = { 0, 0, 0 };

    ids.id[0] = M735RecModel(*(M784MODELREC **)(thisP + 0x28));
    ids.id[1] = M735RecModel(*(M784MODELREC **)(thisP + 0x2C));
    ids.id[2] = M735RecModel(*(M784MODELREC **)(thisP + 0x30));
    MgActorColMapInit(ids.id, 3, 0x28);
    }
    MgActorColMapMaskSet(0, 0xFF00);
    MgActorColMapMaskSet(1, 0xFF);
    MgActorColMapMaskSet(2, 0xFF0000);
    {
        M784DELEGATE cbTmp = *(M784DELEGATE *)lbl_1_data_9A8;

        *(M784DELEGATE *)(thisP + 0x34) = cbTmp;
    }
    return thisP;
}
#pragma dont_inline reset

/* fn_1_A54C (m784 twin fn_1_46BC) */
M784INTVEC *fn_1_A54C(M784INTVEC *thisP, s16 del)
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

/* fn_1_A5E0 (m784 twin fn_1_4750) */
M784INTVEC *fn_1_A5E0(M784INTVEC *thisP, s16 del)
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

/* fn_1_A66C (m784 twin fn_1_62D4) */
M784STATEOBJ *fn_1_A66C(M784STATEOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_9B4;
        thisP->vtbl10 = lbl_1_data_9B4 + 0x10;
        if (&thisP->vec != 0) {
            if (&thisP->vec != 0) {
                if (&thisP->vec != 0) {
                    s32 *const *p = &thisP->vec.data;

                    if (*p != 0) {
                        s32 **q = &thisP->vec.data;
                        s32 *d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        fn_1_1C458((u8 *)thisP + 0x10, 0);
        if ((u8 *)thisP + 0x10 != 0) {
            lbl_1_bss_34 = NULL;
        }
        fn_1_20DD4(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_A764 @ 0xA764 */
/* Fires the callback delegate at +0x34 if one is set. */
void fn_1_A764(register u8 *thisP)
{
    if (fn_1_171B0((M784DELEGATE *)(thisP + 0x34))) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x34
            bl __ptmf_scall
            nop
        }
    }
}

/* fn_1_A7AC (m784 twin fn_1_1290) */
void *fn_1_A7AC(a) void *a;
{
    return a;
}

/* fn_1_A7B0 (m784 twin fn_1_1290) */
void *fn_1_A7B0(a) void *a;
{
    return a;
}

/* fn_1_A7B4 (m784 twin fn_1_1290) */
void *fn_1_A7B4(a) void *a;
{
    return a;
}

/* fn_1_A7B8 @ 0xA7B8 */
/* Message handler: type 1 clears model attribute 0x40000002 on the model at +0x20. */
void fn_1_A7B8(M735RECOWNER *thisP, M784MSG *msg)
{
    switch (msg->type) {
    case 1:
        fn_1_270F0(thisP->model, 0x40000002);
        break;
    }
}

/* fn_1_A80C @ 0xA80C */
/* Deletes an object through its virtual destructor. */
void fn_1_A80C(u8 *unused, u8 *obj)
{
    if (obj != 0) {
        if (obj != 0) {
            fn_1_27070((M784MODELREC *)obj, -1);
        }
        OpDelete(obj);
    }
}

/* fn_1_A858 (m784 twin GameShell_Release) */
GAMESHELL *fn_1_A858(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_34 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_A8B4 @ 0xA8B4 */
void fn_1_A8B4(void)
{
    lbl_1_bss_D8 = 0.27240694f;
    lbl_1_bss_DC = 150.0f;
    lbl_1_bss_E0 = 30.000002f;
    lbl_1_bss_E4 = 100.0f;
    lbl_1_data_8E8[0] = 0.0f;
    lbl_1_data_8E8[1] = 0.0f;
    lbl_1_data_8E8[2] = -692.3f;
    lbl_1_data_8E8[3] = 176.7f;
    lbl_1_data_8E8[4] = 0.0f;
    lbl_1_data_8E8[5] = -515.5f;
    lbl_1_data_8E8[6] = 353.5f;
    lbl_1_data_8E8[7] = 0.0f;
    lbl_1_data_8E8[8] = -338.7f;
    lbl_1_data_8E8[9] = 530.3f;
    lbl_1_data_8E8[10] = 0.0f;
    lbl_1_data_8E8[11] = -162.0f;
    lbl_1_data_8E8[12] = -176.7f;
    lbl_1_data_8E8[13] = 0.0f;
    lbl_1_data_8E8[14] = -515.5f;
    lbl_1_data_8E8[15] = 0.0f;
    lbl_1_data_8E8[16] = 0.0f;
    lbl_1_data_8E8[17] = -338.7f;
    lbl_1_data_8E8[18] = 176.7f;
    lbl_1_data_8E8[19] = 0.0f;
    lbl_1_data_8E8[20] = -162.0f;
    lbl_1_data_8E8[21] = 353.5f;
    lbl_1_data_8E8[22] = 0.0f;
    lbl_1_data_8E8[23] = 14.7f;
    lbl_1_data_8E8[24] = -353.5f;
    lbl_1_data_8E8[25] = 0.0f;
    lbl_1_data_8E8[26] = -338.7f;
    lbl_1_data_8E8[27] = -176.7f;
    lbl_1_data_8E8[28] = 0.0f;
    lbl_1_data_8E8[29] = -162.0f;
    lbl_1_data_8E8[30] = 0.0f;
    lbl_1_data_8E8[31] = 0.0f;
    lbl_1_data_8E8[32] = 14.7f;
    lbl_1_data_8E8[33] = 176.7f;
    lbl_1_data_8E8[34] = 0.0f;
    lbl_1_data_8E8[35] = 191.5f;
    lbl_1_data_8E8[36] = -530.3f;
    lbl_1_data_8E8[37] = 0.0f;
    lbl_1_data_8E8[38] = -162.0f;
    lbl_1_data_8E8[39] = -353.5f;
    lbl_1_data_8E8[40] = 0.0f;
    lbl_1_data_8E8[41] = 14.7f;
    lbl_1_data_8E8[42] = -176.7f;
    lbl_1_data_8E8[43] = 0.0f;
    lbl_1_data_8E8[44] = 191.5f;
    lbl_1_data_8E8[45] = 0.0f;
    lbl_1_data_8E8[46] = 0.0f;
    lbl_1_data_8E8[47] = 368.30002f;
    lbl_1_bss_E8 = 140.0f;
}

extern u8 lbl_1_rodata_7E8[];
extern u8 lbl_1_data_A98[];
extern f32 lbl_1_rodata_7E0[];
extern f32 lbl_1_rodata_7F4;
extern f32 lbl_1_rodata_7F8;
extern f32 lbl_1_rodata_7FC;
extern f32 lbl_1_rodata_800;
extern u8 lbl_1_rodata_790[];
/* fn_1_ADC0 @ 0xADC0 */
/* Motion object constructor: sets the three vtables, makes the 16 spot vectors (+0x68), the 16 model records (+0x28) and their motion setup (+0x128 index, +0x168 time), then the sub objects. */
struct M735Spots_s;
#define M735_SET_CB(dst, src)     do {         M784DELEGATE cbTmp = (src);         (dst) = cbTmp;     } while (0)
typedef struct M735Spots_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ u8 sub10[4];
    /* 0x014 */ void *vtbl14;
    /* 0x018 */ void *vtbl18;
    /* 0x01C */ M784DELEGATE cb;
    /* 0x028 */ M784MODELREC *model[16];
    /* 0x068 */ Vec pos[16];
    /* 0x128 */ s32 motion[16]; /* index into the 0 / 120 motion time table */
    /* 0x168 */ f32 mtime[16];
} M735SPOTS;
inline void M735VecCopy(Vec *dst, const Vec *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

#pragma dont_inline off
M735SPOTS *fn_1_ADC0(M735SPOTS *thisP)
{
    M735SPOTS *self = thisP;
    Vec scale;
    Vec pos;
    s32 i;

    fn_1_20CF8(self, 3);
    fn_1_2328C((struct M784Hook_s *)self->sub10);
    self->vtbl = lbl_1_data_50C;
    self->vtbl14 = lbl_1_data_50C + 0x10;
    fn_1_1C43C(&thisP->vtbl18);
    thisP->vtbl = lbl_1_data_AB0;
    thisP->vtbl14 = lbl_1_data_AB0 + 0x10;
    thisP->vtbl18 = lbl_1_data_AB0 + 0x20;
    scale = (*(const Vec *)lbl_1_rodata_7E8);
    scale.x = 0.0f;
    scale.y = lbl_1_rodata_7F8;
    scale.z = -692.3f;
    for (i = 0; i < 16; i++) {
        M784MODELREC *rec;

        pos = ((Vec *)lbl_1_data_9D8)[i];
        M735VecCopy(&thisP->pos[i], &pos);
        thisP->pos[i].y += lbl_1_rodata_7F8;
        thisP->motion[i] = lbl_1_rodata_790[i];
        rec = OpNew(2);
        if (rec != 0) {
            rec = fn_1_26C0C(rec, 0x710011);
        }
        thisP->model[i] = rec;
        fn_1_27C38(thisP->model[i]);
        fn_1_271D8(thisP->model[i], &pos);
        Hu3DMotionShiftStartEndSet(M735RecModel(thisP->model[i]), lbl_1_rodata_7E0[0], lbl_1_rodata_7E0[1]);
        Hu3DMotionTimeSet(M735RecModel(thisP->model[i]), lbl_1_rodata_7E0[thisP->motion[i]]);
        Hu3DMotionSpeedSet(M735RecModel(thisP->model[i]), 3.0f);
        thisP->mtime[i] = Hu3DMotionTimeGet(M735RecModel(thisP->model[i]));
        fn_1_270B8(thisP->model[i], 0x40000002);
        fn_1_2744C(thisP->model[i], 1);
    }
    fn_1_1C544(&thisP->vtbl18, 0);
    fn_1_27484((M784MODELREC *)thisP->sub10, 1);
    fn_1_2744C((M784MODELREC *)thisP->sub10, 4);
    M735_SET_CB(thisP->cb, *(M784DELEGATE *)lbl_1_data_A98);
    return thisP;
}
#pragma dont_inline reset

/* fn_1_ADB0 (m784 twin fn_1_12F8) */
asm void fn_1_ADB0(...)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_A7B8
}

/* fn_1_ADB8 (m784 twin fn_1_12F8) */
asm void fn_1_ADB8(...)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_A66C
}

/* fn_1_B10C (m784 twin fn_1_2E8) */
M784MARK *fn_1_B10C(M784MARK *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_AB0;
        thisP->vtbl14 = lbl_1_data_AB0 + 0x10;
        thisP->vtbl18 = lbl_1_data_AB0 + 0x20;
        fn_1_1C458(&thisP->vtbl18, 0);
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_50C;
            thisP->vtbl14 = lbl_1_data_50C + 0x10;
            fn_1_232E0((struct M784Hook_s *)thisP->sub10, 0);
            fn_1_20DD4(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_B1CC @ 0xB1CC */
/* Update: fires the delegate at +0x1C, then samples the motion time of the 16 models into the state. */
#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_B1CC(u8 *obj)
{
    s32 i;
    u8 *entry;
    u8 *state;
    void *t1;
    void *t2;

    t1 = lbl_1_bss_14;
    t2 = t1;
    state = (u8 *)t2;
    if (fn_1_171B0((M784DELEGATE *)(obj + 0x1C))) {
        (((M735PtmfObj *)obj)->*(*(M735PTMFN0 *)(obj + 0x1C)))();
    }
    for (i = 0; i < 16; i++) {
        entry = state + i * 0x18 + 0x16C;
        (void)entry; // MATCH HACK
        *(f32 *)(entry + 0x14) = *(f32 *)(obj + 0x168 + i * 4) = Hu3DMotionTimeGet(M735RecModel(*(M784MODELREC **)(obj + 0x28 + i * 4)));
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_B280 (m784 twin fn_1_580) */
void fn_1_B280(M784MARK *thisP)
{
    fn_1_B2AC(thisP);
}

/* fn_1_B2A8 (m784 twin fn_1_1290) */
void *fn_1_B2A8(a) void *a;
{
    return a;
}


s32 fn_1_B464(void *unused, Vec *a, Vec *b);
/* fn_1_B2AC @ 0xB2AC */
/* Per-frame scoring of the 16 x 4 table: for each entry a and player b whose MGPLAYER (at +0 of the player) passes
 * MgPlayerColAttrCheck(0x200) and whose Vec (+4) is within range of this+0x68 + a * 12 (fn_1_B464), fn_1_144E0 is
 * called, this+0x128 + a * 4 and state+0x110 + a * 4 flip parity, and the score of team +0x18 (state +0x37C) moves
 * up or down depending on whether the player matches the new parity. */
#pragma dont_inline off
void fn_1_B2AC(u8 *thisP)
{
    M735PLAYER *p;
    M735STATE *state;
    s32 a;
    s32 b;

    state = (M735STATE *)M735StateGet();
    for (a = 0; a < 16; a++) {
        for (b = 0; b < 4; b++) {
            p = &state->player[b];
            if ((u16)MgPlayerColAttrCheck(p->mgPlayer, 0x200) != 0) {
                if ((u8)fn_1_B464(thisP, &p->pos, (Vec *)(thisP + 0x68 + a * 0xC)) != 0) {
                    fn_1_144E0(1, 0x608, &p->pos);
                    fn_1_B78C((M735SPOTS *)thisP, a, *(s32 *)(thisP + 0x128 + a * 4));
                    state->spotSide[a] = *(s32 *)(thisP + 0x128 + a * 4) = (*(s32 *)(thisP + 0x128 + a * 4) + 1) % 2;
                    if (p->side == *(s32 *)(thisP + 0x128 + a * 4)) {
                        state->score[p->side] += 1;
                        state->score[(p->side + 1) % 2] -= 1;
                    } else {
                        state->score[p->side] -= 1;
                        state->score[(p->side + 1) % 2] += 1;
                    }
                }
            }
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline off
/* fn_1_B464 @ 0xB464 */
/* Returns 1 when the distance between a and b is under lbl_1_rodata_820 (180; sqrt of PSVECSquareDistance), 0 when it
 * is 180 or more. The first argument is never read. */
s32 fn_1_B464(void *unused, Vec *a, Vec *b)
{
    f32 d;

    d = sqrt(PSVECSquareDistance(a, b));
    if (d >= lbl_1_rodata_820) {
        return 0;
    }
    return 1;
}

#pragma dont_inline reset

/* fn_1_B624 @ 0xB624 */
/* Message handler: type 0 copies the model data (fn_1_B6B8) and loads the data_AA4 vector at +0x1C. */
void fn_1_B624(M735SPOTS *thisP, s32 *msg)
{
    switch (msg[1]) {
    case 0: {
        M784DELEGATE cb;

        fn_1_B6B8((u8 *)thisP);
        cb = *(M784DELEGATE *)lbl_1_data_AA4;
        thisP->cb = cb;
        break;
    }
    case 3:
    case 4:
        break;
    }
}

/* fn_1_B6B8 @ 0xB6B8 */
/* Copies the 16 words at +0x128 into the game state at +0x110. */
void fn_1_B6B8(u8 *src)
{
    u8 *state;
    u8 *a;
    u8 *b;
    s32 i;

    a = (u8 *)lbl_1_bss_14;
    b = a;
    state = b;

    for (i = 0; i < 16; i++) {
        *(s32 *)(state + 0x110 + i * 4) = *(s32 *)(src + 0x128 + i * 4);
    }
}

/* fn_1_B724 @ 0xB724 */
/* Sets attribute 0x40000002 on model i of the model table at +0x28 when it is valid. */
void fn_1_B724(M735SPOTS *thisP, s32 i)
{
    if (fn_1_283BC(thisP->model[i])) {
        fn_1_270B8(thisP->model[i], 0x40000002);
    }
}

/* fn_1_B78C @ 0xB78C */
/* Pulses model i of the table at +0x28: sets then clears attribute 0x40000002, then sets or clears 0x40000004
 * depending on the flag. */
void fn_1_B78C(M735SPOTS *thisP, s32 i, s32 flag)
{
    fn_1_270B8(thisP->model[i], 0x40000002);
    fn_1_270F0(thisP->model[i], 0x40000002);
    if (flag == 1) {
        fn_1_270B8(thisP->model[i], 0x40000004);
    } else {
        fn_1_270F0(thisP->model[i], 0x40000004);
    }
}

/* fn_1_B834 (m784 twin fn_1_1290) */
void *fn_1_B834(a) void *a;
{
    return a;
}

/* fn_1_B838 @ 0xB838 */
void fn_1_B838(void)
{
    lbl_1_bss_F0 = 0.27240694f;
    lbl_1_bss_F4 = 150.0f;
    lbl_1_bss_F8 = 30.000002f;
    lbl_1_bss_FC = 100.0f;
    lbl_1_data_9D8[0] = 0.0f;
    lbl_1_data_9D8[1] = 0.0f;
    lbl_1_data_9D8[2] = -692.3f;
    lbl_1_data_9D8[3] = 176.7f;
    lbl_1_data_9D8[4] = 0.0f;
    lbl_1_data_9D8[5] = -515.5f;
    lbl_1_data_9D8[6] = 353.5f;
    lbl_1_data_9D8[7] = 0.0f;
    lbl_1_data_9D8[8] = -338.7f;
    lbl_1_data_9D8[9] = 530.3f;
    lbl_1_data_9D8[10] = 0.0f;
    lbl_1_data_9D8[11] = -162.0f;
    lbl_1_data_9D8[12] = -176.7f;
    lbl_1_data_9D8[13] = 0.0f;
    lbl_1_data_9D8[14] = -515.5f;
    lbl_1_data_9D8[15] = 0.0f;
    lbl_1_data_9D8[16] = 0.0f;
    lbl_1_data_9D8[17] = -338.7f;
    lbl_1_data_9D8[18] = 176.7f;
    lbl_1_data_9D8[19] = 0.0f;
    lbl_1_data_9D8[20] = -162.0f;
    lbl_1_data_9D8[21] = 353.5f;
    lbl_1_data_9D8[22] = 0.0f;
    lbl_1_data_9D8[23] = 14.7f;
    lbl_1_data_9D8[24] = -353.5f;
    lbl_1_data_9D8[25] = 0.0f;
    lbl_1_data_9D8[26] = -338.7f;
    lbl_1_data_9D8[27] = -176.7f;
    lbl_1_data_9D8[28] = 0.0f;
    lbl_1_data_9D8[29] = -162.0f;
    lbl_1_data_9D8[30] = 0.0f;
    lbl_1_data_9D8[31] = 0.0f;
    lbl_1_data_9D8[32] = 14.7f;
    lbl_1_data_9D8[33] = 176.7f;
    lbl_1_data_9D8[34] = 0.0f;
    lbl_1_data_9D8[35] = 191.5f;
    lbl_1_data_9D8[36] = -530.3f;
    lbl_1_data_9D8[37] = 0.0f;
    lbl_1_data_9D8[38] = -162.0f;
    lbl_1_data_9D8[39] = -353.5f;
    lbl_1_data_9D8[40] = 0.0f;
    lbl_1_data_9D8[41] = 14.7f;
    lbl_1_data_9D8[42] = -176.7f;
    lbl_1_data_9D8[43] = 0.0f;
    lbl_1_data_9D8[44] = 191.5f;
    lbl_1_data_9D8[45] = 0.0f;
    lbl_1_data_9D8[46] = 0.0f;
    lbl_1_data_9D8[47] = 368.30002f;
    lbl_1_bss_100 = 140.0f;
}

/* fn_1_BD34 (m784 twin fn_1_12F8) */
asm void fn_1_BD34(...)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_B2A8
}

/* fn_1_BD3C (m784 twin fn_1_12F8) */
asm void fn_1_BD3C(...)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_B10C
}

/* fn_1_BD44 (m784 twin fn_1_1310) */
asm void fn_1_BD44(...)
{
    nofralloc
    subi r3, r3, 0x18
    b fn_1_B624
}

/* fn_1_BD4C (m784 twin fn_1_1310) */
asm void fn_1_BD4C(...)
{
    nofralloc
    subi r3, r3, 0x18
    b fn_1_B10C
}

/* fn_1_BD54 @ 0xBD54 */
/* True when point (a +4, a +0xC) lies strictly inside the box around (b +0, b +8) with margin bss_10C. */
u8 fn_1_BD54(f32 *a, f32 *b)
{
    if (a[1] > b[0] + lbl_1_bss_10C) {
        return 0;
    }
    if (a[1] <= b[0] - lbl_1_bss_10C) {
        return 0;
    }
    if (a[3] > b[2] + lbl_1_bss_10C) {
        return 0;
    }
    if (a[3] <= b[2] - lbl_1_bss_10C) {
        return 0;
    }
    return 1;
}

/* fn_1_BE04 @ 0xBE04 */
extern f32 lbl_1_rodata_954;
extern f32 lbl_1_rodata_960;
extern f32 lbl_1_rodata_964;
extern f32 lbl_1_rodata_968;
extern u8 lbl_1_data_C2C[];
extern u8 lbl_1_data_C38[];
extern u8 lbl_1_data_CE0[];
extern u8 lbl_1_data_C20[];
extern f32 lbl_1_data_BC0[];
extern f32 lbl_1_rodata_944[];
extern f32 lbl_1_rodata_888[];
extern f32 lbl_1_rodata_958;
extern f32 lbl_1_rodata_95C;
/* Player object constructor: finds the slot of the pad in the order table, creates the actor and the controller. */
#pragma cplusplus on
extern "C" u8 *fn_1_BE04(u8 *obj, s32 pad, s32 *order)
{
    MGACTOR_PARAM param;
    s32 i;
    Vec *home;
    M784VEC *v2;
    void *ctrl;
    s32 team;
    M784VEC *v1;
    s32 t;

    fn_1_20CF8(obj, 1);
    fn_1_1C43C(obj + 0x10);
    *(void **)(obj + 8) = lbl_1_data_CE0;
    *(void **)(obj + 0x10) = lbl_1_data_CE0 + 0x10;
    *(s32 *)(obj + 0x18) = pad;
    *(s32 *)(obj + 0x2C) = RandMod(0x32);
    *(u8 *)(obj + 0x40) = 0;
    *(s32 *)(obj + 0x6C) = 0;
    *(s32 *)(obj + 0x70) = -1;
    v1 = (M784VEC *)(obj + 0x74);
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = 0;
    *(s32 *)(obj + 0x80) = 0;
    *(s32 *)(obj + 0x84) = 0;
    *(u8 *)(obj + 0x88) = 0;
    *(u8 *)(obj + 0x89) = 0;
    *(char **)(obj + 0x8C) = CharModelItemHookGet(GwPlayerConf[*(s32 *)(obj + 0x18)].charNo, 2, 0);
    *(s32 *)(obj + 0x90) = 0;
    *(s32 *)(obj + 0x94) = 0;
    *(f32 *)(obj + 0x98) = lbl_1_rodata_954;
    for (i = 0; i < 4; i++) {
        if (*(s32 *)(obj + 0x18) == order[i]) {
            break;
        }
    }
    *(s32 *)(obj + 0x1C) = i;
    if (i < 2) {
        team = 0;
    } else {
        team = 1;
    }
    *(s32 *)(obj + 0x24) = team;
    t = (s32)SecToFramesF32(lbl_1_rodata_944[*(s32 *)(obj + 0x1C)]);
    *(s32 *)(obj + 0x84) = t;
    *(s32 *)(obj + 0x28) = GwPlayerConf[*(s32 *)(obj + 0x18)].charNo;
    fn_1_1C544(obj + 0x10, 0);
    {
        M784DELEGATE cbTmp = *(M784DELEGATE *)lbl_1_data_C20;

        *(M784DELEGATE *)(obj + 0x9C) = cbTmp;
    }
    param.height = lbl_1_rodata_958;
    param.radius = lbl_1_rodata_95C;
    param.param = *(s32 *)(obj + 0x1C);
    param.type = 0;
    param.attr = 0;
    param.correctHookParam = 0;
    param.narrowHook = (COL_NARROW_HOOK)fn_1_C4E8;
    param.correctHook = 0;
    *(MGPLAYER **)(obj + 0x68) = MgPlayerCreate(pad, &param, 2, 1, -1, 0);
    *(s16 *)(obj + 0x14) = *(s32 *)((u8 *)(*(MGPLAYER **)(obj + 0x68))->actor + 4);
    *(s16 *)(obj + 0x16) = *(s16 *)((u8 *)*(MGPLAYER **)(obj + 0x68) + 2);
    Hu3DModelShadowSet(*(s16 *)(obj + 0x14));
    Hu3DModelLayerSet(*(s16 *)(obj + 0x14), 2);
    CharEffectLayerSet(6);
    CharModelVoiceFlagSet(*(s32 *)(obj + 0x28), 1);
    Hu3DModelCameraSet(*(s16 *)(obj + 0x14), 1);
    *(f32 *)(obj + 0x44) = lbl_1_rodata_954;
    *(f32 *)(obj + 0x48) = lbl_1_rodata_954;
    *(f32 *)(obj + 0x4C) = lbl_1_rodata_954;
    *(f32 *)(obj + 0x50) = lbl_1_rodata_954;
    *(f32 *)(obj + 0x54) = lbl_1_rodata_954;
    *(f32 *)(obj + 0x58) = lbl_1_rodata_954;
    home = &((Vec *)lbl_1_data_BC0)[*(s32 *)(obj + 0x1C)];
    *(f32 *)(obj + 0x44) = home->x;
    *(f32 *)(obj + 0x48) = home->y;
    *(f32 *)(obj + 0x4C) = home->z;
    *(f32 *)(obj + 0x3C) = lbl_1_rodata_888[*(s32 *)(obj + 0x1C)];
    *(s32 *)(obj + 0x30) = 0;
    MgActorPosSetHit(*(MGPLAYER **)(obj + 0x68), (HuVecF *)(obj + 0x44));
    Hu3DModelPosSetV(*(s16 *)(obj + 0x14), (Vec *)(obj + 0x44));
    Hu3DModelRotSet(*(s16 *)(obj + 0x14), lbl_1_rodata_954, *(f32 *)(obj + 0x3C), lbl_1_rodata_954);
    MgActorRotYSet(*(MGACTOR **)(*(u8 **)(obj + 0x68) + 0x3C), *(f32 *)(obj + 0x3C));
    MgPlayerVibrateCreate(*(MGPLAYER **)(obj + 0x68));
    MgPlayerDespawnSet(*(MGACTOR **)(*(u8 **)(obj + 0x68) + 0x3C));
    MgPlayerAttrSet(*(MGPLAYER **)(obj + 0x68), 1);
    ctrl = fn_1_C41C(obj, *(s32 *)(obj + 0x18));
    if (*(void **)(obj + 0x6C) != ctrl) {
        delete *(M735CtrlInV **)(obj + 0x6C);
        *(void **)(obj + 0x6C) = ctrl;
    }
    *(s32 *)(obj + 0x78) = 0;
    fn_1_C770(obj, 0xB00000);
    fn_1_C770(obj, 0xB00001);
    fn_1_C770(obj, 0xB00022);
    fn_1_C770(obj, 0xAA0031);
    fn_1_C770(obj, 0xB0001F);
    fn_1_C770(obj, 0xB00010);
    MgActorColMaskSet(*(MGACTOR **)(*(u8 **)(obj + 0x68) + 0x3C), 0xFFFF);
    CharMotionDataClose(*(s16 *)(obj + 0x16));
    MgPlayerColAttrSet(*(MGPLAYER **)(obj + 0x68), 0x200);
    MgPlayerColAttrSet(*(MGPLAYER **)(obj + 0x68), 0x10);
    MgPlayerColAttrSet(*(MGPLAYER **)(obj + 0x68), 2);
    MgPlayerColAttrSet(*(MGPLAYER **)(obj + 0x68), 0x40);
    MgPlayerColAttrSet(*(MGPLAYER **)(obj + 0x68), 0x80);
    return obj;
}
#pragma cplusplus reset

/* fn_1_C2DC @ 0xC2DC */

/* Player object destructor: drops the item model, the motion list and the owned controller. */
extern u8 lbl_1_data_CE0[];
#pragma cplusplus on
extern "C" u8 *fn_1_C2DC(u8 *o, s16 del)
{
    if (o != 0) {
        *(void **)(o + 8) = lbl_1_data_CE0;
        *(void **)(o + 0x10) = lbl_1_data_CE0 + 0x10;
        MgPlayerColDisable(*(MGACTOR **)(*(u8 **)(o + 0x68) + 0x3C));
        if (o + 0x80 != 0) {
            u8 *m = *(u8 **)(o + 0x80);

            if (m != 0) {
                if (m != 0) {
                    fn_1_27070((M784MODELREC *)m, -1);
                }
                OpDelete(m);
            }
        }
        if (o + 0x74 != 0) {
            if (o + 0x74 != 0) {
                if (o + 0x74 != 0) {
                    u8 *const *p = (u8 *const *)(o + 0x7C);

                    if (*p != 0) {
                        u8 **q = (u8 **)(o + 0x7C);
                        u8 *d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        if (o + 0x6C != 0) {
            delete *(M735CtrlInV **)(o + 0x6C);
        }
        fn_1_1C458(o + 0x10, 0);
        fn_1_20DD4(o, 0);
        if (del > 0) {
            OpDelete(o);
        }
    }
    return o;
}
#pragma cplusplus reset

/* fn_1_C41C @ 0xC41C */
/* Controller factory: a human slot gets the 0xA8 byte pad controller (fn_1_370, with the CPU difficulty), a COM
 * slot the 0x4C byte controller (fn_1_70). */
void *fn_1_C41C(u8 *owner, s32 slot)
{
    if (GwPlayerConf[slot].iscom != 0) {
        u8 *obj = OpNew(0xA8);

        if (obj != 0) {
            obj = fn_1_370(obj, owner, *(s32 *)(owner + 0x1C), GwPlayerConf[slot].dif);
        }
        return obj;
    } else {
        u8 *obj = OpNew(0x4C);

        if (obj != 0) {
            obj = fn_1_70(obj, (M735CTRLOWNER *)owner);
        }
        return obj;
    }
}

/* fn_1_C4E8 @ 0xC4E8 */
/* Message handler: when idle, looks up the element named in the message and passes it on; returns 1 if handled. */
s32 fn_1_C4E8(u8 *thisP, s32 *msg)
{
    void *c;
    s32 elem;
    void *a;
    void *b;

    if (msg[2] != 0) {
        return 0;
    }
    a = lbl_1_bss_14;
    b = a;
    c = b;
    elem = fn_1_6A48(c, msg[1]);
    fn_1_C55C((u8 *)elem);
    return 1;
}

/* fn_1_C55C @ 0xC55C */
/* Idle fidget: until the player's entry (+0x31) is flagged, counts +0x90 up to +0x2C, then rolls a new
 * threshold below 30 and flags the entry. */
void fn_1_C55C(u8 *thisP)
{
    u8 *state;
    void *t1 = lbl_1_bss_14;
    void *t2 = t1;
    u8 *entry;

    state = t2;
    entry = state + *(s32 *)(thisP + 0x1C) * 0x34 + 0x34;

    if (entry[0x31] == 0) {
        (*(s32 *)(thisP + 0x90))++;
        if (*(s32 *)(thisP + 0x90) >= *(s32 *)(thisP + 0x2C)) {
            *(s32 *)(thisP + 0x2C) = RandMod(30);
            *(s32 *)(thisP + 0x90) = 0;
            entry[0x31] = 1;
        }
    }
}

/* fn_1_C5F4 @ 0xC5F4 */
/* Controller per-frame update: updates the target object, fires the delegate at +0x9C, refreshes the position and
 * heading from the actor. */
#pragma cplusplus on
extern "C" void fn_1_C5F4(u8 *obj)
{
    void *t2;
    void *t;

    t = *(void **)(obj + 0x6C);
    t2 = t;
    fn_1_0((u8 *)t2);
    if (fn_1_171B0((M784DELEGATE *)(obj + 0x9C))) {
        (((M735PtmfObj *)obj)->*(*(M735PTMFN0 *)(obj + 0x9C)))();
    }
    fn_1_E0C8((M735WalkerView_s *)obj);
    MgActorPosGet(*(MGACTOR **)((u8 *)*(MGPLAYER **)(obj + 0x68) + 0x3C), (HuVecF *)(obj + 0x44));
    MgActorRotYGet(*(MGACTOR **)((u8 *)*(MGPLAYER **)(obj + 0x68) + 0x3C), (f32 *)(obj + 0x3C));
}
#pragma cplusplus reset

/* fn_1_C684 @ 0xC684 */
/* Switches the character motion to entry `idx` of its motion list (mode 1: no blend). */
void fn_1_C684(u8 *thisP, u32 idx, u8 mode, u8 loop, f32 shift)
{
    if (*(u32 *)(thisP + 0x70) != idx || mode != 0) {
        s16 mot;
        s16 *p = (s16 *)fn_1_E8B0(thisP + 0x74, idx);

        mot = *p;

        CharModelAttrSet(*(s16 *)(thisP + 0x16), 0x40000002);
        if (mode == 1) {
            CharMotionSet(*(s16 *)(thisP + 0x16), mot);
        } else {
            CharMotionShiftSet(*(s16 *)(thisP + 0x16), mot, lbl_1_rodata_954, shift, loop == 0 ? 0x40000001 : 0);
        }
        CharMotionSpeedSet(*(s16 *)(thisP + 0x16), lbl_1_rodata_960);
        *(u32 *)(thisP + 0x70) = idx;
    }
}

/* fn_1_C770 @ 0xC770 */
/* Creates a character motion for the character at +0x16 and appends its id to the s16 vector at +0x74. */
void fn_1_C770(u8 *thisP, s32 dataNum)
{
    s16 mot = CharMotionCreate(*(s16 *)(thisP + 0x16), dataNum);
    u16 **pdata = (u16 **)(thisP + 0x7C);
    u16 *end = *pdata + *(s32 *)(thisP + 0x78);

    fn_1_E928((M784S16VEC *)(thisP + 0x74), end, 1, (u16 *)&mot);
}

/* fn_1_C7E4 @ 0xC7E4 */
/* Walker state change for the message type: 0 spawns the player at +0x44 and copies lbl_1_data_C2C to +0x9C, 3 resets
 * the player attributes and sets the actor mask, 4 sets the state flag at bss_14 +0x168 and the player attribute, 5 sets
 * the frame count at +0x84 from lbl_1_rodata_964 and copies lbl_1_data_C38 to +0x9C, 6 runs the motion change (state 4
 * when the player at +0x1C has no win, state 3 otherwise). Motion changes use the table entry fn_1_E8B0 returns. */
/* Walker motion change: nothing when the motion is already playing, else start the entry of /*
 * Entry `no` of the walker's motion table. */
static inline s16 *M735MotionAt(u8 *thisP, u32 no)
{
    return fn_1_E8B0((S16VEC *)(thisP + 0x74), no);
}
/* Walker motion change: nothing when the motion is already playing, else start the entry of the
 * motion table at +0x74 with a shift and remember it at +0x70. */
static inline void M735WalkerMotion(u8 *thisP, u32 no, u32 attr)
{
    s16 mot;

    if (*(u32 *)(thisP + 0x70) == no) {
        (void)mot; // MATCH HACK
        return;
    }
    mot = *M735MotionAt(thisP, no);
    CharModelAttrSet(*(s16 *)(thisP + 0x16), 0x40000002);
    CharMotionShiftSet(*(s16 *)(thisP + 0x16), mot, lbl_1_rodata_954, lbl_1_rodata_968, attr);
    CharMotionSpeedSet(*(s16 *)(thisP + 0x16), lbl_1_rodata_960);
    *(s32 *)(thisP + 0x70) = no;
}

#pragma cplusplus on
#pragma dont_inline off
extern "C" void fn_1_C7E4(u8 *obj, M784MSG *msg)
{
    u8 *state;
    M735PLAYER *pl;
    s32 frames;

    state = M735StateGet();
    pl = (M735PLAYER *)(state + *(s32 *)(obj + 0x1C) * 0x34 + 0x34);
    switch (msg->type) {
    case 0: {
        Vec c;

        MgPlayerSpawn(*(MGPLAYER **)(obj + 0x68), (HuVecF *)(obj + 0x44));
        c = *(Vec *)lbl_1_data_C2C;
        *(Vec *)(obj + 0x9C) = c;
        break;
    }
    case 3:
        MgPlayerAttrReset(*(MGPLAYER **)(obj + 0x68), 1);
        MgActorColMaskSet(*(MGACTOR **)(*(u8 **)(obj + 0x68) + 0x3C), 0xFF00FF);
        break;
    case 4:
        *(u8 *)(state + 0x168) = 1;
        MgPlayerAttrSet(*(MGPLAYER **)(obj + 0x68), 1);
        break;
    case 5: {
        Vec c;

        frames = SecToFramesF32(lbl_1_rodata_964);
        *(s32 *)(obj + 0x84) = frames;
        c = *(Vec *)lbl_1_data_C38;
        *(Vec *)(obj + 0x9C) = c;
        break;
    }
    case 6:
        if (pl->winner != 0) {
            M735WalkerMotion(obj, 4, 0);
        } else {
            M735WalkerMotion(obj, 3, 0);
        }
        break;
    }
}
#pragma dont_inline reset
#pragma cplusplus reset

typedef struct { s32 v[2]; } M735PAIR;

/* fn_1_CAE4 @ 0xCAE4 */
/* Counts this+0x84 down to 0; at zero it switches the player to mode 1, restarts the count from lbl_1_rodata_980 and
 * chases the position picked from lbl_1_data_AE8 (by this+0x1C / 2, 12 bytes each) with fn_1_CAE4's MgActorVecChase,
 * copying lbl_1_data_C44 to +0x9C on arrival. */
void fn_1_CAE4(u8 *thisP)
{
    M735PAIR arr;
    u8 flag;
    s32 frames;
    Vec v;
    Vec c;

    arr = *(M735PAIR *)lbl_1_rodata_978;
    flag = 0;
    if (*(s32 *)(thisP + 0x84) > 0) {
        if ((*(s32 *)(thisP + 0x84) -= 1) == 0) {
            flag = 1;
        }
    }
    if (flag != 0) {
        MgPlayerModeSet(*(MGPLAYER **)(thisP + 0x68), 1);
        frames = (s32)SecToFramesF32(lbl_1_rodata_980);
        *(s32 *)(thisP + 0x84) = frames;
    }
    v = *(Vec *)((u8 *)lbl_1_data_AE8 + arr.v[*(s32 *)(thisP + 0x1C) / 2] * 12);
    if (MgActorVecChase(*(MGPLAYER **)(thisP + 0x68), (HuVecF *)&v, lbl_1_rodata_980, lbl_1_rodata_980) != 0) {
        c = *(Vec *)lbl_1_data_C44;
        *(Vec *)(thisP + 0x9C) = c;
    }
}

typedef struct { s32 v[4]; } M735QUAD;

/* fn_1_CC3C @ 0xCC3C */
/* Chases the position picked from lbl_1_data_AE8 (by this+0x1C in lbl_1_rodata_984, 12 bytes each) with MgActorVecChase;
 * on arrival the bss_14 counter at +0x150 goes up and lbl_1_data_C50 is copied to +0x9C. */
void fn_1_CC3C(u8 *thisP)
{
    u8 *state;
    void *t1;
    void *t2;
    M735QUAD arr;
    Vec v;
    Vec c;

    arr = *(M735QUAD *)lbl_1_rodata_984;
    v = *(Vec *)((u8 *)lbl_1_data_AE8 + arr.v[*(s32 *)(thisP + 0x1C)] * 12);
    t1 = lbl_1_bss_14;
    t2 = t1;
    state = t2;
    if (MgActorVecChase(*(MGPLAYER **)(thisP + 0x68), (HuVecF *)&v, lbl_1_rodata_980, lbl_1_rodata_980) != 0) {
        *(s32 *)(state + 0x150) += 1;
        c = *(Vec *)lbl_1_data_C50;
        *(Vec *)(thisP + 0x9C) = c;
    }
}

/* fn_1_CD60 @ 0xCD60 */
/* When bss_14 +0x150 is 4: despawns the actor of this+0x68, and unless this+0x70 is already 1 starts motion table entry 1
 * (fn_1_E8B0 at +0x74) and sets this+0x70 to 1. Then copies lbl_1_data_C5C to +0x9C. */
#pragma dont_inline off
void fn_1_CD60(u8 *thisP)
{
    M735STATE *state;
    Vec c;

    state = (M735STATE *)M735StateGet();
    if (state->unk150 == 4) {
        MgPlayerDespawnSet(*(MGACTOR **)(*(u8 **)(thisP + 0x68) + 0x3C));
        M735WalkerMotion(thisP, 1, 0x40000001);
        c = *(Vec *)lbl_1_data_C5C;
        *(Vec *)(thisP + 0x9C) = c;
    }
}
#pragma dont_inline reset

/* fn_1_E170 @ 0xE170 */
/* Turns this+0x3C toward the target angle a by a step of b: the angle is wrapped by 360 while it is negative,
 * then stepped toward a, the model is rotated and the actor's Y rotation set. Returns 1 when the remaining
 * difference is smaller than b. */
s32 fn_1_E170(u8 *thisP, f32 a, f32 b)
{
    f32 ang;
    f32 diff;
    f32 absd;
    s32 n;

    ang = *(f32 *)(thisP + 0x3C);
    n = 0;
    while (!(ang >= lbl_1_rodata_954) && ang < lbl_1_rodata_9A0) {
        if (ang < lbl_1_rodata_954) {
            ang += lbl_1_rodata_9A0;
        } else {
            ang -= lbl_1_rodata_9A0;
        }
        n++;
        n >= 5; /* the remains of a compiled-out assert: the target still computes it */
    }
    *(f32 *)(thisP + 0x3C) = ang;
    if (*(f32 *)(thisP + 0x3C) > a) {
        *(f32 *)(thisP + 0x3C) -= b;
    } else {
        *(f32 *)(thisP + 0x3C) += b;
    }
    Hu3DModelRotSet(*(s16 *)(thisP + 0x14), lbl_1_rodata_954, *(f32 *)(thisP + 0x3C), lbl_1_rodata_954);
    MgActorRotYSet(*(MGACTOR **)(*(u8 **)(thisP + 0x68) + 0x3C), *(f32 *)(thisP + 0x3C));
    diff = *(f32 *)(thisP + 0x3C) - a;
    if (diff < lbl_1_rodata_954) {
        absd = -diff;
    } else {
        absd = diff;
    }
    if (absd < b) {
        return 1;
    }
    return 0;
}

extern Vec lbl_1_rodata_9E4;
extern f32 lbl_1_rodata_9B4;
extern Vec lbl_1_rodata_9A8;
extern Vec lbl_1_data_CA4;

/* fn_1_D670 @ 0xD670 */
/* Per-frame placement of the walker: shadow on/off by height (this+0x48 <= 0), push the actor's record (this+0x18)
 * to this+0x44 by fn_1_E31C, and when the height is above lbl_1_rodata_9B4 place the model and the actor there and
 * reset the player's flags. The slot record at bss_14 + 0x370 / +0x374 is inserted through fn_1_ECEC, and
 * lbl_1_data_CA4 goes to +0x9C. */
#pragma cplusplus on
namespace std {
namespace __fn_1_D670 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p) : position(p) {}
};
struct __pointer_list {
    u32 size_;
    __link tail_;
    __link *tail() { return &tail_; }
    __list_iterator end() { return __list_iterator(tail()); }
};
extern "C" __list_iterator fn_1_ECEC(__pointer_list *self, const __list_iterator &where, void *const &element);
inline void push_back(__pointer_list *owner, void *const &value) { fn_1_ECEC(owner, owner->end(), value); }
#pragma dont_inline off
extern "C" void fn_1_D670(u8 *obj)
{
    u8 *state;
    u8 *rec;
    Vec *me;
    Vec *vp;
    Vec *wp;
    Vec c;
    Vec tmp;

    state = M735StateGet();
    rec = state + *(s32 *)(obj + 0x1C) * 0x34 + 0x34;
    if (*(f32 *)(obj + 0x48) <= lbl_1_rodata_954) {
        Hu3DModelShadowReset(*(s16 *)(obj + 0x14));
    } else {
        Hu3DModelShadowSet(*(s16 *)(obj + 0x14));
    }
    fn_1_E31C(obj);
    if (*(f32 *)(obj + 0x48) <= lbl_1_rodata_9B4) {
        me = (Vec *)(state + *(s32 *)(obj + 0x18) * 0x34 + 0x38);
        me->x = *(f32 *)(obj + 0x44);
        me->y = *(f32 *)(obj + 0x48);
        me->z = *(f32 *)(obj + 0x4C);
        Hu3DModelPosSetV(*(s16 *)(obj + 0x14), (HuVecF *)(obj + 0x44));
        MgActorPosSetHit(*(MGPLAYER **)(obj + 0x68), (HuVecF *)(obj + 0x44));
        tmp = lbl_1_rodata_9A8;
        MgActorPosSetHit(*(MGPLAYER **)(obj + 0x68), (HuVecF *)(obj + 0x44));
        MgActorPosSet(*(MGACTOR **)(*(u8 **)(obj + 0x68) + 0x3C), (HuVecF *)(obj + 0x44));
        Hu3DModelPosSetV(*(s16 *)(obj + 0x14), (HuVecF *)(obj + 0x44));
        Hu3DModelRotSet(*(s16 *)(obj + 0x14), lbl_1_rodata_954, *(f32 *)(obj + 0x3C), lbl_1_rodata_954);
        MgActorRotYSet(*(MGACTOR **)(*(u8 **)(obj + 0x68) + 0x3C), *(f32 *)(obj + 0x3C));
        MgPlayerModeAttrReset(*(MGPLAYER **)(obj + 0x68), 0x1F);
        MgPlayerAttrReset(*(MGPLAYER **)(obj + 0x68), 0x304);
        Hu3DModelScaleSet(*(s16 *)(obj + 0x14), lbl_1_rodata_960, lbl_1_rodata_960, lbl_1_rodata_960);
        Hu3DModelAttrReset(*(s16 *)(obj + 0x14), 1);
        *(u8 *)(*(u8 **)(obj + 0x68) + 0x12) = 0;
        *(f32 *)(*(u8 **)(obj + 0x68) + 0x14) = lbl_1_rodata_954;
        *(f32 *)(*(u8 **)(obj + 0x68) + 0x18) = lbl_1_rodata_954;
        *(f32 *)(*(u8 **)(*(u8 **)(obj + 0x68) + 0x3C) + 0x68) = lbl_1_rodata_954;
        *(f32 *)(*(u8 **)(*(u8 **)(obj + 0x68) + 0x3C) + 0x70) = lbl_1_rodata_954;
        *(f32 *)(*(u8 **)(*(u8 **)(obj + 0x68) + 0x3C) + 0x38) = lbl_1_rodata_954;
        vp = (Vec *)(*(u8 **)(*(u8 **)(obj + 0x68) + 0x3C) + 0x20);
        vp->x = tmp.x;
        vp->y = tmp.y;
        vp->z = tmp.z;
        wp = (Vec *)(*(u8 **)(*(u8 **)(obj + 0x68) + 0x3C) + 0x2C);
        wp->x = tmp.x;
        wp->y = tmp.y;
        wp->z = tmp.z;
        *(f32 *)(*(u8 **)(*(u8 **)(obj + 0x68) + 0x3C) + 0x38) = lbl_1_rodata_954;
        MgPlayerAttrSet(*(MGPLAYER **)(obj + 0x68), 1);
        MgPlayerDespawnSet(*(MGACTOR **)(*(u8 **)(obj + 0x68) + 0x3C));
        push_back((__pointer_list *)(state + 0x370), *(void **)(obj + 0x1C));
        c = lbl_1_data_CA4;
        *(Vec *)(obj + 0x9C) = c;
    }
}
#pragma dont_inline reset
class __done;
}
}
#pragma cplusplus reset

/* fn_1_ECEC @ 0xECEC */
/* std::list<void *>::insert(where, element) (MSL, out of line): allocates a node, copies element into it, links it
 * before where, count++ and returns the node as the iterator. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_ECEC {
template <class T, T Value> struct number {
    operator T() const { return Value; }
};
template <class First, class Second> class __ref_pair {
public:
    First &first_;
    Second second_;
    __ref_pair(First &a, const Second &b) : first_(a), second_(b) {}
    First &first() { return first_; }
    Second &second() { return second_; }
    const Second &second() const { return second_; }
};
template <class First, class Second> class __empty_pair : private First {
public:
    Second second_;
    __empty_pair() {}
    __empty_pair(const First &a, const Second &b) : First(a), second_(b) {}
    First &first() { return *this; }
    const First &first() const { return *this; }
    Second &second() { return second_; }
    const Second &second() const { return second_; }
};
template <class T, class Allocator, class Count> class alloc_ptr {
public:
    __ref_pair<Allocator, __empty_pair<Count, T *> > allocation_state;
    alloc_ptr(T *pointer, Allocator &a, Count count) : allocation_state(a, __empty_pair<Count, T *>(count, pointer)) {}
    ~alloc_ptr()
    {
        if (get() != 0) {
            allocation_state.first().deallocate(get(), capacity());
        }
    }
    u32 capacity() const { return count(); }
    const Count &count() const { return allocation_state.second().first(); }
    T *get() const { return allocation_state.second().second(); }
    T *operator->() const { return get(); }
    T *release()
    {
        T *result = get();
        allocation_state.second().second() = 0;
        return result;
    }
};
struct node_base {
    node_base *previous;
    node_base *next;
};
template <class T> struct node : node_base {
    T value;
};
struct iterator {
    node_base *position;
    iterator(node_base *p = 0) : position(p) {}
    iterator(const iterator &other) : position(other.position) {}
};
typedef number<u32, 1> one;
extern "C" one lbl_1_bss_134;
template <class T, char *Text> class __list {
public:
    __empty_pair<allocator<T, Text>, u32> allocation_count_;
    __empty_pair<allocator<node<T>, Text>, node_base> storage_;
    static void insert_nodes(node_base *following, node_base *head, node_base *tail)
    {
        following->previous->next = head;
        head->previous = following->previous;
        following->previous = tail;
        tail->next = following;
    }
    u32 &count() { return allocation_count_.second(); }
    const u32 &count() const { return allocation_count_.second(); }
    bool empty() const { return count() == 0; }
    node_base *end_node() { return &storage_.second(); }
    iterator begin() { return iterator(end_node()->next); }
    iterator end() { return iterator(end_node()); }
    allocator<T, Text> &allocator_ref() { return allocation_count_.first(); }
    static void unlink_nodes(node_base *first, node_base *last)
    {
        first->previous->next = last->next;
        last->next->previous = first->previous;
    }
    static void destroy_value(T *value) {}
    iterator erase(iterator first, iterator last)
    {
        if (first.position == last.position) {
            return last;
        }
        unlink_nodes(first.position, last.position->previous);
        while (first.position != last.position) {
            destroy_value(&static_cast<node<T> *>(first.position)->value);
            node<T> *victim = static_cast<node<T> *>(first.position);
            first.position = first.position->next;
            node_alloc().deallocate(victim, 1);
            --count();
        }
        return last;
    }
    allocator<node<T>, Text> &node_alloc() { return storage_.first(); }
};
extern "C" char lbl_1_data_D3F[];
typedef __list<void *, lbl_1_data_D3F> __pointer_list;
extern "C" iterator fn_1_ECEC(__pointer_list *self, iterator where, void *const &element)
{
    alloc_ptr<node<void *>, allocator<node<void *>, lbl_1_data_D3F>, one> added(self->node_alloc().allocate(1),
                                                                                self->node_alloc(), one(lbl_1_bss_134));
    allocator<void *, lbl_1_data_D3F>().construct(&added->value, element);
    node<void *> *new_node = added.release();
    __pointer_list::insert_nodes(where.position, new_node, new_node);
    ++self->count();
    return iterator(new_node);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_E31C @ 0xE31C */
/* Push step over the four entries of the state list (bss_14 + 0x2EC + i * 0x20). Each entry is compared with the
 * record at bss_14 + 0x34 + (this+0x18) * 0x34 (its Vec at +4). An entry closer than lbl_1_bss_130 pushes this
 * along the unit vector from the entry to the record (scaled by lbl_1_rodata_980); the actor's float at +0x70 is
 * cleared, and the summed push moves this+0x44 and the actor and model are placed there. */
#pragma dont_inline off
void fn_1_E31C(u8 *thisP)
{
    void *t1 = lbl_1_bss_14;
    void *t2 = t1;
    u8 *state;
    u8 *rec;
    s32 i;
    f64 d2;
    f32 dist;
    Vec *e;

    state = (u8 *)t2;
    rec = state + *(s32 *)(thisP + 0x18) * 0x34 + 0x34;
    for (i = 0; i < 4; i++) {
        e = (Vec *)(state + i * 0x20 + 0x2EC);
        dist = sqrt(PSVECSquareDistance((Vec *)(rec + 4), e));
        {
            Vec dir = lbl_1_rodata_9E4;

            PSVECSubtract((Vec *)(rec + 4), e, &dir);
            if (lbl_1_rodata_954 != dir.x && lbl_1_rodata_954 != dir.y && lbl_1_rodata_954 != dir.z) {
                PSVECNormalize(&dir, &dir);
                PSVECScale(&dir, &dir, lbl_1_rodata_980);
            }
            if (dist < lbl_1_bss_130) {
                Vec c;

                *(f32 *)(*(u8 **)(*(u8 **)(thisP + 0x68) + 0x3C) + 0x70) = lbl_1_rodata_954;
                c = dir;
                PSVECAdd((Vec *)(thisP + 0x44), &c, (Vec *)(thisP + 0x44));
                MgActorPosSet(*(MGACTOR **)(*(u8 **)(thisP + 0x68) + 0x3C), (HuVecF *)(thisP + 0x44));
                Hu3DModelPosSetV(*(s16 *)(thisP + 0x14), (HuVecF *)(thisP + 0x44));
            }
        }
    }
}
#pragma dont_inline reset

extern Vec lbl_1_data_CBC;

/* fn_1_DA0C @ 0xDA0C */
/* Copies the slot record float at +0x1C (bss_14 + 0x2EC + idx * 0x20, idx = this+0x1C) to this+0x3C and rotates the
 * model to it. When the player entry bss_14 + 0x54 + idx * 0x34 is 2, motion entry 2 (fn_1_E8B0 at +0x74) starts
 * unless this+0x70 is already 2, then lbl_1_data_CBC is copied to +0x9C. */
#pragma dont_inline off
void fn_1_DA0C(u8 *thisP)
{
    u8 *state;
    M735SPOTSLOT *slot;
    Vec c;

    state = M735StateGet();
    slot = (M735SPOTSLOT *)(state + *(s32 *)(thisP + 0x1C) * 0x20 + 0x2EC);
    *(f32 *)(thisP + 0x3C) = slot->radius;
    Hu3DModelRotSet(*(s16 *)(thisP + 0x14), lbl_1_rodata_954, *(f32 *)(thisP + 0x3C), lbl_1_rodata_954);
    if (*(s32 *)(state + *(s32 *)(thisP + 0x1C) * 0x34 + 0x54) == 2) {
        M735WalkerMotion(thisP, 2, 0x40000001);
        c = lbl_1_data_CBC;
        *(Vec *)(thisP + 0x9C) = c;
    }
}
#pragma dont_inline reset

/* fn_1_CE70 @ 0xCE70 */
/* Steers the model toward the angle lbl_1_rodata_898[this+0x1C] with fn_1_E170 and rotates the model to it. When the
 * steer reports arrival, the motion (fn_1_E8B0 entry 0) is started unless this+0x70 is already 0, the player is
 * respawned, bss_14 +0x150 goes up and lbl_1_data_C68 is copied to +0x9C. */
#pragma dont_inline off
void fn_1_CE70(u8 *thisP)
{
    M735STATE *state;
    Vec c;

    state = (M735STATE *)M735StateGet();
    Hu3DModelRotSet(*(s16 *)(thisP + 0x14), lbl_1_rodata_954, lbl_1_rodata_898[*(s32 *)(thisP + 0x1C)], lbl_1_rodata_954);
    if ((u8)fn_1_E170(thisP, lbl_1_rodata_898[*(s32 *)(thisP + 0x1C)], lbl_1_rodata_994) != 0) {
        M735WalkerMotion(thisP, 0, 0x40000001);
        MgPlayerSpawn(*(MGPLAYER **)(thisP + 0x68), (HuVecF *)(thisP + 0x44));
        state->unk150 += 1;
        c = *(Vec *)lbl_1_data_C68;
        *(Vec *)(thisP + 0x9C) = c;
    }
}
#pragma dont_inline reset

/* fn_1_D14C @ 0xD14C */
/* Counts this+0x84 down; at zero, unless this+0x70 is already 1, starts motion table entry 1 (fn_1_E8B0 at +0x74) and
 * sets this+0x70 to 1. Then copies lbl_1_data_C8C to +0x9C. */
/* Counts the walker's frame counter at +0x84 down; true on the frame it reaches zero. */
static inline u8 M735WalkerCountDown(u8 *thisP)
{
    u8 flag;

    flag = 0;
    if (*(s32 *)(thisP + 0x84) > 0) {
        if ((*(s32 *)(thisP + 0x84) -= 1) == 0) {
            flag = 1;
        }
    }
    return flag;
}
static inline u8 M735WalkerTimeUp(u8 *thisP)
{
    return M735WalkerCountDown(thisP);
}
#pragma dont_inline off
void fn_1_D14C(u8 *thisP)
{
    Vec c;

    if (M735WalkerTimeUp(thisP)) {
        M735WalkerMotion(thisP, 1, 0x40000001);
        c = *(Vec *)lbl_1_data_C8C;
        *(Vec *)(thisP + 0x9C) = c;
    }
}
#pragma dont_inline reset

/* fn_1_D274 @ 0xD274 */
/* Steers this+0x3C with fn_1_E170 (step lbl_1_rodata_9A4) toward lbl_1_rodata_9A0 when the angle is below
 * lbl_1_rodata_99C, otherwise toward lbl_1_rodata_954. On arrival motion entry 0 (fn_1_E8B0 at +0x74) starts unless
 * this+0x70 is already 0, then lbl_1_data_C98 is copied to +0x9C. */
#pragma dont_inline off
void fn_1_D274(u8 *thisP)
{
    Vec c;

    if (*(f32 *)(thisP + 0x3C) >= lbl_1_rodata_99C) {
        if ((u8)fn_1_E170(thisP, lbl_1_rodata_9A0, lbl_1_rodata_9A4) == 0) {
            return;
        }
    } else {
        if ((u8)fn_1_E170(thisP, lbl_1_rodata_954, lbl_1_rodata_9A4) == 0) {
            return;
        }
    }
    M735WalkerMotion(thisP, 0, 0x40000001);
    c = *(Vec *)lbl_1_data_C98;
    *(Vec *)(thisP + 0x9C) = c;
}
#pragma dont_inline reset

/* fn_1_CA54 @ 0xCA54 */
/* Places the controlled model at (0, 1000, 0), refreshes it and respawns the player. */
void fn_1_CA54(u8 *thisP)
{
    f64 y;

    fn_1_D3D8(thisP);
    y = 1000.0;
    *(f32 *)(thisP + 0x44) = 0.0f;
    *(f32 *)(thisP + 0x48) = (f32)y;
    *(f32 *)(thisP + 0x4C) = 0.0f;
    fn_1_D490(thisP);
    Hu3DModelPosSetV(*(s16 *)(thisP + 0x14), (HuVecF *)(thisP + 0x44));
    fn_1_D418(thisP);
}

/* fn_1_CFF0 @ 0xCFF0 */
/* State: when the game state's counter (+0x150) reaches 8 waits 0.25 s, then switches the state delegate. */
void fn_1_CFF0(M735PLAYEROBJ *thisP)
{
    u8 *state;
    s32 frames;
    void *t1;
    void *t2;

    t1 = lbl_1_bss_14;
    t2 = t1;
    state = t2;
    if (*(s32 *)(state + 0x150) == 8) {
        M784DELEGATE cbTmp;

        frames = SecToFramesF32(0.25f);
        thisP->timer = frames;
        cbTmp = *(M784DELEGATE *)lbl_1_data_C74;
        thisP->state = cbTmp;
    }
}

/* fn_1_D098 @ 0xD098 */
/* State: forces player mode 1; when the countdown at +0x84 ends sets mode 5 and switches the state delegate. */
void fn_1_D098(u8 *thisP)
{
    u8 done;

    MgPlayerModeSet(*(MGPLAYER **)(thisP + 0x68), 1);
    done = 0;
    if (*(s32 *)(thisP + 0x84) > 0) {
        if (--(*(s32 *)(thisP + 0x84)) == 0) {
            done = 1;
        }
    }
    if (done) {
        M784DELEGATE cbTmp;

        MgPlayerModeSet(*(MGPLAYER **)(thisP + 0x68), 5);
        cbTmp = *(M784DELEGATE *)lbl_1_data_C80;
        *(M784DELEGATE *)(thisP + 0x9C) = cbTmp;
    }
}

/* fn_1_D3D8 @ 0xD3D8 */
void fn_1_D3D8(u8 *thisP)
{
    MgPlayerAttrSet(*(MGPLAYER **)(thisP + 0x68), 1);
    MgPlayerDespawnSet(*(MGACTOR **)((u8 *)*(MGPLAYER **)(thisP + 0x68) + 0x3C));
}

/* fn_1_D418 @ 0xD418 */
/* Respawns the player at +0x44 (clearing attribute 1 unless the state says otherwise). */
#pragma dont_inline off
void fn_1_D418(u8 *thisP)
{
    u8 *state = M735StateGet();

    if (*(u8 *)(state + 0x168) == 0) {
        MgPlayerAttrReset(*(MGPLAYER **)(thisP + 0x68), 1);
    }
    MgPlayerSpawn(*(MGPLAYER **)(thisP + 0x68), (HuVecF *)(thisP + 0x44));
}
#pragma dont_inline reset

/* fn_1_D490 @ 0xD490 */
extern Vec lbl_1_rodata_9A8;
/* Places the player model and actor at +0x44 and clears its motion state. */
void fn_1_D490(u8 *thisP)
{
    Vec zero = lbl_1_rodata_9A8;

    MgActorPosSetHit(*(MGPLAYER **)(thisP + 0x68), (HuVecF *)(thisP + 0x44));
    MgActorPosSet(*(MGACTOR **)(*(u8 **)(thisP + 0x68) + 0x3C), (HuVecF *)(thisP + 0x44));
    Hu3DModelPosSetV(*(s16 *)(thisP + 0x14), (Vec *)(thisP + 0x44));
    Hu3DModelRotSet(*(s16 *)(thisP + 0x14), lbl_1_rodata_954, *(f32 *)(thisP + 0x3C), lbl_1_rodata_954);
    MgActorRotYSet(*(MGACTOR **)(*(u8 **)(thisP + 0x68) + 0x3C), *(f32 *)(thisP + 0x3C));
    MgPlayerModeAttrReset(*(MGPLAYER **)(thisP + 0x68), 0x1F);
    MgPlayerAttrReset(*(MGPLAYER **)(thisP + 0x68), 0x304);
    Hu3DModelScaleSet(*(s16 *)(thisP + 0x14), lbl_1_rodata_960, lbl_1_rodata_960, lbl_1_rodata_960);
    Hu3DModelAttrReset(*(s16 *)(thisP + 0x14), 1);
    (*(u8 **)(thisP + 0x68))[0x12] = 0;
    *(f32 *)(*(u8 **)(thisP + 0x68) + 0x14) = lbl_1_rodata_954;
    *(f32 *)(*(u8 **)(thisP + 0x68) + 0x18) = lbl_1_rodata_954;
    *(f32 *)(*(u8 **)(*(u8 **)(thisP + 0x68) + 0x3C) + 0x68) = lbl_1_rodata_954;
    *(f32 *)(*(u8 **)(*(u8 **)(thisP + 0x68) + 0x3C) + 0x70) = lbl_1_rodata_954;
    *(f32 *)(*(u8 **)(*(u8 **)(thisP + 0x68) + 0x3C) + 0x38) = lbl_1_rodata_954;
    {
        Vec *d = (Vec *)(*(u8 **)(*(u8 **)(thisP + 0x68) + 0x3C) + 0x20);

        d->x = zero.x;
        d->y = zero.y;
        d->z = zero.z;
    }
    {
        Vec *d = (Vec *)(*(u8 **)(*(u8 **)(thisP + 0x68) + 0x3C) + 0x2C);

        d->x = zero.x;
        d->y = zero.y;
        d->z = zero.z;
    }
    *(f32 *)(*(u8 **)(*(u8 **)(thisP + 0x68) + 0x3C) + 0x38) = lbl_1_rodata_954;
}

/* fn_1_D978 @ 0xD978 */
/* Switches the state delegate to data_CB0 when the player's entry (+0x20) is 1. */
void fn_1_D978(u8 *thisP)
{
    u8 *entry;
    u8 *state;
    void *t1 = lbl_1_bss_14;
    void *t2 = t1;

    state = t2;
    entry = state + *(s32 *)(thisP + 0x1C) * 0x34 + 0x34;

    if (*(s32 *)(entry + 0x20) == 1) {
        M784DELEGATE cbTmp = *(M784DELEGATE *)lbl_1_data_CB0;

        *(M784DELEGATE *)(thisP + 0x9C) = cbTmp;
    }
}

/* fn_1_DB58 @ 0xDB58 */
extern u8 lbl_1_data_CC8[];
extern f32 lbl_1_rodata_968;

#pragma dont_inline off
/* Spawns the player at its start record (+0x2EC + slot * 0x20) when it is not active and resets its state. */
void fn_1_DB58(u8 *thisP)
{
    u8 *state;
    u8 *rec;
    Vec p;

    state = M735StateGet();
    rec = state + *(s32 *)(thisP + 0x1C) * 0x20 + 0x2EC;
    p = *(Vec *)rec;

    PSVECAdd(&p, (Vec *)(rec + 0xC), &p);
    p.y = p.y - 50.0f;
    p.x = p.x + 70.0 * sin(3.141592653589793 * *(f32 *)(rec + 0x1C) / 180.0);
    p.z = p.z + 70.0 * cos(3.141592653589793 * *(f32 *)(rec + 0x1C) / 180.0);
    *(f32 *)(thisP + 0x44) = p.x;
    *(f32 *)(thisP + 0x48) = p.y;
    *(f32 *)(thisP + 0x4C) = p.z;
    *(f32 *)(thisP + 0x3C) = *(f32 *)(rec + 0x1C);
    Hu3DModelPosSetV(*(s16 *)(thisP + 0x14), (Vec *)(thisP + 0x44));
    Hu3DModelRotSet(*(s16 *)(thisP + 0x14), lbl_1_rodata_954, *(f32 *)(thisP + 0x3C), lbl_1_rodata_954);
    if (*(s32 *)(state + *(s32 *)(thisP + 0x1C) * 0x34 + 0x54) == 0) {
        M784DELEGATE cbTmp;
        Vec zero;

        M735WalkerMotion(thisP, 0, 0x40000001);
        zero = lbl_1_rodata_9A8;
        MgActorPosSetHit(*(MGPLAYER **)(thisP + 0x68), (HuVecF *)(thisP + 0x44));
        MgActorPosSet(*(MGACTOR **)(*(u8 **)(thisP + 0x68) + 0x3C), (HuVecF *)(thisP + 0x44));
        Hu3DModelPosSetV(*(s16 *)(thisP + 0x14), (Vec *)(thisP + 0x44));
        Hu3DModelRotSet(*(s16 *)(thisP + 0x14), lbl_1_rodata_954, *(f32 *)(thisP + 0x3C), lbl_1_rodata_954);
        MgActorRotYSet(*(MGACTOR **)(*(u8 **)(thisP + 0x68) + 0x3C), *(f32 *)(thisP + 0x3C));
        MgPlayerModeAttrReset(*(MGPLAYER **)(thisP + 0x68), 0x1F);
        MgPlayerAttrReset(*(MGPLAYER **)(thisP + 0x68), 0x304);
        Hu3DModelScaleSet(*(s16 *)(thisP + 0x14), lbl_1_rodata_960, lbl_1_rodata_960, lbl_1_rodata_960);
        Hu3DModelAttrReset(*(s16 *)(thisP + 0x14), 1);
        (*(u8 **)(thisP + 0x68))[0x12] = 0;
        *(f32 *)(*(u8 **)(thisP + 0x68) + 0x14) = lbl_1_rodata_954;
        *(f32 *)(*(u8 **)(thisP + 0x68) + 0x18) = lbl_1_rodata_954;
        *(f32 *)(*(u8 **)(*(u8 **)(thisP + 0x68) + 0x3C) + 0x68) = lbl_1_rodata_954;
        *(f32 *)(*(u8 **)(*(u8 **)(thisP + 0x68) + 0x3C) + 0x70) = lbl_1_rodata_954;
        *(f32 *)(*(u8 **)(*(u8 **)(thisP + 0x68) + 0x3C) + 0x38) = lbl_1_rodata_954;
        {
            Vec *d = (Vec *)(*(u8 **)(*(u8 **)(thisP + 0x68) + 0x3C) + 0x20);

            d->x = zero.x;
            d->y = zero.y;
            d->z = zero.z;
        }
        {
            Vec *d = (Vec *)(*(u8 **)(*(u8 **)(thisP + 0x68) + 0x3C) + 0x2C);

            d->x = zero.x;
            d->y = zero.y;
            d->z = zero.z;
        }
        *(f32 *)(*(u8 **)(*(u8 **)(thisP + 0x68) + 0x3C) + 0x38) = lbl_1_rodata_954;
        MgPlayerSpawn(*(MGPLAYER **)(thisP + 0x68), (HuVecF *)(thisP + 0x44));
        MgActorRotYSet(*(MGACTOR **)(*(u8 **)(thisP + 0x68) + 0x3C), *(f32 *)(rec + 0x1C));
        MgPlayerModeSet(*(MGPLAYER **)(thisP + 0x68), 2);
        cbTmp = *(M784DELEGATE *)lbl_1_data_CC8;
        *(M784DELEGATE *)(thisP + 0x9C) = cbTmp;
    }
}

/* fn_1_DF68 (m752 look-alike fn_1_9C00) */
/* Player state change once fn_1_E020 allows it: resets attr 1 unless the game is frozen, then sets the delegate. */
extern u8 lbl_1_data_CD4[];
#pragma dont_inline reset
#pragma dont_inline off
void fn_1_DF68(u8 *thisP)
{
    u8 *state = M735StateGet();

    if (fn_1_E020(thisP)) {
        if (*(u8 *)(state + 0x168) == 0) {
            MgPlayerAttrReset(*(MGPLAYER **)(thisP + 0x68), 1);
        }
        M784_SET_CB(*(M784DELEGATE *)(thisP + 0x9C), *(M784DELEGATE *)lbl_1_data_CD4);
    }
}
#pragma dont_inline reset

/* fn_1_E020 @ 0xE020 */
/* True when the controller is blocked (fn_1_E0C8) or its player touches collision attribute 2. */
u8 fn_1_E020(u8 *thisP)
{
    u8 *state;
    void *t1 = lbl_1_bss_14;
    void *t2 = t1;
    u8 *entry;

    state = t2;
    entry = state + *(s32 *)(thisP + 0x18) * 0x34 + 0x34;

    if (fn_1_E0C8((M735WALKERVIEW *)thisP)) {
        return 1;
    }
    if ((u16)MgPlayerColAttrCheck(*(MGPLAYER **)(thisP + 0x68), 2) != 0) {
        return 1;
    }
    return 0;
}

/* fn_1_E0C8 @ 0xE0C8 */
/* Ground check: asks the actor for the collision normal along the down vector data_9D8; stores the hit flag in the
 * player's entry (+0x32) and returns it. */
#pragma dont_inline off
u8 fn_1_E0C8(M735WALKERVIEW *thisP)
{
    u8 *state = M735StateGet();
    u8 *entry = state + thisP->slot * 0x34 + 0x34;
    Vec n = lbl_1_rodata_9D8;

    if (MgActorColNormalSet(*(MGACTOR **)((u8 *)thisP->mgPlayer + 0x3C), (HuVecF *)&n)) {
        entry[0x32] = 1;
        return 1;
    }
    entry[0x32] = 0;
    return 0;
}
#pragma dont_inline reset

/* fn_1_E614 @ 0xE614 */
/* Destructor of a holder that owns one heap object. */
u8 *fn_1_E614(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        u8 *inner = *(u8 **)thisP;

        if (inner != 0) {
            if (inner != 0) {
                fn_1_27070((M784MODELREC *)inner, -1);
            }
            OpDelete(inner);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_E690 (m784 twin fn_1_46BC) */
M784INTVEC *fn_1_E690(M784INTVEC *thisP, s16 del)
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

/* fn_1_E724 (m784 twin fn_1_4750) */
M784INTVEC *fn_1_E724(M784INTVEC *thisP, s16 del)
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

/* fn_1_E7B0 (m784 twin fn_1_9F44) */
#pragma cplusplus on
class M735CtrlV {
public:
    virtual ~M735CtrlV();
};
#pragma cplusplus reset

#pragma auto_inline off

#pragma cplusplus on
extern "C" M784CTRLHOLDER *fn_1_E7B0(M784CTRLHOLDER *self, s16 del)
{
    if (self != 0) {
        delete (M735CtrlV *)self->ctrl;
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus off

#pragma auto_inline reset

/* fn_1_E82C (m784 twin fn_1_4B10) */
M784INTVEC *fn_1_E82C(M784INTVEC *thisP, s16 del)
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

/* fn_1_E8B0 @ 0xE8B0 */
/* Bounds checked element access of the s16 vector (data pointer at +8, count at +4). */
#pragma dont_inline on
s16 * fn_1_E8B0(S16VEC *v, u32 idx)
{
    s16 *const *p;

    if (idx >= v->size) {
        fprintf(&__files[2], lbl_1_data_D04);
        fn_800F6464();
    }
    p = &v->data;
    return *p + idx;
}
#pragma dont_inline off

/* fn_1_E928 (m784 twin fn_1_22820) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_E928 {
extern "C" char lbl_1_data_D3F[];
extern "C" char lbl_1_data_D22[];
extern "C" void fn_1_E928(__vector<u16, lbl_1_data_D3F> *self, u16 *position, u32 count, const u16 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_D22);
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

/* fn_1_ECD8 (m784 twin fn_1_1290) */
#pragma dont_inline reset
void *fn_1_ECD8(a) void *a;
{
    return a;
}


#pragma dont_inline reset
/* fn_1_ECDC (m784 twin fn_1_12F8) */
asm void fn_1_ECDC(...)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_C7E4
}


/* fn_1_ECE4 (m784 twin fn_1_12F8) */
asm void fn_1_ECE4(...)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_C2DC
}


#pragma dont_inline off
/* fn_1_EE60 @ 0xEE60 */
/* Container destructor: deletes the node chain head at +4, then the container. */
M735BUFOWNER * fn_1_EE60(M735BUFOWNER *thisP, s16 del)
{
    void *v2;
    void **a2;
    void **b2;
    void **a1;
    void **a3;
    void **a4;
    void *c;
    void **b00;
    void **volatile b0;
    void **b1;
    void **b3;
    void *v;
    void **b4;
    if (thisP != 0) {
        a1 = &thisP->buf;
        a2 = a1;
        a3 = a2;
        a4 = a3;
        c = *a4;

        if (c != 0) {
            b00 = &thisP->buf;
            b0 = b00; /* MATCH HACK */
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


#pragma dont_inline reset
/* fn_1_EEF8 @ 0xEEF8 */
void fn_1_EEF8(void)
{
    lbl_1_bss_108 = 0.27240694f;
    lbl_1_bss_10C = 150.0f;
    lbl_1_bss_110 = 30.000002f;
    lbl_1_bss_114 = 100.0f;
    lbl_1_data_AE8[0] = 0.0f;
    lbl_1_data_AE8[1] = 0.0f;
    lbl_1_data_AE8[2] = -692.3f;
    lbl_1_data_AE8[3] = 176.7f;
    lbl_1_data_AE8[4] = 0.0f;
    lbl_1_data_AE8[5] = -515.5f;
    lbl_1_data_AE8[6] = 353.5f;
    lbl_1_data_AE8[7] = 0.0f;
    lbl_1_data_AE8[8] = -338.7f;
    lbl_1_data_AE8[9] = 530.3f;
    lbl_1_data_AE8[10] = 0.0f;
    lbl_1_data_AE8[11] = -162.0f;
    lbl_1_data_AE8[12] = -176.7f;
    lbl_1_data_AE8[13] = 0.0f;
    lbl_1_data_AE8[14] = -515.5f;
    lbl_1_data_AE8[15] = 0.0f;
    lbl_1_data_AE8[16] = 0.0f;
    lbl_1_data_AE8[17] = -338.7f;
    lbl_1_data_AE8[18] = 176.7f;
    lbl_1_data_AE8[19] = 0.0f;
    lbl_1_data_AE8[20] = -162.0f;
    lbl_1_data_AE8[21] = 353.5f;
    lbl_1_data_AE8[22] = 0.0f;
    lbl_1_data_AE8[23] = 14.7f;
    lbl_1_data_AE8[24] = -353.5f;
    lbl_1_data_AE8[25] = 0.0f;
    lbl_1_data_AE8[26] = -338.7f;
    lbl_1_data_AE8[27] = -176.7f;
    lbl_1_data_AE8[28] = 0.0f;
    lbl_1_data_AE8[29] = -162.0f;
    lbl_1_data_AE8[30] = 0.0f;
    lbl_1_data_AE8[31] = 0.0f;
    lbl_1_data_AE8[32] = 14.7f;
    lbl_1_data_AE8[33] = 176.7f;
    lbl_1_data_AE8[34] = 0.0f;
    lbl_1_data_AE8[35] = 191.5f;
    lbl_1_data_AE8[36] = -530.3f;
    lbl_1_data_AE8[37] = 0.0f;
    lbl_1_data_AE8[38] = -162.0f;
    lbl_1_data_AE8[39] = -353.5f;
    lbl_1_data_AE8[40] = 0.0f;
    lbl_1_data_AE8[41] = 14.7f;
    lbl_1_data_AE8[42] = -176.7f;
    lbl_1_data_AE8[43] = 0.0f;
    lbl_1_data_AE8[44] = 191.5f;
    lbl_1_data_AE8[45] = 0.0f;
    lbl_1_data_AE8[46] = 0.0f;
    lbl_1_data_AE8[47] = 368.30002f;
    lbl_1_bss_118 = 140.0f;
    lbl_1_bss_11C = SecToFrames(2);
    lbl_1_bss_120 = SecToFramesF(3.5);
    lbl_1_bss_124 = SecToFramesF(3.5);
    lbl_1_data_BC0[0] = -1000.0f;
    lbl_1_data_BC0[2] = -1000.0f;
    lbl_1_data_BC0[3] = -850.0f;
    lbl_1_data_BC0[5] = -850.0f;
    lbl_1_data_BC0[6] = 850.0f;
    lbl_1_data_BC0[8] = -850.0f;
    lbl_1_data_BC0[9] = 1000.0f;
    lbl_1_data_BC0[11] = -1000.0f;
    lbl_1_data_BF0[0] = -1500.0f;
    lbl_1_data_BF0[1] = 600.0f;
    lbl_1_data_BF0[2] = -338.7f;
    lbl_1_data_BF0[3] = 1500.0f;
    lbl_1_data_BF0[4] = 600.0f;
    lbl_1_data_BF0[5] = -338.7f;
    lbl_1_data_BF0[6] = -1500.0f;
    lbl_1_data_BF0[7] = 600.0f;
    lbl_1_data_BF0[8] = 14.7f;
    lbl_1_data_BF0[9] = 1500.0f;
    lbl_1_data_BF0[10] = 600.0f;
    lbl_1_data_BF0[11] = 14.7f;
    lbl_1_bss_130 = 100.0f;
}


/* fn_1_F668 (m784 twin fn_1_1320) */
ANIMDATA *fn_1_F668(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    HuSprAnimLock(anim);
    return anim;
}


/* fn_1_F6B4 @ 0xF6B4 */
extern f32 lbl_1_rodata_AEC;
extern f32 lbl_1_rodata_AF0;

/* Camera draw hook: mode 0 clears the fog, otherwise sets the fog and applies it to the camera. */
void fn_1_F6B4(s32 camNo, s32 mode)
{
    HU3D_CAMERA *cam;

    switch (mode) {
    case 0:
        Hu3DFogClear();
        break;
    case 1:
    default:
        Hu3DFogSet(lbl_1_rodata_AEC, lbl_1_rodata_AF0, 16, 24, 40);
        break;
    }
    cam = &Hu3DCamera[camNo];
    GXSetFog(FogData.fogType, FogData.fogStart, FogData.fogEnd, cam->near, cam->far, FogData.fogColor);
}


/* fn_1_F7A8 @ 0xF7A8 */
extern u8 lbl_1_data_E38[];
extern u8 lbl_1_data_E20[];
extern u8 lbl_1_rodata_AD0[];

/* Camera object constructor: base classes, state delegate, camera 1 and the two draw hooks. */
u8 *fn_1_F7A8(u8 *thisP)
{
    fn_1_20CF8(thisP, 6);
    fn_1_1C43C(thisP + 0x10);
    *(void **)(thisP + 8) = lbl_1_data_E38;
    *(void **)(thisP + 0x10) = lbl_1_data_E38 + 0x10;
    fn_1_1B5BC(thisP + 0x14);
    *(s32 *)(thisP + 0x3C) = 0;
    *(s32 *)(thisP + 0x40) = -1;
    M784_SET_CB(*(M784DELEGATE *)(thisP + 0x48), *(M784DELEGATE *)lbl_1_data_E20);
    fn_1_1C544(thisP + 0x10, 0);
    Hu3DCameraCreate(1);
    Hu3DBGColorSet(0, 0, 0);
    fn_1_23398();
    fn_1_23418(0, 0, (s32)fn_1_F6B4, 0);
    fn_1_23418(0, 1, (s32)fn_1_F6B4, 0);
    fn_1_19C40((struct M784Look_s *)(thisP + 0x14), (struct M784Pose_s *)lbl_1_rodata_AD0);
    return thisP;
}


/* fn_1_F8BC @ 0xF8BC */
/* Destructor with vtable data_E38 and a secondary base at +0x10. */
u8 *fn_1_F8BC(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)(thisP + 8) = lbl_1_data_E38;
        *(void **)(thisP + 0x10) = lbl_1_data_E38 + 0x10;
        fn_1_233DC();
        fn_1_1C458(thisP + 0x10, 0);
        fn_1_20DD4(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


/* fn_1_F940 @ 0xF940 */
/* Fires the callback delegate at +0x48 if one is set. */
void fn_1_F940(register u8 *thisP)
{
    if (fn_1_171B0((M784DELEGATE *)(thisP + 0x48))) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x48
            bl __ptmf_scall
            nop
        }
    }
}


/* fn_1_F988 (m784 twin fn_1_1290) */
void *fn_1_F988(a) void *a;
{
    return a;
}


/* fn_1_F98C @ 0xF98C */
/* Kills the model at +0x40 and resets the position at +0x48 from a constant. */
void fn_1_F98C(u8 *thisP)
{
    Vec v;

    Hu3DModelKill(*(s32 *)(thisP + 0x40));
    v = *(Vec *)lbl_1_data_E2C;
    *(Vec *)(thisP + 0x48) = v;
}


/* fn_1_F9F8 (m784 twin fn_1_1290) */
void *fn_1_F9F8(a) void *a;
{
    return a;
}

/* fn_1_F9FC (m784 twin fn_1_1290) */
void *fn_1_F9FC(a) void *a;
{
    return a;
}

/* fn_1_FA00 (m784 twin fn_1_1290) */
void *fn_1_FA00(a) void *a;
{
    return a;
}

/* fn_1_FA04 (m784 twin fn_1_1290) */
void *fn_1_FA04(a) void *a;
{
    return a;
}


/* fn_1_FA08 @ 0xFA08 */
void fn_1_FA08(M735MODELOWNER *thisP)
{
    Hu3DModelKill(thisP->model);
}


/* fn_1_FA3C @ 0xFA3C */
void fn_1_FA3C(void)
{
    lbl_1_bss_138 = 0.27240694f;
    lbl_1_bss_13C = 150.0f;
    lbl_1_bss_140 = 30.000002f;
    lbl_1_bss_144 = 100.0f;
    lbl_1_data_D60[0] = 0.0f;
    lbl_1_data_D60[1] = 0.0f;
    lbl_1_data_D60[2] = -692.3f;
    lbl_1_data_D60[3] = 176.7f;
    lbl_1_data_D60[4] = 0.0f;
    lbl_1_data_D60[5] = -515.5f;
    lbl_1_data_D60[6] = 353.5f;
    lbl_1_data_D60[7] = 0.0f;
    lbl_1_data_D60[8] = -338.7f;
    lbl_1_data_D60[9] = 530.3f;
    lbl_1_data_D60[10] = 0.0f;
    lbl_1_data_D60[11] = -162.0f;
    lbl_1_data_D60[12] = -176.7f;
    lbl_1_data_D60[13] = 0.0f;
    lbl_1_data_D60[14] = -515.5f;
    lbl_1_data_D60[15] = 0.0f;
    lbl_1_data_D60[16] = 0.0f;
    lbl_1_data_D60[17] = -338.7f;
    lbl_1_data_D60[18] = 176.7f;
    lbl_1_data_D60[19] = 0.0f;
    lbl_1_data_D60[20] = -162.0f;
    lbl_1_data_D60[21] = 353.5f;
    lbl_1_data_D60[22] = 0.0f;
    lbl_1_data_D60[23] = 14.7f;
    lbl_1_data_D60[24] = -353.5f;
    lbl_1_data_D60[25] = 0.0f;
    lbl_1_data_D60[26] = -338.7f;
    lbl_1_data_D60[27] = -176.7f;
    lbl_1_data_D60[28] = 0.0f;
    lbl_1_data_D60[29] = -162.0f;
    lbl_1_data_D60[30] = 0.0f;
    lbl_1_data_D60[31] = 0.0f;
    lbl_1_data_D60[32] = 14.7f;
    lbl_1_data_D60[33] = 176.7f;
    lbl_1_data_D60[34] = 0.0f;
    lbl_1_data_D60[35] = 191.5f;
    lbl_1_data_D60[36] = -530.3f;
    lbl_1_data_D60[37] = 0.0f;
    lbl_1_data_D60[38] = -162.0f;
    lbl_1_data_D60[39] = -353.5f;
    lbl_1_data_D60[40] = 0.0f;
    lbl_1_data_D60[41] = 14.7f;
    lbl_1_data_D60[42] = -176.7f;
    lbl_1_data_D60[43] = 0.0f;
    lbl_1_data_D60[44] = 191.5f;
    lbl_1_data_D60[45] = 0.0f;
    lbl_1_data_D60[46] = 0.0f;
    lbl_1_data_D60[47] = 368.30002f;
    lbl_1_bss_148 = 140.0f;
}


/* fn_1_FF38 (m784 twin fn_1_12F8) */
asm void fn_1_FF38(...)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_FA04
}


/* fn_1_FF40 (m784 twin fn_1_12F8) */
asm void fn_1_FF40(...)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_F8BC
}


/* fn_1_FF48 (m784 twin fn_1_0) */
ANIMDATA *fn_1_FF48(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    return anim;
}


/* fn_1_FF8C @ 0xFF8C */
/* Match timer wrapper constructor: base object registered in the list at bss_1AC, then the timer singleton
 * (bss_3C) with vtable data_F68 and a secondary base at +0x10. */
u8 *fn_1_FF8C(u8 *thisP)
{
    u8 *base = thisP;
    u8 *p;
    u8 *first = base;

    fn_1_252C0(first);
    *(void **)(base + 8) = lbl_1_data_F90;
    *(s32 *)(base + 0xC) = 0;
    fn_1_25384(base, (u8 *)&lbl_1_bss_1AC);
    fn_1_1C43C(thisP + 0x10);
    p = thisP + 0x14;
    if (p != 0) {
        p -= 0x14;
    }
    lbl_1_bss_3C = (GAMESHELL *)p;
    *(void **)(thisP + 8) = lbl_1_data_F68;
    *(void **)(thisP + 0x10) = lbl_1_data_F68 + 0x14;
    thisP[0x18] = 0;
    fn_1_1C544(thisP + 0x10, 0);
    return thisP;
}


/* fn_1_10058 @ 0x10058 */
/* Match timer wrapper destructor: kills the MgTimer, clears the singleton (bss_3C), runs the base destructors. */
u8 *fn_1_10058(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)(thisP + 8) = lbl_1_data_F68;
        *(void **)(thisP + 0x10) = lbl_1_data_F68 + 0x14;
        MgTimerKill(*(MGTIMER **)(thisP + 0x14));
        if (thisP + 0x14 != 0) {
            lbl_1_bss_3C = NULL;
        }
        fn_1_1C458(thisP + 0x10, 0);
        if (thisP != 0) {
            *(void **)(thisP + 8) = lbl_1_data_F90;
            if (thisP != 0) {
                fn_1_252CC(thisP, 0);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


/* fn_1_10118 (m784 twin fn_1_1290) */
void *fn_1_10118(a) void *a;
{
    return a;
}

/* fn_1_1011C (m784 twin fn_1_1290) */
void *fn_1_1011C(a) void *a;
{
    return a;
}


/* fn_1_10120 @ 0x10120 */
/* Creates the match timer (0x708 frames = 30 s, black background, record display on) and builds and destroys a
 * temporary 50 x 50 score box. */
void fn_1_10120(u8 *thisP)
{
    u8 box[0x2C];

    *(MGTIMER **)(thisP + 0x14) = MgTimerCreate(0);
    MgTimerParamSet(*(MGTIMER **)(thisP + 0x14), 0x708, 0, 0);
    MgTimerBackColorSet(*(MGTIMER **)(thisP + 0x14), 0, 0, 0);
    MgTimerRecordDispOn(*(MGTIMER **)(thisP + 0x14));
    ScoreBox_Ctor((SCOREBOX *)box, 0x32, 0x32);
    ScoreBox_Dtor((SCOREBOX *)box, -1);
    thisP[0x18] = 1;
}


/* Timer_DoneCheck (m784 twin Timer_DoneCheck) */
u8 Timer_DoneCheck(M784TIMER *thisP)
{
    u8 ret = 0;

    if (MgTimerDoneCheck(thisP->timer) && thisP->started) {
        ret = 1;
    }
    return ret;
}


/* fn_1_10200 (m752 twin fn_1_BA54) */
/* Timer holder message handler: 3 creates and shows the timer, 4 stops it. */
void fn_1_10200(u8 *thisP, M784MSG *msg)
{
    switch (msg->type) {
        case 3: {
            u8 box[0x2C];

            *(MGTIMER **)(thisP + 0x14) = MgTimerCreate(0);
            MgTimerParamSet(*(MGTIMER **)(thisP + 0x14), 0x708, 0, 0);
            MgTimerBackColorSet(*(MGTIMER **)(thisP + 0x14), 0, 0, 0);
            MgTimerRecordDispOn(*(MGTIMER **)(thisP + 0x14));
            ScoreBox_Ctor((SCOREBOX *)box, 0x32, 0x32);
            ScoreBox_Dtor((SCOREBOX *)box, -1);
            thisP[0x18] = 1;
            MgTimerModeOnSet(*(MGTIMER **)(thisP + 0x14), 1);
            break;
        }
        case 4:
            if (*(s32 *)((u8 *)*(MGTIMER **)(thisP + 0x14) + 0x14) == 0) {
                *(s32 *)((u8 *)*(MGTIMER **)(thisP + 0x14) + 0x14) = 1;
                *(s32 *)*(MGTIMER **)(thisP + 0x14) = 1;
            }
            break;
        case 2:
            break;
    }
}


/* fn_1_10688 @ 0x10688 */
/* Holder of two 4 byte members (+0x14): destroys the array, clears the singleton (bss_38), runs the base dtors. */
u8 *fn_1_10688(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)(thisP + 8) = lbl_1_data_F44;
        *(void **)(thisP + 0x10) = lbl_1_data_F44 + 0x10;
        __destroy_arr(thisP + 0x14, fn_1_10A14, 4, 2);
        if (thisP + 0x14 != 0) {
            lbl_1_bss_38 = NULL;
        }
        fn_1_1C458(thisP + 0x10, 0);
        fn_1_20DD4(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


/* fn_1_1073C @ 0x1073C */
/* Fires the callback delegate at +0x24 if one is set. */
void fn_1_1073C(register u8 *thisP)
{
    if (fn_1_171B0((M784DELEGATE *)(thisP + 0x24))) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x24
            bl __ptmf_scall
            nop
        }
    }
}


/* fn_1_10784 (m784 twin fn_1_1290) */
void *fn_1_10784(a) void *a;
{
    return a;
}


/* fn_1_10788 @ 0x10788 */
void fn_1_10788(u8 *thisP)
{
    Vec v;

    v = *(Vec *)lbl_1_data_F2C;
    *(Vec *)(thisP + 0x24) = v;
}


/* fn_1_107CC @ 0x107CC */
/* Pushes the two team scores (state +0x37C) to the two score displays at +0x1C. */
/* Team score display object: the two MgScore boxes. */
typedef struct M735ScoreObj_s {
    /* 0x00 */ u8 unk0[0x1C];
    /* 0x1C */ MGSCORE *score[2];
} M735SCOREOBJ;

void fn_1_107CC(M735SCOREOBJ *thisP)
{
    s32 i;
    u8 *state;
    void *t1;
    void *t2;

    t1 = lbl_1_bss_14;
    t2 = t1;
    state = t2;
    for (i = 0; i < 2; i++) {
        MgScoreValueIntSet(thisP->score[i], *(s32 *)(state + 0x37C + i * 4));
    }
}


/* fn_1_10840 @ 0x10840 */
/* Message handler: type 3 loads the data_F38 vector at +0x24. */
void fn_1_10840(u8 *thisP, s32 *msg)
{
    switch (msg[1]) {
    case 3: {
        Vec v = *(Vec *)lbl_1_data_F38;

        *(Vec *)(thisP + 0x24) = v;
        break;
    }
    }
}


/* fn_1_10894 (m784 twin GameShell_Release) */
GAMESHELL *fn_1_10894(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_3C = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


/* fn_1_108F0 (m784 twin GameShell_Release) */
GAMESHELL *fn_1_108F0(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_38 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


/* fn_1_1094C (m784 twin fn_1_1AF38) */
#pragma dont_inline on
void *fn_1_1094C(void *obj, s16 del)
{
    if (obj != 0) {
        ((M784OBJ *)obj)->vtbl = (void **)lbl_1_data_F90;
        if (obj != 0) {
            fn_1_252CC((LNODE *)obj, 0);
        }
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

/* fn_1_109B8 (m784 twin fn_1_13208) */
#pragma dont_inline off
void *fn_1_109B8(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_252CC(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* fn_1_10A10 (m784 twin fn_1_1290) */
#pragma dont_inline reset
void *fn_1_10A10(a) void *a;
{
    return a;
}

/* fn_1_10A14 (m784 twin fn_1_9F44) */
#pragma auto_inline off

#pragma cplusplus on
extern "C" M784CTRLHOLDER *fn_1_10A14(M784CTRLHOLDER *self, s16 del)
{
    if (self != 0) {
        delete (M735CtrlV *)self->ctrl;
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus off

#pragma auto_inline reset

extern s32 lbl_1_rodata_B90[4];
extern f64 lbl_1_rodata_BA8;
extern f32 lbl_1_rodata_BA0;
extern f32 lbl_1_rodata_BA4;
extern u8 lbl_1_data_F20[];
void ScoreBox_SetPos(SCOREBOX *box, f32 x, f32 y);
void ScoreBox_SetCharColor(SCOREBOX *box, s32 charNo);
void ScoreBox_SetAlpha(SCOREBOX *box, f32 alpha);
s32 ScoreBox_GetContentWidth(SCOREBOX *box);
f32 ScoreBox_GetContentLeft(SCOREBOX *box);
f32 ScoreBox_GetY(SCOREBOX *box);
/* fn_1_102F0 @ 0x102F0 */
/* Result board: a secondary base at +0x10, the state pointer bss_38 (+0x14 base), two score boxes (+0x14, +0x18) with one
 * MgScore digit readout each (+0x1C, +0x20), built from the two players of each team. */
typedef struct M735Pos4_s {
    s32 v[4];
} M735POS4;
#pragma cplusplus on
/* C++ views: the score box has a virtual destructor; the board owns its two boxes through auto_ptr-like slots and
 * registers itself through a singleton base at +0x14. The constructor is scorebox.c's ScoreBox_CtorMulti, which
 * carries this constructor's mangled name. */
class M735BoxV {
public:
    M735BoxV(s32 w, s32 unused, u8 *charNo, s32 num);
    virtual ~M735BoxV();
    u8 body[0x28];
};
struct M735BoxPtr {
    SCOREBOX *p;
    void reset(SCOREBOX *q)
    {
        if (p != q) {
            delete (M735BoxV *)p;
            p = q;
        }
    }
    SCOREBOX *operator->() const { return p; }
};
struct M735BoardHead {
    u8 head[0x14];
};
struct M735BoardSlots {
    M735BoxPtr box[2];
};
struct M735Board : M735BoardHead, M735BoardSlots {
    MGSCORE *score[2];
    Vec pos;
};

#pragma dont_inline off
extern "C" u8 *fn_1_102F0(u8 *obj)
{
    M735STATE *st3;
    M735STATE *st;
    M735STATE *st2;
    s32 tbl[2][2];
    u8 chars[2];
    s32 i;
    s32 n;
    s32 j;
    M735PLAYER *pl;
    MGSCORE *sc;
    f32 fw;
    f32 fx;
    Vec vt;

    fn_1_20CF8(obj, 0);
    fn_1_1C43C(obj + 0x10);
    lbl_1_bss_38 = (GAMESHELL *)static_cast<M735Board *>((M735BoardSlots *)(obj + 0x14));
    *(void **)(obj + 8) = lbl_1_data_F44;
    *(void **)(obj + 0x10) = lbl_1_data_F44 + 0x10;
    __construct_array(obj + 0x14, fn_1_10A90, fn_1_10A14, 4, 2);
    fn_1_1C544(obj + 0x10, 0);
    st = (M735STATE *)lbl_1_bss_14;
    st2 = st;
    st3 = st2;
    *(M735POS4 *)tbl = (*(M735POS4 *)lbl_1_rodata_B90);
    for (i = 0; i < 2; i++) {
        n = 0;
        for (j = 0; j < 4; j++) {
            pl = (M735PLAYER *)&st3->player[j];
            if (pl->side == i) {
                chars[n] = pl->charNo;
                n++;
            }
        }
        M735BoxPtr &slot = ((M735Board *)obj)->box[i];
        slot.reset((SCOREBOX *)new M735BoxV(0x28, 0x30, chars, 2));
        ScoreBox_SetPos(slot.operator->(), (f32)tbl[i][0], (f32)tbl[i][1]);
        ScoreBox_SetCharColor(slot.operator->(), i);
        ScoreBox_SetAlpha(slot.operator->(), 1.0f);
        sc = MgScoreCreate(0xBA001A, -1, 1);
        ((M735Board *)obj)->score[i] = sc;
        fw = (f32)(ScoreBox_GetContentWidth(slot.operator->()) - 0x28) / 2.0f;
        fx = *(f32 *)((u8 *)sc + 0x2C) / 2.0f + (fw + ScoreBox_GetContentLeft(slot.operator->()));
        MgScoreDigitNumSet(sc, 2);
        MgScoreColorSet(sc, 0xFF, 0xD8, 0x15);
        MgScorePosSet(sc, fx, ScoreBox_GetY(slot.operator->()));
        MgScoreDispOff(sc);
        MgScoreDispOn(sc);
    }
    vt = *(Vec *)lbl_1_data_F20;
    *(Vec *)(obj + 0x24) = vt;
    return obj;
}
#pragma dont_inline reset
#pragma cplusplus reset

/* fn_1_10A90 @ 0x10A90 */
void fn_1_10A90(void *p)
{
    fn_1_10ABC(p, 0);
}

/* fn_1_10ABC (m784 twin fn_1_2178C) */
#pragma dont_inline on
void fn_1_10ABC(M784CHROBJ *o, s32 slot)
{
    o->slot = slot;
}

/* fn_1_10AC4 @ 0x10AC4 */
void fn_1_10AC4(void)
{
    lbl_1_bss_150 = 0.27240694f;
    lbl_1_bss_154 = 150.0f;
    lbl_1_bss_158 = 30.000002f;
    lbl_1_bss_15C = 100.0f;
    lbl_1_data_E60[0] = 0.0f;
    lbl_1_data_E60[1] = 0.0f;
    lbl_1_data_E60[2] = -692.3f;
    lbl_1_data_E60[3] = 176.7f;
    lbl_1_data_E60[4] = 0.0f;
    lbl_1_data_E60[5] = -515.5f;
    lbl_1_data_E60[6] = 353.5f;
    lbl_1_data_E60[7] = 0.0f;
    lbl_1_data_E60[8] = -338.7f;
    lbl_1_data_E60[9] = 530.3f;
    lbl_1_data_E60[10] = 0.0f;
    lbl_1_data_E60[11] = -162.0f;
    lbl_1_data_E60[12] = -176.7f;
    lbl_1_data_E60[13] = 0.0f;
    lbl_1_data_E60[14] = -515.5f;
    lbl_1_data_E60[15] = 0.0f;
    lbl_1_data_E60[16] = 0.0f;
    lbl_1_data_E60[17] = -338.7f;
    lbl_1_data_E60[18] = 176.7f;
    lbl_1_data_E60[19] = 0.0f;
    lbl_1_data_E60[20] = -162.0f;
    lbl_1_data_E60[21] = 353.5f;
    lbl_1_data_E60[22] = 0.0f;
    lbl_1_data_E60[23] = 14.7f;
    lbl_1_data_E60[24] = -353.5f;
    lbl_1_data_E60[25] = 0.0f;
    lbl_1_data_E60[26] = -338.7f;
    lbl_1_data_E60[27] = -176.7f;
    lbl_1_data_E60[28] = 0.0f;
    lbl_1_data_E60[29] = -162.0f;
    lbl_1_data_E60[30] = 0.0f;
    lbl_1_data_E60[31] = 0.0f;
    lbl_1_data_E60[32] = 14.7f;
    lbl_1_data_E60[33] = 176.7f;
    lbl_1_data_E60[34] = 0.0f;
    lbl_1_data_E60[35] = 191.5f;
    lbl_1_data_E60[36] = -530.3f;
    lbl_1_data_E60[37] = 0.0f;
    lbl_1_data_E60[38] = -162.0f;
    lbl_1_data_E60[39] = -353.5f;
    lbl_1_data_E60[40] = 0.0f;
    lbl_1_data_E60[41] = 14.7f;
    lbl_1_data_E60[42] = -176.7f;
    lbl_1_data_E60[43] = 0.0f;
    lbl_1_data_E60[44] = 191.5f;
    lbl_1_data_E60[45] = 0.0f;
    lbl_1_data_E60[46] = 0.0f;
    lbl_1_data_E60[47] = 368.30002f;
    lbl_1_bss_160 = 140.0f;
}

/* fn_1_10FC0 (m784 twin fn_1_12F8) */
#pragma dont_inline reset
asm void fn_1_10FC0(...)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_10200
}

/* fn_1_10FC8 (m784 twin fn_1_12F8) */
asm void fn_1_10FC8(...)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_10058
}

/* fn_1_10FD0 (m784 twin fn_1_12F8) */
asm void fn_1_10FD0(...)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_10840
}

/* fn_1_10FD8 (m784 twin fn_1_12F8) */
asm void fn_1_10FD8(...)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_10688
}

/* fn_1_10FE0 @ 0x10FE0 */
/* Gauge constructor: values at +0x18/+0x1C and the vector at +0 cleared, member at +0x20 initialised. */
u8 *fn_1_10FE0(u8 *thisP)
{
    u8 *m;
    u8 *m2;

    *(f32 *)(thisP + 0x18) = 0.0f;
    *(f32 *)(thisP + 0x1C) = 0.0f;
    m = thisP + 0x20;
    m2 = m;
    fn_1_11A40(m2);
    *(f32 *)(thisP + 0) = 0.0f;
    *(f32 *)(thisP + 4) = 0.0f;
    *(f32 *)(thisP + 8) = 0.0f;
    return thisP;
}

/* fn_1_1107C @ 0x1107C */
/* List destructor (erase all, delete). */
void * fn_1_1107C(M753LIST *thisP, s16 del)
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

                fn_1_5C38(&out, thisP, pb, pe);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_11114 @ 0x11114 */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_11114 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
extern "C" __list_iterator fn_1_5C38(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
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
    void clear() { fn_1_5C38(this, tail().next, end()); }
};
extern "C" __list_iterator fn_1_5C38(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
extern "C" __pointer_list *fn_1_11114(__pointer_list *self, s16 mode)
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

/* fn_1_111A4 @ 0x111A4 */
/* Gauge constructor from a position and a size: copies the vector, clears +0x1C, sets the value. */
u8 *fn_1_111A4(u8 *thisP, Vec *pos, f32 size)
{
    u8 *m;
    u8 *m2;

    *(Vec *)thisP = *pos;
    *(f32 *)(thisP + 0x1C) = 0.0f;
    m = thisP + 0x20;
    m2 = m;
    fn_1_11A40(m2);
    fn_1_11234((M735WALK *)thisP, size);
    return thisP;
}

/* fn_1_11234 @ 0x11234 */
/* Sets the displayed value: fn_1_11D30(100 * x). */
void fn_1_11234(M735WALK *thisP, f32 x)
{
    f32 rate = 100.0f * x;

    thisP->step = fn_1_11D30(rate);
}

/* fn_1_11290 @ 0x11290 */
f32 fn_1_11290(u8 *thisP)
{
    return *(f32 *)(thisP + 0x1C);
}

/* fn_1_11298 @ 0x11298 */
/* True when the word at +0x20 is zero. */
#pragma cplusplus on
extern "C" bool fn_1_11298(M735WALK *self)
{
    M735RECLIST *path = &self->path;

    return path->count == 0;
}
#pragma cplusplus reset

/* fn_1_112BC @ 0x112BC */
/* Builds a temporary M784VEC of one Vec copied from val (fn_1_11D70), appends it to this's list (fn_1_11338) and
 * destroys the temporary (fn_1_5B94 with del 0). */
void fn_1_112BC(u8 *thisP, Vec *val)
{
    M784VEC tmp;
    M784VEC *a;
    M784VEC *v;

    a = &tmp;
    v = a;
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
    fn_1_11D70(v, 1, val);
    fn_1_11338(thisP, (u8 *)&tmp);
    fn_1_5B94(&tmp, 0);
}

/* fn_1_11338 @ 0x11338 */
/* Appends all elements ([data, data + count * 12)) of the vector `src` to the list in this at +0x20. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_11338 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p) : position(p) {}
};
struct __false_value {}; /* the overload tag of the range insert */
extern "C" __false_value lbl_1_bss_168;
struct __vec3_list {
    u32 size_;
    __link tail_;
    __link *tail() { return &tail_; }
    __list_iterator end() { return __list_iterator(tail()); }
};
extern "C" void fn_1_11868(__vec3_list *self, __list_iterator position, __vec3 *first, __vec3 *last,
                           __false_value tag);
inline void insert(__vec3_list *self, const __list_iterator &position, __vec3 *first, __vec3 *last)
{
    fn_1_11868(self, position, first, last, __false_value(lbl_1_bss_168));
}
struct __walk {
    __vec3 pos;
    u8 unk0C[0xC];
    f32 step;
    f32 heading;
    __vec3_list path;
};
extern "C" void fn_1_11338(__walk *self, __vector<__vec3> *route)
{
    insert(&self->path, self->path.end(), route->begin(), route->end());
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_117E0 @ 0x117E0 */
/* List destructor (erase all with fn_1_5C38, then delete). */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_117E0 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
extern "C" __list_iterator fn_1_5C38(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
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
    void clear() { fn_1_5C38(this, tail().next, end()); }
};
extern "C" __list_iterator fn_1_5C38(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
extern "C" __pointer_list *fn_1_117E0(__pointer_list *self, s16 mode)
{
    if (self) {
        fn_1_5C38(self, self->tail().next, self->end());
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
/* fn_1_11538 @ 0x11538 */
/* Path walker step: moves pos toward the points of its list by at most step (+0x18), erasing each point it reaches
 * (the budget is used up by the distance to it); sets heading (+0x1C) from the net movement. Returns 1 when the
 * list was empty at entry (no step). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_11538 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __node : __link {
    __vec3 value;
};
struct __vec3_list {
    compressed_pair<allocator<__node>, u32> size_;
    __link tail_;
    __link *tail() { return &tail_; }
    bool empty() const { return size_.second() == 0; }
    __list_iterator begin() { return __list_iterator(tail()->next); }
    __vec3 &front() { return static_cast<__node *>(tail()->next)->value; }
};
extern "C" __list_iterator fn_1_119B8(__vec3_list *self, const __list_iterator &position);
inline void pop_front(__vec3_list *self) { fn_1_119B8(self, self->begin()); }
struct __walk {
    __vec3 pos;
    u8 unk0C[0xC];
    f32 step;
    f32 heading;
    __vec3_list path;
};
extern "C" const f64 lbl_1_rodata_C08; /* 0.0 */
extern "C" const f32 lbl_1_rodata_C10; /* 180 / pi */
template <class T> inline T rangeMinimum(T a, T b) { return a < b ? a : b; }
template <class T> inline T rangeMaximum(T a, T b) { return a > b ? a : b; }
inline f32 vectorMagnitude(const __vec3 *v) { return PSVECMag((Vec *)v); }
inline double vectorLength(const __vec3 *v) { return vectorMagnitude(v); }
inline __vec3 &scale(__vec3 &v, f32 s)
{
    PSVECScale((Vec *)&v, (Vec *)&v, s);
    return v;
}
inline __vec3 &add(__vec3 &v, const __vec3 &other)
{
    PSVECAdd((Vec *)&other, (Vec *)&v, (Vec *)&v);
    return v;
}
inline double moveToward(__vec3 *position, __vec3 *target, double requested)
{
    __vec3 difference;
    PSVECSubtract((Vec *)target, (Vec *)position, (Vec *)&difference);
    const double distance = vectorLength(&difference);
    const double amount = rangeMinimum(requested, distance);
    add(*position, scale(difference, (f32)(amount / distance)));
    return rangeMaximum(lbl_1_rodata_C08, requested - distance);
}
inline f32 atan2f(f32 y, f32 x) { return (f32)atan2(y, x); }
/* Path walker step: spends a frame's travel distance (+0x18) on the remaining points, dropping each one reached,
 * and sets the heading (+0x1C) from the net movement. True when no points are left. */
extern "C" bool fn_1_11538(__walk *self)
{
    if (self->path.empty()) {
        return true;
    }
    __vec3 displacement = self->pos;
    double remaining = self->step;
    while (remaining > lbl_1_rodata_C08) {
        __vec3 *next = &self->path.front();
        remaining = moveToward(&self->pos, next, remaining);
        if (remaining > lbl_1_rodata_C08) {
            pop_front(&self->path);
        }
        if (self->path.empty()) {
            break;
        }
    }
    PSVECSubtract((Vec *)&self->pos, (Vec *)&displacement, (Vec *)&displacement);
    self->heading = lbl_1_rodata_C10 * atan2f(displacement.x, displacement.z);
    return self->path.empty();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_11868 @ 0x11868 */
typedef struct M735Empty_s {
    u8 x;
} M735EMPTY; /* an empty class object (the range insert tag) */
void fn_1_11868(u8 *list, u8 **pos, u8 *first, u8 *last, u8 *flag)
{
    struct {
        s32 count;
        u8 *prev;
        u8 *next;
    } tmp;
    M735LIT p0;
    M735LIT p1;
    M735LIT endv;
    M735LIT firstv;
    M735LIT res;
    M735EMPTY c0;
    M735EMPTY c1;
    M735LINK *firstNode;
    M735LINK *lastNode;
    u8 *tp;
    Vec *pv2;
    M735LINK *e2;
    s32 *cnt;
    u8 *l1;
    u8 *node;
    u8 *n2;
    u8 *e1;
    u8 *f0;
    u8 *l0;
    M735LIT *pp;
    u8 *e0;
    Vec *pv;

    l0 = list;
    l1 = l0;
    tp = (u8 *)&tmp;
    fn_1_11B78(tp, l1);
    c0 = *(M735EMPTY *)&lbl_1_bss_169;
    c1 = c0;
    fn_1_11A74(tp, (Vec *)first, (Vec *)last);
    p0.node = *pos;
    p1 = p0;
    pp = &p1;
    fn_1_11AE4((s32 *)list, (u8 **)pp, (u8 *)&tmp);
    e0 = (u8 *)&tmp.prev;
    e1 = e0;
    endv.node = e1;
    e2 = (M735LINK *)&tmp.prev;
    f0 = (u8 *)e2->next;
    firstv.node = f0;
    if (firstv.node == endv.node) {
        res = endv;
    } else {
        lastNode = ((M735LINK *)endv.node)->prev;
        firstNode = (M735LINK *)firstv.node;
        firstNode->prev->next = lastNode->next;
        lastNode->next->prev = firstNode->prev;
        while (firstv.node != endv.node) {
            pv = (Vec *)(firstv.node + 8);
            pv2 = pv;
            (void)pv2; // MATCH HACK
            (void)pv2; // MATCH HACK
            node = firstv.node;
            firstv.node = (u8 *)((M735LINK *)firstv.node)->next;
            n2 = node;
            OpDelete(n2);
            cnt = (s32 *)&tmp;
            (*cnt)--;
        }
        res = endv;
    }
}
#pragma cplusplus on
namespace std {
namespace __fn_1_119B8 {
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
#pragma dont_inline off
#pragma cplusplus off
#pragma cplusplus on
namespace std {
namespace __fn_1_119B8 {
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
extern "C" __list_iterator fn_1_119B8(__pointer_list *self, __list_iterator position)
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
#pragma cplusplus reset
#pragma dont_inline reset
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

/* fn_1_11A40 @ 0x11A40 */
/* Empty circular list: count 0, sentinel node (+4) pointing at itself. */
void fn_1_11A40(u8 *thisP)
{
    u8 *node;
    u8 *n2;

    *(s32 *)thisP = 0;
    node = thisP + 4;
    n2 = node;
    *(u8 **)(n2 + 4) = n2;
    *(u8 **)n2 = n2;
}

/* fn_1_11A74 @ 0x11A74 */
/* std::list<Vec> range init: push_back of each element of [first, last). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_11A74 {
typedef __fn_1_ECEC::__list<__vec3, lbl_1_data_FBD> __vec3_list;
typedef __fn_1_ECEC::iterator iterator;
extern "C" iterator fn_1_11BAC(__vec3_list *owner, const iterator &where, const __vec3 &element);
inline void push_back(__vec3_list *owner, const __vec3 &value) { fn_1_11BAC(owner, owner->end(), value); }
extern "C" void fn_1_11A74(__vec3_list *owner, __vec3 *first, __vec3 *last)
{
    for (; first != last; ++first) {
        push_back(owner, *first);
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_11AE4 @ 0x11AE4 */
/* std::list<Vec>::splice(where, other): moves all nodes of other before where and adds their count. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_11A74 {
extern "C" void fn_1_11AE4(__vec3_list *owner, iterator where, __vec3_list &other)
{
    if (other.empty()) {
        return;
    }
    __fn_1_ECEC::node_base *sentinel = other.end_node();
    __fn_1_ECEC::node_base *head = sentinel->next;
    __fn_1_ECEC::node_base *tail = sentinel->previous;
    sentinel->previous = sentinel->next = sentinel;
    __vec3_list::insert_nodes(where.position, head, tail);
    owner->count() += other.count();
    other.count() = 0;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_11B78 @ 0x11B78 */
/* Empty circular list: count 0, sentinel node (+4) pointing at itself. The caller also passes its own list (owner),
 * which this code never reads. */
void fn_1_11B78(u8 *thisP, u8 *owner)
{
    u8 *node;
    u8 *n2;

    *(s32 *)thisP = 0;
    node = thisP + 4;
    n2 = node;
    *(u8 **)(n2 + 4) = n2;
    *(u8 **)n2 = n2;
}

/* fn_1_11BAC @ 0x11BAC */
/* std::list<Vec>::insert(where, element) (MSL, out of line), as fn_1_ECEC. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_ECEC { /* the list templates of fn_1_ECEC */
extern "C" char lbl_1_data_FBD[];
extern "C" one lbl_1_bss_16A;
extern "C" iterator fn_1_11BAC(__list<__vec3, lbl_1_data_FBD> *owner, iterator where, const __vec3 &element)
{
    alloc_ptr<node<__vec3 >, allocator<node<__vec3 >, lbl_1_data_FBD>, one> added(owner->node_alloc().allocate(1), owner->node_alloc(),
                                                                 one(lbl_1_bss_16A));
    allocator<__vec3, lbl_1_data_FBD>().construct(&added->value, element);
    node<__vec3 > *new_node = added.release();
    __list<__vec3, lbl_1_data_FBD>::insert_nodes(where.position, new_node, new_node);
    ++owner->count();
    return iterator(new_node);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_11D30 @ 0x11D30 */
/* Converts a value in percent-of-a-second units to frames: (100 * x) / 60. */
f32 fn_1_11D30(f32 x)
{
    f32 v = 100.0f * x;

    return (f32)((1.0 / 60.0) * v);
}


extern f64 lbl_1_rodata_C08;

/* fn_1_113DC @ 0x113DC */
/* Moves this toward target by at most step (a Vec step of the distance clamped to step, scaled to the unit direction).
 * Returns the larger of lbl_1_rodata_C08 and step - distance. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_11538 {
extern "C" double fn_1_113DC(__vec3 *position, __vec3 *target, double requested)
{
    __vec3 difference;
    PSVECSubtract((Vec *)target, (Vec *)position, (Vec *)&difference);
    const double distance = vectorLength(&difference);
    const double amount = rangeMinimum(requested, distance);
    add(*position, scale(difference, (f32)(amount / distance)));
    return rangeMaximum(lbl_1_rodata_C08, requested - distance);
}
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_11D70 @ 0x11D70 */
/* vector<Vec>(n, val) fill ctor: capacity and size n, each element copy-constructed from val. */
#pragma cplusplus on
/* The first element of a vector<Vec>, read through its data pointer member. */
inline Vec *M735Vec3First(Vec **data)
{
    return *data;
}
#pragma dont_inline off
extern "C" void fn_1_11D70(M784VEC *v, u32 n, Vec *val)
{
    Vec **pd;
    Vec *p;
    M784VEC *v2;
    Vec **pd2;
    Vec **pd3;
    Vec *end;
    Vec *pc;
    M784VEC *v3;
    u32 a;
    u32 b;
    u32 c;
    M784VEC *v4;
    M784VEC *vv;
    Vec *it;

    if (n != 0) {
        v3 = v;
        (void)v3; // MATCH HACK
        a = 0x15555555;
        b = a;
        c = b;
        if (n > c) {
            fprintf(&__files[2], lbl_1_data_FA8);
            fn_800F6464();
        }
        pd = (Vec **)&v->data;
        v4 = v;
        vv = v4;
        p = (Vec *)OpNew(n * sizeof(Vec));
        if (p == 0) {
            fprintf(&__files[2], lbl_1_data_FBD);
            fn_800F6464();
        }
        pc = p;
        *pd = pc;
        v2 = v;
        v2->unk0 = n;
        pd2 = (Vec **)&v->data;
        end = *pd2 + n;
        pd3 = (Vec **)&v->data;
        it = M735Vec3First(pd3);
        while (it < end) {
            new (it) Vec(*val);
            it++;
            v->count++;
        }
    }
}
#pragma dont_inline reset
#pragma cplusplus reset

/* fn_1_11EB0 @ 0x11EB0 */
#pragma dont_inline off
M735BUFOWNER * fn_1_11EB0(M735BUFOWNER *thisP, s16 del)
{
    void *v2;
    void **a2;
    void **b2;
    void **a1;
    void **a3;
    void **a4;
    void *c;
    void **b00;
    void **volatile b0;
    void **b1;
    void **b3;
    void *v;
    void **b4;
    if (thisP != 0) {
        a1 = &thisP->buf;
        a2 = a1;
        a3 = a2;
        a4 = a3;
        c = *a4;

        if (c != 0) {
            b00 = &thisP->buf;
            b0 = b00; /* MATCH HACK */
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
#pragma dont_inline reset

/* fn_1_11F48 @ 0x11F48 */
/* Builds the n player keys ((group << 16) | slot), sorts them, then reduces them to the slot numbers. */
void fn_1_11F48(s32 *keys, s32 n)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < n; i++) {
        keys[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_1234C(keys, keys + n);
    for (j = 0; j < n; j++) {
        keys[j] &= 7;
    }
    for (k = 0; k < n; k++) {
    }
}

#pragma dont_inline on

/* fn_1_11FFC @ 0x11FFC */
/* Sorted player slots (group order): keeps the first 2. */
void fn_1_11FFC(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_1234C(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 2; l++) {
        out[l] = tmp[l];
    }
}
#pragma dont_inline off


#pragma dont_inline reset
/* fn_1_120D8 @ 0x120D8 */
void fn_1_120D8(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_1234C(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}


/* fn_1_121B4 @ 0x121B4 */
/* Player order: keys (group << 16 | slot) of the 4 players are sorted, reduced to slot numbers (low 3 bits) and
 * copied to `out`. */
void fn_1_121B4(s32 *out)
{
    s32 keys[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        keys[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_1234C(keys, keys + 4);
    for (j = 0; j < 4; j++) {
        keys[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = keys[l];
    }
}


#pragma dont_inline on

typedef struct M735Cmp_s {
    /* 0x0 */ u8 pad;
    /* 0x4 */ s32 *piv;
} M735CMP;

#define M735_SWAP(a, b)     \
    {                       \
        s32 swapTmp = *(a); \
        *(a) = *(b);        \
        *(b) = swapTmp;     \
    }
void fn_1_125B0(s32 *a, s32 *b, s32 *c);
s32 *fn_1_126A0(s32 *first, s32 *last, M735CMP *cmp);
s32 *fn_1_129CC(s32 *first, s32 *last, M735CMP *cmp);

/* fn_1_125B0 @ 0x125B0 */
/* Median of three: orders a, b, c around the pivot c. */
void fn_1_125B0(s32 *a, s32 *b, s32 *c)
{
    s32 ac;
    s32 cb;

    ac = !(*c < *a);
    cb = !(*b < *c);
    if ((u8)ac == 0 || (u8)cb == 0) {
        if ((u8)ac == 0 && (u8)cb == 0) {
            M735_SWAP(a, b);
        } else {
            if (*b < *a) {
                M735_SWAP(a, b);
            }
            if ((u8)ac) {
                M735_SWAP(b, c);
            } else {
                M735_SWAP(a, c);
            }
        }
    }
}

#pragma dont_inline off
static u8 M735_Lt0(s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 M735_Lt1(M735CMP *c, s32 *a)
{
    return M735_Lt0(a, c->piv);
}

static u8 M735_Gt0(s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 M735_Gt1(M735CMP *c, s32 *a)
{
    return M735_Gt0(c->piv, a);
}

static u8 M735_Lt2(M735CMP *c, s32 *a)
{
    return M735_Lt1(c, a);
}

/* fn_1_126A0 @ 0x126A0 */
/* Partition with the predicate x < *piv. */
#pragma cplusplus on
namespace std {
namespace __fn_1_126A0 {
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
extern "C" s32 *fn_1_126A0(s32 *first, s32 *last, const before_pivot &pred)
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

/* fn_1_129CC @ 0x129CC */
/* Same partition with the predicate !(*piv < x). */
#pragma cplusplus on
namespace std {
namespace __fn_1_129CC {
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
extern "C" s32 *fn_1_129CC(s32 *first, s32 *last, const not_after_pivot &pred)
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
void fn_1_12290(s32 *out)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 8; i++) {
        out[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_1234C(out, out + 8);
    for (j = 0; j < 8; j++) {
        out[j] &= 7;
    }
    for (k = 0; k < 8; k++) {
    }
}typedef struct SortCmp_s {
    /* 0x0 */ u8 pad;
    /* 0x4 */ s32 *piv;
} SORTCMP;


extern s8 lbl_1_bss_174;
extern s32 lbl_1_bss_170;


#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1234C {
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
extern "C" void fn_1_12DB4(s32 *first, s32 *last);
extern "C" void fn_1_125B0(s32 *first, s32 *second, s32 *third);
extern "C" s32 *fn_1_126A0(s32 *first, s32 *last, const before_pivot &pred);
extern "C" s32 *fn_1_129CC(s32 *first, s32 *last, const not_after_pivot &pred);
extern "C" s32 lbl_1_bss_170;
extern "C" s8 lbl_1_bss_174;
extern "C" void fn_1_1234C(s32 *first, s32 *last)
{
    for (;;) {
        s32 length = last - first;
        if (length <= 1) {
            return;
        }
        if (length <= 20) {
            fn_1_12DB4(first, last);
            return;
        }
        if (!lbl_1_bss_174) { /* the static sample offset is set on the first use */
            lbl_1_bss_170 = -4;
            lbl_1_bss_174 = 1;
        }
        s32 *left = first + (length / 4 + lbl_1_bss_170 % 5);
        if (++lbl_1_bss_170 >= 5) {
            lbl_1_bss_170 = -4;
        }
        const s32 cycle = 5;
        s32 *right = first + (length * 3 / 4 + lbl_1_bss_170 % cycle);
        if (++lbl_1_bss_170 >= 5) {
            lbl_1_bss_170 = -4;
        }
        s32 *pivot = last - 1;
        fn_1_125B0(left, right, pivot);
        sort_less before;
        left = fn_1_126A0(first, pivot, before_pivot(before, *pivot));
        if (left == first) {
            iter_swap(left, pivot);
            ++left;
            sort_less after;
            left = fn_1_129CC(left, last, not1(after_pivot(after, *first)));
            first = left;
        } else if (left - first < last - left) {
            fn_1_1234C(first, left);
            first = left;
        } else {
            fn_1_1234C(left, last);
            last = left;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline off

/* fn_1_12DB4 @ 0x12DB4 */
/* Selection sort of the ints in [first, last), ascending. */
#pragma dont_inline on

/* fn_1_12DB4 @ 0x12DB4 */
/* Selection sort of the ints in [first, last), ascending. */
void fn_1_12DB4(s32 *first, s32 *last)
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
                s32 tmp = *m3;

                *m3 = *first;
                *first = tmp;
            }
            first++;
        }
    }
}
#pragma dont_inline off

/* fn_1_12E54 (m784 twin fn_1_BC50) */
#pragma dont_inline off
HU3D_CAMERA *fn_1_12E54(u16 mask)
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

/* fn_1_12EB8 (m784 twin fn_1_BCB4) */
M784SNDVIEW *fn_1_12EB8(u16 mask)
{
    s32 i;
    M784SNDVIEW *v;

    v = lbl_1_data_FD8;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_FD8;
}

/* fn_1_12F1C (m784 twin fn_1_BD18) */
f32 fn_1_12F1C(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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

/* fn_1_13070 (m784 twin fn_1_BE6C) */
s32 fn_1_13070(f32 dist)
{
    M784RANGE *r = &lbl_1_data_1098;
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

/* fn_1_13164 (m784 twin fn_1_BF60) */
s16 fn_1_13164(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}

/* fn_1_13254 (m784 twin fn_1_C050) */
s32 fn_1_13254(s32 id)
{
    return HuAudFXPlay(id);
}

/* fn_1_1327C (m784 twin fn_1_C078) */
void fn_1_1327C(s32 id)
{
    HuAudFXStop(id);
}

/* fn_1_132A4 (m784 twin fn_1_C0A0) */
void fn_1_132A4(s32 lo, s32 hi, f32 far, f32 near)
{
    M784RANGE *r = &lbl_1_data_1098;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}

/* fn_1_132D0 (m784 twin fn_1_1290) */
#pragma dont_inline reset
void *fn_1_132D0(a) void *a;
{
    return a;
}

/* fn_1_132D4 (m784 twin fn_1_C0D0) */
#pragma dont_inline off
void fn_1_132D4(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M784SNDVIEW *v;
    s32 i;

    v = lbl_1_data_FD8;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}

/* fn_1_13334 (m784 twin fn_1_C130) */
void fn_1_13334(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_132D4(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_132D4(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_132D4(1, 0x30, 0x40, 0.59999996f);
        fn_1_132D4(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_132D4(5, 0x30, 0x40, 1.2f);
        fn_1_132D4(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_132D4(1, 0x30, 0x38, 0.29999998f);
        fn_1_132D4(2, 0x38, 0x40, 0.29999998f);
        fn_1_132D4(4, 0x40, 0x48, 0.29999998f);
        fn_1_132D4(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}

/* fn_1_1375C (m784 twin fn_1_C558) */
s32 fn_1_1375C(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_12E54(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_13070(PSVECMag(&d));
}

/* fn_1_138E0 (m784 twin fn_1_C6DC) */
static f32 M784_Proj_138E0(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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
s16 fn_1_138E0(u16 mask, Vec *pos)
{
    M784SNDVIEW *view = fn_1_12EB8(mask);
    Vec out;

    M784_Proj(pos, &out, fn_1_12E54(mask), view);
    return fn_1_13164(&out.x, (s32 *)view);
}

/* fn_1_13B78 (m784 twin fn_1_C974) */
static f32 M784_Proj_13B78(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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
void fn_1_13B78(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M784SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_12EB8(mask);
    dist = M784_Proj(pos, &out, fn_1_12E54(mask), view);
    *vol = (s16)fn_1_13070(dist);
    *pan = fn_1_13164(&out.x, (s32 *)view);
}

/* fn_1_13F58 (m784 twin fn_1_CD54) */
static f32 M784_Proj_13F58(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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
void fn_1_13F58(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_138E0(mask, pos));
}

/* fn_1_14218 (m784 twin fn_1_D014) */
static f32 M784_Proj_14218(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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
void fn_1_14218(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_138E0(mask, pos), delay);
}

/* fn_1_144E0 (m784 twin fn_1_D2DC) */
static f32 M784_Proj_144E0(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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
#pragma cplusplus on
namespace std {
namespace __fn_1_144E0 {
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
extern "C" CameraSoundParam lbl_1_data_FD8[16];
extern "C" SoundVolumeCurve lbl_1_data_1098;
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
    CameraSoundParam *param = lbl_1_data_FD8;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_FD8;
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
    SoundVolumeCurve *param = &lbl_1_data_1098;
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
extern "C" void fn_1_144E0(u16 mask, s32 id, const Vec *source)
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

/* fn_1_148D8 (m784 twin fn_1_D6D4) */
static f32 M784_Proj_148D8(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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
#pragma cplusplus on
namespace std {
namespace __fn_1_148D8 {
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
extern "C" CameraSoundParam lbl_1_data_FD8[16];
extern "C" SoundVolumeCurve lbl_1_data_1098;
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
    CameraSoundParam *param = lbl_1_data_FD8;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_FD8;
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
    SoundVolumeCurve *param = &lbl_1_data_1098;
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
extern "C" void fn_1_148D8(u16 mask, s32 id, const Vec *source, u16 delay)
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

/* fn_1_14CD8 (m784 twin fn_1_DAD4) */
static f32 M784_Proj_14CD8(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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
s16 fn_1_14CD8(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_138E0(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}

/* fn_1_14FA8 (m784 twin fn_1_DDA4) */
static f32 M784_Proj_14FA8(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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
void fn_1_14FA8(u16 mask, s32 charNo, Vec *pos)
{
    CharModelVoicePanSet(charNo, fn_1_138E0(mask, pos));
}

/* fn_1_15268 (m784 twin fn_1_E064) */
s32 fn_1_15268(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_12E54(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_13070(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}

/* fn_1_15408 (m784 twin fn_1_E204) */
void fn_1_15408(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_12E54(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_13070(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}

/* fn_1_155A0 (m784 twin fn_1_E39C) */
static f32 M784_Proj_155A0(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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
#pragma cplusplus on
namespace std {
namespace __fn_1_155A0 {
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
extern "C" CameraSoundParam lbl_1_data_FD8[16];
extern "C" SoundVolumeCurve lbl_1_data_1098;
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
    CameraSoundParam *param = lbl_1_data_FD8;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_FD8;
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
    SoundVolumeCurve *param = &lbl_1_data_1098;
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
extern "C" void fn_1_155A0(u16 mask, s32 character, const Vec *source)
{
    CharModelVoicePanSet(character, soundPanAt(mask, source));
    CharModelVoiceVolSet(character, soundVolumeAt(mask, source));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_159EC (m784 twin fn_1_E7E8) */
#pragma dont_inline on
s32 fn_1_159EC(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}

/* fn_1_15A24 (m784 twin fn_1_FA50) */
void fn_1_15A24(void)
{
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m = lbl_1_bss_178;

    if (m == 0) {
        u8 cmp[2];

        n = OpNew(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_178 = self;
            base = self;
            fn_1_167D0(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

/* fn_1_15AA4 (m784 twin fn_1_FAD0) */
#pragma dont_inline off
SPRCACHE *fn_1_15AA4(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_16364(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* fn_1_15B28 (m784 twin fn_1_FB54) */
void fn_1_15B28(void)
{
    SPRCACHE *t = lbl_1_bss_178;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_16364(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_178 = NULL;
        }
        OpDelete(m);
    }
}

/* fn_1_15BC4 (m784 twin fn_1_FBF0) */
ANIMDATA *fn_1_15BC4(s32 id)
{
    SPRCACHE *m;
    ANIMDATA *anim;
    SPRPAIR *pr;
    ANIMDATA **vp;
    SPRNODE **er;
    SPRCACHE *a = lbl_1_bss_178;
    SPRCACHE *b = a;
    SPRITER cur;
    SPRITER it;
    SPRITER end;

    m = b;
    fn_1_16258(&it.n, m, &id);
    cur = it;
    er = SprRoot(m);
    end.n = (SPRNODE *)er;
    if (cur.n != end.n) {
        pr = &cur.n->pair;
        return pr->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    vp = (ANIMDATA **)&(REGPAIR *)fn_1_16130((SPRCACHE *)((REGMAP *)m), (s32 *)&id)->val;
    *vp = anim;
    HuSprAnimLock(anim);
    return anim;
}

/* fn_1_15C84 (m784 twin fn_1_FA50) */
#pragma dont_inline on
void fn_1_15C84(void)
{
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m = lbl_1_bss_178;

    if (m == 0) {
        u8 cmp[2];

        n = OpNew(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_178 = self;
            base = self;
            fn_1_167D0(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

/* fn_1_15D04 (m784 twin fn_1_FB54) */
#pragma dont_inline off
void fn_1_15D04(void)
{
    SPRCACHE *t = lbl_1_bss_178;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_16364(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_178 = NULL;
        }
        OpDelete(m);
    }
}

/* fn_1_15DA0 (m784 twin fn_1_FDCC) */
typedef struct M783TIter_s {
    SPRNODE *n;
} M735TIT;

/* MATCH HACK */
void fn_1_15DA0(s32 *ids, s32 volatile count)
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
        a = lbl_1_bss_178;
        b = a;
        m = b;
        m2 = m;
        fn_1_16258(&it.n, m2, &k);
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
            vp = &fn_1_16130(m3, &k)->val;
            vp2 = vp;
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}

/* fn_1_15E90 (m784 twin fn_1_FEBC) */
ANIMDATA *fn_1_15E90(s32 id)
{
    M735TIT end;
    M735TIT it;
    M735TIT cur;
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
        SPRCACHE *a = lbl_1_bss_178;
        SPRCACHE *b = a;

        m = b;
    }
    m2 = m;
    (struct M783TNode_s *)fn_1_16258((SPRNODE * *)(&it.n), (SPRCACHE *)m2, &k);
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
            ANIMDATA **vp = (ANIMDATA **)&(struct M783TPair_s *)fn_1_16130((SPRCACHE *)m3, &k)->val;

            vp2 = vp;
        }
        *vp2 = anim;
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}

/* fn_1_15F6C (m784 twin fn_1_FF98) */
#pragma cplusplus on
namespace std {
namespace __fn_1_15F6C {
struct ANIMDATA {
    s16 bankNum;
    s16 patNum;
    s16 bmpNum;
};
typedef pair<const s32, ANIMDATA *> __anim_entry;
typedef __tree<__anim_entry, __map_compare<s32, __anim_entry> > __anim_map;
extern "C" __iterator fn_1_16258(__anim_map *self, const s32 &key);
extern "C" __anim_entry &fn_1_16130(__anim_map *self, const s32 &key);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" ANIMDATA *HuSprAnimRead(void *data);
extern "C" void HuSprAnimLock(ANIMDATA *anim);
extern "C" void HuSprTexLoad(ANIMDATA *anim, s16 bmp, s16 texMap, s32 wrapS, s32 wrapT, s32 filter);
struct AnimCache {
    __anim_map entries;
    __iterator find(const s32 &key) { return fn_1_16258(&entries, key); }
    __iterator end() { return entries.end(); }
    ANIMDATA *&operator[](const s32 &key) { return fn_1_16130(&entries, key).second; }
};
extern "C" AnimCache *lbl_1_bss_178;
inline AnimCache *animCache()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_178;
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
extern "C" void fn_1_15F6C(s32 id, s32 bitmap, s32 texMap, s32 wrapS, s32 wrapT)
{
    ANIMDATA *anim = readAnim(id);
    s32 index = bitmap < 0 ? 0 : (bitmap >= anim->bmpNum ? anim->bmpNum - 1 : bitmap);
    HuSprTexLoad(anim, index, texMap, wrapS, wrapT, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_160B4 (m784 twin fn_1_100E0) */
SPRCACHE *fn_1_160B4(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_16364(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* fn_1_16130 (m784 twin fn_1_1015C) */
#pragma cplusplus on
namespace std {
namespace __fn_1_16130 {
extern "C" __int_map::node *fn_1_16810(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_16130(__int_map *self, const s32 &key)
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
        return fn_1_16810(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_16258 (m784 twin fn_1_10284) */
#pragma cplusplus on
namespace std {
namespace __fn_1_16258 {
extern "C" __iterator fn_1_16258(__int_map *self, const s32 &key)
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

/* fn_1_16364 (m784 twin fn_1_10390) */
#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_16FA8(m); \
    fn_1_16FA4(&m->root); \
    OpDelete(a);
#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_167CC(m); \
    fn_1_167C4(m); \
    OpDelete(b);
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_16364(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_16364(m, (c)->right); \
    } \
    fn_1_167CC(m); \
    fn_1_16FD4(m, &(c)->pair); \
    fn_1_16FAC(fn_1_167C4(m), (c), 1);
#pragma dont_inline on
void fn_1_16364(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_16364(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_16364(m, (c)->right);      }      fn_1_16FD4(fn_1_167CC(m), &(c)->pair);      fn_1_16FAC(fn_1_167C4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_16364(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_16364(m, (c)->right);      }      fn_1_16FD4(fn_1_167CC(m), &(c)->pair);      fn_1_16FAC(fn_1_167C4((SPRCACHE *)m), (c), 1);      }      fn_1_167CC(m);      fn_1_167C4((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_16364(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_16364(m, (c)->right);      }      fn_1_16FD4(fn_1_167CC(m), &(c)->pair);      fn_1_16FAC(fn_1_167C4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_16364(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_16364(m, (c)->right);      }      fn_1_16FD4(fn_1_167CC(m), &(c)->pair);      fn_1_16FAC(fn_1_167C4((SPRCACHE *)m), (c), 1);      }      fn_1_167CC(m);      fn_1_167C4((SPRCACHE *)m);      OpDelete(b);      }      fn_1_16FA8(m);      fn_1_16FA4(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_16364(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_16364(m, (c)->right);      }      fn_1_16FD4(fn_1_167CC(m), &(c)->pair);      fn_1_16FAC(fn_1_167C4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_16364(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_16364(m, (c)->right);      }      fn_1_16FD4(fn_1_167CC(m), &(c)->pair);      fn_1_16FAC(fn_1_167C4((SPRCACHE *)m), (c), 1);      }      fn_1_167CC(m);      fn_1_167C4((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_16364(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_16364(m, (c)->right);      }      fn_1_16FD4(fn_1_167CC(m), &(c)->pair);      fn_1_16FAC(fn_1_167C4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_16364(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_16364(m, (c)->right);      }      fn_1_16FD4(fn_1_167CC(m), &(c)->pair);      fn_1_16FAC(fn_1_167C4((SPRCACHE *)m), (c), 1);      }      fn_1_167CC(m);      fn_1_167C4((SPRCACHE *)m);      OpDelete(b);      }      fn_1_16FA8(m);      fn_1_16FA4(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

/* fn_1_167C4 (m784 twin fn_1_107F0) */
#undef SPR_ERASE1
#undef SPR_ERASE2
#undef SPR_ERASE3
void *fn_1_167C4(SPRCACHE *m)
{
    return &m->root;
}

/* fn_1_167CC (m784 twin fn_1_1290) */
#pragma dont_inline reset
void *fn_1_167CC(a) void *a;
{
    return a;
}

/* fn_1_167D0 (m784 twin fn_1_107FC) */
#pragma dont_inline on
void fn_1_167D0(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

/* fn_1_16810 (m784 twin fn_1_1083C) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_16810 {
extern "C" char lbl_1_data_10C3[];
extern "C" void fn_1_16978(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_10A8[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_10C3> __map_lbl_1_data_10C3;
extern "C" __map_lbl_1_data_10C3::node *fn_1_16810(__map_lbl_1_data_10C3 *self, __map_lbl_1_data_10C3::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_10A8);
    }
    __map_lbl_1_data_10C3::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_16978(added, self->root());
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

/* fn_1_16978 (m784 twin fn_1_109A4) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_16978 {
extern "C" void fn_1_16E80(__node_base *p, __node_base *&root);
extern "C" void fn_1_16DB8(__node_base *p, __node_base *&root);
extern "C" void fn_1_16978(__node_base *p, __node_base *root)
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
                    fn_1_16E80(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_16DB8(p->parent->parent, root);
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
                    fn_1_16DB8(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_16E80(p->parent->parent, root);
            }
        }
    }
    root->set_color(black);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_16DB8 (m784 twin fn_1_10DE4) */
void fn_1_16DB8(SPRNODE *x, SPRNODE **root)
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

/* fn_1_16E80 (m784 twin fn_1_10EAC) */
void fn_1_16E80(SPRNODE *x, SPRNODE **root)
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

/* fn_1_16F48 (m784 twin GameShell_Release) */
#pragma dont_inline reset
GAMESHELL *fn_1_16F48(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_178 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_16FA4 (m784 twin fn_1_1290) */
void *fn_1_16FA4(a) void *a;
{
    return a;
}

/* fn_1_16FA8 (m784 twin fn_1_1290) */
void *fn_1_16FA8(a) void *a;
{
    return a;
}

/* fn_1_16FAC (m784 twin fn_1_10FD8) */
#pragma dont_inline on
void fn_1_16FAC(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* fn_1_16FD4 (m784 twin fn_1_1290) */
#pragma dont_inline reset
void *fn_1_16FD4(a) void *a;
{
    return a;
}

/* fn_1_16FD8 (m784 twin fn_1_11004) */
#pragma dont_inline on
void *fn_1_16FD8(s32 size)
{
    void *p;

    switch (lbl_1_rodata_CA0) {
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

/* fn_1_1705C (m784 twin fn_1_11088) */
void fn_1_1705C(void)
{
    if (lbl_1_bss_180 == 0) {
        s32 size = lbl_1_rodata_6A0;
        void *mem;

        switch (lbl_1_rodata_CA0) {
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
            lbl_1_bss_180 = fn_1_17554(m2, size);
        }
    }
}

/* fn_1_17128 @ 0x17128 */
/* Registers a global object destructor: pushes {next, dtor, object} onto the global destructor chain. */
void fn_1_17128(void *object, void *dtor, M735DTORNODE *node)
{
    node->next = lbl_1_bss_188;
    node->dtor = dtor;
    node->object = object;
    lbl_1_bss_188 = node;
}

/* fn_1_17150 @ 0x17150 */
/* Runs the global destructor chain (registered objects, newest first) with delete flag -1. */
void fn_1_17150(void)
{
    M735DTORNODE *node;

    while ((node = lbl_1_bss_188) != 0) {
        lbl_1_bss_188 = node->next;
        ((void (*)(void *, s32))node->dtor)(node->object, -1);
    }
}

/* fn_1_171B0 (m784 twin fn_1_11154) */
#pragma optimization_level 4

#pragma dont_inline off
asm s32 fn_1_171B0(M784DELEGATE *m)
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

#pragma dont_inline reset
/* fn_1_171E0 (m784 twin fn_1_11184) */
/* __ptmf_cmpr: delegate inequality test (returns 0 when all three words match). C equivalent:
 * return !(a[0] == b[0] && a[1] == b[1] && a[2] == b[2]). */
asm u8 fn_1_171E0(M784DELEGATE *a, M784DELEGATE *b)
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

/* fn_1_1721C (m784 twin fn_1_111C0) */
#pragma optimization_level reset
asm void fn_1_1721C(...)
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

/* fn_1_17250 (m784 twin fn_1_111F4) */
asm void fn_1_17250(...)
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

/* __ptmf_scall (m784 twin fn_1_11228) */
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

/* fn_1_172AC (m784 twin fn_1_11250) */
asm void fn_1_172AC(...)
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

/* fn_1_172D4 (m784 twin fn_1_11278) */
M784DELEGATE *fn_1_172D4(s32 adj, M784DELEGATE *src, M784DELEGATE *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}

/* OpNew (m784 twin OpNew) */
void *OpNew(u32 size)
{
    void *p;

    if (lbl_1_bss_180 == 0) {
        fn_1_1705C();
    }
    p = fn_1_17744(lbl_1_bss_180, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_10E0, lbl_1_data_10EC, 0x20);
    return p;
}

/* OpNewArr (m784 twin OpNew) */
void *OpNewArr(u32 size)
{
    void *p;

    if (lbl_1_bss_180 == 0) {
        fn_1_1705C();
    }
    p = fn_1_17744(lbl_1_bss_180, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_10E0, lbl_1_data_10EC, 0x20);
    return p;
}

/* OpDelete (m784 twin OpDelete) */
void OpDelete(void *ptr)
{
    lbl_1_bss_180 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_10F4, lbl_1_data_10EC, 0x26);
    fn_1_175A4(lbl_1_bss_180, ptr);
}

/* OpDeleteArr (m784 twin OpDelete) */
void OpDeleteArr(void *ptr)
{
    lbl_1_bss_180 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_10F4, lbl_1_data_10EC, 0x26);
    fn_1_175A4(lbl_1_bss_180, ptr);
}

/* fn_1_174C0 (m784 twin fn_1_11464) */
void *fn_1_174C0(OPHEAP *h, HEAPBLK *blk, s32 size)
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

/* fn_1_17554 (m784 twin fn_1_114F8) */
OPHEAP *fn_1_17554(void *mem, s32 size)
{
    OPHEAP *h = mem;

    size -= 0xC;
    fn_1_176CC(h, (u8 *)h + 0xC, size);
    return h;
}

/* fn_1_175A4 (m784 twin fn_1_11548) */
void fn_1_175A4(OPHEAP *h, void *p)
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
        fn_1_17688(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_17688(h, blk);
    }
}

/* fn_1_17688 (m784 twin fn_1_1162C) */
void fn_1_17688(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}

/* fn_1_176CC (m784 twin fn_1_11670) */
void fn_1_176CC(OPHEAP *h, void *base0, s32 size)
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

/* fn_1_17744 (m784 twin fn_1_116E8) */
void *fn_1_17744(OPHEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_174C0(h, fn_1_177AC(h, n), n);
}

/* fn_1_177AC (m784 twin fn_1_11750) */
HEAPBLK *fn_1_177AC(OPHEAP *h, s32 size)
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

/* fn_1_17804 @ 0x17804 */
/* Angle tracker constructor: id, a smoothed angle in [-pi, pi] at +4, velocities cleared. */
u8 *fn_1_17804(u8 *thisP, u16 id, f32 start)
{
    *(u16 *)thisP = (u16)id;
    fn_1_4C38(thisP + 4, -3.1415927f, 3.1415927f, start);
    *(f32 *)(thisP + 0x14) = 0.0f;
    *(f32 *)(thisP + 0x18) = 0.0f;
    *(s32 *)(thisP + 0x1C) = 0;
    *(s32 *)(thisP + 0x20) = 0;
    return thisP;
}

/* fn_1_17898 @ 0x17898 */
/* Trivial destructor: deletes the object when the delete flag is set. */
u8 *fn_1_17898(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_178E4 @ 0x178E4 */
/* Resets the angle tracker to a new angle. */
void fn_1_178E4(u8 *thisP, f32 angle)
{
    fn_1_17DB4(thisP + 4, angle);
    *(f32 *)(thisP + 0x14) = 0.0f;
    *(f32 *)(thisP + 0x18) = 0.0f;
    *(s32 *)(thisP + 0x1C) = 0;
    *(s32 *)(thisP + 0x20) = 0;
}

/* fn_1_1794C @ 0x1794C */
void fn_1_1794C(u8 *thisP, u32 bits)
{
    *(u32 *)(thisP + 0x20) |= bits;
}

/* fn_1_1795C @ 0x1795C */
void fn_1_1795C(u8 *thisP, u32 bits)
{
    *(u32 *)(thisP + 0x1C) |= bits;
}

/* fn_1_1796C @ 0x1796C */
void fn_1_1796C(u8 *thisP)
{
    *(u32 *)(thisP + 0x1C) |= 0x200;
}

/* fn_1_1797C @ 0x1797C */
void fn_1_1797C(u8 *thisP)
{
    *(u32 *)(thisP + 0x1C) |= 0x100;
}

/* fn_1_1798C @ 0x1798C */
void fn_1_1798C(u8 *thisP)
{
    *(u32 *)(thisP + 0x20) |= 0x100;
}

extern Vec lbl_1_rodata_CEC;
#pragma dont_inline off


/* fn_1_1799C @ 0x1799C */
/* Virtual pad: turns a world direction into a stick vector relative to the camera (cam bit at +0). */
extern Vec lbl_1_rodata_CEC;

#pragma dont_inline reset
void fn_1_1799C(u8 *o, Vec *dir, f32 speed)
{
    Vec v = lbl_1_rodata_CEC;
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
    Hu3DCameraPosGet(*(u16 *)o, &pos, &up, &target);
    target.y = pos.y;
    C_MTXLookAt(mtx, &pos, &up, &target);
    PSMTXMultVecSR(mtx, &v, &v);
    angle = atan2(v.x, v.z);
    diff = fn_1_4D9C(o + 4, angle) / 2.0f;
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
    fn_1_4B38(o + 4, angle, rate);
    *(f32 *)(o + 0x14) = len * sin(fn_1_4C30(o + 4));
    *(f32 *)(o + 0x18) = -len * cos(fn_1_4C30(o + 4));
}

#pragma dont_inline reset

/* fn_1_17BCC @ 0x17BCC */
/* Virtual pad: converts the stick vector (-10..10) to a pad value and sends it to the player. */
void fn_1_17BCC(u8 *o, MGPLAYER *player)
{
    f32 cx;
    f32 x;
    f32 cy;
    f32 y;
    s32 ix;
    s32 iy;

    x = *(f32 *)(o + 0x14) / 10.0f;
    if (x < -1.0f) {
        cx = -1.0f;
    } else if (x > 1.0f) {
        cx = 1.0f;
    } else {
        cx = x;
    }
    ix = 56.0f * cx;
    y = *(f32 *)(o + 0x18) / 10.0f;
    if (y < -1.0f) {
        cy = -1.0f;
    } else if (y > 1.0f) {
        cy = 1.0f;
    } else {
        cy = y;
    }
    iy = 56.0f * cy;
    MgPlayerPadSet(player, ix, iy, *(s32 *)(o + 0x1C), *(s32 *)(o + 0x20) | *(s32 *)(o + 0x1C));
    fn_1_17D68(o);
}

/* fn_1_17D68 @ 0x17D68 */
/* Damps the two velocities by 0.9 and clears the two flags. */
void fn_1_17D68(u8 *thisP)
{
    extern f64 lbl_1_rodata_D28;

    *(f32 *)(thisP + 0x14) = *(f32 *)(thisP + 0x14) * lbl_1_rodata_D28;
    *(f32 *)(thisP + 0x18) = *(f32 *)(thisP + 0x18) * lbl_1_rodata_D28;
    *(s32 *)(thisP + 0x1C) = 0;
    *(s32 *)(thisP + 0x20) = 0;
}

/* fn_1_17DB4 @ 0x17DB4 */
void fn_1_17DB4(u8 *thisP, f32 v)
{
    *(f32 *)(thisP + 0xC) = fn_1_4B94(thisP, v);
}

/* fn_1_17DF0 (m784 twin fn_1_117A8) */
void fn_1_17DF0(M784LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_181D4(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

/* fn_1_17EB4 (m784 twin fn_1_1186C) */
#pragma dont_inline off
void fn_1_17EB4(M784LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_181D4(look, &x, &y, &z);
    pitch = 0.017453292f * pitch;
    xx = z.x * z.x;
    zz = z.z * z.z;
    pitch = pitch - atan2(-z.y, sqrt(xx + zz));
    PSMTXRotAxisRad(m, &x, pitch);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

/* fn_1_1810C (m784 twin fn_1_11AC4) */
#pragma dont_inline on
void fn_1_1810C(M784LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}

/* fn_1_18178 (m784 twin fn_1_11B30) */
void fn_1_18178(M784LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_181D4(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}

/* fn_1_181D4 (m784 twin fn_1_11B8C) */
void fn_1_181D4(M784LOOK *look, Vec *x, Vec *y, Vec *z)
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

/* fn_1_1827C (m784 twin fn_1_11C34) */
void fn_1_1827C(M784LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}

/* fn_1_182D0 (m784 twin fn_1_11C88) */
void fn_1_182D0(M784LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_18338(look, &d);
}

/* fn_1_18338 (m784 twin fn_1_11CF0) */
void fn_1_18338(M784LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}

/* fn_1_1838C (m784 twin fn_1_11D44) */
void fn_1_1838C(void *p)
{
#define LK ((M784LOOK *)p)
    LK->up.x = lbl_1_rodata_D90;
    LK->up.y = lbl_1_rodata_D94;
    LK->up.z = lbl_1_rodata_D90;
    LK->pos.x = lbl_1_rodata_D90;
    LK->pos.y = lbl_1_rodata_D90;
    LK->pos.z = lbl_1_rodata_D98;
    LK->target.x = lbl_1_rodata_D90;
    LK->target.y = lbl_1_rodata_D90;
    LK->target.z = lbl_1_rodata_D90;
#undef LK
}

/* fn_1_18420 (m784 twin fn_1_11DD8) */
void fn_1_18420(M784LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}

/* fn_1_1848C (m784 twin fn_1_11E44) */
void fn_1_1848C(M784LOOK *look, Vec *a, Vec *b, f32 t)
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

/* fn_1_18544 (m784 twin fn_1_11EFC) */
void fn_1_18544(M784CAMENT *e, u16 bit)
{
    Hu3DCameraPosSetV(bit, &e->a, &e->b, &e->c);
}

/* fn_1_18584 (m784 twin fn_1_11F3C) */
void fn_1_18584(M784CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}

/* fn_1_185C4 (m784 twin fn_1_11F7C) */
void fn_1_185C4(M784LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}

/* fn_1_185FC (m784 twin fn_1_11FB4) */
f32 fn_1_185FC(M784LOOK *look, void *b, M784VEC *list)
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
    fn_1_18B10(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        OpDelete(d);
    }
    fn_1_5B94(&s.a, 0);
    return res;
}

/* fn_1_186C8 (m784 twin fn_1_12080) */
M784SOLVE *fn_1_186C8(M784SOLVE *s, s16 del)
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
                fn_1_5B94(&s->a, 0);
            }
        }
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}

/* fn_1_18794 (m784 twin fn_1_46BC) */
#pragma dont_inline reset
M784INTVEC *fn_1_18794(M784INTVEC *thisP, s16 del)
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

/* fn_1_18828 (m784 twin fn_1_4750) */
M784INTVEC *fn_1_18828(M784INTVEC *thisP, s16 del)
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

/* fn_1_188B4 (m784 twin fn_1_1226C) */
#pragma dont_inline on
f32 fn_1_188B4(M784LOOK *look, void *b, void *target)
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
    fn_1_197F0(lp2, 1, (s32 *)&target);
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
    fn_1_18B10(&s, look, b, &list);
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;

        OpDelete(d);
    }
    fn_1_5B94(&s.a, 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;

        OpDelete(d2);
    }
    return ret;
}

/* fn_1_189F0 (m784 twin fn_1_46BC) */
#pragma dont_inline reset
M784INTVEC *fn_1_189F0(M784INTVEC *thisP, s16 del)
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

/* fn_1_18A84 (m784 twin fn_1_4750) */
M784INTVEC *fn_1_18A84(M784INTVEC *thisP, s16 del)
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

/* fn_1_18B10 (m784 twin fn_1_124C8) */
#pragma dont_inline on
void fn_1_18B10(M784SOLVE *s, M784LOOK *look, void *b, M784VEC *arr)
{
    if (fn_1_18BA0(s, look, arr) > 0) {
        fn_1_18D68(s, b);
        fn_1_18F08(s);
        fn_1_191E0(s);
        fn_1_192B4(s, b);
        fn_1_195C4(s, look);
    }
}

/* fn_1_18BA0 (m784 twin fn_1_12558) */
typedef struct M737Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M735SPHERE;

/* fn_1_18BA0 (m784 twin fn_1_12558) */
s32 fn_1_18BA0(M784SOLVE *s, M784LOOK *look, M784VEC *arr)
{
    f32 r;
    M784SPHERE **volatile ptmp; /* MATCH HACK */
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
    M784SPHERE *sp;
    M784SPHERE ***pd;
    M784SPHERE **pp;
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
    fn_1_5B38(&s->a);
    s->b.count = 0;
    fn_1_19A1C(&s->a, cnt);
    fn_1_198E8(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M784SPHERE ***)&arr->data;
        ptmp = (M784SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_DDC) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_5544(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        VecInsert(&s->b, (void **)dstB, 1, (void **)&r);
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

/* fn_1_18D68 (m784 twin fn_1_12720) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_18D68 {
extern "C" double tan(double x);
extern "C" const f32 lbl_1_rodata_DE0; /* one half */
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
extern "C" void fn_1_18D68(CameraFitter *self, CameraPerspective *perspective)
{
    s32 centerCount = self->centers.size();
    self->targetDepth = self->centers[0].z - self->radii[0];
    for (s32 index = 1; index < centerCount; ++index) {
        self->targetDepth = cameraMin(self->targetDepth, self->centers[index].z - self->radii[index]);
    }
    self->aspect = perspective->width / perspective->height;
    self->halfFovTangent = tan(perspective->fovRadians * lbl_1_rodata_DE0);
    self->horizontalSlope = self->aspect * (self->halfFovTangent *
        ((perspective->width - (perspective->marginLeft + perspective->marginRight)) / perspective->width));
    self->verticalSlope = self->halfFovTangent *
        ((perspective->height - (perspective->marginTop + perspective->marginBottom)) / perspective->height);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_18F08 (m784 twin fn_1_128C0) */
#pragma optimization_level 0
static void **M751_VecBegin(M784VEC *v)
{
    return &v->data;
}
static f32 *M751_F32Ref(f32 *p)
{
    return p;
}
#pragma optimization_level reset
void fn_1_18F08(M784SOLVE *s)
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
        if (dz < lbl_1_rodata_DDC) {
            continue;
        }
        pr = &s->b.data;
        qv = (f32 *)*pr + i;
        ex = s->halfW * dz + *M751_F32Ref(qv);
        qv2 = (f32 *)*M751_VecBegin(&s->b) + i;
        ey = s->halfH * dz + *M751_F32Ref(qv2);
        s->xmin = M784_Min2(s->xmin, p->x - ex);
        s->xmax = M784_Max2(s->xmax, p->x + ex);
        s->ymax = M784_Max2(s->ymax, p->y + ey);
        s->ymin = M784_Min2(s->ymin, p->y - ey);
    }
}
#pragma optimization_level 0
#pragma optimization_level reset

/* fn_1_191E0 (m784 twin fn_1_12B98) */
void fn_1_191E0(M784SOLVE *s)
{

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M784_Max2(s->sx, s->sy);
}

/* fn_1_192B4 (m784 twin fn_1_12C6C) */
void fn_1_192B4(M784SOLVE *s, void *b)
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

/* fn_1_195C4 (m784 twin fn_1_12F7C) */
#pragma dont_inline on
void fn_1_195C4(M784SOLVE *s, M784LOOK *look)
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

/* fn_1_1968C (m784 twin fn_1_13044) */
void fn_1_1968C(M784VPORT *v)
{
    v->w = lbl_1_rodata_DF0;
    v->h = lbl_1_rodata_DF4;
    v->mLeft = lbl_1_rodata_DF8;
    v->mRight = lbl_1_rodata_DF8;
    v->mTop = lbl_1_rodata_DFC;
    v->mBottom = lbl_1_rodata_DFC;
    v->fov = lbl_1_rodata_E00;
    v->biasX = lbl_1_rodata_DE0;
    v->biasY = lbl_1_rodata_DE0;
}

/* fn_1_19720 (m784 twin fn_1_130D8) */
void fn_1_19720(M784VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_E04 * v->fov, near, far, v->w / v->h);
}

/* fn_1_19798 (m784 twin fn_1_13150) */
void fn_1_19798(M784VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_E08 * v->fov;
}

/* fn_1_197F0 (m784 twin fn_1_13260) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_197F0 {
extern "C" char lbl_1_data_111D[];
extern "C" char lbl_1_data_1108[];
extern "C" void fn_1_197F0(__vector<u32, lbl_1_data_111D> *self, u32 count, const u32 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_1108);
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

/* fn_1_198E8 (m784 twin fn_1_13358) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_198E8 {
extern "C" char lbl_1_data_111D[];
extern "C" char lbl_1_data_1154[];
extern "C" void fn_1_198E8(__vector<u32, lbl_1_data_111D> *self, u32 count)
{
    if (count <= self->capacity_ref()) {
        return;
    }
    if (count > self->max_size()) {
        __msl_error(lbl_1_data_1154);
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

/* fn_1_19A1C (m784 twin fn_1_13A80) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_19A1C {
extern "C" char lbl_1_data_111D[];
extern "C" char lbl_1_data_1154[];
extern "C" void fn_1_19A1C(__vector<__vec3, lbl_1_data_111D> *self, u32 count)
{
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_1154);
        }
        __vector<__vec3, lbl_1_data_111D> temporary(self->allocator_ref());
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

/* fn_1_19C40 (m784 twin fn_1_13DA4) */
void fn_1_19C40(M784LOOK *look, M784POSE *pose)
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

/* fn_1_19CE0 (m784 twin fn_1_13E44) */
#pragma dont_inline off
void fn_1_19CE0(M784LOOK *look, M784POSE *pose)
{
    Mtx m;

    fn_1_1827C(look, m);
    pose->pos.x = look->pos.x;
    pose->pos.y = look->pos.y;
    pose->pos.z = look->pos.z;
    C_QUATMtx(&pose->q, m);
}

/* fn_1_19D44 (m784 twin fn_1_13EA8) */
void fn_1_19D44(M784LOOK *out, M784POSE *a, M784POSE *b, f32 t)
{
    Mtx m;
    Quaternion q;
    Vec p;
    Vec s1;
    Vec s2;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_E4C - t);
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

/* fn_1_19E54 (m784 twin fn_1_13FB8) */
void fn_1_19E54(M784LOOK *out, M784LOOK *a, M784LOOK *b, f32 t)
{
    M784POSE pa;
    M784POSE pb;

    fn_1_19CE0(a, &pa);
    fn_1_19CE0(b, &pb);
    M784_BlendLook(out, &pa, &pb, t);
}

/* fn_1_19FC4 (m784 twin fn_1_14128) */
#pragma dont_inline on
M784CAMMOTION *fn_1_19FC4(M784CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_20CF8(thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_1178;
    thisP->vtbl = lbl_1_data_1178 + 8;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_1A0EC(thisP, bit);
    fn_1_270B8((M784MODELREC *)thisP, 0x40000002);
    return thisP;
}

/* fn_1_1A05C (m784 twin fn_1_141C0) */
M784CAMMOTION *fn_1_1A05C(M784CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_1178;
        thisP->vtbl = lbl_1_data_1178 + 8;
        Hu3DMotionKill(thisP->motion);
        fn_1_20DD4(thisP->base, 0);
        if (thisP != 0) {
            fn_1_27070((M784MODELREC *)thisP, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_1A0EC (m784 twin fn_1_14250) */
void fn_1_1A0EC(M784CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_27070((M784MODELREC *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_2744C((M784MODELREC *)thisP, 0);
    fn_1_28214((M784MODELREC *)thisP, lbl_1_rodata_E50, 1);
}

/* fn_1_1A178 (m784 twin fn_1_142DC) */
void fn_1_1A178(M784CAMMOTION *thisP, u16 bit)
{
    if ((u8)fn_1_1A228(thisP)) {
        s16 m = (s16)(s32)((M784MODELREC *)thisP)->model;

        Hu3DCameraMotionOn(m, bit);
    }
}

/* fn_1_1A1D4 (m784 twin fn_1_14338) */
void fn_1_1A1D4(M784CAMMOTION *thisP)
{
    if ((u8)fn_1_1A228(thisP)) {
        s16 m = (s16)(s32)((M784MODELREC *)thisP)->model;

        Hu3DCameraMotionOff(m);
    }
}

/* fn_1_1A228 (m784 twin fn_1_1438C) */
s32 fn_1_1A228(M784CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}

/* fn_1_1A25C (m784 twin fn_1_143C0) */
f32 fn_1_1A25C(M784CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return lbl_1_rodata_E54;
    }
    return fn_1_2808C((M784MODELREC *)thisP) / fn_1_28178((M784MODELREC *)thisP);
}

/* fn_1_1A2D4 (m784 twin fn_1_14438) */
void fn_1_1A2D4(M784CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_283BC((M784MODELREC *)thisP)) {
        fn_1_27070((M784MODELREC *)thisP, -1);
    }
}

/* fn_1_1A334 (m784 twin fn_1_BC40) */
#pragma dont_inline reset
asm void fn_1_1A334(...)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_1A2D4
}

/* fn_1_1A33C (m784 twin fn_1_BC40) */
asm void fn_1_1A33C(...)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_1A05C
}

/* fn_1_1A344 (m784 twin fn_1_144A8) */
#pragma dont_inline on
M784MODELREC *fn_1_1A344(M784MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_27070((M784MODELREC *)thisP, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_1A39C (m784 twin fn_1_14500) */
M784CHAR *fn_1_1A39C(M784CHAR *c, s32 id, s32 arg)
{
    fn_1_26DF8((M784MODELREC *)c, id, arg);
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

/* fn_1_1A428 (m784 twin fn_1_131A8) */
#pragma dont_inline off
void *fn_1_1A428(M784VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_1B4CC(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* fn_1_1A488 (m784 twin fn_1_13208) */
void *fn_1_1A488(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1B4CC(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* fn_1_1A4E0 (m784 twin fn_1_14644) */
M784MODELREC *fn_1_1A4E0(M784MODELREC *r, s16 del)
{
    if (r != 0) {
        if (r != 0) {
            fn_1_27070((M784MODELREC *)r, -1);
        }
        if (del > 0) {
            OpDelete(r);
        }
    }
    return r;
}

/* fn_1_1A540 (m784 twin fn_1_146A4) */
#pragma dont_inline on
M784CHAR *fn_1_1A540(M784CHAR *c)
{
    M784CHAR *self = c;

    self->model = -1;
    c->id = -1;
    {
        M784VEC *m1 = &c->motions;
        M784VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return c;
}

/* fn_1_1A598 (m784 twin fn_1_146FC) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1A598 {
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
extern "C" void fn_1_1AE1C(MotionRecord *first, MotionRecord *last, MotionCleanup cleanup);
extern "C" void fn_1_1B4CC(RecordList<MotionRecord> *self, s16 mode);
extern "C" void fn_1_27070(void *self, s16 mode);
extern "C" void CharMotionKill(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
extern "C" MotionOwner *fn_1_1A598(MotionOwner *self, s16 mode)
{
    if (self) {
        fn_1_1AE1C(self->motions.begin(), self->motions.end(), bind1st(ptr_fun(CharMotionKill), self->charNo));
        CharMotionDataClose(self->charNo);
        if (&self->motions) {
            if (&self->motions) {
                fn_1_1B4CC(&self->motions, 0);
            }
        }
        if (self) {
            if (self) {
                fn_1_27070(self, -1);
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

/* fn_1_1A6AC (m784 twin fn_1_14810) */
void fn_1_1A6AC(M784CHAR *c, s16 del, s32 id)
{
    fn_1_27070((M784MODELREC *)c, del);
    c->id = id;
}

/* fn_1_1A6F0 (m784 twin fn_1_14854) */
void fn_1_1A6F0(M784CHAR *c, u32 key)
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
    fn_1_1AE94(&c->motions, pos, 1, &ent);
    CharMotionDataClose((s16)c->id);
}

/* fn_1_1A780 (m784 twin fn_1_148E4) */
void fn_1_1A780(CHAR *c, u32 *keys, s32 n)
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
        fn_1_1AE94((M784VEC *)(&c->motions), (void *)pos, 1, (void *)(&ent));
        CharMotionDataClose((s16)c->id);
    }
}

/* fn_1_1A838 (m784 twin fn_1_1499C) */
void fn_1_1A838(M784CHAR *c, u32 key, u32 attr)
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
    mot = fn_1_1AC88(c, key);
    if (mot != cur) {
        CharMotionSet((s16)c->id, (s16)mot);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_270F0((M784MODELREC *)c, resetBits);
        fn_1_270B8((M784MODELREC *)c, setBits);
    }
}

/* fn_1_1A908 (m784 twin fn_1_14A6C) */
void fn_1_1A908(void *model, s32 anim, f32 a, f32 b, s32 flags)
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
    mot = fn_1_1AC88(c, anim);
    if (mot != target) {
        CharModelAttrSet((s16)c->id, 0x40000002);
        CharMotionShiftSet((s16)c->id, (s16)mot, b, a, flags);
    }
#undef c
}

/* fn_1_1A9F8 (m784 twin fn_1_14B5C) */
void fn_1_1A9F8(M784CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_1AC88(c, key), attr);
}

/* fn_1_1AA34 (m784 twin fn_1_14B98) */
void fn_1_1AA34(M784CHAR *c, f32 time)
{
    CharMotionTimeSet((s16)c->id, time);
}

/* fn_1_1AA70 (m784 twin fn_1_14BD4) */
f32 fn_1_1AA70(M784CHAR *c)
{
    if (CharMotionShiftIDGet((s16)c->id) >= 0) {
        return CharMotionShiftTimeGet((s16)c->id) - lbl_1_rodata_E98;
    }
    return CharMotionTimeGet((s16)c->id);
}

/* fn_1_1AADC (m784 twin fn_1_14C40) */
f32 fn_1_1AADC(M784CHAR *c)
{
    return CharMotionMaxTimeGet((s16)c->id);
}

/* fn_1_1AB10 (m784 twin fn_1_14C74) */
u8 fn_1_1AB10(M784CHAR *c)
{
    return CharMotionEndCheck((s16)c->id) != 0;
}

/* fn_1_1AB54 (m784 twin fn_1_14CB8) */
s32 fn_1_1AB54(M784CHAR *c)
{
    return CharMotionShiftIDGet((s16)c->id) < 0;
}

/* fn_1_1AB90 (m784 twin fn_1_14CF4) */
void fn_1_1AB90(M784CHAR *c, u32 key)
{
    s16 model = (s16)(s32)((M784MODELREC *)c)->model;

    Hu3DMotionOverlaySet(model, fn_1_1AC88((struct M784Char_s *)c, key));
}

/* fn_1_1ABE4 (m784 twin fn_1_14D48) */
void fn_1_1ABE4(M784CHAR *c)
{
    CharModelAttrReset((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 1);
}

/* fn_1_1AC2C (m784 twin fn_1_14D90) */
void fn_1_1AC2C(M784CHAR *c)
{
    CharModelAttrSet((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 0);
}

/* fn_1_1AC74 (m784 twin fn_1_14DD8) */
u32 fn_1_1AC74(M784MOTENT *e, u32 key)
{
    return e->key == key;
}

/* fn_1_1AC88 (m784 twin fn_1_14DEC) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1AC88 {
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

extern "C" void fn_1_1AE94(RecordList<MotionRecord> *self, MotionRecord *position, u32 number, const MotionRecord &value);
extern "C" u8 fn_1_1AC74(const MotionRecord &record, u32 dataNum);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1D14[];
extern "C" const char *lbl_1_data_1A04[];
extern "C" s16 CharMotionCreate(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
template <> inline void RecordList<MotionRecord>::push_back(const MotionRecord &value) { fn_1_1AE94(this, end(), 1, value); }
inline void createCharacterMotion(MotionOwner *character, u32 dataNum)
{
    s16 motionId = CharMotionCreate(character->charNo, dataNum);
    character->motions.push_back(make_pair(dataNum, s16(motionId)));
    CharMotionDataClose(character->charNo);
}
extern "C" s16 fn_1_1AC88(MotionOwner *character, u32 dataNum)
{
    MotionRecord *record = character->motions.begin();
    MotionRecord *last = character->motions.end();
    record = find_if(record, last, bind_second(record_test(fn_1_1AC74), dataNum));
    if (record == last) {
        printf(lbl_1_data_1D14, lbl_1_data_1A04[u16(dataNum)]);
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

/* fn_1_1AE1C (m784 twin fn_1_14F80) */
void (*M720AnimVec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}

/* fn_1_1AE1C (m784 twin fn_1_14F80) */
void fn_1_1AE1C(M784MOTENT *it, M784MOTENT *last, M784KILLFN *f)
{
    volatile s32 mot; /* MATCH HACK */
    s16 id;

    for (; it != last; it++) {
        mot = it->mot;
        id = (s16)(s32)f->id;
        f->fn(id, mot);
    }
}

/* fn_1_1AE94 (m784 twin fn_1_14FF8) */
#pragma dont_inline off

#define M735_MOTENT_CONSTRUCT(P, S, ta, tb, tc, td, R) \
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


#pragma dont_inline reset
/* fn_1_1AE94 (m784 twin fn_1_14FF8) */
void fn_1_1AE94(M784VEC *v, M784MOTENT *volatile pos, u32 n, M784MOTENT *val)
{
    M784MOTENT *val2;
    M784MOTENT *end;
    M784MOTENT *p;
    M784MOTENT *p1;
    M784MOTENT *q1;
    M784MOTENT *q2;
    M784MOTENT *pf;
    M784MOTENT *r19;
    M784MOTENT *r18;
    M784MOTENT *r17;
    M784MOTENT *q;
    M784VEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M784MOTENT *volatile pe;
    volatile u32 newCount;
    M784MOTENT *volatile oldEnd;
    volatile u32 kk;
    M784VEC *volatile vp;
    M784VEC *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M784MOTENT *volatile bs;
    M784MOTENT *volatile bd;


    M784MOTENT *volatile rl1;
    M784MOTENT *volatile rl2;
    M784MOTENT *volatile rl3;
    void *volatile dl;
    M784MOTENT *volatile t_c0;
    M784MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M784VEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M784VEC *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M784MOTENT *volatile t_90;
    M784MOTENT *volatile t_8c;
    M784MOTENT *volatile t_88;
    M784MOTENT *volatile t_84;
    M784MOTENT *volatile t_80;
    M784MOTENT *volatile t_7c;
    M784MOTENT *volatile t_78;
    M784MOTENT *volatile t_74;
    M784MOTENT *volatile t_70;
    M784MOTENT *volatile t_6c;
    M784MOTENT *volatile t_68;
    M784MOTENT *volatile t_64;
    M784MOTENT *volatile t_60;
    M784VEC *volatile t_5c;
    M784VEC *volatile t_58;
    M784VEC *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M784MOTENT *volatile t_44;
    void **volatile t_40;
    M784MOTENT *volatile t_3c;
    M784MOTENT *volatile t_38;
    M784MOTENT *volatile t_34;
    M784MOTENT *volatile t_30;
    M784MOTENT *volatile t_2c;
    M784MOTENT *volatile t_28;
    M784MOTENT *volatile t_24;
    M784MOTENT *volatile t_20;
    M784MOTENT *volatile t_1c;
    M784MOTENT *volatile t_18;
    M784MOTENT *volatile t_14;
    M784MOTENT *volatile t_10;
    M784MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_1D3C);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = &v->data;
        t_90 = (M784MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                M735_MOTENT_CONSTRUCT(p1, val, t_8c, t_88, t_84, t_80, r19);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                M735_MOTENT_CONSTRUCT(p1, q1, t_7c, t_78, t_74, t_70, r18);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                M735_MOTENT_CONSTRUCT(pe, q2, t_6c, t_68, t_64, t_60, r17);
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
            fprintf(&__files[2], lbl_1_data_1D59);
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
        t_3c = (M784MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            M735_MOTENT_CONSTRUCT(p, q, t_38, t_34, t_30, t_2c, rl1);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            M735_MOTENT_CONSTRUCT(p, val, t_28, t_24, t_20, t_1c, rl2);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            M735_MOTENT_CONSTRUCT(p, q, t_18, t_14, t_10, t_0c, rl3);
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
        fn_1_1B558(&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            OpDelete(dl);
        }
    }
}

#pragma dont_inline on

/* fn_1_1B4CC (m784 twin fn_1_15630) */
M784VEC *fn_1_1B4CC(M784VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_1B558(v);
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

/* fn_1_1B558 (m784 twin fn_1_156BC) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1B558 {
extern "C" void fn_1_1B558(__vector<__words<2> > *self)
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


/* fn_1_1B5B4 (m784 twin fn_1_1290) */
#pragma dont_inline reset
void *fn_1_1B5B4(a) void *a;
{
    return a;
}

/* fn_1_1B5B8 (m784 twin fn_1_1290) */
void *fn_1_1B5B8(a) void *a;
{
    return a;
}

/* fn_1_1B5BC (m784 twin fn_1_15720) */
#pragma dont_inline on
void *fn_1_1B5BC(void *p)
{
#define P ((M784LOOKEX *)p)
    P->f0 = 0;
    P->f1 = 0;
    P->f2 = 1;
    fn_1_1838C(p);
    return p;
#undef P
}

/* fn_1_1B620 (m784 twin fn_1_1290) */
#pragma dont_inline reset
void *fn_1_1B620(a) void *a;
{
    return a;
}

/* fn_1_1B624 (m784 twin fn_1_15788) */
#pragma dont_inline on
void fn_1_1B624(M784LOOK *dst, M784LOOK *src)
{
    M784LOOK *self = dst;

    self->pos = src->pos;
    self->up = src->up;
    self->target = src->target;
}

/* fn_1_1B684 (m784 twin fn_1_157E8) */
M784EVHUB *fn_1_1B684(M784EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M784VEC vec;
    M784EVHUB *self = p;
    M784VEC *v1;
    M784VEC *v2;

    fn_1_1D7A0(self, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_20710(&p->queue, &t2, &vec);
    fn_1_1FC8C(&vec, 0);
    lbl_1_bss_190 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_F10;
    return p;
}

/* fn_1_1B73C (m784 twin fn_1_158A0) */
#pragma dont_inline off
void *fn_1_1B73C(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_1FC8C(p, 0);
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* fn_1_1B7A4 (m784 twin fn_1_131A8) */
void *fn_1_1B7A4(M784VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_1FC8C(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* fn_1_1B804 (m784 twin fn_1_13208) */
void *fn_1_1B804(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1FC8C(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* fn_1_1B85C (m784 twin fn_1_FAD0) */
SPRCACHE *fn_1_1B85C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1CE6C(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* fn_1_1B8E0 (m784 twin fn_1_15A44) */
#pragma dont_inline on
u8 *fn_1_1B8E0(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_190 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_1FC8C((M784VEC *)(p + 0x10), 0);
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

                    fn_1_1CE6C((struct M784EvMap_s *)p, (struct M784EvNode_s *)*q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* fn_1_1B9AC (m784 twin fn_1_15B10) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1B9AC {
extern "C" void fn_1_1D7E0(__ptr_set *self, void *node);
struct __listener_less {
    __listener_less() {}
};
extern "C" void fn_1_1DE80(void *self, const __listener_less &compare, const allocator<u32> &alloc);
extern "C" void fn_1_1DD7C(void *self, const void *other);
extern "C" pair<__iterator, bool> fn_1_1DC40(void *self, const u32 &value);
struct __set_iterator {
    __iterator cursor;
    __set_iterator(const __iterator &p) : cursor(p) {}
};
struct ReceiverTree {
    u32 words[3];
    __ptr_set &tree() { return reinterpret_cast<__ptr_set &>(*this); }
    ReceiverTree() { fn_1_1DE80(this, __listener_less(), allocator<u32>()); }
    ReceiverTree(const ReceiverTree &other) { fn_1_1DD7C(this, &other); }
    ~ReceiverTree()
    {
        if (tree().root()) {
            fn_1_1D7E0(&tree(), tree().root());
        }
    }
};
struct EventReceivers {
    ReceiverTree entries;
    EventReceivers() : entries() {}
    pair<__set_iterator, bool> insert(const u32 &value)
    {
        pair<__iterator, bool> result = fn_1_1DC40(&entries, value);
        return pair<__set_iterator, bool>(result.first, result.second);
    }
};
typedef pair<const s32, EventReceivers> __channel;
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
extern "C" pair<s32, EventReceivers> fn_1_1F8DC(s32 channel, EventReceivers receivers);
extern "C" __iterator fn_1_1CCA8(__channel_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1D64C(__channel_map *self, const __channel &value);
struct CEventBroadcaster : __channel_map {
    __iterator find(const s32 &key) { return fn_1_1CCA8(this, key); }
    pair<__iterator, bool> insert(const __channel &value) { return fn_1_1D64C(this, value); }
};
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_1B9AC(CEventBroadcaster *self, s32 channel, u32 listener)
{
    __iterator position = self->find(channel);
    if (position == self->end()) {
        position = self->insert(fn_1_1F8DC(channel, EventReceivers())).first;
    }
    __channel_of(position).second.insert(listener);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

/* fn_1_1BB58 (m784 twin fn_1_15CBC) */
EVPAIR *fn_1_1BB58(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_1D7E0(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* fn_1_1BBEC (m784 twin fn_1_15CBC) */
EVPAIR *fn_1_1BBEC(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_1D7E0(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* fn_1_1BC80 (m784 twin fn_1_15DE4) */
void fn_1_1BC80(EVMAP *m, M737FUNCTOR *f)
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
        fn_1_1CC0C(s, (M784FUNCTOR * *)(&f));
        fn_1_1CDB4(&it);
    }
}

/* fn_1_1BD10 (m784 twin fn_1_15E74) */
void *fn_1_1BD10(void *self)
{
    M784EVHUB *hub;

    lbl_1_bss_1C = self;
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
        fn_1_1D7A0(h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_20710(&h->queue, &t2, &vec);
        fn_1_1FC8C(&vec, 0);
        lbl_1_bss_190 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_F10;
        h3 = h;
        hub = h3;
    }
    return self;
}

/* fn_1_1BDE4 (m784 twin fn_1_15F48) */
void *fn_1_1BDE4(void *self, s16 del)
{
    if (self != 0) {
        M784EVHUB *tmp = lbl_1_bss_190;
        M784EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_190 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_1FC8C(&hub->queue, 0);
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

                        fn_1_1CE6C((struct M784EvMap_s *)hub, *q1);
                    }
                }
            }
            OpDelete(hub);
        }
        if (self != 0) {
            lbl_1_bss_1C = NULL;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

/* EngineUpdateA (m784 twin EngineUpdateA) */
void EngineUpdateA(void)
{
    M784EVHUB *tmp = lbl_1_bss_190;
    M784EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M784VEC *q;

        t = fn_1_1FA6C((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M784QENT *e1 = (M784QENT *)*dp;
            M784QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_1BFB8(hub, (M784EVMSG *)e);
            fn_1_205F8(q);
        }
    }
}

/* fn_1_1BFB8 (m784 twin fn_1_1611C) */
#define EV_FIRE(hub, mp) \
    { \
        EVNODE *it; \
        EVNODE *tmp; \
        EVNODE *end; \
        EVNODE *e0; \
        \
        fn_1_1CCA8(&tmp, &(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        end = e0; \
        if (it != end && (it->pair.set.size != 0)) { \
            FNSET *set = &it->pair.set; \
            M784CALLER f; \
            M784CALLER g; \
            M784CALLER ret; \
            FNNODE *i; \
            FNNODE *i0; \
            FNNODE *last; \
            \
            f.fn = (void *)fn_1_1C180; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_1CDB4(kp); \
            } \
            ret = g; \
        } else { \
            printf(lbl_1_data_1D78, (mp)->key); \
        } \
    }
#pragma dont_inline reset
#pragma cplusplus on
namespace std {
namespace __fn_1_1BFB8 {
extern "C" void fn_1_1CDB4(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_1C180(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1D78[];
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_1CDB4(cursor.position);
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
extern "C" __iterator fn_1_1CCA8(__channel_map *self, const s32 &key);
extern "C" void fn_1_1BFB8(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_1CCA8(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_1C180), packet));
            return;
        }
    }
    printf(lbl_1_data_1D78, packet.channel);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


/* fn_1_1C180 (m784 twin fn_1_162E4) */
#undef EV_FIRE

#pragma cplusplus on
class M735FunctorV {
public:
    virtual ~M735FunctorV() = 0;
    virtual void receive(void *packet) = 0;
};
#pragma cplusplus reset

#pragma dont_inline off

#pragma cplusplus on
extern "C" s32 fn_1_1C180(M784FUNCTOR *f, void *arg)
{
    ((M735FunctorV *)f)->receive(arg);
    return 0;
}
#pragma cplusplus off

#pragma dont_inline on

/* fn_1_1C1C0 (m784 twin fn_1_16324) */
#define EV_FIRE(hub, mp) \
    { \
        EVNODE *it; \
        EVNODE *tmp; \
        EVNODE *end; \
        EVNODE *e0; \
        \
        fn_1_1CCA8(&tmp, &(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        end = e0; \
        if (it != end && (it->pair.set.size != 0)) { \
            FNSET *set = &it->pair.set; \
            M784CALLER f; \
            M784CALLER g; \
            M784CALLER ret; \
            FNNODE *i; \
            FNNODE *i0; \
            FNNODE *last; \
            \
            f.fn = (void *)fn_1_1C180; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_1CDB4(kp); \
            } \
            ret = g; \
        } else { \
            printf(lbl_1_data_1D78, (mp)->key); \
        } \
    }
#pragma dont_inline reset
#pragma cplusplus on
namespace std {
namespace __fn_1_1C1C0 {
extern "C" void fn_1_1CDB4(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_1C180(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1D78[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_2067C(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_190;
extern "C" const f32 lbl_1_rodata_F10;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_1CDB4(cursor.position);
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
extern "C" __iterator fn_1_1CCA8(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_1CCA8(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_1C180), packet));
            return;
        }
    }
    printf(lbl_1_data_1D78, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_190; }
extern "C" void fn_1_1C1C0(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_F10) {
            fn_1_2067C(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


/* fn_1_1C43C (m784 twin fn_1_165A0) */
#undef EV_FIRE
#pragma dont_inline on
void fn_1_1C43C(void *p)
{
    *(void **)p = &lbl_1_data_1DC0;
    *(void **)p = &lbl_1_data_1DB0;
}

/* fn_1_1C458 (m784 twin fn_1_165BC) */
void *fn_1_1C458(void *p, s16 del)
{
#define self ((M784FUNCTOR *)p)
    if (self != 0) {
        M784EVHUB *hub;
        EVNODE **bp;
        FNSET *s;
        EVNODE *b0;
        EVNODE *e2;
        M784EVHUB *tmp;
        EVNODE *e0;
        EVPAIR *pr;

        self->vtbl = &lbl_1_data_1DB0;
        tmp = lbl_1_bss_190;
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
                fn_1_1CC0C(s, &fp);
                fn_1_1CDB4(&it);
            }
        }
        if (self != 0) {
            self->vtbl = &lbl_1_data_1DC0;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return p;
#undef self
}

/* fn_1_1C544 (m784 twin fn_1_166A8) */
void fn_1_1C544(void *f, s32 key)
{
    M784EVHUB *dst;
    M784EVHUB *src = lbl_1_bss_190;

    dst = src;
    fn_1_1B9AC(&dst->map, key, f);
}

/* fn_1_1C598 (m784 twin fn_1_166FC) */
#define EV_FIRE(hub, mp) \
    { \
        EVNODE *it; \
        EVNODE *tmp; \
        EVNODE *end; \
        EVNODE *e0; \
        \
        fn_1_1CCA8(&tmp, &(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        end = e0; \
        if (it != end && (it->pair.set.size != 0)) { \
            FNSET *set = &it->pair.set; \
            M784CALLER f; \
            M784CALLER g; \
            M784CALLER ret; \
            FNNODE *i; \
            FNNODE *i0; \
            FNNODE *last; \
            \
            f.fn = (void *)fn_1_1C180; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_1CDB4(kp); \
            } \
            ret = g; \
        } else { \
            printf(lbl_1_data_1D78, (mp)->key); \
        } \
    }
#pragma dont_inline reset
#pragma cplusplus on
namespace std {
namespace __fn_1_1C598 {
extern "C" void fn_1_1CDB4(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_1C180(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1D78[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_2067C(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_190;
extern "C" const f32 lbl_1_rodata_F10;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_1CDB4(cursor.position);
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
extern "C" __iterator fn_1_1CCA8(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_1CCA8(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_1C180), packet));
            return;
        }
    }
    printf(lbl_1_data_1D78, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_190; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_F10) {
            fn_1_2067C(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_1C598(s32 channel, u32 value, void *context, f32 delay)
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


/* SeqLog (m784 twin SeqLog) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __SeqLog {
extern "C" void fn_1_1CDB4(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_1C180(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1D78[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_2067C(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_190;
extern "C" const f32 lbl_1_rodata_F10;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_1CDB4(cursor.position);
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
extern "C" __iterator fn_1_1CCA8(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_1CCA8(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_1C180), packet));
            return;
        }
    }
    printf(lbl_1_data_1D78, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_190; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_F10) {
            fn_1_2067C(&owner->queue, EventEntry(packet, owner->current_time + delay));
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

/* fn_1_1CB14 (m784 twin fn_1_100E0) */
#undef EV_FIRE
#pragma dont_inline off
SPRCACHE *fn_1_1CB14(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1CE6C(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* fn_1_1CB90 (m784 twin fn_1_100E0) */
SPRCACHE *fn_1_1CB90(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1D7E0(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* fn_1_1CC0C (m784 twin fn_1_16D70) */
#pragma dont_inline on
u8 fn_1_1CC0C(FNSET *s, M784FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_1DEC0(&tmp, s, key);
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

        fn_1_1E9C0(s, px);
    }
    return 1;
}

/* fn_1_1CCA8 (m784 twin fn_1_10284) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1CCA8 {
extern "C" __iterator fn_1_1CCA8(__int_map *self, const s32 &key)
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

/* fn_1_1CDB4 (m784 twin fn_1_16F18) */
#define IT ((FNNODE **)itp)
#pragma dont_inline on
void (*M782Vec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}
#pragma dont_inline off
void fn_1_1CDB4(void *itp)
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

/* fn_1_1CE6C (m784 twin fn_1_16FD0) */
/* EVMAP subtree erase (post order). */
#undef IT
#define s (&n->pair.set)
#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1D7E0((SPRCACHE *)s, (SPRNODE *)(c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1D7E0((SPRCACHE *)s, (SPRNODE *)(c)->right); \
    } \
    fn_1_1FAC0(fn_1_1D63C(s), &(c)->key); \
    fn_1_1FA98(fn_1_1D634((SPRCACHE *)s), (c), 1);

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
    fn_1_1D63C(s); \
    (void)(b); \
    fn_1_1D634((SPRCACHE *)s); \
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
    fn_1_1FA88(s); \
    (void)(a); \
    fn_1_1FA84(&s->root); \
    OpDelete(a);

#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1CE6C(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1CE6C(m, (c)->right); \
    } \
    fn_1_1FAEC(fn_1_1D648(m), &(c)->pair); \
    fn_1_1FAC4(fn_1_1D640((SPRCACHE *)m), (c), 1);

#define EV_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        EV_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        EV_ERASE3(C1) \
    } \
    fn_1_1D648(m); \
    fn_1_1BB58(&(b)->pair, -1); \
    fn_1_1D640((SPRCACHE *)m); \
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
    fn_1_1FA94(m); \
    if (&(a)->pair != 0) { \
        fn_1_1F934((SPRCACHE *)&(a)->pair.set, -1); \
    } \
    fn_1_1FA90(&m->root); \
    OpDelete(a);
#pragma dont_inline off
#pragma optimization_level 0
void fn_1_1CE6C(EVMAP *m, EVNODE *n)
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
                    tc = fn_1_1FA8C(&(&n->pair.set)->root);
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
#pragma optimization_level reset
#pragma dont_inline reset

/* fn_1_1D634 (m784 twin fn_1_107F0) */
#undef EV_ERASE1
#undef EV_ERASE2
#undef EV_ERASE3
#undef FN_ERASE1
#undef FN_ERASE2
#undef FN_ERASE3
void *fn_1_1D634(SPRCACHE *m)
{
    return &m->root;
}

/* fn_1_1D63C (m784 twin fn_1_1290) */
#pragma dont_inline reset
void *fn_1_1D63C(a) void *a;
{
    return a;
}

/* fn_1_1D640 (m784 twin fn_1_107F0) */
#pragma dont_inline on
void *fn_1_1D640(SPRCACHE *m)
{
    return &m->root;
}

/* fn_1_1D648 (m784 twin fn_1_1290) */
#pragma dont_inline reset
void *fn_1_1D648(a) void *a;
{
    return a;
}

/* fn_1_1D64C (m784 twin fn_1_177B0) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1D64C {
extern "C" const bool lbl_1_data_1DD2;
extern "C" const bool lbl_1_data_1DD3;
extern "C" __int_map::node *fn_1_1DFA8(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1D64C(__int_map *self, const __int_pair &value)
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
        p = fn_1_1DFA8(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1DD2);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1DD3);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_1D7A0 (m784 twin fn_1_107FC) */
#pragma dont_inline on
void fn_1_1D7A0(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

/* fn_1_1D7E0 (m784 twin fn_1_10390) */
#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_1FA88(m); \
    fn_1_1FA84(&m->root); \
    OpDelete(a);
#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_1D63C(m); \
    fn_1_1D634(m); \
    OpDelete(b);
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1D7E0(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1D7E0(m, (c)->right); \
    } \
    fn_1_1D63C(m); \
    fn_1_1FAC0(m, &(c)->pair); \
    fn_1_1FA98(fn_1_1D634(m), (c), 1);
void fn_1_1D7E0(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1D7E0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D7E0(m, (c)->right);      }      fn_1_1FAC0(fn_1_1D63C(m), &(c)->pair);      fn_1_1FA98(fn_1_1D634((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1D7E0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D7E0(m, (c)->right);      }      fn_1_1FAC0(fn_1_1D63C(m), &(c)->pair);      fn_1_1FA98(fn_1_1D634((SPRCACHE *)m), (c), 1);      }      fn_1_1D63C(m);      fn_1_1D634((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1D7E0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D7E0(m, (c)->right);      }      fn_1_1FAC0(fn_1_1D63C(m), &(c)->pair);      fn_1_1FA98(fn_1_1D634((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1D7E0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D7E0(m, (c)->right);      }      fn_1_1FAC0(fn_1_1D63C(m), &(c)->pair);      fn_1_1FA98(fn_1_1D634((SPRCACHE *)m), (c), 1);      }      fn_1_1D63C(m);      fn_1_1D634((SPRCACHE *)m);      OpDelete(b);      }      fn_1_1FA88(m);      fn_1_1FA84(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1D7E0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D7E0(m, (c)->right);      }      fn_1_1FAC0(fn_1_1D63C(m), &(c)->pair);      fn_1_1FA98(fn_1_1D634((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1D7E0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D7E0(m, (c)->right);      }      fn_1_1FAC0(fn_1_1D63C(m), &(c)->pair);      fn_1_1FA98(fn_1_1D634((SPRCACHE *)m), (c), 1);      }      fn_1_1D63C(m);      fn_1_1D634((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1D7E0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D7E0(m, (c)->right);      }      fn_1_1FAC0(fn_1_1D63C(m), &(c)->pair);      fn_1_1FA98(fn_1_1D634((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1D7E0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D7E0(m, (c)->right);      }      fn_1_1FAC0(fn_1_1D63C(m), &(c)->pair);      fn_1_1FA98(fn_1_1D634((SPRCACHE *)m), (c), 1);      }      fn_1_1D63C(m);      fn_1_1D634((SPRCACHE *)m);      OpDelete(b);      }      fn_1_1FA88(m);      fn_1_1FA84(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

/* fn_1_1DC40 (m784 twin fn_1_17DA4) */
#undef SPR_ERASE1
#undef SPR_ERASE2
#undef SPR_ERASE3
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1DC40 {
extern "C" const bool lbl_1_data_1DD0;
extern "C" const bool lbl_1_data_1DD1;
extern "C" __ptr_set::node *fn_1_1E0E8(__ptr_set *self, __ptr_set::node *parent, bool left, bool first, const u32 &value);
extern "C" pair<__iterator, bool> fn_1_1DC40(__ptr_set *self, const u32 &value)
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
        p = fn_1_1E0E8(self, static_cast<__ptr_set::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1DD0);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1DD1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_1DD7C (m784 twin fn_1_17EE0) */
#pragma dont_inline on
#pragma dont_inline reset
#pragma cplusplus on
namespace std {
namespace __fn_1_1DD7C {
extern "C" __ptr_set::node *fn_1_1E234(__ptr_set *self, const __ptr_set::node *p);
extern "C" __ptr_set *fn_1_1DD7C(__ptr_set *self, const __ptr_set &other)
{
    self->allocation_count.second_ = other.allocation_count.second_;
    self->node_root.second_ = other.node_root.second_;
    self->ordering_first.second_ = other.ordering_first.second_;
    if (other.root() != 0) {
        self->root() = fn_1_1E234(self, other.root());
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
/* fn_1_1DE80 (m784 twin fn_1_17FE4) */
void fn_1_1DE80(FNSET *s, u8 *a, u8 *b)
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

/* fn_1_1DEC0 (m784 twin fn_1_18024) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1DEC0 {
extern "C" __iterator fn_1_1DEC0(__ptr_set *self, const u32 &key)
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

/* fn_1_1DFA8 (m784 twin fn_1_1810C) */
#pragma dont_inline on
#pragma dont_inline reset
#pragma cplusplus on
namespace std {
namespace __fn_1_1DFA8 {
extern "C" char lbl_1_data_1DE9[];
extern "C" void fn_1_16978(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_1E03[];
struct __event_pair {
    s32 first;
    __ptr_set second;
};
extern "C" void fn_1_1FB18(void *self, __event_pair *storage, const __event_pair &value);
typedef __tree<__event_pair, __map_compare<s32, __event_pair >, lbl_1_data_1DE9> __map_lbl_1_data_1DE9;
extern "C" __map_lbl_1_data_1DE9::node *fn_1_1DFA8(__map_lbl_1_data_1DE9 *self, __map_lbl_1_data_1DE9::node *parent, bool left, bool first, const __event_pair &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_1E03);
    }
    __map_lbl_1_data_1DE9::node *added = self->node_alloc().allocate(1);
    fn_1_1FB18(&self->alloc(), &added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_16978(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


/* fn_1_1E0E8 (m784 twin fn_1_1824C) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1E0E8 {
extern "C" char lbl_1_data_1DE9[];
extern "C" void fn_1_16978(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_1E03[];
typedef __tree<u32, less<u32>, lbl_1_data_1DE9> __set_lbl_1_data_1DE9;
extern "C" __set_lbl_1_data_1DE9::node *fn_1_1E0E8(__set_lbl_1_data_1DE9 *self, __set_lbl_1_data_1DE9::node *parent, bool left, bool first, const u32 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_1E03);
    }
    __set_lbl_1_data_1DE9::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_16978(added, self->root());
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

/* fn_1_1E234 (m784 twin fn_1_18398) */
#define FN_COPY2(p, s, par, fld, ca, cb) \
    { \
        FNNODE *tmp = OpNew(0x10); \
        if (tmp == 0) { \
            fn_1_20CBC(lbl_1_data_1DE9); \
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
        M784FUNCTOR **kp = &p->key; \
        fn_1_1D63C(dst); \
        kp = fn_1_20CB4(4, kp); \
        if (kp != 0) { \
            *kp = (s)->key; \
        } \
    } \
    { \
        u8 red = fn_1_1E97C(s); \
        fn_1_1E924(&p->parent, red != 0); \
    } \
    { \
        FNNODE *t = p; \
        u32 *q; \
        par->fld = t; \
        q = &par->fld->parent; \
        *q = (u32)par | (*q & 1); \
    }
#define FN_COPY3(c, s, par, fld) \
    c = fn_1_1FC28(fn_1_1D634(dst), 1, 0); \
    c->right = c->left = 0; \
    if ((s)->left != 0) { \
        c->left = fn_1_1E234(dst, (s)->left); \
        fn_1_1E9AC(&c->left->parent, (u32)c); \
    } \
    if ((s)->right != 0) { \
        c->right = fn_1_1E234(dst, (s)->right); \
        fn_1_1E9AC(&c->right->parent, (u32)c); \
    } \
    fn_1_1FBF4(fn_1_1D63C(dst), (s32 *)&c->key, (s32 *)&(s)->key); \
    fn_1_1E950(c, fn_1_1E97C(s)); \
    { \
        FNNODE *t = c; \
        u32 *q; \
        par->fld = t; \
        q = &par->fld->parent; \
        *q = (u32)par | (*q & 1); \
    }
typedef struct M735Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M735PTMF;
typedef struct M735Bound_s {
    /* 0x0 */ M735PTMF mfn;
    /* 0xC */ void *obj;
} M735BOUND;
typedef struct M735Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M735BOUND bound;
} M735FUNCTOR;
FNNODE *fn_1_1E234(FNSET *dst, FNNODE *src)
{
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M735FUNCTOR **volatile vb0;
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
    M735FUNCTOR **volatile v80;
    M735FUNCTOR **volatile v7c;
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
    M735FUNCTOR **volatile v50;
    M735FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M735FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M735FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M735FUNCTOR **volatile v10;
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
        fprintf(&__files[2], lbl_1_data_1DE9);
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
            fn_1_20CBC(lbl_1_data_1DE9);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_1FC28(fn_1_1D634(dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_1E234(dst, ls1->left);
                fn_1_1E9AC(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_1E234(dst, ls1->right);
                fn_1_1E9AC(&c3a->right->parent, (u32)c3a);
            }
            fn_1_1FBF4(fn_1_1D63C(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_1E950(c3a, fn_1_1E97C(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_1FC28(fn_1_1D634(dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_1E234(dst, ls2->left);
                fn_1_1E9AC(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_1E234(dst, ls2->right);
                fn_1_1E9AC(&c3b->right->parent, (u32)c3b);
            }
            fn_1_1FBF4(fn_1_1D63C(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_1E950(c3b, fn_1_1E97C(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_1D63C(dst);
        if ((v80 = fn_1_20CB4(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M735FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_1E97C(s2a);
        v2c = v78 = p2a;
        fn_1_1E924(&v78->parent, v0b != 0);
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
            fn_1_20CBC(lbl_1_data_1DE9);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_1FC28(fn_1_1D634(dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_1E234(dst, ls3->left);
                fn_1_1E9AC(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_1E234(dst, ls3->right);
                fn_1_1E9AC(&c3c->right->parent, (u32)c3c);
            }
            fn_1_1FBF4(fn_1_1D63C(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_1E950(c3c, fn_1_1E97C(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_1FC28(fn_1_1D634(dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_1E234(dst, ls4->left);
                fn_1_1E9AC(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_1E234(dst, ls4->right);
                fn_1_1E9AC(&c3d->right->parent, (u32)c3d);
            }
            fn_1_1FBF4(fn_1_1D63C(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_1E950(c3d, fn_1_1E97C(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_1D63C(dst);
        if ((v50 = fn_1_20CB4(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M735FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_1E97C(s2b);
        v14 = v48 = p2b;
        fn_1_1E924(&v48->parent, v0a != 0);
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

/* fn_1_1E924 (m784 twin fn_1_18A88) */
#undef FN_COPY2
#undef FN_COPY3
void fn_1_1E924(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}

/* fn_1_1E950 (m784 twin fn_1_18AB4) */
void fn_1_1E950(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}

/* fn_1_1E97C (m784 twin fn_1_18AE0) */
u8 fn_1_1E97C(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}

/* fn_1_1E9AC (m784 twin fn_1_18B10) */
void fn_1_1E9AC(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}

/* fn_1_1E9C0 (m784 twin fn_1_18B24) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1E9C0 {
extern "C" void fn_1_1EAFC(__node_base *removed, __node_base *root);
extern "C" void fn_1_1E9C0(__ptr_set *self, __iterator p)
{
    __ptr_set::node *victim = static_cast<__ptr_set::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__ptr_set::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_1EAFC(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on

/* fn_1_1EAFC (m784 twin fn_1_18C60) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1EAFC {
extern "C" void fn_1_1EAFC(__node_base *removed, __node_base *root)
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

/* fn_1_1F8DC (m784 twin fn_1_19A40) */
EVPAIR *fn_1_1F8DC(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_1DD7C(dst, set);
    return self;
}

/* fn_1_1F934 (m784 twin fn_1_FAD0) */
#pragma dont_inline off
SPRCACHE *fn_1_1F934(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1D7E0(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* fn_1_1F9B8 (m784 twin GameShell_Release) */
#pragma dont_inline reset
GAMESHELL *fn_1_1F9B8(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_1C = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_1FA14 (m784 twin fn_1_19B78) */
#pragma dont_inline on
void *fn_1_1FA14(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_1DC0;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_1FA6C (m784 twin fn_1_19BD0) */
f32 fn_1_1FA6C(f32 x)
{
    return lbl_1_rodata_F38 * x;
}

/* fn_1_1FA84 (m784 twin fn_1_1290) */
#pragma dont_inline reset
void *fn_1_1FA84(a) void *a;
{
    return a;
}

/* fn_1_1FA88 (m784 twin fn_1_1290) */
void *fn_1_1FA88(a) void *a;
{
    return a;
}

/* fn_1_1FA8C (m784 twin fn_1_1290) */
void *fn_1_1FA8C(a) void *a;
{
    return a;
}

/* fn_1_1FA90 (m784 twin fn_1_1290) */
void *fn_1_1FA90(a) void *a;
{
    return a;
}

/* fn_1_1FA94 (m784 twin fn_1_1290) */
void *fn_1_1FA94(a) void *a;
{
    return a;
}

/* fn_1_1FA98 (m784 twin fn_1_10FD8) */
#pragma dont_inline on
void fn_1_1FA98(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* fn_1_1FAC0 (m784 twin fn_1_1290) */
#pragma dont_inline reset
void *fn_1_1FAC0(a) void *a;
{
    return a;
}

/* fn_1_1FAC4 (m784 twin fn_1_10FD8) */
#pragma dont_inline on
void fn_1_1FAC4(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* fn_1_1FAEC (m784 twin fn_1_19C50) */
void fn_1_1FAEC(void *alloc, void *elem)
{
    fn_1_1BB58(elem, -1);
}

/* fn_1_1FB18 (m784 twin fn_1_19C7C) */
void fn_1_1FB18(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_1FB6C(p, srcv);
    }
}

/* fn_1_1FB6C (m784 twin fn_1_19CD0) */
EVPAIR *fn_1_1FB6C(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_1FBB8(&dst->set, &src->set);
    return dst;
}

/* fn_1_1FBB8 (m784 twin fn_1_19D1C) */
FNSET *fn_1_1FBB8(FNSET *dst, FNSET *src)
{
    fn_1_1DD7C(dst, src);
    return dst;
}

/* fn_1_1FBF4 (m784 twin fn_1_19D58) */
void fn_1_1FBF4(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}

/* fn_1_1FC28 (m784 twin fn_1_19D8C) */
void *fn_1_1FC28(void *alloc, u32 n, void *hint)
{
    void *p = OpNew(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_1DE9);
        fn_800F6464();
    }
    return p;
}

/* fn_1_1FC8C (m784 twin fn_1_15630) */
M784VEC *fn_1_1FC8C(M784VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_1FD18(v);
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

/* fn_1_1FD18 (m784 twin fn_1_19E7C) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1FD18 {
extern "C" void fn_1_1FD18(__vector<__words<4> > *self)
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


/* fn_1_1FD74 (m784 twin fn_1_19ED8) */
#pragma dont_inline on
#pragma dont_inline reset
#pragma cplusplus on
namespace std {
namespace __fn_1_1FD74 {
extern "C" char lbl_1_data_1DD4[];
extern "C" char lbl_1_data_1DE9[];
extern "C" void fn_1_1FD74(__vector<EventEntry, lbl_1_data_1DE9> *self, const EventEntry *first, const EventEntry *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (self->size_ > self->max_size()) {
        __msl_error(lbl_1_data_1DD4);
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


/* fn_1_1FEF4 (m784 twin fn_1_1A058) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1FEF4 {
extern "C" char lbl_1_data_1DE9[];
extern "C" char lbl_1_data_1E1E[];
extern "C" void fn_1_1FEF4(__vector<EventEntry, lbl_1_data_1DE9> *self, EventEntry *position, u32 count, const EventEntry &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_1E1E);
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
            __vector<EventEntry, lbl_1_data_1DE9> temporary(self->allocator_ref());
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

/* fn_1_205F8 (m784 twin fn_1_1A75C) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_205F8 {
struct __queue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_2091C(EventEntry *first, EventEntry *last, less<EventEntry> compare);
extern "C" void fn_1_205F8(__queue *self)
{
    fn_1_2091C(self->c.begin(), self->c.end(), self->comp);
    self->c.pop_back();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

#pragma dont_inline reset
/* fn_1_2067C (m784 twin fn_1_1A7E0) */
void fn_1_2067C(M735VEC *q, M735QENT *ent)
{
    u8 c;
    M735QENT *end;
    u8 *pc;
    M735QENT *end2;
    M735QENT *first;
    M735QENT **pd1;
    M735QENT **pd2;
    M735QENT **pd3;

    pd1 = (M735QENT **)&q->data;
    end = *pd1 + q->count;
    fn_1_1FEF4((M784VEC *)((M735PQ *)q), (M784QENT *)((M735QENT *)end), 1, (M784QENT *)((M735QENT *)ent));
    c = ((M735PQ *)q)->cmp;
    pc = &c;
    pd2 = (M735QENT **)&q->data;
    end2 = *pd2 + q->count;
    pd3 = (M735QENT **)&q->data;
    first = *pd3;
    fn_1_207F4((M784QENT *)first, (M784QENT *)end2, pc);
}

/* fn_1_20710 (m784 twin fn_1_1A874) */
void * fn_1_20710(M784PQ *v, u8 *volatile cmp, M784PQ *src)
{
    M784PQ *self2;
    M784QENT **pd;
    M784QENT **pd2;
    M784QENT **pd3;
    M784QENT **pd4;
    M784PQ *self;
    M784PQ *srcp;
    u8 *pc1;
    M784QENT *last;
    M784QENT *first;
    u8 *pc2;
    M784QENT *mlast;
    M784QENT *mfirst;
    M784PQ *volatile src2;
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
    fn_1_1FD74((M784VEC *)self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = &v->data;
    mlast = *pd3 + v->count;
    pd4 = &v->data;
    mfirst = *pd4;
    fn_1_20A40(mfirst, mlast, pc2);
    return v;
}

/* fn_1_207F4 (m784 twin fn_1_1A958) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_207F4 {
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
extern "C" void fn_1_207F4(HeapEntry *first, HeapEntry *last, heap_less<HeapEntry> compare)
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


/* fn_1_2091C (m784 twin fn_1_1AA80) */
void fn_1_2091C(M784QENT *first, M784QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    M784QENT t2;
    M784QENT t1;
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
            fn_1_20BC8(first, n, 0, &t2, pc);
        }
    }
}

/* fn_1_20A40 (m784 twin fn_1_1ABA4) */
/* Sift-down call with the comparator copy. */
static inline void M735HeapAdjust(M784QENT *first, s32 len, s32 hole, M784QENT *val, u8 cmp)
{
    u8 *pc = &cmp;

    fn_1_20BC8(first, len, hole, val, pc);
}

void fn_1_20A40(M784QENT *first, M784QENT *last, u8 *cmp)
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
                M735HeapAdjust(first, n, child, &tmp, *cmp);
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

/* fn_1_20BC8 (m784 twin fn_1_1AD2C) */
#pragma dont_inline on
#pragma dont_inline reset
#pragma cplusplus on
namespace std {
namespace __fn_1_20BC8 {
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
extern "C" void fn_1_20BC8(HeapEntry *first, s32 length, s32 hole, const HeapEntry &value, heap_less<HeapEntry> compare)
{
    HeapEntry *position = first + hole;
    s32 child = 2 * (hole + 1);
    while (child <= length) {
        HeapEntry *candidate = first + child;
        if (child == length || compare(*candidate, *(candidate - 1))) {
            --child;
            --candidate;
        }
        if (!compare(value, *candidate)) {
            break;
        }
        *position = *candidate;
        position = candidate;
        ++child;
        child *= 2;
    }
    *position = value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


#pragma dont_inline reset
/* fn_1_20CB4 (m784 twin fn_1_1AE18) */
void *fn_1_20CB4(s32 size, void *p)
{
    return p;
}

/* fn_1_20CBC (m784 twin fn_1_1AE20) */
void fn_1_20CBC(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}

/* fn_1_20CF8 (m784 twin fn_1_1AE5C) */
void *fn_1_20CF8(void *obj, s32 type)
{
#define o ((M784OBJ *)obj)
    LNODE *self;
    M784REG *reg;
    M784REG *reg2;

    self = (LNODE *)o;
    fn_1_252C0(self);
    o->vtbl = lbl_1_data_1E40;
    o->type = type;
    reg = lbl_1_bss_18;
    reg2 = reg;
    fn_1_2117C(reg2, o);
    return obj;
#undef o
}

/* fn_1_20D7C (m784 twin fn_1_13208) */
#pragma dont_inline off
void *fn_1_20D7C(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_252CC(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* fn_1_20DD4 (m784 twin fn_1_1AF38) */
#pragma dont_inline on
void *fn_1_20DD4(void *obj, s16 del)
{
    if (obj != 0) {
        ((M784OBJ *)obj)->vtbl = (void **)lbl_1_data_1E40;
        if (obj != 0) {
            fn_1_252CC((LNODE *)obj, 0);
        }
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

/* fn_1_20E40 (m784 twin fn_1_1AFA4) */
void *fn_1_20E40(void *obj)
{
#define reg ((M784REG *)obj)
    u8 c1[2];
    u8 c2[2];
    u8 c3[2];
    M784REG *self;
    REGMAP *m2;
    REGMAP *m3;

    lbl_1_bss_18 = reg;
    self = reg;
    fn_1_22634((SPRCACHE *)&self->types, (u8 *)&c1[0], (u8 *)&c1[1]);
    m2 = &reg->pre;
    fn_1_22C34((SPRCACHE *)m2, (u8 *)&c2[0], (u8 *)&c2[1]);
    m3 = &reg->post;
    fn_1_22C34((SPRCACHE *)m3, (u8 *)&c3[0], (u8 *)&c3[1]);
    return obj;
#undef reg
}

/* fn_1_20ECC (m784 twin fn_1_FAD0) */
#pragma dont_inline off
SPRCACHE *fn_1_20ECC(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_22674(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* fn_1_20F50 (m784 twin fn_1_1B0B4) */
#pragma dont_inline on
#pragma dont_inline reset
#pragma cplusplus on
namespace std {
namespace __fn_1_20F50 {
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
extern "C" void fn_1_1CDB4(const __node_base *&position);
extern "C" void fn_1_252CC(Node *self, s16 mode);
extern "C" void fn_1_22674(__hook_map *self, void *node);
extern "C" void fn_1_22074(__group_map *self, void *node);
extern "C" GameObjectManager *fn_1_20F50(GameObjectManager *self, s16 mode)
{
    if (self) {
        __iterator position = self->groups.begin();
        __iterator finish = self->groups.end();
        for (; !(position == finish); fn_1_1CDB4(position.position)) {
            GameObjectGroup *group = __group_of(position).second;
            while (!group->empty()) {
                delete group->back();
            }
            GameObjectGroup *old = __group_of(position).second;
            if (old) {
                fn_1_252CC(old, 0);
                STD_DELETE(old);
            }
        }
        if (&self->postUpdate) {
            if (&self->postUpdate) {
                if (self->postUpdate.root()) {
                    fn_1_22674(&self->postUpdate, self->postUpdate.root());
                }
            }
        }
        if (&self->preUpdate) {
            if (&self->preUpdate) {
                if (self->preUpdate.root()) {
                    fn_1_22674(&self->preUpdate, self->preUpdate.root());
                }
            }
        }
        if (&self->groups) {
            if (&self->groups) {
                if (self->groups.entries.root()) {
                    fn_1_22074(&self->groups.entries, self->groups.entries.root());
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


#pragma dont_inline reset
/* fn_1_2117C (m784 twin fn_1_1B2E0) */
void fn_1_2117C(M782REG *reg, M782OBJ *obj)
{
    LNODE *nl;
    REGINS *pr;
    LNODE *s;
    TREEPAIR *pp;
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
    (SPRNODE_781 *)fn_1_21BF0((SPRNODE * *)((SPRNODE_781 **)&tmp), (SPRCACHE *)((SPRCACHE_781 *)&reg->objs), (s32 *)&k);
    it = tmp;
    e0 = (REGNODE *)&reg->objs.root;
    e1 = e0;
    end = e1;
    if (it == end) {
        s32 volatile k2;
        LNODE *volatile nl2;
        REGINS res;
        TREEPAIR pair;

        nl = OpNew(8);
        if (nl != 0) {
            s = nl;
            fn_1_252C0(s);
            s2 = s;
            nl = s2;
        }
        nl2 = nl;
        k2t = obj->key;
        k2 = k2t;
        pair.key = k2;
        pair.val = nl2;
        (REGINS *)fn_1_224E0((EVINS *)((REGINS *)&res), (EVMAP *)((REGMAP *)&reg->objs), (EVPAIR *)((TREEPAIR *)&pair));
        pr = &res;
        it = pr->it;
    }
    pp = &it->pair;
    list = pp->val;
    (void)obj; // MATCH HACK
    fn_1_25384((LNODE *)obj, list);
}

/* fn_1_21264 (m784 twin fn_1_1B3C8) */
#pragma cplusplus on
class M735ObjV {
public:
    void *link[2];
    virtual ~M735ObjV() = 0;
    virtual void update() = 0;
};
#pragma cplusplus reset

#pragma dont_inline off

#pragma cplusplus on
extern "C" void fn_1_21264(void *obj)
{
    ((M735ObjV *)obj)->update();
}
#pragma cplusplus off

#pragma dont_inline on

/* fn_1_21298 (m784 twin fn_1_1B3FC) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_21298 {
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
extern "C" __iterator fn_1_21F68(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_21CFC(__hook_map *self, const s32 &key);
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
    __const_iterator find(const s32 &key) const { return fn_1_21F68(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_21CFC(this, key).second; }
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
extern "C" s32 fn_1_21850(s32 category);
extern "C" void fn_1_21264(GameObject *object);
extern "C" void fn_1_230DC(GameObjectGroup *group, void (*callback)(GameObject *));
extern "C" void fn_1_21298(GameObjectManager *self, const __group_entry &entry)
{
    s32 category = entry.first;
    if (fn_1_21850(category) == 0) {
        return;
    }
    if (self->preUpdate.count(category) != 0) {
        self->preUpdate[category]();
    }
    fn_1_230DC(entry.second, fn_1_21264);
    if (self->postUpdate.count(category) != 0) {
        self->postUpdate[category]();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

/* EngineUpdateB (m784 twin EngineUpdateB) */
#pragma cplusplus on
extern "C" void EngineUpdateB(void)
{
    /* stack objects, highest slot first: for_each(types.begin(), types.end(), bind(&Registry::update, reg)) with
       every functor and iterator copy in memory */
    M784BOUND ret;
    M784BOUND bc;
    M784BOUND b;
    M784PTMF m3;
    M784PTMF m1;
    M784PTMF m2;
    REGNODE *i;
    REGNODE *bvar;
    REGNODE *volatile last2;
    REGNODE *last;
    M784REG *volatile t1;
    M784REG *volatile t2;
    M784PTMF *volatile pm3;
    M784BOUND *volatile pb1;
    M784BOUND *volatile pb2;
    REGNODE *volatile e1;
    REGNODE **volatile pl;
    REGNODE **volatile pbv;
    REGPAIR *volatile kp;
    M784REG *reg;
    M784BOUND *rb1;
    M784BOUND *rb3;
    REGNODE **rl1;
    REGNODE **rl2;
    REGNODE **pd;
    REGNODE **rv1;
    REGNODE **rv2;
    M784REG *rg2;
    M784REG *rg3;
    REGPAIR *kr;
    M784REG *rg1;
    void *o;
    REGNODE *e;
    REGNODE *b0;

    t1 = lbl_1_bss_18;
    t2 = t1;
    reg = t2;
    m1 = *(M784PTMF *)&lbl_1_data_1E50;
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
        (((M735PtmfObj *)o)->*(*(M735PTMFN *)&bc.mfn))(kr);
        fn_1_1CDB4(&i);
    }
    ret.mfn = bc.mfn;
    ret.obj = bc.obj;
}
#pragma cplusplus reset

/* fn_1_215B4 (m784 twin fn_1_1B718) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_215B4 {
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
extern "C" __iterator fn_1_21F68(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_21CFC(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_21E24(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_22AE0(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_22AE0(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_21F68(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_21CFC(this, key).second; }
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
extern "C" void fn_1_215B4(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_21E24(&manager->preUpdate, category);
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

/* fn_1_216BC (m784 twin fn_1_1B820) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_216BC {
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
extern "C" __iterator fn_1_21F68(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_21CFC(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_21E24(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_22AE0(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_22AE0(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_21F68(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_21CFC(this, key).second; }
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
extern "C" void fn_1_216BC(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_21E24(&manager->postUpdate, category);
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

/* fn_1_217C4 (m784 twin fn_1_1B928) */
LNODE *fn_1_217C4(s32 key)
{
    REGNODE *volatile it;
    REGNODE *found;
    REGNODE *volatile end;
    M784REG *reg;
    REGPAIR *pp;
    REGNODE *e2;
    M784REG *tmp = lbl_1_bss_18;
    M784REG *tmp2 = tmp;
    REGNODE *e1;

    reg = tmp2;
    fn_1_21BF0((SPRNODE **)&found, (SPRCACHE *)&reg->types, (s32 *)&key);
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

/* fn_1_21850 (m784 twin fn_1_1B9B4) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_21850 {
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
extern "C" __iterator fn_1_21BF0(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_21BF0(&entries, key); }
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
extern "C" s32 fn_1_21850(s32 category)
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

/* fn_1_21944 (m784 twin fn_1_1BAA8) */
void fn_1_21944(s32 key, M784INTVEC *out)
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
    M784REG *tmp3;
    LNODE *q2;
    REGPAIR *pp;
    s32 **pd;
    LNODE *hd2;
    M784REG *reg;
    M784REG *r23;
    REGNODE *e2;
    M784REG *tmp;
    M784REG *tmp2;
    REGNODE *e1;

    out->count = 0;
    keyc = key;
    tmp = lbl_1_bss_18;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_21BF0((SPRNODE * *)(&found), (SPRCACHE *)(&reg->types), &keyc);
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

/* fn_1_21A74 (m784 twin fn_1_100E0) */
#pragma dont_inline off
SPRCACHE *fn_1_21A74(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_22674(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* fn_1_21AF0 (m784 twin fn_1_FAD0) */
SPRCACHE *fn_1_21AF0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_22074(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* fn_1_21B74 (m784 twin fn_1_100E0) */
SPRCACHE *fn_1_21B74(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_22074(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* fn_1_21BF0 (m784 twin fn_1_10284) */
#pragma cplusplus on
namespace std {
namespace __fn_1_21BF0 {
extern "C" __iterator fn_1_21BF0(__int_map *self, const s32 &key)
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

/* fn_1_21CFC (m784 twin fn_1_1015C) */
#pragma cplusplus on
namespace std {
namespace __fn_1_21CFC {
extern "C" __int_map::node *fn_1_22DDC(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_21CFC(__int_map *self, const s32 &key)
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
        return fn_1_22DDC(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_21E24 (m784 twin fn_1_1BF88) */
typedef struct M751RegIter_s {
    /* 0x0 */ REGNODE *n;
} REGITER;

u8 fn_1_21E24(REGMAP *m, s32 *key)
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
    fn_1_22F44(m, &pit->n);
    return 1;
}

/* fn_1_21F68 (m784 twin fn_1_10284) */
#pragma cplusplus on
namespace std {
namespace __fn_1_21F68 {
extern "C" __iterator fn_1_21F68(__int_map *self, const s32 &key)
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

/* fn_1_22074 (m784 twin fn_1_10390) */
#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_23228(m); \
    fn_1_23224(&m->root); \
    OpDelete(a);
#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_224DC(m); \
    fn_1_224D4(m); \
    OpDelete(b);
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_22074(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_22074(m, (c)->right); \
    } \
    fn_1_224DC(m); \
    fn_1_2325C(m, &(c)->pair); \
    fn_1_23234(fn_1_224D4(m), (c), 1);
#pragma dont_inline on
void fn_1_22074(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_22074(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_22074(m, (c)->right);      }      fn_1_2325C(fn_1_224DC(m), &(c)->pair);      fn_1_23234(fn_1_224D4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_22074(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_22074(m, (c)->right);      }      fn_1_2325C(fn_1_224DC(m), &(c)->pair);      fn_1_23234(fn_1_224D4((SPRCACHE *)m), (c), 1);      }      fn_1_224DC(m);      fn_1_224D4((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_22074(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_22074(m, (c)->right);      }      fn_1_2325C(fn_1_224DC(m), &(c)->pair);      fn_1_23234(fn_1_224D4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_22074(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_22074(m, (c)->right);      }      fn_1_2325C(fn_1_224DC(m), &(c)->pair);      fn_1_23234(fn_1_224D4((SPRCACHE *)m), (c), 1);      }      fn_1_224DC(m);      fn_1_224D4((SPRCACHE *)m);      OpDelete(b);      }      fn_1_23228(m);      fn_1_23224(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_22074(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_22074(m, (c)->right);      }      fn_1_2325C(fn_1_224DC(m), &(c)->pair);      fn_1_23234(fn_1_224D4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_22074(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_22074(m, (c)->right);      }      fn_1_2325C(fn_1_224DC(m), &(c)->pair);      fn_1_23234(fn_1_224D4((SPRCACHE *)m), (c), 1);      }      fn_1_224DC(m);      fn_1_224D4((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_22074(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_22074(m, (c)->right);      }      fn_1_2325C(fn_1_224DC(m), &(c)->pair);      fn_1_23234(fn_1_224D4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_22074(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_22074(m, (c)->right);      }      fn_1_2325C(fn_1_224DC(m), &(c)->pair);      fn_1_23234(fn_1_224D4((SPRCACHE *)m), (c), 1);      }      fn_1_224DC(m);      fn_1_224D4((SPRCACHE *)m);      OpDelete(b);      }      fn_1_23228(m);      fn_1_23224(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

/* fn_1_224D4 (m784 twin fn_1_107F0) */
#undef SPR_ERASE1
#undef SPR_ERASE2
#undef SPR_ERASE3
void *fn_1_224D4(SPRCACHE *m)
{
    return &m->root;
}

/* fn_1_224DC (m784 twin fn_1_1290) */
#pragma dont_inline reset
void *fn_1_224DC(a) void *a;
{
    return a;
}

/* fn_1_224E0 (m784 twin fn_1_177B0) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_224E0 {
extern "C" const bool lbl_1_data_1E5E;
extern "C" const bool lbl_1_data_1E5F;
extern "C" __int_map::node *fn_1_22C74(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_224E0(__int_map *self, const __int_pair &value)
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
        p = fn_1_22C74(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1E5E);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1E5F);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_22634 (m784 twin fn_1_107FC) */
#pragma dont_inline on
void fn_1_22634(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

/* fn_1_22674 (m784 twin fn_1_10390) */
#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_23230(m); \
    fn_1_2322C(&m->root); \
    OpDelete(a);
#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_22ADC(m); \
    fn_1_22AD4(m); \
    OpDelete(b);
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_22674(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_22674(m, (c)->right); \
    } \
    fn_1_22ADC(m); \
    fn_1_23288(m, &(c)->pair); \
    fn_1_23260(fn_1_22AD4(m), (c), 1);
void fn_1_22674(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_22674(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_22674(m, (c)->right);      }      fn_1_23288(fn_1_22ADC(m), &(c)->pair);      fn_1_23260(fn_1_22AD4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_22674(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_22674(m, (c)->right);      }      fn_1_23288(fn_1_22ADC(m), &(c)->pair);      fn_1_23260(fn_1_22AD4((SPRCACHE *)m), (c), 1);      }      fn_1_22ADC(m);      fn_1_22AD4((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_22674(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_22674(m, (c)->right);      }      fn_1_23288(fn_1_22ADC(m), &(c)->pair);      fn_1_23260(fn_1_22AD4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_22674(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_22674(m, (c)->right);      }      fn_1_23288(fn_1_22ADC(m), &(c)->pair);      fn_1_23260(fn_1_22AD4((SPRCACHE *)m), (c), 1);      }      fn_1_22ADC(m);      fn_1_22AD4((SPRCACHE *)m);      OpDelete(b);      }      fn_1_23230(m);      fn_1_2322C(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_22674(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_22674(m, (c)->right);      }      fn_1_23288(fn_1_22ADC(m), &(c)->pair);      fn_1_23260(fn_1_22AD4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_22674(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_22674(m, (c)->right);      }      fn_1_23288(fn_1_22ADC(m), &(c)->pair);      fn_1_23260(fn_1_22AD4((SPRCACHE *)m), (c), 1);      }      fn_1_22ADC(m);      fn_1_22AD4((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_22674(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_22674(m, (c)->right);      }      fn_1_23288(fn_1_22ADC(m), &(c)->pair);      fn_1_23260(fn_1_22AD4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_22674(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_22674(m, (c)->right);      }      fn_1_23288(fn_1_22ADC(m), &(c)->pair);      fn_1_23260(fn_1_22AD4((SPRCACHE *)m), (c), 1);      }      fn_1_22ADC(m);      fn_1_22AD4((SPRCACHE *)m);      OpDelete(b);      }      fn_1_23230(m);      fn_1_2322C(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

/* fn_1_22AD4 (m784 twin fn_1_107F0) */
#undef SPR_ERASE1
#undef SPR_ERASE2
#undef SPR_ERASE3
void *fn_1_22AD4(SPRCACHE *m)
{
    return &m->root;
}

/* fn_1_22ADC (m784 twin fn_1_1290) */
#pragma dont_inline reset
void *fn_1_22ADC(a) void *a;
{
    return a;
}

/* fn_1_22AE0 (m784 twin fn_1_177B0) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_22AE0 {
extern "C" const bool lbl_1_data_1E5C;
extern "C" const bool lbl_1_data_1E5D;
extern "C" __int_map::node *fn_1_22DDC(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_22AE0(__int_map *self, const __int_pair &value)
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
        p = fn_1_22DDC(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1E5C);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1E5D);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_22C34 (m784 twin fn_1_107FC) */
#pragma dont_inline on
void fn_1_22C34(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

/* fn_1_22C74 (m784 twin fn_1_1083C) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_22C74 {
extern "C" char lbl_1_data_1E7D[];
extern "C" void fn_1_16978(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_1E97[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_1E7D> __map_lbl_1_data_1E7D;
extern "C" __map_lbl_1_data_1E7D::node *fn_1_22C74(__map_lbl_1_data_1E7D *self, __map_lbl_1_data_1E7D::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_1E97);
    }
    __map_lbl_1_data_1E7D::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_16978(added, self->root());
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

/* fn_1_22DDC (m784 twin fn_1_1083C) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_22DDC {
extern "C" char lbl_1_data_1E7D[];
extern "C" void fn_1_16978(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_1E97[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_1E7D> __map_lbl_1_data_1E7D;
extern "C" __map_lbl_1_data_1E7D::node *fn_1_22DDC(__map_lbl_1_data_1E7D *self, __map_lbl_1_data_1E7D::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_1E97);
    }
    __map_lbl_1_data_1E7D::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_16978(added, self->root());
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

/* fn_1_22F44 (m784 twin fn_1_1D0A8) */
#pragma dont_inline reset

#pragma cplusplus on
namespace std {
namespace __fn_1_22F44 {
extern "C" void fn_1_1EAFC(__node_base *removed, __node_base *root);
extern "C" void fn_1_22F44(__int_map *self, __iterator p)
{
    __int_map::node *victim = static_cast<__int_map::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__int_map::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_1EAFC(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_23080 (m784 twin GameShell_Release) */
GAMESHELL *fn_1_23080(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_18 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_230DC (m784 twin fn_1_1D240) */
static u8 LEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
}
void fn_1_230DC(LNODE *list, void (*f)(void *))
{
    if (!LEmpty(list)) {
        LNODE tmp;
        LNODE *t = &tmp;

        fn_1_252C0(t);
        fn_1_253B4(list, &tmp);
        while (!LEmpty(&tmp)) {
            LNODE *a = tmp.next;
            LNODE *b = a;
            LNODE *n = b;

            fn_1_25330(n);
            fn_1_25384(n, list);
            f(n);
        }
        fn_1_252CC(&tmp, 0);
    }
}

/* fn_1_231CC (m784 twin fn_1_13208) */
#pragma dont_inline off
void *fn_1_231CC(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_252CC(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* fn_1_23224 (m784 twin fn_1_1290) */
#pragma dont_inline reset
void *fn_1_23224(a) void *a;
{
    return a;
}

/* fn_1_23228 (m784 twin fn_1_1290) */
void *fn_1_23228(a) void *a;
{
    return a;
}

/* fn_1_2322C (m784 twin fn_1_1290) */
void *fn_1_2322C(a) void *a;
{
    return a;
}

/* fn_1_23230 (m784 twin fn_1_1290) */
void *fn_1_23230(a) void *a;
{
    return a;
}

/* fn_1_23234 (m784 twin fn_1_10FD8) */
#pragma dont_inline on
void fn_1_23234(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* fn_1_2325C (m784 twin fn_1_1290) */
#pragma dont_inline reset
void *fn_1_2325C(a) void *a;
{
    return a;
}

/* fn_1_23260 (m784 twin fn_1_10FD8) */
#pragma dont_inline on
void fn_1_23260(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* fn_1_23288 (m784 twin fn_1_1290) */
#pragma dont_inline reset
void *fn_1_23288(a) void *a;
{
    return a;
}

/* fn_1_2328C (m784 twin fn_1_1D3F0) */
void *fn_1_2328C(M784HOOK *thisP)
{

    fn_1_26CF0((M784MODELREC *)thisP, fn_1_23354);
    thisP->vtbl = lbl_1_data_1EB8;
    fn_1_275F8((M784MODELREC *)thisP, thisP);
    return thisP;
}

/* fn_1_232E0 (m784 twin fn_1_1D444) */
void *fn_1_232E0(M784HOOK *thisP, s16 del)
{

    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_1EB8;
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_27070((M784MODELREC *)thisP, -1);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_23354 (m784 twin fn_1_1D4B8) */
#pragma cplusplus on
namespace std {
namespace __fn_1_23354 {
struct HookOwner {
    u32 word;
    virtual ~HookOwner();
    virtual void draw(f32 (*matrix)[4]);
};
struct HU3D_MODEL {
    u8 pad0[0x120];
    HookOwner *hookData;
};
extern "C" void fn_1_23354(HU3D_MODEL *model, f32 (*matrix)[4])
{
    model->hookData->draw(matrix);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_23398 @ 0x23398 */
void fn_1_23398(void)
{
    void *obj = OpNew(0x10);

    if (obj != 0) {
        obj = fn_1_23AF4(obj);
    }
}

/* fn_1_233DC @ 0x233DC */
void fn_1_233DC(void)
{
    void *p = lbl_1_bss_14C;

    fn_1_23BCC(p, 1);
}

/* fn_1_23418 @ 0x23418 */
/* Registers a camera layer hook: layer `slot`'s render hook becomes fn_1_23700 with a small 2 word record. */
#pragma dont_inline off
void fn_1_23418(s32 slot, s32 cam, s32 a, s32 b)
{
    s32 *rec;
    void *holder;

    Hu3DCameraLayerHookSet((s16)(1 << slot), (s16)cam, fn_1_23700);
    rec = OpNew(8);
    rec[0] = a;
    rec[1] = b;
    holder = M735LayerHolderGet();
    fn_1_234B4((SPRCACHE *)holder, slot, cam, rec);
}
#pragma dont_inline reset

/* fn_1_23670 @ 0x23670 */
/* List destructor with extra null checks (erase all, delete). */


/* fn_1_234B4 (m722 twin fn_1_208B0) */
/* Registers a layer callback record: holder is map<camera, map<layer, list<record *>>>; creates the missing inner
 * map / list on the way and appends `rec` to the list. */
#pragma dont_inline on
void fn_1_234B4(SPRCACHE *holder, s32 cam, s32 layer, void *rec)
{
    /* Objects that live in memory: the insert results and pairs, the iterators (one word each) and the list
     * constructor's argument copy. */
    EVINS ins;
    SPRPAIR pair;
    EVINS ins2;
    SPRPAIR pair2;
    M735LIT itc;
    M735LIT itc2;
    SPRNODE *it;
    M735LIT e2;
    SPRNODE *it2;
    M735LIT g2;
    M735LIT v;
    M735LIT pos;
    u8 *out;
    SPRCACHE *inner;
    u8 *list;
    SPRCACHE *n;
    u8 *l;
    SPRCACHE *a;
    u8 *a2;
    u8 *lcopy;
    SPRPAIR *p;
    SPRPAIR *p2;
    SPRCACHE *built;
    u8 *built2;
    SPRCACHE *ic2;
    SPRCACHE *i2;
    SPRCACHE *ic3;
    /* These seven have no register left and spill. */
    u8 *e1;
    u8 *g1;
    u8 *f2;
    u8 *e0;
    u8 *g0;
    u8 *f1;
    u8 *ppos;
    u8 c2;
    u8 c1;

    fn_1_2407C(&it, holder, &cam);
    itc.node = (u8 *)it;
    e0 = (u8 *)&holder->root;
    e1 = e0;
    e2.node = e1;
    if (itc.node == e2.node) {
        n = OpNew(0x10);
        if (n != 0) {
            a = n;
            fn_1_24E54(a, &c1, &c2);
            built = a;
            n = built;
        }
        inner = n;
        pair.key = cam;
        pair.val = (ANIMDATA *)inner;
        fn_1_24700(&ins, (EVMAP *)holder, (EVPAIR *)&pair);
    } else {
        p = &((SPRNODE *)itc.node)->pair;
        inner = (SPRCACHE *)p->val;
    }
    i2 = inner;
    fn_1_24188(&it2, i2, &layer);
    itc2.node = (u8 *)it2;
    ic3 = inner;
    g0 = (u8 *)&ic3->root;
    g1 = g0;
    g2.node = g1;
    if (itc2.node == g2.node) {
        l = OpNew(0xC);
        if (l != 0) {
            a2 = l;
            v.node = a2;
            fn_1_23F50(v.node);
            built2 = a2;
            l = built2;
        }
        list = l;
        pair2.key = layer;
        pair2.val = (ANIMDATA *)list;
        ic2 = inner;
        fn_1_24D00(&ins2, (EVMAP *)ic2, (EVPAIR *)&pair2);
    } else {
        p2 = &((SPRNODE *)itc2.node)->pair;
        list = (u8 *)p2->val;
    }
    (void)list; // MATCH HACK
    lcopy = list;
    f1 = lcopy + 4;
    f2 = f1;
    pos.node = f2;
    ppos = (u8 *)&pos;
    fn_1_23DDC((M735LISTNODE **)&out, (M735LIST *)lcopy, (M735LISTNODE **)ppos, (s32 *)&rec);
}
#pragma dont_inline reset
#pragma cplusplus on
namespace std {
namespace __fn_1_23670 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
extern "C" __list_iterator fn_1_23D00(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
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
    void clear() { fn_1_23D00(this, tail().next, end()); }
};
extern "C" __list_iterator fn_1_23D00(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
extern "C" __pointer_list *fn_1_23670(__pointer_list *self, s16 mode)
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


#pragma dont_inline on

/* fn_1_23700 (m722 twin fn_1_20AFC) */
/* Camera layer hook: calls every callback record registered for the current camera and this layer as
 * fn(cameraNo, layer, arg). */
#pragma dont_inline on
/* A registered layer callback (the 2 word record fn_1_23418 allocates). */
typedef struct M735LayerHook_s {
    /* 0x0 */ void (*fn)(s16 cameraNo, s16 layer, s32 arg);
    /* 0x4 */ s32 arg;
} M735LAYERHOOK;
void fn_1_23700(s16 layer)
{
    /* Objects in memory: the iterators (one word each), the two find results and the two keys. */
    M735LIT itc;
    M735LIT itc2;
    M735LIT cur;
    M735LIT end;
    SPRNODE *it;
    s32 cam;
    M735LIT e2;
    SPRNODE *it2;
    s32 key;
    M735LIT g2;
    M735LIT bt2;
    M735LIT et2;
    M735LIT bt1;
    M735LIT et1;
    M735LAYERHOOK *r;
    SPRCACHE *holder;
    SPRCACHE *inner;
    u8 *list;
    SPRPAIR *p;
    SPRPAIR *p2;
    M735LINK *h;
    M735LAYERHOOK **pp;
    u8 *e1;
    u8 *g1;
    u8 *b;
    u8 *n1;
    void *t1;
    void *t2;
    u8 *e0;
    u8 *g0;
    u8 *n0;
    u8 *pv;

    t1 = lbl_1_bss_14C;
    t2 = t1;
    holder = (SPRCACHE *)t2;
    cam = Hu3DCameraNo;
    fn_1_2407C(&it, holder, &cam);
    itc.node = (u8 *)it;
    e0 = (u8 *)&holder->root;
    e1 = e0;
    e2.node = e1;
    if (itc.node != e2.node) {
        p = &((SPRNODE *)itc.node)->pair;
        inner = (SPRCACHE *)p->val;
        key = layer;
        fn_1_24188(&it2, inner, &key);
        itc2.node = (u8 *)it2;
        g0 = (u8 *)&inner->root;
        g1 = g0;
        g2.node = g1;
        if (itc2.node != g2.node) {
            p2 = &((SPRNODE *)itc2.node)->pair;
            list = (u8 *)p2->val;
            h = (M735LINK *)(list + 4);
            b = (u8 *)h->next;
            bt1.node = b;
            bt2 = bt1;
            cur = bt2;
            n0 = list + 4;
            n1 = n0;
            et1.node = n1;
            et2 = et1;
            end = et2;
            while (cur.node != end.node) {
                pv = cur.node + 8;
                pp = (M735LAYERHOOK **)pv;
                r = *pp;
                r->fn(Hu3DCameraNo, layer, r->arg);
                cur.node = (u8 *)((M735LINK *)cur.node)->next;
            }
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline on

#pragma dont_inline off
SPRCACHE * fn_1_23BCC(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        fn_1_23870(m);
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_24294(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_14C = NULL;
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}


#pragma dont_inline reset
/* fn_1_23870 (m722 twin fn_1_20C6C) */
/* Clears every layer of the registry. */
void fn_1_23870(u8 *map)
{
    /* The iterators are one word objects in memory. */
    M735LIT it;
    M735LIT end;
    M735LIT bt1;
    M735LIT et1;
    u8 *val;
    u8 **hb;
    SPRPAIR *pk;
    SPRPAIR *pv;
    SPRPAIR *pv2;
    SPRNODE **q;
    SPRNODE **q2;
    u8 *first;
    u8 *e1;
    u8 *e0;
    u8 *q0;
    u8 *q20;

    hb = (u8 **)(map + 0xC);
    first = *hb;
    bt1.node = first;
    it = bt1;
    e0 = map + 4;
    e1 = e0;
    et1.node = e1;
    end = et1;
    while (it.node != end.node) {
        pk = (SPRPAIR *)(it.node + 0xC);
        pv = (SPRPAIR *)(it.node + 0xC);
        fn_1_23954((u8 *)pv->val, 1 << pk->key);
        pv2 = (SPRPAIR *)(it.node + 0xC);
        val = (u8 *)pv2->val;
        if (val != 0) {
            if (val != 0) {
                q0 = val + 4;
                q = (SPRNODE **)q0;
                if (*q != 0) {
                    q20 = val + 4;
                    q2 = (SPRNODE **)q20;
                    fn_1_24894((SPRCACHE *)val, *q2);
                }
            }
            OpDelete(val);
        }
        fn_1_1CDB4((u8 **)&it);
    }
}

/* fn_1_23954 (m722 twin fn_1_20D50) */
/* Clears one camera layer's callback map: frees every value, then resets the layer hook. */
void fn_1_23954(u8 *map, s32 mask)
{
    /* Same shape as fn_1_23870: iterator objects in memory, then the register temps in the target's rank order. */
    M735LIT it;
    M735LIT end;
    M735LIT bt1;
    M735LIT et1;
    M735LIT endp;
    M735LIT firstp;
    u8 *res;
    u8 *val;
    u8 **hb;
    SPRPAIR *pv;
    SPRPAIR *pv2;
    M735LINK *f0;
    SPRPAIR *pk;
    u8 *first;
    u8 *e1;
    u8 *f1;
    u8 *e1b;
    u8 *e0;
    u8 *e0b;
    M735LIT *pe;
    M735LIT *pf;

    hb = (u8 **)(map + 0xC);
    first = *hb;
    bt1.node = first;
    it = bt1;
    e0 = map + 4;
    e1 = e0;
    et1.node = e1;
    end = et1;
    while (it.node != end.node) {
        pv = (SPRPAIR *)(it.node + 0xC);
        fn_1_23A58((u8 *)pv->val);
        pv2 = (SPRPAIR *)(it.node + 0xC);
        val = (u8 *)pv2->val;
        if (val != 0) {
            if (val != 0) {
                if (val != 0) {
                    e0b = val + 4;
                    e1b = e0b;
                    endp.node = e1b;
                    pe = &endp;
                    f0 = (M735LINK *)(val + 4);
                    f1 = (u8 *)f0->next;
                    firstp.node = f1;
                    pf = &firstp;
                    fn_1_23D00((u8 **)&res, val, (u8 **)pf, (u8 **)pe);
                }
            }
            OpDelete(val);
        }
        pk = (SPRPAIR *)(it.node + 0xC);
        Hu3DCameraLayerHookReset((s16)mask, (s16)pk->key);
        fn_1_1CDB4((u8 **)&it);
    }
}

/* fn_1_23A58 (m722 twin fn_1_20E54) */
/* Frees the value of every node of the callback map. */
void fn_1_23A58(u8 *m)
{
    M735LIT it;
    M735LIT end;
    M735LIT bt2;
    M735LIT et2;
    M735LIT bt1;
    M735LIT et1;
    M735LINK *head;
    void **pp;
    u8 *first;
    u8 *h2;
    u8 *head2;
    u8 *pv;

    head = (M735LINK *)(m + 4);
    first = (u8 *)head->next;
    bt1.node = first;
    bt2 = bt1;
    it = bt2;
    head2 = m + 4;
    h2 = head2;
    et1.node = h2;
    et2 = et1;
    end = et2;
    while (it.node != end.node) {
        pv = it.node + 8;
        pp = (void **)pv;
        OpDelete(*pp);
        it.node = *(u8 **)(it.node + 4);
    }
}
#pragma dont_inline reset


/* fn_1_23AF4 @ 0x23AF4 */
/* Constructor of the camera layer holder singleton (bss_14C): registers itself and initialises the two flag bytes. */
u8 *fn_1_23AF4(u8 *thisP)
{
    u8 flags[2];
    u8 *obj;

    lbl_1_bss_14C = (GAMESHELL *)thisP;
    obj = thisP;
    fn_1_24854(obj, &flags[0], &flags[1]);
    return thisP;
}


/* fn_1_23B48 (m784 twin fn_1_FAD0) */
#pragma dont_inline off
SPRCACHE *fn_1_23B48(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_24294(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

void fn_1_23870(u8 *map);


/* fn_1_23C78 @ 0x23C78 */
/* List destructor (erase all with fn_1_23D00, then delete). */
#pragma cplusplus on
namespace std {
namespace __fn_1_23C78 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
extern "C" __list_iterator fn_1_23D00(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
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
    void clear() { fn_1_23D00(this, tail().next, end()); }
};
extern "C" __list_iterator fn_1_23D00(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
extern "C" __pointer_list *fn_1_23C78(__pointer_list *self, s16 mode)
{
    if (self) {
        fn_1_23D00(self, self->tail().next, self->end());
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

/* fn_1_23D00 @ 0x23D00 */
/* List erase of the range [*first, *last): unlinks the nodes, deletes them one by one, decrements the count
 * at +0 of the list and returns the iterator to the end of the range in *out. */
#pragma cplusplus on
namespace std {
namespace __fn_1_23D00 {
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
extern "C" __list_iterator fn_1_23D00(__pointer_list *self, __list_iterator first, __list_iterator last)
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


/* fn_1_23DDC @ 0x23DDC */
/* std::list<s32>::insert(where, element) (MSL, out of line), as fn_1_ECEC. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_ECEC { /* the list templates of fn_1_ECEC */
extern "C" char lbl_1_data_1ECC[];
extern "C" one lbl_1_bss_198;
extern "C" iterator fn_1_23DDC(__list<s32, lbl_1_data_1ECC> *owner, iterator where, const s32 &element)
{
    alloc_ptr<node<s32 >, allocator<node<s32 >, lbl_1_data_1ECC>, one> added(owner->node_alloc().allocate(1), owner->node_alloc(),
                                                                 one(lbl_1_bss_198));
    allocator<s32, lbl_1_data_1ECC>().construct(&added->value, element);
    node<s32 > *new_node = added.release();
    __list<s32, lbl_1_data_1ECC>::insert_nodes(where.position, new_node, new_node);
    ++owner->count();
    return iterator(new_node);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_23F50 @ 0x23F50 */
/* Empty circular list: count 0, sentinel node (+4) pointing at itself. */
void fn_1_23F50(u8 *thisP)
{
    u8 *node;
    u8 *n2;

    *(s32 *)thisP = 0;
    node = thisP + 4;
    n2 = node;
    *(u8 **)(n2 + 4) = n2;
    *(u8 **)n2 = n2;
}

/* fn_1_23F84 (m784 twin fn_1_100E0) */
SPRCACHE *fn_1_23F84(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_24894(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* fn_1_24000 (m784 twin fn_1_100E0) */
SPRCACHE *fn_1_24000(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_24294(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* fn_1_2407C (m784 twin fn_1_10284) */
#pragma cplusplus on
namespace std {
namespace __fn_1_2407C {
extern "C" __iterator fn_1_2407C(__int_map *self, const s32 &key)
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

/* fn_1_24188 (m784 twin fn_1_10284) */
#pragma cplusplus on
namespace std {
namespace __fn_1_24188 {
extern "C" __iterator fn_1_24188(__int_map *self, const s32 &key)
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

/* fn_1_24294 (m784 twin fn_1_10390) */
#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_2525C(m); \
    fn_1_25258(&m->root); \
    OpDelete(a);
#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_246FC(m); \
    fn_1_246F4(m); \
    OpDelete(b);
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_24294(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_24294(m, (c)->right); \
    } \
    fn_1_246FC(m); \
    fn_1_25290(m, &(c)->pair); \
    fn_1_25268(fn_1_246F4(m), (c), 1);
#pragma dont_inline on
void fn_1_24294(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_24294(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_24294(m, (c)->right);      }      fn_1_25290(fn_1_246FC(m), &(c)->pair);      fn_1_25268(fn_1_246F4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_24294(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_24294(m, (c)->right);      }      fn_1_25290(fn_1_246FC(m), &(c)->pair);      fn_1_25268(fn_1_246F4((SPRCACHE *)m), (c), 1);      }      fn_1_246FC(m);      fn_1_246F4((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_24294(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_24294(m, (c)->right);      }      fn_1_25290(fn_1_246FC(m), &(c)->pair);      fn_1_25268(fn_1_246F4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_24294(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_24294(m, (c)->right);      }      fn_1_25290(fn_1_246FC(m), &(c)->pair);      fn_1_25268(fn_1_246F4((SPRCACHE *)m), (c), 1);      }      fn_1_246FC(m);      fn_1_246F4((SPRCACHE *)m);      OpDelete(b);      }      fn_1_2525C(m);      fn_1_25258(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_24294(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_24294(m, (c)->right);      }      fn_1_25290(fn_1_246FC(m), &(c)->pair);      fn_1_25268(fn_1_246F4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_24294(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_24294(m, (c)->right);      }      fn_1_25290(fn_1_246FC(m), &(c)->pair);      fn_1_25268(fn_1_246F4((SPRCACHE *)m), (c), 1);      }      fn_1_246FC(m);      fn_1_246F4((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_24294(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_24294(m, (c)->right);      }      fn_1_25290(fn_1_246FC(m), &(c)->pair);      fn_1_25268(fn_1_246F4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_24294(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_24294(m, (c)->right);      }      fn_1_25290(fn_1_246FC(m), &(c)->pair);      fn_1_25268(fn_1_246F4((SPRCACHE *)m), (c), 1);      }      fn_1_246FC(m);      fn_1_246F4((SPRCACHE *)m);      OpDelete(b);      }      fn_1_2525C(m);      fn_1_25258(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

/* fn_1_246F4 (m784 twin fn_1_107F0) */
#undef SPR_ERASE1
#undef SPR_ERASE2
#undef SPR_ERASE3
void *fn_1_246F4(SPRCACHE *m)
{
    return &m->root;
}

/* fn_1_246FC (m784 twin fn_1_1290) */
#pragma dont_inline reset
void *fn_1_246FC(a) void *a;
{
    return a;
}

/* fn_1_24700 (m784 twin fn_1_177B0) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_24700 {
extern "C" const bool lbl_1_data_1ECA;
extern "C" const bool lbl_1_data_1ECB;
extern "C" __int_map::node *fn_1_24E94(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_24700(__int_map *self, const __int_pair &value)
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
        p = fn_1_24E94(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1ECA);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1ECB);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_24854 (m784 twin fn_1_107FC) */
#pragma dont_inline on
void fn_1_24854(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

/* fn_1_24894 (m784 twin fn_1_10390) */
#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_25264(m); \
    fn_1_25260(&m->root); \
    OpDelete(a);
#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_24CFC(m); \
    fn_1_24CF4(m); \
    OpDelete(b);
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_24894(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_24894(m, (c)->right); \
    } \
    fn_1_24CFC(m); \
    fn_1_252BC(m, &(c)->pair); \
    fn_1_25294(fn_1_24CF4(m), (c), 1);
void fn_1_24894(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_24894(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_24894(m, (c)->right);      }      fn_1_252BC(fn_1_24CFC(m), &(c)->pair);      fn_1_25294(fn_1_24CF4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_24894(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_24894(m, (c)->right);      }      fn_1_252BC(fn_1_24CFC(m), &(c)->pair);      fn_1_25294(fn_1_24CF4((SPRCACHE *)m), (c), 1);      }      fn_1_24CFC(m);      fn_1_24CF4((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_24894(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_24894(m, (c)->right);      }      fn_1_252BC(fn_1_24CFC(m), &(c)->pair);      fn_1_25294(fn_1_24CF4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_24894(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_24894(m, (c)->right);      }      fn_1_252BC(fn_1_24CFC(m), &(c)->pair);      fn_1_25294(fn_1_24CF4((SPRCACHE *)m), (c), 1);      }      fn_1_24CFC(m);      fn_1_24CF4((SPRCACHE *)m);      OpDelete(b);      }      fn_1_25264(m);      fn_1_25260(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_24894(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_24894(m, (c)->right);      }      fn_1_252BC(fn_1_24CFC(m), &(c)->pair);      fn_1_25294(fn_1_24CF4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_24894(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_24894(m, (c)->right);      }      fn_1_252BC(fn_1_24CFC(m), &(c)->pair);      fn_1_25294(fn_1_24CF4((SPRCACHE *)m), (c), 1);      }      fn_1_24CFC(m);      fn_1_24CF4((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_24894(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_24894(m, (c)->right);      }      fn_1_252BC(fn_1_24CFC(m), &(c)->pair);      fn_1_25294(fn_1_24CF4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_24894(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_24894(m, (c)->right);      }      fn_1_252BC(fn_1_24CFC(m), &(c)->pair);      fn_1_25294(fn_1_24CF4((SPRCACHE *)m), (c), 1);      }      fn_1_24CFC(m);      fn_1_24CF4((SPRCACHE *)m);      OpDelete(b);      }      fn_1_25264(m);      fn_1_25260(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

/* fn_1_24CF4 (m784 twin fn_1_107F0) */
#undef SPR_ERASE1
#undef SPR_ERASE2
#undef SPR_ERASE3
void *fn_1_24CF4(SPRCACHE *m)
{
    return &m->root;
}

/* fn_1_24CFC (m784 twin fn_1_1290) */
#pragma dont_inline reset
void *fn_1_24CFC(a) void *a;
{
    return a;
}

/* fn_1_24D00 (m784 twin fn_1_177B0) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_24D00 {
extern "C" const bool lbl_1_data_1EC8;
extern "C" const bool lbl_1_data_1EC9;
extern "C" __int_map::node *fn_1_24FFC(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_24D00(__int_map *self, const __int_pair &value)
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
        p = fn_1_24FFC(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1EC8);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1EC9);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_24E54 (m784 twin fn_1_107FC) */
#pragma dont_inline on
void fn_1_24E54(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

/* fn_1_24E94 (m784 twin fn_1_1083C) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_24E94 {
extern "C" char lbl_1_data_1ECC[];
extern "C" void fn_1_16978(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_1EE6[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_1ECC> __map_lbl_1_data_1ECC;
extern "C" __map_lbl_1_data_1ECC::node *fn_1_24E94(__map_lbl_1_data_1ECC *self, __map_lbl_1_data_1ECC::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_1EE6);
    }
    __map_lbl_1_data_1ECC::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_16978(added, self->root());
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

/* fn_1_24FFC (m784 twin fn_1_1083C) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_24FFC {
extern "C" char lbl_1_data_1ECC[];
extern "C" void fn_1_16978(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_1EE6[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_1ECC> __map_lbl_1_data_1ECC;
extern "C" __map_lbl_1_data_1ECC::node *fn_1_24FFC(__map_lbl_1_data_1ECC *self, __map_lbl_1_data_1ECC::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_1EE6);
    }
    __map_lbl_1_data_1ECC::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_16978(added, self->root());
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

/* fn_1_25164 (m784 twin GameShell_Release) */
#pragma dont_inline reset
GAMESHELL *fn_1_25164(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_14C = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_251C0 @ 0x251C0 */
/* Container destructor: deletes the node chain head at +4, then the container. */
M735BUFOWNER * fn_1_251C0(M735BUFOWNER *thisP, s16 del)
{
    void *v2;
    void **a2;
    void **b2;
    void **a1;
    void **a3;
    void **a4;
    void *c;
    void **b00;
    void **volatile b0;
    void **b1;
    void **b3;
    void *v;
    void **b4;
    if (thisP != 0) {
        a1 = &thisP->buf;
        a2 = a1;
        a3 = a2;
        a4 = a3;
        c = *a4;

        if (c != 0) {
            b00 = &thisP->buf;
            b0 = b00; /* MATCH HACK */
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

/* fn_1_25258 (m784 twin fn_1_1290) */
void *fn_1_25258(a) void *a;
{
    return a;
}

/* fn_1_2525C (m784 twin fn_1_1290) */
void *fn_1_2525C(a) void *a;
{
    return a;
}

/* fn_1_25260 (m784 twin fn_1_1290) */
void *fn_1_25260(a) void *a;
{
    return a;
}

/* fn_1_25264 (m784 twin fn_1_1290) */
void *fn_1_25264(a) void *a;
{
    return a;
}

/* fn_1_25268 (m784 twin fn_1_10FD8) */
#pragma dont_inline on
void fn_1_25268(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* fn_1_25290 (m784 twin fn_1_1290) */
#pragma dont_inline reset
void *fn_1_25290(a) void *a;
{
    return a;
}

/* fn_1_25294 (m784 twin fn_1_10FD8) */
#pragma dont_inline on
void fn_1_25294(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* fn_1_252BC (m784 twin fn_1_1290) */
#pragma dont_inline reset
void *fn_1_252BC(a) void *a;
{
    return a;
}

/* fn_1_252C0 (m784 twin fn_1_1D4FC) */
void fn_1_252C0(LNODE *n)
{

    n->next = n;
    n->prev = n;
}

/* fn_1_252CC (m784 twin fn_1_1D508) */
void *fn_1_252CC(LNODE *n, s16 del)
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

/* fn_1_25330 (m784 twin fn_1_1D56C) */
void fn_1_25330(LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}

/* fn_1_25354 (m784 twin fn_1_1D590) */
void fn_1_25354(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}

/* fn_1_25384 (m784 twin fn_1_1D5C0) */
void fn_1_25384(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}

/* fn_1_253B4 (m784 twin fn_1_1D5F0) */
void fn_1_253B4(LNODE *thisP, LNODE *other)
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

/* fn_1_2543C (m784 twin fn_1_1D678) */
void fn_1_2543C(LNODE *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->prev->next = NULL;
        n = fn_1_254F4(cmp, (LSN *)thisP->next);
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

/* fn_1_254F4 (m784 twin fn_1_1D730) */
LSN * fn_1_254F4(LSNCMP cmp, LSN *head)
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
    second = fn_1_25B9C(first);
    first = fn_1_254F4(cmp, first);
    second = fn_1_254F4(cmp, second);
    return fn_1_25BF0(cmp, first, second);
}

/* fn_1_25B9C (m784 twin fn_1_1DDD8) */
#pragma dont_inline on
LSN *fn_1_25B9C(LSN *a)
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

/* fn_1_25BF0 (m784 twin fn_1_1DE2C) */
LSN *fn_1_25BF0(LSNCMP cmp, LSN *a, LSN *b)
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

/* fn_1_25C9C @ 0x25C9C */
/* Selects the current slot (bss_1B4) and, for every object in the list at bss_1AC, sets the slot bit in its mask
 * (+0xC) and calls its virtual slot 3 with the slot. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_25C9C {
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
extern "C" RequestList lbl_1_bss_1AC;
extern "C" u32 lbl_1_bss_1B4;
extern "C" void fn_1_25C9C(s32 request)
{
    RequestObject *object = lbl_1_bss_1AC.front();
    Node *end = lbl_1_bss_1AC.end_node();
    lbl_1_bss_1B4 = request;
    for (; object != end; object = object->next()) {
        object->flags |= 1U << request;
        object->flagEnabled(request);
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

/* fn_1_25D34 @ 0x25D34 */
/* True when no object of the list at bss_1AC has the current slot's bit set. */
u8 fn_1_25D34(void)
{
    u8 *node;
    u8 *head;
    s32 slot;
    u8 *t1;
    u8 *t2;

    t1 = *(u8 **)&lbl_1_bss_1AC;
    t2 = t1;
    node = t2;
    head = (u8 *)&lbl_1_bss_1AC;

    while (node != head) {
        u8 *next;

        slot = lbl_1_bss_1B4;
        if ((*(s32 *)(node + 0xC) & (1 << slot)) != 0) {
            return 0;
        }
        next = *(u8 **)node;
        node = next;
    }
    return 1;
}

/* fn_1_25DC0 @ 0x25DC0 */
/* Calls virtual slot 4 (vtable +0x10 of the secondary base at +8) of every node of the object list at bss_1AC. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_25DC0 {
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
extern "C" RequestList lbl_1_bss_1AC;
extern "C" void fn_1_25DC0(void)
{
    RequestObject *object = lbl_1_bss_1AC.front();
    Node *end = lbl_1_bss_1AC.end_node();
    for (; object != end; object = object->next()) {
        object->update();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

/* fn_1_25EF8 (m784 twin fn_1_F724) */
s32 fn_1_25EF8(void)
{
    return lbl_1_bss_1B4;
}

/* fn_1_25E30 @ 0x25E30 */
/* Empties the object list at bss_1AC: while the list is not empty (the head points to itself and both head words are
 * equal), each pass takes the node after the head and calls its virtual slot 2 (vtable at +8) with 1, the deleting
 * destructor, and keeps its result. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_25E30 {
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
struct RequestObject : Node {
    virtual ~RequestObject();
};
struct RequestList : Node {
    Node *last_node() { return link4; }
    RequestObject *back() { return static_cast<RequestObject *>(last_node()); }
};
extern "C" RequestList lbl_1_bss_1AC;
extern "C" void fn_1_25E30(void)
{
    while (!lbl_1_bss_1AC.empty()) {
        delete lbl_1_bss_1AC.back();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_25F08 @ 0x25F08 */
/* Static initializer: constructs the global at bss_1AC and registers its destructor. */
void fn_1_25F08(void)
{
    u8 *obj = (u8 *)&lbl_1_bss_1AC;
    u8 *alias;

    fn_1_252C0(obj);
    alias = obj;
    fn_1_17128(alias, fn_1_25F60, &lbl_1_bss_1A0);
}

/* fn_1_25F60 (m784 twin fn_1_13208) */
#pragma dont_inline on /* fn_1_252CC is defined above here and stays a call */
void *fn_1_25F60(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_252CC(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* GameShell_ctor (m784 twin GameShell_ctor) */
#pragma dont_inline reset
GAMESHELL *GameShell_ctor(GAMESHELL *thisP)
{
    s32 i;

    lbl_1_bss_68 = thisP;
    thisP->vtbl = &lbl_1_data_1F08;
    thisP->mode = 0;
    thisP->retHis = 1;
    ThreadBaseNop();
    for (i = 0; i < 8; i++) {
        thisP->winner[i] = -1;
    }
    return thisP;
}

/* GameShell_dtor (m784 twin GameShell_dtor) */
static GAMESHELL *ShellGet_2603C(void)
{
    return lbl_1_bss_68;
}
GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = &lbl_1_data_1F08;
        if (MgDataTbl[GwSystem.mgNo].type != MG_TYPE_BATTLE) {
            GAMESHELL *a = lbl_1_bss_68;
            GAMESHELL *b = a;
            GAMESHELL *shell = b;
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

/* GameShell_Start (m784 twin GameShell_Start) */
#pragma dont_inline on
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


/* GameShell_StartActor (m784 twin GameShell_StartActor) */
#pragma dont_inline reset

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

/* fn_1_26230 (m784 twin GameShell_SetNoFade) */
void fn_1_26230(void)
{
    lbl_1_bss_1C5 = 1;
}

/* GameShell_ObjFunc (m784 twin GameShell_ObjFunc) */
#pragma dont_inline off
static GAMESHELL *ShellGet_26244(void)
{
    return lbl_1_bss_68;
}
void GameShell_ObjFunc(OMOBJ *obj)
{
    if (omSysExitReq != 0 && !WipeCheckEnd()) {
        WipeFadeOut();
        if (lbl_1_bss_1C5 == 0) {
            HuAudFadeOut(1000);
        }
        obj->objFunc = GameShell_ExitObjFunc;
    } else {
        GAMESHELL *shell = ShellGet_26244();

        GameShell_IsFinal(shell);
    }
}
#pragma dont_inline reset

/* GameShell_IsFinal (m784 twin GameShell_IsFinal) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __GameShell_IsFinal {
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
extern "C" void GameShell_IsFinal(MinigameCore *self)
{
    self->updateGame();
    self->decrementMessageFrames();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

/* GameShell_ExitObjFunc (m784 twin GameShell_ExitObjFunc) */
#pragma cplusplus on
/* C++ view of the shell's virtuals: vdtor +0x8, setup +0xC, update +0x10, onExit +0x14. */
class GameShellExitV {
public:
    virtual void *vdtor(s16 del) = 0;
    virtual void setup(OMOBJMAN *objman) = 0;
    virtual void update() = 0;
    virtual void onExit() = 0;
};
extern "C" void GameShell_ExitObjFunc(OMOBJ *obj)
{
    GAMESHELL *shell;
    GAMESHELL *del;
    s32 done;
    s32 ret;
    GAMESHELL *s = lbl_1_bss_68;

    shell = s;
    if (WipeCheckEnd()) {
        ((GameShellExitV *)shell)->update();
        done = 0;
        if (shell->mode > 0 && --shell->mode == 0) {
            done = 1;
        }
        (void)done; // MATCH HACK
        return;
    }
    ((GameShellExitV *)shell)->onExit();
    del = shell;
    if (del != 0) {
        del = (GAMESHELL *)((GameShellExitV *)del)->vdtor(1);
    }
    CharModelKill(-1);
    if (lbl_1_bss_1C4 == 0) {
        ret = 1;
    } else {
        ret = shell->retHis;
    }
    omOvlReturnEx(ret, 1);
}
#pragma cplusplus reset

/* GameShell_WinnerAdd (m784 twin GameShell_WinnerAdd) */
static GAMESHELL *ShellGet_26450(void)
{
    return lbl_1_bss_68;
}
void GameShell_WinnerAdd(s32 player)
{
    GAMESHELL *shell;
    GAMESHELL *a = lbl_1_bss_68;
    GAMESHELL *b = a;
    s32 *winner;
    s32 i;

    shell = b;
    winner = shell->winner;
    for (i = 0; i < 8; i++) {
        if (winner[i] < 0) {
            winner[i] = player;
            break;
        }
    }
}

/* GameShell_IsWinner (m784 twin GameShell_IsWinner) */
static GAMESHELL *ShellGet_264C4(void)
{
    return lbl_1_bss_68;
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

/* GameShell_MesStart (m784 twin GameShell_MesStart) */
static GAMESHELL *ShellGet_26538(void)
{
    return lbl_1_bss_68;
}
void GameShell_MesStart(void)
{
    GAMESHELL *a = lbl_1_bss_68;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 0);
}

/* GameShell_MesFinish (m784 twin GameShell_MesFinish) */
static GAMESHELL *ShellGet_26598(void)
{
    return lbl_1_bss_68;
}
void GameShell_MesFinish(void)
{
    GAMESHELL *a = lbl_1_bss_68;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 1);
}

/* GameShell_MesDone (m784 twin GameShell_MesDone) */
static GAMESHELL *ShellGet_265F8(void)
{
    return lbl_1_bss_68;
}
u8 GameShell_MesDone(void)
{
    GAMESHELL *a = lbl_1_bss_68;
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

/* GameShell_ShowResult (m784 twin GameShell_ShowResult) */
static GAMESHELL *ShellGet_26674(void)
{
    return lbl_1_bss_68;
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
    shell->mode = lbl_1_bss_1BC;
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

/* GameShell_ShowRecord (m784 twin GameShell_ShowRecord) */
static GAMESHELL *ShellGet_26854(void)
{
    return lbl_1_bss_68;
}
void GameShell_ShowRecord(s32 record)
{
    if (!_CheckFlag(GAME_FLAG_BATTLE_MG)) {
        GAMESHELL *a = lbl_1_bss_68;
        GAMESHELL *b = a;
        GAMESHELL *shell = b;

        shell->mesId = GMesCreate(14, record);
        HuAudJinglePlay(0x67);
    }
}

/* WipeFadeIn (m784 twin WipeFadeIn) */
void WipeFadeIn(void)
{
    WipeCreate(1, 5, 60);
}

/* WipeFadeOut (m784 twin WipeFadeOut) */
void WipeFadeOut(void)
{
    WipeCreate(2, 0, 60);
}

/* GameShell_Finish (m784 twin GameShell_Finish) */
void GameShell_Finish(void)
{
    lbl_1_bss_1C4 = 1;
    omSysExitReq = 1;
}

/* fn_1_26950 (m784 twin fn_1_1290) */
void *fn_1_26950(a) void *a;
{
    return a;
}

/* GameShell_FadeOutWait (m784 twin GameShell_FadeOutWait) */
void GameShell_FadeOutWait(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
    while (WipeCheckEnd()) {
        ThreadYield(thread, 0);
    }
}

/* GameShell_FadeInWait (m784 twin GameShell_FadeInWait) */
void GameShell_FadeInWait(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(1, 5, 60);
    while (WipeCheckEnd()) {
        ThreadYield(thread, 0);
    }
}

/* fn_1_26A14 (m784 twin GameShell_Release) */
GAMESHELL *fn_1_26A14(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_68 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_26A70 (m784 twin GameShell_InitTimes) */
void fn_1_26A70(void)
{
    lbl_1_bss_1B8 = SecToFrames(2);
    lbl_1_bss_1BC = (s32)SecToFramesF(3.5);
    lbl_1_bss_1C0 = (s32)SecToFramesF(3.5);
}

/* fn_1_26AF0 (m784 twin fn_1_1290) */
void *fn_1_26AF0(a) void *a;
{
    return a;
}

#pragma dont_inline off
/* fn_1_26AF4 (m784 twin fn_1_1EA14) */
void fn_1_26AF4(M784MODELREC *thisP)
{
    if (lbl_1_bss_1C8 != 0) {
        fn_1_270B8(thisP, 0x4000);
    }
    if (lbl_1_bss_1C9 != 0) {
        fn_1_270B8(thisP, 0x40000040);
        fn_1_270B8(thisP, 0x40000001);
    }
}

/* fn_1_26B70 (m784 twin fn_1_1EA90) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_26B70 {
struct OwnedModel {
    s16 model;
};
extern "C" s16 Hu3DModelCreate(void *data);
extern "C" u8 lbl_1_bss_1C8;
extern "C" u8 lbl_1_bss_1C9;
extern "C" void fn_1_270B8(OwnedModel *self, u32 attribute);
inline void applyDefaults(OwnedModel *self)
{
    if (lbl_1_bss_1C8) {
        fn_1_270B8(self, 0x4000);
    }
    if (lbl_1_bss_1C9) {
        fn_1_270B8(self, 0x40000040);
        fn_1_270B8(self, 0x40000001);
    }
}
extern "C" OwnedModel *fn_1_26B70(OwnedModel *self, void *data)
{
    s16 model = Hu3DModelCreate(data);
    self->model = model;
    applyDefaults(self);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

/* fn_1_26C0C (m784 twin fn_1_1EB2C) */
M784MODELREC *fn_1_26C0C(M784MODELREC *thisP, s32 dataNum)
{

    thisP->model = -1;
    fn_1_26C50(thisP, dataNum);
    return thisP;
}

/* fn_1_26C50 (m784 twin fn_1_1EB70) */
void fn_1_26C50(M784MODELREC *thisP, s32 dataNum)
{
    fn_1_27070(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_26AF4(thisP);
}

/* fn_1_26CF0 (m784 twin fn_1_1EC10) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_26CF0 {
struct OwnedModel {
    s16 model;
};
extern "C" s16 Hu3DHookFuncCreate(void *data);
extern "C" u8 lbl_1_bss_1C8;
extern "C" u8 lbl_1_bss_1C9;
extern "C" void fn_1_270B8(OwnedModel *self, u32 attribute);
inline void applyDefaults(OwnedModel *self)
{
    if (lbl_1_bss_1C8) {
        fn_1_270B8(self, 0x4000);
    }
    if (lbl_1_bss_1C9) {
        fn_1_270B8(self, 0x40000040);
        fn_1_270B8(self, 0x40000001);
    }
}
extern "C" OwnedModel *fn_1_26CF0(OwnedModel *self, void *data)
{
    s16 model = Hu3DHookFuncCreate(data);
    self->model = model;
    applyDefaults(self);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

/* fn_1_26D8C (m784 twin fn_1_1ECAC) */
s32 fn_1_26D8C(s32 n)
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

/* fn_1_26DF8 (m784 twin fn_1_1ED18) */
M784MODELREC *fn_1_26DF8(M784MODELREC *thisP, s32 charNo, s32 kind)
{
    s16 id = CharModelCreate(charNo, fn_1_26D8C(kind));

    thisP->model = id;
    fn_1_26AF4(thisP);
    return thisP;
}

/* fn_1_26F0C (m784 twin fn_1_1EE2C) */
M784MODELREC *fn_1_26F0C(M784MODELREC *thisP, M784MODELREC *volatile src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_26AF4(thisP);
    return thisP;
}

/* fn_1_26FBC (m784 twin fn_1_1EEDC) */
M784MODELREC *fn_1_26FBC(M784MODELREC *thisP, M784MODELREC *src)
{
    s16 link;
    s16 id = (s16)src->model;
    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_26AF4(thisP);
    return thisP;
}

#pragma dont_inline reset

/* fn_1_27070 (m784 twin fn_1_1EF90) */
s16 fn_1_27070(M784MODELREC *thisP, s16 id)
{

    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    return thisP->model = id;
}

/* fn_1_270B8 (m784 twin fn_1_1EFD8) */
void fn_1_270B8(M784MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrSet(thisP->model, attr);
}

/* fn_1_270F0 (m784 twin fn_1_1F010) */
void fn_1_270F0(M784MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrReset(thisP->model, attr);
}

/* fn_1_27128 (m784 twin fn_1_1F048) */
u32 fn_1_27128(M784MODELREC *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->model);
}

/* fn_1_2715C (m784 twin fn_1_1F07C) */
void fn_1_2715C(M784MODELREC *thisP, f32 *src)
{
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}

/* fn_1_271D8 (m784 twin fn_1_1F0F8) */
void fn_1_271D8(M784MODELREC *thisP, Vec *v)
{

    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}

/* fn_1_27220 (m784 twin fn_1_1F140) */
Vec *fn_1_27220(M784MODELREC *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}

/* fn_1_27268 (m784 twin fn_1_1F188) */
void fn_1_27268(M784MODELREC *thisP, Vec *v)
{

    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}

/* fn_1_272B0 (m784 twin fn_1_1F1D0) */
Vec *fn_1_272B0(M784MODELREC *thisP, Vec *v)
{
    Hu3DModelRotGet((s16)thisP->model, v);
    return v;
}

/* fn_1_272F8 (m784 twin fn_1_1F218) */
void fn_1_272F8(M784MODELREC *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->model, 0.0f, y, 0.0f);
}

/* fn_1_27348 (m784 twin fn_1_1F268) */
f32 fn_1_27348(M784MODELREC *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}

/* fn_1_27384 (m784 twin fn_1_1F2A4) */
void fn_1_27384(M784MODELREC *thisP, Vec *v)
{

    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
}

/* fn_1_273CC (m784 twin fn_1_1F2EC) */
void fn_1_273CC(M784MODELREC *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->model, s, s, s);
}

/* fn_1_27414 (m784 twin fn_1_1F334) */
void fn_1_27414(M784MODELREC *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->model, lvl);
}

/* fn_1_2744C (m784 twin fn_1_1F36C) */
void fn_1_2744C(M784MODELREC *thisP, s16 layer)
{

    Hu3DModelLayerSet(thisP->model, layer);
}

/* fn_1_27484 (m784 twin fn_1_1F3A4) */
void fn_1_27484(M784MODELREC *thisP, u16 bit)
{

    Hu3DModelCameraSet(thisP->model, bit);
}

/* fn_1_274BC (m784 twin fn_1_1F3DC) */
u8 fn_1_274BC(M784MODELREC *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}

/* fn_1_27508 (m784 twin fn_1_1F428) */
void fn_1_27508(M784MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)thisP->model, objName);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}

/* fn_1_27570 (m784 twin fn_1_1F490) */
#pragma dont_inline on
void fn_1_27570(M784MODELREC *thisP, u8 dynamicF)
{
    Hu3DModelLightInfoSet(thisP->model, (u8)!dynamicF);
}
#pragma dont_inline off


/* fn_1_275B4 (m784 twin fn_1_1F4D4) */
void fn_1_275B4(M784MODELREC *thisP, Vec *v)
{
    HU3D_MODEL *md = &Hu3DData[thisP->model];

    md->ambR = v->x;
    md->ambG = v->y;
    md->ambB = v->z;
}


/* fn_1_275F8 (m784 twin fn_1_1F518) */
void fn_1_275F8(M784MODELREC *thisP, void *p)
{

    Hu3DData[thisP->model].hookData = p;
}


/* fn_1_27618 (m784 twin fn_1_1F538) */
Mtx *fn_1_27618(M784MODELREC *thisP)
{
    return &Hu3DData[thisP->model].mtx;
}


/* fn_1_27638 (m784 twin fn_1_1F558) */
void fn_1_27638(M784MODELREC *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->model].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);

}


/* fn_1_276A0 (m784 twin fn_1_1F5C0) */
void fn_1_276A0(M784MODELREC *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}


/* fn_1_276E4 (m784 twin fn_1_1F604) */
M784NODE *fn_1_276E4(M784MODELREC *thisP, const char *name)
{
    M784NODE *obj = (M784NODE *)Hu3DModelObjPtrGet((s16)thisP->model, (char *)name);

    return obj;
}


/* fn_1_27730 (m784 twin fn_1_1F650) */
void fn_1_27730(M735MODELREC *thisP, M735VEC *out)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            void **pd = (void **)&out->data;
            void **at = (void **)((u8 *)*pd + out->count * 4);

            VecInsert((M784INTVEC *)((M735INTVEC *)out), (s32 *)at, 1, (s32 *)obj);
        }
    }
}


/* fn_1_277DC (m784 twin fn_1_1F6FC) */
void fn_1_277DC(M784MODELREC *thisP, M784VEC *out, char *name)
{
    M784VEC tmp;
    M784VEC *a = &tmp;
    M784VEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_197F0(b, 1, (s32 *)&name);
    fn_1_27994(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        OpDelete(d);
    }
}


/* fn_1_27874 (m784 twin fn_1_46BC) */
M784INTVEC *fn_1_27874(M784INTVEC *thisP, s16 del)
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


/* fn_1_27908 (m784 twin fn_1_4750) */
M784INTVEC *fn_1_27908(M784INTVEC *thisP, s16 del)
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


/* fn_1_27994 (m784 twin fn_1_1F8B4) */
#pragma cplusplus on
namespace std {
namespace __fn_1_27994 {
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
extern "C" u32 *fn_1_2871C(WordList *self, u32 *position);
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
        return reinterpret_cast<iterator>(fn_1_2871C(&words, reinterpret_cast<u32 *>(position)));
    }
};
extern "C" void fn_1_27994(s16 *model, NameList *found, NameList *names)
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


/* fn_1_27B10 (m784 twin fn_1_1FA30) */
void fn_1_27B10(M784MODELREC *thisP)
{

    Hu3DModelShadowSet(thisP->model);
}


/* fn_1_27B40 (m784 twin fn_1_1FA60) */
void fn_1_27B40(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}


/* fn_1_27BA4 (m784 twin fn_1_1FAC4) */
void fn_1_27BA4(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}


/* fn_1_27C08 (m784 twin fn_1_1FB28) */
void fn_1_27C08(M784MODELREC *thisP)
{
    Hu3DModelShadowReset(thisP->model);
}


/* fn_1_27C38 (m784 twin fn_1_1FB58) */
void fn_1_27C38(M784MODELREC *thisP)
{

    Hu3DModelShadowMapSet(thisP->model);
}


/* fn_1_27C68 (m784 twin fn_1_1FB88) */
void fn_1_27C68(M784MODELREC *thisP, char *objName)
{
    Hu3DModelShadowMapObjSet(thisP->model, objName);
}


/* fn_1_27CA0 (m784 twin fn_1_1FBC0) */
void fn_1_27CA0(M784MODELREC *thisP)
{
    Hu3DModelShadowMapReset(thisP->model);
}


/* fn_1_27CD0 (m784 twin fn_1_1FBF0) */
void fn_1_27CD0(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}


/* fn_1_27D34 (m784 twin fn_1_1FC54) */
void fn_1_27D34(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}


/* fn_1_27D94 (m784 twin fn_1_1FCB4) */
void fn_1_27D94(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}


/* fn_1_27DF4 (m784 twin fn_1_1FD14) */
void fn_1_27DF4(M784MODELREC *thisP, char *objName)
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


/* fn_1_27E88 (m784 twin fn_1_1FDA8) */
void fn_1_27E88(M784MODELREC *thisP, char *objName)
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


/* fn_1_27F1C (m784 twin fn_1_1FE3C) */
Vec *fn_1_27F1C(M784MODELREC *thisP, char *objName, Vec *out)
{

    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}


/* fn_1_27F6C (m784 twin fn_1_1FE8C) */
void fn_1_27F6C(M784MODELREC *thisP, f32 t)
{
    Hu3DMotionTimeSet(thisP->model, t);
}


/* fn_1_27FA4 (m784 twin fn_1_1FEC4) */
void fn_1_27FA4(M784MODELREC *thisP, f32 t)
{
    Hu3DMotionOverlayTimeSet(thisP->model, t);
}


/* fn_1_27FDC (m784 twin fn_1_1FEFC) */
void fn_1_27FDC(M784MODELREC *thisP, f32 t)
{
    Hu3DMotionShapeTimeSet(thisP->model, t);
}


/* fn_1_28014 (m784 twin fn_1_1FF34) */
void fn_1_28014(M784MODELREC *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}


/* fn_1_2808C (m784 twin fn_1_1FFAC) */
f32 fn_1_2808C(M784MODELREC *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - 1.0f;
    }
    return t;
}


/* fn_1_28110 (m784 twin fn_1_20030) */
f32 fn_1_28110(M784MODELREC *thisP)
{
    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}


/* fn_1_28144 (m784 twin fn_1_20064) */
f32 fn_1_28144(M784MODELREC *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}


/* fn_1_28178 (m784 twin fn_1_20098) */
f32 fn_1_28178(M784MODELREC *thisP)
{

    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}


/* fn_1_281AC (m784 twin fn_1_200CC) */
f32 fn_1_281AC(M784MODELREC *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}


/* fn_1_281E0 (m784 twin fn_1_20100) */
f32 fn_1_281E0(M784MODELREC *thisP)
{
    return Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
}


/* fn_1_28214 (m784 twin fn_1_20134) */
void fn_1_28214(M784MODELREC *thisP, f32 speed, u8 inFrames)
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


/* fn_1_2831C (m784 twin fn_1_2023C) */
void fn_1_2831C(M784MODELREC *thisP, f32 speed, u8 inFrames)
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


/* fn_1_283BC (m784 twin fn_1_202DC) */
u8 fn_1_283BC(M784MODELREC *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}


/* fn_1_28424 (m784 twin fn_1_20344) */
s32 fn_1_28424(M784MODELREC *thisP)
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


/* fn_1_2854C (m784 twin fn_1_2046C) */
u8 fn_1_2854C(M784MODELREC *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}


/* fn_1_28590 (m784 twin fn_1_204B0) */
void fn_1_28590(M784MODELREC *thisP)
{
    Hu3DMotionCalc(thisP->model);
}


/* fn_1_285C0 (m784 twin fn_1_204E0) */
void fn_1_285C0(M784MODELREC *thisP)
{
    Hu3DMotionOverlayReset(thisP->model);
}


/* fn_1_285F0 (m784 twin fn_1_20510) */
void fn_1_285F0(M784MODELREC *thisP, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(thisP->model, objName, attr);
}


/* fn_1_28630 (m784 twin fn_1_20550) */
void fn_1_28630(M784MODELREC *thisP, char *objName, s16 hookModel)
{
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}


/* fn_1_28670 (m784 twin fn_1_20590) */
void fn_1_28670(M784MODELREC *thisP)
{
    Hu3DModelHookReset(thisP->model);
}


/* fn_1_286A0 (m784 twin fn_1_205C0) */
void fn_1_286A0(M784MODELREC *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}


/* fn_1_286F4 (m784 twin GameShell_SetNoFade) */
void fn_1_286F4(void)
{
    lbl_1_bss_1C8 = 1;
}


/* fn_1_28708 (m784 twin GameShell_SetNoFade) */
void fn_1_28708(void)
{
    lbl_1_bss_1C9 = 1;
}


/* fn_1_2871C (m784 twin fn_1_2063C) */
#pragma dont_inline off
void **fn_1_2871C(M784VEC *v, void **it)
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

/* fn_1_287AC @ 0x287AC */
/* Pad controller base constructor: base part, then three words at +4 cleared. */
#pragma dont_inline on
u8 *fn_1_287AC(u8 *thisP, s32 pad)
{
    fn_1_26C0C((M784MODELREC *)thisP, pad);
    {
        M784VEC *m1 = (M784VEC *)(thisP + 4);
        M784VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return thisP;
}
#pragma dont_inline off

/* fn_1_28818 (m784 twin fn_1_131A8) */
void *fn_1_28818(M784VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_296C0(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* fn_1_28878 (m784 twin fn_1_13208) */
void *fn_1_28878(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_296C0(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* fn_1_288D0 @ 0x288D0 */
#pragma dont_inline on
u8 *fn_1_288D0(u8 *thisP, u8 *src)
{
    fn_1_26FBC((M784MODELREC *)thisP, (M784MODELREC *)src);
    {
        M784VEC *m1 = (M784VEC *)(thisP + 4);
        M784VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return thisP;
}
#pragma dont_inline off

/* fn_1_2893C @ 0x2893C */
/* Motion set destructor: frees the motion list at +4, then the model base. */
u8 *fn_1_2893C(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP + 4 != 0) {
            if (thisP + 4 != 0) {
                fn_1_296C0(thisP + 4, 0);
            }
        }
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_27070((M784MODELREC *)thisP, -1);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_289C8 @ 0x289C8 */
/* Loads motion data `dataNum`, binds it to the model and appends {dataNum, motion} to the motion list. */
#pragma dont_inline on
void fn_1_289C8(M735CHAR *c, u32 key)
{
    void **pd;
    void *d;
    s16 mot;
    u32 k2;
    s16 m2;
    s16 mid;
    M735MOTENT *pos;
    M735MOTENT ent;

    d = HuDataSelHeapReadNum(key, 0x10000000, 2);
    mid = (s16)c->m.model;
    mot = Hu3DJointMotion(mid, d);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M735MOTENT *)*pd + c->motions.count;
    fn_1_29088((M784VEC *)(&c->motions), (void *)pos, 1, (void *)(&ent));
}
#pragma dont_inline off

/* fn_1_28A64 @ 0x28A64 */
/* Same for a list of data numbers. */
#pragma dont_inline on
void fn_1_28A64(M735CHAR *c, const u32 *keys, s32 n)
{
    const u32 *end = keys + n;
    const u32 *p;

    for (p = keys; p != end; p++) {
        u32 key = *p;
        s16 mot;
        M735MOTENT ent;
        void *d;
        u32 k2;
        void **pd;
        s16 m2;
        s16 mid;
        M735MOTENT *pos;

        d = HuDataSelHeapReadNum(key, 0x10000000, 2);
        mid = (s16)c->m.model;
        mot = Hu3DJointMotion(mid, d);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M735MOTENT *)*pd + c->motions.count;
        fn_1_29088((M784VEC *)(&c->motions), (void *)pos, 1, (void *)(&ent));
    }
}
#pragma dont_inline off

#pragma dont_inline on
void fn_1_28C1C(M735CHAR *c, u32 key, f32 a, f32 b, u32 flags)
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
    mot = fn_1_28F0C((M735MOTMODEL *)c, key);
    if (mot != target) {
        fn_1_270B8((M784MODELREC *)(&c->m), 0x40000002);
        e3 = (s16)(s32)c->m.model;
        Hu3DMotionShiftSet(e3, (s16)mot, b, a, flags);
        e4 = (s16)(s32)c->m.model;
        Hu3DMotionShiftSpeedSet(e4, 1.0f);
    }
}
#pragma dont_inline off

#pragma dont_inline on
void fn_1_28B28(M735CHAR *c, u32 key, s32 attr)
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
    mot = fn_1_28F0C((M735MOTMODEL *)c, key);
    if (mot != cur) {
        e1 = (s16)(s32)c->m.model;
        Hu3DMotionSet(e1, (s16)mot);
        e2 = (s16)(s32)c->m.model;
        Hu3DMotionSpeedSet(e2, 1.0f);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_270F0((M784MODELREC *)(&c->m), resetBits);
        fn_1_270B8((M784MODELREC *)(&c->m), setBits);
    }
}
#pragma dont_inline off

/* fn_1_28D30 @ 0x28D30 */
/* Overlays a motion on the model and sets its speed. */
#pragma dont_inline on
void fn_1_28D30(M735CHAR *c, u32 key)
{
    s16 mdl = (s16)(s32)c->m.model;
    s16 mdl2;

    Hu3DMotionOverlaySet(mdl, fn_1_28F0C((M735MOTMODEL *)c, key));
    mdl2 = (s16)(s32)c->m.model;
    Hu3DMotionOverlaySpeedSet(mdl2, 1.0f);
}
#pragma dont_inline off

#pragma dont_inline on
void fn_1_28DA8(M735CHAR *c, u32 key, u32 attr)
{
    s16 mdl = (s16)(s32)c->m.model;
    s16 mdl2;

    Hu3DMotionShapeSet(mdl, fn_1_28F0C((M735MOTMODEL *)c, key));
    mdl2 = (s16)(s32)c->m.model;
    Hu3DMotionShapeSpeedSet(mdl2, 1.0f);
    fn_1_270F0((M784MODELREC *)(&c->m), 0x400001C0);
    fn_1_270B8((M784MODELREC *)(&c->m), attr & 0x400001C0);
    if (((attr & ~0x40000000U) & 0x40000100U) != 0) {
        fn_1_27FDC((M784MODELREC *)(&c->m), fn_1_281E0((M784MODELREC *)(&c->m)));
    }
}
#pragma dont_inline off

/* fn_1_28E78 (m784 twin fn_1_14B5C) */
#pragma dont_inline on
void fn_1_28E78(M784CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_28F0C((M735MOTMODEL *)c, key), attr);
}

/* fn_1_28EB4 @ 0x28EB4 */
/* True when the model's motion shift id is negative (no shift active). */
s32 fn_1_28EB4(MODELREC *volatile thisP)
{
    s16 id = (s16)thisP->model;

    return Hu3DMotionShiftIDGet(id) < 0;
}

/* fn_1_28EF8 (m784 twin fn_1_14DD8) */
u32 fn_1_28EF8(M784MOTENT *e, u32 key)
{
    return e->key == key;
}

#pragma optimization_level 0
#pragma optimization_level reset
s16 fn_1_28F0C(M735MOTMODEL *c, u32 volatile key)
{
    /* stack objects, highest slot first */
    M735BIND b2;
    M735BIND b1;
    M708MOTENT ent;
    u8 (*volatile fnslot)(M708MOTENT *, u32);
    u32 volatile kslot;
    M708MOTENT *volatile first0;
    M708MOTENT *volatile last0;
    M708MOTENT *volatile pos0;
    s16 volatile motslot;
    struct {
        s16 v;
    } midslot; /* the model id, kept in a stack object */
    M708MOTENT *first;
    M708MOTENT *it;
    M708MOTENT *last;
    u32 k2;
    M708MOTENT **pd1;
    M708MOTENT **pd2;
    M708MOTENT **pd3;
    M708MOTENT **pd4;
    M708MOTENT *back;
    u32 k1;
    M708MOTENT *found;
    s16 mot;
    void *d;
    u32 arg;

    pd1 = (M708MOTENT **)&c->motions.data;
    first0 = *pd1;
    first = first0;
    pd2 = (M708MOTENT **)&c->motions.data;
    last0 = *pd2 + c->motions.count;
    last = last0;
    fnslot = (u8 (*)(M708MOTENT *, u32))fn_1_28EF8;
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
        midslot.v = (s16)c->model;
        mot = Hu3DJointMotion(midslot.v, d);
        motslot = (s16)mot;
        kslot = k2;
        ent.key = kslot;
        ent.mot = (s16)motslot;
        pd3 = (M708MOTENT **)&c->motions.data;
        pos0 = *pd3 + c->motions.count;
        fn_1_29088((M735VEC *)(&c->motions), (M735MOTENT *)pos0, 1, (M735MOTENT *)(&ent));
        pd4 = (M708MOTENT **)&c->motions.data;
        back = *pd4 + c->motions.count - 1;
        return back->mot;
    }
    return (s16)(s32)first->mot;
}
#pragma optimization_level 0
#pragma optimization_level reset

/* fn_1_29088 (m784 twin fn_1_14FF8) */
#pragma dont_inline off


/* fn_1_29088 (m784 twin fn_1_14FF8) */
void fn_1_29088(M784VEC *v, M784MOTENT *volatile pos, u32 n, M784MOTENT *val)
{
    M784MOTENT *val2;
    M784MOTENT *end;
    M784MOTENT *p;
    M784MOTENT *p1;
    M784MOTENT *q1;
    M784MOTENT *q2;
    M784MOTENT *pf;
    M784MOTENT *r19;
    M784MOTENT *r18;
    M784MOTENT *r17;
    M784MOTENT *q;
    M784VEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M784MOTENT *volatile pe;
    volatile u32 newCount;
    M784MOTENT *volatile oldEnd;
    volatile u32 kk;
    M784VEC *volatile vp;
    M784VEC *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M784MOTENT *volatile bs;
    M784MOTENT *volatile bd;


    M784MOTENT *volatile rl1;
    M784MOTENT *volatile rl2;
    M784MOTENT *volatile rl3;
    void *volatile dl;
    M784MOTENT *volatile t_c0;
    M784MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M784VEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M784VEC *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M784MOTENT *volatile t_90;
    M784MOTENT *volatile t_8c;
    M784MOTENT *volatile t_88;
    M784MOTENT *volatile t_84;
    M784MOTENT *volatile t_80;
    M784MOTENT *volatile t_7c;
    M784MOTENT *volatile t_78;
    M784MOTENT *volatile t_74;
    M784MOTENT *volatile t_70;
    M784MOTENT *volatile t_6c;
    M784MOTENT *volatile t_68;
    M784MOTENT *volatile t_64;
    M784MOTENT *volatile t_60;
    M784VEC *volatile t_5c;
    M784VEC *volatile t_58;
    M784VEC *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M784MOTENT *volatile t_44;
    void **volatile t_40;
    M784MOTENT *volatile t_3c;
    M784MOTENT *volatile t_38;
    M784MOTENT *volatile t_34;
    M784MOTENT *volatile t_30;
    M784MOTENT *volatile t_2c;
    M784MOTENT *volatile t_28;
    M784MOTENT *volatile t_24;
    M784MOTENT *volatile t_20;
    M784MOTENT *volatile t_1c;
    M784MOTENT *volatile t_18;
    M784MOTENT *volatile t_14;
    M784MOTENT *volatile t_10;
    M784MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_1F70);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = &v->data;
        t_90 = (M784MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                M735_MOTENT_CONSTRUCT(p1, val, t_8c, t_88, t_84, t_80, r19);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                M735_MOTENT_CONSTRUCT(p1, q1, t_7c, t_78, t_74, t_70, r18);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                M735_MOTENT_CONSTRUCT(pe, q2, t_6c, t_68, t_64, t_60, r17);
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
            fprintf(&__files[2], lbl_1_data_1F8D);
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
        t_3c = (M784MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            M735_MOTENT_CONSTRUCT(p, q, t_38, t_34, t_30, t_2c, rl1);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            M735_MOTENT_CONSTRUCT(p, val, t_28, t_24, t_20, t_1c, rl2);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            M735_MOTENT_CONSTRUCT(p, q, t_18, t_14, t_10, t_0c, rl3);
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
        fn_1_2974C(&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            OpDelete(dl);
        }
    }
}

#pragma dont_inline on

/* fn_1_296C0 (m784 twin fn_1_15630) */
M784VEC *fn_1_296C0(M784VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_2974C(v);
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

/* fn_1_2974C (m784 twin fn_1_156BC) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_2974C {
extern "C" void fn_1_2974C(__vector<__words<2> > *self)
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


/* fn_1_297A8 (m784 twin fn_1_206CC) */
#pragma dont_inline on
void fn_1_297A8(M784MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}

/* fn_1_2981C (m784 twin fn_1_20740) */
void fn_1_2981C(M784MT *r, u32 *key, u32 len)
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

/* fn_1_299E0 (m784 twin fn_1_20904) */
#pragma dont_inline off
u32 fn_1_299E0(M784MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_10A8[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_10A8[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_10A8[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}

/* fn_1_29B6C (m784 twin fn_1_20A90) */
u32 fn_1_29B6C(M784MT *r)
{
    return fn_1_299E0(r) >> 1;
}

/* fn_1_29D04 (m784 twin fn_1_20C28) */
f32 fn_1_29D04(M784MT *r)
{
    return fn_1_299E0(r) * 2.3283064e-10f;
}

/* fn_1_29EC8 (m784 twin fn_1_20C28) */
f32 fn_1_29EC8(M784MT *r)
{
    return fn_1_299E0(r) * 2.3283064e-10f;
}

/* fn_1_2A08C (m784 twin fn_1_20FB0) */
f32 fn_1_2A08C(M784MT *r)
{
    return (0.5f + fn_1_299E0(r)) * 2.3283064e-10f;
}

/* fn_1_2A260 (m784 twin fn_1_21184) */
f64 fn_1_2A260(M784MT *r)
{
    u32 a = fn_1_299E0(r) >> 5;
    u32 b = fn_1_299E0(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}

/* fn_1_2A5D8 (m784 twin fn_1_214FC) */
f32 fn_1_2A5D8(M784MT *r)
{
    u32 v = fn_1_299E0(r) >> 9;

    return v * 1.1920929e-7f;
}

/* RandSeed (m784 twin RandSeed) */
#pragma dont_inline on
void RandSeed(u32 seed)
{
    fn_1_297A8(&lbl_1_bss_1D0, seed);
}

/* fn_1_2A7D8 (m784 twin RandNext) */
s32 fn_1_2A7D8(void)
{
    return fn_1_29B6C(&lbl_1_bss_1D0);
}

/* RandMod (m784 twin RandMod) */
s32 RandMod(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_29B6C(&lbl_1_bss_1D0) % n;
    }
    return r;
}

/* fn_1_2A85C (m784 twin RandNext) */
s32 fn_1_2A85C(void)
{
    fn_1_2A5D8(&lbl_1_bss_1D0);
}

/* fn_1_2A884 (m784 twin fn_1_22CAC) */
f32 fn_1_2A884(f32 scale)
{
    return scale * fn_1_2A260(&lbl_1_bss_1D0);
}

/* fn_1_2A8BC (m784 twin fn_1_22CE4) */
f32 fn_1_2A8BC(f32 a, f32 b)
{
    return a + (b - a) * fn_1_29D04(&lbl_1_bss_1D0);
}

/* fn_1_2A90C (m784 twin fn_1_22D34) */
void fn_1_2A90C(void)
{
    fn_1_297A8(&lbl_1_bss_1D0, 5489);
}
