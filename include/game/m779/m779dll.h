#ifndef GAME_M779_M779DLL_H
#define GAME_M779_M779DLL_H

#include "dolphin.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/mgactor.h"
#include "game/mgdata.h"
#include "game/mgtimer.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/window.h"
#include "game/wipe.h"
#include "math.h"
#include "string.h"

/* m784DLL is a C++ minigame built on a small engine: a game shell object (derived from a thread
 * class) runs the game on its own OS thread, and an om object (fn_1_1FD3C) watches for exit. */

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

extern GAMESHELLVTBL lbl_1_data_838;

extern GAMESHELL *lbl_1_bss_44;

extern u8 lbl_1_bss_4F4;

extern u8 lbl_1_bss_4F5;

extern u8 lbl_1_bss_4F8;

extern u8 lbl_1_bss_4F9;

extern s32 lbl_1_bss_4EC;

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

/* Derived game object (size 0x378): shell at +0, thread at +0x30, event broadcaster at +0x368. */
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

/* Base class constructors/destructors (other slices). */
extern int printf(const char *fmt, ...);

struct M784Look_s;

struct M784Pose_s;

extern void __ptmf_scall(void);

struct M784Emitter_s;

extern u8 lbl_1_data_2C4[];

extern u8 lbl_1_data_2A0[];

extern M784DELEGATE lbl_1_data_30C;

extern M784DELEGATE lbl_1_data_318;

extern void *lbl_1_bss_20; /* view singleton */

extern void *lbl_1_bss_34; /* view singleton */

extern void *lbl_1_bss_38; /* view singleton */

extern void *lbl_1_bss_3C; /* view singleton */

extern void *lbl_1_bss_1C; /* view singleton */

extern void *lbl_1_bss_18; /* view singleton */

extern void *lbl_1_bss_4A8; /* view singleton */

extern void *lbl_1_bss_4CC; /* view singleton */

extern void *lbl_1_bss_40; /* view singleton */

extern void *lbl_1_bss_F04; /* view singleton */

typedef struct M784ModelRec_s {
    /* 0x00 */ s16 model;
} M784MODELREC;

static inline s16 ModelRecId(M784MODELREC *r)
{
    return (s16)(s32)r->model; // MATCH HACK
}

/* Scale node of a cell model (fn_1_211DC returns it): only the scale vector is touched. */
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

s32 fn_1_F8C8(s32 id);

void fn_1_F8F0(s32 id);

asm void fn_1_AD68(void);

asm void fn_1_AD70(void);

asm void fn_1_AD78(void);

asm void fn_1_28070(void);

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

void fn_1_11B4(void);

void fn_1_30CC(void);

void fn_1_7964(void);

void fn_1_7968(void);

void fn_1_82D8(void);

void fn_1_F944(void);

void fn_1_16FD4(void);

void fn_1_16FD8(void);

void fn_1_20448(void);

void fn_1_205E8(void);

void fn_1_250DC(void);

void fn_1_2811C(void);

M784VIEW *fn_1_1094(M784VIEW *thisP, s16 del);

M784VIEW *fn_1_37BC(M784VIEW *thisP, s16 del);

M784VIEW *fn_1_6B1C(M784VIEW *thisP, s16 del);

M784VIEW *fn_1_7E04(M784VIEW *thisP, s16 del);

M784VIEW *fn_1_9684(M784VIEW *thisP, s16 del);

M784VIEW *fn_1_9E48(M784VIEW *thisP, s16 del);

M784VIEW *fn_1_135BC(M784VIEW *thisP, s16 del);

M784VIEW *fn_1_1B3D8(M784VIEW *thisP, s16 del);

M784VIEW *fn_1_1EAA0(M784VIEW *thisP, s16 del);

M784VIEW *fn_1_2050C(M784VIEW *thisP, s16 del);

M784VIEW *fn_1_2956C(M784VIEW *thisP, s16 del);

f32 SecToFramesF32(f32 sec);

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

typedef struct M784Emitter_s M784EMITTER;

struct M784Ring_s;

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

struct M784Player_s;

struct M784StateObj_s;

M784INTVEC *fn_1_4EB0(M784INTVEC *thisP, s16 del);

M784INTVEC *fn_1_1481C(M784INTVEC *thisP, s16 del);

M784INTVEC *fn_1_2136C(M784INTVEC *thisP, s16 del);

M784INTVEC *fn_1_4F44(M784INTVEC *thisP, s16 del);

M784INTVEC *fn_1_78D8(M784INTVEC *thisP, s16 del);

M784INTVEC *fn_1_148B0(M784INTVEC *thisP, s16 del);

M784INTVEC *fn_1_21400(M784INTVEC *thisP, s16 del);

M784INTVEC *fn_1_251D4(M784INTVEC *thisP, s16 del);

M784INTVEC *fn_1_2A0E4(M784INTVEC *thisP, s16 del);

M784INTVEC *fn_1_6B78(M784INTVEC *thisP, s16 del);

M784INTVEC *fn_1_7E60(M784INTVEC *thisP, s16 del);

typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;

extern FILESTUB __files[];

extern void fn_800F6464(void); /* abort */

#define M784_VEC_MAX 0x3FFFFFFF

static inline u32 VecAllocMax(void)
{
    return M784_VEC_MAX;
}

static inline u32 VecMaxSize2(M784INTVEC *vec)
{
    return VecAllocMax();
}

static inline u32 VecMaxSize(M784INTVEC *vec)
{
    return VecMaxSize2(vec);
}

static inline u32 VecCapacity(M784INTVEC *vec)
{
    return vec->unk0;
}

static inline s32 *VecEnd(M784INTVEC *vec)
{
    s32 **p = &vec->data;

    return *p + vec->count;
}

static inline s32 *VecCopyBackward(s32 *first, s32 *last, s32 *result)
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

static inline GAMESHELL *ShellGet(void)
{
    return lbl_1_bss_44;
}

GAMESHELL *fn_1_1FAB0(GAMESHELL *thisP);

GAMESHELL *fn_1_1FB34(GAMESHELL *thisP, s16 del);

void fn_1_1FCC0(GAMESHELL *shell);

void fn_1_1FD28(void);

void fn_1_221EC(void);

void fn_1_22200(void);

void fn_1_1FD3C(OMOBJ *obj);

void fn_1_1FDE0(GAMESHELL *shell);

void fn_1_1FE4C(OMOBJ *obj);

void fn_1_1FF48(s32 player);

s32 fn_1_1FFBC(s32 player);

void fn_1_20090(void);

u8 fn_1_200F0(void);

void fn_1_2016C(void);

void fn_1_2034C(s32 record);

void fn_1_203CC(void);

void fn_1_203F8(void);

void fn_1_20424(void);

void fn_1_2044C(void *thread);

void fn_1_204AC(void *thread);

f64 fn_1_11B8(f64 sec);

s32 fn_1_22C0(s32 sec);

asm void fn_1_2344(void);

asm void fn_1_234C(void);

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

extern M784DELEGATE lbl_1_data_300;

void fn_1_BE44(struct M779Actor_s *thisP);

extern s32 lbl_1_bss_3A8;

extern s32 lbl_1_bss_4E8;

extern s32 lbl_1_bss_3AC;

extern s32 lbl_1_bss_3B0;

extern s32 lbl_1_bss_4F0;

void fn_1_73A8(void);

void fn_1_20568(void);

struct M784Ctrl_s;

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

asm void fn_1_16F6C(void);

asm void fn_1_16F74(void);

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

extern M784SNDVIEW lbl_1_data_4F0[16];

extern M784RANGE lbl_1_data_5B0;

HU3D_CAMERA *fn_1_F4C8(u16 mask);

M784SNDVIEW *fn_1_F52C(u16 mask);

s32 fn_1_F6E4(f32 dist);

s16 fn_1_F7D8(f32 *x, s32 *range);

s32 fn_1_FDD0(u16 mask, Vec *pos);


s16 fn_1_FF54(u16 mask, Vec *pos);

void fn_1_101EC(u16 mask, Vec *pos, s32 *vol, s32 *pan);

void fn_1_105CC(u16 mask, s32 id, Vec *pos);

void fn_1_1161C(u16 mask, s32 id, Vec *pos);

void fn_1_1088C(u16 mask, s32 id, Vec *pos, u16 delay);

void fn_1_10F4C(u16 mask, s32 id, Vec *pos, u16 delay);

s16 fn_1_1134C(u16 mask, s32 id, Vec *pos);

s32 fn_1_118DC(u16 mask, s32 id, Vec *pos);

void fn_1_11A7C(u16 mask, s32 charNo, Vec *pos);

void fn_1_11C14(u16 mask, s32 charNo, Vec *pos);

s32 fn_1_12060(s32 id, s16 pitch);

extern s32 lbl_1_bss_4E4;

extern char lbl_1_data_5C0[];

extern char lbl_1_data_807[];

extern char lbl_1_data_5DB[];

extern char lbl_1_data_7ED[];

extern char lbl_1_data_5F8[];

extern char lbl_1_data_604[];

extern char lbl_1_data_60C[];

extern s32 lbl_1_rodata_748;

extern s32 lbl_1_rodata_750;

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

extern OPHEAP *lbl_1_bss_4B0;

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

static inline SPRNODE **SprRoot(SPRCACHE *m)
{
    return &m->root;
}

static inline SPRNODE *SprEnd(SPRCACHE *m)
{
    SPRNODE *volatile e = (SPRNODE *)&m->root;

    return e;
}

static inline SPRNODE **SprIterSet(SPRNODE **self, SPRNODE *n)
{
    SPRNODE **volatile keep;

    *self = n;
    keep = self;
    return keep;
}

void fn_1_12098(void);

void fn_1_122F8(void);

SPRCACHE *fn_1_12118(SPRCACHE *m, s16 del);

SPRCACHE *fn_1_1727C(SPRCACHE *m, s16 del);

SPRCACHE *fn_1_1C8EC(SPRCACHE *m, s16 del);

SPRCACHE *fn_1_1D510(SPRCACHE *m, s16 del);

void fn_1_1219C(void);

void fn_1_12378(void);

/* Iterator of the sprite cache (std::map::iterator, by value). */
#pragma dont_inline on
typedef struct SprIter_s {
    SPRNODE *n;
} SPRITER;
#pragma dont_inline off

static inline SPRPAIR *SprDeref(SPRITER *it)
{
    return &it->n->pair;
}

ANIMDATA *fn_1_12238(s32 id);

void fn_1_12414(s32 *ids, s32 volatile count);

ANIMDATA *fn_1_12504(s32 id);

void fn_1_125E0(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);

SPRCACHE *fn_1_12728(SPRCACHE *m, s16 del);

SPRCACHE *fn_1_18534(SPRCACHE *m, s16 del);

SPRCACHE *fn_1_185B0(SPRCACHE *m, s16 del);

SPRCACHE *fn_1_1D494(SPRCACHE *m, s16 del);

SPRCACHE *fn_1_1D594(SPRCACHE *m, s16 del);

static inline u8 SprLess(u8 *self, s32 *a, s32 *b)
{
    u8 *volatile keep = self;

    return *a < *b;
}

static inline u8 SprLessV(u8 *volatile self, s32 *a, s32 *b)
{
    return *a < *b;
}

static inline u8 SprKeyComp(u8 *volatile self, s32 *a, s32 *b)
{
    return SprLessV(self, a, b);
}

SPRPAIR *fn_1_127A4(SPRCACHE *m, s32 *key);

SPRNODE **fn_1_128CC(SPRNODE **volatile out, SPRCACHE *m, s32 *key);

/* Child deleters of the tree erase. */
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_129D8(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_129D8(m, (c)->right); \
    } \
    fn_1_12E40(m); \
    fn_1_13648(m, &(c)->pair); \
    fn_1_13620(fn_1_12E38(m), (c), 1);

#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_12E40(m); \
    fn_1_12E38(m); \
    fn_1_13A6C(b);

#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_1361C(m); \
    fn_1_13618(&m->root); \
    fn_1_13A6C(a);

void fn_1_129D8(SPRCACHE *m, SPRNODE *n);

void *fn_1_12E38(SPRCACHE *m);

void *fn_1_1DEF4(SPRCACHE *m);

void *fn_1_1E4F4(SPRCACHE *m);

void fn_1_12E44(SPRCACHE *m, u8 *cmp, u8 *cmp2);

static inline SPRNODE *SprParentOf(SPRNODE *n)
{
    return (SPRNODE *)(n->parent & ~1);
}

#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))

SPRNODE *fn_1_12E84(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);

/* Red-black insert fixup. */
static inline u8 SprIsRed(SPRNODE *n)
{
    return (n->parent & 1) != 0;
}

void fn_1_12FEC(SPRNODE *x, SPRNODE *root);

void fn_1_1342C(SPRNODE *x, SPRNODE **root);

void fn_1_134F4(SPRNODE *x, SPRNODE **root);

void fn_1_13620(void *alloc, void *p, s32 n);

void fn_1_1EC54(void *alloc, void *p, s32 n);

void fn_1_1EC80(void *alloc, void *p, s32 n);

void *fn_1_1364C(s32 size);

void fn_1_136D0(void);

u8 fn_1_13854(M784DELEGATE *a, M784DELEGATE *b);

M784DELEGATE *fn_1_13948(s32 adj, M784DELEGATE *src, M784DELEGATE *dst);

void *fn_1_1396C(u32 size);

void *fn_1_139EC(u32 size);

void *fn_1_13B34(OPHEAP *h, HEAPBLK *blk, s32 size);

OPHEAP *fn_1_13BC8(void *mem, s32 size);

void fn_1_13C18(OPHEAP *h, void *p);

void fn_1_13CFC(OPHEAP *h, HEAPBLK *blk);

void *fn_1_13DB8(OPHEAP *h, u32 n);

HEAPBLK *fn_1_13E20(OPHEAP *h, s32 size);

void fn_1_13E78(M784LOOK *look, f32 pitch, f32 yaw);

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

/* Camera solver object (0x78): result, view matrix, two vectors. Built by fn_1_14A78. */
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

extern f32 lbl_1_rodata_7E8;

extern f32 lbl_1_rodata_7EC;

extern f32 lbl_1_rodata_7F0;

extern void fn_1_4B94(M784VEC *v, void **pos, u32 n, void **val);

void fn_1_13F3C(M784LOOK *look, f32 pitch);

void fn_1_14194(M784LOOK *look, f32 roll);

void fn_1_14200(M784LOOK *look);

void fn_1_1425C(M784LOOK *look, Vec *x, Vec *y, Vec *z);

void fn_1_14304(M784LOOK *look, Mtx m);

void fn_1_14358(M784LOOK *look, Vec *v);

void fn_1_143C0(M784LOOK *look, Vec *d);

void fn_1_14414(void *p);

void fn_1_144A8(M784LOOK *look, Vec *pos);

void fn_1_14514(M784LOOK *look, Vec *a, Vec *b, f32 t);

