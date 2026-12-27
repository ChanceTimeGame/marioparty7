#include "dolphin.h"
#include "game/audio.h"
#include "game/board/opening_ext.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/pad.h"
#include "game/gamework.h"
#include "game/mgactor.h"
#include "game/mgdata.h"
#include "game/mgtimer.h"
#include "game/mic.h"
#include "game/object.h"
#include "game/wipe.h"
#include "game/window.h"
#include "math.h"
#include "string.h"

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

struct M730Vec_s;

struct M730EvMap_s;

struct M730EvNode_s;

/* Timer wrapper object (bss_58): fn_1_B798 builds it with a 0x708 frame MgTimer. */
typedef struct M730Timer_s M730TIMER; /* defined after M730DELEGATE */

/* Small vector of ints used to pick a random slot (fn_1_4B94 inserts). */
typedef struct M730IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M730INTVEC;

/* Derived game object (size 0x378): shell at +0, thread at +0x30, event broadcaster at +0x368. */
typedef struct M730Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30];
    /* 0x368 */ void *broadcasterVtbl;
    /* 0x36C */ u8 broadcasterFlag;
    /* 0x370 */ void *broadcasterData;
    /* 0x374 */ u8 pad374[4];
} M730GAME;

typedef struct M730Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M730DELEGATE;

/* Assigning a member function pointer copies it through a temporary. */
#define M730_SET_CB(dst, src) \
    do { \
        M730DELEGATE cbTmp = (src); \
        (dst) = cbTmp; \
    } while (0)

/* Message passed to the per-class state handlers; the type is at +4. */
typedef struct M730Msg_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 type;
} M730MSG;

/* Timer wrapper object (bss_58, size 0x2C). The broadcaster base is at +0, the engine base object at +4. */
struct M730Timer_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl0C;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ MGTIMER *timer;
    /* 0x18 */ u8 started; /* set once elapsed passes 270 (the MgTimer is then switched on) */
    /* 0x19 */ u8 unk19;
    /* 0x1C */ f32 elapsed; /* frames/60 since the state started (compared with 270) */
    /* 0x20 */ M730DELEGATE cb;
};

/* Base class constructors/destructors (other slices). */
extern int printf(const char *fmt, ...);

struct M730Look_s;

struct M730Pose_s;

struct M730Emitter_s;

typedef struct M730ModelRec_s {
    /* 0x00 */ s16 model;
} M730MODELREC;

/* Scale node of a cell model (fn_1_1F604 returns it): only the scale vector is touched. */
typedef struct M730Node_s {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ f32 sx;
    /* 0x2C */ f32 sy;
    /* 0x30 */ f32 sz;
} M730NODE;

/* One cell of the model set grid (0x38 bytes): a model with a velocity, a position and a home position. */
typedef struct M730Cell_s {
    /* 0x00 */ M730MODELREC *mdl;
    /* 0x04 */ Vec vel;
    /* 0x10 */ Vec pos;
    /* 0x1C */ Vec home;
    /* 0x28 */ u8 pad28[0xC];
    /* 0x34 */ M730NODE *node;
} M730CELL;

/* Model set singleton (bss_28, size 0x670): 3 sets of 4 models (rec = camera models) and a 4 x 6 grid with delegate. */
typedef struct M730ModelSet_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ void *vtbl10;
    /* 0x014 */ M730MODELREC *bg;
    /* 0x018 */ M730MODELREC *rec[4];
    /* 0x028 */ M730MODELREC *rec2[4];
    /* 0x038 */ M730MODELREC *marks[4][6];
    /* 0x098 */ u8 pad98[0xF8 - 0x98];
    /* 0x0F8 */ s32 arr[4][2];
    /* 0x118 */ s32 timer;
    /* 0x11C */ M730CELL cells[4][6];
    /* 0x65C */ u8 pad65C[4];
    /* 0x660 */ s32 sound;
    /* 0x664 */ M730DELEGATE cb;
} M730MODELSET;

/* Marker (size 0x78): a textured quad that follows one entity and fades in when it is close to a row. */
typedef struct M730Mark_s {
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
    /* 0x6C */ M730DELEGATE cb;
} M730MARK;

/* View (size >= 0x20C): the 4 split-screen cameras, their viewport slide-in and a state delegate. */
typedef struct M730View_s {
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
    /* 0x200 */ M730DELEGATE cb;
} M730VIEW;

void fn_1_1AF8(M730VIEW *thisP);

/* Particle effect base (size 0x40): one Hu3D particle model; +0x18 is its HU3D_PARTICLE. */
typedef struct M730Particle_s {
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
} M730PARTICLE;

/* Emitter (size 0x9C): particle base plus a state delegate at +0x78 and per-row config. */
struct M730Emitter_s {
    /* 0x00 */ M730PARTICLE p;
    /* 0x40 */ u8 pad40[0x74 - 0x40];
    /* 0x74 */ void *vtbl74;
    /* 0x78 */ M730DELEGATE cb;
    /* 0x84 */ s32 unk84;
    /* 0x88 */ u8 pad88[4];
    /* 0x8C */ s32 cfg;
    /* 0x90 */ s32 index; /* row index inside the player's group */
    /* 0x94 */ s32 group; /* player/camera group */
    /* 0x98 */ s32 flag;
};

typedef struct M730Emitter_s M730EMITTER;

/* ===== Slice 0x2EDC-0x62D4 ===== */
/* Particle class vtable (object +8); entry 0x14 is the per-frame hook. */
typedef struct M730PVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *(*dtor)(void *obj, s32 del);
    /* 0x0C */ void (*tick)(void *obj);
    /* 0x10 */ void (*respawn)(void *obj, HU3D_PARTICLE_DATA *data);
    /* 0x14 */ void (*hook)(void *obj, HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
} M730PVTBL;

#define M730_PVTBL(obj) ((M730PVTBL *)((M730PARTICLE *)(obj))->vtbl)

struct M730Ring_s;

/* Ring particle effect: particles circle around the centre and fade out (size 0x80). */
typedef struct M730Ring_s {
    /* 0x00 */ M730PARTICLE p;
    /* 0x40 */ s32 unk40;
    /* 0x44 */ s32 maxCnt;
    /* 0x48 */ s32 group;
    /* 0x4C */ u8 pad4C[0x64 - 0x4C];
    /* 0x64 */ f32 unk64;
    /* 0x68 */ f32 radius; /* step along the circle per frame */
    /* 0x6C */ u8 pad6C[0x74 - 0x6C];
    /* 0x74 */ M730DELEGATE cb;
} M730RING;

struct M730Player_s;

struct M730StateObj_s;

typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;

extern FILESTUB __files[];

extern int fprintf(FILESTUB *file, const char *fmt, ...);

extern void fn_800F6464(void); /* abort */

#define M730_VEC_MAX 0x3FFFFFFF

/* Singleton destructors/constructors for the game data holder (bss_5C): two vectors, one at +0 and one at +0xC. */
typedef struct M730GameData_s {
    /* 0x00 */ M730INTVEC vecA;
    /* 0x0C */ M730INTVEC vecB;
} M730GAMEDATA;

/* Game state object (size 0x508): rows of the 4 x 6 grid, per-player counters and the state delegate. */
typedef struct M730StateObj_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ void *vtbl10;
    /* 0x014 */ M730INTVEC vec;
    /* 0x020 */ u8 pad20[0x160 - 0x20];
    /* 0x160 */ s32 unk160;
    /* 0x164 */ s32 landed;
    /* 0x168 */ s32 count[4];
    /* 0x178 */ s32 flag[4];
    /* 0x188 */ s32 aux[4];
    /* 0x198 */ s32 picked;
    /* 0x19C */ u8 rows[0x4FC - 0x19C];
    /* 0x4FC */ M730DELEGATE cb;
} M730STATEOBJ;

struct M730Ctrl_s;

struct M730Player_s;

/* Controller vtable (human 0x2C byte and AI 0x50 byte controllers share the layout). */
typedef struct M730CtrlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct M730Ctrl_s *(*dtor)(struct M730Ctrl_s *ctrl, s16 del);
    /* 0x0C */ void (*msg)(struct M730Ctrl_s *ctrl, M730MSG *msg);
    /* 0x10 */ void (*update)(struct M730Ctrl_s *ctrl, struct M730Player_s *player);
} M730CTRLVTBL;

/* Controller: what the player update reads. The human controller copies the pad each frame; the AI one fills
 * the same fields from its state machine (delegate +0x44). */
typedef struct M730Ctrl_s {
    /* 0x00 */ M730CTRLVTBL *vtbl;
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
    /* 0x44 */ M730DELEGATE cb;
} M730CTRL;

/* Player controller object (size 0x88): a character model, an input source and a state delegate. */
typedef struct M730Player_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ u8 inp[4];
    /* 0x14 */ M730MODELREC chr; /* character model handle: first field is the Hu3D id */
    /* 0x16 */ u8 pad16[0x28 - 0x16];
    /* 0x28 */ void *vtbl28;
    /* 0x2C */ M730CTRL *ctrl; /* AI (0x50) or human (0x2C) controller with a virtual destructor */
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
    /* 0x6C */ M730MODELREC *mdl;
    /* 0x70 */ char *hookA;
    /* 0x74 */ char *hookB;
    /* 0x78 */ s32 timer;
    /* 0x7C */ M730DELEGATE cb;
} M730PLAYER;

/* Holder of a controller pointer: deletes the controller, then itself. */
typedef struct M730CtrlHolder_s {
    M730CTRL *ctrl;
} M730CTRLHOLDER;

/* One entry per camera bit: the range a sound pans over. */
typedef struct M730SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M730SNDVIEW;

/* Value range lo..hi, distance range near..far. */
typedef struct M730Range_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 far;
    /* 0xC */ f32 near;
} M730RANGE;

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

typedef struct M730Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M730LOOK;

/* Iterator of the sprite cache (std::map::iterator, by value). */
typedef struct SprIter_s {
    SPRNODE *n;
} SPRITER;

/* Child deleters of the tree erase. */
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_13060(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_13060(m, (c)->right); \
    } \
    fn_1_134C8(m); \
    fn_1_13CD0(m, &(c)->pair); \
    fn_1_13CA8(fn_1_134C0(m), (c), 1);

#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_134C8(m); \
    fn_1_134C0(m); \
    fn_1_1406C(b);

#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_13CA4(m); \
    fn_1_13CA0(&m->root); \
    fn_1_1406C(a);

#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))

/* ===== Slice 0x1186C-0x146FC: camera look helpers, camera solver, vector templates (same code as m782DLL) ===== */
/* std::vector<T> layout used by the camera solver: capacity, size, buffer. */
typedef struct M730Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M730VEC;

/* Line segment of the spark generator: start and direction. */
typedef struct M730Seg_s {
    /* 0x00 */ Vec a;
    /* 0x0C */ Vec b;
} M730SEG; /* size 0x18 */

/* One bomb of the field: its name, the object and the two neighbour tile indices (-1 = none). */
typedef struct M730Bomb_s {
    /* 0x00 */ char name[8];
    /* 0x08 */ u8 *obj;
    /* 0x0C */ s32 tileA;
    /* 0x10 */ s32 tileB;
} M730BOMB;

typedef struct M730CamEnt_s {
    /* 0x00 */ Vec a; /* current position */
    /* 0x0C */ Vec b; /* up */
    /* 0x18 */ Vec c; /* current target */
    /* 0x24 */ Vec d; /* goal position */
    /* 0x30 */ Vec e; /* goal target */
} M730CAMENT;

/* Camera solver object (0x78): result, view matrix, two vectors. Built by fn_1_124C8. */
typedef struct M730Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M730VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M730VEC b; /* f32[] sphere radii */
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
} M730SOLVE;

extern void fn_1_4B94(M730VEC *v, void **pos, u32 n, void **val);

/* A sphere the camera solver has to keep in view: center and radius. */
typedef struct M730Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M730SPHERE;

/* Screen layout the solver fits into: size, margins (left, right, top, bottom), fov and two bias values. */
typedef struct M730Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M730VPORT;

/* ---- Camera pose / camera motion wrappers ---- */
/* Camera pose: position and orientation quaternion. */
typedef struct M730Pose_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Quaternion q;
} M730POSE;

/* Camera motion object: a model record (s16 handle at +0) with a base object at +4 and a camera motion id. */
typedef struct M730CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} M730CAMMOTION;

/* Char model wrapper: model id, char id, cache of created motions. */
typedef struct M730Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M730VEC motions;
} M730CHAR;

struct M730Vec_s;

/* ===== Slice 0x146FC-0x16FD0: char motion cache, event hub (same code as m782DLL, shifted by 0x2948) ===== */
/* C++ pointer-to-member-function: this adjustment, vtable offset (-1 = non-virtual), function. */
typedef struct M730Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M730PTMF;

/* A ptmf bound to an object (what a member-function functor stores). */
typedef struct M730Bound_s {
    /* 0x0 */ M730PTMF mfn;
    /* 0xC */ void *obj;
} M730BOUND;

/* Functor node (new'd, 0x14 bytes): calls obj->*mfn(arg). */
typedef struct M730Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M730BOUND bound;
} M730FUNCTOR;

/* One entry of the char motion cache: motion key and the created motion id. */
typedef struct M730MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M730MOTENT;

typedef struct M730KillFn_s {
    /* 0x0 */ void (*fn)(s16, u32);
    /* 0x4 */ s16 id;
} M730KILLFN;

/* Camera look with the bit flags the world class keeps behind it. */
typedef struct M730LookEx_s {
    /* 0x00 */ M730LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} M730LOOKEX;

/* bind2nd(fn, key) as copied around by find_if. */
typedef struct M730Bind_s {
    /* 0x0 */ u8 (*fn)(M730MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M730BIND;

/* Listener set node (std::set<M730FUNCTOR *>, 0x10 bytes). */
typedef struct M730FnNode_s {
    /* 0x0 */ struct M730FnNode_s *left;
    /* 0x4 */ struct M730FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M730FUNCTOR *key;
} FNNODE;

/* std::set layout: size, root (also the end() header), begin. The empty comparator byte overlaps begin. */
typedef struct M730FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;

/* map<s32, set>::value_type. */
typedef struct M730EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;

/* Event map node (0x1C bytes). */
typedef struct M730EvNode_s {
    /* 0x0 */ struct M730EvNode_s *left;
    /* 0x4 */ struct M730EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR pair;
} EVNODE;

/* std::map<s32, set> layout: size, root (also end()), comparator byte, begin. */
typedef struct M730EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE *begin;
} EVMAP;

/* An event: key plus two payload words. */
typedef struct M730EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M730EVMSG;

/* A queued event: due time follows the message. */
typedef struct M730QEnt_s {
    /* 0x0 */ M730EVMSG msg;
    /* 0xC */ f32 time;
} M730QENT;

/* The event hub (0x28 bytes, singleton lbl_1_bss_E8). */
typedef struct M730EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M730VEC queue; /* heap of M730QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M730EVHUB;

/* for_each functor: calls fn(element, arg). */
typedef struct M730Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} M730CALLER;

/* Result of set::insert: iterator and "inserted" flag. */
typedef struct M730FnIns_s {
    FNNODE *it;
    u8 ok;
} FNINS;

typedef struct M730EvIns_s {
    EVNODE *it;
    u8 ok;
} EVINS;

#define IT ((FNNODE **)itp)

/* Fire an event now: call every functor registered for its key. */
#define EV_FIRE(hub, mp) \
    { \
        EVNODE *it; \
        EVNODE *tmp; \
        EVNODE *end; \
        EVNODE *e0; \
        \
        fn_1_1E808(&tmp, &(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        end = e0; \
        if (it != end && (it->pair.set.size != 0)) { \
            FNSET *set = &it->pair.set; \
            M730CALLER f; \
            M730CALLER g; \
            M730CALLER ret; \
            FNNODE *i; \
            FNNODE *i0; \
            FNNODE *last; \
            \
            f.fn = (void *)fn_1_1DCE0; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_1E914(kp); \
            } \
            ret = g; \
        } else { \
            printf(lbl_1_data_1560, (mp)->key); \
        } \
    }

#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1F340(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1F340(s, (c)->right); \
    } \
    fn_1_215C8(fn_1_1F19C(s), &(c)->key); \
    fn_1_215A0(fn_1_1F194(s), (c), 1);

#define FN_ERASE2(b) \
    if ((b)->left != 0) { \
        FNNODE *c = (b)->left; \
        FN_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        FNNODE *c = (b)->right; \
        FN_ERASE3(c) \
    } \
    fn_1_1F19C(s); \
    fn_1_1F194(s); \
    fn_1_1406C(b);

#define FN_ERASE1(a) \
    if ((a)->left != 0) { \
        FNNODE *b = (a)->left; \
        FN_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        FNNODE *b = (a)->right; \
        FN_ERASE2(b) \
    } \
    fn_1_21590(s); \
    fn_1_2158C(&s->root); \
    fn_1_1406C(a);

#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1E9CC(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1E9CC(m, (c)->right); \
    } \
    fn_1_215F4(fn_1_1F1A8(m), &(c)->pair); \
    fn_1_215CC(fn_1_1F1A0(m), (c), 1);

#define EV_ERASE2(b) \
    if ((b)->left != 0) { \
        EVNODE *c = (b)->left; \
        EV_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        EVNODE *c = (b)->right; \
        EV_ERASE3(c) \
    } \
    fn_1_1F1A8(m); \
    fn_1_1D6B8(&(b)->pair, -1); \
    fn_1_1F1A0(m); \
    fn_1_1406C(b);

#define EV_ERASE1(a) \
    if ((a)->left != 0) { \
        EVNODE *b = (a)->left; \
        EV_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        EVNODE *b = (a)->right; \
        EV_ERASE2(b) \
    } \
    fn_1_2159C(m); \
    if (&(a)->pair != 0) { \
        fn_1_21494(&(a)->pair.set, -1); \
    } \
    fn_1_21598(&m->root); \
    fn_1_1406C(a);

#define FN_COPY3(c, s, par, fld) \
    c = fn_1_21730(fn_1_1F194(dst), 1, 0); \
    c->right = c->left = 0; \
    if ((s)->left != 0) { \
        c->left = fn_1_1FD94(dst, (s)->left); \
        fn_1_2050C(&c->left->parent, (u32)c); \
    } \
    if ((s)->right != 0) { \
        c->right = fn_1_1FD94(dst, (s)->right); \
        fn_1_2050C(&c->right->parent, (u32)c); \
    } \
    fn_1_216FC(fn_1_1F19C(dst), (s32 *)&c->key, (s32 *)&(s)->key); \
    fn_1_204B0(c, fn_1_204DC(s)); \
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
        FNNODE *tmp = fn_1_13F6C(0x10); \
        if (tmp == 0) { \
            fn_1_227C4(lbl_1_data_15C1); \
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
        M730FUNCTOR **kp = &p->key; \
        fn_1_1F19C(dst); \
        kp = fn_1_227BC(4, kp); \
        if (kp != 0) { \
            *kp = (s)->key; \
        } \
    } \
    { \
        u8 red = fn_1_204DC(s); \
        fn_1_20484(&p->parent, red != 0); \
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

/* Delayed event queue: vector<M730QENT> plus the comparator byte (std::priority_queue, min-heap on time). */
typedef struct M730PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M730QENT *data;
    /* 0xC */ u8 cmp;
} M730PQ;

#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;

/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMP(t, s)     (t).msg = (s)->msg;     (t).time = (s)->time;

/* ---- engine object registry: per type a list of live objects, plus per-type pre/post tick hooks ---- */
/* Circular list node at +0 of every registered object (sentinel heads are bare 8 byte nodes). */
typedef struct M730LNode_s {
    /* 0x0 */ struct M730LNode_s *next;
    /* 0x4 */ struct M730LNode_s *prev;
} LNODE;

/* Base of every engine object (see fn_1_1AE5C): list node, vtable (+8 dtor, +0xC update) and the type key. */
typedef struct M730Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M730OBJ;

/* Tile board (singleton bss_38, new(0x48), fn_1_5F64): registered object, listener, model 0x6C0001, the
 * 16 slot objects and the free slot list. */
typedef struct M730Board_s {
    /* 0x00 */ M730OBJ base;
    /* 0x10 */ void *listener; /* listener base: its vtable */
    /* 0x14 */ M730MODELREC unk14;
    /* 0x16 */ u8 unk16[2];
    /* 0x18 */ M730DELEGATE unk18;
    /* 0x24 */ M730INTVEC unk24;
    /* 0x30 */ M730INTVEC unk30;
    /* 0x3C */ s32 unk3C;
    /* 0x40 */ s32 unk40;
    /* 0x44 */ s32 unk44;
} M730BOARD;

typedef struct M730RegPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} REGPAIR;

/* std::map node (0x14 bytes). */
typedef struct M730RegNode_s {
    /* 0x0 */ struct M730RegNode_s *left;
    /* 0x4 */ struct M730RegNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ REGPAIR pair;
} REGNODE;

/* std::map<s32, T>: size, root (+4, also end()), comparator byte, begin. */
typedef struct M730RegMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ REGNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ REGNODE *begin;
} REGMAP;

/* Registry singleton (bss_14, built by fn_1_1AFA4): type -> list head, type -> pre hook, type -> post hook. */
typedef struct M730Reg_s {
    /* 0x00 */ REGMAP types;
    /* 0x10 */ REGMAP pre;
    /* 0x20 */ REGMAP post;
} M730REG;

typedef struct M730RegIns_s {
    REGNODE *it;
    u8 ok;
} REGINS;

/* Hook object (the sub10 secondary base): Hu3D hook model id at +0, vtable at +4 (+8 dtor, +0xC draw). */
typedef struct M730Hook_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ void **vtbl;
} M730HOOK;

/* Singly linked view of a list node (merge sort works on the next chain). */
typedef struct M730Lsn_s {
    struct M730Lsn_s *next;
} LSN;

typedef u8 (*LSNCMP)(LSN *, LSN *);

/* Mersenne twister state: 624 words and the index. */
typedef struct M730MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M730MT;

/* ===== Slice 0x1EE4C-0x20F84: char object / pad wrappers, s16 vector, rand wrappers ===== */
/* Char object: GwPlayerConf slot at +0, then the char motion wrapper. */
typedef struct M730CharObj_s {
    /* 0x0 */ s32 slot;
    /* 0x4 */ M730CHAR ch;
} M730CHROBJ;

/* std::vector<s16> layout. */
typedef struct M730S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M730S16VEC;

extern void *memmove(void *dst, const void *src, u32 n);

extern void *memcpy(void *dst, const void *src, u32 n);

#define CHROBJ ((M730CHROBJ *)p)

/* Vector with a raw buffer (capacity, size, buffer): the solver's Vec / f32 arrays. */
typedef struct M730SVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M730SVEC;

/* Camera focus node (0x1C): linked into the list at bss_178; val/flags are bitfields. */
typedef struct M730Focus_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 w;
    /* 0x10 */ s32 val : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
    /* 0x18 */ struct M730Focus_s *next;
} M730FOCUS;

typedef struct M730Flags_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ u32 val : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
} M730FLAGS;

/* ---- CModel: wrapper around a Hu3D model id (s16 at +0, -1 = none) ---- */
typedef struct M730Model_s {
    /* 0x0 */ s16 id;
} M730MODEL;

/* ---- CCharMotion: char model id (s32 at +4) ---- */
/* Vector of pointers (begin pointer at +8, element count at +4). */
typedef struct M730Vec_s_739 {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void **data;
} M730VEC_739;

/* Vector with a raw buffer pointer (void *data), as the char motion cache and event queue use it. */
typedef struct M730VecV_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void *data;
} M730VECV;

struct M730Model2_s;

/* Linear tween over limit + 1 steps from `from` to `to`. */
typedef struct M730Tween_s {
    /* 0x00 */ s32 limit;
    /* 0x04 */ s32 count;
    /* 0x08 */ f32 cur;
    /* 0x0C */ f32 from;
    /* 0x10 */ f32 to;
} M730TWEEN; /* size 0x14 */

typedef struct M730Model2_s {
    /* 0x00 */ M730MODEL m;
    /* 0x04 */ M730VECV motions;
    /* 0x10 */ f32 unk10;
} M730MODEL2;

/* Frash game state object (new(0x6C), fn_1_9C30, singleton bss_2C): the field model with its motion list, then
 * the game state. */
typedef struct M730Frash_s {
    /* 0x00 */ M730MODEL mdl;
    /* 0x02 */ u8 unk2[2];
    /* 0x04 */ M730VECV motions;
    /* 0x10 */ M730DELEGATE unk10;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ u8 unk20;
    /* 0x21 */ u8 unk21[3];
    /* 0x24 */ u8 *unk24;
    /* 0x28 */ u8 *unk28;
    /* 0x2C */ f32 unk2C;
    /* 0x30 */ f32 unk30;
    /* 0x34 */ s32 unk34;
    /* 0x38 */ M730INTVEC unk38;
    /* 0x44 */ M730MODELREC *unk44;
    /* 0x48 */ M730INTVEC unk48;
    /* 0x54 */ M730INTVEC unk54;
    /* 0x60 */ M730INTVEC unk60;
} M730FRASH;

/* Model marker hung on a hook of another model (new(0x2C), fn_1_BDE4): its model, a state callback, the owner
 * model and hook name, two child models and their offset and pitch. */
typedef struct M730Marker_s {
    /* 0x00 */ M730MODELREC mdl;
    /* 0x2 */ u8 unk2[2];
    /* 0x4 */ M730DELEGATE unk4;
    /* 0x10 */ void *unk10;
    /* 0x14 */ void *unk14;
    /* 0x18 */ M730MODELREC unk18;
    /* 0x1A */ M730MODELREC unk1A;
    /* 0x1C */ f32 unk1C;
    /* 0x20 */ f32 unk20;
    /* 0x24 */ f32 unk24;
    /* 0x28 */ f32 unk28;
} M730MARKER;

/* Character controller (new(0x44), fn_1_0, vtable lbl_1_data_40): registered object (type 4), char model with
 * its motion list, state callback, two owned models, position. */
typedef struct M730CharCtrl_s {
    /* 0x00 */ M730OBJ obj;
    /* 0x10 */ M730MODELREC mdl;
    /* 0x12 */ u8 unk12[2];
    /* 0x14 */ M730VECV motions;
    /* 0x20 */ M730DELEGATE unk20;
    /* 0x2C */ u8 unk2C;
    /* 0x2D */ u8 unk2D[3];
    /* 0x30 */ u8 *unk30;
    /* 0x34 */ u8 *unk34;
    /* 0x38 */ Vec unk38;
} M730CHARCTRL;

/* Board slot (new(0x38), fn_1_5D0, vtable lbl_1_data_30): registered object (type 3), slot model with its motion
 * list, state. */
typedef struct M730Slot_s {
    /* 0x00 */ M730OBJ obj;
    /* 0x10 */ M730MODELREC mdl;
    /* 0x12 */ u8 unk12[2];
    /* 0x14 */ M730VECV motions;
    /* 0x20 */ M730DELEGATE unk20;
    /* 0x2C */ s32 unk2C;
    /* 0x30 */ s32 unk30;
    /* 0x34 */ f32 unk34;
} M730SLOT;

/* Hit effect of a tile (new(0x18), fn_1_749C, vtable lbl_1_data_430): model, registered object (type 5). */
typedef struct M730HitEff_s {
    /* 0x00 */ M730MODELREC mdl;
    /* 0x02 */ u8 unk2[2];
    /* 0x04 */ M730OBJ obj;
    /* 0x14 */ void *unk14;
} M730HITEFF;

/* Char object base shared by the two player classes: GwPlayerConf slot and char, registered object, listener. */
/* Player with a pick controller (new(0x48), fn_1_7A58, vtable lbl_1_data_4D0). */
typedef struct M730PickPlayer_s {
    /* 0x00 */ M730CHROBJ chr;
    /* 0x18 */ M730OBJ obj;
    /* 0x28 */ void *listener;
    /* 0x2C */ void *unk2C;
    /* 0x30 */ M730DELEGATE unk30;
    /* 0x3C */ u8 *unk3C;
    /* 0x40 */ u8 unk40;
    /* 0x41 */ u8 unk41[3];
    /* 0x44 */ u8 *unk44;
} M730PICKPLAYER;

/* Player driving an MgPlayer (new(0x74), fn_1_8790, vtable lbl_1_data_594). */
typedef struct M730MgPlayer_s {
    /* 0x00 */ M730CHROBJ chr;
    /* 0x18 */ M730OBJ obj;
    /* 0x28 */ void *listener;
    /* 0x2C */ void *unk2C;
    /* 0x30 */ M730DELEGATE unk30;
    /* 0x3C */ MGPLAYER *unk3C;
    /* 0x40 */ u8 unk40;
    /* 0x41 */ u8 unk41[3];
    /* 0x44 */ Vec unk44;
    /* 0x50 */ Vec unk50;
    /* 0x5C */ Vec unk5C;
    /* 0x68 */ f32 unk68;
    /* 0x6C */ f32 unk6C;
    /* 0x70 */ u8 *unk70;
} M730MGPLAYER;

/* ---- Ranking: sort the player slots by team group (key = slot | grp << 16), then keep the slot ---- */
/* Comparator functor: compares against the pivot the pointer refers to. */
typedef struct M730ICmp_s {
    /* 0x0 */ u8 pad;
    /* 0x4 */ s32 *piv;
} M730ICMP;

#define M730_ISWAP(a, b)    \
    {                       \
        s32 swapTmp = *(a); \
        *(a) = *(b);        \
        *(b) = swapTmp;     \
    }

#define MODEL_DTOR(m) \
    if ((m) != 0) { \
        if ((m) != 0) { \
            fn_1_2856C((m), -1); \
        } \
    }

/* ---- Debug draw (debug.cpp): a hook model that collects lines, triangles, spheres and cylinders each frame and
 * draws them on top of the scene. Nothing in the shipped game queues anything, so it draws nothing. ---- */
typedef struct M730DbgLine_s {
    /* 0x0 */ u32 a; /* point index */
    /* 0x4 */ u32 b;
    /* 0x8 */ u32 color; /* colour index */
} M730DBGLINE; /* size 0xC */

typedef struct M730DbgTri_s {
    /* 0x0 */ u32 a;
    /* 0x4 */ u32 b;
    /* 0x8 */ u32 c;
    /* 0xC */ u32 color;
} M730DBGTRI; /* size 0x10 */

typedef struct M730DbgSphere_s {
    /* 0x0 */ u32 center;
    /* 0x4 */ u32 color;
    /* 0x8 */ f32 radius;
} M730DBGSPHERE; /* size 0xC */

typedef struct M730DbgCyl_s {
    /* 0x0 */ u32 a;
    /* 0x4 */ u32 b;
    /* 0x8 */ u32 color;
    /* 0xC */ f32 radius;
} M730DBGCYL; /* size 0x10 */

/* One cached display list. */
typedef struct M730DLEntry_s {
    /* 0x0 */ u32 key;
    /* 0x4 */ void *list;
    /* 0x8 */ u32 size;
} M730DLENTRY; /* size 0xC */

/* Display list cache: one buffer, carved into lists recorded on first use. */
typedef struct M730DLCache_s {
    /* 0x00 */ u8 *buf;
    /* 0x04 */ M730SVEC entries; /* M730DLENTRY */
    /* 0x10 */ u8 *cur;
    /* 0x14 */ u32 left;
} M730DLCACHE; /* size 0x18 */

typedef struct M730Debug_s {
    /* 0x00 */ M730MODEL model;
    /* 0x04 */ Mtx base;
    /* 0x34 */ M730SVEC points; /* Vec */
    /* 0x40 */ M730SVEC colors; /* GXColor */
    /* 0x4C */ M730SVEC lines; /* M730DBGLINE */
    /* 0x58 */ M730SVEC tris; /* M730DBGTRI */
    /* 0x64 */ M730SVEC spheres; /* M730DBGSPHERE */
    /* 0x70 */ M730SVEC cylinders; /* M730DBGCYL */
    /* 0x7C */ M730DLCACHE *dl;
} M730DEBUG; /* size 0x80 */

/* ported types */
/* ported types */
typedef struct M730Broadcaster_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ void *tree;
} M730BCAST;

typedef struct M730BcPair_s {
    s32 key;
    M730FUNCTOR *f;
} BCPAIR;

typedef struct M730BcNode_s {
    /* 0x0 */ struct M730BcNode_s *left;
    /* 0x4 */ struct M730BcNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ BCPAIR pair;
} BCNODE;

typedef struct M730BcMap_s {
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

typedef struct M730FVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ M730FUNCTOR *(*dtor)(M730FUNCTOR *f, s16 del);
    /* 0xC */ void (*call)(M730FUNCTOR *f, s32 *ev);
} M730FVTBL;

typedef struct M730Wrap_s {
    /* 0x0 */ f32 min;
    /* 0x4 */ f32 max;
    /* 0x8 */ f32 len;
    /* 0xC */ f32 val;
} M730WRAP;

/* Virtual stick: turns a world direction into camera-relative stick input, fed to MgPlayerPadSet. */
typedef struct AngleObj_s {
    /* 0x00 */ u16 id; /* camera bit */
    /* 0x04 */ M730WRAP dir; /* stick angle, wrapped */
    /* 0x14 */ f32 stkX;
    /* 0x18 */ f32 stkY;
    /* 0x1C */ u32 btnDown;
    /* 0x20 */ u32 btn;
} ANGLEOBJ;

typedef struct M730Node_s_777 {
    /* 0x0 */ struct M730Node_s_777 *next;
    /* 0x4 */ struct M730Node_s_777 *prev;
} M730NODE_777;

/* ---- CCharMotion: char model id (s32 at +4) ---- */
/* Vector of pointers (begin pointer at +8, element count at +4). */
typedef struct M730Vec_s_777 {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void **data;
} M730VEC_777;

typedef u8 (*M730CMP)(f32 *, f32 *);

#define M730_SWAP(a, b)      \
    {                        \
        f32 *swapTmp = *(a); \
        *(a) = *(b);         \
        *(b) = swapTmp;      \
    }

/* Ripple manager (singleton in bss_54): at most 40 ripples. */
typedef struct M730RippleMgr_s {
    /* 0x00 */ M730NODE_777 node;
    /* 0x08 */ void *vt;
    /* 0x0C */ s32 type;
    /* 0x10 */ M730MODEL model;
    /* 0x14 */ void *vt2;
    /* 0x18 */ M730VEC_777 vec;
} M730RIPPLEMGR;

/* ---- Splash effect object (size 0x40): base, char motion, model, position ---- */
/* Wrapping phase value: range [lo, hi), width hi - lo, current value (fn_1_7194 ctor). */
typedef struct M730Wrap_s_777 {
    /* 0x0 */ f32 lo;
    /* 0x4 */ f32 hi;
    /* 0x8 */ f32 range;
    /* 0xC */ f32 cur;
} M730WRAP_777;

#define M730_WRAP(out, w, t)                                     \
    do {                                                         \
        if ((t) < (w)->lo) {                                     \
            (out) = (w)->hi - (f32)fmod((w)->lo - (t), (w)->range); \
        } else if ((t) >= (w)->hi) {                             \
            (out) = (w)->lo + (f32)fmod((t) - (w)->hi, (w)->range); \
        } else {                                                 \
            (out) = (t);                                         \
        }                                                        \
    } while (0)

/* Object with only a vtable pointer. */
typedef struct M730VObj_s {
    /* 0x0 */ void *vtbl;
} M730VOBJ;

/* Per-run state of the game object (new(0x44), stored at game +0x37C). */
typedef struct M730RunState_s {
    /* 0x00 */ u8 unk0[0x30];
    /* 0x30 */ s32 base;
    /* 0x34 */ void *timer;
    /* 0x38 */ u8 sub[4];
    /* 0x3C */ s32 pending; /* number of requests still being processed */
    /* 0x40 */ u8 started;
    /* 0x41 */ u8 finishing;
    /* 0x42 */ u8 pad42[2];
} M730RUNSTATE;

/* Game object (new(0x380)): vtable, the game thread at +0x30 and the per-run state at +0x37C. */
typedef struct M730GameObj_s {
    /* 0x000 */ void *vtbl;
    /* 0x004 */ u8 unk4[0x2C];
    /* 0x030 */ u8 thread[0x338];
    /* 0x368 */ u8 broadcaster[4];
    /* 0x36C */ M730BCAST cbA;
    /* 0x374 */ M730BCAST cbB;
    /* 0x37C */ M730RUNSTATE *run;
} M730GAMEOBJ;

typedef struct M730CbOwner_s {
    /* 0x00 */ u8 unk0[4];
    /* 0x04 */ M730DELEGATE cbTable;
    /* 0x10 */ void *target;
} M730CBOWNER;

/* Offset accessor for objects whose layout is only partly known. */
#define M730_AT(T, p, off) (*(T *)((u8 *)(p) + (off)))

/* One byte of packed flags, most significant bit first. */
typedef struct M730Bits_s {
    u8 b7 : 1;
    u8 b6 : 1;
    u8 b5 : 1;
    u8 b4 : 1;
    u8 b3 : 1;
    u8 b2 : 1;
    u8 b1 : 1;
    u8 b0 : 1;
} M730BITS;
#define M730_BITS(obj, off) ((M730BITS *)((u8 *)(obj) + (off)))

/* State machine object: the current state is a bound member function pointer. */
typedef struct M730SmObj_s {
    /* 0x00 */ u8 unk0[0x18];
    /* 0x18 */ M730DELEGATE cb18;
    /* 0x24 */ u8 unk24[0x1C];
    /* 0x40 */ u8 flags;
} M730SMOBJ;

/* ---- declarations ---- */
extern void fn_1_10030(s32 layout);
extern s32 fn_1_10458(u16 mask, Vec *pos);
extern s16 fn_1_105DC(u16 mask, Vec *pos);
extern void fn_1_10874(u16 mask, Vec *pos, s32 *vol, s32 *pan);
extern M730VIEW *fn_1_10A4(M730VIEW *thisP, s16 del);
extern void fn_1_10C54(u16 mask, s32 id, Vec *pos);
extern void fn_1_10F14(u16 mask, s32 id, Vec *pos, u16 delay);
extern f32 fn_1_1100(M730TWEEN *t);
extern void fn_1_111DC(u16 mask, s32 id, Vec *pos);
extern void fn_1_115D4(u16 mask, s32 id, Vec *pos, u16 delay);
extern s16 fn_1_119D4(u16 mask, s32 id, Vec *pos);
extern void fn_1_11CA4(u16 mask, s32 charNo, Vec *pos);
extern void fn_1_11E0(M730TWEEN *t, f32 to, s32 limit);
extern s32 fn_1_11F64(u16 mask, s32 id, Vec *pos);
extern void fn_1_12104(u16 mask, s32 charNo, Vec *pos);
extern void fn_1_1224(M730TWEEN *t, f32 from, f32 to, s32 limit);
extern void fn_1_1229C(u16 mask, s32 charNo, Vec *pos);
extern s32 fn_1_1258(s32 frames);
extern s32 fn_1_126E8(s32 id, s16 pitch);
extern void fn_1_12720(void);
extern SPRCACHE *fn_1_127A0(SPRCACHE *m, s16 del);
extern void fn_1_12824(void);
extern ANIMDATA *fn_1_128C0(s32 id);
extern void fn_1_12980(void);
extern void fn_1_12A00(void);
extern void fn_1_12A9C(s32 *ids, s32 count);
extern ANIMDATA *fn_1_12B8C(s32 id);
extern void fn_1_12C68(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
extern SPRCACHE *fn_1_12DB0(SPRCACHE *m, s16 del);
extern SPRPAIR *fn_1_12E2C(SPRCACHE *m, s32 *key);
extern SPRNODE *fn_1_12F54(SPRNODE **out, SPRCACHE *m, s32 *key);
extern void fn_1_13060(SPRCACHE *m, SPRNODE *n);
extern void *fn_1_134C0(SPRCACHE *m);
extern void *fn_1_134C8(void *a);
extern void fn_1_134CC(SPRCACHE *m, u8 *cmp, u8 *cmp2);
extern SPRNODE *fn_1_1350C(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
extern void fn_1_13674(SPRNODE *x, SPRNODE *root);
extern void fn_1_13AB4(SPRNODE *x, SPRNODE **root);
extern void fn_1_13B7C(SPRNODE *x, SPRNODE **root);
extern M730VIEW *fn_1_13C44(M730VIEW *thisP, s16 del);
extern void fn_1_13CA0(void *a);
extern void fn_1_13CA4(void *a);
extern void fn_1_13CA8(void *alloc, void *p, s32 n);
extern void fn_1_13CD0(void *alloc, void *p);
extern void *fn_1_13CD4(s32 size);
extern void fn_1_13D58(void);
extern s32 fn_1_13E24(M730DELEGATE *m);
extern void *fn_1_13E4(void *thisP, s16 del);
extern u8 fn_1_13E54(M730DELEGATE *a, M730DELEGATE *b);
extern asm void fn_1_13E90(void);
extern asm void fn_1_13EC4(void);
extern asm void fn_1_13EF8(void);
extern asm void fn_1_13F20(void);
extern M730DELEGATE *fn_1_13F48(s32 adj, M730DELEGATE *src, M730DELEGATE *dst);
extern void *fn_1_13F6C(u32 size);
extern void *fn_1_13FEC(u32 size);
extern void fn_1_1406C(void *ptr);
extern void fn_1_140D0(void *ptr);
extern void *fn_1_14134(OPHEAP *h, HEAPBLK *blk, s32 size);
extern OPHEAP *fn_1_141C8(void *mem, s32 size);
extern void fn_1_14218(OPHEAP *h, void *p);
extern void fn_1_142FC(OPHEAP *h, HEAPBLK *blk);
extern void fn_1_14340(OPHEAP *h, void *base0, s32 size);
extern void *fn_1_143B8(OPHEAP *h, u32 n);
extern HEAPBLK *fn_1_14420(OPHEAP *h, s32 size);
extern ANGLEOBJ *fn_1_14478(ANGLEOBJ *o, u16 id, f32 v);
extern void *fn_1_1450C(M730VEC *v, s16 del);
extern void fn_1_14558(void *thisP, f32 x);
extern void fn_1_145C0(ANGLEOBJ *thisP, u32 btn);
extern void fn_1_145D0(ANGLEOBJ *thisP, u32 btn);
extern void fn_1_145E0(ANGLEOBJ *thisP);
extern void fn_1_145F0(ANGLEOBJ *thisP);
extern void fn_1_14600(ANGLEOBJ *thisP);
extern void fn_1_14610(ANGLEOBJ *thisP, Vec *dir, f32 power);
extern void fn_1_14840(ANGLEOBJ *thisP, MGPLAYER *player);
extern void fn_1_149DC(ANGLEOBJ *o);
extern void fn_1_14A28(M730MODELREC *thisP, f32 lvl);
extern f32 fn_1_14A64(M730WRAP *w, f32 target);
extern void fn_1_14AA0(M730WRAP *w, f32 target, f64 rate);
extern f32 fn_1_14B14(M730WRAP *w, f32 t);
extern f32 fn_1_14BB0(M730WRAP *w);
extern M730WRAP *fn_1_14BB8(M730WRAP *r, f32 a, f32 b, f32 v);
extern f32 fn_1_14D1C(M730WRAP *w, f32 a, f32 b);
extern void fn_1_14F34(M730LOOK *look, f32 pitch, f32 yaw);
extern void fn_1_14FF8(M730LOOK *look, f32 pitch);
extern void fn_1_15250(M730LOOK *look, f32 roll);
extern void fn_1_152BC(M730LOOK *look);
extern void fn_1_15318(M730LOOK *look, Vec *x, Vec *y, Vec *z);
extern void fn_1_153C0(M730LOOK *look, Mtx m);
extern void fn_1_15414(M730LOOK *look, Vec *v);
extern void fn_1_1547C(M730LOOK *look, Vec *d);
extern void fn_1_154D0(void *p);
extern void fn_1_15564(M730LOOK *look, Vec *pos);
extern void fn_1_155D0(M730LOOK *look, Vec *a, Vec *b, f32 t);
extern void fn_1_15688(M730CAMENT *e, u16 bit);
extern void fn_1_156C8(M730CAMENT *e, u16 bit);
extern void fn_1_15708(M730LOOK *look);
extern f32 fn_1_15740(M730LOOK *look, void *b, M730VEC *list);
extern M730SOLVE *fn_1_1580C(M730SOLVE *s, s16 del);
extern M730INTVEC *fn_1_158D8(M730INTVEC *thisP, s16 del);
extern M730INTVEC *fn_1_1596C(M730INTVEC *thisP, s16 del);
extern f32 fn_1_159F8(M730LOOK *look, void *b, void *target);
extern M730INTVEC *fn_1_15B34(M730INTVEC *thisP, s16 del);
extern M730INTVEC *fn_1_15BC8(M730INTVEC *thisP, s16 del);
extern void fn_1_15C54(M730SOLVE *s, M730LOOK *look, void *b, M730VEC *arr);
extern s32 fn_1_15CE4(M730SOLVE *s, M730LOOK *look, M730VEC *arr);
extern void fn_1_15EAC(M730SOLVE *s, void *b);
extern void fn_1_1604C(M730SOLVE *s);
extern void fn_1_16324(M730SOLVE *s);
extern void fn_1_163F8(M730SOLVE *s, void *b);
extern void fn_1_16708(M730SOLVE *s, M730LOOK *look);
extern void fn_1_167D0(M730VPORT *v);
extern void fn_1_16864(M730VPORT *v, u16 bit);
extern void fn_1_168DC(M730VPORT *v, u16 bit);
extern void fn_1_16934(M730VEC *v, u32 n, s32 *valp);
extern void fn_1_16A2C(M730VEC *v, u32 n);
extern void fn_1_16B60(M730VEC *v, u32 n);
extern void fn_1_16D84(M730LOOK *look, M730POSE *pose);
extern void fn_1_16E24(M730LOOK *look, M730POSE *pose);
extern void fn_1_16E88(M730LOOK *out, M730POSE *a, M730POSE *b, f32 t);
extern void fn_1_16F98(M730LOOK *out, M730LOOK *a, M730LOOK *b, f32 t);
extern M730FOCUS *fn_1_17108(M730FOCUS *p, s32 v);
extern M730FOCUS *fn_1_17180(M730FOCUS *dst, M730FOCUS *src);
extern M730FOCUS *fn_1_171C4(M730FOCUS *p, Vec *pos, s32 v);
extern M730FOCUS *fn_1_17258(M730FOCUS *p, Vec *pos, s32 v);
extern void fn_1_172F4(M730FOCUS *dst, M730FOCUS *src);
extern void fn_1_1735C(f32 *dst, f32 *src);
extern void fn_1_17380(f32 *dst, f32 *src);
extern void *fn_1_1739C(M730VEC *v, s16 del);
extern void fn_1_173F0(M730INTVEC *list, s32 idx);
extern void fn_1_174B0(M730INTVEC *vec, s32 value);
extern void fn_1_17570(M730FOCUS *p);
extern void fn_1_17590(void *node);
extern void fn_1_175CC(M730FLAGS *p, u32 v);
extern void fn_1_175DC(M730FLAGS *p);
extern void fn_1_175F0(M730FLAGS *p);
extern void fn_1_17604(M730FLAGS *p);
extern void fn_1_17618(M730FLAGS *p);
extern M730CAMMOTION *fn_1_1762C(M730CAMMOTION *thisP, s32 dataNum, u16 bit);
extern M730CAMMOTION * fn_1_176C4(void *this_, s16 del);
extern void fn_1_17754(M730CAMMOTION *thisP, u16 bit);
extern void fn_1_177E0(M730CAMMOTION *thisP, u16 bit);
extern void fn_1_1783C(M730CAMMOTION *thisP);
extern s32 fn_1_17890(M730CAMMOTION *thisP);
extern f32 fn_1_178C4(M730CAMMOTION *thisP);
extern void fn_1_1793C(void *this_);
extern asm void fn_1_1799C(void);
extern asm void fn_1_179A4(void);
extern M730MODELREC *fn_1_179AC(M730MODELREC *thisP, s16 del);
extern M730CHAR *fn_1_17A04(M730CHAR *c, s32 id, s32 arg);
extern void *fn_1_17A90(M730VEC *v, s16 del);
extern void *fn_1_17AF0(M730VEC *v, s16 del);
extern M730CHAR *fn_1_17B48(M730CHAR *c);
extern void * fn_1_17BA0(void *c_, s16 del);
extern void fn_1_17CB4(M730CHAR *c, s16 del, s32 id);
extern void fn_1_17CF8(M730CHAR *c, u32 key);
extern void fn_1_17D88(void *model, void *keys, s32 n);
extern void fn_1_17E40(M730CHAR *c, u32 key, u32 attr);
extern void fn_1_17F10(void *model, s32 anim, f32 a, f32 b, s32 flags);
extern void fn_1_18000(M730CHAR *c, u32 key, u16 attr);
extern void fn_1_1803C(M730CHAR *c, f32 time);
extern f32 fn_1_18078(M730CHAR *c);
extern f32 fn_1_180E4(M730CHAR *c);
extern u8 fn_1_18118(M730CHAR *c);
extern s32 fn_1_1815C(M730CHAR *c);
extern void fn_1_18198(M730CHAR *c, u32 key);
extern void fn_1_181EC(M730CHAR *c);
extern void fn_1_18234(M730CHAR *c);
extern u32 fn_1_1827C(M730MOTENT *e, u32 key);
extern s16 fn_1_18290(M730CHAR *c, u32 key);
extern void fn_1_18424(M730MOTENT *it, M730MOTENT *last, M730KILLFN *f);
extern void fn_1_1849C(M730VEC *v, void *posp, u32 n, void *valp);
extern void *fn_1_1864(M730VEC *v, s16 del);
extern M730VEC *fn_1_18AD4(M730VEC *v, s16 del);
extern void fn_1_18B60(M730VEC *v);
extern M730DEBUG *fn_1_18BBC(M730DEBUG *d, void *hook);
extern void *fn_1_18BC(void **thisP, s16 del);
extern void fn_1_18D10(M730DEBUG *d, Vec *a, Vec *b, u32 color);
extern void fn_1_18E34(M730DEBUG *d, M730DBGLINE *l);
extern void fn_1_18EA0(M730DEBUG *d, Vec *a, Vec *b, Vec *c, u32 color);
extern void fn_1_19020(M730DEBUG *d, M730DBGTRI *t);
extern void fn_1_190AC(M730DEBUG *d, Vec *center, f32 radius, u32 color);
extern void fn_1_19190(M730DEBUG *d, M730DBGSPHERE *s);
extern void *fn_1_1924(void *p, void *owner);
extern void fn_1_192F4(M730DEBUG *d, Vec *a, Vec *b, f32 radius, u32 color);
extern u8 fn_1_19424(f32 a, f32 b, f32 eps);
extern f32 fn_1_1945C(Mtx out, Vec *a, Vec *b);
extern void fn_1_195B4(M730DEBUG *d, M730DBGCYL *c);
extern void fn_1_19900(M730DEBUG *d);
extern void fn_1_19958(M730MODEL *model, Mtx mtx);
extern void fn_1_19B0(void);
extern void fn_1_19B4(void);
extern M730DEBUG **fn_1_1A288(M730DEBUG **h);
extern M730DEBUG **fn_1_1A420(M730DEBUG **h, s16 del);
extern void fn_1_1A5B4(void);
extern void fn_1_1A5B8(void);
extern void fn_1_1A5BC(void);
extern void fn_1_1A5C0(void);
extern void fn_1_1A5C4(void);
extern void fn_1_1A5C8(void);
extern void fn_1_1A5CC(Vec *v, f32 f, s32 flags);
extern void fn_1_1A5D0(void);
extern void *fn_1_1A5D4(M730VEC *v, s16 del);
extern void *fn_1_1A62C(M730VEC *v, s16 del);
extern void *fn_1_1A68C(M730VEC *v, s16 del);
extern void *fn_1_1A6E4(M730VEC *v, s16 del);
extern void *fn_1_1A744(M730VEC *v, s16 del);
extern void *fn_1_1A79C(M730VEC *v, s16 del);
extern void *fn_1_1A7FC(M730VEC *v, s16 del);
extern void *fn_1_1A854(M730VEC *v, s16 del);
extern void *fn_1_1A8B4(M730VEC *v, s16 del);
extern void *fn_1_1A90C(M730VEC *v, s16 del);
extern void *fn_1_1A96C(M730VEC *v, s16 del);
extern M730DEBUG **fn_1_1A9C4(M730DEBUG **h, s16 del);
extern void *fn_1_1AA4(u8 *thisP, s16 del);
extern M730VIEW *fn_1_1AB38(M730VIEW *thisP, s16 del);
extern void fn_1_1AB94(M730SVEC *v, u32 *pos, u32 n, u32 *val);
extern void fn_1_1B1B8(M730SVEC *v, u32 n);
extern void fn_1_1B3E4(M730VEC *v, Vec *pos, u32 n, Vec *val);
extern void fn_1_1B9D8(M730SVEC *v, M730DBGTRI *pos, u32 n, M730DBGTRI *val);
extern void fn_1_1BAC(M730LOOK *look);
extern void fn_1_1BFFC(M730VEC *v, Vec *pos, u32 n, Vec *val);
void fn_1_1C5F0(M730SVEC *v, M730DBGCYL *pos, u32 n, M730DBGCYL *val);
extern void fn_1_1CC14(M730VEC *v);
extern M730VEC *fn_1_1CC70(M730VEC *v, s16 del);
extern void fn_1_1CD14(M730VEC *v);
extern M730VEC *fn_1_1CD70(M730VEC *v, s16 del);
extern void fn_1_1CE14(M730VEC *vp);
extern M730VEC *fn_1_1CE70(M730VEC *v, s16 del);
extern void fn_1_1CF14(M730VEC *v);
extern M730VEC *fn_1_1CF70(M730VEC *v, s16 del);
extern void fn_1_1D014(M730VEC *vp);
extern M730VEC *fn_1_1D070(M730VEC *v, s16 del);
extern void fn_1_1D114(void);
extern void fn_1_1D118(void);
extern void *fn_1_1D11C(void *p);
extern void fn_1_1D180(void *a, s32 b, s32 c);
extern void fn_1_1D184(M730LOOK *dst, M730LOOK *src);
extern void *fn_1_1D1E4(u8 *p);
extern void *fn_1_1D29C(void *p, s16 del);
extern void *fn_1_1D304(M730VEC *v, s16 del);
extern void *fn_1_1D364(M730VEC *v, s16 del);
extern SPRCACHE *fn_1_1D3BC(SPRCACHE *m, s16 del);
extern u8 *fn_1_1D440(u8 *p, s16 del);
extern void fn_1_1D50C(EVMAP *m, s32 key, M730FUNCTOR *f);
extern EVPAIR *fn_1_1D6B8(EVPAIR *p, s16 del);
extern EVPAIR *fn_1_1D74C(EVPAIR *p, s16 del);
extern void fn_1_1D7E0(EVMAP *m, M730FUNCTOR *f);
extern void *fn_1_1D870(void *self);
extern void * fn_1_1D944(void *self, s16 del);
extern void fn_1_1DA48(void);
extern void fn_1_1DB18(M730EVHUB *hub, M730EVMSG *msg);
extern s32 fn_1_1DCE0(M730FUNCTOR *f, void *arg);
extern void fn_1_1DD20(M730EVMSG *msg, f32 delay);
extern void fn_1_1DF9C(void *p);
extern void *fn_1_1DFB8(void *p, s16 del);
extern void fn_1_1E0A4(void *f, s32 key);
extern void fn_1_1E0F8(s32 a, s32 b, s32 *c, f32 delay);
extern void fn_1_1E3BC(s32 a, s32 b, f32 delay);
extern SPRCACHE *fn_1_1E674(SPRCACHE *m, s16 del);
extern SPRCACHE *fn_1_1E6F0(SPRCACHE *m, s16 del);
extern u8 fn_1_1E76C(FNSET *s, M730FUNCTOR **key);
extern void * fn_1_1E808(void *out_, void *m_, s32 *key);
extern void fn_1_1E914(void *itp);
extern void fn_1_1E9CC(void *m_, void *n_);
extern void * fn_1_1F194(void *m_);
extern void *fn_1_1F19C(void *a);
extern void * fn_1_1F1A0(void *m_);
extern void *fn_1_1F1A8(void *p);
extern EVINS *fn_1_1F1AC(EVINS *out, EVMAP *m, EVPAIR *pair);
extern void fn_1_1F300(void *m_, u8 *cmp, u8 *cmp2);
extern void fn_1_1F340(void *m_, void *n_);
extern FNINS *fn_1_1F7A0(FNINS *out, FNSET *s, M730FUNCTOR **key);
extern FNSET *fn_1_1F8DC(FNSET *dst, FNSET *src);
extern void fn_1_1F9E0(FNSET *s, u8 *a, u8 *b);
extern FNNODE **fn_1_1FA20(FNNODE **out, FNSET *s, M730FUNCTOR **key);
extern EVNODE *fn_1_1FB08(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
extern FNNODE *fn_1_1FC48(FNSET *s, FNNODE *parent, u8 left, u8 upd, M730FUNCTOR **key);
extern FNNODE *fn_1_1FD94(FNSET *dst, FNNODE *src);
extern void fn_1_20484(u32 *p, u8 red);
extern void fn_1_204B0(FNNODE *n, u8 red);
extern u8 fn_1_204DC(FNNODE *n);
extern void fn_1_2050C(u32 *p, u32 v);
extern void fn_1_20520(FNSET *s, FNNODE **it);
extern void fn_1_2065C(FNNODE *z, FNNODE *root);
extern EVPAIR *fn_1_2143C(EVPAIR *out, s32 key, FNSET *set);
extern void * fn_1_21494(void *m_, s16 del);
extern M730VIEW *fn_1_21518(M730VIEW *thisP, s16 del);
extern f32 fn_1_21574(f32 x);
extern void fn_1_2158C(void *a);
extern void fn_1_21590(void *a);
extern void *fn_1_21594(void *p);
extern void fn_1_21598(void *p);
extern void fn_1_2159C(void *p);
extern void fn_1_215A0(void *alloc, void *p, s32 n);
extern void fn_1_215C8(void *alloc, void *p);
extern void fn_1_215CC(void *alloc, void *p, s32 n);
extern void fn_1_215F4(void *alloc, void *elem);
extern void fn_1_21620(void *alloc, void *dstv, void *srcv);
extern EVPAIR *fn_1_21674(EVPAIR *dst, EVPAIR *src);
extern FNSET *fn_1_216C0(FNSET *dst, FNSET *src);
extern void fn_1_216FC(void *alloc, s32 *dst, s32 *src);
extern void *fn_1_21730(void *alloc, u32 n, void *hint);
extern M730VEC *fn_1_21794(M730VEC *v, s16 del);
extern void fn_1_21820(M730VEC *vp);
extern void fn_1_2187C(M730VEC *qv, M730QENT *first, M730QENT *last, u8 *a);
extern void fn_1_219FC(M730VEC *v, M730QENT *pos, u32 n, M730QENT *val);
extern void fn_1_22100(M730VEC *qv);
extern void fn_1_22184(M730VEC *qv, M730QENT *ent);
extern M730VEC *fn_1_22218(M730VEC *v, u8 *cmp, M730VEC *src);
extern void fn_1_222FC(M730QENT *first, M730QENT *last, u8 *cmp);
extern void fn_1_22424(M730QENT *first, M730QENT *last, u8 *cmp);
extern void fn_1_22548(M730QENT *first, M730QENT *last, u8 *cmp);
extern void fn_1_226D0(M730QENT *first, s32 len, s32 hole, M730QENT *val);
extern void *fn_1_227BC(s32 size, void *p);
extern void fn_1_227C4(char *msg);
extern M730BCAST *fn_1_22800(M730BCAST *b, s32 arg);
extern void *fn_1_22894(M730BCAST *thisP, s16 del);
extern void fn_1_229D4(M730BCAST *b, M730FUNCTOR *f, s32 key);
extern void fn_1_22A3C(M730BCAST *b, s32 *ev);
extern SPRCACHE *fn_1_22B84(SPRCACHE *m, s16 del);
extern void fn_1_22C08(void *alloc, void *p, s32 n);
extern void fn_1_22C30(void *alloc, void *p);
extern SPRCACHE *fn_1_22C34(SPRCACHE *m, s16 del);
extern void fn_1_22CB0(BCNODE **out, BCMAP *m, s32 *key);
extern void fn_1_22D48(BCNODE **out, BCMAP *m, s32 *key);
extern void fn_1_22DE0(SPRCACHE *m, SPRNODE *n);
extern void *fn_1_23240(SPRCACHE *m);
extern void *fn_1_23248(void *a);
extern void fn_1_2324C(BCNODE **out, BCMAP *m, BCPAIR *pair);
extern void fn_1_23320(SPRCACHE *m, u8 *cmp, u8 *cmp2);
extern SPRNODE *fn_1_23360(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
extern void fn_1_234C8(void *a);
extern void fn_1_234CC(void *a);
extern void *fn_1_234D0(void *obj, s32 type);
extern void *fn_1_23554(M730VEC *v, s16 del);
extern void * fn_1_235AC(void *obj, s16 del);
extern void *fn_1_23618(void *obj);
extern SPRCACHE *fn_1_236A4(SPRCACHE *m, s16 del);
extern void * fn_1_23728(void *obj, s16 del);
extern void fn_1_23954(M730REG *reg, M730OBJ *obj);
extern void fn_1_23A3C(void *obj);
extern void fn_1_23A70(M730REG *reg, REGPAIR *pair);
extern void fn_1_23BDC(void);
extern void fn_1_23D8C(s32 key, void (*fn)(void));
extern void fn_1_23E94(s32 key, void (*fn)(void));
extern LNODE *fn_1_23F9C(s32 key);
extern s32 fn_1_24028(s32 key);
extern void fn_1_2411C(s32 key, M730INTVEC *out);
extern SPRCACHE *fn_1_2424C(SPRCACHE *m, s16 del);
extern SPRCACHE *fn_1_242C8(SPRCACHE *m, s16 del);
extern SPRCACHE *fn_1_2434C(SPRCACHE *m, s16 del);
extern SPRNODE * fn_1_243C8(void *out_, void *m_, s32 *key);
extern void * fn_1_244D4(void *m_, s32 *key);
extern u8 fn_1_245FC(REGMAP *m, s32 *key);
extern SPRNODE * fn_1_24740(void *out_, void *m_, s32 *key);
extern void fn_1_2484C(void *m_, void *n_);
extern void *fn_1_24CAC(SPRCACHE *m);
extern void *fn_1_24CB4(void *a);
extern void * fn_1_24CB8(void *out_, void *m_, void *pair_);
extern void fn_1_24E0C(void *m_, u8 *cmp, u8 *cmp2);
extern void fn_1_24E4C(void *m_, void *n_);
extern void *fn_1_252AC(SPRCACHE *m);
extern void *fn_1_252B4(void *a);
extern void * fn_1_252B8(void *out_, void *m_, void *pair_);
extern void fn_1_2540C(void *m_, u8 *cmp, u8 *cmp2);
extern void * fn_1_2544C(void *m_, void *parent_, u8 left, u8 upd, void *pair_);
extern void * fn_1_255B4(void *m_, void *parent_, u8 left, u8 upd, void *pair_);
extern void fn_1_2571C(REGMAP *m, REGNODE **it);
extern M730VIEW *fn_1_25858(M730VIEW *thisP, s16 del);
extern void fn_1_258B4(LNODE *list, void (*fn)(void *obj));
extern void *fn_1_259A4(M730VEC *v, s16 del);
extern void fn_1_259FC(void *a);
extern void fn_1_25A00(void *a);
extern void fn_1_25A04(void *a);
extern void fn_1_25A08(void *a);
extern void fn_1_25A0C(void *alloc, void *p, s32 n);
extern void fn_1_25A34(void *alloc, void *p);
extern void fn_1_25A38(void *alloc, void *p, s32 n);
extern void fn_1_25A60(void *alloc, void *p);
extern void *fn_1_25A64(M730HOOK *thisP);
extern void *fn_1_25AB8(M730HOOK *thisP, s16 del);
extern void fn_1_25B2C(HU3D_MODEL *model, Mtx *mtx);
extern M730DLCACHE *fn_1_25B70(M730DLCACHE *c, u32 size);
extern void *fn_1_25C14(M730VEC *v, s16 del);
extern void *fn_1_25C74(M730VEC *v, s16 del);
extern M730DLCACHE *fn_1_25CCC(M730DLCACHE *c, s16 del);
extern u8 fn_1_25D4C(M730DLCACHE *c, u32 key);
extern void fn_1_25E44(void **dl);
extern void fn_1_25E78(M730DLCACHE *c);
extern void fn_1_25F48(M730SVEC *v, M730DLENTRY *pos, u32 n, M730DLENTRY *val);
extern M730VEC *fn_1_26694(M730VEC *v, s16 del);
extern void fn_1_26720(M730VEC *v);
extern void fn_1_2677C(LNODE *n);
extern void * fn_1_26788(void *n_, s16 del);
extern void fn_1_267EC(LNODE *n);
extern void fn_1_26810(LNODE *n, LNODE *pos);
extern void fn_1_26840(LNODE *n, LNODE *pos);
extern void fn_1_26870(LNODE *thisP, LNODE *other);
extern void fn_1_268F8(LNODE *thisP, LSNCMP cmp);
extern LSN *fn_1_269B0(LSNCMP cmp, LSN *volatile head);
extern LSN *fn_1_27058(LSN *a);
extern LSN *fn_1_270AC(LSNCMP cmp, LSN *a, LSN *b);
extern GAMESHELL *fn_1_27158(GAMESHELL *thisP);
extern GAMESHELL *fn_1_271DC(GAMESHELL *thisP, s16 del);
extern void fn_1_272E4(GAMESHELL *shell, s16 objMax, s32 prio);
extern void fn_1_27368(GAMESHELL *shell);
extern void fn_1_273D0(void);
extern void fn_1_273E4(OMOBJ *obj);
extern void fn_1_27488(GAMESHELL *shell);
extern void fn_1_274F4(OMOBJ *obj);
extern void fn_1_275F0(s32 player);
extern s32 fn_1_27664(s32 player);
extern void fn_1_276D8(void);
extern void fn_1_27738(void);
extern u8 fn_1_27798(void);
extern void fn_1_27814(void);
extern void fn_1_279F4(s32 record);
extern void fn_1_27A74(void);
extern void fn_1_27AA0(void);
extern void fn_1_27ACC(void);
extern void fn_1_27AF0(void);
extern void fn_1_27AF4(void *thread);
extern void fn_1_27B54(void *thread);
extern M730VIEW *fn_1_27BB4(M730VIEW *thisP, s16 del);
extern void fn_1_27C10(void);
extern void fn_1_27C90(void);
extern void fn_1_27C94(Quaternion *out, Vec *from, Vec *to);
extern void fn_1_27FF0(M730MODELREC *thisP);
extern M730MODELREC *fn_1_2806C(M730MODELREC *thisP, void *data);
extern M730MODELREC *fn_1_28108(M730MODELREC *thisP, s32 dataNum);
extern void fn_1_2814C(M730MODELREC *thisP, s32 dataNum);
extern void *fn_1_281EC(M730MODELREC *thisP, void *fn);
extern s32 fn_1_28288(s32 n);
extern M730MODELREC *fn_1_282F4(M730MODELREC *thisP, s32 charNo, s32 kind);
extern M730MODELREC *fn_1_28408(M730MODELREC *thisP, M730MODELREC *volatile src);
extern M730MODELREC *fn_1_284B8(M730MODELREC *thisP, M730MODELREC *src);
extern void fn_1_2856C(void *this_, s16 id);
extern void fn_1_285B4(void *this_, s32 attr);
extern void fn_1_285EC(M730MODELREC *thisP, s32 attr);
extern u32 fn_1_28624(M730MODELREC *thisP);
extern void fn_1_28658(M730MODELREC *thisP, f32 *src);
extern void fn_1_286D4(M730MODELREC *thisP, Vec *v);
extern Vec *fn_1_2871C(M730MODELREC *thisP, Vec *v);
extern void fn_1_28764(M730MODELREC *thisP, Vec *v);
extern Vec *fn_1_287AC(M730MODELREC *thisP, Vec *v);
extern void fn_1_287F4(M730MODELREC *thisP, f32 y);
extern f32 fn_1_28844(M730MODELREC *thisP);
extern void fn_1_28880(M730MODELREC *thisP, Vec *v);
extern void fn_1_288C8(M730MODELREC *thisP, f32 s);
extern void fn_1_28910(M730MODELREC *thisP, f32 lvl);
extern void fn_1_28948(M730MODELREC *thisP, s16 layer);
extern void fn_1_28980(M730MODELREC *thisP, u16 bit);
extern u8 fn_1_289B8(M730MODELREC *thisP, u16 bit);
extern void fn_1_28A04(M730MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color);
extern void fn_1_28A6C(M730MODELREC *thisP, u8 dynamicF);
extern void fn_1_28AB0(M730MODELREC *thisP, Vec *v);
extern void fn_1_28AF4(M730MODELREC *thisP, void *p);
extern Mtx *fn_1_28B14(M730MODELREC *thisP);
extern void fn_1_28B34(M730MODELREC *thisP, Mtx src);
extern void fn_1_28B9C(M730MODELREC *thisP, char *objName, Mtx mtx);
extern M730NODE *fn_1_28BE0(M730MODELREC *thisP, const char *name);
extern void fn_1_28C2C(M730MODELREC *thisP, M730VEC *out);
extern void fn_1_28CD8(M730MODELREC *thisP, M730VEC *out, char *name);
extern M730INTVEC *fn_1_28D70(M730INTVEC *thisP, s16 del);
extern M730INTVEC *fn_1_28E04(M730INTVEC *thisP, s16 del);
extern void fn_1_28E90(M730MODELREC *thisP, M730VEC *out, M730VEC *names);
extern void fn_1_2900C(M730MODELREC *thisP);
extern void fn_1_2903C(M730MODELREC *thisP, char *objName);
extern void fn_1_290A0(M730MODELREC *thisP, char *objName);
extern void fn_1_29104(M730MODELREC *thisP);
extern void fn_1_29134(M730MODELREC *thisP);
extern void fn_1_29164(M730MODELREC *thisP, char *objName);
extern void fn_1_2919C(M730MODELREC *thisP);
extern void fn_1_291CC(M730MODELREC *thisP, char *objName);
extern void fn_1_29230(M730MODELREC *thisP, char *objName);
extern void fn_1_29290(M730MODELREC *thisP, char *objName);
extern void fn_1_292F0(M730MODELREC *thisP, char *objName);
extern void fn_1_29384(M730MODELREC *thisP, char *objName);
extern Vec *fn_1_29418(M730MODELREC *thisP, char *objName, Vec *out);
extern void fn_1_29468(M730MODELREC *thisP, f32 t);
extern void fn_1_294A0(M730MODELREC *thisP, f32 t);
extern void fn_1_294D8(M730MODELREC *thisP, f32 t);
extern void fn_1_29510(M730MODELREC *thisP, f32 start, f32 end);
extern f32 fn_1_29588(M730MODELREC *thisP);
extern f32 fn_1_2960C(M730MODELREC *thisP);
extern f32 fn_1_29640(M730MODELREC *thisP);
extern f32 fn_1_29674(M730MODELREC *thisP);
extern f32 fn_1_296A8(M730MODELREC *thisP);
extern f32 fn_1_296DC(M730MODELREC *thisP);
extern void fn_1_29710(M730MODELREC *thisP, f32 speed, u8 inFrames);
extern void fn_1_29818(M730MODELREC *thisP, f32 speed, u8 inFrames);
extern u8 fn_1_298B8(void *this_);
extern s32 fn_1_29920(M730MODELREC *thisP);
extern u8 fn_1_29A48(M730MODELREC *thisP);
extern void fn_1_29A8C(M730MODELREC *thisP);
extern void fn_1_29ABC(M730MODELREC *thisP);
extern void fn_1_29AEC(M730MODELREC *thisP, char *objName, u32 attr);
extern void fn_1_29B2C(M730MODELREC *thisP, char *objName, s16 hookModel);
extern void fn_1_29B6C(M730MODELREC *thisP);
extern void fn_1_29B9C(M730MODELREC *thisP, char *objName, s16 dst);
extern void fn_1_29BF0(void);
extern void fn_1_29C04(void);
extern void *fn_1_29C18(void *thisP, s32 arg);
extern void *fn_1_29C84(M730VEC *v, s16 del);
extern void *fn_1_29CE4(M730VEC *v, s16 del);
extern M730MODEL2 *fn_1_29D3C(M730MODEL2 *m, u32 id);
extern void *fn_1_29DA8(M730MODEL2 *m, s16 del);
extern void fn_1_29E34(M730MODEL2 *c, u32 key);
extern void fn_1_29ED0(M730MODEL2 *c, u32 *keys, s32 n);
extern void fn_1_29F94(M730CHAR *c, u32 key, u32 attr);
extern void fn_1_2A088(M730MODEL2 *c, u32 key, f32 a, f32 b, u32 flags);
extern void fn_1_2A19C(M730MODEL2 *c, u32 key);
extern void fn_1_2A214(M730MODEL2 *c, u32 key, u32 attr);
extern void fn_1_2A2E4(M730CHAR *c, u32 key, u16 attr);
extern s32 fn_1_2A320(s16 *p);
extern u32 fn_1_2A364(M730MOTENT *e, u32 key);
extern s16 fn_1_2A378(M730MODEL2 *c, u32 key);
extern void fn_1_2A4F4(M730VEC *v, void *posp, u32 n, void *valp);
extern M730VEC *fn_1_2AB2C(M730VEC *v, s16 del);
extern void fn_1_2ABB8(M730VEC *v);
extern void fn_1_2AC14(M730MT *r, u32 seed);
extern void fn_1_2AC88(M730MT *r, u32 *key, u32 len);
extern u32 fn_1_2AE4C(M730MT *r);
extern u32 fn_1_2AFD8(M730MT *r);
extern f32 fn_1_2B170(M730MT *r);
extern f32 fn_1_2B334(M730MT *r);
extern f32 fn_1_2B4F8(M730MT *r);
extern f64 fn_1_2B6CC(M730MT *r);
extern f32 fn_1_2BA44(M730MT *r);
extern void *fn_1_2BC14(void *p, s32 slot, s32 arg);
extern void * fn_1_2BC7C(void *p, s16 del);
extern void fn_1_2BCD4(M730CHROBJ *o, s32 slot);
extern s32 fn_1_2BCDC(void *p);
extern s32 fn_1_2BD44(void *p);
extern s16 fn_1_2BD60(void *p);
extern s32 fn_1_2BD7C(void *p);
extern s32 fn_1_2BDA8(void *p);
extern void fn_1_2BDC4(s32 *self, s32 type, s32 time);
extern s32 fn_1_2BE94(void);
extern u16 fn_1_2C04C(void *p);
extern u16 fn_1_2C0FC(void *p);
extern u16 fn_1_2C1AC(void *p);
extern f32 fn_1_2C25C(void *p);
extern f32 fn_1_2C324(void *p);
extern f32 fn_1_2C3EC(void *p);
extern f32 fn_1_2C4B4(void *p);
extern f32 fn_1_2C57C(void *p);
extern f32 fn_1_2C644(void *p);
extern u8 fn_1_2C70C(void *p);
extern u8 fn_1_2C7B8(void *p);
extern u8 fn_1_2C864(void *p);
extern u16 fn_1_2C910(void *p);
extern u16 fn_1_2C9BC(void *p);
extern f32 fn_1_2CA68(M730CHROBJ *o);
extern void fn_1_2CAB8(u8 v);
extern void fn_1_2CAC8(M730S16VEC *v, u32 n, u16 *valp);
extern void fn_1_2CBC4(u32 seed);
extern s32 fn_1_2CBF4(void);
extern s32 fn_1_2CC1C(s32 n);
extern f32 fn_1_2CC78(void);
extern f32 fn_1_2CCA0(f32 scale);
extern f32 fn_1_2CCD8(f32 a, f32 b);
extern void fn_1_2CD28(void);
extern void *fn_1_3070(void **thisP, s16 del);
extern f64 fn_1_30C8(f64 x);
extern void fn_1_334C(M730RIPPLEMGR *m, Mtx cam);
extern void fn_1_3864(Vec *volatile a, Vec *volatile b);
extern struct M730Spark_s *fn_1_38B8(struct M730Spark_s *thisP, Vec *a, Vec *b);
extern void fn_1_402C(M730LOOK *look, Mtx mtx);
extern M730RIPPLEMGR *fn_1_4070(M730RIPPLEMGR *m, s16 del);
extern void fn_1_410(register struct M730CharCtrl_s *thisP);
extern M730VEC_777 *fn_1_41CC(M730VEC_777 *v, s16 del);
extern M730INTVEC *fn_1_42A0(M730INTVEC *thisP, s16 del);
extern M730INTVEC *fn_1_4334(M730INTVEC *thisP, s16 del);
extern M730INTVEC *fn_1_43C0(M730INTVEC *thisP, s16 del);
extern void **fn_1_4444(M730VEC *v, void **it);
extern void fn_1_44D4(M730INTVEC *vec, s32 *pos, s32 n, s32 *val);
extern M730MARK *fn_1_488C(M730MARK *thisP, s16 del);
extern M730VIEW *fn_1_490C(M730VIEW *thisP, s16 del);
extern f32 fn_1_4968(f32 x);
extern f64 fn_1_4980(f64 sec);
extern asm void fn_1_49D4(void);
extern asm void fn_1_49DC(void);
extern asm void fn_1_49E4(void);
extern void fn_1_49EC(f32 **first, f32 **last, M730CMP cmp);
extern void fn_1_4DCC(f32 **a, f32 **b, f32 **c, M730CMP cmp);
extern void fn_1_4EEC(f32 **first, f32 **last, M730CMP cmp);
extern void * fn_1_504C(void *this_, s16 del);
extern void fn_1_50B4(void *data);
extern void fn_1_50F8(void *data);
extern M730VIEW *fn_1_519C(M730VIEW *thisP, s16 del);
extern void fn_1_558(u8 *thisP);
extern M730GAMEOBJ *fn_1_55CC(M730GAMEOBJ *thisP, s16 del);
extern void fn_1_5748(M730GAME *game);
extern void fn_1_5784(void);
extern void fn_1_5788(M730GAMEOBJ *game);
extern u8 **fn_1_5B70(u8 **thisP, s16 del);
extern void fn_1_5BFC(M730BCAST *b, M730BOUND *bound, s32 key);
extern void *fn_1_5CAC(void **thisP, s16 del);
extern void fn_1_5DBC(void);
extern asm void fn_1_5E7C(void);
extern asm void fn_1_5E84(void);
extern void fn_1_5EE4(void);
extern u8 *fn_1_5F64(u8 *thisP);
extern M730INTVEC *fn_1_6100(M730INTVEC *thisP, s16 del);
extern M730INTVEC *fn_1_6194(M730INTVEC *thisP, s16 del);
extern u8 *fn_1_6220(u8 *thisP, s16 del);
extern void fn_1_6924(register M730MARK *thisP);
extern void fn_1_695C(M730SMOBJ *volatile thisP, M730MSG *msg);
extern void fn_1_69A0(void);
extern M730INTVEC *fn_1_6CA8(M730INTVEC *thisP, s16 del);
extern M730INTVEC *fn_1_6D3C(M730INTVEC *thisP, s16 del);
extern void *fn_1_6DC(u8 *thisP, s16 del);
extern M730MODELREC *fn_1_6DC8(M730MODELREC *r, s16 del);
extern M730VIEW *fn_1_6E84(M730VIEW *thisP, s16 del);
extern asm void fn_1_6EE0(void);
extern asm void fn_1_6EE8(void);
extern void * fn_1_6F9C(void *this_, s16 del);
extern void fn_1_7004(void *p);
extern s32 fn_1_7044(s32 id);
extern M730VIEW *fn_1_70C8(M730VIEW *thisP, s16 del);
extern void *fn_1_735C(void *p, s16 del);
extern void fn_1_74C(register M730MARK *thisP);
extern void fn_1_78C0(void *this_);
extern struct M730HitEff_s *fn_1_792C(void *this_, s16 del);
extern asm void fn_1_7A48(void);
extern asm void fn_1_7A50(void);
extern u8 *fn_1_7C18(u8 *thisP, s16 del);
extern void fn_1_7D08(void *thisP);
extern void fn_1_7D48(u8 *thisP, M730MSG *msg);
extern void fn_1_7F00(void);
extern void fn_1_7F84(HU3D_MODEL *model, Mtx *mtx);
extern void fn_1_80C4(struct M730PickPlayer_s *thisP);
extern void fn_1_816C(u8 *thisP);
extern void fn_1_81F4(struct M730PickPlayer_s *thisP);
extern void fn_1_825C(u8 *thisP);
extern void fn_1_82E4(struct M730PickPlayer_s *thisP);
extern void fn_1_8408(void *thisP);
extern void fn_1_846C(void *thisP);
extern M730CTRLHOLDER *fn_1_84D0(M730CTRLHOLDER *thisP, s16 del);
extern void *fn_1_854C(M730VEC *v, s16 del);
extern void fn_1_858(u8 *thisP);
extern asm void fn_1_8664(void);
extern asm void fn_1_866C(void);
extern asm void fn_1_8674(void);
extern asm void fn_1_867C(void);
extern struct M730MgPlayer_s *fn_1_8A80(void *this_, s16 del);
extern void fn_1_8B58(void *thisP);
extern void fn_1_8BD0(struct M730MgPlayer_s *thisP, M730MSG *msg);
extern void fn_1_8C70(void);
extern void fn_1_9434(void *thisP);
extern M730CTRLHOLDER *fn_1_9A60(M730CTRLHOLDER *thisP, s16 del);
extern s32 fn_1_9ADC(s32 n);
extern asm void fn_1_9C10(void);
extern asm void fn_1_9C18(void);
extern asm void fn_1_9C20(void);
extern asm void fn_1_9C28(void);
extern M730INTVEC *fn_1_A130(M730INTVEC *thisP, s16 del);
extern M730INTVEC *fn_1_A1C4(M730INTVEC *thisP, s16 del);
extern u8 *fn_1_A250(u8 *thisP, s16 del);
extern u8 fn_1_A4D8(M730CHAR *volatile c);
extern void fn_1_AC4C(u8 *thisP);
extern f64 fn_1_AE0(f64 sec);
extern f32 fn_1_AF4(f32 sec);
extern void fn_1_B114(u8 *thisP);
extern void fn_1_B3F0(u8 *thisP);
extern void fn_1_B4C8(u8 *thisP);
extern void fn_1_B6C4(M730MARK *thisP);
extern s32 fn_1_B90(s32 sec);
extern void fn_1_B948(u8 *thisP);
typedef struct M730CamObj_s M730CAMOBJ;
extern M730CAMOBJ *fn_1_B98(M730CAMOBJ *thisP);
extern void *fn_1_BD2C(M730VEC *v, s16 del);
extern void *fn_1_BD8C(M730VEC *v, s16 del);
extern u8 *fn_1_BF0C(u8 *thisP, s16 del);
extern u8 fn_1_C080(M730CHAR *c);
extern void fn_1_C0BC(M730MODELSET *thisP);
extern void fn_1_C5B0(M730MODELREC *m);
extern void fn_1_C5DC(M730MODELSET *thisP);
extern M730INTVEC *fn_1_C648(M730INTVEC *thisP, s16 del);
extern void *fn_1_C6CC(M730VEC *v, s16 del);
extern void *fn_1_C72C(M730VEC *v, s16 del);
extern void *fn_1_C784(M730VEC *v, s16 del);
extern void *fn_1_C7E4(M730VEC *v, s16 del);
extern void fn_1_C83C(M730S16VEC *v, u16 *pos, u32 n, u16 *val);
extern void *fn_1_C98(u8 *thisP, s16 del);
extern void fn_1_CCEC(M730VEC *v, M730BOMB *pos, u32 n, M730BOMB *val);
extern void fn_1_D37C(M730VEC *v, Vec *pos, u32 n, Vec *val);
extern void **fn_1_D92C(M730VEC *v, void **it);
extern void fn_1_D9D4(M730VEC *v, void *posp, u32 n, void *valp);
extern void fn_1_E00C(M730VEC *v, Vec *pos, u32 n, Vec *val);
extern void fn_1_E3C(void);
extern M730VEC *fn_1_E674(M730VEC *v, s16 del);
extern M730VEC *fn_1_E700(M730VEC *v, s16 del);
extern M730VEC *fn_1_E78C(M730VEC *v, s16 del);
extern M730VEC *fn_1_E818(M730VEC *v, s16 del);
extern void fn_1_E8A4(M730VEC *v);
extern void fn_1_E900(M730VEC *v);
extern void fn_1_E95C(M730VEC *v);
extern void fn_1_E9B8(M730VEC *v);
extern void *fn_1_EA6C(M730VEC *v, s16 del);
extern void *fn_1_EACC(M730VEC *v, s16 del);
extern void *fn_1_EB24(M730VEC *v, s16 del);
extern M730VIEW *fn_1_EB7C(M730VIEW *thisP, s16 del);
extern f64 fn_1_EBD8(f64 sec);
extern void fn_1_EC44(s32 *arr, s32 n);
extern void fn_1_ECF8(s32 *out);
extern void fn_1_EDD4(s32 *out);
extern void fn_1_EEB0(s32 *out);
extern void fn_1_EF8C(u32 *out);
extern void fn_1_F048(s32 *first, s32 *last);
extern void fn_1_F2AC(s32 *a, s32 *b, s32 *c);
extern s32 *fn_1_F39C(s32 *first, s32 *last, M730ICMP *cmp);
extern s32 *fn_1_F6C8(s32 *first, s32 *last, M730ICMP *cmp);
extern void fn_1_FAB0(s32 *first, s32 *last);
extern HU3D_CAMERA *fn_1_FB50(u16 mask);
extern M730SNDVIEW *fn_1_FBB4(u16 mask);
extern f32 fn_1_FC18(Vec *pos, Vec *out, HU3D_CAMERA *cam, M730SNDVIEW *view);
extern s32 fn_1_FD6C(f32 dist);
extern s16 fn_1_FE60(f32 *x, s32 *range);
extern s32 fn_1_FF50(s32 id);
extern void fn_1_FF78(s32 id);
extern void fn_1_FFA0(s32 lo, s32 hi, f32 far, f32 near);
extern void fn_1_FFCC(void);
extern void fn_1_FFD0(u16 mask, s32 lo, s32 hi, f32 aspect);
extern void fn_1_2F70C(void);
extern void fn_1_2F7B0(void *thread, s32 del);
extern void *fn_1_2F85C(void *thread, s32 arg);
extern void *fn_1_2F8E0(void *thread, s32 arg);
extern void *fn_1_2FE74(void *obj, s16 del);
extern s32 lbl_1_bss_118;
extern s8 lbl_1_bss_11C;
extern void *lbl_1_bss_120; /* view singleton */
extern OPHEAP *lbl_1_bss_128;
extern void *lbl_1_bss_130;
extern void *lbl_1_bss_138;
extern s32 lbl_1_bss_140;
extern s32 lbl_1_bss_144;
extern s32 lbl_1_bss_148;
extern u8 lbl_1_bss_14C;
extern u8 lbl_1_bss_14D;
extern u8 lbl_1_bss_150;
extern u8 lbl_1_bss_151;
extern M730MT lbl_1_bss_158;
extern M730MODELSET *lbl_1_bss_1C;
extern void *lbl_1_bss_20;
extern void *lbl_1_bss_28; /* view singleton */
extern void *lbl_1_bss_2C; /* view singleton */
extern void *lbl_1_bss_34; /* view singleton */
extern void *lbl_1_bss_38; /* view singleton */
extern void *lbl_1_bss_4C; /* view singleton */
extern s32 lbl_1_bss_50;
extern s8 lbl_1_bss_54;
extern void *lbl_1_bss_64; /* view singleton */
extern s32 lbl_1_bss_68;
extern s32 lbl_1_bss_6C;
extern s32 lbl_1_bss_70;
extern f32 lbl_1_bss_7C;
extern M730REG *lbl_1_bss_80;
extern GAMESHELL *lbl_1_bss_84;
extern s32 lbl_1_bss_88;
extern s32 lbl_1_bss_8C;
extern s32 lbl_1_bss_90;
extern char *lbl_1_data_1164[];
extern char lbl_1_data_1474[];
extern char lbl_1_data_149C[];
extern char lbl_1_data_14B9[];
extern char lbl_1_data_1508[];
extern char lbl_1_data_1525[];
extern char lbl_1_data_153F[];
extern char lbl_1_data_1560[];
extern void *lbl_1_data_1598;
extern u8 lbl_1_data_15A8;
extern u8 lbl_1_data_15A9;
extern u8 lbl_1_data_15AA;
extern u8 lbl_1_data_15AB;
extern char lbl_1_data_15AC[];
extern char lbl_1_data_15C1[];
extern char lbl_1_data_15DB[];
extern char lbl_1_data_15F6[];
extern void *lbl_1_data_1618[];
extern char lbl_1_data_1628[];
extern char lbl_1_data_1643[];
extern u8 lbl_1_data_1660[];
extern M730DELEGATE lbl_1_data_1670;
extern u8 lbl_1_data_167C;
extern u8 lbl_1_data_167D;
extern u8 lbl_1_data_167E;
extern u8 lbl_1_data_167F;
extern char lbl_1_data_169D[];
extern char lbl_1_data_16B7[];
extern void *lbl_1_data_16D8[];
extern u8 lbl_1_data_16E8; /* display list buffer fill byte */
extern u32 lbl_1_data_16EC; /* initial list size */
extern char lbl_1_data_16F0[];
extern char lbl_1_data_170D[];
extern GAMESHELLVTBL lbl_1_data_1728;
extern char lbl_1_data_1790[];
extern char lbl_1_data_17AD[];
extern u8 lbl_1_data_17C8; /* rumble enabled */
extern u16 lbl_1_data_17CA; /* s16 vector fill value (0) */
extern char lbl_1_data_17CC[];
extern char lbl_1_data_17E1[];
extern u8 lbl_1_data_1F0[];
extern u8 lbl_1_data_22C[];
extern M730DELEGATE lbl_1_data_24;
extern u8 lbl_1_data_26C[];
extern u8 lbl_1_data_2A0[];
extern M730CTRLVTBL lbl_1_data_30;
extern u8 lbl_1_data_330[];
extern u8 lbl_1_data_35C[];
extern u8 lbl_1_data_36C[];
extern char lbl_1_data_430[];
extern M730DELEGATE lbl_1_data_4A0;
extern M730DELEGATE lbl_1_data_4AC;
extern M730DELEGATE lbl_1_data_4B8;
extern M730DELEGATE lbl_1_data_4C4;
extern u8 lbl_1_data_4D0[];
extern u8 lbl_1_data_594[];
extern M730DELEGATE lbl_1_data_660;
extern M730DELEGATE lbl_1_data_6AC;
extern char lbl_1_data_6C4[];
extern char lbl_1_data_6E1[];
extern M730SNDVIEW lbl_1_data_700[16];
extern u8 lbl_1_data_74[];
extern M730RANGE lbl_1_data_7C0;
extern char lbl_1_data_7D0[];
extern char lbl_1_data_7EB[];
extern char lbl_1_data_808[];
extern char lbl_1_data_814[];
extern char lbl_1_data_81C[];
extern char lbl_1_data_830[];
extern char lbl_1_data_845[];
extern char lbl_1_data_87C[];
extern char lbl_1_data_8D8[];
extern u8 lbl_1_data_AC[];
extern u8 lbl_1_data_D4[];
extern f64 lbl_1_rodata_3D0;
extern s32 lbl_1_rodata_418;
extern M730DELEGATE lbl_1_rodata_778;
extern s32 lbl_1_rodata_788;
extern f32 lbl_1_rodata_7D0;
extern Vec lbl_1_rodata_7D4;
extern f32 lbl_1_rodata_7E0;
extern f32 lbl_1_rodata_450;
extern f64 lbl_1_rodata_4E8;
extern f64 lbl_1_rodata_7E8;
extern f64 lbl_1_rodata_7F0;
extern f32 lbl_1_rodata_7F8;
extern f32 lbl_1_rodata_7FC;
extern f64 lbl_1_rodata_818;
extern f32 lbl_1_rodata_878;
extern f32 lbl_1_rodata_87C;
extern f32 lbl_1_rodata_880;
extern f32 lbl_1_rodata_8C4;
extern f32 lbl_1_rodata_8C8;
extern f32 lbl_1_rodata_8CC;
extern f64 lbl_1_rodata_8D0;
extern f32 lbl_1_rodata_8D8;
extern f32 lbl_1_rodata_8DC;
extern f32 lbl_1_rodata_8E0;
extern f32 lbl_1_rodata_8E4;
extern f32 lbl_1_rodata_8E8;
extern f32 lbl_1_rodata_8EC;
extern f32 lbl_1_rodata_8F0;
extern f32 lbl_1_rodata_934;
extern f32 lbl_1_rodata_938;
extern f32 lbl_1_rodata_940;
extern f32 lbl_1_rodata_944;
extern f32 lbl_1_rodata_988;
extern Vec lbl_1_rodata_990; /* +Z */
extern u8 lbl_1_rodata_9B4[]; /* ambient colour */
extern f32 lbl_1_rodata_A28;
extern f64 lbl_1_rodata_A30;
extern f64 lbl_1_rodata_A50;
extern f32 lbl_1_rodata_C60;
extern f32 lbl_1_rodata_134[];
extern f64 lbl_1_rodata_530;
extern f32 lbl_1_rodata_524;
extern Vec lbl_1_rodata_A8;
extern u32 lbl_1_rodata_CD8[4];
extern u32 lbl_1_rodata_CE8[2];
extern u32 lbl_1_rodata_CA0[2]; /* Mersenne twister mag01 {0, 0x9908B0DF} */
extern s32 lbl_1_bss_0;
extern s32 lbl_1_bss_4;
extern f32 lbl_1_bss_8;
extern s32 lbl_1_bss_10;
extern s32 lbl_1_bss_14;
extern f32 lbl_1_bss_18;
extern s32 lbl_1_bss_40;
extern s32 lbl_1_bss_44;
extern f32 lbl_1_bss_48;
extern s32 lbl_1_bss_58;
extern s32 lbl_1_bss_5C;
extern f32 lbl_1_bss_60;
extern u8 lbl_1_data_98[];
extern u8 lbl_1_data_218[];
extern M730RUNSTATE *M730Game_Run(M730GAMEOBJ *thisP);
extern s32 lbl_1_rodata_3E8[];
extern M730PTMF lbl_1_data_300;
extern M730PTMF lbl_1_data_30C;
extern M730PTMF lbl_1_data_318;
extern M730PTMF lbl_1_data_324;
extern s32 lbl_1_bss_74;
extern s32 lbl_1_bss_78;
extern void *fn_1_2F734(void *thread, u32 stackSize);
extern void *fn_1_2FDDC(void *timer, s32 kind);
extern void fn_1_2FEC8(void *timer, s32 a, s32 b, s32 c);
extern M730TIMER *fn_1_2FF80(void *timer, s32 a, s32 b);
extern M730DELEGATE lbl_1_data_394;
extern M730DELEGATE lbl_1_data_488;
extern M730DELEGATE lbl_1_data_494;
extern M730DELEGATE lbl_1_data_F4;
extern s32 lbl_1_bss_98;
extern s32 lbl_1_bss_9C;
extern f32 lbl_1_bss_A0;
extern s32 lbl_1_bss_108;
extern s32 lbl_1_bss_10C;
extern f32 lbl_1_bss_110;
extern M730DELEGATE lbl_1_data_5F4;
extern M730DELEGATE lbl_1_data_558;
extern char lbl_1_data_5E0[];
extern f32 lbl_1_bss_E0;
extern M730DELEGATE lbl_1_data_570;
extern M730DELEGATE lbl_1_data_57C;
extern u8 lbl_1_data_40[];
extern M730DELEGATE lbl_1_data_18;
extern M730DELEGATE lbl_1_data_C;
extern M730DELEGATE lbl_1_data_5C;
extern M730DELEGATE lbl_1_data_68;
extern u8 fn_1_301BC(void *timerWrap);
extern char lbl_1_data_38C[];
extern u8 lbl_1_data_E8[];
extern M730DELEGATE lbl_1_data_118;
extern f32 lbl_1_rodata_190[];
extern M730DELEGATE lbl_1_data_100;
extern M730DELEGATE lbl_1_data_124;
extern M730DELEGATE lbl_1_data_1D8;
extern M730DELEGATE lbl_1_data_3A0;
extern M730DELEGATE lbl_1_data_3AC;

/* ---- functions without a ported body ---- */
extern u8 *fn_1_0(u8 *thisP);
extern void *fn_1_204(u8 *thisP, s16 del);
extern u8 fn_1_2EC(u8 *thisP, Vec *pos);
extern void fn_1_458(u8 *thisP);
extern void *fn_1_5D0(u8 *thisP, Vec *pos);
extern void fn_1_784(u8 *thisP);
extern void fn_1_94C(u8 *thisP);
extern void *fn_1_A64(void **thisP, s16 del);
extern void fn_1_B08(void);
extern s32 fn_1_B64(s32 min);
extern void fn_1_D3C(u8 *thisP);
extern void fn_1_D98(u8 *thisP, M730MSG *msg);
extern void fn_1_E40(u8 *thisP);
extern void fn_1_EC4(u8 *thisP);
extern void fn_1_F5C(u8 *thisP);
extern void fn_1_12A4(void);
extern void *fn_1_1310(u8 *thisP, u8 *owner);
extern void fn_1_1484(u8 *thisP);
extern void fn_1_14C0(u8 *thisP);
extern void fn_1_1508(u8 *thisP, s32 *msg);
extern u8 *fn_1_15A8(u8 *thisP, void *owner);
extern void *fn_1_16AC(M730VOBJ *thisP, s16 del);
extern void fn_1_1718(u8 *thisP);
extern void fn_1_1758(u8 *thisP);
extern void *fn_1_1944(M730VOBJ *thisP, s16 del);
extern void *fn_1_19B8(u8 *thisP, u8 *owner);
extern void fn_1_1B38(u8 *thisP);
extern void fn_1_1BF4(u8 *thisP);
extern void fn_1_1CE0(u8 *thisP);
extern void fn_1_1FB4(u8 *thisP);
extern void fn_1_2074(u8 *thisP);
extern void fn_1_2168(u8 *thisP, M730MSG *msg);
extern void fn_1_2394(u8 *thisP);
extern void fn_1_2658(u8 *thisP);
extern void fn_1_2870(u8 *thisP);
extern void fn_1_2D44(u8 *thisP);
extern void fn_1_2E40(u8 *thisP);
extern void fn_1_310C(void *thisP);
extern void fn_1_3298(M730RIPPLEMGR *m);
extern s32 fn_1_384C(f32 *a, f32 *b);
extern struct M730Spark_s *fn_1_3AC8(struct M730Spark_s *thisP);
extern s32 fn_1_3C1C(struct M730Spark_s *thisP);
extern void fn_1_3E34(struct M730Spark_s *thisP, Mtx cam);
extern f32 fn_1_4994(f32 v);
extern void fn_1_4FA8(void);
extern void *fn_1_5000(u8 *sub);
extern void fn_1_513C(void *owner);
extern void fn_1_51F8(void);
extern M730GAMEOBJ *fn_1_5254(M730GAMEOBJ *thisP);
extern void fn_1_56BC(M730GAMEOBJ *thisP);
extern s32 fn_1_5920(M730GAMEOBJ *thisP);
extern void fn_1_59AC(M730GAMEOBJ *thisP);
extern void fn_1_5A50(M730GAMEOBJ *thisP);
extern void fn_1_5AC0(M730GAMEOBJ *thisP, M730MSG *msg);
extern void fn_1_5B00(M730GAMEOBJ *thisP);
extern void fn_1_5B30(M730GAMEOBJ *thisP);
extern void *fn_1_5D04(M730VOBJ *thisP, s16 del);
extern void fn_1_5D70(M730CBOWNER *thisP, s32 arg);
extern void ObjectSetup(void);
extern void fn_1_63C4(u8 *thisP);
extern void fn_1_6464(u8 *thisP);
extern void fn_1_664C(u8 *thisP, void *pos);
extern u8 fn_1_6704(u8 *thisP, Vec *target, Vec *out);
extern void fn_1_686C(u8 *thisP);
extern void fn_1_69A4(M730SMOBJ *thisP);
extern void fn_1_6A24(u8 *thisP);
extern void fn_1_6AFC(u8 *thisP);
extern void *fn_1_6BD0(M730INTVEC *thisP, s16 del);
extern void fn_1_6E28(void);
extern u8 *fn_1_6EF0(u8 *thisP, volatile s32 a, s32 b);
extern void fn_1_7068(s16 *thisP);
extern void *fn_1_7124(u8 *thisP, s32 i);
extern void fn_1_73C4(M730MODELREC *thisP);
extern u8 fn_1_73F4(u8 *thisP);
extern u8 fn_1_749C(u8 *thisP, f32 *pos);
extern u8 fn_1_7638(void *obj);
extern f32 fn_1_7648(u8 *obj, Vec *target, Vec *out);
extern void fn_1_79BC();
extern u8 *fn_1_7A58(u8 *thisP, volatile s32 a);
extern u8 *fn_1_9C30(u8 *thisP);
extern void fn_1_7E28(u8 *thisP);
extern void fn_1_7F04(void *thisP);
extern void fn_1_7FCC(u8 *thisP, s32 id);
extern void fn_1_8320(u8 *thisP);
extern void fn_1_85A4();
extern void fn_1_8684(s32 *players);
extern u8 *fn_1_8790(u8 *thisP, s32 idx, Vec *pos);
extern void fn_1_8C74(u8 *thisP);
extern void fn_1_8D10(u8 *thisP);
extern void fn_1_8D9C(u8 *thisP);
extern void fn_1_8EEC(u8 *thisP);
extern void fn_1_8FF0(u8 *thisP);
extern void fn_1_90BC(u8 *thisP);
extern void fn_1_91D4(u8 *thisP);
extern void fn_1_9318(u8 *thisP);
extern void fn_1_93D8(u8 *thisP);
extern void fn_1_9478(u8 *thisP);
extern void fn_1_9558(u8 *thisP);
extern u8 fn_1_98A4(void *obj);
extern void fn_1_98B4(MGACTOR *volatile actor, u8 *thisP);
extern void fn_1_9B28(void);

extern void fn_1_A3DC(u8 *thisP);
extern Mtx *fn_1_A454(u8 *thisP, Mtx *mtx);
extern void fn_1_A514(u8 *thisP, s32 arg);
extern void fn_1_A578(void *obj);
extern void fn_1_A58C(u8 *thisP);
extern void fn_1_A758(u8 *thisP);
extern void fn_1_A7CC();
extern void fn_1_ACE4();
extern void fn_1_AE24(u8 *thisP);
extern void fn_1_AF08();
extern void fn_1_B03C();
extern void fn_1_B1C4();
extern void fn_1_B2F8();
extern void fn_1_B554(u8 *thisP);
extern void fn_1_B610(u8 *thisP);
extern void fn_1_B6EC(u8 *thisP);
extern void fn_1_B7C4(u8 *thisP);
extern u8 *fn_1_BDE4(u8 *thisP, volatile s32 a, void *volatile b, void *volatile c);
extern void fn_1_BFBC(void *p);
extern void fn_1_C124(u8 *thisP);
extern void fn_1_C428(u8 *thisP);
extern void fn_1_C53C(u8 *thisP);
struct M730Anchor_s;
extern struct M730Anchor_s *fn_1_CBEC(M730SVEC *v, struct M730Anchor_s *pos);
extern void fn_1_EA14(void);
extern s32 fn_1_EBEC(s32 x);
extern void *fn_1_22AE4(void **pp, s16 del);
extern void *fn_1_25EF4(void **thisP, s16 del);

/* Runs the delegate stored at +0x6C if one is set (shared tick of the state-machine classes). */


/* Runs the delegate stored at +0x6C if one is set (shared tick of the state-machine classes). */


extern M730DELEGATE lbl_1_data_684;

#pragma dont_inline on
/* Frash state, round start: shows the effect model's cluster again, fades in and switches to state data_684. */
void fn_1_B554(u8 *thisP)
{
    M730MODELREC *mdl = ((M730FRASH *)thisP)->unk44;
    M730MODELREC *mdl2;
    M730MODELREC *mdl3;
    s16 id;
    s16 id2;

    fn_1_285EC(mdl, 0x40000002);
    mdl2 = ((M730FRASH *)thisP)->unk44;
    mdl3 = mdl2;
    id = mdl3->model;
    id2 = id;
    Hu3DModelClusterAttrReset(id2, 0, 0xC0000002);
    fn_1_1E3BC(1, 0, 0.0f);
    M730_SET_CB(((M730FRASH *)thisP)->unk10, lbl_1_data_684);
}

/* vector<M730SEG>::insert(pos, n, value) from the MSL headers. */
void fn_1_E00C(M730VEC *v, Vec *posp, u32 n, Vec *valp)
{
    M730SEG *pos = (M730SEG *)posp;
    M730SEG *val = (M730SEG *)valp;
    M730SEG *end;
    M730SEG *old;
    M730SEG *nbuf;
    M730SEG *p;
    M730SEG *q;
    M730VEC tmp;
    s32 after;
    u32 cap;
    u32 newCount;
    u32 k;
    u32 maxn;

    if (n == 0) {
        return;
    }
    maxn = 0xAAAAAAA;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_6C4);
        fn_800F6464();
    }
    if (v->count + n <= (u32)v->unk0) {
        end = (M730SEG *)v->data + v->count;
        after = end - pos;
        if (n > (u32)after) {
            p = end;
            k = n;
            while (k > (u32)after) {
                *p = *val;
                p++;
                k--;
                v->count++;
            }
            for (q = pos; q < end; q++) {
                *p = *q;
                p++;
                v->count++;
            }
            for (p = pos, k = after; k != 0; k--) {
                *p = *val;
                p++;
            }
        } else {
            p = end;
            for (q = end - n; q < end; q++) {
                *p = *q;
                p++;
                v->count++;
            }
            if (end - (after - n) <= val && val < end) {
                val += n;
            }
            p = end;
            q = pos + (after - n);
            while (q > pos) {
                --q;
                --p;
                *p = *q;
            }
            for (p = pos, k = n; k != 0; k--) {
                *p = *val;
                p++;
            }
        }
    } else {
        old = v->data;
        newCount = v->count + n;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = NULL;
        cap = (v->unk0 != 0) ? (u32)v->unk0 : 1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        nbuf = fn_1_13F6C(cap * sizeof(M730SEG));
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_6E1);
            fn_800F6464();
        }
        tmp.data = nbuf;
        tmp.unk0 = cap;
        p = nbuf;
        for (q = old; q < pos; q++) {
            *p = *q;
            p++;
            tmp.count++;
        }
        for (k = n; k != 0; k--) {
            *p = *val;
            p++;
            tmp.count++;
        }
        for (q = pos; q < old + v->count; q++) {
            *p = *q;
            p++;
            tmp.count++;
        }
        {
            s32 t0 = tmp.unk0;
            void *t1 = tmp.data;
            s32 t2 = tmp.count;

            tmp.unk0 = v->unk0;
            tmp.data = v->data;
            tmp.count = v->count;
            v->unk0 = t0;
            v->data = t1;
            v->count = t2;
        }
        fn_1_E9B8(&tmp);
        if (tmp.data != 0) {
            fn_1_1406C(tmp.data);
        }
    }
}
#pragma dont_inline off


/* Fade-out state. */
void fn_1_B6C4(M730MARK *thisP)
{
    fn_1_B948((u8 *)thisP);
}
#pragma dont_inline off

/* Base of the marker class: only the vtable pointers and the sub object are torn down. */
M730MARK *fn_1_488C(M730MARK *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_26C;
        thisP->vtbl14 = lbl_1_data_26C + 0x10;
        fn_1_25AB8((struct M730Hook_s *)thisP->sub10, 0);
        fn_1_235AC(thisP, 0);
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

/* Adjustor thunks: secondary-base entry points that rewind this and tail call the primary. */
asm void fn_1_49D4(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_334C
}

/* Adjustor thunks: secondary-base entry points that rewind this and tail call the primary. */
asm void fn_1_49DC(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_4070
}

/* Adjustor thunks: secondary-base entry points that rewind this and tail call the primary. */
asm void fn_1_49E4(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_488C
}

#pragma dont_inline on
/* Quicksort on an array of f32 pointers (n <= 20: selection sort), pivot offset cycles through bss_28. */
void fn_1_49EC(f32 **first, f32 **last, M730CMP cmp)
{
    s32 n;
    f32 **piv;
    f32 **i;
    f32 **j;

    for (;;) {
        n = last - first;
        if (n <= 1) {
            break;
        }
        if (n <= 20) {
            fn_1_4EEC(first, last, cmp);
            break;
        }
        if (lbl_1_bss_54 == 0) {
            lbl_1_bss_50 = -4;
            lbl_1_bss_54 = 1;
        }
        i = first + (n / 4 + lbl_1_bss_50 % 5);
        if ((lbl_1_bss_50 = lbl_1_bss_50 + 1) >= 5) {
            lbl_1_bss_50 = -4;
        }
        j = first + (n * 3 / 4 + lbl_1_bss_50 % 5);
        if ((lbl_1_bss_50 = lbl_1_bss_50 + 1) >= 5) {
            lbl_1_bss_50 = -4;
        }
        piv = last - 1;
        fn_1_4DCC(i, j, piv, cmp);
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
            M730_SWAP(i, j);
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
                M730_SWAP(i, j);
                i++;
            }
        }
        if (i == first) {
            M730_SWAP(i, piv);
            i++;
            j = last;
            if (!cmp(*first, *--j)) {
                for (; i != last && !cmp(*first, *i); i++) {
                }
                if (i < j) {
                    M730_SWAP(i, j);
                }
            }
            if (i < j) {
                for (;;) {
                    while (!cmp(*first, *i)) {
                        i++;
                    }
                    do {
                        j--;
                    } while (cmp(*first, *j));
                    if (i >= j) {
                        break;
                    }
                    M730_SWAP(i, j);
                    i++;
                }
            }
            first = i;
        } else if (i - first < last - i) {
            fn_1_49EC(first, i, cmp);
            first = i;
        } else {
            fn_1_49EC(i, last, cmp);
            last = i;
        }
    }
}

/* Median of three: orders a, b, c around the pivot c. */
void fn_1_4DCC(f32 **a, f32 **b, f32 **c, M730CMP cmp)
{
    s32 ac;
    s32 cb;

    ac = !cmp(*c, *a);
    cb = !cmp(*b, *c);
    if ((u8)ac == 0 || (u8)cb == 0) {
        if ((u8)ac == 0 && (u8)cb == 0) {
            M730_SWAP(a, b);
        } else {
            if (cmp(*b, *a)) {
                M730_SWAP(a, b);
            }
            if ((u8)ac) {
                M730_SWAP(b, c);
            } else {
                M730_SWAP(a, c);
            }
        }
    }
}

/* Selection sort. */
void fn_1_4EEC(f32 **first, f32 **last, M730CMP cmp)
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
                M730_SWAP(m3, first);
            }
            first++;
        }
    }
}

#pragma dont_inline reset
/* Adjustor thunks: secondary-base entry points that rewind this and tail call the primary. */
asm void fn_1_6EE0(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_695C
}

/* Adjustor thunks: secondary-base entry points that rewind this and tail call the primary. */
asm void fn_1_6EE8(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_6220
}

extern s32 lbl_1_bss_C0;
extern s32 lbl_1_bss_C4;
extern f32 lbl_1_bss_C8;
extern s32 lbl_1_bss_CC;
extern s32 lbl_1_bss_D0;
extern s32 lbl_1_bss_D4;
extern f32 lbl_1_data_450[];

/* Static initializer: frame counts, camera angle, 2 s, 210 frames and two tuning floats in data_450. */
void fn_1_85A4(void)
{
    lbl_1_bss_C0 = fn_1_B64(5);
    lbl_1_bss_C4 = fn_1_B90(30);
    lbl_1_bss_C8 = 0.27240694f;
    lbl_1_bss_CC = fn_1_B90(2);
    lbl_1_bss_D0 = 210;
    lbl_1_bss_D4 = 210;
    lbl_1_data_450[1] = 200.0f;
    lbl_1_data_450[2] = 850.0f;
}


asm void fn_1_8664(void)
{
    nofralloc
    subi r3, r3, 0x18
    b fn_1_7D08
}

asm void fn_1_866C(void)
{
    nofralloc
    subi r3, r3, 0x18
    b fn_1_7C18
}

asm void fn_1_9C10(void)
{
    nofralloc
    subi r3, r3, 0x18
    b fn_1_8B58
}

asm void fn_1_9C18(void)
{
    nofralloc
    subi r3, r3, 0x18
    b fn_1_8A80
}

void fn_1_E3C(void)
{
}

void fn_1_19B0(void)
{
}

void fn_1_19B4(void)
{
}

void fn_1_5784(void)
{
}

/* Message handler: message type 0 enters the next state. */
void fn_1_695C(M730SMOBJ *volatile thisP, M730MSG *msg)
{
    switch (msg->type) {
    case 0:
        fn_1_69A4(thisP);
        break;
    }
}


void fn_1_69A0(void)
{
}

void fn_1_7F00(void)
{
}

void fn_1_8C70(void)
{
}

void fn_1_FFCC(void)
{
}

void *fn_1_134C8(void *a)
{
}

void fn_1_13CA0(void *a)
{
}

void fn_1_13CA4(void *a)
{
}

void fn_1_13CD0(void *alloc, void *p)
{
}

void fn_1_1A5B4(void)
{
}

void fn_1_1A5B8(void)
{
}

void fn_1_1A5BC(void)
{
}

void fn_1_1A5C0(void)
{
}

void fn_1_1A5C4(void)
{
}

void fn_1_1A5C8(void)
{
}


void fn_1_1A5D0(void)
{
}

void fn_1_1D114(void)
{
}

void fn_1_1D118(void)
{
}

#pragma dont_inline on
void fn_1_1D180(void *a, s32 b, s32 c)
{
}
#pragma dont_inline reset

void *fn_1_1F19C(void *a)
{
}

void *fn_1_1F1A8(void *p)
{
}

void fn_1_2158C(void *a)
{
}

void fn_1_21590(void *a)
{
}

void *fn_1_21594(void *p)
{
}

void fn_1_21598(void *p)
{
}

void fn_1_2159C(void *p)
{
}

void fn_1_215C8(void *alloc, void *p)
{
}

void fn_1_22C30(void *alloc, void *p)
{
}

void *fn_1_23248(void *a)
{
}

void fn_1_234C8(void *a)
{
}

void fn_1_234CC(void *a)
{
}

void *fn_1_24CB4(void *a)
{
}

void *fn_1_252B4(void *a)
{
}

void fn_1_259FC(void *a)
{
}

void fn_1_25A00(void *a)
{
}

void fn_1_25A04(void *a)
{
}

void fn_1_25A08(void *a)
{
}

void fn_1_25A34(void *alloc, void *p)
{
}

void fn_1_25A60(void *alloc, void *p)
{
}

void fn_1_27AF0(void)
{
}

void fn_1_27C90(void)
{
}

#pragma dont_inline reset
/* Slide state: finish the movie when it is done and keep sliding the viewports. */


/* Release of the view base: clears the singleton. */
M730VIEW *fn_1_10A4(M730VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_1C = NULL;
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* Tween step: returns the current value, advancing it while count <= limit. */
f32 fn_1_1100(M730TWEEN *t)
{
    f32 val;
    f64 num;
    f64 rate;

    val = t->cur;
    if (t->count <= t->limit) {
        num = ++t->count;
        rate = num / (f64)(t->limit + 1);
        val = t->from * (1.0 - rate) + t->to * rate;
        t->cur = val;
    }
    return val;
}

#pragma dont_inline reset
/* Release of the view base: clears the singleton. */
M730VIEW *fn_1_490C(M730VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_4C = NULL;
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

/* Release of the view base: clears the singleton. */
#pragma dont_inline on
void * fn_1_504C(void *this_, s16 del)
{
    if (this_ != 0) {
        fn_1_12A00();
        if (this_ != 0) {
            lbl_1_bss_64 = 0;
        }
        if (del > 0) {
            fn_1_1406C(this_);
        }
    }
    return this_;
}

/* Release of the view base: clears the singleton. */
M730VIEW *fn_1_519C(M730VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_64 = NULL;
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

/* Release of the view base: clears the singleton. */
M730VIEW *fn_1_6E84(M730VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_38 = NULL;
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

extern char lbl_1_data_418[];

/* Mic word select object constructor (singleton bss_28): opens the mic context and the selection window for player b. */
u8 *fn_1_6EF0(u8 *thisP, volatile s32 a, s32 b)
{
    char *path;

    lbl_1_bss_28 = thisP;
    M730_AT(s32, thisP, 0) = b;
    HuMCInit(0);
    path = lbl_1_data_418;
    M730_AT(s16, thisP, 4) = HuMCContextCreate(path);
    HuMCSessionSet(a);
    HuMCSelWinCreate(-10000.0f, -10002.0f);
    HuMCSelWinItemSet(0x2D0010, 5, (s16)b);
    return thisP;
}


/* Release of the view base: clears the singleton. */
extern void HuMCClose(void);
void * fn_1_6F9C(void *this_, s16 del)
{
    if (this_ != 0) {
        HuMCClose();
        if (this_ != 0) {
            lbl_1_bss_28 = 0;
        }
        if (del > 0) {
            fn_1_1406C(this_);
        }
    }
    return this_;
}

/* Release of the view base: clears the singleton. */
M730VIEW *fn_1_70C8(M730VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_28 = NULL;
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

/* Release of the view base: clears the singleton. */
M730VIEW *fn_1_EB7C(M730VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_2C = NULL;
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

/* Release of the view base: clears the singleton. */
M730VIEW *fn_1_13C44(M730VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_120 = NULL;
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

/* Release of the view base: clears the singleton. */
M730VIEW *fn_1_1AB38(M730VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_34 = NULL;
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

/* Release of the view base: clears the singleton. */
M730VIEW *fn_1_21518(M730VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_20 = NULL;
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

/* Release of the view base: clears the singleton. */
M730VIEW *fn_1_25858(M730VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_80 = NULL;
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

/* Release of the view base: clears the singleton. */
M730VIEW *fn_1_27BB4(M730VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_84 = NULL;
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
f32 fn_1_AF4(f32 sec)
{
    return 60.0f * sec;
}

#pragma dont_inline reset
/* Counts down, then starts the second model set and waits for both to finish. */
void fn_1_B114(u8 *thisP)
{
    u8 done = 0;
    M730MODELSET *set;

    if (((M730FRASH *)thisP)->unk34 > 0) {
        if (--((M730FRASH *)thisP)->unk34 == 0) {
            done = 1;
        }
    }
    if (((M730FRASH *)thisP)->unk34 <= 0) {
        set = (*(M730MODELSET **)&((M730FRASH *)thisP)->unk24);
        fn_1_C0BC(set);
        M730_SET_CB(((M730FRASH *)thisP)->unk10, lbl_1_data_660);
    }
}

/* Emitter state: counts down, then re-enables the model and goes idle. */


/* Ring tick: runs the delegate, then deletes itself once the fade finished. */


/* Ring tick: runs the delegate, then deletes itself once the fade finished. */


/* Vector buffer owners: free the buffer, then the object itself. */
M730INTVEC *fn_1_42A0(M730INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1406C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

extern M730DELEGATE lbl_1_data_380;
extern u8 lbl_1_data_3B8[];

/* Tile board constructor (singleton bss_38): model 0x6C0001, 16 tile objects, the list of free tiles. */
u8 *fn_1_5F64(u8 *thisP)
{
    M730INTVEC *tiles;
    M730INTVEC *free;
    s32 i;
    void *tile;
    void *tmp;

    lbl_1_bss_38 = thisP;
    fn_1_234D0(thisP, 2);
    fn_1_1DF9C((u8 *)&((M730BOARD *)thisP)->listener);
    fn_1_28108(&((M730BOARD *)thisP)->unk14, 0x6C0001);
    (*(void **)&((M730BOARD *)thisP)->base.vtbl) = lbl_1_data_3B8;
    ((M730BOARD *)thisP)->listener = lbl_1_data_3B8 + 0x10;
    ((M730BOARD *)thisP)->unk18 = lbl_1_data_380;
    tiles = &((M730BOARD *)thisP)->unk24;
    tiles->unk0 = 0;
    tiles->count = 0;
    tiles->data = 0;
    free = &((M730BOARD *)thisP)->unk30;
    free->unk0 = 0;
    free->count = 0;
    free->data = 0;
    ((M730BOARD *)thisP)->unk3C = 16;
    ((M730BOARD *)thisP)->unk40 = ((M730BOARD *)thisP)->unk3C;
    ((M730BOARD *)thisP)->unk44 = 1;
    fn_1_28948(&((M730BOARD *)thisP)->unk14, 1);
    for (i = 0; i < ((M730BOARD *)thisP)->unk3C; i++) {
        tile = fn_1_13F6C(0x18);
        if (tile != 0) {
            tile = fn_1_7124(tile, i);
        }
        tmp = tile;
        fn_1_44D4(tiles, tiles->data + tiles->count, 1, (s32 *)&tmp);
    }
    ((M730BOARD *)thisP)->unk3C = tiles->count;
    fn_1_686C(thisP);
    fn_1_63C4(thisP);
    fn_1_6464(thisP);
    fn_1_1E0A4((u8 *)&((M730BOARD *)thisP)->listener, 0);
    return thisP;
}


/* Vector buffer owners: free the buffer, then the object itself. */
M730INTVEC *fn_1_6100(M730INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1406C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

/* Vector buffer owners: free the buffer, then the object itself. */
M730INTVEC *fn_1_6CA8(M730INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1406C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

extern u32 lbl_1_rodata_5F8[9];
extern char lbl_1_data_5C8[];
extern char lbl_1_data_5D0[];
extern char lbl_1_data_5D8[];

#pragma dont_inline off
static M730MODELREC *M730_Mdl44(u8 *thisP)
{
    return ((M730FRASH *)thisP)->unk44;
}

/* Frash game state object (size 0x6C, singleton bss_2C): the field model (+0), the two tekubi markers (+0x24/+0x28),
 * the effect model (+0x44) with its frash1..6 objects, and the collision map of all four models. */
u8 *fn_1_9C30(u8 *thisP)
{
    M730INTVEC *vec;
    M730S16VEC cols;
    u8 *obj;
    u8 *obj2;
    u8 *eff;
    char name[8];
    s32 i;
    u16 id;

    lbl_1_bss_2C = thisP;
    fn_1_29C18(thisP, 0x6C0013);
    ((M730FRASH *)thisP)->unk10 = lbl_1_rodata_778;
    ((M730FRASH *)thisP)->unk1C = -1;
    ((M730BITS *)&((M730FRASH *)thisP)->unk20)->b7 = 0;
    ((M730BITS *)&((M730FRASH *)thisP)->unk20)->b6 = 0;
    obj = fn_1_13F6C(sizeof(M730MARKER));
    if (obj != 0) {
        obj = fn_1_BDE4(obj, 0x6C0014, thisP, lbl_1_data_5C8);
    }
    ((M730FRASH *)thisP)->unk24 = obj;
    obj2 = fn_1_13F6C(sizeof(M730MARKER));
    if (obj2 != 0) {
        obj2 = fn_1_BDE4(obj2, 0x6C0015, thisP, lbl_1_data_5D0);
    }
    ((M730FRASH *)thisP)->unk28 = obj2;
    ((M730FRASH *)thisP)->unk2C = 1.0f;
    ((M730FRASH *)thisP)->unk30 = 1.0f;
    ((M730FRASH *)thisP)->unk34 = 0;
    vec = &((M730FRASH *)thisP)->unk38;
    vec->unk0 = 0;
    vec->count = 0;
    vec->data = 0;
    eff = fn_1_13F6C(2);
    if (eff != 0) {
        eff = (u8 *)fn_1_28108((M730MODELREC *)eff, 0x6C0021);
    }
    (*(u8 **)&((M730FRASH *)thisP)->unk44) = eff;
    vec = &((M730FRASH *)thisP)->unk48;
    vec->unk0 = 0;
    vec->count = 0;
    vec->data = 0;
    vec = &((M730FRASH *)thisP)->unk54;
    vec->unk0 = 0;
    vec->count = 0;
    vec->data = 0;
    vec = &((M730FRASH *)thisP)->unk60;
    vec->unk0 = 0;
    vec->count = 0;
    vec->data = 0;
    fn_1_28948((M730MODELREC *)thisP, 2);
    fn_1_2900C((M730MODELREC *)thisP);
    fn_1_29ED0((M730MODEL2 *)thisP, lbl_1_rodata_5F8, 9);
    fn_1_285B4(thisP, 0x40000002);
    fn_1_28948(M730_Mdl44(thisP), 2);
    fn_1_2900C(M730_Mdl44(thisP));
    fn_1_29710(M730_Mdl44(thisP), 1.0f, 1);
    fn_1_285B4(M730_Mdl44(thisP), 0x40000002);
    fn_1_285B4(M730_Mdl44(thisP), 1);
    Hu3DModelClusterAttrSet(M730_Mdl44(thisP)->model, 0, 0xC0000002);
    for (i = 1; i <= 6; i++) {
        sprintf(name, lbl_1_data_5D8, i);
        fn_1_290A0(M730_Mdl44(thisP), name);
    }
    cols.unk0 = 0;
    cols.count = 0;
    cols.data = 0;
    id = ((M730MODELREC *)thisP)->model;
    fn_1_C83C(&cols, cols.data + cols.count, 1, &id);
    id = (*(M730MODELREC **)&((M730FRASH *)thisP)->unk24)->model;
    fn_1_C83C(&cols, cols.data + cols.count, 1, &id);
    id = (*(M730MODELREC **)&((M730FRASH *)thisP)->unk28)->model;
    fn_1_C83C(&cols, cols.data + cols.count, 1, &id);
    id = M730_Mdl44(thisP)->model;
    fn_1_C83C(&cols, cols.data + cols.count, 1, &id);
    MgActorColMapInit((s16 *)cols.data, cols.count, 8);
    for (i = 0; i < cols.count - 1; i++) {
        MgActorColMapMaskSet(i, 2);
    }
    MgActorColMapMaskSet(cols.count - 1, 4);
    if (cols.data != 0) {
        fn_1_1406C(cols.data);
    }
    return thisP;
}


/* Vector buffer owners: free the buffer, then the object itself. */
M730INTVEC *fn_1_A130(M730INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1406C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

/* Vector buffer owners: free the buffer, then the object itself. */
M730INTVEC *fn_1_158D8(M730INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1406C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

/* Vector buffer owners: free the buffer, then the object itself. */
M730INTVEC *fn_1_15B34(M730INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1406C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

/* Vector buffer owners: free the buffer, then the object itself. */
M730INTVEC *fn_1_28D70(M730INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1406C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

M730INTVEC *fn_1_4334(M730INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1406C(d);
            }
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

M730INTVEC *fn_1_6194(M730INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1406C(d);
            }
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

M730INTVEC *fn_1_6D3C(M730INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1406C(d);
            }
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

M730INTVEC *fn_1_A1C4(M730INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1406C(d);
            }
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

M730INTVEC *fn_1_1596C(M730INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1406C(d);
            }
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

M730INTVEC *fn_1_15BC8(M730INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1406C(d);
            }
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

M730INTVEC *fn_1_28E04(M730INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1406C(d);
            }
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

M730INTVEC *fn_1_43C0(M730INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            fn_1_1406C(d);
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

M730INTVEC *fn_1_C648(M730INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            fn_1_1406C(d);
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

static u32 VecAllocMax(void)
{
    return M730_VEC_MAX;
}

static u32 VecMaxSize2(M730INTVEC *vec)
{
    return VecAllocMax();
}

static u32 VecMaxSize(M730INTVEC *vec)
{
    return VecMaxSize2(vec);
}

static u32 VecCapacity(M730INTVEC *vec)
{
    return vec->unk0;
}

static s32 *VecEnd(M730INTVEC *vec)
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

/* std::vector<int>::insert(pos, n, value): +0 capacity, +4 size, +8 buffer. Errors print to stderr and abort. */
void fn_1_44D4(M730INTVEC *vec, s32 *pos, s32 n, s32 *val)
{
    s32 *end;
    s32 *src;
    s32 *dst;
    s32 elemsAfter;
    s32 idx;
    s32 newCount;
    s32 cap;
    s32 *old;
    s32 *buf;
    s32 k;
    u32 max;

    if (n == 0) {
        return;
    }
    max = VecMaxSize(vec);
    if (n > max || vec->count > max - n) {
        fprintf(&__files[2], "vector::insert length error\n");
        fn_800F6464();
    }
    if (vec->count + n <= VecCapacity(vec)) {
        end = VecEnd(vec);
        elemsAfter = end - pos;
        if (end - (elemsAfter - n) <= val && val < end) {
            val += n;
        }
        if (elemsAfter != 0) {
            VecCopyBackward(pos, end, end + n);
        }
        VecFill(pos, n, val);
        vec->count += n;
        return;
    }
    idx = pos - vec->data;
    old = vec->data;
    newCount = vec->count + n;
    cap = (vec->unk0 != 0) ? vec->unk0 : 1;
    while (newCount > cap) {
        if (cap < (max >> 1)) {
            cap <<= 1;
        } else {
            cap = max;
        }
    }
    buf = fn_1_13F6C(cap * 4);
    if (buf == 0) {
        fprintf(&__files[2], "Memory allocation failure");
        fn_800F6464();
    }
    vec->data = buf;
    VecFill(buf + idx, n, val);
    if (old != 0) {
        dst = vec->data;
        for (src = old; src < old + idx;) {
            *dst = *src;
            src++;
            dst++;
        }
        dst = vec->data + (idx + n);
        for (src = old + idx; src < old + vec->count;) {
            *dst = *src;
            src++;
            dst++;
        }
        fn_1_1406C(old);
    }
    vec->count = newCount;
    vec->unk0 = cap;
}

#pragma dont_inline on
/* Creates a spark at a with velocity b. */
void fn_1_3864(Vec *volatile a, Vec *volatile b)
{
    struct M730Spark_s *obj = fn_1_13F6C(0x2C);

    if (obj != 0) {
        obj = fn_1_38B8(obj, a, b);
    }
}

void fn_1_50B4(void *data)
{
    void *p = fn_1_13F6C(0x9C);

    if (p != 0) {
        p = fn_1_B98(p);
    }
}

void fn_1_50F8(void *data)
{
    void *obj = fn_1_13F6C(sizeof(M730BOARD));

    if (obj != 0) {
        obj = fn_1_5F64(obj);
    }
}

#pragma dont_inline reset
/* Derived game object destructor. */


/* Game vtable 0x10: hand control to the game thread until it yields, then run the engine updates. */
void fn_1_5748(M730GAME *game)
{
    fn_1_2F85C((u8 *)game + 0x30, 0);
    fn_1_1DA48();
    fn_1_23BDC();
    MgActorExec();
}

GAMESHELL *ShellGet(void)
{
    return lbl_1_bss_84;
}

#pragma dont_inline on
GAMESHELL *fn_1_27158(GAMESHELL *thisP)
{
    s32 i;

    lbl_1_bss_84 = thisP;
    thisP->vtbl = &lbl_1_data_1728;
    thisP->mode = 0;
    thisP->retHis = 1;
    fn_1_2F70C();
    for (i = 0; i < 8; i++) {
        thisP->winner[i] = -1;
    }
    return thisP;
}
#pragma dont_inline off

#pragma dont_inline on
GAMESHELL *fn_1_271DC(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = &lbl_1_data_1728;
        if (MgDataTbl[GwSystem.mgNo].type != MG_TYPE_BATTLE) {
            GAMESHELL *a = lbl_1_bss_84;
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
            lbl_1_bss_84 = NULL;
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
void fn_1_272E4(GAMESHELL *shell, s16 objMax, s32 prio)
{
    OMOBJMAN *objMan = omInitObjMan(objMax, prio);

    omGameSysInit(objMan);
    shell->vtbl->setup(shell, objMan);
    omAddObjEx(objMan, 0, 0, 0, -1, fn_1_273E4);
}

#pragma dont_inline reset
#pragma dont_inline on
void fn_1_27368(GAMESHELL *shell)
{
    OMOBJMAN *objMan = MgActorObjectSetup();

    shell->vtbl->setup(shell, objMan);
    omAddObjEx(objMan, 0, 0, 0, -1, fn_1_273E4);
}
#pragma dont_inline off

void fn_1_273D0(void)
{
    lbl_1_bss_14D = 1;
}

void fn_1_29BF0(void)
{
    lbl_1_bss_150 = 1;
}

void fn_1_29C04(void)
{
    lbl_1_bss_151 = 1;
}

void fn_1_273E4(OMOBJ *obj)
{
    if (omSysExitReq != 0 && !WipeCheckEnd()) {
        fn_1_27AA0();
        if (lbl_1_bss_14D == 0) {
            HuAudFadeOut(1000);
        }
        obj->objFunc = fn_1_274F4;
    } else {
        GAMESHELL *shell = ShellGet();

        fn_1_27488(shell);
    }
}

void fn_1_27488(GAMESHELL *shell)
{
    s32 done;

    VCALL(shell, update);
    done = 0;
    if (shell->mode > 0 && --shell->mode == 0) {
        done = 1;
    }
}

void fn_1_274F4(OMOBJ *obj)
{
    GAMESHELL *shell = ShellGet();
    GAMESHELL *del;
    s32 ret;

    if (WipeCheckEnd()) {
        fn_1_27488(shell);
        return;
    }
    shell->vtbl->onExit(shell);
    del = shell;
    if (del != 0) {
        del = del->vtbl->dtor(del, 1);
    }
    CharModelKill(-1);
    if (lbl_1_bss_14C == 0) {
        ret = 1;
    } else {
        ret = shell->retHis;
    }
    omOvlReturnEx(ret, 1);
}

#pragma dont_inline on
void fn_1_275F0(s32 player)
{
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 i;

    s = lbl_1_bss_84;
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
#pragma dont_inline off

s32 fn_1_27664(s32 player)
{
    GAMESHELL *shell = ShellGet();
    s32 *winner = shell->winner;
    s32 i;

    for (i = 0; i < 8; i++) {
        if (player == winner[i]) {
            return 1;
        }
    }
    return 0;
}

#pragma dont_inline on
void fn_1_276D8(void)
{
    GAMESHELL *a = lbl_1_bss_84;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 0);
}

void fn_1_27738(void)
{
    GAMESHELL *a = lbl_1_bss_84;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 1);
}


void fn_1_27814(void)
{
    GAMESHELL *shell = ShellGet();
    s32 *winner = shell->winner;
    s32 chr[8];
    s32 n, i, j, k, m;

    shell->mode = lbl_1_bss_144;
    for (n = 0; n < 8; n++) {
        if (winner[n] < 0) {
            break;
        }
        winner[n] = winner[n] | (GwPlayerConf[winner[n]].grp << 16);
    }
    if (n == 0) {
        GMesCreate(2, 2);
        return;
    }
    for (i = 1; i < n; i++) {
        for (j = i; j >= 1; j--) {
            s32 tmp;

            if (winner[j - 1] > winner[j]) {
                tmp = winner[j - 1];
                winner[j - 1] = winner[j];
                winner[j] = tmp;
            } else {
                break;
            }
        }
    }
    for (k = 0; k < n; k++) {
        winner[k] = winner[k] & 0xFFFF;
    }
    for (m = 0; m < 8; m++) {
        if (winner[m] < 0) {
            chr[m] = -1;
        } else {
            chr[m] = GwPlayerConf[winner[m]].charNo;
        }
    }
    GMesCreate(4, 3, chr[0], chr[1], chr[2], chr[3], chr[4], chr[5], chr[6], chr[7]);
}

void fn_1_279F4(s32 record)
{
    if (!_CheckFlag(GAME_FLAG_BATTLE_MG)) {
        GAMESHELL *a = lbl_1_bss_84;
        GAMESHELL *b = a;
        GAMESHELL *shell = b;

        shell->mesId = GMesCreate(14, record);
        HuAudJinglePlay(0x67);
    }
}

void fn_1_27A74(void)
{
    WipeCreate(1, 5, 60);
}

void fn_1_27AA0(void)
{
    WipeCreate(2, 0, 60);
}

void fn_1_27ACC(void)
{
    lbl_1_bss_14C = 1;
    omSysExitReq = 1;
}

#pragma dont_inline off
#pragma dont_inline on
void fn_1_27AF4(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
    while (WipeCheckEnd()) {
        fn_1_2F8E0(thread, 0);
    }
}
#pragma dont_inline off

#pragma dont_inline on
void fn_1_27B54(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(1, 5, 60);
    while (WipeCheckEnd()) {
        fn_1_2F8E0(thread, 0);
    }
}
#pragma dont_inline off

/* Holder pointer wrapper destructor: tears down the game data holder it points to. */
u8 **fn_1_5B70(u8 **thisP, s16 del)
{
    u8 *holder;

    if (thisP != 0) {
        holder = *thisP;
        if (holder != 0) {
            fn_1_504C((M730GAMEDATA *)(holder + 0x34), -1);
            fn_1_2FE74(holder + 4, -1);
            fn_1_23728(holder, -1);
            fn_1_1406C(holder);
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

/* Static initializer of the timing and view constants. */
void fn_1_5DBC(void)
{
    lbl_1_bss_68 = fn_1_B90(2);
    lbl_1_bss_6C = (s32)fn_1_AE0(3.5);
    lbl_1_bss_70 = (s32)fn_1_AE0(3.5);
    lbl_1_bss_74 = fn_1_B64(5);
    lbl_1_bss_78 = fn_1_B90(30);
    lbl_1_bss_7C = 0.27240694f;
}

#pragma dont_inline on
/* PORT: rodata constants differ from SecToFramesF: [['lbl_1_rodata_50', 'lbl_1_rodata_6A0'], ['lbl_1_rodata_50', 'lbl_1_rodata_6A0']] */
f64 fn_1_AE0(f64 sec)
{
    return 60.0 * sec;
}

/* PORT: rodata constants differ from SecToFramesF: [['lbl_1_rodata_3D0', 'lbl_1_rodata_6A0'], ['lbl_1_rodata_3D0', 'lbl_1_rodata_6A0']] */
f64 fn_1_4980(f64 sec)
{
    return 3.141592653589793 * sec;
}

/* PORT: rodata constants differ from SecToFramesF: [['lbl_1_rodata_6F0', 'lbl_1_rodata_6A0'], ['lbl_1_rodata_6F0', 'lbl_1_rodata_6A0']] */
f64 fn_1_EBD8(f64 sec)
{
    return 0.016666666666666666 * sec;
}

void fn_1_EC44(s32 *arr, s32 n)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < n; i++) {
        arr[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_F048(arr, arr + n);
    for (j = 0; j < n; j++) {
        arr[j] &= 7;
    }
    for (k = 0; k < n; k++) {
    }
}

/* Same for the 4 players, keeps the first 2. */
void fn_1_ECF8(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_F048(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 2; l++) {
        out[l] = tmp[l];
    }
}

/* Same, keeps all 4 (two identical copies). */
void fn_1_EDD4(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_F048(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

/* Same, keeps all 4 (two identical copies). */
void fn_1_EEB0(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_F048(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

/* Sorts all 8 players in place (the world setup uses it to get the slot order). */
void fn_1_EF8C(u32 *out)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 8; i++) {
        out[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_F048((s32 *)out, (s32 *)out + 8);
    for (j = 0; j < 8; j++) {
        out[j] &= 7;
    }
    for (k = 0; k < 8; k++) {
    }
}

/* Quicksort (n <= 20: selection sort); the pivot offset cycles through bss_158. */
void fn_1_F048(s32 *first, s32 *last)
{
    s32 n;
    s32 *piv;
    s32 *i;
    s32 *j;
    s32 *k;
    M730ICMP cmp;
    M730ICMP cmp2;

    for (;;) {
        n = last - first;
        if (n <= 1) {
            break;
        }
        if (n <= 20) {
            fn_1_FAB0(first, last);
            break;
        }
        if (lbl_1_bss_11C == 0) {
            lbl_1_bss_118 = -4;
            lbl_1_bss_11C = 1;
        }
        i = first + (n / 4 + lbl_1_bss_118 % 5);
        if ((lbl_1_bss_118 = lbl_1_bss_118 + 1) >= 5) {
            lbl_1_bss_118 = -4;
        }
        j = first + (n * 3 / 4 + lbl_1_bss_118 % 5);
        if ((lbl_1_bss_118 = lbl_1_bss_118 + 1) >= 5) {
            lbl_1_bss_118 = -4;
        }
        piv = last - 1;
        fn_1_F2AC(i, j, piv);
        cmp.piv = piv;
        k = fn_1_F39C(first, piv, &cmp);
        if (k == first) {
            M730_ISWAP(k, first);
            k++;
            cmp2.piv = first;
            k = fn_1_F6C8(k, last, &cmp2);
            first = k;
        } else if (k - first < last - k) {
            fn_1_F048(first, k);
            first = k;
        } else {
            fn_1_F048(k, last);
            last = k;
        }
    }
}

/* Median of three: orders a, b, c around the pivot c. */
void fn_1_F2AC(s32 *a, s32 *b, s32 *c)
{
    s32 ac;
    s32 cb;

    ac = !(*c < *a);
    cb = !(*b < *c);
    if ((u8)ac == 0 || (u8)cb == 0) {
        if ((u8)ac == 0 && (u8)cb == 0) {
            M730_ISWAP(a, b);
        } else {
            if (*b < *a) {
                M730_ISWAP(a, b);
            }
            if ((u8)ac) {
                M730_ISWAP(b, c);
            } else {
                M730_ISWAP(a, c);
            }
        }
    }
}

#pragma dont_inline off
static inline u8 M730_ILt0(s32 *a, s32 *b)
{
    return *a < *b;
}

static inline u8 M730_ILt1(M730ICMP *c, s32 *a)
{
    return M730_ILt0(a, c->piv);
}

static inline u8 M730_IGt0(s32 *a, s32 *b)
{
    return *a < *b;
}

static inline u8 M730_IGt1(M730ICMP *c, s32 *a)
{
    return M730_IGt0(c->piv, a);
}

/* Partition with the predicate x < *piv. */
s32 *fn_1_F39C(s32 *first, s32 *last, M730ICMP *cmp)
{
    u8 a;
    u8 b;
    s32 *i;
    s32 *j;

    if (first == last) {
        return first;
    }
    a = M730_ILt1(cmp, first);
    last--;
    b = !M730_ILt1(cmp, last);
    if (a && b) {
        j = last;
        first++;
        i = first;
        for (;;) {
            while (M730_ILt1(cmp, i)) {
                i++;
            }
            do {
                j--;
            } while (!(M730_ILt1(cmp, j)));
            if (i < j) {
                M730_ISWAP(i, j);
                i++;
            } else {
                return i;
            }
        }
    } else if (b) {
        if (first == last) {
            return first;
        }
        do {
            last--;
            if (first == last) {
                break;
            }
        } while (!(M730_ILt1(cmp, last)));
        if (first == last) {
            return first;
        }
    } else if (a) {
        last++;
        first++;
        while (first != last && M730_ILt1(cmp, first)) {
            first++;
        }
        if (first == last) {
            return first;
        }
        last--;
    }
    M730_ISWAP(first, last);
    j = last;
    first++;
    i = first;
    for (;;) {
        while (M730_ILt1(cmp, i)) {
            i++;
        }
        do {
            j--;
        } while (!(M730_ILt1(cmp, j)));
        if (i < j) {
            M730_ISWAP(i, j);
            i++;
        } else {
            return i;
        }
    }
}

/* Same partition with the predicate !(*piv < x). */
s32 *fn_1_F6C8(s32 *first, s32 *last, M730ICMP *cmp)
{
    u8 a;
    u8 b;
    s32 *i;
    s32 *j;

    if (first == last) {
        return first;
    }
    a = !M730_IGt1(cmp, first);
    last--;
    b = !!M730_IGt1(cmp, last);
    if (a && b) {
        j = last;
        first++;
        i = first;
        for (;;) {
            while (!(M730_IGt1(cmp, i))) {
                i++;
            }
            do {
                j--;
            } while ((M730_IGt1(cmp, j)));
            if (i < j) {
                M730_ISWAP(i, j);
                i++;
            } else {
                return i;
            }
        }
    } else if (b) {
        if (first == last) {
            return first;
        }
        do {
            last--;
            if (first == last) {
                break;
            }
        } while ((M730_IGt1(cmp, last)));
        if (first == last) {
            return first;
        }
    } else if (a) {
        last++;
        first++;
        while (first != last && !(M730_IGt1(cmp, first))) {
            first++;
        }
        if (first == last) {
            return first;
        }
        last--;
    }
    M730_ISWAP(first, last);
    j = last;
    first++;
    i = first;
    for (;;) {
        while (!(M730_IGt1(cmp, i))) {
            i++;
        }
        do {
            j--;
        } while ((M730_IGt1(cmp, j)));
        if (i < j) {
            M730_ISWAP(i, j);
            i++;
        } else {
            return i;
        }
    }
}

#pragma dont_inline on
/* Selection sort. */
void fn_1_FAB0(s32 *first, s32 *last)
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
                M730_ISWAP(m3, first);
            }
            first++;
        }
    }
}

s32 fn_1_B90(s32 sec)
{
    return sec * 60;
}

#pragma dont_inline reset
/* Adjustor thunks of the game object's secondary bases. */
asm void fn_1_5E7C(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_5788
}

/* Adjustor thunks of the game object's secondary bases. */
asm void fn_1_5E84(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_55CC
}


/* Model set destructor (vtable 0x08): clears the singleton. */


/* Model set destructor (vtable 0x08): clears the singleton. */


/* Model set destructor (vtable 0x08): clears the singleton. */


/* First state: initialise every cell from the game rows, then idle. */


extern M730DELEGATE lbl_1_data_4AC;
extern M730DELEGATE lbl_1_data_4C4;

/* Player state: once the character model is done, fades and switches to state data_4AC. */
void fn_1_816C(u8 *thisP)
{
    M730CHAR *model = (*(M730CHAR **)&((M730PICKPLAYER *)thisP)->unk3C);

    if (!fn_1_A4D8(model)) {
        fn_1_846C(thisP);
        M730_SET_CB(((M730PICKPLAYER *)thisP)->unk30, lbl_1_data_4AC);
    }
}

/* Same for the second player state (data_4C4). */
void fn_1_825C(u8 *thisP)
{
    M730CHAR *model = (*(M730CHAR **)&((M730PICKPLAYER *)thisP)->unk3C);

    if (!fn_1_A4D8(model)) {
        fn_1_846C(thisP);
        M730_SET_CB(((M730PICKPLAYER *)thisP)->unk30, lbl_1_data_4C4);
    }
}


/* First state: initialise every cell from the game rows, then idle. */
#pragma dont_inline on
void fn_1_81F4(M730PICKPLAYER *thisP)
{
    fn_1_8408(thisP);
    M730_SET_CB(thisP->unk30, lbl_1_data_4B8);
}
#pragma dont_inline off

/* First state: initialise every cell from the game rows, then idle. */


/* First state: initialise every cell from the game rows, then idle. */
void fn_1_C0BC(M730MODELSET *thisP)
{
    fn_1_C5DC(thisP);
    M730_SET_CB(thisP->cb, lbl_1_data_6AC);
}

/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_5EE4(void)
{
    lbl_1_bss_88 = fn_1_B90(2);
    lbl_1_bss_8C = (s32)fn_1_AE0(3.5);
    lbl_1_bss_90 = (s32)fn_1_AE0(3.5);
}

/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
/* PORT: rodata constants differ from fn_1_6FA8: [['lbl_1_rodata_BD0', 'lbl_1_rodata_750'], ['lbl_1_rodata_BD0', 'lbl_1_rodata_750'], ['lbl_1_rodata_BD0', 'lbl_1_rodata_750'], ['lbl_1_rodata_BD0', 'lbl_1_rodata_750']] */
void fn_1_27C10(void)
{
    lbl_1_bss_140 = fn_1_B90(2);
    lbl_1_bss_144 = (s32)fn_1_AE0(3.5);
    lbl_1_bss_148 = (s32)fn_1_AE0(3.5);
}

/* Player controller destructor: deletes the controller, then the base parts. */


extern M730DELEGATE lbl_1_data_52C;
extern f32 lbl_1_bss_F0; /* player collision radius */
extern u32 lbl_1_rodata_550[4];

extern Vec lbl_1_data_508[3]; /* start positions: x = -180, 0, 180 */
extern s8 lbl_1_bss_100; /* start positions initialised */
extern s32 lbl_1_bss_FC; /* players still standing */

/* Creates the three player objects for the given players (players[i], start position data_508[i]). */
#pragma dont_inline on
void fn_1_8684(s32 *players)
{
    s32 i;
    u8 *obj;

    if (lbl_1_bss_100 == 0) {
        lbl_1_data_508[0].x = -180.0f;
        lbl_1_data_508[1].x = 0.0f;
        lbl_1_data_508[2].x = 180.0f;
        lbl_1_bss_100 = 1;
    }
    for (i = 0; i < 3; i++) {
        obj = fn_1_13F6C(sizeof(M730MGPLAYER));
        if (obj != 0) {
            obj = fn_1_8790(obj, players[i], &lbl_1_data_508[i]);
        }
    }
    CharEffectLayerSet(3);
    lbl_1_bss_FC = 3;
}
#pragma dont_inline off


/* Player object constructor (size 0x74): char model, state delegate (+0x30), flags (+0x40, bit 4 set), spawn position
 * (+0x44 and current +0x50), the controller (+0x70: COM controller 0x58 bytes when the player is a COM, else 8 bytes)
 * and the MgPlayer (+0x3C) with fn_1_98B4 as its correction hook. */
u8 *fn_1_8790(u8 *thisP, s32 idx, Vec *pos)
{
    MGACTOR_PARAM param;
    u8 *comCtrl;
    u8 *humCtrl;
    u8 *ctrl;
    u8 *ctrl2;

    fn_1_2BCD4((M730CHROBJ *)thisP, idx);
    fn_1_17B48(&((M730MGPLAYER *)thisP)->chr.ch);
    fn_1_234D0((u8 *)&((M730MGPLAYER *)thisP)->obj, 0);
    fn_1_1DF9C((u8 *)&((M730MGPLAYER *)thisP)->listener);
    ((M730MGPLAYER *)thisP)->unk2C = lbl_1_data_594;
    (*(void **)&((M730MGPLAYER *)thisP)->obj.vtbl) = lbl_1_data_594 + 8;
    ((M730MGPLAYER *)thisP)->listener = lbl_1_data_594 + 0x18;
    ((M730MGPLAYER *)thisP)->unk30 = lbl_1_data_52C;
    ((M730BITS *)&((M730MGPLAYER *)thisP)->unk40)->b7 = 0;
    ((M730BITS *)&((M730MGPLAYER *)thisP)->unk40)->b6 = 0;
    ((M730BITS *)&((M730MGPLAYER *)thisP)->unk40)->b5 = 0;
    ((M730BITS *)&((M730MGPLAYER *)thisP)->unk40)->b4 = 1;
    ((M730BITS *)&((M730MGPLAYER *)thisP)->unk40)->b3 = 0;
    ((M730MGPLAYER *)thisP)->unk44 = *pos;
    ((M730MGPLAYER *)thisP)->unk50 = *pos;
    ((M730MGPLAYER *)thisP)->unk68 = 0.0f;
    ((M730MGPLAYER *)thisP)->unk6C = 0.0f;
    if ((u8)fn_1_2BD7C(thisP)) {
        comCtrl = fn_1_13F6C(0x58);
        if (comCtrl != 0) {
            comCtrl = fn_1_19B8(comCtrl, thisP);
        }
        ctrl = comCtrl;
    } else {
        humCtrl = fn_1_13F6C(8);
        if (humCtrl != 0) {
            humCtrl = fn_1_1924(humCtrl, thisP);
        }
        ctrl = humCtrl;
    }
    ctrl2 = ctrl;
    ((M730MGPLAYER *)thisP)->unk70 = ctrl2;
    param.height = fn_1_2CA68((M730CHROBJ *)thisP);
    param.radius = lbl_1_bss_F0;
    param.param = idx;
    param.type = 0;
    param.narrowHook = 0;
    param.attr = 0;
    param.correctHookParam = (int)thisP;
    param.correctHook = (MGACTOR_CORRECT_HOOK)fn_1_98B4;
    ((M730MGPLAYER *)thisP)->unk3C = MgPlayerCreate((s16)idx, &param, 2, 1, 0x33, 0);
    MgPlayerAttrSet(((M730MGPLAYER *)thisP)->unk3C, 1);
    MgPlayerVibrateCreate(((M730MGPLAYER *)thisP)->unk3C);
    MgActorColMaskSet(((M730MGPLAYER *)thisP)->unk3C->actor, 0);
    ((M730MGPLAYER *)thisP)->unk5C.x = 0.0f;
    ((M730MGPLAYER *)thisP)->unk5C.y = 0.0f;
    ((M730MGPLAYER *)thisP)->unk5C.z = 0.0f;
    MgActorPosSetHit(((M730MGPLAYER *)thisP)->unk3C, (HuVecF *)&((M730MGPLAYER *)thisP)->unk50);
    MgActorRotYSet(((M730MGPLAYER *)thisP)->unk3C->actor, ((M730MGPLAYER *)thisP)->unk68);
    fn_1_17CB4(&((M730MGPLAYER *)thisP)->chr.ch, (s16)((M730MGPLAYER *)thisP)->unk3C->actor->mdlId, fn_1_2BD44(thisP));
    fn_1_28948((M730MODELREC *)&((M730MGPLAYER *)thisP)->chr.ch.model, 3);
    fn_1_2900C((M730MODELREC *)&((M730MGPLAYER *)thisP)->chr.ch.model);
    fn_1_17D88((u8 *)&((M730MGPLAYER *)thisP)->chr.ch, lbl_1_rodata_550, 4);
    fn_1_1E0A4((u8 *)&((M730MGPLAYER *)thisP)->listener, 0);
    return thisP;
}


/* Player controller destructor: deletes the controller, then the base parts. */
M730MGPLAYER *fn_1_8A80(void *this_, s16 del)
{
    M730MGPLAYER *thisP = this_;

    if (thisP != 0) {
        thisP->unk2C = lbl_1_data_594;
        *(void **)&thisP->obj.vtbl = lbl_1_data_594 + 8;
        thisP->listener = lbl_1_data_594 + 0x18;
        if (&thisP->unk70 != 0) {
            void **c = (void **)thisP->unk70;

            if (c != 0) {
                typedef void *(*DtorFn)(void *, s32);

                c = ((DtorFn)((void **)*c)[2])(c, 1);
            }
        }
        fn_1_1DFB8(&thisP->listener, 0);
        fn_1_235AC(&thisP->obj, 0);
        fn_1_17BA0(&thisP->chr.ch, 0);
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

/* Cool-down state: plays the next motion when the timer runs out. */
extern f32 lbl_1_rodata_20;

void fn_1_858(u8 *thisP)
{
    u8 done = 0;

    if (M730_AT(s32, thisP, 0x2C) > 0) {
        if (--M730_AT(s32, thisP, 0x2C) == 0) {
            done = 1;
        }
    }
    if (done) {
        fn_1_2A088((M730MODEL2 *)(thisP + 0x10), 0x6C0024, (f32)fn_1_AE0(3.5), lbl_1_rodata_20, 0x40000001);
        M730_AT(f32, thisP, 0x34) = lbl_1_rodata_20;
        M730_AT(s32, thisP, 0x30) = fn_1_2CC1C(3) + 1;
        M730_SET_CB(M730_AT(M730DELEGATE, thisP, 0x20), lbl_1_data_24);
    }
}

void fn_1_80C4(M730PICKPLAYER *thisP)
{
    if (fn_1_298B8((M730MODELREC *)&thisP->chr.ch)) {
        fn_1_17F10(&thisP->chr.ch, 0xB00000, (f32)fn_1_AE0(lbl_1_rodata_530), lbl_1_rodata_524, 0x40000001);
        M730_SET_CB(thisP->unk30, lbl_1_data_4A0);
    }
}

M730CTRLHOLDER *fn_1_84D0(M730CTRLHOLDER *thisP, s16 del)
{
    if (thisP != 0) {
        M730CTRL *c = thisP->ctrl;

        if (c != 0) {
            c = c->vtbl->dtor(c, 1);
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

extern M730DELEGATE lbl_1_data_564;

/* Correction hook of the player's MgActor: a hit on a wall with code bit 0x100 (a bomb) knocks the player out once:
 * random launch speed, despawn, spin, vibration and the hit animation, then the fall state. The last one to fall
 * reports 4 to the game. */
void fn_1_98B4(MGACTOR *volatile actor, u8 *thisP)
{
    u32 code;

    code = 0;
    if (MgActorColCodeSet(actor, &code) != 0 && (code & 0x100) != 0 && !((M730BITS *)&((M730MGPLAYER *)thisP)->unk40)->b6) {
        ((M730BITS *)&((M730MGPLAYER *)thisP)->unk40)->b6 = 1;
        ((M730MGPLAYER *)thisP)->unk5C.y = fn_1_30C8(16.0);
        ((M730MGPLAYER *)thisP)->unk5C.z = fn_1_30C8(-16.0);
        ((M730MGPLAYER *)thisP)->unk68 = 0.0f;
        MgPlayerDespawn(((M730MGPLAYER *)thisP)->unk3C);
        fn_1_288C8((M730MODELREC *)&((M730MGPLAYER *)thisP)->chr.ch.model, 1.0f);
        fn_1_181EC(&((M730MGPLAYER *)thisP)->chr.ch);
        ((M730BITS *)&((M730MGPLAYER *)thisP)->unk40)->b7 = 1;
        fn_1_2BDC4((s32 *)thisP, 2, 0x18);
        fn_1_17F10((u8 *)&((M730MGPLAYER *)thisP)->chr.ch, 0xB0001B, (f32)fn_1_AE0(0.2), 0.0f, 0x40000001);
        M730_SET_CB(((M730MGPLAYER *)thisP)->unk30, lbl_1_data_564);
        if ((lbl_1_bss_FC -= 1) == 0) {
            fn_1_1E3BC(0, 4, 0.0f);
        }
    }
}


M730CTRLHOLDER *fn_1_9A60(M730CTRLHOLDER *thisP, s16 del)
{
    if (thisP != 0) {
        M730CTRL *c = thisP->ctrl;

        if (c != 0) {
            c = c->vtbl->dtor(c, 1);
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* Frames to whole seconds. */
/* PORT: rodata constants differ from fn_1_C738: [['lbl_1_rodata_5D8', 'lbl_1_rodata_2C8'], ['lbl_1_rodata_5D8', 'lbl_1_rodata_2C8']] */
s32 fn_1_9ADC(s32 frames)
{
    return (1.0 / 60.0) * frames;
}

#pragma dont_inline reset
asm void fn_1_8674(void)
{
    nofralloc
    subi r3, r3, 0x28
    b fn_1_7D48
}

asm void fn_1_867C(void)
{
    nofralloc
    subi r3, r3, 0x28
    b fn_1_7C18
}

asm void fn_1_9C20(void)
{
    nofralloc
    subi r3, r3, 0x28
    b fn_1_8BD0
}

asm void fn_1_9C28(void)
{
    nofralloc
    subi r3, r3, 0x28
    b fn_1_8A80
}

/* Slot object dtor (see fn_1_5D0): own vtable at 0x8, model sub-object at 0x10, then base dtor. */
void *fn_1_6DC(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        M730_AT(void *, thisP, 0x8) = &lbl_1_data_30;
        fn_1_29DA8((M730MODEL2 *)(thisP + 0x10), 0);
        fn_1_235AC(thisP, 0);
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

void fn_1_410(register M730CHARCTRL *thisP)
{
    if ((s32)fn_1_13E24(&thisP->unk20) != 0) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x20
        }
        fn_1_13EF8();
        asm {
            nop
        }
    }
}

extern s32 lbl_1_bss_A8;
extern s32 lbl_1_bss_AC;
extern f32 lbl_1_bss_B0;
extern f32 lbl_1_bss_B4;
extern f32 lbl_1_bss_B8;

/* Static initializer: frame counts and the tile grid constants (camera angle, half extent 600, tile size 300). */
void fn_1_79BC(void)
{
    lbl_1_bss_A8 = fn_1_B64(5);
    lbl_1_bss_AC = fn_1_B90(30);
    lbl_1_bss_B0 = 0.27240694f;
    lbl_1_bss_B4 = 600.0f;
    lbl_1_bss_B8 = 300.0f;
}


/* ---- Slice 0xBC40-0xEA10: viewport / camera / positional sound helpers (same code as m782DLL) ---- */
asm void fn_1_7A48(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_78C0
}

/* ---- Slice 0xBC40-0xEA10: viewport / camera / positional sound helpers (same code as m782DLL) ---- */
asm void fn_1_7A50(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_792C
}

/* ---- Slice 0xBC40-0xEA10: viewport / camera / positional sound helpers (same code as m782DLL) ---- */
asm void fn_1_1799C(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_1793C
}

/* ---- Slice 0xBC40-0xEA10: viewport / camera / positional sound helpers (same code as m782DLL) ---- */
asm void fn_1_179A4(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_176C4
}

#pragma dont_inline off
/* First camera whose bit is set in mask. */
HU3D_CAMERA *fn_1_FB50(u16 mask)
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

M730SNDVIEW *fn_1_FBB4(u16 mask)
{
    s32 i;
    M730SNDVIEW *v;

    v = lbl_1_data_700;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_700;
}

/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */
f32 fn_1_FC18(Vec *pos, Vec *out, HU3D_CAMERA *cam, M730SNDVIEW *view)
{
    Vec tmp;
    Mtx m;
    f32 t;
    f32 h;
    f32 w;
    f32 z;

    C_MTXLookAt(m, &cam->pos, &cam->up, &cam->target);
    PSMTXMultVec(m, pos, &tmp);
    t = tan(0.017453292f * (cam->fov / 2));
    z = tmp.z;
    {
        f64 az = fabs(z);

        h = t * az;
    }
    w = h * view->aspect;
    out->x = tmp.x / w;
    out->y = tmp.y / h;
    out->z = -tmp.z;
    PSVECSubtract(pos, &cam->pos, &tmp);
    return PSVECMag(&tmp);
}

/* Distance to a position -> an eased value in [lo, hi] (squared falloff between near and far). */
s32 fn_1_FD6C(f32 dist)
{
    M730RANGE *r = &lbl_1_data_7C0;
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
s16 fn_1_FE60(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);
    s32 r;
    s32 r2;

    if (v < range[0]) {
        r = range[0];
    } else {
        if (v > range[1]) {
            r2 = range[1];
        } else {
            r2 = v;
        }
        r = r2;
    }
    return r;
}

s32 fn_1_7044(s32 id)
{
    HuMCSessionClose();
    HuMCListenerKill();
}

#pragma dont_inline on
s32 fn_1_FF50(s32 id)
{
    return HuAudFXPlay(id);
}
#pragma dont_inline off

void fn_1_FF78(s32 id)
{
    HuAudFXStop(id);
}

/* Sets the distance range table (data_710). */
#pragma dont_inline on
void fn_1_FFA0(s32 lo, s32 hi, f32 far, f32 near)
{
    M730RANGE *r = &lbl_1_data_7C0;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}
#pragma dont_inline off

/* Sets the view entries of every camera bit in mask. */
void fn_1_FFD0(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M730SNDVIEW *v;
    s32 i;

    v = lbl_1_data_700;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}

/* View layouts by player count / split mode. */
/* PORT: rodata constants differ from fn_1_C130: [['lbl_1_rodata_73C', 'lbl_1_rodata_B74'], ['lbl_1_rodata_73C', 'lbl_1_rodata_B74'], ['lbl_1_rodata_73C', 'lbl_1_rodata_B74'], ['lbl_1_rodata_73C', 'lbl_1_rodata_B74'], ['lbl_1_rodata_73C', 'lbl_1_rodata_B74'], ['lbl_1_rodata_73C', 'lbl_1_rodata_B74'], ['lbl_1_rodata_73C', 'lbl_1_rodata_B74'], ['lbl_1_rodata_73C', 'lbl_1_rodata_B74']] */
void fn_1_10030(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_FFD0(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_FFD0(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_FFD0(1, 0x30, 0x40, 0.59999996f);
        fn_1_FFD0(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_FFD0(5, 0x30, 0x40, 1.2f);
        fn_1_FFD0(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_FFD0(1, 0x30, 0x38, 0.29999998f);
        fn_1_FFD0(2, 0x38, 0x40, 0.29999998f);
        fn_1_FFD0(4, 0x40, 0x48, 0.29999998f);
        fn_1_FFD0(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}

/* Volume of a sound for a position seen by the cameras in mask. */
s32 fn_1_10458(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_FB50(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_FD6C(PSVECMag(&d));
}

f32 M730_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M730SNDVIEW *view)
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

s16 fn_1_105DC(u16 mask, Vec *pos)
{
    M730SNDVIEW *view = fn_1_FBB4(mask);
    HU3D_CAMERA *cam = fn_1_FB50(mask);
    Vec out;

    M730_Proj(pos, &out, cam, view);
    return fn_1_FE60(&out.x, (s32 *)view);
}

/* Volume and pan of a sound at a position, written to *vol and *pan. */
void fn_1_10874(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M730SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_FBB4(mask);
    dist = M730_Proj(pos, &out, fn_1_FB50(mask), view);
    *vol = fn_1_FD6C(dist);
    *pan = fn_1_FE60(&out.x, (s32 *)view);
}

void fn_1_10C54(u16 mask, s32 id, Vec *pos)
{
    M730SNDVIEW *view;
    M730SNDVIEW *v;
    Vec out;
    f32 dist;
    s16 pan;

    v = fn_1_FBB4(mask);
    view = v;
    dist = M730_Proj(pos, &out, fn_1_FB50(mask), view);
    pan = fn_1_FE60(&out.x, (s32 *)view);
    HuAudFXPlayPan(id, pan);
}

void fn_1_10F14(u16 mask, s32 id, Vec *pos, u16 delay)
{
    M730SNDVIEW *view;
    M730SNDVIEW *v;
    Vec out;
    f32 dist;
    s16 pan;

    v = fn_1_FBB4(mask);
    view = v;
    dist = M730_Proj(pos, &out, fn_1_FB50(mask), view);
    pan = fn_1_FE60(&out.x, (s32 *)view);
    HuAudFXPlayDelayPan(id, pan, delay);
}

void fn_1_111DC(u16 mask, s32 id, Vec *pos)
{
    M730SNDVIEW *view;
    M730SNDVIEW *v;
    Vec out;
    f32 dist;
    s16 vol;
    s32 pan;

    v = fn_1_FBB4(mask);
    view = v;
    dist = M730_Proj(pos, &out, fn_1_FB50(mask), view);
    vol = fn_1_FD6C(dist);
    pan = fn_1_FE60(&out.x, (s32 *)view);
    HuAudFXPlayVolPan(id, vol, pan);
}

void fn_1_115D4(u16 mask, s32 id, Vec *pos, u16 delay)
{
    M730SNDVIEW *view;
    M730SNDVIEW *v;
    Vec out;
    f32 dist;
    s16 vol;
    s32 pan;

    v = fn_1_FBB4(mask);
    view = v;
    dist = M730_Proj(pos, &out, fn_1_FB50(mask), view);
    vol = fn_1_FD6C(dist);
    pan = fn_1_FE60(&out.x, (s32 *)view);
    HuAudFXPlayDelayVolPan(id, vol, pan, delay);
}

s16 fn_1_119D4(u16 mask, s32 id, Vec *pos)
{
    M730SNDVIEW *view;
    M730SNDVIEW *v;
    Vec out;
    f32 dist;
    s16 pan;

    v = fn_1_FBB4(mask);
    view = v;
    dist = M730_Proj(pos, &out, fn_1_FB50(mask), view);
    pan = fn_1_FE60(&out.x, (s32 *)view);
    HuAudFXPanning(id, pan);
    return pan;
}

void fn_1_11CA4(u16 mask, s32 charNo, Vec *pos)
{
    M730SNDVIEW *view;
    M730SNDVIEW *v;
    Vec out;
    f32 dist;
    s16 pan;

    v = fn_1_FBB4(mask);
    view = v;
    dist = M730_Proj(pos, &out, fn_1_FB50(mask), view);
    pan = fn_1_FE60(&out.x, (s32 *)view);
    CharModelVoicePanSet(charNo, pan);
}

s32 fn_1_11F64(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_FB50(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_FD6C(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}

void fn_1_12104(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_FB50(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_FD6C(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}

/* Pan and volume of a character voice at a position. */
void fn_1_1229C(u16 mask, s32 charNo, Vec *pos)
{
    M730SNDVIEW *view;
    M730SNDVIEW *v;
    Vec out;
    f32 dist;
    s16 pan;
    s16 vol;
    HU3D_CAMERA *cam;
    HU3D_CAMERA *c;
    Vec d;

    v = fn_1_FBB4(mask);
    view = v;
    dist = M730_Proj(pos, &out, fn_1_FB50(mask), view);
    pan = fn_1_FE60(&out.x, (s32 *)view);
    CharModelVoicePanSet(charNo, pan);
    cam = fn_1_FB50(mask);
    c = cam;
    PSVECSubtract(&c->pos, pos, &d);
    vol = fn_1_FD6C(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}

#pragma dont_inline on
s32 fn_1_126E8(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}

#pragma dont_inline off
static SPRNODE **SprRoot(SPRCACHE *m)
{
    return &m->root;
}

#pragma dont_inline on
void fn_1_12720(void)
{
    SPRCACHE *m = lbl_1_bss_120;

    if (m == 0) {
        SPRCACHE *n = fn_1_13F6C(0x10);
        u8 cmp[2];

        if (n != 0) {
            SPRCACHE *self = n;
            SPRCACHE *base;
            SPRCACHE *res;

            lbl_1_bss_120 = self;
            base = self;
            fn_1_134CC(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

void fn_1_12980(void)
{
    SPRCACHE *m = lbl_1_bss_120;

    if (m == 0) {
        SPRCACHE *n = fn_1_13F6C(0x10);
        u8 cmp[2];

        if (n != 0) {
            SPRCACHE *self = n;
            SPRCACHE *base;
            SPRCACHE *res;

            lbl_1_bss_120 = self;
            base = self;
            fn_1_134CC(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
SPRCACHE *fn_1_127A0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_13060(m, *q);
            }
        }
        if (del > 0) {
            fn_1_1406C(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_1D3BC(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1E9CC(m, *q);
            }
        }
        if (del > 0) {
            fn_1_1406C(m);
        }
    }
    return m;
}

void * fn_1_21494(void *m_, s16 del)
{
    if (((void *)m_) != 0) {
        if (((void *)m_) != 0) {
            SPRNODE **p = SprRoot(((void *)m_));

            if (*p != 0) {
                SPRNODE **q = SprRoot(((void *)m_));

                fn_1_1F340(((void *)m_), *q);
            }
        }
        if (del > 0) {
            fn_1_1406C(((void *)m_));
        }
    }
    return ((void *)m_);
}

SPRCACHE *fn_1_22B84(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_22DE0(m, *q);
            }
        }
        if (del > 0) {
            fn_1_1406C(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_236A4(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_24E4C(m, *q);
            }
        }
        if (del > 0) {
            fn_1_1406C(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_242C8(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_2484C(m, *q);
            }
        }
        if (del > 0) {
            fn_1_1406C(m);
        }
    }
    return m;
}

void fn_1_12824(void)
{
    SPRCACHE *t = lbl_1_bss_120;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_13060(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_120 = NULL;
        }
        fn_1_1406C(m);
    }
}

void fn_1_12A00(void)
{
    SPRCACHE *t = lbl_1_bss_120;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_13060(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_120 = NULL;
        }
        fn_1_1406C(m);
    }
}

static SPRPAIR *SprDeref(SPRITER *it)
{
    return &it->n->pair;
}

/* Returns the cached sprite for a data number, loading and locking it on first use. */
ANIMDATA *fn_1_128C0(s32 id)
{
    SPRCACHE *a = lbl_1_bss_120;
    SPRCACHE *b = a;
    SPRCACHE *m = b;
    SPRITER cur;
    SPRITER it;
    SPRITER end;
    ANIMDATA *anim;

    fn_1_12F54(&it.n, m, &id);
    cur = it;
    {
        SPRNODE **er = SprRoot(m);

        end.n = (SPRNODE *)er;
    }
    if (cur.n != end.n) {
        return SprDeref(&cur)->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    {
        ANIMDATA **vp = &fn_1_12E2C(m, &id)->val;

        *vp = anim;
    }
    HuSprAnimLock(anim);
    return anim;
}

#pragma dont_inline on
void fn_1_12A9C(s32 *ids, s32 count)
{
    s32 *end = ids + count;

    while (ids != end) {
        SPRITER e;
        SPRITER it;
        SPRITER cur;
        s32 k;
        SPRCACHE *a;
        SPRCACHE *b;
        SPRCACHE *m;
        SPRCACHE *m2;

        k = *ids++;
        a = lbl_1_bss_120;
        b = a;
        m = b;
        m2 = m;
        fn_1_12F54(&it.n, m2, &k);
        cur = it;
        {
            SPRCACHE *em = m;
            SPRNODE **er = SprRoot(em);

            e.n = (SPRNODE *)er;
        }
        if (cur.n != e.n) {
            SPRPAIR *pp = SprDeref(&cur);
        } else {
            ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
            SPRCACHE *m3 = m;
            ANIMDATA **vp = &fn_1_12E2C(m3, &k)->val;
            ANIMDATA **vp2 = vp;

            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}
#pragma dont_inline off

ANIMDATA *fn_1_12B8C(s32 id)
{
    s32 k = id;
    SPRCACHE *a = lbl_1_bss_120;
    SPRCACHE *b = a;
    SPRCACHE *m = b;
    SPRCACHE *m2 = m;
    SPRITER cur;
    SPRITER it;
    SPRITER end;
    ANIMDATA *anim;
    ANIMDATA *ret;

    fn_1_12F54(&it.n, m2, &k);
    cur = it;
    {
        SPRCACHE *e = m;
        SPRNODE **er = SprRoot(e);

        end.n = (SPRNODE *)er;
    }
    if (cur.n != end.n) {
        ret = SprDeref(&cur)->val;
    } else {
        SPRCACHE *m3;

        anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
        m3 = m;
        {
            ANIMDATA **vp = &fn_1_12E2C(m3, &k)->val;
            ANIMDATA **vp2 = vp;

            *vp2 = anim;
        }
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}

void fn_1_12C68(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT)
{
    SPRCACHE *a;
    SPRCACHE *volatile b;
    SPRCACHE *m;
    SPRCACHE *m2;
    SPRITER cur;
    SPRITER it;
    SPRITER end;
    s32 k;
    ANIMDATA *anim;
    ANIMDATA *ret;
    s32 idx;
    s32 t;
    s32 idx2;

    k = id;
    a = lbl_1_bss_120;
    b = a;
    m = b;
    m2 = m;
    fn_1_12F54(&it.n, m2, &k);
    cur = it;
    {
        SPRCACHE *e = m;
        SPRNODE **volatile er = &e->root;
        SPRNODE **er2 = er;

        end.n = (SPRNODE *)er2;
    }
    if (cur.n != end.n) {
        ret = SprDeref(&cur)->val;
    } else {
        SPRCACHE *m3;

        anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
        m3 = m;
        {
            ANIMDATA **volatile vp = &fn_1_12E2C(m3, &k)->val;
            ANIMDATA **vp2 = vp;

            *vp2 = anim;
        }
        HuSprAnimLock(anim);
        ret = anim;
    }
    anim = ret;
    if (bmp < 0) {
        idx = 0;
    } else {
        if (bmp >= anim->bmpNum) {
            t = anim->bmpNum - 1;
        } else {
            t = bmp;
        }
        idx = t;
    }
    idx2 = idx;
    HuSprTexLoad(anim, (s16)idx2, (s16)texMap, wrapS, wrapT, 1);
}

SPRCACHE *fn_1_12DB0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_13060(m, *q);
        }
        if (del > 0) {
            fn_1_1406C(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_1E674(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1E9CC(m, *q);
        }
        if (del > 0) {
            fn_1_1406C(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_1E6F0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1F340(m, *q);
        }
        if (del > 0) {
            fn_1_1406C(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_22C34(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_22DE0(m, *q);
        }
        if (del > 0) {
            fn_1_1406C(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_2424C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_24E4C(m, *q);
        }
        if (del > 0) {
            fn_1_1406C(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_2434C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_2484C(m, *q);
        }
        if (del > 0) {
            fn_1_1406C(m);
        }
    }
    return m;
}

static u8 SprLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}

/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
SPRPAIR *fn_1_12E2C(SPRCACHE *m, s32 *key)
{
    SPRNODE *pred = NULL;
    SPRNODE *parent = (SPRNODE *)SprRoot(m);
    SPRNODE **cr = SprRoot(m);
    SPRNODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;
    SPRPAIR pair;

    while (cur != 0) {
        parent = cur;
        if (SprLess(&m->cmp, *key, cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || SprLess(&m->cmp, pred->pair.key, *key) != 0) {
        pair.val = NULL;
        pair.key = *key;
        return &fn_1_1350C(m, parent, left, upd, &pair)->pair;
    }
    return &pred->pair;
}

/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
void * fn_1_244D4(void *m_, s32 *key)
{
    SPRCACHE * m = m_;
    SPRNODE *pred = NULL;
    SPRNODE *parent = (SPRNODE *)SprRoot(m);
    SPRNODE **cr = SprRoot(m);
    SPRNODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;
    SPRPAIR pair;

    while (cur != 0) {
        parent = cur;
        if (SprLess(&m->cmp, *key, cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || SprLess(&m->cmp, pred->pair.key, *key) != 0) {
        pair.val = NULL;
        pair.key = *key;
        return &((SPRNODE *)fn_1_255B4(m, parent, left, upd, &pair))->pair;
    }
    return &pred->pair;
}

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
SPRNODE *fn_1_12F54(SPRNODE **out, SPRCACHE *m, s32 *key)
{
    SPRNODE **cr = SprRoot(m);
    SPRNODE *cur = *cr;
    SPRNODE *best = (SPRNODE *)SprRoot(m);

    while (cur != 0) {
        if (SprLess(&m->cmp, cur->pair.key, *key) != 0) {
            cur = cur->right;
        } else {
            best = cur;
            cur = cur->left;
        }
    }
    if (best == (SPRNODE *)&m->root || SprLess(&m->cmp, *key, best->pair.key) != 0) {
        *out = (SPRNODE *)&m->root;
    } else {
        *out = best;
    }
    return *out;
}

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
void * fn_1_1E808(void *out_, void *m_, s32 *key)
{
    SPRNODE ** out = out_;
    SPRCACHE * m = m_;
    SPRNODE **cr = SprRoot(m);
    SPRNODE *cur = *cr;
    SPRNODE *best = (SPRNODE *)SprRoot(m);

    while (cur != 0) {
        if (SprLess(&m->cmp, cur->pair.key, *key) != 0) {
            cur = cur->right;
        } else {
            best = cur;
            cur = cur->left;
        }
    }
    if (best == (SPRNODE *)&m->root || SprLess(&m->cmp, *key, best->pair.key) != 0) {
        *out = (SPRNODE *)&m->root;
    } else {
        *out = best;
    }
    return *out;
}

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
SPRNODE * fn_1_243C8(void *out_, void *m_, s32 *key)
{
    SPRNODE ** out = out_;
    SPRCACHE * m = m_;
    SPRNODE **cr = SprRoot(m);
    SPRNODE *cur = *cr;
    SPRNODE *best = (SPRNODE *)SprRoot(m);

    while (cur != 0) {
        if (SprLess(&m->cmp, cur->pair.key, *key) != 0) {
            cur = cur->right;
        } else {
            best = cur;
            cur = cur->left;
        }
    }
    if (best == (SPRNODE *)&m->root || SprLess(&m->cmp, *key, best->pair.key) != 0) {
        *out = (SPRNODE *)&m->root;
    } else {
        *out = best;
    }
    return *out;
}

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
SPRNODE * fn_1_24740(void *out_, void *m_, s32 *key)
{
    SPRNODE ** out = out_;
    SPRCACHE * m = m_;
    SPRNODE **cr = SprRoot(m);
    SPRNODE *cur = *cr;
    SPRNODE *best = (SPRNODE *)SprRoot(m);

    while (cur != 0) {
        if (SprLess(&m->cmp, cur->pair.key, *key) != 0) {
            cur = cur->right;
        } else {
            best = cur;
            cur = cur->left;
        }
    }
    if (best == (SPRNODE *)&m->root || SprLess(&m->cmp, *key, best->pair.key) != 0) {
        *out = (SPRNODE *)&m->root;
    } else {
        *out = best;
    }
    return *out;
}

#pragma dont_inline on
/* Frees a subtree (post order). The caller checks for null. */
void fn_1_13060(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_13060(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_13060(m, (c)->right);      }      fn_1_13CD0(fn_1_134C8(m), &(c)->pair);      fn_1_13CA8(fn_1_134C0((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_13060(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_13060(m, (c)->right);      }      fn_1_13CD0(fn_1_134C8(m), &(c)->pair);      fn_1_13CA8(fn_1_134C0((SPRCACHE *)m), (c), 1);      }      fn_1_134C8(m);      fn_1_134C0((SPRCACHE *)m);      fn_1_1406C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_13060(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_13060(m, (c)->right);      }      fn_1_13CD0(fn_1_134C8(m), &(c)->pair);      fn_1_13CA8(fn_1_134C0((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_13060(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_13060(m, (c)->right);      }      fn_1_13CD0(fn_1_134C8(m), &(c)->pair);      fn_1_13CA8(fn_1_134C0((SPRCACHE *)m), (c), 1);      }      fn_1_134C8(m);      fn_1_134C0((SPRCACHE *)m);      fn_1_1406C(b);      }      fn_1_13CA4(m);      fn_1_13CA0(&m->root);      fn_1_1406C(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_13060(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_13060(m, (c)->right);      }      fn_1_13CD0(fn_1_134C8(m), &(c)->pair);      fn_1_13CA8(fn_1_134C0((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_13060(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_13060(m, (c)->right);      }      fn_1_13CD0(fn_1_134C8(m), &(c)->pair);      fn_1_13CA8(fn_1_134C0((SPRCACHE *)m), (c), 1);      }      fn_1_134C8(m);      fn_1_134C0((SPRCACHE *)m);      fn_1_1406C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_13060(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_13060(m, (c)->right);      }      fn_1_13CD0(fn_1_134C8(m), &(c)->pair);      fn_1_13CA8(fn_1_134C0((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_13060(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_13060(m, (c)->right);      }      fn_1_13CD0(fn_1_134C8(m), &(c)->pair);      fn_1_13CA8(fn_1_134C0((SPRCACHE *)m), (c), 1);      }      fn_1_134C8(m);      fn_1_134C0((SPRCACHE *)m);      fn_1_1406C(b);      }      fn_1_13CA4(m);      fn_1_13CA0(&m->root);      fn_1_1406C(a);
    }
    (void)n;
    fn_1_1406C(n);
}

/* Frees a subtree (post order). The caller checks for null. */
void fn_1_1F340(void *m_, void *n_)
{
    SPRCACHE * m = m_;
    SPRNODE * n = n_;
    if (n->left != 0) {
        SPRNODE *a = n->left;
        SPR_ERASE1(a)
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        SPR_ERASE1(a)
    }
    fn_1_1406C(n);
}

/* Frees a subtree (post order). The caller checks for null. */
void fn_1_22DE0(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_22DE0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_22DE0(m, (c)->right);      }      fn_1_22C30(fn_1_23248(m), &(c)->pair);      fn_1_22C08(fn_1_23240((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_22DE0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_22DE0(m, (c)->right);      }      fn_1_22C30(fn_1_23248(m), &(c)->pair);      fn_1_22C08(fn_1_23240((SPRCACHE *)m), (c), 1);      }      fn_1_23248(m);      fn_1_23240((SPRCACHE *)m);      fn_1_1406C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_22DE0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_22DE0(m, (c)->right);      }      fn_1_22C30(fn_1_23248(m), &(c)->pair);      fn_1_22C08(fn_1_23240((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_22DE0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_22DE0(m, (c)->right);      }      fn_1_22C30(fn_1_23248(m), &(c)->pair);      fn_1_22C08(fn_1_23240((SPRCACHE *)m), (c), 1);      }      fn_1_23248(m);      fn_1_23240((SPRCACHE *)m);      fn_1_1406C(b);      }      fn_1_234CC(m);      fn_1_234C8(&m->root);      fn_1_1406C(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_22DE0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_22DE0(m, (c)->right);      }      fn_1_22C30(fn_1_23248(m), &(c)->pair);      fn_1_22C08(fn_1_23240((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_22DE0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_22DE0(m, (c)->right);      }      fn_1_22C30(fn_1_23248(m), &(c)->pair);      fn_1_22C08(fn_1_23240((SPRCACHE *)m), (c), 1);      }      fn_1_23248(m);      fn_1_23240((SPRCACHE *)m);      fn_1_1406C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_22DE0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_22DE0(m, (c)->right);      }      fn_1_22C30(fn_1_23248(m), &(c)->pair);      fn_1_22C08(fn_1_23240((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_22DE0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_22DE0(m, (c)->right);      }      fn_1_22C30(fn_1_23248(m), &(c)->pair);      fn_1_22C08(fn_1_23240((SPRCACHE *)m), (c), 1);      }      fn_1_23248(m);      fn_1_23240((SPRCACHE *)m);      fn_1_1406C(b);      }      fn_1_234CC(m);      fn_1_234C8(&m->root);      fn_1_1406C(a);
    }
    (void)n;
    fn_1_1406C(n);
}

/* Frees a subtree (post order). The caller checks for null. */
void fn_1_2484C(void *m_, void *n_)
{
    SPRCACHE * m = m_;
    SPRNODE * n = n_;
    if (n->left != 0) {
        SPRNODE *a = n->left;
        SPR_ERASE1(a)
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        SPR_ERASE1(a)
    }
    fn_1_1406C(n);
}

/* Frees a subtree (post order). The caller checks for null. */
void fn_1_24E4C(void *m_, void *n_)
{
    SPRCACHE * m = m_;
    SPRNODE * n = n_;
    if (n->left != 0) {
        SPRNODE *a = n->left;
        SPR_ERASE1(a)
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        SPR_ERASE1(a)
    }
    fn_1_1406C(n);
}

void *fn_1_134C0(SPRCACHE *m)
{
    return &m->root;
}


void *fn_1_23240(SPRCACHE *m)
{
    return &m->root;
}

void *fn_1_24CAC(SPRCACHE *m)
{
    return &m->root;
}

void *fn_1_252AC(SPRCACHE *m)
{
    return &m->root;
}

void fn_1_134CC(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

void fn_1_1F300(void *m_, u8 *cmp, u8 *cmp2)
{
    SPRNODE **r;
    SPRNODE **bp;

    ((SPRCACHE *)m_)->size = 0;
    ((SPRCACHE *)m_)->root = NULL;
    ((SPRCACHE *)m_)->cmp = *cmp;
    r = &((SPRCACHE *)m_)->root;
    bp = &((SPRCACHE *)m_)->begin;
    *bp = (SPRNODE *)r;
}

void fn_1_23320(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

void fn_1_24E0C(void *m_, u8 *cmp, u8 *cmp2)
{
    m_ = m_;
    ((SPRCACHE *)m_)->size = 0;
    ((SPRCACHE *)m_)->root = 0;
    ((SPRCACHE *)m_)->cmp = *cmp;
    {
        SPRNODE *r = (SPRNODE *)&((SPRCACHE *)m_)->root;
        SPRNODE **bp = (SPRNODE **)&((SPRCACHE *)m_)->begin;

        *bp = r;
    }
}

void fn_1_2540C(void *m_, u8 *cmp, u8 *cmp2)
{
    ((SPRCACHE *)m_)->size = 0;
    ((SPRCACHE *)m_)->root = NULL;
    ((SPRCACHE *)m_)->cmp = *cmp;
    {
        SPRNODE *r = (SPRNODE *)&((SPRCACHE *)m_)->root;
        SPRNODE **bp = &((SPRCACHE *)m_)->begin;

        *bp = r;
    }
}

#pragma dont_inline off
static SPRNODE *SprParentOf(SPRNODE *n)
{
    return (SPRNODE *)(n->parent & ~1);
}

#pragma dont_inline on
/* Allocates a node under `parent`, links it and rebalances. */
SPRNODE *fn_1_1350C(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair)
{
    SPRNODE *n;
    SPRNODE *n2;
    SPRNODE *n3;
    s32 maxn = -1;

    if ((u32)m->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_7D0);
        fn_800F6464();
    }
    n = fn_1_13F6C(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_7EB);
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        SPRPAIR *volatile dst = &n3->pair;

        if (dst != 0) {
            SPRPAIR *d2 = dst;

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
        SPRNODE **volatile rp = &m->root;

        fn_1_13674(n3, *rp);
    }
    if (upd != 0) {
        SPRNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

/* Allocates a node under `parent`, links it and rebalances. */
SPRNODE *fn_1_23360(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair)
{
    SPRNODE *n;
    SPRNODE *n2;
    SPRNODE *n3;
    s32 maxn = -1;

    if ((u32)m->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_1628);
        fn_800F6464();
    }
    n = fn_1_13F6C(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_1643);
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        SPRPAIR *volatile dst = &n3->pair;

        if (dst != 0) {
            SPRPAIR *d2 = dst;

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
        SPRNODE **volatile rp = &m->root;

        fn_1_13674(n3, *rp);
    }
    if (upd != 0) {
        SPRNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

/* Allocates a node under `parent`, links it and rebalances. */
void * fn_1_2544C(void *m_, void *parent_, u8 left, u8 upd, void *pair_)
{
    SPRCACHE * m = m_;
    SPRNODE * parent = parent_;
    SPRPAIR * pair = pair_;
    SPRNODE *n;
    SPRNODE *n2;
    SPRNODE *n3;
    s32 maxn = -1;

    if ((u32)m->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_16B7);
        fn_800F6464();
    }
    n = fn_1_13F6C(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_169D);
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        SPRPAIR *volatile dst = &n3->pair;

        if (dst != 0) {
            SPRPAIR *d2 = dst;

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
        SPRNODE **volatile rp = &m->root;

        fn_1_13674(n3, *rp);
    }
    if (upd != 0) {
        SPRNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

/* Allocates a node under `parent`, links it and rebalances. */
void * fn_1_255B4(void *m_, void *parent_, u8 left, u8 upd, void *pair_)
{
    SPRCACHE * m = m_;
    SPRNODE * parent = parent_;
    SPRPAIR * pair = pair_;
    SPRNODE *n;
    SPRNODE *n2;
    SPRNODE *n3;
    s32 maxn = -1;

    if ((u32)m->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_16B7);
        fn_800F6464();
    }
    n = fn_1_13F6C(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_169D);
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        SPRPAIR *volatile dst = &n3->pair;

        if (dst != 0) {
            SPRPAIR *d2 = dst;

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
        SPRNODE **volatile rp = &m->root;

        fn_1_13674(n3, *rp);
    }
    if (upd != 0) {
        SPRNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

#pragma dont_inline off
/* Red-black insert fixup. */
static u8 SprIsRed(SPRNODE *n)
{
    return (n->parent & 1) != 0;
}

void fn_1_13674(SPRNODE *x, SPRNODE *root)
{
    x->parent |= 1;
    while (x != root && SprIsRed(SprParentOf(x)) == 1) {
        if (SprParentOf(x) == SprParentOf(SprParentOf(x))->left) {
            SPRNODE *u = SprParentOf(SprParentOf(x))->right;

            if (u != 0 && SprIsRed(u) == 1) {
                SPRNODE *t = SprParentOf(x);

                t->parent &= ~1;
                u->parent &= ~1;
                x = SprParentOf(SprParentOf(x));
                x->parent |= 1;
            } else {
                if (x == SprParentOf(x)->right) {
                    x = SprParentOf(x);
                    fn_1_13B7C(x, &root);
                }
                {
                    SPRNODE *t = SprParentOf(x);

                    t->parent &= ~1;
                }
                {
                    SPRNODE *t = SprParentOf(SprParentOf(x));

                    t->parent |= 1;
                }
                fn_1_13AB4(SprParentOf(SprParentOf(x)), &root);
            }
        } else {
            SPRNODE *u = SprParentOf(SprParentOf(x))->left;

            if (u != 0 && SprIsRed(u) == 1) {
                SPRNODE *t = SprParentOf(x);

                t->parent &= ~1;
                u->parent &= ~1;
                x = SprParentOf(SprParentOf(x));
                x->parent |= 1;
            } else {
                if (x == SprParentOf(x)->left) {
                    x = SprParentOf(x);
                    fn_1_13AB4(x, &root);
                }
                {
                    SPRNODE *t = SprParentOf(x);

                    t->parent &= ~1;
                }
                {
                    SPRNODE *t = SprParentOf(SprParentOf(x));

                    t->parent |= 1;
                }
                fn_1_13B7C(SprParentOf(SprParentOf(x)), &root);
            }
        }
    }
    {
        SPRNODE *r = root;

        r->parent &= ~1;
    }
}

/* Right rotation: the left child moves up. */
void fn_1_13AB4(SPRNODE *x, SPRNODE **root)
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
void fn_1_13B7C(SPRNODE *x, SPRNODE **root)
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
/* operator delete(allocator, ptr). */
void fn_1_13CA8(void *alloc, void *p, s32 n)
{
    fn_1_1406C(p);
}

/* operator delete(allocator, ptr). */
void fn_1_215A0(void *alloc, void *p, s32 n)
{
    fn_1_1406C(p);
}

/* operator delete(allocator, ptr). */
void fn_1_215CC(void *alloc, void *p, s32 n)
{
    fn_1_1406C(p);
}

/* operator delete(allocator, ptr). */
void fn_1_22C08(void *alloc, void *p, s32 n)
{
    fn_1_1406C(p);
}

/* operator delete(allocator, ptr). */
void fn_1_25A0C(void *alloc, void *p, s32 n)
{
    fn_1_1406C(p);
}

/* operator delete(allocator, ptr). */
void fn_1_25A38(void *alloc, void *p, s32 n)
{
    fn_1_1406C(p);
}

/* operator new: heap 0 for mode 0, otherwise heap 2. */
/* PORT: rodata constants differ from fn_1_11004: [['lbl_1_rodata_788', 'lbl_1_rodata_C18'], ['lbl_1_rodata_788', 'lbl_1_rodata_C18']] */
void *fn_1_13CD4(s32 size)
{
    void *p;

    switch (lbl_1_rodata_788) {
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

/* Creates the operator new heap (0x20000 bytes) on first use. */
/* PORT: rodata constants differ from fn_1_11088: [['lbl_1_rodata_418', 'lbl_1_rodata_748'], ['lbl_1_rodata_418', 'lbl_1_rodata_748'], ['lbl_1_rodata_788', 'lbl_1_rodata_C18'], ['lbl_1_rodata_788', 'lbl_1_rodata_C18']] */
void fn_1_13D58(void)
{
    if (lbl_1_bss_128 == 0) {
        s32 size = lbl_1_rodata_418;
        void *mem;

        switch (lbl_1_rodata_788) {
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
            lbl_1_bss_128 = fn_1_141C8(m2, size);
        }
    }
}


/* Member call thunks. */
asm void fn_1_13E90(void)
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

asm void fn_1_13EC4(void)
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

asm void fn_1_13EF8(void)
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

asm void fn_1_13F20(void)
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

/* Binds a ptmf to an object adjustment. */
M730DELEGATE *fn_1_13F48(s32 adj, M730DELEGATE *src, M730DELEGATE *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}

/* ---- operator new / delete on the free-list heap ---- */
void *fn_1_13F6C(u32 size)
{
    void *p;

    if (lbl_1_bss_128 == 0) {
        fn_1_13D58();
    }
    p = fn_1_143B8(lbl_1_bss_128, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_808, lbl_1_data_814, 0x20);
    return p;
}

/* ---- operator new / delete on the free-list heap ---- */
void *fn_1_13FEC(u32 size)
{
    void *p;

    if (lbl_1_bss_128 == 0) {
        fn_1_13D58();
    }
    p = fn_1_143B8(lbl_1_bss_128, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_808, lbl_1_data_814, 0x20);
    return p;
}

void fn_1_1406C(void *ptr)
{
    lbl_1_bss_128 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_81C, lbl_1_data_814, 0x26);
    fn_1_14218(lbl_1_bss_128, ptr);
}

void fn_1_140D0(void *ptr)
{
    lbl_1_bss_128 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_81C, lbl_1_data_814, 0x26);
    fn_1_14218(lbl_1_bss_128, ptr);
}

/* Takes a block from the free list: splits it when the remainder can hold a header. */
void *fn_1_14134(OPHEAP *h, HEAPBLK *blk, s32 size)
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

OPHEAP *fn_1_141C8(void *mem, s32 size)
{
    OPHEAP *h;

    h = mem;
    size = size - 0xC;
    fn_1_14340(h, (u8 *)h + 0xC, size);
    return h;
}

/* Frees a block and merges it with free neighbours. */
void fn_1_14218(OPHEAP *h, void *p)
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
        fn_1_142FC(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_142FC(h, blk);
    }
}

/* Unlinks a block from the free list. */
void fn_1_142FC(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}

/* Unlinks a block from the free list. */


#pragma dont_inline off
void fn_1_175CC(M730FLAGS *p, u32 v)
{
    p->val = v;
}

void fn_1_175DC(M730FLAGS *p)
{
    p->flagA = 0;
}

void fn_1_175F0(M730FLAGS *p)
{
    p->flagA = 1;
}

void fn_1_17604(M730FLAGS *p)
{
    p->flagB = 0;
}

void fn_1_17618(M730FLAGS *p)
{
    p->flagB = 1;
}

#pragma dont_inline on
void fn_1_14340(OPHEAP *h, void *base0, s32 size)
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

void *fn_1_143B8(OPHEAP *h, u32 n)
{
    u32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_14134(h, fn_1_14420(h, n), n);
}

/* First fit search of the free list. */
HEAPBLK *fn_1_14420(OPHEAP *h, s32 size)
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

ANGLEOBJ *fn_1_14478(ANGLEOBJ *o, u16 id, f32 v)
{
    o->id = (u16)id;
    fn_1_14BB8(&o->dir, -3.1415927f, 3.1415927f, v);
    o->stkX = 0.0f;
    o->stkY = 0.0f;
    o->btnDown = 0;
    o->btn = 0;
    return o;
}

/* ---- Camera look-at helpers (M730LOOK: pos, up, target) ---- */
/* Orbits: pitch around the camera's right axis, then yaw around world Y. */
void fn_1_14F34(M730LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_15318(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

#pragma dont_inline off
void fn_1_14FF8(M730LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_15318(look, &x, &y, &z);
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
void fn_1_15250(M730LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}

/* Levels the camera: up = forward x right with right flattened to the ground plane. */
void fn_1_152BC(M730LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_15318(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}

/* Camera basis (rows of the view matrix) into x, y, z. */
void fn_1_15318(M730LOOK *look, Vec *x, Vec *y, Vec *z)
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

/* Camera to world matrix. */
void fn_1_153C0(M730LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}

/* Moves the camera by v given in view space. */
void fn_1_15414(M730LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_1547C(look, &d);
}

/* Translates position and target by d. */
void fn_1_1547C(M730LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}

/* Default look: at (0, 0, 5000) looking at the origin, up = +Y. */
void fn_1_154D0(void *p)
{
#define LK ((M730LOOK *)p)
    LK->up.x = lbl_1_rodata_878;
    LK->up.y = lbl_1_rodata_87C;
    LK->up.z = lbl_1_rodata_878;
    LK->pos.x = lbl_1_rodata_878;
    LK->pos.y = lbl_1_rodata_878;
    LK->pos.z = lbl_1_rodata_880;
    LK->target.x = lbl_1_rodata_878;
    LK->target.y = lbl_1_rodata_878;
    LK->target.z = lbl_1_rodata_878;
#undef LK
}

/* Moves the camera to pos, dragging the target along. */
void fn_1_15564(M730LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}

/* Moves the camera to lerp(a, b, t), dragging the target along. */
void fn_1_155D0(M730LOOK *look, Vec *a, Vec *b, f32 t)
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

void fn_1_15688(M730CAMENT *e, u16 bit)
{
    Hu3DCameraPosSetV(bit, &e->a, &e->b, &e->c);
}

void fn_1_156C8(M730CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}


void fn_1_15708(M730LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}

/* Runs the camera solver over a list of targets; returns its result. */
f32 fn_1_15740(M730LOOK *look, void *b, M730VEC *list)
{
    M730SOLVE s;
    M730SOLVE *sp = &s;
    M730VEC *va = &sp->a;
    M730VEC *va2 = va;
    M730VEC *vb;
    M730VEC *vb2;
    f32 res;

    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_15C54(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        fn_1_1406C(d);
    }
    fn_1_E700(&s.a, 0);
    return res;
}

M730SOLVE *fn_1_1580C(M730SOLVE *s, s16 del)
{
    if (s != 0) {
        if (&s->b != 0) {
            if (&s->b != 0) {
                if (&s->b != 0) {
                    void *const *p = &s->b.data;

                    if (*p != 0) {
                        void **q = &s->b.data;
                        void *d = *q;

                        fn_1_1406C(d);
                    }
                }
            }
        }
        if (&s->a != 0) {
            if (&s->a != 0) {
                fn_1_E700(&s->a, 0);
            }
        }
        if (del > 0) {
            fn_1_1406C(s);
        }
    }
    return s;
}

/* Single target version of fn_1_15740. */
f32 fn_1_159F8(M730LOOK *look, void *b, void *target)
{
    M730SOLVE s;
    M730VEC list;
    M730VEC *lp = &list;
    M730VEC *lp2;
    M730SOLVE *sp;
    M730VEC *va;
    M730VEC *va2;
    M730VEC *vb;
    M730VEC *vb2;
    f32 ret;
    f32 res2;
    f32 res;
    void *d2;
    void *d;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_16934(lp2, 1, (s32 *)&target);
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
    fn_1_15C54(&s, look, b, &list);
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;

        fn_1_1406C(d);
    }
    fn_1_E700(&s.a, 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;

        fn_1_1406C(d2);
    }
    return ret;
}

/* Builds the solver state for a look and target list; runs the passes when the list is non-empty. */
void fn_1_15C54(M730SOLVE *s, M730LOOK *look, void *b, M730VEC *arr)
{
    if (fn_1_15CE4(s, look, arr) > 0) {
        fn_1_15EAC(s, b);
        fn_1_1604C(s);
        fn_1_16324(s);
        fn_1_163F8(s, b);
        fn_1_16708(s, look);
    }
}

/* Collects the sphere centers and radii into the solver and moves them into view space. */
s32 fn_1_15CE4(M730SOLVE *s, M730LOOK *look, M730VEC *arr)
{
    f32 r;
    M730SPHERE **volatile ptmp;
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
    M730SPHERE *sp;
    M730SPHERE ***pd;
    M730SPHERE **pp;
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
    fn_1_E95C(&s->a);
    s->b.count = 0;
    fn_1_16B60(&s->a, cnt);
    fn_1_16A2C(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M730SPHERE ***)&arr->data;
        ptmp = (M730SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_8C4) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_D37C(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        fn_1_44D4((M730INTVEC *)&s->b, (s32 *)dstB, 1, (s32 *)&r);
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
static f32 M730_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}

static f32 M730_Min2(f32 a, f32 b)
{
    return M730_Min1(a, b);
}

static f32 M730_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}

static f32 M730_Max2(f32 a, f32 b)
{
    return M730_Max1(a, b);
}

/* Nearest depth over all spheres (z minus radius), then the projection factors of the layout. */
void fn_1_15EAC(M730SOLVE *s, void *b)
{
    M730VPORT *vp = b;
    s32 n = s->a.count;
    s32 cnt = n;
    s32 i;
    f32 *radii = s->b.data;
    Vec *pts = s->a.data;

    s->zmin = pts[0].z - radii[0];
    for (i = 1; i < cnt; i++) {
        f32 t = ((Vec *)s->a.data)[i].z - ((f32 *)s->b.data)[i];
        f32 cur = s->zmin;
        f32 m;

        m = M730_Min2(cur, t);
        s->zmin = m;
    }
    s->aspect = vp->w / vp->h;
    s->tanHalf = (f32)tan(vp->fov / 2);
    s->halfW = s->aspect * (s->tanHalf * ((vp->w - (vp->mLeft + vp->mRight)) / vp->w));
    s->halfH = s->tanHalf * ((vp->h - (vp->mTop + vp->mBottom)) / vp->h);
}

/* Bounding box (in view space at the nearest depth) of all spheres. */
void fn_1_1604C(M730SOLVE *s)
{
    s32 cnt = s->a.count;
    s32 i;
    Vec *first = s->a.data;

    s->xmin = first->x;
    s->xmax = ((Vec *)s->a.data)->x;
    s->ymax = ((Vec *)s->a.data)->y;
    s->ymin = ((Vec *)s->a.data)->y;
    for (i = 0; i < cnt; i++) {
        Vec *p = (Vec *)s->a.data + i;
        f32 dz = p->z - s->zmin;
        f32 ex;
        f32 ey;
        f32 cur;
        f32 v;
        f32 t1;
        volatile f32 t2;
        volatile f32 t3;

        if (dz < lbl_1_rodata_8C4) {
            continue;
        }
        ex = s->halfW * dz + ((f32 *)s->b.data)[i];
        ey = s->halfH * dz + ((f32 *)s->b.data)[i];
        v = p->x - ex;
        cur = s->xmin;
        t1 = M730_Min2(cur, v);
        t2 = t1;
        t3 = t2;
        s->xmin = t3;
        v = p->x + ex;
        cur = s->xmax;
        t1 = M730_Max2(cur, v);
        t2 = t1;
        t3 = t2;
        s->xmax = t3;
        v = p->y + ey;
        cur = s->ymax;
        t1 = M730_Max2(cur, v);
        t2 = t1;
        t3 = t2;
        s->ymax = t3;
        v = p->y - ey;
        cur = s->ymin;
        t1 = M730_Min2(cur, v);
        t2 = t1;
        t3 = t2;
        s->ymin = t3;
    }
}

/* Scale needed on each axis; the larger one is the solver result (the camera distance). */
void fn_1_16324(M730SOLVE *s)
{
    f32 sx;
    f32 sy;
    f32 m;

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    sy = s->sy;
    sx = s->sx;
    m = M730_Max2(sx, sy);
    s->result = m;
}

static f32 M730_Clamp01(f32 x)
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
void fn_1_163F8(M730SOLVE *s, void *b)
{
#define vp ((M730VPORT *)b)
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
        k = M730_Clamp01(vp->biasY);
        s->ymax = s->ymax + (1.0 - k) * extra;
        s->ymin = s->ymin - k * extra;
    } else if (s->sy > s->sx) {
        f32 extra;
        f32 k;

        s->sy = s->ymax - s->ymin;
        s->sx = s->sy * (mx / my);
        extra = s->sx - (s->xmax - s->xmin);
        k = M730_Clamp01(vp->biasX);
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
void fn_1_16708(M730SOLVE *s, M730LOOK *look)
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

/* Default layout: 576x480, 16/40 margins, fov 45 degrees, 0.5 biases. */
void fn_1_167D0(M730VPORT *v)
{
    v->w = lbl_1_rodata_8D8;
    v->h = lbl_1_rodata_8DC;
    v->mLeft = lbl_1_rodata_8E0;
    v->mRight = lbl_1_rodata_8E0;
    v->mTop = lbl_1_rodata_8E4;
    v->mBottom = lbl_1_rodata_8E4;
    v->fov = lbl_1_rodata_8E8;
    v->biasX = lbl_1_rodata_8C8;
    v->biasY = lbl_1_rodata_8C8;
}

/* Applies the layout fov (radians to degrees) and aspect to a camera, keeping its clip planes. */
void fn_1_16864(M730VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_8EC * v->fov, near, far, v->w / v->h);
}

/* Reads the camera fov into the layout, converted to radians. */
void fn_1_168DC(M730VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_8F0 * v->fov;
}

extern char lbl_1_data_0[];
extern s32 lbl_1_rodata_670[6][2];
extern char lbl_1_data_69C[];

/* Creates the six bomb objects (named bomb1..bomb6) with their tile pairs and queues them in the vector at +0x38. */
void fn_1_B6EC(u8 *thisP)
{
    M730BOMB bomb;
    s32 i;
    u8 *obj;

    for (i = 0; i < 6; i++) {
        sprintf(bomb.name, lbl_1_data_69C, i + 1);
        obj = fn_1_13F6C(sizeof(M730CHARCTRL));
        if (obj != 0) {
            obj = fn_1_0(obj);
        }
        bomb.obj = obj;
        bomb.tileA = lbl_1_rodata_670[i][0];
        bomb.tileB = lbl_1_rodata_670[i][1];
        fn_1_CCEC((M730VEC *)(thisP + 0x38), M730_AT(M730BOMB *, thisP, 0x40) + M730_AT(s32, thisP, 0x3C), 1, &bomb);
    }
}


#pragma dont_inline off
void *fn_1_BD2C(M730VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_E818(v, 0);
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

#pragma dont_inline off
/* Helpers of vector<M730BOMB>::insert. */
#define M730_BOMB_MAX 0xCCCCCCC
static u32 BI_AllocMax(M730VEC *v)
{
    return M730_BOMB_MAX;
}

static u32 BI_MaxSize2(M730VEC *v)
{
    return BI_AllocMax(v);
}

static u32 BI_MaxSize(M730VEC *v)
{
    return BI_MaxSize2(v);
}

static u32 BI_Cap(M730VEC *v)
{
    return v->unk0;
}

static M730BOMB *BI_Begin(M730VEC *v)
{
    M730BOMB **p = (M730BOMB **)&v->data;

    return *p;
}

static M730BOMB *BI_End(M730VEC *v)
{
    M730BOMB **p = (M730BOMB **)&v->data;

    return *p + v->count;
}

static void BI_Construct(M730BOMB *p, M730BOMB *val)
{
    M730BOMB *q = p;

    if (q != 0) {
        *q = *val;
    }
}

static void BI_Assign(M730BOMB *dst, M730BOMB *src)
{
    dst->name[0] = src->name[0];
    dst->name[1] = src->name[1];
    dst->name[2] = src->name[2];
    dst->name[3] = src->name[3];
    dst->name[4] = src->name[4];
    dst->name[5] = src->name[5];
    dst->name[6] = src->name[6];
    dst->name[7] = src->name[7];
    dst->obj = src->obj;
    dst->tileA = src->tileA;
    dst->tileB = src->tileB;
}

static void BI_Fill(M730BOMB *dst, u32 n, M730BOMB *val)
{
    while (n != 0) {
        BI_Assign(dst, val);
        dst++;
        n--;
    }
}

static void BI_UCopy(M730VEC *v, M730BOMB *first, M730BOMB *last, M730BOMB *result)
{
    while (first < last) {
        BI_Construct(result, first);
        first++;
        result++;
        v->count++;
    }
}

static M730BOMB *BI_CopyBackward(M730BOMB *first, M730BOMB *last, M730BOMB *result)
{
    while (last > first) {
        last--;
        result--;
        BI_Assign(result, last);
    }
    return result;
}

static M730BOMB *BI_Alloc(M730VEC *t, u32 cap)
{
    M730BOMB *buf = fn_1_13F6C(cap * sizeof(M730BOMB));

    if (buf == 0) {
        fprintf(&__files[2], lbl_1_data_6E1);
        fn_800F6464();
    }
    return buf;
}

static void BI_SetCap(M730VEC *t, u32 cap)
{
    t->unk0 = cap;
}

static void BI_Free(void *p)
{
    fn_1_1406C(p);
}

/* vector<M730BOMB>::insert(pos, n, value). */
void fn_1_CCEC(M730VEC *v, M730BOMB *pos, u32 n, M730BOMB *val)
{
    M730BOMB *end;
    M730BOMB *p;
    M730BOMB *q;
    u32 after;
    u32 maxn;

    if (n == 0) {
        return;
    }
    maxn = BI_MaxSize(v);
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_6C4);
        fn_800F6464();
    }
    if (v->count + n <= BI_Cap(v)) {
        end = BI_End(v);
        after = end - pos;
        if (n > after) {
            p = end;
            while (n > after) {
                BI_Construct(p, val);
                p++;
                n--;
                v->count++;
            }
            for (q = pos; q < end; q++) {
                BI_Construct(p, q);
                p++;
                v->count++;
            }
        } else {
            BI_UCopy(v, end - n, end, end);
            if (end - (after - n) <= val && val < end) {
                val += n;
            }
            BI_CopyBackward(pos, pos + (after - n), end);
        }
        BI_Fill(pos, n, val);
    } else {
        M730VEC tmp;
        u32 newCount;
        u32 cap;

        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = NULL;
        newCount = v->count + n;
        cap = BI_Cap(v) != 0 ? BI_Cap(v) : 1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        tmp.data = BI_Alloc(&tmp, cap);
        BI_SetCap(&tmp, cap);
        p = tmp.data;
        q = BI_Begin(v);
        end = BI_End(v);
        for (; q < pos; q++) {
            BI_Construct(p, q);
            p++;
            tmp.count++;
        }
        for (; n != 0; n--) {
            BI_Construct(p, val);
            p++;
            tmp.count++;
        }
        for (; q < end; q++) {
            BI_Construct(p, q);
            p++;
            tmp.count++;
        }
        if (&tmp != v) {
            s32 t0 = tmp.unk0;
            void *t1 = tmp.data;
            s32 t2 = tmp.count;

            tmp.unk0 = v->unk0;
            tmp.data = v->data;
            tmp.count = v->count;
            v->unk0 = t0;
            v->data = t1;
            v->count = t2;
        }
        fn_1_E900(&tmp);
        if (tmp.data != 0) {
            BI_Free(tmp.data);
        }
    }
}

void *fn_1_C6CC(M730VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_E78C(v, 0);
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_C784(M730VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_E700(v, 0);
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_EA6C(M730VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_E674(v, 0);
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_17A90(M730VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_18AD4(v, 0);
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_1A62C(M730VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_1D070(v, 0);
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_1A6E4(M730VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_1CF70(v, 0);
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_1A79C(M730VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_1CE70(v, 0);
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_1A854(M730VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_1CD70(v, 0);
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_1A90C(M730VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_1CC70(v, 0);
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_1D304(M730VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_21794(v, 0);
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_25C14(M730VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_26694(v, 0);
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_29C84(M730VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_2AB2C(v, 0);
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_1864(M730VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_6F9C(*(void **)v, 1);
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_854C(M730VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_A250(*(u8 **)v, 1);
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_BD8C(M730VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_E818(v, 0);
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_C72C(M730VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_E78C(v, 0);
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_C7E4(M730VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_E700(v, 0);
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_EACC(M730VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_E674(v, 0);
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_EB24(M730VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_BF0C(*(u8 **)v, 1);
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

#pragma dont_inline on
void *fn_1_1450C(M730VEC *v, s16 del)
{
    if (v != 0) {
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_145C0(ANGLEOBJ *thisP, u32 btn)
{
    thisP->btn |= btn;
}

void fn_1_145D0(ANGLEOBJ *thisP, u32 btn)
{
    thisP->btnDown |= btn;
}

void fn_1_145E0(ANGLEOBJ *thisP)
{
    thisP->btnDown |= PAD_BUTTON_B;
}

void fn_1_145F0(ANGLEOBJ *thisP)
{
    thisP->btnDown |= PAD_BUTTON_A;
}

void fn_1_14600(ANGLEOBJ *thisP)
{
    thisP->btn |= PAD_BUTTON_A;
}

/* Feed the stick (scaled to +-56) and buttons to the player, then decay. */
void fn_1_14840(ANGLEOBJ *thisP, MGPLAYER *player)
{
    f32 x0;
    f32 x;
    f32 y0;
    f32 y;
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
    fn_1_149DC(thisP);
}

void fn_1_149DC(ANGLEOBJ *o)
{
    o->stkX *= 0.9;
    o->stkY *= 0.9;
    o->btnDown = 0;
    o->btn = 0;
}

#pragma dont_inline off
void *fn_1_1739C(M730VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_17590(v);
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_17AF0(M730VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_18AD4(v, 0);
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_1A5D4(M730VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_25CCC((M730DLCACHE *)v->unk0, 1);
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_1A68C(M730VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1D070(v, 0);
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_1A744(M730VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1CF70(v, 0);
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_1A7FC(M730VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1CE70(v, 0);
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_1A8B4(M730VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1CD70(v, 0);
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_1A96C(M730VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1CC70(v, 0);
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_1D364(M730VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_21794(v, 0);
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_23554(M730VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_26788(v, 0);
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_259A4(M730VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_26788(v, 0);
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_25C74(M730VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_26694(v, 0);
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

void *fn_1_29CE4(M730VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_2AB2C(v, 0);
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

#pragma dont_inline on
/* vector<T*>(n, value): n copies of *valp. */
void fn_1_16934(M730VEC *v, u32 n, s32 *valp)
{
    s32 *p;
    u32 k;
    s32 *it;

    if (n != 0) {
        if ((u32)n > 0x3FFFFFFF) {
            fprintf(&__files[2], lbl_1_data_830);
            fn_800F6464();
        }
        p = fn_1_13F6C(n * 4);
        if (p == 0) {
            fprintf(&__files[2], lbl_1_data_845);
            fn_800F6464();
        }
        v->data = p;
        v->count = n;
        v->unk0 = n;
        k = n;
        it = v->data;
        while (k != 0) {
            *it = *valp;
            it++;
            k--;
        }
    }
}

/* vector<float>::reserve(n); the elements are moved as plain words. */
void fn_1_16A2C(M730VEC *v, u32 n)
{
    s32 *old;
    s32 *nbuf;
    s32 *src;
    s32 *dst;
    s32 *end;
    s32 *nb;

    if (n > (u32)v->unk0) {
        if (n > 0x3FFFFFFF) {
            fprintf(&__files[2], lbl_1_data_87C);
            fn_800F6464();
        }
        old = v->data;
        nbuf = fn_1_13F6C(n * 4);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_845);
            fn_800F6464();
        }
        v->data = nbuf;
        if (old != 0) {
            nb = v->data;
            end = old + v->count;
            dst = nb;
            for (src = old; src < end; src++) {
                *dst = *src;
                dst++;
            }
            fn_1_1406C(old);
        }
        v->unk0 = n;
    }
}

/* vector<Vec>::insert(pos, n, value) from the MSL headers. */


/* vector<Vec>::insert(pos, n, value) from the MSL headers. */
void fn_1_D37C(M730VEC *v, Vec *pos, u32 n, Vec *val)
{
    Vec *end;
    Vec *old;
    Vec *nbuf;
    Vec *p;
    Vec *q;
    s32 after;
    u32 cap;
    u32 newCount;
    u32 k;
    u32 maxn;

    if (n == 0) {
        return;
    }
    maxn = 0x15555555;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_6C4);
        fn_800F6464();
    }
    if (v->count + n <= (u32)v->unk0) {
        end = (Vec *)v->data + v->count;
        after = end - pos;
        if (n > (u32)after) {
            p = end;
            k = n;
            while (k > (u32)after) {
                *p = *val;
                p++;
                k--;
                v->count++;
            }
            for (q = pos; q < end; q++) {
                *p = *q;
                p++;
                v->count++;
            }
            for (p = pos, k = after; k != 0; k--) {
                *p = *val;
                p++;
            }
        } else {
            p = end;
            for (q = end - n; q < end; q++) {
                *p = *q;
                p++;
                v->count++;
            }
            if (end - (after - n) <= val && val < end) {
                val += n;
            }
            p = end;
            q = pos + (after - n);
            while (q > pos) {
                --q;
                --p;
                *p = *q;
            }
            for (p = pos, k = n; k != 0; k--) {
                *p = *val;
                p++;
            }
        }
    } else {
        M730VEC tmp;

        old = v->data;
        newCount = v->count + n;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = NULL;
        cap = (v->unk0 != 0) ? (u32)v->unk0 : 1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        nbuf = fn_1_13F6C(cap * 12);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_6E1);
            fn_800F6464();
        }
        tmp.data = nbuf;
        tmp.unk0 = cap;
        p = nbuf;
        for (q = old; q < pos; q++) {
            *p = *q;
            p++;
            tmp.count++;
        }
        for (k = n; k != 0; k--) {
            *p = *val;
            p++;
            tmp.count++;
        }
        for (q = pos; q < old + v->count; q++) {
            *p = *q;
            p++;
            tmp.count++;
        }
        {
            s32 t0 = tmp.unk0;
            void *t1 = tmp.data;
            s32 t2 = tmp.count;

            tmp.unk0 = v->unk0;
            tmp.data = v->data;
            tmp.count = v->count;
            v->unk0 = t0;
            v->data = t1;
            v->count = t2;
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            fn_1_1406C(tmp.data);
        }
    }
}

/* vector<Vec>::insert(pos, n, value) from the MSL headers. */


/* vector<Vec>::insert(pos, n, value) from the MSL headers. */


/* vector<Vec>::insert(pos, n, value) from the MSL headers. */
void fn_1_1B3E4(M730VEC *v, Vec *pos, u32 n, Vec *val)
{
    Vec *end;
    Vec *old;
    Vec *nbuf;
    Vec *p;
    Vec *q;
    s32 after;
    u32 cap;
    u32 newCount;
    u32 k;
    u32 maxn;

    if (n == 0) {
        return;
    }
    maxn = 0x15555555;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_1508);
        fn_800F6464();
    }
    if (v->count + n <= (u32)v->unk0) {
        end = (Vec *)v->data + v->count;
        after = end - pos;
        if (n > (u32)after) {
            p = end;
            k = n;
            while (k > (u32)after) {
                *p = *val;
                p++;
                k--;
                v->count++;
            }
            for (q = pos; q < end; q++) {
                *p = *q;
                p++;
                v->count++;
            }
            for (p = pos, k = after; k != 0; k--) {
                *p = *val;
                p++;
            }
        } else {
            p = end;
            for (q = end - n; q < end; q++) {
                *p = *q;
                p++;
                v->count++;
            }
            if (end - (after - n) <= val && val < end) {
                val += n;
            }
            p = end;
            q = pos + (after - n);
            while (q > pos) {
                --q;
                --p;
                *p = *q;
            }
            for (p = pos, k = n; k != 0; k--) {
                *p = *val;
                p++;
            }
        }
    } else {
        M730VEC tmp;

        old = v->data;
        newCount = v->count + n;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = NULL;
        cap = (v->unk0 != 0) ? (u32)v->unk0 : 1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        nbuf = fn_1_13F6C(cap * 12);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_1525);
            fn_800F6464();
        }
        tmp.data = nbuf;
        tmp.unk0 = cap;
        p = nbuf;
        for (q = old; q < pos; q++) {
            *p = *q;
            p++;
            tmp.count++;
        }
        for (k = n; k != 0; k--) {
            *p = *val;
            p++;
            tmp.count++;
        }
        for (q = pos; q < old + v->count; q++) {
            *p = *q;
            p++;
            tmp.count++;
        }
        {
            s32 t0 = tmp.unk0;
            void *t1 = tmp.data;
            s32 t2 = tmp.count;

            tmp.unk0 = v->unk0;
            tmp.data = v->data;
            tmp.count = v->count;
            v->unk0 = t0;
            v->data = t1;
            v->count = t2;
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            fn_1_1406C(tmp.data);
        }
    }
}

/* vector<Vec>::insert(pos, n, value) from the MSL headers. */


/* vector<Vec>::insert(pos, n, value) from the MSL headers. */
void fn_1_1BFFC(M730VEC *v, Vec *pos, u32 n, Vec *val)
{
    Vec *end;
    Vec *old;
    Vec *nbuf;
    Vec *p;
    Vec *q;
    s32 after;
    u32 cap;
    u32 newCount;
    u32 k;
    u32 maxn;

    if (n == 0) {
        return;
    }
    maxn = 0x15555555;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_1508);
        fn_800F6464();
    }
    if (v->count + n <= (u32)v->unk0) {
        end = (Vec *)v->data + v->count;
        after = end - pos;
        if (n > (u32)after) {
            p = end;
            k = n;
            while (k > (u32)after) {
                *p = *val;
                p++;
                k--;
                v->count++;
            }
            for (q = pos; q < end; q++) {
                *p = *q;
                p++;
                v->count++;
            }
            for (p = pos, k = after; k != 0; k--) {
                *p = *val;
                p++;
            }
        } else {
            p = end;
            for (q = end - n; q < end; q++) {
                *p = *q;
                p++;
                v->count++;
            }
            if (end - (after - n) <= val && val < end) {
                val += n;
            }
            p = end;
            q = pos + (after - n);
            while (q > pos) {
                --q;
                --p;
                *p = *q;
            }
            for (p = pos, k = n; k != 0; k--) {
                *p = *val;
                p++;
            }
        }
    } else {
        M730VEC tmp;

        old = v->data;
        newCount = v->count + n;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = NULL;
        cap = (v->unk0 != 0) ? (u32)v->unk0 : 1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        nbuf = fn_1_13F6C(cap * 12);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_1525);
            fn_800F6464();
        }
        tmp.data = nbuf;
        tmp.unk0 = cap;
        p = nbuf;
        for (q = old; q < pos; q++) {
            *p = *q;
            p++;
            tmp.count++;
        }
        for (k = n; k != 0; k--) {
            *p = *val;
            p++;
            tmp.count++;
        }
        for (q = pos; q < old + v->count; q++) {
            *p = *q;
            p++;
            tmp.count++;
        }
        {
            s32 t0 = tmp.unk0;
            void *t1 = tmp.data;
            s32 t2 = tmp.count;

            tmp.unk0 = v->unk0;
            tmp.data = v->data;
            tmp.count = v->count;
            v->unk0 = t0;
            v->data = t1;
            v->count = t2;
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            fn_1_1406C(tmp.data);
        }
    }
}

/* vector<Vec>::insert(pos, n, value) from the MSL headers. */


/* vector<Vec>::reserve(n). */
void fn_1_16B60(M730VEC *v, u32 n)
{
    M730VEC tmp;
    Vec *nbuf;
    Vec *src;
    Vec *dst;

    if (n > (u32)v->unk0) {
        if (n > 0x15555555) {
            fprintf(&__files[2], lbl_1_data_87C);
            fn_800F6464();
        }
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = NULL;
        nbuf = fn_1_13F6C(n * 12);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_845);
            fn_800F6464();
        }
        tmp.data = nbuf;
        tmp.unk0 = n;
        dst = tmp.data;
        for (src = v->data; src < (Vec *)v->data + v->count; src++) {
            *dst = *src;
            dst++;
            tmp.count++;
        }
        {
            s32 t0 = tmp.unk0;
            void *t1 = tmp.data;
            s32 t2 = tmp.count;

            tmp.unk0 = v->unk0;
            tmp.data = v->data;
            tmp.count = v->count;
            v->unk0 = t0;
            v->data = t1;
            v->count = t2;
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            fn_1_1406C(tmp.data);
        }
    }
}

/* vector<Vec>::reserve(n). */


#pragma dont_inline off
/* Element destructor of a trivial type: nothing to do, but the original keeps the pointer in a register. */
static Vec *M730_VecDtor(Vec *x)
{
    return x;
}

/* vector<Vec>::clear (Vec has no destructor). */
void fn_1_E900(M730VEC *v)
{
    M730TWEEN *it;
    M730TWEEN *begin;
    M730TWEEN *cur;
    M730TWEEN **pd;

    pd = (M730TWEEN **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        --it;
        cur = it;
    }
    v->count = 0;
}

/* vector<Vec>::clear (Vec has no destructor). */
#pragma dont_inline on
void fn_1_E95C(M730VEC *v)
{
    Vec *it;
    Vec *begin;
    Vec **pd;

    pd = (Vec **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        --it;
        M730_VecDtor(it);
    }
    v->count = 0;
}
#pragma dont_inline off

/* vector<Vec>::clear (Vec has no destructor). */
void fn_1_E9B8(M730VEC *v)
{
    M730SEG *it;
    M730SEG *begin;
    M730SEG *cur;
    M730SEG **pd;

    pd = (M730SEG **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        it--;
        cur = it;
        M730_VecDtor((Vec *)cur);
    }
    v->count = 0;
}

/* vector<Vec>::clear (Vec has no destructor). */
#pragma dont_inline on
void fn_1_1CD14(M730VEC *v)
{
    Vec *it;
    Vec *begin;
    Vec **pd;

    pd = (Vec **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        --it;
        M730_VecDtor(it);
    }
    v->count = 0;
}
#pragma dont_inline off

/* vector<Vec>::clear (Vec has no destructor). */
#pragma dont_inline on
void fn_1_1CF14(M730VEC *v)
{
    Vec *it;
    Vec *begin;
    Vec **pd;

    pd = (Vec **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        --it;
        M730_VecDtor(it);
    }
    v->count = 0;
}
#pragma dont_inline off

/* vector<Vec>::clear (Vec has no destructor). */
void fn_1_26720(M730VEC *v)
{
    Vec *it;
    Vec *begin;
    Vec *cur;
    Vec **pd;

    pd = (Vec **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        --it;
        cur = it;
    }
    v->count = 0;
}

#pragma dont_inline off
/* Debug draw holder destructor: fn_1_1A9C4 with the debug draw singleton (bss_34) cleared. */
M730DEBUG **fn_1_1A420(M730DEBUG **h, s16 del)
{
    M730DEBUG *d;

    if (h != 0) {
        if (h != 0 && (d = *h) != 0) {
            if (&d->dl != 0) {
                fn_1_25CCC(d->dl, 1);
            }
            if (&d->cylinders != 0 && &d->cylinders != 0) {
                fn_1_1D070((M730VEC *)&d->cylinders, 0);
            }
            if (&d->spheres != 0 && &d->spheres != 0) {
                fn_1_1CF70((M730VEC *)&d->spheres, 0);
            }
            if (&d->tris != 0 && &d->tris != 0) {
                fn_1_1CE70((M730VEC *)&d->tris, 0);
            }
            if (&d->lines != 0 && &d->lines != 0) {
                fn_1_1CD70((M730VEC *)&d->lines, 0);
            }
            if (&d->colors != 0 && &d->colors != 0) {
                fn_1_1CC70((M730VEC *)&d->colors, 0);
            }
            if (&d->points != 0 && &d->points != 0) {
                fn_1_E700((M730VEC *)&d->points, 0);
            }
            MODEL_DTOR(&d->model);
            fn_1_1406C(d);
        }
        if (h != 0) {
            lbl_1_bss_34 = 0;
        }
        if (del > 0) {
            fn_1_1406C(h);
        }
    }
    return h;
}

/* Debug draw holder destructor: destroys the debug draw object it points to (the holder is a static
 * singleton in the game; fn_1_1A420 is the variant that also clears bss_34). */
M730DEBUG **fn_1_1A9C4(M730DEBUG **h, s16 del)
{
    M730DEBUG *d;

    if (h != 0) {
        d = *h;
        if (d != 0) {
            if (&d->dl != 0) {
                fn_1_25CCC(d->dl, 1);
            }
            if (&d->cylinders != 0 && &d->cylinders != 0) {
                fn_1_1D070((M730VEC *)&d->cylinders, 0);
            }
            if (&d->spheres != 0 && &d->spheres != 0) {
                fn_1_1CF70((M730VEC *)&d->spheres, 0);
            }
            if (&d->tris != 0 && &d->tris != 0) {
                fn_1_1CE70((M730VEC *)&d->tris, 0);
            }
            if (&d->lines != 0 && &d->lines != 0) {
                fn_1_1CD70((M730VEC *)&d->lines, 0);
            }
            if (&d->colors != 0 && &d->colors != 0) {
                fn_1_1CC70((M730VEC *)&d->colors, 0);
            }
            if (&d->points != 0 && &d->points != 0) {
                fn_1_E700((M730VEC *)&d->points, 0);
            }
            MODEL_DTOR(&d->model);
            fn_1_1406C(d);
        }
        if (del > 0) {
            fn_1_1406C(h);
        }
    }
    return h;
}

/* vector<Vec> dtor shape: clear, free the buffer, free the object. */
M730VEC *fn_1_1CC70(M730VEC *v, s16 del)
{
    if (v != 0) {
        Vec *it;
        Vec *begin;
        Vec **pd;

        pd = (Vec **)&v->data;
        begin = *pd;
        it = begin + v->count;
        while (it > begin) {
            --it;
            M730_VecDtor(it);
        }
        v->count = 0;
        {
            void **p2 = &v->data;

            if (*p2 != 0) {
                void **p3 = &v->data;
                void *d = *p3;

                fn_1_1406C(d);
            }
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

/* vector<Vec> dtor shape: clear, free the buffer, free the object. */
M730VEC *fn_1_1CD70(M730VEC *v, s16 del)
{
    if (v != 0) {
        Vec *it;
        Vec *begin;
        Vec **pd;

        pd = (Vec **)&v->data;
        begin = *pd;
        it = begin + v->count;
        while (it > begin) {
            --it;
            M730_VecDtor(it);
        }
        v->count = 0;
        {
            void **p2 = &v->data;

            if (*p2 != 0) {
                void **p3 = &v->data;
                void *d = *p3;

                fn_1_1406C(d);
            }
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

/* vector<Vec> dtor shape: clear, free the buffer, free the object. */
M730VEC *fn_1_1CE70(M730VEC *v, s16 del)
{
    if (v != 0) {
        Vec *it;
        Vec *begin;
        Vec **pd;

        pd = (Vec **)&v->data;
        begin = *pd;
        it = begin + v->count;
        while (it > begin) {
            --it;
            M730_VecDtor(it);
        }
        v->count = 0;
        {
            void **p2 = &v->data;

            if (*p2 != 0) {
                void **p3 = &v->data;
                void *d = *p3;

                fn_1_1406C(d);
            }
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

/* vector<Vec> dtor shape: clear, free the buffer, free the object. */
M730VEC *fn_1_1CF70(M730VEC *v, s16 del)
{
    if (v != 0) {
        Vec *it;
        Vec *begin;
        Vec **pd;

        pd = (Vec **)&v->data;
        begin = *pd;
        it = begin + v->count;
        while (it > begin) {
            --it;
            M730_VecDtor(it);
        }
        v->count = 0;
        {
            void **p2 = &v->data;

            if (*p2 != 0) {
                void **p3 = &v->data;
                void *d = *p3;

                fn_1_1406C(d);
            }
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

/* vector<Vec> dtor shape: clear, free the buffer, free the object. */
M730VEC *fn_1_1D070(M730VEC *v, s16 del)
{
    if (v != 0) {
        Vec *it;
        Vec *begin;
        Vec **pd;

        pd = (Vec **)&v->data;
        begin = *pd;
        it = begin + v->count;
        while (it > begin) {
            --it;
            M730_VecDtor(it);
        }
        v->count = 0;
        {
            void **p2 = &v->data;

            if (*p2 != 0) {
                void **p3 = &v->data;
                void *d = *p3;

                fn_1_1406C(d);
            }
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

#pragma dont_inline on
/* Sets the look from a pose: up = view Y axis, target = pos minus the view Z axis. */
void fn_1_16D84(M730LOOK *look, M730POSE *pose)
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
/* Pose of a look. */
void fn_1_16E24(M730LOOK *look, M730POSE *pose)
{
    Mtx m;

    fn_1_153C0(look, m);
    pose->pos.x = look->pos.x;
    pose->pos.y = look->pos.y;
    pose->pos.z = look->pos.z;
    C_QUATMtx(&pose->q, m);
}

/* Blends two poses (slerp for the orientation, lerp for the position) into a look. */
void fn_1_16E88(M730LOOK *out, M730POSE *a, M730POSE *b, f32 t)
{
    Mtx m;
    Quaternion q;
    Vec p;
    Vec s1;
    Vec s2;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_934 - t);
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

static void M730_BlendLook(M730LOOK *out, M730POSE *a, M730POSE *b, f32 t)
{
    Vec s1;
    Vec s2;
    Vec p;
    Quaternion q;
    Mtx m;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_934 - t);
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
void fn_1_16F98(M730LOOK *out, M730LOOK *a, M730LOOK *b, f32 t)
{
    M730POSE pa;
    M730POSE pb;

    fn_1_16E24(a, &pa);
    fn_1_16E24(b, &pb);
    M730_BlendLook(out, &pa, &pb, t);
}

#pragma dont_inline on
/* Camera motion ctor: loads motion data `dataNum`, binds it to camera `bit`. */
M730CAMMOTION *fn_1_1762C(M730CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_234D0(thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_8D8;
    thisP->vtbl = lbl_1_data_8D8 + 8;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_17754(thisP, bit);
    fn_1_285B4((M730MODELREC *)thisP, 0x40000002);
    return thisP;
}

/* Deletes itself (virtual destructor in the secondary vtable at +0x14) once the model motion has ended. */
typedef struct M730Vt14_s {
    /* 0x00 */ u8 pad0[0x14];
    /* 0x14 */ struct M730Vt14Tbl_s {
        /* 0x00 */ u8 pad0[0x1C];
        /* 0x1C */ struct M730Vt14_s *(*dtor)(struct M730Vt14_s *self, s32 del);
    } *vtbl14;
} M730VT14;

void fn_1_78C0(void *this_)
{
    M730HITEFF *self;

    if ((u8)fn_1_298B8(this_)) {
        self = this_;
        if (self != 0) {
            typedef M730HITEFF *(*DtorFn)(M730HITEFF *, s32);

            self = ((DtorFn)((void **)self->unk14)[7])(self, 1); /* virtual destructor (fn_1_792C) */
        }
    }
}


M730HITEFF *fn_1_792C(void *this_, s16 del)
{
    M730HITEFF *thisP = this_;

    if (thisP != 0) {
        thisP->unk14 = lbl_1_data_430;
        *(void **)&thisP->obj.vtbl = lbl_1_data_430 + 8;
        fn_1_235AC(&thisP->obj, 0);
        if (thisP != 0) {
            fn_1_2856C((M730MODELREC *)thisP, -1);
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

M730CAMMOTION * fn_1_176C4(void *this_, s16 del)
{
    if (((M730CAMMOTION *)this_) != 0) {
        ((M730CAMMOTION *)this_)->vtbl2 = lbl_1_data_8D8;
        ((M730CAMMOTION *)this_)->vtbl = lbl_1_data_8D8 + 8;
        Hu3DMotionKill(((M730CAMMOTION *)this_)->motion);
        fn_1_235AC(((M730CAMMOTION *)this_)->base, 0);
        if (((M730CAMMOTION *)this_) != 0) {
            fn_1_2856C((void *)((M730MODELREC *)((M730CAMMOTION *)this_)), -1);
        }
        if (del > 0) {
            fn_1_1406C(((M730CAMMOTION *)this_));
        }
    }
    return ((M730CAMMOTION *)this_);
}

void fn_1_17754(M730CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_2856C((M730MODELREC *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_28948((M730MODELREC *)thisP, 0);
    fn_1_29710((M730MODELREC *)thisP, lbl_1_rodata_940, 1);
}

void fn_1_177E0(M730CAMMOTION *thisP, u16 bit)
{
    if ((u8)fn_1_17890(thisP)) {
        s16 m = (s16)(s32)thisP->model;

        Hu3DCameraMotionOn(m, bit);
    }
}

void fn_1_1783C(M730CAMMOTION *thisP)
{
    if ((u8)fn_1_17890(thisP)) {
        s16 m = (s16)(s32)thisP->model;

        Hu3DCameraMotionOff(m);
    }
}

s32 fn_1_17890(M730CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}

/* Progress of the camera motion (time / length), 0 when there is none. */
f32 fn_1_178C4(M730CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return lbl_1_rodata_944;
    }
    return fn_1_29588((M730MODELREC *)thisP) / fn_1_29674((M730MODELREC *)thisP);
}

/* Releases the model once the motion is done. */
void fn_1_1793C(void *this_)
{
    s16 m = ((M730MODELREC *)this_)->model;

    if (m != -1 && fn_1_298B8(this_)) {
        fn_1_2856C(this_, -1);
    }
}

M730MODELREC *fn_1_179AC(M730MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_2856C((M730MODELREC *)thisP, -1);
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

/* Char motion wrapper ctor: base model ctor, then an empty motion cache. */
M730CHAR *fn_1_17A04(M730CHAR *c, s32 id, s32 arg)
{
    fn_1_282F4((M730MODELREC *)c, id, arg);
    c->id = id;
    {
        M730VEC *m1 = &c->motions;
        M730VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    CharMotionDataClose((s16)c->id);
    return c;
}

#pragma dont_inline off
M730MODELREC *fn_1_6DC8(M730MODELREC *r, s16 del)
{
    if (r != 0) {
        if (r != 0) {
            fn_1_2856C((M730MODELREC *)r, -1);
        }
        if (del > 0) {
            fn_1_1406C(r);
        }
    }
    return r;
}

#pragma dont_inline on
/* Default char wrapper: no model, no char id, empty motion cache. */
M730CHAR *fn_1_17B48(M730CHAR *c)
{
    M730CHAR *p = c;

    p->model = -1;
    c->id = -1;
    {
        M730VEC *m1 = &c->motions;
        M730VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return c;
}

#pragma dont_inline off
static M730MOTENT *M730_MotDtor(M730MOTENT *x)
{
    return x;
}

#pragma dont_inline on
/* Char motion wrapper dtor: kills every cached motion, closes the data, destroys the cache and base. */
void * fn_1_17BA0(void *c_, s16 del)
{
    M730CHAR * c = c_;
    if (c != 0) {
        void (*kill)(s16, u32);
        s16 id;
        M730KILLFN f;
        M730KILLFN *pf;
        M730KILLFN *pf2;
        M730KILLFN *pf3;
        M730KILLFN *pf4;
        M730KILLFN g;
        M730KILLFN *pg;
        M730MOTENT **pe;
        M730MOTENT **pb;
        M730MOTENT *first;
        M730MOTENT *last;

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
        pe = (M730MOTENT **)&c->motions.data;
        last = *pe + c->motions.count;
        pb = (M730MOTENT **)&c->motions.data;
        first = *pb;
        fn_1_18424(first, last, pg);
        CharMotionDataClose((s16)c->id);
        if (&c->motions != 0) {
            if (&c->motions != 0) {
                fn_1_18AD4(&c->motions, 0);
            }
        }
        if (c != 0) {
            if (c != 0) {
                fn_1_2856C((M730MODELREC *)c, -1);
            }
        }
        if (del > 0) {
            fn_1_1406C(c);
        }
    }
    return c;
}

void fn_1_17CB4(M730CHAR *c, s16 del, s32 id)
{
    fn_1_2856C((M730MODELREC *)c, del);
    c->id = id;
}

/* Creates the char motion for key and caches it. */
void fn_1_17CF8(M730CHAR *c, u32 key)
{
    void **pd;
    s16 mot;
    u32 k2;
    s16 m2;
    M730MOTENT *pos;
    M730MOTENT ent;

    mot = CharMotionCreate((s16)c->id, key);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M730MOTENT *)*pd + c->motions.count;
    fn_1_1849C(&c->motions, pos, 1, &ent);
    CharMotionDataClose((s16)c->id);
}

/* Creates the char motion for key and caches it. */


/* Same for a list of keys. */
void fn_1_17D88(void *model, void *keys, s32 n)
{
#define c ((M730CHAR *)model)
    u32 *end = (u32 *)keys + n;
    u32 *p;

    for (p = keys; p != end; p++) {
        void **pd;
        u32 key = *p;
        s16 mot;
        u32 k2;
        s16 m2;
        M730MOTENT *pos;
        M730MOTENT ent;

        mot = CharMotionCreate((s16)c->id, key);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M730MOTENT *)*pd + c->motions.count;
        fn_1_1849C(&c->motions, pos, 1, &ent);
        CharMotionDataClose((s16)c->id);
    }
#undef c
}

/* Same for a list of keys. */


/* Switches to a motion by key; attr bits 0x40000007 go to the model, the rest (with 0x40000000) to the other. */
void fn_1_17E40(M730CHAR *c, u32 key, u32 attr)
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
    mot = fn_1_18290(c, key);
    if (mot != cur) {
        CharMotionSet((s16)c->id, (s16)mot);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_285EC((M730MODELREC *)c, resetBits);
        fn_1_285B4((M730MODELREC *)c, setBits);
    }
}

/* Loads the joint motion data for key and caches it in the motion list. */
void fn_1_29E34(M730MODEL2 *c, u32 key)
{
    void **pd;
    void *d;
    s16 mot;
    u32 k2;
    s16 m2;
    s16 mid;
    M730MOTENT *pos;
    M730MOTENT ent;

    d = HuDataSelHeapReadNum(key, 0x10000000, 2);
    mid = (s16)c->m.id;
    mot = Hu3DJointMotion(mid, d);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M730MOTENT *)*pd + c->motions.count;
    fn_1_2A4F4((M730VEC *)&c->motions, pos, 1, &ent);
}


/* Same for a list of keys. */
void fn_1_29ED0(M730MODEL2 *c, u32 *keys, s32 n)
{
    u32 *end = keys + n;
    u32 *p;

    for (p = keys; p != end; p++) {
        void **pd;
        void *d;
        u32 key = *p;
        s16 mid;
        s16 mot;
        u32 k2;
        s16 m2;
        M730MOTENT *pos;
        M730MOTENT ent;

        d = HuDataSelHeapReadNum(key, 0x10000000, 2);
        mid = (s16)c->m.id;
        mot = Hu3DJointMotion(mid, d);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M730MOTENT *)*pd + c->motions.count;
        fn_1_2A4F4((M730VEC *)&c->motions, pos, 1, &ent);
    }
}


/* Switches to a motion by key; attr bits 0x40000007 go to the model, the rest (with 0x40000000) to the other. */
void fn_1_29F94(M730CHAR *c, u32 key, u32 attr)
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

    e0 = (s16)(u32)c->model;
    if (Hu3DMotionEndCheck(e0)) {
        t = -1;
    } else {
        mdl = (s16)(u32)c->model;
        t = (s16)(u32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(u32)t;
    mot = fn_1_2A378((M730MODEL2 *)c, key);
    if (mot != cur) {
        e1 = (s16)(u32)c->model;
        Hu3DMotionSet(e1, (s16)mot);
        e2 = (s16)(u32)c->model;
        Hu3DMotionSpeedSet(e2, lbl_1_rodata_C60);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_285EC((M730MODELREC *)((M730CHAR *)c), resetBits);
        fn_1_285B4((void *)((M730CHAR *)c), setBits);
    }
}

/* Blends into the motion for key unless it is already current or being shifted to. */
void fn_1_17F10(void *model, s32 anim, f32 a, f32 b, s32 flags)
{
#define c ((M730CHAR *)model)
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
    mot = fn_1_18290(c, anim);
    if (mot != target) {
        CharModelAttrSet((s16)c->id, 0x40000002);
        CharMotionShiftSet((s16)c->id, (s16)mot, b, a, flags);
    }
#undef c
}

/* Blends into the motion for key unless it is already current or being shifted to. */


void fn_1_18000(M730CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_18290(c, key), attr);
}

void fn_1_2A2E4(M730CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_2A378((M730MODEL2 *)c, key), attr);
}

void fn_1_1803C(M730CHAR *c, f32 time)
{
    CharMotionTimeSet((s16)c->id, time);
}

/* Current motion time, or the shift time minus one frame while blending. */
/* PORT: rodata constants differ from fn_1_14BD4: [['lbl_1_rodata_988', 'lbl_1_rodata_DB8'], ['lbl_1_rodata_988', 'lbl_1_rodata_DB8']] */
f32 fn_1_18078(M730CHAR *c)
{
    if (CharMotionShiftIDGet((s16)c->id) >= 0) {
        return CharMotionShiftTimeGet((s16)c->id) - lbl_1_rodata_988;
    }
    return CharMotionTimeGet((s16)c->id);
}


f32 fn_1_180E4(M730CHAR *c)
{
    return CharMotionMaxTimeGet((s16)c->id);
}

/* Calls a recorded display list (pointer, size). */
void fn_1_25E44(void **dl)
{
    GXCallDisplayList(dl[0], (u32)dl[1]);
}

#pragma dont_inline off
/* Ends recording: stores the list size in the newest entry, advances the buffer and plays the list. */
void fn_1_25E78(M730DLCACHE *c)
{
    u32 size = GXEndDisplayList();
    M730DLENTRY *e = (M730DLENTRY *)c->entries.data + c->entries.count - 1;

    e->size = size;
    c->cur += size;
    c->left -= size;
    GXCallDisplayList(e->list, e->size);
}

#pragma dont_inline on
u8 fn_1_A4D8(M730CHAR *volatile c)
{
    return fn_1_13E24(&((M730FRASH *)c)->unk10) != 0;
}

/* Marker object constructor: model a, a 0x1E/0x1F pair of child models (+0x18/+0x1A) and the zeroed motion state. */
u8 *fn_1_BDE4(u8 *thisP, volatile s32 a, void *volatile b, void *volatile c)
{
    fn_1_28108((M730MODELREC *)thisP, a);
    ((M730MARKER *)thisP)->unk4 = lbl_1_rodata_778;
    ((M730MARKER *)thisP)->unk10 = b;
    ((M730MARKER *)thisP)->unk14 = c;
    fn_1_28108(&((M730MARKER *)thisP)->unk18, 0x6C001E);
    fn_1_28108(&((M730MARKER *)thisP)->unk1A, 0x6C001F);
    ((M730MARKER *)thisP)->unk28 = 0.0f;
    fn_1_28948((M730MODELREC *)thisP, 2);
    fn_1_2900C((M730MODELREC *)thisP);
    ((M730MARKER *)thisP)->unk1C = 0.0f;
    ((M730MARKER *)thisP)->unk20 = 0.0f;
    ((M730MARKER *)thisP)->unk24 = 0.0f;
    fn_1_28948(&((M730MARKER *)thisP)->unk18, 4);
    fn_1_285B4((u8 *)&((M730MARKER *)thisP)->unk18, 1);
    fn_1_28948(&((M730MARKER *)thisP)->unk1A, 4);
    fn_1_285B4((u8 *)&((M730MARKER *)thisP)->unk1A, 0x40000001);
    fn_1_285B4((u8 *)&((M730MARKER *)thisP)->unk1A, 1);
    return thisP;
}


/* Marker object destructor (size 0x2C): its two child models (+0x1A, +0x18) and its own model. */
u8 *fn_1_BF0C(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        if ((u8 *)&((M730MARKER *)thisP)->unk1A != 0) {
            if ((u8 *)&((M730MARKER *)thisP)->unk1A != 0) {
                fn_1_2856C((u8 *)&((M730MARKER *)thisP)->unk1A, -1);
            }
        }
        if ((u8 *)&((M730MARKER *)thisP)->unk18 != 0) {
            if ((u8 *)&((M730MARKER *)thisP)->unk18 != 0) {
                fn_1_2856C((u8 *)&((M730MARKER *)thisP)->unk18, -1);
            }
        }
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_2856C(thisP, -1);
            }
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}


/* Per-frame update of a marker: runs the delegate at +4 when set, then places the child models (+0x18, +0x1A) and the
 * marker itself from the parent's locator (+0x10 object, +0x14 name), a rotation of +0x28 degrees and an offset. */
void fn_1_BFBC(void *p)
{
    register u8 *obj = p;
    Mtx m;
    Mtx loc;

    if (fn_1_13E24(&((M730MARKER *)obj)->unk4)) {
        asm {
            mr r3, obj
            addi r12, obj, 4
            bl fn_1_13EF8
            nop
        }
    }
    fn_1_28B9C((*(M730MODELREC **)&((M730MARKER *)obj)->unk10), (*(char **)&((M730MARKER *)obj)->unk14), loc);
    fn_1_28B34(&((M730MARKER *)obj)->unk18, loc);
    PSMTXRotRad(m, 'x', 0.017453292f * ((M730MARKER *)obj)->unk28);
    PSMTXTransApply(m, m, ((M730MARKER *)obj)->unk1C, ((M730MARKER *)obj)->unk20, ((M730MARKER *)obj)->unk24);
    PSMTXConcat(loc, m, loc);
    fn_1_28B34((M730MODELREC *)obj, loc);
    fn_1_28B34(&((M730MARKER *)obj)->unk1A, loc);
}


u8 fn_1_C080(M730CHAR *volatile c)
{
    return fn_1_13E24((M730DELEGATE *)&c->id) != 0;
}

u8 fn_1_18118(M730CHAR *c)
{
    return CharMotionEndCheck((s16)c->id) != 0;
}

s32 fn_1_1815C(M730CHAR *c)
{
    return CharMotionShiftIDGet((s16)c->id) < 0;
}


void fn_1_18198(M730CHAR *c, u32 key)
{
    s16 model = (s16)(s32)c->model;

    Hu3DMotionOverlaySet(model, fn_1_18290(c, key));
}

void fn_1_181EC(M730CHAR *c)
{
    CharModelAttrReset((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 1);
}

void fn_1_18234(M730CHAR *c)
{
    CharModelAttrSet((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 0);
}

/* Predicate for the motion cache search: entry key equals the wanted key. */
u32 fn_1_1827C(M730MOTENT *e, u32 key)
{
    return e->key == key;
}

/* Predicate for the motion cache search: entry key equals the wanted key. */
u32 fn_1_2A364(M730MOTENT *e, u32 key)
{
    return e->key == key;
}

/* Motion id for a key; creates and caches the char motion on first use. */
s16 fn_1_18290(M730CHAR *c, u32 key)
{
    M730BIND b2;
    M730BIND b1;
    M730MOTENT ent;
    u8 (*volatile fnslot)(M730MOTENT *, u32);
    u32 volatile kslot;
    M730MOTENT *volatile first0;
    M730MOTENT *volatile last0;
    M730MOTENT *volatile pos0;
    s16 volatile motslot;
    M730MOTENT *first;
    M730MOTENT *last;
    M730MOTENT *it;
    M730MOTENT *found;
    M730MOTENT *found2;
    M730MOTENT **pd;
    u32 k1;
    u32 k2;
    s16 mot;

    pd = (M730MOTENT **)&c->motions.data;
    first0 = *pd;
    first = first0;
    pd = (M730MOTENT **)&c->motions.data;
    last0 = *pd + c->motions.count;
    last = last0;
    fnslot = (u8 (*)(M730MOTENT *, u32))fn_1_1827C;
    k1 = key;
    b1.fn = fnslot;
    b1.arg = k1;
    b2 = b1;
    for (it = first; it != last && b2.fn(it, b2.arg) == 0; it++) {
    }
    found = it;
    found2 = found;
    if (found2 == last) {
        printf(lbl_1_data_1474, lbl_1_data_1164[(u16)key]);
        k2 = key;
        mot = CharMotionCreate((s16)c->id, k2);
        motslot = (s16)mot;
        kslot = k2;
        ent.key = kslot;
        ent.mot = (s16)motslot;
        pd = (M730MOTENT **)&c->motions.data;
        pos0 = *pd + c->motions.count;
        fn_1_1849C(&c->motions, pos0, 1, &ent);
        CharMotionDataClose((s16)c->id);
        pd = (M730MOTENT **)&c->motions.data;
        return (*pd + (c->motions.count - 1))->mot;
    }
    return found2->mot;
}

/* Motion id for a key; creates and caches the char motion on first use. */


/* for_each over the motion cache: fn(id, entry->mot). */
void (*M720AnimVec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}
void fn_1_18424(M730MOTENT *it, M730MOTENT *last, M730KILLFN *f)
{
    volatile s32 mot;
    s16 id;

    for (; it != last; it++) {
        mot = it->mot;
        id = (s16)(s32)f->id;
        f->fn(id, mot);
    }
}

/* vector<M730MOTENT>::insert(pos, n, value) from the MSL headers. */
void fn_1_D9D4(M730VEC *v, void *posp, u32 n, void *valp)
{
    M730MOTENT *pos = posp;
    M730MOTENT *val = valp;
    M730MOTENT *end;
    M730MOTENT *old;
    M730MOTENT *nbuf;
    M730MOTENT *p;
    M730MOTENT *q;
    M730VEC tmp;
    s32 after;
    u32 cap;
    u32 newCount;
    u32 k;
    u32 maxn;

    if (n == 0) {
        return;
    }
    maxn = 0x1FFFFFFF;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_6C4);
        fn_800F6464();
    }
    if (v->count + n <= (u32)v->unk0) {
        end = (M730MOTENT *)v->data + v->count;
        after = end - pos;
        if (n > (u32)after) {
            p = end;
            k = n;
            while (k > (u32)after) {
                p->key = val->key;
                p->mot = val->mot;
                p++;
                k--;
                v->count++;
            }
            for (q = pos; q < end; q++) {
                p->key = q->key;
                p->mot = q->mot;
                p++;
                v->count++;
            }
            for (p = pos, k = after; k != 0; k--) {
                p->key = val->key;
                p->mot = val->mot;
                p++;
            }
        } else {
            p = end;
            for (q = end - n; q < end; q++) {
                p->key = q->key;
                p->mot = q->mot;
                p++;
                v->count++;
            }
            if (end - (after - n) <= val && val < end) {
                val += n;
            }
            p = end;
            q = pos + (after - n);
            while (q > pos) {
                --q;
                --p;
                p->key = q->key;
                p->mot = q->mot;
            }
            for (p = pos, k = n; k != 0; k--) {
                p->key = val->key;
                p->mot = val->mot;
                p++;
            }
        }
    } else {
        old = v->data;
        newCount = v->count + n;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = NULL;
        cap = (v->unk0 != 0) ? (u32)v->unk0 : 1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        nbuf = fn_1_13F6C(cap * 8);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_6E1);
            fn_800F6464();
        }
        tmp.data = nbuf;
        tmp.unk0 = cap;
        p = nbuf;
        for (q = old; q < pos; q++) {
            p->key = q->key;
            p->mot = q->mot;
            p++;
            tmp.count++;
        }
        for (k = n; k != 0; k--) {
            p->key = val->key;
            p->mot = val->mot;
            p++;
            tmp.count++;
        }
        for (q = pos; q < old + v->count; q++) {
            p->key = q->key;
            p->mot = q->mot;
            p++;
            tmp.count++;
        }
        {
            s32 t0 = tmp.unk0;
            void *t1 = tmp.data;
            s32 t2 = tmp.count;

            tmp.unk0 = v->unk0;
            tmp.data = v->data;
            tmp.count = v->count;
            v->unk0 = t0;
            v->data = t1;
            v->count = t2;
        }
        fn_1_E8A4(&tmp);
        if (tmp.data != 0) {
            fn_1_1406C(tmp.data);
        }
    }
}

/* vector<M730MOTENT>::insert(pos, n, value) from the MSL headers. */
void fn_1_1849C(M730VEC *v, void *posp, u32 n, void *valp)
{
    M730MOTENT *pos = posp;
    M730MOTENT *val = valp;
    M730MOTENT *end;
    M730MOTENT *old;
    M730MOTENT *nbuf;
    M730MOTENT *p;
    M730MOTENT *q;
    M730VEC tmp;
    s32 after;
    u32 cap;
    u32 newCount;
    u32 k;
    u32 maxn;

    if (n == 0) {
        return;
    }
    maxn = 0x1FFFFFFF;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_149C);
        fn_800F6464();
    }
    if (v->count + n <= (u32)v->unk0) {
        end = (M730MOTENT *)v->data + v->count;
        after = end - pos;
        if (n > (u32)after) {
            p = end;
            k = n;
            while (k > (u32)after) {
                p->key = val->key;
                p->mot = val->mot;
                p++;
                k--;
                v->count++;
            }
            for (q = pos; q < end; q++) {
                p->key = q->key;
                p->mot = q->mot;
                p++;
                v->count++;
            }
            for (p = pos, k = after; k != 0; k--) {
                p->key = val->key;
                p->mot = val->mot;
                p++;
            }
        } else {
            p = end;
            for (q = end - n; q < end; q++) {
                p->key = q->key;
                p->mot = q->mot;
                p++;
                v->count++;
            }
            if (end - (after - n) <= val && val < end) {
                val += n;
            }
            p = end;
            q = pos + (after - n);
            while (q > pos) {
                --q;
                --p;
                p->key = q->key;
                p->mot = q->mot;
            }
            for (p = pos, k = n; k != 0; k--) {
                p->key = val->key;
                p->mot = val->mot;
                p++;
            }
        }
    } else {
        old = v->data;
        newCount = v->count + n;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = NULL;
        cap = (v->unk0 != 0) ? (u32)v->unk0 : 1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        nbuf = fn_1_13F6C(cap * 8);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_14B9);
            fn_800F6464();
        }
        tmp.data = nbuf;
        tmp.unk0 = cap;
        p = nbuf;
        for (q = old; q < pos; q++) {
            p->key = q->key;
            p->mot = q->mot;
            p++;
            tmp.count++;
        }
        for (k = n; k != 0; k--) {
            p->key = val->key;
            p->mot = val->mot;
            p++;
            tmp.count++;
        }
        for (q = pos; q < old + v->count; q++) {
            p->key = q->key;
            p->mot = q->mot;
            p++;
            tmp.count++;
        }
        {
            s32 t0 = tmp.unk0;
            void *t1 = tmp.data;
            s32 t2 = tmp.count;

            tmp.unk0 = v->unk0;
            tmp.data = v->data;
            tmp.count = v->count;
            v->unk0 = t0;
            v->data = t1;
            v->count = t2;
        }
        fn_1_18B60(&tmp);
        if (tmp.data != 0) {
            fn_1_1406C(tmp.data);
        }
    }
}

/* vector<M730MOTENT>::insert(pos, n, value) from the MSL headers. */

/* vector<M730MOTENT>::insert(pos, n, value) from the MSL headers. */
void fn_1_2A4F4(M730VEC *v, void *posp, u32 n, void *valp)
{
    M730MOTENT *pos = posp;
    M730MOTENT *val = valp;
    M730MOTENT *end;
    M730MOTENT *old;
    M730MOTENT *nbuf;
    M730MOTENT *p;
    M730MOTENT *q;
    M730VEC tmp;
    s32 after;
    u32 cap;
    u32 newCount;
    u32 k;
    u32 maxn;

    if (n == 0) {
        return;
    }
    maxn = 0x1FFFFFFF;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_1790);
        fn_800F6464();
    }
    if (v->count + n <= (u32)v->unk0) {
        end = (M730MOTENT *)v->data + v->count;
        after = end - pos;
        if (n > (u32)after) {
            p = end;
            k = n;
            while (k > (u32)after) {
                p->key = val->key;
                p->mot = val->mot;
                p++;
                k--;
                v->count++;
            }
            for (q = pos; q < end; q++) {
                p->key = q->key;
                p->mot = q->mot;
                p++;
                v->count++;
            }
            for (p = pos, k = after; k != 0; k--) {
                p->key = val->key;
                p->mot = val->mot;
                p++;
            }
        } else {
            p = end;
            for (q = end - n; q < end; q++) {
                p->key = q->key;
                p->mot = q->mot;
                p++;
                v->count++;
            }
            if (end - (after - n) <= val && val < end) {
                val += n;
            }
            p = end;
            q = pos + (after - n);
            while (q > pos) {
                --q;
                --p;
                p->key = q->key;
                p->mot = q->mot;
            }
            for (p = pos, k = n; k != 0; k--) {
                p->key = val->key;
                p->mot = val->mot;
                p++;
            }
        }
    } else {
        old = v->data;
        newCount = v->count + n;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = NULL;
        cap = (v->unk0 != 0) ? (u32)v->unk0 : 1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        nbuf = fn_1_13F6C(cap * 8);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_17AD);
            fn_800F6464();
        }
        tmp.data = nbuf;
        tmp.unk0 = cap;
        p = nbuf;
        for (q = old; q < pos; q++) {
            p->key = q->key;
            p->mot = q->mot;
            p++;
            tmp.count++;
        }
        for (k = n; k != 0; k--) {
            p->key = val->key;
            p->mot = val->mot;
            p++;
            tmp.count++;
        }
        for (q = pos; q < old + v->count; q++) {
            p->key = q->key;
            p->mot = q->mot;
            p++;
            tmp.count++;
        }
        {
            s32 t0 = tmp.unk0;
            void *t1 = tmp.data;
            s32 t2 = tmp.count;

            tmp.unk0 = v->unk0;
            tmp.data = v->data;
            tmp.count = v->count;
            v->unk0 = t0;
            v->data = t1;
            v->count = t2;
        }
        fn_1_2ABB8(&tmp);
        if (tmp.data != 0) {
            fn_1_1406C(tmp.data);
        }
    }
}

/* vector<M730MOTENT> dtor shape: clear, free the buffer, free the object. */
M730VEC *fn_1_E674(M730VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_E900(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_1406C(d);
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

/* vector<M730MOTENT> dtor shape: clear, free the buffer, free the object. */
M730VEC *fn_1_E700(M730VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_E95C(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_1406C(d);
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

/* vector<M730MOTENT> dtor shape: clear, free the buffer, free the object. */
M730VEC *fn_1_E78C(M730VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_E8A4(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_1406C(d);
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

/* vector<M730MOTENT> dtor shape: clear, free the buffer, free the object. */
M730VEC *fn_1_E818(M730VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_E9B8(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_1406C(d);
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

/* vector<M730MOTENT> dtor shape: clear, free the buffer, free the object. */
M730VEC *fn_1_18AD4(M730VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_18B60(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_1406C(d);
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

/* vector<M730MOTENT> dtor shape: clear, free the buffer, free the object. */
M730VEC *fn_1_21794(M730VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_21820(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_1406C(d);
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

/* vector<M730MOTENT> dtor shape: clear, free the buffer, free the object. */
M730VEC *fn_1_26694(M730VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_26720(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_1406C(d);
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

/* vector<M730MOTENT> dtor shape: clear, free the buffer, free the object. */
M730VEC *fn_1_2AB2C(M730VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_2ABB8(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_1406C(d);
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

#pragma dont_inline off
void fn_1_E8A4(M730VEC *v)
{
    M730MOTENT *it;
    M730MOTENT *dd;
    M730MOTENT *begin;
    M730MOTENT **pd;

    pd = (M730MOTENT **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        --it;
        dd = M730_MotDtor(it);
    }
    v->count = 0;
}

void fn_1_18B60(M730VEC *v)
{
    M730MOTENT *it;
    M730MOTENT *dd;
    M730MOTENT *begin;
    M730MOTENT **pd;

    pd = (M730MOTENT **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        --it;
        dd = M730_MotDtor(it);
    }
    v->count = 0;
}

/* Sends one indexed line (position / colour pairs). */
void fn_1_18E34(M730DEBUG *d, M730DBGLINE *l)
{
    GXPosition1x16(l->a);
    GXColor1x16(l->color);
    GXPosition1x16(l->b);
    GXColor1x16(l->color);
}

/* Sends one indexed triangle. */
void fn_1_19020(M730DEBUG *d, M730DBGTRI *t)
{
    GXPosition1x16(t->a);
    GXColor1x16(t->color);
    GXPosition1x16(t->b);
    GXColor1x16(t->color);
    GXPosition1x16(t->c);
    GXColor1x16(t->color);
}

#pragma dont_inline on
/* Draws one sphere (8 x 16 mesh, display list key 1). */
void fn_1_19190(M730DEBUG *d, M730DBGSPHERE *s)
{
    Vec *c = (Vec *)d->points.data + s->center;
    f32 r = s->radius;
    Mtx m;
    GXColor col;

    PSMTXScale(m, r, r, r);
    PSMTXTransApply(m, m, c->x, c->y, c->z);
    PSMTXConcat(d->base, m, m);
    col = ((GXColor *)d->colors.data)[s->color];
    GXSetChanMatColor(GX_COLOR0A0, col);
    GXLoadPosMtxImm(m, GX_PNMTX0);
    if (fn_1_25D4C(d->dl, 1)) {
        GXDrawSphere(8, 16);
        fn_1_25E78(d->dl);
    }
}

#pragma dont_inline off
/* |a - b| < eps. */
u8 fn_1_19424(f32 a, f32 b, f32 eps)
{
    f32 d = a - b;
    u8 near = 0;

    if (d > -eps && d < eps) {
        near = 1;
    }
    return near;
}

/* Rotation turning +Z toward b - a; returns the distance (the matrix is left alone when it is ~0). */
f32 fn_1_1945C(Mtx out, Vec *a, Vec *b)
{
    Vec d;
    f32 len;
    Quaternion q;

    PSVECSubtract(b, a, &d);
    len = PSVECMag(&d);
    if (len < 0.00001f) {
        return len;
    }
    if (fn_1_19424(d.z / len, -1.0f, 0.00001f)) {
        q.x = 0.0f;
        q.y = 1.0f;
        q.z = 0.0f;
        q.w = 0.0f;
    } else {
        fn_1_27C94(&q, &lbl_1_rodata_990, &d);
    }
    PSMTXQuat(out, &q);
    return len;
}

/* Shortest-arc rotation turning direction from onto direction to. */
void fn_1_27C94(Quaternion *out, Vec *from, Vec *to)
{
    Vec a;
    Vec b;
    Vec axis;
    f32 dot;
    double s;
    double inv;

    PSVECNormalize(from, &a);
    PSVECNormalize(to, &b);
    dot = PSVECDotProduct(&a, &b);
    s = sqrt(2.0 + 2.0 * dot);
    out->w = s * 0.5;
    inv = 1.0 / s;
    PSVECCrossProduct(&a, &b, &axis);
    out->x = axis.x * inv;
    out->y = axis.y * inv;
    out->z = axis.z * inv;
}

/* Draws one cylinder (8 sides, display list key 2) from a to b. */
void fn_1_195B4(M730DEBUG *d, M730DBGCYL *c)
{
    Vec *a = (Vec *)d->points.data + c->a;
    Vec *b = (Vec *)d->points.data + c->b;
    Mtx rot;
    Mtx m;
    f32 len;
    GXColor col;

    len = fn_1_1945C(rot, a, b);
    if (len < 0.00001f) {
        return;
    }
    PSMTXTrans(m, 0.0f, 0.0f, 1.0f);
    PSMTXScaleApply(m, m, c->radius, c->radius, 0.5f * len);
    PSMTXConcat(rot, m, m);
    PSMTXTransApply(m, m, a->x, a->y, a->z);
    PSMTXConcat(d->base, m, m);
    col = ((GXColor *)d->colors.data)[c->color];
    GXSetChanMatColor(GX_COLOR0A0, col);
    GXLoadPosMtxImm(m, GX_PNMTX0);
    if (fn_1_25D4C(d->dl, 2)) {
        GXDrawCylinder(8);
        fn_1_25E78(d->dl);
    }
}

/* vector<GXColor>::insert(pos, n, value). */
void fn_1_1AB94(M730SVEC *v, u32 *pos, u32 n, u32 *val)
{
    u32 *end;
    u32 *old;
    u32 *nbuf;
    u32 *p;
    u32 *q;
    s32 after;
    u32 cap;
    u32 newCount;
    u32 k;
    u32 maxn;

    if (n == 0) {
        return;
    }
    maxn = 0x3FFFFFFF;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], "vector::insert length error\n");
        fn_800F6464();
    }
    if (v->count + n <= (u32)v->unk0) {
        end = (u32 *)v->data + v->count;
        after = end - pos;
        if (n > (u32)after) {
            p = end;
            k = n;
            while (k > (u32)after) {
                *p = *val;
                p++;
                k--;
                v->count++;
            }
            for (q = pos; q < end; q++) {
                *p = *q;
                p++;
                v->count++;
            }
            for (p = pos, k = after; k != 0; k--) {
                *p = *val;
                p++;
            }
        } else {
            p = end;
            for (q = end - n; q < end; q++) {
                *p = *q;
                p++;
                v->count++;
            }
            if (end - (after - n) <= val && val < end) {
                val += n;
            }
            p = end;
            q = pos + (after - n);
            while (q > pos) {
                --q;
                --p;
                *p = *q;
            }
            for (p = pos, k = n; k != 0; k--) {
                *p = *val;
                p++;
            }
        }
    } else {
        M730SVEC tmp;

        old = v->data;
        newCount = v->count + n;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = 0;
        cap = (v->unk0 != 0) ? (u32)v->unk0 : 1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        nbuf = fn_1_13F6C(cap * sizeof(u32));
        if (nbuf == 0) {
            fprintf(&__files[2], "Memory allocation failure");
            fn_800F6464();
        }
        tmp.data = nbuf;
        tmp.unk0 = cap;
        p = nbuf;
        for (q = old; q < pos; q++) {
            *p = *q;
            p++;
            tmp.count++;
        }
        for (k = n; k != 0; k--) {
            *p = *val;
            p++;
            tmp.count++;
        }
        for (q = pos; q < old + v->count; q++) {
            *p = *q;
            p++;
            tmp.count++;
        }
        {
            s32 t0 = tmp.unk0;
            void *t1 = tmp.data;
            s32 t2 = tmp.count;

            tmp.unk0 = v->unk0;
            tmp.data = v->data;
            tmp.count = v->count;
            v->unk0 = t0;
            v->data = t1;
            v->count = t2;
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            fn_1_1406C(tmp.data);
        }
    }
}

#pragma dont_inline on
/* vector<u32>::reserve(n). */
void fn_1_1B1B8(M730SVEC *v, u32 n)
{
    M730SVEC tmp;
    u32 *nbuf;
    u32 *src;
    u32 *dst;

    if (n > (u32)v->unk0) {
        if (n > 0x3FFFFFFF) {
            fprintf(&__files[2], lbl_1_data_153F);
            fn_800F6464();
        }
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = 0;
        nbuf = fn_1_13F6C(n * sizeof(u32));
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_1525);
            fn_800F6464();
        }
        tmp.data = nbuf;
        tmp.unk0 = n;
        dst = tmp.data;
        for (src = v->data; src < (u32 *)v->data + v->count; src++) {
            *dst = *src;
            dst++;
            tmp.count++;
        }
        {
            s32 t0 = tmp.unk0;
            void *t1 = tmp.data;
            s32 t2 = tmp.count;

            tmp.unk0 = v->unk0;
            tmp.data = v->data;
            tmp.count = v->count;
            v->unk0 = t0;
            v->data = t1;
            v->count = t2;
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            fn_1_1406C(tmp.data);
        }
    }
}

#pragma dont_inline off
static M730SVEC *M730_SVecInit0(M730SVEC *v)
{
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
    return v;
}

static void M730_SVecInit(M730SVEC *v)
{
    M730SVEC *self = v;

    M730_SVecInit0(self);
}

/* Debug draw object constructor: model with hook, six empty vectors, display list cache, reserves 0x80 points/colors. */
M730DEBUG *fn_1_18BBC(M730DEBUG *d, void *hook)
{
    M730DLCACHE *dl;

    fn_1_281EC((M730MODELREC *)&d->model, hook);
    M730_SVecInit(&d->points);
    M730_SVecInit(&d->colors);
    M730_SVecInit(&d->lines);
    M730_SVecInit(&d->tris);
    M730_SVecInit(&d->spheres);
    M730_SVecInit(&d->cylinders);
    dl = fn_1_13F6C(sizeof(M730DLCACHE));
    if (dl != 0) {
        dl = fn_1_25B70(dl, 0x3000);
    }
    d->dl = dl;
    fn_1_16B60((M730VEC *)&d->points, 0x80);
    fn_1_1B1B8(&d->colors, 0x80);
    fn_1_28948((M730MODELREC *)&d->model, 7);
    return d;
}

/* Debug draw holder constructor: registers itself in bss_1D4 and creates the debug draw object. */
M730DEBUG **fn_1_1A288(M730DEBUG **h)
{
    M730DEBUG *d;

    lbl_1_bss_34 = h;
    d = fn_1_13F6C(sizeof(M730DEBUG));
    if (d != 0) {
        d = fn_1_18BBC(d, fn_1_19958);
    }
    *h = d;
    return h;
}

#pragma dont_inline on
void fn_1_1CC14(M730VEC *v)
{
    M730MOTENT *it;
    M730MOTENT *dd;
    M730MOTENT *begin;
    M730MOTENT **pd;

    pd = (M730MOTENT **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        --it;
        dd = M730_MotDtor(it);
    }
    v->count = 0;
}
#pragma dont_inline off

void fn_1_2ABB8(M730VEC *v)
{
    M730MOTENT *it;
    M730MOTENT *dd;
    M730MOTENT *begin;
    M730MOTENT **pd;

    pd = (M730MOTENT **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        --it;
        dd = M730_MotDtor(it);
    }
    v->count = 0;
}

#pragma dont_inline on
/* Look holder ctor: flags 0/0/1 and the default look. */


/* Look holder ctor: flags 0/0/1 and the default look. */
void *fn_1_1D11C(void *p)
{
#define P ((M730LOOKEX *)p)
    P->f0 = 0;
    P->f1 = 0;
    P->f2 = 1;
    fn_1_154D0(p);
    return p;
#undef P
}

/* Look copy. */
void fn_1_1D184(M730LOOK *dst, M730LOOK *src)
{
    M730LOOK *self = dst;

    self->pos = src->pos;
    self->up = src->up;
    self->target = src->target;
}

/* World/event class ctor: base, two temporaries, registers itself in bss_80, clears +0x20/+0x24. */
void *fn_1_1D1E4(u8 *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M730VEC vec;
    u8 *self = p;
    M730VEC *v1;
    M730VEC *v2;

    fn_1_1F300(self, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_22218((struct M730Vec_s *)(p + 0x10), &t2, &vec);
    fn_1_21794(&vec, 0);
    lbl_1_bss_138 = p;
    *(s32 *)(p + 0x20) = 0;
    *(f32 *)(p + 0x24) = lbl_1_rodata_A28;
    return p;
}

/* bss_B4: half extent of the tile grid, bss_B8: tile size */
extern u32 lbl_1_rodata_480[16];

/* Tile object constructor (0x18 bytes): model 0x6C0002 + index, placed on a 4x4 grid; x0/x1 at +4/+8, z0/z1 at +0xC/+0x10. */
void *fn_1_7124(u8 *thisP, s32 i)
{
    f64 cx;
    f64 cz;
    Vec pos;

    fn_1_28108((M730MODELREC *)thisP, lbl_1_rodata_480[i]);
    M730_AT(f32, thisP, 4) = -lbl_1_bss_B4 + (f32)(i % 4) * lbl_1_bss_B8;
    M730_AT(f32, thisP, 8) = M730_AT(f32, thisP, 4) + lbl_1_bss_B8;
    M730_AT(f32, thisP, 0xC) = -lbl_1_bss_B4 + (f32)(i / 4) * lbl_1_bss_B8;
    M730_AT(f32, thisP, 0x10) = M730_AT(f32, thisP, 0xC) + lbl_1_bss_B8;
    M730_BITS(thisP, 0x14)->b7 = 0;
    M730_BITS(thisP, 0x14)->b6 = 0;
    fn_1_28948((M730MODELREC *)thisP, 2);
    fn_1_29134((M730MODELREC *)thisP);
    fn_1_285B4(thisP, 0x40000004);
    fn_1_285B4(thisP, 0x40000002);
    fn_1_29710((M730MODELREC *)thisP, 1.0f, 1);
    fn_1_29468((M730MODELREC *)thisP, fn_1_29674((M730MODELREC *)thisP));
    cz = (M730_AT(f32, thisP, 0xC) + M730_AT(f32, thisP, 0x10)) * 0.5f;
    cx = (M730_AT(f32, thisP, 4) + M730_AT(f32, thisP, 8)) * 0.5f;
    pos.x = cx;
    pos.y = 0.0f;
    pos.z = cz;
    fn_1_286D4((M730MODELREC *)thisP, &pos);
    return thisP;
}


#pragma dont_inline on
void *fn_1_735C(void *p, s16 del)
{
    if (((void *)p) != 0) {
        if (((void *)p) != 0) {
            if (((void *)p) != 0) {
                fn_1_2856C(((void *)p), -1);
            }
        }
        if (del > 0) {
            fn_1_1406C(((void *)p));
        }
    }
    return ((void *)p);
}
#pragma dont_inline off

void *fn_1_1D29C(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_21794(p, 0);
            }
        }
        if (del > 0) {
            fn_1_1406C(p);
        }
    }
    return p;
}

#pragma dont_inline on
/* World/event class dtor. */
u8 *fn_1_1D440(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_138 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_21794((M730VEC *)(p + 0x10), 0);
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

                    fn_1_1E9CC((struct M730EvMap_s *)p, (struct M730EvNode_s *)*q1);
                }
            }
        }
        if (del > 0) {
            fn_1_1406C(p);
        }
    }
    return p;
}

#pragma dont_inline off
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

static u8 FnLessR(u8 *self, M730FUNCTOR **a, M730FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}

#pragma dont_inline on
/* Tree iterator ++ (works for both node types). */
void fn_1_1E914(void *itp)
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
        u32 *pq;
        FNNODE *g;
        FNNODE *h;

        goto test;
    body: {
            u32 *pp = &(*IT)->parent;
            FNNODE *a = (FNNODE *)(*pp & ~1);
            FNNODE *b = a;

            *IT = b;
        }
    test:
        pq = &(*IT)->parent;
        g = (FNNODE *)(*pq & ~1);
        h = g;
        if (*IT != h->left) {
            goto body;
        }
        {
            u32 *pp = &(*IT)->parent;
            FNNODE *e = (FNNODE *)(*pp & ~1);
            FNNODE *f = e;

            *IT = f;
        }
    }
}

/* Remove a functor from a listener set; true if it was there. */
u8 fn_1_1E76C(FNSET *s, M730FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_1FA20(&tmp, s, key);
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

        fn_1_20520(s, px);
    }
    return 1;
}

/* map<s32, set>::value_type dtor (two identical copies). */
EVPAIR *fn_1_1D6B8(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_1F340(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            fn_1_1406C(p);
        }
    }
    return p;
}

/* map<s32, set>::value_type dtor (two identical copies). */
EVPAIR *fn_1_1D74C(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_1F340(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            fn_1_1406C(p);
        }
    }
    return p;
}

/* Remove a listener functor from every key's set. */
void fn_1_1D7E0(EVMAP *m, M730FUNCTOR *f)
{
    EVNODE *it;
    EVNODE *volatile end;
    EVNODE *volatile b;
    EVNODE *volatile e1;
    EVNODE **bp;
    EVNODE *b0;
    EVNODE *e0;
    EVNODE *e2;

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
        FNSET *s = &pr->set;

        fn_1_1E76C(s, &f);
        fn_1_1E914(&it);
    }
}

/* Hub holder ctor: registers itself in bss_4 and news the event hub (bss_80). */
void *fn_1_1D870(void *self)
{
    M730EVHUB *hub;

    lbl_1_bss_20 = self;
    hub = fn_1_13F6C(sizeof(M730EVHUB));
    if (hub != 0) {
        M730EVHUB *h = hub;
        M730VEC vec;
        u8 t2;
        u8 t1;
        u8 t0;
        M730EVHUB *h3;
        M730EVHUB *h2;
        M730VEC *v;
        M730VEC *v2;

        h2 = h;
        fn_1_1F300((SPRCACHE *)h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_22218((M730VEC *)&h->queue, &t2, &vec);
        fn_1_21794(&vec, 0);
        lbl_1_bss_138 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_A28;
        h3 = h;
        hub = h3;
    }
    return self;
}

/* Hub holder dtor. */
void * fn_1_1D944(void *self, s16 del)
{
    if (self != 0) {
        M730EVHUB *tmp = lbl_1_bss_138;
        M730EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_138 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_21794(&hub->queue, 0);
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

                        fn_1_1E9CC((struct M730EvMap_s *)hub, *q1);
                    }
                }
            }
            fn_1_1406C(hub);
        }
        if (self != 0) {
            lbl_1_bss_20 = NULL;
        }
        if (del > 0) {
            fn_1_1406C(self);
        }
    }
    return self;
}

/* Per-frame: advance the hub clock and fire every queued event that is due. */
void fn_1_1DA48(void)
{
    M730EVHUB *tmp = lbl_1_bss_138;
    M730EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M730VEC *q;

        t = fn_1_21574((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M730QENT *e1 = (M730QENT *)*dp;
            M730QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_1DB18(hub, (M730EVMSG *)e);
            fn_1_22100(q);
        }
    }
}

/* Calls the functor's vfunc 3. */
s32 fn_1_1DCE0(M730FUNCTOR *f, void *arg)
{
    ((void (*)(M730FUNCTOR *, void *))(*(void ***)f)[3])(f, arg);
    return 0;
}

void fn_1_1DB18(M730EVHUB *hub, M730EVMSG *msg)
{
    EV_FIRE(hub, msg)
}

/* Post an event: delayed when delay > 0, else fired immediately. */
void fn_1_1DD20(M730EVMSG *msg, f32 delay)
{
    M730EVHUB *volatile hubt = lbl_1_bss_138;
    M730EVHUB *hub = hubt;

    if (hub != 0) {
        if (delay > lbl_1_rodata_A28) {
            f32 t = hub->time + delay;
            M730QENT ent;
            M730QENT *volatile qp;

            ent.msg = *msg;
            ent.time = t;
            qp = &ent;
            fn_1_22184(&hub->queue, qp);
        } else {
            EV_FIRE(hub, msg)
        }
    }
}

void *fn_1_1924(void *p, void *owner)
{
    *(void **)p = &lbl_1_data_22C;
    *((void **)p + 1) = owner;
    *(void **)p = &lbl_1_data_218;
    return p;
}

/* Links a focus node at the head of the list (bss_130). */
void fn_1_17570(M730FOCUS *p)
{
    p->next = lbl_1_bss_130;
    lbl_1_bss_130 = p;
}

void fn_1_1DF9C(void *p)
{
    *(void **)p = &lbl_1_data_36C;
    *(void **)p = &lbl_1_data_1598;
}

/* Listener base dtor: unregister from every key. */
void *fn_1_1DFB8(void *p, s16 del)
{
#define self ((M730FUNCTOR *)p)
    if (self != 0) {
        M730EVHUB *tmp;
        M730EVHUB *hub;

        self->vtbl = &lbl_1_data_1598;
        tmp = lbl_1_bss_138;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile e1;
            EVNODE *volatile b;
            EVNODE *volatile end;
            EVNODE *it;
            M730FUNCTOR *fp;
            EVNODE **bp;
            EVNODE *b0;
            EVNODE *e0;
            EVNODE *e2;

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
                EVPAIR *pr = &it->pair;
                FNSET *s = &pr->set;

                fn_1_1E76C(s, &fp);
                fn_1_1E914(&it);
            }
        }
        if (self != 0) {
            self->vtbl = &lbl_1_data_36C;
        }
        if (del > 0) {
            fn_1_1406C(self);
        }
    }
    return p;
#undef self
}

/* Register functor f for event key on the hub. */
void fn_1_1E0A4(void *f, s32 key)
{
    M730EVHUB *hub;
    M730EVHUB *tmp = lbl_1_bss_138;

    hub = tmp;
    fn_1_1D50C(&hub->map, key, f);
}

void fn_1_1E0F8(s32 a, s32 b, s32 *c, f32 delay)
{
    M730EVMSG msg = { 0, 0, 0 };
    M730EVHUB *volatile hubt;
    M730EVHUB *hub;

    msg.key = a;
    msg.b = b;
    msg.c = c;
    hubt = lbl_1_bss_138;
    hub = hubt;
    if (hub != 0) {
        if (delay > lbl_1_rodata_A28) {
            f32 t = hub->time + delay;
            M730QENT ent;
            M730QENT *volatile qp;

            ent.msg = msg;
            ent.time = t;
            qp = &ent;
            fn_1_22184(&hub->queue, qp);
        } else {
            M730EVMSG *mp = &msg;

            EV_FIRE(hub, mp)
        }
    }
}

void fn_1_1E3BC(s32 a, s32 b, f32 delay)
{
    M730EVMSG msg = { 0, 0, 0 };
    M730EVHUB *volatile hubt;
    M730EVHUB *hub;

    msg.key = a;
    msg.b = b;
    hubt = lbl_1_bss_138;
    hub = hubt;
    if (hub != 0) {
        if (delay > lbl_1_rodata_A28) {
            f32 t = hub->time + delay;
            M730QENT ent;
            M730QENT *volatile qp;

            ent.msg = msg;
            ent.time = t;
            qp = &ent;
            fn_1_22184(&hub->queue, qp);
        } else {
            M730EVMSG *mp = &msg;

            EV_FIRE(hub, mp)
        }
    }
}

/* Add functor f to the set for key, creating the set first when the key is new. */
void fn_1_1D50C(EVMAP *m, s32 key, M730FUNCTOR *f)
{
    EVNODE *it;
    EVNODE *tmp;
    EVNODE *end;
    EVNODE *e1;

    fn_1_1E808(&tmp, m, &key);
    it = tmp;
    e1 = (EVNODE *)&m->root;
    end = e1;
    if (it == end) {
        u8 cb;
        u8 ca;
        FNSET s;
        EVPAIR p;
        EVPAIR q;
        EVINS res;

        fn_1_1F9E0(&s, &ca, &cb);
        fn_1_2143C(&p, key, &s);
        q.key = p.key;
        fn_1_1F8DC(&q.set, &p.set);
        fn_1_1F1AC(&res, m, &q);
        it = res.it;
        {
            FNNODE **rp = &q.set.root;

            if (*rp != 0) {
                FNNODE **rq = &q.set.root;

                fn_1_1F340(&q.set, *rq);
            }
        }
        {
            FNNODE **rp = &p.set.root;

            if (*rp != 0) {
                FNNODE **rq = &p.set.root;

                fn_1_1F340(&p.set, *rq);
            }
        }
        {
            FNNODE **rp = &s.root;

            if (*rp != 0) {
                FNNODE **rq = &s.root;

                fn_1_1F340(&s, *rq);
            }
        }
    }
    {
        EVPAIR *pr = &it->pair;
        FNSET *vs = &pr->set;
        FNINS r;
        FNINS r2;

        fn_1_1F7A0(&r, vs, &f);
        r2 = r;
    }
}

void fn_1_1E9CC(void *m_, void *n_)
{
    EVMAP * m = m_;
    EVNODE * n = n_;
    if (n->left != 0) {
        EVNODE *a = n->left;
        EV_ERASE1(a)
    }
    if (n->right != 0) {
        EVNODE *a = n->right;
        EV_ERASE1(a)
    }
    if (&n->pair != 0) {
        if (&n->pair.set != 0) {
            if (&n->pair.set != 0) {
                FNSET *s = &n->pair.set;
                FNNODE **rp = &s->root;

                if (*rp != 0) {
                    FNNODE **rr = (FNNODE **)fn_1_21594(&s->root);
                    FNNODE *root = *rr;

                    FN_ERASE1(root)
                }
            }
        }
    }
    fn_1_1406C(n);
}

#pragma dont_inline off
EVINS *fn_1_1F1AC(EVINS *out, EVMAP *m, EVPAIR *pair)
{
    EVNODE *pred = NULL;
    EVNODE *parent = (EVNODE *)EvRoot(m);
    EVNODE **cr = EvRoot(m);
    EVNODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;

    while (cur != 0) {
        parent = cur;
        if (EvLessR(&m->cmp, &pair->key, &cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || EvLessR(&m->cmp, &pred->pair.key, &pair->key) != 0) {
        EVNODE *nn = fn_1_1FB08(m, parent, left, upd, pair);

        out->it = nn;
        out->ok = lbl_1_data_15AA;
        return out;
    }
    out->it = pred;
    out->ok = lbl_1_data_15AB;
    return out;
}

void * fn_1_24CB8(void *out_, void *m_, void *pair_)
{
    EVINS * out = out_;
    EVMAP * m = m_;
    EVPAIR * pair = pair_;
    EVNODE *pred = NULL;
    EVNODE *parent = (EVNODE *)EvRoot(m);
    EVNODE **cr = EvRoot(m);
    EVNODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;

    while (cur != 0) {
        parent = cur;
        if (EvLessR(&m->cmp, &pair->key, &cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || EvLessR(&m->cmp, &pred->pair.key, &pair->key) != 0) {
        EVNODE *nn = fn_1_2544C(m, parent, left, upd, pair);

        out->it = nn;
        out->ok = lbl_1_data_167E;
        return out;
    }
    out->it = pred;
    out->ok = lbl_1_data_167F;
    return out;
}

void * fn_1_252B8(void *out_, void *m_, void *pair_)
{
    EVINS * out = out_;
    EVMAP * m = m_;
    EVPAIR * pair = pair_;
    EVNODE *pred = NULL;
    EVNODE *parent = (EVNODE *)EvRoot(m);
    EVNODE **cr = EvRoot(m);
    EVNODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;

    while (cur != 0) {
        parent = cur;
        if (EvLessR(&m->cmp, &pair->key, &cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || EvLessR(&m->cmp, &pred->pair.key, &pair->key) != 0) {
        EVNODE *nn = fn_1_255B4(m, parent, left, upd, pair);

        out->it = nn;
        out->ok = lbl_1_data_167C;
        return out;
    }
    out->it = pred;
    out->ok = lbl_1_data_167D;
    return out;
}

FNINS *fn_1_1F7A0(FNINS *out, FNSET *s, M730FUNCTOR **key)
{
    FNNODE *pred = NULL;
    FNNODE *parent = (FNNODE *)FnRoot(s);
    FNNODE **cr = FnRoot(s);
    FNNODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;

    while (cur != 0) {
        parent = cur;
        if (FnLessR((u8 *)&s->begin, key, &cur->key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || FnLessR((u8 *)&s->begin, &pred->key, key) != 0) {
        FNNODE *nn = fn_1_1FC48(s, parent, left, upd, key);

        out->it = nn;
        out->ok = lbl_1_data_15A8;
        return out;
    }
    out->it = pred;
    out->ok = lbl_1_data_15A9;
    return out;
}

#pragma dont_inline on
FNSET *fn_1_1F8DC(FNSET *dst, FNSET *src)
{
    dst->size = src->size;
    dst->root = src->root;
    dst->begin = src->begin;
    if (src->root != 0) {
        FNNODE **rp = &dst->root;
        FNNODE *copy;

        copy = fn_1_1FD94(dst, src->root);
        *rp = copy;
        {
            FNNODE **pp = &dst->root;
            u32 *par = &(*pp)->parent;

            *par = (u32)&dst->root | (*par & 1);
        }
        {
            FNNODE *x = dst->root;

            while (x->left != 0) {
                x = x->left;
            }
            dst->begin = x;
        }
    } else {
        dst->begin = (FNNODE *)&dst->root;
    }
    return dst;
}

void fn_1_1F9E0(FNSET *s, u8 *a, u8 *b)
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
FNNODE **fn_1_1FA20(FNNODE **out, FNSET *s, M730FUNCTOR **key)
{
    FNNODE **cr = FnRoot(s);
    FNNODE *cur = *cr;
    FNNODE *best = (FNNODE *)FnRoot(s);

    while (cur != 0) {
        if (FnLessR((u8 *)&s->begin, &cur->key, key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    if (best == (FNNODE *)&s->root || FnLessR((u8 *)&s->begin, key, &best->key) != 0) {
        *out = (FNNODE *)&s->root;
    } else {
        *out = best;
    }
    return out;
}

#pragma dont_inline on
EVNODE *fn_1_1FB08(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair)
{
    EVNODE *nn;
    EVNODE *nn2;
    s32 maxn = -1;

    if ((u32)m->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_15DB);
        fn_800F6464();
    }
    nn = fn_1_13F6C(0x1C);
    if (nn == 0) {
        fprintf(&__files[2], lbl_1_data_15C1);
        fn_800F6464();
    }
    nn2 = nn;
    fn_1_21620(m, &nn2->pair, pair);
    nn2->right = NULL;
    nn2->left = NULL;
    nn2->parent = (u32)parent | (nn2->parent & 1);
    if (left != 0) {
        parent->left = nn2;
    } else {
        parent->right = nn2;
    }
    {
        s32 *sp = &m->size;

        (*sp)++;
    }
    {
        EVNODE **rp = &m->root;

        fn_1_13674((SPRNODE *)nn2, (SPRNODE *)*rp);
    }
    if (upd != 0) {
        EVNODE **bp = &m->begin;

        *bp = nn2;
    }
    return nn2;
}

FNNODE *fn_1_1FC48(FNSET *s, FNNODE *parent, u8 left, u8 upd, M730FUNCTOR **key)
{
    FNNODE *nn;
    FNNODE *nn2;
    s32 maxn = -1;

    if ((u32)s->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_15DB);
        fn_800F6464();
    }
    nn = fn_1_13F6C(0x10);
    if (nn == 0) {
        fprintf(&__files[2], lbl_1_data_15C1);
        fn_800F6464();
    }
    nn2 = nn;
    {
        M730FUNCTOR **dst = &nn2->key;

        if (dst != 0) {
            *dst = *key;
        }
    }
    nn2->right = NULL;
    nn2->left = NULL;
    nn2->parent = (u32)parent | (nn2->parent & 1);
    if (left != 0) {
        parent->left = nn2;
    } else {
        parent->right = nn2;
    }
    {
        u32 *sp = &s->size;

        (*sp)++;
    }
    {
        FNNODE **rp = &s->root;

        fn_1_13674((SPRNODE *)nn2, (SPRNODE *)*rp);
    }
    if (upd != 0) {
        FNNODE **bp = &s->begin;

        *bp = nn2;
    }
    return nn2;
}

FNNODE *fn_1_1FD94(FNSET *dst, FNNODE *src)
{
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M730FUNCTOR **volatile vb0;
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
    M730FUNCTOR **volatile v80;
    M730FUNCTOR **volatile v7c;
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
    M730FUNCTOR **volatile v50;
    M730FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M730FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M730FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M730FUNCTOR **volatile v10;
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
    vbc = fn_1_13F6C(0x10);
    if (vbc == 0) {
        fprintf(&__files[2], lbl_1_data_15C1);
fn_800F6464();
    }
    vc0 = vbc;
    top = vc0;
    top->left = top->right = 0;
    if (src->left != 0) {
        s2a = src->left;
        v40 = &dst->root;
        va4 = v40;
        v9c = fn_1_13F6C(0x10);
        if (v9c == 0) {
            fn_1_227C4(lbl_1_data_15C1);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_21730(fn_1_1F194(dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_1FD94(dst, ls1->left);
                fn_1_2050C(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_1FD94(dst, ls1->right);
                fn_1_2050C(&c3a->right->parent, (u32)c3a);
            }
            fn_1_216FC(fn_1_1F19C(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_204B0(c3a, fn_1_204DC(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_21730(fn_1_1F194(dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_1FD94(dst, ls2->left);
                fn_1_2050C(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_1FD94(dst, ls2->right);
                fn_1_2050C(&c3b->right->parent, (u32)c3b);
            }
            fn_1_216FC(fn_1_1F19C(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_204B0(c3b, fn_1_204DC(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_1F19C(dst);
        if ((v80 = fn_1_227BC(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M730FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_204DC(s2a);
        v2c = v78 = p2a;
        fn_1_20484(&v78->parent, v0b != 0);
        vac = p2a;
        top->left = vac;
        vb8 = &top->left->parent;
        *vb8 = (u32)top | (*vb8 & 1);
    }
    if (src->right != 0) {
        s2b = src->right;
        v28 = &dst->root;
        v74 = v28;
        v6c = fn_1_13F6C(0x10);
        if (v6c == 0) {
            fn_1_227C4(lbl_1_data_15C1);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_21730(fn_1_1F194(dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_1FD94(dst, ls3->left);
                fn_1_2050C(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_1FD94(dst, ls3->right);
                fn_1_2050C(&c3c->right->parent, (u32)c3c);
            }
            fn_1_216FC(fn_1_1F19C(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_204B0(c3c, fn_1_204DC(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_21730(fn_1_1F194(dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_1FD94(dst, ls4->left);
                fn_1_2050C(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_1FD94(dst, ls4->right);
                fn_1_2050C(&c3d->right->parent, (u32)c3d);
            }
            fn_1_216FC(fn_1_1F19C(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_204B0(c3d, fn_1_204DC(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_1F19C(dst);
        if ((v50 = fn_1_227BC(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M730FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_204DC(s2b);
        v14 = v48 = p2b;
        fn_1_20484(&v48->parent, v0a != 0);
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

void fn_1_20484(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}

void fn_1_204B0(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}

u8 fn_1_204DC(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}

void fn_1_2050C(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}

void fn_1_20520(FNSET *s, FNNODE **it)
{
    FNNODE *node = *it;
    FNNODE **pb = &s->begin;
    FNNODE *volatile bg = *pb;

    if (*it == bg) {
        FNNODE **pbeg = &s->begin;

        if ((*it)->right != 0) {
            FNNODE *x = (*it)->right;
            FNNODE *y;

            while (x->left != 0) {
                x = x->left;
            }
            y = x;
            *it = y;
        } else {
            u32 *pq;
            FNNODE *g;
            FNNODE *vg;

            pq = &(*it)->parent;
            vg = (FNNODE *)(*pq & ~1);
            g = vg;
            while (*it != g->left) {
                u32 *pp = &(*it)->parent;
                FNNODE *a = (FNNODE *)(*pp & ~1);
                FNNODE *b = a;

                *it = b;
                pq = &(*it)->parent;
                vg = (FNNODE *)(*pq & ~1);
                g = vg;
            }
            {
                u32 *pp = &(*it)->parent;
                FNNODE *e = (FNNODE *)(*pp & ~1);
                FNNODE *f = e;

                *it = f;
            }
        }
        {
            FNNODE **src = it;

            *pb = *src;
        }
    }
    {
        FNNODE **rp = &s->root;

        fn_1_2065C((FNNODE *)node, (FNNODE *)*rp);
    }
    fn_1_1406C(node);
    {
        u32 *sp = &s->size;

        (*sp)--;
    }
}

void fn_1_2065C(FNNODE *z, FNNODE *root)
{
    FNNODE *y = z;
    FNNODE *x;
    FNNODE *xp;
    FNNODE *w;
    u8 left;
    u8 black;

    if (z->left != 0 && z->right != 0) {
        y = z->right;
        while (y->left != 0) {
            y = y->left;
        }
    }
    if (y->left != 0) {
        x = y->left;
    } else {
        x = y->right;
    }
    xp = RB_PAR(y);
    if (x != 0) {
        RB_SETPAR(x, xp);
    }
    if (y == RB_PAR(y)->left) {
        RB_PAR(y)->left = x;
        left = 1;
    } else {
        RB_PAR(y)->right = x;
        left = 0;
    }
    black = !RB_RED(y);
    if (y != z) {
        RB_SETPAR(y, RB_PAR(z));
        if (z == RB_PAR(z)->left) {
            RB_PAR(z)->left = y;
        } else {
            RB_PAR(z)->right = y;
        }
        y->left = z->left;
        if (y->left != 0) {
            RB_SETPAR(y->left, y);
        } else {
            xp = y;
        }
        y->right = z->right;
        if (y->right != 0) {
            RB_SETPAR(y->right, y);
        } else {
            xp = y;
        }
        if (RB_RED(z)) {
            RB_SETRED(y);
        } else {
            RB_SETBLK(y);
        }
        if (root == z) {
            root = y;
        }
    } else if (x == 0 && z == root) {
        black = 0;
    }
    if (!black) {
        return;
    }
    while (x != root && (x == 0 || !RB_RED(x))) {
        if (left) {
            w = xp->right;
            if (RB_RED(w)) {
                RB_SETBLK(w);
                RB_SETRED(xp);
                RB_ROTL(xp, w)
                if (root == xp) {
                    root = w;
                }
                w = xp->right;
            }
            if ((w->left == 0 || !RB_RED(w->left)) && (w->right == 0 || !RB_RED(w->right))) {
                RB_SETRED(w);
                x = xp;
                xp = RB_PAR(xp);
                left = (x == xp->left);
            } else {
                if (w->right == 0 || !RB_RED(w->right)) {
                    FNNODE *wl = w->left;

                    RB_SETBLK(wl);
                    RB_SETRED(w);
                    RB_ROTR(w, wl)
                    if (root == w) {
                        root = wl;
                    }
                    w = xp->right;
                }
                if (RB_RED(xp)) {
                    RB_SETRED(w);
                } else {
                    RB_SETBLK(w);
                }
                RB_SETBLK(xp);
                if (w->right != 0) {
                    RB_SETBLK(w->right);
                }
                RB_ROTL(xp, w)
                if (root == xp) {
                    root = w;
                }
                x = root;
                break;
            }
        } else {
            w = xp->left;
            if (RB_RED(w)) {
                RB_SETBLK(w);
                RB_SETRED(xp);
                RB_ROTR(xp, w)
                if (root == xp) {
                    root = w;
                }
                w = xp->left;
            }
            if ((w->right == 0 || !RB_RED(w->right)) && (w->left == 0 || !RB_RED(w->left))) {
                RB_SETRED(w);
                x = xp;
                xp = RB_PAR(xp);
                left = (x == xp->left);
            } else {
                if (w->left == 0 || !RB_RED(w->left)) {
                    FNNODE *wr = w->right;

                    RB_SETBLK(wr);
                    RB_SETRED(w);
                    RB_ROTL(w, wr)
                    if (root == w) {
                        root = wr;
                    }
                    w = xp->left;
                }
                if (RB_RED(xp)) {
                    RB_SETRED(w);
                } else {
                    RB_SETBLK(w);
                }
                RB_SETBLK(xp);
                if (w->left != 0) {
                    RB_SETBLK(w->left);
                }
                RB_ROTR(xp, w)
                if (root == xp) {
                    root = w;
                }
                x = root;
                break;
            }
        }
    }
    if (x != 0) {
        RB_SETBLK(x);
    }
}

EVPAIR *fn_1_2143C(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_1F8DC(dst, set);
    return self;
}


void fn_1_22A3C(M730BCAST *b, s32 *ev)
{
    BCMAP *m = b->tree;
    BCMAP *mp = m;
    BCNODE *it;
    BCNODE *end;
    BCNODE *lo;
    BCNODE *hi;

    fn_1_22CB0(&lo, mp, ev + 1);
    it = lo;
    fn_1_22D48(&hi, mp, ev + 1);
    end = hi;
    while (it != end) {
        BCPAIR *pr = &it->pair;
        M730FUNCTOR *f = pr->f;

        ((M730FVTBL *)f->vtbl)->call(f, ev);
        fn_1_1E914(&it);
    }
}

/* Functor base dtor: restores the base vtable. */
void *fn_1_18BC(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_D4;
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

/* Functor base dtor: restores the base vtable. */
void *fn_1_3070(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_22C;
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

/* PORT: rodata constants differ from fn_1_3260: [['lbl_1_rodata_280', 'lbl_1_rodata_248'], ['lbl_1_rodata_280', 'lbl_1_rodata_248']] */
f64 fn_1_30C8(f64 x)
{
    f64 t = 100.0 * x;

    return (1.0 / 60.0) * t;
}

/* Functor base dtor: restores the base vtable. */
void *fn_1_5CAC(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_36C;
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

/* PORT: rodata constants differ from fn_1_19BD0: [['lbl_1_rodata_3D0', 'lbl_1_rodata_E58'], ['lbl_1_rodata_3D0', 'lbl_1_rodata_E58']] */
f32 fn_1_4968(f32 x)
{
    return lbl_1_rodata_3D0 * x;
}

/* PORT: rodata constants differ from fn_1_19BD0: [['lbl_1_rodata_A50', 'lbl_1_rodata_E58'], ['lbl_1_rodata_A50', 'lbl_1_rodata_E58']] */
f32 fn_1_21574(f32 x)
{
    return lbl_1_rodata_A50 * x;
}


void fn_1_215F4(void *alloc, void *elem)
{
    fn_1_1D6B8(elem, -1);
}

void fn_1_21620(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_21674(p, srcv);
    }
}

EVPAIR *fn_1_21674(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_216C0(&dst->set, &src->set);
    return dst;
}


#pragma dont_inline on
/* Frames to whole seconds. */
/* PORT: rodata constants differ from fn_1_C738: [['lbl_1_rodata_C8', 'lbl_1_rodata_2C8'], ['lbl_1_rodata_C8', 'lbl_1_rodata_2C8']] */
s32 fn_1_1258(s32 frames)
{
    return (1.0 / 60.0) * frames;
}

#pragma dont_inline on


M730FOCUS *fn_1_171C4(M730FOCUS *p, Vec *pos, s32 v)
{
    p->val = v;
    p->flagA = 1;
    p->flagB = 1;
    p->pos.x = pos->x;
    p->pos.y = pos->y;
    p->pos.z = pos->z;
    p->w = ((f32 *)pos)[3];
    fn_1_17570(p);
    return p;
}

M730FOCUS *fn_1_17258(M730FOCUS *p, Vec *pos, s32 v)
{
    p->val = v;
    p->flagA = 1;
    p->flagB = 1;
    p->pos.x = pos->x;
    p->pos.y = pos->y;
    p->pos.z = pos->z;
    fn_1_17570(p);
    p->w = lbl_1_rodata_938;
    return p;
}

#pragma dont_inline off
void fn_1_1735C(f32 *dst, f32 *src)
{
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
}

void fn_1_17380(f32 *dst, f32 *src)
{
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
}

#pragma dont_inline on
FNSET *fn_1_216C0(FNSET *dst, FNSET *src)
{
    fn_1_1F8DC(dst, src);
    return dst;
}

void fn_1_216FC(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}

void *fn_1_21730(void *alloc, u32 n, void *hint)
{
    void *p = fn_1_13F6C(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_15C1);
        fn_800F6464();
    }
    return p;
}

#pragma dont_inline off
static M730QENT *M730_QEntDtor(M730QENT *x)
{
    return x;
}

#pragma dont_inline on
void fn_1_1CE14(M730VEC *vp)
{
#define v ((M730VEC *)vp)
    M730QENT *it;
    M730QENT *begin;
    M730QENT *dd;
    M730QENT **pd;

    pd = (M730QENT **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        --it;
        dd = M730_QEntDtor(it);
    }
    v->count = 0;
#undef v
}
#pragma dont_inline off

#pragma dont_inline on
void fn_1_1D014(M730VEC *vp)
{
#define v ((M730VEC *)vp)
    M730QENT *it;
    M730QENT *begin;
    M730QENT *dd;
    M730QENT **pd;

    pd = (M730QENT **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        --it;
        dd = M730_QEntDtor(it);
    }
    v->count = 0;
#undef v
}
#pragma dont_inline off

void fn_1_21820(M730VEC *vp)
{
#define v ((M730VEC *)vp)
    M730QENT *it;
    M730QENT *begin;
    M730QENT *dd;
    M730QENT **pd;

    pd = (M730QENT **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        --it;
        dd = M730_QEntDtor(it);
    }
    v->count = 0;
#undef v
}

/* greater<>: the entry due earlier is the top. */
static u8 QEntGt(M730QENT *a, M730QENT *b)
{
    u8 r = a->time > b->time;

    return r;
}

/* make_heap. */
void fn_1_22548(M730QENT *first, M730QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M730QENT *pp;
    M730QENT *cr;
    M730QENT *cl;
    s32 child;
    s32 ci;
    M730QENT *cp;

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
                M730QENT tmp;
                u8 c;
                u8 *pc;

                QENT_TMP(tmp, pp)
                QENT_COPY(pp, cp)
                c = *cmp;
                pc = &c;
                fn_1_226D0(first, n, child, &tmp);
            }
            if (parent == 0) {
                break;
            }
            parent--;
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

/* push_heap. */
void fn_1_222FC(M730QENT *first, M730QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M730QENT *pp;
    M730QENT *cp;

    if (n >= 2) {
        n--;
        parent = (n - 1) / 2;
        pp = first + parent;
        cp = first + n;
        if (QEntGt(pp, cp)) {
            M730QENT tmp;

            QENT_TMP(tmp, cp)
            do {
                QENT_COPY(cp, pp)
                cp = pp;
                if (cp == first) {
                    break;
                }
                parent = (parent - 1) / 2;
                pp = first + parent;
            } while (QEntGt(pp, &tmp));
            QENT_COPY(cp, &tmp)
        }
    }
}

/* pop_heap. */
void fn_1_22424(M730QENT *first, M730QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    M730QENT t2;
    M730QENT t1;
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
            fn_1_226D0(first, n, 0, &t2);
        }
    }
}

#pragma dont_inline on
/* priority_queue ctor from a vector: copy the elements, then make_heap. */
M730VEC *fn_1_22218(M730VEC *v, u8 *cmp, M730VEC *src)
{
    M730VEC *self = v;
    M730VEC *self2 = self;
    M730VEC *src2 = src;
    u8 c1;
    u8 *pc1;
    u8 c2;
    u8 *pc2;
    M730QENT *last;
    M730QENT *first;
    M730QENT *mfirst;
    M730QENT *mlast;
    M730QENT **pd;

    self2->unk0 = 0;
    self2->count = 0;
    self2->data = 0;
    pc1 = &c1;
    pd = (M730QENT **)&src->data;
    last = *pd + src->count;
    pd = (M730QENT **)&src->data;
    first = *pd;
    fn_1_2187C(self2, first, last, pc1);
    ((M730PQ *)v)->cmp = *cmp;
    c2 = ((M730PQ *)v)->cmp;
    pc2 = &c2;
    pd = (M730QENT **)&v->data;
    mlast = *pd + v->count;
    pd = (M730QENT **)&v->data;
    mfirst = *pd;
    fn_1_22548(mfirst, mlast, pc2);
    return v;
}

/* pop: pop_heap then drop the last element. */
void fn_1_22100(M730VEC *qv)
{
#define Q ((M730PQ *)qv)
    u8 c = Q->cmp;
    u8 *pc = &c;
    M730QENT **pd = &Q->data;
    M730QENT *last = *pd + Q->count;
    M730QENT **pd2 = &Q->data;
    M730QENT *first = *pd2;
    M730QENT **pd3;
    M730QENT *e;

    fn_1_22424(first, last, pc);
    pd3 = &Q->data;
    e = *pd3 + --Q->count;
#undef Q
}

/* vector<M730QENT> range construction: allocate and copy [first, last). */
void fn_1_2187C(M730VEC *qv, M730QENT *first, M730QENT *last, u8 *a)
{
    M730PQ *q = (M730PQ *)qv;
    u32 n = last - first;
    M730QENT *buf;
    M730QENT *dst;
    s32 maxn = 0x0FFFFFFF;

    if ((u32)q->count > (u32)maxn) {
        fprintf(&__files[2], lbl_1_data_15AC);
        fn_800F6464();
    }
    if (n != 0) {
        buf = fn_1_13F6C(n << 4);
        if (buf == 0) {
            fprintf(&__files[2], lbl_1_data_15C1);
            fn_800F6464();
        }
        q->data = buf;
        q->cap = n;
        dst = q->data;
        for (; first != last; first++) {
            M730QENT *p = dst;

            if (p != 0) {
                QENT_COPY(p, first)
            }
            dst++;
            q->count++;
        }
    }
}

/* vector<M730QENT>::insert(pos, n, value) from the MSL headers. */
void fn_1_219FC(M730VEC *v, M730QENT *pos, u32 n, M730QENT *val)
{
    M730QENT *end;
    M730QENT *old;
    M730QENT *nbuf;
    M730QENT *p;
    M730QENT *q;
    M730VEC tmp;
    s32 after;
    u32 cap;
    u32 newCount;
    u32 k;
    u32 maxn;

    if (n == 0) {
        return;
    }
    maxn = 0x0FFFFFFF;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_15F6);
        fn_800F6464();
    }
    if (v->count + n <= (u32)v->unk0) {
        end = (M730QENT *)v->data + v->count;
        after = end - pos;
        if (n > (u32)after) {
            p = end;
            k = n;
            while (k > (u32)after) {
                QENT_COPY(p, val)
                p++;
                k--;
                v->count++;
            }
            for (q = pos; q < end; q++) {
                QENT_COPY(p, q)
                p++;
                v->count++;
            }
            for (p = pos, k = after; k != 0; k--) {
                QENT_COPY(p, val)
                p++;
            }
        } else {
            p = end;
            for (q = end - n; q < end; q++) {
                QENT_COPY(p, q)
                p++;
                v->count++;
            }
            if (end - (after - n) <= val && val < end) {
                val += n;
            }
            p = end;
            q = pos + (after - n);
            while (q > pos) {
                --q;
                --p;
                QENT_COPY(p, q)
            }
            for (p = pos, k = n; k != 0; k--) {
                QENT_COPY(p, val)
                p++;
            }
        }
    } else {
        old = v->data;
        newCount = v->count + n;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = NULL;
        cap = (v->unk0 != 0) ? (u32)v->unk0 : 1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        nbuf = fn_1_13F6C(cap << 4);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_15C1);
            fn_800F6464();
        }
        tmp.data = nbuf;
        tmp.unk0 = cap;
        p = nbuf;
        for (q = old; q < pos; q++) {
            QENT_COPY(p, q)
            p++;
            tmp.count++;
        }
        for (k = n; k != 0; k--) {
            QENT_COPY(p, val)
            p++;
            tmp.count++;
        }
        for (q = pos; q < old + v->count; q++) {
            QENT_COPY(p, q)
            p++;
            tmp.count++;
        }
        {
            s32 t0 = tmp.unk0;
            void *t1 = tmp.data;
            s32 t2 = tmp.count;

            tmp.unk0 = v->unk0;
            tmp.data = v->data;
            tmp.count = v->count;
            v->unk0 = t0;
            v->data = t1;
            v->count = t2;
        }
        fn_1_1CE14(&tmp);
        if (tmp.data != 0) {
            fn_1_1406C(tmp.data);
        }
    }
}

/* push: append at the end, then push_heap. */
void fn_1_22184(M730VEC *qv, M730QENT *ent)
{
#define Q ((M730PQ *)qv)
    M730QENT *volatile ep = ent;
    M730QENT **pd = &Q->data;
    M730QENT *end = *pd + Q->count;
    u8 c;
    u8 *pc;
    M730QENT **pd2;
    M730QENT *last;
    M730QENT **pd3;
    M730QENT *first;

    fn_1_219FC(qv, end, 1, ep);
    c = Q->cmp;
    pc = &c;
    pd2 = &Q->data;
    last = *pd2 + Q->count;
    pd3 = &Q->data;
    first = *pd3;
    fn_1_222FC(first, last, pc);
#undef Q
}

/* adjust_heap (sift down), the comparator is unused. */
void fn_1_226D0(M730QENT *first, s32 len, s32 hole, M730QENT *val)
{
    M730QENT *dst = first + hole;
    s32 child = (hole + 1) * 2;
    M730QENT *cp;

    while (child <= len) {
        cp = first + child;
        if (child == len || QEntGt(cp, cp - 1)) {
            child--;
            cp--;
        }
        if (QEntGt(val, cp)) {
            QENT_COPY(dst, cp)
            dst = cp;
            child = (child + 1) * 2;
        } else {
            break;
        }
    }
    QENT_COPY(dst, val)
}

void *fn_1_227BC(s32 size, void *p)
{
    return p;
}

/* Print the message and abort (allocation failure). */
void fn_1_227C4(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}

M730BCAST *fn_1_22800(M730BCAST *b, s32 arg)
{
    BCMAP *m;
    u8 cmp[2];

    fn_1_1DF9C(b);
    b->vtbl = lbl_1_data_1618;
    m = fn_1_13F6C(0x10);
    if (m != 0) {
        BCMAP *self = m;
        BCMAP *base;
        BCMAP *res;

        base = self;
        fn_1_23320((SPRCACHE *)base, (u8 *)&cmp[0], (u8 *)&cmp[1]);
        res = self;
        m = res;
    }
    {
        BCMAP *t = m;

        b->tree = t;
    }
    fn_1_1E0A4(b, arg);
    return b;
}

void *fn_1_22894(M730BCAST *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_1618;
        {
            SPRNODE *volatile it;
            SPRNODE *volatile end;
            SPRNODE *volatile tb;
            SPRNODE *volatile te;
            SPRMAP *m;
            SPRMAP *m2;
            SPRNODE **pb;
            SPRNODE *b0;
            SPRNODE **pe;
            SPRNODE **pe2;

            m = (SPRMAP *)thisP->tree;
            m2 = m;
            pb = &m2->begin;
            b0 = *pb;
            tb = b0;
            it = tb;
            pe = &m2->root;
            pe2 = pe;
            te = (SPRNODE *)pe2;
            end = te;
            while (it != end) {
                SPRPAIR2 *pr = (SPRPAIR2 *)&it->pair;
                VOBJ *vp = pr->val;

                if (vp != 0) {
                    vp = vp->vtbl->dtor(vp, 1);
                }
                fn_1_1E914((void *)&it);
            }
        }
        if (&thisP->tree != 0) {
            SPRMAP *mm = (SPRMAP *)thisP->tree;

            if (mm != 0) {
                if (mm != 0) {
                    SPRNODE **rp;
                    SPRNODE **rp2;
                    SPRNODE **rq;
                    SPRNODE **rq2;

                    if (mm != 0) {
                        rq = &mm->root;
                        rp = rq;
                        if (*rp != 0) {
                            rq2 = &mm->root;
                            rp2 = rq2;
                            fn_1_22DE0((SPRCACHE *)mm, (SPRNODE *)(*rp2));
                        }
                    }
                }
                fn_1_1406C(mm);
            }
        }
        fn_1_1DFB8(thisP, 0);
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

/* Base object ctor: list node, vtable (data_1508), type; registers itself under its type. */
void *fn_1_234D0(void *obj, s32 type)
{
    M730OBJ *thisP = obj;
    M730OBJ *base = thisP;
    M730REG *tmp;
    M730REG *reg;

    fn_1_2677C((LNODE *)base);
    thisP->vtbl = (void **)lbl_1_data_1660;
    thisP->type = type;
    tmp = lbl_1_bss_80;
    reg = tmp;
    fn_1_23954(reg, thisP);
    return thisP;
}

/* Base object dtor: reset the vtable, unlink from the type list. */
void * fn_1_235AC(void *obj, s16 del)
{
    if (obj != 0) {
        ((M730OBJ *)obj)->vtbl = (void **)lbl_1_data_1660;
        if (obj != 0) {
            fn_1_26788((void *)((LNODE *)obj), 0);
        }
        if (del > 0) {
            fn_1_1406C(obj);
        }
    }
    return obj;
}

/* Registry ctor: becomes the singleton, builds the three maps. */
void *fn_1_23618(void *obj)
{
#define reg ((M730REG *)obj)
    u8 c1[2];
    u8 c2[2];
    u8 c3[2];
    M730REG *self;
    REGMAP *m2;
    REGMAP *m3;

    lbl_1_bss_80 = reg;
    self = reg;
    fn_1_24E0C((void *)((SPRCACHE *)&self->types), (u8 *)&c1[0], (u8 *)&c1[1]);
    m2 = &reg->pre;
    fn_1_2540C((void *)((SPRCACHE *)m2), (u8 *)&c2[0], (u8 *)&c2[1]);
    m3 = &reg->post;
    fn_1_2540C((void *)((SPRCACHE *)m3), (u8 *)&c3[0], (u8 *)&c3[1]);
    return obj;
#undef reg
}

#pragma dont_inline off
static REGNODE **RegRoot(REGMAP *m)
{
    return &m->root;
}

/* std::less<s32>. */
static u8 RegLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}

#pragma dont_inline on
/* Registry dtor: delete every object of every type (their dtors unlink them), free the list heads and the maps. */
void * fn_1_23728(void *obj, s16 del)
{
    M730REG *thisP = obj;

    if (thisP != 0) {
        REGNODE *it = thisP->types.begin;
        REGNODE *end = (REGNODE *)&thisP->types.root;

        while (it != end) {
            LNODE *head = (LNODE *)it->pair.val;
            LNODE *h2;

            while (!(head->next == head && head->next == head->prev)) {
                M730OBJ *o = (M730OBJ *)head->prev;

                if (o != 0) {
                    ((void *(*)(M730OBJ *, s32))o->vtbl[2])(o, 1);
                }
            }
            h2 = (LNODE *)it->pair.val;
            if (h2 != 0) {
                fn_1_26788((LNODE *)h2, 0);
                fn_1_1406C(h2);
            }
            fn_1_1E914(&it);
        }
        if (&thisP->post != 0) {
            if (&thisP->post != 0) {
                REGNODE **volatile p = &thisP->post.root;

                if (*p != 0) {
                    REGNODE **volatile q = &thisP->post.root;

                    fn_1_24E4C(&thisP->post, *q);
                }
            }
        }
        if (&thisP->pre != 0) {
            if (&thisP->pre != 0) {
                REGNODE **volatile p = &thisP->pre.root;

                if (*p != 0) {
                    REGNODE **volatile q = &thisP->pre.root;

                    fn_1_24E4C(&thisP->pre, *q);
                }
            }
        }
        if (thisP != 0) {
            if (thisP != 0) {
                REGNODE **volatile p = &thisP->types.root;

                if (*p != 0) {
                    REGNODE **volatile q = &thisP->types.root;

                    fn_1_2484C(&thisP->types, *q);
                }
            }
        }
        if (thisP != 0) {
            lbl_1_bss_80 = NULL;
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

/* Add an object to the list of its type; creates the list (and map entry) the first time. */
void fn_1_23954(M730REG *reg, M730OBJ *obj)
{
    s32 key = obj->type;
    REGNODE *found;
    REGNODE *it;
    REGNODE *end;

    fn_1_243C8(&found, &reg->types, &key);
    it = found;
    end = (REGNODE *)&reg->types.root;
    if (it == end) {
        LNODE *head = fn_1_13F6C(8);
        REGPAIR pair;
        REGINS ins;

        if (head != 0) {
            LNODE *h2 = head;

            fn_1_2677C((LNODE *)h2);
            head = h2;
        }
        pair.key = obj->type;
        pair.val = head;
        fn_1_24CB8(&ins, &reg->types, &pair);
        it = ins.it;
    }
    fn_1_26840((LNODE *)obj, (LNODE *)it->pair.val);
}

/* for_each callback: runs the object update (vtable +0xC). */
void fn_1_23A3C(void *obj)
{
    ((void (*)(void *))((M730OBJ *)obj)->vtbl[3])(obj);
}

/* Tick one type: pre hook, update of every object of the type, post hook. */
void fn_1_23A70(M730REG *reg, REGPAIR *pair)
{
    s32 key = pair->key;
    REGNODE *it;
    REGNODE *end;

    if (fn_1_24028(key) != 0) {
        fn_1_24740(&it, &reg->pre, &key);
        end = (REGNODE *)&reg->pre.root;
        if (it != end) {
            ((void (*)(void))((REGPAIR *)fn_1_244D4(&reg->pre, &key))->val)();
        }
        fn_1_258B4((LNODE *)pair->val, fn_1_23A3C);
        fn_1_24740(&it, &reg->post, &key);
        end = (REGNODE *)&reg->post.root;
        if (it != end) {
            ((void (*)(void))((REGPAIR *)fn_1_244D4(&reg->post, &key))->val)();
        }
    }
}

/* Per-frame engine tick: runs fn_1_23A70 for every type. */
void fn_1_23BDC(void)
{
    M730REG *tmp = lbl_1_bss_80;
    M730REG *tmp2 = tmp;
    M730REG *reg = tmp2;
    M730BOUND b;
    REGNODE *it;
    REGNODE *end;

    b.mfn = *(M730PTMF *)&lbl_1_data_1670;
    b.obj = reg;
    it = reg->types.begin;
    end = (REGNODE *)&reg->types.root;
    while (it != end) {
        register void *o = b.obj;
        register REGPAIR *pp = &it->pair;
        register M730PTMF *mp = &b.mfn;

        asm {
            mr r3, o
            mr r4, pp
            mr r12, mp
            bl fn_1_13EF8
            nop
        }
        fn_1_1E914(&it);
    }
}

/* Set (fn != 0) or clear the pre hook of a type. */
void fn_1_23D8C(s32 key, void (*fn)(void))
{
    M730REG *tmp = lbl_1_bss_80;
    M730REG *tmp2 = tmp;
    M730REG *reg = tmp2;
    REGNODE *found;
    REGNODE *it;
    REGNODE *end;

    if (fn == 0) {
        fn_1_245FC(&reg->pre, &key);
    } else {
        fn_1_24740(&found, &reg->pre, &key);
        it = found;
        end = (REGNODE *)&reg->pre.root;
        if (it == end) {
            REGPAIR pair;
            REGINS ins;

            pair.key = key;
            pair.val = fn;
            fn_1_252B8(&ins, &reg->pre, &pair);
        } else {
            ((REGPAIR *)fn_1_244D4(&reg->pre, &key))->val = fn;
        }
    }
}

/* Set (fn != 0) or clear the post hook of a type. */
void fn_1_23E94(s32 key, void (*fn)(void))
{
    M730REG *tmp = lbl_1_bss_80;
    M730REG *tmp2 = tmp;
    M730REG *reg = tmp2;
    REGNODE *found;
    REGNODE *it;
    REGNODE *end;

    if (fn == 0) {
        fn_1_245FC(&reg->post, &key);
    } else {
        fn_1_24740(&found, &reg->post, &key);
        it = found;
        end = (REGNODE *)&reg->post.root;
        if (it == end) {
            REGPAIR pair;
            REGINS ins;

            pair.key = key;
            pair.val = fn;
            fn_1_252B8(&ins, &reg->post, &pair);
        } else {
            ((REGPAIR *)fn_1_244D4(&reg->post, &key))->val = fn;
        }
    }
}

/* The list head of a type, or NULL. */
LNODE *fn_1_23F9C(s32 key)
{
    REGNODE *volatile end;
    REGNODE *found;
    REGNODE *volatile it;
    M730REG *tmp = lbl_1_bss_80;
    M730REG *tmp2 = tmp;
    M730REG *reg = tmp2;
    REGNODE *e1;
    REGNODE *e2;
    REGPAIR *pp;

    fn_1_243C8(&found, &reg->types, &key);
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

/* Number of live objects of a type. */
s32 fn_1_24028(s32 key)
{
    REGNODE *volatile end;
    REGNODE *found;
    REGNODE *volatile it;
    s32 keyc;
    LNODE *volatile t1;
    LNODE *volatile t2;
    LNODE *volatile hd;
    M730REG *tmp = lbl_1_bss_80;
    M730REG *tmp2 = tmp;
    M730REG *tmp3 = tmp2;
    M730REG *reg = tmp3;
    M730REG *r23;
    REGNODE *e1;
    REGNODE *e2;
    REGPAIR *pp;
    LNODE *head;
    LNODE *p;
    LNODE *p1;
    LNODE *p2;
    s32 n;

    keyc = key;
    fn_1_243C8(&found, &reg->types, &keyc);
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
    if (head == 0) {
        return 0;
    }
    n = 0;
    p1 = head->next;
    p2 = p1;
    p = p2;
    hd = head;
    while (p != hd) {
        n++;
        t1 = p->next;
        t2 = t1;
        p = t2;
    }
    return n;
}

/* Collects the objects of a type into out (a vector of pointers). */
void fn_1_2411C(s32 key, M730INTVEC *out)
{
    M730REG *tmp = lbl_1_bss_80;
    M730REG *tmp2 = tmp;
    M730REG *reg = tmp2;
    REGNODE *found;
    REGNODE *end;
    LNODE *head;
    LNODE *it;

    out->count = 0;
    fn_1_243C8(&found, &reg->types, &key);
    end = (REGNODE *)&reg->types.root;
    if (found == end) {
        head = NULL;
    } else {
        head = (LNODE *)found->pair.val;
    }
    if (head != 0) {
        it = head->next;
        while (it != head) {
            fn_1_44D4(out, out->data + out->count, 1, (s32 *)&it);
            it = it->next;
        }
    }
}

#pragma dont_inline off
/* map::erase(key): returns 1 if the key was present. */
u8 fn_1_245FC(REGMAP *m, s32 *key)
{
    REGNODE **cr = RegRoot(m);
    REGNODE *cur = *cr;
    REGNODE *best = (REGNODE *)RegRoot(m);
    REGNODE *res;
    REGNODE *it;

    while (cur != 0) {
        if (RegLess(&m->cmp, cur->pair.key, *key) != 0) {
            cur = cur->right;
        } else {
            best = cur;
            cur = cur->left;
        }
    }
    if (best == (REGNODE *)&m->root || RegLess(&m->cmp, *key, best->pair.key) != 0) {
        res = (REGNODE *)&m->root;
    } else {
        res = best;
    }
    if (res == (REGNODE *)&m->root) {
        return 0;
    }
    it = res;
    fn_1_2571C(m, &it);
    return 1;
}

#pragma dont_inline reset
/* Erases the node at *it (advances *it to the successor when it is the begin node). */
void fn_1_2571C(REGMAP *m, REGNODE **it)
{
    REGNODE *node = *it;
    REGNODE **pb = &m->begin;
    REGNODE *volatile bg = *pb;

    if (*it == bg) {
        REGNODE **pbeg = &m->begin;

        if ((*it)->right != 0) {
            REGNODE *x = (*it)->right;
            REGNODE *y;

            while (x->left != 0) {
                x = x->left;
            }
            y = x;
            *it = y;
        } else {
            u32 *pq;
            REGNODE *g;
            REGNODE *vg;

            pq = &(*it)->parent;
            vg = (REGNODE *)(*pq & ~1);
            g = vg;
            while (*it != g->left) {
                u32 *pp = &(*it)->parent;
                REGNODE *a = (REGNODE *)(*pp & ~1);
                REGNODE *b = a;

                *it = b;
                pq = &(*it)->parent;
                vg = (REGNODE *)(*pq & ~1);
                g = vg;
            }
            {
                u32 *pp = &(*it)->parent;
                REGNODE *e = (REGNODE *)(*pp & ~1);
                REGNODE *f = e;

                *it = f;
            }
        }
        {
            REGNODE **src = it;

            *pb = *src;
        }
    }
    {
        REGNODE **rp = &m->root;

        fn_1_2065C((FNNODE *)node, (FNNODE *)*rp);
    }
    fn_1_1406C(node);
    {
        s32 *sp = &m->size;

        (*sp)--;
    }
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

/* for_each over a live list: moves each node to a temp list and back, calling fn(node) in between. */
void fn_1_258B4(LNODE *list, void (*fn)(void *obj))
{
    u8 e1;
    u8 e2;

    e1 = 0;     if ((list)->next == (list) && (list)->next == (list)->prev) {         e1 = 1;     }
    if (e1 == 0) {
        LNODE tmp;
        LNODE *t = &tmp;

        fn_1_2677C((LNODE *)((void **)t));
        fn_1_26870(list, &tmp);
        goto check;
        do {
            LNODE *a = tmp.next;
            LNODE *b = a;
            LNODE *n = b;

            fn_1_267EC(n);
            fn_1_26840(n, list);
            fn(n);
        check:
            e2 = 0;     if ((&tmp)->next == (&tmp) && (&tmp)->next == (&tmp)->prev) {         e2 = 1;     }
        } while (e2 == 0);
        fn_1_26788((void *)(&tmp), 0);
    }
}

/* Hu3D hook callback: forwards to the owner's virtual draw (vtbl +0xC). */
void fn_1_7F84(HU3D_MODEL *model, Mtx *mtx)
{
    u8 *self;
    void *obj;

    self = (u8 *)model;
    obj = *(void **)(self + 0x44);
    ((void (*)(void *))(*(void ***)obj)[4])(obj);
}

/* Hu3D hook callback: forwards to the owner's virtual draw (vtbl +0xC). */
void fn_1_25B2C(HU3D_MODEL *model, Mtx *mtx)
{
    ((void (*)(M730HOOK *, Mtx *))((M730HOOK *)model->hookData)->vtbl[3])((M730HOOK *)model->hookData, mtx);
}

#pragma dont_inline off
#pragma dont_inline on
/* Display list cache constructor: one buffer of `size` bytes, filled with the fill byte. */
M730DLCACHE *fn_1_25B70(M730DLCACHE *c, u32 size)
{
    u8 *p;
    u8 *end;

    c->buf = fn_1_13FEC(size);
    c->entries.unk0 = 0;
    c->entries.count = 0;
    c->entries.data = 0;
    c->cur = c->buf;
    c->left = size;
    end = c->cur + size;
    for (p = c->cur; p != end; p++) {
        *p = lbl_1_data_16E8;
    }
    return c;
}
#pragma dont_inline off

#pragma dont_inline reset
void *fn_1_25A64(M730HOOK *thisP)
{

    fn_1_281EC((M730MODELREC *)thisP, fn_1_25B2C);
    thisP->vtbl = lbl_1_data_16D8;
    fn_1_28AF4((M730MODELREC *)thisP, thisP);
    return thisP;
}

void *fn_1_25AB8(M730HOOK *thisP, s16 del)
{

    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_16D8;
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_2856C((M730MODELREC *)thisP, -1);
            }
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}


void fn_1_2677C(LNODE *n)
{

    n->next = n;
    n->prev = n;
}

/* Unlink (and optionally delete). */
void * fn_1_26788(void *n_, s16 del)
{
    if (((LNODE *)n_) != 0) {
        ((LNODE *)n_)->next->prev = ((LNODE *)n_)->prev;
        ((LNODE *)n_)->prev->next = ((LNODE *)n_)->next;
        if (del > 0) {
            fn_1_1406C(((LNODE *)n_));
        }
    }
    return ((LNODE *)n_);
}

/* Unlink and self-link. */
void fn_1_267EC(LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}

/* Insert n after pos. */
void fn_1_26810(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}

/* Insert n before pos. */
void fn_1_26840(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}

/* Moves every node of `this` before `other`. */
void fn_1_26870(LNODE *thisP, LNODE *other)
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
void fn_1_268F8(LNODE *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->prev->next = NULL;
        n = fn_1_269B0(cmp, (LSN *)thisP->next);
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

#pragma dont_inline on
LSN *fn_1_27058(LSN *a)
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
LSN *fn_1_269B0(LSNCMP cmp, LSN *volatile head)
{
    LSN *a;
    LSN *second;

    if (head == 0) {
        return NULL;
    }
    if (head->next == 0) {
        return head;
    }
    a = head;
    second = fn_1_27058(a);
    a = fn_1_269B0(cmp, a);
    second = fn_1_269B0(cmp, second);
    return fn_1_270AC(cmp, a, second);
}

#pragma dont_inline on
LSN *fn_1_270AC(LSNCMP cmp, LSN *a, LSN *b)
{
    LSN *head;
    LSN **tail = &head;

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
    return head;
}

#pragma dont_inline reset
/* Default attributes applied to every new model (set by the two flag setters at the end of this slice). */
void fn_1_27FF0(M730MODELREC *thisP)
{
    if (lbl_1_bss_150 != 0) {
        fn_1_285B4(thisP, 0x4000);
    }
    if (lbl_1_bss_151 != 0) {
        fn_1_285B4(thisP, 0x40000040);
        fn_1_285B4(thisP, 0x40000001);
    }
}

M730MODELREC *fn_1_2806C(M730MODELREC *thisP, void *data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->model = id;
    fn_1_27FF0(thisP);
    return thisP;
}

M730MODELREC *fn_1_28108(M730MODELREC *thisP, s32 dataNum)
{

    thisP->model = -1;
    fn_1_2814C(thisP, dataNum);
    return thisP;
}

void fn_1_2814C(M730MODELREC *thisP, s32 dataNum)
{
    fn_1_2856C(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_27FF0(thisP);
}

void *fn_1_281EC(M730MODELREC *thisP, void *fn)
{
    s16 id = Hu3DHookFuncCreate(fn);

    thisP->model = id;
    fn_1_27FF0(thisP);
    return thisP;
}

/* Maps a character slot (0..4) to its CharModel flag bit. */
s32 fn_1_28288(s32 n)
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

M730MODELREC *fn_1_282F4(M730MODELREC *thisP, s32 charNo, s32 kind)
{
    s32 flags = 0;
    s16 id;
    s32 f;

    switch (kind) {
        case 0:
            flags = 1;
            break;
        case 1:
            flags = 2;
            break;
        case 2:
            flags = 4;
            break;
        case 3:
            flags = 8;
            break;
        case 4:
            flags = 0x10;
            break;
    }
    f = flags;
    id = CharModelCreate(charNo, f);
    *(s16 *)thisP = id;
    if (lbl_1_bss_150 != 0) {
        fn_1_285B4((M730MODELREC *)thisP, 0x4000);
    }
    if (lbl_1_bss_151 != 0) {
        fn_1_285B4((M730MODELREC *)thisP, 0x40000040);
        fn_1_285B4((M730MODELREC *)thisP, 0x40000001);
    }
    return thisP;
}

/* Copy constructor: link to the source model. */
M730MODELREC *fn_1_28408(M730MODELREC *thisP, M730MODELREC *volatile src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_27FF0(thisP);
    return thisP;
}

M730MODELREC *fn_1_284B8(M730MODELREC *thisP, M730MODELREC *src)
{
    s16 link;
    s16 id = (s16)src->model;
    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_27FF0(thisP);
    return thisP;
}

/* Kills the current model (if any) and takes ownership of id. */
void fn_1_2856C(void *this_, s16 id)
{
    if (((M730MODELREC *)this_)->model >= 0) {
        Hu3DModelKill(((M730MODELREC *)this_)->model);
    }
    ((M730MODELREC *)this_)->model = id;
}


void fn_1_285B4(void *this_, s32 attr)
{
    M730MODELREC * thisP = this_;
    Hu3DModelAttrSet(thisP->model, attr);
}

void fn_1_285EC(M730MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrReset(thisP->model, attr);
}

u32 fn_1_28624(M730MODELREC *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->model);
}

/* Pos, rot, scale from a 0x18-offset block of three Vecs. */
void fn_1_28658(M730MODELREC *thisP, f32 *src)
{
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}

void fn_1_286D4(M730MODELREC *thisP, Vec *v)
{

    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}

Vec *fn_1_2871C(M730MODELREC *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}

void fn_1_28764(M730MODELREC *thisP, Vec *v)
{

    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}

Vec *fn_1_287AC(M730MODELREC *thisP, Vec *v)
{
    Hu3DModelRotGet((s16)thisP->model, v);
    return v;
}

/* Y rotation only. */
void fn_1_287F4(M730MODELREC *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->model, 0.0f, y, 0.0f);
}

f32 fn_1_28844(M730MODELREC *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}

void fn_1_28880(M730MODELREC *thisP, Vec *v)
{

    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
}

void fn_1_288C8(M730MODELREC *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->model, s, s, s);
}

void fn_1_14A28(M730MODELREC *thisP, f32 lvl)
{
    ((M730WRAP *)thisP)->val = fn_1_14B14((M730WRAP *)thisP, lvl);
}

f32 fn_1_14A64(M730WRAP *w, f32 target)
{
    return fn_1_14D1C(w, w->val, target);
}

#pragma dont_inline on
void fn_1_14AA0(M730WRAP *w, f32 target, f64 rate)
{
    f32 d = fn_1_14D1C(w, w->val, target);

    w->val = fn_1_14B14(w, w->val + rate * d);
}

M730WRAP *fn_1_14BB8(M730WRAP *r, f32 a, f32 b, f32 v)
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

#pragma dont_inline reset
void fn_1_28910(M730MODELREC *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->model, lvl);
}

void fn_1_28948(M730MODELREC *thisP, s16 layer)
{

    Hu3DModelLayerSet(thisP->model, layer);
}

void fn_1_28980(M730MODELREC *thisP, u16 bit)
{

    Hu3DModelCameraSet(thisP->model, bit);
}

u8 fn_1_289B8(M730MODELREC *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}

void fn_1_28A04(M730MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)thisP->model, objName);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}

void fn_1_28A6C(M730MODELREC *thisP, u8 dynamicF)
{
    Hu3DModelLightInfoSet(thisP->model, (u8)!dynamicF);
}

/* Ambient colour (R, B, G order as stored). */
void fn_1_28AB0(M730MODELREC *thisP, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[thisP->model];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}

void fn_1_28AF4(M730MODELREC *thisP, void *p)
{

    Hu3DData[thisP->model].hookData = p;
}

Mtx *fn_1_28B14(M730MODELREC *thisP)
{
    return &Hu3DData[thisP->model].mtx;
}

void fn_1_28B34(M730MODELREC *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->model].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);

}

void fn_1_28B9C(M730MODELREC *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}

M730NODE *fn_1_28BE0(M730MODELREC *thisP, const char *name)
{
    M730NODE *obj = (M730NODE *)Hu3DModelObjPtrGet((s16)thisP->model, (char *)name);

    return obj;
}

/* Collects the name of every HSF object of the model into out (vector of char *). */
void fn_1_28C2C(M730MODELREC *thisP, M730VEC *out)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum;) {
            void **pd = (void **)&out->data;
            void **endp = (void **)*pd + out->count;

            fn_1_44D4((M730INTVEC *)out, (s32 *)endp, 1, (s32 *)((void **)obj));
            i++;
            obj += 1;
        }
    }
}

void fn_1_28CD8(M730MODELREC *thisP, M730VEC *out, char *name)
{
    M730VEC tmp;
    M730VEC *a = &tmp;
    M730VEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_16934(b, 1, (s32 *)&name);
    fn_1_28E90(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        fn_1_1406C(d);
    }
}

void fn_1_28E90(M730MODELREC *thisP, M730VEC *out, M730VEC *names)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            HSF_OBJECT *o2 = obj;
            void **pd = (void **)&out->data;
            void **at = (void **)((u8 *)*pd + out->count * 4);

            fn_1_44D4((M730INTVEC *)out, (s32 *)at, 1, (s32 *)o2);
        }
    }
    if ((u32)out->count != 0 && (u32)names->count != 0) {
        u32 i;
        u32 volatile cnt;

        /* the original passes every iterator through stack temps */
        for (i = 0; (cnt = names->count, i < cnt); i++) {
            char **volatile b1;
            char **volatile b2;
            char **volatile e1;
            char **volatile e2;
            void **pe = (void **)&out->data;
            char **volatile pn;
            void **pnd = (void **)&names->data;
            char **volatile er;
            char **it;
            void **pb = (void **)&out->data;

            b1 = *pb;
            b2 = b1;
            it = b2;

            while ((e1 = (char **)((u8 *)*pe + out->count * 4), e2 = e1, it != e2)) {
                pn = (char **)((u8 *)*pnd + i * 4);
                if (strcmp(*pn, *it) == 0) {
                    er = (char **)fn_1_4444(out, (void **)it);
                    it = er - 1;
                }
                it++;
            }
        }
    }
}

void fn_1_2900C(M730MODELREC *thisP)
{

    Hu3DModelShadowSet(thisP->model);
}

/* Object visibility bits live in the const data (+8) flags. */
void fn_1_2903C(M730MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}

void fn_1_290A0(M730MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}

void fn_1_29104(M730MODELREC *thisP)
{
    Hu3DModelShadowReset(thisP->model);
}

void fn_1_29134(M730MODELREC *thisP)
{

    Hu3DModelShadowMapSet(thisP->model);
}

void fn_1_29164(M730MODELREC *thisP, char *objName)
{
    Hu3DModelShadowMapObjSet(thisP->model, objName);
}

void fn_1_2919C(M730MODELREC *thisP)
{
    Hu3DModelShadowMapReset(thisP->model);
}

void fn_1_291CC(M730MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}

/* Hide / show an object (flag bit 0x400 in the object flags; hide also zeroes its scale). */
void fn_1_29230(M730MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}

void fn_1_29290(M730MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}

void fn_1_292F0(M730MODELREC *thisP, char *objName)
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

void fn_1_29384(M730MODELREC *thisP, char *objName)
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

Vec *fn_1_29418(M730MODELREC *thisP, char *objName, Vec *out)
{

    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}

void fn_1_29468(M730MODELREC *thisP, f32 t)
{
    Hu3DMotionTimeSet(thisP->model, t);
}

void fn_1_294A0(M730MODELREC *thisP, f32 t)
{
    Hu3DMotionOverlayTimeSet(thisP->model, t);
}

void fn_1_294D8(M730MODELREC *thisP, f32 t)
{
    Hu3DMotionShapeTimeSet(thisP->model, t);
}

/* Sets the motion range on the shift motion when one is playing, else on the main motion. */
void fn_1_29510(M730MODELREC *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}

f32 fn_1_29588(M730MODELREC *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - 1.0f;
    }
    return t;
}

f32 fn_1_2960C(M730MODELREC *thisP)
{
    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}

f32 fn_1_29640(M730MODELREC *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}

f32 fn_1_29674(M730MODELREC *thisP)
{

    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}

f32 fn_1_296A8(M730MODELREC *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}

f32 fn_1_296DC(M730MODELREC *thisP)
{
    return Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
}

/* Motion speed (flag: value is in frames, convert to the engine unit) for main, shift and cluster motions. */
/* PORT: rodata constants differ from fn_1_20134: [['lbl_1_rodata_C58', 'lbl_1_rodata_F80'], ['lbl_1_rodata_C58', 'lbl_1_rodata_F80']] */
void fn_1_29710(M730MODELREC *thisP, f32 speed, u8 inFrames)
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

/* PORT: rodata constants differ from fn_1_2023C: [['lbl_1_rodata_C58', 'lbl_1_rodata_F80'], ['lbl_1_rodata_C58', 'lbl_1_rodata_F80']] */
void fn_1_29818(M730MODELREC *thisP, f32 speed, u8 inFrames)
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

u8 fn_1_298B8(void *this_)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)((M730MODELREC *)this_)->model) < 0 &&
        Hu3DMotionEndCheck((s16)((M730MODELREC *)this_)->model) != 0) {
        r = 1;
    }
    return r;
}

/* Shape motion finished? (1 when there is none) */
s32 fn_1_29920(M730MODELREC *thisP)
{
    u32 attr;
    f32 t0;
    f32 t;
    f32 mx0;
    f32 mx;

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

u8 fn_1_29A48(M730MODELREC *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}

void fn_1_29A8C(M730MODELREC *thisP)
{
    Hu3DMotionCalc(thisP->model);
}

void fn_1_29ABC(M730MODELREC *thisP)
{
    Hu3DMotionOverlayReset(thisP->model);
}

void fn_1_29AEC(M730MODELREC *thisP, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(thisP->model, objName, attr);
}

void fn_1_29B2C(M730MODELREC *thisP, char *objName, s16 hookModel)
{
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}

void fn_1_29B6C(M730MODELREC *thisP)
{
    Hu3DModelHookReset(thisP->model);
}

/* Moves model `dst` to the position of an object of this model. */
void fn_1_29B9C(M730MODELREC *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}

#pragma dont_inline off
#pragma dont_inline on
void **fn_1_4444(M730VEC *v, void **it)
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
#pragma dont_inline off

void **fn_1_D92C(M730VEC *v, void **it)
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
/* init_genrand. */
void fn_1_2AC14(M730MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}

/* init_by_array. */
void fn_1_2AC88(M730MT *r, u32 *key, u32 len)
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
u32 fn_1_2AE4C(M730MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_CA0[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_CA0[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_CA0[y & 1];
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
u32 fn_1_2AFD8(M730MT *r)
{
    return fn_1_2AE4C(r) >> 1;
}

/* genrand_real variants (float / double results from one or two tempered words). */
f32 fn_1_2B170(M730MT *r)
{
    return fn_1_2AE4C(r) * 2.3283064e-10f;
}

/* genrand_real variants (float / double results from one or two tempered words). */
f32 fn_1_2B334(M730MT *r)
{
    return fn_1_2AE4C(r) * 2.3283064e-10f;
}

f32 fn_1_2B4F8(M730MT *r)
{
    return (0.5f + fn_1_2AE4C(r)) * 2.3283064e-10f;
}

f64 fn_1_2B6CC(M730MT *r)
{
    u32 a = fn_1_2AE4C(r) >> 5;
    u32 b = fn_1_2AE4C(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}

f32 fn_1_2BA44(M730MT *r)
{
    u32 v = fn_1_2AE4C(r) >> 9;

    return v * 1.1920929e-7f;
}

#pragma dont_inline on
void *fn_1_2BC14(void *p, s32 slot, s32 arg)
{
    fn_1_2BCD4(CHROBJ, slot);
    fn_1_17A04(&CHROBJ->ch, GwPlayerConf[slot].charNo, arg);
    return p;
}

void * fn_1_2BC7C(void *p, s16 del)
{
    if (CHROBJ != 0) {
        fn_1_17BA0(&CHROBJ->ch, 0);
        if (del > 0) {
            fn_1_1406C(p);
        }
    }
    return p;
}

void fn_1_2BCD4(M730CHROBJ *o, s32 slot)
{
    o->slot = slot;
}

s32 fn_1_2BD7C(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}

s32 fn_1_2BCDC(void *p)
{
    s32 pad;

    if ((u8)fn_1_2BD7C(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}

s32 fn_1_2BD44(void *p)
{
    return GwPlayerConf[CHROBJ->slot].charNo;
}

s16 fn_1_2BD60(void *p)
{
    return GwPlayerConf[CHROBJ->slot].grp;
}

s32 fn_1_2BDA8(void *p)
{
    return GwPlayerConf[CHROBJ->slot].dif;
}

/* Rumble request (type 0..2) for player *p, only when rumble is enabled. */
void fn_1_2BDC4(s32 *self, s32 type, s32 time)
{
    s32 player;

    if (lbl_1_data_17C8 != 0) {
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
                break;
            }
        }
    }
}

/* True when every human player's pad is connected and has rumble. */
s32 fn_1_2BE94(void)
{
    M730S16VEC v;
    M730S16VEC *pv;
    M730S16VEC *pv2;
    s32 i;
    s32 j;
    s32 n;
    s32 cnt;
    s32 ok;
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
    fn_1_2CAC8(pv2, 4, &lbl_1_data_17CA);
    v.count = 0;
    for (i = 0; i < 4; i++) {
        if (GwPlayerConf[i].iscom == 0) {
            at = v.data + v.count;
            fn_1_C83C(&v, at, 1, (u16 *)&GwPlayerConf[i].padNo);
        }
    }
    t = v.count;
    n = t;
    if (n <= 0) {
        ok = 1;
        if (v.data != 0) {
            old = v.data;
            fn_1_1406C(old);
        }
        return ok;
    }
    cnt = 0;
    for (j = 0; j < n; j++) {
        s16 *pp = (s16 *)(v.data + j);
        s16 *pp2 = pp;

        pad = *pp2;
        if ((s16)HuPadStatGet(pad) == 0) {
            if ((HuPadRumbleGet() & lbl_1_rodata_CD8[(s16)pad]) != 0) {
                cnt++;
            }
        }
    }
    ok = (n - cnt) == 0;
    if (v.data != 0) {
        old2 = v.data;
        fn_1_1406C(old2);
    }
    return ok;
}

#pragma dont_inline off
static s32 M730_ChrIsCom(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}

static s32 M730_ChrPad(void *p)
{
    s32 pad;

    if ((u8)M730_ChrIsCom(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}

u16 fn_1_2C04C(void *p)
{
    s32 pad = M730_ChrPad(p);
    u16 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadBtn[pad];
    }

    return v;
}

u16 fn_1_2C0FC(void *p)
{
    s32 pad = M730_ChrPad(p);
    u16 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadBtnDown[pad];
    }

    return v;
}

u16 fn_1_2C1AC(void *p)
{
    s32 pad = M730_ChrPad(p);
    u16 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadBtnRep[pad];
    }

    return v;
}

f32 fn_1_2C25C(void *p)
{
    s32 pad = M730_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadStkXf[pad];
    }

    return v;
}

f32 fn_1_2C324(void *p)
{
    s32 pad = M730_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadStkYf[pad];
    }

    return v;
}

f32 fn_1_2C3EC(void *p)
{
    s32 pad = M730_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadSubStkXf[pad];
    }

    return v;
}

f32 fn_1_2C4B4(void *p)
{
    s32 pad = M730_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadSubStkYf[pad];
    }

    return v;
}

f32 fn_1_2C57C(void *p)
{
    s32 pad = M730_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadTrigLf[pad];
    }

    return v;
}

f32 fn_1_2C644(void *p)
{
    s32 pad = M730_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadTrigRf[pad];
    }

    return v;
}

u8 fn_1_2C70C(void *p)
{
    s32 pad = M730_ChrPad(p);
    u8 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadDStk[pad];
    }

    return v;
}

u8 fn_1_2C7B8(void *p)
{
    s32 pad = M730_ChrPad(p);
    u8 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadDStkRep[pad];
    }

    return v;
}

u8 fn_1_2C864(void *p)
{
    s32 pad = M730_ChrPad(p);
    u8 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadDStkDown[pad];
    }

    return v;
}

u16 fn_1_2C910(void *p)
{
    s32 pad = M730_ChrPad(p);
    u16 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = (u16)(s32)HuPadStkDirGet(pad);
    }

    return v;
}

u16 fn_1_2C9BC(void *p)
{
    s32 pad = M730_ChrPad(p);
    u16 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = (u16)(s32)HuPadSubStkDirGet(pad);
    }

    return v;
}

#pragma dont_inline on
f32 fn_1_2CA68(M730CHROBJ *o)
{
    s32 ch = GwPlayerConf[o->slot].charNo;

    return CharModelHeightGet(ch);
}

void fn_1_2CAB8(u8 v)
{
    lbl_1_data_17C8 = v;
}

/* vector<s16>(n, value). */
void fn_1_2CAC8(M730S16VEC *v, u32 n, u16 *valp)
{
    u16 *p;
    u16 **pd;
    M730S16VEC *vv;
    M730S16VEC *v2;
    u32 k;
    u16 *it;
    u16 **pd2;
    u32 a;
    u32 b;
    u32 c;

    if (n != 0) {
        a = 0x7FFFFFFF;
        b = a;
        c = b;
        if (n > c) {
            fprintf(&__files[2], lbl_1_data_17CC);
            fn_800F6464();
        }
        pd = &v->data;
        vv = v;
        p = fn_1_13F6C(n * 2);
        if (p == 0) {
            fprintf(&__files[2], lbl_1_data_17E1);
            fn_800F6464();
        }
        *pd = p;
        v2 = v;
        v->count = n;
        v2->unk0 = n;
        k = n;
        pd2 = &v->data;
        it = *pd2;
        while (k != 0) {
            *it = *valp;
            it++;
            k--;
        }
    }
}

#pragma dont_inline off
static u16 *S16V_Begin(M730S16VEC *v)
{
    u16 **p = &v->data;

    return *p;
}

/* vector<s16>::insert(pos, n, value). */
void fn_1_C83C(M730S16VEC *v, u16 *pos, u32 n, u16 *val)
{
    u16 *end;
    u16 *dst;
    u16 *old;
    u16 *buf;
    u16 *nd;
    u16 *nd2;
    u16 *p;
    u32 elemsAfter;
    s32 idx;
    s32 newCount;
    u32 max;
    u32 cap;
    u32 k;
    s32 c1;
    s32 c2;
    u32 vcap;

    if (n != 0) {
        {
            M730S16VEC *volatile vt = v;
            volatile u32 m1 = 0x7FFFFFFF;
            volatile u32 m2 = m1;
            volatile u32 m3 = m2;

            max = m3;
        }
        if (n > max || (u32)v->count > max - n) {
            fprintf(&__files[2], lbl_1_data_6C4);
            fn_800F6464();
        }
        {
            M730S16VEC *volatile cv = v;

            vcap = cv->unk0;
        }
        if (v->count + n <= vcap) {
            {
                u16 **volatile epd = &v->data;
                u16 *volatile ev = *epd + v->count;

                end = ev;
            }
            elemsAfter = end - pos;
            if (end - (elemsAfter - n) <= val && val < end) {
                val += n;
            }
            if (elemsAfter != 0) {
                dst = end + n;
                c1 = end - pos;
                dst = dst - c1;
                memmove(dst, pos, c1 * 2);
            }
            dst = pos;
            for (k = n; k != 0; k--) {
                *dst = *val;
                dst++;
            }
            v->count += n;
        } else {
            {
                u16 **volatile bpd = &v->data;
                u16 *volatile bv = *bpd;

                idx = pos - bv;
            }
            {
                u16 **volatile opd = &v->data;

                old = *opd;
            }
            newCount = v->count + n;
            {
                M730S16VEC *volatile ca = v;
                volatile u32 ct;

                if (ca->unk0 != 0) {
                    M730S16VEC *volatile cb = v;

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
            {
                u16 **volatile apd = &v->data;
                M730S16VEC *volatile av = v;
                u16 *volatile ap = fn_1_13F6C(cap * 2);
                u16 *volatile ap2;

                if (ap == 0) {
                    fprintf(&__files[2], lbl_1_data_6E1);
                    fn_800F6464();
                }
                ap2 = ap;
                *apd = ap2;
            }
            {
                u16 **volatile fpd = &v->data;

                dst = *fpd + idx;
            }
            for (k = n; k != 0; k--) {
                *dst = *val;
                dst++;
            }
            if (old != 0) {
                nd = S16V_Begin(v);
                c1 = (old + idx) - old;
                memcpy(nd, old, c1 * 2);
                nd2 = S16V_Begin(v) + (idx + n);
                c2 = (old + v->count) - (old + idx);
                memcpy(nd2, old + idx, c2 * 2);
                fn_1_1406C(old);
            }
            v->count = newCount;
            v->unk0 = cap;
        }
    }
}

#pragma dont_inline on
/* Game RNG wrappers around the shared Mersenne twister instance bss_A0. */
void fn_1_2CBC4(u32 seed)
{
    fn_1_2AC14(&lbl_1_bss_158, seed);
}

s32 fn_1_2CBF4(void)
{
    return fn_1_2AFD8(&lbl_1_bss_158);
}

f32 fn_1_2CC78(void)
{
    return fn_1_2BA44(&lbl_1_bss_158);
}

/* Random integer in 0..n-1 (0 when n == 0). */
s32 fn_1_2CC1C(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_2AFD8(&lbl_1_bss_158) % n;
    }
    return r;
}

f32 fn_1_2CCA0(f32 scale)
{
    return scale * fn_1_2B6CC(&lbl_1_bss_158);
}

/* Random float in [a, b). */
f32 fn_1_2CCD8(f32 a, f32 b)
{
    return a + (b - a) * fn_1_2B170(&lbl_1_bss_158);
}

void fn_1_2CD28(void)
{
    fn_1_2AC14(&lbl_1_bss_158, 5489);
}

#pragma dont_inline off
static BCNODE **BcRoot(BCMAP *m)
{
    return &m->root;
}

static u8 MapLess(u8 *self, s32 *a, s32 *b)
{
    u8 *volatile s = self;

    return *a < *b;
}

static void **M730Vec_Begin(M730VEC_777 *v)
{
    void ***pd = &v->data;

    return *pd;
}

static void **M730Vec_End(M730VEC_777 *v)
{
    void ***pd = &v->data;

    return *pd + v->count;
}

#pragma dont_inline reset
#define SPARE ((M730VEC_777 *)(thisP + 0x30))
#define TILES ((M730VEC_777 *)(thisP + 0x24))

#pragma dont_inline off
/* Tile board destructor (vtable 0x08): deletes the 16 tile objects and both vectors, the model, clears bss_38. */
u8 *fn_1_6220(u8 *thisP, s16 del)
{
    void **p;

    if (thisP != 0) {
        (*(void **)&((M730BOARD *)thisP)->base.vtbl) = lbl_1_data_3B8;
        ((M730BOARD *)thisP)->listener = lbl_1_data_3B8 + 0x10;
        if (SPARE != 0) {
            if (SPARE != 0) {
                if (SPARE != 0) {
                    void **const *pp = &SPARE->data;

                    if (*pp != 0) {
                        void ***qq = &SPARE->data;
                        void **dd = *qq;

                        fn_1_1406C(dd);
                    }
                }
            }
        }
        if (TILES != 0) {
            for (p = M730Vec_Begin(TILES); p != M730Vec_End(TILES);) {
                fn_1_735C(*p++, 1);
            }
            TILES->count = 0;
            if (TILES != 0) {
                if (TILES != 0) {
                    if (TILES != 0) {
                        void **const *pp = &TILES->data;

                        if (*pp != 0) {
                            void ***qq = &TILES->data;
                            void **dd = *qq;

                            fn_1_1406C(dd);
                        }
                    }
                }
            }
        }
        if ((u8 *)&((M730BOARD *)thisP)->unk14 != 0) {
            if ((u8 *)&((M730BOARD *)thisP)->unk14 != 0) {
                fn_1_2856C((u8 *)&((M730BOARD *)thisP)->unk14, -1);
            }
        }
        fn_1_1DFB8((u8 *)&((M730BOARD *)thisP)->listener, 0);
        fn_1_235AC(thisP, 0);
        if (thisP != 0) {
            lbl_1_bss_38 = 0;
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}
#undef SPARE
#undef TILES
#pragma dont_inline reset

/* Minutes to frames. */
s32 fn_1_B64(s32 min)
{
    return fn_1_B90(min * 60);
}

/* Static initializers (listed in .ctors): timing and size constants. */
void fn_1_B08(void)
{
    lbl_1_bss_0 = fn_1_B64(5);
    lbl_1_bss_4 = fn_1_B90(30);
    lbl_1_bss_8 = 0.27240694f;
}

void fn_1_12A4(void)
{
    lbl_1_bss_10 = fn_1_B64(5);
    lbl_1_bss_14 = fn_1_B90(30);
    lbl_1_bss_18 = 0.27240694f;
}

void fn_1_4FA8(void)
{
    lbl_1_bss_40 = fn_1_B64(5);
    lbl_1_bss_44 = 0x708;
    lbl_1_bss_48 = 0.27240694f;
}

void fn_1_51F8(void)
{
    lbl_1_bss_58 = fn_1_B64(5);
    lbl_1_bss_5C = fn_1_B90(30);
    lbl_1_bss_60 = 0.27240694f;
}

/* Adjustor thunks: secondary-base entry points that rewind this and tail call the primary. */
asm void fn_1_1300(void)
{
    nofralloc
    subi r3, r3, 0x34
    b fn_1_D98
}

asm void fn_1_1308(void)
{
    nofralloc
    subi r3, r3, 0x34
    b fn_1_C98
}

asm void fn_1_1914(void)
{
    nofralloc
    subi r3, r3, 0x8
    b fn_1_1508
}

asm void fn_1_191C(void)
{
    nofralloc
    subi r3, r3, 0x8
    b fn_1_13E4
}

asm void fn_1_30FC(void)
{
    nofralloc
    subi r3, r3, 0x8
    b fn_1_2168
}

asm void fn_1_3104(void)
{
    nofralloc
    subi r3, r3, 0x8
    b fn_1_1AA4
}


void fn_1_A578(void *obj)
{
    M730_BITS(obj, 0x20)->b7 = 1;
}

f32 fn_1_14BB0(M730WRAP *w)
{
    return w->val;
}


u8 fn_1_7638(void *obj)
{
    return (((u8 *)obj)[0x14] >> 6) & 1;
}

extern f32 lbl_1_bss_F8; /* floor height of the field */
extern Vec lbl_1_rodata_5C4;

/* Slot object, fall step: pos (+0x50) += vel (+0x5C), landing on the floor (bss_F8) stops the fall; the model
 * and the MgActor (of the owner's +0x3C object) follow with position and yaw (+0x68). */
void fn_1_9478(u8 *thisP)
{
    Vec rot;
    MGACTOR *actor;

    PSVECAdd(&((M730MGPLAYER *)thisP)->unk5C, &((M730MGPLAYER *)thisP)->unk50, &((M730MGPLAYER *)thisP)->unk50);
    if (((M730MGPLAYER *)thisP)->unk50.y < lbl_1_bss_F8) {
        ((M730MGPLAYER *)thisP)->unk50.y = lbl_1_bss_F8;
        ((M730MGPLAYER *)thisP)->unk5C.y = 0.0f;
    }
    fn_1_286D4((M730MODELREC *)&((M730MGPLAYER *)thisP)->chr.ch.model, &((M730MGPLAYER *)thisP)->unk50);
    rot = lbl_1_rodata_5C4;
    rot.x = ((M730MGPLAYER *)thisP)->unk6C;
    rot.y = ((M730MGPLAYER *)thisP)->unk68;
    fn_1_28764((M730MODELREC *)&((M730MGPLAYER *)thisP)->chr.ch.model, &rot);
    actor = ((M730MGPLAYER *)thisP)->unk3C->actor;
    MgActorPosSet(actor, (HuVecF *)&((M730MGPLAYER *)thisP)->unk50);
    MgActorRotYSet(actor, ((M730MGPLAYER *)thisP)->unk68);
}


extern f32 lbl_1_bss_F4; /* half width of the field (x and z limits) */

#pragma dont_inline off
static f32 M730_ClampF(f32 v, f32 lo, f32 hi)
{
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

static f32 M730_MaxF(f32 a, f32 b)
{
    if (a > b) {
        return a;
    }
    return b;
}

/* Slot object, collision step: reads the position back from the MgActor, clamps it to the field (|x|, |z| <= bss_F4,
 * y >= bss_F8), pushes it back from the walls and writes the corrected position to the actor. Flag bit 4 = on the
 * floor, bit 3 = hit a wall; the velocity (+0x5C) becomes the distance moved this step. */
void fn_1_9558(u8 *thisP)
{
    Vec push;
    Vec np;
    Vec prev;
    MGACTOR *actor;
    u8 moved;

    prev = ((M730MGPLAYER *)thisP)->unk50;
    actor = ((M730MGPLAYER *)thisP)->unk3C->actor;
    MgActorPosGet(actor, (HuVecF *)&((M730MGPLAYER *)thisP)->unk50);
    MgActorRotYGet(actor, &((M730MGPLAYER *)thisP)->unk68);
    np.x = M730_ClampF(((M730MGPLAYER *)thisP)->unk50.x, -lbl_1_bss_F4, lbl_1_bss_F4);
    np.z = M730_ClampF(((M730MGPLAYER *)thisP)->unk50.z, -lbl_1_bss_F4, lbl_1_bss_F4);
    np.y = M730_MaxF(((M730MGPLAYER *)thisP)->unk50.y, lbl_1_bss_F8);
    ((M730BITS *)&((M730MGPLAYER *)thisP)->unk40)->b4 = np.y <= lbl_1_bss_F8;
    moved = 0;
    ((M730BITS *)&((M730MGPLAYER *)thisP)->unk40)->b3 = 0;
    if (np.x != ((M730MGPLAYER *)thisP)->unk50.x || np.z != ((M730MGPLAYER *)thisP)->unk50.z) {
        f64 dz = 0.1 * (np.z - ((M730MGPLAYER *)thisP)->unk50.z);
        f64 dx = 0.1 * (np.x - ((M730MGPLAYER *)thisP)->unk50.x);

        push.x = dx;
        push.y = 0.0f;
        push.z = dz;
        PSVECAdd(&push, &np, &np);
        actor->colGroundAttr |= 0x8000;
        ((M730BITS *)&((M730MGPLAYER *)thisP)->unk40)->b3 = 1;
        moved = 1;
    }
    if (np.y != ((M730MGPLAYER *)thisP)->unk50.y) {
        actor->colGroundAttr |= 0x4000;
        moved = 1;
    }
    if (moved) {
        ((M730MGPLAYER *)thisP)->unk50.x = np.x;
        ((M730MGPLAYER *)thisP)->unk50.y = np.y;
        ((M730MGPLAYER *)thisP)->unk50.z = np.z;
        MgActorPosSet(actor, (HuVecF *)&np);
    }
    PSVECSubtract(&((M730MGPLAYER *)thisP)->unk50, &prev, &((M730MGPLAYER *)thisP)->unk5C);
}


u8 fn_1_98A4(void *obj)
{
    return (((M730MGPLAYER *)obj)->unk40 >> 4) & 1;
}

s32 fn_1_384C(f32 *a, f32 *b)
{
    return a[1] < b[1];
}

/* Destructor of a holder of one heap object. */
void *fn_1_A64(void **thisP, s16 del)
{
    void *p;

    if (thisP != 0) {
        p = *thisP;
        if (p != 0) {
            if (p != 0) {
                fn_1_2856C(p, -1);
            }
            fn_1_1406C(p);
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

void fn_1_1224(M730TWEEN *t, f32 from, f32 to, s32 limit)
{
    t->limit = limit;
    t->count = 0;
    if (limit == 0) {
        t->cur = to;
        t->from = to;
        t->to = to;
    } else {
        t->cur = from;
        t->from = from;
        t->to = to;
    }
}

#pragma dont_inline on
void fn_1_11E0(M730TWEEN *t, f32 to, s32 limit)
{
    fn_1_1224(t, t->cur, to, limit);
}
#pragma dont_inline off

void fn_1_1484(u8 *thisP)
{
    u8 *obj;
    void *p;

    obj = thisP;
    p = *(void **)(obj + 0xC);
    fn_1_7004(p);
}

void fn_1_14C0(u8 *thisP)
{
    if (*(s32 *)(thisP + 0x10) != -1) {
        fn_1_7FCC(*(void **)(thisP + 4), *(s32 *)(thisP + 0x10));
        *(s32 *)(thisP + 0x10) = -1;
    }
}

extern f32 lbl_1_rodata_E0[][5];
#pragma dont_inline on

/* Random pick table: the weights of row `type` normalised to cumulative thresholds at +0xC..+0x18. */
u8 *fn_1_15A8(u8 *thisP, void *owner)
{
    f32 total;
    f32 acc;
    f32 *row;
    s32 i;
    s32 j;

    M730_AT(void *, thisP, 0) = lbl_1_data_D4;
    M730_AT(void *, thisP, 4) = owner;
    M730_AT(void *, thisP, 0) = lbl_1_data_98;
    M730_AT(s32, thisP, 8) = fn_1_2BDA8(owner);
    M730_AT(s32, thisP, 0x1C) = 0;
    row = lbl_1_rodata_E0[M730_AT(s32, thisP, 8)];
    total = 0.0f;
    for (i = 0; i < 5; i++) {
        total += row[i];
    }
    acc = 0.0f;
    for (j = 0; j < 4; j++) {
        acc += row[j] / total;
        ((f32 *)thisP)[j + 3] = acc;
    }
    return thisP;
}
#pragma dont_inline off


void *fn_1_16AC(M730VOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_98;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_D4;
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

void fn_1_1718(u8 *thisP)
{
    s32 v = fn_1_B90(1);
    *(s32 *)(thisP + 0x1C) = v;
}

void *fn_1_1944(M730VOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_218;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_22C;
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

void *fn_1_13E4(void *this_, s16 del)
{
    u8 *thisP = this_;

    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_AC;
        *(void **)(thisP + 8) = lbl_1_data_AC + 0x14;
        if (thisP + 0xC != 0) {
            fn_1_6F9C(*(void **)(thisP + 0xC), 1);
        }
        fn_1_1DFB8(thisP + 8, 0);
        if (thisP != 0) {
            *(void **)thisP = lbl_1_data_D4;
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

void *fn_1_1AA4(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_1F0;
        *(void **)(thisP + 8) = lbl_1_data_1F0 + 0x14;
        fn_1_1450C((M730VEC *)(thisP + 0x1C), -1);
        fn_1_1DFB8(thisP + 8, 0);
        if (thisP != 0) {
            *(void **)thisP = lbl_1_data_22C;
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

/* Centiseconds to seconds. */
f32 fn_1_4994(f32 v)
{
    f32 s = 100.0f * v;

    return (f32)(0.016666666666666666 * s);
}

/* Scene setup: sorts the 4 players (players[0] gets the 0x48 byte slot object, players[1..3] the three player objects)
 * and selects effect layer 3. */
void fn_1_513C(void *owner)
{
    s32 players[4];
    void *obj;

    fn_1_EDD4(players);
    obj = fn_1_13F6C(sizeof(M730PICKPLAYER));
    if (obj != 0) {
        obj = fn_1_7A58(obj, players[0]);
    }
    fn_1_8684(&players[1]);
    CharEffectLayerSet(3);
}

/* Game thread body: yield until the shell is ready, then until all pending requests are done. */


void *fn_1_5D04(M730VOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_35C;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_36C;
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

void fn_1_5D70(M730CBOWNER *thisP, s32 arg)
{
    register M730CBOWNER *owner = thisP;
    register s32 argv = arg;
    register void *target = owner->target;

    asm {
        mr r3, target
        mr r4, argv
        addi r12, owner, 0x4
        bl fn_1_13EF8
        nop
    }
}


#pragma dont_inline off
M730RUNSTATE *M730Game_Run(M730GAMEOBJ *thisP)
{
    return thisP->run;
}

void fn_1_5AC0(M730GAMEOBJ *thisP, M730MSG *msg)
{
    M730Game_Run(thisP)->started = 1;
    if (msg->type == 3) {
        M730Game_Run(thisP)->finishing = 1;
    }
}

void fn_1_5B00(M730GAMEOBJ *thisP)
{
    s32 *p = &M730Game_Run(thisP)->pending;

    *p = *p + 1;
}

void fn_1_5B30(M730GAMEOBJ *thisP)
{
    s32 *p = &M730Game_Run(thisP)->pending;

    if ((*p -= 1) < 0) {
        *p = 0;
    }
}


#pragma dont_inline on
u8 fn_1_27798(void)
{
    GAMESHELL *shell = ShellGet();
    u8 done = 0;

    if (!GMesStatGet(-1)) {
        u8 idle = shell->mode == 0;

        if (idle) {
            done = 1;
        }
    }
    return done;
}

#pragma dont_inline on
void fn_1_5A50(M730GAMEOBJ *thisP)
{
    while (!fn_1_27798()) {
        fn_1_2F8E0(thisP->thread, 0);
    }
    while (M730Game_Run(thisP)->pending > 0) {
        fn_1_2F8E0(thisP->thread, 0);
    }
}
#pragma dont_inline off

/* Entry point of the REL: creates the game object and hands it to the shell setup. */
void ObjectSetup(void)
{
    GAMESHELL *game = fn_1_13F6C(0x380);
    GAMESHELL *shell;

    if (game != 0) {
        game = (GAMESHELL *)fn_1_5254((M730GAMEOBJ *)((struct GameObj_s *)game));
    }
    shell = game;
    fn_1_27368(shell);
}

/* Per-run state: hooks the timer wrapper and the model controllers. */
#pragma dont_inline on
void *fn_1_5000(u8 *sub)
{
    lbl_1_bss_64 = sub;
    fn_1_12980();
    fn_1_12A9C(lbl_1_rodata_3E8, 1);
    return sub;
}
#pragma dont_inline off

/* Game object constructor: shell base, game thread, per-run state and four event callbacks. */
M730GAMEOBJ *fn_1_5254(M730GAMEOBJ *thisP)
{
    M730RUNSTATE *run;
    M730BOUND b;

    fn_1_27158((GAMESHELL *)thisP);
    fn_1_2F734(thisP->thread, 0x8000);
    thisP->vtbl = lbl_1_data_330;
    *(void **)thisP->thread = lbl_1_data_330 + 0x18;
    fn_1_1D870(thisP->broadcaster);
    fn_1_22800(&thisP->cbA, 0);
    fn_1_22800(&thisP->cbB, 1);
    run = fn_1_13F6C(0x44);
    if (run != 0) {
        fn_1_23618(run);
        run->base = lbl_1_bss_74 - lbl_1_bss_78;
        fn_1_2FDDC(&run->timer, 0);
        fn_1_5000(run->sub);
        run->pending = 0;
        run->started = 0;
        run->finishing = 0;
        fn_1_2FEC8(&run->timer, lbl_1_bss_78, 0, 0);
        fn_1_2FF80(&run->timer, 1, 1);
    }
    thisP->run = run;
    b.mfn = lbl_1_data_300;
    b.obj = thisP;
    fn_1_5BFC(&thisP->cbA, &b, 3);
    b.mfn = lbl_1_data_30C;
    b.obj = thisP;
    fn_1_5BFC(&thisP->cbA, &b, 4);
    b.mfn = lbl_1_data_318;
    b.obj = thisP;
    fn_1_5BFC(&thisP->cbB, &b, 0);
    b.mfn = lbl_1_data_324;
    b.obj = thisP;
    fn_1_5BFC(&thisP->cbB, &b, 1);
    return thisP;
}

void fn_1_6E28(void)
{
    lbl_1_bss_98 = fn_1_B64(5);
    lbl_1_bss_9C = fn_1_B90(30);
    lbl_1_bss_A0 = 0.27240694f;
}

/* Sets the camera motion attribute on the model. */
void fn_1_73C4(M730MODELREC *thisP)
{
    fn_1_285EC(thisP, 0x40000002);
}

extern M730DELEGATE lbl_1_data_45C;
extern u32 lbl_1_rodata_510[4];

/* Player slot object constructor (size 0x48): character model, spawn/target state machine (+0x3C) and the random pick
 * helper (+0x44, 0x20 byte one when the player is a COM, the 0x14 byte one otherwise). */
#pragma dont_inline on
u8 *fn_1_7A58(u8 *thisP, volatile s32 a)
{
    u8 *state;
    u8 *comPick;
    u8 *pick;
    u8 *sel;
    u8 *st2;
    u8 *sel2;

    fn_1_2BC14(thisP, a, 4);
    fn_1_234D0((u8 *)&((M730PICKPLAYER *)thisP)->obj, 0);
    fn_1_1DF9C((u8 *)&((M730PICKPLAYER *)thisP)->listener);
    ((M730PICKPLAYER *)thisP)->unk2C = lbl_1_data_4D0;
    (*(void **)&((M730PICKPLAYER *)thisP)->obj.vtbl) = lbl_1_data_4D0 + 8;
    ((M730PICKPLAYER *)thisP)->listener = lbl_1_data_4D0 + 0x18;
    ((M730PICKPLAYER *)thisP)->unk30 = lbl_1_data_45C;
    state = fn_1_13F6C(sizeof(M730FRASH));
    if (state != 0) {
        state = fn_1_9C30(state);
    }
    st2 = state;
    ((M730PICKPLAYER *)thisP)->unk3C = st2;
    ((M730BITS *)&((M730PICKPLAYER *)thisP)->unk40)->b7 = 0;
    ((M730BITS *)&((M730PICKPLAYER *)thisP)->unk40)->b6 = 0;
    ((M730BITS *)&((M730PICKPLAYER *)thisP)->unk40)->b5 = 1;
    ((M730BITS *)&((M730PICKPLAYER *)thisP)->unk40)->b4 = 0;
    if ((u8)fn_1_2BD7C(thisP)) {
        comPick = fn_1_13F6C(0x20);
        if (comPick != 0) {
            comPick = fn_1_15A8(comPick, thisP);
        }
        sel = comPick;
    } else {
        pick = fn_1_13F6C(0x14);
        if (pick != 0) {
            pick = fn_1_1310(pick, thisP);
        }
        sel = pick;
    }
    sel2 = sel;
    ((M730PICKPLAYER *)thisP)->unk44 = sel2;
    fn_1_28948((M730MODELREC *)&((M730PICKPLAYER *)thisP)->chr.ch.model, 3);
    fn_1_17D88((u8 *)&((M730PICKPLAYER *)thisP)->chr.ch, lbl_1_rodata_510, 4);
    fn_1_17E40(&((M730PICKPLAYER *)thisP)->chr.ch, 0xB00000, 0x40000001);
    fn_1_1E0A4((u8 *)&((M730PICKPLAYER *)thisP)->listener, 0);
    return thisP;
}
#pragma dont_inline off


/* Object with a virtual destructor at vtable +8. */
typedef struct M730DObj_s {
    struct M730DObjVtbl_s {
        /* 0x00 */ void *rtti[2];
        /* 0x08 */ struct M730DObj_s *(*dtor)(struct M730DObj_s *self, s32 del);
    } *vtbl;
} M730DOBJ;

/* Player slot destructor: the pick helper (+0x44, virtual dtor), the state object (+0x3C), then the base parts. */
u8 *fn_1_7C18(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        ((M730PICKPLAYER *)thisP)->unk2C = lbl_1_data_4D0;
        (*(void **)&((M730PICKPLAYER *)thisP)->obj.vtbl) = lbl_1_data_4D0 + 8;
        ((M730PICKPLAYER *)thisP)->listener = lbl_1_data_4D0 + 0x18;
        if ((u8 *)&((M730PICKPLAYER *)thisP)->unk44 != 0) {
            M730DOBJ *c = (*(M730DOBJ **)&((M730PICKPLAYER *)thisP)->unk44);

            if (c != 0) {
                c = c->vtbl->dtor(c, 1);
            }
        }
        if ((u8 *)&((M730PICKPLAYER *)thisP)->unk3C != 0) {
            fn_1_A250(((M730PICKPLAYER *)thisP)->unk3C, 1);
        }
        fn_1_1DFB8((u8 *)&((M730PICKPLAYER *)thisP)->listener, 0);
        fn_1_235AC((u8 *)&((M730PICKPLAYER *)thisP)->obj, 0);
        fn_1_2BC7C(thisP, 0);
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}


/* Runs the delegate at +0x30, then the follow-up. */
void fn_1_7D08(register void *thisP)
{
    asm {
        mr r3, thisP
        addi r12, thisP, 0x30
    }
    fn_1_13EF8();
    asm {
        nop
    }
    fn_1_7E28(thisP);
}

/* Slot object tick: flag bit 7 plays animation 0xB0001F then lets the state object run (A58C), bit 6 hands over to
 * B554, otherwise animation 0xAA0031. */
void fn_1_8320(u8 *thisP)
{
    u8 *st;
    u8 *st2;

    if (((M730BITS *)&((M730PICKPLAYER *)thisP)->unk40)->b7) {
        fn_1_17F10((u8 *)&((M730PICKPLAYER *)thisP)->chr.ch, 0xB0001F, (f32)fn_1_AE0(lbl_1_rodata_530), lbl_1_rodata_524, 0);
        st = ((M730PICKPLAYER *)thisP)->unk3C;
        fn_1_A58C(st);
    } else if (((M730BITS *)&((M730PICKPLAYER *)thisP)->unk40)->b6) {
        st2 = ((M730PICKPLAYER *)thisP)->unk3C;
        fn_1_B554(st2);
    } else {
        fn_1_17F10((u8 *)&((M730PICKPLAYER *)thisP)->chr.ch, 0xAA0031, (f32)fn_1_AE0(lbl_1_rodata_530), lbl_1_rodata_524, 0);
    }
}


#pragma dont_inline on
/* Flag (bit 4 of +0x40) set: starts the fade. */
void fn_1_8408(void *thisP)
{
    if (!((M730BITS *)&((M730PICKPLAYER *)thisP)->unk40)->b4) {
        ((M730BITS *)&((M730PICKPLAYER *)thisP)->unk40)->b4 = 1;
        fn_1_1E3BC(1, 0, 0.0f);
    }
}
#pragma dont_inline off

void fn_1_846C(void *thisP)
{
    if (((M730BITS *)&((M730PICKPLAYER *)thisP)->unk40)->b4) {
        ((M730BITS *)&((M730PICKPLAYER *)thisP)->unk40)->b4 = 0;
        fn_1_1E3BC(1, 1, 0.0f);
    }
}

/* State enter: plays sound 0x5E0, starts the fade and selects the next state. */
void fn_1_69A4(M730SMOBJ *thisP)
{
    fn_1_FF50(0x5E0);
    fn_1_1E3BC(1, 0, 0.0f);
    M730_SET_CB(thisP->cb18, lbl_1_data_394);
}

/* Calls virtual method 3 of the sub object at +0x44, then selects the next state. */
#pragma dont_inline on
void fn_1_7F04(void *thisP)
{
    void **sub = (*(void ***)&((M730PICKPLAYER *)thisP)->unk44);

    ((void (*)(void *))(*(void ***)sub)[3])(sub);
    M730_SET_CB(((M730PICKPLAYER *)thisP)->unk30, lbl_1_data_488);
}
#pragma dont_inline off

/* Fades with the group id of the s16 pointed to by +8 when the first field is 0 and the count is positive. */
void fn_1_7068(s16 *thisP)
{
    if (thisP[0] != 0 || thisP[2] <= 0) {
        return;
    }
    fn_1_1E3BC(2, **(s16 **)((u8 *)thisP + 8), 0.0f);
}

/* Frash state object destructor: five containers, the effect model, the two markers and the field model;
 * clears the singleton bss_2C. */
u8 *fn_1_A250(u8 *thisP, s16 del)
{
    void *eff;

    if (thisP != 0) {
        if ((u8 *)&((M730FRASH *)thisP)->unk60 != 0) {
            if ((u8 *)&((M730FRASH *)thisP)->unk60 != 0) {
                fn_1_E78C((M730VEC *)&((M730FRASH *)thisP)->unk60, 0);
            }
        }
        if ((u8 *)&((M730FRASH *)thisP)->unk54 != 0) {
            if ((u8 *)&((M730FRASH *)thisP)->unk54 != 0) {
                fn_1_E700((M730VEC *)&((M730FRASH *)thisP)->unk54, 0);
            }
        }
        if ((u8 *)&((M730FRASH *)thisP)->unk48 != 0) {
            if ((u8 *)&((M730FRASH *)thisP)->unk48 != 0) {
                if ((u8 *)&((M730FRASH *)thisP)->unk48 != 0) {
                    void **const *pp = &(*(void ***)&((M730FRASH *)thisP)->unk48.data);

                    if (*pp != 0) {
                        void ***qq = &(*(void ***)&((M730FRASH *)thisP)->unk48.data);
                        void **dd = *qq;

                        fn_1_1406C(dd);
                    }
                }
            }
        }
        if ((u8 *)&((M730FRASH *)thisP)->unk44 != 0) {
            eff = (*(void **)&((M730FRASH *)thisP)->unk44);
            if (eff != 0) {
                if (eff != 0) {
                    fn_1_2856C(eff, -1);
                }
                fn_1_1406C(eff);
            }
        }
        if ((u8 *)&((M730FRASH *)thisP)->unk38 != 0) {
            if ((u8 *)&((M730FRASH *)thisP)->unk38 != 0) {
                fn_1_E674((M730VEC *)&((M730FRASH *)thisP)->unk38, 0);
            }
        }
        if ((u8 *)&((M730FRASH *)thisP)->unk28 != 0) {
            fn_1_BF0C(((M730FRASH *)thisP)->unk28, 1);
        }
        if ((u8 *)&((M730FRASH *)thisP)->unk24 != 0) {
            fn_1_BF0C(((M730FRASH *)thisP)->unk24, 1);
        }
        fn_1_29DA8((M730MODEL2 *)thisP, 0);
        if (thisP != 0) {
            lbl_1_bss_2C = 0;
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}


/* Teardown: base cleanup, pending callback, then the two owned objects. */
#pragma dont_inline on
void fn_1_A3DC(u8 *thisP)
{
    register u8 *obj = thisP;

    fn_1_29A8C((M730MODELREC *)obj);
    if (fn_1_13E24(&((M730FRASH *)obj)->unk10)) {
        asm {
            mr r3, obj
            addi r12, obj, 0x10
            bl fn_1_13EF8
            nop
        }
    }
    fn_1_BFBC((*(void **)&((M730FRASH *)obj)->unk24));
    fn_1_BFBC((*(void **)&((M730FRASH *)obj)->unk28));
}
#pragma dont_inline on

/* Starts the next phase when no callback is pending and the done flag (bit 7 of +0x20) is clear. */
void fn_1_A514(u8 *thisP, s32 arg)
{
    if (!fn_1_13E24(&((M730FRASH *)thisP)->unk10) && !((M730BITS *)&((M730FRASH *)thisP)->unk20)->b7) {
        ((M730FRASH *)thisP)->unk1C = 0;
        fn_1_A758(thisP);
    }
}

extern M730DELEGATE lbl_1_data_5E8;

/* Timed sound event (id, delay in frames) of the frash state. */
typedef struct M730SndEv_s {
    /* 0x0 */ s32 id;
    /* 0x4 */ s32 delay;
} M730SNDEV;

/* Frash state, finish: loads the finish motion 0x6C0020, queues sound 0x5E9 at 0, 1.5, 1.083 and 1 s, switches to
 * the next state (data_5E8). */
void fn_1_A58C(u8 *thisP)
{
    M730SNDEV ev0;
    M730SNDEV ev1;
    M730SNDEV ev2;
    M730SNDEV ev3;

    fn_1_29F94((M730CHAR *)thisP, 0x6C0020, 0);
    ev0.id = 0x5E9;
    ev0.delay = 0;
    fn_1_D9D4((M730VEC *)&((M730FRASH *)thisP)->unk60, (*(M730SNDEV **)&((M730FRASH *)thisP)->unk60.data) + ((M730FRASH *)thisP)->unk60.count, 1, &ev0);
    ev1.id = 0x5E9;
    ev1.delay = (s32)fn_1_AE0(1.5);
    fn_1_D9D4((M730VEC *)&((M730FRASH *)thisP)->unk60, (*(M730SNDEV **)&((M730FRASH *)thisP)->unk60.data) + ((M730FRASH *)thisP)->unk60.count, 1, &ev1);
    ev2.id = 0x5E9;
    ev2.delay = (s32)fn_1_AE0(1.0833333333333333);
    fn_1_D9D4((M730VEC *)&((M730FRASH *)thisP)->unk60, (*(M730SNDEV **)&((M730FRASH *)thisP)->unk60.data) + ((M730FRASH *)thisP)->unk60.count, 1, &ev2);
    ev3.id = 0x5E9;
    ev3.delay = (s32)fn_1_AE0(1.0);
    fn_1_D9D4((M730VEC *)&((M730FRASH *)thisP)->unk60, (*(M730SNDEV **)&((M730FRASH *)thisP)->unk60.data) + ((M730FRASH *)thisP)->unk60.count, 1, &ev3);
    ((M730FRASH *)thisP)->unk34 = 1;
    fn_1_285EC((M730MODELREC *)thisP, 0x40000002);
    ((M730BITS *)&((M730FRASH *)thisP)->unk20)->b7 = 0;
    M730_SET_CB(((M730FRASH *)thisP)->unk10, lbl_1_data_5E8);
}


void fn_1_A758(u8 *thisP)
{
    fn_1_29F94((M730CHAR *)thisP, 0x6C0016, 0);
    M730_SET_CB(((M730FRASH *)thisP)->unk10, lbl_1_data_5F4);
}

void fn_1_C53C(u8 *thisP)
{
    fn_1_285EC((M730MODELREC *)thisP, 1);
    *(f32 *)(thisP + 0x1C) = 0.0f;
    *(f32 *)(thisP + 0x20) = 0.0f;
    *(f32 *)(thisP + 0x24) = 0.0f;
    *(f32 *)(thisP + 0x28) = 0.0f;
}

void fn_1_C5DC(M730MODELSET *set)
{
    u8 *thisP = (u8 *)set;

    fn_1_29468((M730MODELREC *)(thisP + 0x18), 0.0f);
    fn_1_285EC((M730MODELREC *)(thisP + 0x18), 0x40000002);
    fn_1_285EC((M730MODELREC *)(thisP + 0x18), 1);
    fn_1_285EC((M730MODELREC *)(thisP + 0x1A), 1);
    fn_1_FF50(0x5E7);
}

void fn_1_EA14(void)
{
    lbl_1_bss_108 = fn_1_B64(5);
    lbl_1_bss_10C = 0x708;
    lbl_1_bss_110 = 0.27240694f;
}

/* Slot object, reset: copies the spawn position (+0x44) to the current one (+0x50), sets the fall speed
 * (-1.5 or -3 times 100 depending on flag bit 5), clears the rotation and plays animation 0xB00000. */
void fn_1_91D4(u8 *thisP)
{
    f64 speed;
    f64 vy;

    fn_1_93D8(thisP);
    ((M730MGPLAYER *)thisP)->unk50.x = ((M730MGPLAYER *)thisP)->unk44.x;
    ((M730MGPLAYER *)thisP)->unk50.y = ((M730MGPLAYER *)thisP)->unk44.y;
    ((M730MGPLAYER *)thisP)->unk50.z = ((M730MGPLAYER *)thisP)->unk44.z;
    if (((M730BITS *)&((M730MGPLAYER *)thisP)->unk40)->b5) {
        speed = -1.5;
    } else {
        speed = -3.0;
    }
    vy = 100.0 * speed;
    ((M730MGPLAYER *)thisP)->unk50.z = vy;
    ((M730MGPLAYER *)thisP)->unk68 = 0.0f;
    ((M730MGPLAYER *)thisP)->unk6C = 0.0f;
    fn_1_181EC(&((M730MGPLAYER *)thisP)->chr.ch);
    ((M730MGPLAYER *)thisP)->unk5C.x = 0.0f;
    ((M730MGPLAYER *)thisP)->unk5C.y = 0.0f;
    ((M730MGPLAYER *)thisP)->unk5C.z = 0.0f;
    fn_1_17E40(&((M730MGPLAYER *)thisP)->chr.ch, 0xB00000, 0x40000001);
}


/* Removes the player, fades the model out and marks the object as gone (bit 7 of +0x40). */
void fn_1_93D8(u8 *thisP)
{
    MgPlayerDespawn(((M730MGPLAYER *)thisP)->unk3C);
    fn_1_288C8((M730MODELREC *)&((M730MGPLAYER *)thisP)->chr.ch.model, 1.0f);
    fn_1_181EC(&((M730MGPLAYER *)thisP)->chr.ch);
    ((M730BITS *)&((M730MGPLAYER *)thisP)->unk40)->b7 = 1;
}

/* Converts hundredths of a unit into frames (x / 100 * 60). */
s32 fn_1_EBEC(s32 x)
{
    return (s32)(0.016666666666666666 * (f64)(x * 100));
}

void fn_1_172F4(M730FOCUS *dst, M730FOCUS *src)
{
    dst->pos.x = src->pos.x;
    dst->pos.y = src->pos.y;
    dst->pos.z = src->pos.z;
    dst->w = src->w;
    dst->val = src->val;
    dst->flagA = (u8)src->flagA;
    dst->flagB = (u8)src->flagB;
}

/* Debug draw object teardown: frees the six element buffers. */
void fn_1_19900(M730DEBUG *d)
{
    fn_1_E95C((M730VEC *)&d->points);
    fn_1_1CC14((M730VEC *)&d->colors);
    fn_1_1CD14((M730VEC *)&d->lines);
    fn_1_1CE14((M730VEC *)&d->tris);
    fn_1_1CF14((M730VEC *)&d->spheres);
    fn_1_1D014((M730VEC *)&d->cylinders);
}


extern M730PTMF lbl_1_data_14D8; /* DrawCylinder */
extern M730PTMF lbl_1_data_14E4; /* DrawSphere */
extern M730PTMF lbl_1_data_14F0; /* SendTriangle */
extern M730PTMF lbl_1_data_14FC; /* SendLine */

/* Debug draw hook: alpha blended, depth tested, vertex coloured. Draws the cylinders and spheres (lit by the
 * material colour), then the triangles and lines from the indexed point / colour arrays, and clears the queues.
 * The per-element methods are called through member function pointers. */
void fn_1_19958(M730MODEL *model, Mtx mtx)
{
    M730DEBUG *d = *(M730DEBUG **)lbl_1_bss_34;
    GXColor amb = *(GXColor *)lbl_1_rodata_9B4;
    M730BOUND b;
    M730DBGCYL *cyl;
    M730DBGSPHERE *sph;
    M730DBGTRI *tri;
    M730DBGLINE *line;
    M730DBGCYL *cylEnd;
    M730DBGSPHERE *sphEnd;
    M730DBGTRI *triEnd;
    M730DBGLINE *lineEnd;

    PSMTXCopy(mtx, d->base);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetNumChans(1);
    GXSetChanAmbColor(GX_COLOR0A0, amb);
    GXSetChanCtrl(GX_COLOR0A0, GX_TRUE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT0, GX_DF_CLAMP, GX_AF_NONE);
    GXSetNumTevStages(1);
    GXSetNumTexGens(0);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetCullMode(GX_CULL_NONE);

    b.mfn = lbl_1_data_14D8;
    b.obj = d;
    cylEnd = (M730DBGCYL *)d->cylinders.data + d->cylinders.count;
    for (cyl = d->cylinders.data; cyl != cylEnd; cyl++) {
        register void *o = b.obj;
        register M730DBGCYL *e = cyl;
        register M730PTMF *mp = &b.mfn;

        asm {
            mr r3, o
            mr r4, e
            mr r12, mp
            bl fn_1_13EF8
            nop
        }
    }
    b.mfn = lbl_1_data_14E4;
    b.obj = d;
    sphEnd = (M730DBGSPHERE *)d->spheres.data + d->spheres.count;
    for (sph = d->spheres.data; sph != sphEnd; sph++) {
        register void *o = b.obj;
        register M730DBGSPHERE *e = sph;
        register M730PTMF *mp = &b.mfn;

        asm {
            mr r3, o
            mr r4, e
            mr r12, mp
            bl fn_1_13EF8
            nop
        }
    }
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
    GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
    GXSetArray(GX_VA_POS, d->points.data, sizeof(Vec));
    GXSetArray(GX_VA_CLR0, d->colors.data, sizeof(GXColor));
    DCStoreRangeNoSync(d->points.data, d->points.count * sizeof(Vec));
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT0, GX_DF_CLAMP, GX_AF_NONE);
    GXLoadPosMtxImm(mtx, GX_PNMTX0);
    if (d->tris.count != 0) {
        GXBegin(GX_TRIANGLES, GX_VTXFMT0, d->tris.count * 3);
        b.mfn = lbl_1_data_14F0;
        b.obj = d;
        triEnd = (M730DBGTRI *)d->tris.data + d->tris.count;
        for (tri = d->tris.data; tri != triEnd; tri++) {
            register void *o = b.obj;
            register M730DBGTRI *e = tri;
            register M730PTMF *mp = &b.mfn;

            asm {
                mr r3, o
                mr r4, e
                mr r12, mp
                bl fn_1_13EF8
                nop
            }
        }
    }
    if (d->lines.count != 0) {
        GXBegin(GX_LINES, GX_VTXFMT0, d->lines.count * 2);
        b.mfn = lbl_1_data_14FC;
        b.obj = d;
        lineEnd = (M730DBGLINE *)d->lines.data + d->lines.count;
        for (line = d->lines.data; line != lineEnd; line++) {
            register void *o = b.obj;
            register M730DBGLINE *e = line;
            register M730PTMF *mp = &b.mfn;

            asm {
                mr r3, o
                mr r4, e
                mr r12, mp
                bl fn_1_13EF8
                nop
            }
        }
    }
    fn_1_19900(d);
}
/* Destructor of a holder of one heap block. */
void *fn_1_25EF4(void **thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1406C(*thisP);
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
M730FOCUS *fn_1_17180(M730FOCUS *dst, M730FOCUS *src)
{
    fn_1_172F4(dst, src);
    fn_1_17570(dst);
    return dst;
}
#pragma dont_inline off

/* Bound member function pointer is set: any of its three words is non-zero. */
asm s32 fn_1_13E24(M730DELEGATE *m)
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

/* Two member function pointers differ. */
asm u8 fn_1_13E54(M730DELEGATE *a, M730DELEGATE *b)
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

void *fn_1_1F194(void *m_)
{
    return (u8 *)m_ + 4;
}

void *fn_1_1F1A0(void *m_)
{
    return (u8 *)m_ + 4;
}

/* Per-frame update: runs the callback at +0x30, then the active (bit 7 of +0x40) or idle step. */
void fn_1_8B58(void *thisP)
{
    register void *obj = thisP;

    asm {
        mr r3, obj
        addi r12, obj, 0x30
        bl fn_1_13EF8
        nop
    }
    if (((M730BITS *)&((M730MGPLAYER *)obj)->unk40)->b7) {
        fn_1_9478(obj);
    } else {
        fn_1_9558(obj);
    }
    fn_1_1229C(1, fn_1_2BD44(obj), &((M730MGPLAYER *)obj)->unk50);
}

/* Spawns the player at the object position and clears the despawned flag. */
void fn_1_9434(void *thisP)
{
    MgPlayerSpawn(((M730MGPLAYER *)thisP)->unk3C, &((M730MGPLAYER *)thisP)->unk50);
    ((M730BITS *)&((M730MGPLAYER *)thisP)->unk40)->b7 = 0;
}

void fn_1_14558(void *thisP, f32 x)
{
    fn_1_14A28((M730MODELREC *)((u8 *)thisP + 4), x);
    M730_AT(f32, thisP, 0x14) = 0.0f;
    M730_AT(f32, thisP, 0x18) = 0.0f;
    M730_AT(s32, thisP, 0x1C) = 0;
    M730_AT(s32, thisP, 0x20) = 0;
}

#pragma dont_inline on
void *fn_1_29C18(void *thisP, s32 arg)
{
    u8 *sub;

    fn_1_28108((M730MODELREC *)thisP, arg);
    sub = (u8 *)thisP + 4;
    *(s32 *)(sub + 0) = 0;
    *(s32 *)(sub + 4) = 0;
    *(s32 *)(sub + 8) = 0;
    return thisP;
}
#pragma dont_inline off

/* True when the model has no motion shift id. */
s32 fn_1_2A320(s16 *volatile p)
{
    s32 model = (s16)*p;

    return (s16)Hu3DMotionShiftIDGet((s16)model) < 0;
}

void fn_1_C5B0(M730MODELREC *m)
{
    fn_1_285B4(m, 1);
}

/* Player enters the play state: collides with mask 3, clears attribute 1 and starts the sub object. */
void fn_1_8C74(u8 *thisP)
{
    void **sub;
    MGPLAYER *player = ((M730MGPLAYER *)thisP)->unk3C;

    MgActorColMaskSet(M730_AT(MGACTOR *, player, 0x3C), 3);
    MgPlayerAttrReset(((M730MGPLAYER *)thisP)->unk3C, 1);
    sub = (*(void ***)&((M730MGPLAYER *)thisP)->unk70);
    ((void (*)(void *))(*(void ***)sub)[3])(sub);
    M730_SET_CB(((M730MGPLAYER *)thisP)->unk30, lbl_1_data_558);
}

/* Updates the sub object and reports the position when the player touches an attribute 0x200 area. */
void fn_1_8D10(u8 *thisP)
{
    void **sub = (*(void ***)&((M730MGPLAYER *)thisP)->unk70);

    ((void (*)(void *))(*(void ***)sub)[4])(sub);
    if (MgPlayerColAttrCheck(((M730MGPLAYER *)thisP)->unk3C, 0x200)) {
        void *game = lbl_1_bss_38;

        fn_1_664C(game, &((M730MGPLAYER *)thisP)->unk50);
    }
}

/* Passes the matrix on to the model (the sub model at +0x44 when bit 6 of +0x20 is set). */
#pragma dont_inline on
Mtx *fn_1_A454(u8 *thisP, Mtx *mtx)
{
    if (!((M730BITS *)&((M730FRASH *)thisP)->unk20)->b6) {
        fn_1_28B9C((M730MODELREC *)thisP, lbl_1_data_5E0, (f32 (*)[4])mtx);
    } else {
        void *sub = (*(void **)&((M730FRASH *)thisP)->unk44);

        fn_1_28B9C((M730MODELREC *)sub, lbl_1_data_5E0, (f32 (*)[4])mtx);
    }
    return mtx;
}
#pragma dont_inline off

/* Hides the object: base cleanup, model off, both owned buffers released. */
#pragma dont_inline on
void fn_1_B4C8(u8 *thisP)
{
    fn_1_B6EC(thisP);
    fn_1_285B4((M730MODELREC *)thisP, 1);
    fn_1_C5B0((*(M730MODELREC **)&((M730FRASH *)thisP)->unk24));
    fn_1_C5B0((*(M730MODELREC **)&((M730FRASH *)thisP)->unk28));
    fn_1_285EC(((M730FRASH *)thisP)->unk44, 1);
    ((M730BITS *)&((M730FRASH *)thisP)->unk20)->b6 = 1;
}
#pragma dont_inline off

/* Counts the fuse down; when it runs out the object resets and switches to its next state. */
void fn_1_8EEC(u8 *thisP)
{
    ((M730MGPLAYER *)thisP)->unk5C.y -= lbl_1_bss_E0;
    ((M730MGPLAYER *)thisP)->unk6C -= (f32)fn_1_9ADC(0x2D0);
    if (((M730MGPLAYER *)thisP)->unk5C.y <= 0.0f) {
        fn_1_18234(&((M730MGPLAYER *)thisP)->chr.ch);
        ((M730MGPLAYER *)thisP)->unk5C.x = 0.0f;
        ((M730MGPLAYER *)thisP)->unk5C.y = 0.0f;
        ((M730MGPLAYER *)thisP)->unk5C.z = 0.0f;
        M730_SET_CB(((M730MGPLAYER *)thisP)->unk30, lbl_1_data_570);
    }
}

/* Player eliminated: registers the slot as a winner (bit 5 of +0x40) or sets attribute 2, then locks the actor. */
void fn_1_8FF0(u8 *thisP)
{
    if (((M730BITS *)&((M730MGPLAYER *)thisP)->unk40)->b5) {
        fn_1_275F0(((M730MGPLAYER *)thisP)->chr.slot);
    } else {
        MgPlayerAttrSet(((M730MGPLAYER *)thisP)->unk3C, 2);
    }
    MgActorColMaskSet(M730_AT(MGACTOR *, ((M730MGPLAYER *)thisP)->unk3C, 0x3C), 1);
    MgPlayerAttrSet(((M730MGPLAYER *)thisP)->unk3C, 1);
    fn_1_1E3BC(1, 0, 0.0f);
    M730_SET_CB(((M730MGPLAYER *)thisP)->unk30, lbl_1_data_57C);
}

/* Bomb object constructor (size 0x44): model 0x6C0022 with its hook model (+0x30) and an effect model (+0x34). */
u8 *fn_1_0(u8 *thisP)
{
    f64 d1000;
    f64 d100;
    u8 *a;
    u8 *b;

    fn_1_234D0(thisP, 4);
    fn_1_29C18((u8 *)&((M730CHARCTRL *)thisP)->mdl, 0x6C0022);
    (*(void **)&((M730CHARCTRL *)thisP)->obj.vtbl) = lbl_1_data_40;
    ((M730CHARCTRL *)thisP)->unk20 = lbl_1_rodata_778;
    ((M730BITS *)&((M730CHARCTRL *)thisP)->unk2C)->b7 = 1;
    a = fn_1_13F6C(2);
    if (a != 0) {
        a = (u8 *)fn_1_28108((M730MODELREC *)a, 0x6C0026);
    }
    ((M730CHARCTRL *)thisP)->unk30 = a;
    b = fn_1_13F6C(2);
    if (b != 0) {
        b = (u8 *)fn_1_28108((M730MODELREC *)b, 0x6C0027);
    }
    ((M730CHARCTRL *)thisP)->unk34 = b;
    fn_1_28948(&((M730CHARCTRL *)thisP)->mdl, 2);
    fn_1_29E34((M730MODEL2 *)&((M730CHARCTRL *)thisP)->mdl.model, 0x6C0025);
    fn_1_29F94((M730CHAR *)&((M730CHARCTRL *)thisP)->mdl.model, 0x6C0025, 0x40000001);
    fn_1_28948((*(M730MODELREC **)&((M730CHARCTRL *)thisP)->unk30), 4);
    fn_1_285B4(((M730CHARCTRL *)thisP)->unk30, 0x40000001);
    fn_1_29B2C(&((M730CHARCTRL *)thisP)->mdl, lbl_1_data_0, (*(M730MODELREC **)&((M730CHARCTRL *)thisP)->unk30)->model);
    fn_1_28948((*(M730MODELREC **)&((M730CHARCTRL *)thisP)->unk34), 4);
    fn_1_285B4(((M730CHARCTRL *)thisP)->unk34, 0x40000002);
    fn_1_285B4(((M730CHARCTRL *)thisP)->unk34, 1);
    d100 = 100.0;
    d1000 = 1000.0;
    ((M730CHARCTRL *)thisP)->unk38.x = 0.0f;
    ((M730CHARCTRL *)thisP)->unk38.y = d1000;
    ((M730CHARCTRL *)thisP)->unk38.z = d100;
    fn_1_286D4(&((M730CHARCTRL *)thisP)->mdl, &((M730CHARCTRL *)thisP)->unk38);
    return thisP;
}


/* Destructor of the character controller: releases the two owned objects, the model hook and the base. */
void *fn_1_204(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        (*(void **)&((M730CHARCTRL *)thisP)->obj.vtbl) = lbl_1_data_40;
        if ((u8 *)&((M730CHARCTRL *)thisP)->unk34 != 0) {
            void *p = (*(void **)&((M730CHARCTRL *)thisP)->unk34);

            if (p != 0) {
                if (p != 0) {
                    fn_1_2856C(p, -1);
                }
                fn_1_1406C(p);
            }
        }
        if ((u8 *)&((M730CHARCTRL *)thisP)->unk30 != 0) {
            void *p = (*(void **)&((M730CHARCTRL *)thisP)->unk30);

            if (p != 0) {
                if (p != 0) {
                    fn_1_2856C(p, -1);
                }
                fn_1_1406C(p);
            }
        }
        fn_1_29DA8((M730MODEL2 *)&((M730CHARCTRL *)thisP)->mdl.model, 0);
        fn_1_235AC(thisP, 0);
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

/* Starts the idle motion at a random speed and picks the random idle length (frames). */
void fn_1_784(u8 *thisP)
{
    M730MODELREC *model = &((M730SLOT *)thisP)->mdl;

    fn_1_29F94((M730CHAR *)model, 0x6C0023, 0x40000001);
    fn_1_29468(model, fn_1_2CCA0(fn_1_29674(model)));
    ((M730SLOT *)thisP)->unk2C = (s32)fn_1_AF4(fn_1_2CCD8(1.0f, 10.0f));
    ((M730SLOT *)thisP)->unk34 = 0.0f;
    M730_SET_CB(((M730SLOT *)thisP)->unk20, lbl_1_data_18);
}

/* Deletes the object through its virtual destructor when the model is finished. */
void fn_1_558(u8 *thisP)
{
    void *obj;
    void *motion;

    motion = M730_AT(void *, thisP, 0x34);
    if (fn_1_298B8(motion)) {
        obj = thisP;
        if (obj != 0) {
            obj = ((void *(*)(void *, s32))((M730OBJ *)obj)->vtbl[2])(obj, 1); /* vtable at +8 */
        }
    }
}

/* Idle update: counts finished motion loops, then picks a new idle motion and length when the count runs out. */
void fn_1_94C(u8 *thisP)
{
    f32 t = fn_1_29588((M730MODELREC *)(thisP + 0x10));

    if (t < M730_AT(f32, thisP, 0x34)) {
        M730_AT(s32, thisP, 0x30)--;
    }
    M730_AT(f32, thisP, 0x34) = t;
    if (M730_AT(s32, thisP, 0x30) <= 0) {
        s32 n;

        fn_1_29F94((M730CHAR *)(thisP + 0x10), 0x6C0023, 0x40000001);
        fn_1_29468((M730MODELREC *)(thisP + 0x10), fn_1_2CCA0(fn_1_29674((M730MODELREC *)(thisP + 0x10))));
        n = (s32)fn_1_AF4(fn_1_2CCD8(1.0f, 10.0f));
        M730_AT(s32, thisP, 0x2C) = n;
        M730_AT(f32, thisP, 0x34) = 0.0f;
        M730_SET_CB(M730_AT(M730DELEGATE, thisP, 0x20), lbl_1_data_18);
    }
}

/* Hides the controller: releases the owned object, parks the second model and plays the pop sound. */
#pragma dont_inline on
void fn_1_458(u8 *thisP)
{
    M730MODELREC *m1;
    M730MODELREC *m2;
    M730MODELREC *m3;

    fn_1_285B4((M730MODELREC *)(thisP + 0x10), 1);
    fn_1_29B6C((M730MODELREC *)(thisP + 0x10));
    if (M730_AT(void *, thisP, 0x30) != NULL) {
        void *p = M730_AT(void *, thisP, 0x30);

        if (p != 0) {
            if (p != 0) {
                fn_1_2856C(p, -1);
            }
            fn_1_1406C(p);
        }
        M730_AT(void *, thisP, 0x30) = 0;
    }
    m1 = M730_AT(M730MODELREC *, thisP, 0x34);
    fn_1_285EC(m1, 0x40000002);
    m2 = M730_AT(M730MODELREC *, thisP, 0x34);
    fn_1_285EC(m2, 1);
    m3 = M730_AT(M730MODELREC *, thisP, 0x34);
    fn_1_286D4(m3, (Vec *)(thisP + 0x38));
    fn_1_111DC(1, 0x323, (Vec *)(thisP + 0x38));
    M730_SET_CB(M730_AT(M730DELEGATE, thisP, 0x20), lbl_1_data_C);
}
#pragma dont_inline off

extern M730DELEGATE lbl_1_data_50;
extern f32 lbl_1_rodata_98;
extern M730POSE lbl_1_rodata_60[2];

/* Camera object (size 0x20C, singleton bss_1C): two look-at cameras, a camera motion and a state delegate. */
struct M730CamObj_s {
    /* 0x000 */ void *base[2]; /* object list link (next, prev) */
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ M730LOOK look;
    /* 0x034 */ void *vtbl34;
    /* 0x038 */ M730DELEGATE cb;
    /* 0x044 */ M730CAMMOTION motion;
    /* 0x060 */ M730TWEEN tween;
    /* 0x074 */ M730LOOK look2;
};

/* Camera object constructor: registers the singleton, creates camera 1 and sets both look-at poses. */
M730CAMOBJ *fn_1_B98(M730CAMOBJ *thisP)
{
    lbl_1_bss_1C = (M730MODELSET *)thisP;
    fn_1_234D0(thisP, 1);
    fn_1_1DF9C(&thisP->vtbl34);
    thisP->vtbl = lbl_1_data_74;
    thisP->vtbl34 = lbl_1_data_74 + 0x10;
    thisP->cb = lbl_1_data_50;
    fn_1_1762C(&thisP->motion, 0x6C0000, 1);
    fn_1_11E0(&thisP->tween, lbl_1_rodata_98, 0);
    fn_1_1D11C(&thisP->look2);
    Hu3DCameraCreate(1);
    Hu3DBGColorSet(0, 0, 0);
    fn_1_16D84(&thisP->look, &lbl_1_rodata_60[0]);
    fn_1_16D84(&thisP->look2, &lbl_1_rodata_60[1]);
    fn_1_1E0A4(&thisP->vtbl34, 0);
    return thisP;
}


/* Destructor of the camera object: tears down the camera motion sub object (+0x44), clears the singleton. */
void *fn_1_C98(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        ((M730CAMOBJ *)thisP)->vtbl = lbl_1_data_74;
        ((M730CAMOBJ *)thisP)->vtbl34 = lbl_1_data_74 + 0x10;
        fn_1_176C4((u8 *)&((M730CAMOBJ *)thisP)->motion, -1);
        fn_1_1DFB8((u8 *)&((M730CAMOBJ *)thisP)->vtbl34, 0);
        fn_1_235AC(thisP, 0);
        if (thisP != 0) {
            lbl_1_bss_1C = 0;
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

void fn_1_D3C(register u8 *obj)
{
    asm {
        mr r3, obj
        addi r12, obj, 0x38
    }
    fn_1_13EF8();
    asm {
        nop
    }
    fn_1_15688((M730CAMENT *)(obj + 0x10), 1);
    fn_1_F5C(obj);
    fn_1_1D180(obj + 0x74, 0, 1);
}

/* Message handler: 0 starts the camera, 2 begins the 0.6 second blend. */
void fn_1_D98(u8 *thisP, M730MSG *msg)
{
    switch (msg->type) {
    case 0:
        fn_1_E40(thisP);
        break;
    case 2:
        fn_1_1224(&((M730CAMOBJ *)thisP)->tween, 10.0f, 0.0f, (s32)fn_1_AE0(0.6));
        break;
    case 1:
    default:
        break;
    }
}

void fn_1_E40(u8 *thisP)
{
    fn_1_17754(&((M730CAMOBJ *)thisP)->motion, 1);
    fn_1_1E3BC(1, 0, 0.0f);
    M730_SET_CB(((M730CAMOBJ *)thisP)->cb, lbl_1_data_5C);
}

void fn_1_EC4(u8 *thisP)
{
    fn_1_156C8((M730CAMENT *)&((M730CAMOBJ *)thisP)->look.pos.x, 1);
    if (!fn_1_17890(&((M730CAMOBJ *)thisP)->motion)) {
        fn_1_1E3BC(1, 1, 0.0f);
        M730_SET_CB(((M730CAMOBJ *)thisP)->cb, lbl_1_data_68);
    }
}

/* Controller constructor: remembers the owner and creates the 8 byte channel object. */
void *fn_1_1310(u8 *thisP, u8 *owner)
{
    void *chan;

    *(void **)thisP = lbl_1_data_D4;
    *(u8 **)(thisP + 4) = owner;
    fn_1_1DF9C(thisP + 8);
    *(void **)thisP = lbl_1_data_AC;
    *(void **)(thisP + 8) = lbl_1_data_AC + 0x14;
    chan = fn_1_13F6C(8);
    if (chan != 0) {
        chan = fn_1_6EF0(chan, *(s32 *)M730_AT(u8 *, thisP, 4), fn_1_2BCDC(M730_AT(void *, thisP, 4)));
    }
    M730_AT(void *, thisP, 0xC) = chan;
    M730_AT(s32, thisP, 0x10) = -1;
    fn_1_1E0A4(thisP + 8, 0);
    fn_1_1E0A4(thisP + 8, 2);
    return thisP;
}

/* Message handler: kind 2 stores the request id unless busy, kind 0 with a value of 3 to 5 pokes the channel. */
void fn_1_1508(u8 *thisP, s32 *msg)
{
    if (msg[0] == 2) {
        if (!fn_1_A4D8(M730_AT(M730CHAR *, M730_AT(u8 *, thisP, 4), 0x3C))) {
            M730_AT(s32, thisP, 0x10) = msg[1];
        }
    } else if (msg[0] == 0) {
        if (msg[1] < 6 && msg[1] >= 3) {
            fn_1_7044((s32)M730_AT(void *, thisP, 0xC));
        }
    }
}

void fn_1_74C(register M730MARK *thisP)
{
    asm {
        mr r3, thisP
        addi r12, thisP, 0x20
    }
    fn_1_13EF8();
    asm {
        nop
    }
}

void fn_1_6924(register M730MARK *thisP)
{
    asm {
        mr r3, thisP
        addi r12, thisP, 0x18
    }
    fn_1_13EF8();
    asm {
        nop
    }
}

void fn_1_82E4(M730PICKPLAYER *thisP)
{
    M730PICKPLAYER *s = thisP;
    u8 *p = s->unk3C;

    fn_1_B4C8(p);
}

void fn_1_1BAC(register M730LOOK *look)
{
    asm {
        mr r3, look
        addi r12, look, 0xC
    }
    fn_1_13EF8();
    asm {
        nop
    }
    fn_1_14840((ANGLEOBJ *)((u8 *)look + 0x1C), M730_AT(MGPLAYER *, M730_AT(u8 *, look, 4), 0x3C));
}

/* Transforms the local offset at +8 by the matrix and keeps the resulting z. */
void fn_1_402C(M730LOOK *look, Mtx mtx)
{
    Vec out;

    PSMTXMultVec(mtx, (Vec *)((u8 *)look + 8), &out);
    M730_AT(f32, look, 4) = out.z;
}

/* Unlinks a node from the singly linked list headed by bss_130 (next pointer at +0x18). */
void fn_1_17590(void *node)
{
    void **p = &lbl_1_bss_130;

    while (*p != node) {
        p = (void **)((u8 *)*p + 0x18);
    }
    *p = *(void **)((u8 *)node + 0x18);
}

/* Game object destructor (vtable 0x08): per-run state, callback tables, broadcaster, thread, shell base. */
M730GAMEOBJ *fn_1_55CC(M730GAMEOBJ *thisP, s16 del)
{
    M730RUNSTATE *run;

    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_330;
        *(void **)thisP->thread = lbl_1_data_330 + 0x18;
        if (&thisP->run != 0) {
            run = thisP->run;
            if (run != 0) {
                fn_1_504C(run->sub, -1);
                fn_1_2FE74(&run->timer, -1);
                fn_1_23728(run, -1);
                fn_1_1406C(run);
            }
        }
        fn_1_22894(&thisP->cbB, -1);
        fn_1_22894(&thisP->cbA, -1);
        fn_1_1D944(thisP->broadcaster, -1);
        fn_1_2F7B0(thisP->thread, 0);
        fn_1_271DC((GAMESHELL *)thisP, 0);
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}


/* Scene start: seeds the random generator, creates the scene objects and plays the start sound. */
void fn_1_56BC(M730GAMEOBJ *thisP)
{
    u8 *sub = thisP->run->sub;

    fn_1_2CBC4(OSGetTick());
    fn_1_50B4(sub);
    fn_1_50F8(sub);
    fn_1_513C(sub);
    fn_1_10030(0);
    fn_1_FFA0(0x68, 0x7F, 2959.6958f, 2213.6797f);
}

extern void fn_1_30070(void *timer, s32 arg);
extern void fn_1_30124(void *timer);

/* The game script, run on the game thread (one resume per frame): fade in, countdown, play until the scene reports
 * done, then the result screen, jingle and an endless yield (the shell ends the minigame from the om object). */
void fn_1_5788(M730GAMEOBJ *game)
{
    s32 *pre;
    void *timer;
    u8 start;
    M730RUNSTATE *st3;
    s32 jingle;
    int bgm;
    M730RUNSTATE *st1;
    M730RUNSTATE *st2;

    st1 = game->run;
    pre = &st1->base;
    st2 = game->run;
    timer = &st2->timer;
    fn_1_27A74();
    while ((u8)WipeStatGet()) {
        fn_1_2F8E0(game->thread, 0);
    }
    fn_1_1E3BC(0, 0, 0.0f);
    fn_1_5A50(game);
    bgm = HuAudBGMPlay(0x3B);
    fn_1_276D8();
    fn_1_5A50(game);
    fn_1_1E3BC(0, 1, 0.0f);
    while (!(u8)fn_1_5920(game)) {
        start = 0;
        if (*pre > 0) {
            if ((*pre -= 1) == 0) {
                start = 1;
            }
        }
        if (start) {
            fn_1_30070(timer, 1);
        }
        fn_1_2F8E0(game->thread, 0);
    }
    if (*pre <= 0) {
        fn_1_30124(timer);
    }
    HuAudSStreamFadeOut(bgm, 1000);
    fn_1_27738();
    fn_1_5A50(game);
    fn_1_59AC(game);
    fn_1_5A50(game);
    fn_1_1E3BC(0, 7, 0.0f);
    fn_1_27814();
    st3 = game->run;
    if (st3->started) {
        jingle = 0x68;
    } else {
        jingle = 0x6A;
    }
    HuAudJinglePlay(jingle);
    fn_1_5A50(game);
    fn_1_27ACC();
    for (;;) {
        fn_1_2F8E0(game->thread, -1);
    }
}


/* True while the round is still running: the timer has not finished (or the start flag is set). */
s32 fn_1_5920(M730GAMEOBJ *thisP)
{
    M730RUNSTATE *run = thisP->run;
    u8 done = fn_1_301BC(&run->timer);
    s32 running;

    if (done) {
        fn_1_1E3BC(0, 5, 0.0f);
    }
    running = 1;
    if (!done && !thisP->run->started) {
        running = 0;
    }
    return running;
}

/* Scene end: once the finishing flag is set, reports to the shell and lets the thread run one last step. */
void fn_1_59AC(M730GAMEOBJ *thisP)
{
    if (thisP->run->finishing) {
        fn_1_27AF4(thisP != 0 ? thisP->thread : 0);
        fn_1_1E3BC(0, 6, 0.0f);
        fn_1_2F8E0(thisP->thread, 0);
        fn_1_27B54(thisP != 0 ? thisP->thread : 0);
    }
}

/* Creates one spawn slot object for each of the model's null1..null16 locators. */
void fn_1_63C4(u8 *thisP)
{
    char name[8];
    Vec pos;
    s32 i;
    void *slot;

    fn_1_29A8C(&((M730BOARD *)thisP)->unk14);
    for (i = 1; i <= 16; i++) {
        sprintf(name, lbl_1_data_38C, i);
        fn_1_29418(&((M730BOARD *)thisP)->unk14, name, &pos);
        slot = fn_1_13F6C(sizeof(M730SLOT));
        if (slot != 0) {
            slot = fn_1_5D0(slot, &pos);
        }
    }
}

/* Rebuilds the list of slot indices whose object is not disabled (bit 6 of +0x14). */
void fn_1_686C(u8 *thisP)
{
    M730INTVEC *list = &((M730BOARD *)thisP)->unk30;
    u32 i;

    list->count = 0;
    for (i = 0; i < (*(u32 *)&((M730BOARD *)thisP)->unk24.count); i++) {
        if (!fn_1_7638((*(void ***)&((M730BOARD *)thisP)->unk24.data)[i])) {
            fn_1_44D4(list, list->data + list->count, 1, (s32 *)&i);
        }
    }
}

/* Shadow object of the tile model (CShadow in shadow.c, size 0x1C4); the base object's vtable sits at +8. */
typedef struct M730ShadowObj_s {
    /* 0x000 */ void *node[2]; /* object list link (next, prev) */
    /* 0x008 */ void **vtbl8;
    /* 0x00C */ u8 rest[0x1C4 - 0xC];
} M730SHADOWOBJ;

/* Light position handed to the shadow: position, w. */
typedef struct M730ShadowLight_s {
    /* 0x0 */ f32 x;
    /* 0x4 */ f32 y;
    /* 0x8 */ f32 z;
    /* 0xC */ f32 w;
} M730SHADOWLIGHT;

extern M730SHADOWOBJ *fn_1_2DB44(M730SHADOWOBJ *s, u16 camBit, Vec *dir, f32 fovDeg);
extern M730SHADOWOBJ *fn_1_2DD5C(M730SHADOWOBJ *s, s16 del);
extern void fn_1_2E1A8(M730SHADOWOBJ *s, M730SHADOWLIGHT *light, u16 mask);
extern Vec lbl_1_rodata_430;

/* Builds the 4 corner lights of the tile shadow and registers them. */
void fn_1_6464(u8 *thisP)
{
    M730SHADOWOBJ sh;
    M730SHADOWLIGHT lights[4];
    Vec dir;
    M730SHADOWOBJ *p;
    s32 j;

    fn_1_28A6C(&((M730BOARD *)thisP)->unk14, 0);
    dir = lbl_1_rodata_430;
    fn_1_2DB44(&sh, 1, &dir, 5.0f);
    for (j = 0; j < 4; j++) {
        M730SHADOWLIGHT *l = &lights[j];
        f64 zd = (j / 2 != 0 ? 8 : -8) * 100;
        f64 xd = (j % 2 != 0 ? 12 : -12) * 100;

        l->x = xd;
        l->y = 0.0f;
        l->z = zd;
        l->w = 50.0f;
        fn_1_2E1A8(&sh, l, 0xFFFF);
    }
    p = &sh;
    ((void (*)(M730SHADOWOBJ *))p->vtbl8[3])(p);
    fn_1_2DD5C(&sh, -1);
}


/* A slot was hit: finds the slot containing the position and counts down the remaining slots. */
void fn_1_664C(u8 *thisP, void *pos)
{
    void **it = (*(void ***)&((M730BOARD *)thisP)->unk24.data);
    void **end = it + (*(u32 *)&((M730BOARD *)thisP)->unk24.count);

    for (; it != end; it++) {
        if (fn_1_749C(*it, pos)) {
            if (--((M730BOARD *)thisP)->unk3C <= 0) {
                fn_1_1E3BC(0, 3, 0.0f);
            }
            break;
        }
    }
}

/* Slot object constructor: loads the model with two motions, places it at pos facing the centre line and starts idling. */


/* Activates the slot once its model is ready; returns 1 when active. */


/* Slot object constructor: loads the model with two motions, places it at pos facing the centre line and starts idling. */
void *fn_1_5D0(u8 *thisP, Vec *pos)
{
    fn_1_234D0(thisP, 3);
    fn_1_29C18((u8 *)&((M730SLOT *)thisP)->mdl, 0x6C0022);
    (*(void **)&((M730SLOT *)thisP)->obj.vtbl) = &lbl_1_data_30;
    ((M730SLOT *)thisP)->unk2C = 0;
    ((M730SLOT *)thisP)->unk30 = 0;
    ((M730SLOT *)thisP)->unk34 = 0.0f;
    fn_1_29E34((M730MODEL2 *)&((M730SLOT *)thisP)->mdl.model, 0x6C0023);
    fn_1_29E34((M730MODEL2 *)&((M730SLOT *)thisP)->mdl.model, 0x6C0024);
    fn_1_28948(&((M730SLOT *)thisP)->mdl, 0);
    fn_1_286D4(&((M730SLOT *)thisP)->mdl, pos);
    fn_1_287F4(&((M730SLOT *)thisP)->mdl, (f32)(180.0 * (atan2(-pos->x, 300.0f - pos->z) / 3.141592653589793)));
    fn_1_784(thisP);
    return thisP;
}

/* Activates the slot once its model is ready; returns 1 when active. */
u8 fn_1_73F4(u8 *thisP)
{
    if (M730_BITS(thisP, 0x14)->b7) {
        return 1;
    }
    if (!fn_1_298B8(thisP)) {
        return 0;
    }
    M730_BITS(thisP, 0x14)->b7 = 1;
    fn_1_285EC((M730MODELREC *)thisP, 0x40000004);
    fn_1_29468((M730MODELREC *)thisP, 0.0f);
    fn_1_285B4(thisP, 0x40000002);
    return 1;
}

/* Message handler of the player object: 1 starts, 3 to 5 report hits to the owner, 6 and 7 end the round. */
void fn_1_7D48(u8 *thisP, M730MSG *msg)
{
    switch (msg->type) {
    case 1:
        fn_1_7F04(thisP);
        break;
    case 4:
        ((M730BITS *)&((M730PICKPLAYER *)thisP)->unk40)->b7 = 1;
        fn_1_275F0(((M730PICKPLAYER *)thisP)->chr.slot);
        fn_1_81F4((M730PICKPLAYER *)thisP);
        break;
    case 3:
        ((M730BITS *)&((M730PICKPLAYER *)thisP)->unk40)->b6 = 1;
        fn_1_A578((*(void **)&((M730PICKPLAYER *)thisP)->unk3C));
        fn_1_81F4((M730PICKPLAYER *)thisP);
        break;
    case 5:
        fn_1_A578((*(void **)&((M730PICKPLAYER *)thisP)->unk3C));
        fn_1_81F4((M730PICKPLAYER *)thisP);
        break;
    case 6:
        fn_1_82E4((M730PICKPLAYER *)thisP);
        break;
    case 7:
        fn_1_8320(thisP);
        break;
    }
}

/* Updates the carried object and sets the model matrix (raised and turned when bit 5 of +0x40 is set). */
void fn_1_7E28(u8 *thisP)
{
    Mtx n;
    Mtx m;

    fn_1_A3DC(((M730PICKPLAYER *)thisP)->unk3C);
    if (((M730BITS *)&((M730PICKPLAYER *)thisP)->unk40)->b5) {
        fn_1_A454(((M730PICKPLAYER *)thisP)->unk3C, (Mtx *)n);
        PSMTXRotRad(m, 'y', 3.1415927f);
        PSMTXTransApply(m, m, 0.0f, -20.0f, 0.0f);
        PSMTXConcat(n, m, m);
    } else {
        PSMTXIdentity(m);
    }
    fn_1_28B34((M730MODELREC *)&((M730PICKPLAYER *)thisP)->chr.ch.model, m);
}

/* Controller constructor (second kind): owner, copied defaults, mode id and the 1 second angle helper. */
void *fn_1_19B8(u8 *thisP, u8 *owner)
{
    *(void **)thisP = lbl_1_data_22C;
    M730_AT(u8 *, thisP, 4) = owner;
    fn_1_1DF9C(thisP + 8);
    *(void **)thisP = lbl_1_data_1F0;
    *(void **)(thisP + 8) = lbl_1_data_1F0 + 0x14;
    M730_AT(Vec, thisP, 0xC) = *(Vec *)lbl_1_data_E8;
    M730_AT(s32, thisP, 0x18) = fn_1_2BDA8(owner);
    fn_1_14478((ANGLEOBJ *)(thisP + 0x1C), 1, 0.0f);
    M730_AT(s32, thisP, 0x40) = -1;
    M730_AT(u8 *, thisP, 0x44) = owner + 0x50;
    M730_AT(Vec, thisP, 0x48) = *(Vec *)(owner + 0x50);
    M730_AT(s32, thisP, 0x54) = 0;
    fn_1_1E0A4(thisP + 8, 3);
    return thisP;
}

/* When the owner's flag (bit 4 of +0x40) is set, draws a random wait time for this mode and restarts the helper. */
void fn_1_1FB4(u8 *thisP)
{
    if (fn_1_98A4(M730_AT(u8 *, thisP, 4))) {
        f32 *range = lbl_1_rodata_190 + M730_AT(s32, thisP, 0x18) * 2;

        M730_AT(s32, thisP, 0x54) = (s32)fn_1_AF4(fn_1_2CCD8(range[0], range[1]));
        fn_1_145F0((ANGLEOBJ *)(thisP + 0x1C));
        M730_SET_CB(M730_AT(M730DELEGATE, thisP, 0xC), lbl_1_data_118);
    }
}

/* Waits for the countdown (+0x54); once it has run out and the target is reached switches state. */
void fn_1_1BF4(u8 *thisP)
{
    if (fn_1_98A4(M730_AT(u8 *, thisP, 4))) {
        u8 expired = 0;

        if (M730_AT(s32, thisP, 0x54) > 0) {
            if (--M730_AT(s32, thisP, 0x54) == 0) {
                expired = 1;
            }
        }
        if (M730_AT(s32, thisP, 0x54) <= 0) {
            u8 *game = lbl_1_bss_38;

            if (fn_1_6704(game, M730_AT(Vec *, thisP, 0x44), (Vec *)(thisP + 0x48))) {
                M730_SET_CB(M730_AT(M730DELEGATE, thisP, 0xC), lbl_1_data_100);
            }
        }
    }
}

/* Counts the wait down; while it runs steps the helper, when it hits zero restarts it with a new random wait. */
void fn_1_2074(u8 *thisP)
{
    u8 expired = 0;

    if (M730_AT(s32, thisP, 0x54) > 0) {
        if (--M730_AT(s32, thisP, 0x54) == 0) {
            expired = 1;
        }
    }
    if (!expired) {
        fn_1_14600((ANGLEOBJ *)(thisP + 0x1C));
        if (M730_AT(s32, thisP, 0x54) <= 0) {
            s32 wait;

            fn_1_145F0((ANGLEOBJ *)(thisP + 0x1C));
            if (M730_AT(s32, thisP, 0x18) == 0) {
                wait = fn_1_2CC1C(fn_1_B90(2));
            } else {
                wait = 0;
            }
            M730_AT(s32, thisP, 0x54) = wait;
            M730_SET_CB(M730_AT(M730DELEGATE, thisP, 0xC), lbl_1_data_124);
        }
    }
}

/* Follows the target: steers the helper by the offset to it, snaps the position and finishes when the owner flag is set. */
void fn_1_2D44(u8 *thisP)
{
    Vec d;
    u8 expired = 0;

    if (M730_AT(s32, thisP, 0x54) > 0) {
        if (--M730_AT(s32, thisP, 0x54) == 0) {
            expired = 1;
        }
    }
    PSVECSubtract((Vec *)(thisP + 0x48), M730_AT(Vec *, thisP, 0x44), &d);
    fn_1_14610((ANGLEOBJ *)(thisP + 0x1C), &d, 0.1f);
    fn_1_14600((ANGLEOBJ *)(thisP + 0x1C));
    fn_1_1A5CC((Vec *)(thisP + 0x48), 50.0f, 0x80FF80);
    if (fn_1_98A4(M730_AT(u8 *, thisP, 4))) {
        M730_SET_CB(M730_AT(M730DELEGATE, thisP, 0xC), lbl_1_data_1D8);
    }
}

/* Spawn timer: when it runs out activates the next slot and rearms; with no slots left selects the final state. */
void fn_1_6A24(u8 *thisP)
{
    if (--M730_AT(s32, thisP, 0x44) <= 0) {
        M730_AT(s32, thisP, 0x40)--;
        fn_1_73C4(M730_AT(M730MODELREC **, thisP, 0x2C)[M730_AT(s32, thisP, 0x40)]);
        M730_AT(s32, thisP, 0x44) = (s32)fn_1_AE0(0.2);
    }
    if (M730_AT(s32, thisP, 0x40) <= 0) {
        M730_SET_CB(M730_AT(M730DELEGATE, thisP, 0x18), lbl_1_data_3A0);
    }
}
/* Empty debug hook (draw/log of a position). */
void fn_1_1A5CC(Vec *v, f32 f, s32 flags)
{
}

/* Activates every slot; once all of them are active selects the next state. */
void fn_1_6AFC(u8 *thisP)
{
    u32 active = 0;
    u32 i;

    for (i = 0; i < M730_AT(u32, thisP, 0x28); i++) {
        if (fn_1_73F4(M730_AT(u8 **, thisP, 0x2C)[i])) {
            active++;
        }
    }
    if (active >= M730_AT(u32, thisP, 0x28)) {
        fn_1_1E3BC(1, 1, 0.0f);
        M730_SET_CB(M730_AT(M730DELEGATE, thisP, 0x18), lbl_1_data_3AC);
    }
}

/* Destructor of the slot vector: deletes every slot object, then the buffer. */
void *fn_1_6BD0(M730INTVEC *thisP, s16 del)
{
    void **it;

    if (thisP != 0) {
        for (it = (void **)thisP->data; it != (void **)thisP->data + thisP->count; it++) {
            fn_1_735C(*it, 1);
        }
        thisP->count = 0;
        if (thisP != 0) {
            if (thisP != 0) {
                if (thisP != 0) {
                    if (thisP->data != 0) {
                        fn_1_1406C(thisP->data);
                    }
                }
            }
        }
        if (del > 0) {
            fn_1_1406C(thisP);
        }
    }
    return thisP;
}

/* ===== Job r1p1 ===== */

/* Model2 (model + joint motion cache) destructor. */
void *fn_1_29DA8(M730MODEL2 *m, s16 del)
{
    if (m != 0) {
        if (&m->motions != 0) {
            if (&m->motions != 0) {
                fn_1_2AB2C((M730VEC *)&m->motions, 0);
            }
        }
        if (m != 0) {
            if (m != 0) {
                fn_1_2856C(&m->m, -1);
            }
        }
        if (del > 0) {
            fn_1_1406C(m);
        }
    }
    return m;
}

/* Joint motion id for a key; loads and caches the joint motion on first use. */
s16 fn_1_2A378(M730MODEL2 *c, u32 key)
{
    M730BIND b2;
    M730BIND b1;
    M730MOTENT ent;
    u8 (*volatile fnslot)(M730MOTENT *, u32);
    u32 volatile kslot;
    M730MOTENT *volatile first0;
    M730MOTENT *volatile last0;
    M730MOTENT *volatile pos0;
    s16 volatile motslot;
    s16 volatile midslot;
    M730MOTENT *first;
    M730MOTENT *last;
    M730MOTENT *it;
    M730MOTENT *found;
    M730MOTENT *found2;
    M730MOTENT **pd;
    void *d;
    u32 k1;
    u32 k2;
    s16 mot;

    pd = (M730MOTENT **)&c->motions.data;
    first0 = *pd;
    first = first0;
    pd = (M730MOTENT **)&c->motions.data;
    last0 = *pd + c->motions.count;
    last = last0;
    fnslot = (u8 (*)(M730MOTENT *, u32))fn_1_2A364;
    k1 = key;
    b1.fn = fnslot;
    b1.arg = k1;
    b2 = b1;
    for (it = first; it != last && b2.fn(it, b2.arg) == 0; it++) {
    }
    found = it;
    found2 = found;
    if (found2 == last) {
        k2 = key;
        d = HuDataSelHeapReadNum(k2, 0x10000000, 2);
        midslot = (s16)c->m.id;
        mot = Hu3DJointMotion(midslot, d);
        motslot = (s16)mot;
        kslot = k2;
        ent.key = kslot;
        ent.mot = (s16)motslot;
        pd = (M730MOTENT **)&c->motions.data;
        pos0 = *pd + c->motions.count;
        fn_1_2A4F4((M730VEC *)&c->motions, pos0, 1, &ent);
        pd = (M730MOTENT **)&c->motions.data;
        return (*pd + (c->motions.count - 1))->mot;
    }
    return found2->mot;
}

/* Blends into the joint motion for key unless it is already current or being shifted to. */
void fn_1_2A088(M730MODEL2 *c, u32 key, f32 a, f32 b, u32 flags)
{
    s16 shift;
    s16 mot;
    s16 t;
    s16 sel;
    s16 cur;
    s16 target;
    s16 e0;
    s16 e2;
    s16 e3;
    s16 e4;

    e0 = (s16)(s32)c->m.id;
    if (Hu3DMotionEndCheck(e0)) {
        t = -1;
    } else {
        s16 mdl = (s16)(s32)c->m.id;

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
    mot = fn_1_2A378(c, key);
    if (mot != target) {
        fn_1_285B4(&c->m, 0x40000002);
        e3 = (s16)(s32)c->m.id;
        Hu3DMotionShiftSet(e3, (s16)mot, b, a, flags);
        e4 = (s16)(s32)c->m.id;
        Hu3DMotionShiftSpeedSet(e4, lbl_1_rodata_C60);
    }
}

/* Camera shake: while the tween runs, offsets the look by a random direction scaled by the tween value. */
void fn_1_F5C(u8 *thisP)
{
    f32 ang;
    f32 amp;
    Vec dir;
    M730LOOK look;

    if (((M730CAMOBJ *)thisP)->tween.count <= ((M730CAMOBJ *)thisP)->tween.limit) {
        ang = fn_1_2CCA0((f32)fn_1_1258(2));
        dir = lbl_1_rodata_A8;
        dir.x = sin(ang);
        dir.y = cos(ang);
        amp = fn_1_1100(&((M730CAMOBJ *)thisP)->tween);
        PSVECScale(&dir, &dir, amp);
        look = ((M730CAMOBJ *)thisP)->look;
        fn_1_15414(&look, &dir);
        fn_1_15688((M730CAMENT *)&look, 1);
    }
}

/* Mic listener setup: reports to fn_1_7068. */
void fn_1_7004(void *p)
{
    HuMCListenerCreate(((s16 *)p)[2], (MCResponseCallback)fn_1_7068, (u8) * (s32 *)p);
}

/* AI state: once the wait is over, picks a random hit height from the level's chance table and queues the motion. */
void fn_1_1758(u8 *thisP)
{
    M730CHAR **pc = (M730CHAR **)(M730_AT(u8 *, thisP, 4) + 0x3C);
    M730CHAR *c = *pc;
    M730CHAR *c2 = c;

    if (!fn_1_A4D8(c2)) {
        u8 expired = 0;

        if (M730_AT(s32, thisP, 0x1C) > 0) {
            if (--M730_AT(s32, thisP, 0x1C) == 0) {
                expired = 1;
            }
        }
        if (expired) {
            f32 r = fn_1_2CC78();
            s32 i;
            f32 *e;

            for (i = 0; r > ((f32 *)(thisP + 0xC))[i] && i < 4; i++) {
            }
            fn_1_7FCC(M730_AT(void *, thisP, 4), i);
            e = (f32 *)((u8 *)lbl_1_rodata_134 + M730_AT(s32, thisP, 8) * 8);
            M730_AT(s32, thisP, 0x1C) = (s32)fn_1_AF4(e[0] + fn_1_2CCA0(e[1]));
        }
    }
}

/* Starts the hit motion for id: blends in the character motion, reports it, swaps to the next state. */
void fn_1_7FCC(u8 *thisP, s32 id)
{
    u8 *c = ((M730PICKPLAYER *)thisP)->unk3C;

    if (!fn_1_A4D8((M730CHAR *)c)) {
        fn_1_17F10((u8 *)&((M730PICKPLAYER *)thisP)->chr.ch, 0xAA007B, (f32)fn_1_AE0(lbl_1_rodata_530), lbl_1_rodata_524, 0);
        fn_1_A514(((M730PICKPLAYER *)thisP)->unk3C, id);
        fn_1_1E3BC(3, id, lbl_1_rodata_524);
        fn_1_8408(thisP);
        M730_SET_CB(((M730PICKPLAYER *)thisP)->unk30, lbl_1_data_494);
    }
}

/* Mode setup after the constructor: default delegate and the owner's position as the initial target. */
void fn_1_1B38(u8 *thisP)
{
    M730_SET_CB(M730_AT(M730DELEGATE, thisP, 0xC), lbl_1_data_F4);
    {
        f32 *src = (f32 *)(M730_AT(u8 *, thisP, 4) + 0x50);

        M730_AT(f32, thisP, 0x48) = src[0];
        M730_AT(f32, thisP, 0x4C) = src[1];
        M730_AT(f32, thisP, 0x50) = src[2];
    }
    M730_AT(s32, thisP, 0x54) = 0;
}

/* Wraps t into [min, max) of a M730WRAP. */
#define M730_WRAPM(out, w, t)                                    \
    do {                                                         \
        if ((t) < (w)->min) {                                    \
            (out) = (w)->max - (f32)fmod((w)->min - (t), (w)->len); \
        } else if ((t) >= (w)->max) {                            \
            (out) = (w)->min + (f32)fmod((t) - (w)->max, (w)->len); \
        } else {                                                 \
            (out) = (t);                                         \
        }                                                        \
    } while (0)

/* Wraps t into the range of the wrap. */
f32 fn_1_14B14(M730WRAP *w, f32 t)
{
    if (t < w->min) {
        return w->max - (f32)fmod(w->min - t, w->len);
    } else if (t >= w->max) {
        return w->min + (f32)fmod(t - w->max, w->len);
    }
    return t;
}

/* Signed shortest distance from angle a to angle b on the wrap circle. */
f32 fn_1_14D1C(M730WRAP *w, f32 a, f32 b)
{
    f32 d;
    f32 x;
    f32 y;
    f32 ad;
    f32 t;
    f32 r;
    s32 sgn;

    M730_WRAPM(x, w, b);
    M730_WRAPM(y, w, a);
    d = x - y;
    if (d < lbl_1_rodata_7D0) {
        t = -d;
    } else {
        t = d;
    }
    ad = t;
    if (ad < w->len * lbl_1_rodata_7E0) {
        r = d;
    } else {
        if (d < lbl_1_rodata_7D0) {
            sgn = 1;
        } else {
            sgn = -1;
        }
        r = (w->len - ad) * (f32)sgn;
    }
    return r;
}

#pragma dont_inline on
/* Virtual stick: turns a world direction into a camera-relative stick vector, steering the wrapped angle. */
void fn_1_14610(ANGLEOBJ *thisP, Vec *dir, f32 power)
{
    Vec v = lbl_1_rodata_7D4;
    Vec pos;
    Vec up;
    Vec target;
    Mtx mtx;
    f32 angle;
    f32 diff;
    f32 t;
    f32 absDiff;
    f32 k;
    f32 mag;
    f32 len;
    f32 rate;

    v.x = dir->x;
    v.z = dir->z;
    Hu3DCameraPosGet(thisP->id, &pos, &up, &target);
    target.y = pos.y;
    C_MTXLookAt(mtx, &pos, &up, &target);
    PSMTXMultVecSR(mtx, &v, &v);
    angle = atan2(v.x, v.z);
    diff = fn_1_14A64(&thisP->dir, angle) * lbl_1_rodata_7E0;
    t = __fabsf(diff);
    absDiff = t;
    k = lbl_1_rodata_7E8 - absDiff / lbl_1_rodata_7F0;
    mag = PSVECMag(&v);
    len = k * mag;
    if (power < lbl_1_rodata_7F8) {
        rate = lbl_1_rodata_7F8;
    } else if (power > lbl_1_rodata_7FC) {
        rate = lbl_1_rodata_7FC;
    } else {
        rate = power;
    }
    fn_1_14AA0(&thisP->dir, angle, rate);
    thisP->stkX = len * sin(fn_1_14BB0(&thisP->dir));
    thisP->stkY = -len * cos(fn_1_14BB0(&thisP->dir));
}
#pragma dont_inline off

#pragma dont_inline on
/* Distance from the target to the center of the object's box (x from +4/+8, z from +0xC/+0x10); out = that center. */
f32 fn_1_7648(u8 *obj, Vec *target, Vec *out)
{
    Vec t;
    f64 tx;
    f64 tz;
    f64 cx;
    f64 cz;
    f32 sx;
    f32 sz;

    tz = target->z;
    tx = target->x;
    t.x = tx;
    t.y = 0.0f;
    t.z = tz;
    sz = M730_AT(f32, obj, 0xC) + M730_AT(f32, obj, 0x10);
    cz = sz * lbl_1_rodata_4E8;
    sx = M730_AT(f32, obj, 4) + M730_AT(f32, obj, 8);
    cx = sx * lbl_1_rodata_4E8;
    out->x = cx;
    out->y = 0.0f;
    out->z = cz;
    return sqrt(PSVECSquareDistance(&t, out));
}

/* Picks the closest free slot (by distance to the target); removes it from the free list and returns 1,
 * or rebuilds the free list and returns 0 when none is left. out receives the chosen position. */
u8 fn_1_6704(u8 *thisP, Vec *target, Vec *out)
{
    f32 best = lbl_1_rodata_450;
    s32 sel = -1;
    u32 i;
    void *volatile slot;

    out->x = target->x;
    out->y = target->y;
    out->z = target->z;
    for (i = 0; i < (*(u32 *)&((M730BOARD *)thisP)->unk30.count); i++) {
        s32 *ip = (s32 *)(*(u8 **)&((M730BOARD *)thisP)->unk30.data) + i;
        s32 k = *ip;
        void **op = (void **)(*(u8 **)&((M730BOARD *)thisP)->unk24.data) + k;
        void *obj = *op;

        if (!fn_1_7638(obj)) {
            Vec c;
            f32 d = fn_1_7648(obj, target, &c);

            if (d < best) {
                best = d;
                out->x = c.x;
                out->y = c.y;
                out->z = c.z;
                sel = i;
            }
        }
    }
    if (sel >= 0) {
        slot = (s32 *)(*(u8 **)&((M730BOARD *)thisP)->unk30.data) + sel;
        fn_1_4444((M730VEC *)&((M730BOARD *)thisP)->unk30, (void **)slot);
        return 1;
    }
    fn_1_686C(thisP);
    return 0;
}

/* Vector of owned pointers: frees every element, the buffer and (del > 0) itself. */
M730VEC_777 *fn_1_41CC(M730VEC_777 *v, s16 del)
{
    void **p;

    if (v != 0) {
        for (p = M730Vec_Begin(v); p != M730Vec_End(v);) {
            fn_1_1406C(*p++);
        }
        v->count = 0;
        if (v != 0) {
            if (v != 0) {
                if (v != 0) {
                    void **const *pp = &v->data;

                    if (*pp != 0) {
                        void ***qq = &v->data;
                        void **dd = *qq;

                        fn_1_1406C(dd);
                    }
                }
            }
        }
        if (del > 0) {
            fn_1_1406C(v);
        }
    }
    return v;
}

extern GXVtxDescList lbl_1_rodata_2A0[];
extern GXVtxAttrFmtList lbl_1_rodata_2B8[];
extern s8 lbl_1_rodata_300[]; /* s8 x, y, z per vertex */
extern u8 lbl_1_rodata_320[];

/* Sets up the GX state for the textured, alpha blended sprite pass (0 color channels, 1 tex gen). */
void fn_1_310C(void *thisP)
{
    GXSetNumChans(0);
    fn_1_12C68(0x6C0028, 0, 0, 0, 0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetCullMode(GX_CULL_NONE);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetZCompLoc(GX_TRUE);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_LEQUAL, 255);
    GXClearVtxDesc();
    GXSetVtxDescv(lbl_1_rodata_2A0);
    GXSetVtxAttrFmtv(GX_VTXFMT0, lbl_1_rodata_2B8);
    GXSetArray(GX_VA_POS, lbl_1_rodata_300, 3);
    GXSetArray(GX_VA_CLR0, lbl_1_rodata_320, 2);
}

/* Effect manager destructor: frees the effects, then the model hook and base. */
M730RIPPLEMGR *fn_1_4070(M730RIPPLEMGR *m, s16 del)
{
    void **p;

    if (m != 0) {
        m->vt = lbl_1_data_2A0;
        m->vt2 = lbl_1_data_2A0 + 0x10;
        if (&m->vec != 0) {
            for (p = M730Vec_Begin(&m->vec); p != M730Vec_End(&m->vec);) {
                fn_1_1406C(*p++);
            }
            m->vec.count = 0;
            if (&m->vec != 0) {
                if (&m->vec != 0) {
                    if (&m->vec != 0) {
                        void **const *pp = &m->vec.data;

                        if (*pp != 0) {
                            void ***qq = &m->vec.data;
                            void **dd = *qq;

                            fn_1_1406C(dd);
                        }
                    }
                }
            }
        }
        if (m != 0) {
            m->vt = lbl_1_data_26C;
            m->vt2 = lbl_1_data_26C + 0x10;
            fn_1_25AB8((M730HOOK *)&m->model, 0);
            fn_1_235AC(m, 0);
        }
        if (m != 0) {
            lbl_1_bss_4C = 0;
        }
        if (del > 0) {
            fn_1_1406C(m);
        }
    }
    return m;
}

/* Removes the effects that report done (virtual call at vtable +8) and frees them. */
void fn_1_3298(M730RIPPLEMGR *m)
{
    void **it;

    if (m->vec.count != 0) {
        for (it = M730Vec_Begin(&m->vec); it != M730Vec_End(&m->vec); it++) {
            if (((u8(*)(void *))(*(void ***)*it)[2])(*it)) {
                void **er;

                fn_1_1406C(*it);
                er = fn_1_4444((M730VEC *)&m->vec, it);
                it = er - 1;
            }
        }
    }
}

extern Vec lbl_1_rodata_380;
extern f32 lbl_1_rodata_38C;
extern f32 lbl_1_rodata_390;
extern f64 lbl_1_rodata_398;
extern f32 lbl_1_rodata_3A0;
extern f32 lbl_1_rodata_3A4;
extern f64 lbl_1_rodata_3A8;
extern f64 lbl_1_rodata_3B0;
extern f32 lbl_1_rodata_360;
extern GXColor lbl_1_rodata_3B8;
extern f64 lbl_1_rodata_3C0;
extern f32 lbl_1_rodata_3C8;
extern u8 lbl_1_rodata_340[];

/* One billboard spark (size 0x2C): position, velocity, scale, spin angle and remaining life (1 -> 0). */
typedef struct M730Spark_s {
    /* 0x00 */ u8 pad0[8];
    /* 0x08 */ Vec pos;
    /* 0x14 */ Vec vel;
    /* 0x20 */ f32 scale;
    /* 0x24 */ f32 rot;
    /* 0x28 */ f32 life;
} M730SPARK;

/* Spark step: random kick added to the velocity, damped, moved; grows and fades. Returns 1 when dead. */
s32 fn_1_3C1C(M730SPARK *thisP)
{
    Vec kick = lbl_1_rodata_380;
    Mtx m;
    f32 a;
    f32 b;
    f64 f;
    Vec *p1;
    Vec *p2;
    Vec *p3;

    kick.y = fn_1_4994(fn_1_2CCD8(lbl_1_rodata_38C, lbl_1_rodata_390));
    f = fn_1_4980(lbl_1_rodata_398);
    a = fn_1_2CCA0((f32)f);
    PSMTXRotRad(m, 'x', a);
    PSMTXMultVecSR(m, &kick, &kick);
    b = fn_1_2CCA0((f32)fn_1_1258(2));
    PSMTXRotRad(m, 'y', b);
    PSMTXMultVecSR(m, &kick, &kick);
    PSVECAdd(&kick, &thisP->vel, &thisP->vel);
    p1 = &thisP->vel;
    p2 = p1;
    p3 = p2;
    PSVECScale(p3, p3, lbl_1_rodata_3A0);
    PSVECAdd(&thisP->vel, &thisP->pos, &thisP->pos);
    thisP->scale += fn_1_4994(fn_1_2CCA0(lbl_1_rodata_3A4));
    thisP->life = thisP->life - lbl_1_rodata_3A8 / (f64)fn_1_B90(4);
    return thisP->life <= lbl_1_rodata_360;
}

/* Draws the spark as a camera-facing quad (display list) with an alpha that follows life^k. */
void fn_1_3E34(M730SPARK *thisP, Mtx cam)
{
    Mtx m;
    Mtx rm;
    GXColor c;
    GXColor c2;
    f32 r = thisP->rot;
    f32 s = thisP->scale;
    f32 l;
    f32 al;
    f32 al2;
    s32 t;

    PSMTXTranspose(cam, m);
    PSMTXScaleApply(m, m, s, s, s);
    PSMTXTransApply(m, m, thisP->pos.x, thisP->pos.y, thisP->pos.z);
    PSMTXRotRad(rm, 'z', r);
    PSMTXConcat(m, rm, m);
    PSMTXConcat(cam, m, m);
    GXLoadPosMtxImm(m, 0);
    l = thisP->life;
    al = pow(l, lbl_1_rodata_3C0);
    al2 = al;
    t = (s32)(lbl_1_rodata_3C8 * al2);
    c = lbl_1_rodata_3B8;
    c.r = t;
    c.g = (u8)t / 4;
    c.a = (s32)(lbl_1_rodata_3C8 * thisP->life);
    c2 = c;
    GXSetTevColor(GX_TEVREG0, c2);
    GXCallDisplayList(lbl_1_rodata_340, 0x20);
}

extern f64 lbl_1_rodata_160;
extern f32 lbl_1_rodata_168;
extern f32 lbl_1_rodata_16C;
extern f64 lbl_1_rodata_188;
extern M730DELEGATE lbl_1_data_10C;

/* Walk mode: steers the stick toward the target (+0x44 -> position, +0x48 wanted position) at a capped step
 * and switches state when it is close enough. */
void fn_1_1CE0(u8 *thisP)
{
    Vec d;
    f32 step;
    f32 mag;
    f32 k;
    f32 dist;
    f32 sq;
    Vec *tp = M730_AT(Vec *, thisP, 0x44);

    PSVECSubtract((Vec *)(thisP + 0x48), tp, &d);
    step = fn_1_30C8(lbl_1_rodata_160);
    mag = PSVECMag(&d);
    if (mag > step) {
        k = step / mag;
    } else {
        k = lbl_1_rodata_168;
    }
    PSVECScale(&d, &d, k);
    fn_1_14610((ANGLEOBJ *)(thisP + 0x1C), &d, lbl_1_rodata_16C);
    sq = PSVECSquareDistance(M730_AT(Vec *, thisP, 0x44), (Vec *)(thisP + 0x48));
    dist = sqrt(sq);
    if (dist <= lbl_1_rodata_188) {
        M730_SET_CB(M730_AT(M730DELEGATE, thisP, 0xC), lbl_1_data_10C);
    }
}

extern f32 lbl_1_rodata_158;
extern f64 lbl_1_rodata_170;
extern f32 lbl_1_rodata_1B0[][3];
extern f64 lbl_1_rodata_1E0;
extern f64 lbl_1_rodata_1E8;
extern f64 lbl_1_rodata_1F0;
extern f32 lbl_1_rodata_1F8;
extern f64 lbl_1_rodata_200;
extern f64 lbl_1_rodata_208;
extern f64 lbl_1_rodata_210;
extern f64 lbl_1_rodata_218;
extern f64 lbl_1_rodata_220;
extern f64 lbl_1_rodata_228;
extern f32 lbl_1_rodata_230;
extern f32 lbl_1_rodata_234;
extern f64 lbl_1_rodata_238;
extern s32 lbl_1_bss_FC;
extern s8 lbl_1_bss_30;
extern Vec lbl_1_data_16C;
extern M730DELEGATE lbl_1_data_130;
extern M730DELEGATE lbl_1_data_13C;
extern M730DELEGATE lbl_1_data_148;
extern M730DELEGATE lbl_1_data_154;
extern M730DELEGATE lbl_1_data_160;
extern M730DELEGATE lbl_1_data_178;

/* Message handler: when the chance table allows it. */
void fn_1_2168(u8 *thisP, M730MSG *msg)
{
    if (!M730_BITS(M730_AT(u8 *, thisP, 4), 0x40)->b6) {
        if (!(fn_1_2CC78() < lbl_1_rodata_1B0[M730_AT(s32, thisP, 0x18)][lbl_1_bss_FC - 1])) {
            M730_AT(s32, thisP, 0x40) = msg->type;
            switch (msg->type) {
            case 0:
            case 1:
                M730_AT(s32, thisP, 0x54) = (s32)fn_1_AE0(lbl_1_rodata_1E0);
                M730_SET_CB(M730_AT(M730DELEGATE, thisP, 0xC), lbl_1_data_130);
                break;
            case 2:
                M730_AT(s32, thisP, 0x54) = (s32)fn_1_AE0(lbl_1_rodata_160);
                M730_SET_CB(M730_AT(M730DELEGATE, thisP, 0xC), lbl_1_data_13C);
                break;
            case 3:
                M730_AT(s32, thisP, 0x54) = (s32)fn_1_AE0(lbl_1_rodata_1E8);
                M730_SET_CB(M730_AT(M730DELEGATE, thisP, 0xC), lbl_1_data_148);
                break;
            case 4:
                M730_AT(s32, thisP, 0x54) = (s32)fn_1_AE0(lbl_1_rodata_1F0);
                M730_SET_CB(M730_AT(M730DELEGATE, thisP, 0xC), lbl_1_data_154);
                break;
            }
        }
    }
}

/* Steps the stick sideways (direction from +0x40) and along z depending on where the target is, until the
 * wait (+0x54) runs out. */
void fn_1_2394(u8 *thisP)
{
    Vec d;
    s32 sgn;
    f32 sc;
    f32 sc2;
    f32 pos;
    u8 expired;

    d.y = lbl_1_rodata_158;
    if (M730_AT(s32, thisP, 0x40) == 0) {
        sgn = -1;
    } else {
        sgn = 1;
    }
    d.x = sgn * fn_1_30C8(lbl_1_rodata_160);
    if (lbl_1_rodata_158 == d.x) {
        sc = lbl_1_rodata_158;
    } else if (d.x < lbl_1_rodata_158) {
        sc = lbl_1_rodata_1F8;
    } else {
        sc = lbl_1_rodata_168;
    }
    sc2 = sc;
    pos = M730_AT(Vec *, thisP, 0x44)->x * sc2;
    if (pos > lbl_1_rodata_200) {
        d.x = d.x * lbl_1_rodata_208;
    } else if (pos > lbl_1_rodata_210) {
        d.x = lbl_1_rodata_158;
    }
    if (M730_AT(Vec *, thisP, 0x44)->z < lbl_1_rodata_170) {
        d.z = fn_1_30C8(lbl_1_rodata_170);
    } else if (M730_AT(Vec *, thisP, 0x44)->z < lbl_1_rodata_218) {
        d.z = fn_1_30C8(lbl_1_rodata_160);
    } else if (M730_AT(Vec *, thisP, 0x44)->z > lbl_1_rodata_200) {
        d.z = fn_1_30C8(lbl_1_rodata_220);
    }
    fn_1_14610((ANGLEOBJ *)(thisP + 0x1C), &d, lbl_1_rodata_16C);
    expired = 0;
    if (M730_AT(s32, thisP, 0x54) > 0) {
        if (--M730_AT(s32, thisP, 0x54) == 0) {
            expired = 1;
        }
    }
    if (expired) {
        M730_AT(s32, thisP, 0x40) = -1;
        M730_SET_CB(M730_AT(M730DELEGATE, thisP, 0xC), lbl_1_data_160);
    }
}

/* Walks toward the fixed point (data_16C) while it is far away, until the wait (+0x54) runs out. */
void fn_1_2658(u8 *thisP)
{
    Vec d;
    f32 step;
    f32 mag;
    f32 mag2;
    f32 m0;
    f32 k;
    f32 k2;
    Vec *tp;
    u8 expired;

    if (lbl_1_bss_30 == 0) {
        lbl_1_data_16C.x = lbl_1_rodata_230;
        lbl_1_data_16C.z = lbl_1_rodata_234;
        lbl_1_bss_30 = 1;
    }
    tp = M730_AT(Vec *, thisP, 0x44);
    PSVECSubtract(&lbl_1_data_16C, tp, &d);
    d.y = lbl_1_rodata_158;
    m0 = PSVECMag(&d);
    if (m0 > lbl_1_rodata_238) {
        step = fn_1_30C8(lbl_1_rodata_160);
        mag = PSVECMag(&d);
        mag2 = mag;
        if (mag2 > step) {
            k = step / mag2;
        } else {
            k = lbl_1_rodata_168;
        }
        k2 = k;
        PSVECScale(&d, &d, k2);
        fn_1_14610((ANGLEOBJ *)(thisP + 0x1C), &d, lbl_1_rodata_16C);
    }
    expired = 0;
    if (M730_AT(s32, thisP, 0x54) > 0) {
        if (--M730_AT(s32, thisP, 0x54) == 0) {
            expired = 1;
        }
    }
    if (expired) {
        M730_AT(s32, thisP, 0x40) = -1;
        M730_SET_CB(M730_AT(M730DELEGATE, thisP, 0xC), lbl_1_data_178);
    }
}

extern f64 lbl_1_rodata_270;
extern M730DELEGATE lbl_1_data_1E4;

/* Steps the stick toward the opposite side of the target in x and forward in z until the wait (+0x54) runs out. */
void fn_1_2E40(u8 *thisP)
{
    Vec d;
    f32 x;
    f32 ax;
    f32 sc;
    f32 sc2;
    f64 r;
    f64 zv;
    Vec *p;
    u8 expired;

    d.y = lbl_1_rodata_158;
    x = M730_AT(Vec *, thisP, 0x44)->x;
    ax = fabs(x);
    if (ax > lbl_1_rodata_270) {
        p = M730_AT(Vec *, thisP, 0x44);
        if (lbl_1_rodata_158 == p->x) {
            sc = lbl_1_rodata_158;
        } else if (p->x < lbl_1_rodata_158) {
            sc = lbl_1_rodata_1F8;
        } else {
            sc = lbl_1_rodata_168;
        }
        sc2 = sc;
        r = -sc2 * fn_1_30C8(lbl_1_rodata_160);
    } else {
        r = lbl_1_rodata_170;
    }
    d.x = r;
    if (M730_AT(Vec *, thisP, 0x44)->z < lbl_1_rodata_218) {
        zv = fn_1_30C8(lbl_1_rodata_1E8);
    } else {
        zv = lbl_1_rodata_170;
    }
    d.z = zv;
    fn_1_14610((ANGLEOBJ *)(thisP + 0x1C), &d, lbl_1_rodata_16C);
    expired = 0;
    if (M730_AT(s32, thisP, 0x54) > 0) {
        if (--M730_AT(s32, thisP, 0x54) == 0) {
            expired = 1;
        }
    }
    if (expired) {
        M730_AT(s32, thisP, 0x40) = -1;
        M730_SET_CB(M730_AT(M730DELEGATE, thisP, 0xC), lbl_1_data_1E4);
    }
}

extern f64 lbl_1_rodata_240;
extern f32 lbl_1_rodata_248;
extern f32 lbl_1_rodata_24C;
extern f32 lbl_1_rodata_250;
extern f32 lbl_1_rodata_254;
extern f64 lbl_1_rodata_258;
extern f64 lbl_1_rodata_260;
extern f32 lbl_1_rodata_268;
extern f32 lbl_1_rodata_234;
extern s8 lbl_1_bss_31;
extern Vec lbl_1_data_184[5];
extern M730DELEGATE lbl_1_data_1C0;
extern M730DELEGATE lbl_1_data_1CC;

/* Dodge mode: pushes the stick away from the five points ahead (in the camera frame) that are closer than the
 * safe distance; when the target stands near the camera axis it is re-aimed to the side. Ends when the wait
 * (+0x54) is over. */
void fn_1_2870(u8 *thisP)
{
    Mtx m1;
    Mtx m2;
    Vec pts[5];
    Vec acc;
    Vec d;
    Vec q;
    f32 safe;
    f32 mag;
    f32 mag2;
    f32 ax;
    f32 az;
    f32 sc;
    f32 sc2;
    s32 elapsed;
    s32 i;
    u8 expired;
    u8 hit;
    u8 *cam;

    expired = 0;
    if (M730_AT(s32, thisP, 0x54) > 0) {
        if (--M730_AT(s32, thisP, 0x54) == 0) {
            expired = 1;
        }
    }
    elapsed = (s32)(fn_1_AE0(lbl_1_rodata_240) - M730_AT(s32, thisP, 0x54));
    cam = lbl_1_bss_2C;
    fn_1_A454(cam, &m1);
    PSMTXInverse(m1, m2);
    if (lbl_1_bss_31 == 0) {
        lbl_1_data_184[0].x = lbl_1_rodata_248;
        lbl_1_data_184[1].x = lbl_1_rodata_24C;
        lbl_1_data_184[2].x = lbl_1_rodata_158;
        lbl_1_data_184[3].x = lbl_1_rodata_250;
        lbl_1_data_184[4].x = lbl_1_rodata_254;
        lbl_1_bss_31 = 1;
    }
    safe = lbl_1_rodata_234;
    PSMTXMultVecArray(m1, lbl_1_data_184, pts, 5);
    acc.x = lbl_1_rodata_158;
    acc.y = lbl_1_rodata_158;
    acc.z = lbl_1_rodata_158;
    hit = 0;
    for (i = 0; i < 5; i++) {
        Vec *p = &pts[i];
        Vec *tp = M730_AT(Vec *, thisP, 0x44);

        PSVECSubtract(tp, p, &d);
        d.y = lbl_1_rodata_158;
        mag = PSVECMag(&d);
        mag2 = mag;
        if (mag2 < safe && mag2 > lbl_1_rodata_158) {
            PSVECScale(&d, &d, (safe - mag2) / mag2);
            PSVECAdd(&d, &acc, &acc);
            hit = 1;
        }
    }
    if (hit) {
        fn_1_14610((ANGLEOBJ *)(thisP + 0x1C), &acc, lbl_1_rodata_16C);
    }
    if (fn_1_98A4(M730_AT(void *, thisP, 4))) {
        Vec *tp = M730_AT(Vec *, thisP, 0x44);

        PSMTXMultVec(m2, tp, &q);
        ax = fabs(q.x);
        az = fabs(q.z);
        if (az < lbl_1_rodata_258 * ax + lbl_1_rodata_260) {
            if (lbl_1_rodata_158 == q.z) {
                sc = lbl_1_rodata_158;
            } else if (q.z < lbl_1_rodata_158) {
                sc = lbl_1_rodata_1F8;
            } else {
                sc = lbl_1_rodata_168;
            }
            sc2 = sc;
            q.z = -sc2 * lbl_1_rodata_268;
            PSMTXMultVec(m1, &q, (Vec *)(thisP + 0x48));
            fn_1_145F0((ANGLEOBJ *)(thisP + 0x1C));
            M730_SET_CB(M730_AT(M730DELEGATE, thisP, 0xC), lbl_1_data_1C0);
        }
    }
    if (M730_AT(s32, thisP, 0x54) <= 0) {
        M730_AT(s32, thisP, 0x40) = -1;
        M730_SET_CB(M730_AT(M730DELEGATE, thisP, 0xC), lbl_1_data_1CC);
    }
}

extern M730PTMF lbl_1_data_240;
extern M730PTMF lbl_1_data_24C;

/* Calls obj->*mfn(arg) for every effect in [first, last) (member function pointer through the call thunk). */
static void M730_CallEach(void **first, void **last, M730PTMF *mfn, void *arg)
{
    for (; first != last; first++) {
        register void *o = *first;
        register void *a = arg;
        register M730PTMF *mp = mfn;

        asm {
            mr r3, o
            mr r4, a
            mr r12, mp
            bl fn_1_13EF8
            nop
        }
    }
}

/* Draws the effect manager: updates every effect with the camera, sorts them, then draws them
 * with the textured alpha blended state of fn_1_310C. Skips drawing when the nearest one is not
 * in front. */
void fn_1_334C(M730RIPPLEMGR *m, Mtx cam)
{
    M730PTMF upd;
    M730PTMF draw;
    void **first;

    if (m->vec.count != 0) {
        upd = lbl_1_data_240;
        M730_CallEach(M730Vec_Begin(&m->vec), M730Vec_End(&m->vec), &upd, cam);
        fn_1_49EC((f32 **)M730Vec_Begin(&m->vec), (f32 **)M730Vec_End(&m->vec), (M730CMP)fn_1_384C);
        first = M730Vec_Begin(&m->vec);
        if (((f32 *)*first)[1] >= lbl_1_rodata_360) {
            return;
        }
        GXSetNumChans(0);
        fn_1_12C68(0x6C0028, 0, 0, 0, 0);
        GXSetNumTexGens(1);
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
        GXSetCullMode(GX_CULL_NONE);
        GXSetColorUpdate(GX_TRUE);
        GXSetAlphaUpdate(GX_FALSE);
        GXSetZCompLoc(GX_TRUE);
        GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
        GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_LEQUAL, 255);
        GXClearVtxDesc();
        GXSetVtxDescv(lbl_1_rodata_2A0);
        GXSetVtxAttrFmtv(GX_VTXFMT0, lbl_1_rodata_2B8);
        GXSetArray(GX_VA_POS, lbl_1_rodata_300, 3);
        GXSetArray(GX_VA_CLR0, lbl_1_rodata_320, 2);
        draw = lbl_1_data_24C;
        M730_CallEach(M730Vec_Begin(&m->vec), M730Vec_End(&m->vec), &draw, cam);
    }
}

/* ===== Job r1p3 ===== */

/* Focus node ctor without a position: value, both flags set, linked into the list, weight from rodata. */
M730FOCUS *fn_1_17108(M730FOCUS *p, s32 v)
{
    p->val = v;
    p->flagA = 1;
    p->flagB = 1;
    fn_1_17570(p);
    p->w = lbl_1_rodata_938;
    return p;
}

/* Collects every flagged focus node whose value equals idx into the pointer vector. */
void fn_1_173F0(M730INTVEC *list, s32 idx)
{
    M730FOCUS *n;
    s32 **pd;
    s32 *end;

    n = lbl_1_bss_130;
    while (n != 0) {
        if (n->flagA && n->val == idx) {
            pd = &list->data;
            end = *pd + list->count;
            fn_1_44D4(list, end, 1, (s32 *)&n);
        }
        n = n->next;
    }
}

static Vec *M730_PtEnd(M730SVEC *v)
{
    Vec **pd = (Vec **)&v->data;

    return *pd + v->count;
}

static u32 M730_ColEnd(M730SVEC *v)
{
    return 0;
}

static u32 M730_Last(M730SVEC *v)
{
    u32 n = v->count;
    u32 i = n - 1;

    return i;
}

/* Queues a line a-b. */
void fn_1_18D10(M730DEBUG *d, Vec *a, Vec *b, u32 color)
{
    M730DBGLINE line;
    u32 c;

    fn_1_D37C((M730VEC *)&d->points, M730_PtEnd(&d->points), 1, a);
    line.a = M730_Last(&d->points);
    fn_1_D37C((M730VEC *)&d->points, M730_PtEnd(&d->points), 1, b);
    line.b = M730_Last(&d->points);
    c = color;
    fn_1_1AB94(&d->colors, (u32 *)d->colors.data + d->colors.count, 1, &c);
    line.color = d->colors.count - 1;
    fn_1_1B3E4((M730VEC *)&d->lines, (Vec *)((M730DBGLINE *)d->lines.data + d->lines.count), 1, (Vec *)&line);
}

/* Queues a triangle a-b-c. */
void fn_1_18EA0(M730DEBUG *d, Vec *a, Vec *b, Vec *c, u32 color)
{
    M730DBGTRI tri;
    u32 col;

    fn_1_D37C((M730VEC *)&d->points, M730_PtEnd(&d->points), 1, a);
    tri.a = M730_Last(&d->points);
    fn_1_D37C((M730VEC *)&d->points, M730_PtEnd(&d->points), 1, b);
    tri.b = M730_Last(&d->points);
    fn_1_D37C((M730VEC *)&d->points, M730_PtEnd(&d->points), 1, c);
    tri.c = M730_Last(&d->points);
    col = color;
    fn_1_1AB94(&d->colors, (u32 *)d->colors.data + d->colors.count, 1, &col);
    tri.color = d->colors.count - 1;
    fn_1_1B9D8(&d->tris, (M730DBGTRI *)d->tris.data + d->tris.count, 1, &tri);
}

/* Queues a sphere. */
void fn_1_190AC(M730DEBUG *d, Vec *center, f32 radius, u32 color)
{
    M730DBGSPHERE s;
    u32 c;

    fn_1_D37C((M730VEC *)&d->points, M730_PtEnd(&d->points), 1, center);
    s.center = M730_Last(&d->points);
    c = color;
    fn_1_1AB94(&d->colors, (u32 *)d->colors.data + d->colors.count, 1, &c);
    s.color = d->colors.count - 1;
    s.radius = radius;
    fn_1_1BFFC((M730VEC *)&d->spheres, (Vec *)((M730DBGSPHERE *)d->spheres.data + d->spheres.count), 1, (Vec *)&s);
}

/* Queues a cylinder a-b. */
void fn_1_192F4(M730DEBUG *d, Vec *a, Vec *b, f32 radius, u32 color)
{
    M730DBGCYL cyl;
    u32 c;

    fn_1_D37C((M730VEC *)&d->points, M730_PtEnd(&d->points), 1, a);
    cyl.a = M730_Last(&d->points);
    fn_1_D37C((M730VEC *)&d->points, M730_PtEnd(&d->points), 1, b);
    cyl.b = M730_Last(&d->points);
    c = color;
    fn_1_1AB94(&d->colors, (u32 *)d->colors.data + d->colors.count, 1, &c);
    cyl.color = d->colors.count - 1;
    cyl.radius = radius;
    fn_1_1C5F0(&d->cylinders, (M730DBGCYL *)d->cylinders.data + d->cylinders.count, 1, &cyl);
}

/* Starts a display list recording for key, or replays the cached one (returns 1 when recording was started). */
u8 fn_1_25D4C(M730DLCACHE *c, u32 key)
{
    M730DLENTRY *e;
    M730DLENTRY *end;
    M730DLENTRY ent;

    end = (M730DLENTRY *)c->entries.data + c->entries.count;
    for (e = c->entries.data; e != end; e++) {
        if (e->key == key) {
            fn_1_25E44(&e->list);
            return 0;
        }
    }
    ent.key = key;
    ent.list = c->cur;
    ent.size = lbl_1_data_16EC;
    fn_1_25F48(&c->entries, (M730DLENTRY *)c->entries.data + c->entries.count, 1, &ent);
    DCInvalidateRange(c->cur, c->left);
    GXBeginDisplayList(c->cur, c->left);
    GXResetWriteGatherPipe();
    return 1;
}

extern M730DELEGATE lbl_1_data_588;
extern M730DELEGATE lbl_1_data_63C;
extern Vec lbl_1_rodata_4D8;
extern f32 lbl_1_rodata_4C4;
extern Vec lbl_1_rodata_590;
extern f32 lbl_1_rodata_4C4;
extern s32 lbl_1_bss_D8;
extern s32 lbl_1_bss_DC;
extern s32 lbl_1_bss_E4;
extern s32 lbl_1_bss_E8;
extern s32 lbl_1_bss_EC;
extern f32 lbl_1_bss_F4;
extern f32 lbl_1_bss_F8;

#pragma dont_inline on
/* Player object, state 7: falls back to the idle animation (0xB0001F, or 0xAA0031 without the flag) and clears the spin. */
void fn_1_9318(u8 *thisP)
{
    s32 anim;

    fn_1_93D8(thisP);
    ((M730MGPLAYER *)thisP)->unk5C.x = 0.0f;
    ((M730MGPLAYER *)thisP)->unk5C.y = 0.0f;
    ((M730MGPLAYER *)thisP)->unk5C.z = 0.0f;
    if (((M730BITS *)&((M730MGPLAYER *)thisP)->unk40)->b5) {
        anim = 0xB0001F;
    } else {
        anim = 0xAA0031;
    }
    fn_1_17F10((u8 *)&((M730MGPLAYER *)thisP)->chr.ch, anim, (f32)fn_1_AE0(0.2), 0.0f, 0);
}

/* Player object message handler: 1 enters the play state, 3 marks a winner and eliminates, 5 eliminates, 6 resets, 7 idles. */
void fn_1_8BD0(M730MGPLAYER *thisP, M730MSG *msg)
{
    switch (msg->type) {
    case 1:
        fn_1_8C74((u8 *)thisP);
        break;
    case 3:
        ((M730BITS *)&thisP->unk40)->b5 = 1;
        fn_1_8FF0((u8 *)thisP);
        break;
    case 5:
        fn_1_8FF0((u8 *)thisP);
        break;
    case 6:
        fn_1_91D4((u8 *)thisP);
        break;
    case 7:
        fn_1_9318((u8 *)thisP);
        break;
    }
}

/* Marks a tile as hit when pos lies inside its x/z bounds: effect model, ring effect object and a sound. Returns 1 on a new hit. */
u8 fn_1_749C(u8 *thisP, f32 *pos)
{
    Vec p;
    u8 *eff;
    u8 *e2;

    if (M730_BITS(thisP, 0x14)->b6) {
        return 0;
    }
    if (pos[0] < M730_AT(f32, thisP, 4) || pos[0] > M730_AT(f32, thisP, 8)
        || pos[2] < M730_AT(f32, thisP, 0xC) || pos[2] > M730_AT(f32, thisP, 0x10)) {
        return 0;
    }
    fn_1_285EC((M730MODELREC *)thisP, 0x40000002);
    M730_BITS(thisP, 0x14)->b6 = 1;
    p = lbl_1_rodata_4D8;
    p.x = lbl_1_rodata_4C4 * (M730_AT(f32, thisP, 4) + M730_AT(f32, thisP, 8));
    p.z = lbl_1_rodata_4C4 * (M730_AT(f32, thisP, 0xC) + M730_AT(f32, thisP, 0x10));
    eff = fn_1_13F6C(0x18);
    if (eff != 0) {
        e2 = eff;
        fn_1_28108((M730MODELREC *)e2, 0x6C0012);
        fn_1_234D0((u8 *)&((M730HITEFF *)e2)->obj, 5);
        ((M730HITEFF *)e2)->unk14 = lbl_1_data_430;
        (*(void **)&((M730HITEFF *)e2)->obj.vtbl) = lbl_1_data_430 + 8;
        fn_1_28948((M730MODELREC *)e2, 4);
        fn_1_286D4((M730MODELREC *)e2, &p);
        eff = e2;
    }
    fn_1_111DC(1, 0x5E1, &p);
    return 1;
}

/* Player object, knocked out by a bomb: random launch speed, despawn, spin animation, vibration state; the last
 * player standing reports 4 to the game. */
void fn_1_8D9C(u8 *thisP)
{
    if (!((M730BITS *)&((M730MGPLAYER *)thisP)->unk40)->b6) {
        ((M730BITS *)&((M730MGPLAYER *)thisP)->unk40)->b6 = 1;
        ((M730MGPLAYER *)thisP)->unk5C.y = fn_1_30C8(16.0);
        ((M730MGPLAYER *)thisP)->unk5C.z = fn_1_30C8(-16.0);
        ((M730MGPLAYER *)thisP)->unk68 = 0.0f;
        fn_1_93D8(thisP);
        fn_1_2BDC4((s32 *)thisP, 2, 0x18);
        fn_1_17F10((u8 *)&((M730MGPLAYER *)thisP)->chr.ch, 0xB0001B, (f32)fn_1_AE0(0.2), 0.0f, 0x40000001);
        M730_SET_CB(((M730MGPLAYER *)thisP)->unk30, lbl_1_data_564);
        if ((lbl_1_bss_FC -= 1) == 0) {
            fn_1_1E3BC(0, 4, 0.0f);
        }
    }
}

/* Player object, knocked-out state: chases a fixed point until the fall animation finishes, then reports 1 and idles. */
void fn_1_90BC(u8 *thisP)
{
    if (!((M730BITS *)&((M730MGPLAYER *)thisP)->unk40)->b7) {
        if (!fn_1_98A4(thisP)) {
            if (((M730BITS *)&((M730MGPLAYER *)thisP)->unk40)->b3) {
                Vec v = lbl_1_rodata_590;

                MgActorVecChase(((M730MGPLAYER *)thisP)->unk3C, &v, fn_1_30C8(4.0), 0.0f);
            }
            return;
        }
        if (((M730MGPLAYER *)thisP)->unk3C->stunType != 0) {
            return;
        }
    }
    fn_1_1E3BC(1, 1, 0.0f);
    M730_SET_CB(((M730MGPLAYER *)thisP)->unk30, lbl_1_data_588);
}

/* Static initializer: frame counts, camera angle, tuning floats for the player objects. */
void fn_1_9B28(void)
{
    lbl_1_bss_D8 = fn_1_B64(5);
    lbl_1_bss_DC = fn_1_B90(30);
    lbl_1_bss_E0 = 0.27240694f;
    lbl_1_bss_E4 = fn_1_B90(2);
    lbl_1_bss_E8 = 210;
    lbl_1_bss_EC = 210;
    lbl_1_bss_F0 = 60.0f;
    lbl_1_bss_F4 = 600.0f - lbl_1_bss_F0;
    lbl_1_bss_F8 = 11.0f;
}

/* Starts the overlay motion for key (and sets its speed to 1). */
void fn_1_2A19C(M730MODEL2 *c, u32 key)
{
    s16 mdl = (s16)(s32)c->m.id;
    s16 mdl2;

    Hu3DMotionOverlaySet(mdl, fn_1_2A378(c, key));
    mdl2 = (s16)(s32)c->m.id;
    Hu3DMotionOverlaySpeedSet(mdl2, lbl_1_rodata_C60);
}

/* Effect model spawn state: shows the model, picks random launch values (+0x2C/+0x30) and its state delegate (+0x10). */
void fn_1_AE24(u8 *thisP)
{
    fn_1_29F94((M730CHAR *)thisP, 0x6C001B, 0);
    fn_1_2A19C((M730MODEL2 *)thisP, 0x6C001C);
    fn_1_285EC((M730MODELREC *)thisP, 0x40000002);
    fn_1_285EC((M730MODELREC *)thisP, 0x40000400);
    ((M730FRASH *)thisP)->unk2C = fn_1_2CCD8(0.4f, 1.0f);
    ((M730FRASH *)thisP)->unk30 = fn_1_2CCD8(0.4f, 1.0f);
    M730_SET_CB(((M730FRASH *)thisP)->unk10, lbl_1_data_63C);
}
#pragma dont_inline off

extern M730DELEGATE lbl_1_data_630;
extern M730DELEGATE lbl_1_data_648;
extern M730DELEGATE lbl_1_data_654;
extern M730DELEGATE lbl_1_data_66C;
extern M730DELEGATE lbl_1_data_678;

#pragma dont_inline on
/* Frash state, wait: once the model is done (or the done flag is set) hides it and clears the state. */
void fn_1_AC4C(u8 *thisP)
{
    if (fn_1_298B8(thisP) || ((M730BITS *)&((M730FRASH *)thisP)->unk20)->b7) {
        fn_1_285B4(thisP, 0x40000002);
        M730_SET_CB(((M730FRASH *)thisP)->unk10, lbl_1_rodata_778);
    }
}

/* Frash state, sound queue: when the wait runs out plays the next queued sound and loads the next delay; an empty
 * queue switches to state data_630. */
void fn_1_ACE4(u8 *thisP)
{
    u8 done = 0;
    s32 t;
    M730SNDEV **pd;
    M730SNDEV *ev;

    if (((M730FRASH *)thisP)->unk34 > 0) {
        if (--((M730FRASH *)thisP)->unk34 == 0) {
            done = 1;
        }
    }
    if (done) {
        pd = &(*(M730SNDEV **)&((M730FRASH *)thisP)->unk60.data);
        ev = *pd;
        fn_1_FF50(ev->id);
        pd = &(*(M730SNDEV **)&((M730FRASH *)thisP)->unk60.data);
        ev = *pd;
        fn_1_D92C((M730VEC *)&((M730FRASH *)thisP)->unk60, (void **)ev);
        if ((*(u32 *)&((M730FRASH *)thisP)->unk60.count) == 0) {
            M730_SET_CB(((M730FRASH *)thisP)->unk10, lbl_1_data_630);
        } else {
            pd = &(*(M730SNDEV **)&((M730FRASH *)thisP)->unk60.data);
            ev = *pd;
            t = ev->delay;
            ((M730FRASH *)thisP)->unk34 = t;
        }
    }
    if (((M730BITS *)&((M730FRASH *)thisP)->unk20)->b7) {
        fn_1_285B4(thisP, 0x40000002);
        M730_SET_CB(((M730FRASH *)thisP)->unk10, lbl_1_rodata_778);
    }
}

/* Frash state, shrink. */
void fn_1_AF08(u8 *thisP)
{
    s32 n = 0;
    s32 t;

    if (fn_1_298B8(thisP) || fn_1_29588((M730MODELREC *)thisP) >= ((M730FRASH *)thisP)->unk2C * fn_1_29674((M730MODELREC *)thisP)) {
        fn_1_285B4(thisP, 0x40000002);
        n++;
    }
    if (fn_1_29A48((M730MODELREC *)thisP) || fn_1_2960C((M730MODELREC *)thisP) >= ((M730FRASH *)thisP)->unk30 * fn_1_296A8((M730MODELREC *)thisP)) {
        fn_1_285B4(thisP, 0x40000400);
        n++;
    }
    if (n >= 2) {
        t = fn_1_B90(1);
        ((M730FRASH *)thisP)->unk34 = t;
        M730_SET_CB(((M730FRASH *)thisP)->unk10, lbl_1_data_648);
    }
}

/* Frash state, countdown: when it runs out resets the model set at +0x28, waits half a second and switches to
 * state data_654. */
void fn_1_B03C(u8 *thisP)
{
    u8 done = 0;
    M730MODELSET *set;
    s32 t;

    if (((M730FRASH *)thisP)->unk34 > 0) {
        if (--((M730FRASH *)thisP)->unk34 == 0) {
            done = 1;
        }
    }
    if (((M730FRASH *)thisP)->unk34 <= 0) {
        set = (*(M730MODELSET **)&((M730FRASH *)thisP)->unk28);
        fn_1_C0BC(set);
        t = (s32)fn_1_AE0(0.5);
        ((M730FRASH *)thisP)->unk34 = t;
        M730_SET_CB(((M730FRASH *)thisP)->unk10, lbl_1_data_654);
    }
}

/* Frash state, wait for the two part objects (+0x24, +0x28) to finish, then starts the next state (data_66C). */
void fn_1_B1C4(u8 *thisP)
{
    M730CHAR *a = (*(M730CHAR **)&((M730FRASH *)thisP)->unk28);
    M730CHAR *b;

    if (fn_1_C080(a) || (b = (*(M730CHAR **)&((M730FRASH *)thisP)->unk24), fn_1_C080(b))) {
        return;
    }
    if (((M730BITS *)&((M730FRASH *)thisP)->unk20)->b7) {
        M730_SET_CB(((M730FRASH *)thisP)->unk10, lbl_1_rodata_778);
    } else {
        fn_1_285B4(thisP, 0x40000004);
        fn_1_285B4(thisP, 0x40000800);
        fn_1_285EC((M730MODELREC *)thisP, 0x40000002);
        fn_1_285EC((M730MODELREC *)thisP, 0x40000400);
        M730_SET_CB(((M730FRASH *)thisP)->unk10, lbl_1_data_66C);
    }
}

/* Frash state, vanish: when the model is done and still has its motion hides the parts, plays sound 0x5E8, waits 1 s and
 * switches to state data_678. */
void fn_1_B2F8(u8 *thisP)
{
    s32 t;

    if (!(fn_1_298B8(thisP) && fn_1_29A48((M730MODELREC *)thisP))) {
        return;
    }
    fn_1_285EC((M730MODELREC *)thisP, 0x40000004);
    fn_1_285EC((M730MODELREC *)thisP, 0x40000800);
    fn_1_285B4(thisP, 0x40000002);
    fn_1_29ABC((M730MODELREC *)thisP);
    fn_1_29F94((M730CHAR *)thisP, 0x6C001D, 0);
    fn_1_FF50(0x5E8);
    t = fn_1_B90(1);
    ((M730FRASH *)thisP)->unk34 = t;
    M730_SET_CB(((M730FRASH *)thisP)->unk10, lbl_1_data_678);
}

/* Frash state, final: when the countdown ends resets both part objects; deletes the state when the model is done. */
void fn_1_B3F0(u8 *thisP)
{
    u8 done = 0;
    u8 *a;
    u8 *b;

    if (((M730FRASH *)thisP)->unk34 > 0) {
        if (--((M730FRASH *)thisP)->unk34 == 0) {
            done = 1;
        }
    }
    if (done) {
        a = ((M730FRASH *)thisP)->unk24;
        fn_1_C53C(a);
        b = ((M730FRASH *)thisP)->unk28;
        fn_1_C53C(b);
    }
    if (fn_1_298B8(thisP)) {
        M730_SET_CB(((M730FRASH *)thisP)->unk10, lbl_1_rodata_778);
    }
}
#pragma dont_inline off

extern M730DELEGATE lbl_1_data_600;
extern M730DELEGATE lbl_1_data_60C;
extern M730DELEGATE lbl_1_data_618;
extern M730DELEGATE lbl_1_data_624;

#define M730_SNDQ_PUSH(thisP, ev, n) \
    pd##n = &M730_AT(M730SNDEV *, thisP, 0x68); \
    end##n = *pd##n + M730_AT(s32, thisP, 0x64); \
    fn_1_D9D4((M730VEC *)((u8 *)(thisP) + 0x60), end##n, 1, &(ev))

#pragma dont_inline on
/* Frash state, idle: when the model finishes picks the next phase from +0x1C (0 and 1 play one sound and wait, 2 and 3
 * queue several timed sounds, 4 runs the fade-in state fn_1_AE24); the done flag clears the state instead. */
void fn_1_A7CC(u8 *thisP)
{
    M730SNDEV ev0;
    M730SNDEV ev1;
    M730SNDEV ev2;
    M730SNDEV ev3;
    M730SNDEV ev4;
    M730SNDEV ev5;
    M730SNDEV ev6;
    s32 t;
    M730SNDEV **pd0, **pd1, **pd2, **pd3, **pd4, **pd5, **pd6;
    M730SNDEV *end0, *end1, *end2, *end3, *end4, *end5, *end6;

    if (fn_1_298B8(thisP)) {
        if (((M730BITS *)&((M730FRASH *)thisP)->unk20)->b7) {
            M730_SET_CB(((M730FRASH *)thisP)->unk10, lbl_1_rodata_778);
            return;
        }
        switch (((M730FRASH *)thisP)->unk1C) {
        case 0:
            fn_1_29F94((M730CHAR *)thisP, 0x6C0018, 0);
            fn_1_285EC((M730MODELREC *)thisP, 0x40000002);
            fn_1_FF50(0x5E3);
            M730_SET_CB(((M730FRASH *)thisP)->unk10, lbl_1_data_600);
            break;
        case 1:
            fn_1_29F94((M730CHAR *)thisP, 0x6C0017, 0);
            fn_1_285EC((M730MODELREC *)thisP, 0x40000002);
            fn_1_FF50(0x5E2);
            M730_SET_CB(((M730FRASH *)thisP)->unk10, lbl_1_data_60C);
            break;
        case 2:
            fn_1_29F94((M730CHAR *)thisP, 0x6C0019, 0);
            fn_1_285EC((M730MODELREC *)thisP, 0x40000002);
            ev0.id = 0x5E2;
            ev0.delay = 0;
            M730_SNDQ_PUSH(thisP, ev0, 0);
            t = (s32)fn_1_AE0(1.5);
            ev1.id = 0x5E3;
            ev1.delay = t;
            M730_SNDQ_PUSH(thisP, ev1, 1);
            ((M730FRASH *)thisP)->unk34 = 1;
            M730_SET_CB(((M730FRASH *)thisP)->unk10, lbl_1_data_618);
            break;
        case 3:
            fn_1_29F94((M730CHAR *)thisP, 0x6C001A, 0);
            fn_1_285EC((M730MODELREC *)thisP, 0x40000002);
            ev2.id = 0x5E4;
            ev2.delay = 0;
            M730_SNDQ_PUSH(thisP, ev2, 2);
            t = (s32)fn_1_AE0(0.6666666666666666);
            ev3.id = 0x5E5;
            ev3.delay = t;
            M730_SNDQ_PUSH(thisP, ev3, 3);
            t = (s32)fn_1_AE0(1.6333333333333333);
            ev4.id = 0x5E6;
            ev4.delay = t;
            M730_SNDQ_PUSH(thisP, ev4, 4);
            t = (s32)fn_1_AE0(1.8666666666666667);
            ev5.id = 0x5E6;
            ev5.delay = t;
            M730_SNDQ_PUSH(thisP, ev5, 5);
            t = (s32)fn_1_AE0(1.25);
            ev6.id = 0x5E4;
            ev6.delay = t;
            M730_SNDQ_PUSH(thisP, ev6, 6);
            ((M730FRASH *)thisP)->unk34 = 1;
            M730_SET_CB(((M730FRASH *)thisP)->unk10, lbl_1_data_624);
            break;
        case 4:
            fn_1_AE24(thisP);
            break;
        }
    }
}
#pragma dont_inline off

extern M730DELEGATE lbl_1_data_690;
extern u8 lbl_1_data_258[];
extern u8 lbl_1_data_28C[];
extern u8 lbl_1_data_26C[];
extern u8 lbl_1_data_2A0[];
extern char lbl_1_data_6A3[];
extern f32 lbl_1_rodata_364;
extern f32 lbl_1_rodata_368;
extern f32 lbl_1_rodata_36C;
extern f32 lbl_1_rodata_370;
extern f32 lbl_1_rodata_374;
extern f32 lbl_1_rodata_378;
extern f32 lbl_1_rodata_37C;
extern f32 lbl_1_rodata_20;

/* Fuse anchor (0x14): name of a model object, the tile it burns on and up to two linked slot indices (-1 = none). */
typedef struct M730Anchor_s {
    /* 0x00 */ char name[8];
    /* 0x08 */ u8 *obj;
    /* 0x0C */ s32 idxA;
    /* 0x10 */ s32 idxB;
} M730ANCHOR; /* size 0x14 */


/* Spark base constructor: sets the vtable and registers the spark in the effect manager (bss_4C), creating the
 * manager on first use. */
M730SPARK *fn_1_3AC8(M730SPARK *volatile thisP)
{
    M730RIPPLEMGR *mgr;
    M730RIPPLEMGR *o;
    M730VEC_777 *vec;
    s32 **pd;
    s32 *end;

    *(void **)thisP = lbl_1_data_28C;
    *(f32 *)((u8 *)thisP + 4) = lbl_1_rodata_360;
    mgr = lbl_1_bss_4C;
    if (mgr == 0) {
        M730RIPPLEMGR *n = fn_1_13F6C(0x24);

        if (n != 0) {
            lbl_1_bss_4C = n;
            o = n;
            fn_1_234D0(o, 5);
            fn_1_25A64((M730HOOK *)&o->model);
            o->vt = lbl_1_data_26C;
            o->vt2 = lbl_1_data_26C + 0x10;
            n->vt = lbl_1_data_2A0;
            n->vt2 = lbl_1_data_2A0 + 0x10;
            M730_SVecInit((M730SVEC *)&n->vec);
            fn_1_28948((M730MODELREC *)&n->model, 2);
        }
    }
    mgr = lbl_1_bss_4C;
    vec = &mgr->vec;
    pd = (s32 **)&vec->data;
    end = *pd + vec->count;
    fn_1_44D4((M730INTVEC *)vec, end, 1, (s32 *)&thisP);
    return thisP;
}

#pragma dont_inline on
/* Spark constructor: start position a, velocity b plus a random jitter; random spin, full life. */
struct M730Spark_s *fn_1_38B8(struct M730Spark_s *this_, Vec *a, Vec *b)
{
    M730SPARK *thisP = this_;
    f32 r1;
    f32 d1;
    f32 e1;
    f32 r2;
    f32 d2;
    f32 e2;
    f32 r3;
    f32 d3;
    f32 e3;

    fn_1_3AC8(thisP);
    *(void **)thisP = lbl_1_data_258;
    thisP->pos = *a;
    thisP->vel = *b;
    thisP->scale = lbl_1_rodata_364;
    thisP->rot = fn_1_4968(fn_1_2CCD8(lbl_1_rodata_368, lbl_1_rodata_36C));
    thisP->life = lbl_1_rodata_36C;
    r1 = fn_1_2CCA0(lbl_1_rodata_370);
    d1 = lbl_1_rodata_374 * r1;
    e1 = d1;
    thisP->pos.y -= e1;
    r2 = fn_1_2CCD8(lbl_1_rodata_378, lbl_1_rodata_37C);
    d2 = lbl_1_rodata_374 * r2;
    e2 = d2;
    thisP->pos.x += e2;
    r3 = fn_1_2CCD8(lbl_1_rodata_378, lbl_1_rodata_37C);
    d3 = lbl_1_rodata_374 * r3;
    e3 = d3;
    thisP->pos.z += e3;
    return thisP;
}

/* Moves the fuse tile to pos: a collision hit snaps it to the hit point, falling below the floor clamps it; both
 * pop the tile (fn_1_458). Returns 1 when it popped. */
u8 fn_1_2EC(u8 *thisP, Vec *pos)
{
    MGACTOR_COLMAP_POLY poly;
    u8 hit;

    if (M730_BITS(thisP, 0x2C)->b7) {
        M730_BITS(thisP, 0x2C)->b7 = 0;
        fn_1_111DC(1, 0x5EB, pos);
    }
    hit = MgActorColMapPolyGet((Vec *)(thisP + 0x38), pos, 4, &poly) != 0;
    if (hit) {
        M730_AT(f32, thisP, 0x38) = poly.pos.x;
        M730_AT(f32, thisP, 0x3C) = poly.pos.y;
        M730_AT(f32, thisP, 0x40) = poly.pos.z;
        fn_1_458(thisP);
    } else {
        M730_AT(f32, thisP, 0x38) = pos->x;
        M730_AT(f32, thisP, 0x3C) = pos->y;
        M730_AT(f32, thisP, 0x40) = pos->z;
        if (M730_AT(f32, thisP, 0x3C) <= lbl_1_rodata_20) {
            M730_AT(f32, thisP, 0x3C) = lbl_1_rodata_20;
            fn_1_458(thisP);
            hit = 1;
        }
    }
    fn_1_286D4((M730MODELREC *)(thisP + 0x10), (Vec *)(thisP + 0x38));
    return hit;
}

/* vector<Anchor>::erase(pos): moves the later elements down by one and returns pos. */
M730ANCHOR *fn_1_CBEC(M730SVEC *v, M730ANCHOR *pos)
{
    M730ANCHOR **pd;
    M730ANCHOR *end;
    M730ANCHOR *dst;
    M730ANCHOR *src;
    s32 n;

    pd = (M730ANCHOR **)&v->data;
    end = *pd + v->count;
    n = (end - pos) - 1;
    if (n != 0) {
        dst = pos;
        for (src = pos + 1; src < end; src++) {
            dst->name[0] = src->name[0];
            dst->name[1] = src->name[1];
            dst->name[2] = src->name[2];
            dst->name[3] = src->name[3];
            dst->name[4] = src->name[4];
            dst->name[5] = src->name[5];
            dst->name[6] = src->name[6];
            dst->name[7] = src->name[7];
            dst->obj = src->obj;
            dst->idxA = src->idxA;
            dst->idxB = src->idxB;
            dst++;
        }
    }
    pd = (M730ANCHOR **)&v->data;
    end = *pd + (--v->count);
    return pos;
}

/* Fuse update: moves each anchor's tile to its model object's position; when one pops it reports 2 to the game,
 * queues the linked slots (or the position) for the bomb pass, drops the anchor and plays a sound. */
void fn_1_B7C4(u8 *thisP)
{
    M730ANCHOR **pd;
    M730ANCHOR *it;
    M730ANCHOR *next;
    Vec pos;
    s32 a;
    s32 b;
    s32 **pe;

    if (M730_AT(u32, thisP, 0x3C) != 0) {
        pd = &M730_AT(M730ANCHOR *, thisP, 0x40);
        it = *pd;
        while (it != (M730ANCHOR *)(M730_AT(u8 *, thisP, 0x40) + M730_AT(u32, thisP, 0x3C) * sizeof(M730ANCHOR))) {
            fn_1_29418(M730_AT(M730MODELREC *, thisP, 0x44), it->name, &pos);
            if (fn_1_2EC(it->obj, &pos)) {
                fn_1_1E3BC(0, 2, 0.0f);
                a = it->idxA;
                b = it->idxB;
                if (a >= 0) {
                    pe = &M730_AT(s32 *, thisP, 0x50);
                    fn_1_44D4((M730INTVEC *)(thisP + 0x48), *pe + M730_AT(s32, thisP, 0x4C), 1, &a);
                }
                if (b >= 0) {
                    pe = &M730_AT(s32 *, thisP, 0x50);
                    fn_1_44D4((M730INTVEC *)(thisP + 0x48), *pe + M730_AT(s32, thisP, 0x4C), 1, &b);
                }
                if (a < 0 && b < 0) {
                    pe = (s32 **)&M730_AT(Vec *, thisP, 0x5C);
                    fn_1_D37C((M730VEC *)(thisP + 0x54), (Vec *)*pe + M730_AT(s32, thisP, 0x58), 1, &pos);
                }
                next = fn_1_CBEC((M730SVEC *)(thisP + 0x38), it);
                it = next - 1;
                fn_1_FF50(0x5EC);
            }
            it++;
        }
    }
}

/* Spark pass: builds the line segments (one per queued slot edge plus one per queued position), shuffles them and
 * starts a spark at the first two. */
void fn_1_B948(u8 *thisP)
{
    M730SVEC list;
    M730SEG seg;
    M730SEG tmp;
    Mtx m;
    char name[8];
    u32 i;
    M730SEG *begin;
    M730SEG *end;
    M730SEG *it;
    M730SEG *last;
    M730SEG *other;
    s32 n;
    s32 cnt;

    if (M730_AT(u32, thisP, 0x4C) != 0) {
        M730_SVecInit(&list);
        for (i = 0; i < M730_AT(u32, thisP, 0x4C); i++) {
            s32 *idx = M730_AT(s32 *, thisP, 0x50) + i;

            sprintf(name, lbl_1_data_6A3, *idx + 1);
            seg.a.x = 0.0f;
            seg.a.y = 0.0f;
            seg.a.z = 0.0f;
            seg.b.x = (f32)fn_1_EBEC(-0x18);
            seg.b.y = 0.0f;
            seg.b.z = 0.0f;
            fn_1_28B9C(M730_AT(M730MODELREC *, thisP, 0x44), name, m);
            PSMTXMultVec(m, &seg.a, &seg.a);
            PSMTXMultVecSR(m, &seg.b, &seg.b);
            fn_1_E00C((M730VEC *)&list, (Vec *)((M730SEG *)list.data + list.count), 1, (Vec *)&seg);
        }
        for (i = 0; i < M730_AT(u32, thisP, 0x58); i++) {
            Vec *p = M730_AT(Vec *, thisP, 0x5C) + i;

            seg.a = *p;
            seg.b.x = 0.0f;
            seg.b.y = 0.0f;
            seg.b.z = 0.0f;
            fn_1_E00C((M730VEC *)&list, (Vec *)((M730SEG *)list.data + list.count), 1, (Vec *)&seg);
        }
        end = (M730SEG *)list.data + list.count;
        begin = list.data;
        n = end - begin;
        if (n > 1) {
            last = end - 1;
            for (it = begin; it < last; it++) {
                other = it + fn_1_2CC1C(n);
                tmp = *it;
                *it = *other;
                *other = tmp;
                n--;
            }
        }
        cnt = list.count;
        if (cnt >= 2) {
            cnt = 2;
        }
        for (i = 0; (s32)i < cnt; i++) {
            M730SEG *s = (M730SEG *)list.data + i;

            fn_1_3864(&s->a, &s->b);
        }
        fn_1_E818((M730VEC *)&list, 0);
    }
}

/* Fuse state: updates the anchors and the spark pass; when no anchor is left and the model is done reports 1 to
 * the game and switches to state data_690. */
void fn_1_B610(u8 *thisP)
{
    fn_1_B7C4(thisP);
    fn_1_B948((u8 *)thisP);
    if (M730_AT(u32, thisP, 0x3C) == 0) {
        M730MODELREC *m = M730_AT(M730MODELREC *, thisP, 0x44);

        if (fn_1_298B8(m)) {
            fn_1_1E3BC(1, 1, 2.0f);
            M730_SET_CB(M730_AT(M730DELEGATE, thisP, 0x10), lbl_1_data_690);
        }
    }
}
#pragma dont_inline off

extern Vec lbl_1_rodata_6AC;
extern Vec lbl_1_rodata_6B8;
extern M730DELEGATE lbl_1_data_6B8;

/* Fuse particle state: moves it down by a step; once the model is done or it has travelled more than 1700 units from
 * its start line it hides, reports 2 to the game, plays a sound and switches to state data_6B8. */
void fn_1_C124(u8 *thisP)
{
    Vec far;
    Vec p;
    f32 limit;
    f32 dist;
    Mtx *mtx;

    if (fn_1_298B8(thisP + 0x18)) {
        fn_1_285B4(thisP + 0x18, 1);
    }
    M730_AT(f32, thisP, 0x24) -= (f32)fn_1_EBEC(0x18);
    far = lbl_1_rodata_6AC;
    far.z = 850.0f;
    limit = 1700.0f;
    p = lbl_1_rodata_6B8;
    p.z = -300.0f;
    mtx = fn_1_28B14((M730MODELREC *)thisP);
    PSMTXMultVec(*mtx, &p, &p);
    dist = sqrt(PSVECSquareDistance(&p, &far));
    if (dist > limit) {
        fn_1_285B4(thisP + 0x1A, 1);
        fn_1_1E3BC(0, 2, 0.0f);
        fn_1_FF50(0x5EA);
        M730_SET_CB(M730_AT(M730DELEGATE, thisP, 4), lbl_1_data_6B8);
    }
}

#pragma dont_inline on
/* Fuse particle drift state: accelerates, and hides once it has moved 2000 units. */
void fn_1_C428(u8 *thisP)
{
    M730_AT(f32, thisP, 0x28) = M730_AT(f32, thisP, 0x28) + fn_1_EBD8(900.0);
    M730_AT(f32, thisP, 0x20) += (f32)fn_1_EBEC(0x18);
    M730_AT(f32, thisP, 0x24) += (f32)fn_1_EBEC(0x18);
    if (M730_AT(f32, thisP, 0x20) > 2000.0f) {
        fn_1_285B4(thisP, 1);
        M730_SET_CB(M730_AT(M730DELEGATE, thisP, 4), lbl_1_rodata_778);
    }
}
#pragma dont_inline off

/* ---- Job r1p4: debug draw dtors, display list cache dtor, broadcaster map, model2 ctor/motion set ---- */
#pragma dont_inline off

/* Display list cache destructor. */
M730DLCACHE *fn_1_25CCC(M730DLCACHE *c, s16 del)
{
    if (c != 0) {
        if (&c->entries != 0 && &c->entries != 0) {
            fn_1_26694((M730VEC *)&c->entries, 0);
        }
        if (c != 0) {
            fn_1_1406C(c->buf);
        }
        if (del > 0) {
            fn_1_1406C(c);
        }
    }
    return c;
}

/* Broadcaster map: lower_bound(key). */
void fn_1_22CB0(BCNODE **out, BCMAP *m, s32 *key)
{
    BCNODE **cr = BcRoot(m);
    BCNODE *cur = *cr;
    BCNODE *best = (BCNODE *)BcRoot(m);
    BCNODE **o1;
    BCNODE **o2;

    while (cur != 0) {
        if (MapLess(&m->cmp, &cur->pair.key, key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    *out = best;
    o1 = out;
    o2 = o1;
}

/* Broadcaster map: upper_bound(key). */
void fn_1_22D48(BCNODE **out, BCMAP *m, s32 *key)
{
    BCNODE **cr = BcRoot(m);
    BCNODE *cur = *cr;
    BCNODE *best = (BCNODE *)BcRoot(m);
    BCNODE **o1;
    BCNODE **o2;

    while (cur != 0) {
        if (MapLess(&m->cmp, key, &cur->pair.key) != 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    *out = best;
    o1 = out;
    o2 = o1;
}

/* Pointer holder dtor: free the map the holder points to. */
void *fn_1_22AE4(void **pp, s16 del)
{
    if (pp != 0) {
        SPRCACHE *m = *pp;

        if (m != 0) {
            if (m != 0) {
                if (m != 0) {
                    SPRNODE **p = SprRoot(m);

                    if (*p != 0) {
                        SPRNODE **q = SprRoot(m);

                        fn_1_22DE0(m, *q);
                    }
                }
            }
            fn_1_1406C(m);
        }
        if (del > 0) {
            fn_1_1406C(pp);
        }
    }
    return pp;
}

/* Model with a cache of joint motions (key -> motion id): ctor from a model id. */
M730MODEL2 *fn_1_29D3C(M730MODEL2 *m, u32 id)
{
    fn_1_284B8((M730MODELREC *)&m->m, (M730MODELREC *)id);
    {
        M730VECV *m1 = &m->motions;
        M730VECV *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return m;
}

/* Plays the joint motion `key` as the model's shape motion. */
void fn_1_2A214(M730MODEL2 *c, u32 key, u32 attr)
{
    s16 mdl = (s16)(s32)c->m.id;
    s16 mdl2;

    Hu3DMotionShapeSet(mdl, fn_1_2A378(c, key));
    mdl2 = (s16)(s32)c->m.id;
    Hu3DMotionShapeSpeedSet(mdl2, lbl_1_rodata_C60);
    fn_1_285EC((M730MODELREC *)&c->m, 0x400001C0);
    fn_1_285B4(&c->m, attr & 0x400001C0);
    if (((attr & ~0x40000000U) & 0x40000100U) != 0) {
        fn_1_294D8((M730MODELREC *)&c->m, fn_1_296DC((M730MODELREC *)&c->m));
    }
}

/* Appends every flagged node of the list (bss_130) with the given value to a vector of ints. */
void fn_1_174B0(M730INTVEC *vec, s32 value)
{
    M730FOCUS *cur = lbl_1_bss_130;

    while (cur != 0) {
        if (cur->flagB && cur->val == value) {
            s32 **pd = &vec->data;
            s32 *end = *pd + vec->count;

            fn_1_44D4(vec, end, 1, (s32 *)&cur);
        }
        cur = cur->next;
    }
}

/* Adds a functor (member function bound to an object) to a broadcaster under key. */
void fn_1_5BFC(M730BCAST *b, M730BOUND *bound, s32 key)
{
    M730FUNCTOR *f = fn_1_13F6C(sizeof(M730FUNCTOR));

    if (f != 0) {
        M730FUNCTOR *t = f;
        M730FUNCTOR *r;

        t->vtbl = &lbl_1_data_36C;
        t->vtbl = &lbl_1_data_35C;
        t->bound.mfn = bound->mfn;
        t->bound.obj = bound->obj;
        r = t;
        f = r;
    }
    fn_1_229D4(b, f, key);
}

/* Register functor f under key. */
void fn_1_229D4(M730BCAST *b, M730FUNCTOR *f, s32 key)
{
    BCPAIR pair;
    BCNODE *out[1];
    BCMAP *mp;
    BCMAP *m;

    pair.key = key;
    pair.f = f;
    m = b->tree;
    mp = m;
    fn_1_2324C(out, mp, &pair);
}

/* Broadcaster map: insert a (key, functor) pair (duplicates allowed); *out = the new node. */
void fn_1_2324C(BCNODE **out, BCMAP *m, BCPAIR *pair)
{
    BCNODE *parent = (BCNODE *)BcRoot(m);
    BCNODE **cr = BcRoot(m);
    BCNODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;
    BCNODE *nn;
    BCNODE **o1;
    BCNODE **o2;

    while (cur != 0) {
        parent = cur;
        if (MapLess(&m->cmp, &pair->key, &cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    nn = (BCNODE *)fn_1_23360((SPRCACHE *)m, (SPRNODE *)parent, left, upd, (SPRPAIR *)pair);
    *out = nn;
    o1 = out;
    o2 = o1;
}

/* ---- Job r1s4 ---- */
/* vector<DebugTriangle>::insert(pos, n, value). */
void fn_1_1B9D8(M730SVEC *v, M730DBGTRI *pos, u32 n, M730DBGTRI *val)
{
    M730DBGTRI *end;
    M730DBGTRI *old;
    M730DBGTRI *nbuf;
    M730DBGTRI *p;
    M730DBGTRI *q;
    s32 after;
    u32 cap;
    u32 newCount;
    u32 k;
    u32 maxn;

    if (n == 0) {
        return;
    }
    maxn = 0x0FFFFFFF;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], "vector::insert length error\n");
        fn_800F6464();
    }
    if (v->count + n <= (u32)v->unk0) {
        end = (M730DBGTRI *)v->data + v->count;
        after = end - pos;
        if (n > (u32)after) {
            p = end;
            k = n;
            while (k > (u32)after) {
                *p = *val;
                p++;
                k--;
                v->count++;
            }
            for (q = pos; q < end; q++) {
                *p = *q;
                p++;
                v->count++;
            }
            for (p = pos, k = after; k != 0; k--) {
                *p = *val;
                p++;
            }
        } else {
            p = end;
            for (q = end - n; q < end; q++) {
                *p = *q;
                p++;
                v->count++;
            }
            if (end - (after - n) <= val && val < end) {
                val += n;
            }
            p = end;
            q = pos + (after - n);
            while (q > pos) {
                --q;
                --p;
                *p = *q;
            }
            for (p = pos, k = n; k != 0; k--) {
                *p = *val;
                p++;
            }
        }
    } else {
        M730SVEC tmp;

        old = v->data;
        newCount = v->count + n;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = 0;
        cap = (v->unk0 != 0) ? (u32)v->unk0 : 1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        nbuf = fn_1_13F6C(cap * sizeof(M730DBGTRI));
        if (nbuf == 0) {
            fprintf(&__files[2], "Memory allocation failure");
            fn_800F6464();
        }
        tmp.data = nbuf;
        tmp.unk0 = cap;
        p = nbuf;
        for (q = old; q < pos; q++) {
            *p = *q;
            p++;
            tmp.count++;
        }
        for (k = n; k != 0; k--) {
            *p = *val;
            p++;
            tmp.count++;
        }
        for (q = pos; q < old + v->count; q++) {
            *p = *q;
            p++;
            tmp.count++;
        }
        {
            s32 t0 = tmp.unk0;
            void *t1 = tmp.data;
            s32 t2 = tmp.count;

            tmp.unk0 = v->unk0;
            tmp.data = v->data;
            tmp.count = v->count;
            v->unk0 = t0;
            v->data = t1;
            v->count = t2;
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            fn_1_1406C(tmp.data);
        }
    }
}

/* ---- Job r1s5 ---- */
/* vector<DisplayListEntry>::insert(pos, n, value). */
void fn_1_25F48(M730SVEC *v, M730DLENTRY *pos, u32 n, M730DLENTRY *val)
{
    M730DLENTRY *end;
    M730DLENTRY *old;
    M730DLENTRY *nbuf;
    M730DLENTRY *p;
    M730DLENTRY *q;
    s32 after;
    u32 cap;
    u32 newCount;
    u32 k;
    u32 maxn;

    if (n == 0) {
        return;
    }
    maxn = 0x15555555;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], "vector::insert length error\n");
        fn_800F6464();
    }
    if (v->count + n <= (u32)v->unk0) {
        end = (M730DLENTRY *)v->data + v->count;
        after = end - pos;
        if (n > (u32)after) {
            p = end;
            k = n;
            while (k > (u32)after) {
                *p = *val;
                p++;
                k--;
                v->count++;
            }
            for (q = pos; q < end; q++) {
                *p = *q;
                p++;
                v->count++;
            }
            for (p = pos, k = after; k != 0; k--) {
                *p = *val;
                p++;
            }
        } else {
            p = end;
            for (q = end - n; q < end; q++) {
                *p = *q;
                p++;
                v->count++;
            }
            if (end - (after - n) <= val && val < end) {
                val += n;
            }
            p = end;
            q = pos + (after - n);
            while (q > pos) {
                --q;
                --p;
                *p = *q;
            }
            for (p = pos, k = n; k != 0; k--) {
                *p = *val;
                p++;
            }
        }
    } else {
        M730SVEC tmp;

        old = v->data;
        newCount = v->count + n;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = 0;
        cap = (v->unk0 != 0) ? (u32)v->unk0 : 1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        nbuf = fn_1_13F6C(cap * sizeof(M730DLENTRY));
        if (nbuf == 0) {
            fprintf(&__files[2], "Memory allocation failure");
            fn_800F6464();
        }
        tmp.data = nbuf;
        tmp.unk0 = cap;
        p = nbuf;
        for (q = old; q < pos; q++) {
            *p = *q;
            p++;
            tmp.count++;
        }
        for (k = n; k != 0; k--) {
            *p = *val;
            p++;
            tmp.count++;
        }
        for (q = pos; q < old + v->count; q++) {
            *p = *q;
            p++;
            tmp.count++;
        }
        {
            s32 t0 = tmp.unk0;
            void *t1 = tmp.data;
            s32 t2 = tmp.count;

            tmp.unk0 = v->unk0;
            tmp.data = v->data;
            tmp.count = v->count;
            v->unk0 = t0;
            v->data = t1;
            v->count = t2;
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            fn_1_1406C(tmp.data);
        }
    }
}

/* ---- Job r1s6 ---- */

/* vector<DebugCylinder>::insert(pos, n, value). */
void fn_1_1C5F0(M730SVEC *v, M730DBGCYL *pos, u32 n, M730DBGCYL *val)
{
    M730DBGCYL *end;
    M730DBGCYL *old;
    M730DBGCYL *nbuf;
    M730DBGCYL *p;
    M730DBGCYL *q;
    s32 after;
    u32 cap;
    u32 newCount;
    u32 k;
    u32 maxn;

    if (n == 0) {
        return;
    }
    maxn = 0x0FFFFFFF;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], "vector::insert length error\n");
        fn_800F6464();
    }
    if (v->count + n <= (u32)v->unk0) {
        end = (M730DBGCYL *)v->data + v->count;
        after = end - pos;
        if (n > (u32)after) {
            p = end;
            k = n;
            while (k > (u32)after) {
                *p = *val;
                p++;
                k--;
                v->count++;
            }
            for (q = pos; q < end; q++) {
                *p = *q;
                p++;
                v->count++;
            }
            for (p = pos, k = after; k != 0; k--) {
                *p = *val;
                p++;
            }
        } else {
            p = end;
            for (q = end - n; q < end; q++) {
                *p = *q;
                p++;
                v->count++;
            }
            if (end - (after - n) <= val && val < end) {
                val += n;
            }
            p = end;
            q = pos + (after - n);
            while (q > pos) {
                --q;
                --p;
                *p = *q;
            }
            for (p = pos, k = n; k != 0; k--) {
                *p = *val;
                p++;
            }
        }
    } else {
        M730SVEC tmp;

        old = v->data;
        newCount = v->count + n;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = 0;
        cap = (v->unk0 != 0) ? (u32)v->unk0 : 1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        nbuf = fn_1_13F6C(cap * sizeof(M730DBGCYL));
        if (nbuf == 0) {
            fprintf(&__files[2], "Memory allocation failure");
            fn_800F6464();
        }
        tmp.data = nbuf;
        tmp.unk0 = cap;
        p = nbuf;
        for (q = old; q < pos; q++) {
            *p = *q;
            p++;
            tmp.count++;
        }
        for (k = n; k != 0; k--) {
            *p = *val;
            p++;
            tmp.count++;
        }
        for (q = pos; q < old + v->count; q++) {
            *p = *q;
            p++;
            tmp.count++;
        }
        {
            s32 t0 = tmp.unk0;
            void *t1 = tmp.data;
            s32 t2 = tmp.count;

            tmp.unk0 = v->unk0;
            tmp.data = v->data;
            tmp.count = v->count;
            v->unk0 = t0;
            v->data = t1;
            v->count = t2;
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            fn_1_1406C(tmp.data);
        }
    }
}

