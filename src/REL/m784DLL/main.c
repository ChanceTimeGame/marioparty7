#define M784DLL_IMPL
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
#define STD_DELETE OpDelete
#define STD_NEW OpNew
#include "REL/std_views.h"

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

/* The shell as the C++ class it is: virtual calls through it load the vtable from the `this` register. */
#pragma cplusplus on
class GameShellV {
public:
    virtual ~GameShellV() = 0;
    virtual void setup(OMOBJMAN *objMan) = 0;
    virtual void update() = 0;
    virtual void onExit() = 0;
};
#pragma cplusplus reset

extern GAMESHELLVTBL ShellBaseVtbl;
extern GAMESHELL *ShellInst;
extern u8 ShellExitNormal;
extern u8 ShellNoFade;
extern s32 ShellTimeA;
extern s32 ShellTimeB;
extern s32 ShellTimeC;

extern void *OpNew(u32 size);
struct M784Vec_s;
struct M784PQ_s;
extern struct M784Vec_s *fn_1_1A874(struct M784PQ_s *v, u8 *cmp, struct M784PQ_s *src);
struct M784EvMap_s;
struct M784EvNode_s;
extern void fn_1_16FD0(struct M784EvMap_s *m, struct M784EvNode_s *n);
extern void fn_1_17904(void *pv, u8 *a, u8 *b);
extern void OpDelete(void *ptr);
extern void ThreadBaseNop(void);
extern s32 ThreadYield(void *thread, s32 arg);
extern s32 SecToFrames(s32 sec);
extern f64 SecToFramesF(f64 sec);

extern GAMESHELL *GameShell_ctor(GAMESHELL *thisP);
extern void GameShell_WinnerAdd(s32 player);
extern u8 GameShell_MesDone(void);
extern void GameShell_MesStart(void);
extern void GameShell_MesFinish(void);
extern void GameShell_ShowResult(void);
extern void GameShell_Finish(void);
extern void WipeFadeIn(void);

/* Timer wrapper object (bss_58): fn_1_B798 builds it with a 0x708 frame MgTimer. */
typedef struct M784Timer_s M784TIMER; /* defined after M784DELEGATE */

/* Small vector of ints used to pick a random slot (fn_1_4B94 inserts). */
typedef struct M784IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M784INTVEC;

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

/* One entity record of the game state (bss_10 + 0x20 + i * 0x28). */
typedef struct M784Ent_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ u8 unkC[0x10]; /* Vec at +0xC: position the spot marker follows */
    /* 0x1C */ s32 rowId; /* copied from the row the entity last touched */
    /* 0x20 */ s32 camIdx; /* index into the camera bit table */
    /* 0x24 */ u8 hit;
    /* 0x25 */ u8 unk25[3]; /* unk25[0]: set when the player was picked */
} M784ENT; /* size 0x28 */