void fn_1_145CC(M784CAMENT *e, u16 bit);

void fn_1_1460C(M784CAMENT *e, u16 bit);

void fn_1_1464C(M784LOOK *look);

M784SOLVE *fn_1_14750(M784SOLVE *s, s16 del);

f32 fn_1_1493C(M784LOOK *look, void *b, void *target);

void fn_1_14A78(M784SOLVE *s, M784LOOK *look, void *b, M784VEC *arr);

/* ---- Slice 0x103CC-0x131C8: camera solver passes, vector templates, char motion wrapper ---- */

extern f32 lbl_1_rodata_834;

extern f32 lbl_1_rodata_838;

extern f32 lbl_1_rodata_848;

extern f32 lbl_1_rodata_84C;

extern f32 lbl_1_rodata_850;

extern f32 lbl_1_rodata_854;

extern f32 lbl_1_rodata_858;

extern f32 lbl_1_rodata_85C;

extern f32 lbl_1_rodata_860;

extern char lbl_1_data_620[];

extern char lbl_1_data_635[];

extern char lbl_1_data_64F[];

extern char lbl_1_data_66C[];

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

s32 fn_1_14B08(M784SOLVE *s, M784LOOK *look, M784VEC *arr);

static inline f32 M784_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}

static inline f32 M784_Min2(f32 a, f32 b)
{
    return M784_Min1(a, b);
}

static inline f32 M784_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}

static inline f32 M784_Max2(f32 a, f32 b)
{
    return M784_Max1(a, b);
}

void fn_1_14CD0(M784SOLVE *s, void *b);

void fn_1_14E70(M784SOLVE *s);

void fn_1_15148(M784SOLVE *s);

#pragma dont_inline on
static inline f32 M784_Clamp01(f32 x)
{
    if (x < 0.0f) {
        return 0.0f;
    }
    if (x > 1.0f) {
        return 1.0f;
    }
    return x;
}

void fn_1_1521C(M784SOLVE *s, void *b);

void fn_1_1552C(M784SOLVE *s, M784LOOK *look);

void fn_1_15688(M784VPORT *v, u16 bit);

void fn_1_15700(M784VPORT *v, u16 bit);

void *fn_1_15758(M784VEC *v, s16 del);

void *fn_1_171C4(M784VEC *v, s16 del);

void *fn_1_26878(M784VEC *v, s16 del);

void *fn_1_564(M784VEC *v, s16 del);

void *fn_1_115C(M784VEC *v, s16 del);

void *fn_1_29AC(M784VEC *v, s16 del);

void *fn_1_6BFC(M784VEC *v, s16 del);

void *fn_1_8600(M784VEC *v, s16 del);

void *fn_1_8B90(M784VEC *v, s16 del);

void *fn_1_916C(M784VEC *v, s16 del);

void *fn_1_99D0(M784VEC *v, s16 del);

void *fn_1_157B8(M784VEC *v, s16 del);

void *fn_1_17224(M784VEC *v, s16 del);

void *fn_1_1C79C(M784VEC *v, s16 del);

void *fn_1_1EBEC(M784VEC *v, s16 del);

void *fn_1_268D8(M784VEC *v, s16 del);

void fn_1_15810(M784VEC *v, u32 n, s32 *valp);

void fn_1_15A3C(M784VEC *v, Vec *pos, u32 n, Vec *val);

void fn_1_16030(M784VEC *v, u32 n);

/* Element destructor of a trivial type: nothing to do, but the original keeps the pointer in a register. */
#pragma dont_inline off
static inline Vec *M784_VecDtor(Vec *x)
{
    return x;
}
#pragma dont_inline on

void fn_1_16254(M784VEC *v);

/* ---- Camera pose / camera motion wrappers ---- */

/* Camera pose: position and orientation quaternion. */
#pragma dont_inline on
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

extern char lbl_1_data_6C8[];

extern f32 lbl_1_rodata_8A4;

extern f32 lbl_1_rodata_8B0;

extern f32 lbl_1_rodata_8B4;

void fn_1_163F4(M784LOOK *look, M784POSE *pose);

void fn_1_16458(M784LOOK *out, M784POSE *a, M784POSE *b, f32 t);

static inline void M784_BlendLook(M784LOOK *out, M784POSE *a, M784POSE *b, f32 t)
{
    Vec s1;
    Vec s2;
    Vec p;
    Quaternion q;
    Mtx m;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_8A4 - t);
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

void fn_1_16568(M784LOOK *out, M784LOOK *a, M784LOOK *b, f32 t);

M784CAMMOTION *fn_1_16BFC(M784CAMMOTION *thisP, s32 dataNum, u16 bit);

void fn_1_16D24(M784CAMMOTION *thisP, u16 bit);

void fn_1_16DB0(M784CAMMOTION *thisP, u16 bit);

void fn_1_16E0C(M784CAMMOTION *thisP);

s32 fn_1_16E60(M784CAMMOTION *thisP);

f32 fn_1_16E94(M784CAMMOTION *thisP);

M784MODELREC *fn_1_16F7C(M784MODELREC *thisP, s16 del);

M784MODELREC *fn_1_110(M784MODELREC *r, s16 del);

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
#pragma dont_inline off

extern f32 lbl_1_rodata_928;

extern void *lbl_1_bss_4C8;

void fn_1_17044(M784LOOK *dst, M784LOOK *src);

void *fn_1_170A4(struct M784EvHub_s *p);

void *fn_1_1715C(void *p, s16 del);

u8 *fn_1_17300(u8 *p, s16 del);

/* Listener set node (std::set<M784FUNCTOR *>, 0x10 bytes). */
/* ---- Slice 0x131C8-0x15A50: event hub (map<s32, set<functor *>> plus a delayed event queue) ---- */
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

/* The event hub (0x28 bytes, singleton lbl_1_bss_4C8). */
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

extern void *lbl_1_data_720;

extern char lbl_1_data_6E8[];

extern u8 lbl_1_data_730;

extern f64 lbl_1_rodata_950;

static inline EVNODE **EvRoot(EVMAP *m)
{
    return &m->root;
}

static inline FNNODE **FnRoot(FNSET *s)
{
    return &s->root;
}
#pragma dont_inline off

static inline u8 EvLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}

static inline u8 FnLessR(u8 *self, M784FUNCTOR **a, M784FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}
#pragma dont_inline off
#pragma dont_inline off
#pragma dont_inline off

#pragma dont_inline on
#define IT ((FNNODE **)itp)

void fn_1_187D4(void *itp);

u8 fn_1_1862C(FNSET *s, M784FUNCTOR **key);

EVPAIR *fn_1_17578(EVPAIR *p, s16 del);

EVPAIR *fn_1_1760C(EVPAIR *p, s16 del);

void fn_1_176A0(EVMAP *m, M784FUNCTOR *f);

void EngineUpdateA(void);

s32 fn_1_17BA0(M784FUNCTOR *f, void *arg);

/* Fire an event now: call every functor registered for its key. */
#define EV_FIRE(hub, mp) \
    { \
        EVNODE *it; \
        EVNODE *tmp; \
        EVNODE *end; \
        EVNODE *e0; \
        \
        fn_1_186C8(&tmp, &(hub)->map, &(mp)->key); \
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
            f.fn = (void *)fn_1_17BA0; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_187D4(kp); \
            } \
            ret = g; \
        } else { \
            printf(lbl_1_data_6E8, (mp)->key); \
        } \
    }

void fn_1_179D8(M784EVHUB *hub, M784EVMSG *msg);

void fn_1_17BE0(M784EVMSG *msg, f32 delay);

void fn_1_17FB8(s32 a, s32 b, s32 *c, f32 delay);

void fn_1_173CC(EVMAP *m, s32 key, M784FUNCTOR *f);

/* ===== Slice 0x16FD0-0x19E7C: event hub containers (same code as m782DLL 0x14688-0x17534, shifted by 0x2948 / 0x29A0) ===== */
#pragma dont_inline on
extern u8 lbl_1_data_740;

extern u8 lbl_1_data_741;

extern u8 lbl_1_data_742;

extern u8 lbl_1_data_7CE;

extern u8 lbl_1_data_7CC;

extern u8 lbl_1_data_743;

extern u8 lbl_1_data_7CF;

extern u8 lbl_1_data_7CD;

extern char lbl_1_data_759[];

extern char lbl_1_data_773[];

#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_19200(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_19200(s, (c)->right); \
    } \
    fn_1_1B4E0(fn_1_1905C(s), &(c)->key); \
    fn_1_1B4B8(fn_1_19054(s), (c), 1);

#define FN_ERASE2(b) \
    if ((b)->left != 0) { \
        FNNODE *c = (b)->left; \
        FN_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        FNNODE *c = (b)->right; \
        FN_ERASE3(c) \
    } \
    fn_1_1905C(s); \
    fn_1_19054(s); \
    fn_1_13A6C(b);

#define FN_ERASE1(a) \
    if ((a)->left != 0) { \
        FNNODE *b = (a)->left; \
        FN_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        FNNODE *b = (a)->right; \
        FN_ERASE2(b) \
    } \
    fn_1_1B4A8(s); \
    fn_1_1B4A4(&s->root); \
    fn_1_13A6C(a);

#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1888C(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1888C(m, (c)->right); \
    } \
    fn_1_1B50C(fn_1_19068(m), &(c)->pair); \
    fn_1_1B4E4(fn_1_19060(m), (c), 1);

#define EV_ERASE2(b) \
    if ((b)->left != 0) { \
        EVNODE *c = (b)->left; \
        EV_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        EVNODE *c = (b)->right; \
        EV_ERASE3(c) \
    } \
    fn_1_19068(m); \
    fn_1_17578(&(b)->pair, -1); \
    fn_1_19060(m); \
    fn_1_13A6C(b);

#define EV_ERASE1(a) \
    if ((a)->left != 0) { \
        EVNODE *b = (a)->left; \
        EV_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        EVNODE *b = (a)->right; \
        EV_ERASE2(b) \
    } \
    fn_1_1B4B4(m); \
    if (&(a)->pair != 0) { \
        fn_1_1B354(&(a)->pair.set, -1); \
    } \
    fn_1_1B4B0(&m->root); \
    fn_1_13A6C(a);

EVINS *fn_1_1906C(EVINS *out, EVMAP *m, EVPAIR *pair);

FNINS *fn_1_19660(FNINS *out, FNSET *s, M784FUNCTOR **key);

FNSET *fn_1_1979C(FNSET *dst, FNSET *src);

void fn_1_198A0(FNSET *s, u8 *a, u8 *b);

FNNODE **fn_1_198E0(FNNODE **out, FNSET *s, M784FUNCTOR **key);

EVNODE *fn_1_199C8(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);

FNNODE *fn_1_19B08(FNSET *s, FNNODE *parent, u8 left, u8 upd, M784FUNCTOR **key);

#define FN_COPY3(c, s, par, fld) \
    c = fn_1_1B648(fn_1_19054(dst), 1, 0); \
    c->right = c->left = 0; \
    if ((s)->left != 0) { \
        c->left = fn_1_19C54(dst, (s)->left); \
        fn_1_1A3CC(&c->left->parent, (u32)c); \
    } \
    if ((s)->right != 0) { \
        c->right = fn_1_19C54(dst, (s)->right); \
        fn_1_1A3CC(&c->right->parent, (u32)c); \
    } \
    fn_1_1B614(fn_1_1905C(dst), (s32 *)&c->key, (s32 *)&(s)->key); \
    fn_1_1A370(c, fn_1_1A39C(s)); \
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
        FNNODE *tmp = fn_1_1396C(0x10); \
        if (tmp == 0) { \
            fn_1_1C6DC(lbl_1_data_759); \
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
        fn_1_1905C(dst); \
        kp = fn_1_1C6D4(4, kp); \
        if (kp != 0) { \
            *kp = (s)->key; \
        } \
    } \
    { \
        u8 red = fn_1_1A39C(s); \
        fn_1_1A344(&p->parent, red != 0); \
    } \
    { \
        FNNODE *t = p; \
        u32 *q; \
        par->fld = t; \
        q = &par->fld->parent; \
        *q = (u32)par | (*q & 1); \
    }

FNNODE *fn_1_19C54(FNSET *dst, FNNODE *src);

void fn_1_1A344(u32 *p, u8 red);

void fn_1_1A370(FNNODE *n, u8 red);

u8 fn_1_1A39C(FNNODE *n);

void fn_1_1A3CC(u32 *p, u32 v);

void fn_1_1A3E0(FNSET *s, FNNODE **it);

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

void fn_1_1A51C(FNNODE *z, FNNODE *root);

EVPAIR *fn_1_1B2FC(EVPAIR *out, s32 key, FNSET *set);

void *fn_1_1B434(void **thisP, s16 del);

f32 fn_1_1B48C(f32 x);

void fn_1_1B50C(void *alloc, void *elem);

EVPAIR *fn_1_1B58C(EVPAIR *dst, EVPAIR *src);

FNSET *fn_1_1B5D8(FNSET *dst, FNSET *src);

void fn_1_1B614(void *alloc, s32 *dst, s32 *src);

void *fn_1_1B648(void *alloc, u32 n, void *hint);

/* Delayed event queue: vector<M784QENT> plus the comparator byte (std::priority_queue, min-heap on time). */
/* ===== Slice 0x19BD0-0x1CC44: delayed event queue (priority_queue), listener holder, containers ===== */
#pragma dont_inline on
typedef struct M784PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M784QENT *data;
    /* 0xC */ u8 cmp;
} M784PQ;

extern char lbl_1_data_744[];

extern char lbl_1_data_78E[];

static inline M784QENT *M784_QEntDtor(M784QENT *x)
{
    return x;
}

#pragma dont_inline on
#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;

/* greater<>: the entry due earlier is the top. */
static inline u8 QEntGt(M784QENT *a, M784QENT *b)
{
    s32 r = a->time > b->time;

    return r;
}

/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMP(t, s)     (t).msg = (s)->msg;     (t).time = (s)->time;

void fn_1_1C460(M784QENT *first, M784QENT *last, u8 *cmp);

void fn_1_1C214(M784QENT *first, M784QENT *last, u8 *cmp);

void fn_1_1C33C(M784QENT *first, M784QENT *last, u8 *cmp);

void fn_1_1C5E8(M784QENT *first, s32 len, s32 hole, M784QENT *val, u8 *cmp);

void *fn_1_1C6D4(s32 size, void *p);

void fn_1_1C6DC(char *msg);

/* ---- engine object registry: per type a list of live objects, plus per-type pre/post tick hooks ---- */

/* Circular list node at +0 of every registered object (sentinel heads are bare 8 byte nodes). */
typedef struct M784LNode_s {
    /* 0x0 */ struct M784LNode_s *next;
    /* 0x4 */ struct M784LNode_s *prev;
} LNODE;

/* Base of every engine object (see fn_1_1C718): list node, vtable (+8 dtor, +0xC update) and the type key. */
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

