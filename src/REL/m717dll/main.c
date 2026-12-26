#include "dolphin.h"
#include "game/frand.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/gamework.h"
#include "game/hsfex.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/mgactor.h"
#include "game/mgscore.h"
#include "game/mgseq.h"
#include "game/mgtimer.h"
#include "game/mic.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/window.h"

/* m717: 4 player microphone minigame on the "Sequence Manager Example" template (same engine code
 * as m712 and m754). C++ style classes: every class has a vtable pointer at +4 (the hook model
 * class at +0) and the OMOBJ's work[0] points back at the instance; slot 2 of the vtable is the
 * per frame update. Objects are heap allocated with HuMemDirectMallocNum. Class state machines
 * hold a pointer to member function (M717PMF) at +0x10. */

extern void *memset(void *dst, int val, u32 n);
extern void OSReport(const char *fmt, ...);
extern void *__construct_array(void *ptr, void *ctor, void *dtor, u32 size, u32 count);
extern void __destroy_arr(void *ptr, void *dtor, u32 size, u32 count);

typedef void (*M717VFUNC)(void *self);

typedef struct M717PMF_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vtIdx; /* -1 for a direct function */
    /* 0x08 */ void *fn;
} M717PMF;

/* The original TU is C++ and the state / step functions are member functions called through M717PMF. The
 * functions that make those calls are compiled in `#pragma cplusplus` regions (extern "C" keeps their names);
 * M717Obj stands for the owning class, only its member pointer types are used. */
#pragma cplusplus on
struct M717Obj;
typedef void (M717Obj::*M717StateFn)(s32 idx);
typedef u8 (M717Obj::*M717StepFn)(const void *step);

/* Virtual interfaces of the object classes: M717BASE (vtable after the 4 byte prio word, slot 0 = per frame
 * update) and M717HOOK (vtable first, slot 0 = draw hook). */
struct M717ObjVirt {
    s32 prio;
    virtual void Exec();
};
struct M717HookVirt {
    virtual void Draw(Mtx *mtx);
};

/* Vec as the original C++ class: memberwise operator=, trivial copy constructor. */
struct M717VecObj {
    f32 x;
    f32 y;
    f32 z;
    M717VecObj &operator=(const M717VecObj &o)
    {
        x = o.x;
        y = o.y;
        z = o.z;
        return *this;
    }
};
extern "C" M717VecObj fn_1_2898(Vec a, Vec b, s32 cur, s32 max);
extern "C" M717VecObj fn_1_5E38(Vec eye, Vec target);
#pragma cplusplus reset

/* Call the member function stored in an M717PMF (C++ only). */
#define M717_PMF_CALL(obj, pmf, type) (((M717Obj *)(obj))->*(*(type *)&(pmf)))

/* Assign a state function. */
#define M717_SETSTATE(obj, d) \
    do { \
        M717PMF tmp = (d); \
        (obj)->state = tmp; \
    } while (0)

/* Collision body (inside a dart, a target or a player), registered in the 30 slot body list (bss_0.list). */
typedef struct M717Body_s {
    /* 0x00 */ u8 kind; /* 0 = unused slot */
    /* 0x01 */ u8 pad01[3];
    /* 0x04 */ u32 id; /* collision bit of this body */
    /* 0x08 */ u16 shape; /* 0 sphere, 1 segment, 2 flat circle */
    /* 0x0A */ u8 pad0A[2];
    /* 0x0C */ u32 mask; /* bits of the bodies it collides with */
    /* 0x10 */ u32 hit; /* bits of the bodies it touched this frame */
    /* 0x14 */ u32 block; /* bits of the bodies that block it */
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec end; /* x = radius for circles and spheres; segment end for walls */
    /* 0x30 */ u8 unk30[0x5C - 0x30];
} M717BODY; /* size 0x5C */

/* Pointer list with 30 slots (bss_0.list). */
typedef struct M717List_s {
    /* 0x00 */ M717BODY *list[30];
    /* 0x78 */ s32 unk78;
} M717LIST; /* size 0x7C */

/* Base object (C++ class with a vtable); the OMOBJ's work[0] points back at it. */
typedef struct M717Base_s {
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 */ M717VFUNC *vtbl; /* [2] = update */
    /* 0x08 */ s16 prio;
    /* 0x0A */ u16 mdlcnt;
    /* 0x0C */ u16 mtncnt;
    /* 0x0E */ u8 pad0E[2];
} M717BASE; /* size 0x10 */

/* Hu3D hook model class (vtable at +0); hookData of the model points back at it. */
typedef struct M717Hook_s {
    /* 0x00 */ M717VFUNC *vtbl; /* [2] = draw */
    /* 0x04 */ HU3DMODEL *model;
    /* 0x08 */ s16 mdl;
} M717HOOK; /* size 0xC */

/* One script step of a player or npc: cmd indexes the 9 step functions (data_408..468 for players, data_768..7E0
 * for the npc). The step function returns 1 when it is done. */
typedef struct M717Step_s {
    /* 0x00 */ s32 cmd;
    /* 0x04 */ s32 idx; /* waypoint index (data_304) or other int argument, -1 for none */
    /* 0x08 */ f32 arg; /* angle or speed argument */
    /* 0x0C */ s32 count; /* frame count, -1 for none */
    /* 0x10 */ s32 motion; /* index into the player's motion table to switch to, -1 keeps the current one */
} M717STEP; /* size 0x14 */

/* Game manager object (bss_0.game, prio 0x6C, 36 models, 8 motions). */
typedef struct M717Game_s {
    /* 0x00 */ M717BASE base;
    /* 0x10 */ ANIMDATA *anim[1]; /* HuSprAnimRead of rodata_65C */
    /* 0x14 */ s16 bgm; /* stream id of the BGM, -1 while it has not started */
    /* 0x16 */ u16 flags; /* bit n: player n finished its intro walk; 0x10 = npc intro done; 0x1F = all done */
    /* 0x18 */ u8 done; /* set when the current phase may advance (MgSeqModeNext) */
    /* 0x19 */ u8 micDone; /* the mic selection of the player in micPlayer has a response */
    /* 0x1A */ u8 winner[4]; /* 1 for each player with the best score */
    /* 0x1E */ s16 micPlayer; /* human player whose mic setup is running (0..3) */
    /* 0x20 */ s16 win; /* HuWin id of the mic setup message window */
    /* 0x22 */ s16 mdlA[13]; /* floor / decoration models (one per row of rodata_6C4) */
    /* 0x3C */ s16 mdlB[13]; /* their overlay models (layer 3) */
    /* 0x56 */ u8 unk56[2];
    /* 0x58 */ s32 phase; /* step inside the mode, +1 each time a phase advances */
    /* 0x5C */ s32 camPhase; /* state of the intro camera / shadow fly in (1C30) */
    /* 0x60 */ s32 camFrame;
    /* 0x64 */ s32 unk64;
    /* 0x68 */ u8 ready; /* set at the end of the setup, gates 1C30 */
    /* 0x69 */ u8 pad69[3];
} M717GAME; /* size 0x6C */

/* One of the 4 players (prio 0x66, bss_0.players[i]); wraps a MGPLAYER. State machine at +0x10 runs the scripts
 * from rodata_FF0 / 1010 / 1028 through step functions 7F38..826C. */
typedef struct M717Player_s {
    /* 0x00 */ M717BASE base;
    /* 0x10 */ M717PMF state;
    /* 0x1C */ MGPLAYER *mg;
    /* 0x20 */ s32 no; /* player number 0..3 */
    /* 0x24 */ s32 unk24;
    /* 0x28 */ s32 padNo;
    /* 0x2C */ s32 charNo;
    /* 0x30 */ f32 stickX;
    /* 0x34 */ f32 stickY;
    /* 0x38 */ u16 btnDown;
    /* 0x3A */ u16 btn;
    /* 0x3C */ s16 mdl; /* character model */
    /* 0x3E */ s16 mdlNull; /* locator model (motion position source) */
    /* 0x40 */ s16 light; /* Hu3DLLight id */
    /* 0x42 */ u8 pad42[2];
    /* 0x44 */ Vec pos;
    /* 0x50 */ Vec prevPos;
    /* 0x5C */ f32 rotY;
    /* 0x60 */ u8 unk60[0x6C - 0x60];
    /* 0x6C */ s16 sub; /* sub state of the mode state functions */
    /* 0x6E */ u8 pad6E[2];
    /* 0x70 */ s32 throwFrame; /* frames since the throw motion started */
    /* 0x74 */ s32 count; /* number of steps for the current script */
    /* 0x78 */ s16 throwState; /* 0 idle, set to 1 by the pad / COM AI to throw, 2 wait for the release, 3 wait for the motion end */
    /* 0x7A */ u8 pad7A[2];
    /* 0x7C */ s32 mot[8]; /* CharMotionCreate ids of rodata data_1F0 */
    /* 0x9C */ s32 curMot;
    /* 0xA0 */ s32 stepIdx; /* current script step */
    /* 0xA4 */ s32 stepFrame; /* frames spent in the current step */
    /* 0xA8 */ s32 unkA8;
    /* 0xAC */ M717PMF step; /* copy of the PMF of the running step */
    /* 0xB8 */ u8 isCom; /* COM controlled (1) */
    /* 0xB9 */ u8 padB9;
    /* 0xBA */ s16 comLevel; /* COM level 0..3, row of the AI tables */
    /* 0xBC */ s16 aiState; /* COM random action state (995C) */
    /* 0xBE */ u8 padBE[2];
    /* 0xC0 */ s32 aimTarget; /* target kind (0..3) the COM aims at */
    /* 0xC4 */ f32 aimOfs; /* COM aim offset */
} M717PLAYER; /* size 0xC8 */

/* Score display class (bss_0.score, prio 0x6A). One slot per player. */
typedef struct M717ScoreSlot_s {
    /* 0x00 */ s16 box; /* MgScoreBox group id */
    /* 0x02 */ u8 pad02[2];
    /* 0x04 */ MGSCORE *score;
    /* 0x08 */ u8 unk08[0x14 - 0x08];
    /* 0x14 */ s32 value; /* player score, written by the dart code */
    /* 0x18 */ s32 shown; /* y offset currently shown */
} M717SCORESLOT; /* size 0x1C */

typedef struct M717Score_s {
    /* 0x00 */ M717BASE base;
    /* 0x10 */ M717PMF state;
    /* 0x1C */ M717SCORESLOT slot[4];
    /* 0x8C */ u8 unk8C;
    /* 0x8D */ u8 pad8D[3];
    /* 0x90 */ s32 timer;
} M717SCORE; /* size 0x94 */

/* One dart / blown arrow (A5B0 class): 2 models and a collision body. */
typedef struct M717Dart_s {
    /* 0x00 */ s16 mdl;
    /* 0x02 */ s16 mdl2;
    /* 0x04 */ s16 idx;
    /* 0x06 */ s16 stateNo;
    /* 0x08 */ M717PMF state;
    /* 0x14 */ Vec pos;
    /* 0x20 */ Vec vel;
    /* 0x2C */ Mtx mtx;
    /* 0x5C */ f32 unk5C;
    /* 0x60 */ s32 hit; /* target number hit, -1 for none */
    /* 0x64 */ s32 trail; /* trail particle counter */
    /* 0x68 */ M717BODY body;
} M717DART; /* size 0xC4 */

/* Dart launcher class (bss_0.darts, prio 0x68): 5 darts. */
typedef struct M717Darts_s {
    /* 0x00 */ M717BASE base;
    /* 0x10 */ M717PMF state;
    /* 0x1C */ s16 unk1C; /* player number whose turn it is (score slot of the points), set by the game object */
    /* 0x1E */ s16 mdl[2]; /* dart models handed in by the game object */
    /* 0x22 */ u8 unk22[2];
    /* 0x24 */ s32 used; /* darts launched so far (index of the next one, max 5) */
    /* 0x28 */ u8 flag28; /* turn over: set when the 5th dart landed or the MgTimer ran out */
    /* 0x29 */ u8 pad29[3];
    /* 0x2C */ Vec pos; /* position of the blowpipe locator */
    /* 0x38 */ M717DART dart[5];
} M717DARTS; /* size 0x40C (0x38 + 5 * 0xC4) */

/* One target (4 kinds worth 10, 20, 30 and 50 points). */
typedef struct M717Target_s {
    /* 0x00 */ s16 mdl;
    /* 0x02 */ s16 mdl2;
    /* 0x04 */ s16 step; /* animation step 0..8 of fn_1_C584 */
    /* 0x06 */ u8 pad06[2];
    /* 0x08 */ Vec pos;
    /* 0x14 */ Vec pos2;
    /* 0x20 */ Vec rot;
    /* 0x2C */ M717BODY body;
} M717TARGET; /* size 0x88 */

/* Target class (bss_0.targets, prio 0x65). */
typedef struct M717Targets_s {
    /* 0x00 */ M717BASE base;
    /* 0x10 */ M717PMF state;
    /* 0x1C */ s16 mdl[9]; /* [0] base model, [1..4] targets, [5..8] their hook models */
    /* 0x2E */ u16 unk2E;
    /* 0x30 */ s32 unk30;
    /* 0x34 */ u8 unk34[0x40 - 0x34];
    /* 0x40 */ s32 hit; /* -1 for none */
    /* 0x44 */ M717TARGET target[4];
    /* 0x264 */ s16 mdlPoint;
    /* 0x266 */ u8 pad266[2];
    /* 0x268 */ Vec pointPos;
    /* 0x274 */ Vec pointPos2;
    /* 0x280 */ u8 unk280;
    /* 0x281 */ u8 pad281[3];
} M717TARGETS; /* size 0x284 */

/* One listener setup of the mic (stack local table of CDF0). */
typedef struct M717MicListen_s {
    /* 0x00 */ MCResponseCallback cb;
    /* 0x04 */ s32 base; /* message base of the select window */
    /* 0x08 */ s16 count;
    /* 0x0C */ f32 x;
    /* 0x10 */ f32 y;
} M717MICLISTEN; /* size 0x14 */

/* Microphone / voice recognition session class (bss_0.mic, prio 0x6B). */
typedef struct M717Mic_s {
    /* 0x00 */ M717BASE base;
    /* 0x10 */ M717PMF state;
    /* 0x1C */ u8 unk1C[4];
    /* 0x20 */ s16 ctx[2]; /* HuMCContextCreate ids of /mic/ctx/mg_yes and m717_words */
    /* 0x24 */ s16 unk24;
    /* 0x26 */ s16 unk26;
    /* 0x28 */ u8 listening; /* HuMC listener and select window are alive */
    /* 0x29 */ u8 pad29[3];
} M717MIC; /* size 0x2C */

/* Npc / host character class (bss_0.npc, prio 0x67). */
typedef struct M717Npc_s {
    /* 0x00 */ M717BASE base;
    /* 0x10 */ M717PMF state;
    /* 0x1C */ s16 mdl; /* character model */
    /* 0x1E */ s16 hookMdl; /* model on the item hook, -1 for none */
    /* 0x20 */ s16 mot[7]; /* motion ids handed in by the game object */
    /* 0x2E */ s16 curMot; /* playing motion (7 at the start = none) */
    /* 0x30 */ Vec pos;
    /* 0x3C */ f32 rotY;
    /* 0x40 */ s16 unk40; /* sub state of the mode state functions */
    /* 0x42 */ u8 pad42[2];
    /* 0x44 */ s32 stepIdx; /* current script step */
    /* 0x48 */ s32 stepFrame; /* frames spent in the current step */
    /* 0x4C */ s32 hookIdx; /* index of the prop on the hook (rodata_12F8), -1 for none */
    /* 0x50 */ M717PMF step; /* copy of the PMF of the running step */
    /* 0x5C */ s16 unk5C; /* debug: motion shown by the pad 4 cycling */
    /* 0x5E */ u8 pad5E[2];
} M717NPC; /* size 0x60 */

/* Particle effect class (bss_0.part, prio 0x69). */
typedef struct M717Part_s {
    /* 0x00 */ M717BASE base;
    /* 0x10 */ ANIMDATA *anim;
    /* 0x14 */ struct {
        HU3D_PARTICLE *particle;
        s16 mdl;
        s16 idx; /* next particle to recycle */
    } part[2];
} M717PART; /* size 0x24 */

/* Segment of the course (XZ plane). */
typedef struct M717Seg_s {
    /* 0x00 */ Vec a;
    /* 0x0C */ Vec b;
} M717SEG; /* size 0x18 */

typedef struct M717SegEnt_s {
    /* 0x00 */ M717SEG *seg;
    /* 0x04 */ Vec d; /* a - b (y unused) */
    /* 0x10 */ f32 lenSq;
} M717SEGENT; /* size 0x14 */

/* Body registered with the course (walls push it back). */
typedef struct M717CBody_s {
    /* 0x00 */ u8 kind;
    /* 0x01 */ u8 unk1;
    /* 0x02 */ s16 id; /* last wall segment touched */
    /* 0x04 */ s16 prev;
    /* 0x06 */ u8 unk6[2];
    /* 0x08 */ Vec *pos;
    /* 0x0C */ Vec push; /* push direction set by the walls (y unused) */
    /* 0x18 */ f32 radius;
} M717CBODY;

/* Unused wall course left over from the template (nothing calls E0A0..E420): wall segments plus up to 10 tracked
 * bodies. */
typedef struct M717Course_s {
    /* 0x000 */ M717SEG *segs;
    /* 0x004 */ s32 count;
    /* 0x008 */ M717SEGENT ent[20];
    /* 0x198 */ Vec center;
    /* 0x1A4 */ void *slot[10];
    /* 0x1CC */ s32 unk1CC;
} M717COURSE; /* size 0x1D0 */

/* Module work (bss_0). */
typedef struct M717Work_s {
    /* 0x00 */ OMOBJMAN *man;
    /* 0x04 */ MGTIMER *timer;
    /* 0x08 */ M717GAME *game;
    /* 0x0C */ M717LIST *list;
    /* 0x10 */ M717PLAYER *players[4];
    /* 0x20 */ M717DARTS *darts;
    /* 0x24 */ M717TARGETS *targets;
    /* 0x28 */ M717SCORE *score;
    /* 0x2C */ M717PART *part;
    /* 0x30 */ M717MIC *mic;
    /* 0x34 */ M717NPC *npc;
} M717WORK; /* size 0x38 */

/* Per camera work (bss_40 + 0x24, 1 camera). Camera 0 renders with camera bit 1. */
typedef struct M717Cam_s {
    /* 0x00 */ s16 mdl[16]; /* camera motion models, one per loaded motion */
    /* 0x20 */ s16 cur; /* playing motion index, -1 for none */
    /* 0x22 */ u8 playing;
    /* 0x23 */ u8 pad23;
    /* 0x24 */ s16 mode; /* 0 none, 1 shake, 2 wobble, 3 offset */
    /* 0x26 */ u8 pad26[2];
    /* 0x28 */ s32 frames;
    /* 0x2C */ f32 amp;
    /* 0x30 */ f32 step;
    /* 0x34 */ f32 t;
    /* 0x38 */ f32 angle;
    /* 0x3C */ u8 stopAtZero;
    /* 0x3D */ u8 pad3D[3];
    /* 0x40 */ Vec pos;
    /* 0x4C */ Vec target;
    /* 0x58 */ Vec posVel;
    /* 0x64 */ Vec targetVel;
    /* 0x70 */ Vec savedPos;
    /* 0x7C */ Vec savedTarget;
} M717CAM; /* size 0x88 */

typedef struct M717CamWork_s {
    /* 0x00 */ s16 mot[16]; /* loaded camera motions */
    /* 0x20 */ s16 motCnt;
    /* 0x22 */ u8 unk22[2];
    /* 0x24 */ M717CAM cam[1];
    /* 0xAC */ u8 padAC[4];
} M717CAMWORK; /* size 0xB0 */

#define M717_CAM(i) (&lbl_1_bss_40.cam[i])

/* Rows of rodata_6C4: floor decoration models placed around the arena. */
typedef struct M717FloorEnt_s {
    /* 0x00 */ s16 id; /* index into the game object's model ids, -1 for none, 0x23 for the animated joint model */
    /* 0x02 */ s16 pad;
    /* 0x04 */ f32 rotY;
    /* 0x08 */ Vec ofs;
} M717FLOORENT; /* size 0x14 */