/* Game state (bss_10). Only the fields used by the sequencer are named. */
typedef struct M784State_s {
    /* 0x000 */ u8 unk0[0x20];
    /* 0x020 */ M784ENT ent[8]; /* one per player */
    /* 0x160 */ u8 unk160[4];
    /* 0x164 */ s32 landed; /* incremented by fn_1_95AC; the sequence waits for 8 */
    /* 0x168 */ s32 count[4];
    /* 0x178 */ s32 flag[4]; /* 0 = candidate for the random pick */
    /* 0x188 */ s32 lastRow[4]; /* row last touched when a group finished */
    /* 0x198 */ s32 picked; /* number of picks made */
    /* 0x19C */ M784ROW row[4][6]; /* per group, per row; active is cleared on a pick */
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

extern M784STATE *GameStatePtr;
extern M784TIMER *TimerObjPtr;
extern s32 ResultFrames;
extern void SeqLog(s32 a, s32 b, f32 c);
extern f32 SecToFramesF32(f32 sec);
extern u8 Timer_DoneCheck(M784TIMER *timer);
extern s32 RandMod(s32 n);
extern s32 RandNext(void);
void VecInsert(M784INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val);
extern void *GameDataPtr;
extern void RandSeed(u32 seed);
extern s32 ThreadResume(void *thread, s32 arg);
extern void Game_InitA(void *data);
extern void Game_InitB(void *data);
extern void Game_InitC(void *data);
extern void Game_InitD(void *data);
extern void Game_InitE(void *data);
extern void Game_InitF(void *data);
extern void Game_InitG(void *data);
extern void EngineUpdateA(void);
extern void EngineUpdateB(void);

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

#define M784_ENT(st, i) ((M784ENT *)((u8 *)(st) + 0x20 + (i) * 0x28))
#define M784_ROW(st, slot, i) ((M784ROW *)((u8 *)(st) + 0x19C + (slot) * 0xD8 + (i) * 0x24))

/* Base class constructors/destructors (other slices). */
extern int printf(const char *fmt, ...);
extern void *fn_1_1AE5C(struct M784Obj_s *obj, s32 type);
extern void *fn_1_1AF38(void *obj, s16 del);
extern void OpDelete(void *obj); /* operator delete */
extern void *fn_1_1D3F0(struct M784Hook_s *obj);
extern void *fn_1_1D444(struct M784Hook_s *obj, s16 del);
extern void fn_1_1F36C(struct M784ModelRec_s *obj, s16 n);
extern void fn_1_1F3A4(struct M784ModelRec_s *obj, u16 bit);
extern void fn_1_165A0(void *obj);
extern void *fn_1_165BC(void *obj, s16 del);
extern void fn_1_166A8(void *obj, s32 arg);
extern void *fn_1_15720(void *obj);
struct M784Look_s;
struct M784Pose_s;
extern void fn_1_13DA4(struct M784Look_s *look, struct M784Pose_s *pose);
extern s32 __ptmf_test(M784DELEGATE *cb); /* delegate is set */
extern void __ptmf_scall(void);
extern void fn_1_F580(s32 n);
extern void fn_1_F5BC(u16 bit);
extern void fn_1_F600(f32 v);
extern void fn_1_F714(s32 n);
extern void fn_1_F7F4(s32 *vals, s32 n);
extern u8 fn_1_202DC(struct M784ModelRec_s *obj);
extern f32 fn_1_22CE4(f32 lo, f32 hi);
extern void fn_1_2FCC(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
struct M784Emitter_s;
extern void fn_1_2B24(struct M784Emitter_s *emitter, HU3D_PARTICLE_DATA *data, s16 model, s32 n, s32 cfg);

extern u8 lbl_1_data_30[];
extern u8 lbl_1_data_68[];
extern u8 lbl_1_data_EC[];
extern u8 lbl_1_data_110[];
extern u8 lbl_1_data_1B0[];
extern u8 lbl_1_data_1DC[];
extern f32 lbl_1_data_138[3];
extern M784DELEGATE lbl_1_data_0;
extern M784DELEGATE lbl_1_data_C;
extern M784DELEGATE lbl_1_data_18;
extern M784DELEGATE lbl_1_data_24;
extern M784DELEGATE lbl_1_data_88;
extern M784DELEGATE lbl_1_data_94;
extern M784DELEGATE lbl_1_data_A0;
extern M784DELEGATE lbl_1_data_AC;
extern M784DELEGATE lbl_1_data_B8;
extern M784DELEGATE lbl_1_data_C4;
extern M784DELEGATE lbl_1_data_144;
extern s32 lbl_1_rodata_10[];
extern s32 lbl_1_rodata_68[];
extern s32 lbl_1_rodata_140[];
extern s32 lbl_1_rodata_418[];
extern f32 lbl_1_rodata_1C8[];
extern GXColor lbl_1_rodata_470[4];
extern GXColor lbl_1_rodata_480[4];
extern f32 lbl_1_bss_0;
extern f32 lbl_1_bss_4; /* 100: hit distance */
extern f32 lbl_1_bss_8; /* 48 */
extern f32 lbl_1_bss_C; /* 80 */
extern f32 lbl_1_bss_20;
extern f32 lbl_1_bss_24;
extern void *lbl_1_bss_2C; /* view singleton */
extern f32 lbl_1_bss_30;
extern f32 lbl_1_bss_34;

typedef struct M784ModelRec_s {
    /* 0x00 */ s16 model;
} M784MODELREC;

/* Hu3D model id of a model record. */
static inline s16 M784Mdl_Id(M784MODELREC *rec) { return (s16)(s32)rec->model; }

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

extern M784MODELSET *lbl_1_bss_28;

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

static inline M784STATE *StateGet1(void)
{
    return GameStatePtr;
}

/* The typed getter casts the untyped instance pointer: one more copy than StateGet1. */
static inline void *StateRaw(void)
{
    return GameStatePtr;
}

static inline M784STATE *StateGetCast(void)
{
    return (M784STATE *)StateRaw();
}

static inline M784MODELSET *ModelSetGet1(void)
{
    return lbl_1_bss_28;
}

/* Loads a sprite file from the minigame data. */
ANIMDATA *fn_1_0(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    return anim;
}

M784MARK *fn_1_44(M784MARK *thisP, s32 slot, s32 row)
{
    s32 i;

    {
        /* base class part */
        M784MARK *base = thisP;

        fn_1_1AE5C((struct M784Obj_s *)base, 9);
        fn_1_1D3F0((struct M784Hook_s *)base->sub10);
        base->vtbl = lbl_1_data_68;
        base->vtbl14 = lbl_1_data_68 + 0x10;
    }
    fn_1_165A0(&thisP->vtbl18);
    thisP->vtbl = lbl_1_data_30;
    thisP->vtbl14 = lbl_1_data_30 + 0x10;
    thisP->vtbl18 = lbl_1_data_30 + 0x20;
    thisP->slot = slot;
    thisP->row = row;
    thisP->scale = 0.0f;
    thisP->unk68 = 0;
    fn_1_166A8(&thisP->vtbl18, 0);
    thisP->mode = 3;
    thisP->texIdx = 0;
    for (i = 0; i < 6; i++) {
        thisP->anim[i] = fn_1_0(lbl_1_rodata_68[i]);
    }
    thisP->animA = fn_1_0(lbl_1_rodata_68[6]);
    thisP->animB = fn_1_0(lbl_1_rodata_68[7]);
    thisP->pos.x = 0.0f;
    thisP->pos.y = 0.0f;
    thisP->pos.z = 0.0f;
    fn_1_1F3A4((M784MODELREC *)thisP->sub10, (u16)lbl_1_rodata_10[thisP->row]);
    fn_1_1F36C((M784MODELREC *)thisP->sub10, 6);
    M784_SET_CB(thisP->cb, lbl_1_data_0);
    if (thisP->slot <= 3) {
        thisP->offset.x = 50.0f;
        thisP->offset.y = 100.0f;
        thisP->offset.z = 0.0f;
    } else {
        thisP->offset.x = -50.0f;
        thisP->offset.y = 100.0f;
        thisP->offset.z = 0.0f;
    }
    return thisP;
}

M784MARK *fn_1_2E8(M784MARK *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_30;
        thisP->vtbl14 = lbl_1_data_30 + 0x10;
        thisP->vtbl18 = lbl_1_data_30 + 0x20;
        fn_1_165BC(&thisP->vtbl18, 0);
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_68;
            thisP->vtbl14 = lbl_1_data_68 + 0x10;
            fn_1_1D444((struct M784Hook_s *)thisP->sub10, 0);
            fn_1_1AF38(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Runs the delegate stored at +0x6C if one is set (shared tick of the state-machine classes). */
void fn_1_3A8(register M784MARK *thisP)
{
    if (__ptmf_test(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x6C
            bl __ptmf_scall
            nop
        }
    }
}

/* Message handler: selects the state delegate from the message type. */
void fn_1_3F0(M784MARK *thisP, M784MSG *msg)
{
    switch (msg->type) {
    case 3:
        M784_SET_CB(thisP->cb, lbl_1_data_C);
        break;
    case 4:
        M784_SET_CB(thisP->cb, lbl_1_data_18);
        break;
    case 6:
        M784_SET_CB(thisP->cb, lbl_1_data_24);
        break;
    case 5:
        break;
    }
}

void fn_1_5A8(M784MARK *thisP);
void fn_1_60C(M784MARK *thisP);
u8 fn_1_670(M784MARK *thisP);

/* Active state: follow the entity, fade in while it is near a row, otherwise fade out. */
void fn_1_4D8(M784MARK *thisP)
{
    M784STATE *st;
    M784STATE *st0;
    M784STATE *st1;
    M784ENT *ent;

    st0 = GameStatePtr;
    st1 = st0;
    st = st1;
    ent = M784_ENT(st, thisP->slot);

    thisP->pos.x = ent->pos.x;
    thisP->pos.y = ent->pos.y;
    thisP->pos.z = ent->pos.z;
    PSVECAdd(&thisP->pos, &thisP->offset, &thisP->pos);
    if ((ent->hit = fn_1_670(thisP)) != 0) {
        fn_1_5A8(thisP);
    } else {
        fn_1_60C(thisP);
    }
}

/* Fade-out state. */
void fn_1_580(M784MARK *thisP)
{
    fn_1_60C(thisP);
}

void fn_1_5A8(M784MARK *thisP)
{
    if (thisP->scale >= 0.8f) {
        thisP->scale = 1.0f;
    } else if (thisP->scale < 1.0f) {
        thisP->scale += 0.1f;
    }
}

void fn_1_60C(M784MARK *thisP)
{
    if (thisP->scale <= 0.2f) {
        thisP->scale = 0.0f;
    } else if (thisP->scale > 0.0f) {
        thisP->scale -= 0.2f;
    }
}

/* Returns 1 when the entity is within lbl_1_bss_4 of a row of this marker's player. */
u8 fn_1_670(M784MARK *thisP)
{
    M784STATE *st0 = GameStatePtr;
    M784STATE *st1 = st0;
    M784STATE *st = st1;
    M784ENT *ent = M784_ENT(st, thisP->slot);
    s32 i;

    for (i = 0; i < 6; i++) {
        M784ROW *row = M784_ROW(st, thisP->row, i);
        f32 dist = PSVECSquareDistance(&ent->pos, &row->pos);

        if (lbl_1_bss_4 >= sqrt(dist)) {
            thisP->texIdx = row->rowId;
            ent->rowId = row->id;
            if (row->active == 0) {
                thisP->scale = 0.0f;
                return 0;
            }
            return 1;
        }
    }
    return 0;
}

/* Four corners of a drawn quad, in GX_QUADS order. */
typedef struct M784Quad_s {
    /* 0x00 */ Vec v0;
    /* 0x0C */ Vec v1;
    /* 0x18 */ Vec v2;
    /* 0x24 */ Vec v3;
} M784QUAD;

static inline f32 M784Mark_Height(void) { return 200.0f; }
static inline f32 M784Mark_TallOfs(void) { return 15.000001f; }

/* Draw: a ground-aligned quad with the row texture plus a screen-facing quad. cam is the camera matrix. */
void fn_1_8AC(M784MARK *thisP, Mtx cam)
{
    M784QUAD quad = { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };

    quad.v0.x = -lbl_1_bss_C * thisP->scale;
    quad.v0.z = lbl_1_bss_C * thisP->scale;
    quad.v1.x = lbl_1_bss_C * thisP->scale;
    quad.v1.z = lbl_1_bss_C * thisP->scale;
    quad.v2.x = lbl_1_bss_C * thisP->scale;
    quad.v2.z = -lbl_1_bss_C * thisP->scale;
    quad.v3.x = -lbl_1_bss_C * thisP->scale;
    quad.v3.z = -lbl_1_bss_C * thisP->scale;
    {
        M784QUAD tall = { { 0.0f, -5.0f, 0.0f }, { 0.0f, -5.0f, 0.0f }, { 0.0f, -5.0f, 0.0f }, { 0.0f, -5.0f, 0.0f } };
        Mtx m1;
        Mtx m2;

        tall.v0.x = -lbl_1_bss_8 * thisP->scale;
        tall.v0.z = lbl_1_bss_8 * thisP->scale + M784Mark_TallOfs();
        tall.v1.x = lbl_1_bss_8 * thisP->scale;
        tall.v1.z = lbl_1_bss_8 * thisP->scale + M784Mark_TallOfs();
        tall.v2.x = lbl_1_bss_8 * thisP->scale;
        tall.v2.z = -lbl_1_bss_8 * thisP->scale + M784Mark_TallOfs();
        tall.v3.x = -lbl_1_bss_8 * thisP->scale;
        tall.v3.z = -lbl_1_bss_8 * thisP->scale + M784Mark_TallOfs();
        PSMTXTrans(m1, thisP->pos.x, thisP->pos.y + M784Mark_Height(), thisP->pos.z);
        PSMTXRotRad(m2, 'x', 3.6651914f);
        PSMTXConcat(m1, m2, m2);
        PSMTXConcat(cam, m2, m2);
        GXLoadPosMtxImm(m2, 0);
        GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
        HuSprTexLoad(thisP->anim[thisP->texIdx], 0, 0, 0, 0, 1);
        HuSprTexLoad(thisP->animA, 0, 1, 0, 0, 1);
        HuSprTexLoad(thisP->animB, 0, 2, 0, 0, 1);
        GXSetCullMode(GX_CULL_NONE);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
        GXSetZCompLoc(GX_TRUE);
        GXSetAlphaUpdate(GX_TRUE);
        GXSetColorUpdate(GX_TRUE);
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
        {
            GXColor color = { 0xFF, 0xFF, 0xFF, 0xFF };

            GXSetTevColor(GX_TEVREG0, color);
            GXSetNumTevStages(1);
            if (thisP->slot <= 3) {
                GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP1, GX_COLOR0A0);
            } else {
                GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP2, GX_COLOR0A0);
            }
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO);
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
            GXPosition3f32(quad.v0.x, quad.v0.y, quad.v0.z);
            GXTexCoord2f32(0.0f, 0.0f);
            GXPosition3f32(quad.v1.x, quad.v1.y, quad.v1.z);
            GXTexCoord2f32(1.0f, 0.0f);
            GXPosition3f32(quad.v2.x, quad.v2.y, quad.v2.z);
            GXTexCoord2f32(1.0f, 1.0f);
            GXPosition3f32(quad.v3.x, quad.v3.y, quad.v3.z);
            GXTexCoord2f32(0.0f, 1.0f);
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
            GXBegin(GX_QUADS, GX_VTXFMT0, 4);
            GXPosition3f32(tall.v0.x, tall.v0.y, tall.v0.z);
            GXTexCoord2f32(0.0f, 0.0f);
            GXPosition3f32(tall.v1.x, tall.v1.y, tall.v1.z);
            GXTexCoord2f32(1.0f, 0.0f);
            GXPosition3f32(tall.v2.x, tall.v2.y, tall.v2.z);
            GXTexCoord2f32(1.0f, 1.0f);
            GXPosition3f32(tall.v3.x, tall.v3.y, tall.v3.z);
            GXTexCoord2f32(0.0f, 1.0f);
        }
    }
}

/* Base of the marker class: only the vtable pointers and the sub object are torn down. */
M784MARK *fn_1_1210(M784MARK *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_68;
        thisP->vtbl14 = lbl_1_data_68 + 0x10;
        fn_1_1D444((struct M784Hook_s *)thisP->sub10, 0);
        fn_1_1AF38(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Static initializer: gap and size constants shared by the marker draw. */
void fn_1_1294(void)
{
    lbl_1_bss_0 = 0.27240694f;
    lbl_1_bss_4 = 100.0f;
    lbl_1_bss_8 = 48.0f;
    lbl_1_bss_C = 80.0f;
}

/* Adjustor thunks: secondary-base entry points that rewind this and tail call the primary. */
asm void fn_1_12F8(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_1210
}

asm void fn_1_1300(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_8AC
}

asm void fn_1_1308(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_2E8
}

asm void fn_1_1310(void)
{
    nofralloc
    subi r3, r3, 0x18
    b fn_1_3F0
}

asm void fn_1_1318(void)
{
    nofralloc
    subi r3, r3, 0x18
    b fn_1_2E8
}


/* Loads a sprite file and locks it in memory. */
ANIMDATA *fn_1_1320(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    HuSprAnimLock(anim);
    return anim;
}

/* Static initializer for the view constants (0.27240694 rad = 15.6 degrees, 100). */
void fn_1_1F54(void)
{
    lbl_1_bss_20 = 0.27240694f;
    lbl_1_bss_24 = 100.0f;
}

void fn_1_2654(void)
{
    lbl_1_bss_30 = 0.27240694f;
    lbl_1_bss_34 = 100.0f;
}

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

static inline M784MODELREC *M784ModelSet_Rec(M784MODELSET *ms, s32 i) { return ms->rec[i]; }

M784VIEW *fn_1_136C(M784VIEW *thisP)
{
    M784MODELSET *ms;
    M784MODELSET *ms0;
    M784MODELSET *tmp;
    s32 i;

    fn_1_1AE5C((struct M784Obj_s *)thisP, 7);
    fn_1_165A0(&thisP->vtbl10);
    {
        u8 *sub = (u8 *)thisP + 0x14;

        if (sub != 0) {
            sub -= 0x14;
        }
        lbl_1_bss_2C = sub;
    }
    thisP->vtbl = lbl_1_data_EC;
    thisP->vtbl10 = lbl_1_data_EC + 0x10;
    fn_1_15720(thisP->sub1B4);
    thisP->timer = 0;
    thisP->movieActive = 0;
    fn_1_166A8(&thisP->vtbl10, 0);
    ms0 = lbl_1_bss_28;
    tmp = ms0;
    ms = tmp;
    fn_1_166A8(&thisP->vtbl10, 0);
    Hu3DCameraCreate(0xF);
    Hu3DBGColorSet(0, 0, 0);
    {
        s32 vp[16] = { 0, 0, 640, 640, -80, 640, 640, 0, 80, 640, 640, 0, 240, 640, 640, 0 };
        s32 sc[16] = { -240, 1, 640, 158, -80, 161, 640, 158, 80, 321, 640, 158, 240, 481, 640, 158 };
        s32 xs[8] = { 0, 168, 320, 472, 0, 0, 0, 0 };
        s32 ys[8] = { 168, 152, 152, 168, 0, 0, 0, 0 };
        thisP->vals[0] = 0x280;
        thisP->vals[1] = 0x280;
        thisP->vals[2] = 0x280;
        fn_1_F580(1);
        fn_1_F714(2);
        fn_1_F7F4(thisP->vals, 3);
        fn_1_F600(0.8333333f);
        for (i = 0; i < 4; i++) {
            void *rec; /* as the set hands it out; the id getter belongs to its base type */

            fn_1_F5BC((u16)lbl_1_rodata_140[i]);
            rec = M784ModelSet_Rec(ms, i);
            Hu3DCameraMotionOn(M784Mdl_Id((M784MODELREC *)rec), (u16)lbl_1_rodata_140[i]);
            Hu3DModelAttrSet(M784Mdl_Id((M784MODELREC *)rec), M784_MODEL_ATTR_CAMMOT);
            Hu3DCameraPerspectiveSet(lbl_1_rodata_140[i], 45.0f, 1.0f, 6000.0f, 1.2f);
        }
        M784_SET_CB(thisP->cb, lbl_1_data_88);
        fn_1_13DA4((struct M784Look_s *)thisP->sub1B4, (struct M784Pose_s *)lbl_1_rodata_1C8);
    }
    return thisP;
}

M784VIEW *fn_1_173C(M784VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_EC;
        thisP->vtbl10 = lbl_1_data_EC + 0x10;
        if ((u8 *)thisP + 0x14 != 0) {
            lbl_1_bss_2C = NULL;
        }
        fn_1_165BC(&thisP->vtbl10, 0);
        fn_1_1AF38(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Runs the delegate stored at +0x200 if one is set. */
void fn_1_17D8(register M784VIEW *thisP)
{
    if (__ptmf_test(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x200
            bl __ptmf_scall
            nop
        }
    }
}

void fn_1_1290(void)
{
}

void fn_1_1820(void)
{
}

/* Sets the state delegate (lbl_1_data_94 is the no-op state). */
void fn_1_1824(M784VIEW *thisP)
{
    M784_SET_CB(thisP->cb, lbl_1_data_94);
}

/* Slide-out state: after the timer runs out, speed the camera motions back up and start the movie check. */
void fn_1_1868(M784VIEW *thisP)
{
    M784MODELSET *ms;
    void *rec; /* the record as the set hands it out; the id getter belongs to its base type */
    u8 fire;
    s32 i;
    M784MODELSET *ms0 = lbl_1_bss_28;
    M784MODELSET *ms1 = ms0;

    ms = ms1;
    fire = 0;
    if (thisP->timer > 0) {
        if (--thisP->timer == 0) {
            fire = 1;
        }
    }
    if (fire) {
        for (i = 0; i < 4; i++) {
            rec = M784ModelSet_Rec(ms, i);
            Hu3DMotionSpeedSet(M784Mdl_Id((M784MODELREC *)rec), 2.0f);
            Hu3DModelAttrReset(M784Mdl_Id((M784MODELREC *)rec), M784_MODEL_ATTR_CAMMOT);
        }
        M784_SET_CB(thisP->cb, lbl_1_data_A0);
    }
}

u8 fn_1_1B70(M784VIEW *thisP);
void fn_1_1AF8(M784VIEW *thisP);

/* Slide state: finish the movie when it is done and keep sliding the viewports. */
void fn_1_1970(M784VIEW *thisP)
{
    if (thisP->movieActive) {
        fn_1_1AF8(thisP);
    }
    if (fn_1_1B70(thisP)) {
        M784_SET_CB(thisP->cb, lbl_1_data_AC);
    }
}

void fn_1_19F8(void)
{
}

/* Message handler: 0 starts the 2 second countdown, 3 stops. */
void fn_1_19FC(M784VIEW *thisP, M784MSG *msg)
{
    switch (msg->type) {
    case 0: {
        s32 frames = (s32)SecToFramesF32(2.0f);
        thisP->timer = frames;
        thisP->movieActive = 1;
        M784_SET_CB(thisP->cb, lbl_1_data_B8);
        break;
    }
    case 3: {
        M784_SET_CB(thisP->cb, lbl_1_data_C4);
        break;
    }
    case 4:
        break;
    }
}

/* Stops the movie flag once the first model record reports it has finished. */
void fn_1_1AF8(M784VIEW *thisP)
{
    M784MODELSET *ms;
    M784MODELREC *recAlias;
    M784MODELSET *ms0;
    M784MODELSET *ms1;
    M784MODELREC *rec;

    ms0 = lbl_1_bss_28;
    ms1 = ms0;
    ms = ms1;
    rec = ms->rec[0];
    recAlias = rec;
    if (fn_1_202DC((M784MODELREC *)recAlias)) {
        /* "Motion finished" (Shift-JIS) */
        printf("\x83\x82\x81\x5B\x83\x56\x83\x87\x83\x93\x82\xAA\x8F\x49\x97\xB9\x82\xB5\x82\xDC\x82\xB5\x82\xBD\n");
        thisP->movieActive = 0;
    }
}

/* Slides the 4 split-screen widths toward their targets and refreshes the camera aspect ratios. */
u8 fn_1_1B70(M784VIEW *thisP)
{
    /* target[3] reads edge[0] (0.0f, bits 0): the loop below runs 4 times over 3 targets. */
    s32 target[3] = { 0xA7, 0x13F, 0x1D8 };
    f32 edge[5] = { 0.0f, 0.0f, 0.0f, 0.0f, 640.0f };
    s32 done;
    s32 i;
    s32 j;

    edge[1] = thisP->vals[0];
    edge[2] = thisP->vals[1];
    edge[3] = thisP->vals[2];
    {
    f32 unit[4] = { 16.0f, 0.0f, 0.0f, 16.0f };

    done = 0;
    for (i = 0; i < 4; i++) {
        if (thisP->vals[i] >= target[i] + (3 - i) * 3) {
            thisP->vals[i] -= (3 - i) * 3;
        } else {
            thisP->vals[i] = target[i];
            done++;
        }
    }
    fn_1_F7F4(thisP->vals, 3);
    for (j = 0; j < 4; j++) {
        f32 w = 640.0f * ((edge[j + 1] - edge[j]) / 152.0f);
        f32 h = 4.0f * (480.0f * ((edge[j + 1] - edge[j]) / 152.0f));

        switch (j) {
        case 1:
        case 2:
            Hu3DCamera[j].aspect = (w / h) / 1.2f;
            break;
        case 3:
            Hu3DCamera[j].aspect = w / h;
            break;
        }
    }
    if (done < 7) {
        return 0;
    }
    Hu3DCamera[0].aspect = (640.0f * ((edge[1] - edge[0]) / 152.0f)) / (4.0f * (480.0f * ((edge[1] - edge[0]) / 152.0f)));
    return 1;
    }
}

/* Release of the view base: clears the singleton. */
M784VIEW *fn_1_1EE4(M784VIEW *thisP, s16 del)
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
f32 SecToFramesF32(f32 sec)
{
    return 60.0f * sec;
}
#pragma dont_inline reset

asm void fn_1_1F88(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_19FC
}

asm void fn_1_1F90(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_173C
}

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

M784TRAIL *fn_1_1F98(M784TRAIL *thisP)
{
    M784STATE *st;
    M784STATE *st0;
    M784STATE *st1;
    s32 i;
    s32 j;
    M784ROW *row;

    {
        M784TRAIL *base = thisP;

        fn_1_1AE5C((struct M784Obj_s *)base, 9);
        fn_1_1D3F0((struct M784Hook_s *)base->sub10);
        base->vtbl = lbl_1_data_68;
        base->vtbl14 = lbl_1_data_68 + 0x10;
    }
    thisP->vtbl = lbl_1_data_110;
    thisP->vtbl14 = lbl_1_data_110 + 0x10;
    thisP->size = 16.0f;
    fn_1_1F36C((M784MODELREC *)thisP->sub10, 4);
    st0 = GameStatePtr;
    st1 = st0;
    st = st1;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 6; j++) {
            row = M784_ROW(st, i, j);
            thisP->pos[i][j].x = row->pos.x;
            ((f32 *)&thisP->pos[i][j])[1] = row->pos.y;
            ((f32 *)&thisP->pos[i][j])[2] = row->pos.z;
        }
    }
    return thisP;
}

M784TRAIL *fn_1_20D8(M784TRAIL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_110;
        thisP->vtbl14 = lbl_1_data_110 + 0x10;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_68;
            thisP->vtbl14 = lbl_1_data_68 + 0x10;
            fn_1_1D444((struct M784Hook_s *)thisP->sub10, 0);
            fn_1_1AF38(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_217C(void)
{
}

static inline f32 M784Trail_Height(void) { return 150.0f; }

/* Draw: a flat green quad of half-size this->size at every stored row position. */
void fn_1_2180(M784TRAIL *thisP, Mtx cam)
{
    Mtx m1;
    Mtx m2;
    s32 i;
    s32 j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 6; j++) {
            PSMTXTrans(m1, thisP->pos[i][j].x, thisP->pos[i][j].y + M784Trail_Height(), thisP->pos[i][j].z);
            PSMTXRotRad(m2, 'x', 0.0f);
            PSMTXConcat(m1, m2, m2);
            PSMTXConcat(cam, m2, m2);
            GXLoadPosMtxImm(m2, 0);
            GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
            GXSetCullMode(GX_CULL_NONE);
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
            GXSetZCompLoc(GX_TRUE);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetColorUpdate(GX_TRUE);
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
            {
                GXColor color = { 0x00, 0xFF, 0x00, 0xFF };

                GXSetTevColor(GX_TEVREG0, color);
                GXSetNumTevStages(1);
                GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
                GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
                GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
                GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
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
                GXPosition3f32(-thisP->size, 0.0f, thisP->size);
                GXTexCoord2f32(0.0f, 0.0f);
                GXPosition3f32(thisP->size, 0.0f, thisP->size);
                GXTexCoord2f32(1.0f, 0.0f);
                GXPosition3f32(thisP->size, 0.0f, -thisP->size);
                GXTexCoord2f32(1.0f, 1.0f);
                GXPosition3f32(-thisP->size, 0.0f, -thisP->size);
                GXTexCoord2f32(0.0f, 1.0f);
            }
        }
    }
}


asm void fn_1_2688(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_2180
}

asm void fn_1_2690(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_20D8
}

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

M784PARTICLE *fn_1_2698(M784PARTICLE *thisP, ANIMDATA *anim, Vec *pos, s32 maxCnt)
{
    s32 id;

    fn_1_1AE5C((struct M784Obj_s *)thisP, 9);
    thisP->vtbl = lbl_1_data_1DC;
    thisP->unk34 = 0;
    id = Hu3DParticleCreate(anim, (s16)maxCnt);
    thisP->particle = M784_PARTICLE(id);
    thisP->particle->work = thisP;
    Hu3DParticleBlendModeSet(id, 1);
    Hu3DModelLayerSet(id, 4);
    Hu3DModelCameraSet(id, 1);
    Hu3DModelPosSet(id, pos->x, pos->y, pos->z);
    thisP->model = (s16)id;
    thisP->pos.x = pos->x;
    thisP->pos.y = pos->y;
    thisP->pos.z = pos->z;
    thisP->unk38 = 0.0f;
    thisP->unk3C = 0;
    return thisP;
}

M784PARTICLE *fn_1_27AC(M784PARTICLE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_1DC;
        thisP->particle->work = NULL;
        Hu3DModelKill(thisP->model);
        fn_1_1AF38(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_2824(void)
{
}

void fn_1_2828(void)
{
}

M784EMITTER *fn_1_282C(M784EMITTER *thisP, ANIMDATA *anim, Vec *pos, s32 maxCnt, s32 layer, s32 cfg, s32 group,
                       s32 index, s32 flag)
{
    s32 id;
    HU3D_PARTICLE_DATA *data;
    HU3D_PARTICLE_DATA *end;
    s32 n;
    {
        Vec posCopy = *pos;
        M784PARTICLE *base = &thisP->p;
        s32 baseId;

        fn_1_1AE5C((struct M784Obj_s *)base, 9);
        base->vtbl = lbl_1_data_1DC;
        base->unk34 = 0;
        baseId = Hu3DParticleCreate(anim, (s16)maxCnt);
        base->particle = M784_PARTICLE(baseId);
        base->particle->work = base;
        Hu3DParticleBlendModeSet(baseId, 1);
        Hu3DModelLayerSet(baseId, 4);
        Hu3DModelCameraSet(baseId, 1);
        Hu3DModelPosSet(baseId, posCopy.x, posCopy.y, posCopy.z);
        base->model = (s16)baseId;
        base->pos.x = posCopy.x;
        base->pos.y = posCopy.y;
        base->pos.z = posCopy.z;
        base->unk38 = 0.0f;
        base->unk3C = 0;
    }
    fn_1_165A0(&thisP->vtbl74);
    thisP->p.vtbl = lbl_1_data_1B0;
    thisP->vtbl74 = lbl_1_data_1B0 + 0x18;
    thisP->unk84 = 0;
    thisP->cfg = cfg;
    fn_1_166A8(&thisP->vtbl74, 0);
    id = (s16)thisP->p.model;
    thisP->p.particle = M784_PARTICLE(id);
    thisP->p.particle->work = thisP;
    Hu3DParticleHookSet(id, fn_1_2FCC);
    Hu3DParticleBlendModeSet(id, 1);
    Hu3DModelAttrSet(id, 1);
    Hu3DModelLayerSet(id, (s16)layer);
    Hu3DModelPosSet(id, pos->x, pos->y, pos->z);
    thisP->p.pos.x = pos->x;
    thisP->p.pos.y = pos->y;
    thisP->p.pos.z = pos->z;
    thisP->index = index;
    thisP->group = group;
    thisP->flag = flag;
    Hu3DModelCameraSet(id, (u16)lbl_1_rodata_418[group]);
    data = thisP->p.particle->data;
    end = thisP->p.particle->data + thisP->p.particle->maxCnt;
    for (n = 0; data != end; data++, n++) {
        fn_1_2B24(thisP, data, (s16)id, n, thisP->cfg);
    }
    thisP->p.vel.x = 0.0f;
    thisP->p.vel.y = 0.0f;
    thisP->p.vel.z = 0.0f;
    M784_SET_CB(thisP->cb, lbl_1_data_144);
    return thisP;
}

/* Respawns one particle at the row of this emitter: velocity and colour depend on the player group. */
void fn_1_2B24(M784EMITTER *em, HU3D_PARTICLE_DATA *data, s16 model, s32 n, s32 cfg)
{
    GXColor *col;
    GXColor *col2;
    M784ROW *row;
    M784STATE *st;
    M784STATE *st0 = GameStatePtr;
    M784STATE *st1 = st0;

    st = st1;
    row = M784_ROW(st, em->group, em->index);
    Hu3DModelAttrReset(model, 1);
    data->time = 0;
    data->parManId = 0;
    data->accel.x = row->active / 4.0f;
    if (em->cfg == 0) {
        f64 vx;
        f64 vy;
        f64 vz;

        vz = fn_1_22CE4(-0.2f, 0.2f);
        vy = fn_1_22CE4(0.5f, 1.0f);
        vx = data->accel.x * fn_1_22CE4(-1.5f, -2.0f);

        data->vel.x = vx;
        data->vel.y = vy;
        data->vel.z = vz;
    } else {
        f64 vx;
        f64 vy;
        f64 vz;

        vz = fn_1_22CE4(-0.2f, 0.2f);
        vy = fn_1_22CE4(0.5f, 1.0f);
        vx = data->accel.x * fn_1_22CE4(1.5f, 2.0f);

        data->vel.x = vx;
        data->vel.y = vy;
        data->vel.z = vz;
    }
    {
        f64 px;
        f64 py;
        f64 pz;

        pz = fn_1_22CE4(-10.0f, 10.0f);
        py = fn_1_22CE4(-10.0f, 10.0f);
        px = fn_1_22CE4(-10.0f, 10.0f);

        data->pos.x = px;
        data->pos.y = py;
        data->pos.z = pz;
    }
    if (em->flag == 0) {
        data->scale = lbl_1_data_138[RandNext() % 3];
        col = &lbl_1_rodata_470[RandNext() % 4];
        data->color.r = col->r;
        data->color.g = col->g;
        data->color.b = col->b;
        data->color.a = col->a;
    } else {
        data->scale = 30.000002f;
        col2 = &lbl_1_rodata_480[RandNext() % 4];
        data->color.r = col2->r;
        data->color.g = col2->g;
        data->color.b = col2->b;
        data->color.a = col2->a;
    }
}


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

extern f32 fn_1_22CAC(f32 range);
struct M784Ring_s;
extern void fn_1_363C(M784EMITTER *thisP, M784MSG *msg);
extern void fn_1_3C70(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
extern void fn_1_42D0(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
extern void fn_1_411C(struct M784Ring_s *thisP, HU3D_PARTICLE_DATA *data, s32 n);

extern u8 lbl_1_data_180[];
extern u8 lbl_1_data_198[];
extern M784DELEGATE lbl_1_data_150;
extern M784DELEGATE lbl_1_data_15C;
extern M784DELEGATE lbl_1_data_168;
extern M784DELEGATE lbl_1_data_174;
extern GXColor lbl_1_rodata_4EC[4];
extern u8 lbl_1_rodata_514[4];
extern f32 lbl_1_bss_38;
extern f32 lbl_1_bss_3C;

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

M784EMITTER *fn_1_2EDC(M784EMITTER *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->p.vtbl = lbl_1_data_1B0;
        thisP->vtbl74 = lbl_1_data_1B0 + 0x18;
        fn_1_165BC(&thisP->vtbl74, 0);
        if (thisP != 0) {
            thisP->p.vtbl = lbl_1_data_1DC;
            thisP->p.particle->work = NULL;
            Hu3DModelKill(thisP->p.model);
            fn_1_1AF38(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Emitter tick: runs the state delegate at +0x78. */
void fn_1_2F84(register M784EMITTER *thisP)
{
    if (__ptmf_test(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x78
            bl __ptmf_scall
            nop
        }
    }
}

/* Particle hook: forwards to the owning object's vtable +0x14 (shared by the particle classes). */
#pragma cplusplus on
class M784ParticleV {
public:
    void *link[2];
    virtual ~M784ParticleV() = 0;
    virtual void unk0C() = 0;
    virtual void respawn(HU3D_PARTICLE_DATA *data) = 0;
    virtual void updateParticles(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx) = 0;
};
#pragma cplusplus reset

#pragma auto_inline off
#pragma cplusplus on
extern "C" void fn_1_2FCC(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M784ParticleV *obj = (M784ParticleV *)particle->work;

    obj->updateParticles(model, particle, mtx);
}
#pragma cplusplus off
#pragma auto_inline reset

/* Emitter per-frame hook: moves every particle, respawns the ones that fell to the ground. */
void fn_1_3028(M784EMITTER *thisP, HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    GXColor cols[4] = { { 0x22, 0x22, 0xFF, 0x24 }, { 0x44, 0x44, 0xFF, 0x24 }, { 0x66, 0x66, 0xFF, 0x24 },
                        { 0x88, 0x88, 0xFF, 0x24 } };
    HU3D_PARTICLE_DATA *data;
    GXColor *col;
    GXColor *col2;
    M784ROW *row;
    M784STATE *st;
    HU3D_PARTICLE_DATA *end;
    M784STATE *st0 = GameStatePtr;
    M784STATE *st1 = st0;

    st = st1;
    row = M784_ROW(st, thisP->group, thisP->index);
    data = particle->data;
    end = particle->data + particle->maxCnt;
    for (; data != end; data++) {
        data->pos.x += 2.0f * data->vel.x;
        data->pos.y += 10.0f * data->vel.y;
        data->pos.z += 2.0f * data->vel.z;
        data->accel.x = row->active / 4.0f;
        data->vel.y -= 0.1f;
        if (data->color.a > 1) {
            data->color.a--;
        }
        if (data->accel.x == 0.0f) {
            Hu3DModelAttrSet((s16)(s32)thisP->p.model, 1);
        }
        if (thisP->flag == 0) {
            data->scale += 6.0f;
        } else {
            data->scale += 4.0f;
        }
        if (data->pos.y <= 0.0f) {
            if (thisP->cfg == 0) {
                f64 vx;
                f64 vy;
                f64 vz;

                vz = fn_1_22CE4(-0.2f, 0.2f);
                vy = fn_1_22CE4(0.5f, 1.0f);
                vx = data->accel.x * fn_1_22CE4(-1.5f, -2.0f);

                data->vel.x = vx;
                data->vel.y = vy;
                data->vel.z = vz;
            } else {
                f64 vx;
                f64 vy;
                f64 vz;

                vz = fn_1_22CE4(-0.2f, 0.2f);
                vy = fn_1_22CE4(0.5f, 1.0f);
                vx = data->accel.x * fn_1_22CE4(1.5f, 2.0f);

                data->vel.x = vx;
                data->vel.y = vy;
                data->vel.z = vz;
            }
            {
                f64 px;
                f64 py;
                f64 pz;

                pz = fn_1_22CE4(-10.0f, 10.0f);
                py = fn_1_22CE4(-10.0f, 10.0f);
                px = fn_1_22CE4(-10.0f, 10.0f);

                data->pos.x = px;
                data->pos.y = py;
                data->pos.z = pz;
            }
            if (thisP->flag == 0) {
                data->scale = lbl_1_data_138[RandNext() % 3];
                col = &lbl_1_rodata_470[RandNext() % 4];
                data->color = *col;
            } else {
                data->scale = 30.000002f;
                col2 = &cols[RandNext() % 4];
                data->color = *col2;
            }
        }
    }
    DCStoreRangeNoSync(particle->data, particle->maxCnt * 0x48);
}

/* Emitter state: counts down, then re-enables the model and goes idle. */
void fn_1_358C(M784EMITTER *thisP)
{
    u8 done = 0;

    if (thisP->unk84 > 0) {
        if (--thisP->unk84 == 0) {
            done = 1;
        }
    }
    if (done) {
        Hu3DModelAttrReset((s16)(s32)thisP->p.model, 1);
        M784_SET_CB(thisP->cb, lbl_1_data_150);
    }
}

void fn_1_3638(void)
{
}

/* Emitter message handler: message 0 starts a 1.5 second countdown. */
void fn_1_363C(M784EMITTER *thisP, M784MSG *msg)
{
    s32 frames;
    M784STATE *st0 = GameStatePtr;
    M784STATE *st1 = st0;
    M784STATE *st = st1;

    switch (msg->type) {
    case 0:
        frames = (s32)SecToFramesF32(1.5f);
        thisP->unk84 = frames;
        M784_SET_CB(thisP->cb, lbl_1_data_15C);
        /* fall through: the original has no jump between the two arms */
    case 2:
        (void)0; // MATCH HACK
        break;
    case 3:
    case 4:
    case 5:
    case 6:
        break;
    }
}

/* Burst constructor. */
#pragma cplusplus on
extern "C" M784BURST *fn_1_3700(M784BURST *self, ANIMDATA *anim, Vec *pos, s32 maxCnt, f32 size, s32 group, s32 index)
{
    s32 id;
    {
        Vec posCopy = *pos;
        M784PARTICLE *base = &self->p;
        s32 baseId;

        fn_1_1AE5C((struct M784Obj_s *)base, 9);
        base->vtbl = lbl_1_data_1DC;
        base->unk34 = 0;
        baseId = Hu3DParticleCreate(anim, (s16)maxCnt);
        base->particle = M784_PARTICLE(baseId);
        base->particle->work = base;
        Hu3DParticleBlendModeSet(baseId, 1);
        Hu3DModelLayerSet(baseId, 4);
        Hu3DModelCameraSet(baseId, 1);
        Hu3DModelPosSet(baseId, posCopy.x, posCopy.y, posCopy.z);
        base->model = (s16)baseId;
        base->pos.x = posCopy.x;
        base->pos.y = posCopy.y;
        base->pos.z = posCopy.z;
        base->unk38 = 0.0f;
        base->unk3C = 0;
    }
    self->p.vtbl = lbl_1_data_198;
    id = (s16)self->p.model;
    self->p.particle = M784_PARTICLE(id);
    self->p.particle->work = self;
    self->maxCnt = maxCnt;
    self->group = group;
    self->index = index;
    Hu3DParticleHookSet(id, fn_1_3C70);
    Hu3DParticleBlendModeSet(id, 1);
    Hu3DModelCameraSet(id, (u16)lbl_1_rodata_418[group]);
    Hu3DModelLayerSet(id, 4);
    Hu3DModelAttrSet(id, 1);
    Hu3DModelPosSet(id, pos->x, pos->y, pos->z);
    Hu3DModelRotSet(id, 10.0f, 0.0f, 0.0f);
    self->p.unk38 = 0.0f;
    self->p.unk3C = 0;
    self->unk40 = 0;
    self->size = size;
    {
        HU3D_PARTICLE_DATA *data = self->p.particle->data;
        HU3D_PARTICLE_DATA *end = self->p.particle->data + self->p.particle->maxCnt;
        s32 n;

        for (n = 0; data != end;) {
            ((M784ParticleV *)self)->respawn(data);
            data++;
            n++;
        }
    }
    M784_SET_CB(self->cb, lbl_1_data_168);
    return self;
}
#pragma cplusplus reset

/* Burst destructor. */
M784BURST *fn_1_39C0(M784BURST *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->p.vtbl = lbl_1_data_198;
        if (thisP != 0) {
            thisP->p.vtbl = lbl_1_data_1DC;
            thisP->p.particle->work = NULL;
            Hu3DModelKill(thisP->p.model);
            fn_1_1AF38(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Burst respawn: a new particle somewhere along the row, with a random size and spin. */

/* Burst tick: shows the model unless the row's flag is off, then runs the delegate. */
void fn_1_3BCC(M784BURST *thisP);
#pragma cplusplus on
/* A state delegate is a C++ pointer to member function. */
class M784PtmfObj { };
typedef void (M784PtmfObj::*M784STATEFN)();
extern "C" void fn_1_3BCC(M784BURST *self)
{
    M784STATE *st;
    M784STATE *st0;
    M784STATE *st1;

    st0 = GameStatePtr;
    st1 = st0;
    st = st1;

    if (st->row[self->group][self->index].unk20[1] != 0) {
        Hu3DModelAttrReset(self->p.model, 1);
    }
    if (*(M784STATEFN *)&self->cb) {
        (((M784PtmfObj *)self)->**(M784STATEFN *)&self->cb)();
    }
}
#pragma cplusplus reset

#pragma auto_inline off
#pragma cplusplus on
extern "C" void fn_1_3C70(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M784ParticleV *obj = (M784ParticleV *)particle->work;

    obj->updateParticles(model, particle, mtx);
}
#pragma cplusplus off
#pragma auto_inline reset

/* Burst hook: particles grow to the size limit, then shrink and respawn. */
#pragma cplusplus on
extern "C" void fn_1_3CCC(M784BURST *self, HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    HU3D_PARTICLE_DATA *data = particle->data;
    HU3D_PARTICLE_DATA *end = particle->data + particle->maxCnt;

    for (; data != end; data++) {
        if (data->time == 0) {
            data->scale += 1.0f;
            if (data->scale >= self->size) {
                data->time = 1;
            }
        }
        if (data->time == 1) {
            data->scale -= 1.0f;
            if (data->scale <= 1.0f) {
                ((M784ParticleV *)self)->respawn(data);
            }
        }
    }
    DCStoreRangeNoSync(particle->data, particle->maxCnt * 0x48);
}
#pragma cplusplus reset

/* Ring constructor. */
M784RING *fn_1_3DDC(M784RING *thisP, ANIMDATA *anim, Vec *pos, s32 maxCnt, f32 size, s32 group)
{
    s32 id;
    {
        Vec posCopy = *pos;
        M784PARTICLE *base = &thisP->p;
        s32 baseId;

        fn_1_1AE5C((struct M784Obj_s *)base, 9);
        base->vtbl = lbl_1_data_1DC;
        base->unk34 = 0;
        baseId = Hu3DParticleCreate(anim, (s16)maxCnt);
        base->particle = M784_PARTICLE(baseId);
        base->particle->work = base;
        Hu3DParticleBlendModeSet(baseId, 1);
        Hu3DModelLayerSet(baseId, 4);
        Hu3DModelCameraSet(baseId, 1);
        Hu3DModelPosSet(baseId, posCopy.x, posCopy.y, posCopy.z);
        base->model = (s16)baseId;
        base->pos.x = posCopy.x;
        base->pos.y = posCopy.y;
        base->pos.z = posCopy.z;
        base->unk38 = 0.0f;
        base->unk3C = 0;
    }
    thisP->p.vtbl = lbl_1_data_180;
    id = (s16)thisP->p.model;
    thisP->p.particle = M784_PARTICLE(id);
    thisP->p.particle->work = thisP;
    thisP->maxCnt = maxCnt;
    thisP->group = group;
    Hu3DParticleHookSet(id, fn_1_42D0);
    Hu3DParticleBlendModeSet(id, 1);
    Hu3DModelCameraSet(id, (u16)lbl_1_rodata_418[group]);
    Hu3DModelLayerSet(id, 4);
    Hu3DModelPosSet(id, pos->x, pos->y, pos->z);
    Hu3DModelRotSet(id, 10.0f, 0.0f, 0.0f);
    thisP->p.unk38 = 0.0f;
    thisP->p.unk3C = 0;
    thisP->unk40 = 0;
    thisP->radius = 4.0f;
    thisP->unk64 = 20.0f;
    {
        HU3D_PARTICLE_DATA *data = thisP->p.particle->data;
        HU3D_PARTICLE_DATA *end = thisP->p.particle->data + thisP->p.particle->maxCnt;
        s32 n;

        for (n = 0; data != end;) {
            fn_1_411C(thisP, data, n);
            data++;
            n++;
        }
    }
    M784_SET_CB(thisP->cb, lbl_1_data_174);
    return thisP;
}

/* Ring destructor. */
M784RING *fn_1_4090(M784RING *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->p.vtbl = lbl_1_data_180;
        if (thisP != 0) {
            thisP->p.vtbl = lbl_1_data_1DC;
            thisP->p.particle->work = NULL;
            Hu3DModelKill(thisP->p.model);
            fn_1_1AF38(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Ring respawn: particle n starts at the angle n * (360 / count) around the centre. */
void fn_1_411C(M784RING *thisP, HU3D_PARTICLE_DATA *data, s32 n)
{
    data->time = 0;
    data->parManId = (s16)(0x168 / thisP->maxCnt * n);
    data->pos.x = 0.0f;
    data->pos.y = 0.0f;
    data->pos.z = 0.0f;
    data->vel.x = 0.0f;
    data->vel.y = 10.0f;
    data->vel.z = 0.0f;
    data->color.r = lbl_1_rodata_514[0];
    data->color.g = lbl_1_rodata_514[1];
    data->color.b = lbl_1_rodata_514[2];
    data->color.a = lbl_1_rodata_514[3];
    data->scale = 20.0f;
    data->zRot = 0.017453292f * fn_1_22CAC(360.0f);
}

/* Ring tick: runs the delegate, then deletes itself once the fade finished. */
#pragma cplusplus on
extern "C" void fn_1_424C(register M784RING *self)
{
    if (__ptmf_test(&self->cb)) {
        asm {
            mr r3, self
            addi r12, self, 0x74
            bl __ptmf_scall
            nop
        }
    }
    if (self->p.unk34 != 0) {
        delete (M784ParticleV *)self;
    }
}
#pragma cplusplus reset

#pragma auto_inline off
#pragma cplusplus on
extern "C" void fn_1_42D0(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M784ParticleV *obj = (M784ParticleV *)particle->work;

    obj->updateParticles(model, particle, mtx);
}
#pragma cplusplus off
#pragma auto_inline reset

/* Ring hook: fades in, then out (marking the ring finished), spinning the particles around the centre. */

void fn_1_44F8(void)
{
}

void fn_1_44FC(void)
{
}

void fn_1_4500(void)
{
}

void fn_1_4504(void)
{
}

/* Static initializer of the ring/burst constants. */
void fn_1_4508(void)
{
    lbl_1_bss_38 = 0.27240694f;
    lbl_1_bss_3C = 100.0f;
    lbl_1_data_138[0] = 10.0f;
    lbl_1_data_138[1] = 20.0f;
    lbl_1_data_138[2] = 30.000002f;
}

asm void fn_1_4584(void)
{
    nofralloc
    subi r3, r3, 0x74
    b fn_1_363C
}

asm void fn_1_458C(void)
{
    nofralloc
    subi r3, r3, 0x74
    b fn_1_2EDC
}

/* Sprite load (+lock). */
ANIMDATA *fn_1_4594(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    HuSprAnimLock(anim);
    return anim;
}

/* Sprite table (singleton bss_48): a vector of three effect sprites. */
extern M784INTVEC *lbl_1_bss_48;
extern s32 lbl_1_rodata_540[];

extern void *OpNew(u32 size); /* operator new */
extern struct M784ModelSet_s *fn_1_706C(struct M784ModelSet_s *obj);
struct M784Player_s;
extern struct M784Player_s *fn_1_81EC(struct M784Player_s *obj, s32 index);
extern struct M784Spot_s *fn_1_A154(struct M784Spot_s *obj, s32 index);
extern M784TIMER *fn_1_B798(M784TIMER *obj);
struct M784StateObj_s;
extern struct M784StateObj_s *fn_1_6058(struct M784StateObj_s *obj);

/* Sprite table constructor: loads the three effect sprites into the vector. */
#pragma dont_inline on
M784INTVEC *fn_1_45E0(M784INTVEC *thisP)
{
    M784INTVEC *self;
    M784INTVEC *vec;
    s32 i;

    lbl_1_bss_48 = thisP;
    self = thisP;
    vec = self;
    vec->unk0 = 0;
    vec->count = 0;
    vec->data = 0;
    for (i = 0; i < 3; i++) {
        s32 dataNum = lbl_1_rodata_540[i];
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
#pragma dont_inline reset

/* Vector buffer owners: free the buffer, then the object itself. */
M784INTVEC *fn_1_46BC(M784INTVEC *thisP, s16 del)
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

M784INTVEC *fn_1_4750(M784INTVEC *thisP, s16 del)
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

/* Sprite table destructor: also clears the singleton pointer. */
M784INTVEC *fn_1_47DC(M784INTVEC *thisP, s16 del)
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
            lbl_1_bss_48 = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Spawns a pair of emitters (sprite 0 and sprite 1 of the table) at a position. Kept out of line. */
#pragma dont_inline on
void fn_1_4890(M784INTVEC *tbl, Vec *pos, s32 maxCnt0, s32 maxCnt1, s32 layer, s32 cfg, s32 group, s32 index)
{
    M784EMITTER *em = OpNew(0xD4);
    M784EMITTER *em2;

    if (em != 0) {
        Vec posCopy = *pos;
        Vec *pp = &posCopy;
        s32 **dp = &tbl->data;
        s32 *at = *dp;
        s32 *at2 = at;

        em = fn_1_282C(em, (ANIMDATA *)*at2, pp, maxCnt0, layer, cfg, group, index, 0);
    }
    em2 = OpNew(0xD4);
    if (em2 != 0) {
        Vec posCopy = *pos;
        Vec *pp = &posCopy;
        s32 **dp = &tbl->data;
        s32 *at = *dp + 1;
        s32 *at2 = at;

        em2 = fn_1_282C(em2, (ANIMDATA *)*at2, pp, maxCnt1, layer, cfg, group, index, 1);
    }
}

#pragma dont_inline reset

/* Spawns a burst effect (sprite 2 of the table). */
void fn_1_49C0(M784INTVEC *tbl, Vec *pos, s32 maxCnt, f32 size, s32 group, s32 index)
{
    M784BURST *obj = OpNew(0x80);

    if (obj != 0) {
        Vec posCopy = *pos;
        Vec *pp = &posCopy;
        s32 **dp = &tbl->data;
        s32 *at = *dp + 2;
        s32 *at2 = at;

        obj = fn_1_3700(obj, (ANIMDATA *)*at2, pp, maxCnt, size, group, index);
    }
}

/* Spawns a ring effect (sprite 2 of the table). */
void fn_1_4A6C(M784INTVEC *tbl, Vec *pos, s32 maxCnt, f32 size, s32 group)
{
    M784RING *obj = OpNew(0x80);

    if (obj != 0) {
        Vec posCopy = *pos;
        Vec *pp = &posCopy;
        s32 **dp = &tbl->data;
        s32 *at = *dp + 2;
        s32 *at2 = at;

        obj = fn_1_3DDC(obj, (ANIMDATA *)*at2, pp, maxCnt, size, group);
    }
}

M784INTVEC *fn_1_4B10(M784INTVEC *thisP, s16 del)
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

typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;

extern FILESTUB __files[];
extern int fprintf(FILESTUB *file, const char *fmt, ...);
extern void fn_800F6464(void); /* abort */

#define M784_VEC_MAX 0x3FFFFFFF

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

/* std::vector<int>::insert(pos, n, value): +0 capacity, +4 size, +8 buffer. Errors print to stderr and abort. */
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

/* Singleton destructors/constructors for the game data holder (bss_5C): two vectors, one at +0 and one at +0xC. */
typedef struct M784GameData_s {
    /* 0x00 */ M784INTVEC vecA;
    /* 0x0C */ M784INTVEC vecB;
} M784GAMEDATA;

M784INTVEC *fn_1_4F4C(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_48 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Sprite load (no lock). */
ANIMDATA *fn_1_4FA8(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    return anim;
}

/* Game data constructor: two empty vectors. */
#pragma dont_inline on
M784GAMEDATA *fn_1_4FEC(M784GAMEDATA *thisP)
{
    M784GAMEDATA *self;
    M784INTVEC *vecA;
    M784INTVEC *vecB;
    M784INTVEC *vecB2;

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
#pragma dont_inline reset

M784INTVEC *fn_1_5064(M784INTVEC *thisP, s16 del)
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

M784INTVEC *fn_1_50F8(M784INTVEC *thisP, s16 del)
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

M784INTVEC *fn_1_5184(M784INTVEC *thisP, s16 del)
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

M784INTVEC *fn_1_5218(M784INTVEC *thisP, s16 del)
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

/* Game data destructor: frees both vectors and clears the singleton. */
#pragma dont_inline on
M784GAMEDATA *fn_1_52A4(M784GAMEDATA *thisP, s16 del)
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
#pragma dont_inline reset

/* Game_Setup helpers: allocate and construct the game objects (each registers itself in its singleton). */
#pragma dont_inline on
void Game_InitB(void *data)
{
    void *obj = OpNew(0x20C);

    if (obj != 0) {
        obj = fn_1_136C(obj);
    }
}

void Game_InitA(void *data)
{
    void *obj = OpNew(0x670);

    if (obj != 0) {
        obj = fn_1_706C(obj);
    }
}

void Game_InitC(void *data)
{
    s32 i;

    for (i = 0; i < 8; i++) {
        void *obj = OpNew(0x88);

        if (obj != 0) {
            obj = fn_1_81EC(obj, i);
        }
    }
}

void Game_InitD(void *data)
{
    void *obj = OpNew(0xC);

    if (obj != 0) {
        obj = fn_1_45E0(obj);
    }
}

void Game_InitF(void *data)
{
    struct M784StateObj_s *obj = OpNew(0x508);

    if (obj != 0) {
        obj = fn_1_6058(obj);
    }
}

void Game_InitG(void *data)
{
    s32 i;

    for (i = 0; i < 8; i++) {
        void *obj = OpNew(0x2C);

        if (obj != 0) {
            obj = fn_1_A154(obj, i);
        }
    }
}

void Game_InitE(void *data)
{
    void *obj = OpNew(0x2C);

    if (obj != 0) {
        obj = fn_1_B798(obj);
    }
}
#pragma dont_inline reset

/* Game data destructor (trivial variant): clears the singleton. */
M784GAMEDATA *fn_1_55A8(M784GAMEDATA *thisP, s16 del)
{
    if (thisP != 0) {
        GameDataPtr = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

extern f32 lbl_1_bss_50;
extern f32 lbl_1_bss_54;

/* Static initializer for the game constants. */
void fn_1_5604(void)
{
    lbl_1_bss_50 = 0.27240694f;
    lbl_1_bss_54 = 100.0f;
}

extern s32 lbl_1_rodata_5E0[];
extern u8 lbl_1_data_230[];
extern u8 lbl_1_data_304[];
extern M784DELEGATE lbl_1_data_2F8;
extern void fn_1_23870(void *thread, s32 stackSize);
extern void fn_1_238EC(void *thread, s32 del);
extern void *fn_1_15E74(void *obj);
extern void *fn_1_1AFA4(struct M784Reg_s *obj);
extern void *fn_1_1B0B4(struct M784Reg_s *obj, s16 del);
extern void *fn_1_15F48(void *obj, s16 del);
extern void fn_1_C130(s32 n);
extern void fn_1_C0D0(u16 a, s32 b, s32 c, f32 d);
extern void fn_1_C0A0(s32 a, s32 b, f32 c, f32 d);
extern GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del);
extern M784GAMEDATA *fn_1_4FEC(M784GAMEDATA *thisP);
extern M784GAMEDATA *fn_1_52A4(M784GAMEDATA *thisP, s16 del);

/* Derived game object constructor: shell, thread (0x8000 byte stack), broadcaster and the data holder. */
#pragma dont_inline on
M784GAME *fn_1_5638(M784GAME *thisP)
{
    s32 i;
    u8 *holder2;
    u8 *holder;
    u8 *holder4;
    u8 *holder3;

    GameShell_ctor(&thisP->shell);
    fn_1_23870(thisP->thread, 0x8000);
    fn_1_165A0(&thisP->broadcasterVtbl);
    thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_230;
    *(void **)thisP->thread = lbl_1_data_230 + 0x18;
    thisP->broadcasterVtbl = lbl_1_data_230 + 0x28;
    thisP->broadcasterFlag = 0;
    holder = OpNew(0x4C);
    if (holder != 0) {
        holder2 = holder;
        fn_1_15E74(holder2);
        fn_1_1AFA4((struct M784Reg_s *)(holder2 + 4));
        fn_1_4FEC((M784GAMEDATA *)(holder2 + 0x34));
        holder3 = holder2;
        holder = holder3;
    }
    holder4 = holder;
    thisP->broadcasterData = holder4;
    fn_1_166A8(&thisP->broadcasterVtbl, 0);
    fn_1_C130(4);
    for (i = 0; i < 4; i++) {
        fn_1_C0D0((u16)lbl_1_rodata_5E0[i], 0x30, 0x50, 1.2f);
    }
    fn_1_C0A0(0x68, 0x7F, 6000.0f, 1000.0f);
    return thisP;
}
#pragma dont_inline reset

/* Derived game object destructor. */
M784GAME *fn_1_577C(M784GAME *thisP, s16 del)
{
    u8 *holder;

    if (thisP != 0) {
        thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_230;
        *(void **)thisP->thread = lbl_1_data_230 + 0x18;
        thisP->broadcasterVtbl = lbl_1_data_230 + 0x28;
        if (&thisP->broadcasterData != 0) {
            holder = thisP->broadcasterData;
            if (holder != 0) {
                fn_1_52A4((M784GAMEDATA *)(holder + 0x34), -1);
                fn_1_1B0B4((struct M784Reg_s *)(holder + 4), -1);
                fn_1_15F48(holder, -1);
                OpDelete(holder);
            }
        }
        fn_1_165BC(&thisP->broadcasterVtbl, 0);
        fn_1_238EC(thisP->thread, 0);
        GameShell_dtor(&thisP->shell, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Game vtable 0x0C: seed the random number generator and init the game data. */
void Game_Setup(M784GAME *game)
{
    void *data;
    void *t1;
    void *t2;

    RandSeed(OSGetTick());
    t1 = GameDataPtr;
    t2 = t1;
    data = t2;
    Game_InitA(data);
    Game_InitB(data);
    Game_InitC(data);
    Game_InitD(data);
    Game_InitE(data);
    Game_InitF(data);
    Game_InitG(data);
}

/* Game vtable 0x10: hand control to the game thread until it yields, then run the engine updates. */
void Game_Update(M784GAME *game)
{
    ThreadResume(game->thread, 0);
    EngineUpdateA();
    EngineUpdateB();
}

/* Picks a random slot whose flag is 0 and scores it (and its partner slot + 4) as winners. Returns 1 when a slot
   was picked, else whether the minigame timer finished. */
u8 Game_PickEnd(M784GAME *game);
#pragma cplusplus on
namespace std {
namespace __Game_PickEnd {
/* Local list of free slot numbers (the original is a C++ vector of int: three constructor levels, the
   innermost zeroes the fields). */
struct SlotListData {
    s32 capacity;
    s32 count;
    s32 *data;
    SlotListData() : capacity(0), count(0), data(0) { }
    static void deallocate(s32 *p) { OpDelete(p); }
    ~SlotListData()
    {
        if (data != 0) {
            deallocate(data);
        }
    }
};
struct SlotListBase : SlotListData {
    SlotListBase() : SlotListData() { }
};
struct SlotList : SlotListBase {
    SlotList() : SlotListBase() { }
    s32 *end() { return data + count; }
    void push_back(const s32 &value) { VecInsert((M784INTVEC *)this, end(), 1, (s32 *)&value); }
    void *address(s32 index) { return data + index; }
    s32 &operator[](s32 index) { return *(s32 *)address(index); }
};
/* Singleton getters: the stored pointer is untyped and cast by the typed getter. */
inline void *StateInst() { return GameStatePtr; }
inline M784STATE *StateGet() { return (M784STATE *)StateInst(); }
inline void *TimerInst() { return TimerObjPtr; }
inline M784TIMER *TimerGet() { return (M784TIMER *)TimerInst(); }
extern "C" u8 Game_PickEnd(M784GAME *game)
{
    M784STATE *state = StateGet();
    M784TIMER *timer = TimerGet();
    bool picked = false;
    s32 candidates = 0;
    s32 slot = 0;
    SlotList vec;

    for (s32 i = 0; i < 4; i++) {
        if (state->flag[i] == 0) {
            vec.push_back(i);
            candidates++;
            picked = true;
        }
    }
    if (picked && candidates >= 1) {
        slot = vec[RandNext() % candidates];
        state->count[slot]--;
        for (s32 j = 0; j < 6; j++) {
            state->row[slot][j].active = 0;
        }
        state->picked++;
        GameShell_WinnerAdd(slot);
        GameShell_WinnerAdd(slot + 4);
        M784_ENTITY_FLAG(state, slot) = 1;
        M784_ENTITY_FLAG(state, slot + 4) = 1;
    }
    if (picked) {
        return 1;
    }
    return Timer_DoneCheck(timer);
    return 0; // MATCH HACK
    return 0; // MATCH HACK
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Game thread body (thread vtable 0x0C via thunk): the whole round, then it parks forever. */
void Game_Run(M784GAME *game)
{
    M784STATE *state;
    s32 bgm;
    s32 i;
    s32 j;
    M784STATE *st0 = GameStatePtr;
    M784STATE *st1 = st0;

    state = st1;
    WipeFadeIn();
    while ((u8)WipeStatGet()) {
        ThreadYield(game->thread, 0);
    }
    SeqLog(0, 0, 0.0f);
    for (i = 0; (f32)i < SecToFramesF32(3.5f); i++) {
        ThreadYield(game->thread, 0);
    }
    SeqLog(0, 1, 0.0f);
    SeqLog(0, 2, 0.0f);
    GameShell_MesStart();
    bgm = HuAudBGMPlay(0x35);
    while (!GameShell_MesDone()) {
        ThreadYield(game->thread, 0);
    }
    SeqLog(0, 3, 0.0f);
    while (!Game_PickEnd(game)) {
        ThreadYield(game->thread, 0);
    }
    SeqLog(0, 4, 0.0f);
    HuAudSStreamFadeOut(bgm, 1000);
    GameShell_MesFinish();
    while (!GameShell_MesDone()) {
        ThreadYield(game->thread, 0);
    }
    SeqLog(0, 5, 0.0f);
    while (state->landed != 8) {
        ThreadYield(game->thread, 0);
    }
    SeqLog(0, 6, 0.0f);
    if (state->picked >= 1) {
        HuAudJinglePlay(0x68);
    } else {
        HuAudJinglePlay(0x6A);
    }
    GameShell_ShowResult();
    for (j = 0; j < ResultFrames; j++) {
        ThreadYield(game->thread, 0);
    }
    GameShell_Finish();
    while (1) {
        ThreadYield(game->thread, -1);
    }
}

GAMESHELL *ShellGet(void)
{
    return ShellInst;
}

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

void GameShell_ObjFunc(OMOBJ *obj);
void GameShell_IsFinal(GAMESHELL *shell);
void GameShell_ExitObjFunc(OMOBJ *obj);

#pragma dont_inline on
/* MATCH HACK */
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

/* MATCH HACK */
#pragma cplusplus on
extern "C" void GameShell_StartActor(GAMESHELL *volatile shell)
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

void WipeFadeOut(void);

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
}

extern "C" void GameShell_ExitObjFunc(OMOBJ *obj)
{
    GAMESHELL *shell = ShellGet();
    s32 done;
    s32 ret;

    if (WipeCheckEnd()) {
        /* GameShell_IsFinal, expanded (as in the m708DLL twin) */
        ((GameShellV *)shell)->update();
        done = 0;
        if (shell->mode > 0 && --shell->mode == 0) {
            done = 1;
        }
        (void)done; // MATCH HACK
        return;
    }
    ((GameShellV *)shell)->onExit();
    delete (GameShellV *)shell;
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
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    u8 done;

    s = ShellInst;
    s2 = s;
    shell = s2;
    done = 0;

    if (!GMesStatGet(-1)) {
        u32 idle = shell->mode <= 0;

        if ((u8)idle) {
            done = 1;
        }
    }
    return done;
}

void GameShell_ShowResult(void)
{
    s32 tmp;
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 chr[8];
    s32 n, i, j, k, m;

    s = ShellInst;
    s2 = s;
    shell = s2;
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

/* ===== Slice 0x2EDC-0x62D4, part 2 (after the game sequencer) ===== */

extern f32 lbl_1_bss_6C;
extern f32 lbl_1_bss_70;
extern s32 lbl_1_bss_60;
extern s32 lbl_1_bss_64;
extern void fn_1_6408(struct M784StateObj_s *obj);
extern void fn_1_6664(struct M784StateObj_s *obj);
extern void Game_Run(M784GAME *game);

M784INTVEC *fn_1_5D90(M784INTVEC *thisP, s16 del)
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

M784INTVEC *fn_1_5E24(M784INTVEC *thisP, s16 del)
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

void fn_1_5EB0(void)
{
}

void fn_1_5EB4(void)
{
}

/* Holder pointer wrapper destructor: tears down the game data holder it points to. */
u8 **fn_1_5EB8(u8 **thisP, s16 del)
{
    u8 *holder;

    if (thisP != 0) {
        holder = *thisP;
        if (holder != 0) {
            fn_1_52A4((M784GAMEDATA *)(holder + 0x34), -1);
            fn_1_1B0B4((struct M784Reg_s *)(holder + 4), -1);
            fn_1_15F48(holder, -1);
            OpDelete(holder);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Static initializer of the timing and view constants. */
void fn_1_5F44(void)
{
    lbl_1_bss_60 = SecToFrames(2);
    lbl_1_bss_64 = (s32)SecToFramesF(3.5);
    ResultFrames = (s32)SecToFramesF(3.5);
    lbl_1_bss_6C = 0.27240694f;
    lbl_1_bss_70 = 100.0f;
}

#pragma dont_inline on
f64 SecToFramesF(f64 sec)
{
    return 60.0 * sec;
}

s32 SecToFrames(s32 sec)
{
    return sec * 60;
}
#pragma dont_inline reset

/* Adjustor thunks of the game object's secondary bases. */
asm void fn_1_6010(void)
{
    nofralloc
    subi r3, r3, 0x30
    b Game_Run
}

asm void fn_1_6018(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_577C
}

asm void fn_1_6020(void)
{
    nofralloc
    subi r3, r3, 0x368
    b fn_1_5EB4
}

asm void fn_1_6028(void)
{
    nofralloc
    subi r3, r3, 0x368
    b fn_1_577C
}

void fn_1_6030(void *obj)
{
    RandMod((s32)obj);
}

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
    /* 0x19C */ M784ROW row[4][6]; /* per group, per row */
    /* 0x4FC */ M784DELEGATE cb;
} M784STATEOBJ;

/* Game state constructor: registers itself in GameStatePtr, six rows per player. */
M784STATEOBJ *fn_1_6058(M784STATEOBJ *thisP)
{
    u8 *p;
    M784INTVEC *vec;
    M784INTVEC *vec2;
    s32 i;

    fn_1_1AE5C((struct M784Obj_s *)thisP, 6);
    p = (u8 *)thisP + 0x10;
    if (p != 0) {
        p -= 0x10;
    }
    GameStatePtr = (M784STATE *)p;
    fn_1_165A0((u8 *)thisP + 0x10);
    thisP->vtbl = lbl_1_data_304;
    thisP->vtbl10 = lbl_1_data_304 + 0x10;
    vec = &thisP->vec;
    vec2 = vec;
    vec2->unk0 = 0;
    vec2->count = 0;
    vec2->data = 0;
    fn_1_166A8((u8 *)thisP + 0x10, 0);
    thisP->unk160 = 0;
    thisP->landed = 0;
    thisP->picked = 0;
    fn_1_6408(thisP);
    fn_1_6664(thisP);
    M784_SET_CB(thisP->cb, lbl_1_data_2F8);
    for (i = 0; i < 4; i++) {
        thisP->aux[i] = 0;
        thisP->flag[i] = thisP->count[i] = 6;
        thisP->count[i] = 6;
    }
    return thisP;
}

M784INTVEC *fn_1_61B4(M784INTVEC *thisP, s16 del)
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

M784INTVEC *fn_1_6248(M784INTVEC *thisP, s16 del)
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

/* ===== Slice 0x5864-0x8D64 ===== */

extern void fn_1_1BAA8(s32 type, M784INTVEC *out);
extern M784GAME *fn_1_5638(M784GAME *thisP);
extern void GameShell_Start(GAMESHELL *shell, s32 objMax, s32 prio);
extern void fn_1_6A60(M784STATEOBJ *thisP);
extern void fn_1_6BC4(M784STATEOBJ *thisP, M784MSG *msg);
extern M784STATEOBJ *fn_1_62D4(M784STATEOBJ *thisP, s16 del);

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
M784STATEOBJ *fn_1_62D4(M784STATEOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_304;
        thisP->vtbl10 = lbl_1_data_304 + 0x10;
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
        fn_1_165BC((u8 *)thisP + 0x10, 0);
        if ((u8 *)thisP + 0x10 != 0) {
            GameStatePtr = NULL;
        }
        fn_1_1AF38(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_63CC(M784STATEOBJ *thisP)
{
    fn_1_6A60(thisP);
    thisP->unk160 = thisP->unk160 + 1;
}

/* Copies the 8 entity source objects into the state's entity records. */
void fn_1_6408(M784STATEOBJ *thisP)
{
    M784INTVEC vec;
    M784INTVEC *p;
    M784INTVEC *t0;
    s32 i;
    s32 *d;

    t0 = &vec;
    p = t0;
    p->unk0 = 0;
    p->count = 0;
    p->data = 0;
    fn_1_1BAA8(1, &vec);
    for (i = 0; i < 8; i++) {
        M784ENT *ent = M784_ENT(thisP, i);
        s32 **a = (s32 **)(vec.data + i);
        s32 **b = a;
        M784ENTSRC *src = (M784ENTSRC *)*b;

        {
            Vec v = src->pos;

            ent->pos.x = v.x;
            ent->pos.y = v.y;
            ent->pos.z = v.z;
        }
        {
            Vec v = src->vel;

            *(f32 *)&ent->unkC[0] = v.x;
            *(f32 *)&ent->unkC[4] = v.y;
            *(f32 *)&ent->unkC[8] = v.z;
        }
        *(f32 *)&ent->unkC[4] = ent->pos.y;
        {
            s32 v = src->f34;

            *(s32 *)&ent->unkC[0xC] = v;
        }
        ent->rowId = 0;
        {
            s32 v = src->f38;

            ent->camIdx = v;
        }
        ent->unk25[0] = 0;
        ent->hit = 0;
    }
    if (vec.data != 0) {
        d = vec.data;
        OpDelete(d);
    }
}

M784INTVEC *fn_1_6544(M784INTVEC *thisP, s16 del)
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

M784INTVEC *fn_1_65D8(M784INTVEC *thisP, s16 del)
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

/* fn_1_6664: placeholder marker, replaced below */

/* Refreshes the entity records from the source objects (same copy as fn_1_6408 without the resets). */
void fn_1_6A60(M784STATEOBJ *thisP)
{
    M784INTVEC vec;
    M784INTVEC *p;
    M784INTVEC *t0;
    s32 i;
    s32 *d;

    t0 = &vec;
    p = t0;
    p->unk0 = 0;
    p->count = 0;
    p->data = 0;
    fn_1_1BAA8(1, &vec);
    for (i = 0; i < 8; i++) {
        M784ENT *ent = M784_ENT(thisP, i);
        s32 **a = (s32 **)(vec.data + i);
        s32 **b = a;
        M784ENTSRC *src = (M784ENTSRC *)*b;

        {
            Vec v = src->pos;

            ent->pos.x = v.x;
            ent->pos.y = v.y;
            ent->pos.z = v.z;
        }
        {
            Vec v = src->vel;

            *(f32 *)&ent->unkC[0] = v.x;
            *(f32 *)&ent->unkC[4] = v.y;
            *(f32 *)&ent->unkC[8] = v.z;
        }
        *(f32 *)&ent->unkC[4] = ent->pos.y;
    }
    if (vec.data != 0) {
        d = vec.data;

        OpDelete(d);
    }
}

extern u32 lbl_1_rodata_6C8[];
extern f32 lbl_1_data_2A8[18]; /* six row positions (Vec) */
extern f32 fn_1_22CE4(f32 lo, f32 hi);
extern s32 *fn_1_6C50(M784INTVEC *thisP, u32 idx);
void fn_1_6664(M784STATEOBJ *thisP);
#pragma cplusplus on
namespace std {
namespace __fn_1_6664 {
/* Local list of row ids (the original is a C++ vector of int; same class shape as in Game_PickEnd). */
struct IdListData {
    s32 capacity;
    s32 count;
    s32 *data;
    IdListData() : capacity(0), count(0), data(0) { }
    static void deallocate(s32 *p) { OpDelete(p); }
    ~IdListData()
    {
        if (data != 0) {
            deallocate(data);
        }
    }
};
struct IdListBase : IdListData {
    IdListBase() : IdListData() { }
};
struct IdList : IdListBase {
    IdList() : IdListBase() { }
    void *first_address() { return data; }
    void *last_address() { return data + count; }
    s32 *begin() { return (s32 *)first_address(); }
    s32 *end() { return (s32 *)last_address(); }
    s32 *tail() { return data + count; }
    void push_back(const s32 &value) { VecInsert((M784INTVEC *)this, tail(), 1, (s32 *)&value); }
    s32 &at(u32 index) { return *fn_1_6C50((M784INTVEC *)this, index); }
};
inline void swap(s32 &a, s32 &b)
{
    s32 t = a;

    a = b;
    b = t;
}
inline void iter_swap(s32 *a, s32 *b) { swap(*a, *b); }
inline u32 RandIndex(s32 n) { return RandMod(n); }
inline void random_shuffle(s32 *first, s32 *last)
{
    s32 n = last - first;

    if (n > 1) {
        for (--last; first < last; ++first, --n) {
            iter_swap(first, first + (s32)RandIndex(n));
        }
    }
}
inline void *SpriteInst() { return lbl_1_bss_48; }
inline M784INTVEC *SpriteGet() { return (M784INTVEC *)SpriteInst(); }
/* Builds the 4 x 6 grid of rows: shuffles the row ids, jitters the depth once and spawns the emitters. */
extern "C" void fn_1_6664(M784STATEOBJ *self)
{
    IdList vec;

    for (s32 n = 0; n < 6; n++) {
        vec.push_back(n);
    }
    M784INTVEC *spr = SpriteGet();
    f32 jit[6] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    for (s32 pl = 0; pl < 4; pl++) {
        random_shuffle(vec.begin(), vec.end());
        for (s32 i = 0; i < 6; i++) {
            if (pl == 0) {
                jit[i] = fn_1_22CE4(-100.0f, 100.0f);
            }
            Vec pos = ((Vec *)lbl_1_data_2A8)[i];
            pos.z += jit[i];
            self->row[pl][i].id = i;
            self->row[pl][i].timer = self->row[pl][i].active = 0;
            self->row[pl][i].active = 0;
            self->row[pl][i].pos.x = pos.x;
            ((f32 *)&self->row[pl][i].pos)[1] = pos.y;
            ((f32 *)&self->row[pl][i].pos)[2] = pos.z;
            self->row[pl][i].button = lbl_1_rodata_6C8[vec.at(i)];
            self->row[pl][i].rowId = vec.at(i);
            self->row[pl][i].unk20[0] = 0;
            self->row[pl][i].unk20[1] = 0;
            Vec q = self->row[pl][i].pos;
            q.y += 100.0f;
            for (s32 k = 0; k < 6; k++) {
                fn_1_4890(spr, &q, 4, 2, 4, i % 2, pl, i);
            }
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Bounds-checked vector element access
 (prints and aborts when out of range). */
extern s32 *fn_1_6C50(M784INTVEC *thisP, u32 idx);

s32 fn_1_6B74(M784STATEOBJ *thisP, u32 idx)
{
    s32 *pp = fn_1_6C50(&thisP->vec, idx);

    return *pp;
}

void fn_1_6BB8(void)
{
}

void fn_1_6BBC(void)
{
}

void fn_1_6BC0(void)
{
}

/* Message handler of the state object: message 0 resets every row. */
void fn_1_6BC4(M784STATEOBJ *thisP, M784MSG *msg)
{
    s32 i, j;

    switch (msg->type) {
    case 0:
        for (i = 0; i < 6; i++) {
            for (j = 0; j < 4; j++) {
                *(s32 *)((u8 *)thisP + j * 0xD8 + i * 0x24 + 0x1AC) = *(s32 *)((u8 *)thisP + j * 0xD8 + i * 0x24 + 0x1B0) = 10;
            }
        }
        break;
    case 1:
        break;
    }
}

s32 *fn_1_6C50(M784INTVEC *thisP, u32 idx)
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

/* ----- Model set (bss_28, 0x670 bytes) ----- */

extern M784DELEGATE lbl_1_data_380;
extern M784DELEGATE lbl_1_data_394;
extern M784DELEGATE lbl_1_data_3A0;
extern M784DELEGATE lbl_1_data_3AC;
extern M784DELEGATE lbl_1_data_3B8;
extern M784DELEGATE lbl_1_data_3C4;
extern M784DELEGATE lbl_1_data_3D0;
extern u8 lbl_1_data_3E0[];
extern char lbl_1_data_38C[];
extern char lbl_1_data_3DC[];
extern u32 lbl_1_rodata_760[];
extern u32 lbl_1_rodata_7B8[];
extern u32 lbl_1_rodata_7C8[];
extern u32 lbl_1_rodata_7D8[];
extern void *__construct_array(void *ptr, void *ctor, void *dtor, u32 count, u32 size);
extern M784MODELREC *fn_1_1EB2C(M784MODELREC *rec, s32 id);
extern M784MODELREC *fn_1_1EE2C(M784MODELREC *rec, M784MODELREC *src);
extern s16 fn_1_1EF90(M784MODELREC *rec, s16 id);
extern void fn_1_1EFD8(M784MODELREC *rec, s32 flags);
extern void fn_1_1F010(M784MODELREC *rec, s32 flags);
extern void fn_1_1F0F8(M784MODELREC *rec, Vec *pos);
extern void fn_1_1F2A4(M784MODELREC *rec, Vec *v);
extern void fn_1_1F490(M784MODELREC *rec, u8 n);
extern void fn_1_1FB58(M784MODELREC *rec);
extern M784NODE *fn_1_1F604(M784MODELREC *rec, const char *name);
extern s32 fn_1_C050(s32 id);
extern void fn_1_C078(s32 id);
extern void fn_1_D2DC(u16 a, s32 b, Vec *pos);
extern void fn_1_760C(s32 *p);
void fn_1_7D44(M784MODELSET *thisP);
void fn_1_8110(M784MODELSET *thisP, M784CELL *cell);

#define MDLNEW(dst, id)     do {         M784MODELREC *m_ = OpNew(2);         if (m_ != 0) {             m_ = fn_1_1EB2C((M784MODELREC *)m_, (id));         }         (dst) = m_;     } while (0)

#define MDLCOPY(dst, src) do { M784MODELREC *m_ = OpNew(2); if (m_ != 0) { m_ = fn_1_1EE2C(m_, (src)); } (dst) = m_; } while (0)

M784MODELSET *fn_1_706C(M784MODELSET *thisP)
{
    M784MODELREC *tmp[4];
    M784MODELREC *base;
    s32 i, p, j;
    M784MODELREC *d;
    u8 *g;

    fn_1_1AE5C((struct M784Obj_s *)thisP, 5);
    g = (u8 *)thisP + 0x10;
    if (g != 0) {
        g -= 0x10;
    }
    lbl_1_bss_28 = (M784MODELSET *)g;
    fn_1_165A0((u8 *)thisP + 0x10);
    thisP->vtbl = lbl_1_data_3E0;
    thisP->vtbl10 = lbl_1_data_3E0 + 0x10;
    __construct_array(thisP->arr, fn_1_760C, 0, 4, 8);
    {
        s32 t = (s32)SecToFramesF32(10.0f);

        thisP->timer = t;
    }
    thisP->sound = 0;
    fn_1_166A8((u8 *)thisP + 0x10, 0);
    MDLNEW(tmp[0], 0xA20002);
    MDLNEW(tmp[1], 0xA20003);
    MDLNEW(tmp[2], 0xA20004);
    MDLNEW(tmp[3], 0xA20005);
    MDLNEW(thisP->bg, 0xA20001);
    fn_1_1F3A4((M784MODELREC *)thisP->bg, (u16)lbl_1_rodata_760[0]);
    fn_1_1F36C((M784MODELREC *)thisP->bg, 1);
    fn_1_1EFD8((M784MODELREC *)thisP->bg, 1);
    MDLNEW(base, 0xA20000);
    fn_1_1F490((M784MODELREC *)base, 0);
    for (i = 0; i < 4; i++) {
        fn_1_1FB58((M784MODELREC *)tmp[i]);
        fn_1_1F490((M784MODELREC *)tmp[i], 0);
    }
    for (p = 0; p < 4; p++) {
        MDLCOPY(thisP->rec[p], base);
        fn_1_1FB58((M784MODELREC *)thisP->rec[p]);
        fn_1_1F3A4((M784MODELREC *)thisP->rec[p], (u16)lbl_1_rodata_760[p]);
        fn_1_1F36C((M784MODELREC *)thisP->rec[p], 1);
        fn_1_1EFD8((M784MODELREC *)thisP->rec[p], 0x4000);
        fn_1_1F36C((M784MODELREC *)tmp[p], 1);
        fn_1_1F3A4((M784MODELREC *)tmp[p], (u16)lbl_1_rodata_760[p]);
        MDLCOPY(thisP->rec2[p], tmp[p]);
        fn_1_1F3A4((M784MODELREC *)thisP->rec2[p], (u16)lbl_1_rodata_760[p]);
        fn_1_1F36C((M784MODELREC *)thisP->rec2[p], 1);
        fn_1_1EFD8((M784MODELREC *)thisP->rec2[p], 0x4000);
        d = tmp[p];
        if (d != 0) {
            if (d != 0) {
                fn_1_1EF90((M784MODELREC *)d, -1);
            }
            OpDelete(d);
        }
        for (j = 0; j < 6; j++) {
            M784CELL *cell;

            MDLNEW(thisP->marks[p][j], 0xA20007);
            fn_1_1F3A4((M784MODELREC *)thisP->marks[p][j], (u16)lbl_1_rodata_760[p]);
            fn_1_1F36C((M784MODELREC *)thisP->marks[p][j], 1);
            fn_1_1EFD8((M784MODELREC *)thisP->marks[p][j], 0x4000);
            cell = &thisP->cells[p][j];
            MDLNEW(cell->mdl, 0xA20008);
            fn_1_1F3A4((M784MODELREC *)cell->mdl, (u16)lbl_1_rodata_760[p]);
            fn_1_1F36C((M784MODELREC *)cell->mdl, 1);
            fn_1_1EFD8((M784MODELREC *)cell->mdl, 0x4000);
            cell->node = fn_1_1F604((M784MODELREC *)cell->mdl, lbl_1_data_38C);
        }
    }
    if (base != 0) {
        if (base != 0) {
            fn_1_1EF90((M784MODELREC *)base, -1);
        }
        OpDelete(base);
    }
    M784_SET_CB(thisP->cb, lbl_1_data_380);
    return thisP;
}

/* Model set destructor (vtable 0x08): clears the singleton. */
M784MODELSET *fn_1_7618(M784MODELSET *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_3E0;
        thisP->vtbl10 = lbl_1_data_3E0 + 0x10;
        fn_1_165BC(&thisP->vtbl10, 0);
        if ((u8 *)thisP + 0x10 != 0) {
            lbl_1_bss_28 = NULL;
        }
        fn_1_1AF38(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_760C(s32 *p)
{
    *p = 0;
}

/* Runs the delegate stored at +0x664 if one is set. */
void fn_1_76B4(register M784MODELSET *thisP)
{
    if (__ptmf_test(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x664
            bl __ptmf_scall
            nop
        }
    }
}

void fn_1_76FC(void)
{
}

/* First state: initialise every cell from the game rows, then idle. */
void fn_1_7700(M784MODELSET *thisP)
{
    fn_1_7D44(thisP);
    M784_SET_CB(thisP->cb, lbl_1_data_394);
}

/* Countdown state: when it runs out, show the marks, start the sounds and go to the move state. */
void fn_1_7768(M784MODELSET *thisP)
{
    u8 done = 0;
    s32 i, j;

    if (thisP->timer > 0) {
        if (--thisP->timer == 0) {
            done = 1;
        }
    }
    if (done) {
        for (i = 0; i < 4; i++) {
            for (j = 0; j < 6; j++) {
                fn_1_1F010((M784MODELREC *)thisP->marks[i][j], 1);
            }
            thisP->sound = fn_1_C050(lbl_1_rodata_7C8[i]);
        }
        fn_1_C050(0x7A8);
        M784_SET_CB(thisP->cb, lbl_1_data_3A0);
    }
}

/* Move state: every cell drifts by its velocity until the first one is above 500. */
void fn_1_787C(M784MODELSET *thisP)
{
    s32 i, j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 6; j++) {
            M784CELL *cell = &thisP->cells[i][j];

            PSVECAdd(&cell->pos, &cell->vel, &cell->pos);
            fn_1_8110(thisP, cell);
            fn_1_1F0F8((M784MODELREC *)cell->mdl, &cell->pos);
        }
    }
    if (!(thisP->cells[0][0].pos.y <= 500.0f)) {
        M784_SET_CB(thisP->cb, lbl_1_data_3AC);
    }
}

/* Reset state: put every cell back at its home position. */
void fn_1_7974(M784MODELSET *thisP)
{
    s32 i, j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 6; j++) {
            M784CELL *cell = &thisP->cells[i][j];

            fn_1_1EFD8((M784MODELREC *)cell->mdl, 1);
            cell->pos.x = cell->home.x;
            cell->pos.y = cell->home.y;
            cell->pos.z = cell->home.z;
            cell->node->sx = 0.0f;
            cell->node->sy = 0.0f;
            cell->node->sz = 0.0f;
            fn_1_1F0F8((M784MODELREC *)cell->mdl, &cell->pos);
        }
    }
    M784_SET_CB(thisP->cb, lbl_1_data_3B8);
}

/* Starts the effect for every unused row whose active flag is 0. */
void fn_1_7A94(M784MODELSET *thisP)
{
    M784STATE *st0 = GameStatePtr;
    M784STATE *st1 = st0;
    M784STATE *st = st1;
    M784INTVEC *s1 = lbl_1_bss_48;
    M784INTVEC *s2 = s1;
    M784INTVEC *spr = s2;
    s32 i, j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 6; j++) {
            if (st->row[i][j].unk20[0] == 0 && st->row[i][j].active == 0) {
                st->row[i][j].unk20[0] = 1;
                st->row[i][j].unk20[1] = 1;
                fn_1_1EFD8((M784MODELREC *)thisP->marks[i][j], 1);
                fn_1_1F010((M784MODELREC *)thisP->cells[i][j].mdl, 1);
                fn_1_D2DC((u16)lbl_1_rodata_760[i], lbl_1_rodata_7B8[i], &st->row[i][j].pos);
                fn_1_C050(lbl_1_rodata_7D8[i]);
            }
        }
    }
}

/* Message handler: 0 starts the 1.5 s countdown, 3 goes to the row-start state, 4 stops the sound. */
void fn_1_7C14(M784MODELSET *thisP, M784MSG *msg)
{
    M784STATE *st;
    s32 i;
    s32 t;
    M784STATE *st0 = GameStatePtr;
    M784STATE *st1 = st0;

    st = st1;
    switch (msg->type) {
    case 0:
        t = (s32)SecToFramesF32(1.5f);
        thisP->timer = t;
        M784_SET_CB(thisP->cb, lbl_1_data_3C4);
        break;
    case 3:
        M784_SET_CB(thisP->cb, lbl_1_data_3D0);
        break;
    case 4:
        for (i = 0; i < 4; i++) {
            if (st->flag[0] == 0) {
                fn_1_C078(thisP->sound);
            }
        }
        break;
    }
}

void fn_1_7C10(void)
{
}

/* Sets up the cell velocities, home positions and the checkerboard marks from the game rows. */
void fn_1_7D44(M784MODELSET *thisP)
{
    M784STATE *tmp = GameStatePtr;
    M784STATE *tmp2 = tmp;
    M784STATE *st = tmp2;
    M784INTVEC *s1 = lbl_1_bss_48;
    M784INTVEC *s2 = s1;
    M784INTVEC *spr = s2;
    s32 i, j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 6; j++) {
            Vec v = { 0.0f, 0.0f, 0.0f };
            f64 y;
            f64 z;
            void *a;
            void *b;

            z = st->row[i][j].pos.z;
            y = st->row[i][j].pos.y;
            v.x = 0.0f;
            v.y = y;
            v.z = z;
            thisP->cells[i][j].home.x = v.x;
            ((f32 *)&thisP->cells[i][j].home)[1] = v.y;
            ((f32 *)&thisP->cells[i][j].home)[2] = v.z;
            thisP->cells[i][j].pos.x = v.x;
            ((f32 *)&thisP->cells[i][j].pos)[1] = v.y;
            ((f32 *)&thisP->cells[i][j].pos)[2] = v.z;
            thisP->cells[i][j].vel.x = 15.0f;
            ((f32 *)&thisP->cells[i][j].vel)[1] = 5.0f;
            ((f32 *)&thisP->cells[i][j].vel)[2] = 0.0f;
            thisP->cells[i][j].node->sx = 0.0f;
            thisP->cells[i][j].node->sy = 0.0f;
            thisP->cells[i][j].node->sz = 0.0f;
            a = fn_1_1F604(thisP->marks[i][j], lbl_1_data_3DC);
            b = fn_1_1F604(thisP->cells[i][j].mdl, lbl_1_data_38C);
            if (j % 2 == 0) {
                Vec sc = { -1.0f, 1.0f, 1.0f };

                fn_1_1F2A4(thisP->marks[i][j], &sc);
                fn_1_1EFD8(thisP->marks[i][j], 0x800000);
                fn_1_1F2A4(thisP->cells[i][j].mdl, &sc);
                fn_1_1EFD8(thisP->cells[i][j].mdl, 0x800000);
                thisP->cells[i][j].vel.x *= -1.0f;
            }
            fn_1_1F0F8(thisP->marks[i][j], &v);
            fn_1_1F0F8(thisP->cells[i][j].mdl, &v);
        }
    }
}

/* Drag on the scale node: shrinks sz by 2 and grows sy by 6 each frame. */
void fn_1_8110(M784MODELSET *thisP, M784CELL *cell)
{
    cell->node->sz -= 2.0f;
    cell->node->sy += 6.0f;
}

/* ----- Small functions between the model set and the input controller ----- */

/* Adjustor thunks of the state object's secondary base (-0x10). */
asm void fn_1_6EDC(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_6BC4
}

asm void fn_1_6EE4(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_62D4
}

/* State holder release: clears the singleton (same shape as fn_1_1EE4). */
M784STATEOBJ *fn_1_6EEC(M784STATEOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        GameStatePtr = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Overlay entry: builds the game object and starts the shell. */
void ObjectSetup(void)
{
    M784GAME *game = OpNew(0x378);
    GAMESHELL *shell;

    if (game != 0) {
        game = fn_1_5638(game);
    }
    shell = &game->shell;
    GameShell_Start(shell, 1, 0x2000);
}

extern s32 lbl_1_bss_80;
extern s32 lbl_1_bss_84;
extern s32 lbl_1_bss_88;

/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_6FA8(void)
{
    lbl_1_bss_80 = SecToFrames(2);
    lbl_1_bss_84 = (s32)SecToFramesF(3.5);
    lbl_1_bss_88 = (s32)SecToFramesF(3.5);
}

/* Sprite load (no lock). */
ANIMDATA *fn_1_7028(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    return anim;
}

extern f32 lbl_1_bss_90;
extern f32 lbl_1_bss_94;

void fn_1_81A8(void)
{
    lbl_1_bss_90 = 0.27240694f;
    lbl_1_bss_94 = 100.0f;
}

/* Release of the model set base: clears the singleton. */
M784MODELSET *fn_1_814C(M784MODELSET *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_28 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

asm void fn_1_81DC(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_7C14
}

asm void fn_1_81E4(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_7618
}

void fn_1_87EC(void)
{
}

extern f32 lbl_1_bss_78;
extern f32 lbl_1_bss_7C;
extern f32 lbl_1_data_2A8[18];
extern f32 lbl_1_data_2F0[2];

/* Static initializer for the grid layout constants. */
void fn_1_6CC8(void)
{
    lbl_1_bss_78 = 0.27240694f;
    lbl_1_bss_7C = 100.0f;
    lbl_1_data_2A8[0] = -50.0f;
    lbl_1_data_2A8[1] = 0.0f;
    lbl_1_data_2A8[2] = 750.0f;
    lbl_1_data_2A8[3] = 50.0f;
    lbl_1_data_2A8[4] = 0.0f;
    lbl_1_data_2A8[5] = 650.0f;
    lbl_1_data_2A8[6] = -50.0f;
    lbl_1_data_2A8[7] = 0.0f;
    lbl_1_data_2A8[8] = 150.0f;
    lbl_1_data_2A8[9] = 50.0f;
    lbl_1_data_2A8[10] = 0.0f;
    lbl_1_data_2A8[11] = 50.0f;
    lbl_1_data_2A8[12] = -50.0f;
    lbl_1_data_2A8[13] = 0.0f;
    lbl_1_data_2A8[14] = -300.0f;
    lbl_1_data_2A8[15] = 50.0f;
    lbl_1_data_2A8[16] = 0.0f;
    lbl_1_data_2A8[17] = -350.0f;
    lbl_1_data_2F0[0] = -50.0f;
    lbl_1_data_2F0[1] = 50.0f;
}

/* ----- Game row setup (fn_1_6664) and the player controller object (fn_1_81EC, 0x88 bytes) ----- */

extern u32 lbl_1_rodata_6C8[];
extern f32 lbl_1_data_2A8[18]; /* six row positions (Vec) */
extern f32 fn_1_22CE4(f32 lo, f32 hi);
extern void fn_1_4890(M784INTVEC *tbl, Vec *pos, s32 maxCnt0, s32 maxCnt1, s32 layer, s32 cfg, s32 group, s32 index);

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

#pragma cplusplus on
/* The controller as the C++ class it is (vtable slot 0x10 = update). */
class M784CtrlV {
public:
    virtual ~M784CtrlV();
    virtual void reset() = 0;
    virtual void update(M784PLAYER *player) = 0;
};
#pragma cplusplus reset

extern u8 lbl_1_data_51C[];
extern u8 lbl_1_data_408[];
extern Vec lbl_1_data_428[];
extern M784DELEGATE lbl_1_data_440;
extern M784DELEGATE lbl_1_data_44C;
extern M784DELEGATE lbl_1_data_458;
extern M784DELEGATE lbl_1_data_464;
extern M784DELEGATE lbl_1_data_470;
extern u32 lbl_1_rodata_830[];
extern u32 lbl_1_rodata_888[];
extern f32 lbl_1_rodata_8B8[2];
extern s32 lbl_1_rodata_8E4[2];
extern void *fn_1_216CC(void *inp, s32 index, s32 n);
extern s32 fn_1_21834(void *inp);
extern s32 fn_1_21860(void *inp);
extern s32 fn_1_217FC(void *inp);
extern void *fn_1_21734(void *inp, s16 del);
extern M784CTRL *fn_1_AB04(M784CTRL *obj, s32 level, s32 index, s32 group);
extern M784CTRL *fn_1_A950(M784CTRL *obj, s32 index, s32 group);
extern void fn_1_1FA30(M784MODELREC *chr);
extern void fn_1_148E4(struct M784Char_s *chr, u32 *tbl, s32 n);
extern void fn_1_14A6C(void *chr, s32 id, f32 a, f32 b, s32 flags);
extern Vec *fn_1_1FE3C(M784MODELREC *chr, char *hook, Vec *out);
extern void fn_1_1F188(M784MODELREC *chr, Vec *rot);
extern u8 fn_1_9D60(M784PLAYER *thisP, f32 a, f32 b);
extern void fn_1_8D64(M784PLAYER *thisP);
extern void fn_1_9698(M784PLAYER *thisP);

/* The `new` expressions of the player constructor. */
static inline void *M784Player_NewCtrl(M784PLAYER *thisP, s32 index)
{
    void *pad;
    void *ai;

    if ((u8)fn_1_21834(thisP->inp)) {
        ai = OpNew(0x50);
        if (ai != 0) {
            ai = fn_1_AB04(ai, fn_1_21860(thisP->inp), index, index % 4);
        }
        return ai;
    } else {
        pad = OpNew(0x2C);
        if (pad != 0) {
            pad = fn_1_A950(pad, index, index % 4);
        }
        return pad;
    }
}

/* The typed result: the conversion to the controller base type is one more copy. */
static inline M784CTRL *M784Player_NewCtrlBase(M784PLAYER *thisP, s32 index)
{
    return (M784CTRL *)M784Player_NewCtrl(thisP, index);
}

static inline void M784Player_NewModel(M784PLAYER *thisP, s32 dataNum)
{
    MDLNEW(thisP->mdl, dataNum);
}

static inline void M784Player_NewMark(M784PLAYER *thisP)
{
    M784MARK *mark = OpNew(0x78);

    if (mark != 0) {
        mark = fn_1_44(mark, thisP->index, thisP->group);
    }
    (void)mark; // MATCH HACK
}

/* The model and marker parts of the constructor. */
static inline void M784Player_InitModel(M784PLAYER *thisP, s32 dataNum)
{
    M784Player_NewModel(thisP, dataNum);
}

static inline void M784Player_InitMark(M784PLAYER *thisP)
{
    M784Player_NewMark(thisP);
}

M784PLAYER *fn_1_81EC(M784PLAYER *thisP, s32 index);
#pragma cplusplus on
/* The player as the C++ class it is. */
struct M784PlayerHead {
    u8 head[0x14];
};
struct M784ModelHandle {
    s16 model;
};
struct M784PlayerClass : M784PlayerHead, M784ModelHandle { };
inline s16 M784Handle_Id(M784ModelHandle *handle) { return (s16)(s32)handle->model; }
extern "C" M784PLAYER *fn_1_81EC(M784PLAYER *self, s32 index)
{

    fn_1_1AE5C((struct M784Obj_s *)self, 1);
    fn_1_216CC(self->inp, index, 4);
    fn_1_165A0((u8 *)self + 0x28);
    self->vtbl = lbl_1_data_51C;
    self->vtbl28 = lbl_1_data_51C + 0x10;
    self->ctrl = M784Player_NewCtrlBase(self, index);
    self->index = index;
    M784Player_InitModel(self, 0xA20006);
    self->hookA = CharModelItemHookGet(GwPlayerConf[self->index].charNo, 0x10, 0);
    self->hookB = CharModelItemHookGet(GwPlayerConf[self->index].charNo, 0x10, 4);
    self->timer = 0;
    {
    f32 tbl[2] = { 90.0f, -90.0f };
    Vec rot = { 0.0f, 0.0f, 0.0f };

    rot.y = tbl[self->index / 4];
    fn_1_166A8((u8 *)self + 0x28, 0);
    M784_SET_CB(self->cb, lbl_1_data_440);
    fn_1_1F3A4((M784MODELREC *)&self->chr, (u16)lbl_1_rodata_830[self->index % 4]);
    self->group = self->index % 4;
    fn_1_1F36C((M784MODELREC *)&self->chr, 2);
    CharEffectLayerSet(2);
    fn_1_1FA30((M784MODELREC *)&self->chr);
    {
        Vec *src = &lbl_1_data_428[self->index / 4];

        self->pos.x = src->x;
        self->pos.y = src->y;
        self->pos.z = src->z;
    }
    self->rot.x = rot.x;
    self->rot.y = rot.y;
    self->rot.z = rot.z;
    }
    self->f44 = 180.0f;
    self->state = 0;
    self->charNo = fn_1_217FC(self->inp);
    fn_1_148E4((struct M784Char_s *)&self->chr, (u32 *)lbl_1_data_408, 8);
    CharMotionDataClose(self->charNo);
    fn_1_14A6C(&self->chr, 0xAA0063, 0.0f, 0.0f, 1);
    M784Player_InitMark(self);
    Hu3DModelHookSet(M784Handle_Id((M784PlayerClass *)self), self->hookA, M784Mdl_Id(self->mdl));
    Hu3DModelCameraSet(M784Mdl_Id(self->mdl), (u16)lbl_1_rodata_830[self->index % 4]);
    switch (self->index / 4) {
    case 0:
        Hu3DModelLayerSet(M784Mdl_Id(self->mdl), 3);
        Hu3DModelAttrSet(M784Mdl_Id(self->mdl), 0x400000);
        break;
    case 1:
        Hu3DModelLayerSet(M784Mdl_Id(self->mdl), 2);
        break;
    }
    Hu3DModelScaleSet(M784Mdl_Id(self->mdl), 0.7f, 0.7f, 0.7f); /* both sides: it follows the switch */
    fn_1_1FE3C((M784MODELREC *)&self->chr, self->hookB, &self->hookPos);
    fn_1_1F0F8((M784MODELREC *)&self->chr, &self->pos);
    fn_1_1F188((M784MODELREC *)&self->chr, &self->rot);
    return self;
}
#pragma cplusplus reset

/* Player controller destructor: deletes the controller, then the base parts. */
#pragma cplusplus on
extern "C" M784PLAYER *fn_1_8724(M784PLAYER *self, s16 del)
{
    if (self != 0) {
        self->vtbl = lbl_1_data_51C;
        self->vtbl28 = lbl_1_data_51C + 0x10;
        if (&self->ctrl != 0) {
            delete (M784CtrlV *)self->ctrl;
        }
        fn_1_165BC((u8 *)self + 0x28, 0);
        fn_1_21734(self->inp, 0);
        fn_1_1AF38(self, 0);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset

static inline f32 M784_HitOfs(void) { return 100.0f; }

/* Hit state: when the timer runs out, spawn the hit effect (up to 3 times), then go to the cool-down state. */
void fn_1_87F0(M784PLAYER *thisP)
{
    u8 done = 0;

    if (thisP->timer > 0) {
        if (--thisP->timer == 0) {
            done = 1;
        }
    }
    if (done) {
        s32 t;
        M784INTVEC *s0 = lbl_1_bss_48;
        M784INTVEC *s1 = s0;
        M784INTVEC *spr = s1;

        t = (s32)SecToFramesF32(0.25f);
        thisP->timer = t;
        if (thisP->state < 3) {
            Vec pos = thisP->pos;
            Vec v2 = { 90.0f, 0.0f, 0.0f };
            s32 pair[2] = { 1, -1 };
            f64 px;
            f64 py;
            f64 pz;

            pz = pos.z;
            py = pos.y + M784_HitOfs();
            px = pos.x + (f32)pair[thisP->index / 4] * M784_HitOfs();
            pos.x = px;
            pos.y = py;
            pos.z = pz;
            fn_1_D2DC(1, lbl_1_rodata_888[0], (Vec *)&thisP->pos);
            fn_1_14A6C(&thisP->chr, 0xAA00B1, 8.0f, 8.0f, 0);
            CharEffectHitCreate((s16)lbl_1_rodata_830[thisP->group], (HuVecF *)&pos, (HuVecF *)&v2);
            thisP->state = thisP->state + 1;
        } else {
            M784_SET_CB(thisP->cb, lbl_1_data_44C);
        }
    }
}

/* Cool-down state: plays the next motion when the timer runs out. */
void fn_1_8A4C(M784PLAYER *thisP)
{
    u8 done = 0;

    if (thisP->timer > 0) {
        if (--thisP->timer == 0) {
            done = 1;
        }
    }
    if (done) {
        fn_1_14A6C(&thisP->chr, 0xB00018, 8.0f, 8.0f, 0);
        M784_SET_CB(thisP->cb, lbl_1_data_458);
    }
}

/* Waits for the motion to finish, then plays the idle motion. */
void fn_1_8B14(M784PLAYER *thisP)
{
    if (fn_1_202DC((M784MODELREC *)&thisP->chr)) {
        if (thisP->index / 4 == 0) {
            Hu3DModelLayerSet(M784Mdl_Id(thisP->mdl), 2);
            Hu3DModelAttrReset(M784Mdl_Id(thisP->mdl), 0x400000);
        }
        fn_1_14A6C(&thisP->chr, 0xAA0065, 0.0f, 0.0f, 0x40000001);
        M784_SET_CB(thisP->cb, lbl_1_data_464);
    }
}

/* Idle state: when the controller reports an input, start the next motion. */
void fn_1_8C0C(M784PLAYER *thisP)
{
    if (fn_1_9D60(thisP, 0.0f, 3.0f)) {
        fn_1_14A6C(&thisP->chr, 0xAA0063, 8.0f, 8.0f, 0x40000001);
        M784_SET_CB(thisP->cb, lbl_1_data_470);
    }
}

/* Per-frame update: runs both controller updates and moves the model to the player's position. */
void fn_1_8CC8(M784PLAYER *thisP)
{
    M784STATE *tmp = GameStatePtr;
    M784STATE *tmp2 = tmp;
    M784STATE *st = tmp2;
    M784ENT *ent = M784_ENT(st, thisP->index);
    M784ROW *row = M784_ROW(st, thisP->group, ent->rowId);

    fn_1_8D64(thisP);
    fn_1_9698(thisP);
    fn_1_1F0F8((M784MODELREC *)&thisP->chr, &thisP->pos);
    fn_1_1F188((M784MODELREC *)&thisP->chr, &thisP->rot);
}

/* ===== Slice 0x8D64-0xBC40: player movement, controllers (human / AI), spot marker, timer wrapper ===== */

extern M784DELEGATE lbl_1_data_47C;
extern M784DELEGATE lbl_1_data_488;
extern M784DELEGATE lbl_1_data_4B0;
extern M784DELEGATE lbl_1_data_4BC;
extern M784DELEGATE lbl_1_data_4C8;
extern M784DELEGATE lbl_1_data_4D4;
extern M784DELEGATE lbl_1_data_4E0;
extern char lbl_1_data_494[];
extern char lbl_1_data_4EC[];
extern u32 lbl_1_rodata_9A0[];
extern u32 lbl_1_rodata_A30[]; /* the six pad buttons a row can ask for */
extern f32 lbl_1_rodata_A48[];
extern f32 lbl_1_bss_98;
extern f32 lbl_1_bss_9C;
extern s32 lbl_1_bss_A0;
extern s32 lbl_1_bss_A4;
extern s32 lbl_1_bss_A8;
extern f32 lbl_1_bss_B0;
extern f32 lbl_1_bss_B4;
extern f32 lbl_1_bss_B8;
extern f32 lbl_1_bss_C0;
extern f32 lbl_1_bss_C4;
extern f32 lbl_1_bss_C8;
extern f32 lbl_1_bss_CC;

static inline f32 M784Ctrl_StickX(M784CTRL *ctrl) { M784CTRL *c = ctrl; return c->sx; }
static inline f32 M784Ctrl_StickY(M784CTRL *ctrl) { M784CTRL *c = ctrl; return c->sy; }
static inline f32 M784Ctrl_SubX(M784CTRL *ctrl) { M784CTRL *c = ctrl; return c->sx2; }
static inline f32 M784Ctrl_SubY(M784CTRL *ctrl) { M784CTRL *c = ctrl; return c->sy2; }
static inline u32 M784Ctrl_Buttons(M784CTRL *ctrl) { M784CTRL *c = ctrl; return c->buttons; }

/* Movement: reads the stick of the controller, turns the model toward it and walks along z (the line of rows). */
void fn_1_8D64(M784PLAYER *thisP)
{
    f32 x = M784Ctrl_StickX(thisP->ctrl);
    f32 y = M784Ctrl_StickY(thisP->ctrl);
    f32 lenA = sqrt(x * x + y * y);
    f32 x2 = M784Ctrl_SubX(thisP->ctrl);
    f32 y2 = M784Ctrl_SubY(thisP->ctrl);
    f32 lenB = sqrt(x2 * x2 + y2 * y2);
    f32 target = 0.0f;
    f32 sqA;
    f32 sqB;
    u8 moved;

    sqA = pow(x, 2.0) + pow(y, 2.0);
    sqB = pow(x2, 2.0) + pow(y2, 2.0);
    moved = 0;
    switch (thisP->index) {
    case 0:
    case 1:
    case 2:
    case 3:
        if (lenA <= 0.4f) {
            if (lenA <= 0.2f) {
                fn_1_14A6C(&thisP->chr, 0xAA0063, 8.0f, 8.0f, 1);
            } else {
                fn_1_14A6C(&thisP->chr, 0xAA0064, 8.0f, 8.0f, 1);
                thisP->rot.y = 180.0 * (atan2(x, -y) / 3.141592653589793);
                target = thisP->pos.z - 9.333333f * y;
                moved = 1;
            }
        } else {
            thisP->rot.y = 180.0 * (atan2(x, -y) / 3.141592653589793);
            fn_1_14A6C(&thisP->chr, 0xAA0065, 8.0f, 8.0f, 1);
            target = thisP->pos.z - 9.333333f * y;
            moved = 1;
        }
        break;
    case 4:
    case 5:
    case 6:
    case 7:
        if (lenB <= 0.4f) {
            if (lenB <= 0.2f) {
                fn_1_14A6C(&thisP->chr, 0xAA0063, 8.0f, 8.0f, 1);
            } else {
                fn_1_14A6C(&thisP->chr, 0xAA0064, 8.0f, 8.0f, 1);
                thisP->rot.y = 180.0 * (atan2(x2, -y2) / 3.141592653589793);
                target = thisP->pos.z - 9.333333f * y2;
                moved = 1;
            }
        } else {
            thisP->rot.y = 180.0 * (atan2(x2, -y2) / 3.141592653589793);
            fn_1_14A6C(&thisP->chr, 0xAA0065, 8.0f, 8.0f, 1);
            target = thisP->pos.z - 9.333333f * y2;
            moved = 1;
        }
        break;
    }
    if (!(target >= 900.0f) && !(target <= -600.0f) && moved) {
        thisP->pos.z = target;
    }
}

/* Idle state of a hit: when the controller presses the row's button, hit the row and start the hit state. */
void fn_1_9698(M784PLAYER *thisP)
{
    u32 button;
    M784STATE *st0 = GameStatePtr;
    M784STATE *st1 = st0;
    M784STATE *st = st1;
    M784INTVEC *s1 = lbl_1_bss_48;
    M784INTVEC *s2 = s1;
    M784INTVEC *spr = s2;
    M784ENT *ent = M784_ENT(st, thisP->index);
    M784ROW *row = M784_ROW(st, thisP->group, ent->rowId);
    Vec rot = { 90.0f, 0.0f, 0.0f };
    Vec pos = { 0.0f, 0.0f, 0.0f };

    pos.x = row->pos.x;
    pos.y = 100.0f;
    pos.z = row->pos.z;
    if (ent->hit == 0 || row->active == 0) {
        return;
    }
    {
        f32 ry;

        button = row->button;
        ry = 90.0f;
        if (thisP->index >= 4) {
            ry = 270.0f;
        }
        if (button & M784Ctrl_Buttons(thisP->ctrl)) {
            thisP->rot.y = ry;
            fn_1_D2DC(1, lbl_1_rodata_888[thisP->group], (Vec *)&thisP->pos);
            fn_1_14A6C(&thisP->chr, 0xAA00B1, 8.0f, 8.0f, 0);
            CharEffectHitCreate((s16)lbl_1_rodata_830[thisP->group], (HuVecF *)&pos, (HuVecF *)&rot);
            if (st->count[thisP->group] - 1 != 0) {
                row->timer--;
                row->active--;
                if (row->active == 0) {
                    st->count[thisP->group]--;
                    st->flag[thisP->group]--;
                }
            } else {
                row->timer--;
                if (row->timer == 0) {
                    printf(lbl_1_data_494, thisP->group);
                    st->flag[thisP->group]--;
                    st->lastRow[thisP->group] = ent->rowId;
                }
            }
            M784_SET_CB(thisP->cb, lbl_1_data_488);
        }
    }
}

/* Waits for the idle motion to finish (the group's win pose), then returns to the idle state. */
void fn_1_95AC(M784PLAYER *thisP)
{
    if (fn_1_9D60(thisP, 0.0f, 3.0f)) {
        fn_1_14A6C(&thisP->chr, 0xB00000, 8.0f, 8.0f, 1);
        {
            M784STATE *st0 = GameStatePtr;
            M784STATE *st1 = st0;
            M784STATE *st = st1;

            st->landed++;
        }
        M784_SET_CB(thisP->cb, lbl_1_data_47C);
    }
}

void fn_1_996C(M784PLAYER *thisP)
{
    if (fn_1_202DC((M784MODELREC *)&thisP->chr)) {
        fn_1_14A6C(&thisP->chr, 0xAA0063, 8.0f, 8.0f, 0x40000001);
        M784_SET_CB(thisP->cb, lbl_1_data_4B0);
    }
}

void fn_1_9A10(void)
{
}

/* Per-frame tick (vtable 0x0C): runs the state delegate, polls the controller, refreshes the hook position. */
#pragma cplusplus on
extern "C" void fn_1_9A14(register M784PLAYER *self)
{
    M784CtrlV *c;

    if (__ptmf_test(&self->cb)) {
        asm {
            mr r3, self
            addi r12, self, 0x7C
            bl __ptmf_scall
            nop
        }
    }
    c = (M784CtrlV *)self->ctrl;
    c->update(self);
    fn_1_1FE3C((M784MODELREC *)&self->chr, self->hookB, &self->hookPos);
}
#pragma cplusplus reset

/* Message handler (vtable 0x10 slot via thunk A100). */
void fn_1_9A90(M784PLAYER *thisP, M784MSG *msg)
{
    M784STATE *st;
    s32 t;
    s32 t2;
    M784STATE *st0;
    M784STATE *st1;
    M784ENT *ent;
    Vec v;

    st0 = GameStatePtr;
    st1 = st0;
    st = st1;
    ent = M784_ENT(st, thisP->index);

    switch (msg->type) {
    case 0:
        if (thisP->group == 0) {
            t = (s32)SecToFramesF32(0.5f);
            thisP->timer = t;
            M784_SET_CB(thisP->cb, lbl_1_data_4BC);
        } else {
            t2 = (s32)SecToFramesF32(0.5f);
            thisP->timer = t2;
            fn_1_14A6C(&thisP->chr, 0xAA0063, 0.0f, 0.0f, 0x40000001);
            M784_SET_CB(thisP->cb, lbl_1_data_4C8);
        }
        break;
    case 3:
        M784_SET_CB(thisP->cb, lbl_1_data_4D4);
        break;
    case 4: {
        CharModelHookDustCreate(thisP->charNo, thisP->hookA);
        fn_1_1FE3C((M784MODELREC *)&thisP->chr, thisP->hookA, &v);
        CharEffectSmokeCreate((s16)lbl_1_rodata_830[thisP->group], (HuVecF *)&v);
        fn_1_14A6C(&thisP->chr, 0xAA0065, 8.0f, 8.0f, 1);
        M784_SET_CB(thisP->cb, lbl_1_data_4E0);
        break;
    }
    case 6:
        if (ent->unk25[0] != 0) {
            printf(lbl_1_data_4EC, thisP->index);
            fn_1_14A6C(&thisP->chr, 0xB0001F, 8.0f, 8.0f, 0);
        } else {
            fn_1_14A6C(&thisP->chr, 0xAA0031, 8.0f, 8.0f, 0);
        }
        /* no break: falls through the three unhandled messages below */
    case 1:
        (void)0; // MATCH HACK
    case 2:
        (void)0; // MATCH HACK
    case 5:
        (void)0; // MATCH HACK
    }
}

/* Absolute value helper; it returns a double, so each use copies the float result once more. */
static inline f64 M784_Abs(f32 x) { return fabsf(x); }

u8 fn_1_9D60(M784PLAYER *thisP, f32 target, f32 step)
{
    f32 d = target - thisP->rot.y;
    f32 wrapped;

    if (M784_Abs(d) <= step) {
        thisP->rot.y = target;
        fn_1_1F188((M784MODELREC *)&thisP->chr, &thisP->rot);
        return 1;
    }
    wrapped = 360.0f + target - thisP->rot.y;
    if (M784_Abs(wrapped) <= step) {
        thisP->rot.y = target;
        fn_1_1F188((M784MODELREC *)&thisP->chr, &thisP->rot);
        return 1;
    }
    if (thisP->rot.y >= 180.0f || thisP->rot.y < 0.0f) {
        thisP->rot.y += step;
    } else if (thisP->rot.y < 180.0f || thisP->rot.y >= 360.0f) {
        thisP->rot.y -= step;
    }
    fn_1_1F188((M784MODELREC *)&thisP->chr, &thisP->rot);
    return 0;
}

/* Holder of a controller pointer: deletes the controller, then itself. */
typedef struct M784CtrlHolder_s {
    M784CTRL *ctrl;
} M784CTRLHOLDER;

#pragma auto_inline off
#pragma cplusplus on
extern "C" M784CTRLHOLDER *fn_1_9F44(M784CTRLHOLDER *self, s16 del)
{
    if (self != 0) {
        delete (M784CtrlV *)self->ctrl;
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus off
#pragma auto_inline reset

extern Vec lbl_1_data_428[];
extern f32 fn_1_6008(s32 n);
extern f64 fn_1_5FF4(f64 sec);

/* Static initializer: frame counts and the two start positions (x = -140 / 140, z = 400). */
void fn_1_9FC0(void)
{
    lbl_1_bss_98 = 0.27240694f;
    lbl_1_bss_9C = 100.0f;
    lbl_1_bss_A0 = SecToFrames(2);
    lbl_1_bss_A4 = (s32)SecToFramesF(3.5);
    lbl_1_bss_A8 = (s32)SecToFramesF(3.5);
    lbl_1_data_428[0].x = -140.0f;
    lbl_1_data_428[0].y = 0.0f;
    lbl_1_data_428[0].z = 400.0f;
    lbl_1_data_428[1].x = 140.0f;
    lbl_1_data_428[1].y = 0.0f;
    lbl_1_data_428[1].z = 400.0f;
}

asm void fn_1_A100(void)
{
    nofralloc
    subi r3, r3, 0x28
    b fn_1_9A90
}

asm void fn_1_A108(void)
{
    nofralloc
    subi r3, r3, 0x28
    b fn_1_8724
}

/* Sprite load (no lock). */
ANIMDATA *fn_1_A110(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    return anim;
}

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

extern u8 lbl_1_data_540[];

M784SPOT *fn_1_A154(M784SPOT *thisP, s32 index)
{
    M784SPOT *self = thisP;
    M784STATE *st;
    s32 cam;
    M784MODELREC *rec;
    M784MODELREC *rec2;

    fn_1_1AE5C((struct M784Obj_s *)self, 2);
    fn_1_1D3F0((struct M784Hook_s *)&self->sub10);
    self->vtbl = lbl_1_data_68;
    self->vtbl14 = lbl_1_data_68 + 0x10;
    thisP->vtbl = lbl_1_data_540;
    thisP->vtbl14 = lbl_1_data_540 + 0x10;
    thisP->anim = fn_1_A110(0xA20013);
    st = StateGetCast();
    thisP->index = index;
    cam = st->ent[thisP->index].camIdx;
    rec = (M784MODELREC *)thisP;
    if (rec != 0) {
        rec = (M784MODELREC *)((u8 *)rec + 0x10);
    }
    /* MATCH HACK */
    Hu3DModelCameraSet(M784Mdl_Id(rec = rec), (u16)lbl_1_rodata_9A0[cam]); // MATCH HACK
    rec2 = (M784MODELREC *)thisP;
    if (rec2 != 0) {
        rec2 = (M784MODELREC *)((u8 *)rec2 + 0x10);
    }
    Hu3DModelLayerSet(M784Mdl_Id(rec2 = rec2), 1); // MATCH HACK
    return thisP;
}

/* Spot marker destructor. */
M784SPOT *fn_1_A2A4(M784SPOT *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_540;
        thisP->vtbl14 = lbl_1_data_540 + 0x10;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_68;
            thisP->vtbl14 = lbl_1_data_68 + 0x10;
            fn_1_1D444((struct M784Hook_s *)&thisP->sub10, 0);
            fn_1_1AF38(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Tick: follows the entity (second position), one unit above. */
void fn_1_A348(M784SPOT *thisP)
{
    M784STATE *st;
    M784STATE *st0;
    M784STATE *st1;
    Vec *src;

    st0 = GameStatePtr;
    st1 = st0;
    st = st1;
    src = (Vec *)((u8 *)st + 0x2C + thisP->index * 0x28);

    thisP->pos.x = src->x;
    thisP->pos.y = src->y;
    thisP->pos.z = src->z;
    thisP->pos.y += 1.0f;
}

/* Draw: a flat tinted quad of half-size bss_B8 at the stored position. cam is the camera matrix. */
void fn_1_A3C8(M784SPOT *thisP, Mtx cam)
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
        GXColor color = { 0x00, 0x00, 0x20, 0x60 };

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
        GXWGFifo.f32 = -lbl_1_bss_B8;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = lbl_1_bss_B8;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = lbl_1_bss_B8;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = lbl_1_bss_B8;
        GXWGFifo.f32 = 1.0f;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = lbl_1_bss_B8;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = -lbl_1_bss_B8;
        GXWGFifo.f32 = 1.0f;
        GXWGFifo.f32 = 1.0f;
        GXWGFifo.f32 = -lbl_1_bss_B8;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = -lbl_1_bss_B8;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = 1.0f;
    }
}

/* Static initializer for the spot constants (the last one is the quad half-size). */
void fn_1_A7F8(void)
{
    lbl_1_bss_B0 = 0.27240694f;
    lbl_1_bss_B4 = 100.0f;
    lbl_1_bss_B8 = 40.0f;
}

asm void fn_1_A844(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_A3C8
}

asm void fn_1_A84C(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_A2A4
}

extern M784CTRLVTBL lbl_1_data_5E4;
extern M784CTRLVTBL lbl_1_data_5D0;
extern M784CTRLVTBL lbl_1_data_5BC;
extern M784DELEGATE lbl_1_data_568;
extern M784DELEGATE lbl_1_data_574;
extern M784DELEGATE lbl_1_data_580;
extern M784DELEGATE lbl_1_data_58C;
extern M784DELEGATE lbl_1_data_598;
extern M784DELEGATE lbl_1_data_5A4;
extern M784DELEGATE lbl_1_data_5B0;
extern u8 lbl_1_data_628[];
extern M784DELEGATE lbl_1_data_5F8;
extern M784DELEGATE lbl_1_data_604;
extern M784DELEGATE lbl_1_data_610;
extern M784DELEGATE lbl_1_data_61C;
extern f32 fn_1_21E34(void *inp);
extern f32 fn_1_21EFC(void *inp);
extern f32 fn_1_21FC4(void *inp);
extern f32 fn_1_2208C(void *inp);
extern s32 fn_1_21CD4(void *inp);
void fn_1_B66C(M784CTRL *thisP);

/* Controller base: clears the stick values. */
M784CTRL *fn_1_A854(M784CTRL *thisP)
{
    fn_1_165A0(thisP);
    thisP->vtbl = &lbl_1_data_5E4;
    thisP->sx = 0.0f;
    thisP->sy = 0.0f;
    thisP->sx2 = 0.0f;
    thisP->sy2 = 0.0f;
    thisP->target = 0;
    fn_1_166A8(thisP, 0);
    return thisP;
}

M784CTRL *fn_1_A8E8(M784CTRL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = &lbl_1_data_5E4;
        fn_1_165BC(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_A94C(void)
{
}

/* Human controller (0x2C). */
M784CTRL *fn_1_A950(M784CTRL *thisP, s32 index, s32 group)
{
    M784CTRL *base = thisP;

    fn_1_A854(base);
    thisP->vtbl = &lbl_1_data_5D0;
    thisP->index = index;
    thisP->group = group;
    thisP->active = 0;
    return thisP;
}

M784CTRL *fn_1_AA1C(M784CTRL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = &lbl_1_data_5D0;
        if (thisP != 0) {
            thisP->vtbl = &lbl_1_data_5E4;
            fn_1_165BC(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Human controller update: copies the stick, sub stick and buttons of the player's pad. */
void fn_1_AA94(M784CTRL *thisP, M784PLAYER *player)
{
    thisP->sx = fn_1_21E34(player->inp);
    thisP->sy = fn_1_21EFC(player->inp);
    thisP->sx2 = fn_1_21FC4(player->inp);
    thisP->sy2 = fn_1_2208C(player->inp);
    thisP->buttons = fn_1_21CD4(player->inp);
}

/* AI controller (0x50): level is the COM skill, index the player, group = index % 4. */
M784CTRL *fn_1_AB04(M784CTRL *thisP, s32 level, s32 index, s32 group)
{
    M784CTRL *base = thisP;
    s32 t;

    fn_1_A854(base);
    thisP->vtbl = &lbl_1_data_5BC;
    thisP->level = level;
    thisP->rnd = RandNext() % 2;
    thisP->timer = 0;
    fn_1_166A8(thisP, 0);
    thisP->index = index;
    thisP->group = group;
    thisP->active = 1;
    t = (s32)SecToFramesF32(1.0f);
    thisP->timer = t;
    thisP->buttons = 0;
    thisP->sy = 0.0f;
    thisP->sy2 = 0.0f;
    thisP->tpos.x = 0.0f;
    thisP->tpos.y = 0.0f;
    thisP->tpos.z = 0.0f;
    M784_SET_CB(thisP->cb, lbl_1_data_568);
    return thisP;
}

M784CTRL *fn_1_ACC0(M784CTRL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = &lbl_1_data_5BC;
        if (thisP != 0) {
            thisP->vtbl = &lbl_1_data_5E4;
            fn_1_165BC(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* AI tick (vtable 0x10): runs the state delegate. */
void fn_1_AD38(register M784CTRL *thisP)
{
    if (__ptmf_test(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x44
            bl __ptmf_scall
            nop
        }
    }
}

void fn_1_AD80(M784CTRL *thisP)
{
    M784_SET_CB(thisP->cb, lbl_1_data_574);
}

/* AI state: picks the closest still-active row of its side (rows index/4, +2, +4) as the walk target. */
void fn_1_ADC4(M784CTRL *thisP)
{
    M784STATE *st;
    M784ENT *ent;
    Vec epos;
    f32 best;
    s32 start;
    M784STATE *st0;
    M784STATE *st1;
    s32 i;

    st0 = GameStatePtr;
    st1 = st0;
    st = st1;
    ent = M784_ENT(st, thisP->index);
    epos = ent->pos;
    best = 10000.0f;
    start = thisP->index / 4;

    for (i = start; i < 6; i += 2) {
        M784ROW *row = M784_ROW(st, thisP->group, i);

        if (row->active != 0) {
            Vec rp = row->pos;
            f64 z = rp.z;
            f32 dist;

            rp.x = 0.0f;
            rp.y = 0.0f;
            rp.z = z;
            dist = sqrt(PSVECSquareDistance(&epos, &rp));
            if (best > dist) {
                thisP->target = i;
                best = dist;
                thisP->tpos.x = rp.x;
                thisP->tpos.y = rp.y;
                thisP->tpos.z = rp.z;
            }
        }
    }
    M784_SET_CB(thisP->cb, lbl_1_data_580);
}

/* AI state: walks along z toward the target row; within 10 units it stops and goes to the press state. */
void fn_1_B0BC(M784CTRL *thisP)
{
    M784STATE *st;
    M784STATE *st0;
    M784STATE *st1;
    M784ENT *ent;
    Vec epos;
    u8 first;
    f32 dir;
    f32 dist;
    f64 z;

    st0 = GameStatePtr;
    st1 = st0;
    st = st1;
    ent = M784_ENT(st, thisP->index);
    epos = ent->pos;
    first = 0;
    dir = 0.0f;
    z = epos.z;

    epos.x = 0.0f;
    epos.y = 0.0f;
    epos.z = z;
    dist = sqrt(PSVECSquareDistance(&epos, &thisP->tpos));
    if (thisP->index <= 3) {
        first = 1;
    } else {
        first = 0;
    }
    if (thisP->tpos.z >= epos.z) {
        dir = -0.8f;
    } else {
        dir = 0.8f;
    }
    if (first) {
        thisP->sy = dir;
    } else {
        thisP->sy2 = dir;
    }
    if (dist <= 10.0f) {
        if (first) {
            thisP->sy = 0.0f;
        } else {
            thisP->sy2 = 0.0f;
        }
        M784_SET_CB(thisP->cb, lbl_1_data_58C);
    }
}

/* AI state: once the timer runs out, press the row button (or a random wrong one), then wait again. */
void fn_1_B3DC(M784CTRL *thisP)
{
    M784STATE *st;
    M784ENT *ent;
    M784ROW *row;
    u8 fire;
    s32 t;
    M784STATE *st0 = GameStatePtr;
    M784STATE *st1 = st0;

    st = st1;
    ent = M784_ENT(st, thisP->index);
    row = M784_ROW(st, thisP->group, thisP->target);
    thisP->buttons = 0;
    fire = 0;
    if (thisP->timer > 0) {
        if (--thisP->timer == 0) {
            fire = 1;
        }
    }
    if (fire) {
        if ((f32)(RandNext() % 100) >= lbl_1_rodata_A48[thisP->level]) {
            thisP->buttons = row->button;
        } else {
            thisP->buttons = lbl_1_rodata_A30[RandNext() % 6];
        }
        if (row->active == 0) {
            M784_SET_CB(thisP->cb, lbl_1_data_598);
        }
        t = (s32)SecToFramesF32(0.3f);
        thisP->timer = t;
    }
}

/* AI message handler: 3 picks a new row and restarts the walk, 4 stops. */
void fn_1_B5A0(M784CTRL *thisP, M784MSG *msg)
{
    switch (msg->type) {
    case 3:
        fn_1_B66C(thisP);
        M784_SET_CB(thisP->cb, lbl_1_data_5A4);
        break;
    case 4:
        M784_SET_CB(thisP->cb, lbl_1_data_5B0);
        break;
    }
}

/* Picks one of the two rows of its side at random and stores it as the walk target. */
void fn_1_B66C(M784CTRL *thisP)
{
    M784STATE *st;
    s32 base;
    M784STATE *st0;
    M784STATE *st1;
    s32 i;
    M784ROW *row;
    Vec p;
    f64 z;

    st0 = GameStatePtr;
    st1 = st0;
    st = st1;
    base = thisP->index / 4;
    i = base + (RandNext() % 2) * 2;
    row = M784_ROW(st, thisP->group, i);
    p = row->pos;
    z = p.z;

    p.x = 0.0f;
    p.y = 0.0f;
    p.z = z;
    thisP->target = i;
    thisP->tpos.x = p.x;
    thisP->tpos.y = p.y;
    thisP->tpos.z = p.z;
}

void fn_1_B760(void)
{
}

void fn_1_B764(void)
{
    lbl_1_bss_C0 = 0.27240694f;
    lbl_1_bss_C4 = 100.0f;
}

/* Timer wrapper (0x2C): owns a 0x708 frame MgTimer that is switched on 270 (elapsed units) after the start. */
M784TIMER *fn_1_B798(M784TIMER *thisP)
{
    M784TIMER *t;

    fn_1_165A0(thisP);
    t = (M784TIMER *)((u8 *)thisP + 4);
    if (t != 0) {
        t = (M784TIMER *)((u8 *)t - 4);
    }
    TimerObjPtr = t;
    fn_1_1AE5C((struct M784Obj_s *)((u8 *)thisP + 4), 0);
    thisP->vtbl = lbl_1_data_628;
    thisP->vtbl0C = lbl_1_data_628 + 0x10;
    thisP->started = 0;
    thisP->unk19 = 0;
    thisP->elapsed = 0.0f;
    fn_1_166A8(thisP, 0);
    thisP->timer = MgTimerCreate(0);
    MgTimerParamSet(thisP->timer, 0x708, 0, 0);
    MgTimerBackColorSet(thisP->timer, 0, 0, 0);
    M784_SET_CB(thisP->cb, lbl_1_data_5F8);
    return thisP;
}

M784TIMER *fn_1_B8B0(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_628;
        thisP->vtbl0C = lbl_1_data_628 + 0x10;
        MgTimerKill(thisP->timer);
        fn_1_1AF38((u8 *)thisP + 4, 0);
        if ((u8 *)thisP + 4 != 0) {
            TimerObjPtr = NULL;
        }
        fn_1_165BC(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_B954(register M784TIMER *thisP)
{
    if (__ptmf_test(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x20
            bl __ptmf_scall
            nop
        }
    }
}

void fn_1_B99C(M784TIMER *thisP)
{
    thisP->started = 0;
    thisP->unk19 = 1;
}

/* True once the MgTimer has run out and the wrapper has started it. */
u8 Timer_DoneCheck(M784TIMER *thisP)
{
    u8 ret = 0;

    if (MgTimerDoneCheck(thisP->timer) && thisP->started) {
        ret = 1;
    }
    return ret;
}

void fn_1_BA08(void)
{
}

/* Timer state: counts elapsed up by 1/60 per call; at 270 it starts the MgTimer. */
void fn_1_BA0C(M784TIMER *thisP)
{
    thisP->elapsed += 0.016666666666666666;
    if (thisP->elapsed >= 270.0f && !thisP->started) {
        thisP->started = 1;
        MgTimerModeOnSet(thisP->timer, 1);
    }
}

/* Timer state: stops the MgTimer once (when it was started), then goes back to the idle state. */
void fn_1_BA8C(M784TIMER *thisP)
{
    if (thisP->started) {
        if (thisP->timer->stopF == 0) {
            thisP->timer->stopF = 1;
            thisP->timer->mode = 1;
        }
    }
    M784_SET_CB(thisP->cb, lbl_1_data_604);
}

/* Timer message handler: 3 enters the counting state, 4 the stop state. */
void fn_1_BB04(M784TIMER *thisP, M784MSG *msg)
{
    switch (msg->type) {
    case 3:
        thisP->started = 0;
        thisP->unk19 = 1;
        M784_SET_CB(thisP->cb, lbl_1_data_610);
        break;
    case 4:
        M784_SET_CB(thisP->cb, lbl_1_data_61C);
        break;
    }
}

/* Timer base release: clears the singleton. */
M784TIMER *fn_1_BBB0(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        TimerObjPtr = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_BC0C(void)
{
    lbl_1_bss_C8 = 0.27240694f;
    lbl_1_bss_CC = 100.0f;
}

/* ---- Slice 0xBC40-0xEA10: viewport / camera / positional sound helpers (same code as m782DLL) ---- */

asm void fn_1_BC40(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_B954
}

asm void fn_1_BC48(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_B8B0
}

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

extern M784SNDVIEW lbl_1_data_650[16];
extern M784RANGE lbl_1_data_710;
extern f32 lbl_1_data_72C[16];

#pragma dont_inline off
/* First camera whose bit is set in mask. */
HU3D_CAMERA *fn_1_BC50(u16 mask)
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

M784SNDVIEW *fn_1_BCB4(u16 mask)
{
    s32 i;
    M784SNDVIEW *v;

    v = lbl_1_data_650;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_650;
}

/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */
f32 fn_1_BD18(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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
s16 fn_1_BE6C(f32 dist)
{
    M784RANGE *r = &lbl_1_data_710;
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
    v = (f32)r->lo + t * (f32)(r->hi - r->lo);
    return v;
}

/* Maps a -1..1 screen position to lo..hi, clamped. */
s16 fn_1_BF60(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}

s32 fn_1_C050(s32 id)
{
    return HuAudFXPlay(id);
}

void fn_1_C078(s32 id)
{
    HuAudFXStop(id);
}

/* Sets the distance range table (data_710). */
void fn_1_C0A0(s32 lo, s32 hi, f32 far, f32 near)
{
    M784RANGE *r = &lbl_1_data_710;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}

void fn_1_C0CC(void)
{
}

/* Sets the view entries of every camera bit in mask. */
void fn_1_C0D0(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M784SNDVIEW *v;
    s32 i;

    v = lbl_1_data_650;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}

/* View layouts by player count / split mode. */
void fn_1_C130(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_C0D0(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_C0D0(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_C0D0(1, 0x30, 0x40, 0.59999996f);
        fn_1_C0D0(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_C0D0(5, 0x30, 0x40, 1.2f);
        fn_1_C0D0(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_C0D0(1, 0x30, 0x38, 0.29999998f);
        fn_1_C0D0(2, 0x38, 0x40, 0.29999998f);
        fn_1_C0D0(4, 0x40, 0x48, 0.29999998f);
        fn_1_C0D0(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}

/* Volume of a sound for a position seen by the cameras in mask. */
s16 fn_1_C558(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_BC50(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_BE6C(PSVECMag(&d));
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

s16 fn_1_C6DC(u16 mask, Vec *pos)
{
    M784SNDVIEW *view = fn_1_BCB4(mask);
    Vec out;

    M784_Proj(pos, &out, fn_1_BC50(mask), view);
    return fn_1_BF60(&out.x, (s32 *)view);
}

/* Volume and pan of a sound at a position, written to *vol and *pan. */
void fn_1_C974(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M784SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_BCB4(mask);
    dist = M784_Proj(pos, &out, fn_1_BC50(mask), view);
    *vol = (s16)fn_1_BE6C(dist);
    *pan = fn_1_BF60(&out.x, (s32 *)view);
}

void fn_1_CD54(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_C6DC(mask, pos));
}

void fn_1_D014(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_C6DC(mask, pos), delay);
}

#pragma cplusplus on
namespace std {
namespace __fn_1_D2DC {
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
extern "C" CameraSoundParam lbl_1_data_650[16];
extern "C" SoundVolumeCurve lbl_1_data_710;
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
    CameraSoundParam *param = lbl_1_data_650;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_650;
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
    SoundVolumeCurve *param = &lbl_1_data_710;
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
extern "C" void fn_1_D2DC(u16 mask, s32 id, const Vec *source)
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
namespace __fn_1_D6D4 {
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
extern "C" CameraSoundParam lbl_1_data_650[16];
extern "C" SoundVolumeCurve lbl_1_data_710;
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
    CameraSoundParam *param = lbl_1_data_650;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_650;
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
    SoundVolumeCurve *param = &lbl_1_data_710;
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
extern "C" void fn_1_D6D4(u16 mask, s32 id, const Vec *source, u16 delay)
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

s16 fn_1_DAD4(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_C6DC(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}

void fn_1_DDA4(u16 mask, s32 charNo, Vec *pos)
{
    CharModelVoicePanSet(charNo, fn_1_C6DC(mask, pos));
}

s32 fn_1_E064(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_BC50(mask);
    Vec d;
    s16 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_BE6C(PSVECMag(&d));
    return HuAudFXVolSet(id, (s32)vol) == 0;
}

void fn_1_E204(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_BC50(mask);
    Vec d;
    s16 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_BE6C(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, (s32)vol);
}

/* Pan and volume of a character voice at a position. */
#pragma cplusplus on
namespace std {
namespace __fn_1_E39C {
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
extern "C" CameraSoundParam lbl_1_data_650[16];
extern "C" SoundVolumeCurve lbl_1_data_710;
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
    CameraSoundParam *param = lbl_1_data_650;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_650;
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
    SoundVolumeCurve *param = &lbl_1_data_710;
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
extern "C" void fn_1_E39C(u16 mask, s32 character, const Vec *source)
{
    CharModelVoicePanSet(character, soundPanAt(mask, source));
    CharModelVoiceVolSet(character, soundVolumeAt(mask, source));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
s32 fn_1_E7E8(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}

#pragma dont_inline off
/* Remembers each camera's fov, then blanks and kills the cameras of mask. */
void fn_1_E820(u16 mask)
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
                lbl_1_data_72C[i] = fov;
            }
        }
        i++;
        bit <<= 1;
    }
    Hu3DCameraViewportSet(mask, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(mask, 0, 0, 0, 0);
    Hu3DCameraKill(mask);
}

/* Restores the saved fov of the cameras of mask (when they have none) and sets their aspect. */
void fn_1_E944(u16 mask, f32 aspect)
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
                fov = lbl_1_data_72C[i];
            }
            Hu3DCameraPerspectiveSet(bit, fov, near, far, aspect);
        }
        i++;
        bit <<= 1;
    }
}

/* ---- Slice 0xEA10-0x1186C: split-screen layout, sprite cache (std::map), operator new heap, delegate thunks ---- */
#pragma dont_inline on

extern u16 lbl_1_data_720;
extern s32 lbl_1_data_724;
extern f32 lbl_1_data_728;
extern f32 lbl_1_data_72C[16];
extern u16 lbl_1_bss_D0;
extern char lbl_1_data_770[];
extern char lbl_1_data_78B[];
extern char lbl_1_data_7A8[];
extern char lbl_1_data_7B4[];
extern char lbl_1_data_7BC[];
extern s32 lbl_1_rodata_748;
extern s32 lbl_1_rodata_C18;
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

extern OPHEAP *lbl_1_bss_E0;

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

extern SPRCACHE *lbl_1_bss_D8;

typedef struct M784Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M784LOOK;

extern void fn_1_11B8C(M784LOOK *look, Vec *x, Vec *y, Vec *z);

extern void fn_1_ECC0(u16 mask, s32 x0, s32 x1, s32 y0, s32 y1);
extern void fn_1_F884(s32 *xs, s32 *ys, s32 nx, s32 ny);
extern f32 fn_1_F610(f32 h, f32 w);
extern void fn_1_F544(s32 on);
extern void fn_1_F5BC(u16 mask);
extern void fn_1_F5DC(u16 mask);
extern void fn_1_F600(f32 v);
#pragma dont_inline off
/* Fits a 4:3 box: if the span a..b is too narrow for the height, widens it (returns the stored aspect). */
f32 fn_1_EA10(f32 y0, f32 y1, f32 *a, f32 *b)
{
    f32 h = y1 - y0;
    f32 w = *b - *a;

    if (480.0f * h > 640.0f * w) {
        w = (480.0f * h) / 640.0f - w;
        *a = *a - w / 2;
        *b = *b + w / 2;
        return lbl_1_data_728;
    }
    return fn_1_F610(h, w);
}

/* max(0, m - a) */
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
void fn_1_EB24(f32 *a, f32 *b, f32 total, f32 m)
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
void fn_1_ECC0(u16 mask, s32 x0, s32 x1, s32 y0, s32 y1)
{
    f32 wf;
    f32 hf;
    f32 aspect;
    f32 x0f;
    f32 x1f;
    f32 y0f;
    f32 y1f;

    if (x1 <= x0 || y1 <= y0 || x1 <= 0 || y1 <= 0 || x0 >= 640 || y0 >= 480) {
        fn_1_E820(mask);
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
    aspect = lbl_1_data_728;
    if ((lbl_1_data_720 & mask) != 0) {
        fn_1_EB24(&x0f, &x1f, 640.0f, 17.777779f);
        fn_1_EB24(&y0f, &y1f, 480.0f, 40.0f);
    }
    if ((lbl_1_bss_D0 & mask) != 0) {
        aspect = fn_1_EA10(x0f, x1f, &y0f, &y1f);
    }
    Hu3DCameraViewportSet(mask, x0f, y0f, x1f - x0f, y1f - y0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(mask, x0, y0, (u32)wf, (u32)hf);
    fn_1_E944(mask, aspect);
}
#pragma dont_inline on

void fn_1_F444(s32 mode)
{
    fn_1_F714(2);
    switch (mode) {
    case 0:
        fn_1_F544(1);
        fn_1_F600(2.057143f);
        fn_1_F5BC(1);
        fn_1_F5DC(2);
        break;
    case 1:
        fn_1_F544(1);
        fn_1_F600(0.6333333f);
        fn_1_F5BC(1);
        fn_1_F5DC(2);
        break;
    case 2:
        fn_1_F544(1);
        fn_1_F600(1.0857143f);
        fn_1_F5BC(1);
        fn_1_F5DC(14);
        break;
    case 3:
        fn_1_F544(0);
        fn_1_F600(0.3f);
        fn_1_F5BC(1);
        fn_1_F5DC(14);
        break;
    }
}

void fn_1_F544(s32 on)
{
    s32 v;

    if (on != 0) {
        v = 0xFFFF;
    } else {
        v = 0;
    }
    lbl_1_data_720 = v;
}

void fn_1_F580(s32 on)
{
    s32 v;

    if (on != 0) {
        v = 0xFFFF;
    } else {
        v = 0;
    }
    lbl_1_bss_D0 = v;
}

void fn_1_F5BC(u16 mask)
{
    lbl_1_bss_D0 |= mask;
}

void fn_1_F5DC(u16 mask)
{
    lbl_1_bss_D0 &= ~mask;
}

void fn_1_F600(f32 v)
{
    lbl_1_data_728 = v;
}

f32 fn_1_F610(f32 h, f32 w)
{
    return (276480.0f * h) / (307200.0f * w);
}

/* Calls fn_1_ECC0 for every cell of the (nx+1) x (ny+1) grid cut by the xs / ys split lines. */
void fn_1_F638(s32 *xs, s32 *ys, s32 nx, s32 ny)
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

            fn_1_ECC0(mask, x0, x1, y0, y1);
            if (++n >= 16) {
                return;
            }
            mask <<= 1;
        }
    }
}

void fn_1_F714(s32 v)
{
    lbl_1_data_724 = v;
}

s32 fn_1_F724(void)
{
    return lbl_1_data_724;
}

typedef struct ZeroV_s {
    s32 v;
} ZEROV;

void fn_1_F734(s32 x)
{
    ZEROV zero = { 0 };

    fn_1_F884(&x, &zero.v, 1, 0);
}

void fn_1_F778(s32 y)
{
    ZEROV zero = { 0 };

    fn_1_F884(&zero.v, &y, 0, 1);
}

void fn_1_F7BC(s32 w, s32 h)
{
    fn_1_F884(&w, &h, 1, 1);
}

void fn_1_F7F4(s32 *xs, s32 nx)
{
    ZEROV zero = { 0 };

    fn_1_F884(xs, &zero.v, nx, 0);
}

#pragma dont_inline on
extern void *fn_1_116E8(OPHEAP *h, u32 n);
extern void fn_1_11548(OPHEAP *h, void *p);
extern OPHEAP *fn_1_114F8(void *mem, s32 size);
extern void fn_1_11088(void);
extern SPRNODE *fn_1_10284(SPRNODE **out, SPRCACHE *m, s32 *key);
extern SPRPAIR *fn_1_1015C(SPRCACHE *m, s32 *key);
extern SPRNODE *fn_1_1083C(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
extern void fn_1_10390(SPRCACHE *m, SPRNODE *n);
extern void fn_1_107FC(SPRCACHE *m, u8 *cmp, u8 *cmp2);
extern void fn_1_10FD0(void *a);
extern void fn_1_10FD4(void *a);
extern void fn_1_11000(void *alloc, void *p);
extern void *fn_1_107F0(SPRCACHE *m);
extern void *fn_1_107F8(void *a);
extern void fn_1_10FD8(void *alloc, void *p, s32 n);
extern void fn_1_10DE4(SPRNODE *x, SPRNODE **root);
extern void fn_1_10EAC(SPRNODE *x, SPRNODE **root);
extern void fn_1_109A4(SPRNODE *x, SPRNODE *root);
extern void fn_1_1162C(OPHEAP *h, HEAPBLK *blk);
extern void fn_1_11670(OPHEAP *h, void *base, s32 size);
extern void *fn_1_11464(OPHEAP *h, HEAPBLK *blk, s32 size);
extern HEAPBLK *fn_1_11750(OPHEAP *h, s32 size);
/* ---- 2D split grid helpers (D6F8 wrapper) ---- */

void fn_1_F83C(s32 *ys, s32 ny)
{
    ZEROV zero = { 0 };

    fn_1_F884(&zero.v, ys, 0, ny);
}

#pragma dont_inline off
void fn_1_F884(s32 *xs, s32 *ys, s32 nx, s32 ny)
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

    half = lbl_1_data_724 / 2;
    rest = lbl_1_data_724 - half;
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
            s32 y1;
            s32 y0;
            s32 x1;
            s32 x0;

            x0 = xe[k * 2];
            x1 = xe[k * 2 + 1];
            y0 = ye[j * 2];
            y1 = ye[j * 2 + 1];
            fn_1_ECC0(bit, x0, x1, y0, y1);
            if (++cnt >= 16) {
                return;
            }
            bit <<= 1;
        }
    }
}
#pragma dont_inline on

/* ---- Sprite cache: lazily creates the map ---- */

#pragma dont_inline off
static SPRNODE **SprRoot(SPRCACHE *m)
{
    return &m->root;
}
#pragma dont_inline on

void fn_1_FA50(void)
{
    SPRCACHE *self;
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m = lbl_1_bss_D8;

    if (m == 0) {
        SPRCACHE *n = OpNew(0x10);
        u8 cmp[2];

        if (n != 0) {
            self = n;

            lbl_1_bss_D8 = self;
            base = self;
            fn_1_107FC(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
SPRCACHE *fn_1_FAD0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_10390(m, *q);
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
void fn_1_FB54(void)
{
    SPRCACHE *t = lbl_1_bss_D8;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_10390(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_D8 = NULL;
        }
        OpDelete(m);
    }
}
#pragma dont_inline on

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
ANIMDATA *fn_1_FBF0(s32 id)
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
    fn_1_10284(&it.n, m, &id);
    cur = it;
    er = SprRoot(m);
    end.n = (SPRNODE *)er;
    if (cur.n != end.n) {
        pr = &cur.n->pair;
        return pr->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    vp = &fn_1_1015C(m, &id)->val;
    *vp = anim;
    HuSprAnimLock(anim);
    return anim;
}
#pragma dont_inline on

void fn_1_FCB0(void)
{
    SPRCACHE *self;
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m = lbl_1_bss_D8;

    if (m == 0) {
        SPRCACHE *n = OpNew(0x10);
        u8 cmp[2];

        if (n != 0) {
            self = n;

            lbl_1_bss_D8 = self;
            base = self;
            fn_1_107FC(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
void fn_1_FD30(void)
{
    SPRCACHE *t = lbl_1_bss_D8;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_10390(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_D8 = NULL;
        }
        OpDelete(m);
    }
}
#pragma dont_inline on

/* Preloads a list of sprite data numbers. */
#pragma dont_inline off
void fn_1_FDCC(s32 *ids, s32 count)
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
        fn_1_10284(&it.n, m2, &k);
        cur = it;
        em = m;
        er = &em->root;
        er2 = er;
        e.n = (SPRNODE *)er2;
        if (cur.n != e.n) {
            pp = &cur.n->pair;
            (void)pp; // MATCH HACK
        } else {
            ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
            ANIMDATA **vp;
            ANIMDATA **vp2;

            m3 = m;
            vp = &fn_1_1015C(m3, &k)->val;
            vp2 = vp;
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}
#pragma dont_inline on

#pragma dont_inline off
ANIMDATA *fn_1_FEBC(s32 id)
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
        SPRCACHE *a = lbl_1_bss_D8;
        SPRCACHE *b = a;

        m = b;
    }
    m2 = m;
    fn_1_10284(&it.n, m2, &k);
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
            ANIMDATA **vp = &fn_1_1015C(m3, &k)->val;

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
namespace __fn_1_FF98 {
struct ANIMDATA {
    s16 bankNum;
    s16 patNum;
    s16 bmpNum;
};
typedef pair<const s32, ANIMDATA *> __anim_entry;
typedef __tree<__anim_entry, __map_compare<s32, __anim_entry> > __anim_map;
extern "C" __iterator fn_1_10284(__anim_map *self, const s32 &key);
extern "C" __anim_entry &fn_1_1015C(__anim_map *self, const s32 &key);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" ANIMDATA *HuSprAnimRead(void *data);
extern "C" void HuSprAnimLock(ANIMDATA *anim);
extern "C" void HuSprTexLoad(ANIMDATA *anim, s16 bmp, s16 texMap, s32 wrapS, s32 wrapT, s32 filter);
struct AnimCache {
    __anim_map entries;
    __iterator find(const s32 &key) { return fn_1_10284(&entries, key); }
    __iterator end() { return entries.end(); }
    ANIMDATA *&operator[](const s32 &key) { return fn_1_1015C(&entries, key).second; }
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
extern "C" void fn_1_FF98(s32 id, s32 bitmap, s32 texMap, s32 wrapS, s32 wrapT)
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
SPRCACHE *fn_1_100E0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_10390(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on

/* Key comparator (std::less<int>). */
#pragma dont_inline off
static u8 SprLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}
#pragma dont_inline on

#pragma dont_inline off
/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1015C {
extern "C" __int_map::node *fn_1_1083C(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_1015C(__int_map *self, const s32 &key)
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
        return fn_1_1083C(self, parent, left, first, __int_pair(key, 0))->value;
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
namespace __fn_1_10284 {
extern "C" __iterator fn_1_10284(__int_map *self, const s32 &key)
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

/* Frees a subtree (post order). The caller checks for null. */
void fn_1_10390(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_10390(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_10390(m, (c)->right);      }      fn_1_11000(fn_1_107F8(m), &(c)->pair);      fn_1_10FD8(fn_1_107F0((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_10390(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_10390(m, (c)->right);      }      fn_1_11000(fn_1_107F8(m), &(c)->pair);      fn_1_10FD8(fn_1_107F0((SPRCACHE *)m), (c), 1);      }      fn_1_107F8(m);      fn_1_107F0((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_10390(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_10390(m, (c)->right);      }      fn_1_11000(fn_1_107F8(m), &(c)->pair);      fn_1_10FD8(fn_1_107F0((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_10390(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_10390(m, (c)->right);      }      fn_1_11000(fn_1_107F8(m), &(c)->pair);      fn_1_10FD8(fn_1_107F0((SPRCACHE *)m), (c), 1);      }      fn_1_107F8(m);      fn_1_107F0((SPRCACHE *)m);      OpDelete(b);      }      fn_1_10FD4(m);      fn_1_10FD0(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_10390(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_10390(m, (c)->right);      }      fn_1_11000(fn_1_107F8(m), &(c)->pair);      fn_1_10FD8(fn_1_107F0((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_10390(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_10390(m, (c)->right);      }      fn_1_11000(fn_1_107F8(m), &(c)->pair);      fn_1_10FD8(fn_1_107F0((SPRCACHE *)m), (c), 1);      }      fn_1_107F8(m);      fn_1_107F0((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_10390(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_10390(m, (c)->right);      }      fn_1_11000(fn_1_107F8(m), &(c)->pair);      fn_1_10FD8(fn_1_107F0((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_10390(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_10390(m, (c)->right);      }      fn_1_11000(fn_1_107F8(m), &(c)->pair);      fn_1_10FD8(fn_1_107F0((SPRCACHE *)m), (c), 1);      }      fn_1_107F8(m);      fn_1_107F0((SPRCACHE *)m);      OpDelete(b);      }      fn_1_10FD4(m);      fn_1_10FD0(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

void *fn_1_107F0(SPRCACHE *m)
{
    return &m->root;
}

void *fn_1_107F8(void *a)
{
    return a;
}

void fn_1_107FC(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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
#pragma dont_inline on
#define SPR_PAR(n) SprParentOf(n)
#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))
#define SPR_RED(n) ((n)->parent & 1)

/* Allocates a node under `parent`, links it and rebalances. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1083C {
extern "C" char lbl_1_data_78B[];
extern "C" void fn_1_109A4(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_770[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_78B> __map_lbl_1_data_78B;
extern "C" __map_lbl_1_data_78B::node *fn_1_1083C(__map_lbl_1_data_78B *self, __map_lbl_1_data_78B::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_770);
    }
    __map_lbl_1_data_78B::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_109A4(added, self->root());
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
/* Red-black insert fixup. */
static u8 SprIsRed(SPRNODE *n)
{
    return (n->parent & 1) != 0;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_109A4 {
extern "C" void fn_1_10EAC(__node_base *p, __node_base *&root);
extern "C" void fn_1_10DE4(__node_base *p, __node_base *&root);
extern "C" void fn_1_109A4(__node_base *p, __node_base *root)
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
                    fn_1_10EAC(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_10DE4(p->parent->parent, root);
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
                    fn_1_10DE4(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_10EAC(p->parent->parent, root);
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
void fn_1_10DE4(SPRNODE *x, SPRNODE **root)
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
void fn_1_10EAC(SPRNODE *x, SPRNODE **root)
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

/* Sprite cache holder release: clears the singleton. */
SPRCACHE *fn_1_10F74(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        lbl_1_bss_D8 = NULL;
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

void fn_1_10FD0(void *a)
{
}

void fn_1_10FD4(void *a)
{
}

/* operator delete(allocator, ptr). */
void fn_1_10FD8(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_11000(void *alloc, void *p)
{
}

/* operator new: heap 0 for mode 0, otherwise heap 2. */
void *fn_1_11004(s32 size)
{
    void *p;

    switch (lbl_1_rodata_C18) {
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
void fn_1_11088(void)
{
    if (lbl_1_bss_E0 == 0) {
        s32 size = lbl_1_rodata_748;
        void *mem;

        switch (lbl_1_rodata_C18) {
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
            void *m1;

            m1 = mem;
            m2 = m1;
            lbl_1_bss_E0 = fn_1_114F8(m2, size);
        }
    }
}

/* ---- ptmf helpers ---- */

#pragma optimization_level 4
/* Delegate is-set test. */
asm s32 __ptmf_test(M784DELEGATE *m)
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

/* Delegate inequality test (0 when adj, vidx and fn all match). C equivalent: return !(a->adj ==
 * b->adj && a->vidx == b->vidx && a->fn == b->fn). */
asm s32 __ptmf_cmpr(M784DELEGATE *a, M784DELEGATE *b)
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

/* Member call thunks. */
asm void fn_1_111C0(void)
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

asm void fn_1_111F4(void)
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

asm void fn_1_11250(void)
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
M784DELEGATE *fn_1_11278(s32 adj, M784DELEGATE *src, M784DELEGATE *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}

/* ---- operator new / delete on the free-list heap ---- */

void *OpNew(u32 size)
{
    void *p;

    if (lbl_1_bss_E0 == 0) {
        fn_1_11088();
    }
    p = fn_1_116E8(lbl_1_bss_E0, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_7A8, lbl_1_data_7B4, 0x20);
    return p;
}

void *fn_1_1131C(u32 size)
{
    void *p;

    if (lbl_1_bss_E0 == 0) {
        fn_1_11088();
    }
    p = fn_1_116E8(lbl_1_bss_E0, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_7A8, lbl_1_data_7B4, 0x20);
    return p;
}

void OpDelete(void *ptr)
{
    lbl_1_bss_E0 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_7BC, lbl_1_data_7B4, 0x26);
    fn_1_11548(lbl_1_bss_E0, ptr);
}

void fn_1_11400(void *ptr)
{
    lbl_1_bss_E0 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_7BC, lbl_1_data_7B4, 0x26);
    fn_1_11548(lbl_1_bss_E0, ptr);
}

/* Takes a block from the free list: splits it when the remainder can hold a header. */
void *fn_1_11464(OPHEAP *h, HEAPBLK *blk, s32 size)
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

OPHEAP *fn_1_114F8(void *mem, s32 size)
{
    OPHEAP *h = mem;

    size -= 0xC;
    fn_1_11670(h, (u8 *)h + 0xC, size);
    return h;
}

/* Frees a block and merges it with free neighbours. */
void fn_1_11548(OPHEAP *h, void *p)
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
        fn_1_1162C(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_1162C(h, blk);
    }
}

/* Unlinks a block from the free list. */
void fn_1_1162C(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}

void fn_1_11670(OPHEAP *h, void *base0, s32 size)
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

void *fn_1_116E8(OPHEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_11464(h, fn_1_11750(h, n), n);
}

/* First fit search of the free list. */
HEAPBLK *fn_1_11750(OPHEAP *h, s32 size)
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

/* ---- Camera look-at helpers (M784LOOK: pos, up, target) ---- */

/* Orbits: pitch around the camera's right axis, then yaw around world Y. */
void fn_1_117A8(M784LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_11B8C(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

#pragma dont_inline reset

/* ===== Slice 0x1186C-0x146FC: camera look helpers, camera solver, vector templates (same code as m782DLL) ===== */

/* std::vector<T> layout used by the camera solver: capacity, size, buffer. */
typedef struct M784Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M784VEC;
extern M784VEC *fn_1_19DF0(M784VEC *v, s16 del);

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

extern f32 lbl_1_rodata_CB0;
extern f32 lbl_1_rodata_CB4;
extern f32 lbl_1_rodata_CB8;
extern M784VEC *fn_1_13D00(M784VEC *vec, s16 del);
extern void fn_1_13260(M784VEC *v, u32 n, s32 *valp);
extern s32 fn_1_12558(M784SOLVE *s, M784LOOK *look, M784VEC *arr);
extern void fn_1_12720(M784SOLVE *s, void *b);
extern void fn_1_128C0(M784SOLVE *s);
extern void fn_1_12B98(M784SOLVE *s);
extern void fn_1_12C6C(M784SOLVE *s, void *b);
extern void fn_1_12F7C(M784SOLVE *s, M784LOOK *look);
extern void fn_1_124C8(M784SOLVE *s, M784LOOK *look, void *b, M784VEC *arr);
extern void fn_1_4B94(M784VEC *v, void **pos, u32 n, void **val);
extern void fn_1_13CA4(M784VEC *v);
extern void fn_1_13A80(M784VEC *v, u32 n);
extern void fn_1_13358(M784VEC *v, u32 n);
extern void fn_1_1348C(M784VEC *v, Vec *pos, u32 n, Vec *val);
extern void fn_1_11CF0(M784LOOK *look, Vec *d);

/* Sets the camera pitch to an absolute angle (degrees). */
#pragma dont_inline off
void fn_1_1186C(M784LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_11B8C(look, &x, &y, &z);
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
void fn_1_11AC4(M784LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}

/* Levels the camera: up = forward x right with right flattened to the ground plane. */
void fn_1_11B30(M784LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_11B8C(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}

/* Camera basis (rows of the view matrix) into x, y, z. */
void fn_1_11B8C(M784LOOK *look, Vec *x, Vec *y, Vec *z)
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
void fn_1_11C34(M784LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}

/* Moves the camera by v given in view space. */
void fn_1_11C88(M784LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_11CF0(look, &d);
}

/* Translates position and target by d. */
void fn_1_11CF0(M784LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}

/* Default look: at (0, 0, 5000) looking at the origin, up = +Y. */
void fn_1_11D44(void *p)
{
#define LK ((M784LOOK *)p)
    LK->up.x = lbl_1_rodata_CB0;
    LK->up.y = lbl_1_rodata_CB4;
    LK->up.z = lbl_1_rodata_CB0;
    LK->pos.x = lbl_1_rodata_CB0;
    LK->pos.y = lbl_1_rodata_CB0;
    LK->pos.z = lbl_1_rodata_CB8;
    LK->target.x = lbl_1_rodata_CB0;
    LK->target.y = lbl_1_rodata_CB0;
    LK->target.z = lbl_1_rodata_CB0;
#undef LK
}

/* Moves the camera to pos, dragging the target along. */
void fn_1_11DD8(M784LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}

/* Moves the camera to lerp(a, b, t), dragging the target along. */
void fn_1_11E44(M784LOOK *look, Vec *a, Vec *b, f32 t)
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

void fn_1_11EFC(M784CAMENT *e, u16 bit)
{
    Hu3DCameraPosSetV(bit, &e->a, &e->b, &e->c);
}

void fn_1_11F3C(M784CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}

void fn_1_11F7C(M784LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}

/* Runs the camera solver over a list of targets; returns its result. */
f32 fn_1_11FB4(M784LOOK *look, void *b, M784VEC *list)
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
    fn_1_124C8(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        OpDelete(d);
    }
    fn_1_13D00(&s.a, 0);
    return res;
}

M784SOLVE *fn_1_12080(M784SOLVE *s, s16 del)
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
                fn_1_13D00(&s->a, 0);
            }
        }
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}

/* Vector buffer owners: free the buffer, then the object itself. */
M784VEC *fn_1_1214C(M784VEC *v, s16 del)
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

M784VEC *fn_1_121E0(M784VEC *v, s16 del)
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

/* Single target version of fn_1_11FB4. */
f32 fn_1_1226C(M784LOOK *look, void *b, void *target)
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
    fn_1_13260(lp2, 1, (s32 *)&target);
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
    fn_1_124C8(&s, look, b, &list);
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;

        OpDelete(d);
    }
    fn_1_13D00(&s.a, 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;

        OpDelete(d2);
    }
    return ret;
}

M784VEC *fn_1_123A8(M784VEC *v, s16 del)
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

M784VEC *fn_1_1243C(M784VEC *v, s16 del)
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

/* Builds the solver state for a look and target list; runs the passes when the list is non-empty. */
void fn_1_124C8(M784SOLVE *s, M784LOOK *look, void *b, M784VEC *arr)
{
    if (fn_1_12558(s, look, arr) > 0) {
        fn_1_12720(s, b);
        fn_1_128C0(s);
        fn_1_12B98(s);
        fn_1_12C6C(s, b);
        fn_1_12F7C(s, look);
    }
}

/* ---- Slice 0x103CC-0x131C8: camera solver passes, vector templates, char motion wrapper ---- */

extern f32 lbl_1_rodata_CFC;
extern f32 lbl_1_rodata_D00;
extern f32 lbl_1_rodata_D04;
extern f64 lbl_1_rodata_D08;
extern f32 lbl_1_rodata_D10;
extern f32 lbl_1_rodata_D14;
extern f32 lbl_1_rodata_D18;
extern f32 lbl_1_rodata_D1C;
extern f32 lbl_1_rodata_D20;
extern f32 lbl_1_rodata_D24;
extern f32 lbl_1_rodata_D28;
extern char lbl_1_data_7D0[];
extern char lbl_1_data_7E5[];
extern char lbl_1_data_7FF[];
extern char lbl_1_data_81C[];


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
s32 fn_1_12558(M784SOLVE *s, M784LOOK *look, M784VEC *arr)
{
    f32 r;
    M784SPHERE **volatile ptmp;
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
    fn_1_13CA4(&s->a);
    s->b.count = 0;
    fn_1_13A80(&s->a, cnt);
    fn_1_13358(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M784SPHERE ***)&arr->data;
        ptmp = (M784SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_CFC) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_1348C(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        VecInsert((M784INTVEC *)&s->b, (s32 *)dstB, 1, (s32 *)&r);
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
static f32 M784_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}

static f32 M784_Min2(f32 a, f32 b)
{
    return M784_Min1(a, b);
}

static f32 M784_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}

static f32 M784_Max2(f32 a, f32 b)
{
    return M784_Max1(a, b);
}

/* Nearest depth over all spheres (z minus radius), then the projection factors of the layout. */
#pragma cplusplus on
namespace std {
namespace __fn_1_12720 {
extern "C" double tan(double x);
extern "C" const f32 lbl_1_rodata_D00; /* one half */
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
extern "C" void fn_1_12720(CameraFitter *self, CameraPerspective *perspective)
{
    s32 centerCount = self->centers.size();
    self->targetDepth = self->centers[0].z - self->radii[0];
    for (s32 index = 1; index < centerCount; ++index) {
        self->targetDepth = cameraMin(self->targetDepth, self->centers[index].z - self->radii[index]);
    }
    self->aspect = perspective->width / perspective->height;
    self->halfFovTangent = tan(perspective->fovRadians * lbl_1_rodata_D00);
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
static void **M751_VecBegin(M784VEC *v)
{
    return &v->data;
}
static f32 *M751_F32Ref(f32 *p)
{
    return p;
}
#pragma optimization_level reset
void fn_1_128C0(M784SOLVE *s)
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
        if (dz < lbl_1_rodata_CFC) {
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

/* Scale needed on each axis; the larger one is the solver result (the camera distance). */
void fn_1_12B98(M784SOLVE *s)
{

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M784_Max2(s->sx, s->sy);
}
#pragma dont_inline on

#pragma dont_inline off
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

/* Pads the box to the layout aspect ratio (split by the bias values) and adds the layout margins. */
void fn_1_12C6C(M784SOLVE *s, void *b)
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

/* Final look: target at the box center and nearest depth, camera result units in front, back to world space. */
void fn_1_12F7C(M784SOLVE *s, M784LOOK *look)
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
void fn_1_13044(M784VPORT *v)
{
    v->w = lbl_1_rodata_D10;
    v->h = lbl_1_rodata_D14;
    v->mLeft = lbl_1_rodata_D18;
    v->mRight = lbl_1_rodata_D18;
    v->mTop = lbl_1_rodata_D1C;
    v->mBottom = lbl_1_rodata_D1C;
    v->fov = lbl_1_rodata_D20;
    v->biasX = lbl_1_rodata_D00;
    v->biasY = lbl_1_rodata_D00;
}

/* Applies the layout fov (radians to degrees) and aspect to a camera, keeping its clip planes. */
void fn_1_130D8(M784VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_D24 * v->fov, near, far, v->w / v->h);
}

/* Reads the camera fov into the layout, converted to radians. */
void fn_1_13150(M784VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_D28 * v->fov;
}

#pragma dont_inline off
void *fn_1_131A8(M784VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_13D00(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_13208(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_13D00(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline on

/* vector<T*>(n, value): n copies of *valp. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_13260 {
extern "C" char lbl_1_data_7E5[];
extern "C" char lbl_1_data_7D0[];
extern "C" void fn_1_13260(__vector<u32, lbl_1_data_7E5> *self, u32 count, const u32 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_7D0);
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
#pragma dont_inline reset

/* vector<float>::reserve(n); the elements are moved as plain words. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_13358 {
extern "C" char lbl_1_data_7E5[];
extern "C" char lbl_1_data_81C[];
extern "C" void fn_1_13358(__vector<u32, lbl_1_data_7E5> *self, u32 count)
{
    if (count <= self->capacity_ref()) {
        return;
    }
    if (count > self->max_size()) {
        __msl_error(lbl_1_data_81C);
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
#pragma dont_inline reset

/* vector<Vec>::insert(pos, n, value) from the MSL headers. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1348C {
extern "C" char lbl_1_data_7E5[];
extern "C" char lbl_1_data_7FF[];
extern "C" void fn_1_1348C(__vector<__vec3, lbl_1_data_7E5> *self, __vec3 *position, u32 count, const __vec3 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_7FF);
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
            __vector<__vec3, lbl_1_data_7E5> temporary(self->allocator_ref());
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

/* vector<Vec>::reserve(n). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_13A80 {
extern "C" char lbl_1_data_7E5[];
extern "C" char lbl_1_data_81C[];
extern "C" void fn_1_13A80(__vector<__vec3, lbl_1_data_7E5> *self, u32 count)
{
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_81C);
        }
        __vector<__vec3, lbl_1_data_7E5> temporary(self->allocator_ref());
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
/* Element destructor of a trivial type: nothing to do, but the original keeps the pointer in a register. */
static Vec *M784_VecDtor(Vec *x)
{
    return x;
}

/* vector<Vec>::clear (Vec has no destructor). */
#pragma cplusplus on
namespace std {
namespace __fn_1_13CA4 {
extern "C" void fn_1_13CA4(__vector<__vec3> *self)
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
#define M708_DESTROY(p) ((void)(p), (void)(p))
M784VEC *fn_1_13D00(M784VEC *v, s16 del)
{
    if (v != 0) {
        Vec *it;
        Vec *begin;
        Vec *dd;
        Vec **pd;

        pd = (Vec **)&v->data;
        begin = *pd;
        it = begin + v->count;
        while (it > begin) {
            dd = --it;
            M708_DESTROY(dd);
        }
        v->count = 0;
        {
            void **p2 = &v->data;

            if (*p2 != 0) {
                void **p3 = &v->data;
                void *d = *p3;

                OpDelete(d);
            }
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma dont_inline on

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

extern char lbl_1_data_840[];
extern f32 lbl_1_rodata_D6C;
extern f32 lbl_1_rodata_D70;
extern f32 lbl_1_rodata_D74;
extern void fn_1_14250(M784CAMMOTION *thisP, u16 bit);
extern s32 fn_1_1438C(M784CAMMOTION *thisP);
extern void fn_1_20134(M784MODELREC *obj, f32 v, u8 n);
extern f32 fn_1_20098(M784MODELREC *obj);
extern f32 fn_1_1FFAC(M784MODELREC *obj);
extern M784MODELREC *fn_1_1ED18(M784MODELREC *c, s32 id, s32 arg);
struct M784Vec_s;
extern struct M784Vec_s *fn_1_15630(struct M784Vec_s *v, s16 del);

/* Sets the look from a pose: up = view Y axis, target = pos minus the view Z axis. */
void fn_1_13DA4(M784LOOK *look, M784POSE *pose)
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
void fn_1_13E44(M784LOOK *look, M784POSE *pose)
{
    Mtx m;

    fn_1_11C34(look, m);
    pose->pos.x = look->pos.x;
    pose->pos.y = look->pos.y;
    pose->pos.z = look->pos.z;
    C_QUATMtx(&pose->q, m);
}

/* Blends two poses (slerp for the orientation, lerp for the position) into a look. */
void fn_1_13EA8(M784LOOK *out, M784POSE *a, M784POSE *b, f32 t)
{
    Mtx m;
    Quaternion q;
    Vec p;
    Vec s1;
    Vec s2;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_D6C - t);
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

#pragma dont_inline off
static void M784_BlendLook(M784LOOK *out, M784POSE *a, M784POSE *b, f32 t)
{
    Vec s1;
    Vec s2;
    Vec p;
    Quaternion q;
    Mtx m;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_D6C - t);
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
void fn_1_13FB8(M784LOOK *out, M784LOOK *a, M784LOOK *b, f32 t)
{
    M784POSE pa;
    M784POSE pb;

    fn_1_13E44(a, &pa);
    fn_1_13E44(b, &pb);
    M784_BlendLook(out, &pa, &pb, t);
}
#pragma dont_inline on


/* Camera motion ctor: loads motion data `dataNum`, binds it to camera `bit`. */
M784CAMMOTION *fn_1_14128(M784CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_1AE5C((struct M784Obj_s *)thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_840;
    thisP->vtbl = lbl_1_data_840 + 8;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_14250(thisP, bit);
    fn_1_1EFD8((M784MODELREC *)thisP, 0x40000002);
    return thisP;
}

M784CAMMOTION *fn_1_141C0(M784CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_840;
        thisP->vtbl = lbl_1_data_840 + 8;
        Hu3DMotionKill(thisP->motion);
        fn_1_1AF38(thisP->base, 0);
        if (thisP != 0) {
            fn_1_1EF90((M784MODELREC *)thisP, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_14250(M784CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_1EF90((M784MODELREC *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_1F36C((M784MODELREC *)thisP, 0);
    fn_1_20134((M784MODELREC *)thisP, lbl_1_rodata_D70, 1);
}

void fn_1_142DC(M784CAMMOTION *thisP, u16 bit)
{
    if ((u8)fn_1_1438C(thisP)) {
        s16 m = (s16)(s32)((M784MODELREC *)thisP)->model;

        Hu3DCameraMotionOn(m, bit);
    }
}

void fn_1_14338(M784CAMMOTION *thisP)
{
    if ((u8)fn_1_1438C(thisP)) {
        s16 m = (s16)(s32)((M784MODELREC *)thisP)->model;

        Hu3DCameraMotionOff(m);
    }
}

s32 fn_1_1438C(M784CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}

/* Progress of the camera motion (time / length), 0 when there is none. */
f32 fn_1_143C0(M784CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return lbl_1_rodata_D74;
    }
    return fn_1_1FFAC((M784MODELREC *)thisP) / fn_1_20098((M784MODELREC *)thisP);
}

/* Releases the model once the motion is done. */
void fn_1_14438(M784CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_202DC((M784MODELREC *)thisP)) {
        fn_1_1EF90((M784MODELREC *)thisP, -1);
    }
}

#pragma dont_inline on

asm void fn_1_14498(void)
{
    nofralloc
    subi r3, r3, 4
    b fn_1_14438
}

asm void fn_1_144A0(void)
{
    nofralloc
    subi r3, r3, 4
    b fn_1_141C0
}

M784MODELREC *fn_1_144A8(M784MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1EF90((M784MODELREC *)thisP, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Char motion wrapper ctor: base model ctor, then an empty motion cache. */
M784CHAR *fn_1_14500(M784CHAR *c, s32 id, s32 arg)
{
    fn_1_1ED18((M784MODELREC *)c, id, arg);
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
void *fn_1_1458C(M784VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_15630(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_145EC(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_15630(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

M784MODELREC *fn_1_14644(M784MODELREC *r, s16 del)
{
    if (r != 0) {
        if (r != 0) {
            fn_1_1EF90((M784MODELREC *)r, -1);
        }
        if (del > 0) {
            OpDelete(r);
        }
    }
    return r;
}
#pragma dont_inline on

/* Default char wrapper: no model, no char id, empty motion cache. */
M784CHAR *fn_1_146A4(M784CHAR *c)
{
    M784CHAR *t = c;
    M784VEC *m;
    M784VEC *m2;

    t->model = -1;
    c->id = -1;
    m2 = &c->motions;
    m = m2;
    m->unk0 = 0;
    m->count = 0;
    m->data = NULL;
}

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
static M784MOTENT *M784_MotDtor(M784MOTENT *x)
{
    return x;
}
#pragma dont_inline on

extern f32 lbl_1_rodata_DB8;
extern f32 lbl_1_rodata_E30;
extern char lbl_1_data_13DC[];
extern char lbl_1_data_1404[];
extern char lbl_1_data_1421[];
extern char *lbl_1_data_10CC[];
extern void *lbl_1_bss_E8;
extern s16 fn_1_14DEC(struct M784Char_s *c, u32 key);
extern void fn_1_14FF8(M784VEC *v, void *pos, u32 n, void *val);
extern void fn_1_14F80(M784MOTENT *first, M784MOTENT *last, M784KILLFN *fn);
extern void fn_1_156BC(M784VEC *v);


/* Char motion wrapper dtor: kills every cached motion, closes the data, destroys the cache and base. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_146FC {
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
extern "C" void fn_1_14F80(MotionRecord *first, MotionRecord *last, MotionCleanup cleanup);
extern "C" void fn_1_15630(RecordList<MotionRecord> *self, s16 mode);
extern "C" void fn_1_1EF90(void *self, s16 mode);
extern "C" void CharMotionKill(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
extern "C" MotionOwner *fn_1_146FC(MotionOwner *self, s16 mode)
{
    if (self) {
        fn_1_14F80(self->motions.begin(), self->motions.end(), bind1st(ptr_fun(CharMotionKill), self->charNo));
        CharMotionDataClose(self->charNo);
        if (&self->motions) {
            if (&self->motions) {
                fn_1_15630(&self->motions, 0);
            }
        }
        if (self) {
            if (self) {
                fn_1_1EF90(self, -1);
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

void fn_1_14810(M784CHAR *c, s16 del, s32 id)
{
    fn_1_1EF90((M784MODELREC *)c, del);
    c->id = id;
}

/* Creates the char motion for key and caches it. */
void fn_1_14854(M784CHAR *c, u32 key)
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
    fn_1_14FF8(&c->motions, pos, 1, &ent);
    CharMotionDataClose((s16)c->id);
}

/* Same for a list of keys. */
void fn_1_148E4(M784CHAR *c, u32 *keys, s32 n)
{
    u32 *end = keys + n;
    u32 *p;
    u32 key;
    s16 mot;
    u32 k2;
    s16 m2;
    M784MOTENT *pos;
    M784MOTENT ent;

    for (p = keys; p != end; p++) {
        void **pd;
        key = *p;

        mot = CharMotionCreate((s16)c->id, key);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M784MOTENT *)*pd + c->motions.count;
        fn_1_14FF8(&c->motions, pos, 1, &ent);
        CharMotionDataClose((s16)c->id);
    }
}

/* Switches to a motion by key; attr bits 0x40000007 go to the model, the rest (with 0x40000000) to the other. */
void fn_1_1499C(M784CHAR *c, u32 key, u32 attr)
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
    mot = fn_1_14DEC(c, key);
    if (mot != cur) {
        CharMotionSet((s16)c->id, (s16)mot);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_1F010((M784MODELREC *)c, resetBits);
        fn_1_1EFD8((M784MODELREC *)c, setBits);
    }
}

/* Blends into the motion for key unless it is already current or being shifted to. */
void fn_1_14A6C(void *model, s32 anim, f32 a, f32 b, s32 flags)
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
    mot = fn_1_14DEC(c, anim);
    if (mot != target) {
        CharModelAttrSet((s16)c->id, 0x40000002);
        CharMotionShiftSet((s16)c->id, (s16)mot, b, a, flags);
    }
#undef c
}

void fn_1_14B5C(M784CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_14DEC(c, key), attr);
}

void fn_1_14B98(M784CHAR *c, f32 time)
{
    CharMotionTimeSet((s16)c->id, time);
}

/* Current motion time, or the shift time minus one frame while blending. */
f32 fn_1_14BD4(M784CHAR *c)
{
    if (CharMotionShiftIDGet((s16)c->id) >= 0) {
        return CharMotionShiftTimeGet((s16)c->id) - lbl_1_rodata_DB8;
    }
    return CharMotionTimeGet((s16)c->id);
}

f32 fn_1_14C40(M784CHAR *c)
{
    return CharMotionMaxTimeGet((s16)c->id);
}

u8 fn_1_14C74(M784CHAR *c)
{
    return CharMotionEndCheck((s16)c->id) != 0;
}

s32 fn_1_14CB8(M784CHAR *c)
{
    return CharMotionShiftIDGet((s16)c->id) < 0;
}

void fn_1_14CF4(M784CHAR *c, u32 key)
{
    s16 model = (s16)(s32)((M784MODELREC *)c)->model;

    Hu3DMotionOverlaySet(model, fn_1_14DEC((struct M784Char_s *)c, key));
}

void fn_1_14D48(M784CHAR *c)
{
    CharModelAttrReset((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 1);
}

void fn_1_14D90(M784CHAR *c)
{
    CharModelAttrSet((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 0);
}

/* Predicate for the motion cache search: entry key equals the wanted key. */
u32 fn_1_14DD8(M784MOTENT *e, u32 key)
{
    return e->key == key;
}

/* bind2nd(fn, key) as copied around by find_if. */
typedef struct M784Bind_s {
    /* 0x0 */ u8 (*fn)(M784MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M784BIND;


/* Motion id for a key; creates and caches the char motion on first use. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_14DEC {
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

extern "C" void fn_1_14FF8(RecordList<MotionRecord> *self, MotionRecord *position, u32 number, const MotionRecord &value);
extern "C" u8 fn_1_14DD8(const MotionRecord &record, u32 dataNum);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_13DC[];
extern "C" const char *lbl_1_data_10CC[];
extern "C" s16 CharMotionCreate(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
template <> inline void RecordList<MotionRecord>::push_back(const MotionRecord &value) { fn_1_14FF8(this, end(), 1, value); }
inline void createCharacterMotion(MotionOwner *character, u32 dataNum)
{
    s16 motionId = CharMotionCreate(character->charNo, dataNum);
    character->motions.push_back(make_pair(dataNum, s16(motionId)));
    CharMotionDataClose(character->charNo);
}
extern "C" s16 fn_1_14DEC(MotionOwner *character, u32 dataNum)
{
    MotionRecord *record = character->motions.begin();
    MotionRecord *last = character->motions.end();
    record = find_if(record, last, bind_second(record_test(fn_1_14DD8), dataNum));
    if (record == last) {
        printf(lbl_1_data_13DC, lbl_1_data_10CC[u16(dataNum)]);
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

/* for_each over the motion cache: fn(id, entry->mot). */
void fn_1_14F80(M784MOTENT *it, M784MOTENT *last, M784KILLFN *f)
{
    volatile s32 mot;
    s16 id;

    for (; it != last; it++) {
        mot = it->mot;
        id = (s16)(s32)f->id;
        f->fn(id, mot);
    }
}

/* vector<M784MOTENT>::insert(pos, n, value) from the MSL headers. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_14FF8 {
extern "C" char lbl_1_data_1421[];
extern "C" char lbl_1_data_1404[];
extern "C" void fn_1_156BC(void *self); /* vector::clear, defined after this function: a call */
class __motion_vector;
inline void __motion_swap(__motion_vector &first, __motion_vector &second);
/* The library vector for the motion records: as std::__vector, but clear() is the out-of-line fn_1_156BC. */
class __motion_vector {
public:
    typedef pair<u32, s16> T;
    explicit __motion_vector(const allocator<T, lbl_1_data_1421> &a) : allocation_count(a), size_(0), data_(0) {}
    ~__motion_vector()
    {
        clear();
        if (storage_ref()) {
            allocator_ref().deallocate(storage_ref(), capacity_ref());
        }
    }
    void clear() { fn_1_156BC(this); }
    void swap(__motion_vector &other) { __motion_swap(*this, other); }
    compressed_pair<allocator<T, lbl_1_data_1421>, u32> allocation_count;
    u32 size_;
    T *data_;
    allocator<T, lbl_1_data_1421> &allocator_ref() { return allocation_count.first(); }
    u32 &capacity_ref() { return allocation_count.second(); }
    T *&storage_ref() { return data_; }
    u32 max_size() const { return allocation_count.first().max_size(); }
    u32 capacity() const { return allocation_count.second(); }
    T *begin() { return storage_ref(); }
    T *end() { return storage_ref() + size_; }
};
/* The free swap the member swap forwards to. */
inline void __motion_swap(__motion_vector &first, __motion_vector &second)
{
    if (&first != &second) {
        swap(first.allocation_count, second.allocation_count);
        std::swap(first.data_, second.data_);
        std::swap(first.size_, second.size_);
    }
}
extern "C" void fn_1_14FF8(__motion_vector *self, pair<u32, s16> *position, u32 count, const pair<u32, s16> &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_1404);
        }
        if (self->size_ + count <= self->capacity()) {
            pair<u32, s16> *last = self->end();
            u32 tail = last - position;
            const pair<u32, s16> *source = &value;
            if (count > tail) {
                pair<u32, s16> *out = last;
                while (count > tail) {
                    self->allocator_ref().construct(out, value);
                    ++out;
                    --count;
                    ++self->size_;
                }
                pair<u32, s16> *in = position;
                while (in < last) {
                    self->allocator_ref().construct(out, *in);
                    ++in;
                    ++out;
                    ++self->size_;
                }
            } else {
                pair<u32, s16> *in = last - count;
                pair<u32, s16> *out = last;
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
            __motion_vector temporary(self->allocator_ref());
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
            pair<u32, s16> *out = temporary.storage_ref();
            pair<u32, s16> *in = self->begin();
            pair<u32, s16> *last = self->end();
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

/* vector<M784MOTENT> dtor shape: clear, free the buffer, free the object. */
M784VEC *fn_1_15630(M784VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_156BC(v);
        p2 = (void **)&v->data;
        if (*p2 != 0) {
            p3 = (void **)&v->data;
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
namespace __fn_1_156BC {
extern "C" void fn_1_156BC(__vector<__words<2> > *self)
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

void fn_1_15718(void)
{
}

void fn_1_1571C(void)
{
}

/* Look holder ctor: flags 0/0/1 and the default look. */
void *fn_1_15720(void *p)
{
#define P ((M784LOOKEX *)p)
    P->f0 = 0;
    P->f1 = 0;
    P->f2 = 1;
    fn_1_11D44(p);
    return p;
#undef P
}

void fn_1_15784(void)
{
}

/* Look copy. */
void fn_1_15788(M784LOOK *dst, M784LOOK *src)
{
    M784LOOK *self = dst;

    self->pos = src->pos;
    self->up = src->up;
    self->target = src->target;
}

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

/* World/event class ctor: base, two temporaries, registers itself in bss_80, clears +0x20/+0x24. */
void *fn_1_157E8(M784EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M784VEC vec;
    M784EVHUB *self = p;
    M784VEC *v1;
    M784VEC *v2;

    fn_1_17904(&self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_1A874((struct M784PQ_s *)&p->queue, &t2, (struct M784PQ_s *)&vec);
    fn_1_19DF0(&vec, 0);
    lbl_1_bss_E8 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_E30;
    return p;
}

#pragma dont_inline off
void *fn_1_158A0(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_19DF0(p, 0);
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

void *fn_1_15908(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_19DF0(p, 0);
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

void *fn_1_15968(void *p, s16 del)
{
    if (p != 0) {
        fn_1_19DF0(p, 0);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}
#pragma dont_inline on

/* Tree-shaped container dtor: erase the root subtree, free the object. */
void *fn_1_159C0(void **p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            void **r = p + 1;
            void **r1 = r;

            if (*r1 != 0) {
                void **q = p + 1;
                void **q1 = q;

                fn_1_16FD0((struct M784EvMap_s *)p, (struct M784EvNode_s *)*q1);
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* World/event class dtor. */
u8 *fn_1_15A44(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_E8 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_19DF0((M784VEC *)(p + 0x10), 0);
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

                    fn_1_16FD0((struct M784EvMap_s *)p, (struct M784EvNode_s *)*q1);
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
/* ---- Slice 0x131C8-0x15A50: event hub (map<s32, set<functor *>> plus a delayed event queue) ---- */
#pragma dont_inline on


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

extern void *lbl_1_bss_18;
extern void *lbl_1_data_1478;
extern char lbl_1_data_1440[];
extern char lbl_1_data_14BB[];
extern char lbl_1_data_14A1[];
extern u8 lbl_1_data_1488;
extern u8 lbl_1_data_1489;
extern u8 lbl_1_data_148A;
extern u8 lbl_1_data_148B;
extern f64 lbl_1_rodata_E38;
extern f64 lbl_1_rodata_E58;
extern f32 fn_1_19BD0(f32 x);


extern EVPAIR *fn_1_19A40(EVPAIR *out, s32 key, FNSET *set);
extern void fn_1_1A7E0(M784VEC *q, M784QENT *ent);
extern void fn_1_1A75C(M784VEC *q);
extern void *fn_1_19A98(void *set, s16 del);
extern void fn_1_19BE8(void *p);
extern void fn_1_19BEC(void *p);
extern void fn_1_19BF4(void *p);
extern void fn_1_19BF8(void *p);
extern void *fn_1_17798(void *p);
extern void *fn_1_177A0(void *p);
extern void *fn_1_177A4(void *p);
extern void *fn_1_177AC(void *p);
extern void fn_1_19BFC(void *alloc, void *node, s32 n);
extern void fn_1_19C24(void *alloc, void *elem);
extern void fn_1_19C28(void *alloc, void *node, s32 n);
extern void fn_1_19C50(void *alloc, void *elem);
extern void fn_1_19C7C(void *alloc, void *dst, void *src);
extern FNNODE *fn_1_18398(FNSET *dst, FNNODE *src);
extern void fn_1_18B24(FNSET *s, FNNODE **it);
extern void fn_1_17FE4(FNSET *s, u8 *a, u8 *b);
extern FNSET *fn_1_17EE0(FNSET *dst, FNSET *src);
extern void fn_1_17944(FNSET *s, FNNODE *n);
extern void fn_1_16F18(void *itp);
extern EVNODE **fn_1_16E0C(EVNODE **out, EVMAP *m, s32 *key);
extern FNNODE **fn_1_18024(FNNODE **out, FNSET *s, M784FUNCTOR **key);
extern EVINS *fn_1_177B0(EVINS *out, EVMAP *m, EVPAIR *pair);
extern EVNODE *fn_1_1810C(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
extern FNNODE *fn_1_1824C(FNSET *s, FNNODE *parent, u8 left, u8 upd, M784FUNCTOR **key);
extern FNINS *fn_1_17DA4(FNINS *out, FNSET *s, M784FUNCTOR **key);
extern s32 fn_1_162E4(M784FUNCTOR *f, void *arg);
extern void fn_1_1611C(M784EVHUB *hub, M784EVMSG *msg);
extern u8 fn_1_16D70(FNSET *s, M784FUNCTOR **key);

#pragma dont_inline off
static EVNODE **EvRoot(EVMAP *m)
{
    return &m->root;
}

static FNNODE **FnRoot(FNSET *s)
{
    return &s->root;
}
#pragma dont_inline on

#pragma dont_inline off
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

static u8 FnLessR(u8 *self, M784FUNCTOR **a, M784FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}
#pragma dont_inline on


#pragma dont_inline off

#pragma dont_inline on


#pragma dont_inline off

#pragma dont_inline on


#pragma dont_inline off

#pragma dont_inline on


extern void fn_1_15B10(EVMAP *m, s32 key, M784FUNCTOR *f);

#pragma dont_inline off
/* Event map find: *out = the node holding key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_16E0C {
extern "C" __iterator fn_1_16E0C(__int_map *self, const s32 &key)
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

#define IT ((FNNODE **)itp)
#define PARENT_OF(n) ((FNNODE *)(*(u32 *)&(n)->parent & ~1))
/* Tree iterator ++ (works for both node types). */
void fn_1_16F18(void *itp)
{
    if ((*((FNNODE **)itp))->right != 0) {
        FNNODE *x = (*((FNNODE **)itp))->right;
        FNNODE *y;

        while (x->left != 0) {
            x = x->left;
        }
        y = x;
        *((FNNODE **)itp) = y;
    } else {
        u32 *pp;
        u32 *pq;
        u32 *pp2;
        FNNODE *h;
        FNNODE *a;
        FNNODE *b;
        FNNODE *g;
        FNNODE *e;
        FNNODE *f;

        goto test;
    body:
        pp = &(*((FNNODE **)itp))->parent;
        a = (FNNODE *)(*pp & ~1);
        b = a;
        *((FNNODE **)itp) = b;
    test:
        pq = &(*((FNNODE **)itp))->parent;
        g = (FNNODE *)(*pq & ~1);
        h = g;
        if (*((FNNODE **)itp) != h->left) {
            goto body;
        }
        pp2 = &(*((FNNODE **)itp))->parent;
        e = (FNNODE *)(*pp2 & ~1);
        f = e;
        *((FNNODE **)itp) = f;
    }
}
#undef IT

/* Remove a functor from a listener set; true if it was there. */
u8 fn_1_16D70(FNSET *s, M784FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_18024(&tmp, s, key);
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

        fn_1_18B24(s, px);
    }
    return 1;
}

#pragma dont_inline off
/* Event map dtor (clears the tree, frees the map). */
EVMAP *fn_1_16C78(EVMAP *m, s16 del)
{
    if (m != 0) {
        EVNODE **p = EvRoot(m);

        if (*p != 0) {
            EVNODE **q = EvRoot(m);

            fn_1_16FD0(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* Listener set dtor. */
FNSET *fn_1_16CF4(FNSET *s, s16 del)
{
    if (s != 0) {
        FNNODE **p = FnRoot(s);

        if (*p != 0) {
            FNNODE **q = FnRoot(s);

            fn_1_17944(s, *q);
        }
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}
#pragma dont_inline on

/* map<s32, set>::value_type dtor (two identical copies). */
EVPAIR *fn_1_15CBC(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_17944(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

EVPAIR *fn_1_15D50(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_17944(&p->set, *q1);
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
void fn_1_15DE4(EVMAP *m, M784FUNCTOR *f)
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
        fn_1_16D70(s, &f);
        fn_1_16F18(&it);
    }
}

/* Hub holder ctor: registers itself in bss_4 and news the event hub (bss_80). */
void *fn_1_15E74(void *self)
{
    M784EVHUB *hub;

    lbl_1_bss_18 = self;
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
        fn_1_17904((SPRCACHE *)h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_1A874((struct M784PQ_s *)&h->queue, &t2, (struct M784PQ_s *)&vec);
        fn_1_19DF0(&vec, 0);
        lbl_1_bss_E8 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_E30;
        h3 = h;
        hub = h3;
    }
    return self;
}

/* Hub holder dtor. */
void *fn_1_15F48(void *self, s16 del)
{
    if (self != 0) {
        M784EVHUB *tmp = lbl_1_bss_E8;
        M784EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_E8 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_19DF0(&hub->queue, 0);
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

                        fn_1_16FD0((struct M784EvMap_s *)hub, *q1);
                    }
                }
            }
            OpDelete(hub);
        }
        if (self != 0) {
            lbl_1_bss_18 = NULL;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

/* Per-frame: advance the hub clock and fire every queued event that is due. */
void EngineUpdateA(void)
{
    M784EVHUB *tmp = lbl_1_bss_E8;
    M784EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M784VEC *q;

        t = fn_1_19BD0((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M784QENT *e1 = (M784QENT *)*dp;
            M784QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_1611C(hub, (M784EVMSG *)e);
            fn_1_1A75C(q);
        }
    }
}

/* Calls the functor's vfunc 3. */
#pragma cplusplus on
class M784FunctorV {
public:
    virtual ~M784FunctorV() = 0;
    virtual void receive(void *packet) = 0;
};
#pragma cplusplus reset

#pragma dont_inline off
#pragma cplusplus on
extern "C" s32 fn_1_162E4(M784FUNCTOR *f, void *arg)
{
    ((M784FunctorV *)f)->receive(arg);
    return 0;
}
#pragma cplusplus off
#pragma dont_inline on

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
            M784CALLER f; \
            M784CALLER g; \
            M784CALLER ret; \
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

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1611C {
extern "C" void fn_1_16F18(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_162E4(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1440[];
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_16F18(cursor.position);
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
extern "C" __iterator fn_1_16E0C(__channel_map *self, const s32 &key);
extern "C" void fn_1_1611C(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_16E0C(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_162E4), packet));
            return;
        }
    }
    printf(lbl_1_data_1440, packet.channel);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Post an event: delayed when delay > 0, else fired immediately. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_16324 {
extern "C" void fn_1_16F18(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_162E4(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1440[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1A7E0(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_E8;
extern "C" const f32 lbl_1_rodata_E30;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_16F18(cursor.position);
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
extern "C" __iterator fn_1_16E0C(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_16E0C(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_162E4), packet));
            return;
        }
    }
    printf(lbl_1_data_1440, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_E8; }
extern "C" void fn_1_16324(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_E30) {
            fn_1_1A7E0(&owner->queue, EventEntry(packet, owner->current_time + delay));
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

void fn_1_165A0(void *p)
{
    *(void **)p = &lbl_1_data_1488;
    *(void **)p = &lbl_1_data_1478;
}

/* Listener base dtor: unregister from every key. */
void *fn_1_165BC(void *p, s16 del)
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
        self->vtbl = &lbl_1_data_1478;
        tmp = lbl_1_bss_E8;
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

                fn_1_16D70(s, &fp);
                fn_1_16F18(&it);
            }
        }
        if (self != 0) {
            self->vtbl = &lbl_1_data_1488;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return p;
#undef self
}

/* Register functor f for event key on the hub. */
void (*M782Vec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}
void fn_1_166A8(void *f, s32 key)
{
    M784EVHUB *hub;
    M784EVHUB *tmp = lbl_1_bss_E8;

    hub = tmp;
    fn_1_15B10(&hub->map, key, (M784FUNCTOR *)f);
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_166FC {
extern "C" void fn_1_16F18(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_162E4(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1440[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1A7E0(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_E8;
extern "C" const f32 lbl_1_rodata_E30;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_16F18(cursor.position);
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
extern "C" __iterator fn_1_16E0C(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_16E0C(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_162E4), packet));
            return;
        }
    }
    printf(lbl_1_data_1440, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_E8; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_E30) {
            fn_1_1A7E0(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_166FC(s32 channel, u32 value, void *context, f32 delay)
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
extern "C" void fn_1_16F18(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_162E4(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1440[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1A7E0(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_E8;
extern "C" const f32 lbl_1_rodata_E30;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_16F18(cursor.position);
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
extern "C" __iterator fn_1_16E0C(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_16E0C(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_162E4), packet));
            return;
        }
    }
    printf(lbl_1_data_1440, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_E8; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_E30) {
            fn_1_1A7E0(&owner->queue, EventEntry(packet, owner->current_time + delay));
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

/* Add functor f to the set for key, creating the set first when the key is new. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_15B10 {
extern "C" void fn_1_17944(__ptr_set *self, void *node);
struct __listener_less {
    __listener_less() {}
};
extern "C" void fn_1_17FE4(void *self, const __listener_less &compare, const allocator<u32> &alloc);
extern "C" void fn_1_17EE0(void *self, const void *other);
extern "C" pair<__iterator, bool> fn_1_17DA4(void *self, const u32 &value);
struct __set_iterator {
    __iterator cursor;
    __set_iterator(const __iterator &p) : cursor(p) {}
};
struct ReceiverTree {
    u32 words[3];
    __ptr_set &tree() { return reinterpret_cast<__ptr_set &>(*this); }
    ReceiverTree() { fn_1_17FE4(this, __listener_less(), allocator<u32>()); }
    ReceiverTree(const ReceiverTree &other) { fn_1_17EE0(this, &other); }
    ~ReceiverTree()
    {
        if (tree().root()) {
            fn_1_17944(&tree(), tree().root());
        }
    }
};
struct EventReceivers {
    ReceiverTree entries;
    EventReceivers() : entries() {}
    pair<__set_iterator, bool> insert(const u32 &value)
    {
        pair<__iterator, bool> result = fn_1_17DA4(&entries, value);
        return pair<__set_iterator, bool>(result.first, result.second);
    }
};
typedef pair<const s32, EventReceivers> __channel;
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
extern "C" pair<s32, EventReceivers> fn_1_19A40(s32 channel, EventReceivers receivers);
extern "C" __iterator fn_1_16E0C(__channel_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_177B0(__channel_map *self, const __channel &value);
struct CEventBroadcaster : __channel_map {
    __iterator find(const s32 &key) { return fn_1_16E0C(this, key); }
    pair<__iterator, bool> insert(const __channel &value) { return fn_1_177B0(this, value); }
};
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_15B10(CEventBroadcaster *self, s32 channel, u32 listener)
{
    __iterator position = self->find(channel);
    if (position == self->end()) {
        position = self->insert(fn_1_19A40(channel, EventReceivers())).first;
    }
    __channel_of(position).second.insert(listener);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline reset

/* ===== Slice 0x16FD0-0x19E7C: event hub containers (same code as m782DLL 0x14688-0x17534, shifted by 0x2948 / 0x29A0) ===== */
#pragma dont_inline on
extern u8 lbl_1_data_1498;
extern u8 lbl_1_data_1499;
extern u8 lbl_1_data_149A;
extern u8 lbl_1_data_149B;
extern char lbl_1_data_14B1[];
extern char lbl_1_data_14CB[];
extern void fn_1_19E7C(M784VEC *v);
extern void fn_1_18A88(u32 *p, u8 red);
extern void fn_1_18AB4(FNNODE *n, u8 red);
extern u8 fn_1_18AE0(FNNODE *n);
extern void fn_1_18B10(u32 *p, u32 v);
extern void fn_1_18C60(FNNODE *z, FNNODE *root);
extern void *fn_1_19BF0(void *p);
extern void *fn_1_19D8C(void *alloc, u32 n, void *hint);
extern void fn_1_19D58(void *alloc, s32 *dst, s32 *src);
extern EVPAIR *fn_1_19CD0(EVPAIR *dst, EVPAIR *src);
extern FNSET *fn_1_19D1C(FNSET *dst, FNSET *src);
extern void *fn_1_1AE18(s32 size, void *p);
extern void fn_1_1AE20(char *msg);
extern void fn_1_109A4(SPRNODE *x, SPRNODE *root);

#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_17944(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_17944(s, (c)->right); \
    } \
    fn_1_19C24(fn_1_177A0(s), &(c)->key); \
    fn_1_19BFC(fn_1_17798(s), (c), 1);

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
    fn_1_177A0(s); \
    (void)(b); \
    fn_1_17798(s); \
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
    fn_1_19BEC(s); \
    (void)(a); \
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

#define EV_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        EV_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        EV_ERASE3(C1) \
    } \
    fn_1_177AC(m); \
    fn_1_15CBC(&(b)->pair, -1); \
    fn_1_177A4(m); \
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
    fn_1_19BF8(m); \
    if (&(a)->pair != 0) { \
        fn_1_19A98((void *)(&(a)->pair.set), -1); \
    } \
    fn_1_19BF4(&m->root); \
    OpDelete(a);

#pragma dont_inline off
#pragma optimization_level 0
#define s (&n->pair.set)
void fn_1_16FD0(EVMAP *m, EVNODE *n)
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
                    tc = fn_1_19BF0(&(&n->pair.set)->root);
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

void *fn_1_17798(void *p)
{
    return (u8 *)p + 4;
}

void *fn_1_177A0(void *p)
{
    return p;
}

void *fn_1_177A4(void *p)
{
    return (u8 *)p + 4;
}

void *fn_1_177AC(void *p)
{
    return p;
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_177B0 {
extern "C" const bool lbl_1_data_149A;
extern "C" const bool lbl_1_data_149B;
extern "C" __int_map::node *fn_1_1810C(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_177B0(__int_map *self, const __int_pair &value)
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
        p = fn_1_1810C(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_149A);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_149B);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

void fn_1_17904(void *pv, u8 *a, u8 *b)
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

void fn_1_17944(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_17944(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_17944(s, (c)->right);      }      fn_1_19C24(fn_1_177A0(s), &(c)->key);      fn_1_19BFC(fn_1_17798((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_17944(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_17944(s, (c)->right);      }      fn_1_19C24(fn_1_177A0(s), &(c)->key);      fn_1_19BFC(fn_1_17798((void *)((FNSET *)s)), (c), 1);      }      fn_1_177A0(s);      fn_1_17798((void *)((FNSET *)s));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_17944(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_17944(s, (c)->right);      }      fn_1_19C24(fn_1_177A0(s), &(c)->key);      fn_1_19BFC(fn_1_17798((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_17944(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_17944(s, (c)->right);      }      fn_1_19C24(fn_1_177A0(s), &(c)->key);      fn_1_19BFC(fn_1_17798((void *)((FNSET *)s)), (c), 1);      }      fn_1_177A0(s);      fn_1_17798((void *)((FNSET *)s));      OpDelete(b);      }      fn_1_19BEC(s);      fn_1_19BE8(&s->root);      OpDelete(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_17944(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_17944(s, (c)->right);      }      fn_1_19C24(fn_1_177A0(s), &(c)->key);      fn_1_19BFC(fn_1_17798((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_17944(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_17944(s, (c)->right);      }      fn_1_19C24(fn_1_177A0(s), &(c)->key);      fn_1_19BFC(fn_1_17798((void *)((FNSET *)s)), (c), 1);      }      fn_1_177A0(s);      fn_1_17798((void *)((FNSET *)s));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_17944(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_17944(s, (c)->right);      }      fn_1_19C24(fn_1_177A0(s), &(c)->key);      fn_1_19BFC(fn_1_17798((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_17944(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_17944(s, (c)->right);      }      fn_1_19C24(fn_1_177A0(s), &(c)->key);      fn_1_19BFC(fn_1_17798((void *)((FNSET *)s)), (c), 1);      }      fn_1_177A0(s);      fn_1_17798((void *)((FNSET *)s));      OpDelete(b);      }      fn_1_19BEC(s);      fn_1_19BE8(&s->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_17DA4 {
extern "C" const bool lbl_1_data_1498;
extern "C" const bool lbl_1_data_1499;
extern "C" __ptr_set::node *fn_1_1824C(__ptr_set *self, __ptr_set::node *parent, bool left, bool first, const u32 &value);
extern "C" pair<__iterator, bool> fn_1_17DA4(__ptr_set *self, const u32 &value)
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
        p = fn_1_1824C(self, static_cast<__ptr_set::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1498);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1499);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_17EE0 {
extern "C" __ptr_set::node *fn_1_18398(__ptr_set *self, const __ptr_set::node *p);
extern "C" __ptr_set *fn_1_17EE0(__ptr_set *self, const __ptr_set &other)
{
    self->allocation_count.second_ = other.allocation_count.second_;
    self->node_root.second_ = other.node_root.second_;
    self->ordering_first.second_ = other.ordering_first.second_;
    if (other.root() != 0) {
        self->root() = fn_1_18398(self, other.root());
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

void fn_1_17FE4(FNSET *s, u8 *a, u8 *b)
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
namespace __fn_1_18024 {
extern "C" __iterator fn_1_18024(__ptr_set *self, const u32 &key)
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
namespace __fn_1_1810C {
extern "C" char lbl_1_data_14B1[];
extern "C" void fn_1_109A4(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_14CB[];
struct __event_pair {
    s32 first;
    __ptr_set second;
};
extern "C" void fn_1_19C7C(void *self, __event_pair *storage, const __event_pair &value);
typedef __tree<__event_pair, __map_compare<s32, __event_pair >, lbl_1_data_14B1> __map_lbl_1_data_14B1;
extern "C" __map_lbl_1_data_14B1::node *fn_1_1810C(__map_lbl_1_data_14B1 *self, __map_lbl_1_data_14B1::node *parent, bool left, bool first, const __event_pair &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_14CB);
    }
    __map_lbl_1_data_14B1::node *added = self->node_alloc().allocate(1);
    fn_1_19C7C(&self->alloc(), &added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_109A4(added, self->root());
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
namespace __fn_1_1824C {
extern "C" char lbl_1_data_14B1[];
extern "C" void fn_1_109A4(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_14CB[];
typedef __tree<u32, less<u32>, lbl_1_data_14B1> __set_lbl_1_data_14B1;
extern "C" __set_lbl_1_data_14B1::node *fn_1_1824C(__set_lbl_1_data_14B1 *self, __set_lbl_1_data_14B1::node *parent, bool left, bool first, const u32 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_14CB);
    }
    __set_lbl_1_data_14B1::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_109A4(added, self->root());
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
        M784FUNCTOR **kp = &p->key; \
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

FNNODE *fn_1_18398(FNSET *dst, FNNODE *src)
{
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M784FUNCTOR **volatile vb0;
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
    M784FUNCTOR **volatile v80;
    M784FUNCTOR **volatile v7c;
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
    M784FUNCTOR **volatile v50;
    M784FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M784FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M784FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M784FUNCTOR **volatile v10;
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
        fprintf(&__files[2], lbl_1_data_14B1);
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
            fn_1_1AE20(lbl_1_data_14B1);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_19D8C(fn_1_17798(dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_18398(dst, ls1->left);
                fn_1_18B10(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_18398(dst, ls1->right);
                fn_1_18B10(&c3a->right->parent, (u32)c3a);
            }
            fn_1_19D58(fn_1_177A0(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_18AB4(c3a, fn_1_18AE0(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_19D8C(fn_1_17798(dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_18398(dst, ls2->left);
                fn_1_18B10(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_18398(dst, ls2->right);
                fn_1_18B10(&c3b->right->parent, (u32)c3b);
            }
            fn_1_19D58(fn_1_177A0(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_18AB4(c3b, fn_1_18AE0(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_177A0(dst);
        if ((v80 = fn_1_1AE18(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M784FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_18AE0(s2a);
        v2c = v78 = p2a;
        fn_1_18A88(&v78->parent, v0b != 0);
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
            fn_1_1AE20(lbl_1_data_14B1);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_19D8C(fn_1_17798(dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_18398(dst, ls3->left);
                fn_1_18B10(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_18398(dst, ls3->right);
                fn_1_18B10(&c3c->right->parent, (u32)c3c);
            }
            fn_1_19D58(fn_1_177A0(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_18AB4(c3c, fn_1_18AE0(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_19D8C(fn_1_17798(dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_18398(dst, ls4->left);
                fn_1_18B10(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_18398(dst, ls4->right);
                fn_1_18B10(&c3d->right->parent, (u32)c3d);
            }
            fn_1_19D58(fn_1_177A0(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_18AB4(c3d, fn_1_18AE0(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_177A0(dst);
        if ((v50 = fn_1_1AE18(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M784FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_18AE0(s2b);
        v14 = v48 = p2b;
        fn_1_18A88(&v48->parent, v0a != 0);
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

void fn_1_18A88(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}

void fn_1_18AB4(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}

u8 fn_1_18AE0(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}

void fn_1_18B10(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_18B24 {
extern "C" void fn_1_18C60(__node_base *removed, __node_base *root);
extern "C" void fn_1_18B24(__ptr_set *self, __iterator p)
{
    __ptr_set::node *victim = static_cast<__ptr_set::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__ptr_set::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_18C60(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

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

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_18C60 {
extern "C" void fn_1_18C60(__node_base *removed, __node_base *root)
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

EVPAIR *fn_1_19A40(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_17EE0(dst, set);
    return self;
}

#pragma dont_inline off
void *fn_1_19A98(void *sv, s16 del)
{
#define S ((FNSET *)sv)
    if (S != 0) {
        if (S != 0) {
            FNNODE **p = FnRoot(S);

            if (*p != 0) {
                FNNODE **q = FnRoot(S);

                fn_1_17944(S, *q);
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

/* Holder release: clears the singleton. */
void *fn_1_19B1C(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_18 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Functor base dtor: restores the base vtable. */
void *fn_1_19B78(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_1488;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

f32 fn_1_19BD0(f32 x)
{
    return lbl_1_rodata_E58 * x;
}

void fn_1_19BE8(void *p)
{
}

void fn_1_19BEC(void *p)
{
}

void *fn_1_19BF0(void *p)
{
    return p;
}

void fn_1_19BF4(void *p)
{
}

void fn_1_19BF8(void *p)
{
}

void fn_1_19BFC(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_19C24(void *alloc, void *p)
{
}

void fn_1_19C28(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_19C50(void *alloc, void *elem)
{
    fn_1_15CBC(elem, -1);
}

void fn_1_19C7C(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_19CD0(p, srcv);
    }
}

EVPAIR *fn_1_19CD0(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_19D1C(&dst->set, &src->set);
    return dst;
}

FNSET *fn_1_19D1C(FNSET *dst, FNSET *src)
{
    fn_1_17EE0(dst, src);
    return dst;
}

void fn_1_19D58(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}

void *fn_1_19D8C(void *alloc, u32 n, void *hint)
{
    void *p = OpNew(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_14B1);
        fn_800F6464();
    }
    return p;
}

/* vector<M784QENT> dtor shape: clear, free the buffer, free the object. */
M784VEC *fn_1_19DF0(M784VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_19E7C(v);
        p2 = (void **)&v->data;
        if (*p2 != 0) {
            p3 = (void **)&v->data;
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

/* ===== Slice 0x19BD0-0x1CC44: delayed event queue (priority_queue), listener holder, containers ===== */
#pragma dont_inline on

/* Delayed event queue: vector<M784QENT> plus the comparator byte (std::priority_queue, min-heap on time). */
typedef struct M784PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M784QENT *data;
    /* 0xC */ u8 cmp;
} M784PQ;

extern char lbl_1_data_149C[];
extern char lbl_1_data_14E6[];
extern void fn_1_1AD2C(M784QENT *first, s32 len, s32 hole, M784QENT *val, u8 *cmp);
extern void fn_1_1A058(M784VEC *q, M784QENT *pos, u32 n, M784QENT *val);
extern void fn_1_19ED8(M784VEC *q, M784QENT *first, M784QENT *last, u8 *a);
extern void fn_1_1A958(M784QENT *first, M784QENT *last, u8 *cmp);
extern void fn_1_1AA80(M784QENT *first, M784QENT *last, u8 *cmp);
extern void fn_1_1ABA4(M784QENT *first, M784QENT *last, u8 *cmp);
#pragma dont_inline off
static M784QENT *M784_QEntDtor(M784QENT *x)
{
    return x;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_19E7C {
extern "C" void fn_1_19E7C(__vector<__words<4> > *self)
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
#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;
#pragma push
#pragma dont_inline reset
void fn_1_432C(M784RING *thisP, HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    HU3D_PARTICLE_DATA *data = particle->data;
    HU3D_PARTICLE_DATA *end = *(HU3D_PARTICLE_DATA *volatile *)&particle->data + particle->maxCnt;

    for (; data != end; data++) {
        switch (data->time) {
        case 0:
            data->color.a += 2;
            if (data->color.a >= 0xAA) {
                data->time = 1;
            }
            break;
        case 1:
            data->color.a -= 2;
            if (data->color.a <= 2) {
                thisP->p.unk34 = 1;
            }
            break;
        }
        data->pos.x += thisP->radius * cos((3.141592653589793 * data->parManId) / 180.0);
        data->pos.z += thisP->radius * sin((3.141592653589793 * data->parManId) / 180.0);
        data->pos.y += data->vel.y;
        data->vel.y -= 0.5;
    }
    DCStoreRangeNoSync(particle->data, particle->maxCnt * 0x48);
}
#pragma pop
#pragma push
#pragma dont_inline reset
void fn_1_3A4C(M784BURST *thisP, HU3D_PARTICLE_DATA *data)
{
    f64 x;
    f64 z;

    data->time = 0;
    data->parManId = 0;
    z = fn_1_22CE4(-40.0f, 40.0f);
    x = fn_1_22CE4(-40.0f, 40.0f);
    data->pos.x = x;
    data->pos.y = 0.0f;
    data->pos.z = z;
    data->vel.x = 0.0f;
    data->vel.y = 0.0f;
    data->vel.z = 0.0f;
    {
        GXColor *c = &lbl_1_rodata_4EC[RandNext() % 4];

        data->color = *c;
    }
    data->scale = fn_1_22CE4(5.0f, thisP->size);
    data->zRot = 0.017453292f * fn_1_22CAC(360.0f);
}
#pragma pop

/* greater<>: the entry due earlier is the top. */
static u8 QEntGt(M784QENT *a, M784QENT *b)
{
    u32 r = a->time > b->time;

    return r;
}

/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMP(t, s)     (t).msg = (s)->msg;     (t).time = (s)->time;

/* make_heap. */
static inline void QEntAdjustHeap(M784QENT *first, s32 n, s32 hole, M784QENT *val, u8 cmp)
{
    u8 *pc = &cmp;

    fn_1_1AD2C(first, n, hole, val, pc);
}
void fn_1_1ABA4(M784QENT *first, M784QENT *volatile last, u8 *cmp)
{
    s32 n;
    s32 parent;
    s32 ci;
    s32 child;
    M784QENT *cl;
    M784QENT *cr;
    M784QENT *cp;
    M784QENT *pp;

    n = ((M784QENT *)last) - ((M784QENT *)first);
    if (n >= 2) {
        pp = ((M784QENT *)first) + (parent = (n - 2) / 2);
        ci = (parent + 1) * 2;
        cr = ((M784QENT *)first) + ci;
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

                (tmp).msg = (pp)->msg;      (tmp).time = (pp)->time;
                (pp)->msg.key = (cp)->msg.key;      (pp)->msg.b = (cp)->msg.b;      (pp)->msg.c = (cp)->msg.c;      (pp)->time = (cp)->time;
                QEntAdjustHeap(((M784QENT *)first), n, child, &tmp, *cmp);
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

/* push_heap. */
void fn_1_1A958(M784QENT *first, M784QENT *last, u8 *cmp)
{
    s32 parent;
    s32 n = last - first;
    M784QENT *pp;
    M784QENT *cp;

    if (n >= 2) {
        n--;
        parent = (n - 1) / 2;
        pp = first + parent;
        cp = first + n;
        if (QEntGt(pp, cp)) {
            M784QENT tmp;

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

/* pop_heap. */
void fn_1_1AA80(M784QENT *first, M784QENT *last, u8 *cmp)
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
            fn_1_1AD2C(first, n, 0, &t2, pc);
        }
    }
}
#pragma dont_inline on


/* priority_queue ctor from a vector: copy the elements, then make_heap. */
M784VEC *fn_1_1A874(M784PQ *v, u8 *volatile cmp, M784PQ *src) // MATCH HACK
{
    M784QENT **pd1;
    M784QENT **pd2;
    M784QENT **pd3;
    M784QENT **pd4;
    M784PQ *self = v;
    M784PQ *self2 = self;
    M784PQ *srcv = src;
    M784PQ *volatile src2 = srcv; // MATCH HACK
    u8 *pc1;
    M784QENT *last;
    M784QENT *first;
    u8 *pc2;
    M784QENT *mlast;
    M784QENT *mfirst;
    u8 c2;
    u8 al1;
    u8 c1;

    self2->cap = 0;
    self2->count = 0;
    self2->data = 0;
    c1 = al1; /* copy of the (empty) allocator object: the original copies its uninitialised byte too */
    pc1 = &c1;
    pd1 = &src->data;
    last = *pd1 + src->count;
    pd2 = &src->data;
    first = *pd2;
    fn_1_19ED8((M784VEC *)self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = &v->data;
    mlast = *pd3 + v->count;
    pd4 = &v->data;
    mfirst = *pd4;
    fn_1_1ABA4(mfirst, mlast, pc2);
    return (M784VEC *)v;
}

/* pop: pop_heap then drop the last element. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1A75C {
struct __queue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1AA80(EventEntry *first, EventEntry *last, less<EventEntry> compare);
extern "C" void fn_1_1A75C(__queue *self)
{
    fn_1_1AA80(self->c.begin(), self->c.end(), self->comp);
    self->c.pop_back();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* vector<M784QENT> range construction: allocate and copy [first, last). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_19ED8 {
extern "C" char lbl_1_data_149C[];
extern "C" char lbl_1_data_14B1[];
extern "C" void fn_1_19ED8(__vector<EventEntry, lbl_1_data_14B1> *self, const EventEntry *first, const EventEntry *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (self->size_ > self->max_size()) {
        __msl_error(lbl_1_data_149C);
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

/* vector<M784QENT>::insert(pos, n, value) from the MSL headers. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1A058 {
extern "C" char lbl_1_data_14B1[];
extern "C" char lbl_1_data_14E6[];
extern "C" void fn_1_1A058(__vector<EventEntry, lbl_1_data_14B1> *self, EventEntry *position, u32 count, const EventEntry &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_14E6);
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
            __vector<EventEntry, lbl_1_data_14B1> temporary(self->allocator_ref());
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


/* push: append at the end, then push_heap. */
void fn_1_1A7E0(M784VEC *qv, M784QENT *ent)
{
    u8 c;
    M784QENT *end;
    u8 *pc;
    M784QENT *end2;
    M784QENT *first;
    M784QENT **pd1;
    M784QENT **pd2;
    M784QENT **pd3;

    pd1 = (M784QENT **)&qv->data;
    end = *pd1 + qv->count;
    fn_1_1A058(qv, end, 1, ent);
    c = ((M784PQ *)qv)->cmp;
    pc = &c;
    pd2 = (M784QENT **)&qv->data;
    end2 = *pd2 + qv->count;
    pd3 = (M784QENT **)&qv->data;
    first = *pd3;
    fn_1_1A958(first, end2, pc);
}

/* adjust_heap (sift down), the comparator is unused. */
#pragma dont_inline off
void fn_1_1AD2C(M784QENT *first, s32 len, s32 hole, M784QENT *val, u8 *cmp)
{
    M784QENT *dst = first + hole;
    s32 child = (hole + 1) * 2;
    M784QENT *cp;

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

void *fn_1_1AE18(s32 size, void *p)
{
    return p;
}

/* Print the message and abort (allocation failure). */
void fn_1_1AE20(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}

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

extern M784REG *lbl_1_bss_14;
extern u8 lbl_1_data_1526;
extern u8 lbl_1_data_1527;
extern u8 lbl_1_data_1508[];
extern M784DELEGATE lbl_1_data_1518;
extern void fn_1_1D4FC(LNODE *node);
extern void *fn_1_1D508(LNODE *node, s16 del);
extern void fn_1_1D5C0(LNODE *obj, LNODE *head);
extern void fn_1_1D240(LNODE *head, void (*fn)(void *obj));
extern void fn_1_1CD98(REGMAP *m, u8 *a, u8 *b);
extern REGNODE *fn_1_1CDD8(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);
extern REGNODE *fn_1_1CF40(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);
extern REGINS *fn_1_1CC44(REGINS *out, REGMAP *m, REGPAIR *pair);
extern void fn_1_1D0A8(REGMAP *m, REGNODE **it);
extern void fn_1_1D388(void *a);
extern void fn_1_1D38C(void *a);
extern void fn_1_1D390(void *a);
extern void fn_1_1D394(void *a);
extern void fn_1_1D398(void *alloc, void *p, s32 n);
extern void fn_1_1D3C0(void *alloc, void *p);
extern void fn_1_1D3C4(void *alloc, void *p, s32 n);
extern void fn_1_1D3EC(void *alloc, void *p);
extern void fn_1_1BD54(REGNODE **out, REGMAP *m, s32 *key);
extern void fn_1_1C0CC(REGNODE **out, REGMAP *m, s32 *key);
extern void fn_1_1C1D8(REGMAP *m, REGNODE *n);
extern void fn_1_1C7D8(REGMAP *m, REGNODE *n);
extern void *fn_1_1C638(REGMAP *m);
extern void *fn_1_1C640(void *a);
extern void *fn_1_1CC38(REGMAP *m);
extern void *fn_1_1CC40(void *a);
extern REGPAIR *fn_1_1BE60(REGMAP *m, s32 *key);
extern u8 fn_1_1BF88(REGMAP *m, s32 *key);
extern s32 fn_1_1B9B4(s32 key);
extern void fn_1_1B3C8(void *obj);
extern void fn_1_1B3FC(M784REG *reg, REGPAIR *pair);
void fn_1_1B2E0(M784REG *reg, M784OBJ *obj);
extern void fn_1_1C798(REGMAP *m, u8 *cmp, u8 *cmp2);
extern REGINS *fn_1_1C644(REGINS *out, REGMAP *m, REGPAIR *pair);

/* Base object ctor: list node, vtable (data_1508), type; registers itself under its type. */
void *fn_1_1AE5C(M784OBJ *thisP, s32 type)
{
    M784OBJ *base = thisP;
    M784REG *tmp;
    M784REG *reg;

    fn_1_1D4FC((LNODE *)base);
    thisP->vtbl = (void **)lbl_1_data_1508;
    thisP->type = type;
    tmp = lbl_1_bss_14;
    reg = tmp;
    fn_1_1B2E0(reg, thisP);
    return thisP;
}

/* Base dtor without the vtable store (the callers have already set theirs). */
void *fn_1_1AEE0(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_1D508((LNODE *)obj, 0);
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

/* Base object dtor: reset the vtable, unlink from the type list. */
void *fn_1_1AF38(void *obj, s16 del)
{
    if (obj != 0) {
        ((M784OBJ *)obj)->vtbl = (void **)lbl_1_data_1508;
        if (obj != 0) {
            fn_1_1D508((LNODE *)obj, 0);
        }
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

/* Registry ctor: becomes the singleton, builds the three maps. */
void *fn_1_1AFA4(M784REG *thisP)
{
    M784REG *self;
    REGMAP *pre;
    REGMAP *post;
    u8 types[2];
    u8 preCmp[2];
    u8 postCmp[2];

    lbl_1_bss_14 = thisP;
    self = thisP;
    fn_1_1C798(&self->types, &types[0], &types[1]);
    pre = &thisP->pre;
    fn_1_1CD98(pre, &preCmp[0], &preCmp[1]);
    post = &thisP->post;
    fn_1_1CD98(post, &postCmp[0], &postCmp[1]);
    return thisP;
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
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1B0B4 {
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
extern "C" GameObjectManager *lbl_1_bss_14;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_14;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void STD_DELETE(void *p);
extern "C" void fn_1_16F18(const __node_base *&position);
extern "C" void fn_1_1D508(Node *self, s16 mode);
extern "C" void fn_1_1C7D8(__hook_map *self, void *node);
extern "C" void fn_1_1C1D8(__group_map *self, void *node);
extern "C" GameObjectManager *fn_1_1B0B4(GameObjectManager *self, s16 mode)
{
    if (self) {
        __iterator position = self->groups.begin();
        __iterator finish = self->groups.end();
        for (; !(position == finish); fn_1_16F18(position.position)) {
            GameObjectGroup *group = __group_of(position).second;
            while (!group->empty()) {
                delete group->back();
            }
            GameObjectGroup *old = __group_of(position).second;
            if (old) {
                fn_1_1D508(old, 0);
                STD_DELETE(old);
            }
        }
        if (&self->postUpdate) {
            if (&self->postUpdate) {
                if (self->postUpdate.root()) {
                    fn_1_1C7D8(&self->postUpdate, self->postUpdate.root());
                }
            }
        }
        if (&self->preUpdate) {
            if (&self->preUpdate) {
                if (self->preUpdate.root()) {
                    fn_1_1C7D8(&self->preUpdate, self->preUpdate.root());
                }
            }
        }
        if (&self->groups) {
            if (&self->groups) {
                if (self->groups.entries.root()) {
                    fn_1_1C1D8(&self->groups.entries, self->groups.entries.root());
                }
            }
        }
        if (self) {
            lbl_1_bss_14 = 0;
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
/* Map dtor (pre/post maps, FAD0 shape). */
REGMAP *fn_1_1B030(REGMAP *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            REGNODE **p = RegRoot(m);

            if (*p != 0) {
                REGNODE **q = RegRoot(m);

                fn_1_1C7D8(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on

typedef struct M751RegIter_s {
    /* 0x0 */ REGNODE *n;
} REGITER;

/* Add an object to the list of its type; creates the list (and map entry) the first time. */
void fn_1_1B2E0(M784REG *reg, M784OBJ *obj)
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
    fn_1_1BD54(&found.n, &reg->types, &key);
    it = found;
    e1 = &reg->types.root;
    e2 = (REGNODE *)e1;
    end = e2;
    if (it.n == end) {
        head = OpNew(8);
        if (head != 0) {
            h2 = head;
            fn_1_1D4FC(h2);
            h3 = h2;
            head = h3;
        }
        hv = head;
        kt2 = obj->type;
        tmpk = kt2;
        pair.key = tmpk;
        pair.val = hv;
        fn_1_1C644(&ins, &reg->types, &pair);
        pi = &ins;
        it.n = pi->it;
    }
    pp = &it.n->pair;
    lst = (LNODE *)pp->val;
    (void)obj; // MATCH HACK
    fn_1_1D5C0((LNODE *)obj, lst);
}

/* for_each callback: runs the object update (vtable +0xC). */
#pragma cplusplus on
class M784ObjV {
public:
    void *link[2];
    virtual ~M784ObjV() = 0;
    virtual void update() = 0;
};
#pragma cplusplus reset

#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_1B3C8(void *obj)
{
    ((M784ObjV *)obj)->update();
}
#pragma cplusplus off
#pragma dont_inline on

/* Tick one type: pre hook, update of every object of the type, post hook. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1B3FC {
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
extern "C" __iterator fn_1_1C0CC(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1BE60(__hook_map *self, const s32 &key);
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
    __const_iterator find(const s32 &key) const { return fn_1_1C0CC(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1BE60(this, key).second; }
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
extern "C" s32 fn_1_1B9B4(s32 category);
extern "C" void fn_1_1B3C8(GameObject *object);
extern "C" void fn_1_1D240(GameObjectGroup *group, void (*callback)(GameObject *));
extern "C" void fn_1_1B3FC(GameObjectManager *self, const __group_entry &entry)
{
    s32 category = entry.first;
    if (fn_1_1B9B4(category) == 0) {
        return;
    }
    if (self->preUpdate.count(category) != 0) {
        self->preUpdate[category]();
    }
    fn_1_1D240(entry.second, fn_1_1B3C8);
    if (self->postUpdate.count(category) != 0) {
        self->postUpdate[category]();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Per-frame engine tick: runs fn_1_1B3FC for every type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __EngineUpdateB {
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
extern "C" void fn_1_16F18(const __node_base **position); /* tree iterator increment */
struct __group_iterator {
    const __node_base *position;
    __group_iterator(const __node_base *p) : position(p) {}
    __group_entry &operator*() const
    {
        return static_cast<__group_map::node *>(const_cast<__node_base *>(position))->value;
    }
    __group_iterator &operator++()
    {
        fn_1_16F18(&position);
        return *this;
    }
    bool operator!=(const __group_iterator &other) const { return position != other.position; }
};
/* The tree's own begin/end return the iterator by value; the map forwards them (two nested returns). */
struct GroupTree : __group_map {
    __group_iterator begin() { return front(); }
    __group_iterator end() { return reinterpret_cast<__node_base *>(&node_root.second()); }
};
struct GroupMap {
    GroupTree entries;
    __iterator find(const s32 &key) { return fn_1_1C3C8(&entries, key); }
    __group_iterator begin() { return entries.begin(); }
    __group_iterator end() { return entries.end(); }
};
extern "C" __iterator fn_1_1C0CC(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1BE60(__hook_map *self, const s32 &key);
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
    __const_iterator find(const s32 &key) const { return fn_1_1C0CC(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1BE60(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
    void updateGroup(const __group_entry &entry);
};
extern "C" GameObjectManager *lbl_1_bss_14;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_14;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
template <class S, class T, class A> class mem_fun1_t {
public:
    typedef T *first_argument_type;
    typedef A second_argument_type;
    typedef S result_type;
    explicit mem_fun1_t(S (T::*p)(A)) : pm(p) {}
    S operator()(T *p, A x) const { return (p->*pm)(x); }
private:
    S (T::*pm)(A);
};
template <class S, class T, class A> inline mem_fun1_t<S, T, A> mem_fun(S (T::*f)(A)) { return mem_fun1_t<S, T, A>(f); }
template <class Op> class binder1st {
public:
    binder1st(const Op &x, typename Op::first_argument_type y) : op(x), value(y) {}
    typename Op::result_type operator()(typename Op::second_argument_type x) const { return op(value, x); }
protected:
    Op op;
    typename Op::first_argument_type value;
};
template <class Op, class T> inline binder1st<Op> bind1st(const Op &op, const T &x)
{
    return binder1st<Op>(op, typename Op::first_argument_type(x));
}
typedef void (GameObjectManager::*GroupUpdate)(const __group_entry &entry);
extern "C" GroupUpdate lbl_1_data_1518; /* &GameObjectManager::updateGroup (fn_1_1B3FC) */
/* Per-frame engine tick: runs fn_1_1B3FC for every type. */
extern "C" void EngineUpdateB(void)
{
    GameObjectManager *manager = GameObjectManager::instance();
    for_each(manager->groups.begin(), manager->groups.end(), bind1st(mem_fun(lbl_1_data_1518), manager));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Set (fn != 0) or clear the pre hook of a type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1B718 {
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
extern "C" __iterator fn_1_1C0CC(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1BE60(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1BF88(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CC44(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1CC44(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1C0CC(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1BE60(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_14;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_14;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_1B718(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_1BF88(&manager->preUpdate, category);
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

/* Set (fn != 0) or clear the post hook of a type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1B820 {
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
extern "C" __iterator fn_1_1C0CC(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1BE60(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1BF88(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CC44(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1CC44(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1C0CC(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1BE60(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_14;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_14;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_1B820(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_1BF88(&manager->postUpdate, category);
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

/* The list head of a type, or NULL. */
LNODE *fn_1_1B928(s32 key)
{
    REGNODE *volatile it;
    REGNODE *found;
    REGNODE *volatile end;
    M784REG *reg;
    REGNODE *e2;
    M784REG *tmp;
    M784REG *tmp2;
    REGNODE *e1;
    REGPAIR *pp;

    tmp = lbl_1_bss_14;
    tmp2 = tmp;
    reg = tmp2;
    fn_1_1BD54(&found, &reg->types, &key);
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
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1B9B4 {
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
extern "C" __iterator fn_1_1BD54(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1BD54(&entries, key); }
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
extern "C" GameObjectManager *lbl_1_bss_14;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_14;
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
extern "C" s32 fn_1_1B9B4(s32 category)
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

/* Collects the objects of a type into out (a vector of pointers). */
void fn_1_1BAA8(s32 key, M784INTVEC *out)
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
    tmp = lbl_1_bss_14;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_1BD54(&found, &reg->types, &keyc);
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
/* Map dtors: erase the tree, free the map (100E0 / FAD0 shapes). */
REGMAP *fn_1_1BBD8(REGMAP *m, s16 del)
{
    if (m != 0) {
        REGNODE **p = RegRoot(m);

        if (*p != 0) {
            REGNODE **q = RegRoot(m);

            fn_1_1C7D8(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

REGMAP *fn_1_1BC54(REGMAP *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            REGNODE **p = RegRoot(m);

            if (*p != 0) {
                REGNODE **q = RegRoot(m);

                fn_1_1C1D8(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

REGMAP *fn_1_1BCD8(REGMAP *m, s16 del)
{
    if (m != 0) {
        REGNODE **p = RegRoot(m);

        if (*p != 0) {
            REGNODE **q = RegRoot(m);

            fn_1_1C1D8(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* Map lookup: *out = the node with the key, or end() (&m->root). Same as the sprite cache find. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1BD54 {
extern "C" __iterator fn_1_1BD54(__int_map *self, const s32 &key)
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
namespace __fn_1_1C0CC {
extern "C" __iterator fn_1_1C0CC(__int_map *self, const s32 &key)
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

/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1BE60 {
extern "C" __int_map::node *fn_1_1CF40(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_1BE60(__int_map *self, const s32 &key)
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
        return fn_1_1CF40(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* map::erase(key): returns 1 if the key was present. */

u8 fn_1_1BF88(REGMAP *m, s32 *key)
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
    fn_1_1D0A8(m, &pit->n);
    return 1;
}

/* map::insert(pair): returns the node and whether it was new. */
static u8 RegLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_1C644 {
extern "C" const bool lbl_1_data_1526;
extern "C" const bool lbl_1_data_1527;
extern "C" __int_map::node *fn_1_1CDD8(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1C644(__int_map *self, const __int_pair &value)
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
        p = fn_1_1CDD8(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1526);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1527);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void fn_1_1C798(REGMAP *m, u8 *cmp, u8 *cmp2)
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

void *fn_1_1C638(REGMAP *m)
{
    return &m->root;
}

void *fn_1_1C640(void *a)
{
    return a;
}

void *fn_1_1CC38(REGMAP *m)
{
    return &m->root;
}

void *fn_1_1CC40(void *a)
{
    return a;
}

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

/* Frees a subtree (post order). The caller checks for null. */
void fn_1_1C1D8(REGMAP *m, REGNODE *volatile n)
{
    if (n->left != 0) {
        REGNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          REGNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          REGNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1C1D8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C1D8(m, (c)->right);      }      fn_1_1D3C0(fn_1_1C640(m), &(c)->pair);      fn_1_1D398(fn_1_1C638((REGMAP *)m), (c), 1);      }      if ((b)->right != 0) {          REGNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1C1D8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C1D8(m, (c)->right);      }      fn_1_1D3C0(fn_1_1C640(m), &(c)->pair);      fn_1_1D398(fn_1_1C638((REGMAP *)m), (c), 1);      }      fn_1_1C640(m);      fn_1_1C638((REGMAP *)m);      OpDelete(b);      }      if ((a)->right != 0) {          REGNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          REGNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1C1D8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C1D8(m, (c)->right);      }      fn_1_1D3C0(fn_1_1C640(m), &(c)->pair);      fn_1_1D398(fn_1_1C638((REGMAP *)m), (c), 1);      }      if ((b)->right != 0) {          REGNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1C1D8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C1D8(m, (c)->right);      }      fn_1_1D3C0(fn_1_1C640(m), &(c)->pair);      fn_1_1D398(fn_1_1C638((REGMAP *)m), (c), 1);      }      fn_1_1C640(m);      fn_1_1C638((REGMAP *)m);      OpDelete(b);      }      fn_1_1D38C(m);      fn_1_1D388(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        REGNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          REGNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          REGNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1C1D8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C1D8(m, (c)->right);      }      fn_1_1D3C0(fn_1_1C640(m), &(c)->pair);      fn_1_1D398(fn_1_1C638((REGMAP *)m), (c), 1);      }      if ((b)->right != 0) {          REGNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1C1D8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C1D8(m, (c)->right);      }      fn_1_1D3C0(fn_1_1C640(m), &(c)->pair);      fn_1_1D398(fn_1_1C638((REGMAP *)m), (c), 1);      }      fn_1_1C640(m);      fn_1_1C638((REGMAP *)m);      OpDelete(b);      }      if ((a)->right != 0) {          REGNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          REGNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1C1D8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C1D8(m, (c)->right);      }      fn_1_1D3C0(fn_1_1C640(m), &(c)->pair);      fn_1_1D398(fn_1_1C638((REGMAP *)m), (c), 1);      }      if ((b)->right != 0) {          REGNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1C1D8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C1D8(m, (c)->right);      }      fn_1_1D3C0(fn_1_1C640(m), &(c)->pair);      fn_1_1D398(fn_1_1C638((REGMAP *)m), (c), 1);      }      fn_1_1C640(m);      fn_1_1C638((REGMAP *)m);      OpDelete(b);      }      fn_1_1D38C(m);      fn_1_1D388(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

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

/* Frees a subtree (post order). The caller checks for null. */
void fn_1_1C7D8(REGMAP *m, REGNODE *volatile n)
{
    if (n->left != 0) {
        REGNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          REGNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          REGNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1C7D8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C7D8(m, (c)->right);      }      fn_1_1D3EC(fn_1_1CC40(m), &(c)->pair);      fn_1_1D3C4(fn_1_1CC38((REGMAP *)m), (c), 1);      }      if ((b)->right != 0) {          REGNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1C7D8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C7D8(m, (c)->right);      }      fn_1_1D3EC(fn_1_1CC40(m), &(c)->pair);      fn_1_1D3C4(fn_1_1CC38((REGMAP *)m), (c), 1);      }      fn_1_1CC40(m);      fn_1_1CC38((REGMAP *)m);      OpDelete(b);      }      if ((a)->right != 0) {          REGNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          REGNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1C7D8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C7D8(m, (c)->right);      }      fn_1_1D3EC(fn_1_1CC40(m), &(c)->pair);      fn_1_1D3C4(fn_1_1CC38((REGMAP *)m), (c), 1);      }      if ((b)->right != 0) {          REGNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1C7D8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C7D8(m, (c)->right);      }      fn_1_1D3EC(fn_1_1CC40(m), &(c)->pair);      fn_1_1D3C4(fn_1_1CC38((REGMAP *)m), (c), 1);      }      fn_1_1CC40(m);      fn_1_1CC38((REGMAP *)m);      OpDelete(b);      }      fn_1_1D394(m);      fn_1_1D390(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        REGNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          REGNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          REGNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1C7D8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C7D8(m, (c)->right);      }      fn_1_1D3EC(fn_1_1CC40(m), &(c)->pair);      fn_1_1D3C4(fn_1_1CC38((REGMAP *)m), (c), 1);      }      if ((b)->right != 0) {          REGNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1C7D8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C7D8(m, (c)->right);      }      fn_1_1D3EC(fn_1_1CC40(m), &(c)->pair);      fn_1_1D3C4(fn_1_1CC38((REGMAP *)m), (c), 1);      }      fn_1_1CC40(m);      fn_1_1CC38((REGMAP *)m);      OpDelete(b);      }      if ((a)->right != 0) {          REGNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          REGNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1C7D8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C7D8(m, (c)->right);      }      fn_1_1D3EC(fn_1_1CC40(m), &(c)->pair);      fn_1_1D3C4(fn_1_1CC38((REGMAP *)m), (c), 1);      }      if ((b)->right != 0) {          REGNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1C7D8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C7D8(m, (c)->right);      }      fn_1_1D3EC(fn_1_1CC40(m), &(c)->pair);      fn_1_1D3C4(fn_1_1CC38((REGMAP *)m), (c), 1);      }      fn_1_1CC40(m);      fn_1_1CC38((REGMAP *)m);      OpDelete(b);      }      fn_1_1D394(m);      fn_1_1D390(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

/* ======== Slice 0x1CC44-0x2063C: registry map nodes, intrusive list + merge sort, Hu3D model wrapper ======== */

#include "string.h"

#pragma dont_inline reset

extern void fn_1_1EB70(M784MODELREC *thisP, s32 dataNum);
extern void *fn_1_1EC10(M784MODELREC *thisP, void *fn);
extern void fn_1_1F518(M784MODELREC *thisP, void *p);
extern void **fn_1_2063C(M784VEC *v, void **it);
extern void *lbl_1_data_1580[];
extern u8 lbl_1_bss_100;
extern u8 lbl_1_bss_101;
extern char lbl_1_data_155F[];
extern char lbl_1_data_1545[];
extern u8 lbl_1_data_1524;
extern u8 lbl_1_data_1525;
extern void fn_1_1D56C(LNODE *n);
extern void fn_1_1D5F0(LNODE *thisP, LNODE *other);

/* map::insert(pair) for the pre hook map (same shape as fn_1_177B0). */
#pragma dont_inline off
static u8 RegLessR2(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_1CC44 {
extern "C" const bool lbl_1_data_1524;
extern "C" const bool lbl_1_data_1525;
extern "C" __int_map::node *fn_1_1CF40(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1CC44(__int_map *self, const __int_pair &value)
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
        p = fn_1_1CF40(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1524);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1525);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

void fn_1_1CD98(REGMAP *m, u8 *a, u8 *b)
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

/* Allocates a node under `parent`, links it and rebalances (same as fn_1_1083C). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1CDD8 {
extern "C" char lbl_1_data_1545[];
extern "C" void fn_1_109A4(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_155F[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_1545> __map_lbl_1_data_1545;
extern "C" __map_lbl_1_data_1545::node *fn_1_1CDD8(__map_lbl_1_data_1545 *self, __map_lbl_1_data_1545::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_155F);
    }
    __map_lbl_1_data_1545::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_109A4(added, self->root());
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
namespace __fn_1_1CF40 {
extern "C" char lbl_1_data_1545[];
extern "C" void fn_1_109A4(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_155F[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_1545> __map_lbl_1_data_1545;
extern "C" __map_lbl_1_data_1545::node *fn_1_1CF40(__map_lbl_1_data_1545 *self, __map_lbl_1_data_1545::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_155F);
    }
    __map_lbl_1_data_1545::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_109A4(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Erases the node at *it (advances *it to the successor when it is the begin node). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1D0A8 {
extern "C" void fn_1_18C60(__node_base *removed, __node_base *root);
extern "C" void fn_1_1D0A8(__int_map *self, __iterator p)
{
    __int_map::node *victim = static_cast<__int_map::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__int_map::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_18C60(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Registry base release: clears the singleton. */
void *fn_1_1D1E4(void *obj, s16 del)
{
    if (obj != 0) {
        lbl_1_bss_14 = NULL;
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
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
static u8 LEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
}
void fn_1_1D240(LNODE *list, void (*fn)(void *obj))
{
    if (!LEmpty(list)) {
        LNODE tmp;
        LNODE *t = &tmp;

        fn_1_1D4FC(t);
        fn_1_1D5F0(list, &tmp);
        while (!LEmpty(&tmp)) {
            LNODE *a = tmp.next;
            LNODE *b = a;
            LNODE *n = b;

            fn_1_1D56C(n);
            fn_1_1D5C0(n, list);
            fn(n);
        }
        fn_1_1D508((LNODE *)(&tmp), 0);
    }
}

void *fn_1_1D330(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_1D508((LNODE *)obj, 0);
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

void fn_1_1D388(void *a)
{
}

void fn_1_1D38C(void *a)
{
}

void fn_1_1D390(void *a)
{
}

void fn_1_1D394(void *a)
{
}

void fn_1_1D398(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_1D3C0(void *alloc, void *p)
{
}

void fn_1_1D3C4(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_1D3EC(void *alloc, void *p)
{
}

/* Hook object (the sub10 secondary base): Hu3D hook model id at +0, vtable at +4 (+8 dtor, +0xC draw). */
typedef struct M784Hook_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ void **vtbl;
} M784HOOK;

/* Hu3D hook callback: forwards to the owner's virtual draw (vtbl +0xC). */
#pragma dont_inline on
#pragma cplusplus on
struct M784VHook {
    /* 0x00 */ s32 unk0;
    virtual void Dtor(void);
    virtual void Draw(Mtx *mtx);
};
#pragma cplusplus reset

#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_1D4B8(HU3D_MODEL *model, Mtx *mtx)
{
    ((M784VHook *)model->hookData)->Draw(mtx);
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset

void *fn_1_1D3F0(M784HOOK *thisP)
{

    fn_1_1EC10((M784MODELREC *)thisP, fn_1_1D4B8);
    thisP->vtbl = lbl_1_data_1580;
    fn_1_1F518((M784MODELREC *)thisP, thisP);
    return thisP;
}

void *fn_1_1D444(M784HOOK *thisP, s16 del)
{

    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_1580;
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_1EF90((M784MODELREC *)thisP, -1);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_1D4FC(LNODE *n)
{

    n->next = n;
    n->prev = n;
}

/* Unlink (and optionally delete). */
void *fn_1_1D508(LNODE *n, s16 del)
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
void fn_1_1D56C(LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}

/* Insert n after pos. */
void fn_1_1D590(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}

/* Insert n before pos. */
void fn_1_1D5C0(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}

/* Moves every node of `this` before `other`. */
void fn_1_1D5F0(LNODE *thisP, LNODE *other)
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

/* Singly linked view of a list node (merge sort works on the next chain). */
typedef struct M784Lsn_s {
    struct M784Lsn_s *next;
} LSN;

typedef u8 (*LSNCMP)(LSN *, LSN *);

extern LSN *fn_1_1D730(LSNCMP cmp, LSN *head);

/* list::sort(cmp): sort the next chain, then rebuild the prev links. */
void fn_1_1D678(LNODE *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->prev->next = NULL;
        n = fn_1_1D730(cmp, (LSN *)thisP->next);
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

/* Splits the chain in half: returns the second half and terminates the first. */
#pragma dont_inline on
LSN *fn_1_1DDD8(LSN *a)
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

LSN *fn_1_1DE2C(LSNCMP cmp, LSN *a, LSN *b);
#pragma dont_inline reset

LSN * fn_1_1D730(LSNCMP cmp, LSN *head)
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
    second = fn_1_1DDD8(first);
    first = fn_1_1D730(cmp, first);
    second = fn_1_1D730(cmp, second);
    return fn_1_1DE2C(cmp, first, second);
}

#pragma dont_inline on
LSN *fn_1_1DE2C(LSNCMP cmp, LSN *a, LSN *b)
{
    LSN *head[5];
    LSN **tail = &head[0];

    while (a != 0 && b != 0) {
        if (cmp(a, b)) {
            *tail = a;
            tail = (LSN **)a;
            a = a->next;
        } else {
            *tail = b;
            tail = (LSN **)b;
            b = b->next;
        }
    }
    if (a == 0) {
        *tail = b;
    } else {
        *tail = a;
    }
    return head[0];
}
#pragma dont_inline reset

/* ---- Hu3D model wrapper (M784MODELREC: s16 model id at +0, -1 = none) ---- */

void fn_1_1E870(void)
{
}

void fn_1_1EA10(void)
{
}

/* Default attributes applied to every new model (set by the two flag setters at the end of this slice). */
void fn_1_1EA14(M784MODELREC *thisP)
{
    if (lbl_1_bss_100 != 0) {
        fn_1_1EFD8(thisP, 0x4000);
    }
    if (lbl_1_bss_101 != 0) {
        fn_1_1EFD8(thisP, 0x40000040);
        fn_1_1EFD8(thisP, 0x40000001);
    }
}

M784MODELREC *fn_1_1EA90(M784MODELREC *thisP, void *data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->model = id;
    fn_1_1EA14(thisP);
    return thisP;
}

M784MODELREC *fn_1_1EB2C(M784MODELREC *thisP, s32 dataNum)
{

    thisP->model = -1;
    fn_1_1EB70(thisP, dataNum);
    return thisP;
}

void fn_1_1EB70(M784MODELREC *thisP, s32 dataNum)
{
    fn_1_1EF90(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_1EA14(thisP);
}

void *fn_1_1EC10(M784MODELREC *thisP, void *fn)
{
    s16 id = Hu3DHookFuncCreate(fn);

    thisP->model = id;
    fn_1_1EA14(thisP);
    return thisP;
}

/* Maps a character slot (0..4) to its CharModel flag bit. */
s32 fn_1_1ECAC(s32 n)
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

M784MODELREC *fn_1_1ED18(M784MODELREC *thisP, s32 charNo, s32 kind)
{
    s16 id = CharModelCreate(charNo, fn_1_1ECAC(kind));

    thisP->model = id;
    fn_1_1EA14(thisP);
    return thisP;
}

/* Copy constructor: link to the source model. */
M784MODELREC *fn_1_1EE2C(M784MODELREC *thisP, M784MODELREC *volatile src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_1EA14(thisP);
    return thisP;
}

M784MODELREC *fn_1_1EEDC(M784MODELREC *thisP, M784MODELREC *src)
{
    s16 link;
    s16 id = (s16)src->model;
    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_1EA14(thisP);
    return thisP;
}

/* Kills the current model (if any) and takes ownership of id. */
s16 fn_1_1EF90(M784MODELREC *thisP, s16 id)
{

    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    return thisP->model = id;
}

void fn_1_1EFD8(M784MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrSet(thisP->model, attr);
}

void fn_1_1F010(M784MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrReset(thisP->model, attr);
}

u32 fn_1_1F048(M784MODELREC *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->model);
}

/* Pos, rot, scale from a 0x18-offset block of three Vecs. */
void fn_1_1F07C(M784MODELREC *thisP, f32 *src)
{
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}

void fn_1_1F0F8(M784MODELREC *thisP, Vec *v)
{

    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}

Vec *fn_1_1F140(M784MODELREC *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}

void fn_1_1F188(M784MODELREC *thisP, Vec *v)
{

    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}

Vec *fn_1_1F1D0(M784MODELREC *thisP, Vec *v)
{
    Hu3DModelRotGet((s16)thisP->model, v);
    return v;
}

/* Y rotation only. */
void fn_1_1F218(M784MODELREC *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->model, 0.0f, y, 0.0f);
}

f32 fn_1_1F268(M784MODELREC *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}

void fn_1_1F2A4(M784MODELREC *thisP, Vec *v)
{

    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
}

void fn_1_1F2EC(M784MODELREC *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->model, s, s, s);
}

void fn_1_1F334(M784MODELREC *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->model, lvl);
}

void fn_1_1F36C(M784MODELREC *thisP, s16 layer)
{

    Hu3DModelLayerSet(thisP->model, layer);
}

void fn_1_1F3A4(M784MODELREC *thisP, u16 bit)
{

    Hu3DModelCameraSet(thisP->model, bit);
}

u8 fn_1_1F3DC(M784MODELREC *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}

void fn_1_1F428(M784MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)thisP->model, objName);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}

void fn_1_1F490(M784MODELREC *thisP, u8 dynamicF)
{
    Hu3DModelLightInfoSet(thisP->model, (u8)!dynamicF);
}

/* Ambient colour (R, B, G order as stored). */
void fn_1_1F4D4(M784MODELREC *thisP, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[thisP->model];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}

void fn_1_1F518(M784MODELREC *thisP, void *p)
{

    Hu3DData[thisP->model].hookData = p;
}

Mtx *fn_1_1F538(M784MODELREC *thisP)
{
    return &Hu3DData[thisP->model].mtx;
}

void fn_1_1F558(M784MODELREC *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->model].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);

}

void fn_1_1F5C0(M784MODELREC *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}

M784NODE *fn_1_1F604(M784MODELREC *thisP, const char *name)
{
    M784NODE *obj = (M784NODE *)Hu3DModelObjPtrGet((s16)thisP->model, (char *)name);

    return obj;
}

/* Collects the name of every HSF object of the model into out (vector of char *). */
void fn_1_1F650(M784MODELREC *thisP, M784VEC *out)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            void **pd = (void **)&out->data;
            void **at = (void **)((u8 *)*pd + out->count * 4);

            fn_1_4B94(out, at, 1, (void **)obj);
        }
    }
}

/* Same list minus every name in `names`. */
void fn_1_1F8B4(M784MODELREC *thisP, M784VEC *out, M784VEC *names);

void fn_1_1F6FC(M784MODELREC *thisP, M784VEC *out, char *name)
{
    M784VEC tmp;
    M784VEC *a = &tmp;
    M784VEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_13260(b, 1, (s32 *)&name);
    fn_1_1F8B4(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        OpDelete(d);
    }
}

M784INTVEC *fn_1_1F794(M784INTVEC *thisP, s16 del)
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

M784INTVEC *fn_1_1F828(M784INTVEC *thisP, s16 del)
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
namespace __fn_1_1F8B4 {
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
extern "C" u32 *fn_1_2063C(WordList *self, u32 *position);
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
        return reinterpret_cast<iterator>(fn_1_2063C(&words, reinterpret_cast<u32 *>(position)));
    }
};
extern "C" void fn_1_1F8B4(s16 *model, NameList *found, NameList *names)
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

void fn_1_1FA30(M784MODELREC *thisP)
{

    Hu3DModelShadowSet(thisP->model);
}

/* Object visibility bits live in the const data (+8) flags. */
void fn_1_1FA60(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}

void fn_1_1FAC4(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}

void fn_1_1FB28(M784MODELREC *thisP)
{
    Hu3DModelShadowReset(thisP->model);
}

void fn_1_1FB58(M784MODELREC *thisP)
{

    Hu3DModelShadowMapSet(thisP->model);
}

void fn_1_1FB88(M784MODELREC *thisP, char *objName)
{
    Hu3DModelShadowMapObjSet(thisP->model, objName);
}

void fn_1_1FBC0(M784MODELREC *thisP)
{
    Hu3DModelShadowMapReset(thisP->model);
}

void fn_1_1FBF0(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}

/* Hide / show an object (flag bit 0x400 in the object flags; hide also zeroes its scale). */
void fn_1_1FC54(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}

void fn_1_1FCB4(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}

void fn_1_1FD14(M784MODELREC *thisP, char *objName)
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

void fn_1_1FDA8(M784MODELREC *thisP, char *objName)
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

Vec *fn_1_1FE3C(M784MODELREC *thisP, char *objName, Vec *out)
{

    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}

void fn_1_1FE8C(M784MODELREC *thisP, f32 t)
{
    Hu3DMotionTimeSet(thisP->model, t);
}

void fn_1_1FEC4(M784MODELREC *thisP, f32 t)
{
    Hu3DMotionOverlayTimeSet(thisP->model, t);
}

void fn_1_1FEFC(M784MODELREC *thisP, f32 t)
{
    Hu3DMotionShapeTimeSet(thisP->model, t);
}

/* Sets the motion range on the shift motion when one is playing, else on the main motion. */
void fn_1_1FF34(M784MODELREC *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}

f32 fn_1_1FFAC(M784MODELREC *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - 1.0f;
    }
    return t;
}

f32 fn_1_20030(M784MODELREC *thisP)
{
    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}

f32 fn_1_20064(M784MODELREC *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}

f32 fn_1_20098(M784MODELREC *thisP)
{

    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}

f32 fn_1_200CC(M784MODELREC *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}

f32 fn_1_20100(M784MODELREC *thisP)
{
    return Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
}

/* Motion speed (flag: value is in frames, convert to the engine unit) for main, shift and cluster motions. */
void fn_1_20134(M784MODELREC *thisP, f32 speed, u8 inFrames)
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

void fn_1_2023C(M784MODELREC *thisP, f32 speed, u8 inFrames)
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

u8 fn_1_202DC(M784MODELREC *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}

/* Shape motion finished? (1 when there is none) */
s32 fn_1_20344(M784MODELREC *thisP)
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

u8 fn_1_2046C(M784MODELREC *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}

void fn_1_204B0(M784MODELREC *thisP)
{
    Hu3DMotionCalc(thisP->model);
}

void fn_1_204E0(M784MODELREC *thisP)
{
    Hu3DMotionOverlayReset(thisP->model);
}

void fn_1_20510(M784MODELREC *thisP, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(thisP->model, objName, attr);
}

void fn_1_20550(M784MODELREC *thisP, char *objName, s16 hookModel)
{
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}

void fn_1_20590(M784MODELREC *thisP)
{
    Hu3DModelHookReset(thisP->model);
}

/* Moves model `dst` to the position of an object of this model. */
void fn_1_205C0(M784MODELREC *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}

void fn_1_20614(void)
{
    lbl_1_bss_100 = 1;
}

void fn_1_20628(void)
{
    lbl_1_bss_101 = 1;
}

/* ======== Slice 0x2063C-0x22D60: vector erase, Mersenne twister RNG, char/pad wrappers, s16 vector (same code as m782DLL) ======== */

/* vector::erase(it): shifts the tail down and returns it. */
#pragma dont_inline off
static void **M784Vec_End2(M784VEC *v)
{
    void ***pd = (void ***)&v->data;

    return *pd + v->count;
}

void **fn_1_2063C(M784VEC *v, void **it)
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

/* Mersenne twister state: 624 words and the index. */
typedef struct M784MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M784MT;

extern u32 lbl_1_rodata_1008[2];
extern u32 lbl_1_rodata_FC0[2]; /* Mersenne twister mag01 {0, 0x9908B0DF} */

/* init_genrand. */
void fn_1_206CC(M784MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}

/* init_by_array. */
void fn_1_20740(M784MT *r, u32 *key, u32 len)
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

/* genrand_int32. */
#pragma dont_inline off
u32 fn_1_20904(M784MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_FC0[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_FC0[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_FC0[y & 1];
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
u32 fn_1_20A90(M784MT *r)
{
    return fn_1_20904(r) >> 1;
}

/* genrand_real variants (float / double results from one or two tempered words). */
f32 fn_1_20C28(M784MT *r)
{
    return fn_1_20904(r) * 2.3283064e-10f;
}

f32 fn_1_20DEC(M784MT *r)
{
    return fn_1_20904(r) * 2.3283064e-10f;
}

f32 fn_1_20FB0(M784MT *r)
{
    return (0.5f + fn_1_20904(r)) * 2.3283064e-10f;
}

f64 fn_1_21184(M784MT *r)
{
    u32 a = fn_1_20904(r) >> 5;
    u32 b = fn_1_20904(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}

f32 fn_1_214FC(M784MT *r)
{
    u32 v = fn_1_20904(r) >> 9;

    return v * 1.1920929e-7f;
}
#pragma dont_inline on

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

extern M784MT lbl_1_bss_108;
extern u8 lbl_1_data_15F8; /* rumble enabled */
extern u16 lbl_1_data_15FA; /* s16 vector fill value (0) */
extern char lbl_1_data_15FC[];
extern char lbl_1_data_1611[];
extern char lbl_1_data_162B[];
extern u32 lbl_1_rodata_FF8[4];
extern void *memmove(void *dst, const void *src, u32 n);
extern void *memcpy(void *dst, const void *src, u32 n);

void fn_1_2178C(M784CHROBJ *o, s32 slot);
void fn_1_22724(M784S16VEC *v, u32 n, u16 *valp);
void fn_1_22820(M784S16VEC *v, u16 *pos, u32 n, u16 *val);

#define CHROBJ ((M784CHROBJ *)p)

void *fn_1_216CC(void *p, s32 slot, s32 arg)
{
    fn_1_2178C(CHROBJ, slot);
    fn_1_14500(&CHROBJ->ch, GwPlayerConf[slot].charNo, arg);
    return p;
}

void *fn_1_21734(void *p, s16 del)
{
    if (CHROBJ != 0) {
        fn_1_146FC(&CHROBJ->ch, 0);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

void fn_1_2178C(M784CHROBJ *o, s32 slot)
{
    o->slot = slot;
}

s32 fn_1_21834(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}

s32 fn_1_21794(void *p)
{
    s32 pad;

    if ((u8)fn_1_21834(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}

s32 fn_1_217FC(void *p)
{
    return GwPlayerConf[CHROBJ->slot].charNo;
}

s16 fn_1_21818(void *p)
{
    return GwPlayerConf[CHROBJ->slot].grp;
}

s32 fn_1_21860(void *p)
{
    return GwPlayerConf[CHROBJ->slot].dif;
}

/* Rumble request (type 0..2) for player *p, only when rumble is enabled. */
void fn_1_2187C(s32 *self, s32 type, s32 time)
{
    s32 player;

    if (lbl_1_data_15F8 != 0) {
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

/* True when every human player's pad is connected and has rumble. */
s32 fn_1_2194C(void)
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
    fn_1_22724(pv2, 4, &lbl_1_data_15FA);
    v.count = 0;
    for (i = 0; i < 4; i++) {
        if (GwPlayerConf[i].iscom == 0) {
            at = v.data + v.count;
            fn_1_22820(&v, at, 1, (u16 *)&GwPlayerConf[i].padNo);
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
        if ((s16)HuPadStatGet(pad) != 0 || (HuPadRumbleGet() & lbl_1_rodata_FF8[(s16)pad]) != 0) {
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

/* Vector buffer owners (same shapes as fn_1_131C / 13B0 / 14D0). */
M784VEC *fn_1_21B04(M784VEC *v, s16 del)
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

M784VEC *fn_1_21B98(M784VEC *v, s16 del)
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

M784VEC *fn_1_226A0(M784VEC *v, s16 del)
{
    if (v != 0) {
        void *const *p = &v->data;

        if (*p != 0) {
            void **q = &v->data;
            void *d = *q;

            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* Pad readers for the char object's pad (padNo -1 = COM / no pad -> 0). */
#pragma dont_inline off
static s32 M784_ChrIsCom(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}

static s32 M784_ChrPad(void *p)
{
    return (u8)M784_ChrIsCom(p) ? -1 : GwPlayerConf[CHROBJ->slot].padNo;
}

s32 fn_1_21C24(void *p)
{
    s32 pad = M784_ChrPad(p);
    return pad < 0 ? 0 : HuPadBtn[pad];
}

s32 fn_1_21CD4(void *p)
{
    s32 pad = M784_ChrPad(p);
    return pad < 0 ? 0 : HuPadBtnDown[pad];
}

s32 fn_1_21D84(void *p)
{
    s32 pad = M784_ChrPad(p);
    return pad < 0 ? 0 : HuPadBtnRep[pad];
}

f32 fn_1_21E34(void *p)
{
    s32 pad = M784_ChrPad(p);
    return pad < 0 ? 0.0f : HuPadStkXf[pad];
}

f32 fn_1_21EFC(void *p)
{
    s32 pad = M784_ChrPad(p);
    return pad < 0 ? 0.0f : HuPadStkYf[pad];
}

f32 fn_1_21FC4(void *p)
{
    s32 pad = M784_ChrPad(p);
    return pad < 0 ? 0.0f : HuPadSubStkXf[pad];
}

f32 fn_1_2208C(void *p)
{
    s32 pad = M784_ChrPad(p);
    return pad < 0 ? 0.0f : HuPadSubStkYf[pad];
}

f32 fn_1_22154(void *p)
{
    s32 pad = M784_ChrPad(p);
    return pad < 0 ? 0.0f : HuPadTrigLf[pad];
}

f32 fn_1_2221C(void *p)
{
    s32 pad = M784_ChrPad(p);
    return pad < 0 ? 0.0f : HuPadTrigRf[pad];
}

s32 fn_1_222E4(void *p)
{
    s32 pad = M784_ChrPad(p);
    return pad < 0 ? 0 : HuPadDStk[pad];
}

s32 fn_1_22390(void *p)
{
    s32 pad = M784_ChrPad(p);
    return pad < 0 ? 0 : HuPadDStkRep[pad];
}

s32 fn_1_2243C(void *p)
{
    s32 pad = M784_ChrPad(p);
    return pad < 0 ? 0 : HuPadDStkDown[pad];
}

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
} M784CHR;

static s32 M783_ChrIsCom(M784CHR *p)
{
    return GwPlayerConf[p->slot].iscom != 0;
}
static s32 M783_ChrPad(M784CHR *p)
{
    return (u8)M783_ChrIsCom(p) ? -1 : GwPlayerConf[p->slot].padNo;
}
s32 fn_1_224E8(M784CHR *p)
{
    s32 pad = M783_ChrPad(p);

    return pad < 0 ? 0 : (u16)(s32)HuPadStkDirGet(pad);
}

s32 fn_1_22594(M784CHR *p)
{
    s32 pad = M783_ChrPad(p);

    return pad < 0 ? 0 : (u16)(s32)HuPadSubStkDirGet(pad);
}
#pragma dont_inline on

f32 fn_1_22640(M784CHROBJ *o)
{
    s32 ch = GwPlayerConf[o->slot].charNo;

    return CharModelHeightGet(ch);
}

void fn_1_22690(u8 v)
{
    lbl_1_data_15F8 = v;
}

/* vector<s16>(n, value). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_22724 {
extern "C" char lbl_1_data_1611[];
extern "C" char lbl_1_data_15FC[];
extern "C" void fn_1_22724(__vector<u16, lbl_1_data_1611> *self, u32 count, const u16 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_15FC);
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

/* MSL vector<s16>::insert helpers. */
#pragma dont_inline off
static u32 S16V_AllocMax(void)
{
    return 0x7FFFFFFF;
}

static u32 S16V_MaxSize2(M784S16VEC *v)
{
    return S16V_AllocMax();
}

static u32 S16V_MaxSize(M784S16VEC *v)
{
    return S16V_MaxSize2(v);
}

static u32 S16V_Capacity(M784S16VEC *v)
{
    return v->unk0;
}

static u16 *S16V_End(M784S16VEC *v)
{
    u16 **p = &v->data;

    return *p + v->count;
}

static u16 *S16V_Begin(M784S16VEC *v)
{
    u16 **p = &v->data;

    return *p;
}

/* vector<s16>::insert(pos, n, value). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_22820 {
extern "C" char lbl_1_data_1611[];
extern "C" char lbl_1_data_162B[];
extern "C" void fn_1_22820(__vector<u16, lbl_1_data_1611> *self, u16 *position, u32 count, const u16 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_162B);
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

#pragma dont_inline on

/* Game RNG wrappers around the shared Mersenne twister instance bss_A0. */
void RandSeed(u32 seed)
{
    fn_1_206CC(&lbl_1_bss_108, seed);
}

s32 RandNext(void)
{
    return fn_1_20A90(&lbl_1_bss_108);
}

/* Random integer in 0..n-1 (0 when n == 0). */
s32 RandMod(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_20A90(&lbl_1_bss_108) % n;
    }
    return r;
}

f32 fn_1_22C84(void)
{
    return fn_1_214FC(&lbl_1_bss_108);
}

f32 fn_1_22CAC(f32 scale)
{
    return scale * fn_1_21184(&lbl_1_bss_108);
}

/* Random float in [a, b). */
f32 fn_1_22CE4(f32 a, f32 b)
{
    return a + (b - a) * fn_1_20C28(&lbl_1_bss_108);
}

void fn_1_22D34(void)
{
    fn_1_206CC(&lbl_1_bss_108, 5489);
}

#pragma dont_inline reset