/* Registry singleton (bss_14, built by fn_1_1C860): type -> list head, type -> pre hook, type -> post hook. */
typedef struct M784Reg_s {
    /* 0x00 */ REGMAP types;
    /* 0x10 */ REGMAP pre;
    /* 0x20 */ REGMAP post;
} M784REG;

typedef struct M784RegIns_s {
    REGNODE *it;
    u8 ok;
} REGINS;

extern u8 lbl_1_data_2C[];

extern u8 lbl_1_data_7B0[];

extern M784DELEGATE lbl_1_data_7C0;

extern void fn_1_1EAFC(LNODE *head, void (*fn)(void *obj));

void *fn_1_10F0(void *obj, s16 del);

static inline REGNODE **RegRoot(REGMAP *m)
{
    return &m->root;
}

/* std::less<s32>. */
static inline u8 RegLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}

void fn_1_1CB9C(M784REG *reg, M784OBJ *obj);

void fn_1_1CC84(void *obj);

void fn_1_1CCB8(M784REG *reg, REGPAIR *pair);

void EngineUpdateB(void);

void fn_1_1CFD4(s32 key, void (*fn)(void));

void fn_1_1D0DC(s32 key, void (*fn)(void));

s32 fn_1_1D270(s32 key);

u8 fn_1_1D844(REGMAP *m, s32 *key);

extern void *lbl_1_data_828[];

/* ---- intrusive circular list (LNODE) ---- */

/* Circular list is empty (sentinel points at itself). */
static inline u8 LnEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
}

void fn_1_1EAFC(LNODE *list, void (*fn)(void *obj));

/* Hook object (the sub10 secondary base): Hu3D hook model id at +0, vtable at +4 (+8 dtor, +0xC draw). */
typedef struct M784Hook_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ void **vtbl;
} M784HOOK;

void fn_1_1ED74(HU3D_MODEL *model, Mtx *mtx);

void fn_1_1EE4C(LNODE *n, LNODE *pos);

void fn_1_1EEAC(LNODE *thisP, LNODE *other);

/* Singly linked view of a list node (merge sort works on the next chain). */
typedef struct M784Lsn_s {
    struct M784Lsn_s *next;
} LSN;

typedef u8 (*LSNCMP)(LSN *, LSN *);

void fn_1_1EF34(LNODE *thisP, LSNCMP cmp);

LSN *fn_1_1F694(LSN *a);

LSN *fn_1_1F6E8(LSNCMP cmp, LSN *a, LSN *b);

void fn_1_205EC(M784MODELREC *thisP);

M784MODELREC *fn_1_20668(M784MODELREC *thisP, void *data);

void fn_1_20748(M784MODELREC *thisP, s32 dataNum);

M784MODELREC *fn_1_20AB4(M784MODELREC *thisP, M784MODELREC *src);

f32 fn_1_21C08(M784MODELREC *thisP);

f32 fn_1_21C3C(M784MODELREC *thisP);

f32 fn_1_21CA4(M784MODELREC *thisP);

f32 fn_1_21CD8(M784MODELREC *thisP);

void fn_1_20C54(M784MODELREC *thisP, f32 *src);

Vec *fn_1_20D18(M784MODELREC *thisP, Vec *v);

Vec *fn_1_20DA8(M784MODELREC *thisP, Vec *v);

void fn_1_20DF0(M784MODELREC *thisP, f32 y);

f32 fn_1_20E40(M784MODELREC *thisP);

void fn_1_20EC4(M784MODELREC *thisP, f32 s);

void fn_1_20F0C(M784MODELREC *thisP, f32 lvl);

void fn_1_21A64(M784MODELREC *thisP, f32 lvl);

void fn_1_21A9C(M784MODELREC *thisP, f32 lvl);

void fn_1_21AD4(M784MODELREC *thisP, f32 lvl);

u8 fn_1_20FB4(M784MODELREC *thisP, u16 bit);

void fn_1_210AC(M784MODELREC *thisP, Vec *v);

void fn_1_210F0(M784MODELREC *thisP, void *p);

Mtx *fn_1_21110(M784MODELREC *thisP);

void fn_1_21130(M784MODELREC *thisP, Mtx src);

void fn_1_21198(M784MODELREC *thisP, char *objName, Mtx mtx);

void fn_1_21228(M784MODELREC *thisP, M784VEC *out);

void fn_1_212D4(M784MODELREC *thisP, M784VEC *out, char *name);

void fn_1_2148C(M784MODELREC *thisP, M784VEC *out, M784VEC *names);

void fn_1_21638(M784MODELREC *thisP, char *objName);

void fn_1_2169C(M784MODELREC *thisP, char *objName);

void fn_1_217C8(M784MODELREC *thisP, char *objName);

void fn_1_2182C(M784MODELREC *thisP, char *objName);

void fn_1_2188C(M784MODELREC *thisP, char *objName);

void fn_1_218EC(M784MODELREC *thisP, char *objName);

void fn_1_21980(M784MODELREC *thisP, char *objName);

void fn_1_21B0C(M784MODELREC *thisP, f32 start, f32 end);

void fn_1_21E14(M784MODELREC *thisP, f32 speed, u8 inFrames);

s32 fn_1_21F1C(M784MODELREC *thisP);

u8 fn_1_22044(M784MODELREC *thisP);

void fn_1_220E8(M784MODELREC *thisP, char *objName, u32 attr);

void fn_1_22128(M784MODELREC *thisP, char *objName, s16 hookModel);

void fn_1_22198(M784MODELREC *thisP, char *objName, s16 dst);

void **fn_1_22214(M784VEC *v, void **it);

/* Mersenne twister state: 624 words and the index. */
#pragma dont_inline on
typedef struct M784MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M784MT;

extern u32 lbl_1_rodata_1008[2];

void fn_1_222A4(M784MT *r, u32 seed);

void fn_1_22318(M784MT *r, u32 *key, u32 len);

u32 fn_1_224DC(M784MT *r);

u32 fn_1_22668(M784MT *r);

f32 fn_1_22800(M784MT *r);

f32 fn_1_229C4(M784MT *r);

f32 fn_1_22B88(M784MT *r);

f64 fn_1_22D5C(M784MT *r);

f32 fn_1_230D4(M784MT *r);

/* std::vector<s16> layout. */
typedef struct M784S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M784S16VEC;

extern M784MT lbl_1_bss_500;

extern char lbl_1_data_18F[];

extern char lbl_1_data_172[];

extern void *memmove(void *dst, const void *src, u32 n);

extern void *memcpy(void *dst, const void *src, u32 n);

static inline u16 *S16V_Begin(M784S16VEC *v)
{
    u16 **p = &v->data;

    return *p;
}

void fn_1_6CCC(M784S16VEC *v, u16 *pos, u32 n, u16 *val);

void fn_1_232A4(u32 seed);

s32 fn_1_232D4(void);

f32 fn_1_23358(void);

s32 fn_1_232FC(s32 n);

void fn_1_23408(void);

/* ---- Small helpers (frame conversions, accessors, empty virtual slots) ---- */

struct M777Stage_s;

/* Vector with a raw buffer (capacity, size, buffer): the solver's Vec / f32 arrays. */
typedef struct M777SVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M777SVEC;

/* Camera focus node (0x1C): linked into the list at bss_178; val/flags are bitfields. */
typedef struct M777Focus_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 w;
    /* 0x10 */ s32 val : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
    /* 0x18 */ struct M777Focus_s *next;
} M777FOCUS;

struct M777MT_s;

extern void *lbl_1_bss_4B8;

extern void *lbl_1_bss_4C0;

typedef struct M777Node_s {
    /* 0x0 */ struct M777Node_s *next;
    /* 0x4 */ struct M777Node_s *prev;
} M777NODE;

void fn_1_229C(void);

OSPriority fn_1_28120(void);

void fn_1_1692C(f32 *dst, f32 *src);

void fn_1_16950(f32 *dst, f32 *src);

void fn_1_16B40(u8 *p);

typedef struct M777Flags_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ u32 val : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
} M777FLAGS;

void fn_1_16B9C(M777FLAGS *p, u32 v);

void fn_1_16BAC(M777FLAGS *p);

void fn_1_16BC0(M777FLAGS *p);

void fn_1_16BD4(M777FLAGS *p);

void fn_1_16BE8(M777FLAGS *p);

void fn_1_34F0(struct M779Shot_s *thisP, Mtx *mtx);
void fn_1_3520(struct M779Shot_s *thisP, Mtx *volatile mtx);

void fn_1_6860(struct M779ItemBox_s *thisP, Mtx *mtx);
void fn_1_6890(struct M779ItemBox_s *thisP, Mtx *volatile mtx);

typedef struct M777Model_s {
    /* 0x0 */ s16 id;
} M777MODEL;

/* ---- CCharMotion: char model id (s32 at +4) ---- */

/* Vector of pointers (begin pointer at +8, element count at +4). */
typedef struct M777Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void **data;
} M777VEC;

/* Vector with a raw buffer pointer (void *data), as the char motion cache and event queue use it. */
typedef struct M777VecV_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void *data;
} M777VECV;

/* ---- Camera wrapper: pos, up, target ---- */

typedef struct M777Cam_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M777CAM;

struct M777Model2_s;

void *fn_1_1696C(void *p, s16 del);

void fn_1_137C4(void);

/* ---- Slice 0x0..0x2D58: camera controller, tween, sort, ripples, input ---- */

/* C++ pointer-to-member-function: this adjustment, vtable offset (-1 = non-virtual), function. */
typedef struct M777Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M777PTMF;

/* Camera pose: position and rotation quaternion. */
typedef struct M777Pose_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Quaternion rot;
} M777POSE; /* size 0x1C */

/* Linear tween over limit + 1 steps from `from` to `to`. */
typedef struct M777Tween_s {
    /* 0x00 */ s32 limit;
    /* 0x04 */ s32 count;
    /* 0x08 */ f32 cur;
    /* 0x0C */ f32 from;
    /* 0x10 */ f32 to;
} M777TWEEN; /* size 0x14 */

/* Camera wrapper with a flag byte (used for the +0x90 camera of the controller). */
typedef struct M777CamB_s {
    /* 0x00 */ M777CAM cam;
    /* 0x24 */ u8 flags;
} M777CAMB;

/* Projection parameters filled by fn_1_10368; fov at +0x18, blend at +0x1C. */
typedef struct M777View_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M777VIEW; /* size 0x24 */

/* Camera controller (singleton in bss_20). */
typedef struct M777CamCtl_s {
    /* 0x00 */ M777NODE node;
    /* 0x08 */ void *vt;
    /* 0x0C */ s32 type;
    /* 0x10 */ void *vt2;
    /* 0x14 */ M777CAM cam;
    /* 0x38 */ M777PTMF state;
    /* 0x44 */ M777POSE from;
    /* 0x60 */ M777POSE to;
    /* 0x7C */ M777TWEEN tw;
    /* 0x90 */ M777CAMB cam2;
} M777CAMCTL;

typedef u8 (*M777CMP)(f32 *, f32 *);

extern s32 lbl_1_bss_F08;

extern s8 lbl_1_bss_F0C;

typedef struct M777Model2_s {
    /* 0x00 */ M777MODEL m;
    /* 0x04 */ M777VECV motions;
    /* 0x10 */ f32 unk10;
} M777MODEL2;

void fn_1_2960C(M777TWEEN *t, f32 from, f32 to, s32 limit);

#define M777_SWAP(a, b)      \
    {                        \
        f32 *swapTmp = *(a); \
        *(a) = *(b);         \
        *(b) = swapTmp;      \
    }

void fn_1_29D7C(f32 **a, f32 **b, f32 **c, M777CMP cmp);

void fn_1_29E9C(f32 **first, f32 **last, M777CMP cmp);

/* ---- Pad / COM stick input (CMgInput family), ripples ---- */

typedef struct M777Ctx_s {
    /* 0x00 */ u8 pad0[0x2C];
    /* 0x2C */ f32 time;
} M777CTX;

/* Stick input source: vt, player slot pointer, owner, side flag, pad number. The COM subclass adds
 * the motion-driven fields (+0x14..+0x20). */
typedef struct M777Input_s {
    /* 0x00 */ void *vt;
    /* 0x04 */ s32 *a;
    /* 0x08 */ M777CTX *c;
    /* 0x0C */ u8 side;
    /* 0x10 */ s32 pad;
    /* 0x14 */ s32 rep;
    /* 0x18 */ s32 wait;
    /* 0x1C */ f32 start;
    /* 0x20 */ s32 frames;
} M777INPUT;

/* Ripple manager (singleton in bss_54): at most 40 ripples. */
typedef struct M777RippleMgr_s {
    /* 0x00 */ M777NODE node;
    /* 0x08 */ void *vt;
    /* 0x0C */ s32 type;
    /* 0x10 */ M777MODEL model;
    /* 0x14 */ void *vt2;
    /* 0x18 */ M777VEC vec;
} M777RIPPLEMGR;

/* ---- Stage object (singleton bss_58): eleven models, the shadow, a scroll time ---- */

typedef struct M777Stage_s {
    /* 0x00 */ M777NODE node;
    /* 0x08 */ void *vt;
    /* 0x0C */ s32 type;
    /* 0x10 */ void *vt2; /* listener */
    /* 0x14 */ M777MODEL m[11];
    /* 0x2C */ f32 time;
} M777STAGE; /* size 0x30 */

/* ---- Splash effect object (size 0x40): base, char motion, model, position ---- */

/* Wrapping phase value: range [lo, hi), width hi - lo, current value (fn_1_7194 ctor). */
typedef struct M777Wrap_s {
    /* 0x0 */ f32 lo;
    /* 0x4 */ f32 hi;
    /* 0x8 */ f32 range;
    /* 0xC */ f32 cur;
} M777WRAP;

typedef struct M777Splash_s {
    /* 0x00 */ u8 base[4];
    /* 0x04 */ M777MODEL m; /* motion/model wrapper */
    /* 0x06 */ u8 pad6[0x12];
    /* 0x18 */ M777MODEL2 mdl;
    /* 0x2C */ M777WRAP ctl; /* wrapping phase, fn_1_7194 */
    /* 0x3C */ s32 life;
} M777SPLASH;

/* ---- Player (team) object, size 0x84: two feet (splash objects), two input controllers ---- */

typedef struct M777PoseB_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 w;
    /* 0x10 */ u8 pad10[0xC];
} M777POSEB; /* size 0x1C, flags at +0x10/+0x14 as M777FLAGS */

typedef struct M777Player_s {
    /* 0x00 */ M777NODE node;
    /* 0x08 */ void *vt;
    /* 0x0C */ s32 type;
    /* 0x10 */ M777PTMF state; /* current state function */
    /* 0x1C */ M777SPLASH *feet[2];
    /* 0x24 */ M777MODEL *model;
    /* 0x28 */ u8 flag : 1;
    /* 0x2C */ Vec pos;
    /* 0x38 */ f32 speed;
    /* 0x3C */ M777POSEB poses[2];
    /* 0x74 */ f32 unk74;
    /* 0x78 */ s32 timer;
    /* 0x7C */ M777INPUT *inputs[2];
} M777PLAYER; /* size 0x84 */