/* Prototypes, in address order. */
void ObjectSetup(void);
void fn_1_168(void);
void fn_1_1AC(s16 mode, s16 frame);
void fn_1_1CC(s16 mode, s16 frame);
void fn_1_1D0(s16 mode, s16 frame);
void fn_1_1D4(s16 mode, s16 frame);
void fn_1_1D8(s16 mode, s16 frame);
void fn_1_1DC(s16 mode, s16 frame);
void fn_1_1E0(s16 mode, s16 frame);
void fn_1_1E4(s16 mode, s16 frame);
void fn_1_1E8(s16 mode, s16 frame);
M717BASE *fn_1_31C(M717BASE *self, s16 prio, u16 mdlcnt, u16 mtncnt);
M717BASE *fn_1_3D4(M717BASE *self, s16 del);
void fn_1_480(OMOBJ *obj);
M717HOOK *fn_1_4C8(M717HOOK *self, s16 layer);
M717HOOK *fn_1_554(M717HOOK *self, s16 del);
void fn_1_5B4(HU3DMODEL *model, Mtx *mtx);
M717GAME *fn_1_604(M717GAME *self);
M717GAME *fn_1_6E8(M717GAME *self, s16 del);
void fn_1_850(M717GAME *self);
void fn_1_10F4(M717GAME *self);
void fn_1_1774(M717GAME *self);
void fn_1_1A44(M717GAME *self);
void fn_1_1AB8(M717GAME *self);
void fn_1_1BAC(M717GAME *self);
void fn_1_1C30(M717GAME *self);
f32 fn_1_21FC(f32 a, f32 b, s32 cur, s32 max);
f32 fn_1_2260(f32 a, f32 b, s32 cur, s32 max);
f32 fn_1_22DC(f32 a, f32 b, s32 cur, s32 max);
f32 fn_1_2360(f32 p0, f32 p1, f32 p2, f32 t);
f32 fn_1_23C4(f32 pos, f32 *vel);
void fn_1_2418(Vec *out, Vec *a, Vec *b, s32 cur, s32 max);
void fn_1_2634(Vec *out, Vec *a, Vec *b, s32 cur, s32 max);
void fn_1_2B14(Vec *out, Vec *p0, Vec *p1, Vec *p2, f32 t);
void fn_1_2D88(Vec *in, Vec *out);
void fn_1_2F38(f32 *angle);
void fn_1_2FD8(Vec *rot);
f32 fn_1_31B0(f32 x, f32 y);
void fn_1_32E4(f32 *x, f32 *y, f32 max);
void fn_1_348C(s32 *x, s32 *y, f32 max);
void fn_1_36DC(f32 *x, f32 *y, f32 max, f32 scale);
void fn_1_38B8(Vec *pos, s32 cam);
void fn_1_3B50(s32 seId, Vec pos, s32 vol, f32 minPan, f32 maxPan, s32 cam);
void *fn_1_3E24(u32 size);
void *fn_1_3E54(u32 size);
void fn_1_3E84(void *ptr);
void fn_1_3EAC(void *ptr);
void fn_1_3ED4(void);
void fn_1_3F10(void);
void fn_1_4270(s32 cam);
void fn_1_4408(void);
void fn_1_44B0(s32 cam);
void fn_1_4530(s32 dataNum);
void fn_1_4640(s16 idx, s32 cam);
void fn_1_46E8(s16 idx, s32 cam);
void fn_1_4790(s32 cam);
s32 fn_1_47FC(s32 cam);
void fn_1_48A0(s32 frames, f32 amp, s32 cam);
void fn_1_49B0(s32 cam);
void fn_1_4C50(s32 cam);
void fn_1_4CFC(s32 cam);
void fn_1_4EE0(s32 cam);
void fn_1_4FD4(Vec *posOfs, Vec *targetOfs, s32 cam);
void fn_1_503C(s32 cam);
void fn_1_5220(s32 cam);
void fn_1_5684(s32 cam);
void fn_1_5EF4(Vec pos, Vec target, s32 cam);
void fn_1_63CC(Vec eye, Vec target, s32 cam);
void fn_1_6540(void);
void fn_1_6580(s32 cam);
M717PLAYER *fn_1_6DD8(M717PLAYER *self, s32 no, s32 padNo);
M717PLAYER *fn_1_6E88(M717PLAYER *self, s16 del);
void fn_1_6F00(M717PLAYER *self);
void fn_1_7284(M717PLAYER *self, u32 motion, u8 force, u8 noLoop, f32 shift);
void fn_1_733C(M717PLAYER *self);
void fn_1_742C(M717PLAYER *self);
s32 fn_1_74DC(M717PLAYER *self, Vec *target, f32 speed, f32 stopDist);
u8 fn_1_7840(M717PLAYER *self, f32 targetRot, f32 step);
void fn_1_79F4(M717PLAYER *self);
s32 fn_1_7A68(M717PLAYER *self);
void fn_1_7AD4(M717PLAYER *self);
void fn_1_7B18(M717PLAYER *self, s32 round);
void fn_1_7C78(M717PLAYER *self);
u8 fn_1_7CAC(M717PLAYER *self, const M717STEP *steps, s32 count);
s32 fn_1_7F38(M717PLAYER *self, M717STEP *step);
s32 fn_1_7F98(M717PLAYER *self, M717STEP *step);
u8 fn_1_7FF8(M717PLAYER *self, M717STEP *step);
s32 fn_1_81FC(M717PLAYER *self, M717STEP *step);
s32 fn_1_8224(M717PLAYER *self, M717STEP *step);
s32 fn_1_826C(M717PLAYER *self, M717STEP *step);
s32 fn_1_82C0(M717PLAYER *self, M717STEP *step);
s32 fn_1_83EC(M717PLAYER *self, M717STEP *step);
s32 fn_1_8558(M717PLAYER *self, M717STEP *step);
void fn_1_8710(M717PLAYER *self);
void fn_1_8758(M717PLAYER *self);
void fn_1_8B0C(M717PLAYER *self);
void fn_1_8E10(M717PLAYER *self);
void fn_1_9154(M717PLAYER *self);
void fn_1_94A4(M717PLAYER *self);
void fn_1_9524(M717PLAYER *self);
s32 fn_1_9954(void *mgPlayer);
void fn_1_995C(M717PLAYER *self);
void fn_1_9CF4(void);
void fn_1_9CF8(void);
void fn_1_9CFC(void);
void fn_1_9D00(void);
M717SCORE *fn_1_9D3C(M717SCORE *self);
M717SCORE *fn_1_9DA0(M717SCORE *self, s16 del);
void fn_1_9E40(M717SCORE *self);
void fn_1_A07C(M717SCORE *self);
void fn_1_A0FC(M717SCORE *self);
void fn_1_A2A4(M717SCORE *self);
void fn_1_A2EC(M717SCORE *self);
void fn_1_A3C4(M717SCORE *self);
void fn_1_A5AC(void);
M717DARTS *fn_1_A5B0(M717DARTS *self, s16 *mdl);
M717DARTS *fn_1_A680(M717DARTS *self, s16 del);
M717DART *fn_1_A6E4(M717DART *self, s16 del);
M717DART *fn_1_A73C(M717DART *self);
M717DARTS *fn_1_A778(M717DARTS *self, s16 del);
void fn_1_A82C(M717DARTS *self);
void fn_1_AAC4(M717DARTS *self, s32 player);
void fn_1_AC10(M717DARTS *self);
void fn_1_ADF4(M717DARTS *self);
void fn_1_AF48(M717DARTS *self, s32 idx);
void fn_1_AF4C(M717DARTS *self, s32 idx);
void fn_1_B4A8(M717DARTS *self, s32 idx);
void fn_1_B6E8(M717DARTS *self, s32 idx);
u8 fn_1_B8D4(M717DARTS *self, s32 idx);
void fn_1_BD00(M717DARTS *self);
void fn_1_BD48(M717DARTS *self);
void fn_1_BDB8(M717DARTS *self, s32 idx);
void fn_1_BF5C(void);
M717DARTS *fn_1_BF60(M717DARTS *self, s16 del);
M717TARGETS *fn_1_BFAC(M717TARGETS *self, s16 *mdl);
M717TARGETS *fn_1_C07C(M717TARGETS *self, s16 del);
M717TARGET *fn_1_C0E0(M717TARGET *self, s16 del);
M717TARGET *fn_1_C138(M717TARGET *self);
M717TARGETS *fn_1_C174(M717TARGETS *self, s16 del);
void fn_1_C1FC(M717TARGETS *self);
void fn_1_C4F8(M717TARGETS *self);
void fn_1_C584(M717TARGETS *self);
void fn_1_CB50(M717TARGETS *self);
void fn_1_CB98(M717TARGETS *self);
void fn_1_CC10(M717TARGETS *self);
void fn_1_CC38(void);
M717MIC *fn_1_CC3C(M717MIC *self);
M717MIC *fn_1_CCA0(M717MIC *self, s16 del);
void fn_1_CD38(M717MIC *self);
void fn_1_CDF0(M717MIC *self, s32 player, s32 listen);
void fn_1_CF64(M717MIC *self);
void fn_1_CFAC(MCResponse_s *response);
void fn_1_D040(MCResponse_s *response);
void fn_1_D0A4(M717MIC *self);
void fn_1_D0EC(M717MIC *self);
void fn_1_D15C(M717MIC *self);
void fn_1_D1C8(M717MIC *self);
u8 fn_1_D1CC(M717BODY *a, M717BODY *b);
u8 fn_1_D2A8(M717BODY *a, M717BODY *b);
u8 fn_1_D384(M717BODY *a, M717BODY *b);
u8 fn_1_D440(M717BODY *a, M717BODY *b);
u8 fn_1_D4E8(Vec *p, M717BODY *b);
u8 fn_1_D564(M717BODY *a, M717BODY *b);
M717LIST *fn_1_D984(M717LIST *self);
s16 fn_1_D9C0(M717LIST *self, M717BODY *body);
void fn_1_DA14(M717LIST *self, s16 idx);
void fn_1_DA44(M717LIST *self);
M717COURSE *fn_1_E0A0(M717COURSE *self);
M717COURSE *fn_1_E0DC(M717COURSE *self, s16 del);
void fn_1_E128(M717COURSE *self, M717SEG *seg, s32 count);
s16 fn_1_E2B8(M717COURSE *self, void *item);
void fn_1_E318(M717COURSE *self, s16 idx);
void fn_1_E34C(M717COURSE *self);
void fn_1_E420(M717COURSE *self, s32 obj, s32 seg);
M717NPC *fn_1_E878(M717NPC *self, s32 charNo, s16 *mdl);
M717NPC *fn_1_E934(M717NPC *self, s16 del);
void fn_1_E998(M717NPC *self);
void fn_1_EB1C(M717NPC *self, u32 motion, u8 force, u8 noLoop, f32 shift, u32 attr);
s32 fn_1_EBD8(M717NPC *self, Vec *target, f32 speed, f32 stopDist);
void fn_1_EE6C(M717NPC *self, f32 targetRot, f32 step);
void fn_1_EF80(M717NPC *self, s32 idx);
void fn_1_F054(M717NPC *self);
void fn_1_F114(M717NPC *self);
u8 fn_1_F148(M717NPC *self, const M717STEP *steps, s32 count);
s32 fn_1_F3D0(M717NPC *self, M717STEP *step);
s32 fn_1_F788(M717NPC *self, M717STEP *step);
s32 fn_1_FB40(M717NPC *self, M717STEP *step);
s32 fn_1_FD00(M717NPC *self, M717STEP *step);
s32 fn_1_FD28(M717NPC *self, M717STEP *step);
s32 fn_1_FDA0(M717NPC *self, M717STEP *step);
s32 fn_1_FE70(M717NPC *self, M717STEP *step);
s32 fn_1_FFA8(M717NPC *self, M717STEP *step);
s32 fn_1_100E4(M717NPC *self, M717STEP *step);
void fn_1_10114(M717NPC *self);
void fn_1_1015C(M717NPC *self);
void fn_1_10494(M717NPC *self);
void fn_1_108C8(M717NPC *self);
void fn_1_10B14(void);
M717PART *fn_1_10B18(M717PART *self);
M717PART *fn_1_10B7C(M717PART *self, s16 del);
void fn_1_10C20(M717PART *self);
void fn_1_10D84(M717PART *self, Vec pos, Vec vel, f32 scale);
void fn_1_10F94(void);
void fn_1_10F98(HU3DMODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
void fn_1_113E0(HU3DMODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
s32 fn_1_11828(M717PMF *pmf);
s32 fn_1_11858(M717PMF *a, M717PMF *b);
void fn_1_11894(void);
void fn_1_118C8(void);
void __ptmf_scall(void);
void fn_1_11924(void);
M717PMF *fn_1_1194C(s32 adj, M717PMF *src, M717PMF *dst);

/* Data */
MGSEQPARAM lbl_1_data_0 = { 0, 0, fn_1_1AC, fn_1_1CC, fn_1_1D0, fn_1_1D4, fn_1_1D8, fn_1_1DC, fn_1_1E0, fn_1_1E4, fn_1_1E8 };
char lbl_1_data_28[] = "******* Sequence Manager Example ObjectSetup *********\n";
char lbl_1_data_60[] = "move_all-updown-floor";  /* 24 bytes */
char *lbl_1_data_78[2] = { lbl_1_data_60, NULL };
char lbl_1_data_80[] = "m717-null9";
char lbl_1_data_8B[] = "m717-null10";
char lbl_1_data_97[] = "m717-null11";
char lbl_1_data_A3[] = "m717-null12";
char lbl_1_data_AF[] = "m717-null13";
char lbl_1_data_BB[] = "m717-null14";
char lbl_1_data_C7[] = "m717-null15";
char lbl_1_data_D3[] = "m717-null16";
char lbl_1_data_DF[] = "m717-null17";
char lbl_1_data_EB[] = "m717-null18";
char lbl_1_data_F7[] = "m717-null19";
char lbl_1_data_103[] = "m717-null20";
char lbl_1_data_10F[] = "m717-null21";  /* 12 bytes */
char *lbl_1_data_11C[13] = { lbl_1_data_80, lbl_1_data_8B, lbl_1_data_97, lbl_1_data_A3, lbl_1_data_AF, lbl_1_data_BB, lbl_1_data_C7, lbl_1_data_D3, lbl_1_data_DF, lbl_1_data_EB, lbl_1_data_F7, lbl_1_data_103, lbl_1_data_10F };
u32 lbl_1_data_150[12] = { 0x00010000, 0x00010001, 0x00010002, 0x00010003, 0x00010004, 0x00010005, 0x00010006, 0x00010007, 0x00010008, 0x00010009, 0x0001000A, 0x0001000B };
M717VFUNC lbl_1_data_1C4[3] = { NULL, NULL, (M717VFUNC)fn_1_10F4 };
M717VFUNC lbl_1_data_1D0[3] = { NULL, NULL, NULL };
M717VFUNC lbl_1_data_1DC[3] = { NULL, NULL, NULL };
f32 lbl_1_data_1E8[2] = { 980.665f, 0.0f };
u32 lbl_1_data_1F0[8] = { 0x00B00000, 0x00B00001, 0x00B00002, 0x00AA00AB, 0x00AA00AC, 0x00AA00AD, 0x00B00006, 0x00B00007 };
f32 lbl_1_data_210 = 980.665f;
char lbl_1_data_214[] = "m717-null1";
char lbl_1_data_21F[] = "m717-null2";
char lbl_1_data_22A[] = "m717-null3";
char lbl_1_data_235[] = "m717-null22";
char lbl_1_data_241[] = "m717-null25";
char lbl_1_data_24D[] = "m717-null26";
char lbl_1_data_259[] = "m717-null27";
char lbl_1_data_265[] = "m717-null28";
char lbl_1_data_271[] = "m717-null29";
char lbl_1_data_27D[] = "m717-null23";
char lbl_1_data_289[] = "m717-null24";
char lbl_1_data_295[] = "m717-null5";
char lbl_1_data_2A0[] = "m717-null6";
char lbl_1_data_2AB[] = "m717-null7";
char lbl_1_data_2B6[] = "m717-null8";  /* 12 bytes */
char *lbl_1_data_2C4[16] = { NULL, lbl_1_data_214, lbl_1_data_21F, lbl_1_data_22A, lbl_1_data_235, lbl_1_data_241, lbl_1_data_24D, lbl_1_data_259, lbl_1_data_265, lbl_1_data_271, lbl_1_data_27D, lbl_1_data_289, lbl_1_data_295, lbl_1_data_2A0, lbl_1_data_2AB, lbl_1_data_2B6 };
Vec lbl_1_data_304[16] = { { 0.0f, 0.0f, 1200.0f } };
M717PMF lbl_1_data_3C4 = { 0, -1, (void *)fn_1_8758 };
char lbl_1_data_3D0[] = "move_all-null-cha";  /* 20 bytes */
M717PMF lbl_1_data_3E4 = { 0, -1, (void *)fn_1_8B0C };
M717PMF lbl_1_data_3F0 = { 0, -1, (void *)fn_1_9154 };
M717PMF lbl_1_data_3FC = { 0, -1, (void *)fn_1_8E10 };
M717PMF lbl_1_data_408 = { 0, -1, (void *)fn_1_7F38 };
M717PMF lbl_1_data_414 = { 0, -1, (void *)fn_1_7F98 };
M717PMF lbl_1_data_420 = { 0, -1, (void *)fn_1_7FF8 };
M717PMF lbl_1_data_42C = { 0, -1, (void *)fn_1_81FC };
M717PMF lbl_1_data_438 = { 0, -1, (void *)fn_1_82C0 };
M717PMF lbl_1_data_444 = { 0, -1, (void *)fn_1_83EC };
M717PMF lbl_1_data_450 = { 0, -1, (void *)fn_1_8558 };
M717PMF lbl_1_data_45C = { 0, -1, (void *)fn_1_8224 };
M717PMF lbl_1_data_468 = { 0, -1, (void *)fn_1_826C };
M717PMF lbl_1_data_474 = { 0, -1, (void *)fn_1_94A4 };
M717PMF lbl_1_data_480 = { 0, -1, (void *)fn_1_94A4 };
M717PMF lbl_1_data_48C = { 0, -1, (void *)fn_1_9524 };
M717PMF lbl_1_data_498 = { 0, -1, (void *)fn_1_94A4 };
M717PMF lbl_1_data_4A4 = { 0, -1, (void *)fn_1_9524 };
M717PMF lbl_1_data_4B0 = { 0, -1, (void *)fn_1_94A4 };
M717PMF lbl_1_data_4BC = { 0, -1, (void *)fn_1_9524 };
M717VFUNC lbl_1_data_4C8[4] = { NULL, NULL, (M717VFUNC)fn_1_8710, NULL };
M717PMF lbl_1_data_4D8 = { 0, -1, (void *)fn_1_A2EC };
M717PMF lbl_1_data_4E4 = { 0, -1, (void *)fn_1_A3C4 };
M717VFUNC lbl_1_data_4F0[4] = { NULL, NULL, (M717VFUNC)fn_1_A2A4, NULL };
M717PMF lbl_1_data_500 = { 0, -1, (void *)fn_1_AF48 };
M717PMF lbl_1_data_50C = { 0, -1, (void *)fn_1_BDB8 };
char lbl_1_data_518[] = "all-fukiya-null";
M717PMF lbl_1_data_528 = { 0, -1, (void *)fn_1_AF48 };
M717PMF lbl_1_data_534 = { 0, -1, (void *)fn_1_AF4C };
M717PMF lbl_1_data_540 = { 0, -1, (void *)fn_1_B4A8 };
M717PMF lbl_1_data_54C = { 0, -1, (void *)fn_1_B6E8 };
M717PMF lbl_1_data_558 = { 0, -1, (void *)fn_1_BDB8 };
M717VFUNC lbl_1_data_564[3] = { NULL, NULL, (M717VFUNC)fn_1_BD00 };
char lbl_1_data_570[] = "all-trgfck10";
char lbl_1_data_57D[] = "all-trgfck20";
char lbl_1_data_58A[] = "all-trgfck30";
char lbl_1_data_597[] = "all-trgfck50";
char *lbl_1_data_5A4[4] = { lbl_1_data_570, lbl_1_data_57D, lbl_1_data_58A, lbl_1_data_597 };
char lbl_1_data_5B4[] = "all-trgt-point10";
char lbl_1_data_5C5[] = "all-trgt-point20";
char lbl_1_data_5D6[] = "all-trgt-point30";
char lbl_1_data_5E7[] = "all-trgt-point50";
char *lbl_1_data_5F8[4] = { lbl_1_data_5B4, lbl_1_data_5C5, lbl_1_data_5D6, lbl_1_data_5E7 };
M717PMF lbl_1_data_608 = { 0, -1, (void *)fn_1_CB98 };
char lbl_1_data_614[] = "m717-trgt-point0";  /* 20 bytes */
M717PMF lbl_1_data_64C = { 0, -1, (void *)fn_1_CC10 };
M717VFUNC lbl_1_data_658[4] = { NULL, NULL, (M717VFUNC)fn_1_CB50, NULL };
char lbl_1_data_668[] = "/mic/ctx/mg_yes";
char lbl_1_data_678[] = "/mic/ctx/m717_words";
M717PMF lbl_1_data_68C = { 0, -1, (void *)fn_1_D0EC };
M717PMF lbl_1_data_698 = { 0, -1, (void *)fn_1_D15C };
M717PMF lbl_1_data_6A4 = { 0, -1, (void *)fn_1_D1C8 };
M717VFUNC lbl_1_data_6B0[4] = { NULL, NULL, (M717VFUNC)fn_1_D0A4, NULL };
char lbl_1_data_6C0[] = "m717-null24";
char lbl_1_data_6CC[] = "m717-null30";
char lbl_1_data_6D8[] = "m717-null31";
char lbl_1_data_6E4[] = "m717-null4";  /* 12 bytes */
char *lbl_1_data_6F0[6] = { NULL, NULL, lbl_1_data_6C0, lbl_1_data_6CC, lbl_1_data_6D8, lbl_1_data_6E4 };
Vec lbl_1_data_708[6] = { { 0.0f, 0.0f, 1550.0f }, { 0.0f, 0.0f, 1200.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };
M717PMF lbl_1_data_750 = { 0, -1, (void *)fn_1_1015C };
char lbl_1_data_75C[] = "itemhook_R";  /* 12 bytes */
M717PMF lbl_1_data_768 = { 0, -1, (void *)fn_1_F3D0 };
M717PMF lbl_1_data_774 = { 0, -1, (void *)fn_1_F788 };
M717PMF lbl_1_data_780 = { 0, -1, (void *)fn_1_FB40 };
M717PMF lbl_1_data_78C = { 0, -1, (void *)fn_1_FD00 };
M717PMF lbl_1_data_798 = { 0, -1, (void *)fn_1_FD28 };
M717PMF lbl_1_data_7A4 = { 0, -1, (void *)fn_1_FDA0 };
M717PMF lbl_1_data_7B0 = { 0, -1, (void *)fn_1_FE70 };
M717PMF lbl_1_data_7BC = { 0, -1, (void *)fn_1_FFA8 };
M717PMF lbl_1_data_7C8 = { 0, -1, (void *)fn_1_100E4 };
M717PMF lbl_1_data_7D4 = { 0, -1, (void *)fn_1_10494 };
M717PMF lbl_1_data_7E0 = { 0, -1, (void *)fn_1_108C8 };
M717VFUNC lbl_1_data_7EC[3] = { NULL, NULL, (M717VFUNC)fn_1_10114 };
M717VFUNC lbl_1_data_7F8[3] = { NULL, NULL, (M717VFUNC)fn_1_10F94 };

/* Model load table entry (rodata, 0x2C bytes). */
typedef struct M717Model_s {
    /* 0x00 */ u32 dataNum;
    /* 0x04 */ s32 layer; /* -1 for none */
    /* 0x08 */ u8 shadowMap;
    /* 0x09 */ u8 shadow;
    /* 0x0C */ u32 attr;
    /* 0x10 */ Vec pos;
    /* 0x1C */ Vec rot;
    /* 0x28 */ char **shadowObjs;
} M717MODEL; /* size 0x2C */

const M717MODEL lbl_1_rodata_18[35] = {
    { 0x600000, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x600002, 0, 1, 0, 0x40000002, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x600003, 0, 0, 0, 0x40000002, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x600004, 0, 0, 0, 0x40000002, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x600005, 0, 0, 0, 0x40000002, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x600006, 0, 1, 0, 0x40000001, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x600007, 0, 0, 1, 0x40000002, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x60000B, 0, 1, 0, 0x0, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, lbl_1_data_78 },
    { 0x60000C, 0, 1, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, lbl_1_data_78 },
    { 0x60000D, 0, 1, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, lbl_1_data_78 },
    { 0x600017, 0, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x600018, 0, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x60000E, 0, 0, 1, 0x40000002, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x60000F, 0, 0, 0, 0x40000002, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x600010, 0, 0, 1, 0x40000002, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x600011, 0, 0, 0, 0x40000002, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x600012, 0, 0, 1, 0x40000002, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x600013, 0, 0, 0, 0x40000002, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x600014, 0, 0, 1, 0x40000002, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x600015, 0, 0, 0, 0x40000002, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x600016, 0, 0, 0, 0x40000002, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x600019, 0, 0, 1, 0x40000001, { 150.0f, 0.0f, 1550.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x60002A, 0, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x600021, 0, 0, 1, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x600022, 0, 0, 1, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x600023, 0, 0, 1, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x600024, 0, 0, 1, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x600025, 0, 0, 1, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x600026, 0, 0, 1, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x600027, 0, 0, 1, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x600028, 0, 0, 1, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x600029, 0, 0, 1, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x600009, 0, 0, 0, 0x40000001, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x60000A, 0, 0, 0, 0x40000001, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x60002F, 3, 0, 0, 0x40000002, { 0.0f, 0.0f, 0.0f }, { 0.0f, 2.0f, 0.0f }, NULL },
};
typedef struct M717CamMot_s {
    /* 0x00 */ u32 dataNum;
    /* 0x04 */ s16 mdl; /* index of the stage model the camera motion is attached to */
    /* 0x06 */ u8 set; /* start the motion right away */
    /* 0x07 */ u8 pad07;
} M717CAMMOT; /* size 0x8 */

const M717CAMMOT lbl_1_rodata_61C[8] = { { 0x60001A, 0x15, 1 }, { 0x60001B, 0x15, 0 }, { 0x60001C, 0x15, 0 }, { 0x60001D, 0x15, 0 }, { 0x60001E, 0x15, 0 }, { 0x60001F, 0x15, 0 }, { 0x600020, 0x15, 0 }, { 0x60002B, 0x16, 1 } };
const u32 lbl_1_rodata_65C[1] = { 0x0060002E };
const s16 lbl_1_rodata_660[2] = { 0, 0 };
const Vec lbl_1_rodata_664[8] = { { 0.0f, 1142.0f, 3166.0f }, { 0.0f, -800.0f, -525.0f }, { 0.0f, 1348.0f, 3268.0f }, { 0.0f, -75.0f, -275.0f }, { 0.0f, 1348.0f, 3268.0f }, { 0.0f, -75.0f, -275.0f }, { 0.0f, 931.0f, 2488.0f }, { 0.0f, -75.0f, 400.0f } };
const M717FLOORENT lbl_1_rodata_6C4[13] = { { 22, 0, 45.0f, { 0.0f, 12.0f, 15.0f } }, { 35, 0, 45.0f, { 0.0f, 12.0f, 15.0f } }, { -1, 0, 45.0f, { 0.0f, 1.0f, 0.0f } }, { 22, 0, 45.0f, { 0.0f, 1.0f, 0.0f } }, { 35, 0, 90.0f, { 0.0f, 1.0f, 0.0f } }, { 22, 0, 90.0f, { 0.0f, 1.0f, 0.0f } }, { 22, 0, 315.0f, { 0.0f, 12.0f, 15.0f } }, { 22, 0, 315.0f, { 0.0f, 12.0f, 15.0f } }, { 22, 0, 315.0f, { 0.0f, 12.0f, 15.0f } }, { 35, 0, 315.0f, { 0.0f, 1.0f, 0.0f } }, { -1, 0, 270.0f, { 0.0f, 1.0f, 0.0f } }, { 35, 0, 270.0f, { 0.0f, 1.0f, 0.0f } }, { -1, 0, 270.0f, { 0.0f, 1.0f, 0.0f } } };
const f32 lbl_1_rodata_888[16] = { 0.0f, 0.0f, 640.0f, 480.0f, 322.0f, 2.0f, 316.0f, 476.0f, 636.0f, 476.0f, 0.0f, 0.0f, 636.0f, 476.0f, 0.0f, 0.0f };
const f32 lbl_1_rodata_8C8[24] = { 0.0f, 1142.0f, 3166.0f, 0.0f, -800.0f, -525.0f, 1065.0f, 717.0f, 112.0f, 825.0f, 150.0f, -975.0f, 0.0f, 1577.0f, 1401.0f, 0.0f, 150.0f, 0.0f, 0.0f, 1577.0f, 1401.0f, 0.0f, 150.0f, 0.0f };
const s16 lbl_1_rodata_9B8[12] = { 8, 8, 7, 8, 8, 7, 7, 9, 8, 9, 8, 8 };
const Vec lbl_1_rodata_9D0[4] = { { 0.0f, 0.0f, 2200.0f }, { 0.0f, 0.0f, 2800.0f }, { 0.0f, 0.0f, 2600.0f }, { 0.0f, 0.0f, 2400.0f } };
const M717STEP lbl_1_rodata_A00[10] = { { 8, -1, 0.0f, -1, 0 }, { 0, 0, 0.0f, -1, 2 }, { 0, 4, 0.0f, -1, 2 }, { 0, 5, 0.0f, -1, 2 }, { 0, 6, 0.0f, -1, 2 }, { 0, 7, 0.0f, -1, 2 }, { 2, -1, 180.0f, -1, 1 }, { 5, -1, 0.0f, -1, 0 }, { 4, -1, 0.0f, -1, -1 }, { 7, -1, 0.0f, -1, -1 } };
const M717STEP lbl_1_rodata_AC8[6] = { { 8, -1, 0.0f, -1, 0 }, { 0, 0, 0.0f, -1, 2 }, { 0, 4, 0.0f, -1, 2 }, { 0, 3, 0.0f, -1, 2 }, { 2, -1, 90.0f, -1, 1 }, { 7, -1, 0.0f, -1, 0 } };
const M717STEP lbl_1_rodata_B40[6] = { { 8, -1, 0.0f, -1, 0 }, { 0, 0, 0.0f, -1, 2 }, { 0, 4, 0.0f, -1, 2 }, { 0, 2, 0.0f, -1, 2 }, { 2, -1, 90.0f, -1, 1 }, { 7, -1, 0.0f, -1, 0 } };
const M717STEP lbl_1_rodata_BB8[6] = { { 8, -1, 0.0f, -1, 0 }, { 0, 0, 0.0f, -1, 2 }, { 0, 4, 0.0f, -1, 2 }, { 0, 1, 0.0f, -1, 2 }, { 2, -1, 90.0f, -1, 1 }, { 7, -1, 0.0f, -1, 0 } };
const M717STEP lbl_1_rodata_C30[9] = { { 8, -1, 0.0f, -1, 0 }, { 0, 4, 0.0f, -1, 2 }, { 0, 5, 0.0f, -1, 2 }, { 0, 6, 0.0f, -1, 2 }, { 0, 7, 0.0f, -1, 2 }, { 2, -1, 180.0f, -1, 1 }, { 5, -1, 0.0f, -1, 0 }, { 4, -1, 0.0f, -1, -1 }, { 7, -1, 0.0f, -1, -1 } };
const M717STEP lbl_1_rodata_CE4[4] = { { 8, -1, 0.0f, -1, 0 }, { 1, 3, 0.0f, -1, 1 }, { 2, -1, 90.0f, -1, 1 }, { 7, -1, 0.0f, -1, 0 } };
const M717STEP lbl_1_rodata_D34[4] = { { 8, -1, 0.0f, -1, 0 }, { 1, 2, 0.0f, -1, 1 }, { 2, -1, 90.0f, -1, 1 }, { 7, -1, 0.0f, -1, 0 } };
const M717STEP lbl_1_rodata_D84[8] = { { 6, -1, 0.0f, -1, 0 }, { 0, 8, 0.0f, -1, 2 }, { 0, 9, 0.0f, -1, 2 }, { 0, 0xA, 0.0f, -1, 2 }, { 0, 0xB, 0.0f, -1, 2 }, { 0, 0xC, 0.0f, -1, 2 }, { 2, -1, 180.0f, -1, 1 }, { 7, -1, 0.0f, -1, 0 } };
const M717STEP lbl_1_rodata_E24[8] = { { 6, -1, 0.0f, -1, 0 }, { 0, 8, 0.0f, -1, 2 }, { 0, 9, 0.0f, -1, 2 }, { 0, 0xA, 0.0f, -1, 2 }, { 0, 0xB, 0.0f, -1, 2 }, { 0, 0xD, 0.0f, -1, 2 }, { 2, -1, 180.0f, -1, 1 }, { 7, -1, 0.0f, -1, 0 } };
const M717STEP lbl_1_rodata_EC4[8] = { { 6, -1, 0.0f, -1, 0 }, { 0, 8, 0.0f, -1, 2 }, { 0, 9, 0.0f, -1, 2 }, { 0, 0xA, 0.0f, -1, 2 }, { 0, 0xB, 0.0f, -1, 2 }, { 0, 0xE, 0.0f, -1, 2 }, { 2, -1, 180.0f, -1, 1 }, { 7, -1, 0.0f, -1, 0 } };
const M717STEP lbl_1_rodata_F64[7] = { { 6, -1, 0.0f, -1, 0 }, { 0, 8, 0.0f, -1, 2 }, { 0, 9, 0.0f, -1, 2 }, { 0, 0xA, 0.0f, -1, 2 }, { 0, 0xB, 0.0f, -1, 2 }, { 0, 0xF, 0.0f, -1, 2 }, { 7, -1, 0.0f, -1, 0 } };
const struct { const M717STEP *steps; s32 count; } lbl_1_rodata_FF0[4] = { { lbl_1_rodata_A00, 10 }, { lbl_1_rodata_AC8, 6 }, { lbl_1_rodata_B40, 6 }, { lbl_1_rodata_BB8, 6 } };
const struct { const M717STEP *steps; s32 count; } lbl_1_rodata_1010[3] = { { lbl_1_rodata_C30, 9 }, { lbl_1_rodata_CE4, 4 }, { lbl_1_rodata_D34, 4 } };
const struct { const M717STEP *steps; s32 count; } lbl_1_rodata_1028[4] = { { lbl_1_rodata_D84, 8 }, { lbl_1_rodata_E24, 8 }, { lbl_1_rodata_EC4, 8 }, { lbl_1_rodata_F64, 7 } };
const f32 lbl_1_rodata_1048[4][4] = { { 75.0f, 95.0f, 100.0f, 100.0f }, { 50.0f, 85.0f, 100.0f, 100.0f }, { 30.0f, 75.0f, 95.0f, 100.0f }, { 0.0f, 40.0f, 85.0f, 100.0f } };
const f32 lbl_1_rodata_1088[4] = { 45.0f, 60.0f, 75.0f, 90.0f };
const f32 lbl_1_rodata_1098[4] = { 180.0f, 260.0f, 80.0f, 150.0f };
const s32 lbl_1_rodata_10A8[4] = { 0, 1, 1, 0 };
const f32 lbl_1_rodata_10FC[1] = { 0.200000003f };
const f32 lbl_1_rodata_1180[4][2] = { { 0.0f, 360.0f }, { 143.333328f, 360.0f }, { 286.666656f, 360.0f }, { 430.0f, 360.0f } };
const u32 lbl_1_rodata_11A0[2] = { 0x000001F8, 0x000001A4 };
const u32 lbl_1_rodata_11D0[4] = { 0x00000020, 0x00000040, 0x00000080, 0x00000100 };
const u32 lbl_1_rodata_11E0[5] = { 0x00000001, 0x00000002, 0x00000004, 0x00000008, 0x00000010 };
const u32 lbl_1_rodata_11F4[5] = { 0x000001FE, 0x000001FD, 0x000001FB, 0x000001F7, 0x000001EF };
const u32 lbl_1_rodata_1208[4] = { 0x0000000A, 0x00000014, 0x0000001E, 0x00000032 };
const f32 lbl_1_rodata_126C[4] = { 5.0f, -275.0f, 0.0f, 10.0f };
const f32 lbl_1_rodata_127C[4] = { 0.5f, 0.75f, 1.0f, 1.25f };
const f32 lbl_1_rodata_128C[4] = { 63.7000008f, 55.9000015f, 48.0999985f, 39.9000015f };
const s16 lbl_1_rodata_12F8[10] = { 23, 24, 25, 26, 27, 28, 29, 30, 31, 0 };
const M717STEP lbl_1_rodata_130C[14] = { { 3, -1, 0.0f, 0x1E, 0 }, { 1, 0, 0.0f, 0, 1 }, { 2, -1, 180.0f, 0, 1 }, { 4, -1, 0.0f, 0, 0 }, { 3, -1, 0.0f, 0xF, 0 }, { 8, -1, 0.0f, 0, 0 }, { 0, 1, 0.0f, 0, 2 }, { 0, 2, 0.0f, 0, 2 }, { 0, 3, 0.0f, 0, 2 }, { 0, 4, 0.0f, 0, 2 }, { 0, 5, 0.0f, 0, 2 }, { 2, -1, 0.0f, 0, 1 }, { 5, -1, 0.0f, 0x1E, -1 }, { 6, -1, 0.0f, 4, -1 } };
typedef struct M717ParColor_s {
    /* 0x00 */ u8 from[4]; /* rgba at time 0 */
    /* 0x04 */ u8 to[4]; /* rgba at the end of the step */
    /* 0x08 */ f32 rate;
} M717PARCOLOR; /* size 0xC */

const M717PARCOLOR lbl_1_rodata_14D8[6] = {
    { { 0xFF, 0x00, 0x00, 0xFF }, { 0xFF, 0x00, 0x00, 0xFF }, 0.02f },
    { { 0x00, 0xFF, 0x00, 0xFF }, { 0x00, 0xFF, 0x00, 0xFF }, 0.02f },
    { { 0x00, 0x00, 0xFF, 0xFF }, { 0x00, 0x00, 0xFF, 0xFF }, 0.02f },
    { { 0xFF, 0x80, 0x80, 0x80 }, { 0xFF, 0x00, 0x00, 0x80 }, 0.01f },
    { { 0x80, 0xFF, 0x80, 0x80 }, { 0x00, 0xFF, 0x00, 0x80 }, 0.01f },
    { { 0x80, 0x80, 0xFF, 0x80 }, { 0x00, 0x00, 0xFF, 0x80 }, 0.01f },
};

/* Bss, declared in reverse so it is emitted in address order. */
f32 lbl_1_bss_F0;
M717CAMWORK lbl_1_bss_40;
f32 lbl_1_bss_38[2];
M717WORK lbl_1_bss_0;

void ObjectSetup(void)
{
    OSReport(lbl_1_data_28);
    memset(&lbl_1_bss_0, 0, sizeof(M717WORK));
    lbl_1_bss_0.man = MgActorObjectSetup();
    fn_1_168();
    lbl_1_bss_0.timer = NULL;
    lbl_1_bss_0.timer = MgTimerCreate(0);
    MgTimerParamSet(lbl_1_bss_0.timer, 0x384, 0, 0);
    MgTimerPosSet(lbl_1_bss_0.timer, 524.0f, 61.0f);
    MgSeqCreate(&lbl_1_data_0);
}

/* Create the game manager object. */
void fn_1_168(void)
{
    M717GAME *game = fn_1_3E24(sizeof(M717GAME));

    if (game) {
        game = fn_1_604(game);
    }
}

void fn_1_1AC(s16 mode, s16 frame)
{
    MgSeqModeNext();
}

void fn_1_1CC(s16 mode, s16 frame) { }
void fn_1_1D0(s16 mode, s16 frame) { }
void fn_1_1D4(s16 mode, s16 frame) { }
void fn_1_1D8(s16 mode, s16 frame) { }
void fn_1_1DC(s16 mode, s16 frame) { }
void fn_1_1E0(s16 mode, s16 frame) { }
void fn_1_1E4(s16 mode, s16 frame) { }

void fn_1_1E8(s16 mode, s16 frame)
{
    M717LIST *list;
    s32 i;

    fn_1_C174(lbl_1_bss_0.targets, 1);
    fn_1_CCA0(lbl_1_bss_0.mic, 1);
    fn_1_10B7C(lbl_1_bss_0.part, 1);
    fn_1_9DA0(lbl_1_bss_0.score, 1);
    fn_1_A778(lbl_1_bss_0.darts, 1);
    fn_1_E934(lbl_1_bss_0.npc, 1);
    for (i = 0; i < 4; i++) {
        fn_1_6E88(lbl_1_bss_0.players[i], 1);
    }
    list = lbl_1_bss_0.list;
    if (list) {
        fn_1_3E84(list);
    }
    fn_1_6E8(lbl_1_bss_0.game, 1);
    fn_1_4408();
    if (lbl_1_bss_0.timer) {
        MgTimerKill(lbl_1_bss_0.timer);
    }
    GMesClose();
    HuAudAllStop();
}


#pragma dont_inline on
M717BASE *fn_1_31C(M717BASE *self, s16 prio, u16 mdlcnt, u16 mtncnt)
{
    s32 i;

    self->vtbl = lbl_1_data_1DC;
    self->prio = prio;
    self->mdlcnt = mdlcnt;
    self->mtncnt = mtncnt;
    self->obj = omAddObjEx(lbl_1_bss_0.man, prio, mdlcnt, mtncnt, -1, fn_1_480);
    self->obj->work[0] = (u32)self;
    for (i = 0; i < mdlcnt; i++) {
        self->obj->mdlId[i] = -1;
    }
    return self;
}
#pragma dont_inline reset

#pragma dont_inline on
M717BASE *fn_1_3D4(M717BASE *self, s16 del)
{
    s32 i;

    if (self) {
        self->vtbl = lbl_1_data_1DC;
        for (i = 0; i < self->mdlcnt; i++) {
            Hu3DModelKill(self->obj->mdlId[i]);
        }
        if (self->obj) {
            omDelObjEx(lbl_1_bss_0.man, self->obj);
        }
        if (del > 0) {
            fn_1_3E84(self);
        }
    }
    return self;
}
#pragma dont_inline reset

/* Object callback shared by all classes: call the virtual update. */
#pragma cplusplus on
extern "C" void fn_1_480(OMOBJ *obj)
{
    M717BASE *self = (M717BASE *)obj->work[0];

    ((M717ObjVirt *)self)->Exec();
}
#pragma cplusplus reset

M717HOOK *fn_1_4C8(M717HOOK *self, s16 layer)
{
    self->vtbl = lbl_1_data_1D0;
    memset(&self->model, 0, 8);
    self->mdl = Hu3DHookFuncCreate(fn_1_5B4);
    self->model = &Hu3DData[self->mdl];
    self->model->hookData = self;
    Hu3DModelLayerSet(self->mdl, layer);
    return self;
}

M717HOOK *fn_1_554(M717HOOK *self, s16 del)
{
    if (self) {
        self->vtbl = lbl_1_data_1D0;
        Hu3DModelKill(self->mdl);
        if (del > 0) {
            fn_1_3E84(self);
        }
    }
    return self;
}

#pragma cplusplus on
extern "C" void fn_1_5B4(HU3DMODEL *model, Mtx *mtx)
{
    M717HOOK *self = (M717HOOK *)model->hookData;

    ((M717HookVirt *)self)->Draw(mtx);
}
#pragma cplusplus reset

M717GAME *fn_1_604(M717GAME *self)
{
    s32 i;

    self->base.vtbl = lbl_1_data_1DC;
    self->base.prio = 0x6C;
    self->base.mdlcnt = 0x24;
    self->base.mtncnt = 8;
    self->base.obj = omAddObjEx(lbl_1_bss_0.man, 0x6C, 0x24, 8, -1, fn_1_480);
    self->base.obj->work[0] = (u32)self;
    for (i = 0; i < 0x24; i++) {
        self->base.obj->mdlId[i] = -1;
    }
    self->base.vtbl = lbl_1_data_1C4;
    memset(&self->anim, 0, 0x5C);
    lbl_1_bss_0.game = self;
    fn_1_850(self);
    return self;
}

M717GAME *fn_1_6E8(M717GAME *self, s16 del)
{
    s32 i;
    s32 j;
    s32 k;

    if (self) {
        self->base.vtbl = lbl_1_data_1C4;
        HuWinKill(self->win);
        for (i = 0; i < 13; i++) {
            if (self->mdlA[i] != -1) {
                Hu3DModelKill(self->mdlA[i]);
                Hu3DModelKill(self->mdlB[i]);
            }
        }
        for (j = 0; j < 1; j++) {
            if (self->anim[j]) {
                HuSprAnimKill(self->anim[j]);
                self->anim[j] = NULL;
            }
        }
        if (self) {
            self->base.vtbl = lbl_1_data_1DC;
            for (k = 0; k < self->base.mdlcnt; k++) {
                Hu3DModelKill(self->base.obj->mdlId[k]);
            }
            if (self->base.obj) {
                omDelObjEx(lbl_1_bss_0.man, self->base.obj);
            }
        }
        if (del > 0) {
            fn_1_3E84(self);
        }
    }
    return self;
}

static s32 M717PlayerCharNo(M717PLAYER *player)
{
    return player->charNo;
}

static s32 M717PlayerNo(M717PLAYER *player)
{
    return player->no;
}

static s32 M717ScoreValue(M717SCORE *score, s32 i)
{
    return score->slot[i].value;
}

static u16 M717TargetsStep(M717TARGETS *targets)
{
    return targets->unk2E;
}

static inline u8 M717DartsFlagGet(void)
{
    M717DARTS *darts = lbl_1_bss_0.darts;

    return darts->flag28;
}

static inline void M717TargetsStepSet(u16 step)
{
    M717TARGETS *targets = lbl_1_bss_0.targets;

    targets->unk2E = step;
}

/* Game setup: cameras, light and shadow, models, then every object class. */
#pragma cplusplus on
extern "C" void fn_1_850(M717GAME *self)
{
    s16 light;
    s16 mdl1;
    s16 npcChar;
    s16 mot;
    Vec lightPos;
    Vec lightUp;
    Vec lightTarget;
    Vec pos;
    f32 winW;
    f32 winH;
    f32 winX;
    f32 winY;
    f32 maxTime;
    s32 i;
    s32 j;
    s32 lvl;
    s16 m;
    M717LIST *list;
    M717TARGETS *targets;
    M717PLAYER *player;
    M717PLAYER *pa;
    M717PLAYER *pb;
    M717NPC *npc;
    M717DARTS *darts;
    M717SCORE *score;
    M717PART *part;
    M717MIC *mic;

    self->bgm = -1;
    fn_1_3F10();
    Hu3DLighInit();
    light = Hu3DGLightCreate(0.0f, 1000.0f, 1000.0f, 0.0f, -0.5f, -1.0f, 0x80, 0x80, 0x80);
    Hu3DGLightInfinitytSet(light);
    lightPos.x = 0.0f;
    lightPos.y = 15000.0f;
    lightPos.z = 1500.0f;
    lightUp.x = 0.0f;
    lightUp.y = 1.0f;
    lightUp.z = 0.0f;
    lightTarget.x = 0.0f;
    lightTarget.y = 0.0f;
    lightTarget.z = 1499.9f;
    Hu3DShadowCreate(8.5f, 5000.0f, 23000.0f);
    Hu3DShadowPosSet(&lightPos, &lightUp, &lightTarget);
    fn_1_1774(self);
    fn_1_1AB8(self);
    fn_1_1BAC(self);
    fn_1_1A44(self);

    list = (M717LIST *)fn_1_3E24(sizeof(M717LIST));
    if (list) {
        list = fn_1_D984(list);
    }
    lbl_1_bss_0.list = list;

    {
    s16 targetMdl[9] = { 0, 0, 0, 0, 0, 0, 0, 0, 0 };

    targetMdl[0] = self->base.obj->mdlId[20];
    targetMdl[1] = self->base.obj->mdlId[12];
    targetMdl[2] = self->base.obj->mdlId[14];
    targetMdl[3] = self->base.obj->mdlId[16];
    targetMdl[4] = self->base.obj->mdlId[18];
    targetMdl[5] = self->base.obj->mdlId[13];
    targetMdl[6] = self->base.obj->mdlId[15];
    targetMdl[7] = self->base.obj->mdlId[17];
    targetMdl[8] = self->base.obj->mdlId[19];
    targets = (M717TARGETS *)fn_1_3E24(sizeof(M717TARGETS));
    if (targets) {
        targets = fn_1_BFAC(targets, targetMdl);
    }
    lbl_1_bss_0.targets = targets;
    }

    for (i = 0; i < 4; i++) {
        player = (M717PLAYER *)fn_1_3E24(sizeof(M717PLAYER));
        if (player) {
            player = fn_1_6DD8(player, i, i);
        }
        lbl_1_bss_0.players[i] = player;
        if (GwPlayerConf[i].iscom != 0) {
            pa = lbl_1_bss_0.players[i];
            pa->isCom = 1;
            lvl = GwPlayerConf[i].dif;
            pb = lbl_1_bss_0.players[i];
            pb->comLevel = lvl;
        }
    }

    npcChar = self->base.obj->mdlId[21];
    {
    s16 npcMdl[7] = { 0, 0, 0, 0, 0, 0, 0 };

    npcMdl[0] = self->base.obj->mtnId[0];
    npcMdl[1] = self->base.obj->mtnId[1];
    npcMdl[2] = self->base.obj->mtnId[2];
    npcMdl[3] = self->base.obj->mtnId[3];
    npcMdl[4] = self->base.obj->mtnId[4];
    npcMdl[5] = self->base.obj->mtnId[5];
    npcMdl[6] = self->base.obj->mtnId[6];
    npc = (M717NPC *)fn_1_3E24(sizeof(M717NPC));
    if (npc) {
        npc = fn_1_E878(npc, npcChar, npcMdl);
    }
    lbl_1_bss_0.npc = npc;
    }

    {
    s16 dartMdl[2] = { 0, 0 };

    dartMdl[0] = self->base.obj->mdlId[10];
    dartMdl[1] = self->base.obj->mdlId[11];
    darts = (M717DARTS *)fn_1_3E24(sizeof(M717DARTS));
    if (darts) {
        darts = fn_1_A5B0(darts, dartMdl);
    }
    lbl_1_bss_0.darts = darts;
    }

    score = (M717SCORE *)fn_1_3E24(sizeof(M717SCORE));
    if (score) {
        score = fn_1_9D3C(score);
    }
    lbl_1_bss_0.score = score;

    part = (M717PART *)fn_1_3E24(sizeof(M717PART));
    if (part) {
        part = fn_1_10B18(part);
    }
    lbl_1_bss_0.part = part;

    mic = (M717MIC *)fn_1_3E24(sizeof(M717MIC));
    if (mic) {
        mic = fn_1_CC3C(mic);
    }
    lbl_1_bss_0.mic = mic;

    winW = 544.0f;
    winH = 94.0f;
    winX = (576.0f - winW) / 2.0f;
    winY = (480.0f - winH) / 2.0f;
    self->win = HuWinExCreateFrame(winX, 346.0f, winW, winH, -1, 1);
    HuWinPriSet(self->win, 0x32);
    HuWinAttrSet(self->win, 0x4000);
    HuWinDispOff(self->win);

    mdl1 = self->base.obj->mdlId[1];
    for (j = 0; j < 13; j++) {
        if (lbl_1_rodata_6C4[j].id == 0x23) {
            m = Hu3DModelCreate(HuDataSelHeapReadNum(0x60002C, 0x10000000, 2));
            mot = Hu3DJointMotion(m, HuDataSelHeapReadNum(0x60002D, 0x10000000, 2));
            Hu3DMotionSet(m, mot);
        } else if (lbl_1_rodata_6C4[j].id != -1) {
            m = Hu3DModelLink(self->base.obj->mdlId[lbl_1_rodata_6C4[j].id]);
        } else {
            self->mdlA[j] = -1;
            continue;
        }
        Hu3DModelLayerSet(m, 0);
        Hu3DModelAttrReset(m, 1);
        Hu3DModelAttrSet(m, 0x40000001);
        Hu3DModelAttrReset(m, 0x40000002);
        maxTime = Hu3DMotionMaxTimeGet(m);
        Hu3DMotionTimeSet(m, maxTime * frandf());
        Hu3DModelObjPosGet(mdl1, lbl_1_data_11C[j], &pos);
        Hu3DModelPosSetV(m, &pos);
        Hu3DModelRotSet(m, 0.0f, lbl_1_rodata_6C4[j].rotY, 0.0f);
        self->mdlA[j] = m;
        m = Hu3DModelLink(self->base.obj->mdlId[34]);
        Hu3DModelLayerSet(m, 3);
        Hu3DModelAttrReset(m, 1);
        PSVECAdd(&pos, &lbl_1_rodata_6C4[j].ofs, &pos);
        Hu3DModelPosSetV(m, &pos);
        Hu3DModelScaleSet(m, 0.8f, 1.0f, 0.8f);
        self->mdlB[j] = m;
    }
    self->ready = 1;
}
#pragma cplusplus reset

/* Game update (vtable slot 2): per mode state machine, then the actors, the collision pass and the camera. */
void fn_1_10F4(M717GAME *self)
{
    M717PLAYER *player;
    s32 frame;

    switch (MgSeqModeGet()) {
        case 0:
        case 1:
        case 4:
        case 8:
        case 9:
            break;
        case 2:
            switch (self->phase) {
                case 0:
                    MgSeqModeChangeOff();
                    self->phase++;
                    break;
                case 1:
                    if (self->done) {
                        self->phase = 0;
                        MgSeqModeNext();
                    }
                    break;
            }
            break;
        case 3:
            if (self->bgm == -1) {
                if (MgSeqFrameNoGet() == 3) {
                    self->bgm = HuAudBGMPlay(0x3C);
                }
            }
            break;
        case 5:
            switch (self->phase) {
                case 0:
                    if (GwPlayerConf[self->micPlayer].iscom != 0) {
                        self->phase = 2;
                        self->camPhase = 0;
                    } else {
                        s16 win = self->win;

                        HuWinDispOn(win);
                        HuWinMesSet(win, 0x2B0000);
                        HuWinInsertMesSet(win, lbl_1_data_150[M717PlayerCharNo(lbl_1_bss_0.players[self->micPlayer])], 0);
                        self->micDone = 0;
                        fn_1_CDF0(lbl_1_bss_0.mic, self->micPlayer, 0);
                        self->phase++;
                    }
                    break;
                case 1:
                    if (self->micDone) {
                        HuWinDispOff(self->win);
                        fn_1_CF64(lbl_1_bss_0.mic);
                        self->camPhase = 0;
                        self->phase++;
                    }
                    break;
                case 2:
                    if (++self->camPhase >= 0x1E) {
                        self->phase++;
                    }
                    break;
                case 3:
                    fn_1_7AD4(lbl_1_bss_0.players[self->micPlayer]);
                    fn_1_C4F8(lbl_1_bss_0.targets);
                    fn_1_CDF0(lbl_1_bss_0.mic, self->micPlayer, 1);
                    if (lbl_1_bss_0.timer) {
                        MgTimerParamSet(lbl_1_bss_0.timer, 0x384, 0, 0);
                        MgTimerModeOnSet(lbl_1_bss_0.timer, 1);
                    }
                    self->phase++;
                    break;
                case 4:
                    if (!M717DartsFlagGet()) {
                        break;
                    }
                    if (lbl_1_bss_0.timer) {
                        if (lbl_1_bss_0.timer->stopF == 0) {
                            lbl_1_bss_0.timer->stopF = 1;
                            lbl_1_bss_0.timer->mode = 1;
                        }
                    }
                    M717TargetsStepSet(1);
                    fn_1_CF64(lbl_1_bss_0.mic);
                    self->camPhase = 0;
                    self->phase++;
                    break;
                case 5:
                    if (++self->camPhase >= 0x3C) {
                        s32 i;

                        self->camPhase = 0;
                        if (++self->micPlayer >= 4) {
                            self->phase = 0xFF;
                            MgSeqModeNext();
                            self->phase = 0xFF;
                        } else {
                            self->phase++;
                        }
                        self->flags = 0;
                        for (i = 0; i < 4; i++) {
                            fn_1_7B18(lbl_1_bss_0.players[i], self->micPlayer);
                        }
                    }
                    break;
                case 6:
                    if (self->flags == 0x1F) {
                        if (M717TargetsStep(lbl_1_bss_0.targets) == 5) {
                            self->phase = 0;
                        }
                    }
                    break;
            }
            break;
        case 6:
            if (self->bgm != -1) {
                if (GMesStatGet(MgSeqTimerGMesIDGet()) & 0x10) {
                    HuAudSStreamFadeOut(self->bgm, 1000);
                    self->bgm = -1;
                }
            }
            frame = MgSeqFrameNoGet();
            {
                if (frame == 0) {
                    s32 score[4];
                    s16 win[4];
                    s32 max;
                    s32 i;
                    s32 j;
                    s32 k;
                    s32 n;

                    for (i = 0; i < 4; i++) {
                        score[i] = M717ScoreValue(lbl_1_bss_0.score, i);
                    }
                    max = score[0];
                    for (j = 1; j < 4; j++) {
                        if (max < score[j]) {
                            max = score[j];
                        }
                    }
                    if (max == 0) {
                        max = 10000000;
                    }
                    for (k = 0; k < 4; k++) {
                        if (max == score[k]) {
                            player = lbl_1_bss_0.players[k];
                            self->winner[k] = 1;
                            win[k] = M717PlayerCharNo(player);
                        } else {
                            self->winner[k] = 0;
                            win[k] = -1;
                        }
                    }
                    for (n = 0; n < 4; n++) {
                        if (win[n] != -1) {
                            s32 no;

                            player = lbl_1_bss_0.players[n];
                            no = M717PlayerNo(player);

                            if (!_CheckFlag(0x10010)) {
                                GwPlayer[no].mgCoinBonus = 10;
                            }
                        }
                    }
                    self->phase = self->camPhase = self->camFrame = self->unk64 = 0;
                    self->done = 0;
                    MgSeqWinSet(win[0], win[1], win[2], win[3]);
                }
            }
            break;
        case 7:
            switch (self->phase) {
                case 0:
                    if (self->done) {
                        self->phase++;
                        MgSeqModeNext();
                    }
                    break;
            }
            break;
    }
    MgActorExec();
    fn_1_DA44(lbl_1_bss_0.list);
    fn_1_1C30(self);
}

#pragma dont_inline on
void fn_1_1774(M717GAME *self)
{
    s32 i;
    s32 j;

    for (i = 0; i < 35; i++) {
        self->base.obj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_rodata_18[i].dataNum, 0x10000000, 2));
        if (lbl_1_rodata_18[i].layer != -1) {
            Hu3DModelLayerSet(self->base.obj->mdlId[i], lbl_1_rodata_18[i].layer);
        }
        if (lbl_1_rodata_18[i].shadowMap) {
            if (!lbl_1_rodata_18[i].shadowObjs) {
                Hu3DModelShadowMapSet(self->base.obj->mdlId[i]);
            } else {
                for (j = 0; lbl_1_rodata_18[i].shadowObjs[j]; j++) {
                    Hu3DModelShadowMapObjSet(self->base.obj->mdlId[i], lbl_1_rodata_18[i].shadowObjs[j]);
                }
            }
        }
        if (lbl_1_rodata_18[i].shadow) {
            Hu3DModelShadowSet(self->base.obj->mdlId[i]);
        }
        if (lbl_1_rodata_18[i].attr) {
            Hu3DModelAttrSet(self->base.obj->mdlId[i], lbl_1_rodata_18[i].attr);
        }
        if (i == 0) {
            omSetTra(self->base.obj, lbl_1_rodata_18[i].pos.x, lbl_1_rodata_18[i].pos.y, lbl_1_rodata_18[i].pos.z);
            omSetRot(self->base.obj, lbl_1_rodata_18[i].rot.x, lbl_1_rodata_18[i].rot.y, lbl_1_rodata_18[i].rot.z);
        } else {
            Hu3DModelPosSetV(self->base.obj->mdlId[i], (Vec *)&lbl_1_rodata_18[i].pos);
            Hu3DModelRotSetV(self->base.obj->mdlId[i], (Vec *)&lbl_1_rodata_18[i].rot);
        }
    }
}
#pragma dont_inline reset

void fn_1_1A44(M717GAME *self)
{
    s32 i;

    for (i = 0; i < 1; i++) {
        self->anim[i] = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_rodata_65C[i], 0x10000000, 2));
    }
}