/* Holder of an input pointer: deletes the input, then itself. */
typedef struct M777InputHolder_s {
    M777INPUT *in;
} M777INPUTHOLDER;

/* Holder of a foot pointer: tears the foot down, then itself. */
typedef struct M777SplashHolder_s {
    M777SPLASH *sp;
} M777SPLASHHOLDER;

/* Screen capture effect (singleton bss_50, 0x138 bytes): a model wrapper at +0x10, a texture capture helper at +0x18, a
 * blur helper at +0x38, two buffers and four identity matrices. */
typedef struct M777Fx_s {
    /* 0x00 */ M777NODE node;
    /* 0x08 */ void *vt;
    /* 0x0C */ s32 type;
    /* 0x10 */ M777MODEL model;
    /* 0x14 */ void *vt2;
    /* 0x18 */ u8 cap[0x20];
    /* 0x38 */ u8 blur[0x20];
    /* 0x58 */ M777VEC bufA; /* texture buffer */
    /* 0x64 */ M777VEC bufB;
    /* 0x70 */ Mtx mtx[4];
    /* 0x130 */ f32 sizeA;
    /* 0x134 */ f32 sizeB;
} M777FX; /* size 0x138 */

/* ---- Ranking: sort the player slots by team group (key = slot | grp << 16), then keep the slot ---- */

/* Comparator functor: compares against the pivot the pointer refers to. */
typedef struct M777ICmp_s {
    /* 0x0 */ u8 pad;
    /* 0x4 */ s32 *piv;
} M777ICMP;

extern s32 lbl_1_bss_4A0;

extern s8 lbl_1_bss_4A4;

void fn_1_E5BC(s32 *arr, s32 n);

void fn_1_E670(s32 *out);

void fn_1_E74C(s32 *out);

void fn_1_E828(s32 *out);

#define M777_ISWAP(a, b)    \
    {                       \
        s32 swapTmp = *(a); \
        *(a) = *(b);        \
        *(b) = swapTmp;     \
    }

void fn_1_E9C0(s32 *first, s32 *last);

void fn_1_EC24(s32 *a, s32 *b, s32 *c);

s32 *fn_1_ED14(s32 *first, s32 *last, M777ICMP *cmp);

s32 *fn_1_F040(s32 *first, s32 *last, M777ICMP *cmp);

void fn_1_F428(s32 *first, s32 *last);

/* ---- Viewport / camera / positional sound helpers (same code as m782DLL and m784DLL) ---- */

/* One entry per camera bit: the range a sound pans over. */
typedef struct M777SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M777SNDVIEW;

/* Free-list heap behind operator new / delete (new.cpp). Blocks have a 0x20 byte header; size < 0 = in use. */
typedef struct HeapBlk_s_777 HEAPBLK_777;

struct HeapBlk_s_777 {
    /* 0x00 */ HEAPBLK_777 *prev;
    /* 0x04 */ HEAPBLK_777 *next;
    /* 0x08 */ HEAPBLK_777 *nextFree;
    /* 0x0C */ s32 size;
    /* 0x10 */ u8 pad[0x10];
};

typedef struct OpHeap_s_777 {
    /* 0x00 */ HEAPBLK_777 *freeHead;
    /* 0x04 */ HEAPBLK_777 *last;
    /* 0x08 */ s32 count;
} OPHEAP_777;

extern f32 lbl_1_rodata_8A8;

struct M777CamMotion_s;

/* ===== Slice 0x1186C-0x146FC: camera look helpers, camera solver, vector templates (same code as m782DLL) ===== */

/* Camera solver object (0x78): result, view matrix, two vectors. Built by fn_1_F7EC. */
typedef struct M777Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M777SVEC a; /* Vec[] sphere centers */
    /* 0x40 */ M777SVEC b; /* f32[] sphere radii */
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
} M777SOLVE;
/* Sets the camera pitch to an absolute angle (degrees). */
#pragma dont_inline off

/* ---- Camera pose / camera motion wrappers ---- */

/* Camera motion object: a model record (s16 handle at +0) with a base object at +4 and a camera motion id. */
#pragma dont_inline on
typedef struct M777CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} M777CAMMOTION;

M777FOCUS *fn_1_166D8(M777FOCUS *p, s32 v);

M777FOCUS *fn_1_16750(M777FOCUS *p, M777FOCUS *src);

M777FOCUS *fn_1_16794(M777FOCUS *p, Vec *pos, s32 v);

M777FOCUS *fn_1_16828(M777FOCUS *p, Vec *pos, s32 v);

void fn_1_168C4(M777FOCUS *dst, M777FOCUS *src);

void fn_1_16B60(M777FOCUS *p);

/* ===== Slice 0x11A88-0x146C0: camera motion tail, char motion wrapper, event hub ===== */

/* A ptmf bound to an object (what a member-function functor stores). */
typedef struct M777Bound_s {
    /* 0x0 */ M777PTMF mfn;
    /* 0xC */ void *obj;
} M777BOUND;

/* Functor node (new'd, 0x14 bytes): calls obj->*mfn(arg). */
typedef struct M777Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M777BOUND bound;
} M777FUNCTOR;

/* Listener set node (std::set<M777FUNCTOR *>, 0x10 bytes). */
#pragma dont_inline on
typedef struct M777FnNode_s {
    /* 0x0 */ struct M777FnNode_s *left;
    /* 0x4 */ struct M777FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M777FUNCTOR *key;
} FNNODE_777;

/* std::set layout: size, root (also the end() header), begin. The empty comparator byte overlaps begin. */
typedef struct M777FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE_777 *root;
    /* 0x8 */ FNNODE_777 *begin;
} FNSET_777;

/* map<s32, set>::value_type. */
typedef struct M777EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET_777 set;
} EVPAIR_777;

/* Event map node (0x1C bytes). */
typedef struct M777EvNode_s {
    /* 0x0 */ struct M777EvNode_s *left;
    /* 0x4 */ struct M777EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR_777 pair;
} EVNODE_777;

/* std::map<s32, set> layout: size, root (also end()), comparator byte, begin. */
typedef struct M777EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE_777 *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE_777 *begin;
} EVMAP_777;

/* An event: key plus two payload words. */
typedef struct M777EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M777EVMSG;

/* A queued event: due time follows the message. */
typedef struct M777QEnt_s {
    /* 0x0 */ M777EVMSG msg;
    /* 0xC */ f32 time;
} M777QENT;

/* Generic std::map<s32, void *> used by the scene object registry (three instances). */
/* ===== Slice 0x13D98-0x1A630: scene object registry (key -> object list, pre/post callbacks) ===== */
#pragma dont_inline on
typedef struct M777RPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} RPAIR;

/* Node 0x14: left, right, parent|red, pair. */
typedef struct M777RNode_s {
    /* 0x0 */ struct M777RNode_s *left;
    /* 0x4 */ struct M777RNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ RPAIR pair;
} RNODE;

typedef struct M777RMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ RNODE *root; /* also end() */
    /* 0x8 */ u8 cmp;
    /* 0xC */ RNODE *begin;
} RMAP;

void fn_1_18F10(s32 key, void (*fn)(void));

/* Mersenne twister state: 624 words and the index. */
#pragma dont_inline on
#pragma dont_inline on
typedef struct M777MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M777MT;

typedef struct HeapBlk_s_725 HEAPBLK_725;

struct HeapBlk_s_725 {
    /* 0x00 */ HEAPBLK_725 *prev;
    /* 0x04 */ HEAPBLK_725 *next;
    /* 0x08 */ HEAPBLK_725 *nextFree;
    /* 0x0C */ s32 size;
    /* 0x10 */ u8 pad[0x10];
};

typedef struct OpHeap_s_725 {
    /* 0x00 */ HEAPBLK_725 *freeHead;
    /* 0x04 */ HEAPBLK_725 *last;
    /* 0x08 */ s32 count;
} OPHEAP_725;

typedef struct M781IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M781INTVEC;

typedef struct CtrlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct CtrlObj_s *(*dtor)(struct CtrlObj_s *c, s16 del);
} CTRLVTBL;

typedef struct CtrlObj_s {
    /* 0x00 */ u8 pad0[8]; /* engine object node */
    /* 0x08 */ CTRLVTBL *vtbl;
} CTRLOBJ;

typedef struct CtrlHolder_s {
    /* 0x0 */ CTRLOBJ *ctrl;
} CTRLHOLDER;

typedef struct TreeNode_s TREENODE;

typedef struct TreePair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} TREEPAIR;

struct TreeNode_s {
    /* 0x00 */ TREENODE *left;
    /* 0x04 */ TREENODE *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ TREEPAIR pair;
};

typedef struct Tree_s {
    /* 0x00 */ s32 size;
    /* 0x04 */ TREENODE *root;
    /* 0x08 */ u8 cmp;
    /* 0x0C */ TREENODE *begin;
} TREE;

typedef struct Registry_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ TREE *map;
} REGISTRY;

typedef struct ModelRef_s {
    /* 0x0 */ s16 id;
} MODELREF;

typedef struct PtrVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void **data;
} PTRVEC;

typedef struct View_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ struct ModelRef_s *bg;
    /* 0x08 */ struct ModelRef_s *bg2;
    /* 0x0C */ PTRVEC anims;
    /* 0x18 */ PTRVEC models;
} VIEW;

typedef struct EngReg_s {
    /* 0x00 */ TREE types;
    /* 0x10 */ TREE pre;
    /* 0x20 */ TREE post;
} ENGREG;

typedef struct GameSub_s {
    /* 0x00 */ u8 hubHolder[4];
    /* 0x04 */ ENGREG reg;
    /* 0x34 */ VIEW view;
} GAMESUB;

typedef struct GameObj_s {
    /* 0x000 */ void **vtbl;
    /* 0x004 */ u8 pad4[0x2C];
    /* 0x030 */ void **thrVtbl;
    /* 0x034 */ u8 pad34[0x334];
    /* 0x368 */ u8 anyFlag; /* any player flag set: picks the jingle */
    /* 0x369 */ u8 pad369[3];
    /* 0x36C */ s32 bgm; /* BGM stream handle */
    /* 0x370 */ MODELREF **modelHolder;
    /* 0x374 */ GAMESUB *sub;
    /* 0x378 */ REGISTRY events;
} GAMEOBJ;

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

typedef struct M782LNode_s {
    /* 0x0 */ struct M782LNode_s *next;
    /* 0x4 */ struct M782LNode_s *prev;
} M782LNODE;

typedef struct M741LNode_s {
    /* 0x0 */ struct M741LNode_s *next;
    /* 0x4 */ struct M741LNode_s *prev;
} LNODE_741;

typedef struct M741Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M741VPORT;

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

struct M725Shot_s;

void *fn_1_3C50(void *obj, s16 del);

void fn_1_26AA0(M782LNODE *head, void (*f)(void *));

extern s32 lbl_1_bss_4DC[2];

extern M784DELEGATE lbl_1_data_1E0;

extern f64 lbl_1_rodata_88;

extern f64 lbl_1_rodata_90;

typedef struct M725Timer_s {
    /* 0x0 */ MGTIMER *timer;
    /* 0x4 */ u8 unk4[4];
} M725TIMER;

/* Game object (size 0x3A0): shell, game thread, event registry and the minigame timer. */
typedef struct M725Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x338];
    /* 0x368 */ M783REG events;
    /* 0x398 */ M725TIMER timer;
} M725GAME;

extern void fn_1_2F0DC(void);

extern u8 lbl_1_data_4C[];

/* Flying object launched by the stage (list lbl_1_bss_10, size 0x48). */
typedef struct M725Shot_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M784DELEGATE state;
    /* 0x14 */ u8 active; /* cleared when it hits or is collected */
    /* 0x15 */ u8 dead; /* deleted on the next update */
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec vel;
    /* 0x30 */ Vec rot;
    /* 0x3C */ s32 frame;
    /* 0x40 */ s32 sound;
    /* 0x44 */ M784MODELREC model;
} M725SHOT;

/* Second flying object kind (list lbl_1_bss_45C, size 0x4C): also carries a target slot. */
typedef struct M725Shot2_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M784DELEGATE state;
    /* 0x14 */ u8 active;
    /* 0x15 */ u8 dead;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec vel;
    /* 0x30 */ Vec rot;
    /* 0x3C */ s32 frame;
    /* 0x40 */ s32 target;
    /* 0x44 */ s32 sound;
    /* 0x48 */ M784MODELREC model;
} M725SHOT2;

/* Listener object base (lbl_1_data_2C vtable): list node, vtable, phase bits. */
typedef struct M725Listener_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ s32 phase;
} M725LISTENER;

/* Stage object (size 0x14): two model records holding the shot models. */
typedef struct M725Stage_s {
    /* 0x00 */ M725LISTENER base;
    /* 0x10 */ M784MODELREC shotModel;
    /* 0x12 */ M784MODELREC shot2Model;
} M725STAGE;

extern LNODE lbl_1_bss_10;

extern LNODE lbl_1_bss_1E8;

extern LNODE lbl_1_bss_39C;

extern LNODE lbl_1_bss_444;

extern LNODE lbl_1_bss_45C;

extern LNODE lbl_1_bss_474;

extern LNODE lbl_1_bss_498;

extern M784DELEGATE lbl_1_data_90;

extern M784DELEGATE lbl_1_data_2F4;

extern u8 lbl_1_data_18[];

extern u8 lbl_1_data_288[];

struct M779Shot_s *fn_1_2720(struct M779Shot_s *thisP, M784MODELREC *volatile src, Vec *pos, f32 rotY);
extern s16 lbl_1_bss_48;
extern M784DELEGATE lbl_1_data_78;
void fn_1_34A8(HU3D_MODEL *model, Mtx *volatile mtx);
void fn_1_2C54(struct M779Shot_s *thisP);


void fn_1_11E0(LNODE *list, void (*func)(M725SHOT2 *));

/* Dot product evaluated in double precision, z term first (engine vector math). */
#define M725_DOT(a, b) ((f64)(a)->z * (f64)(b)->z + ((f64)(a)->x * (f64)(b)->x + (f64)(a)->y * (f64)(b)->y))

extern void *lbl_1_bss_438[3];

extern void *lbl_1_bss_450[3];
extern void *lbl_1_bss_468[3];

/* Particle effect instance: one Hu3D particle model kept in one of seven effect lists. */
typedef struct M725Fx_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ s16 model;
    /* 0x0C */ s32 time;
} M725FX; /* size 0x10 */

/* Effect resources: listener that owns the three particle textures and updates every effect list. */
typedef struct M725FxRes_s {
    /* 0x00 */ M725LISTENER base;
    /* 0x10 */ ANIMDATA *anim[3];
} M725FXRES; /* size 0x1C */

#define M725_DEG2RAD(d) (M_PI * (d) / 180.0)

#define M725_RAD2DEG(r) (180.0 * ((r) / M_PI))

extern u32 lbl_1_rodata_3C8[3];

extern GXColor lbl_1_rodata_418[8];

extern Vec lbl_1_data_250;

extern Vec lbl_1_data_25C;

extern Vec lbl_1_data_268;

extern s8 lbl_1_bss_44C;

extern s8 lbl_1_bss_464;

extern s8 lbl_1_bss_47C;

extern void *lbl_1_data_274[];

void fn_1_4318(void);

void fn_1_4910(void);

void fn_1_5D38(void);

void fn_1_6498(void);

/* Shadow focus point: a position and radius the shadow camera must cover. */
typedef struct M725Focus_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 radius;
} M725FOCUS; /* size 0x10 */

/* Scene camera: intro camera motion, then a fixed view; also owns the shadow caster. */
typedef struct M725Camera_s {
    /* 0x00 */ M725LISTENER base;
    /* 0x10 */ M784LOOK look;
    /* 0x34 */ s32 time;
    /* 0x38 */ M784DELEGATE state;
    /* 0x44 */ s32 unk44;
    /* 0x48 */ s16 camModel;
    /* 0x4C */ M725LISTENER *shadow;
    /* 0x50 */ M784LOOKEX shadowLook;
} M725CAMERA; /* size 0x78 */

/* Virtual destructor call (vtable slot 2). */
#define M725_VDTOR(o, del) (((M725LISTENER *(*)(M725LISTENER *, s16))((void **)(o)->vtbl)[2])((o), (del)))

extern s32 lbl_1_bss_28;

extern s32 lbl_1_bss_2C;

extern s32 lbl_1_bss_30;

extern M725FOCUS lbl_1_bss_3B8[4];

extern const M784POSE lbl_1_rodata_310;

extern const Vec lbl_1_rodata_32C;

extern M784DELEGATE lbl_1_data_1C8;

extern M784DELEGATE lbl_1_data_1D4;

extern M784DELEGATE lbl_1_data_1EC;

extern M784DELEGATE lbl_1_data_D0;

extern M784DELEGATE lbl_1_data_1F8;

extern void *lbl_1_data_204[];

/* Four model records (arena floor and walls) behind a listener base; singleton lbl_1_bss_20. */
typedef struct M779Walls_s {
    /* 0x00 */ M725LISTENER base;
    /* 0x10 */ M784MODELREC rec[4];
} M779WALLS;

/* Arena: the floor model plus four walls that rise from below at the start (each with a landing sound). */
typedef struct M725Field_s {
    /* 0x00 */ M725LISTENER base;
    /* 0x10 */ M784MODELREC floor;
    /* 0x12 */ M784MODELREC wall[4];
    /* 0x1C */ Vec wallPos[4];
    /* 0x4C */ u8 wallUp[4];
} M725FIELD; /* size 0x50 */

/* Listener with a draw hook model and a model record (singleton lbl_1_bss_18). */
typedef struct M779HookObj_s {
    /* 0x00 */ M725LISTENER base;
    /* 0x10 */ M784MODELREC hook;
    /* 0x12 */ M784MODELREC model;
    /* 0x14 */ s32 timer;
} M779HOOKOBJ;

/* Item field: seven item spots scattered over the arena (relaxed apart), the shared item model and a draw hook. */
typedef struct M725Items_s {
    /* 0x00 */ M725LISTENER base;
    /* 0x10 */ M784MODELREC hook;
    /* 0x14 */ Vec pts[7];
    /* 0x68 */ M784MODELREC model;
} M725ITEMS; /* size 0x6C */

/* Ring of 33 points (lbl_1_bss_4C) with one model; singleton lbl_1_bss_34. */
typedef struct M779Ring_s {
    /* 0x00 */ M725LISTENER base;
    /* 0x10 */ M784MODELREC model;
} M779RING; /* size 0x14 */

extern Vec lbl_1_bss_4C[33];

/* Second ring (lbl_1_bss_1FC, radius 50) with four children from fn_1_4B4C; singleton lbl_1_bss_38. */
typedef struct M779Pool_s {
    /* 0x00 */ M725LISTENER base;
    /* 0x10 */ M784MODELREC model;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 timer;
} M779POOL; /* size 0x20 */

extern Vec lbl_1_bss_1FC[33];
extern u8 lbl_1_bss_388[4];
extern u8 lbl_1_bss_38C[4];

/* Item box (0xC0) at one of the four corners: a body model, two copies of the shared item model hooked
   to its left and right hands, a lid model, and a draw hook (list lbl_1_bss_39C, deleted from the tail). */
typedef struct M779ItemBox_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M784S16VEC motions;
    /* 0x14 */ M784DELEGATE state;
    /* 0x20 */ s32 motNo;
    /* 0x24 */ M784MODELREC part[4];
    /* 0x2C */ s16 model; /* draw hook */
    /* 0x2E */ u8 pad2E[2];
    /* 0x30 */ s32 idx;
    /* 0x34 */ Vec offset;
    /* 0x40 */ Vec pos;
    /* 0x4C */ Vec drawPos;
    /* 0x58 */ Vec rot;
    /* 0x64 */ f32 target; /* yaw to turn to */
    /* 0x68 */ f32 ang;
    /* 0x6C */ f32 phase;
    /* 0x70 */ s32 unk70;
    /* 0x74 */ s32 unk74;
    /* 0x78 */ u8 unk78;
    /* 0x79 */ u8 pad79[3];
    /* 0x7C */ f32 scale;
    /* 0x80 */ s32 mode; /* next idle action: 0 stay, 1 wait, 2 turn */
    /* 0x84 */ s32 timer;
    /* 0x88 */ f32 turn;
    /* 0x8C */ u8 unk8C;
    /* 0x8D */ u8 unk8D;
    /* 0x8E */ u8 pad8E[2];
    /* 0x90 */ Vec prevL; /* hand hook positions when the throw started */
    /* 0x9C */ Vec prevR;
    /* 0xA8 */ Vec curL; /* hand hook positions this frame */
    /* 0xB4 */ Vec curR;
} M779ITEMBOX; /* size 0xC0 */

extern M784DELEGATE lbl_1_data_B0;
extern M784DELEGATE lbl_1_data_D4;
extern M784DELEGATE lbl_1_data_E0;
extern M784DELEGATE lbl_1_data_EC;
extern M784DELEGATE lbl_1_data_F8;
extern M784DELEGATE lbl_1_data_104;
extern M784DELEGATE lbl_1_data_110;
extern M784DELEGATE lbl_1_data_11C;
extern M784DELEGATE lbl_1_data_128;
extern M784DELEGATE lbl_1_data_134;
u8 fn_1_BB14(Vec *out, Vec *pos);
void fn_1_580C(struct M779ItemBox_s *thisP);
extern char lbl_1_data_BC[];
extern char lbl_1_data_C7[];
void fn_1_6818(HU3D_MODEL *model, Mtx *volatile mtx);
void fn_1_55B8(struct M779MotObj_s *thisP, s32 motIdx, u8 loop);

extern void *lbl_1_data_9C[];

extern void *lbl_1_data_140[];

/* Vehicle of the solo player (team 0): a tank; parts 1-4 are the two treads (two models each, animated by time).
   When knocked out (unk0) the parts fly apart with vel/spin. */
typedef struct M725Tank_s {
    /* 0x00 */ u8 unk0; /* knocked out */
    /* 0x01 */ u8 hidden;
    /* 0x02 */ M784MODELREC part[5];
    /* 0x0C */ struct {
        f32 time[2]; /* 0..1, wraps */
        f32 len[2]; /* motion length of the two models */
    } tread[2];
    /* 0x2C */ Vec pos[5];
    /* 0x68 */ Vec rot[5];
    /* 0xA4 */ Vec vel[5];
    /* 0xE0 */ Vec spin[5];
} M725TANK; /* size 0x11C */

/* Vehicle of a team player (team 1): a kart; part 0 is the body (per player), 1-6 the wheels. When knocked out
   (unk0) the parts fly apart with vel/spin. */
typedef struct M725Kart_s {
    /* 0x00 */ u8 unk0; /* knocked out */
    /* 0x01 */ u8 hidden;
    /* 0x02 */ M784MODELREC part[7];
    /* 0x10 */ Vec pos[7];
    /* 0x64 */ f32 steer;
    /* 0x68 */ Vec rot[7];
    /* 0xBC */ Vec vel[7];
    /* 0x110 */ Vec spin[7];
} M725KART; /* size 0x164 */

/* Player: one per pad; the solo player (team 0) has ten lives, each team player (team 1) three. */
typedef struct M725Player_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ u8 unk8;
    /* 0x09 */ u8 win;
    /* 0x0C */ s32 pad; /* -1 for a COM */
    /* 0x10 */ f32 rotY;
    /* 0x14 */ f32 unk14;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec drawPos;
    /* 0x30 */ Vec unk30;
    /* 0x3C */ Vec rot;
    /* 0x48 */ u8 atEdge; /* pushed back at the arena edge this frame */
    /* 0x49 */ u8 soundOn;
    /* 0x4C */ s32 sound;
    /* 0x50 */ M784DELEGATE state;
    /* 0x5C */ u8 out; /* game over: parked at the side */
    /* 0x60 */ s32 playerNo;
    /* 0x64 */ s32 team;
    /* 0x68 */ s32 charNo;
    /* 0x6C */ s32 teamIdx;
    /* 0x70 */ s32 life;
    /* 0x74 */ f32 unk74;
    /* 0x78 */ s32 motNo;
    /* 0x7C */ s32 dif;
    /* 0x80 */ M784MODELREC model;
    /* 0x84 */ s32 frame;
    /* 0x88 */ u8 unk88;
    /* 0x8C */ s32 blink;
    /* 0x90 */ u8 hidden;
    /* 0x94 */ u8 unk94[4];
    /* 0x98 */ f32 motLen;
    /* 0x9C */ f32 motPos;
    /* 0xA0 */ f32 lean;
    /* 0xA4 */ s32 aiTimer;
    /* 0xA8 */ s32 aiMode;
    /* 0xAC */ Vec aiTarget;
    /* 0xB8 */ s32 vibSmall;
    /* 0xBC */ s32 vibBig;
    /* 0xC0 */ M725TANK *tank;
    /* 0xC4 */ M725KART *kart;
    /* 0xC8 */ s32 unkC8;
    /* 0xCC */ s32 shotWait;
    /* 0xD0 */ M784S16VEC motions;
    /* 0xDC */ M725LISTENER *scoreBox;
} M725PLAYER; /* size 0xE0 */

extern f32 lbl_1_bss_198;

extern s32 lbl_1_bss_1F0;

extern s32 lbl_1_bss_480;

extern s32 lbl_1_bss_1F4;

extern s32 lbl_1_bss_484;

extern s32 lbl_1_bss_1F8;

extern s32 lbl_1_bss_488;

extern void *lbl_1_bss_390[3];

extern void *lbl_1_bss_48C[3];

extern M784DELEGATE lbl_1_data_360;

struct M779Actor_s *fn_1_B318(struct M779Actor_s *thisP, s16 del);

s32 fn_1_B594(u8 mode);

void fn_1_B544(void *volatile thisP);

/* Item box on one of the seven spots: picked up by driving through it (then plays its open motion and is deleted). */
typedef struct M725Item_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M784DELEGATE state;
    /* 0x14 */ u8 active;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec rot;
    /* 0x30 */ u32 kind; /* random */
    /* 0x34 */ s32 idx;
    /* 0x38 */ M784MODELREC model;
} M725ITEM; /* size 0x3C */

extern void *lbl_1_bss_4[3];

extern void *lbl_1_bss_1DC[3];

extern void *lbl_1_bss_4D0[3];

void fn_1_53CC(struct M779ItemBox_s *thisP);

extern s32 lbl_1_data_378[4][16];

/* list.empty(): the head points to itself. */
static inline u8 M725_ListEmpty(LNODE *l)
{
    return l->next == l && l->next == l->prev;
}
#pragma dont_inline reset

static inline s32 M781_AngToFix(f64 a)
{
    return (s32)(lbl_1_rodata_88 * a);
}

static inline s32 M781_FixDiff(s32 a, s32 b)
{
    return ((a - b - 0x8000) & 0xFFFF) - 0x8000;
}

static inline f32 M781_FixToAng(s32 w)
{
    return lbl_1_rodata_90 * w;
}
#pragma dont_inline reset

struct M779Shot_s *fn_1_2A04(struct M779Shot_s *thisP, s16 del);

void fn_1_2A90(void);

void fn_1_72C(void);

void fn_1_2B84(void);

void fn_1_5350(void);

void fn_1_8790(void);

void fn_1_8D20(void);

void fn_1_92FC(void);

void fn_1_2FBC(M725SHOT *thisP);

void fn_1_3400(void);

void fn_1_B930(void);

void fn_1_9920(void);

f32 fn_1_1350(f32 a, f32 b);

f32 fn_1_1408(f32 a, f32 b, f32 limit);

f64 fn_1_156C(Vec *a, Vec *b);

f64 fn_1_159C(Vec *a, Vec *b, Vec *p, Vec *out);

/* fn_1_16EC is C++ (bool return), defined in main.c */

f64 fn_1_18DC(Vec *a, Vec *volatile b, Vec *p, Vec *out);

M725GAME *fn_1_1D40(M725GAME *thisP);

M725GAME *Game_Run(M725GAME *thisP, s16 del);

void fn_1_1FD8(struct M725Game_s *thisP);

u8 fn_1_2238(M725GAME *volatile thisP);

void fn_1_22C8(void);

void ObjectSetup(void);

struct M779HookObj_s *fn_1_9AD8(struct M779HookObj_s *thisP);

M725CAMERA *fn_1_7428(M725CAMERA *thisP);

M725CAMERA *fn_1_755C(M725CAMERA *thisP, s16 del);

void fn_1_7628(M725CAMERA *thisP);

void fn_1_76E8(M725CAMERA *thisP);

void fn_1_796C(M725CAMERA *thisP);

void fn_1_7A64(struct M725Camera_s *thisP);

void fn_1_7AA8(M725CAMERA *thisP, s32 phase);

void fn_1_7BE0(register M725CAMERA *thisP);

void fn_1_7D58(M725CAMERA *thisP);

void fn_1_7DCC(M725CAMERA *thisP);

void fn_1_829C(void);

M725FXRES *fn_1_82DC(M725FXRES *thisP);

M725FXRES *fn_1_83C0(M725FXRES *thisP, s16 del);

ANIMDATA *fn_1_8494(s32 idx);

void fn_1_84CC(M725LISTENER *thisP, s32 phase);

M725FX *fn_1_850C(M725FX *thisP, Vec *pos);