void fn_1_1AB8(M717GAME *self)
{
    s32 i;

    for (i = 0; i < 8; i++) {
        self->base.obj->mtnId[i] = Hu3DJointMotion(self->base.obj->mdlId[lbl_1_rodata_61C[i].mdl],
            HuDataSelHeapReadNum(lbl_1_rodata_61C[i].dataNum, 0x10000000, 2));
        if (lbl_1_rodata_61C[i].set) {
            Hu3DMotionSet(self->base.obj->mdlId[lbl_1_rodata_61C[i].mdl], self->base.obj->mtnId[i]);
        }
    }
}

void fn_1_1BAC(M717GAME *self)
{
    s16 mdl[1];
    s32 i;

    for (i = 0; i < 1; i++) {
        mdl[i] = self->base.obj->mdlId[lbl_1_rodata_660[i]];
    }
    MgActorColMapInit(mdl, 1, 0x28);
}

#pragma cplusplus on
extern "C" void fn_1_1C30(M717GAME *self)
{
    if (!self->ready) {
        return;
    }
    switch (MgSeqModeGet()) {
        case 2:
            switch (self->camPhase) {
                case 0:
                    if (self->flags & 0x10) {
                        self->camPhase++;
                    }
                    break;
                case 1:
                    if (++self->camFrame >= 0x3C) {
                        self->camFrame = 0;
                        self->camPhase++;
                    }
                    break;
                case 2: {
                    const Vec *tbl = lbl_1_rodata_664;
                    s32 frame = self->camFrame + 1;
                    Vec eye;
                    Vec target;
                    Vec up;

                    *(M717VecObj *)&eye = fn_1_2898(tbl[0], tbl[2], frame, 0x3C);
                    *(M717VecObj *)&target = fn_1_2898(tbl[1], tbl[3], frame, 0x3C);
                    fn_1_63CC(*&eye, *&target, 0);
                    eye.x = 0.0f;
                    eye.y = fn_1_22DC(15000.0f, 20000.0f, frame, 0x3C);
                    eye.z = fn_1_22DC(1500.0f, 0.0f, frame, 0x3C);
                    up.x = 0.0f;
                    up.y = 1.0f;
                    up.z = 0.0f;
                    target.x = 0.0f;
                    target.y = 0.0f;
                    target.z = eye.z - 0.1f;
                    Hu3DShadowPosSet(&eye, &up, &target);
                    if (frame >= 0x3C) {
                        self->camFrame = 0;
                        self->camPhase++;
                    } else {
                        self->camFrame = frame;
                    }
                    break;
                }
                case 3:
                    if (self->flags == 0x1F) {
                        self->camPhase++;
                    }
                    break;
                case 4:
                    if (++self->camFrame >= 0x3C) {
                        self->done = 1;
                        self->camFrame = 0;
                        self->camPhase++;
                    }
                    break;
            }
            break;
        case 7:
            switch (self->camPhase) {
                case 0: {
                    const Vec *tbl = &lbl_1_rodata_664[4];
                    s32 frame = self->camFrame + 1;
                    Vec eye;
                    Vec target;
                    Vec up;

                    *(M717VecObj *)&eye = fn_1_2898(tbl[0], tbl[2], frame, 0x3C);
                    *(M717VecObj *)&target = fn_1_2898(tbl[1], tbl[3], frame, 0x3C);
                    fn_1_63CC(*&eye, *&target, 0);
                    eye.x = 0.0f;
                    eye.y = fn_1_22DC(20000.0f, 10000.0f, frame, 0x3C);
                    eye.z = fn_1_22DC(0.0f, 500.0f, frame, 0x3C);
                    up.x = 0.0f;
                    up.y = 1.0f;
                    up.z = 0.0f;
                    target.x = 0.0f;
                    target.y = 0.0f;
                    target.z = eye.z - 0.1f;
                    Hu3DShadowPosSet(&eye, &up, &target);
                    if (frame >= 0x3C) {
                        self->camFrame = 0;
                        self->camPhase++;
                    } else {
                        self->camFrame = frame;
                    }
                    break;
                }
                case 1:
                    if (++self->camFrame >= 0x1E) {
                        self->done = 1;
                        self->camFrame = 0;
                        self->camPhase++;
                    }
                    break;
            }
            break;
    }
}
#pragma cplusplus reset