M725FX *fn_1_8A9C(M725FX *thisP, Vec *pos);

M725FX *fn_1_8658(M725FX *thisP, s16 del);

M725FX *fn_1_8BE8(M725FX *thisP, s16 del);

M725FX *fn_1_91C4(M725FX *thisP, s16 del);

void fn_1_86C0(void);

void fn_1_8C50(void);

void fn_1_922C(void);

M725FX *fn_1_9074(M725FX *thisP, Vec *volatile pos);

void fn_1_8844(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx);

void fn_1_8DD4(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx);

void fn_1_93B0(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx);

struct M779Walls_s *fn_1_170(struct M779Walls_s *thisP, s16 del);

struct M779ItemBox_s *fn_1_4FD0(struct M779ItemBox_s *thisP, s16 del);

void fn_1_378(M725FIELD *thisP, s32 phase);

void fn_1_4B24(M725FIELD *thisP, s32 phase);

void fn_1_9E20(M725FIELD *thisP, s32 phase);

void fn_1_3D6C(Vec *volatile out);

struct M779Ring_s *fn_1_2564(struct M779Ring_s *thisP, s16 del);

struct M779Pool_s *fn_1_3CA8(struct M779Pool_s *thisP, s16 del);

struct M779HookObj_s *fn_1_9C08(struct M779HookObj_s *thisP, s16 del);

void fn_1_26B8(M725ITEMS *thisP, s32 phase);

void fn_1_AEB4(void);

s16 fn_1_B41C(struct M779Actor_s *thisP, s32 volatile dataNum);

void fn_1_B498(void);

u8 fn_1_BEC0(void);

void fn_1_C4CC(struct M779Actor_s *thisP, s32 motIdx, u8 loop);

void fn_1_D1F8(struct M779Actor_s *thisP);

CTRLHOLDER *fn_1_E344(register CTRLHOLDER *thisP, s16 del);

s16 *fn_1_6C54(M784S16VEC *thisP, u32 idx);

void fn_1_707C(M784S16VEC *v, u32 n);

void fn_1_72BC(void);

void fn_1_E418(void);

void fn_1_D890(struct M779Actor_s *thisP);
u8 fn_1_D9CC(struct M779Actor_s *thisP, Vec *out);
u8 fn_1_D4D8(struct M779Actor_s *thisP, Vec *stick);
void fn_1_D71C(struct M779Actor_s *thisP, Vec *out);

void fn_1_640(void);

void fn_1_C13C(struct M779Player_s *thisP);

void fn_1_12A0(void);

void fn_1_38D8(void);

void fn_1_1FA00(void);

void fn_1_24F78(s32 key, void (*fn)(void));

void fn_1_25080(s32 key, void (*fn)(void));

void fn_1_26AA0(M782LNODE *head, void (*f)(void *));

u8 fn_1_1F82C(void);

void fn_1_1F8B8(void);

void fn_1_1F928(void);

typedef struct M781It_s {
    s32 *p;
    s32 unk;
} M781IT;

typedef struct M781LNode_s_725u {
    /* 0x0 */ struct M781LNode_s_725u *next;
    /* 0x4 */ struct M781LNode_s_725u *prev;
} LNODE_725u;

typedef struct M781Obj_s_725u {
    /* 0x0 */ LNODE_725u node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M781OBJ_725u;

typedef struct M781Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M781VPORT;

typedef struct M781GVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M781GVEC;

typedef struct M781Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M781LOOK;

typedef struct M781Shadow_s {
    /* 0x00 */ M781OBJ_725u base;
    /* 0x10 */ M781VPORT cfg;
    /* 0x34 */ u16 camBit;
    /* 0x36 */ u8 enable : 1;
    u8 flags : 7;
    /* 0x38 */ Vec dir;
    /* 0x44 */ M781INTVEC slotA[16];
    /* 0x104 */ M781INTVEC slotB[16];
} M781SHADOW;

typedef struct M781ShBuf_s {
    /* 0x00 */ u8 pad0[0x14];
    /* 0x14 */ f32 fov;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec target;
    /* 0x30 */ Vec up;
    /* 0x3C */ u8 pad3C[0x60];
} M781SHBUF;

typedef struct M741Obj_s {
    /* 0x0 */ LNODE_741 node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M741OBJ;

typedef struct M741IntVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ s32 *data;
} M741INTVEC;

typedef struct M741Shadow_s {
    /* 0x000 */ M741OBJ obj;
    /* 0x010 */ M741VPORT cfg; /* mLeft..mBottom are the shadow extents; fov in radians */
    /* 0x034 */ u16 camBit;
    /* 0x036 */ u8 enable : 1;
    /* 0x036 */ u8 flags : 7;
    /* 0x038 */ Vec dir;
    /* 0x044 */ M741INTVEC slotA[16];
    /* 0x104 */ M741INTVEC slotB[16];
} M741SHADOW;

typedef struct M741ScoreBox_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ s16 box;
    /* 0x08 */ s32 f8;
    /* 0x0C */ s32 w;
    /* 0x10 */ s32 h;
    /* 0x14 */ s32 lim[4]; /* min x, max x, min y, max y; -1 = unlimited */
    /* 0x24 */ f32 x;
    /* 0x28 */ f32 y;
} M741SCOREBOX;

typedef struct IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} INTVEC;

#define VEC_MAX 0x3FFFFFFF

typedef struct M708SBox_s M708SBOX;

struct M708SBox_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ s16 gid;
    /* 0x08 */ s32 visible;
    /* 0x0C */ s32 w;
    /* 0x10 */ s32 h;
    /* 0x14 */ s32 ax;
    /* 0x18 */ s32 bx;
    /* 0x1C */ s32 ay;
    /* 0x20 */ s32 by;
    /* 0x24 */ f32 posX;
    /* 0x28 */ f32 posY;
};

/* unknown prototype: Hu3DShadowBuf <- m781DLL:Hu3DShadowBuf */
/* unknown prototype: Hu3DShadowMultiColSet <- m781DLL:Hu3DShadowMultiColSet */
/* unknown prototype: Hu3DShadowMultiCreate <- m781DLL:Hu3DShadowMultiCreate */
/* unknown prototype: Hu3DShadowMultiPosSet <- m781DLL:Hu3DShadowMultiPosSet */
/* unknown prototype: Hu3DShadowMultiSizeSet <- m781DLL:Hu3DShadowMultiSizeSet */
/* unknown prototype: Hu3DShadowMultiTPLvlSet <- m781DLL:Hu3DShadowMultiTPLvlSet */
/* unknown prototype: MgScoreBoxCharColorSet <- m741DLL:MgScoreBoxCharColorSet */
/* unknown prototype: MgScoreBoxCreate <- m741DLL:MgScoreBoxCreate */
s16 MgScoreBoxCreateChar(s16 sizeX, s16 sizeY, s16 charNo);

void __destroy_arr(void *ptr, void *dtor, u32 size, u32 count);

extern u8 lbl_1_data_8A0[];

extern u8 lbl_1_data_8A4[16];

extern u8 lbl_1_data_8B4[0x1D];

extern u8 lbl_1_data_8D1[0x1A];

extern char lbl_1_data_8EB[];

extern u8 lbl_1_data_908[16];

extern f32 lbl_1_rodata_B80;

extern f32 lbl_1_rodata_B84;

extern f64 lbl_1_rodata_B88;

extern f32 lbl_1_rodata_B90;

extern f64 lbl_1_rodata_B98;

extern f32 lbl_1_rodata_BA0;

extern f32 lbl_1_rodata_BA4;

extern f32 lbl_1_rodata_BA8;

extern f64 lbl_1_rodata_BB0;

extern f32 lbl_1_rodata_BC0;

/* ---- hand-written functions and data ---- */
/* One life icon: two sprite records (sprite.c M708SPRQ, 0x50 bytes each). The lit heart pops in (scale 4 -> 1)
   and fades in/out; the frame is always shown. */
typedef struct M725SprRec_s {
    u8 raw[0x50];
} M725SPRREC;

typedef struct M725Icon_s {
    /* 0x00 */ M725SPRREC lit;
    /* 0x50 */ M725SPRREC frame;
} M725ICON; /* size 0xA0 */

typedef struct M725IconVec_s {
    /* 0x0 */ u32 cap;
    /* 0x4 */ u32 count;
    /* 0x8 */ M725ICON *data;
} M725ICONVEC;

/* Life box: a score box with one icon per life (M725PLAYER::scoreBox). */
typedef struct M725LifeBox_s {
    /* 0x00 */ M741OBJ base; /* vtbl lbl_1_data_918 */
    /* 0x10 */ M741SCOREBOX box; /* vtbl lbl_1_data_918 + 0x10 */
    /* 0x3C */ M725ICONVEC icons;
    /* 0x48 */ s32 max;
    /* 0x4C */ s32 count; /* lit icons */
} M725LIFEBOX; /* size 0x50 */

#define M725_ICON_MAX (0xFFFFFFFF / sizeof(M725ICON))

extern u8 lbl_1_data_918[];

extern char lbl_1_data_934[];

extern char lbl_1_data_951[];

extern char lbl_1_data_96B[];

/* ---- end hand-written ---- */

static inline u32 VecAllocMax_725u(void)
{
    return VEC_MAX;
}

static inline u32 VecMaxSize2_725u(INTVEC *vec)
{
    return VecAllocMax_725u();
}

static inline u32 VecMaxSize_725u(INTVEC *vec)
{
    return VecMaxSize2_725u(vec);
}

static inline u32 VecCapacity_725u(INTVEC *vec)
{
    return vec->unk0;
}

static inline s32 VecDist3(s32 **first, s32 **last)
{
    return *last - *first;
}

static inline s32 VecDist2(s32 **first, s32 **last)
{
    return VecDist3(first, last);
}

static inline s32 VecDist(s32 **first, s32 **last)
{
    return VecDist2(first, last);
}

static inline s32 *VecBegin(INTVEC *v)
{
    s32 **p = &v->data;

    return *p;
}

static inline s32 *VecAlloc(INTVEC *v, u32 n)
{
    INTVEC *w = v;

    return fn_1_1396C(n * 4);
}

Vec *fn_1_23E78(const Vec *dir, Vec *up);

f32 fn_1_23F14(Vec *out, Vec *dir, Vec *target, f32 extent, f32 fov);

void fn_1_23FB8(s32 camBit, Vec *dir, Vec *target, f32 extent, f32 range, f32 fovDeg);

M781SHADOW *fn_1_2443C(M781SHADOW *s, s16 del);

void fn_1_244D0(M781SHADOW *s);

void fn_1_244E4(M781SHADOW *s);

void fn_1_244F8(M781SHADOW *s, u8 lowRes);

void fn_1_24554(M781SHADOW *s, u8 *rgba);

void fn_1_245E4(M781SHADOW *s, u8 r, u8 g, u8 b, u8 a);

void fn_1_246B4(M781SHADOW *s, Vec *dir);

void fn_1_24888(M781SHADOW *s, s32 val, u16 mask);

void fn_1_24938(M781SHADOW *s, s32 val, u16 mask);

void fn_1_249F0(M781SHADOW *s, M781INTVEC *src, u16 mask);

void fn_1_24A9C(M781SHADOW *s, s32 val, u16 mask);

void fn_1_24B60(M781SHADOW *s, M781INTVEC *src, u16 mask);

void fn_1_24D00(M781SHADOW *s);

void fn_1_250E0(M741INTVEC *thisP);

void fn_1_251A4(M741INTVEC *thisP);

void fn_1_25260(M781INTVEC *v, s32 *pos, M781IT *first, M781IT *last, u8 *tag);

void fn_1_25758(M781INTVEC *v, s32 *pos, M781IT *first, M781IT *last, u8 *tag);

INTVEC *fn_1_25C50(INTVEC *v, INTVEC *src);

void fn_1_25CCC(INTVEC *v, s32 *first, s32 *last, u8 *tag);

M741SCOREBOX *fn_1_25E68(M741SCOREBOX *thisP, s32 w, s32 h);

M708SBOX *fn_1_25F24(M708SBOX *thisP, s32 n, s32 unused, s32 charNo);

M741SCOREBOX *fn_1_25FD8(M741SCOREBOX *thisP, s32 w, s32 unused, u8 *volatile chars, s32 n);

void fn_1_260BC(M741SCOREBOX *thisP);

M741SCOREBOX *fn_1_26154(M741SCOREBOX *thisP, s16 del);

f32 fn_1_261B8(M741SCOREBOX *thisP);

f32 fn_1_261C0(M741SCOREBOX *thisP);

f32 fn_1_2628C(M741SCOREBOX *thisP);

s32 fn_1_262E4(M741SCOREBOX *thisP);

void fn_1_26354(M741SCOREBOX *thisP, f32 x, f32 y);

void fn_1_265A8(M741SCOREBOX *thisP, s32 a, s32 b, s32 c, s32 d);

void fn_1_26610(M741SCOREBOX *thisP, s32 x);

void fn_1_2664C(M741SCOREBOX *thisP, s32 x);

void fn_1_2668C(M741SCOREBOX *thisP, s32 x);

void fn_1_266CC(M741SCOREBOX *thisP, s32 x);

void fn_1_2670C(M741SCOREBOX *thisP, s32 color);

void fn_1_2674C(M741SCOREBOX *thisP, f32 level);

M725LIFEBOX *fn_1_267C0(M725LIFEBOX *thisP, s32 n, const u32 *volatile ids);

M725LIFEBOX *fn_1_26930(M725LIFEBOX *thisP, s32 n, s32 volatile charNo, const u32 *volatile ids);

M725LIFEBOX *fn_1_269F0(M725LIFEBOX *thisP, s32 n, s32 volatile unused, u8 *volatile chars, const u32 *volatile ids);

void fn_1_26AB8(M725LIFEBOX *thisP, s32 n, const u32 *ids);

s32 fn_1_26CF0(M725LIFEBOX *thisP);

s32 fn_1_26CF8(M725LIFEBOX *thisP, s32 n);

s32 fn_1_26E24(M725LIFEBOX *thisP);

s32 fn_1_26F54(M725LIFEBOX *thisP);

void fn_1_27084(M725LIFEBOX *thisP, f32 volatile x, f32 volatile y);

void fn_1_27244(void);

void fn_1_2727C(void);

static inline f32 fn_1_Lerp(f64 a, f64 b, f32 t)
{
    return (1.0 - t) * a + t * b;
}
#pragma dont_inline reset

void fn_1_272B4(M725LIFEBOX *thisP);

void fn_1_273A0(M725ICONVEC *v, M725ICON *pos, u32 n, M725ICON *volatile value);

void fn_1_27CE0(M725ICONVEC *v, u32 n);

void fn_1_27F2C(M725ICONVEC *v);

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

typedef struct M745LNode_s {
    /* 0x0 */ struct M745LNode_s *next;
    /* 0x4 */ struct M745LNode_s *prev;
} LNODE_745t;

typedef struct M745Obj_s {
    /* 0x0 */ LNODE_745t node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M745OBJ;

typedef struct ThreadObj_s {
    /* 0x000 */ void **vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread;
    /* 0x320 */ u8 unk320[8];
    /* 0x328 */ u8 sem[0xC];
    /* 0x334 */ s32 result;
} THREADOBJ;

/* OS thread plus the heap stack it runs on (thread.cpp). */
typedef struct M745OSThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ u32 *stackMem;
    /* 0x31C */ u8 pad31C[4];
} M745OSTHREAD;

#define STACK_MAGIC 0xDEADBABE

extern void OSInitSemaphore(void *sem, s32 count);
extern s32 OSWaitSemaphore(void *sem);
extern s32 OSSignalSemaphore(void *sem);

typedef struct ThreadVt_s {
    void *rtti[2];
    void *dtor;
    void (*run)(THREADOBJ *obj, s32 arg);
} ThreadVt;

/* stack node pushed on the list at lbl_1_bss_110 */
typedef struct M745PNode_s {
    /* 0x0 */ struct M745PNode_s *next;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 a;
} M745PNODE;

typedef struct M745Ramp_s {
    /* 0x00 */ s32 total; /* frames */
    /* 0x04 */ s32 cur;
    /* 0x08 */ f32 value;
    /* 0x0C */ f32 from;
    /* 0x10 */ f32 to;
} M745RAMP;

typedef u8 (*M745CMP)(f32 *, f32 *);

extern u8 lbl_1_bss_F10;

extern void *lbl_1_data_990[];

extern char lbl_1_data_A00[];

extern char lbl_1_data_A0B[];

extern char lbl_1_data_A24[];

extern char lbl_1_data_A61[];

extern f32 lbl_1_rodata_DA0[3][3];

extern f32 lbl_1_rodata_DC4[3][2];

/* Fade / sprite draw record (0x50 bytes), queued in bss_AA0 and drawn by fn_1_28610. */
typedef struct M745SprQ_s {
    /* 0x00 */ s32 id; /* sprite data number */
    /* 0x04 */ s32 f4; /* draw priority (sort key) */
    /* 0x08 */ s32 bmpNum;
    /* 0x0C */ s32 f0C;
    /* 0x10 */ f32 u0;
    /* 0x14 */ f32 u1;
    /* 0x18 */ f32 v0;
    /* 0x1C */ f32 v1;
    /* 0x20 */ f32 w;
    /* 0x24 */ f32 h;
    /* 0x28 */ f32 f28;
    /* 0x2C */ f32 f2C;
    /* 0x30 */ f32 sx;
    /* 0x34 */ f32 sy;
    /* 0x38 */ GXColor color;
    /* 0x3C */ M745RAMP tween;
} M745SPRQ;

typedef struct M745SprQVec_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M745SPRQ **data;
} M745SPRQVEC;

/* Overlay singleton (bss_AAC, vtbl data_1A78): sprite group drawing the queued records. */
typedef struct M745Ovl_s {
    /* 0x00 */ M745OBJ base;
    /* 0x10 */ s16 grp;
} M745OVL;

extern M745RAMP lbl_1_bss_ED8; /* global fade of the overlay */

extern M745SPRQVEC lbl_1_bss_EF8;

extern M745DELEGATE lbl_1_data_9AC;

extern u8 lbl_1_data_9B8[];

extern const GXColor lbl_1_rodata_C94;

extern const GXColor lbl_1_rodata_CF0;

extern GXVtxDescList lbl_1_rodata_CA8[];

extern GXVtxAttrFmtList lbl_1_rodata_CC0[];
void GXSetVtxAttrFmtv(GXVtxFmt vtxfmt, GXVtxAttrFmtList *list);

extern M745DELEGATE lbl_1_data_9A0;

extern u8 lbl_1_bss_EEC[];

/* signatures not known yet: */

/* ---- helpers ---- */
static inline M745SPRQ **SprqBegin(M745SPRQVEC *v)
{
    M745SPRQ ***p = &v->data;

    return *p;
}

static inline M745SPRQ **SprqEnd(M745SPRQVEC *v)
{
    M745SPRQ ***p = &v->data;

    return *p + v->count;
}

u8 fn_1_28224(THREADOBJ *obj);

void *fn_1_28350(void *arg);

M745OVL *fn_1_283AC(M745OVL *thisP);

M745OVL *fn_1_28458(M745OVL *thisP, s16 del);

void fn_1_284F8(M745OVL *thisP);

void fn_1_28610(void);

M745SPRQ *fn_1_28870(M745SPRQ *thisP, GXColor *color, f32 w, f32 h, s32 arg);

void fn_1_28A7C(M745SPRQ *item);

f32 fn_1_28CCC(M745SPRQ *thisP);

f32 fn_1_28CDC(M745SPRQ *thisP);

s32 fn_1_28CF4(M745SPRQ *thisP);

void fn_1_28CFC(M745SPRQ *thisP, s32 dataNum, u8 flag);

void fn_1_28E0C(M745SPRQ *thisP, s32 v);

void fn_1_28E28(M745SPRQ *thisP, GXColor *color);

void fn_1_28E84(M745SPRQ *thisP, f32 sx, f32 sy);

void fn_1_28F48(f32 target, f32 sec);

f32 fn_1_28FFC(void);

void fn_1_2900C(M745SPRQ *thisP);

s32 fn_1_29038(M745SPRQ *a, M745SPRQ *b);

void fn_1_29058(void);

void fn_1_29188(M745SPRQ *thisP);

void fn_1_29720(M745SPRQVEC *v);

M745SPRQ **fn_1_29924(M745SPRQ **first, M745SPRQ **last, M745SPRQ **out, M745SPRQ **val);

M745SPRQ **fn_1_29958(M745SPRQ **first, M745SPRQ **last, M745SPRQ **out);

void fn_1_29F58(void);

M745SPRQ **fn_1_2A170(M745SPRQVEC *v, M745SPRQ **first, M745SPRQ **last);

M745OSTHREAD *fn_1_2A218(M745OSTHREAD *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr);

M745OSTHREAD *fn_1_2A2A0(M745OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, u32 stackSize, s32 prio, u16 attr);

void fn_1_2A31C(M745OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr);

M745OSTHREAD *fn_1_2A3E0(M745OSTHREAD *os, s16 del);

s32 fn_1_2A4F8(M745OSTHREAD *os);

s32 fn_1_2A598(u32 *stack, s32 mode);

void fn_1_2A60C(u32 *stack, s32 words);

s32 fn_1_2A78C(MGTIMER **t);

void fn_1_2A970(MGTIMER **t);

void fn_1_2A9CC(MGTIMER **t);

void fn_1_2A7BC(MGTIMER **t, f32 x, f32 y);

void fn_1_2A8AC(MGTIMER **t, f32 *x, f32 *y);

void fn_1_2A9FC(MGTIMER **t);

void fn_1_2AA78(MGTIMER **t, s32 recordTime);

void fn_1_2AAC4(MGTIMER **t, u8 r, u8 g, u8 b);

void fn_1_B56C(M784MARK *thisP);

M784MARK *fn_1_AD80(M784MARK *thisP, s16 del);


extern void *fn_1_12E40(void *a);

extern void fn_1_13618(void *a);

extern void fn_1_1361C(void *a);

extern void fn_1_13648(void *alloc, void *p);

void fn_1_17040(void *look, s32 a, s32 b);

extern void *fn_1_1905C(void *a);

extern void *fn_1_19068(void *p);

extern void fn_1_1B4A4(void *a);

extern void fn_1_1B4A8(void *a);

extern void *fn_1_1B4AC(void *p);

extern void fn_1_1B4B0(void *p);

extern void fn_1_1B4B4(void *p);

extern void fn_1_1B4E0(void *alloc, void *p);

extern void *fn_1_1DEFC(void *a);

extern void *fn_1_1E4FC(void *a);

extern void fn_1_1EC44(void *a);

extern void fn_1_1EC48(void *a);

extern void fn_1_1EC4C(void *a);

extern void fn_1_1EC50(void *a);

extern void fn_1_1EC7C(void *alloc, void *p);

extern void fn_1_1ECA8(void *alloc, void *p);

void fn_1_BF54(struct M779Actor_s *thisP);

void fn_1_BF98(struct M779Actor_s *thisP);

struct M779Stage_s *fn_1_A0F4(struct M779Stage_s *thisP, s16 del);

M784INTVEC *fn_1_7844(M784INTVEC *thisP, s16 del);

M784INTVEC *fn_1_25110(M784INTVEC *thisP, s16 del);

M784INTVEC *fn_1_2A050(M784INTVEC *thisP, s16 del);

extern int fprintf(FILESTUB *file, const char *fmt, ...);

void VecInsert(M784INTVEC *vec, s32 *pos, u32 n, s32 *val);

extern void fn_1_1FC3C(GAMESHELL *shell, s16 objMax, s32 prio);

void fn_1_20030(void);

f32 fn_1_F590(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view);

void fn_1_F918(s32 lo, s32 hi, f32 far, f32 near);

void fn_1_F948(u16 mask, s32 lo, s32 hi, f32 aspect);

void fn_1_F9A8(s32 layout);

void fn_1_10B54(u16 mask, s32 id, Vec *pos);

s32 fn_1_1F9F0();

SPRCACHE *fn_1_1B354(SPRCACHE *m, s16 del);

SPRPAIR *fn_1_1D71C(SPRCACHE *m, s32 *key);

SPRNODE **fn_1_186C8(SPRNODE **volatile out, SPRCACHE *m, s32 *key);

SPRNODE **fn_1_1D610(SPRNODE **volatile out, SPRCACHE *m, s32 *key);

SPRNODE **fn_1_1D988(SPRNODE **volatile out, SPRCACHE *m, s32 *key);

void fn_1_19200(SPRCACHE *m, SPRNODE *n);

void fn_1_1E094(SPRCACHE *m, SPRNODE *n);

void fn_1_1DA94(SPRCACHE *m, SPRNODE *n);

void *fn_1_19054(SPRCACHE *m);

void *fn_1_19060(SPRCACHE *m);

void fn_1_191C0(SPRCACHE *m, u8 *cmp, u8 *cmp2);

void fn_1_1E054(SPRCACHE *m, u8 *cmp, u8 *cmp2);

void fn_1_1E654(SPRCACHE *m, u8 *cmp, u8 *cmp2);

SPRNODE *fn_1_1E7FC(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);

SPRNODE *fn_1_1E694(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);

void fn_1_1B4B8(void *alloc, void *p, s32 n);

void fn_1_1B4E4(void *alloc, void *p, s32 n);

u8 __ptmf_test(M784DELEGATE *m);

void fn_1_13A6C(void *ptr);

void fn_1_13AD0(void *ptr);

void fn_1_13D40(OPHEAP *h, void *base0, s32 size);

f32 fn_1_14684(M784LOOK *look, void *b, M784VEC *list);

void fn_1_155F4(M784VPORT *v);

void *fn_1_12F8(M784VEC *v, s16 del);

void *fn_1_3930(M784VEC *v, s16 del);

void *fn_1_71A4(M784VEC *v, s16 del);

void *fn_1_9A28(M784VEC *v, s16 del);

void *fn_1_9A80(M784VEC *v, s16 del);

void *fn_1_E3C0(M784VEC *v, s16 del);

void *fn_1_E4A4(M784VEC *v, s16 del);

void *fn_1_1FA58(M784VEC *v, s16 del);

void fn_1_15908(M784VEC *v, u32 n);

M784VEC *fn_1_162B0(M784VEC *v, s16 del);

void fn_1_16354(M784LOOK *look, M784POSE *pose);

M784CAMMOTION *fn_1_16C94(M784CAMMOTION *thisP, s16 del);

void fn_1_16F0C(M784CAMMOTION *thisP);

M784VEC *fn_1_1B6AC(M784VEC *v, s16 del);

void *fn_1_16FDC(void *p);

void *fn_1_17730(void *self);

void *fn_1_17804(void *self, s16 del);

void fn_1_17E5C(void *p);

void *fn_1_17E78(void *p, s16 del);

void fn_1_17F64(void *f, s32 key);

void SeqLog(s32 a, s32 b, f32 delay);

void fn_1_1888C(EVMAP *m, EVNODE *n);

EVINS *fn_1_1DF00(EVINS *out, EVMAP *m, EVPAIR *pair);

EVINS *fn_1_1E500(EVINS *out, EVMAP *m, EVPAIR *pair);

void fn_1_1B538(void *alloc, void *dstv, void *srcv);

void fn_1_1B738(M784VEC *vp);

M784PQ *fn_1_1C130(M784PQ *v, u8 *volatile cmp, M784PQ *src);

void fn_1_1C018(M784VEC *qv);

void fn_1_1B794(M784VEC *qv, M784QENT *first, M784QENT *last, u8 *a);

void fn_1_1B914(M784VEC *v, M784QENT *pos, u32 n, M784QENT *val);

void fn_1_1C09C(M784VEC *qv, M784QENT *volatile ent);

struct M784Obj_s *fn_1_1C718(struct M784Obj_s *thisP, s32 volatile type);

void *fn_1_1C7F4(void *obj, s16 del);

void *fn_1_1C860(struct M784Reg_s *thisP);

void *fn_1_1C970(void *obj, s16 del);

LNODE *fn_1_1D1E4(s32 key);

void fn_1_1D364(s32 key, M784INTVEC *out);

void fn_1_1E964(REGMAP *m, REGNODE **it);

void *fn_1_1ECAC(M784HOOK *thisP);

void *fn_1_1ED00(M784HOOK *thisP, s16 del);

void fn_1_1EDB8(LNODE *n);

void *fn_1_1EDC4(LNODE *n, s16 del);

void fn_1_1EE28(LNODE *n);

void fn_1_1EE7C(LNODE *n, LNODE *pos);

LSN *fn_1_1EFEC(LSNCMP cmp, LSN *head);

M784MODELREC *fn_1_207E8(M784MODELREC *thisP, void *data);

M784MODELREC *fn_1_20704(M784MODELREC *thisP, s32 dataNum);

s32 fn_1_20884(s32 n);

M784MODELREC *fn_1_208F0(M784MODELREC *thisP, s32 charNo, s32 kind);

M784MODELREC *fn_1_20A04(M784MODELREC *thisP, M784MODELREC *volatile src);

s16 fn_1_20B68(M784MODELREC *thisP, s16 id);

void fn_1_20BB0(M784MODELREC *thisP, s32 attr);

void fn_1_20BE8(M784MODELREC *thisP, s32 attr);

void fn_1_21760(M784MODELREC *thisP, char *objName);

u32 fn_1_20C20(M784MODELREC *thisP);

f32 fn_1_21C70(M784MODELREC *thisP);

void fn_1_20CD0(M784MODELREC *thisP, Vec *v);

void fn_1_20D60(M784MODELREC *thisP, Vec *v);