void fn_1_3F10(void)
{
    s32 i;
    s32 j;
    s32 k;
    s32 l;
    s32 mask;

    memset(&lbl_1_bss_40, 0, sizeof(M717CAMWORK) - sizeof(lbl_1_bss_40.padAC));
    for (i = 0; i < 16; i++) {
        lbl_1_bss_40.mot[i] = -1;
    }
    lbl_1_bss_40.motCnt = 0;
    for (j = 0; j < 1; j++) {
        fn_1_4270(j);
    }
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 20.0f, 100.0f, 40000.0f, 1.3333334f);
    for (k = 0, mask = 1; k < 1; k++, mask <<= 1) {
        Hu3DCameraViewportSet(mask, lbl_1_rodata_888[k * 4], lbl_1_rodata_888[k * 4 + 1], lbl_1_rodata_888[k * 4 + 2],
            lbl_1_rodata_888[k * 4 + 3], 0.0f, 1.0f);
        Hu3DCameraScissorSet(mask, (u32)lbl_1_rodata_888[k * 4], (u32)lbl_1_rodata_888[k * 4 + 1],
            (u32)lbl_1_rodata_888[k * 4 + 2], (u32)lbl_1_rodata_888[k * 4 + 3]);
    }
    omAddObjEx(lbl_1_bss_0.man, 0x7FDA, 0, 0, -1, (OMOBJFUNC)fn_1_6540);
    for (l = 0; l < 1; l++) {
        Vec eye;
        Vec target;

        eye.x = lbl_1_rodata_8C8[l * 6];
        eye.y = lbl_1_rodata_8C8[l * 6 + 1];
        eye.z = lbl_1_rodata_8C8[l * 6 + 2];
        target.x = lbl_1_rodata_8C8[l * 6 + 3];
        target.y = lbl_1_rodata_8C8[l * 6 + 4];
        target.z = lbl_1_rodata_8C8[l * 6 + 5];
        fn_1_63CC(eye, target, l);
    }
}


/* Walk towards target by up to speed per frame and turn to face it; returns 1 when closer than stopDist. */
s32 fn_1_74DC(M717PLAYER *self, Vec *target, f32 speed, f32 stopDist)
{
    Vec diff;
    Vec pos;
    Vec dir;
    f32 rot;
    f32 absd;
    f32 step;
    f32 ang;
    f32 limit;
    f32 deg;
    f32 mag;
    f32 z;
    f32 rad;

    limit = 0.001 + stopDist * stopDist;
    pos.x = self->pos.x;
    pos.y = self->pos.y;
    pos.z = self->pos.z;
    PSVECSubtract(target, &pos, &diff);
    mag = PSVECMag(&diff);
    if (mag < limit) {
        return 1;
    }
    PSVECNormalize(&diff, &dir);
    diff.y = 0.0f;
    fn_1_2D88(&diff, &diff);
    if (diff.z > 1.0f) {
        diff.z = 1.0f;
    } else if (diff.z < -1.0f) {
        diff.z = -1.0f;
    }
    z = diff.z;
    rad = acosf(z);
    ang = rad;
    if (diff.x < 0.0f) {
        ang = -ang;
    }
    deg = 180.0f * ang / 3.141592653589793;
    step = speed * (mag / speed);
    if (step > speed) {
        step = speed;
    }
    pos.x += dir.x * step;
    pos.y += dir.y * step;
    pos.z += dir.z * step;
    Hu3DModelPosSetV(self->mdl, &pos);
    rot = deg - self->rotY;
    absd = fabsf(rot);
    if (absd > 180.0f) {
        absd = 360.0f - absd;
        if (rot > 0.0f) {
            absd *= -1.0f;
        }
        rot = absd;
    }
    rot *= 0.2f;
    self->rotY += rot;
    fn_1_2F38(&self->rotY);
    Hu3DModelRotSet(self->mdl, 0.0f, self->rotY, 0.0f);
    self->pos.x = pos.x;
    self->pos.y = pos.y;
    self->pos.z = pos.z;
    return 0;
}

/* Walk towards a point (speed per frame, turning with fn_1_EE6C); returns 1 on arrival. */
s32 fn_1_EBD8(M717NPC *self, Vec *target, f32 speed, f32 stopDist)
{
    Vec diff;
    Vec pos;
    Vec dir;
    f32 step;
    f32 ang;
    f32 mag;
    f32 deg;
    f32 limit;
    f32 rad;
    f32 z;

    limit = 0.001 + stopDist * stopDist;
    pos.x = self->pos.x;
    pos.y = self->pos.y;
    pos.z = self->pos.z;
    PSVECSubtract(target, &pos, &diff);
    mag = PSVECMag(&diff);
    if (mag < limit) {
        return 1;
    }
    PSVECNormalize(&diff, &dir);
    diff.y = 0.0f;
    fn_1_2D88(&diff, &diff);
    if (diff.z > 1.0f) {
        diff.z = 1.0f;
    } else if (diff.z < -1.0f) {
        diff.z = -1.0f;
    }
    z = diff.z;
    rad = acosf(z);
    ang = rad;
    if (diff.x < 0.0f) {
        ang = -ang;
    }
    deg = 180.0f * ang / 3.141592653589793;
    step = speed * (mag / speed);
    if (step > speed) {
        step = speed;
    }
    pos.x += dir.x * step;
    pos.y += dir.y * step;
    pos.z += dir.z * step;
    Hu3DModelPosSetV(self->mdl, &pos);
    fn_1_EE6C(self, deg, 0.2f);
    self->pos.x = pos.x;
    self->pos.y = pos.y;
    self->pos.z = pos.z;
    return 0;
}

/* Turn towards targetRot: closes `step` of the shortest angle per call. */
void fn_1_EE6C(M717NPC *self, f32 targetRot, f32 step)
{
    f32 rot = targetRot - self->rotY;
    f32 absd = fabsf(rot);

    if (absd > 180.0f) {
        absd = 360.0f - absd;
        if (rot > 0.0f) {
            absd *= -1.0f;
        }
        rot = absd;
    }
    rot *= step;
    self->rotY += rot;
    fn_1_2F38(&self->rotY);
    Hu3DModelRotSet(self->mdl, 0.0f, self->rotY, 0.0f);
}

/* Npc script step 0: walk to the npc waypoint data_708[idx] at speed 10 (same code as 1). */
s32 fn_1_F3D0(M717NPC *self, M717STEP *step)
{
    Vec *target = &lbl_1_data_708[step->idx];
    Vec dir;
    Vec pos;
    Vec diff;
    f32 limit = 1.001f;
    f32 mag;
    f32 z;
    f32 rad;
    f32 ang;
    f32 deg;
    f32 move;
    s32 done;

    pos.x = self->pos.x;
    pos.y = self->pos.y;
    pos.z = self->pos.z;
    PSVECSubtract(target, &pos, &diff);
    mag = PSVECMag(&diff);
    if (mag < limit) {
        done = 1;
    } else {
        PSVECNormalize(&diff, &dir);
        diff.y = 0.0f;
        fn_1_2D88(&diff, &diff);
        if (diff.z > 1.0f) {
            diff.z = 1.0f;
        } else if (diff.z < -1.0f) {
            diff.z = -1.0f;
        }
        z = diff.z;
        rad = acosf(z);
        ang = rad;
        if (diff.x < 0.0f) {
            ang = -ang;
        }
        deg = 180.0f * ang / 3.141592653589793;
        move = 10.0f * (mag / 10.0f);
        if (move > 10.0f) {
            move = 10.0f;
        }
        pos.x += dir.x * move;
        pos.y += dir.y * move;
        pos.z += dir.z * move;
        Hu3DModelPosSetV(self->mdl, &pos);
        fn_1_EE6C(self, deg, 0.2f);
        self->pos.x = pos.x;
        self->pos.y = pos.y;
        self->pos.z = pos.z;
        done = 0;
    }
    return done;
}

/* Npc script step 1: the same at speed 3. */
s32 fn_1_F788(M717NPC *self, M717STEP *step)
{
    Vec *target = &lbl_1_data_708[step->idx];
    Vec dir;
    Vec pos;
    Vec diff;
    f32 limit = 1.001f;
    f32 mag;
    f32 z;
    f32 rad;
    f32 ang;
    f32 deg;
    f32 move;
    s32 done;

    pos.x = self->pos.x;
    pos.y = self->pos.y;
    pos.z = self->pos.z;
    PSVECSubtract(target, &pos, &diff);
    mag = PSVECMag(&diff);
    if (mag < limit) {
        done = 1;
    } else {
        PSVECNormalize(&diff, &dir);
        diff.y = 0.0f;
        fn_1_2D88(&diff, &diff);
        if (diff.z > 1.0f) {
            diff.z = 1.0f;
        } else if (diff.z < -1.0f) {
            diff.z = -1.0f;
        }
        z = diff.z;
        rad = acosf(z);
        ang = rad;
        if (diff.x < 0.0f) {
            ang = -ang;
        }
        deg = 180.0f * ang / 3.141592653589793;
        move = 3.0f * (mag / 3.0f);
        if (move > 3.0f) {
            move = 3.0f;
        }
        pos.x += dir.x * move;
        pos.y += dir.y * move;
        pos.z += dir.z * move;
        Hu3DModelPosSetV(self->mdl, &pos);
        fn_1_EE6C(self, deg, 0.2f);
        self->pos.x = pos.x;
        self->pos.y = pos.y;
        self->pos.z = pos.z;
        done = 0;
    }
    return done;
}

/* Push body `obj` out of wall segment `seg`: find the closest point of the wall, and if the body overlaps it,
 * move the body to the side of the wall that faces the course center and record the push direction. */

void fn_1_7B18(M717PLAYER *self, s32 round)
{
    s32 diff = round - self->no;
    u16 bit;
    M717GAME *game;

    if (diff == 1) {
        self->count = self->no;
        fn_1_7C78(self);
        M717_SETSTATE(self, lbl_1_data_3F0);
    } else if (diff <= 0) {
        self->count = (s32)fabs((f64)diff);
        fn_1_7C78(self);
        M717_SETSTATE(self, lbl_1_data_3FC);
    } else {
        bit = 1 << self->no;
        game = lbl_1_bss_0.game;
        game->flags |= bit;
    }
}