void fn_1_20E7C(M784MODELREC *thisP, Vec *v);

void fn_1_20F44(M784MODELREC *thisP, s16 layer);

void fn_1_20F7C(M784MODELREC *thisP, u16 bit);

void fn_1_21000(M784MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color);

void fn_1_21068(M784MODELREC *thisP, u8 dynamicF);

M784NODE *fn_1_211DC(M784MODELREC *thisP, const char *name);

void fn_1_21608(M784MODELREC *thisP);

void fn_1_21700(M784MODELREC *thisP);

void fn_1_21730(M784MODELREC *thisP);

void fn_1_21798(M784MODELREC *thisP);

void fn_1_22088(M784MODELREC *thisP);

void fn_1_220B8(M784MODELREC *thisP);

void fn_1_22168(M784MODELREC *thisP);

Vec *fn_1_21A14(M784MODELREC *thisP, char *objName, Vec *out);

f32 fn_1_21B84(M784MODELREC *thisP);

void fn_1_21D0C(M784MODELREC *thisP, f32 speed, u8 inFrames);

u8 fn_1_21EB4(M784MODELREC *thisP);

f32 fn_1_23380(f32 scale);

f32 fn_1_233B8(f32 a, f32 b);

void fn_1_1379C(void *object, void *dtor, void **regmem);

f32 fn_1_29640(M777TWEEN *t);

void fn_1_295C8(M777TWEEN *t, f32 to, s32 mode);

void fn_1_2999C(f32 **first, f32 **last, M777CMP cmp);

struct M779Actor_s;
void fn_1_C03C(register struct M779Actor_s *p);

void fn_1_E904(u32 *out);

void fn_1_169C0(M777VEC *list, s32 idx);

void fn_1_16A80(M777VEC *list, s32 idx);

void *fn_1_5BC(struct M779Shot_s *thisP, s16 del);

extern void *__construct_array(void *ptr, void *ctor, void *dtor, u32 count, u32 size);

void fn_1_75C(register struct M779Shot_s *thisP);

void fn_1_2BB4(register struct M779Shot_s *thisP);

void fn_1_11E0(LNODE *list, void (*volatile func)(M725SHOT2 *));

void fn_1_3818(LNODE *list, void (*volatile func)(M725SHOT2 *));

void fn_1_71FC(LNODE *list, void (*volatile func)(M725SHOT2 *));

void fn_1_96E0(LNODE *list, void (*volatile func)(M725SHOT2 *));

void fn_1_9740(LNODE *list, void (*volatile func)(M725SHOT2 *));

void fn_1_97A0(LNODE *list, void (*volatile func)(M725SHOT2 *));

void fn_1_E4FC(LNODE *list, void (*volatile func)(M725SHOT2 *));

void fn_1_1240(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *));

void fn_1_3878(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *));

void fn_1_725C(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *));

void fn_1_9800(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *));

void fn_1_9860(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *));

void fn_1_98C0(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *));

void fn_1_E55C(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *));

void fn_1_2014(M725GAME *thisP);

struct M779Walls_s *fn_1_0(struct M779Walls_s *thisP);

void fn_1_2658(M725STAGE *volatile stage, Vec *volatile pos, f32 volatile rotY);

void fn_1_87C0(M725FX *thisP);

void fn_1_8D50(M725FX *thisP);

void fn_1_932C(M725FX *thisP);

void fn_1_5380(register M779ITEMBOX *thisP);

void fn_1_1F794(s32 bit);

M741SHADOW *fn_1_24224(M741SHADOW *s, s32 camBit, Vec *dir, f32 fovDeg);

void fn_1_24678(M781SHADOW *s, f32 tpLvl);

void fn_1_246E8(M781SHADOW *s, M781INTVEC *src, u16 mask);

M725ICON *fn_1_26BE8(M725ICON *p, s16 del);

M725LIFEBOX *fn_1_26C4C(M725LIFEBOX *thisP, s16 del);

M725ICONVEC *fn_1_27FAC(M725ICONVEC *v, s16 del);

THREADOBJ *fn_1_28144(THREADOBJ *obj, s32 stackSize);

THREADOBJ *fn_1_281C0(THREADOBJ *obj, s16 del);

s32 fn_1_2826C(THREADOBJ *obj, s32 arg);

s32 fn_1_282F0(THREADOBJ *obj, s32 arg);

M745SPRQ *__ct__10M745SpriteFll(M745SPRQ *thisP, s32 dataNum, s32 arg);

M745SPRQ *__ct__10M745SpriteFRC10M745Sprite(M745SPRQ *thisP, M745SPRQ *src);

M745SPRQ *__dt__10M745SpriteFv(M745SPRQ *thisP, s16 del);

f32 fn_1_28CEC(M745SPRQ *thisP);

void fn_1_28E14(M745SPRQ *thisP, f32 u0, f32 u1, f32 v0, f32 v1);

void fn_1_28E4C(M745SPRQ *thisP, u8 r, u8 g, u8 b, u8 a);

void fn_1_28E60(M745SPRQ *thisP, f32 x, f32 y);

void fn_1_28E6C(M745SPRQ *thisP, f32 w, f32 h);

void fn_1_28E78(M745SPRQ *thisP, f32 scale);

void fn_1_28E90(M745SPRQ *thisP, f32 target, f32 sec);

MGTIMER **fn_1_2A658(MGTIMER **t, s32 kind);

MGTIMER **fn_1_2A6F0(MGTIMER **thisP, s16 del);

void fn_1_2A744(MGTIMER **t, s32 maxTime, s32 endTime, s32 recordTime);

void fn_1_2A7FC(MGTIMER **t, s32 xIdx, s32 yIdx);

void fn_1_2A8EC(MGTIMER **t, s32 onType);

void fn_1_2A9A0(MGTIMER **t);

u8 fn_1_2AA38(MGTIMER **t);

/* ---- hand-written declarations ---- */

/* Falling object (size 0x50), list lbl_1_bss_10: node, state delegate, flags, position, fall speed, model at +0x4C. */
typedef struct M779Shot_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M784DELEGATE state;
    /* 0x14 */ u8 active;
    /* 0x15 */ u8 dead;
    /* 0x16 */ u8 type;
    /* 0x17 */ u8 pad17;
    /* 0x18 */ Vec pos;
    /* 0x24 */ f32 f24;
    /* 0x28 */ f32 speed; /* fall speed, reduced every frame */
    /* 0x2C */ f32 f2C;
    /* 0x30 */ f32 f30;
    /* 0x34 */ f32 f34;
    /* 0x38 */ f32 f38;
    /* 0x3C */ u8 pad3C[8];
    /* 0x44 */ f32 shadow; /* shadow scale 0..1 */
    /* 0x48 */ f32 scale;
    /* 0x4C */ M784MODELREC model;
    /* 0x4E */ s16 sound; /* Hu3D model id killed with the shot */
} M779SHOT;

extern s32 lbl_1_bss_0;
extern M784DELEGATE lbl_1_data_0;
extern M784DELEGATE lbl_1_data_C;

void fn_1_2D0(u8 *holder, Vec *pos, u8 type);
void fn_1_3E24(void);
void fn_1_43B4(struct M779Pool_s *thisP);

static inline f32 M779Absf(f32 x)
{
    if (x < 0.0f) {
        return -x;
    }
    return x;
}

void fn_1_2A0(void);
M779SHOT *fn_1_3A0(M779SHOT *thisP, M784MODELREC *volatile src, void *unused, Vec *pos, u8 type);
void fn_1_91C(M779SHOT *thisP);
void fn_1_AE0(M779SHOT *thisP);
typedef struct M779Timer_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ M784MODELREC modelA;
    /* 0x12 */ M784MODELREC modelB;
    /* 0x14 */ s32 frames;
} M779TIMER;

void fn_1_9CEC(M779TIMER *thisP);

asm void fn_1_13890(void);
asm void fn_1_138C4(void);
asm void fn_1_13920(void);

extern s32 lbl_1_bss_1D8;

/* Player of this game (list lbl_1_bss_498): node, position at +8, "gone" flag at +0x6A. */
typedef struct M779Player_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ Vec pos;
    /* 0x14 */ u8 pad14[0x20 - 0x14];
    /* 0x20 */ s32 playerNo; /* passed to fn_1_1FF48 for winners */
    /* 0x24 */ u8 pad24[4];
    /* 0x28 */ s32 team;
    /* 0x2C */ u8 pad2C[0x6A - 0x2C];
    /* 0x6A */ u8 gone;
    /* 0x6B */ u8 pad6B;
    /* 0x6C */ u8 won;
    /* 0x6D */ u8 pad6D[0x78 - 0x6D];
    /* 0x78 */ s32 time; /* frames in the current state */
    /* 0x7C */ s32 delay; /* frames until the next action */
} M779PLAYER;

void fn_1_B9D8(void);
void fn_1_BA60(Vec *out);

void fn_1_7F4(M779SHOT *thisP);

u8 fn_1_CB0(Vec *pos, Vec *out);
u8 fn_1_F78(Vec *from, Vec *out);

u8 fn_1_32E4(Vec *from, Vec *out);

void fn_1_2F1C(M779SHOT *thisP);
void fn_1_3008(M779SHOT *thisP);
void fn_1_9D34(M779TIMER *thisP);

extern M784DELEGATE lbl_1_data_84;

/* Positioned actor (size unknown): position at +8, team at +0x24, rotation at +0x48, yaw at +0x54, model at +0x68. */
typedef struct M779Actor_s {
    /* 0x00 */ u8 pad0[8];
    /* 0x08 */ Vec pos;
    /* 0x14 */ M784DELEGATE state;
    /* 0x20 */ u32 playerNo;
    /* 0x24 */ s32 team; /* character number */
    /* 0x28 */ s32 side; /* player slot counted by the round-end check */
    /* 0x2C */ u8 mainStick; /* reads the main stick, else the sub stick */
    /* 0x2D */ u8 pad2D[3];
    /* 0x30 */ s32 padNo; /* -1 for a COM */
    /* 0x34 */ s32 motNo; /* current motion index (fn_1_C4CC) */
    /* 0x38 */ s32 dif; /* COM difficulty */
    /* 0x3C */ Vec vel; /* knock-back velocity */
    /* 0x48 */ Vec rot;
    /* 0x54 */ f32 yaw; /* degrees */
    /* 0x58 */ f32 targetYaw;
    /* 0x5C */ u8 pad5C[4];
    /* 0x60 */ f32 turn; /* stick magnitude */
    /* 0x64 */ s32 wait;
    /* 0x68 */ M784MODELREC model;
    /* 0x6A */ u8 hidden;
    /* 0x6B */ u8 shown;
    /* 0x6C */ u8 stopped; /* nonzero: drawn with the stopped state */
    /* 0x6D */ u8 pad6D[3];
    /* 0x70 */ s32 aiMode; /* COM mode from lbl_1_data_378 (odd: walk to aiDir) */
    /* 0x74 */ s32 aiTimer;
    /* 0x78 */ s32 idle; /* frames without stick input */
    /* 0x7C */ s32 stun;
    /* 0x80 */ s32 timer;
    /* 0x84 */ Vec aiDir; /* COM target point */
    /* 0x90 */ s32 unk90;
    /* 0x94 */ M784S16VEC motions;
    /* 0xA0 */ struct M779Ctrl_s *ctrl;
} M779ACTOR;

typedef struct M779CtrlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct M779Ctrl_s *(*dtor)(struct M779Ctrl_s *thisP, s16 del);
} M779CTRLVTBL;

/* Controller base object: vtable at +8. */
typedef struct M779Ctrl_s {
    /* 0x00 */ u8 pad0[8];
    /* 0x08 */ M779CTRLVTBL *vtbl;
} M779CTRL;

void fn_1_2C54(M779SHOT *thisP);
void fn_1_C094(M779ACTOR *thisP);

extern char lbl_1_data_40[];
struct M779Pool_s *fn_1_3988(struct M779Pool_s *thisP);
struct M779ItemBox_s *fn_1_4B4C(struct M779ItemBox_s *thisP, M784MODELREC *src, const Vec *pos, s32 idx);
void fn_1_51BC(void);
struct M779Ring_s *fn_1_2354(struct M779Ring_s *thisP);
struct M779Actor_s *fn_1_AF58(struct M779Actor_s *thisP, u32 player, s32 volatile side, s32 mainStick);
void fn_1_B6E0(u8 solo);
void fn_1_1E4C(M725GAME *thisP);

void fn_1_2174(M725GAME *thisP);

/* Stage object (size 0xF80+): light/wind vectors at +0x1C, 18x18 vertex grid at +0x40, grid scale at +0xF70/+0xF78. */
typedef struct M779Stage_s {
    /* 0x00 */ u8 pad0[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 pad0C[8];
    /* 0x14 */ void *vtbl2; /* vtable + 0x10 of the secondary base */
    /* 0x18 */ ANIMDATA *anim;
    /* 0x1C */ Vec a;
    /* 0x28 */ Vec b;
    /* 0x34 */ Vec dir;
    /* 0x40 */ Vec grid[18][18];
    /* 0xF70 */ f32 scaleX;
    /* 0xF74 */ f32 scaleY;
    /* 0xF78 */ f32 scaleZ;
    /* 0xF7C */ u8 ready;
    /* 0xF7D */ u8 padF7D[3];
    /* 0xF80 */ s32 timer;
    /* 0xF84 */ f32 fF84;
    /* 0xF88 */ f32 fF88;
    /* 0xF8C */ f32 fF8C;
    /* 0xF90 */ s32 kind; /* index into the stage data table */
    /* 0xF94 */ f32 fF94;
    /* 0xF98 */ f32 fF98;
} M779STAGE;

void fn_1_AC4C(M779STAGE *thisP, Vec *a, Vec *b);
void fn_1_A598(M779STAGE *thisP);

extern s32 lbl_1_rodata_480[];
M779STAGE *fn_1_9EA4(M779STAGE *thisP, s32 volatile arg);

void fn_1_BD3C(M779ACTOR *thisP);
void fn_1_A1AC(M779STAGE *thisP);

void fn_1_B74(M779SHOT *thisP);

void fn_1_AE00(Vec *out, s32 idx);

/* Character controller (size unknown): motion list at +8, model at +0x24, motion table at +0x94, model record at +0x68. */
typedef struct M779Char_s {
    /* 0x00 */ u8 pad0[8];
    /* 0x08 */ M784S16VEC motions; /* motion ids loaded for the model */
    /* 0x14 */ u8 pad14[0x24 - 0x14];
    /* 0x24 */ s16 model;
    /* 0x26 */ u8 pad26[0x68 - 0x26];
    /* 0x68 */ M784MODELREC rec;
    /* 0x6A */ u8 pad6A[0x94 - 0x6A];
    /* 0x94 */ M784S16VEC charMotions; /* motion ids loaded for the character */
} M779CHAR;

s16 fn_1_5124(M779CHAR *thisP, s32 volatile dataNum);

#endif