/* Particle update hook (layer 0): fade and tint every live particle. */
#pragma optimization_level 0
void fn_1_10F98(HU3DMODEL *model, HU3D_PARTICLE *p, Mtx mtx)
{
    HU3D_PARTICLE_DATA *d;
    s16 c;
    HU3D_PARTICLE_DATA *data;
    HU3D_PARTICLE_DATA *end = p->data + p->maxCnt;

    if (p->count == 0) {
        for (data = p->data; data != end; data++) {
            data->scale = 0.0f;
        }
    }
    for (d = p->data; d != end; d++) {
        if (d->scale <= 0.0f) {
            continue;
        }
        d->vel.x *= 0.95f;
        d->vel.y *= 0.95f;
        d->vel.z *= 0.95f;
        PSVECAdd(&d->vel, &d->pos, &d->pos);
        c = d->color.r + lbl_1_rodata_14D8[d->time].rate * (lbl_1_rodata_14D8[d->time].to[0] - lbl_1_rodata_14D8[d->time].from[0]);
        if (c < 0) {
            c = 0;
        } else if (c > 255) {
            c = 255;
        }
        d->color.r = c;
        c = d->color.g + lbl_1_rodata_14D8[d->time].rate * (lbl_1_rodata_14D8[d->time].to[1] - lbl_1_rodata_14D8[d->time].from[1]);
        if (c < 0) {
            c = 0;
        } else if (c > 255) {
            c = 255;
        }
        d->color.g = c;
        c = d->color.b + lbl_1_rodata_14D8[d->time].rate * (lbl_1_rodata_14D8[d->time].to[2] - lbl_1_rodata_14D8[d->time].from[2]);
        if (c < 0) {
            c = 0;
        } else if (c > 255) {
            c = 255;
        }
        d->color.b = c;
        c = fn_1_2260(255.0f, 0.0f, ++d->parManId, 60);
        if (c < 1) {
            d->scale = 0.0f;
        }
        d->color.a = c;
        if (d->scale) {
            d->scale = d->scaleBase;
            d->scaleBase += 0.01f;
            if (d->scaleBase <= 0.01f) {
                d->scale = 0.0f;
            }
        }
    }
    DCStoreRangeNoSync(p->data, p->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}
#pragma optimization_level reset

/* Particle update hook (layer 0): fade and tint every live particle. */
#pragma optimization_level 0
void fn_1_113E0(HU3DMODEL *model, HU3D_PARTICLE *p, Mtx mtx)
{
    HU3D_PARTICLE_DATA *d;
    s16 c;
    HU3D_PARTICLE_DATA *data;
    HU3D_PARTICLE_DATA *end = p->data + p->maxCnt;

    if (p->count == 0) {
        for (data = p->data; data != end; data++) {
            data->scale = 0.0f;
        }
    }
    for (d = p->data; d != end; d++) {
        if (d->scale <= 0.0f) {
            continue;
        }
        d->vel.x *= 0.95f;
        d->vel.y *= 0.95f;
        d->vel.z *= 0.95f;
        PSVECAdd(&d->vel, &d->pos, &d->pos);
        c = d->color.r + lbl_1_rodata_14D8[d->time].rate * (lbl_1_rodata_14D8[d->time].from[0] - lbl_1_rodata_14D8[d->time].to[0]);
        if (c < 0) {
            c = 0;
        } else if (c > 255) {
            c = 255;
        }
        d->color.r = c;
        c = d->color.g + lbl_1_rodata_14D8[d->time].rate * (lbl_1_rodata_14D8[d->time].from[1] - lbl_1_rodata_14D8[d->time].to[1]);
        if (c < 0) {
            c = 0;
        } else if (c > 255) {
            c = 255;
        }
        d->color.g = c;
        c = d->color.b + lbl_1_rodata_14D8[d->time].rate * (lbl_1_rodata_14D8[d->time].from[2] - lbl_1_rodata_14D8[d->time].to[2]);
        if (c < 0) {
            c = 0;
        } else if (c > 255) {
            c = 255;
        }
        d->color.b = c;
        c = fn_1_2260(255.0f, 0.0f, ++d->parManId, 60);
        if (c < 1) {
            d->scale = 0.0f;
        }
        d->color.a = c;
        if (d->scale) {
            d->scale = d->scaleBase;
            d->scaleBase += 0.01f;
            if (d->scaleBase <= 0.01f) {
                d->scale = 0.0f;
            }
        }
    }
    DCStoreRangeNoSync(p->data, p->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}
#pragma optimization_level reset

/* Defined ahead of the lerp helpers so that fn_1_22DC stays a call in A0FC (source order is not address order). */
/* Show the score boxes of all 4 players. */
void fn_1_A07C(M717SCORE *self)
{
    s32 i;
    s16 box;
    MGSCORE *score;

    for (i = 0; i < 4; i++) {
        box = self->slot[i].box;
        score = self->slot[i].score;
        MgScoreBoxDispSet(box, 1);
        MgScoreDispOn(score);
    }
}

/* Per frame: write the player values and slide the boxes (timer minus 8 frames per player) from y 504 to 420. */
void fn_1_A0FC(M717SCORE *self)
{
    s32 i;
    s16 box;
    MGSCORE *score;
    s32 cur;
    f32 y;

    for (i = 0; i < 4; i++) {
        box = self->slot[i].box;
        score = self->slot[i].score;
        MgScoreValueIntSet(score, self->slot[i].value);
        cur = self->timer - i * 8;
        if (cur > 60) {
            cur = 60;
        }
        if (cur != self->slot[i].shown) {
            y = fn_1_22DC((f32)(s32)lbl_1_rodata_11A0[0], (f32)(s32)lbl_1_rodata_11A0[1], cur, 60);
            MgScoreBoxPosSet(box, 52.0f + (21.0f + lbl_1_rodata_1180[i][0]), y);
            MgScorePosSet(score, 48.0f + (21.0f + lbl_1_rodata_1180[i][0]), y);
            self->slot[i].shown = cur;
        }
    }
}

/* Score state (data_4D8): in MAIN show the boxes and start sliding them in (state data_4E4). */
void fn_1_A2EC(M717SCORE *self)
{
    s32 i;
    MGSCORE *score;
    s16 box;

    switch (MgSeqModeGet()) {
        case 5:
            for (i = 0; i < 4; i++) {
                box = self->slot[i].box;
                score = self->slot[i].score;
                MgScoreBoxDispSet(box, 1);
                MgScoreDispOn(score);
            }
            self->unk8C = 0;
            self->timer = 0x5C;
            M717_SETSTATE(self, lbl_1_data_4E4);
            break;
    }
}

/* Score state (data_4E4): slide the boxes in (unk8C == 0) or out, then update them like A0FC. */
void fn_1_A3C4(M717SCORE *self)
{
    if (self->unk8C) {
        if (self->timer > 0) {
            self->timer--;
        }
    } else if (self->timer < 0x5C) {
        self->timer++;
    }
    fn_1_A0FC(self);
}

/* Linear interpolation by cur/max. */
f32 fn_1_21FC(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * cur / max;
}

/* Ease-in interpolation. */
f32 fn_1_2260(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * ((cur + 1) * cur >> 1) / ((max + 1) * max >> 1);
}

/* Ease-out interpolation. */
f32 fn_1_22DC(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * (cur * (max * 2 - cur + 1) >> 1) / ((max + 1) * max >> 1);
}

/* Quadratic bezier through p0, p1, p2 at t. */
f32 fn_1_2360(f32 p0, f32 p1, f32 p2, f32 t)
{
    return p2 * (t * t) + (p0 * ((1.0f - t) * (1.0f - t)) + p1 * (2.0f * (1.0f - t) * t));
}

/* Integrate one step of a falling velocity: returns the new position. */
f32 fn_1_23C4(f32 pos, f32 *vel)
{
    f32 old = *vel;

    *vel = *vel - lbl_1_bss_38[0];
    old = 0.5f * (old + *vel);
    return pos + old;
}

void fn_1_2418(Vec *out, Vec *a, Vec *b, s32 cur, s32 max)
{
    Vec v;

    v.x = fn_1_21FC(a->x, b->x, cur, max);
    v.y = fn_1_21FC(a->y, b->y, cur, max);
    v.z = fn_1_21FC(a->z, b->z, cur, max);
    *out = v;
}

void fn_1_2634(Vec *out, Vec *a, Vec *b, s32 cur, s32 max)
{
    Vec v;

    v.x = fn_1_2260(a->x, b->x, cur, max);
    v.y = fn_1_2260(a->y, b->y, cur, max);
    v.z = fn_1_2260(a->z, b->z, cur, max);
    *out = v;
}

#pragma cplusplus on
extern "C" M717VecObj fn_1_2898(Vec a, Vec b, s32 cur, s32 max)
{
    M717VecObj v;

    v.x = fn_1_22DC(a.x, b.x, cur, max);
    v.y = fn_1_22DC(a.y, b.y, cur, max);
    v.z = fn_1_22DC(a.z, b.z, cur, max);
    return v;
}
#pragma cplusplus reset

void fn_1_2B14(Vec *out, Vec *p0, Vec *p1, Vec *p2, f32 t)
{
    Vec v;

    v.x = fn_1_2360(p0->x, p1->x, p2->x, t);
    v.y = fn_1_2360(p0->y, p1->y, p2->y, t);
    v.z = fn_1_2360(p0->z, p1->z, p2->z, t);
    *out = v;
}

void fn_1_2D88(Vec *in, Vec *out)
{
    f32 mag = sqrtf(in->x * in->x + in->z * in->z);

    if (mag == 0.0f) {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
    } else {
        f32 inv = 1.0f / mag;

        out->x = in->x * inv;
        out->y = 0.0f;
        out->z = in->z * inv;
    }
}

/* Wrap an angle into [0, 360). */
#pragma dont_inline on
void fn_1_2F38(f32 *angle)
{
    do {
        if (*angle < 0.0f) {
            *angle += 360.0f;
        } else if (*angle >= 360.0f) {
            *angle -= 360.0f;
        }
    } while (*angle < 0.0f || *angle >= 360.0f);
}
#pragma dont_inline reset

/* Wrap each component of a rotation vector into [0, 360). */
void fn_1_2FD8(Vec *rot)
{
    do {
        if (rot->x < 0.0f) {
            rot->x += 360.0f;
        } else if (rot->x >= 360.0f) {
            rot->x -= 360.0f;
        }
    } while (rot->x < 0.0f || rot->x >= 360.0f);
    do {
        if (rot->y < 0.0f) {
            rot->y += 360.0f;
        } else if (rot->y >= 360.0f) {
            rot->y -= 360.0f;
        }
    } while (rot->y < 0.0f || rot->y >= 360.0f);
    do {
        if (rot->z < 0.0f) {
            rot->z += 360.0f;
        } else if (rot->z >= 360.0f) {
            rot->z -= 360.0f;
        }
    } while (rot->z < 0.0f || rot->z >= 360.0f);
}

static inline f32 M717VecLen2D(f32 x, f32 y)
{
    return sqrtf(x * x + y * y);
}

/* Clamp the length of the 2D vector (x, y) to max. */
f32 fn_1_31B0(f32 x, f32 y)
{
    return sqrtf(x * x + y * y);
}

void fn_1_32E4(f32 *x, f32 *y, f32 max)
{
    f32 vx;
    f32 vy;
    f32 mag;

    vy = *y;
    vx = *x;
    mag = M717VecLen2D(vx, vy);
    if (mag > max) {
        *x = max * (*x / mag);
        *y = max * (*y / mag);
    }
}

/* Same with s32 components. */
void fn_1_348C(s32 *x, s32 *y, f32 max)
{
    f32 vx;
    f32 vy;
    f32 mag;

    vy = *y;
    vx = *x;
    mag = M717VecLen2D(vx, vy);
    if (mag > max) {
        *x = max * (*x / mag);
        *y = max * (*y / mag);
    }
}

/* Scale the 2D vector (x, y) to a length of scale * (min(len, max) / max). */
void fn_1_36DC(f32 *x, f32 *y, f32 max, f32 scale)
{
    f32 vx;
    f32 vy;
    f32 clamped;
    f32 len;

    vy = *y;
    vx = *x;
    clamped = len = M717VecLen2D(vx, vy);
    if (clamped != 0.0f) {
        if (clamped > max) {
            clamped = max;
        }
        scale = scale * (clamped / max);
        *x = scale * (*x / len);
        *y = scale * (*y / len);
    }
}

/* Turn pos (relative to the camera, XZ) into the camera's view space. */
void fn_1_38B8(Vec *pos, s32 cam)
{
    Vec n = { 0.0f, 0.0f, 0.0f };
    Vec camPos;
    Vec camUp;
    Vec camTarget;
    Vec dir;
    Vec v;
    Mtx mtx;
    f32 mag;

    n.x = pos->x;
    n.z = pos->z;
    Hu3DCameraPosGet(cam, &camPos, &camUp, &camTarget);
    camTarget.y = camPos.y;
    PSVECSubtract(&camTarget, &camPos, &dir);
    fn_1_2D88(&dir, &v);
    mag = PSVECMag(&dir);
    camTarget.x = camPos.x - mag * v.x;
    C_MTXLookAt(mtx, &camPos, &camUp, &camTarget);
    PSMTXMultVecSR(mtx, &n, &n);
    pos->x = n.x;
    pos->y = n.y;
    pos->z = n.z;
}


#pragma dont_inline on
void *fn_1_3E24(u32 size)
{
    return HuMemDirectMallocNum(0, size, 0x10000000);
}

void *fn_1_3E54(u32 size)
{
    return HuMemDirectMallocNum(0, size, 0x10000000);
}

void fn_1_3E84(void *ptr)
{
    HuMemDirectFree(ptr);
}

void fn_1_3EAC(void *ptr)
{
    HuMemDirectFree(ptr);
}
#pragma dont_inline reset

void fn_1_3ED4(void)
{
    lbl_1_bss_38[0] = (1.0f / 60.0f) * ((1.0f / 60.0f) * lbl_1_data_1E8[0]);
}

void fn_1_4270(s32 cam)
{
    M717CAM *c = M717_CAM(cam);
    s32 i;

    for (i = 0; i < 16; i++) {
        c->mdl[i] = -1;
    }
    c->cur = -1;
    c->mode = 0;
    c->amp = 0.0f;
    c->pos.x = c->pos.y = c->pos.z = 0.0f;
    c->target.x = c->target.y = c->target.z = 0.0f;
    c->angle = 0.0f;
    c->stopAtZero = 0;
    CRotM[cam].x = -20.0f;
    CRotM[cam].y = 0.0f;
    CRotM[cam].z = 0.0f;
    CenterM[cam].x = 0.0f;
    CenterM[cam].y = 150.0f;
    CenterM[cam].z = 0.0f;
    CZoomM[cam] = 8000.0f;
}

void fn_1_4408(void)
{
    s32 i;
    s32 j;

    for (i = 0; i < 1; i++) {
        fn_1_44B0(i);
    }
    for (j = 0; j < lbl_1_bss_40.motCnt; j++) {
        Hu3DMotionKill(lbl_1_bss_40.mot[j]);
        lbl_1_bss_40.mot[j] = -1;
    }
    lbl_1_bss_40.motCnt = 0;
}

void fn_1_44B0(s32 cam)
{
    M717CAM *c = M717_CAM(cam);
    s32 i;

    for (i = 0; i < lbl_1_bss_40.motCnt; i++) {
        Hu3DModelKill(c->mdl[i]);
        c->mdl[i] = -1;
    }
}

/* Load a camera motion from data number `dataNum` and create its model. */
void fn_1_4530(s32 dataNum)
{
    M717CAM *c;
    s32 i;

    if (lbl_1_bss_40.motCnt < 16) {
        lbl_1_bss_40.mot[lbl_1_bss_40.motCnt] = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
        for (i = 0; i < 1; i++) {
            c = M717_CAM(i);
            c->mdl[lbl_1_bss_40.motCnt] = Hu3DModelCameraCreate(lbl_1_bss_40.mot[lbl_1_bss_40.motCnt], 1 << i);
            Hu3DCameraMotionOff(c->mdl[lbl_1_bss_40.motCnt]);
        }
        lbl_1_bss_40.motCnt++;
    }
}

/* Start camera motion `idx` on camera `cam`, stopping the current one. */
void fn_1_4640(s16 idx, s32 cam)
{
    M717CAM *c = M717_CAM(cam);

    if (c->mdl[idx] != -1) {
        if (c->cur != -1) {
            Hu3DCameraMotionOff(c->mdl[c->cur]);
        }
        Hu3DCameraMotionStart(c->mdl[idx], 1 << cam);
        c->cur = idx;
        c->playing = 1;
    }
}

void fn_1_46E8(s16 idx, s32 cam)
{
    M717CAM *c = M717_CAM(cam);

    if (c->mdl[idx] != -1) {
        if (c->cur != -1) {
            Hu3DCameraMotionOff(c->mdl[c->cur]);
        }
        Hu3DCameraMotionOn(c->mdl[idx], 1 << cam);
        c->cur = idx;
        c->playing = 1;
    }
}

/* Stop the playing camera motion of a camera. */
void fn_1_4790(s32 cam)
{
    M717CAM *c = M717_CAM(cam);

    if (c->cur != -1) {
        Hu3DCameraMotionOff(c->mdl[c->cur]);
        c->cur = -1;
        c->playing = 1;
    }
}

/* TRUE once a started camera motion has ended. */
s32 fn_1_47FC(s32 cam)
{
    s32 ret = 0;
    u8 ended;
    M717CAM *c = M717_CAM(cam);

    if (c->playing == 0) {
        return ret;
    }
    if (c->playing == 1) {
        ret = 1;
    }
    if (Hu3DMotionEndCheck(c->mdl[c->cur]) == 1) {
        ended = 0;
    } else {
        ended = 1;
    }
    c->playing = ended;
    return ret;
}

/* Start a camera shake of `frames` frames with amplitude `amp`. */
void fn_1_48A0(s32 frames, f32 amp, s32 cam)
{
    Vec pos;
    Vec target;
    Vec up;
    M717CAM *c = M717_CAM(cam);

    if (c->cur == -1) {
        if (c->mode != 1) {
            Hu3DCameraPosGet(1 << cam, &pos, &up, &target);
            c->savedPos.x = pos.x;
            c->savedPos.y = pos.y;
            c->savedPos.z = pos.z;
            c->savedTarget.x = target.x;
            c->savedTarget.y = target.y;
            c->savedTarget.z = target.z;
            c->t = 0.0f;
        }
        c->mode = 1;
        c->frames = frames;
        c->amp = amp;
        c->step = 1.0f / frames;
    }
}

/* Per-frame camera shake update. */
#pragma cplusplus on
extern "C" void fn_1_49B0(s32 cam)
{
    Vec pos;
    Vec target;
    Vec up;
    Vec shake;
    Vec dPos;
    Vec dTarget;
    M717CAM *c = M717_CAM(cam);
    s32 bit = 1 << cam;

    Hu3DCameraPosGet(bit, &pos, &up, &target);
    if (--c->frames < 0) {
        c->mode = 0;
        *(M717VecObj *)&up = fn_1_5E38(c->savedPos, c->savedTarget);
        Hu3DCameraPosSetV(bit, &c->savedPos, &up, &c->savedTarget);
        return;
    }
    c->t += c->step;
    if (c->t > 1.0f) {
        c->t = 1.0f;
    }
    shake.x = -c->amp + (c->amp - -c->amp) * frandf();
    shake.y = -c->amp + (c->amp - -c->amp) * frandf();
    shake.z = 0.0f;
    PSVECScale(&shake, &shake, c->t);
    PSVECAdd(&c->savedPos, &shake, &c->pos);
    PSVECAdd(&c->savedTarget, &shake, &c->target);
    PSVECSubtract(&c->pos, &pos, &dPos);
    PSVECSubtract(&c->target, &target, &dTarget);
    PSVECScale(&dPos, &dPos, 0.5f);
    PSVECScale(&dTarget, &dTarget, 0.5f);
    PSVECAdd(&dPos, &pos, &pos);
    PSVECAdd(&dTarget, &target, &target);
    *(M717VecObj *)&up = fn_1_5E38(pos, target);
    Hu3DCameraPosSetV(bit, &pos, &up, &target);
}
#pragma cplusplus reset

/* Hold the camera at its current position (wobble mode 2). */
void fn_1_4C50(s32 cam)
{
    Vec pos;
    Vec target;
    Vec up;
    M717CAM *c = M717_CAM(cam);

    if (c->cur == -1) {
        if (c->mode != 2) {
            Hu3DCameraPosGet(1 << cam, &pos, &up, &target);
            c->savedPos.x = pos.x;
            c->savedPos.y = pos.y;
            c->savedPos.z = pos.z;
            c->savedTarget.x = target.x;
            c->savedTarget.y = target.y;
            c->savedTarget.z = target.z;
        }
        c->mode = 2;
    }
}

/* Wobble the camera around the saved position (mode 2 update). */
#pragma cplusplus on
extern "C" void fn_1_4CFC(s32 cam)
{
    M717CAM *c = M717_CAM(cam);
    Vec pos = c->savedPos;
    Vec target = c->savedTarget;
    Vec up;
    f32 s;

    c->angle += 0.5f;
    fn_1_2F38(&c->angle);
    s = sin(3.141592653589793 * c->angle / 180.0);
    pos.y += 100.0f * s;
    pos.x += 50.0f * s;
    *(M717VecObj *)&up = fn_1_5E38(pos, target);
    Hu3DCameraPosSetV(1 << cam, &pos, &up, &target);
    fn_1_5220(cam);
    if (c->stopAtZero == 1) {
        if (c->angle == 0.0f || c->angle == 180.0f) {
            c->stopAtZero = 0;
            c->mode = 0;
        }
    }
}
#pragma cplusplus reset

/* Start an offset-follow camera (mode 3). */
void fn_1_4EE0(s32 cam)
{
    Vec pos;
    Vec target;
    Vec up;
    M717CAM *c = M717_CAM(cam);
    Vec *p;
    Vec *q;
    Vec *r;
    Vec *p2;
    Vec *q2;
    Vec *r2;

    if (c->cur == -1) {
        if (c->mode != 3) {
            Hu3DCameraPosGet(1 << cam, &pos, &up, &target);
            c->pos.x = pos.x;
            c->pos.y = pos.y;
            c->pos.z = pos.z;
            p = &c->pos;
            q = p;
            r = q;
            c->savedPos.x = r->x;
            c->savedPos.y = r->y;
            c->savedPos.z = r->z;
            c->target.x = target.x;
            c->target.y = target.y;
            c->target.z = target.z;
            p2 = &c->target;
            q2 = p2;
            r2 = q2;
            c->savedTarget.x = r2->x;
            c->savedTarget.y = r2->y;
            c->savedTarget.z = r2->z;
        }
        c->mode = 3;
    }
}

/* Add offsets to the camera position and target velocities. */
void fn_1_4FD4(Vec *posOfs, Vec *targetOfs, s32 cam)
{
    M717CAM *c = M717_CAM(cam);

    PSVECAdd(&c->posVel, posOfs, &c->posVel);
    PSVECAdd(&c->targetVel, targetOfs, &c->targetVel);
}

/* Offset-follow camera update (mode 3): ease towards the saved position plus the accumulated offset. */
void fn_1_503C(s32 cam)
{
    M717CAM *c = M717_CAM(cam);
    Vec pos = c->savedPos;
    Vec target = c->savedTarget;
    Vec up;
    Vec dPos;
    Vec dTarget;
    f32 rate = 0.2f;

    pos.x = c->savedPos.x;
    pos.y = c->savedPos.y;
    pos.z = c->savedPos.z;
    target.x = c->savedTarget.x;
    target.y = c->savedTarget.y;
    target.z = c->savedTarget.z;
    PSVECAdd(&c->pos, &c->posVel, &c->pos);
    PSVECSubtract(&c->pos, &pos, &dPos);
    PSVECScale(&dPos, &dPos, rate);
    PSVECAdd(&pos, &dPos, &pos);
    PSVECAdd(&c->target, &c->targetVel, &c->target);
    PSVECSubtract(&c->target, &target, &dTarget);
    PSVECScale(&dTarget, &dTarget, rate);
    PSVECAdd(&target, &dTarget, &target);
    fn_1_63CC(pos, target, cam);
    c->posVel.x = c->posVel.y = c->posVel.z = 0.0f;
    c->targetVel.x = c->targetVel.y = c->targetVel.z = 0.0f;
    if (c->stopAtZero == 1) {
        c->stopAtZero = 0;
        c->mode = 0;
    }
}

/* Derive the orbit camera globals (CenterM/CRotM/CZoomM) from the current camera. */
void fn_1_5220(s32 cam)
{
    M717CAM *c = M717_CAM(cam);
    Vec pos;
    Vec target;
    Vec up;
    Vec d;
    f32 dot;
    f32 roll;

    Hu3DCameraPosGet(1 << cam, &pos, &up, &target);
    CenterM[cam].x = target.x;
    CenterM[cam].y = target.y;
    CenterM[cam].z = target.z;
    PSVECSubtract(&pos, &target, &d);
    CRotM[cam].x = 180.0 * (atan2(-d.y, sqrtf(d.x * d.x + d.z * d.z)) / 3.141592653589793);
    CRotM[cam].y = 180.0 * (atan2(d.x, d.z) / 3.141592653589793);
    if (c->cur != -1) {
        Vec worldUp = { 0.0f, 1.0f, 0.0f };
        Vec camUp = up;

        dot = PSVECDotProduct(&worldUp, &camUp);
        roll = 57.29578f * acosf(dot);
        if (up.y < 0.0f) {
            roll = 360.0f - roll;
        }
        CRotM[cam].z = roll;
    } else {
        CRotM[cam].z = 0.0f;
    }
    CZoomM[cam] = sqrtf(d.z * d.z + (d.x * d.x + d.y * d.y));
}

#define M717_D2R(a) (3.141592653589793 * (a) / 180.0)

/* Place the camera from the orbit globals (CenterM/CRotM/CZoomM), rolling the up vector around the view axis. */
void fn_1_5684(s32 cam)
{
    f32 rx = CRotM[cam].x;
    f32 ry = CRotM[cam].y;
    f32 rz = CRotM[cam].z;
    Vec pos;
    Vec target;
    Vec up;
    Vec up0;
    Vec dir;

    pos.x = CenterM[cam].x + CZoomM[cam] * (sin(M717_D2R(ry)) * cos(M717_D2R(rx)));
    pos.y = CenterM[cam].y + CZoomM[cam] * -sin(M717_D2R(rx));
    pos.z = CenterM[cam].z + CZoomM[cam] * (cos(M717_D2R(ry)) * cos(M717_D2R(rx)));
    target.x = CenterM[cam].x;
    target.y = CenterM[cam].y;
    target.z = CenterM[cam].z;
    up0.x = sin(M717_D2R(ry)) * sin(M717_D2R(rx));
    up0.y = cos(M717_D2R(rx));
    up0.z = cos(M717_D2R(ry)) * sin(M717_D2R(rx));
    PSVECSubtract(&pos, &target, &dir);
    PSVECNormalize(&dir, &dir);
    up.x = up0.x * (dir.x * dir.x + (1.0f - dir.x * dir.x) * cos(M717_D2R(rz)))
        + up0.y * ((dir.x * dir.y) * (1.0 - cos(M717_D2R(rz))) - dir.z * sin(M717_D2R(rz)))
        + up0.z * ((dir.x * dir.z) * (1.0 - cos(M717_D2R(rz))) + dir.y * sin(M717_D2R(rz)));
    up.y = up0.y * (dir.y * dir.y + (1.0f - dir.y * dir.y) * cos(M717_D2R(rz)))
        + up0.x * ((dir.x * dir.y) * (1.0 - cos(M717_D2R(rz))) + dir.z * sin(M717_D2R(rz)))
        + up0.z * ((dir.y * dir.z) * (1.0 - cos(M717_D2R(rz))) - dir.x * sin(M717_D2R(rz)));
    up.z = up0.z * (dir.z * dir.z + (1.0f - dir.z * dir.z) * cos(M717_D2R(rz)))
        + (up0.x * ((dir.x * dir.z) * (1.0 - cos(M717_D2R(rz))) - dir.y * sin(M717_D2R(rz)))
        + up0.y * ((dir.y * dir.z) * (1.0 - cos(M717_D2R(rz))) + dir.x * sin(M717_D2R(rz))));
    PSVECNormalize(&up, &up);
    Hu3DCameraPosSetV(1 << cam, &pos, &up, &target);
}

#define M717_D2R(a) (3.141592653589793 * (a) / 180.0)

/* Place the camera from the orbit globals (CenterM/CRotM/CZoomM), rolling the up vector around the view axis. */
void fn_1_5008(s32 cam)
{
    f32 rx = CRotM[cam].x;
    f32 ry = CRotM[cam].y;
    f32 rz = CRotM[cam].z;
    Vec pos;
    Vec target;
    Vec up;
    Vec up0;
    Vec dir;

    pos.x = CenterM[cam].x + CZoomM[cam] * (sin(M717_D2R(ry)) * cos(M717_D2R(rx)));
    pos.y = CenterM[cam].y + CZoomM[cam] * -sin(M717_D2R(rx));
    pos.z = CenterM[cam].z + CZoomM[cam] * (cos(M717_D2R(ry)) * cos(M717_D2R(rx)));
    target.x = CenterM[cam].x;
    target.y = CenterM[cam].y;
    target.z = CenterM[cam].z;
    up0.x = sin(M717_D2R(ry)) * sin(M717_D2R(rx));
    up0.y = cos(M717_D2R(rx));
    up0.z = cos(M717_D2R(ry)) * sin(M717_D2R(rx));
    PSVECSubtract(&pos, &target, &dir);
    PSVECNormalize(&dir, &dir);
    {
        f64 t1;
        f64 t2;

        t1 = dir.y * sin(M717_D2R(rz));
        t2 = up0.z * ((dir.x * dir.z) * (1.0 - cos(M717_D2R(rz))) + t1);
        t1 = dir.z * sin(M717_D2R(rz));
        t1 = up0.y * ((dir.x * dir.y) * (1.0 - cos(M717_D2R(rz))) - t1);
        up.x = up0.x * (dir.x * dir.x + (1.0f - dir.x * dir.x) * cos(M717_D2R(rz))) + t1 + t2;
        t1 = dir.x * sin(M717_D2R(rz));
        t1 = up0.z * ((dir.y * dir.z) * (1.0 - cos(M717_D2R(rz))) - t1);
        t2 = dir.z * sin(M717_D2R(rz));
        t2 = up0.x * ((dir.x * dir.y) * (1.0 - cos(M717_D2R(rz))) + t2);
        up.y = up0.y * (dir.y * dir.y + (1.0f - dir.y * dir.y) * cos(M717_D2R(rz))) + t2 + t1;
        t1 = dir.x * sin(M717_D2R(rz));
        t2 = up0.y * ((dir.y * dir.z) * (1.0 - cos(M717_D2R(rz))) + t1);
        t1 = dir.y * sin(M717_D2R(rz));
        t2 = up0.x * ((dir.x * dir.z) * (1.0 - cos(M717_D2R(rz))) - t1) + t2;
        up.z = up0.z * (dir.z * dir.z + (1.0f - dir.z * dir.z) * cos(M717_D2R(rz))) + t2;
    }
    PSVECNormalize(&up, &up);
    Hu3DCameraPosSetV(1 << cam, &pos, &up, &target);
}

/* Compute the camera up vector for eye looking at target. */
#pragma cplusplus on
extern "C" M717VecObj fn_1_5E38(Vec eye, Vec target)
{
    Vec worldUp = { 0.0f, 1.0f, 0.0f };
    Vec up;
    Vec dir;
    Vec right;

    PSVECSubtract(&target, &eye, &dir);
    PSVECNormalize(&dir, &dir);
    PSVECCrossProduct(&worldUp, &dir, &right);
    PSVECNormalize(&right, &right);
    PSVECCrossProduct(&dir, &right, &up);
    PSVECNormalize(&up, &up);
    return *(M717VecObj *)&up;
}
#pragma cplusplus reset

/* Set the camera pose from eye and target. */
void fn_1_63CC(Vec eye, Vec target, s32 cam)
{
    Vec t = target;
    Vec e = eye;
    Vec up0 = { 0.0f, 1.0f, 0.0f };
    Vec dir;
    Vec cross;
    Vec up;
    Vec side;
    Vec upCam;

    PSVECSubtract(&t, &e, &dir);
    PSVECNormalize(&dir, &dir);
    PSVECCrossProduct(&up0, &dir, &side);
    PSVECNormalize(&side, &side);
    PSVECCrossProduct(&dir, &side, &cross);
    PSVECNormalize(&cross, &cross);
    up = cross;
    upCam = up;
    Hu3DCameraPosSetV(1 << cam, &eye, &upCam, &target);
    fn_1_5EF4(eye, target, cam);
}
/* Remember eye/target and derive the orbit camera globals from them. */
void fn_1_5EF4(Vec pos, Vec target, s32 cam)
{
    M717CAM *c = M717_CAM(cam);

    c->savedPos.x = pos.x;
    c->savedPos.y = pos.y;
    c->savedPos.z = pos.z;
    c->savedTarget.x = target.x;
    c->savedTarget.y = target.y;
    c->savedTarget.z = target.z;
    fn_1_5220(cam);
}

void fn_1_6540(void)
{
    s32 i;

    for (i = 0; i < 1; i++) {
        fn_1_6580(i);
    }
}

/* Per-camera update: follow a playing camera motion, or run the current camera mode. */
void fn_1_6580(s32 cam)
{
    M717CAM *c = M717_CAM(cam);

    if (c->cur != -1) {
        fn_1_5220(cam);
    } else {
        switch (c->mode) {
            case 0:
                fn_1_5684(cam);
                break;
            case 1:
                fn_1_49B0(cam);
                break;
            case 2:
                fn_1_4CFC(cam);
                break;
            case 3:
                fn_1_503C(cam);
                break;
        }
    }
}

M717PLAYER *fn_1_6DD8(M717PLAYER *self, s32 no, s32 padNo)
{
    fn_1_31C(&self->base, 0x66, 0, 0);
    self->base.vtbl = lbl_1_data_4C8;
    memset(&self->mg, 0, 0x9C);
    memset(&self->isCom, 0, 0x10);
    self->no = no;
    self->unk24 = padNo;
    self->padNo = GwPlayerConf[no].padNo;
    self->curMot = 8;
    fn_1_6F00(self);
    return self;
}

M717PLAYER *fn_1_6E88(M717PLAYER *self, s16 del)
{
    if (self) {
        self->base.vtbl = lbl_1_data_4C8;
        Hu3DLLightKill(self->mdl, self->light);
        Hu3DModelKill(self->mdl);
        fn_1_3D4(&self->base, 0);
        if (del > 0) {
            fn_1_3E84(self);
        }
    }
    return self;
}

void fn_1_6F00(M717PLAYER *self)
{
    MGPLAYERPARAM param;
    s32 i;
    const Vec *start;
    s32 j;
    Vec pos;
    s16 light;
    M717GAME *game;
    M717GAME *game2;
    s16 mdl;
    s16 raw;
    s16 mdlTmp;
    s16 raw2;
    s16 mdlTmp2;

    param.height = 150.0f;
    param.radius = 40.0f;
    param.param = self->unk24;
    param.type = 0;
    param.attr = 0;
    param.narrowHook = (COL_NARROW_HOOK)fn_1_9954;
    param.correctHook = NULL;
    self->mg = MgPlayerCreate(self->no, &param, 4, 1, -0x1D, NULL);
    self->mdl = self->mg->actor->mdlId;
    self->charNo = self->mg->charNo;
    MgPlayerVibrateCreate(self->mg);
    game = lbl_1_bss_0.game;
    raw = game->base.obj->mdlId[7];
    mdlTmp = raw;
    self->mdlNull = mdlTmp;
    start = &lbl_1_rodata_9D0[self->no];
    self->pos.x = start->x;
    self->pos.y = start->y;
    self->pos.z = start->z;
    MgActorPosSet(self->mg->actor, &self->pos);
    self->mg->actor->rotY = self->rotY = 180.0f;
    MgPlayerDespawn(self->mg);
    Hu3DModelPosSetV(self->mdl, &self->pos);
    Hu3DModelRotSet(self->mdl, 0.0f, 180.0f, 0.0f);
    self->prevPos.x = self->pos.x;
    self->prevPos.y = self->pos.y;
    self->prevPos.z = self->pos.z;
    Hu3DModelLayerSet(self->mdl, 0);
    light = Hu3DLLightCreate(self->mdl, 0.0f, 1000.0f, 100.0f, 0.0f, 0.0f, -1.0f, 0x88, 0x88, 0x88);
    Hu3DLLightInfinitytSet(self->mdl, light);
    Hu3DLLightStaticSet(self->mdl, light, 1);
    self->light = light;
    CharEffectLayerSet(2);
    CharModelVoiceFlagSet(self->charNo, 0);
    Hu3DModelShadowSet(self->mdl);
    game2 = lbl_1_bss_0.game;
    raw2 = game2->base.obj->mdlId[1];
    mdlTmp2 = raw2;
    mdl = mdlTmp2;
    for (i = 0; i < 16; i++) {
        if (lbl_1_data_2C4[i]) {
            Hu3DModelObjPosGet(mdl, lbl_1_data_2C4[i], &pos);
            lbl_1_data_304[i].x = pos.x;
            lbl_1_data_304[i].y = pos.y;
            lbl_1_data_304[i].z = pos.z;
        }
    }
    for (j = 0; j < 8; j++) {
        self->mot[j] = CharMotionCreate(self->charNo, lbl_1_data_1F0[j]);
    }
    CharMotionDataClose(self->charNo);
    M717_SETSTATE(self, lbl_1_data_3C4);
}

/* Advance the locator motion and move the character model to its position. */
/* Switch the character motion (unless already playing, or forced). */
void fn_1_7284(M717PLAYER *self, u32 motion, u8 force, u8 noLoop, f32 shift)
{
    if (self->curMot == motion && !force) {
        return;
    }
    CharModelAttrSet(self->charNo, 0x40000002);
    CharMotionShiftSet(self->charNo, motion, 0.0f, shift, !noLoop ? 0x40000001 : 0);
    self->curMot = motion;
}

/* Read the pad of this player into the stick / button state. */
void fn_1_733C(M717PLAYER *self)
{
    memset(&self->stickX, 0, 0xC);
    self->btnDown = HuPadBtnDown[self->padNo];
    self->btn = HuPadBtn[self->padNo];
    self->stickX = HuPadStkX[self->padNo];
    self->stickY = HuPadStkY[self->padNo];
}

/* Feed the stick / button state to the minigame player. */
void fn_1_742C(M717PLAYER *self)
{
    MgPlayerPadSet(self->mg, (s8)(s32)self->stickX, (s8)(s32)self->stickY,
        self->btnDown | (HuPadBtnDown[self->mg->padNo] & ~0x300), self->btn | (HuPadBtn[self->mg->padNo] & ~0x300));
}

/* Turn towards targetRot by step degrees per frame; returns 1 when reached. */
u8 fn_1_7840(M717PLAYER *self, f32 targetRot, f32 step)
{
    f32 rot = self->rotY;
    f32 diff;
    f32 absd;
    u8 done;

    diff = targetRot - rot;
    absd = fabsf(diff);
    done = 0;
    if (absd > 180.0f) {
        absd = 360.0f - absd;
        if (diff > 0.0f) {
            absd *= -1.0f;
        }
        diff = absd;
    }
    if (diff > 0.0f) {
        diff -= step;
        if (diff < 0.0f) {
            rot = targetRot;
            done = 1;
        } else {
            rot += step;
        }
    } else {
        diff += step;
        if (diff > 0.0f) {
            rot = targetRot;
            done = 1;
        } else {
            rot -= step;
        }
    }
    fn_1_2F38(&rot);
    Hu3DModelRotSet(self->mdl, 0.0f, rot, 0.0f);
    self->rotY = rot;
    return done;
}

void fn_1_79F4(M717PLAYER *self)
{
    Vec pos;
    s16 mdl = self->mdlNull;

    Hu3DMotionCalc(mdl);
    Hu3DModelObjPosGet(mdl, lbl_1_data_3D0, &pos);
    Hu3DModelPosSetV(self->mdl, &pos);
    self->pos.x = pos.x;
    self->pos.y = pos.y;
    self->pos.z = pos.z;
}

/* Mic response gate: a player may throw once per round while fewer than 5 darts are out. */
#pragma dont_inline on
s32 fn_1_7A68(M717PLAYER *self)
{
    M717DARTS *darts = lbl_1_bss_0.darts;
    s32 out = darts->used;
    s32 copy = out;

    if (copy >= 5) {
        return 0;
    }
    if (self->throwState == 0) {
        self->throwState++;
        return 1;
    }
    return 0;
}
#pragma dont_inline reset

/* MATCH HACK */
static inline s32 M717PlayerThrowReq(M717PLAYER *self)
{
    M717DARTS *darts = lbl_1_bss_0.darts;
    s32 copy;
    s32 out = darts->used;

    copy = out;
    if (copy >= 5) {
        return 0;
    }
    if (self->throwState == 0) {
        self->throwState++;
        return 1;
    }
    return 0;
}

void fn_1_7AD4(M717PLAYER *self)
{
    M717_SETSTATE(self, lbl_1_data_3E4);
}

void fn_1_7C78(M717PLAYER *self)
{
    memset(&self->stepIdx, 0, 0x18);
}

/* Run the step script: each call runs the current step (through the member function table), advances when the
 * step reports 1, and switches the character motion given by the step. Returns 1 when all steps are done. */
#pragma cplusplus on
extern "C" u8 fn_1_7CAC(M717PLAYER *self, const M717STEP *steps, s32 count)
{
    M717PMF tbl[9] = { 0 };
    s32 idx;
    const M717STEP *step;

    tbl[0] = lbl_1_data_408;
    tbl[1] = lbl_1_data_414;
    tbl[2] = lbl_1_data_420;
    tbl[3] = lbl_1_data_42C;
    tbl[4] = lbl_1_data_438;
    tbl[5] = lbl_1_data_444;
    tbl[6] = lbl_1_data_450;
    tbl[7] = lbl_1_data_45C;
    tbl[8] = lbl_1_data_468;
    idx = self->stepIdx;
    step = &steps[idx];
    if (idx >= count) {
        return 1;
    }
    self->step = tbl[step->cmd];
    if (M717_PMF_CALL(self, self->step, M717StepFn)(step) == 1) {
        self->stepFrame = 0;
        idx++;
    }
    self->stepIdx = idx;
    if (step->motion != -1) {
        fn_1_7284(self, self->mot[step->motion], 0, 0, 4.0f);
    }
    if (idx >= count) {
        return 1;
    }
    return 0;
}
#pragma cplusplus reset

/* Script steps (rodata_FF0 tables): walk to waypoint data_304[idx]. */
s32 fn_1_7F38(M717PLAYER *self, M717STEP *step)
{
    return fn_1_74DC(self, &lbl_1_data_304[step->idx], 10.0f, 1.0f);
}

s32 fn_1_7F98(M717PLAYER *self, M717STEP *step)
{
    return fn_1_74DC(self, &lbl_1_data_304[step->idx], 3.0f, 1.0f);
}

/* Script step 2: turn to the angle in step->arg, 3 degrees per frame. */
u8 fn_1_7FF8(M717PLAYER *self, M717STEP *step)
{
    return fn_1_7840(self, step->arg, 3.0f);
}

/* Wait step: done after count frames. */
s32 fn_1_81FC(M717PLAYER *self, M717STEP *step)
{
    if (++self->stepFrame >= step->count) {
        return 1;
    }
    return 0;
}

/* Report that this player finished its part of the intro. */
s32 fn_1_8224(M717PLAYER *self, M717STEP *step)
{
    u16 bit = 1 << self->no;
    M717GAME *game = lbl_1_bss_0.game;

    game->flags |= bit;
    return 1;
}

/* Wait until the npc finished its intro (flag 0x10). */
s32 fn_1_826C(M717PLAYER *self, M717STEP *step)
{
    M717GAME *game = lbl_1_bss_0.game;
    u16 flags = game->flags;
    u16 copy = flags;

    if (copy & 0x10) {
        return 1;
    }
    return 0;
}

/* Script step 4: switch to motion 3, wait until it ends, then switch to motion 4. */
static inline void M717PlayerMotSet(M717PLAYER *self, u32 mot, u8 force, u32 attr)
{
    if (self->curMot == mot && !force) {
        return;
    }
    CharModelAttrSet(self->charNo, 0x40000002);
    CharMotionShiftSet(self->charNo, mot, 0.0f, 4.0f, attr);
    self->curMot = mot;
}

s32 fn_1_82C0(M717PLAYER *self, M717STEP *step)
{
    switch (self->stepFrame) {
        case 0:
            M717PlayerMotSet(self, self->mot[3], 1, 0);
            self->stepFrame++;
            break;
        case 1:
            if (Hu3DMotionEndCheck(self->mdl)) {
                M717PlayerMotSet(self, self->mot[4], 1, 0x40000001);
                return 1;
            }
            break;
    }
    return 0;
}

static inline s16 M717GameMdlGet(s16 idx)
{
    M717GAME *game = lbl_1_bss_0.game;

    return game->base.obj->mdlId[idx];
}

static inline void M717GameFlagSet(u16 bit)
{
    M717GAME *game = lbl_1_bss_0.game;

    game->flags |= bit;
}

/* Script step 5: swap in the throw prop model of this character (from the game's model list), play its motion
 * with sound and follow its locator; done when the motion ends. */
s32 fn_1_83EC(M717PLAYER *self, M717STEP *step)
{
    s16 idx = lbl_1_rodata_9B8[self->charNo];
    M717GAME *game = lbl_1_bss_0.game;
    s16 a = game->base.obj->mdlId[idx];
    s16 b = a;
    s16 mdl = b;
    s16 loc;
    Vec pos;

    if (idx == 7) {
        return 1;
    }
    switch (self->stepFrame) {
        case 0:
            Hu3DModelAttrSet(self->mdlNull, 1);
            Hu3DModelAttrReset(mdl, 1);
            Hu3DModelAttrReset(mdl, 0x40000004);
            Hu3DMotionTimeSet(mdl, 0.0f);
            Hu3DModelAttrReset(mdl, 0x40000002);
            self->mdlNull = mdl;
            HuAudFXPlay(0x580);
            self->stepFrame++;
            break;
        case 1:
            loc = self->mdlNull;
            Hu3DMotionCalc(loc);
            Hu3DModelObjPosGet(loc, lbl_1_data_3D0, &pos);
            Hu3DModelPosSetV(self->mdl, &pos);
            self->pos.x = pos.x;
            self->pos.y = pos.y;
            self->pos.z = pos.z;
            if (Hu3DMotionEndCheck(mdl)) {
                return 1;
            }
            break;
    }
    return 0;
}

/* Script step 6: like step 5 but plays the prop model's motion; at the end swaps back to model 7 and sets the
 * npc intro bit (game->flags 0x10). */
static inline void M717NullPosGet(s16 mdl, Vec *pos)
{
    Hu3DMotionCalc(mdl);
    Hu3DModelObjPosGet(mdl, lbl_1_data_3D0, pos);
}

s32 fn_1_8558(M717PLAYER *self, M717STEP *step)
{
    s16 idx = lbl_1_rodata_9B8[self->charNo];
    s16 mdl = M717GameMdlGet(idx);
    Vec pos;

    if (idx == 7) {
        M717GameFlagSet(0x10);
        return 1;
    }
    switch (self->stepFrame) {
        case 0:
            Hu3DModelAttrSet(mdl, 0x40000004);
            Hu3DModelAttrReset(mdl, 0x40000002);
            HuAudFXPlay(0x580);
            self->stepFrame++;
            break;
        case 1:
            M717NullPosGet(self->mdlNull, &pos);
            Hu3DModelPosSetV(self->mdl, &pos);
            self->pos.x = pos.x;
            self->pos.y = pos.y;
            self->pos.z = pos.z;
            if (Hu3DMotionEndCheck(mdl)) {
                Hu3DModelAttrSet(mdl, 1);
                mdl = M717GameMdlGet(7);
                Hu3DModelAttrReset(mdl, 1);
                Hu3DModelAttrReset(mdl, 0x40000002);
                self->mdlNull = mdl;
                M717GameFlagSet(0x10);
                return 1;
            }
            break;
    }
    return 0;
}

void fn_1_8710(register M717PLAYER *self)
{
    if (fn_1_11828(&self->state)) {
        asm {
            mr r3, self
            addi r12, self, 0x10
            bl __ptmf_scall
            nop
        }
    }
}

/* Player state (data_3C4): feed the pad, FADEIN runs the intro script (rodata_FF0 by player number). */
void fn_1_8758(M717PLAYER *self)
{
    MgPlayerPadSet(self->mg, 0, 0, HuPadBtnDown[self->mg->padNo] & ~0x300, HuPadBtn[self->mg->padNo] & ~0x300);
    switch (MgSeqModeGet()) {
        case 2:
            switch (self->sub) {
                case 0:
                    fn_1_7C78(self);
                    self->sub++;
                    break;
                case 1:
                    if (fn_1_7CAC(self, lbl_1_rodata_FF0[self->no].steps, lbl_1_rodata_FF0[self->no].count)) {
                        self->sub++;
                    }
                    break;
            }
            break;
        case 5:
            M717_SETSTATE(self, lbl_1_data_474);
            break;
    }
}

/* Player state (data_3E4): MAIN. Follow the locator model, read the pad (human) or run the COM AI, then play the
 * throw: motion, 35 frames later launch the next dart, then wait for the motion to end. */
void fn_1_8B0C(M717PLAYER *self)
{
    fn_1_79F4(self);
    if (self->isCom == 1) {
        fn_1_995C(self);
    } else {
        fn_1_733C(self);
    }
    switch (self->throwState) {
        case 0:
            break;
        case 1:
            fn_1_7284(self, self->mot[5], 1, 1, 4.0f);
            self->throwFrame = 0;
            self->throwState++;
            break;
        case 2:
            if (++self->throwFrame >= 35) {
                fn_1_AC10(lbl_1_bss_0.darts);
                self->throwFrame = 0;
                HuAudFXPlay(0x581);
                self->throwState++;
            }
            break;
        case 3:
            if (Hu3DMotionEndCheck(self->mdl)) {
                fn_1_7284(self, self->mot[4], 1, 0, 4.0f);
                self->throwFrame = 0;
                self->throwState = 0;
            }
            break;
    }
    if (M717DartsFlagGet() && self->throwState == 0) {
        M717_SETSTATE(self, lbl_1_data_480);
    }
}

/* Player state (data_3FC): FINISH, losing script (rodata_1010 by the number of steps behind). */
void fn_1_8E10(M717PLAYER *self)
{
    if (fn_1_7CAC(self, lbl_1_rodata_1010[self->count].steps, lbl_1_rodata_1010[self->count].count)) {
        if (MgSeqModeGet() == 6) {
            self->sub = 0;
            M717_SETSTATE(self, lbl_1_data_48C);
        } else {
            M717_SETSTATE(self, lbl_1_data_498);
        }
    }
}

/* Player state (data_3F0): FINISH, winning script (rodata_1028). */
void fn_1_9154(M717PLAYER *self)
{
    if (fn_1_7CAC(self, lbl_1_rodata_1028[self->count].steps, lbl_1_rodata_1028[self->count].count)) {
        if (MgSeqModeGet() == 6 || MgSeqModeGet() == 7) {
            self->sub = 0;
            M717_SETSTATE(self, lbl_1_data_4A4);
        } else {
            M717_SETSTATE(self, lbl_1_data_4B0);
        }
    }
}

/* Player state (data_474/480/498/4B0): on FINISH / PREWIN pick the result pose state. */
void fn_1_94A4(M717PLAYER *self)
{
    if (MgSeqModeGet() == 6 || MgSeqModeGet() == 7) {
        self->sub = 0;
        M717_SETSTATE(self, lbl_1_data_4BC);
    }
}

static inline u8 M717GameWinnerGet(s32 no)
{
    M717GAME *game = lbl_1_bss_0.game;

    return game->winner[no];
}

/* Player state (data_48C/4A4/4BC): result pose. FINISH / PREWIN: despawn the actor, turn to face the camera, then
 * the idle motion; mode 8: win or lose motion by the winner flag of the game object. */
void fn_1_9524(M717PLAYER *self)
{
    switch (MgSeqModeGet()) {
        case 6:
        case 7:
            switch (self->sub) {
                case 0:
                    MgPlayerDespawn(self->mg);
                    Hu3DModelAttrReset(self->mdl, 1);
                    fn_1_7284(self, self->mg->omObj->mtnId[1], 0, 0, 4.0f);
                    self->sub++;
                    break;
                case 1:
                    if (fn_1_7840(self, 0.0f, 3.0f)) {
                        fn_1_7284(self, self->mg->omObj->mtnId[0], 1, 0, 4.0f);
                        self->sub++;
                    }
                    break;
            }
            break;
        case 8:
            if (MgSeqFrameNoGet() == 0) {
                CharModelVoiceFlagSet(self->charNo, 1);
                if (M717GameWinnerGet(self->no)) {
                    fn_1_7284(self, self->mot[6], 1, 1, 4.0f);
                } else {
                    fn_1_7284(self, self->mot[7], 1, 1, 4.0f);
                }
            }
            break;
    }
}

s32 fn_1_9954(void *mgPlayer)
{
    return 1;
}

static inline Vec M717TargetPosGet(s32 idx)
{
    M717TARGETS *targets = lbl_1_bss_0.targets;

    return targets->target[idx].pos;
}

static inline Vec M717TargetPos2Get(s32 idx)
{
    M717TARGETS *targets = lbl_1_bss_0.targets;

    return targets->target[idx].pos2;
}

/* COM AI (called instead of the pad read): pick a target and a timing, then wait for the moving target to be in
 * the window and trigger the throw. */
void fn_1_995C(M717PLAYER *self)
{
    switch (self->aiState) {
        case 0: {
            f32 r;
            s32 i;
            r = 100.0f * frandf();
            for (i = 0; i < 4; i++) {
                if (r < lbl_1_rodata_1048[self->comLevel][i]) {
                    break;
                }
            }
            self->aimTarget = i;
            r = 100.0f * frandf();
            if (r >= lbl_1_rodata_1088[self->comLevel]) {
                self->aimOfs = -20.0f + 40.0f * frandf();
            } else {
                self->aimOfs = 0.0f;
            }
            self->aiState++;
            break;
        }
        case 1: {
            Vec a = M717TargetPosGet(self->aimTarget);
            Vec b = M717TargetPos2Get(self->aimTarget);
            f32 diff;
            f32 absx;
            f32 hi;
            f32 lo;
            f32 spread;
            s32 sign;

            diff = a.x - b.x;
            sign = 0;
            absx = 0.0f;
            hi = self->aimOfs + lbl_1_rodata_1098[self->aimTarget];
            lo = hi;
            spread = 4.0f + 4.0f * frandf();
            hi += spread;
            lo -= spread;
            if (diff < 0.0f) {
                if (a.x < 0.0f) {
                    sign = 1;
                } else {
                    sign = 0;
                }
            } else {
                if (a.x >= 0.0f) {
                    sign = 1;
                } else {
                    sign = 0;
                }
            }
            absx = fabsf(a.x);
            if (sign == lbl_1_rodata_10A8[self->aimTarget] && absx <= hi && absx >= lo) {
                M717PlayerThrowReq(self);
                self->aiState = 0;
            }
            break;
        }
    }
}

void fn_1_9CF4(void) { }
void fn_1_9CF8(void) { }
void fn_1_9CFC(void) { }

void fn_1_9D00(void)
{
    lbl_1_bss_F0 = (1.0f / 60.0f) * ((1.0f / 60.0f) * lbl_1_data_210);
}

M717SCORE *fn_1_9D3C(M717SCORE *self)
{
    fn_1_31C(&self->base, 0x6A, 0, 0);
    self->base.vtbl = lbl_1_data_4F0;
    memset(self->slot, 0, 0x78);
    fn_1_9E40(self);
    return self;
}

M717SCORE *fn_1_9DA0(M717SCORE *self, s16 del)
{
    s32 i;

    if (self) {
        self->base.vtbl = lbl_1_data_4F0;
        for (i = 0; i < 4; i++) {
            MgScoreBoxKill(self->slot[i].box);
            MgScoreKill(self->slot[i].score);
        }
        fn_1_3D4(&self->base, 0);
        if (del > 0) {
            fn_1_3E84(self);
        }
    }
    return self;
}

void fn_1_9E40(M717SCORE *self)
{
    s32 i;
    s16 box;
    s16 charNo;
    MGSCORE *score;

    for (i = 0; i < 4; i++) {
        charNo = M717PlayerCharNo(lbl_1_bss_0.players[i]);
        box = MgScoreBoxCreateChar(0x68, 0x30, charNo);
        MgScoreBoxCharColorSet(box, i);
        MgScoreBoxTPLvlSet(box, 0.8f);
        MgScoreBoxPosSet(box, 52.0f + (21.0f + lbl_1_rodata_1180[i][0]), 24.0f + (36.0f + lbl_1_rodata_1180[i][1]));
        MgScoreBoxDispSet(box, 0);
        self->slot[i].box = box;
        score = MgScoreCreate(0xBA001A, -1, 1);
        MgScoreDigitNumSet(score, 3);
        MgScoreSpeedSet(score, 0);
        MgScoreTPLvlSet(score, 1.0f);
        MgScorePosSet(score, 48.0f + (21.0f + lbl_1_rodata_1180[i][0]), 24.0f + (36.0f + lbl_1_rodata_1180[i][1]));
        MgScoreColorSet(score, 0xFF, 0xD8, 0x15);
        MgScoreDispOff(score);
        self->slot[i].score = score;
    }
    self->unk8C = 1;
    M717_SETSTATE(self, lbl_1_data_4D8);
}

void fn_1_A2A4(register M717SCORE *self)
{
    if (fn_1_11828(&self->state)) {
        asm {
            mr r3, self
            addi r12, self, 0x10
            bl __ptmf_scall
            nop
        }
    }
}

void fn_1_A5AC(void) { }

M717DARTS *fn_1_A5B0(M717DARTS *self, s16 *mdl)
{
    u8 *data;
    s32 i;

    fn_1_31C(&self->base, 0x68, 0, 0);
    self->base.vtbl = lbl_1_data_564;
    data = (u8 *)&self->unk1C;
    __construct_array(data + 0x1C, fn_1_A73C, fn_1_A6E4, sizeof(M717DART), 5);
    memset(&self->unk1C, 0, 0x3F0);
    for (i = 0; i < 2; i++) {
        self->mdl[i] = (s16)mdl[i];
    }
    fn_1_A82C(self);
    return self;
}

M717DARTS *fn_1_A680(M717DARTS *self, s16 del)
{
    if (self) {
        __destroy_arr((u8 *)self + 0x1C, fn_1_A6E4, sizeof(M717DART), 5);
        if (del > 0) {
            fn_1_3E84(self);
        }
    }
    return self;
}

static inline void M724DtorNop(void *self, s16 del)
{
    if (self) {
        if (del > 0) {
            fn_1_3E84(self);
        }
    }
}

M717DART *fn_1_A6E4(M717DART *self, s16 del)
{
    if (self) {
        M724DtorNop(&self->body, 0);
        if (del > 0) {
            fn_1_3E84(self);
        }
    }
    return self;
}

M717DART *fn_1_A73C(M717DART *self)
{
    memset(&self->body, 0, 4);
    return self;
}

void fn_1_AF48(M717DARTS *self, s32 idx) { }

M717DARTS *fn_1_A778(M717DARTS *self, s16 del)
{
    s32 i;

    if (self) {
        self->base.vtbl = lbl_1_data_564;
        for (i = 0; i < 5; i++) {
            Hu3DModelKill(self->dart[i].mdl);
        }
        if (&self->unk1C) {
            __destroy_arr(self->dart, fn_1_A6E4, sizeof(M717DART), 5);
        }
        fn_1_3D4(&self->base, 0);
        if (del > 0) {
            fn_1_3E84(self);
        }
    }
    return self;
}

static inline void M717VecCopy(Vec *dst, Vec *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

#pragma cplusplus on
extern "C" void fn_1_A82C(M717DARTS *self)
{
    Vec pos;
    M717GAME *game;
    s16 raw;
    s16 mdlTmp;
    s32 i;
    M717BODY *body;
    s16 a;
    s16 b;
    u32 ids[5] = { 1, 2, 4, 8, 0x10 };

    game = lbl_1_bss_0.game;
    raw = game->base.obj->mdlId[1];
    mdlTmp = raw;
    a = mdlTmp;
    Hu3DModelObjPosGet(a, lbl_1_data_518, &pos);
    self->pos.x = pos.x;
    self->pos.y = pos.y;
    self->pos.z = pos.z;
    for (i = 0; i < 5; i++) {
        a = Hu3DModelLink(self->mdl[0]);
        Hu3DModelAttrSet(a, 1);
        Hu3DModelAttrSet(a, 0x40000002);
        Hu3DModelLayerSet(a, 0);
        b = Hu3DModelLink(self->mdl[1]);
        Hu3DModelAttrSet(b, 1);
        Hu3DModelAttrSet(b, 0x40000002);
        Hu3DMotionTimeSet(b, 0.0f);
        Hu3DModelLayerSet(b, 1);
        self->dart[i].mdl = a;
        self->dart[i].mdl2 = b;
        M717VecCopy(&self->dart[i].pos, &pos);
        self->dart[i].idx = i;
        self->dart[i].stateNo = 0;
        M717_SETSTATE(&self->dart[i], lbl_1_data_500);
        body = &self->dart[i].body;
        body->kind = 0;
        body->id = ids[i];
        body->shape = 3;
        body->mask = lbl_1_rodata_11F4[i];
        body->hit = 0;
        body->end.x = 10.0f;
        fn_1_D9C0(lbl_1_bss_0.list, body);
    }
    M717_SETSTATE(self, lbl_1_data_50C);
}
#pragma cplusplus reset


/* Launch the next dart: reset its models, put it at the blowpipe position and start its flight state. */
void fn_1_AC10(M717DARTS *self)
{
    s32 idx;
    s16 mdl;
    M717BODY *body;

    if (self->used < 5) {
        idx = self->used;
        mdl = self->dart[idx].mdl;
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrReset(mdl, 0x40000002);
        Hu3DModelAttrSet(mdl, 0x40000001);
        Hu3DModelShadowSet(mdl);
        M717VecCopy(&self->dart[idx].pos, &self->pos);
        self->dart[idx].vel.x = self->dart[idx].vel.y = self->dart[idx].vel.z = 0.0f;
        PSMTXIdentity(self->dart[idx].mtx);
        self->dart[idx].unk5C = 50.000004f;
        self->dart[idx].stateNo = 1;
        self->dart[idx].hit = -1;
        self->dart[idx].trail = 0;
        M717_SETSTATE(&self->dart[idx], lbl_1_data_534);
        body = &self->dart[idx].body;
        body->kind = 1;
        body->mask = lbl_1_rodata_11F4[idx];
        M717VecCopy(&body->pos, &self->pos);
        self->used++;
    }
}

/* Run the 5 dart states and update the dart models (position / matrix, hit marker model). The original TU is
 * C++: the dart state is a pointer to a member function of M717DARTS, called with the dart index. */
#pragma cplusplus on

extern "C" void fn_1_ADF4(M717DARTS *self)
{
    s32 i;
    s16 mdl;

    for (i = 0; i < 5; i++) {
        if (fn_1_11828(&self->dart[i].state)) {
            M717_PMF_CALL(self, self->dart[i].state, M717StateFn)(i);
        }
        mdl = self->dart[i].mdl;
        switch (self->dart[i].stateNo) {
            case 2:
            case 3:
                Hu3DModelMtxSet(mdl, &self->dart[i].mtx);
                Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
                break;
            default:
                Hu3DModelMtxSet(mdl, &self->dart[i].mtx);
                Hu3DModelPosSetV(mdl, &self->dart[i].pos);
                break;
        }
        mdl = self->dart[i].mdl2;
        if (!(Hu3DModelAttrGet(mdl) & 1) && Hu3DMotionEndCheck(mdl)) {
            Hu3DModelAttrSet(mdl, 1);
        }
    }
}
#pragma cplusplus reset

static inline Vec M717PointPosGet(void)
{
    M717TARGETS *targets = lbl_1_bss_0.targets;

    return targets->pointPos;
}

static inline Vec M717PointPos2Get(void)
{
    M717TARGETS *targets = lbl_1_bss_0.targets;

    return targets->pointPos2;
}

static inline Vec M717TargetRotGet(s32 idx)
{
    M717TARGETS *targets = lbl_1_bss_0.targets;

    return targets->target[idx].rot;
}

static inline void M717TargetsHitSet(void)
{
    M717TARGETS *targets = lbl_1_bss_0.targets;

    targets->unk280 = 1;
}

static inline void M717ScoreAdd(s32 player, s32 points)
{
    M717SCORE *score = lbl_1_bss_0.score;

    score->slot[player].value += points;
}

/* Dart state (data_534): flying towards the target wall. When it reaches the wall plane or hits a target
 * (B8D4) it sticks (data_540) or, on a target, falls off (data_54C) and the score is added. */
static inline void M717DartStateSet(M717DARTS *self, s32 idx, M717PMF state)
{
    self->dart[idx].state = state;
}

void fn_1_AF4C(M717DARTS *self, s32 idx)
{
    Mtx mtx;
    Vec pos = self->dart[idx].pos;
    Vec lim = M717PointPosGet();
    Vec d;
    Vec pos2;
    s16 mdl;
    s32 cnt;

    pos.z -= self->dart[idx].unk5C;
    M717VecCopy(&self->dart[idx].pos, &pos);
    M717VecCopy(&self->dart[idx].body.pos, &pos);
    if (pos.z <= lim.z || fn_1_B8D4(self, idx)) {
        mdl = self->dart[idx].mdl;
        Hu3DModelAttrSet(mdl, 0x40000002);
        Hu3DModelShadowReset(mdl);
        self->dart[idx].body.mask = 0;
        if (self->dart[idx].hit == -1) {
            PSVECSubtract(&pos, &lim, &d);
            d.z = 0.0f;
            PSVECAdd(&lim, &d, &pos);
            PSMTXTrans(mtx, pos.x, pos.y, pos.z);
            self->dart[idx].stateNo = 2;
            M717VecCopy(&self->dart[idx].pos, &d);
            PSMTXCopy(mtx, self->dart[idx].mtx);
            M717DartStateSet(self, idx, lbl_1_data_540);
            M717TargetsHitSet();
            fn_1_3B50(0x587, pos, 0x7F, 48.0f, 80.0f, 1);
        } else {
            self->dart[idx].stateNo = 3;
            M717DartStateSet(self, idx, lbl_1_data_54C);
            M717ScoreAdd(self->unk1C, lbl_1_rodata_1208[self->dart[idx].hit]);
        }
        mdl = self->dart[idx].mdl2;
        Hu3DMotionTimeSet(mdl, 0.0f);
        Hu3DModelAttrReset(mdl, 0x40000002);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelPosSet(mdl, pos.x, pos.y, pos.z - 10.0f);
        if (idx == 4) {
            self->flag28 = 1;
        }
    } else {
        cnt = self->dart[idx].trail;
        cnt++;
        cnt %= 1;
        if (cnt == 0) {
            Vec vel = { 0.0f, 0.0f, 0.0f };

            pos2.x = pos.x;
            pos2.y = pos.y;
            pos2.z = pos.z;
            pos2.x += -10.0f + 20.0f * frandf();
            pos2.y += -10.0f + 20.0f * frandf();
            vel.x = -7.0f + 14.0f * frandf();
            vel.y = -7.0f + 14.0f * frandf();
            fn_1_10D84(lbl_1_bss_0.part, pos2, vel, 30.0f);
        }
        self->dart[idx].trail = cnt;
    }
}

/* Dart state (data_540): stuck in the wall; orient it by the spin of the wall point (pointPos2) and keep the
 * hit marker model visible when it is turned far enough. */
void fn_1_B4A8(M717DARTS *self, s32 idx)
{
    Mtx mtx;
    Mtx rot;
    Vec pos = self->dart[idx].pos;
    Vec p1 = M717PointPosGet();
    Vec p2 = M717PointPos2Get();
    Vec sum;
    Vec t;

    PSVECAdd(&pos, &p1, &sum);
    PSMTXTrans(mtx, sum.x, sum.y, sum.z);
    p2.y = fabsf(p2.y);
    PSMTXRotRad(rot, 'Y', 0.017453292f * p2.y);
    PSMTXConcat(mtx, rot, mtx);
    PSMTXCopy(mtx, self->dart[idx].mtx);
    Hu3DMtxTransGet(mtx, &sum);
    M717VecCopy(&self->dart[idx].vel, &p2);
    M717VecCopy(&self->dart[idx].body.pos, &sum);
    if (p2.y >= 81.0f) {
        Hu3DModelAttrSet(self->dart[idx].mdl, 1);
    }
}

/* Dart state (data_54C): falling off a target; follow the target's tilt. */
void fn_1_B6E8(M717DARTS *self, s32 idx)
{
    Mtx mtx;
    Mtx rot;
    Vec pos = self->dart[idx].pos;
    Vec a = M717TargetPosGet(self->dart[idx].hit);
    Vec b = M717TargetRotGet(self->dart[idx].hit);
    Vec sum;

    PSVECAdd(&pos, &a, &sum);
    PSMTXTrans(mtx, sum.x, sum.y, sum.z);
    PSMTXRotRad(rot, 'X', 0.017453292f * b.x);
    PSMTXConcat(mtx, rot, mtx);
    PSMTXCopy(mtx, self->dart[idx].mtx);
    M717VecCopy(&self->dart[idx].vel, &b);
    Hu3DMtxTransGet(mtx, &sum);
    M717VecCopy(&self->dart[idx].body.pos, &sum);
}

/* Dart flight physics: returns 1 when the dart touched a target (it then sticks to it at the relative position);
 * also pushes the dart away from other darts already stuck close to it. */
u8 fn_1_B8D4(M717DARTS *self, s32 idx)
{
    M717BODY *body = &self->dart[idx].body;
    Mtx mtx;
    Vec pos;
    Vec tp;
    Vec rel;
    Vec world;
    Vec tpBuf;
    f32 radius;
    f32 diff;
    f32 absd;
    s32 i;
    s32 j;

    pos = self->dart[idx].pos;
    radius = self->dart[idx].unk5C;
    if (!(body->hit & lbl_1_rodata_11F4[idx])) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        if (body->hit & lbl_1_rodata_11D0[i]) {
            tpBuf = M717TargetPosGet(i);
            M717VecCopy(&tp, &tpBuf);
            diff = tp.z - pos.z;
            absd = (f32) fabs(diff);
            if (absd < radius && diff < 0.0f) {
                PSVECSubtract(&pos, &tp, &rel);
                M717VecCopy(&pos, &rel);
                pos.z = 0.0f;
                PSVECAdd(&pos, &tp, &world);
                PSMTXTrans(mtx, world.x, world.y, world.z);
                M717VecCopy(&self->dart[idx].pos, &pos);
                PSMTXCopy(mtx, self->dart[idx].mtx);
                self->dart[idx].hit = i;
                if (i == 3) {
                    fn_1_3B50(0x586, pos, 0x7F, 48.0f, 80.0f, 1);
                } else {
                    fn_1_3B50(0x585, pos, 0x7F, 48.0f, 80.0f, 1);
                }
                return 1;
            }
            if (diff > 0.0f) {
                body->mask &= ~lbl_1_rodata_11D0[i];
            }
        }
    }
    for (j = 0; j < 5; j++) {
        if (idx == j) {
            continue;
        }
        if (!(body->hit & lbl_1_rodata_11E0[j])) {
            continue;
        }
        if (self->dart[j].stateNo != 3 && self->dart[j].stateNo != 2) {
            continue;
        }
        Hu3DMtxTransGet(self->dart[j].mtx, &tp);
        diff = tp.z - pos.z;
        if (diff > 0.0f || diff < -50.000004f) {
            continue;
        }
        diff = self->dart[j].pos.x - pos.x;
        if (diff < 0.0f) {
            pos.x = 5.0f + tp.x;
        } else {
            pos.x = tp.x - 5.0f;
        }
        break;
    }
    return 0;
}

/* Play a positional sound effect: pan from the position relative to the camera. */
void fn_1_3B50(s32 seId, Vec pos, s32 vol, f32 minPan, f32 maxPan, s32 cam)
{
    Vec camPos;
    Vec camUp;
    Vec camTarget;
    Vec dir;
    Vec n;
    Mtx mtx;
    f32 pan;

    Hu3DCameraPosGet(cam, &camPos, &camUp, &camTarget);
    camTarget.y = camPos.y;
    PSVECSubtract(&pos, &camPos, &dir);
    dir.y = 0.0f;
    fn_1_2D88(&dir, &n);
    C_MTXLookAt(mtx, &camPos, &camUp, &camTarget);
    PSMTXMultVecSR(mtx, &n, &n);
    pan = 127.0f * (1.0f + n.x) / 2.0f;
    if (pan < minPan) {
        pan = minPan;
    } else if (pan > maxPan) {
        pan = maxPan;
    }
    HuAudFXPlayVolPan(seId, vol, pan);
}

void fn_1_BD00(register M717DARTS *self)
{
    if (fn_1_11828(&self->state)) {
        asm {
            mr r3, self
            addi r12, self, 0x10
            bl __ptmf_scall
            nop
        }
    }
}

void fn_1_BD48(M717DARTS *self)
{
    switch (MgSeqModeGet()) {
        case 5:
            M717_SETSTATE(self, lbl_1_data_558);
            break;
    }
}

void fn_1_BF5C(void) { }

static inline s32 M717GamePhaseGet(void)
{
    M717GAME *game = lbl_1_bss_0.game;

    return game->phase;
}

/* Darts states (data_50C, data_558): run the 5 dart states and update the models (ADF4); in MAIN phase 4 the
 * turn is also ended (all darts used, flag28) when the MgTimer runs out. */
void fn_1_BDB8(M717DARTS *self, s32 idx)
{
    fn_1_ADF4(self);
    if (M717GamePhaseGet() == 4 && lbl_1_bss_0.timer && MgTimerDoneCheck(lbl_1_bss_0.timer)) {
        self->used = 5;
        self->flag28 = 1;
    }
}

M717DARTS *fn_1_BF60(M717DARTS *self, s16 del)
{
    if (self) {
        if (del > 0) {
            fn_1_3E84(self);
        }
    }
    return self;
}

M717TARGETS *fn_1_BFAC(M717TARGETS *self, s16 *mdl)
{
    u8 *data;
    s32 i;

    fn_1_31C(&self->base, 0x65, 0, 0);
    self->base.vtbl = lbl_1_data_658;
    data = (u8 *)&self->mdl[0];
    __construct_array(data + 0x28, fn_1_C138, fn_1_C0E0, sizeof(M717TARGET), 4);
    memset(&self->mdl[0], 0, 0x268);
    for (i = 0; i < 9; i++) {
        self->mdl[i] = (s16)mdl[i];
    }
    fn_1_C1FC(self);
    return self;
}

M717TARGETS *fn_1_C07C(M717TARGETS *self, s16 del)
{
    if (self) {
        __destroy_arr((u8 *)self + 0x28, fn_1_C0E0, sizeof(M717TARGET), 4);
        if (del > 0) {
            fn_1_3E84(self);
        }
    }
    return self;
}

M717TARGET *fn_1_C0E0(M717TARGET *self, s16 del)
{
    if (self) {
        M724DtorNop((u8 *)self + 0x2C, 0);
        if (del > 0) {
            fn_1_3E84(self);
        }
    }
    return self;
}

M717TARGET *fn_1_C138(M717TARGET *self)
{
    memset(&self->body, 0, 4);
    return self;
}

M717TARGETS *fn_1_C174(M717TARGETS *self, s16 del)
{
    if (self) {
        self->base.vtbl = lbl_1_data_658;
        if (&self->mdl) {
            __destroy_arr(self->target, fn_1_C0E0, sizeof(M717TARGET), 4);
        }
        fn_1_3D4(&self->base, 0);
        if (del > 0) {
            fn_1_3E84(self);
        }
    }
    return self;
}

#pragma cplusplus on
extern "C" void fn_1_C1FC(M717TARGETS *self)
{
    Vec pos;
    u32 ids[4] = { 0x20, 0x40, 0x80, 0x100 };
    s16 a;
    s16 b;
    Vec *p;
    Vec *q;
    Vec *r;
    M717BODY *body;
    s32 i;

    a = self->mdl[0];
    Hu3DModelAttrReset(a, 1);
    Hu3DModelAttrSet(a, 0x40000002);
    Hu3DModelAttrReset(a, 0x40000001);
    Hu3DModelObjPosGet(a, lbl_1_data_614, &pos);
    self->mdlPoint = a;
    self->pointPos.x = pos.x;
    self->pointPos.y = pos.y;
    self->pointPos.z = pos.z;
    for (i = 0; i < 4; i++) {
        a = self->mdl[i + 1];
        b = self->mdl[i + 5];
        Hu3DModelAttrReset(a, 1);
        Hu3DModelAttrReset(b, 1);
        Hu3DModelAttrSet(a, 0x40000002);
        Hu3DModelAttrSet(b, 0x40000002);
        Hu3DModelAttrReset(a, 0x40000001);
        Hu3DModelAttrReset(b, 0x40000001);
        Hu3DMotionSpeedSet(b, lbl_1_rodata_127C[i]);
        Hu3DModelHookSet(b, lbl_1_data_5A4[i], a);
        Hu3DModelObjPosGet(a, lbl_1_data_5F8[i], &pos);
        self->target[i].mdl = a;
        self->target[i].mdl2 = b;
        M717VecCopy(&self->target[i].pos2, &pos);
        p = &self->target[i].pos2;
        q = p;
        r = q;
        M717VecCopy(&self->target[i].pos, r);
        body = &self->target[i].body;
        body->kind = 1;
        body->id = ids[i];
        body->shape = 3;
        body->mask = 0;
        body->hit = 0;
        body->end.x = lbl_1_rodata_128C[i];
        body->pos.x = pos.x;
        body->pos.y = pos.y;
        body->pos.z = pos.z;
        fn_1_D9C0(lbl_1_bss_0.list, body);
    }
    self->hit = -1;
    M717_SETSTATE(self, lbl_1_data_608);
}

#pragma cplusplus reset
void fn_1_C4F8(M717TARGETS *self)
{
    s32 i;
    s16 m;

    for (i = 0; i < 4; i++) {
        m = self->target[i].mdl2;
        Hu3DModelAttrReset(m, 0x40000002);
        self->target[i].step = 0;
    }
    self->unk2E = 0;
    self->hit = HuAudFXPlay(0x583);
}

/* Per frame target motion: every target runs a 9 step script (spin up, wait for the phase in unk2E, hook model
 * out, wait for the motion end, ...); unk2E is the phase of the whole wall, advanced here once all targets are
 * parked in a waiting step (done counts them). */
void fn_1_C584(M717TARGETS *self)
{
    Mtx mtx;
    Vec pos;
    Vec rot;
    s32 i;
    s16 a;
    s16 b;
    s32 done = 0;
    M717BODY *body;

    for (i = 0; i < 4; i++) {
        a = self->target[i].mdl;
        b = self->target[i].mdl2;
        body = &self->target[i].body;
        switch (self->target[i].step) {
            case 0:
                if (Hu3DMotionEndCheck(b)) {
                    Hu3DModelAttrSet(b, 0x40000004);
                    Hu3DModelAttrReset(b, 0x40000002);
                    self->target[i].step++;
                }
                break;
            case 1:
                if (Hu3DMotionEndCheck(b)) {
                    Hu3DModelAttrReset(b, 0x40000004);
                    if (self->unk2E == 1) {
                        Hu3DModelAttrSet(b, 0x40000002);
                        self->target[i].step++;
                    } else {
                        Hu3DModelAttrReset(b, 0x40000002);
                        self->target[i].step = 0;
                    }
                }
                break;
            case 2:
                if (self->unk2E == 2) {
                    self->target[i].step++;
                } else {
                    done++;
                }
                break;
            case 3:
                if (self->unk2E == 3) {
                    self->target[i].step++;
                }
                break;
            case 4:
                Hu3DModelAttrReset(a, 0x40000004);
                Hu3DModelAttrReset(a, 0x40000002);
                self->target[i].step++;
                break;
            case 5:
                if (Hu3DMotionEndCheck(a)) {
                    self->target[i].step++;
                }
                break;
            case 6:
                if (self->unk2E == 4) {
                    Hu3DModelAttrSet(a, 0x40000004);
                    Hu3DModelAttrReset(a, 0x40000002);
                    self->target[i].step++;
                } else {
                    done++;
                }
                break;
            case 7:
                if (Hu3DMotionEndCheck(a)) {
                    self->target[i].step++;
                }
                break;
            case 8:
                done++;
                break;
        }
        Hu3DMotionCalc(b);
        Hu3DModelObjPosGet(b, lbl_1_data_5F8[i], &pos);
        Hu3DMotionCalc(a);
        Hu3DModelObjMtxGet(a, lbl_1_data_5F8[i], mtx);
        Hu3DMtxRotGet(mtx, &rot);
        M717VecCopy(&self->target[i].pos2, &self->target[i].pos);
        M717VecCopy(&self->target[i].pos, &pos);
        M717VecCopy(&self->target[i].rot, &rot);
        body->pos.x = pos.x;
        body->pos.y = pos.y;
        body->pos.z = pos.z;
    }
    switch (self->unk2E) {
        case 1:
            if (done >= 4) {
                self->unk30 = 0;
                self->unk2E = 2;
                if (self->hit != -1) {
                    HuAudFXStop(self->hit);
                    self->hit = -1;
                }
            }
            break;
        case 2:
            if (self->unk30 >= 30) {
                self->unk2E = 3;
                HuAudFXPlay(0x584);
                self->unk30 = 0;
            } else {
                self->unk30++;
            }
            break;
        case 3:
            if (done >= 4) {
                if (self->unk30 >= 30) {
                    if (MgSeqModeGet() == 5) {
                        M717GAME *game = lbl_1_bss_0.game;
                        s16 p = game->micPlayer;
                        s16 q = p;

                        fn_1_AAC4(lbl_1_bss_0.darts, q);
                    } else {
                        fn_1_AAC4(lbl_1_bss_0.darts, 0);
                    }
                    self->unk2E = 4;
                    HuAudFXPlay(0x584);
                    self->unk30 = 0;
                } else {
                    self->unk30++;
                }
            }
            break;
        case 4:
            if (done >= 4) {
                if (self->unk30 >= 60) {
                    self->unk2E = 5;
                    self->unk30 = 0;
                } else {
                    self->unk30++;
                }
            }
            break;
    }
    a = self->mdlPoint;
    Hu3DModelObjPosGet(a, lbl_1_data_614, &pos);
    Hu3DModelObjMtxGet(a, lbl_1_data_614, mtx);
    Hu3DMtxRotGet(mtx, &rot);
    self->pointPos.x = pos.x;
    self->pointPos.y = pos.y;
    self->pointPos.z = pos.z;
    self->pointPos2.x = rot.x;
    self->pointPos2.y = rot.y;
    self->pointPos2.z = rot.z;
    if (self->unk280) {
        a = self->mdlPoint;
        Hu3DModelAttrReset(a, 0x40000004);
        Hu3DMotionTimeSet(a, 0.0f);
        Hu3DModelAttrReset(a, 0x40000002);
        self->unk280 = 0;
    }
}

/* Reset all darts to idle (hidden, back at the blowpipe) for the turn of `player`. */
void fn_1_AAC4(M717DARTS *self, s32 player)
{
    s16 mdl;
    M717BODY *body;
    s32 i;

    for (i = 0; i < 5; i++) {
        mdl = self->dart[i].mdl;
        Hu3DModelAttrSet(mdl, 1);
        Hu3DModelAttrSet(mdl, 0x40000002);
        M717VecCopy(&self->dart[i].pos, &self->pos);
        self->dart[i].stateNo = 0;
        M717_SETSTATE(&self->dart[i], lbl_1_data_528);
        PSMTXIdentity(self->dart[i].mtx);
        body = &self->dart[i].body;
        body->kind = 0;
    }
    self->unk1C = player;
    self->used = 0;
    self->flag28 = 0;
}

void fn_1_CB50(register M717TARGETS *self)
{
    if (fn_1_11828(&self->state)) {
        asm {
            mr r3, self
            addi r12, self, 0x10
            bl __ptmf_scall
            nop
        }
    }
}

void fn_1_CB98(M717TARGETS *self)
{
    fn_1_C584(self);
    switch (MgSeqModeGet()) {
        case 5:
            M717_SETSTATE(self, lbl_1_data_64C);
            break;
    }
}

void fn_1_CC10(M717TARGETS *self)
{
    fn_1_C584(self);
}

void fn_1_CC38(void) { }

M717MIC *fn_1_CC3C(M717MIC *self)
{
    fn_1_31C(&self->base, 0x6B, 0, 0);
    self->base.vtbl = lbl_1_data_6B0;
    memset(self->unk1C, 0, 0x10);
    fn_1_CD38(self);
    return self;
}

M717MIC *fn_1_CCA0(M717MIC *self, s16 del)
{
    s32 i;

    if (self) {
        self->base.vtbl = lbl_1_data_6B0;
        HuMCSessionClose();
        for (i = 0; i < 2; i++) {
            HuMCContextKill(self->ctx[i]);
        }
        HuMCClose();
        fn_1_3D4(&self->base, 0);
        if (del > 0) {
            fn_1_3E84(self);
        }
    }
    return self;
}

void fn_1_CD38(M717MIC *self)
{
    char *names[2] = { lbl_1_data_668, lbl_1_data_678 };
    s32 i;

    HuMCInit(0);
    for (i = 0; i < 2; i++) {
        self->ctx[i] = HuMCContextCreate(names[i]);
    }
    M717_SETSTATE(self, lbl_1_data_68C);
}

void fn_1_CDF0(M717MIC *self, s32 player, s32 listen)
{
    M717MICLISTEN tbl[2] = { { fn_1_D040, 0x2D0029, 1, -10001.0f, -10003.0f }, { fn_1_CFAC, 0x2D0004, 1, -10000.0f, -10002.0f } };
    s32 padNo;
    s32 sel;

    if (GwPlayerConf[player].iscom == 0) {
        if (self->listening) {
            fn_1_CF64(self);
        }
        padNo = GwPlayerConf[player].padNo;
        HuMCSelWinCreate(tbl[listen].x, tbl[listen].y);
        HuMCSessionSet((s16)padNo);
        HuMCListenerCreate(self->ctx[listen], tbl[listen].cb, (u8)padNo);
        sel = HuMCSelWinItemSet(tbl[listen].base, (s16)tbl[listen].count, (s16)padNo);
        HuWinPriSet((s16)sel, 0x14);
        self->unk24 = (s16)player;
        self->unk26 = (s16)padNo;
        self->listening = 1;
    }
}

/* Kill the mic select window and listener of the current player. */
void fn_1_CF64(M717MIC *self)
{
    if (self->listening) {
        HuMCSelWinKill();
        HuMCResponseGet();
        HuMCListenerKill();
        self->listening = 0;
    }
}

/* Words mic callback: word 0 gives the player whose turn it is (game->micPlayer) a throw. */
void fn_1_CFAC(MCResponse_s *response)
{
    M717GAME *game;
    s16 c;
    s16 a;
    s16 b;

    if (response->status != 0 || response->count == 0) {
        return;
    }
    switch (response->result[0]) {
        case 0:
            game = lbl_1_bss_0.game;
            a = game->micPlayer;
            b = a;
            c = b;
            fn_1_7A68(lbl_1_bss_0.players[c]);
            break;
    }
}

/* Mic response callback: a clear "yes" (score >= 3000, word 0) lets the game advance. */
void fn_1_D040(MCResponse_s *response)
{
    M717GAME *game;

    if (response->status != 0 || response->count == 0) {
        return;
    }
    if (response->score >= 3000) {
        switch (response->result[0]) {
            case 0:
                game = lbl_1_bss_0.game;
                game->micDone = 1;
                break;
        }
    }
}

void fn_1_D0A4(register M717MIC *self)
{
    if (fn_1_11828(&self->state)) {
        asm {
            mr r3, self
            addi r12, self, 0x10
            bl __ptmf_scall
            nop
        }
    }
}

void fn_1_D0EC(M717MIC *self)
{
    switch (MgSeqModeGet()) {
        case 5:
            M717_SETSTATE(self, lbl_1_data_698);
            break;
    }
}

void fn_1_D15C(M717MIC *self)
{
    if (MgSeqModeGet() == 6) {
        M717_SETSTATE(self, lbl_1_data_6A4);
    }
}

void fn_1_D1C8(M717MIC *self) { }

/* Circle overlap test on the XZ plane between two objects (position = trans, radius = rot.x). */
u8 fn_1_D1CC(M717BODY *a, M717BODY *b)
{
    Vec pa = a->pos;
    Vec pb = b->pos;
    Vec d;
    f32 ra;
    f32 rb;

    pa.y = 0.0f;
    pb.y = 0.0f;
    ra = a->end.x;
    rb = b->end.x;
    PSVECSubtract(&pa, &pb, &d);
    if (PSVECMag(&d) > ra + rb) {
        return 0;
    }
    return 1;
}

/* Circle overlap test on the XZ plane between two objects (position = trans, radius = rot.x). */
u8 fn_1_D2A8(M717BODY *a, M717BODY *b)
{
    Vec pa = a->pos;
    Vec pb = b->pos;
    Vec d;
    f32 ra;
    f32 rb;

    pa.z = 0.0f;
    pb.z = 0.0f;
    ra = a->end.x;
    rb = b->end.x;
    PSVECSubtract(&pa, &pb, &d);
    if (PSVECMag(&d) > ra + rb) {
        return 0;
    }
    return 1;
}

/* Sphere overlap test between two objects (position = trans, radius = rot.x). */
u8 fn_1_D384(M717BODY *a, M717BODY *b)
{
    Vec pa = a->pos;
    Vec pb = b->pos;
    Vec d;
    f32 ra = a->end.x;
    f32 rb = b->end.x;

    PSVECSubtract(&pa, &pb, &d);
    if (PSVECMag(&d) > ra + rb) {
        return 0;
    }
    return 1;
}

/* Circle test plus a height test: TRUE when `a` is not above `b`. */
u8 fn_1_D440(M717BODY *a, M717BODY *b)
{
    f32 top;
    f32 diff;

    if (!fn_1_D564(a, b)) {
        return 0;
    }
    top = a->pos.y - a->end.x;
    diff = top - b->pos.y;
    if (0.0f < diff) {
        return 0;
    }
    return 1;
}

static inline f32 fn_1_AbsF(f32 x)
{
    return fabs(x);
}

/* Point in circle test: is p inside the circle of body b (XZ plane)? */
u8 fn_1_D4E8(Vec *p, M717BODY *b)
{
    f32 dx = p->x - b->pos.x;
    f32 dz = p->z - b->pos.z;
    f32 r = b->end.x;

    if (dx * dx + dz * dz > r * r) {
        return 0;
    }
    return 1;
}

/* Wall segment b against circle a (XZ plane): either end inside the circle, or the foot of the
   perpendicular from the circle center lies within the segment box and the circle reaches the wall. */
#pragma inline_max_size(60)
u8 fn_1_D564(M717BODY *a, M717BODY *b)
{
    f32 cross;
    f32 dist;
    Vec seg;
    Vec ap;
    Vec n;
    Vec nn;
    Vec d;
    Vec hit;

    if (fn_1_D4E8(&b->pos, a)) {
        return 1;
    }
    if (fn_1_D4E8(&b->end, a)) {
        return 1;
    }
    cross = 0.0f;
    seg.x = seg.y = seg.z = 0.0f;
    ap.x = ap.y = ap.z = 0.0f;
    n.x = n.y = n.z = 0.0f;
    nn.x = nn.y = nn.z = 0.0f;
    d.x = d.y = d.z = 0.0f;
    hit.x = hit.y = hit.z = 0.0f;
    seg.x = b->end.x - b->pos.x;
    seg.z = b->end.z - b->pos.z;
    ap.x = a->pos.x - b->pos.x;
    ap.z = a->pos.z - b->pos.z;
    cross = seg.x * ap.z + seg.z * ap.x;
    if (cross == 0.0f) {
        hit.x = a->pos.x;
        hit.z = a->pos.z;
    } else {
        n.x = seg.z * cross;
        n.z = -(seg.x * cross);
        fn_1_2D88(&n, &nn);
        d.x = b->pos.x - a->pos.x;
        d.z = b->pos.z - a->pos.z;
        dist = fn_1_AbsF(nn.x * d.x + nn.z * d.z);
        if (dist > a->end.x) {
            return 0;
        }
        hit.x = a->pos.x + nn.x * dist;
        hit.z = a->pos.z + nn.z * dist;
    }
    if (b->pos.x < hit.x && hit.x < b->end.x) {
        return 1;
    }
    if (b->end.x < hit.x && hit.x < b->pos.x) {
        return 1;
    }
    if (b->pos.z < hit.z && hit.z < b->end.z) {
        return 1;
    }
    if (b->end.z < hit.z && hit.z < b->pos.z) {
        return 1;
    }
    return 0;
}
#pragma inline_max_size(512)

M717LIST *fn_1_D984(M717LIST *self)
{
    memset(self, 0, sizeof(M717LIST));
    return self;
}

/* Add a body to the first free slot; returns the slot or -1. */
#pragma dont_inline on
s16 fn_1_D9C0(M717LIST *self, M717BODY *body)
{
    s32 i;

    for (i = 0; i < 30; i++) {
        if (!self->list[i]) {
            break;
        }
    }
    if (i >= 30) {
        return -1;
    }
    self->list[i] = body;
    return i;
}
#pragma dont_inline reset

void fn_1_DA14(M717LIST *self, s16 idx)
{
    if (idx < 0 || idx >= 30) {
        return;
    }
    self->list[idx] = NULL;
}

/* Body list collision pass: clears hit / block, then tests every pair that is allowed to collide. */
void fn_1_DA44(M717LIST *self)
{
    s32 i;
    s32 j;
    M717BODY *a;
    M717BODY *b;

    for (i = 0; i < 30; i++) {
        if (self->list[i]) {
            self->list[i]->block = 0;
            self->list[i]->hit = 0;
        }
    }
    for (i = 0; i < 30; i++) {
        a = self->list[i];
        if (!a || !a->kind || !a->mask) {
            continue;
        }
        for (j = 0; j < 30; j++) {
            b = self->list[j];
            if (!b || (a->block & b->id) || !b->kind || i == j || !(a->mask & b->id)) {
                continue;
            }
            switch (a->shape) {
                case 0:
                    switch (b->shape) {
                        case 0:
                            if (fn_1_D384(a, b) == 1) {
                                a->hit |= b->id;
                                b->hit |= a->id;
                            }
                            break;
                        case 1:
                            if (fn_1_D440(a, b) == 1) {
                                a->hit |= b->id;
                                b->hit |= a->id;
                            }
                            break;
                        case 2:
                            if (fn_1_D1CC(a, b) == 1) {
                                a->hit |= b->id;
                                b->hit |= a->id;
                            }
                            break;
                        case 3:
                            if (fn_1_D2A8(a, b) == 1) {
                                a->hit |= b->id;
                                b->hit |= a->id;
                            }
                            break;
                    }
                    break;
                case 2:
                    switch (b->shape) {
                        case 2:
                            if (fn_1_D1CC(a, b) == 1) {
                                a->hit |= b->id;
                                b->hit |= a->id;
                            }
                            break;
                    }
                    break;
                case 3:
                    switch (b->shape) {
                        case 3:
                            if (fn_1_D2A8(a, b) == 1) {
                                a->hit |= b->id;
                                b->hit |= a->id;
                            }
                            break;
                    }
                    break;
            }
            a->block |= b->id;
            b->block |= a->id;
        }
    }
}

M717COURSE *fn_1_E0A0(M717COURSE *self)
{
    memset(self, 0, sizeof(M717COURSE));
    return self;
}

M717COURSE *fn_1_E0DC(M717COURSE *self, s16 del)
{
    if (self) {
        if (del > 0) {
            fn_1_3E84(self);
        }
    }
    return self;
}

/* Build the per-segment table and the course center. */
void fn_1_E128(M717COURSE *self, M717SEG *seg, s32 count)
{
    M717SEGENT *ent = self->ent;
    Vec sum;
    Vec mid;
    s32 i;

    sum.x = sum.y = sum.z = 0.0f;
    self->segs = seg;
    self->count = count;
    for (i = 0; i < count && i < 20; i++, ent++, seg++) {
        ent->seg = seg;
        ent->d.x = seg->a.x - seg->b.x;
        ent->d.z = seg->a.z - seg->b.z;
        ent->lenSq = ent->d.x * ent->d.x + ent->d.z * ent->d.z;
        mid.x = (seg->a.x + seg->b.x) / 2.0f;
        mid.y = 0.0f;
        mid.z = (seg->a.z + seg->b.z) / 2.0f;
        sum.x += mid.x;
        sum.z += mid.z;
    }
    self->center.x = sum.x / self->count;
    self->center.y = 0.0f;
    self->center.z = sum.z / self->count;
}

#pragma inline_max_size(60)
void fn_1_E420(M717COURSE *self, s32 obj, s32 seg)
{
    M717CBODY *body = self->slot[obj];
    M717SEGENT *ent = &self->ent[seg];
    M717SEG *wall = ent->seg;
    Vec d = ent->d;
    Vec foot;
    Vec toBody;
    Vec toFoot;
    Vec nrm;
    Vec center;
    f32 lenSq;
    f32 t;
    f32 distBody;
    f32 distFoot;
    f32 q;
    f32 numer;
    f32 dist;

    foot.x = foot.y = foot.z = 0.0f;
    lenSq = ent->lenSq;
    numer = -1.0f * (d.x * (wall->a.x - body->pos->x) + d.z * (wall->a.z - body->pos->z));
    if (lenSq) {
        q = numer / lenSq;
    } else {
        q = 0.0f;
    }
    t = q;
    foot.x = wall->a.x + d.x * t;
    foot.z = wall->a.z + d.z * t;
    d.x = body->pos->x - foot.x;
    d.z = body->pos->z - foot.z;
    dist = fn_1_31B0(d.x, d.z);
    if (dist < body->radius) {
        center = self->center;
        toBody.x = center.x - body->pos->x;
        toBody.y = 0.0f;
        toBody.z = center.z - body->pos->z;
        distBody = fn_1_31B0(toBody.x, toBody.z);
        toFoot.x = center.x - foot.x;
        toFoot.y = 0.0f;
        toFoot.z = center.z - foot.z;
        distFoot = fn_1_31B0(toFoot.x, toFoot.z);
        if (distBody < distFoot) {
            body->push.x = d.x;
            body->push.z = d.z;
        } else if (distBody > distFoot) {
            body->push.x = d.x = -d.x;
            body->push.z = d.z = -d.z;
        } else {
            if (toFoot.x < 0.0f) {
                body->push.x = d.x = -fn_1_AbsF(ent->d.z);
            } else {
                body->push.x = d.x = fn_1_AbsF(ent->d.z);
            }
            if (toFoot.z < 0.0f) {
                body->push.z = d.z = -fn_1_AbsF(ent->d.x);
            } else {
                body->push.z = d.z = fn_1_AbsF(ent->d.x);
            }
        }
        fn_1_2D88(&d, &nrm);
        body->pos->x = foot.x + nrm.x * body->radius;
        body->pos->z = foot.z + nrm.z * body->radius;
        body->id = seg;
    }
}
#pragma inline_max_size(512)

s16 fn_1_E2B8(M717COURSE *self, void *item)
{
    s32 i;

    for (i = 0; i < 10; i++) {
        if (!self->slot[i]) {
            break;
        }
    }
    if (i < 10) {
        self->slot[i] = item;
    } else {
        return -1;
    }
    return i;
}

void fn_1_E318(M717COURSE *self, s16 idx)
{
    if (idx < 0 || idx >= 10) {
        return;
    }
    self->slot[idx] = NULL;
}

/* Per-frame course update: for every registered solid body, test it against every wall segment. */
void fn_1_E34C(M717COURSE *self)
{
    s32 i;
    s32 j;

    for (i = 0; i < 10; i++) {
        if (self->slot[i]) {
            ((M717CBODY *)self->slot[i])->prev = ((M717CBODY *)self->slot[i])->id;
            ((M717CBODY *)self->slot[i])->id = -1;
            if (((M717CBODY *)self->slot[i])->kind == 1) {
                for (j = 0; j < self->count; j++) {
                    fn_1_E420(self, i, j);
                }
            }
        }
    }
}

M717NPC *fn_1_E878(M717NPC *self, s32 charNo, s16 *mdl)
{
    s32 i;

    fn_1_31C(&self->base, 0x67, 0, 0);
    self->base.vtbl = lbl_1_data_7EC;
    memset(&self->mdl, 0, 0x44);
    self->mdl = charNo;
    for (i = 0; i < 7; i++) {
        self->mot[i] = (s16)mdl[i];
    }
    self->curMot = 7;
    fn_1_E998(self);
    return self;
}

M717NPC *fn_1_E934(M717NPC *self, s16 del)
{
    if (self) {
        self->base.vtbl = lbl_1_data_7EC;
        fn_1_3D4(&self->base, 0);
        if (del > 0) {
            fn_1_3E84(self);
        }
    }
    return self;
}

void fn_1_E998(M717NPC *self)
{
    Vec pos;
    M717GAME *game;
    s16 mdl;
    s16 raw;
    s16 mdlTmp;
    s32 i;

    Hu3DModelAttrReset(self->mdl, 1);
    Hu3DModelAttrSet(self->mdl, 0x40000001);
    Hu3DModelLayerSet(self->mdl, 0);
    Hu3DModelShadowSet(self->mdl);
    Hu3DModelPosGet(self->mdl, &pos);
    self->pos.x = pos.x;
    self->pos.y = pos.y;
    self->pos.z = pos.z;
    self->hookMdl = -1;
    self->hookIdx = -1;
    game = lbl_1_bss_0.game;
    raw = game->base.obj->mdlId[1];
    mdlTmp = raw;
    mdl = mdlTmp;
    for (i = 0; i < 6; i++) {
        if (lbl_1_data_6F0[i]) {
            Hu3DModelObjPosGet(mdl, lbl_1_data_6F0[i], &pos);
            lbl_1_data_708[i].x = pos.x;
            lbl_1_data_708[i].y = pos.y;
            lbl_1_data_708[i].z = pos.z;
        }
    }
    M717_SETSTATE(self, lbl_1_data_750);
}

/* Switch the npc motion (unless it is playing and not forced); `attr` is or-ed into the motion attributes. */
void fn_1_EB1C(M717NPC *self, u32 motion, u8 force, u8 noLoop, f32 shift, u32 attr)
{
    if (self->curMot == motion && !force) {
        return;
    }
    Hu3DModelAttrSet(self->mdl, 0x40000002);
    Hu3DMotionShiftSet(self->mdl, motion, 0.0f, shift, attr | (!noLoop ? 0x40000001 : 0));
    self->curMot = motion;
}

/* Put prop `idx` (rodata_12F8) on the item hook of the hand, replacing the previous one. */
static inline s16 M717GameMdlIdGet(s32 no)
{
    M717GAME *game = lbl_1_bss_0.game;

    return game->base.obj->mdlId[no];
}

void fn_1_EF80(M717NPC *self, s32 idx)
{
    s16 hook = self->hookMdl;

    if (idx == self->hookIdx) {
        return;
    }
    if (hook != -1) {
        Hu3DModelHookReset(self->mdl);
        Hu3DModelAttrSet(hook, 1);
        self->hookMdl = -1;
        self->hookIdx = -1;
    }
    hook = M717GameMdlIdGet(lbl_1_rodata_12F8[idx]);
    Hu3DModelAttrReset(hook, 1);
    Hu3DModelHookSet(self->mdl, lbl_1_data_75C, hook);
    self->hookMdl = hook;
    self->hookIdx = idx;
}

/* Take the prop off the hook and puff a smoke effect at the hand. */
void fn_1_F054(M717NPC *self)
{
    Vec pos;
    s16 hook = self->hookMdl;

    if (hook != -1) {
        Hu3DModelHookReset(self->mdl);
        Hu3DModelAttrSet(hook, 1);
        self->hookMdl = -1;
        self->hookIdx = -1;
    }
    Hu3DModelObjPosGet(self->mdl, lbl_1_data_75C, &pos);
    pos.z += 120.0f;
    pos.y += 60.0f;
    CharEffectSmokeCreateScale(1, &pos, 1.0f);
}

void fn_1_F114(M717NPC *self)
{
    memset(&self->stepIdx, 0, 0x18);
}

/* Run the npc step script: same scheme as fn_1_7CAC (runs the current step through the PMF table, advances when it
 * reports 1, switches the motion of the step). Returns 1 when all steps are done. */
#pragma cplusplus on
extern "C" u8 fn_1_F148(M717NPC *self, const M717STEP *steps, s32 count)
{
    M717PMF tbl[9] = { 0 };
    s32 idx;
    const M717STEP *step;

    tbl[0] = lbl_1_data_768;
    tbl[1] = lbl_1_data_774;
    tbl[2] = lbl_1_data_780;
    tbl[3] = lbl_1_data_78C;
    tbl[4] = lbl_1_data_798;
    tbl[5] = lbl_1_data_7A4;
    tbl[6] = lbl_1_data_7B0;
    tbl[7] = lbl_1_data_7BC;
    tbl[8] = lbl_1_data_7C8;
    idx = self->stepIdx;
    step = &steps[idx];
    if (idx >= count) {
        return 1;
    }
    self->step = tbl[step->cmd];
    if (M717_PMF_CALL(self, self->step, M717StepFn)(step) == 1) {
        self->stepFrame = 0;
        idx++;
    }
    self->stepIdx = idx;
    if (step->motion != -1) {
        fn_1_EB1C(self, self->mot[step->motion], 0, 0, 4.0f, 0);
    }
    if (idx >= count) {
        return 1;
    }
    return 0;
}
#pragma cplusplus reset


/* Npc script step 2: turn to the angle in step->arg, 3 degrees per frame (same code as fn_1_7840). */
s32 fn_1_FB40(M717NPC *self, M717STEP *step)
{
    f32 stepAng = 3.0f;
    f32 rot = self->rotY;
    f32 diff;
    f32 absd;
    s32 done;

    diff = step->arg - rot;
    absd = fabsf(diff);
    done = 0;
    if (absd > 180.0f) {
        absd = 360.0f - absd;
        if (diff > 0.0f) {
            absd *= -1.0f;
        }
        diff = absd;
    }
    if (diff > 0.0f) {
        diff -= stepAng;
        if (diff < 0.0f) {
            rot = step->arg;
            done = 1;
        } else {
            rot += stepAng;
        }
    } else {
        diff += stepAng;
        if (diff > 0.0f) {
            rot = step->arg;
            done = 1;
        } else {
            rot -= stepAng;
        }
    }
    fn_1_2F38(&rot);
    Hu3DModelRotSet(self->mdl, 0.0f, rot, 0.0f);
    self->rotY = rot;
    return done;
}

/* Wait step of the npc script: done after count frames. */
s32 fn_1_FD00(M717NPC *self, M717STEP *step)
{
    if (++self->stepFrame >= step->count) {
        return 1;
    }
    return 0;
}

s32 fn_1_FD28(M717NPC *self, M717STEP *step)
{
    M717GAME *game = lbl_1_bss_0.game;
    s16 c;
    s16 a = game->base.obj->mdlId[6];
    s16 b = a;

    c = b;
    Hu3DModelAttrReset(c, 0x40000002);
    HuAudFXPlay(0x57F);
    return 1;
}

/* Npc script step 5: switch to the motion mot[5] (no loop) on the first frame, done after count frames. */
s32 fn_1_FDA0(M717NPC *self, M717STEP *step)
{
    if (self->stepFrame == 0) {
        Hu3DModelAttrReset(self->mdl, 0x40000001);
        fn_1_EB1C(self, self->mot[5], 1, 1, 4.0f, 0x40000004);
    }
    if (++self->stepFrame >= step->count) {
        return 1;
    }
    return 0;
}

/* Npc script step 6: put prop `count` on the hook and puff smoke at the hand. */
s32 fn_1_FE70(M717NPC *self, M717STEP *step)
{
    Vec pos;
    s32 idx = step->count;
    s16 hook = self->hookMdl;
    M717GAME *game;
    s32 m;
    s16 a;
    s16 b;

    if (idx != self->hookIdx) {
        if (hook != -1) {
            Hu3DModelHookReset(self->mdl);
            Hu3DModelAttrSet(hook, 1);
            self->hookMdl = -1;
            self->hookIdx = -1;
        }
        m = lbl_1_rodata_12F8[idx];
        game = lbl_1_bss_0.game;
        a = game->base.obj->mdlId[m];
        b = a;
        hook = b;
        Hu3DModelAttrReset(hook, 1);
        Hu3DModelHookSet(self->mdl, lbl_1_data_75C, hook);
        self->hookMdl = hook;
        self->hookIdx = idx;
    }
    Hu3DModelObjPosGet(self->mdl, lbl_1_data_75C, &pos);
    pos.z += 120.0f;
    pos.y += 60.0f;
    CharEffectSmokeCreateScale(1, &pos, 1.0f);
    return 1;
}

/* Npc script step 7: wait for the motion end, then hang the prop of the next player (micPlayer + 5) on the hook. */
s32 fn_1_FFA8(M717NPC *self, M717STEP *step)
{
    s16 hook;
    s16 idx;
    M717GAME *game;
    M717GAME *game2;
    s32 m;
    s16 a;
    s16 b;
    s16 a2;
    s16 b2;

    if (Hu3DMotionEndCheck(self->mdl)) {
        game = lbl_1_bss_0.game;
        a = game->micPlayer;
        b = a;
        idx = b + 5;
        hook = self->hookMdl;
        if (idx != self->hookIdx) {
            if (hook != -1) {
                Hu3DModelHookReset(self->mdl);
                Hu3DModelAttrSet(hook, 1);
                self->hookMdl = -1;
                self->hookIdx = -1;
            }
            m = lbl_1_rodata_12F8[idx];
            game2 = lbl_1_bss_0.game;
            a2 = game2->base.obj->mdlId[m];
            b2 = a2;
            hook = b2;
            Hu3DModelAttrReset(hook, 1);
            Hu3DModelHookSet(self->mdl, lbl_1_data_75C, hook);
            self->hookMdl = hook;
            self->hookIdx = idx;
        }
        Hu3DModelAttrReset(self->mdl, 0x40000004);
        Hu3DModelAttrReset(self->mdl, 0x40000002);
        HuAudFXPlay(0x582);
        return 1;
    }
    return 0;
}

/* Tell the players that the npc finished its intro. */
s32 fn_1_100E4(M717NPC *self, M717STEP *step)
{
    M717GAME *game = lbl_1_bss_0.game;

    game->flags |= (u16)0x10;
    return 1;
}

void fn_1_10114(register M717NPC *self)
{
    if (fn_1_11828(&self->state)) {
        asm {
            mr r3, self
            addi r12, self, 0x10
            bl __ptmf_scall
            nop
        }
    }
}

/* Npc state in FADEIN: runs the 14 step intro script rodata_130C; MAIN switches to the throw state. */
void fn_1_1015C(M717NPC *self)
{
    switch (MgSeqModeGet()) {
        case 2:
            switch (self->unk40) {
                case 0:
                    fn_1_F114(self);
                    self->unk40++;
                    break;
                case 1:
                    if (fn_1_F148(self, lbl_1_rodata_130C, 14)) {
                        self->unk40++;
                    }
                    break;
            }
            break;
        case 5:
            self->unk40 = 0;
            M717_SETSTATE(self, lbl_1_data_7D4);
            break;
    }
}


static inline s32 M717NpcPhaseGet(void)
{
    M717GAME *g = lbl_1_bss_0.game;

    return g->phase;
}

static inline s32 M717DartsUsedGet(void)
{
    M717DARTS *d = lbl_1_bss_0.darts;

    return d->used;
}

static inline s16 M717MicPlayerGet(void)
{
    M717GAME *g = lbl_1_bss_0.game;

    return g->micPlayer;
}

/* Npc throw state (MAIN): shows the darts left as props on the hook while the players throw. Sub state unk40:
 * 0 wait for MAIN phase 3 (the turn started), 1 wait for the pose motion end then hang the prop of the dart that
 * is next (4 - used), 2 follow the number of darts left, 3 wait for phase 5 and loop to the next player.
 * The code after the switch is leftover debug: pad 4 (A / B) cycles through the 7 npc motions. */
void fn_1_10494(M717NPC *self)
{
    s16 mdl = self->mdl;
    s16 sel;

    switch (self->unk40) {
        case 0:
            if (M717NpcPhaseGet() == 3) {
                Hu3DMotionTimeSet(mdl, 0.0f);
                Hu3DModelAttrSet(mdl, 0x40000004);
                Hu3DModelAttrReset(mdl, 0x40000002);
                self->unk40++;
            }
            break;
        case 1:
            if (Hu3DMotionEndCheck(mdl)) {
                s32 left = 4 - M717DartsUsedGet();


                if (left >= 0) {
                    fn_1_EF80(self, left);
                    Hu3DModelAttrReset(mdl, 0x40000004);
                    Hu3DModelAttrReset(mdl, 0x40000002);
                    HuAudFXPlay(0x582);
                    self->unk40++;
                } else {
                    self->unk40 = 3;
                }
            }
            break;
        case 2: {
            s32 left = 4 - M717DartsUsedGet();


            if (left >= 0) {
                if (self->hookIdx != left) {
                    Hu3DModelAttrSet(mdl, 0x40000004);
                    Hu3DModelAttrReset(mdl, 0x40000002);
                    self->unk40 = 1;
                }
            } else {
                Hu3DModelAttrSet(mdl, 0x40000004);
                Hu3DModelAttrReset(mdl, 0x40000002);
                self->unk40++;
            }
            break;
        }
        case 3:
            if (M717NpcPhaseGet() == 5) {
                if (M717MicPlayerGet() >= 4) {
                    self->unk40++;
                } else {
                    self->unk40 = 0;
                }
            }
            break;
    }
    sel = self->unk5C;
    sel = ((HuPadBtnDown[3] & 2) ? 1 : 0) + ((HuPadBtnDown[3] & 1) ? 6 : 0) + sel;
    sel = sel % 7;
    if (sel != self->unk5C) {
        fn_1_EB1C(self, self->mot[sel], 1, 0, 4.0f, 0);
        self->unk5C = sel;
    }
    if (MgSeqModeGet() == 6) {
        self->unk40 = 0;
        M717_SETSTATE(self, lbl_1_data_7E0);
    }
}

/* Npc state in FINISH / PREWIN / the result: hook cleared and smoke in mode 6 and 7, winner or loser pose in 8. */
void fn_1_108C8(M717NPC *self)
{
    s32 frame = MgSeqFrameNoGet();
    s16 hook;
    u8 nobody;
    s32 i;
    Vec pos;

    switch (MgSeqModeGet()) {
        case 6:
        case 7:
            switch (self->unk40) {
                case 0:
                    fn_1_F054(self);
                    fn_1_EB1C(self, self->mot[0], 1, 0, 4.0f, 0);
                    self->unk40++;
                    break;
            }
            break;
        case 8:
            if (frame == 0) {
                nobody = 1;
                for (i = 0; i < 4; i++) {
                    if (M717GameWinnerGet(i)) {
                        nobody = 0;
                        break;
                    }
                }
                if (!nobody) {
                    fn_1_EB1C(self, self->mot[3], 1, 1, 4.0f, 0);
                } else {
                    fn_1_EB1C(self, self->mot[4], 1, 1, 4.0f, 0);
                }
            }
            break;
    }
}


void fn_1_10B14(void) { }

M717PART *fn_1_10B18(M717PART *self)
{
    fn_1_31C(&self->base, 0x69, 0, 0);
    self->base.vtbl = lbl_1_data_7F8;
    memset(&self->anim, 0, 0x14);
    fn_1_10C20(self);
    return self;
}

void fn_1_10F94(void) { }

/* Pointer to member function helpers. */
/* __ptmf_test: is a member function pointer set. */
asm s32 fn_1_11828(M717PMF *pmf)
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

M717PART *fn_1_10B7C(M717PART *self, s16 del)
{
    s32 i;

    if (self) {
        self->base.vtbl = lbl_1_data_7F8;
        for (i = 0; i < 2; i++) {
            self->part[i].particle->work = NULL;
            Hu3DModelKill(self->part[i].mdl);
        }
        fn_1_3D4(&self->base, 0);
        if (del > 0) {
            fn_1_3E84(self);
        }
    }
    return self;
}

static inline ANIMDATA *fn_1_GameAnimGet(void)
{
    M717GAME *game = lbl_1_bss_0.game;

    return game->anim[0];
}

void fn_1_10C20(M717PART *self)
{
    s32 i;
    s16 id;
    HU3D_PARTICLE *part;

    self->anim = fn_1_GameAnimGet();
    for (i = 0; i < 2; i++) {
        id = Hu3DParticleCreate(self->anim, 0x400);
        part = Hu3DData[id].hookData;
        part->work = self;
        Hu3DModelPosSet(id, 0.0f, 0.0f, 0.0f);
        Hu3DModelLayerSet(id, 5);
        Hu3DModelCameraSet(id, 1);
        Hu3DParticleScaleSet(id, 0.0f);
        Hu3DParticleTPLvlSet(id, 0.0f);
        switch (i) {
            case 0:
                Hu3DParticleBlendModeSet(id, 1);
                Hu3DParticleHookSet(id, fn_1_10F98);
                break;
            case 1:
                Hu3DParticleBlendModeSet(id, 0);
                Hu3DParticleHookSet(id, fn_1_113E0);
                break;
        }
        self->part[i].mdl = id;
        self->part[i].particle = part;
    }
}

#pragma optimization_level 0
/* Spawn a particle in each of the two layers at pos with velocity vel (scale of the sparkle in `scale`). */
void fn_1_10D84(M717PART *self, Vec pos, Vec vel, f32 scale)
{
    f32 rate[2] = { 1.0f, 0.5f };
    HU3D_PARTICLE_DATA *d;
    s32 idx;
    s32 i;
    s32 n;
    f32 sc;

    for (i = 0; i < 2; i++) {
        d = self->part[i].particle->data;
        idx = self->part[i].idx;
        n = idx;
        while (n > 0) {
            d++;
            n--;
        }
        sc = scale * rate[i];
        d->pos.x = pos.x;
        d->pos.y = pos.y;
        d->pos.z = pos.z;
        d->vel.x = vel.x;
        d->vel.y = vel.y;
        d->vel.z = vel.z;
        d->scale = (1.2f * sc - 0.8f * sc) * frandf() + 0.8f * sc;
        d->time = (u32)frand() % 3 + i * 3;
        d->parManId = 0;
        d->color.r = lbl_1_rodata_14D8[d->time].from[0];
        d->color.g = lbl_1_rodata_14D8[d->time].from[1];
        d->color.b = lbl_1_rodata_14D8[d->time].from[2];
        d->color.a = lbl_1_rodata_14D8[d->time].from[3];
        d->speedDecay = pos.x;
        d->scaleBase = d->scale;
        idx++;
        idx &= 0x3FF;
        self->part[i].idx = idx;
    }
}
#pragma optimization_level reset


/* __ptmf_cmpr: returns 0 when adj, vtIdx and fn all match. */
asm s32 fn_1_11858(M717PMF *a, M717PMF *b)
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

/* Member call thunks. */
asm void fn_1_11894(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r3, r3, r0
    blt lbl_1894
    lwzx r12, r3, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r3, r3, r0
lbl_1894:
    mtctr r12
    bctr
}

asm void fn_1_118C8(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r4, r4, r0
    blt lbl_18F4
    lwzx r12, r4, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r4, r4, r0
lbl_18F4:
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
    blt lbl_191C
    lwzx r12, r3, r12
    lwzx r12, r12, r11
lbl_191C:
    mtctr r12
    bctr
}

asm void fn_1_11924(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r4, r4, r0
    cmpwi r11, 0
    blt lbl_1944
    lwzx r12, r4, r12
    lwzx r12, r12, r11
lbl_1944:
    mtctr r12
    bctr
}

/* Binds a ptmf to an object adjustment. */
M717PMF *fn_1_1194C(s32 adj, M717PMF *src, M717PMF *dst)
{
    dst->adj = src->adj + adj;
    dst->vtIdx = src->vtIdx;
    dst->fn = src->fn;
    return dst;
}
