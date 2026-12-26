#include "dolphin.h"
#include "game/hsfex.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/mgseq.h"
#include "game/mgactor.h"
#include "game/misc.h"
#include "game/frand.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/mgtimer.h"


typedef void (*M724VFUNC)(void *self);
/* Header shared by every game object (36C ctor, 424 dtor, 4D0 om callback). */
typedef struct M724Base_s {
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 */ M724VFUNC *vtbl; /* [2] = update */
    /* 0x08 */ s16 prio;
    /* 0x0A */ u16 mdlcnt;
    /* 0x0C */ u16 mtncnt;
} M724BASE; /* size 0x10 */

/* Member function pointer (the module is C++ compiled): this adjust, vtable index or -1, function. */
typedef struct M724Pmf_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx; /* -1 for a plain (non virtual) function */
    /* 0x08 */ void *fn;
} M724PMF; /* size 0xC */

/* The module is C++: PMF calls go through the REL's own __ptmf_scall copy. M724TryFn views an M724PMF as a
 * member pointer returning u8 (the pick and goal functions). */
#pragma cplusplus on
struct M724PmfObj;
typedef u8 (M724PmfObj::*M724TryFn)(void);
typedef void (M724PmfObj::*M724StateFn)(void);
#pragma cplusplus reset
#define M724_TRY(self, pmf) ((((struct M724PmfObj *)(self))->*(*(M724TryFn *)&(pmf)))())
#define M724_RUN(self, pmf) ((((struct M724PmfObj *)(self))->*(*(M724StateFn *)&(pmf)))())

typedef M724PMF M784DELEGATE;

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

typedef struct M784LNode_s {
    /* 0x0 */ struct M784LNode_s *next;
    /* 0x4 */ struct M784LNode_s *prev;
} LNODE;


typedef struct M754Game_s {
    /* 0x00 */ M724BASE base;
    /* 0x10 */ s16 bgm;
    /* 0x12 */ s16 mdlA[20];
    /* 0x3A */ s16 mdlB[30];
    /* 0x76 */ s16 mdlC[4];
    /* 0x7E */ s16 colMdl[55]; /* model ids handed to MgActorColMapInit */
    /* 0xEC */ u8 unkEC[0x27E - 0xEC];
    /* 0x27E */ s16 introState; /* 3 once the intro has finished */
    /* 0x280 */ s32 phase;
    /* 0x284 */ s32 phase2;
    /* 0x288 */ u8 unk288[0x290 - 0x288];
    /* 0x290 */ s16 winner; /* index of the winning player object, -1 for none */
    /* 0x292 */ u8 unk292;
    /* 0x293 */ u8 timerStarted;
    /* 0x294 */ u8 unk294[0x2AC - 0x294];
} M754GAME;


typedef void (*M747VFUNC)(void *self);

typedef struct M747Base_s {
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 */ M747VFUNC *vtbl; /* [2] = update */
    /* 0x08 */ s16 prio;
    /* 0x0A */ u16 mdlcnt;
    /* 0x0C */ u16 mtncnt;
} M747BASE;

typedef struct M747GameMdl_s {
    /* 0x00 */ s16 mdl;
    /* 0x02 */ u8 flag;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ s16 state;
    /* 0x06 */ s16 unk6;
    /* 0x08 */ f32 tm;
    /* 0x0C */ f32 wait;
} M747GAMEMDL;

typedef struct M747Game_s {
    /* 0x00 */ M747BASE base;
    /* 0x10 */ s16 bgm;
    /* 0x12 */ u8 unk12[2];
    /* 0x14 */ s32 sfx;
    /* 0x18 */ s16 winner; /* index of the winning team, -1 for none */
    /* 0x1A */ u8 unk1A[0x24 - 0x1A];
    /* 0x24 */ s32 phase;
    /* 0x28 */ s32 introPhase;
    /* 0x2C */ u8 unk2C[0x34 - 0x2C];
    /* 0x34 */ u8 introDone;
    /* 0x35 */ u8 unbalanced; /* TRUE unless the balls are split 3 / 3 */
    /* 0x36 */ u8 ready;
    /* 0x37 */ u8 unk37;
    /* 0x38 */ M747GAMEMDL mdl[15];
} M747GAME;

typedef void (*M712VFUNC)(void *self);

typedef struct M712Base_s {
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 */ M712VFUNC *vtbl; /* [2] = update */
    /* 0x08 */ s16 prio;
    /* 0x0A */ s16 mdlcnt;
    /* 0x0C */ s16 mtncnt;
} M712BASE;

typedef struct M712Game_s {
    /* 0x00 */ M712BASE base;
    /* 0x10 */ s16 bgm;
    /* 0x14 */ s32 fxId;
    /* 0x18 */ u8 multi; /* 4 timers instead of a single record timer */
    /* 0x19 */ u8 done[4];
    /* 0x1E */ s16 winner;
    /* 0x20 */ s32 record;
    /* 0x24 */ u8 newRecord;
    /* 0x25 */ u8 timerStarted;
    /* 0x28 */ s32 state;
    /* 0x2C */ u8 unk2C[0x38 - 0x2C];
    /* 0x38 */ u8 running;
    /* 0x39 */ u8 ready;
    /* 0x3C */ f32 scroll[2];
    /* 0x44 */ f32 spawnTimer;
    /* 0x48 */ u8 unk48[0x54 - 0x48];
} M712GAME;

typedef struct M712PMF_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vtIdx;
    /* 0x08 */ void *fn;
} M712PMF;

typedef struct M712Player_s {
    /* 0x00 */ M712BASE base;
    /* 0x10 */ M712PMF state; /* current state function */
    /* 0x1C */ s16 no;
    /* 0x1E */ s16 count; /* number of present players up to this one */
    /* 0x20 */ s16 padNo;
    /* 0x22 */ s16 charNo; /* also the value reported to MgSeqWinSet */
    /* 0x24 */ s16 mdl;
    /* 0x26 */ s16 mdl2;
    /* 0x28 */ s16 mot[9];
    /* 0x3A */ s16 curMot;
    /* 0x3C */ s16 light;
    /* 0x3E */ u16 flags; /* 0x100: hit */
    /* 0x40 */ s16 hitCount;
    /* 0x42 */ u8 unk42[2];
    /* 0x44 */ Vec pos;
    /* 0x50 */ u8 unk50[0x54 - 0x50];
    /* 0x54 */ s16 step;
    /* 0x56 */ s16 step2;
    /* 0x58 */ s16 timer;
    /* 0x5A */ s16 act;
    /* 0x5C */ u8 isCom;
    /* 0x5D */ u8 unk5D;
    /* 0x5E */ s16 dif;
    /* 0x60 */ u8 comBtn;
    /* 0x61 */ u8 unk61[3];
    /* 0x64 */ f32 comParam;
    /* 0x68 */ u8 unk68[0x74 - 0x68];
} M712PLAYER;

typedef struct M712Slot_s {
    /* 0x00 */ M712PMF pmf;
    /* 0x0C */ u8 data[0x34];
} M712SLOT;

typedef struct M712Obj_s {
    /* 0x00 */ M712BASE base;
    /* 0x10 */ u8 unk10[0x1C - 0x10];
    /* 0x1C */ s16 mdlIn[6];
    /* 0x28 */ s16 mdlA[13];
    /* 0x42 */ s16 mdlB[3];
    /* 0x48 */ s16 mdlC[8];
    /* 0x58 */ s16 no;
    /* 0x5A */ u8 unk5A[2];
    /* 0x5C */ Vec pos;
    /* 0x68 */ u8 unk68[4];
    /* 0x6C */ s16 life; /* <= 0: knocked out */
    /* 0x6E */ u8 unk6E[0xAC - 0x6E];
    /* 0xAC */ M712SLOT slots[13];
} M712OBJ;

typedef struct M712Work_s {
    /* 0x00 */ OMOBJMAN *man;
    /* 0x04 */ MGTIMER *timer;
    /* 0x08 */ MGTIMER *recTimer; /* single player record timer */
    /* 0x0C */ MGTIMER *timers[4]; /* multi mode timers */
    /* 0x1C */ s16 boxes[4];
    /* 0x24 */ M712GAME *game;
    /* 0x28 */ M712PLAYER *players[4];
    /* 0x38 */ M712OBJ *objs[4];
} M712WORK;

typedef struct M754List_s {
    /* 0x00 */ void *list[30];
    /* 0x78 */ s32 unk78;
} M754LIST;

typedef struct M754Seg_s {
    /* 0x00 */ Vec a;
    /* 0x0C */ Vec b;
} M754SEG;

typedef struct M754SegEnt_s {
    /* 0x00 */ M754SEG *seg;
    /* 0x04 */ f32 dx;
    /* 0x08 */ f32 dy;
    /* 0x0C */ f32 dz;
    /* 0x10 */ f32 lenSq;
} M754SEGENT;

typedef struct M754Course_s {
    /* 0x000 */ M754SEG *segs;
    /* 0x004 */ s32 count;
    /* 0x008 */ M754SEGENT ent[20];
    /* 0x198 */ Vec center;
    /* 0x1A4 */ void *objs[10];
    /* 0x1CC */ s32 unk1CC;
} M754COURSE;

typedef struct M747Seg_s {
    /* 0x00 */ Vec a;
    /* 0x0C */ Vec b;
} M747SEG;

typedef struct M747SegEnt_s {
    /* 0x00 */ M747SEG *seg;
    /* 0x04 */ f32 dx;
    /* 0x08 */ f32 dy;
    /* 0x0C */ f32 dz;
    /* 0x10 */ f32 lenSq;
} M747SEGENT;

typedef struct M747Course_s {
    /* 0x000 */ M747SEG *segs;
    /* 0x004 */ s32 count;
    /* 0x008 */ M747SEGENT ent[20];
    /* 0x198 */ Vec center;
    /* 0x1A4 */ void *objs[10];
    /* 0x1CC */ s32 unk1CC;
} M747COURSE;

typedef struct M747CBody_s {
    /* 0x00 */ u8 kind;
    /* 0x01 */ u8 unk1;
    /* 0x02 */ s16 id;
    /* 0x04 */ s16 prev;
    /* 0x06 */ u8 unk6[2];
    /* 0x08 */ Vec *pos;
    /* 0x0C */ u8 unkC[0x18 - 0xC];
    /* 0x18 */ f32 radius;
} M747CBODY;

typedef void (*M750VFUNC)(void *self);

typedef struct M750Base_s {
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 */ M750VFUNC *vtbl; /* [2] = update */
    /* 0x08 */ s16 prio;
    /* 0x0A */ u16 mdlcnt;
    /* 0x0C */ u16 mtncnt;
} M750BASE;

typedef struct M750PMF_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vtIdx; /* -1 for a direct function */
    /* 0x08 */ void *fn;
} M750PMF;

typedef struct M750Player_s {
    /* 0x00 */ M750BASE base;
    /* 0x10 */ M750PMF state; /* state function */
    /* 0x1C */ s16 no; /* GwPlayerConf index */
    /* 0x1E */ s16 slot; /* seat 0..3 */
    /* 0x20 */ s16 padNo;
    /* 0x22 */ s16 chr; /* character */
    /* 0x24 */ s16 mdl; /* character model */
    /* 0x26 */ s16 mdlRef; /* stage model holding the seat locator */
    /* 0x28 */ s16 mot[5]; /* motion ids from CharModelMotListCreate (0 idle, 2 pick, 3 lose, 4 win) */
    /* 0x32 */ s16 curMot; /* motion currently playing */
    /* 0x34 */ s16 light;
    /* 0x36 */ u8 unk36[2];
    /* 0x38 */ f32 stk[2];
    /* 0x40 */ u16 btnDown;
    /* 0x42 */ u16 btn;
    /* 0x44 */ u16 dir; /* bit 0 left, bit 1 right */
    /* 0x46 */ u16 dirPrev;
    /* 0x48 */ u16 dirDown;
    /* 0x4A */ u16 dirRep;
    /* 0x4C */ struct {
        s16 st;
        u16 cnt;
    } dirSt[2];
    /* 0x54 */ Vec pos;
    /* 0x60 */ Vec mdlPos;
    /* 0x6C */ f32 rotY;
    /* 0x70 */ s16 nameBase;
    /* 0x72 */ s16 step;
    /* 0x74 */ u8 isCom;
    /* 0x75 */ u8 unk75;
    /* 0x76 */ s16 dif;
    /* 0x78 */ f32 comStk[2];
    /* 0x80 */ u16 comBtnDown;
    /* 0x82 */ u16 comBtn;
    /* 0x84 */ s32 comState;
    /* 0x88 */ s32 comTarget;
    /* 0x8C */ s32 comIdx;
    /* 0x90 */ f32 comDir;
    /* 0x94 */ f32 comWait;
    /* 0x98 */ f32 comRand;
} M750PLAYER;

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

typedef struct M784Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M784LOOK;

typedef struct M783BitNode_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 radius;
    /* 0x10 */ s32 value : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
    /* 0x14 */ u8 rest : 6;
    /* 0x15 */ u8 pad15[3];
    /* 0x18 */ struct M783BitNode_s *next;
} M783BITNODE;

typedef struct M754Player_s {
    /* 0x00 */ M724BASE base;
    /* 0x10 */ u8 unk10[0x20 - 0x10];
    /* 0x20 */ s32 no; /* GwPlayerConf index */
    /* 0x24 */ s32 padNo;
    /* 0x28 */ s32 grp;
    /* 0x2C */ s32 winId; /* reported to MgSeqWinSet */
    /* 0x30 */ f32 stk[2]; /* stick x/y copy */
    /* 0x38 */ u16 btn;
    /* 0x3A */ u16 btnDown;
    /* 0x3C */ s16 mdl;
    /* 0x3E */ s16 light;
    /* 0x40 */ u8 unk40[0x50 - 0x40];
    /* 0x50 */ s32 unk50;
    /* 0x54 */ Vec pos;
    /* 0x60 */ u8 unk60[0x108 - 0x60];
    /* 0x108 */ u8 isCom;
    /* 0x109 */ u8 unk109;
    /* 0x10A */ s16 dif;
    /* 0x10C */ f32 inStk[2];
    /* 0x114 */ u16 inBtn;
    /* 0x116 */ u16 inBtnDown;
    /* 0x118 */ u8 unk118[0x124 - 0x118];
    /* 0x124 */ s32 side;
    /* 0x128 */ u8 unk128[0x1B0 - 0x128];
} M754PLAYER;

typedef struct M747Pmf_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 idx;
    /* 0x08 */ void *fn;
} M747PMF;

typedef struct M747Body_s {
    /* 0x00 */ u8 kind; /* 0 = unused slot */
    /* 0x01 */ u8 unk1;
    /* 0x02 */ s16 id; /* collision bit of this body */
    /* 0x04 */ s16 shape; /* 0 sphere, 1 segment, 2 flat circle */
    /* 0x06 */ u16 mask; /* bits of the bodies it collides with */
    /* 0x08 */ s16 hit; /* bits of the bodies it touched this frame */
    /* 0x0A */ s16 block; /* bits of the bodies that block it */
    /* 0x0C */ Vec pos;
    /* 0x18 */ f32 radius;
    /* 0x1C */ f32 endY;
    /* 0x20 */ f32 endZ; /* segment end z (end x is radius) */
    /* 0x24 */ u8 unk24[0x50 - 0x24];
} M747BODY;

typedef struct M747Player_s {
    /* 0x00 */ M747BASE base;
    /* 0x10 */ M747PMF state;
    /* 0x1C */ MGPLAYER *mg;
    /* 0x20 */ s32 no; /* GwPlayerConf index */
    /* 0x24 */ s32 grp;
    /* 0x28 */ s32 padNo;
    /* 0x2C */ s32 winId; /* charNo, reported to MgSeqWinSet */
    /* 0x30 */ u8 unk30[4];
    /* 0x34 */ f32 stk[2];
    /* 0x3C */ u16 btnDown;
    /* 0x3E */ u16 btn;
    /* 0x40 */ s16 mdl;
    /* 0x42 */ s16 mdl2;
    /* 0x44 */ s16 light;
    /* 0x46 */ u8 unk46[2];
    /* 0x48 */ s32 modeAttr;
    /* 0x4C */ s32 mode;
    /* 0x50 */ Vec pos;
    /* 0x5C */ Vec prevPos;
    /* 0x68 */ u8 unk68[0x84 - 0x68];
    /* 0x84 */ s16 hitTimer;
    /* 0x86 */ u8 unk86[0xA8 - 0x86];
    /* 0xA8 */ f32 motSpeed;
    /* 0xAC */ s16 mot[5];
    /* 0xB6 */ u8 unkB6[0xC0 - 0xB6];
    /* 0xC0 */ s32 curMot;
    /* 0xC4 */ M747CBODY cbody;
    /* 0xE0 */ M747BODY body;
    /* 0x130 */ u8 isCom;
    /* 0x131 */ u8 unk131;
    /* 0x132 */ s16 dif;
    /* 0x134 */ f32 inStk[2];
    /* 0x13C */ u16 inBtnDown;
    /* 0x13E */ u16 inBtn;
    /* 0x140 */ f32 unk140;
    /* 0x144 */ u8 comFlag;
    /* 0x145 */ u8 unk145[3];
    /* 0x148 */ s32 comTarget; /* index of the chosen ball */
    /* 0x14C */ Vec comPos; /* point to run to */
    /* 0x158 */ f32 comDist;
    /* 0x15C */ f32 comTimer;
    /* 0x160 */ s32 comCount; /* balls on the team's half */
    /* 0x164 */ u8 unk164[4];
} M747PLAYER;


/*
 * The structs above this point (M784*, M754*, M747*, M712*, M750*, M783*) are
 * borrowed placeholders from sibling minigames, kept only because rough-match
 * bodies below still use them. Use the M724* types below for new code.
 */

/* mg724 is a 1 vs 3 minigame: GwPlayerConf grp 0 is the lone player (M724SOLO),
 * the other three are the team (M724PLAYER). Two M724ENEMY objects (E2A4 and
 * F8D4 flavours) are the AI controlled hazards. Every object is a "class":
 * M724BASE header with a vtbl whose slot [2] is the per frame update. */


/* Game controller object (518 ctor, 5FC dtor, 70C setup, E9C update). */
typedef struct M724Game_s {
    /* 0x00 */ M724BASE base;
    /* 0x10 */ s16 bgm; /* BGM stream id, -1 when none is playing */
    /* 0x12 */ u8 soloWon; /* set when the lone player won (all team players caught) */
    /* 0x13 */ u8 pad13;
    /* 0x14 */ s32 phase; /* E9C sub-state within the current MgSeq mode */
    /* 0x18 */ s32 introPhase; /* 16D8 intro step */
    /* 0x1C */ u8 pad1C[8];
    /* 0x24 */ u8 introDone; /* set when the intro camera sequence is over */
    /* 0x25 */ u8 introOn; /* 16D8 only runs while set */
    /* 0x26 */ u8 pad26[2];
    /* 0x28 */ u32 unk28; /* PREWIN waits until this >> 4 equals resultMask, no writer found yet */
    /* 0x2C */ u32 resultMask; /* per team player bit, built when the timer ends */
    /* 0x30 */ s16 mdl[3][10]; /* model ids, killed by the dtor */
} M724GAME; /* size 0x6C */

/* Per enemy state of the lone player AI (size 0x28). */
typedef struct M724Foe_s {
    /* 0x00 */ Vec pos; /* enemy position snapshot, taken by 9CB8 */
    /* 0x0C */ s16 quad; /* 9E2C side of the enemy */
    /* 0x0E */ u8 arrived; /* set once close to the target and a random wait was picked, see 95CC */
    /* 0x0F */ u8 cooling; /* set while the pick cooldown runs, see 90B8 */
    /* 0x10 */ s32 cool; /* cooldown frames left */
    /* 0x14 */ s32 wait; /* random wait in frames */
    /* 0x18 */ Vec target; /* point the lone player steers towards */
    /* 0x24 */ s16 zone; /* A0B8: side of the stage, opposite to the other enemy's */
    /* 0x26 */ s16 spot; /* A0B8: index of the last spot picked in that zone */
} M724FOE; /* size 0x28 */

/* Lone player (7B94 ctor, 7C5C dtor, 7CD4 init). vtbl is lbl_1_data_210. */
typedef struct M724Solo_s {
    /* 0x00 */ M724BASE base;
    /* 0x10 */ M724PMF stateFn; /* current state, a member function pointer; run by the vtbl update (8204) */
    /* 0x1C */ s16 no; /* index into GwPlayerConf */
    /* 0x1E */ s16 grp; /* GwPlayerConf grp, 0 for the lone player */
    /* 0x20 */ s16 padNo;
    /* 0x22 */ s16 charNo; /* char model id from CharModelMotListCreate */
    /* 0x24 */ s16 mdl; /* Hu3D model */
    /* 0x26 */ s16 stageMdl[2]; /* game mdlId 4 and 7, stage models the lone player interacts with */
    /* 0x2A */ s16 motList[2]; /* filled by CharModelMotListCreate */
    /* 0x2E */ s16 startMot; /* motion the model is set to in 7CD4 */
    /* 0x30 */ s16 loseMot; /* motion played in the winner mode when the lone player lost */
    /* 0x32 */ s16 winMot; /* ... and when it won */
    /* 0x34 */ s16 curMot; /* motion playing, starts at 5 */
    /* 0x36 */ s16 light; /* Hu3DLLight id */
    /* 0x38 */ Vec pos;
    /* 0x44 */ u8 pad44[0x50 - 0x44];
    /* 0x50 */ s16 step; /* state step */
    /* 0x52 */ s16 step2;
    /* 0x54 */ Vec rot; /* model rotation offset added to the stage model's */
    /* 0x60 */ f32 stk[4]; /* stick input: main (x, y) then sub (x, y); read from the pad or copied from comStk by 9E08 */
    /* 0x70 */ M724PMF tryFn; /* scratch PMF: candidate pick function, run by 90B8 / 96A8 */
    /* 0x7C */ u8 iscom; /* set in 70C for COM players */
    /* 0x7D */ u8 pad7D[3];
    /* 0x80 */ s32 holdOff; /* frames the pick step is skipped, counted down by 904C */
    /* 0x84 */ s16 dif; /* COM difficulty */
    /* 0x86 */ u8 pad86[2];
    /* 0x88 */ M724FOE foe[2]; /* what the lone player knows about enemy A and B */
    /* 0xD8 */ f32 comStk[4]; /* COM stick input, (x, z) per enemy: left, right stick; written by 95CC / 9814 */
} M724SOLO; /* size 0xE8 */

/* Solid circle registered in the hook list (bss_0.hook) for the collision checks of 6EBC. */
typedef struct M724Body_s {
    /* 0x00 */ u8 kind; /* 0 = unused slot */
    /* 0x01 */ u8 pad1;
    /* 0x02 */ s16 id; /* collision bit of this body */
    /* 0x04 */ s16 shape; /* 0 sphere, 1 segment, 2 flat circle */
    /* 0x06 */ u16 mask; /* bits of the bodies it collides with */
    /* 0x08 */ s16 hit; /* bits of the bodies it touched this frame */
    /* 0x0A */ s16 block; /* bits of the bodies that block it */
    /* 0x0C */ Vec pos;
    /* 0x18 */ f32 radius; /* segment end x for a segment */
    /* 0x1C */ f32 endY;
    /* 0x20 */ f32 endZ; /* segment end z */
    /* 0x24 */ u8 pad24[0x50 - 0x24];
} M724BODY; /* size 0x50 */

typedef struct M724CBody_s {
    /* 0x00 */ u8 kind; /* 1 = solid, pushed out of walls */
    /* 0x01 */ u8 pad1;
    /* 0x02 */ s16 id; /* last wall segment touched, -1 for none */
    /* 0x04 */ s16 prev; /* id of the previous update */
    /* 0x06 */ u8 pad6[2];
    /* 0x08 */ Vec *pos;
    /* 0x0C */ Vec push; /* push direction set by the walls (y unused) */
    /* 0x18 */ f32 radius;
} M724CBODY;

/* One of the three team players (A294 ctor, A448 dtor, A500 init). vtbl is lbl_1_data_2B8. */
typedef struct M724Player_s {
    /* 0x00 */ M724BASE base;
    /* 0x10 */ M724PMF stateFn; /* current state (member function pointer) */
    /* 0x1C */ MGPLAYER *mg;
    /* 0x20 */ s32 no; /* index into GwPlayerConf */
    /* 0x24 */ s32 grp; /* 1..3 */
    /* 0x28 */ s32 padNo;
    /* 0x2C */ s32 winId; /* reported to MgSeqWinSet */
    /* 0x30 */ u8 caught; /* set once the lone player caught this one */
    /* 0x31 */ u8 pad31;
    /* 0x32 */ s16 mdl; /* Hu3D model */
    /* 0x34 */ s16 light; /* Hu3DLLight id */
    /* 0x36 */ u8 pad36[2];
    /* 0x38 */ Vec pos;
    /* 0x44 */ Vec prevPos; /* position of the previous frame */
    /* 0x50 */ Vec vel; /* fly off velocity once caught */
    /* 0x5C */ f32 unk5C;
    /* 0x60 */ u8 pad60[4];
    /* 0x64 */ u16 hit; /* bits set by the enemy narrow hooks: 0x200 stunned, 0x100 caught, 0xF0 touched */
    /* 0x66 */ u8 unk66; /* read by the enemy narrow hooks */
    /* 0x67 */ u8 pad67;
    /* 0x68 */ s32 step; /* state step */
    /* 0x6C */ s32 holdTime; /* frames waited in the finish state, capped at 0x3C */
    /* 0x70 */ f32 rotY; /* model facing, turned back to 0 in the finish state */
    /* 0x74 */ s32 motCaught; /* motion played when caught */
    /* 0x78 */ s32 motWin; /* motion played in the winner mode */
    /* 0x7C */ s32 motWait;
    /* 0x80 */ s32 curMot; /* motion playing, starts at 3 */
    /* 0x84 */ M724CBODY cbody; /* wall body in the course list; id -1 when no wall touched, read by the enemy narrow hooks */
    /* 0xA0 */ u8 padA0[0xF0 - 0xA0];
    /* 0xF0 */ u8 iscom; /* set by B314 for COM players */
    /* 0xF1 */ u8 padF1;
    /* 0xF2 */ s16 dif; /* COM difficulty */
    /* 0xF4 */ f32 comStk[2]; /* COM stick input */
    /* 0xFC */ u16 comBtnDown;
    /* 0xFE */ u16 comBtn;
    /* 0x100 */ f32 comAng; /* stick direction, eased towards the target */
    /* 0x104 */ M724PMF tryFn; /* scratch PMF: candidate goal function, run by C424 */
    /* 0x110 */ u32 modeAttr; /* MgPlayerModeAttrCheck result */
    /* 0x114 */ Vec target; /* point the COM steers towards */
    /* 0x120 */ s16 zone;
    /* 0x122 */ s16 spot;
    /* 0x124 */ s32 wait; /* frames to wait before picking a new goal */
    /* 0x128 */ s16 goal; /* which kind of goal is set, 0 for none */
    /* 0x12A */ u8 flipDir; /* C92C: swerve side */
    /* 0x12B */ u8 flipLock; /* C92C: the side is kept while set */
    /* 0x12C */ u8 unk12C;
    /* 0x12D */ u8 unk12D;
    /* 0x12E */ s16 flipCnt; /* C92C: frames since the swerve side changed */
    /* 0x130 */ f32 reach; /* C92C: distance of the steer target from the player */
    /* 0x134 */ f32 swerve; /* C92C: angle the target is turned away from the straight line */
    /* 0x138 */ M724BODY body[2]; /* hit bodies registered in the hook list */
    /* 0x1D8 */ u8 cooling[3]; /* per COM goal function: cooldown running */
    /* 0x1DB */ u8 pad1DB;
    /* 0x1DC */ s32 cool[3]; /* cooldown frames left */
} M724PLAYER; /* size 0x1E8 */

/* One stage model entry of the table in .rodata (0x13 entries), read by 13C0. */
typedef struct M724Model_s {
    /* 0x00 */ s32 dataNum; /* HuDataSelHeapReadNum id of the model file */
    /* 0x04 */ s32 link; /* index of the model slot to Hu3DModelLink from, -1 to create from the file */
    /* 0x08 */ s32 layer; /* -1 keeps the default layer */
    /* 0x0C */ u8 shadowMap; /* receives shadow maps */
    /* 0x0D */ u8 shadow; /* casts a shadow */
    /* 0x0E */ u8 pad0E[2];
    /* 0x10 */ u32 attr;
    /* 0x14 */ Vec pos;
    /* 0x20 */ Vec rot;
    /* 0x2C */ u32 *shadowObjs; /* zero terminated mesh names for a restricted shadow map, or NULL */
} M724MODEL; /* size 0x30 */

/* Course walls (7460 ctor, 74E8 init, 7678 / 773C update): wall segments plus the solid bodies pushed out of them. */
typedef struct M724Seg_s {
    /* 0x00 */ Vec a;
    /* 0x0C */ Vec b;
} M724SEG; /* size 0x18 */

typedef struct M724SegEnt_s {
    /* 0x00 */ M724SEG *seg;
    /* 0x04 */ Vec d; /* a - b, y unused */
    /* 0x10 */ f32 lenSq;
} M724SEGENT; /* size 0x14 */

typedef struct M724Course_s {
    /* 0x000 */ M724SEG *segs;
    /* 0x004 */ s32 count;
    /* 0x008 */ M724SEGENT ent[20];
    /* 0x198 */ Vec center;
    /* 0x1A4 */ M724CBODY *objs[10];
    /* 0x1CC */ s32 objMax;
} M724COURSE; /* size 0x1D0 */

/* Side object hung off bss_0.hook: the list of registered bodies. */
typedef struct M724Hook_s {
    /* 0x00 */ M724BODY *bodies[0x32];
    /* 0xC8 */ s32 count;
} M724HOOK; /* size 0xCC */

/* Enemy hazards (E2A4 / F8D4 ctors, E450 / FA80 init). */
typedef struct M724Enemy_s {
    /* 0x00 */ M724BASE base;
    /* 0x10 */ M724PMF stateFn; /* current state (member function pointer) */
    /* 0x1C */ MGACTOR *actor;
    /* 0x20 */ s16 srcMdl[1]; /* model the visible model is linked from */
    /* 0x22 */ s16 mdl;
    /* 0x24 */ s32 se; /* sound handle of the enemy's loop sound, -1 for none */
    /* 0x28 */ s16 step; /* intro step */
    /* 0x2A */ u8 pad2A[2];
    /* 0x2C */ Vec pos;
    /* 0x38 */ Vec vel;
    /* 0x44 */ u16 flags; /* bits set by the narrow hook (0x100 / 0x200 hit kinds, 2 / 4 / 8 team player hits) */
    /* 0x46 */ u8 unk46;
    /* 0x47 */ u8 unk47; /* unk46 of the previous frame */
    /* 0x48 */ M724BODY body;
    /* 0x98 */ M724CBODY cbody;
} M724ENEMY; /* size 0xB4 */

/* Module work (bss_0). */
typedef struct M724Work_s {
    /* 0x00 */ OMOBJMAN *man;
    /* 0x04 */ MGTIMER *timer;
    /* 0x08 */ M724GAME *game;
    /* 0x0C */ M724HOOK *hook;
    /* 0x10 */ M724COURSE *list; /* built by 7460 / 74E8 */
    /* 0x14 */ M724SOLO *solo;
    /* 0x18 */ M724PLAYER *team[3]; /* A294 players, in GwPlayerConf order skipping the solo */
    /* 0x24 */ M724ENEMY *enemyA;
    /* 0x28 */ M724ENEMY *enemyB;
    /* 0x2C */ u32 unk2C;
} M724WORK; /* size 0x30 */

/*
 * Prototypes for functions that have no body yet, in address order. Signatures
 * marked (?) are guesses from the call sites. State functions take the object
 * they belong to as `this`, they are stored in the object's stateFn PMF.
 */
void fn_1_E9C(M724GAME *game);                                           /* game update, vtbl slot 2 */
void fn_1_13C0(M724GAME *game);
void fn_1_303C(s32 seId, Vec *pos, f32 nearDist, f32 farDist, f32 volNear, f32 volFar, f32 panMin, f32 panMax, s32 cam);
void fn_1_3698(s32 seId, Vec *pos, f32 nearDist, f32 farDist, f32 volNear, f32 volFar, f32 panMin, f32 panMax, s32 cam);
void fn_1_6EBC(M724HOOK *self);
void fn_1_7CD4(M724SOLO *self);                                          /* solo init */
void fn_1_7FB8(M724SOLO *self);                                          /* solo state (?) */
void fn_1_807C(M724SOLO *self, s32 cur, s32 max);
void fn_1_824C(M724SOLO *self);                                          /* solo state */
void fn_1_8410(M724SOLO *self);                                          /* solo state */
void fn_1_87E8(M724SOLO *self);                                          /* solo state */
void fn_1_904C(M724SOLO *self);                                          /* solo helper (?) */
void fn_1_90B8(M724SOLO *self);                                          /* solo helper (?) */
s32 fn_1_925C(M724SOLO *self);
void fn_1_95CC(M724SOLO *self);                                          /* solo helper (?) */
void fn_1_96A8(M724SOLO *self);                                          /* solo helper (?) */
void fn_1_9814(M724SOLO *self);                                          /* solo helper (?) */
s32 fn_1_98F0(M724SOLO *self);
void fn_1_9CB8(M724SOLO *self);                                          /* solo helper (?) */
void fn_1_9DC0(M724SOLO *self);
void fn_1_9E08(M724SOLO *self);
s32 fn_1_9E2C(void *self, Vec *v);
s32 fn_1_9F8C(M724SOLO *self, Vec center, f32 radius, Vec *out);
M724PLAYER *fn_1_A448(M724PLAYER *self, s16 del);                       /* team player dtor */
int fn_1_ABD4(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b);                 /* team player narrow hook */
void fn_1_B368(M724PLAYER *self);                                        /* team player state */
void fn_1_B7D0(M724PLAYER *self);                                        /* team player state */
void fn_1_B8D0(M724PLAYER *self);                                        /* team player state */
void fn_1_BA80(M724PLAYER *self);                                        /* team player state */
u8 fn_1_BEDC(M724PLAYER *self);
void fn_1_C200(M724PLAYER *self);                                        /* team player helper (?) */
void fn_1_C424(register M724PLAYER *self);
s32 fn_1_C670(M724PLAYER *self);
s32 fn_1_C92C(M724PLAYER *self, Vec *from, u8 chk);
s32 fn_1_CD74(M724PLAYER *self, Vec *from);                              /* team player COM steering, wall aware */
s32 fn_1_D568(M724PLAYER *self);
s32 fn_1_D9E8(M724PLAYER *self);
s32 fn_1_DB44(M724PLAYER *self);
void fn_1_DD58(M724PLAYER *self);                                        /* team player helper (?) */
void fn_1_DDA4(M724PLAYER *self);                                        /* team player helper (?) */
void fn_1_DE24(M724PLAYER *self);                                        /* team player helper (?) */
M724ENEMY *fn_1_E2A4(M724ENEMY *self, s16 *mdlIds, Vec *pos);            /* enemy A ctor */
M724ENEMY *fn_1_E3C4(M724ENEMY *self, s16 del);                           /* enemy A dtor */
void fn_1_E450(M724ENEMY *self);                                         /* enemy A init */
int fn_1_E65C(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b);                 /* enemy A narrow hook */
void fn_1_E944(M724ENEMY *self, Vec acc);
void fn_1_E9D8(register M724ENEMY *self);                                /* enemy A update */
void fn_1_EB7C(M724ENEMY *self);                                         /* enemy A state */
void fn_1_ED6C(M724ENEMY *self);                                         /* enemy A state */
M724ENEMY *fn_1_F8D4(M724ENEMY *self, s16 *mdlIds, Vec *pos);            /* enemy B ctor */
M724ENEMY *fn_1_F9F4(M724ENEMY *self, s16 del);                           /* enemy B dtor */
void fn_1_FA80(M724ENEMY *self);                                         /* enemy B init */
int fn_1_FC8C(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b);                 /* enemy B narrow hook */
void fn_1_FE90(M724ENEMY *self, Vec acc);
void fn_1_FF24(register M724ENEMY *self);                                /* enemy B update */
void fn_1_100B8(M724ENEMY *self);                                        /* enemy B state */
void fn_1_10308(M724ENEMY *self);                                        /* enemy B state */
void fn_1_103E8(M724ENEMY *self);                                        /* enemy B state */
void fn_1_104AC(M724ENEMY *self);                                        /* enemy B helper (?) */
void fn_1_10A54(M724ENEMY *self);                                        /* enemy B helper (?) */
void *fn_1_3C5C(u32 size);
M724GAME *fn_1_518(M724GAME *game);
void fn_1_178(void);
void fn_1_204(s16 mode, s16 frame);
void fn_1_310(s16 mode, s16 frame);
void fn_1_1C8(s16 mode, s16 frame);
void fn_1_1E8(s16 mode, s16 frame);
void fn_1_1EC(s16 mode, s16 frame);
void fn_1_1F0(s16 mode, s16 frame);
void fn_1_1F4(s16 mode, s16 frame);
void fn_1_1F8(s16 mode, s16 frame);
void fn_1_1FC(s16 mode, s16 frame);
void fn_1_200(s16 mode, s16 frame);
void fn_1_4D0(OMOBJ *obj);
extern M724WORK lbl_1_bss_0;
extern M724VFUNC lbl_1_data_148[4];
M724BASE *fn_1_36C(M724BASE *self, s16 prio, u16 mdlcnt, u16 mtncnt);
void fn_1_3CBC(void *ptr);
M724BASE *fn_1_424(M724BASE *self, s16 del);
void fn_1_70C(M724GAME *game);
extern M724VFUNC lbl_1_data_13C[3];
extern u32 lbl_1_data_160[];
extern char lbl_1_data_198[];
extern char lbl_1_data_1A4[];
extern char lbl_1_data_1B0[];
extern M724PMF lbl_1_data_18C;
extern M724PMF lbl_1_data_1BC;
extern M724PMF lbl_1_data_1C8;
extern M724PMF lbl_1_data_1D4;
extern M724PMF lbl_1_data_1E0;
extern M724PMF lbl_1_data_1EC;
extern M724PMF lbl_1_data_1F8;
extern M724PMF lbl_1_data_204;
extern void *memset(void *dst, int val, u32 n);
M724GAME *fn_1_5FC(M724GAME *game, s16 del);
extern const s16 lbl_1_rodata_518[1];
void fn_1_1654(M724GAME *game);
void fn_1_16D8(M724GAME *game);
void fn_1_4220(s16 idx);
u8 fn_1_440C();
void fn_1_4398(void);
f32 fn_1_1980(f32 a, f32 b, s32 cur, s32 max);
f32 fn_1_19E4(f32 a, f32 b, s32 cur, s32 max);
f32 fn_1_1A60(f32 a, f32 b, s32 cur, s32 max);
f32 fn_1_1AE4(f32 p0, f32 p1, f32 p2, f32 t);
extern f32 lbl_1_bss_30[2];
f32 fn_1_1B48(f32 pos, f32 *vel);
void fn_1_1B9C(Vec *out, Vec *a, Vec *b, s32 cur, s32 max);
void fn_1_1DB8(Vec *out, Vec *a, Vec *b, s32 cur, s32 max);
void fn_1_201C(Vec *out, Vec *a, Vec *b, s32 cur, s32 max);
void fn_1_2298(Vec *out, Vec *p0, Vec *p1, Vec *p2, f32 t);
void fn_1_250C(Vec *in, Vec *out);
void fn_1_26BC(f32 *angle);
void fn_1_275C(Vec *rot);
f32 fn_1_2934(f32 x, f32 y);
void fn_1_2A68(f32 *x, f32 *y, f32 max);
void fn_1_2C10(s32 *x, s32 *y, f32 max);
void fn_1_2E60(f32 *x, f32 *y, f32 max, f32 scale);
void fn_1_97D4(Vec *in, Vec *out);
void fn_1_33C4(s32 seId, Vec *pos, s32 vol, f32 minPan, f32 maxPan, s32 cam);
void *fn_1_3C8C(u32 size);
void fn_1_3CE4(void *arg0);
extern f32 lbl_1_data_158[2];
void fn_1_3D0C(void);
void fn_1_51A4(Vec eye, Vec target);
void fn_1_5850(OMOBJ *obj);
extern s16 lbl_1_bss_38[16];
extern s16 lbl_1_bss_58[16];
extern s16 lbl_1_bss_78;
extern s16 lbl_1_bss_7A;
extern s16 lbl_1_bss_7E;
extern f32 lbl_1_bss_84;
extern Vec lbl_1_bss_90;
extern Vec lbl_1_bss_9C;
extern f32 lbl_1_bss_A8;
extern u8 lbl_1_bss_AC;
void fn_1_3D48(void);
void fn_1_40A8(void);
void fn_1_4130(s32 dataNum);
void fn_1_42DC(s16 idx);
extern u8 lbl_1_bss_7C;
extern s32 lbl_1_bss_80;
extern f32 lbl_1_bss_88;
extern f32 lbl_1_bss_8C;
extern Vec lbl_1_bss_B0;
extern Vec lbl_1_bss_BC;
void fn_1_4494(s32 frames, f32 amp);
void fn_1_45E0(void);
void fn_1_4828(void);
void fn_1_4B90(void);
Vec fn_1_5048(Vec eye, Vec target);
Vec fn_1_5104(Vec eye, Vec target, Vec up);
void fn_1_48F0(void);
void fn_1_4AF8(Vec eye, Vec target);
u8 fn_1_67E0(M724BODY *a, M724BODY *b);
u8 fn_1_68BC(M724BODY *a, M724BODY *b);
u8 fn_1_6A9C(M724BODY *a, M724BODY *b);
u8 fn_1_6978(M724BODY *a, M724BODY *b);
u8 fn_1_6A20(Vec *pos, M724BODY *obj);
M724COURSE *fn_1_7460(M724COURSE *self);
void *fn_1_749C(void *self, s16 del);
void fn_1_74E8(M724COURSE *self, M724SEG *seg, s32 count);
void fn_1_773C(M724COURSE *self, s32 obj, s32 seg);
void fn_1_7678(M724COURSE *self);
void fn_1_7F04(M724SOLO *self, u32 mot, u8 force, u8 loop, f32 speed);
asm s32 fn_1_10ED0(M724PMF *m);
asm u8 __ptmf_scall(void);
void fn_1_8204(register M724SOLO *thisP);
void fn_1_87E4(void);
s32 fn_1_A0B8(M724SOLO *self, M724FOE *foe, M724FOE *other);
extern f32 lbl_1_rodata_738[4];
extern f32 lbl_1_rodata_748[4];
extern s32 lbl_1_rodata_758[4];
extern s32 lbl_1_rodata_728[4];
extern f32 *lbl_1_data_17C[4];
s32 fn_1_9224(M724SOLO *self);
s32 fn_1_94BC(M724SOLO *self);
s32 fn_1_9E80(M724SOLO *self, Vec *out);
s32 fn_1_97DC(M724SOLO *self);
extern f32 lbl_1_bss_C8[2];
extern f32 lbl_1_data_178[2];
void fn_1_A258(void);
void fn_1_A500(M724PLAYER *self);
extern M724VFUNC lbl_1_data_2B8[4];
M724PLAYER *fn_1_A294(M724PLAYER *self, s32 no, s32 grp);
M724SOLO *fn_1_7B94(M724SOLO *self, s32 no, s16 grp);
void fn_1_B314(M724PLAYER *self);
void *fn_1_A38C(void *self, s16 del);
void *fn_1_A3F0(void *self, s16 del);
void fn_1_AB1C(M724PLAYER *self, u32 mot, u8 force, u8 once, f32 shift);
void fn_1_B320(register M724PLAYER *thisP);
void fn_1_BA7C(void);
s32 fn_1_C61C(void *self, Vec *v);
extern f32 lbl_1_rodata_8EC[4];
extern s32 lbl_1_rodata_8B4[4];
extern s32 lbl_1_rodata_8A4[4];
extern u16 lbl_1_rodata_970[2];
extern s32 lbl_1_rodata_8C4[4];
extern u32 lbl_1_data_220[3];
extern M724PMF lbl_1_data_24C;
extern f32 lbl_1_rodata_8DC[4];
extern f32 lbl_1_rodata_8FC[4];
extern s32 lbl_1_rodata_90C[4];
extern s32 lbl_1_rodata_880[4];
extern f32 *lbl_1_data_230[4];
s32 fn_1_DCA0(M724PLAYER *self);
void fn_1_DF40(M724PLAYER *self);
void fn_1_DFF0(M724PLAYER *self);
extern M724PMF lbl_1_data_258;
extern M724PMF lbl_1_data_264;
extern M724PMF lbl_1_data_270;
extern M724PMF lbl_1_data_27C;
extern M724PMF lbl_1_data_288;
extern M724PMF lbl_1_data_294;
extern M724PMF lbl_1_data_2A0;
extern M724PMF lbl_1_data_2AC;
extern M724PMF lbl_1_data_2D4;
extern M724PMF lbl_1_data_2E0;
extern M724PMF lbl_1_data_2F8;
extern M724PMF lbl_1_data_304;
extern f32 lbl_1_bss_D0[2];
extern f32 lbl_1_data_22C[2];
void fn_1_E21C(void);
void *fn_1_E258(void *self, s16 del);
void *fn_1_E36C(void *self, s16 del);
void fn_1_EDE8(M724ENEMY *self);
void fn_1_EE54(M724ENEMY *self);
void fn_1_F3FC(M724ENEMY *self);
extern f32 lbl_1_rodata_B00[8];
extern f32 lbl_1_rodata_B20[8];
extern f32 lbl_1_rodata_B40[4];
extern u16 lbl_1_rodata_B5C[4];
extern u16 lbl_1_rodata_C04[4];
extern f32 lbl_1_rodata_BAC[8];
extern f32 lbl_1_rodata_BCC[8];
extern f32 lbl_1_rodata_BEC[4];
void fn_1_EE50(void);
void *fn_1_F99C(void *self, s16 del);
void fn_1_104A8(void);
void fn_1_1D240(LNODE *list, void (*fn)(void *obj));
asm u8 fn_1_10F00(M784DELEGATE *a, M784DELEGATE *b);
asm void fn_1_10F3C(void);
asm void fn_1_10F70(void);
asm void fn_1_10FCC(void);
M784DELEGATE *fn_1_10FF4(s32 adj, M784DELEGATE *src, M784DELEGATE *dst);


/* Data */
MGSEQPARAM lbl_1_data_0
    = { 0, MGTIMER_POS_RIGHT, fn_1_1C8, fn_1_1E8, fn_1_1EC, fn_1_1F0, fn_1_1F4, fn_1_1F8, fn_1_1FC, fn_1_200,
          fn_1_204 };
char lbl_1_data_28[] = "******* Sequence Manager Example ObjectSetup *********\n";

/* Bss: only bss_0 is defined here, the rest are still extern placeholders. */
M724WORK lbl_1_bss_0;

void ObjectSetup(void)
{
    OSReport(lbl_1_data_28);
    memset(&lbl_1_bss_0, 0, sizeof(M724WORK) - sizeof(u32));
    lbl_1_bss_0.man = MgActorObjectSetup();
    fn_1_178();
    lbl_1_bss_0.timer = NULL;
    lbl_1_bss_0.timer = MgTimerCreate(0);
    MgTimerParamSet(lbl_1_bss_0.timer, 0x708, 0, 0);
    MgTimerPosSet(lbl_1_bss_0.timer, 524.0f, 61.0f);
    MgSeqCreate(&lbl_1_data_0);
    MgSeqModeHookAdd(4, fn_1_310);
}

/* Allocates and constructs the game controller object. */
void fn_1_178(void)
{
    M724GAME *game = fn_1_3C5C(sizeof(M724GAME));

    if (game) {
        game = fn_1_518(game);
    }
    lbl_1_bss_0.game = game;
}
void fn_1_1C8(s16 mode, s16 frame) {
    MgSeqModeNext();
}

void fn_1_1E8(s16 mode, s16 frame) {

}

void fn_1_1EC(s16 mode, s16 frame) {

}

void fn_1_1F0(s16 mode, s16 frame) {

}

void fn_1_1F4(s16 mode, s16 frame) {

}

void fn_1_1F8(s16 mode, s16 frame) {

}

void fn_1_1FC(s16 mode, s16 frame) {

}

void fn_1_200(s16 mode, s16 frame) {

}

#pragma dont_inline on
M724BASE *fn_1_36C(M724BASE *self, s16 prio, u16 mdlcnt, u16 mtncnt)
{
    s32 i;

    self->vtbl = lbl_1_data_148;
    self->prio = prio;
    self->mdlcnt = mdlcnt;
    self->mtncnt = mtncnt;
    self->obj = omAddObjEx(lbl_1_bss_0.man, prio, mdlcnt, mtncnt, -1, fn_1_4D0);
    self->obj->work[0] = (u32)self;
    for (i = 0; i < mdlcnt; i++) {
        self->obj->mdlId[i] = -1;
    }
    return self;
}

M724BASE *fn_1_424(M724BASE *self, s16 del)
{
    s32 i;

    if (self) {
        self->vtbl = lbl_1_data_148;
        for (i = 0; i < self->mdlcnt; i++) {
            Hu3DModelKill(self->obj->mdlId[i]);
        }
        if (self->obj) {
            omDelObjEx(lbl_1_bss_0.man, self->obj);
        }
        if (del > 0) {
            fn_1_3CBC(self);
        }
    }
    return self;
}

#pragma dont_inline reset

/* Object callback shared by all classes: call the virtual update. */
#pragma cplusplus on
/* C++ view of M724BASE: the original class dispatches update() virtually. */
class M724BaseV {
public:
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 vtable */
    virtual void update() = 0;
};

extern "C" void fn_1_4D0(OMOBJ *obj)
{
    M724BaseV *self = (M724BaseV *)obj->work[0];

    self->update();
}
#pragma cplusplus reset


extern const M724SEG lbl_1_rodata_3A8[8];
extern char lbl_1_data_84[];
extern char lbl_1_data_96[];
extern char lbl_1_data_A8[];
extern char lbl_1_data_B9[];
extern char lbl_1_data_CB[];
extern char lbl_1_data_DD[];
extern char lbl_1_data_EF[];
extern char lbl_1_data_101[];

/* Hook list ctor: empty body list. */
static inline M724HOOK *M724HookInit(M724HOOK *self)
{
    M724HOOK *p = self;
    p->count = 0;
    return p;
}

static inline s32 M724ConfGrp(s32 i)
{
    return GwPlayerConf[i].grp;
}

static inline void M724SoloSetCom(M724SOLO *self)
{
    self->iscom = 1;
}

static inline void M724SoloSetDif(M724SOLO *self, s16 dif)
{
    self->dif = dif;
}

static inline void M724TeamSetDif(M724PLAYER *self, s16 dif)
{
    self->dif = dif;
}

/* Game scene setup: camera, light and shadow, stage, wall list, solo and team players, enemies and the
 * model placement from the stage's null objects. */
void fn_1_70C(M724GAME *game)
{
    Vec shadowPos;
    Vec shadowUp;
    Vec shadowTarget;
    M724HOOK *hook;
    M724COURSE *list;
    s32 i;
    s32 grp;
    s32 sel;
    M724SOLO *solo;
    M724PLAYER *team;
    M724ENEMY *enemyA;
    M724ENEMY *enemyB;
    s16 m;
    s32 i2;
    s32 k;
    s32 j;
    s32 k2;
    f32 maxT;

    game->bgm = -1;
    fn_1_3D48();
    Hu3DLighInit();
    shadowPos.x = 1000.0f;
    shadowPos.y = 15000.0f;
    shadowPos.z = 0.0f;
    shadowUp.x = 0.0f;
    shadowUp.y = 1.0f;
    shadowUp.z = 0.0f;
    shadowTarget.x = 0.0f;
    shadowTarget.y = 0.0f;
    shadowTarget.z = -0.1f;
    Hu3DShadowCreate(8.5f, 10.0f, 25000.0f);
    Hu3DShadowTPLvlSet(0.5f);
    Hu3DShadowPosSet(&shadowPos, &shadowUp, &shadowTarget);
    Hu3DShadowSizeSet(0x1E0);
    fn_1_13C0(game);
    fn_1_1654(game);
    Hu3DModelLightInfoSet(game->base.obj->mdlId[1], 1);
    hook = fn_1_3C5C(sizeof(M724HOOK));
    if (hook) {
        hook = M724HookInit(hook);
    }
    lbl_1_bss_0.hook = hook;
    list = fn_1_3C5C(sizeof(M724COURSE));
    if (list) {
        list = fn_1_7460(list);
    }
    lbl_1_bss_0.list = list;
    fn_1_74E8(lbl_1_bss_0.list, (M724SEG *)lbl_1_rodata_3A8, 8);
    grp = 1;
    for (i = 0; i < 4; i++) {
        sel = GwPlayerConf[i].grp;
        if (sel == 0) {
            solo = fn_1_3C5C(sizeof(M724SOLO));
            if (solo) {
                solo = fn_1_7B94(solo, (s16)i, (s16)sel);
            }
            lbl_1_bss_0.solo = solo;
            if (GwPlayerConf[i].iscom != 0) {
                M724SoloSetCom(lbl_1_bss_0.solo);
                M724SoloSetDif(lbl_1_bss_0.solo, GwPlayerConf[i].dif);
            }
        } else {
            team = fn_1_3C5C(sizeof(M724PLAYER));
            if (team) {
                team = fn_1_A294(team, i, grp);
            }
            lbl_1_bss_0.team[grp - 1] = team;
            if (GwPlayerConf[i].iscom != 0) {
                fn_1_B314(lbl_1_bss_0.team[grp - 1]);
                M724TeamSetDif(lbl_1_bss_0.team[grp - 1], GwPlayerConf[i].dif);
            }
            grp++;
        }
    }
    {
    s16 mdlA[1] = { 0 };
    mdlA[0] = game->base.obj->mdlId[2];
    {
    Vec posA = { 0.0f, 0.0f, -2000.0f };
    enemyA = fn_1_3C5C(sizeof(M724ENEMY));
    if (enemyA) {
        enemyA = fn_1_E2A4(enemyA, mdlA, &posA);
    }
    lbl_1_bss_0.enemyA = enemyA;
    }
    }
    {
    s16 mdlB[1] = { 0 };
    mdlB[0] = game->base.obj->mdlId[3];
    {
    Vec posB = { 300.0f, 0.0f, -2000.0f };
    enemyB = fn_1_3C5C(sizeof(M724ENEMY));
    if (enemyB) {
        enemyB = fn_1_F8D4(enemyB, mdlB, &posB);
    }
    lbl_1_bss_0.enemyB = enemyB;
    }
    }
    {
    char *names1[3] = { lbl_1_data_84, lbl_1_data_96, lbl_1_data_A8 };
    Vec p1;
    s16 setA[3] = { 0, 0, 0 };
    setA[0] = (s16)game->base.obj->mdlId[8];
    setA[1] = (s16)game->base.obj->mdlId[9];
    setA[2] = (s16)game->base.obj->mdlId[10];
    {
    s16 setB[3] = { 0, 0, 0 };
    setB[0] = (s16)game->base.obj->mdlId[11];
    setB[1] = (s16)game->base.obj->mdlId[12];
    setB[2] = (s16)game->base.obj->mdlId[13];
    for (k = 0; k < 3; k++) {
        Hu3DModelObjPosGet(game->base.obj->mdlId[0x12], names1[k], &p1);
        Hu3DModelPosSetV((s16)setA[k], &p1);
        Hu3DModelPosSetV((s16)setB[k], &p1);
    }
    }
    }
    {
    char *names2[3] = { lbl_1_data_B9, lbl_1_data_CB, lbl_1_data_DD };
    Vec p2;
    for (i2 = 0; i2 < 3; i2++) {
        for (j = 0; j < 10; j++) {
            m = Hu3DModelLink(game->base.obj->mdlId[0xF]);
            Hu3DModelAttrReset(m, 1);
            Hu3DModelAttrSet(m, 0x40000001);
            Hu3DModelLayerSet(m, 3);
            Hu3DModelObjPosGet(game->base.obj->mdlId[0x12], names2[i2], &p2);
            Hu3DModelPosSetV(m, &p2);
            if (i2 == 0 && j == 0) {
                maxT = Hu3DMotionMaxTimeGet(m);
            }
            Hu3DMotionTimeSet(m, fn_1_1980(maxT / 10.0f * i2, maxT, j, 10));
            game->mdl[i2][j] = m;
        }
    }
    }
    {
    char *names3[2] = { lbl_1_data_EF, lbl_1_data_101 };
    Vec p3;
    s16 setC[2] = { 0, 0 };
    setC[0] = (s16)game->base.obj->mdlId[0x10];
    setC[1] = (s16)game->base.obj->mdlId[0x11];
    for (k2 = 0; k2 < 2; k2++) {
        Hu3DModelObjPosGet(game->base.obj->mdlId[0x12], names3[k2], &p3);
        Hu3DModelPosSetV((s16)setC[k2], &p3);
    }
    fn_1_4130(0x66000D);
    fn_1_4130(0x66000E);
    }
    game->introOn = 1;
}

/* Game controller ctor. */
M724GAME *fn_1_518(M724GAME *game)
{
    s32 i;

    game->base.vtbl = lbl_1_data_148;
    game->base.prio = 0x66;
    game->base.mdlcnt = 0x13;
    game->base.mtncnt = 3;
    game->base.obj = omAddObjEx(lbl_1_bss_0.man, 0x66, 0x13, 3, -1, fn_1_4D0);
    game->base.obj->work[0] = (u32)game;
    for (i = 0; i < 0x13; i++) {
        game->base.obj->mdlId[i] = -1;
    }
    game->base.vtbl = lbl_1_data_13C;
    memset(&game->bgm, 0, sizeof(M724GAME) - sizeof(M724BASE));
    lbl_1_bss_0.game = game;
    fn_1_70C(game);
    return game;
}

/* Game controller dtor. */
M724GAME *fn_1_5FC(M724GAME *game, s16 del)
{
    s32 i;
    s32 j;
    s32 k;

    if (game) {
        game->base.vtbl = lbl_1_data_13C;
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 10; j++) {
                Hu3DModelKill(game->mdl[i][j]);
            }
        }
        if (game) {
            game->base.vtbl = lbl_1_data_148;
            for (k = 0; k < game->base.mdlcnt; k++) {
                Hu3DModelKill(game->base.obj->mdlId[k]);
            }
            if (game->base.obj) {
                omDelObjEx(lbl_1_bss_0.man, game->base.obj);
            }
        }
        if (del > 0) {
            fn_1_3CBC(game);
        }
    }
    return game;
}

extern const M724MODEL lbl_1_rodata_18[0x13];

/* Creates (or links) the 0x13 stage models and sets their layer, shadows, attributes and placement. */
void fn_1_13C0(M724GAME *game)
{
    s32 i;
    s32 j;

    for (i = 0; i < 0x13; i++) {
        if (lbl_1_rodata_18[i].link == -1) {
            game->base.obj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_rodata_18[i].dataNum, 0x10000000, 2));
        } else {
            game->base.obj->mdlId[i] = Hu3DModelLink(game->base.obj->mdlId[lbl_1_rodata_18[i].link]);
        }
        if (lbl_1_rodata_18[i].layer != -1) {
            Hu3DModelLayerSet(game->base.obj->mdlId[i], lbl_1_rodata_18[i].layer);
        }
        if (lbl_1_rodata_18[i].shadowMap) {
            if (!lbl_1_rodata_18[i].shadowObjs) {
                Hu3DModelShadowMapSet(game->base.obj->mdlId[i]);
            } else {
                j = 0;
                while (lbl_1_rodata_18[i].shadowObjs[j]) {
                    Hu3DModelShadowMapObjSet(game->base.obj->mdlId[i], (char *)lbl_1_rodata_18[i].shadowObjs[j]);
                    j++;
                }
            }
        }
        if (lbl_1_rodata_18[i].shadow) {
            Hu3DModelShadowSet(game->base.obj->mdlId[i]);
        }
        if (lbl_1_rodata_18[i].attr) {
            Hu3DModelAttrSet(game->base.obj->mdlId[i], lbl_1_rodata_18[i].attr);
        }
        Hu3DModelPosSetV(game->base.obj->mdlId[i], (Vec *)&lbl_1_rodata_18[i].pos);
        Hu3DModelRotSetV(game->base.obj->mdlId[i], (Vec *)&lbl_1_rodata_18[i].rot);
    }
}

void fn_1_1654(M724GAME *game)
{
    s16 colMdl[1];
    s32 i;

    for (i = 0; i < 1; i++) {
        colMdl[i] = game->base.obj->mdlId[lbl_1_rodata_518[i]];
    }
    MgActorColMapInit(colMdl, 1, 0x28);
}
/* Intro sequence: camera motion and SFX, stepped by game->introPhase from the MgSeq frame number. */
void fn_1_16D8(M724GAME *game)
{
    s16 mdl2;
    s32 frame;
    s16 mdl;

    if (game->introOn == 0) {
        return;
    }
    switch (MgSeqModeGet()) {
        case 2:
            frame = MgSeqFrameNoGet();
            switch (game->introPhase) {
                case 0:
                    fn_1_4220(0);
                    HuAudFXPlay(0x5A8);
                    game->introPhase++;
                    break;
                case 1:
                    if (frame >= 0x8C) {
                        mdl = game->base.obj->mdlId[5];
                        Hu3DMotionTimeSet(mdl, 0.0f);
                        Hu3DModelAttrReset(mdl, 0x40000002);
                        Hu3DModelShadowMapSet(mdl);
                        mdl = game->base.obj->mdlId[6];
                        Hu3DMotionTimeSet(mdl, 0.0f);
                        Hu3DModelAttrReset(mdl, 0x40000002);
                        mdl = game->base.obj->mdlId[16];
                        Hu3DModelAttrReset(mdl, 1);
                        Hu3DMotionTimeSet(mdl, 0.0f);
                        Hu3DModelAttrReset(mdl, 0x40000002);
                        mdl = game->base.obj->mdlId[17];
                        Hu3DModelAttrReset(mdl, 1);
                        Hu3DMotionTimeSet(mdl, 0.0f);
                        Hu3DModelAttrReset(mdl, 0x40000002);
                        HuAudFXPlay(0x5A9);
                        game->introPhase++;
                    }
                    break;
                case 2:
                    if (frame >= 0x122) {
                        game->introPhase++;
                    }
                    break;
                case 3:
                    frame -= 0x122;
                    if (frame >= 0x78) {
                        mdl2 = game->base.obj->mdlId[5];
                        Hu3DModelAttrSet(mdl2, 0x40000004);
                        Hu3DModelAttrReset(mdl2, 0x40000002);
                        Hu3DModelShadowMapReset(mdl2);
                        mdl2 = game->base.obj->mdlId[6];
                        Hu3DModelAttrSet(mdl2, 0x40000004);
                        Hu3DModelAttrReset(mdl2, 0x40000002);
                        game->introPhase++;
                    }
                    break;
                case 4:
                    if (Hu3DMotionEndCheck(game->base.obj->mdlId[5]) != 0) {
                        HuAudFXPlay(0x5AA);
                        game->introPhase++;
                    }
                    break;
                case 5:
                    frame -= 0x19A;
                    if (frame >= 0x78) {
                        if (fn_1_440C() == 1) {
                            fn_1_4398();
                        }
                        game->introDone = 1;
                    }
                    break;
            }
            break;
    }
}

static inline f32 M724Lerp(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * cur / max;
}

#pragma dont_inline on
f32 fn_1_1980(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * cur / max;
}
#pragma dont_inline reset

f32 fn_1_19E4(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * ((cur + 1) * cur >> 1) / ((max + 1) * max >> 1);
}

f32 fn_1_1A60(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * (cur * (max * 2 - cur + 1) >> 1) / ((max + 1) * max >> 1);
}

f32 fn_1_1AE4(f32 p0, f32 p1, f32 p2, f32 t)
{
    return p2 * (t * t) + (p0 * ((1.0f - t) * (1.0f - t)) + p1 * (2.0f * (1.0f - t) * t));
}

/* Small accessors; the game reads player state through them. */
static inline s32 M724Caught(M724PLAYER *p)
{
    return p->caught;
}

static inline s32 M724PlayerNoGet(M724PLAYER *p)
{
    return p->no;
}

static inline s32 M724PlayerWinIdGet(M724PLAYER *p)
{
    return p->winId;
}

static inline s32 M724SoloCharNoGet(M724SOLO *p)
{
    return p->charNo;
}

static inline s32 M724SoloNoGet(M724SOLO *p)
{
    return p->no;
}

/* Game update (vtbl slot 2): drives the MgSeq modes, then steps walls, collisions and the intro. */
void fn_1_E9C(M724GAME *game)
{
    u8 done;
    u32 mask;
    s32 frame;
    u8 timeUp;
    u8 survived;
    u8 waited;
    s16 win[4];
    s32 i;
    M724PLAYER *team;
    M724SOLO *solo;

    switch (MgSeqModeGet()) {
        case MGSEQ_MODE_NONE:
        case MGSEQ_MODE_INIT:
        case MGSEQ_MODE_START_END:
        case MGSEQ_MODE_WINNER:
        case MGSEQ_MODE_FADEOUT:
            break;
        case MGSEQ_MODE_FADEIN:
            switch (game->phase) {
                case 0:
                    MgSeqModeChangeOff();
                    game->phase++;
                    break;
                case 1:
                    if (game->introDone == 1) {
                        game->phase = 0;
                        MgSeqModeNext();
                    }
                    break;
            }
            break;
        case MGSEQ_MODE_START:
            if (game->bgm == -1 && MgSeqFrameNoGet() == 0x11) {
                game->bgm = HuAudBGMPlay(0x39);
            }
            break;
        case MGSEQ_MODE_MAIN:
            done = 0;
            for (i = 0; i < 3; i++) {
                if (M724Caught(lbl_1_bss_0.team[i]) == 0) {
                    break;
                }
            }
            if (i == 3) {
                done = 1;
            }
            if (lbl_1_bss_0.timer && MgTimerDoneCheck(lbl_1_bss_0.timer)) {
                done = 1;
            }
            if (done) {
                mask = 0;
                for (i = 0; i < 3; i++) {
                    if (M724Caught(lbl_1_bss_0.team[i]) == 0) {
                        mask |= 1 << (i + 1);
                    }
                }
                game->resultMask = mask;
                MgSeqModeNext();
            }
            break;
        case MGSEQ_MODE_FINISH:
            if (game->bgm != -1 && (GMesStatGet(MgSeqTimerGMesIDGet()) & 0x10)) {
                HuAudSStreamFadeOut(game->bgm, 1000);
                game->bgm = -1;
            }
            {
            s32 frame = MgSeqFrameNoGet();
            if (frame == 0) {
                s32 i;

                survived = 0;
                for (i = 0; i < 3; i++) {
                    team = lbl_1_bss_0.team[i];
                    if (M724Caught(team) == 0) {
                        survived = 1;
                    }
                    win[i + 1] = -1;
                }
                if (!survived) {
                    s32 no;

                    win[0] = M724SoloCharNoGet(lbl_1_bss_0.solo);
                    no = M724SoloNoGet(lbl_1_bss_0.solo);
                    if (!_CheckFlag(0x10010)) {
                        GwPlayer[no].mgCoinBonus = 10;
                    }
                    game->soloWon = 1;
                } else {
                    s32 i;

                    win[0] = -1;
                    for (i = 0; i < 3; i++) {
                        s32 no;

                        team = lbl_1_bss_0.team[i];
                        win[i + 1] = M724PlayerWinIdGet(team);
                        no = M724PlayerNoGet(team);
                        if (!_CheckFlag(0x10010)) {
                            GwPlayer[no].mgCoinBonus = 10;
                        }
                    }
                    game->soloWon = 0;
                }
                game->phase = 0;
                if (lbl_1_bss_0.timer && lbl_1_bss_0.timer->stopF == 0) {
                    lbl_1_bss_0.timer->stopF = 1;
                    lbl_1_bss_0.timer->mode = 1;
                }
                MgSeqWinSet(win[0], win[1], win[2], win[3]);
            }
            }
            break;
        case MGSEQ_MODE_PREWIN:
            frame = MgSeqFrameNoGet();
            switch (game->phase) {
                case 0:
                    if (game->soloWon == 0) {
                        MgSeqModeChangeOff();
                        game->phase = 3;
                    } else {
                        fn_1_4220(1);
                        game->phase = 1;
                    }
                    break;
                case 1:
                    if (fn_1_440C() == 1) {
                        fn_1_4398();
                        game->phase++;
                    }
                    break;
                case 2:
                    if (frame >= 0x78) {
                        game->phase = 0;
                        MgSeqModeNext();
                    }
                    break;
                case 3:
                    timeUp = 0;
                    waited = 0;
                    if (frame >= 0x3C) {
                        waited = 1;
                    }
                    if (frame >= 0x708) {
                        timeUp = 1;
                    }
                    if (game->unk28 >> 4 == game->resultMask) {
                        timeUp = 1;
                    }
                    if (timeUp && waited) {
                        MgSeqModeNext();
                    }
                    break;
            }
            break;
    }
    MgActorExec();
    fn_1_7678(lbl_1_bss_0.list);
    fn_1_6EBC(lbl_1_bss_0.hook);
    fn_1_16D8(game);
}

f32 fn_1_1B48(f32 pos, f32 *vel)
{
    f32 avg = *vel;

    *vel = *vel - lbl_1_bss_30[0];
    avg = 0.5f * (avg + *vel);
    return pos + avg;
}

#pragma auto_inline off
void fn_1_1B9C(Vec *out, Vec *a, Vec *b, s32 cur, s32 max)
{
    Vec v;

    v.x = M724Lerp(a->x, b->x, cur, max);
    v.y = M724Lerp(a->y, b->y, cur, max);
    v.z = M724Lerp(a->z, b->z, cur, max);
    *out = v;
}
#pragma auto_inline reset

void fn_1_1DB8(Vec *out, Vec *a, Vec *b, s32 cur, s32 max)
{
    Vec v;

    v.x = fn_1_19E4(a->x, b->x, cur, max);
    v.y = fn_1_19E4(a->y, b->y, cur, max);
    v.z = fn_1_19E4(a->z, b->z, cur, max);
    *out = v;
}

void fn_1_201C(Vec *out, Vec *a, Vec *b, s32 cur, s32 max)
{
    Vec v;

    v.x = fn_1_1A60(a->x, b->x, cur, max);
    v.y = fn_1_1A60(a->y, b->y, cur, max);
    v.z = fn_1_1A60(a->z, b->z, cur, max);
    *out = v;
}

void fn_1_2298(Vec *out, Vec *p0, Vec *p1, Vec *p2, f32 t)
{
    Vec v;

    v.x = fn_1_1AE4(p0->x, p1->x, p2->x, t);
    v.y = fn_1_1AE4(p0->y, p1->y, p2->y, t);
    v.z = fn_1_1AE4(p0->z, p1->z, p2->z, t);
    *out = v;
}

#pragma auto_inline off
void fn_1_250C(Vec *in, Vec *out)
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
#pragma auto_inline reset

#pragma dont_inline on
void fn_1_26BC(f32 *angle)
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

void fn_1_275C(Vec *rot)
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

#pragma auto_inline off
f32 fn_1_2934(f32 x, f32 y)
{
    return sqrtf(x * x + y * y);
}
#pragma auto_inline reset

static inline f32 M724Len2D(f32 x, f32 y)
{
    return sqrtf(x * x + y * y);
}

/* Scale the 2D vector (x, y) down so its length is at most max. */
void fn_1_2A68(f32 *x, f32 *y, f32 max)
{
    f32 vx;
    f32 vy;
    f32 mag;

    vy = *y;
    vx = *x;
    mag = M724Len2D(vx, vy);
    if (mag > max) {
        *x = max * (*x / mag);
        *y = max * (*y / mag);
    }
}

/* Same clamp for an integer vector. */
void fn_1_2C10(s32 *x, s32 *y, f32 max)
{
    f32 vx;
    f32 vy;
    f32 mag;

    vy = *y;
    vx = *x;
    mag = M724Len2D(vx, vy);
    if (mag > max) {
        *x = max * (*x / mag);
        *y = max * (*y / mag);
    }
}

#pragma auto_inline off
/* Rescale the 2D vector (x, y) to length scale * min(|v|, max) / max, keeping its direction. */
void fn_1_2E60(f32 *x, f32 *y, f32 max, f32 scale)
{
    f32 vx;
    f32 vy;
    f32 len;
    f32 cur;

    vy = *y;
    vx = *x;
    len = M724Len2D(vx, vy);
    cur = len;
    if (cur != 0.0f) {
        if (cur > max) {
            cur = max;
        }
        scale = scale * (cur / max);
        *x = scale * (*x / len);
        *y = scale * (*y / len);
    }
}
#pragma auto_inline reset
static inline void M724Norm2D(Vec *in, Vec *out)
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

/* Play a sound effect panned by where `pos` is seen from camera `cam`; the pan is clamped to minPan..maxPan. */
void fn_1_33C4(s32 seId, Vec *pos, s32 vol, f32 minPan, f32 maxPan, s32 cam)
{
    Vec camPos;
    Vec camUp;
    Vec camTarget;
    Vec dir;
    Vec n;
    Mtx mtx;
    f32 sum;
    f32 inv;
    f32 len;
    f32 pan;

    Hu3DCameraPosGet(cam, &camPos, &camUp, &camTarget);
    camTarget.y = camPos.y;
    PSVECSubtract(pos, &camPos, &dir);
    dir.y = 0.0f;
    sum = dir.x * dir.x + dir.z * dir.z;
    len = sqrtf(sum);
    if (len == 0.0f) {
        n.x = 0.0f;
        n.y = 0.0f;
        n.z = 0.0f;
    } else {
        inv = 1.0f / len;
        n.x = dir.x * inv;
        n.y = 0.0f;
        n.z = dir.z * inv;
    }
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

f32 fn_1_3A30(Vec *pos, s32 cam)
{
    Vec camPos;
    Vec camUp;
    Vec camTarget;
    Vec dir;
    Vec n;
    Mtx mtx;
    f32 sum;
    f32 inv;
    f32 len;

    Hu3DCameraPosGet(cam, &camPos, &camUp, &camTarget);
    camTarget.y = camPos.y;
    PSVECSubtract(pos, &camPos, &dir);
    dir.y = 0.0f;
    sum = dir.x * dir.x + dir.z * dir.z;
    len = sqrtf(sum);
    if (len == 0.0f) {
        n.x = 0.0f;
        n.y = 0.0f;
        n.z = 0.0f;
    } else {
        inv = 1.0f / len;
        n.x = dir.x * inv;
        n.y = 0.0f;
        n.z = dir.z * inv;
    }
    C_MTXLookAt(mtx, &camPos, &camUp, &camTarget);
    PSMTXMultVecSR(mtx, &dir, &n);
    return n.z;
}

#pragma dont_inline on
void *fn_1_3C5C(u32 size)
{
    return HuMemDirectMallocNum(0, size, 0x10000000);
}

void *fn_1_3C8C(u32 size)
{
    return HuMemDirectMallocNum(0, size, 0x10000000);
}

void fn_1_3CBC(void *ptr)
{
    HuMemDirectFree(ptr);
}

void fn_1_3CE4(void *ptr)
{
    HuMemDirectFree(ptr);
}

#pragma dont_inline reset

void fn_1_3D0C(void)
{
    lbl_1_bss_30[0] = (1.0f / 60.0f) * ((1.0f / 60.0f) * lbl_1_data_158[0]);
}

void fn_1_3D48(void)
{
    s32 i;
    Vec eye;
    Vec target;

    for (i = 0; i < 16; i++) {
        lbl_1_bss_38[i] = lbl_1_bss_58[i] = -1;
    }
    lbl_1_bss_78 = 0;
    lbl_1_bss_7A = -1;
    lbl_1_bss_7E = 0;
    lbl_1_bss_84 = 0.0f;
    lbl_1_bss_90.x = lbl_1_bss_90.y = lbl_1_bss_90.z = 0.0f;
    lbl_1_bss_9C.x = lbl_1_bss_9C.y = lbl_1_bss_9C.z = 0.0f;
    lbl_1_bss_A8 = 0.0f;
    lbl_1_bss_AC = 0;
    CRot.x = -20.0f;
    CRot.y = 0.0f;
    CRot.z = 0.0f;
    Center.x = 0.0f;
    Center.y = 150.0f;
    Center.z = 0.0f;
    CZoom = 8000.0f;
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 45.0f, 20.0f, 60000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 640, 480);
    omAddObjEx(lbl_1_bss_0.man, 0x7FDA, 0, 0, -1, fn_1_5850);
    eye.x = 0.0f;
    eye.y = 1868.0f;
    eye.z = 983.0f;
    target.x = 0.0f;
    target.y = -375.0f;
    target.z = 0.0f;
    fn_1_51A4(eye, target);
}

void fn_1_40A8(void)
{
    s32 i;

    for (i = 0; i < lbl_1_bss_78; i++) {
        Hu3DModelKill(lbl_1_bss_58[i]);
        lbl_1_bss_38[i] = lbl_1_bss_58[i] = -1;
    }
}

void fn_1_4130(s32 dataNum)
{
    if (lbl_1_bss_78 < 16) {
        lbl_1_bss_38[lbl_1_bss_78] = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
        lbl_1_bss_58[lbl_1_bss_78] = Hu3DModelCameraCreate(lbl_1_bss_38[lbl_1_bss_78], 1);
        Hu3DCameraMotionOff(lbl_1_bss_58[lbl_1_bss_78]);
        lbl_1_bss_78++;
    }
}

void fn_1_4220(s16 idx)
{
    if (lbl_1_bss_58[idx] != -1) {
        if (lbl_1_bss_7A != -1) {
            Hu3DCameraMotionOff(lbl_1_bss_58[lbl_1_bss_7A]);
        }
        Hu3DCameraMotionStart(lbl_1_bss_58[idx], 1);
        lbl_1_bss_7A = idx;
        lbl_1_bss_7C = 1;
    }
}

void fn_1_42DC(s16 idx)
{
    if (lbl_1_bss_58[idx] != -1) {
        if (lbl_1_bss_7A != -1) {
            Hu3DCameraMotionOff(lbl_1_bss_58[lbl_1_bss_7A]);
        }
        Hu3DCameraMotionOn(lbl_1_bss_58[idx], 1);
        lbl_1_bss_7A = idx;
        lbl_1_bss_7C = 1;
    }
}

void fn_1_4398(void)
{
    if (lbl_1_bss_7A != -1) {
        Hu3DCameraMotionOff(lbl_1_bss_58[lbl_1_bss_7A]);
        lbl_1_bss_7A = -1;
        lbl_1_bss_7C = 0;
    }
}

u8 fn_1_440C(void) {
    u8 var_r31;

    if (!((u8) lbl_1_bss_7C)) {
        return 1U;
    }
    if (Hu3DMotionEndCheck(lbl_1_bss_58[lbl_1_bss_7A]) == 1) {
        var_r31 = 0;
    } else {
        var_r31 = 1;
    }
    lbl_1_bss_7C = var_r31;
    return 0U;
}

void fn_1_4494(s32 frames, f32 amp)
{
    Vec pos;
    Vec target;
    Vec up;

    if (lbl_1_bss_7A == -1) {
        if (lbl_1_bss_7E == 0) {
            Hu3DCameraPosGet(1, &pos, &up, &target);
            lbl_1_bss_B0.x = pos.x;
            lbl_1_bss_B0.y = pos.y;
            lbl_1_bss_B0.z = pos.z;
            lbl_1_bss_BC.x = target.x;
            lbl_1_bss_BC.y = target.y;
            lbl_1_bss_BC.z = target.z;
            lbl_1_bss_8C = 0.0f;
        }
        lbl_1_bss_7E = 1;
        lbl_1_bss_80 = frames;
        lbl_1_bss_84 = amp;
        lbl_1_bss_88 = 1.0f / frames;
    }
}

void fn_1_45E0(void)
{
    Vec pos;
    Vec target;
    Vec up;
    Vec shake;
    Vec dPos;
    Vec dTarget;

    Hu3DCameraPosGet(1, &pos, &up, &target);
    if (--lbl_1_bss_80 < 0) {
        lbl_1_bss_7E = 0;
        Hu3DCameraPosSetV(1, &lbl_1_bss_B0, &up, &lbl_1_bss_BC);
        return;
    }
    lbl_1_bss_8C += lbl_1_bss_88;
    if (lbl_1_bss_8C > 1.0f) {
        lbl_1_bss_8C = 1.0f;
    }
    shake.x = -lbl_1_bss_84 + (lbl_1_bss_84 - -lbl_1_bss_84) * frandf();
    shake.y = -lbl_1_bss_84 + (lbl_1_bss_84 - -lbl_1_bss_84) * frandf();
    shake.z = 0.0f;
    PSVECScale(&shake, &shake, lbl_1_bss_8C);
    PSVECAdd(&lbl_1_bss_B0, &shake, &lbl_1_bss_90);
    PSVECAdd(&lbl_1_bss_BC, &shake, &lbl_1_bss_9C);
    PSVECSubtract(&lbl_1_bss_90, &pos, &dPos);
    PSVECSubtract(&lbl_1_bss_9C, &target, &dTarget);
    PSVECScale(&dPos, &dPos, 0.5f);
    PSVECScale(&dTarget, &dTarget, 0.5f);
    PSVECAdd(&dPos, &pos, &pos);
    PSVECAdd(&dTarget, &target, &target);
    Hu3DCameraPosSetV(1, &pos, &up, &target);
}

void fn_1_4828(void)
{
    Vec pos;
    Vec target;
    Vec up;

    if (lbl_1_bss_7A == -1) {
        if (lbl_1_bss_7E == 0) {
            Hu3DCameraPosGet(1, &pos, &up, &target);
            lbl_1_bss_B0.x = pos.x;
            lbl_1_bss_B0.y = pos.y;
            lbl_1_bss_B0.z = pos.z;
            lbl_1_bss_BC.x = target.x;
            lbl_1_bss_BC.y = target.y;
            lbl_1_bss_BC.z = target.z;
        }
        lbl_1_bss_7E = 2;
    }
}

void fn_1_48F0(void)
{
    Vec pos = lbl_1_bss_B0;
    Vec target = lbl_1_bss_BC;
    Vec up;
    Vec tmp;
    f32 s;

    lbl_1_bss_A8 += 0.5f;
    fn_1_26BC(&lbl_1_bss_A8);
    s = sin(3.141592653589793 * lbl_1_bss_A8 / 180.0);
    pos.y += 100.0f * s;
    pos.x += 50.0f * s;
    tmp = fn_1_5048(pos, target);
    up.x = tmp.x;
    up.y = tmp.y;
    up.z = tmp.z;
    Hu3DCameraPosSetV(1, &pos, &up, &target);
    fn_1_4B90();
    if (lbl_1_bss_AC == 1) {
        if (lbl_1_bss_A8 == 0.0f || lbl_1_bss_A8 == 180.0f) {
            lbl_1_bss_AC = 0;
            lbl_1_bss_7E = 0;
        }
    }
}

void fn_1_4AF8(Vec eye, Vec target)
{
    lbl_1_bss_B0.x = eye.x;
    lbl_1_bss_B0.y = eye.y;
    lbl_1_bss_B0.z = eye.z;
    lbl_1_bss_BC.x = target.x;
    lbl_1_bss_BC.y = target.y;
    lbl_1_bss_BC.z = target.z;
    fn_1_4B90();
}

/* Camera look-at: recomputes CRot/Center/CZoom from the current camera pose. */
void fn_1_4B90(void)
{
    Vec pos;
    Vec target;
    Vec up;
    Vec d;
    f32 dot;
    f32 roll;

    Hu3DCameraPosGet(1, &pos, &up, &target);
    Center.x = target.x;
    Center.y = target.y;
    Center.z = target.z;
    PSVECSubtract(&pos, &target, &d);
    CRot.x = 180.0 * (atan2(-d.y, sqrtf(d.x * d.x + d.z * d.z)) / 3.141592653589793);
    CRot.y = 180.0 * (atan2(d.x, d.z) / 3.141592653589793);
    if (lbl_1_bss_7A != -1) {
        Vec a = fn_1_5048(pos, target);
        Vec b = fn_1_5104(pos, target, up);

        dot = PSVECDotProduct(&a, &b);
        roll = 57.29578f * acosf(dot);
        if (up.y < 0.0f) {
            roll = 360.0f - roll;
        }
        CRot.z = roll;
    } else {
        CRot.z = 0.0f;
    }
    CZoom = sqrtf(d.z * d.z + (d.x * d.x + d.y * d.y));
}

Vec fn_1_5048(Vec eye, Vec target)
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
    return up;
}

/* Up vector of the look-at frame built with an explicit reference up. */
Vec fn_1_5104(Vec eye, Vec target, Vec up)
{
    Vec newUp;
    Vec dir;
    Vec right;

    PSVECSubtract(&target, &eye, &dir);
    PSVECNormalize(&dir, &dir);
    PSVECCrossProduct(&up, &dir, &right);
    PSVECNormalize(&right, &right);
    PSVECCrossProduct(&dir, &right, &newUp);
    PSVECNormalize(&newUp, &newUp);
    return newUp;
}

/* Camera object callback: keeps CRot/Center/CZoom in sync while a camera motion plays,
 * rebuilds the orbit camera (mode 0), shakes it (mode 1) or runs the wobble (mode 2). */
void fn_1_5850(OMOBJ *obj)
{
    if (lbl_1_bss_7A != -1) {
        fn_1_4B90();
    }
    if (lbl_1_bss_7E == 0) {
        f32 rx = CRot.x;
        f32 ry = CRot.y;
        f32 rz = CRot.z;
        Vec eye;
        Vec center;
        Vec up;
        Vec u;
        Vec axis;

        eye.x = Center.x + CZoom * (sin(3.141592653589793 * ry / 180.0) * cos(3.141592653589793 * rx / 180.0));
        eye.y = Center.y + CZoom * -sin(3.141592653589793 * rx / 180.0);
        eye.z = Center.z + CZoom * (cos(3.141592653589793 * ry / 180.0) * cos(3.141592653589793 * rx / 180.0));
        center.x = Center.x;
        center.y = Center.y;
        center.z = Center.z;
        u.x = sin(3.141592653589793 * ry / 180.0) * sin(3.141592653589793 * rx / 180.0);
        u.y = cos(3.141592653589793 * rx / 180.0);
        u.z = cos(3.141592653589793 * ry / 180.0) * sin(3.141592653589793 * rx / 180.0);
        PSVECSubtract(&eye, &center, &axis);
        PSVECNormalize(&axis, &axis);
        up.x = u.x * (axis.x * axis.x + (1.0f - axis.x * axis.x) * cos(3.141592653589793 * rz / 180.0))
             + u.y * (axis.x * axis.y * (1.0 - cos(3.141592653589793 * rz / 180.0)) - axis.z * sin(3.141592653589793 * rz / 180.0))
             + u.z * (axis.x * axis.z * (1.0 - cos(3.141592653589793 * rz / 180.0)) + axis.y * sin(3.141592653589793 * rz / 180.0));
        up.y = u.y * (axis.y * axis.y + (1.0f - axis.y * axis.y) * cos(3.141592653589793 * rz / 180.0))
             + u.x * (axis.x * axis.y * (1.0 - cos(3.141592653589793 * rz / 180.0)) + axis.z * sin(3.141592653589793 * rz / 180.0))
             + u.z * (axis.y * axis.z * (1.0 - cos(3.141592653589793 * rz / 180.0)) - axis.x * sin(3.141592653589793 * rz / 180.0));
        up.z = u.z * (axis.z * axis.z + (1.0f - axis.z * axis.z) * cos(3.141592653589793 * rz / 180.0))
             + (u.x * (axis.x * axis.z * (1.0 - cos(3.141592653589793 * rz / 180.0)) - axis.y * sin(3.141592653589793 * rz / 180.0))
                + u.y * (axis.y * axis.z * (1.0 - cos(3.141592653589793 * rz / 180.0)) + axis.x * sin(3.141592653589793 * rz / 180.0)));
        PSVECNormalize(&up, &up);
        Hu3DCameraPosSetV(1, &eye, &up, &center);
    } else if (lbl_1_bss_7E != 0) {
        if (lbl_1_bss_7A == -1) {
            switch (lbl_1_bss_7E) {
                case 1:
                    fn_1_45E0();
                    break;
                case 2:
                    fn_1_48F0();
                    break;
            }
        }
    }
}
/* Camera setup: orient the camera at eye looking to target, then sync CRot/Center/CZoom. */
void fn_1_51A4(Vec eye, Vec target)
{
    Vec up = fn_1_5048(eye, target);

    Hu3DCameraPosSetV(1, &eye, &up, &target);
    fn_1_4B90();
}

/* Circle test on the XZ plane between two bodies (radius sum). */
u8 fn_1_67E0(M724BODY *a, M724BODY *b)
{
    Vec pa = a->pos;
    Vec pb = b->pos;
    Vec d;
    f32 ra;
    f32 rb;

    pa.y = 0.0f;
    pb.y = 0.0f;
    ra = a->radius;
    rb = b->radius;
    PSVECSubtract(&pa, &pb, &d);
    if (PSVECMag(&d) > ra + rb) {
        return 0;
    }
    return 1;
}

/* Sphere test between two bodies (radius sum). */
u8 fn_1_68BC(M724BODY *a, M724BODY *b)
{
    Vec pa = a->pos;
    Vec pb = b->pos;
    Vec d;
    f32 ra = a->radius;
    f32 rb = b->radius;

    PSVECSubtract(&pa, &pb, &d);
    if (PSVECMag(&d) > ra + rb) {
        return 0;
    }
    return 1;
}

/* Circle against segment test plus a height test: TRUE when `a` is not above `b`. */
u8 fn_1_6978(M724BODY *a, M724BODY *b)
{
    f32 top;
    f32 diff;

    if (!fn_1_6A9C(a, b)) {
        return 0;
    }
    top = a->pos.y - a->radius;
    diff = top - b->pos.y;
    if (0.0f < diff) {
        return 0;
    }
    return 1;
}

/* TRUE when the XZ point is inside the body's circle. */
u8 fn_1_6A20(Vec *pos, M724BODY *obj)
{
    f32 dx = pos->x - obj->pos.x;
    f32 dz = pos->z - obj->pos.z;
    f32 r = obj->radius;

    if (dx * dx + dz * dz > r * r) {
        return 0;
    }
    return 1;
}

/* TRUE when the circle `a` touches the segment `b` (from pos to (radius, endZ)) on the XZ plane. */
u8 fn_1_6A9C(M724BODY *a, M724BODY *b)
{
    f32 cross;
    f32 dist;
    f32 r0;
    f32 dz0;
    f32 dx0;
    f32 r1;
    f32 dz1;
    f32 dx1;
    u8 inside0;
    u8 inside1;
    Vec seg;
    Vec ap;
    Vec n;
    Vec nn;
    Vec d;
    Vec hit;

    dx0 = b->pos.x - a->pos.x;
    dz0 = b->pos.z - a->pos.z;
    r0 = a->radius;
    if (dx0 * dx0 + dz0 * dz0 > r0 * r0) {
        inside0 = 0;
    } else {
        inside0 = 1;
    }
    if (inside0) {
        return 1;
    }
    dx1 = b->radius - a->pos.x;
    dz1 = b->endZ - a->pos.z;
    r1 = a->radius;
    if (dx1 * dx1 + dz1 * dz1 > r1 * r1) {
        inside1 = 0;
    } else {
        inside1 = 1;
    }
    if (inside1) {
        return 1;
    }
    cross = 0.0f;
    seg.x = seg.y = seg.z = 0.0f;
    ap.x = ap.y = ap.z = 0.0f;
    n.x = n.y = n.z = 0.0f;
    nn.x = nn.y = nn.z = 0.0f;
    d.x = d.y = d.z = 0.0f;
    hit.x = hit.y = hit.z = 0.0f;
    seg.x = b->radius - b->pos.x;
    seg.z = b->endZ - b->pos.z;
    ap.x = a->pos.x - b->pos.x;
    ap.z = a->pos.z - b->pos.z;
    cross = seg.x * ap.z + seg.z * ap.x;
    if (cross == 0.0f) {
        hit.x = a->pos.x;
        hit.z = a->pos.z;
    } else {
        n.x = seg.z * cross;
        n.z = -(seg.x * cross);
        fn_1_250C(&n, &nn);
        d.x = b->pos.x - a->pos.x;
        d.z = b->pos.z - a->pos.z;
        dist = fabsf(nn.x * d.x + nn.z * d.z);
        if (dist > a->radius) {
            return 0;
        }
        hit.x = a->pos.x + nn.x * dist;
        hit.z = a->pos.z + nn.z * dist;
    }
    if (b->pos.x < hit.x && hit.x < b->radius) {
        return 1;
    }
    if (b->radius < hit.x && hit.x < b->pos.x) {
        return 1;
    }
    if (b->pos.z < hit.z && hit.z < b->endZ) {
        return 1;
    }
    if (b->endZ < hit.z && hit.z < b->pos.z) {
        return 1;
    }
    return 0;
}

/* Body collision pass: clear the hit bits, then test every body pair and record which ids touched. */
void fn_1_6EBC(M724HOOK *self)
{
    s32 i;
    s32 j;

    for (i = 0; i < self->count; i++) {
        self->bodies[i]->block = 0;
        self->bodies[i]->hit = 0;
    }
    for (i = 0; i < self->count; i++) {
        if (self->bodies[i]->kind && self->bodies[i]->mask) {
            for (j = 0; j < self->count; j++) {
                if (!(self->bodies[i]->block & self->bodies[j]->id) && self->bodies[j]->kind && i != j
                    && (self->bodies[i]->mask & self->bodies[j]->id)) {
                    switch (self->bodies[i]->shape) {
                        case 0:
                            switch (self->bodies[j]->shape) {
                                case 0:
                                    if (fn_1_68BC(self->bodies[i], self->bodies[j]) == 1) {
                                        self->bodies[i]->hit |= self->bodies[j]->id;
                                        self->bodies[j]->hit |= self->bodies[i]->id;
                                    }
                                    break;
                                case 1:
                                    if (fn_1_6978(self->bodies[i], self->bodies[j]) == 1) {
                                        self->bodies[i]->hit |= self->bodies[j]->id;
                                        self->bodies[j]->hit |= self->bodies[i]->id;
                                    }
                                    break;
                                case 2:
                                    if (fn_1_67E0(self->bodies[i], self->bodies[j]) == 1) {
                                        self->bodies[i]->hit |= self->bodies[j]->id;
                                        self->bodies[j]->hit |= self->bodies[i]->id;
                                    }
                                    break;
                            }
                            break;
                        case 1:
                            break;
                        case 2:
                            switch (self->bodies[j]->shape) {
                                case 2:
                                    if (fn_1_67E0(self->bodies[i], self->bodies[j]) == 1) {
                                        self->bodies[i]->hit |= self->bodies[j]->id;
                                        self->bodies[j]->hit |= self->bodies[i]->id;
                                    }
                                    break;
                            }
                            break;
                    }
                    self->bodies[i]->block |= self->bodies[j]->id;
                    self->bodies[j]->block |= self->bodies[i]->id;
                }
            }
        }
    }
}

M724COURSE *fn_1_7460(M724COURSE *self)
{
    memset(self, 0, sizeof(M724COURSE));
    return self;
}

void *fn_1_749C(void *self, s16 del)
{
    if (self) {
        if (del > 0) {
            fn_1_3CBC(self);
        }
    }
    return self;
}

/* Builds the wall table from a segment array and the course center (average of the segment midpoints). */
void fn_1_74E8(M724COURSE *self, M724SEG *seg, s32 count)
{
    M724SEGENT *ent = self->ent;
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

/* Per-frame course update: for every registered solid body, test it against every wall segment. */
void fn_1_7678(M724COURSE *self)
{
    s32 i;
    s32 j;

    for (i = 0; i < self->objMax; i++) {
        self->objs[i]->prev = self->objs[i]->id;
        self->objs[i]->id = -1;
        if (self->objs[i]->kind == 1) {
            for (j = 0; j < self->count; j++) {
                fn_1_773C(self, i, j);
            }
        }
    }
}

/* Push body `obj` out of wall segment `seg`: find the closest point of the wall, and if the body overlaps it,
 * move the body to the side of the wall that faces the course center and record the push direction. */
void fn_1_773C(M724COURSE *self, s32 obj, s32 seg)
{
    M724CBODY *body = self->objs[obj];
    M724SEGENT *ent = &self->ent[seg];
    M724SEG *wall = ent->seg;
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
    dist = fn_1_2934(d.x, d.z);
    if (dist < body->radius) {
        center = self->center;
        toBody.x = center.x - body->pos->x;
        toBody.y = 0.0f;
        toBody.z = center.z - body->pos->z;
        distBody = fn_1_2934(toBody.x, toBody.z);
        toFoot.x = center.x - foot.x;
        toFoot.y = 0.0f;
        toFoot.z = center.z - foot.z;
        distFoot = fn_1_2934(toFoot.x, toFoot.z);
        if (distBody < distFoot) {
            body->push.x = d.x;
            body->push.z = d.z;
        } else if (distBody > distFoot) {
            body->push.x = d.x = -d.x;
            body->push.z = d.z = -d.z;
        } else {
            if (toFoot.x < 0.0f) {
                body->push.x = d.x = -fabsf(ent->d.z);
            } else {
                body->push.x = d.x = fabsf(ent->d.z);
            }
            if (toFoot.z < 0.0f) {
                body->push.z = d.z = -fabsf(ent->d.x);
            } else {
                body->push.z = d.z = fabsf(ent->d.x);
            }
        }
        fn_1_250C(&d, &nrm);
        body->pos->x = foot.x + nrm.x * body->radius;
        body->pos->z = foot.z + nrm.z * body->radius;
        body->id = seg;
    }
}

extern M750VFUNC lbl_1_data_210[];

#pragma dont_inline on
#pragma dont_inline reset

/* Start motion `mot` on the lone player's character unless it is already playing (or `force`). */
void fn_1_7F04(M724SOLO *self, u32 mot, u8 force, u8 loop, f32 speed)
{
    if (self->curMot != mot || force) {
        u32 attr;

        CharModelAttrSet(self->charNo, 0x40000002);
        if (!loop) {
            attr = 0x40000001;
        } else {
            attr = 0;
        }
        CharMotionShiftSet(self->charNo, mot, 0.0f, speed, attr);
        self->curMot = mot;
    }
}

/* Make the lone player's model follow the null3 locator of its stage model. */
void fn_1_7FB8(M724SOLO *self)
{
    Vec rot;
    Vec trans;
    Vec sum;
    Mtx mtx;

    Hu3DMotionCalc(self->stageMdl[1]);
    Hu3DModelObjMtxGet(self->stageMdl[1], lbl_1_data_198, mtx);
    Hu3DMtxTransGet(mtx, &trans);
    PSVECAdd(&self->pos, &trans, &sum);
    Hu3DModelPosSetV(self->mdl, &sum);
    Hu3DModelPosSetV(self->stageMdl[0], &trans);
    Hu3DMtxRotGet(mtx, &rot);
    rot.y += 180.0f;
    PSVECAdd(&self->rot, &rot, &sum);
    Hu3DModelRotSetV(self->mdl, &sum);
    Hu3DModelRotSetV(self->stageMdl[0], &rot);
}

#pragma dont_inline on
/* Same follow, blended between the null3 locator and the null4 / null5 one (null5 for character 3) over cur / max. */
void fn_1_807C(M724SOLO *self, s32 cur, s32 max)
{
    Mtx mtx;
    Mtx mtxB;
    Vec rot;
    Vec trans;
    Vec transB;
    Vec off;
    Vec sum;
    Vec blend;
    Vec p0;
    Vec *pb;
    Vec *pa;
    Vec p1;

    Hu3DMotionCalc(self->stageMdl[1]);
    Hu3DModelObjMtxGet(self->stageMdl[1], lbl_1_data_198, mtx);
    if (self->charNo != 3) {
        Hu3DModelObjMtxGet(self->stageMdl[1], lbl_1_data_1A4, mtxB);
    } else {
        Hu3DModelObjMtxGet(self->stageMdl[1], lbl_1_data_1B0, mtxB);
    }
    Hu3DMtxTransGet(mtx, &trans);
    Hu3DMtxTransGet(mtxB, &transB);
    p1 = transB;
    pb = &p1;
    p0 = trans;
    pa = &p0;
    fn_1_1B9C(&blend, pa, pb, cur, max);
    off.x = blend.x;
    off.y = blend.y;
    off.z = blend.z;
    PSVECAdd(&self->pos, &off, &sum);
    Hu3DModelPosSetV(self->mdl, &sum);
    Hu3DModelPosSetV(self->stageMdl[0], &trans);
    Hu3DMtxRotGet(mtx, &rot);
    rot.y += 180.0f;
    PSVECAdd(&self->rot, &rot, &sum);
    Hu3DModelRotSetV(self->mdl, &sum);
    Hu3DModelRotSetV(self->stageMdl[0], &rot);
}
#pragma dont_inline reset

/* Solo vtbl update: run the current state function. */
void fn_1_8204(register M724SOLO *thisP)
{
    if (fn_1_10ED0(&thisP->stateFn)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x10
            bl __ptmf_scall
            nop
        }
    }
}

/* Solo state: waits during the intro, shows the models at frame 0xF0 and hides them again at 0x190, then hands over in the main mode. */
void fn_1_824C(M724SOLO *self)
{
    s32 frame;
    M724PMF next;

    switch (MgSeqModeGet()) {
        case MGSEQ_MODE_FADEIN:
            frame = MgSeqFrameNoGet();
            switch (self->step) {
                case 0:
                    if (frame >= 0xF0) {
                        self->step++;
                        Hu3DModelAttrReset(self->mdl, 0x40000002);
                        Hu3DModelAttrReset(self->stageMdl[0], 0x40000002);
                    }
                    break;
                case 1:
                    if (frame >= 0x190) {
                        self->step++;
                        Hu3DModelAttrSet(self->mdl, 0x40000002);
                        Hu3DModelAttrSet(self->stageMdl[0], 0x40000002);
                    }
                    break;
            }
            break;
        case MGSEQ_MODE_MAIN:
            self->step2 = 0;
            self->step = 0;
            next = lbl_1_data_1BC;
            self->stateFn = next;
            break;
    }
    fn_1_7FB8(self);
}

static inline void M724SoloStateSet(M724SOLO *self, M724PMF fn)
{
    self->stateFn = fn;
}

/* Solo main state: read the sticks (the left one drives enemy A, the sub stick enemy B) or let the COM AI do it,
 * show the models while idle, follow the stage model locator, and hand over to 87E8 once the main mode is over. */
void fn_1_8410(M724SOLO *self)
{
    Vec stick;

    if (self->iscom == 1) {
        fn_1_904C(self);
    } else {
        self->stk[0] = HuPadStkX[self->padNo];
        self->stk[1] = HuPadStkY[self->padNo];
        self->stk[2] = HuPadSubStkX[self->padNo];
        self->stk[3] = HuPadSubStkY[self->padNo];
    }
    stick.x = self->stk[0];
    stick.y = 0.0f;
    stick.z = -self->stk[1];
    fn_1_2E60(&stick.x, &stick.z, 56.0f, 0.2f);
    fn_1_E944(lbl_1_bss_0.enemyA, stick);
    stick.x = self->stk[2];
    stick.y = 0.0f;
    stick.z = -self->stk[3];
    fn_1_2E60(&stick.x, &stick.z, 44.0f, 0.4f);
    fn_1_FE90(lbl_1_bss_0.enemyB, stick);
    if (0.0f == self->stk[0] && 0.0f == self->stk[1] && 0.0f == self->stk[2] && 0.0f == self->stk[3]) {
        Hu3DModelAttrSet(self->mdl, 0x40000002);
        Hu3DModelAttrSet(self->stageMdl[0], 0x40000002);
    } else {
        Hu3DModelAttrReset(self->mdl, 0x40000002);
        Hu3DModelAttrReset(self->stageMdl[0], 0x40000002);
    }
    fn_1_7FB8(self);
    if (MgSeqModeGet() != MGSEQ_MODE_MAIN) {
        Hu3DModelAttrSet(self->stageMdl[0], 0x40000002);
        M724SoloStateSet(self, lbl_1_data_1C8);
    }
}

void fn_1_87E4(void) {

}

/* 7FB8 and 807C bodies for 87E8. */
#define M724_FOLLOW(self) \
    { \
        Mtx mtx; \
        Vec sum; \
        Vec trans; \
        Vec rot; \
        Hu3DMotionCalc((self)->stageMdl[1]); \
        Hu3DModelObjMtxGet((self)->stageMdl[1], lbl_1_data_198, mtx); \
        Hu3DMtxTransGet(mtx, &trans); \
        PSVECAdd(&(self)->pos, &trans, &sum); \
        Hu3DModelPosSetV((self)->mdl, &sum); \
        Hu3DModelPosSetV((self)->stageMdl[0], &trans); \
        Hu3DMtxRotGet(mtx, &rot); \
        rot.y += 180.0f; \
        PSVECAdd(&(self)->rot, &rot, &sum); \
        Hu3DModelRotSetV((self)->mdl, &sum); \
        Hu3DModelRotSetV((self)->stageMdl[0], &rot); \
    }

#define M724_BLEND(self, cur, max) \
    { \
        Mtx mtxB; \
        Mtx mtx; \
        Vec p1; \
        Vec p0; \
        Vec blend; \
        Vec sum; \
        Vec off; \
        Vec transB; \
        Vec trans; \
        Vec rot; \
        Vec *pb; \
        Vec *pa; \
        Hu3DMotionCalc((self)->stageMdl[1]); \
        Hu3DModelObjMtxGet((self)->stageMdl[1], lbl_1_data_198, mtx); \
        if ((self)->charNo != 3) { \
            Hu3DModelObjMtxGet((self)->stageMdl[1], lbl_1_data_1A4, mtxB); \
        } else { \
            Hu3DModelObjMtxGet((self)->stageMdl[1], lbl_1_data_1B0, mtxB); \
        } \
        Hu3DMtxTransGet(mtx, &trans); \
        Hu3DMtxTransGet(mtxB, &transB); \
        p1 = transB; \
        pb = &p1; \
        p0 = trans; \
        pa = &p0; \
        fn_1_1B9C(&blend, pa, pb, (cur), (max)); \
        off.x = blend.x; \
        off.y = blend.y; \
        off.z = blend.z; \
        PSVECAdd(&(self)->pos, &off, &sum); \
        Hu3DModelPosSetV((self)->mdl, &sum); \
        Hu3DModelPosSetV((self)->stageMdl[0], &trans); \
        Hu3DMtxRotGet(mtx, &rot); \
        rot.y += 180.0f; \
        PSVECAdd(&(self)->rot, &rot, &sum); \
        Hu3DModelRotSetV((self)->mdl, &sum); \
        Hu3DModelRotSetV((self)->stageMdl[0], &rot); \
    }

#define M724_MOTION(self, mot, loop, speed)     {         u32 m_ = (mot);         if ((self)->curMot == m_) { (void)m_; /* MATCH HACK */ }         CharModelAttrSet((self)->charNo, 0x40000002);         CharMotionShiftSet((self)->charNo, m_, 0.0f, (speed), (loop) ? 0 : 0x40000001);         (self)->curMot = m_;     }

static inline u8 M724GameSoloWon(M724GAME *game)
{
    return game->soloWon;
}

#pragma auto_inline off
/* Solo state after the main mode: plays the finish sequence (the stage model animates, the lone player is blended
 * onto the stage locators) and, in the winner mode, the win or lose motion. */
void fn_1_87E8(M724SOLO *self)
{
    s32 frame;
    s32 cur;
    M724GAME *game;
    u8 won;
    u8 wonCopy;

    switch (MgSeqModeGet()) {
        case MGSEQ_MODE_FINISH:
        case MGSEQ_MODE_PREWIN:
            frame = MgSeqFrameNoGet();
            switch (self->step) {
                case 0:
                    M724_MOTION(self, self->motList[0], 0, 10.0f)
                    self->step2 = 0;
                    M724_FOLLOW(self)
                    self->step++;
                    break;
                case 1:
                    M724_FOLLOW(self)
                    if (++self->step2 >= 10) {
                        M724_MOTION(self, self->motList[1], 0, 4.0f)
                        self->step2 = 0;
                        game = lbl_1_bss_0.game;
                        won = game->soloWon;
                        wonCopy = won;
                        if (wonCopy == 1) {
                            self->step++;
                        } else {
                            self->step = 10;
                        }
                    }
                    break;
                case 2:
                    cur = ++self->step2;
                    M724_BLEND(self, cur, 0x3C)
                    if (self->step2 >= 0x3C) {
                        self->step2 = 0;
                        self->step++;
                    }
                    break;
                case 3:
                    self->rot.y = fn_1_1980(0.0f, 90.0f, ++self->step2, 0x28);
                    M724_BLEND(self, 0x3C, 0x3C)
                    if (self->step2 >= 0x28) {
                        M724_MOTION(self, self->motList[0], 0, 4.0f)
                        self->step++;
                    }
                    break;
                case 10:
                    self->rot.y = fn_1_1980(0.0f, 90.0f, ++self->step2, 0x28);
                    M724_FOLLOW(self)
                    if (self->step2 >= 0x28) {
                        M724_MOTION(self, self->motList[0], 0, 4.0f)
                        self->step++;
                    }
                    break;
            }
            break;
        case MGSEQ_MODE_WINNER:
            if (self->no == MgSeqFrameNoGet()) {
                if (M724GameSoloWon(lbl_1_bss_0.game) == 1) {
                    M724_MOTION(self, self->winMot, 1, 4.0f)
                } else {
                    M724_MOTION(self, self->loseMot, 1, 4.0f)
                }
            }
            break;
    }
}
#pragma auto_inline reset

#pragma cplusplus on
extern "C" {
/* Solo helper: tick the enemy A pick cooldown, then try the pick functions until one succeeds and steer. */
void fn_1_90B8(M724SOLO *self)
{
    M724PMF opts[3] = { 0 };
    s32 i;

    opts[0] = lbl_1_data_1D4;
    opts[1] = lbl_1_data_1E0;
    opts[2] = lbl_1_data_1EC;
    if (self->foe[0].cooling == 1) {
        if (--self->foe[0].cool < 0) {
            self->foe[0].cooling = 0;
            self->foe[0].cool = 0;
        }
    }
    for (i = 0; i < 3; i++) {
        self->tryFn = opts[i];
        if (M724_TRY(self, self->tryFn) == 1) {
            break;
        }
    }
    fn_1_95CC(self);
}
}
#pragma cplusplus reset

#pragma dont_inline on
/* Solo AI step: snapshot the enemies, then pick new targets for both unless the hold off is running. */
void fn_1_904C(M724SOLO *self)
{
    fn_1_9CB8(self);
    fn_1_9DC0(self);
    if (self->holdOff <= 0) {
        fn_1_90B8(self);
        fn_1_96A8(self);
    } else {
        self->holdOff--;
    }
    fn_1_9E08(self);
}
#pragma dont_inline reset

static inline Vec M724PlayerPos(M724PLAYER *p)
{
    return p->pos;
}

static inline MGPLAYER *M724Mg(M724PLAYER *p)
{
    return p->mg;
}

/* Collect the positions (y = 0) of the free team players that are in a stun state; returns how many. */
s32 fn_1_9E80(M724SOLO *self, Vec *out)
{
    s32 n = 0;
    s32 i;
    Vec pos;

    for (i = 0; i < 3; i++) {
        if (M724Caught(lbl_1_bss_0.team[i]) == 1) {
            continue;
        }
        if (M724Mg(lbl_1_bss_0.team[i])->stunType == 0) {
            continue;
        }
        pos = M724PlayerPos(lbl_1_bss_0.team[i]);
        out[n].x = pos.x;
        out[n].y = pos.y;
        out[n].z = pos.z;
        out[n].y = 0.0f;
        n++;
    }
    return n;
}

/* Collect the positions (y = 0) of the free team players closer than radius to center; returns how many. */
s32 fn_1_9F8C(M724SOLO *self, Vec center, f32 radius, Vec *out)
{
    s32 n = 0;
    s32 i;
    Vec flat;
    Vec d;
    Vec pos;
    Vec *dst;

    center.y = 0.0f;
    for (i = 0; i < 3; i++) {
        if (M724Caught(lbl_1_bss_0.team[i]) == 1) {
            continue;
        }
        pos = M724PlayerPos(lbl_1_bss_0.team[i]);
        flat.x = pos.x;
        flat.y = pos.y;
        flat.z = pos.z;
        flat.y = 0.0f;
        PSVECSubtract(&flat, &center, &d);
        if (PSVECMag(&d) < radius) {
            dst = &out[n++];
            dst->x = flat.x;
            dst->y = flat.y;
            dst->z = flat.z;
        }
    }
    return n;
}

/* Enemy A pick: aim at a random free-and-stunned team player, unless the cooldown runs or the dice say wait. */
#pragma dont_inline on
s32 fn_1_94BC(M724SOLO *self)
{
    Vec cand[4];
    s32 n;
    Vec *pick;

    if (self->foe[0].cooling == 1) {
        return 0;
    }
    n = fn_1_9E80(self, cand);
    if (n == 0) {
        return 0;
    }
    if (100.0f * frandf() >= lbl_1_rodata_738[self->dif]) {
        self->foe[0].cooling = 1;
        self->foe[0].cool = lbl_1_rodata_758[self->dif];
        return 0;
    }
    pick = &cand[frand() % n];
    self->foe[0].target.x = pick->x;
    self->foe[0].target.y = pick->y;
    self->foe[0].target.z = pick->z;
    self->foe[0].arrived = 0;
    return 1;
}
#pragma dont_inline reset

/* Enemy A pick: aim at a nearest team player within range (random among equals). */
#pragma dont_inline on
s32 fn_1_925C(M724SOLO *self)
{
    Vec pts[4];
    Vec near[4];
    Vec d;
    s32 n;
    s32 m;
    s32 i;
    s32 dist;
    f32 best;
    Vec *dst;
    Vec *pick;

    if (self->foe[0].cooling == 1) {
        return 0;
    }
    n = fn_1_9F8C(self, self->foe[0].pos, 1600.0f, pts);
    if (n == 0) {
        return 0;
    }
    if (100.0f * frandf() >= lbl_1_rodata_738[self->dif]) {
        self->foe[0].cooling = 1;
        self->foe[0].cool = lbl_1_rodata_758[self->dif];
        return 0;
    }
    m = 0;
    best = 1000000.0f;
    for (i = 0; i < n; i++) {
        PSVECSubtract(&pts[i], &self->foe[0].pos, &d);
        dist = PSVECMag(&d);
        if (best < dist) {
            continue;
        }
        if (best > dist) {
            best = dist;
            m = 0;
        }
        dst = &near[m++];
        dst->x = pts[i].x;
        dst->y = pts[i].y;
        dst->z = pts[i].z;
    }
    pick = &near[frand() % m];
    self->foe[0].target.x = pick->x;
    self->foe[0].target.y = pick->y;
    self->foe[0].target.z = pick->z;
    self->foe[0].arrived = 0;
    return 1;
}
#pragma dont_inline reset

/* Enemy B pick: aim at the nearest free (not stunned) team player in range, preferring those not on the line
 * between the two enemies; if only players behind enemy A qualify, hold the pick off for 5 frames. */
#pragma dont_inline on
s32 fn_1_98F0(M724SOLO *self)
{
    Vec pts[4];
    Vec near[4];
    Vec stunned[4];
    Vec dAB;
    Vec dirAB;
    Vec dirP;
    Vec d;
    s32 dist;
    s32 n;
    u8 hit;
    s32 nStun;
    s32 m;
    s32 i;
    s32 j;
    f32 best;
    f32 lenAB;
    f32 dev;
    Vec *dst;
    Vec *pick;

    if (self->foe[1].cooling == 1) {
        return 0;
    }
    n = fn_1_9F8C(self, self->foe[1].pos, 1600.0f, pts);
    hit = 0;
    if (n == 0) {
        return 0;
    }
    m = 0;
    best = 1000000.0f;
    PSVECSubtract(&self->foe[0].pos, &self->foe[1].pos, &dAB);
    dAB.y = 0.0f;
    PSVECNormalize(&dAB, &dirAB);
    lenAB = PSVECMag(&dAB);
    nStun = fn_1_9E80(self, stunned);
    for (i = 0; i < n; i++) {
        for (j = 0; j < nStun; j++) {
            PSVECSubtract(&pts[i], &stunned[i], &d); /* original indexes stunned by i, not j */
            if (0.0f == PSVECMag(&d)) {
                break;
            }
        }
        if (j != nStun) {
            continue;
        }
        PSVECSubtract(&pts[i], &self->foe[1].pos, &dAB);
        dAB.y = 0.0f;
        PSVECNormalize(&dAB, &dirP);
        dist = PSVECMag(&dAB);
        PSVECSubtract(&dirAB, &dirP, &dirP);
        dev = PSVECMag(&dirP);
        if (dist > lenAB && dev < 0.8f) {
            hit = 1;
            continue;
        }
        if (best < dist) {
            continue;
        }
        if (best > dist) {
            best = dist;
            m = 0;
        }
        dst = &near[m++];
        dst->x = pts[i].x;
        dst->y = pts[i].y;
        dst->z = pts[i].z;
    }
    if (m == 0) {
        if (hit) {
            self->holdOff = 5;
        }
        return 0;
    }
    if (100.0f * frandf() >= lbl_1_rodata_748[self->dif]) {
        self->foe[1].cooling = 1;
        self->foe[1].cool = lbl_1_rodata_758[self->dif];
        return 0;
    }
    pick = &near[frand() % m];
    self->foe[1].target.x = pick->x;
    self->foe[1].target.y = pick->y;
    self->foe[1].target.z = pick->z;
    self->foe[1].arrived = 0;
    return 1;
}
#pragma dont_inline reset

/* Shared random pick: once the wait is over, choose a new spot in the zone opposite to the other enemy's. */
s32 fn_1_A0B8(M724SOLO *self, M724FOE *foe, M724FOE *other)
{
    s16 quad;

    if (foe->arrived == 0) {
        return 0;
    }
    quad = other->quad;
    foe->wait--;
    if (foe->wait <= 0) {
        s16 opposite[4] = { 3, 2, 1, 0 };
        s16 spots[16];
        s32 i;
        s16 n;

        foe->zone = (s16)(s32)opposite[quad];
        i = 0;
        n = 0;
        for (; i < lbl_1_rodata_728[foe->zone]; i++) {
            if (i != foe->spot) {
                spots[n++] = i;
            }
        }
        foe->spot = spots[frand() % n];
        foe->target.x = lbl_1_data_17C[foe->zone][foe->spot * 2];
        foe->target.y = 0.0f;
        foe->target.z = lbl_1_data_17C[foe->zone][foe->spot * 2 + 1];
        foe->arrived = 0;
        return 1;
    }
    return 0;
}

/* Enemy A pick through the random spots. */
#pragma dont_inline on
s32 fn_1_9224(M724SOLO *self)
{
    return fn_1_A0B8(self, &self->foe[0], &self->foe[1]);
}
#pragma dont_inline reset

/* Enemy B pick through the random spots. */
#pragma dont_inline on
s32 fn_1_97DC(M724SOLO *self)
{
    return fn_1_A0B8(self, &self->foe[1], &self->foe[0]);
}
#pragma dont_inline reset

/* Solo helper: steer towards the enemy A target; once close enough, pick a random wait of 60..179 frames. */
#pragma dont_inline on
void fn_1_95CC(M724SOLO *self)
{
    Vec d;

    if (self->foe[0].arrived != 1) {
        PSVECSubtract(&self->foe[0].target, &self->foe[0].pos, &d);
        self->comStk[0] = 5.6f * d.x;
        self->comStk[1] = 5.6f * -d.z;
        fn_1_2A68(&self->comStk[0], &self->comStk[1], 56.0f);
        if (fn_1_2934(d.x, d.z) < 10.0f) {
            self->foe[0].wait = frand() % 0x78 + 0x3C;
            self->foe[0].arrived = 1;
        }
    }
}
#pragma dont_inline reset

/* Same as 95CC for enemy B. */
#pragma dont_inline on
void fn_1_9814(M724SOLO *self)
{
    Vec d;

    if (self->foe[1].arrived != 1) {
        PSVECSubtract(&self->foe[1].target, &self->foe[1].pos, &d);
        self->comStk[2] = 5.6f * d.x;
        self->comStk[3] = 5.6f * -d.z;
        fn_1_2A68(&self->comStk[2], &self->comStk[3], 56.0f);
        if (fn_1_2934(d.x, d.z) < 10.0f) {
            self->foe[1].wait = frand() % 0x78 + 0x3C;
            self->foe[1].arrived = 1;
        }
    }
}
#pragma dont_inline reset

#pragma cplusplus on
extern "C" {
/* Solo helper: tick the enemy B pick cooldown, then try the pick functions until one succeeds and steer. */
void fn_1_96A8(M724SOLO *self)
{
    M724PMF opts[2] = { 0 };
    s32 i;

    opts[0] = lbl_1_data_1F8;
    opts[1] = lbl_1_data_204;
    if (self->foe[1].cooling == 1) {
        if (--self->foe[1].cool < 0) {
            self->foe[1].cooling = 0;
            self->foe[1].cool = 0;
        }
    }
    for (i = 0; i < 2; i++) {
        self->tryFn = opts[i];
        if (M724_TRY(self, self->tryFn) == 1) {
            break;
        }
    }
    fn_1_9814(self);
}
}
#pragma cplusplus reset

/* Snapshot both enemies' positions and which side of the lone player they are on. */
void fn_1_9CB8(M724SOLO *self)
{
    M724ENEMY *enemyA = lbl_1_bss_0.enemyA;
    Vec posA = enemyA->pos;
    M724ENEMY *enemyB;
    Vec posB;
    Vec copyA;
    Vec copyB;
    Vec *pA;
    Vec *pB;

    self->foe[0].pos.x = posA.x;
    self->foe[0].pos.y = posA.y;
    self->foe[0].pos.z = posA.z;
    enemyB = lbl_1_bss_0.enemyB;
    posB = enemyB->pos;
    self->foe[1].pos.x = posB.x;
    self->foe[1].pos.y = posB.y;
    self->foe[1].pos.z = posB.z;
    copyA = self->foe[0].pos;
    pA = &copyA;
    self->foe[0].quad = fn_1_9E2C(self, pA);
    copyB = self->foe[1].pos;
    pB = &copyB;
    self->foe[1].quad = fn_1_9E2C(self, pB);
}

/* Use the COM stick values as this frame's input. */
void fn_1_9E08(M724SOLO *self)
{
    self->stk[0] = self->comStk[0];
    self->stk[1] = self->comStk[1];
    self->stk[2] = self->comStk[2];
    self->stk[3] = self->comStk[3];
}

/* Which half-plane of the enemy a point is in: bit 0 when x < 0, bit 1 when z < 0. */
s32 fn_1_9E2C(void *self, Vec *v)
{
    s16 quad = 0;

    if (v->x < 0.0f) {
        quad += 1;
    }
    if (v->z < 0.0f) {
        quad += 2;
    }
    return quad;
}

void fn_1_A258(void)
{
    lbl_1_bss_C8[0] = (1.0f / 60.0f) * ((1.0f / 60.0f) * lbl_1_data_178[0]);
}


/* Destructor of a member object that has nothing left to do: only the null checks remain. */
static inline void M724DtorNop(void *self, s16 del)
{
    if (self) {
        if (del > 0) {
            fn_1_3CBC(self);
        }
    }
}

/* Dtor stub of a class with two embedded objects (their destructors are empty): free when `del` > 0. */
void *fn_1_A38C(void *self, s16 del)
{
    if (self) {
        M724DtorNop((u8 *)self + 0x98, 0);
        M724DtorNop((u8 *)self + 0x48, 0);
        if (del > 0) {
            fn_1_3CBC(self);
        }
    }
    return self;
}

/* Dtor stub of a class with one embedded object: free when `del` > 0. */
void *fn_1_A3F0(void *self, s16 del)
{
    if (self) {
        M724DtorNop((u8 *)self + 0x84, 0);
        if (del > 0) {
            fn_1_3CBC(self);
        }
    }
    return self;
}

/* Start motion `mot` on the team player's character unless it is already playing (or `force`). */
void fn_1_AB1C(M724PLAYER *self, u32 mot, u8 force, u8 once, f32 shift)
{
    if (self->curMot == mot && !force) {
        return;
    }
    CharModelAttrSet(self->winId, 0x40000002);
    CharMotionShiftSet(self->winId, mot, 0.0f, shift, !once ? 0x40000001 : 0);
    self->curMot = mot;
}

/* Team player vtbl update: run the current state function. */
void fn_1_B320(register M724PLAYER *thisP)
{
    if (fn_1_10ED0(&thisP->stateFn)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x10
            bl __ptmf_scall
            nop
        }
    }
}

void fn_1_BA7C(void) {

}

/* Which half-plane of the enemy a point is in: bit 0 when x < 0, bit 1 when z < 0 (twin of 9E2C). */
s32 fn_1_C61C(void *self, Vec *v)
{
    s16 quad = 0;

    if (v->x < 0.0f) {
        quad += 1;
    }
    if (v->z < 0.0f) {
        quad += 2;
    }
    return quad;
}

/* Team player: when the lone player's enemy A has caught it, fly off away from enemy A, play the catch sound and
 * switch to the caught state. Returns 1 when caught this frame. */
u8 fn_1_BEDC(M724PLAYER *self)
{
    M724ENEMY *enemy;
    Vec *pe;
    Vec *pa;
    Vec d;
    Vec dir;
    Vec q;
    Vec enemyPos;
    Vec at;
    M724PMF next;

    if ((self->hit & 0x100) != 0) {
        self->hit = 0;
        self->caught = 1;
        self->unk5C = 0.0f;
        enemy = lbl_1_bss_0.enemyA;
        enemyPos = enemy->pos;
        pe = &enemyPos;
        q = *pe;
        if (self->pos.x >= 200.0f && self->pos.z > 300.0f) {
            dir.x = 1.0f;
            dir.y = 0.0f;
            dir.z = 0.0f;
        } else {
            PSVECSubtract(&self->pos, &q, &d);
            fn_1_250C(&d, &dir);
        }
        self->vel.x = (1.0f / 60.0f) * (100.0f * (12.0f * dir.x));
        self->vel.y = 100.0f * lbl_1_bss_D0[0];
        self->vel.z = (1.0f / 60.0f) * (100.0f * (12.0f * dir.z));
        MgPlayerDespawn(self->mg);
        Hu3DModelAttrReset(self->mdl, 1);
        omVibrate(self->no, 0x5A, 4, 4);
        MgActorColAttrSet(self->mg->actor, 0x10);
        MgPlayerAttrSet(self->mg, 1);
        MgPlayerAttrSet(self->mg, 0x300);
        self->cbody.kind = 0;
        at = self->pos;
        pa = &at;
        fn_1_303C(0x5AF, pa, -1436.0f, -496.0f, 104.0f, 127.0f, 48.0f, 80.0f, 1);
        fn_1_AB1C(self, self->motCaught, 0, 0, 4.0f);
        next = lbl_1_data_27C;
        self->stateFn = next;
        return 1;
    }
    return 0;
}

/* Team player: reacts to the hit bits set by the enemy narrow hooks: enemy B stuns it (knocked back along the
 * line from enemy B) and the touch bits set unk66 for the hooks. */
void fn_1_C200(M724PLAYER *self)
{
    M724ENEMY *enemy;
    Vec *pe;
    Vec *pa;
    f32 deg;
    f32 dx;
    f32 dz;
    f32 ang;
    f32 deg2;
    Vec d;
    Vec q;
    Vec enemyPos;
    Vec at;

    if ((self->hit & 0x200) != 0 && self->mg->stunType != 5) {
        enemy = lbl_1_bss_0.enemyB;
        enemyPos = enemy->pos;
        pe = &enemyPos;
        q = *pe;
        PSVECSubtract(&self->pos, &q, &d);
        dz = d.z;
        dx = d.x;
        ang = atan2(dx, dz);
        deg2 = ang;
        deg = 57.29578f * deg2;
        MgPlayerStunSet(self->mg, 1, deg, 0);
        if (self->mg->mode != 6) {
            omVibrate(self->no, 0x2D, 4, 4);
            at = self->pos;
            pa = &at;
            fn_1_303C(0x5AE, pa, -1436.0f, -496.0f, 104.0f, 127.0f, 48.0f, 80.0f, 1);
        }
    }
    if ((self->hit & 0xF0) != 0) {
        if (self->cbody.id == -1) {
            self->unk66 = 0;
        } else {
            self->unk66 = 1;
        }
    } else {
        self->unk66 = 0;
    }
    self->hit = 0;
}

/* COM goal 3: when another team player gets caught by enemy A (and the hit mask matches), or at random odds,
 * run away from it. Returns 1 when the goal was set. */
s32 fn_1_D568(M724PLAYER *self)
{
    M724PLAYER *other;
    Vec q;
    Vec at;
    Vec r;
    u8 caught;
    s32 i;
    s32 j;

    if (self->cooling[2] == 1) {
        return 0;
    }
    for (i = 1; i < 4; i++) {
        j = i - 1;
        other = lbl_1_bss_0.team[j];
        if (j == self->grp) {
            continue;
        }
        /* BEDC (the caught check) for `other` */
        {
            M724PMF next;
            Vec at2;
            Vec enemyPos;
            Vec q2;
            Vec dir;
            Vec d;
            M724ENEMY *enemy;
            Vec *pe;
            Vec *pa2;

            if ((other->hit & 0x100) != 0) {
                other->hit = 0;
                other->caught = 1;
                other->unk5C = 0.0f;
                enemy = lbl_1_bss_0.enemyA;
                enemyPos = enemy->pos;
                pe = &enemyPos;
                q2 = *pe;
                if (other->pos.x >= 200.0f && other->pos.z > 300.0f) {
                    dir.x = 1.0f;
                    dir.y = 0.0f;
                    dir.z = 0.0f;
                } else {
                    PSVECSubtract(&other->pos, &q2, &d);
                    fn_1_250C(&d, &dir);
                }
                other->vel.x = (1.0f / 60.0f) * (100.0f * (12.0f * dir.x));
                other->vel.y = 100.0f * lbl_1_bss_D0[0];
                other->vel.z = (1.0f / 60.0f) * (100.0f * (12.0f * dir.z));
                MgPlayerDespawn(other->mg);
                Hu3DModelAttrReset(other->mdl, 1);
                omVibrate(other->no, 0x5A, 4, 4);
                MgActorColAttrSet(other->mg->actor, 0x10);
                MgPlayerAttrSet(other->mg, 1);
                MgPlayerAttrSet(other->mg, 0x300);
                other->cbody.kind = 0;
                at2 = other->pos;
                pa2 = &at2;
                fn_1_303C(0x5AF, pa2, -1436.0f, -496.0f, 104.0f, 127.0f, 48.0f, 80.0f, 1);
                fn_1_AB1C(other, other->motCaught, 0, 0, 4.0f);
                next = lbl_1_data_27C;
                other->stateFn = next;
                caught = 1;
            } else {
                caught = 0;
            }
        }
        if (caught == 1) {
            continue;
        }
        if ((self->body[1].hit & lbl_1_rodata_8B4[j]) != 0) {
            break;
        }
    }
    if (i == 4) {
        return 0;
    }
    if (100.0f * frandf() >= lbl_1_rodata_8FC[self->dif]) {
        self->cooling[2] = 1;
        self->cool[2] = lbl_1_rodata_90C[self->dif];
        return 0;
    }
    {
        Vec *pa;
        Vec *pr;

        at = other->pos;
        pa = &at;
        q = *pa;
        r = q;
        pr = &r;
        fn_1_C92C(self, pr, 1);
    }
    self->goal = 3;
    return 1;
}

/* Enemy A: react to the wall hit (cbody.id, set by the course walls). The outer walls 4..7 bounce it back with a
 * bit of extra speed, the inner objects 0..3 reflect it along the push direction. Both show the hit effect and play
 * the hit sound. */
void fn_1_EE54(M724ENEMY *self)
{
    Vec pos1;
    Vec rot1;
    Vec v;
    Vec n;
    Vec d;
    Vec r;
    Vec kick;
    Vec pos2;
    Vec rot2;
    Vec snd1;
    Vec snd2;
    Vec *ps1;
    Vec *ps2;
    s32 k;
    f32 speed;

    if (self->cbody.id != -1 && self->cbody.id != self->cbody.prev) {
    switch (self->cbody.id) {
        case 4:
        case 5:
        case 6:
        case 7:
            k = self->cbody.id - 4;
            if (0.0f != lbl_1_rodata_B00[k * 2]) {
                self->vel.x = lbl_1_rodata_B00[k * 2] * (4.0f + fabsf(self->vel.x));
            }
            if (0.0f != lbl_1_rodata_B00[k * 2 + 1]) {
                self->vel.z = lbl_1_rodata_B00[k * 2 + 1] * (4.0f + fabsf(self->vel.z));
            }
            pos1.x = 140.0f * lbl_1_rodata_B20[k * 2];
            pos1.y = 0.0f;
            pos1.z = 140.0f * lbl_1_rodata_B20[k * 2 + 1];
            rot1.x = 0.0f;
            rot1.y = lbl_1_rodata_B40[k];
            rot1.z = 0.0f;
            PSVECAdd(&pos1, &self->pos, &pos1);
            CharEffectHitCreate(1, &pos1, &rot1);
            snd1 = pos1;
            ps1 = &snd1;
            fn_1_303C(0x5AD, ps1, -1436.0f, -496.0f, 104.0f, 127.0f, 48.0f, 80.0f, 1);
            break;
        case 0:
        case 1:
        case 2:
        case 3:
            speed = fn_1_2934(self->vel.z, self->vel.x);
            v.x = self->cbody.push.x;
            v.y = 0.0f;
            v.z = self->cbody.push.z;
            fn_1_250C(&v, &n);
            v.x = -self->vel.x;
            v.y = 0.0f;
            v.z = -self->vel.z;
            fn_1_250C(&v, &d);
            v.x = 2.0f * n.x - d.x;
            v.y = 0.0f;
            v.z = 2.0f * n.z - d.z;
            fn_1_250C(&v, &r);
            PSVECScale(&r, &self->vel, speed);
            PSVECScale(&n, &kick, 4.0f);
            PSVECAdd(&self->vel, &kick, &self->vel);
            pos2.x = 140.0f * -n.x;
            pos2.y = 0.0f;
            pos2.z = 140.0f * -n.z;
            rot2.x = 0.0f;
            rot2.y = 57.29578f * atan2f(self->cbody.push.x, self->cbody.push.z);
            rot2.z = 0.0f;
            PSVECAdd(&pos2, &self->pos, &pos2);
            CharEffectHitCreate(1, &pos2, &rot2);
            snd2 = pos2;
            ps2 = &snd2;
            fn_1_303C(0x5AD, ps2, -1436.0f, -496.0f, 104.0f, 127.0f, 48.0f, 80.0f, 1);
            break;
    }
    }
}

/* Enemy A: react to the hit flags set by its narrow hook. 0x200 (touched enemy B) pushes the two apart, 2 / 4 / 8
 * (touched a team player) bounces it off that player. */
void fn_1_F3FC(M724ENEMY *self)
{
    Vec otherPos;
    Vec otherVel;
    Vec d;
    Vec dn;
    Vec ovn;
    Vec v;
    Vec sum;
    Vec sn;
    Vec pos;
    Vec rot;
    Vec hp;
    Vec d2;
    Vec n;
    Vec vn;
    Vec s;
    Vec sdir;
    Vec pos2;
    Vec vel2;
    Vec snd;
    Vec at;
    s32 i;
    M724ENEMY *other;
    M724ENEMY *other2;
    M724PLAYER *pl;
    Vec *pp;
    Vec *pv;
    Vec *ps;
    Vec *pa;
    f32 speed;

    if ((self->flags & 0x200) != 0) {
        other = lbl_1_bss_0.enemyB;
        pos2 = other->pos;
        pp = &pos2;
        otherPos = *pp;
        other2 = lbl_1_bss_0.enemyB;
        vel2 = other2->vel;
        pv = &vel2;
        otherVel = *pv;
        d.x = self->pos.x - otherPos.x;
        d.y = 0.0f;
        d.z = self->pos.z - otherPos.z;
        fn_1_250C(&d, &dn);
        if (self->unk46 != 0) {
            speed = fn_1_2934(otherVel.z, otherVel.x);
            fn_1_250C(&otherVel, &ovn);
            PSVECAdd(&dn, &ovn, &sum);
            fn_1_250C(&sum, &sn);
            v.x = sn.x * speed / 2.0f;
            v.y = 0.0f;
            v.z = sn.z * speed / 2.0f;
            fn_1_250C(&self->vel, &ovn);
            speed = 4.0f + fn_1_2934(self->vel.z, self->vel.x);
            PSVECAdd(&dn, &ovn, &sum);
            fn_1_250C(&sum, &sn);
            PSVECScale(&sum, &sn, speed);
            PSVECAdd(&v, &sn, &self->vel);
        }
        pos.x = 140.0f * -dn.x;
        pos.y = 0.0f;
        pos.z = 140.0f * -dn.z;
        rot.x = 0.0f;
        rot.y = 57.29578f * atan2f(d.x, d.z);
        rot.z = 0.0f;
        PSVECAdd(&pos, &self->pos, &pos);
        CharEffectHitCreate(1, &pos, &rot);
        snd = pos;
        ps = &snd;
        fn_1_303C(0x5AD, ps, -1436.0f, -496.0f, 104.0f, 127.0f, 48.0f, 80.0f, 1);
    }
    if ((self->flags & 0xE) != 0) {
        f32 speed;

        for (i = 0; i < 3; i++) {
            if ((self->flags & lbl_1_rodata_B5C[i]) != 0) {
                pl = lbl_1_bss_0.team[i];
                at = pl->pos;
                hp.x = at.x;
                hp.y = at.y;
                hp.z = at.z;
                break;
            }
        }
        d2.x = self->pos.x - hp.x;
        d2.y = 0.0f;
        d2.z = self->pos.z - hp.z;
        fn_1_250C(&d2, &n);
        fn_1_250C(&self->vel, &vn);
        s.x = 2.0f * n.x + vn.x;
        s.y = 0.0f;
        s.z = 2.0f * n.z + vn.z;
        fn_1_250C(&s, &sdir);
        speed = 1.0f + fn_1_2934(self->vel.z, self->vel.x);
        PSVECScale(&sdir, &self->vel, speed);
    }
}

/* Enemy B: react to the wall hit (cbody.id, set by the course walls). The outer walls 4..7 bounce it back with a
 * bit of extra speed, the inner objects 0..3 reflect it along the push direction. Both show the hit effect and play
 * the hit sound. */
void fn_1_104AC(M724ENEMY *self)
{
    Vec pos1;
    Vec rot1;
    Vec v;
    Vec n;
    Vec d;
    Vec r;
    Vec kick;
    Vec pos2;
    Vec rot2;
    Vec snd1;
    Vec snd2;
    Vec *ps1;
    Vec *ps2;
    s32 k;
    f32 speed;

    if (self->cbody.id != -1 && self->cbody.id != self->cbody.prev) {
    switch (self->cbody.id) {
        case 4:
        case 5:
        case 6:
        case 7:
            k = self->cbody.id - 4;
            if (0.0f != lbl_1_rodata_BAC[k * 2]) {
                self->vel.x = lbl_1_rodata_BAC[k * 2] * (4.0f + fabsf(self->vel.x));
            }
            if (0.0f != lbl_1_rodata_BAC[k * 2 + 1]) {
                self->vel.z = lbl_1_rodata_BAC[k * 2 + 1] * (4.0f + fabsf(self->vel.z));
            }
            pos1.x = 60.0f * lbl_1_rodata_BCC[k * 2];
            pos1.y = 0.0f;
            pos1.z = 60.0f * lbl_1_rodata_BCC[k * 2 + 1];
            rot1.x = 0.0f;
            rot1.y = lbl_1_rodata_BEC[k];
            rot1.z = 0.0f;
            PSVECAdd(&pos1, &self->pos, &pos1);
            CharEffectHitCreate(1, &pos1, &rot1);
            snd1 = pos1;
            ps1 = &snd1;
            fn_1_303C(0x5AD, ps1, -1436.0f, -496.0f, 104.0f, 127.0f, 48.0f, 80.0f, 1);
            break;
        case 0:
        case 1:
        case 2:
        case 3:
            speed = fn_1_2934(self->vel.z, self->vel.x);
            v.x = self->cbody.push.x;
            v.y = 0.0f;
            v.z = self->cbody.push.z;
            fn_1_250C(&v, &n);
            v.x = -self->vel.x;
            v.y = 0.0f;
            v.z = -self->vel.z;
            fn_1_250C(&v, &d);
            v.x = 2.0f * n.x - d.x;
            v.y = 0.0f;
            v.z = 2.0f * n.z - d.z;
            fn_1_250C(&v, &r);
            PSVECScale(&r, &self->vel, speed);
            PSVECScale(&n, &kick, 4.0f);
            PSVECAdd(&self->vel, &kick, &self->vel);
            pos2.x = 45.0f * -n.x;
            pos2.y = 0.0f;
            pos2.z = 45.0f * -n.z;
            rot2.x = 0.0f;
            rot2.y = 57.29578f * atan2f(self->cbody.push.x, self->cbody.push.z);
            rot2.z = 0.0f;
            PSVECAdd(&pos2, &self->pos, &pos2);
            CharEffectHitCreate(1, &pos2, &rot2);
            snd2 = pos2;
            ps2 = &snd2;
            fn_1_303C(0x5AD, ps2, -1436.0f, -496.0f, 104.0f, 127.0f, 48.0f, 80.0f, 1);
            break;
    }
    }
}

/* Enemy B: react to the hit flags set by its narrow hook. 0x100 (touched enemy A) pushes the two apart, 2 / 4 / 8
 * (touched a team player) bounces it off that player. Sets unk46 once it bounced off a team player. */
void fn_1_10A54(M724ENEMY *self)
{
    Vec otherPos;
    Vec otherVel;
    Vec d;
    Vec dn;
    Vec ovn;
    Vec v;
    Vec sum;
    Vec sn;
    Vec pos;
    Vec rot;
    Vec hp;
    Vec d2;
    Vec n;
    Vec vn;
    Vec s;
    Vec sdir;
    Vec pos2;
    Vec vel2;
    Vec at;
    s32 i;
    M724ENEMY *other;
    M724ENEMY *other2;
    M724PLAYER *pl;
    Vec *pp;
    Vec *pv;
    f32 speed;

    self->unk46 = 0;
    if ((self->flags & 0x100) != 0) {
        other = lbl_1_bss_0.enemyA;
        pos2 = other->pos;
        pp = &pos2;
        otherPos = *pp;
        other2 = lbl_1_bss_0.enemyA;
        vel2 = other2->vel;
        pv = &vel2;
        otherVel = *pv;
        speed = fn_1_2934(otherVel.z, otherVel.x);
        d.x = self->pos.x - otherPos.x;
        d.y = 0.0f;
        d.z = self->pos.z - otherPos.z;
        fn_1_250C(&d, &dn);
        fn_1_250C(&otherVel, &ovn);
        v.x = speed * (dn.x * ovn.x);
        v.y = 0.0f;
        v.z = speed * (dn.z * ovn.z);
        fn_1_250C(&self->vel, &ovn);
        sum.x = 2.0f * dn.x + ovn.x;
        sum.y = 0.0f;
        sum.z = 2.0f * dn.z + ovn.z;
        fn_1_250C(&sum, &sn);
        speed = 10.0f + fn_1_2934(self->vel.z, self->vel.x);
        PSVECScale(&sn, &sn, speed);
        PSVECAdd(&v, &sn, &self->vel);
        pos.x = 60.0f * -dn.x;
        pos.y = 0.0f;
        pos.z = 60.0f * -dn.z;
        rot.x = 0.0f;
        rot.y = 57.29578f * atan2f(d.x, d.z);
        rot.z = 0.0f;
        PSVECAdd(&pos, &self->pos, &pos);
        CharEffectHitCreate(1, &pos, &rot);
    }
    if ((self->flags & 0xE) != 0) {
        f32 speed;

        for (i = 0; i < 3; i++) {
            if ((self->flags & lbl_1_rodata_C04[i]) != 0) {
                pl = lbl_1_bss_0.team[i];
                at = pl->pos;
                hp.x = at.x;
                hp.y = at.y;
                hp.z = at.z;
                break;
            }
        }
        d2.x = self->pos.x - hp.x;
        d2.y = 0.0f;
        d2.z = self->pos.z - hp.z;
        fn_1_250C(&d2, &n);
        fn_1_250C(&self->vel, &vn);
        s.x = 2.0f * n.x + vn.x;
        s.y = 0.0f;
        s.z = 2.0f * n.z + vn.z;
        fn_1_250C(&s, &sdir);
        speed = 1.0f + fn_1_2934(self->vel.z, self->vel.x);
        PSVECScale(&sdir, &self->vel, speed);
        self->unk46 = 1;
    }
}

/* Enemy A attack state: react to hits, then fall back to the follow state once the main mode is over. */
void fn_1_ED6C(M724ENEMY *self)
{
    M724PMF next;

    fn_1_EE54(self);
    fn_1_F3FC(self);
    if (MgSeqModeGet() != MGSEQ_MODE_MAIN) {
        next = lbl_1_data_2E0;
        self->stateFn = next;
    }
}

/* Enemy A state after the main mode: slow down while still reacting to hits. */
void fn_1_EDE8(M724ENEMY *self)
{
    self->vel.x *= 0.9f;
    self->vel.z *= 0.9f;
    fn_1_EE54(self);
    fn_1_F3FC(self);
}

/* Play a sound effect with the pan from where `pos` is seen from camera `cam`; the volume goes from volNear to volFar as
 * its depth in front of the camera goes from nearDist to farDist. */
void fn_1_303C(s32 seId, Vec *pos, f32 nearDist, f32 farDist, f32 volNear, f32 volFar, f32 panMin, f32 panMax, s32 cam)
{
    Vec camPos;
    Vec camUp;
    Vec camTarget;
    Vec dir;
    Vec n;
    Mtx mtx;
    f32 pan;
    f32 vol = volFar - volNear;
    f32 distRange = farDist - nearDist;

    Hu3DCameraPosGet(cam, &camPos, &camUp, &camTarget);
    camTarget.y = camPos.y;
    PSVECSubtract(pos, &camPos, &dir);
    dir.y = 0.0f;
    M724Norm2D(&dir, &n);
    C_MTXLookAt(mtx, &camPos, &camUp, &camTarget);
    PSMTXMultVecSR(mtx, &n, &n);
    pan = 127.0f * (1.0f + n.x) / 2.0f;
    if (pan < panMin) {
        pan = panMin;
    } else if (pan > panMax) {
        pan = panMax;
    }
    PSMTXMultVecSR(mtx, &dir, &n);
    if (n.z < nearDist) {
        n.z = nearDist;
    } else if (n.z > farDist) {
        n.z = farDist;
    }
    vol = volNear + vol * ((n.z - nearDist) / distRange);
    HuAudFXPlayVolPan(seId, vol, pan);
}

/* Update the pan and volume of the playing sound effect `seId` (same computation as 303C, which starts a new one):
 * pan from where `pos` is seen from camera `cam`; the volume goes from volNear to volFar as
 * its depth in front of the camera goes from nearDist to farDist. */
void fn_1_3698(s32 seId, Vec *pos, f32 nearDist, f32 farDist, f32 volNear, f32 volFar, f32 panMin, f32 panMax, s32 cam)
{
    Vec camPos;
    Vec camUp;
    Vec camTarget;
    Vec dir;
    Vec n;
    Mtx mtx;
    f32 pan;
    f32 sum;
    f32 inv;
    f32 len;
    f32 volRange = volFar - volNear;
    f32 distRange = farDist - nearDist;

    Hu3DCameraPosGet(cam, &camPos, &camUp, &camTarget);
    camTarget.y = camPos.y;
    PSVECSubtract(pos, &camPos, &dir);
    dir.y = 0.0f;
    sum = dir.x * dir.x + dir.z * dir.z;
    len = sqrtf(sum);
    if (len == 0.0f) {
        n.x = 0.0f;
        n.y = 0.0f;
        n.z = 0.0f;
    } else {
        inv = 1.0f / len;
        n.x = dir.x * inv;
        n.y = 0.0f;
        n.z = dir.z * inv;
    }
    C_MTXLookAt(mtx, &camPos, &camUp, &camTarget);
    PSMTXMultVecSR(mtx, &n, &n);
    pan = 127.0f * (1.0f + n.x) / 2.0f;
    if (pan < panMin) {
        pan = panMin;
    } else if (pan > panMax) {
        pan = panMax;
    }
    PSMTXMultVecSR(mtx, &dir, &n);
    if (n.z < nearDist) {
        n.z = nearDist;
    } else if (n.z > farDist) {
        n.z = farDist;
    }
    volRange = volNear + volRange * ((n.z - nearDist) / distRange);
    HuAudFXPanning(seId, pan);
    HuAudFXVolSet(seId, volRange);
}

/* Team player intro state: walk the player in during the fade in (the motions follow the frame count), then hand
 * over to the main state when the main mode starts. */
void fn_1_B368(M724PLAYER *self)
{
    s32 frame;

    self->prevPos.x = self->pos.x;
    self->prevPos.y = self->pos.y;
    self->prevPos.z = self->pos.z;
    MgActorPosGet(self->mg->actor, &self->pos);
    frame = MgSeqFrameNoGet();
    MgPlayerPadSet(self->mg, 0, 0, HuPadBtnDown[self->mg->padNo] & ~0x300, HuPadBtn[self->mg->padNo] & ~0x300);
    switch (MgSeqModeGet()) {
        case MGSEQ_MODE_FADEIN:
            switch (self->step) {
                case 0:
                    if (frame >= 0x78) {
                        self->step++;
                        {
                            s32 mot = self->mg->omObj->mtnId[1];

                            fn_1_AB1C(self, mot, 0, 0, 4.0f);
                        }
                    }
                    break;
                case 1:
                    frame -= 0x78;
                    self->mg->actor->rotY = fn_1_1980(0.0f, 180.0f, frame, 0x3C);
                    Hu3DModelRotSet(self->mdl, 0.0f, self->mg->actor->rotY, 0.0f);
                    if (frame >= 0x3C) {
                        self->step++;
                        {
                            s32 mot = self->mg->omObj->mtnId[0];

                            fn_1_AB1C(self, mot, 0, 0, 4.0f);
                        }
                    }
                    break;
                case 2:
                    if (frame >= 0x12C) {
                        self->step++;
                        {
                            s32 mot = self->motWait;

                            fn_1_AB1C(self, mot, 0, 1, 4.0f);
                        }
                    }
                    break;
                case 3:
                    if (Hu3DMotionEndCheck(self->mdl) == 1) {
                        self->step++;
                        {
                            s32 mot = self->mg->omObj->mtnId[0];

                            fn_1_AB1C(self, mot, 0, 0, 4.0f);
                        }
                        MgPlayerSpawn(self->mg, &self->pos);
                        MgPlayerComStkOn(self->mg);
                    }
                    break;
                case 4: {
                    f32 xs[4] = { 0.0f, 0.0f, -300.0f, 300.0f };
                    Vec dest = { 0.0f, 0.0f, 300.0f };

                    dest.x = xs[self->grp];
                    if (MgActorVecChase(self->mg, &dest, 6.0f, 1.0f) == 1) {
                        self->step++;
                        MgPlayerComStkOff(self->mg);
                        MgActorRotYSet(self->mg->actor, 180.0f);
                    }
                    break;
                }
            }
            break;
        case MGSEQ_MODE_MAIN: {
            M724PMF next;

            self->step = 0;
            next = lbl_1_data_258;
            self->stateFn = next;
            break;
        }
    }
}

/* Team player main state: follow the COM or pad input, handle being caught or stunned; once the main mode is over
 * (and it was not caught) drop its collision height and go to the finish state. */
#pragma dont_inline on
void fn_1_B7D0(M724PLAYER *self)
{
    M724PMF next;
    COLBODY *col;

    fn_1_DDA4(self);
    if (self->iscom == 1) {
        fn_1_C424(self);
    }
    if (fn_1_BEDC(self) == 0) {
        fn_1_C200(self);
    }
    if (MgSeqModeGet() != MGSEQ_MODE_MAIN && self->caught == 0) {
        col = ColMapActorGetSafe(self->mg->actor->no);
        col->param.radius = 60.0f;
        ColMapActorParamSet(&col->param, self->mg->actor->no);
        self->step = 0;
        next = lbl_1_data_264;
        self->stateFn = next;
    }
}
#pragma dont_inline reset

/* Team player caught state: fly off along the velocity set by BEDC with gravity; after 2 seconds hide the model and
 * go to the (empty) end state. */
void fn_1_B8D0(M724PLAYER *self)
{
    M724PMF next;
    f32 oldY;

    oldY = self->vel.y;
    self->vel.y = self->vel.y + -lbl_1_bss_D0[0];
    oldY = 0.5f * (oldY + self->vel.y);
    self->pos.x += self->vel.x;
    self->pos.z += self->vel.z;
    self->pos.y += oldY;
    Hu3DModelPosSetV(self->mdl, &self->pos);
    MgActorPosSetRaw(self->mg->actor, &self->pos);
    MgActorColAttrSet(self->mg->actor, 0x10);
    self->unk5C += 1.0f / 60.0f;
    if (!(self->unk5C < 2.0f)) {
        Hu3DModelAttrSet(self->mdl, 1);
        {
            s32 mot = self->mg->omObj->mtnId[0];

            fn_1_AB1C(self, mot, 0, 0, 4.0f);
        }
        next = lbl_1_data_270;
        self->stateFn = next;
    }
}

static inline u32 M724GameUnk28Get(M724GAME *game)
{
    return game->unk28;
}

static inline u32 M724GameResultMaskGet(M724GAME *game)
{
    return game->resultMask;
}

static inline void M724GameUnk28Set(M724GAME *game, u32 v)
{
    game->unk28 = v;
}

/* Team player finish state: stand still, and track in game->unk28 which team players are inside
 * the finish zone (bits 0..3) and which have turned to face the camera (bits 4..7). */
void fn_1_BA80(M724PLAYER *self)
{
    u32 mask;
    u8 ready;
    u8 done;
    f32 step;

    fn_1_DDA4(self);
    fn_1_C200(self);
    MgPlayerPadSet(self->mg, 0, 0, HuPadBtnDown[self->mg->padNo] & ~0x300, HuPadBtn[self->mg->padNo] & ~0x300);
    switch (MgSeqModeGet()) {
        case MGSEQ_MODE_FINISH:
        case MGSEQ_MODE_PREWIN:
            switch (self->step) {
                case 0:
                    mask = M724GameUnk28Get(lbl_1_bss_0.game);
                    ready = 0;
                    if (self->holdTime >= 0x3C) {
                        ready = 1;
                    } else {
                        self->holdTime++;
                    }
                    if (self->mg->mode == 0 && self->pos.y < 10.0f) {
                        mask |= 1 << self->grp;
                    } else {
                        mask &= ~(1 << self->grp);
                    }
                    if ((mask & 0xF) == (M724GameResultMaskGet(lbl_1_bss_0.game) & 0xF) && ready) {
                        self->rotY = self->mg->actor->rotY;
                        MgPlayerDespawn(self->mg);
                        fn_1_AB1C(self, self->mg->omObj->mtnId[1], 0, 0, 4.0f);
                        Hu3DModelAttrReset(self->mdl, 1);
                        self->goal = 1;
                        self->step++;
                    }
                    M724GameUnk28Set(lbl_1_bss_0.game, mask);
                    break;
                case 1:
                    step = 3.0f;
                    done = 0;
                    if (self->rotY < 0.0f) {
                        if ((self->rotY += step) >= 0.0f) {
                            self->rotY = 0.0f;
                            done = 1;
                        }
                    } else {
                        if ((self->rotY -= step) <= 0.0f) {
                            self->rotY = 0.0f;
                            done = 1;
                        }
                    }
                    Hu3DModelRotSet(self->mdl, 0.0f, self->rotY, 0.0f);
                    if (done) {
                        u32 mask;

                        mask = M724GameUnk28Get(lbl_1_bss_0.game);
                        mask |= 1 << (self->grp + 4);
                        M724GameUnk28Set(lbl_1_bss_0.game, mask);
                        fn_1_AB1C(self, self->mg->omObj->mtnId[0], 0, 0, 4.0f);
                        self->step++;
                    }
                    break;
            }
            break;
        case MGSEQ_MODE_WINNER:
            if (self->step != 0 && self->no == MgSeqFrameNoGet()) {
                MgPlayerDespawn(self->mg);
                fn_1_AB1C(self, self->motWin, 1, 1, 4.0f);
            }
            break;
    }
}
#pragma dont_inline reset

/* COM: if the second body was hit by enemy B (0x200) and the dice allow it, press the action button (0x100). */
s32 fn_1_DCA0(M724PLAYER *self)
{
    if ((self->body[1].hit & 0x200) == 0) {
        return 0;
    }
    if (100.0f * frandf() >= lbl_1_rodata_8EC[self->dif]) {
        return 0;
    }
    if ((self->modeAttr & 0x10) == 0) {
        self->comBtnDown |= 0x100;
    } else {
        self->comBtn |= 0x100;
    }
    return 1;
}

/* COM: clear the input and note whether the player is in a mode that takes input. */
void fn_1_DD58(M724PLAYER *self)
{
    memset(self->comStk, 0, 0xC);
    self->modeAttr = MgPlayerModeAttrCheck(self->mg, 0x13);
}

/* Remember the last position, read the new one from the actor and move both bodies to it. */
void fn_1_DDA4(M724PLAYER *self)
{
    self->prevPos.x = self->pos.x;
    self->prevPos.y = self->pos.y;
    self->prevPos.z = self->pos.z;
    MgActorPosGet(self->mg->actor, &self->pos);
    self->body[0].pos.x = self->pos.x;
    self->body[0].pos.y = self->pos.y;
    self->body[0].pos.z = self->pos.z;
    self->body[1].pos.x = self->pos.x;
    self->body[1].pos.y = self->pos.y;
    self->body[1].pos.z = self->pos.z;
}

/* Hand the COM input (plus the pad's real buttons) to the player. */
void fn_1_DF40(M724PLAYER *self)
{
    MgPlayerPadSet(self->mg, (s8)(s32)self->comStk[0], (s8)(s32)self->comStk[1],
        self->comBtnDown | (HuPadBtnDown[self->mg->padNo] & ~0x300), self->comBtn | (HuPadBtn[self->mg->padNo] & ~0x300));
}

/* COM: ease the stick direction towards the wanted one, keeping its length. */
void fn_1_DFF0(M724PLAYER *self)
{
    Vec v = { 0.0f, 0.0f, 0.0f };
    f32 ang;
    f32 target;
    f32 diff;
    f32 absd;
    f32 mag;

    v.x = self->comStk[0];
    v.z = self->comStk[1];
    ang = self->comAng;
    target = 57.29578f * atan2f(v.z, v.x);
    diff = target - ang;
    absd = fabsf(diff);
    mag = PSVECMag(&v);
    if (absd > 180.0f) {
        absd = 360.0f - absd;
        if (diff > 0.0f) {
            absd *= -1.0f;
        }
        diff = absd;
    }
    diff *= 0.2f;
    ang += diff;
    fn_1_26BC(&ang);
    self->comAng = ang;
    self->comStk[0] = mag * cos(3.141592653589793 * ang / 180.0);
    self->comStk[1] = mag * sin(3.141592653589793 * ang / 180.0);
}

/* COM: steer towards the target; once there (or when something is in the way) forget the goal and wait. */
#pragma dont_inline on
void fn_1_DE24(M724PLAYER *self)
{
    Vec d;

    if (self->goal != 0) {
        PSVECSubtract(&self->target, &self->pos, &d);
        self->comStk[0] = 5.6f * d.x;
        self->comStk[1] = 5.6f * -d.z;
        fn_1_2A68(&self->comStk[0], &self->comStk[1], 56.0f);
        fn_1_DFF0(self);
        if (fn_1_2934(d.x, d.z) < 50.0f || self->cbody.id != -1) {
            switch (self->goal) {
                case 1:
                case 2:
                    self->wait = 0;
                    break;
                default:
                    self->wait = frand() % 0x78 + 0x3C;
                    break;
            }
            self->goal = 0;
            self->unk12D = 0;
        }
    }
}

/* Goal function table of C424 (copied whole from rodata, then filled). */
typedef struct {
    M724PMF pmf[4];
} M724GOALOPTS;
extern M724PMF lbl_1_rodata_9DC[4];

#pragma cplusplus on
extern "C" {
/* COM input driver: tick the goal cooldowns, try the goal functions until one takes, then steer and press. */
void fn_1_C424(M724PLAYER *self)
{
    M724GOALOPTS opts;
    s32 i;
    s32 j;

    opts = *(M724GOALOPTS *)lbl_1_rodata_9DC;
    opts.pmf[0] = lbl_1_data_288;
    opts.pmf[1] = lbl_1_data_294;
    opts.pmf[2] = lbl_1_data_2A0;
    opts.pmf[3] = lbl_1_data_2AC;
    fn_1_DD58(self);
    for (i = 0; i < 3; i++) {
        if (self->cooling[i] == 1) {
            if (--self->cool[i] < 0) {
                self->cooling[i] = 0;
                self->cool[i] = 0;
            }
        }
    }
    for (j = 0; j < 4; j++) {
        self->tryFn = opts.pmf[j];
        if (M724_TRY(self, self->tryFn) == 1) {
            break;
        }
    }
    fn_1_DCA0(self);
    fn_1_DE24(self);
    fn_1_DF40(self);
    self->unk12C = 0;
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* COM goal 4: pick a random spot in the zone opposite to enemy A's side, once the wait is over. Returns 1 when a
 * goal was set. */
s32 fn_1_C670(M724PLAYER *self)
{
    M724ENEMY *enemy;
    Vec pos;
    Vec ref;
    Vec ePos;
    Vec eRef;
    s16 myQuad;
    s16 other;

    if (self->unk12D != 0) {
        return 0;
    }
    if (self->goal != 0) {
        return 0;
    }
    pos = self->pos;
    ref = pos;
    myQuad = fn_1_C61C(self, &ref);
    enemy = lbl_1_bss_0.enemyA;
    ePos = enemy->pos;
    pos.x = ePos.x;
    pos.y = ePos.y;
    pos.z = ePos.z;
    eRef = pos;
    other = fn_1_C61C(self, &eRef);
    self->wait--;
    if (self->wait <= 0) {
        s16 n = 0;
        s16 opposite[4] = { 3, 2, 1, 0 };
        s16 spots[24];
        s32 i;

        self->zone = (s16)(s32)opposite[other];
        i = 0;
        n = 0;
        for (; i < lbl_1_rodata_880[self->zone]; i++) {
            if (i != self->spot) {
                spots[n++] = i;
            }
        }
        self->spot = spots[frand() % n];
        self->target.x = lbl_1_data_230[self->zone][self->spot * 2];
        self->target.y = 0.0f;
        self->target.z = lbl_1_data_230[self->zone][self->spot * 2 + 1];
        self->goal = 4;
        return 1;
    }
    return 0;
}

/* COM steering helper: aim the stick-target `self->target` so that the player runs away from `from` (the danger),
 * swerving left or right (flipped every 20 frames) more the closer it is. The target is kept inside the arena. */
s32 fn_1_C92C(M724PLAYER *self, Vec *from, u8 chk)
{
    u8 *dir;
    s32 on;
    s32 ret;
    Vec off;
    Vec p;
    Vec d;
    f32 ang;
    f32 mag;
    f32 c;

    on = !chk ? 0 : (self->unk12C ? 1 : 0);
    ret = 0;
    p.x = self->pos.x;
    p.y = self->pos.y;
    p.z = self->pos.z;
    PSVECSubtract(from, &p, &d);
    d.y = 0.0f;
    ang = 57.29578f * atan2f(d.z, d.x);
    if (self->cbody.id != -1 || ((u8)on && MgSeqModeGet() == MGSEQ_MODE_MAIN)) { // MATCH HACK
        if (++self->flipCnt > 0x14 && self->flipLock == 0) {
            dir = &self->flipDir;
            *dir ^= 1;
            self->flipCnt = 0;
        }
    }
    mag = PSVECMag(&d);
    if (mag > 600.0f) {
        c = 600.0f;
    } else {
        c = (mag < 0.0f) ? 0.0f : mag;
    }
    mag = c;
    self->swerve = (-90.0f * mag) / 600.0f;
    self->swerve += 180.0f;
    if (self->flipDir == 0) {
        ang -= self->swerve;
    } else {
        ang += self->swerve;
    }
    fn_1_26BC(&ang);
    off.x = self->reach * cos(3.141592653589793 * ang / 180.0);
    off.z = self->reach * sin(3.141592653589793 * ang / 180.0);
    self->target.x = self->pos.x + off.x;
    self->target.z = self->pos.z + off.z;
    if (fabsf(self->target.x) > 550.0f) {
        if (self->target.x < 0.0f) {
            self->target.x = -550.0f;
        } else {
            self->target.x = 550.0f;
        }
    }
    if (fabsf(self->target.z) > 450.0f) {
        if (self->target.z < 0.0f) {
            self->target.z = -450.0f;
        } else {
            self->target.z = 450.0f;
        }
    }
    return ret;
}

/* COM steering helper for team players running a wall-aware escape: like C92C while well inside the arena, but near
 * or outside the arena edge it aims the target along the edge (side of `from` decides which way) and returns 1
 * when it is in a corner. Not called from anywhere in the REL (the callers were stripped). */
s32 fn_1_CD74(M724PLAYER *self, Vec *from)
{
    Vec off;
    Vec p;
    Vec d;
    u8 *dir;
    s32 ret;
    u8 on;
    s32 side;
    f32 ang;
    f32 mag;
    f32 ax;
    f32 az;
    f32 c;

    on = 0;
    ret = 0;
    p.x = self->pos.x;
    p.y = self->pos.y;
    p.z = self->pos.z;
    PSVECSubtract(from, &p, &d);
    d.y = 0.0f;
    ang = 57.29578f * atan2f(d.z, d.x);
    if (self->cbody.id != -1 || (on && MgSeqModeGet() == 5)) {
        if (++self->flipCnt > 0x14 && self->flipLock == 0) {
            dir = &self->flipDir;
            *dir ^= 1;
            self->flipCnt = 0;
        }
    }
    mag = PSVECMag(&d);
    if (mag > 600.0f) {
        c = 600.0f;
    } else {
        c = (mag < 0.0f) ? 0.0f : mag;
    }
    mag = c;
    self->swerve = (-90.0f * mag) / 600.0f;
    self->swerve += 180.0f;
    ax = fabsf(self->pos.x);
    az = fabsf(self->pos.z);
    if (ax < 480.00003f && az < 480.00003f) {
        if (self->flipDir == 0) {
            ang -= self->swerve;
        } else {
            ang += self->swerve;
        }
        fn_1_26BC(&ang);
        off.x = self->reach * cos(3.141592653589793 * ang / 180.0);
        off.z = self->reach * sin(3.141592653589793 * ang / 180.0);
        self->target.x = self->pos.x + off.x;
        self->target.z = self->pos.z + off.z;
    } else {
        off.x = cos(3.141592653589793 * ang / 180.0);
        off.z = sin(3.141592653589793 * ang / 180.0);
        if (ax > 480.00003f && az > 400.0f) {
            if (fabsf(from->z) > fabsf(from->x)) {
                if (from->z < 0.0f) {
                    off.z = 400.0f;
                    side = 8;
                } else {
                    off.z = -400.0f;
                    side = 2;
                }
                if (fabsf(self->pos.x) < 480.0) {
                    off.x = self->pos.x;
                } else if (self->pos.x < 0.0f) {
                    off.x = -480.0f;
                } else {
                    off.x = 480.0f;
                }
            } else {
                if (from->x < 0.0f) {
                    off.x = 480.00003f;
                    side = 6;
                } else {
                    off.x = -480.00003f;
                    side = 4;
                }
                if (fabsf(self->pos.z) < 400.0) {
                    off.z = self->pos.z;
                } else if (self->pos.z < 0.0f) {
                    off.z = -400.0f;
                } else {
                    off.z = 400.0f;
                }
            }
            ret = 1;
        } else if (ax > 480.00003f) {
            if (d.z < 0.0f) {
                off.z = 400.0f;
                side = 2;
            } else {
                off.z = -400.0f;
                side = 8;
            }
            if (fabsf(self->pos.x) < 480.0) {
                off.x = self->pos.x;
            } else if (self->pos.x < 0.0f) {
                off.x = -480.0f;
            } else {
                off.x = 480.0f;
            }
        } else {
            if (d.x < 0.0f) {
                off.x = 480.00003f;
                side = 6;
            } else {
                off.x = -480.00003f;
                side = 4;
            }
            if (fabsf(self->pos.z) < 400.0) {
                off.z = self->pos.z;
            } else if (self->pos.z < 0.0f) {
                off.z = -400.0f;
            } else {
                off.z = 400.0f;
            }
        }
        self->target.x = off.x;
        self->target.z = off.z;
    }
    return ret;
}

/* COM goal 1: when enemy A touched the first body, at random odds (by difficulty) run away from it. */
s32 fn_1_D9E8(M724PLAYER *self)
{
    M724ENEMY *enemy;
    Vec q;
    Vec at;
    Vec r;
    Vec *pa;
    Vec *pr;

    if (self->unk12D != 0) {
        return 0;
    }
    if (self->cooling[0] == 1) {
        return 0;
    }
    if ((self->body[0].hit & 0x100) == 0) {
        return 0;
    }
    if (100.0f * frandf() >= lbl_1_rodata_8DC[self->dif]) {
        self->cooling[0] = 1;
        self->cool[0] = lbl_1_rodata_90C[self->dif];
        return 0;
    }
    enemy = lbl_1_bss_0.enemyA;
    at = enemy->pos;
    pa = &at;
    q = *pa;
    r = q;
    pr = &r;
    fn_1_C92C(self, pr, 1);
    self->goal = 1;
    return 1;
}

/* COM goal 2: same as D9E8 for enemy B (second body, hit bit 0x200). */
s32 fn_1_DB44(M724PLAYER *self)
{
    M724ENEMY *enemy;
    Vec q;
    Vec at;
    Vec r;
    Vec *pa;
    Vec *pr;

    if (self->unk12D != 0) {
        return 0;
    }
    if (self->cooling[1] == 1) {
        return 0;
    }
    if ((self->body[1].hit & 0x200) == 0) {
        return 0;
    }
    if (100.0f * frandf() >= lbl_1_rodata_8EC[self->dif]) {
        self->cooling[1] = 1;
        self->cool[1] = lbl_1_rodata_90C[self->dif];
        return 0;
    }
    enemy = lbl_1_bss_0.enemyB;
    at = enemy->pos;
    pa = &at;
    q = *pa;
    r = q;
    pr = &r;
    fn_1_C92C(self, pr, 1);
    self->goal = 2;
    return 1;
}

void fn_1_E21C(void)
{
    lbl_1_bss_D0[0] = (1.0f / 60.0f) * ((1.0f / 60.0f) * lbl_1_data_22C[0]);
}

void *fn_1_E258(void *self, s16 del)
{
    if (self) {
        if (del > 0) {
            fn_1_3CBC(self);
        }
    }
    return self;
}

/* Enemy A dtor stub (empty destructor of the embedded position): free when `del` > 0. */
void *fn_1_E36C(void *self, s16 del)
{
    if (self) {
        M724DtorNop((u8 *)self + 0x2C, 0);
        if (del > 0) {
            fn_1_3CBC(self);
        }
    }
    return self;
}

void fn_1_EE50(void) {

}

/* Enemy B dtor stub, same as E36C. */
void *fn_1_F99C(void *self, s16 del)
{
    if (self) {
        M724DtorNop((u8 *)self + 0x2C, 0);
        if (del > 0) {
            fn_1_3CBC(self);
        }
    }
    return self;
}

void fn_1_104A8(void) {

}

/* TRUE when the PMF holds anything (any field nonzero). */
asm s32 fn_1_10ED0(M724PMF *m)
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

/* PMF inequality: 0 when adj, vidx and fn all match. */
asm u8 fn_1_10F00(M784DELEGATE *a, M784DELEGATE *b)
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

asm void fn_1_10F3C(void)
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

asm void fn_1_10F70(void)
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

asm u8 __ptmf_scall(void)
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

asm void fn_1_10FCC(void)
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

M784DELEGATE *fn_1_10FF4(s32 adj, M784DELEGATE *src, M784DELEGATE *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}

/* Solo player dtor. */
M724SOLO *fn_1_7C5C(M724SOLO *self, s16 del)
{
    if (self) {
        self->base.vtbl = lbl_1_data_210;
        Hu3DLLightKill(self->mdl, self->light);
        Hu3DModelKill(self->mdl);
        fn_1_424(&self->base, 0);
        if (del > 0) {
            fn_1_3CBC(self);
        }
    }
    return self;
}


/* Lone player init: character model and motions, start position, shadow, light, first state. */
#pragma dont_inline on
void fn_1_7CD4(M724SOLO *self)
{
    M724GAME *gameA;
    M724GAME *gameB;
    s16 mdlA;
    s16 mdlA2;
    s16 mdlB;
    s16 mdlB2;
    M724PMF init;

    self->charNo = GwPlayerConf[self->no].charNo;
    self->mdl = CharModelMotListCreate(self->charNo, 2, lbl_1_data_160, self->motList);
    gameA = lbl_1_bss_0.game;
    mdlA = gameA->base.obj->mdlId[4];
    mdlA2 = mdlA;
    self->stageMdl[0] = (s16)(s32)mdlA2;
    gameB = lbl_1_bss_0.game;
    mdlB = gameB->base.obj->mdlId[7];
    mdlB2 = mdlB;
    self->stageMdl[1] = (s16)(s32)mdlB2;
    self->pos.x = 0.0f;
    self->pos.y = 0.0f;
    self->pos.z = 0.0f;
    Hu3DModelPosSetV(self->mdl, &self->pos);
    Hu3DModelRotSet(self->mdl, 0.0f, 0.0f, 0.0f);
    CharMotionSet(self->charNo, self->startMot);
    Hu3DModelAttrSet(self->mdl, 0x40000001);
    Hu3DModelAttrSet(self->mdl, 0x40000002);
    Hu3DModelLayerSet(self->mdl, 0);
    Hu3DModelShadowSet(self->mdl);
    Hu3DModelAmbSet(self->mdl, 0.5f, 0.5f, 0.5f);
    self->light = Hu3DLLightCreate(self->mdl, 0.0f, 1000.0f, 100.0f, 0.0f, 0.0f, -1.0f, 0xC0, 0xC0, 0xC0);
    Hu3DLLightInfinitytSet(self->mdl, self->light);
    CharEffectLayerSet(3);
    init = lbl_1_data_18C;
    self->stateFn = init;
}
#pragma dont_inline reset

/* Lone player ctor. */
M724SOLO *fn_1_7B94(M724SOLO *self, s32 no, s16 grp)
{
    fn_1_36C(&self->base, 0x65, 0, 0);
    self->base.vtbl = lbl_1_data_210;
    memset(&self->no, 0, 0x54);
    memset(&self->tryFn, 0, 0x78);
    self->no = no;
    self->grp = (s16)(s32)grp;
    self->padNo = GwPlayerConf[(s16)no].padNo;
    self->curMot = 5;
    fn_1_7CD4(self);
    lbl_1_bss_0.solo = self;
    return self;
}

void fn_1_B314(M724PLAYER *self)
{
    self->iscom = 1;
}

void fn_1_9DC0(M724SOLO *self)
{
    memset(self->stk, 0, sizeof(self->stk));
    memset(self->comStk, 0, sizeof(self->comStk));
}

/* Team player ctor. */
M724PLAYER *fn_1_A294(M724PLAYER *self, s32 no, s32 grp)
{
    u8 *a;
    u8 *b;

    fn_1_36C(&self->base, 0x65, 0, 0);
    self->base.vtbl = lbl_1_data_2B8;
    a = (u8 *)self + 0x1C;
    memset(a + 0x84, 0, 4);
    b = (u8 *)self + 0xF0;
    memset(b + 0x48, 0, 4);
    memset(b + 0x98, 0, 4);
    memset((u8 *)self + 0x1C, 0, 0xD4);
    memset((u8 *)self + 0xF0, 0, 0xF8);
    self->no = no;
    self->grp = grp;
    self->padNo = GwPlayerConf[no].padNo;
    self->curMot = 3;
    fn_1_A500(self);
    return self;
}

/* Team player dtor. */
M724PLAYER *fn_1_A448(M724PLAYER *self, s16 del)
{
    if (self) {
        self->base.vtbl = lbl_1_data_2B8;
        Hu3DLLightKill(self->mdl, self->light);
        MgPlayerColDisable(self->mg->actor);
        if ((u8 *)self + 0xF0) {
            M724DtorNop((u8 *)self + 0x188, 0);
            M724DtorNop((u8 *)self + 0x138, 0);
        }
        if ((u8 *)self + 0x1C) {
            M724DtorNop((u8 *)self + 0xA0, 0);
        }
        fn_1_424(&self->base, 0);
        if (del > 0) {
            fn_1_3CBC(self);
        }
    }
    return self;
}

extern M724VFUNC lbl_1_data_31C[4];
extern M724VFUNC lbl_1_data_310[4];
extern M724PMF lbl_1_data_2C8;
extern M724PMF lbl_1_data_2EC;

/* Enemy A ctor. */
M724ENEMY *fn_1_E2A4(M724ENEMY *self, s16 *mdlIds, Vec *pos)
{
    u8 *a;
    s32 i;

    fn_1_36C(&self->base, 0x67, 0, 0);
    self->base.vtbl = lbl_1_data_31C;
    a = (u8 *)self + 0x1C;
    memset(a + 0x2C, 0, 4);
    memset((u8 *)self + 0x1C, 0, 0x98);
    for (i = 0; i < 1; i++) {
        self->srcMdl[i] = mdlIds[i];
    }
    self->pos.x = pos->x;
    self->pos.y = pos->y;
    self->pos.z = pos->z;
    fn_1_E450(self);
    return self;
}

/* Enemy A dtor. */
M724ENEMY *fn_1_E3C4(M724ENEMY *self, s16 del)
{
    if (self) {
        self->base.vtbl = lbl_1_data_31C;
        MgPlayerColDisable(self->actor);
        Hu3DModelKill(self->mdl);
        if ((u8 *)self + 0x1C) {
            M724DtorNop((u8 *)self + 0x48, 0);
        }
        fn_1_424(&self->base, 0);
        if (del > 0) {
            fn_1_3CBC(self);
        }
    }
    return self;
}

/* Enemy A init: linked model, actor with the narrow hook, collision body and wall body. */
void fn_1_E450(M724ENEMY *self)
{
    MGACTOR_PARAM param;
    M724PMF init;
    M724HOOK *hook;
    M724COURSE *list;

    self->mdl = Hu3DModelLink(self->srcMdl[0]);
    Hu3DModelAttrReset(self->mdl, 1);
    Hu3DModelAttrSet(self->mdl, 0x40000001);
    Hu3DModelShadowSet(self->mdl);
    param.height = 250.0f;
    param.radius = 150.0f;
    param.param = 4;
    param.type = 5;
    param.narrowHook = fn_1_E65C;
    param.correctHook = NULL;
    param.correctHookParam = 0;
    param.attr = 0;
    self->actor = MgActorCreate(&param, self->mdl);
    MgActorPosSet(self->actor, &self->pos);
    MgActorGravitySet(self->actor, 1000.0f);
    self->body.kind = 1;
    self->body.id = 0x100;
    self->body.shape = 2;
    self->body.mask = 0;
    self->body.hit = 0;
    self->body.radius = 150.0f;
    self->body.pos.x = self->pos.x;
    self->body.pos.y = self->pos.y;
    self->body.pos.z = self->pos.z;
    hook = lbl_1_bss_0.hook;
    if (hook->count < 0x32) {
        hook->bodies[hook->count++] = &self->body;
    }
    self->cbody.radius = 100.0f;
    self->cbody.kind = 0;
    self->cbody.id = self->cbody.prev = -1;
    self->cbody.pos = &self->pos;
    list = lbl_1_bss_0.list;
    if (list->objMax < 10) {
        list->objs[list->objMax++] = &self->cbody;
    }
    self->se = -1;
    init = lbl_1_data_2C8;
    self->stateFn = init;
}

/* Narrow hook state getters. */
static inline u8 M724EnemyCbodyHit(M724ENEMY *e)
{
    return e->cbody.id != -1 ? (u8)1 : (u8)0;
}

static inline u8 M724EnemyFlag46(M724ENEMY *e)
{
    return e->unk46;
}

static inline u8 M724PlayerHasId(M724PLAYER *p)
{
    return p->cbody.id != -1 ? 1 : 0;
}

static inline u8 M724PlayerFlag66(M724PLAYER *p)
{
    return p->unk66;
}

static inline u8 M724PlayerHasIdB(M724PLAYER *p)
{
    return p->cbody.id != -1 ? (u8)1 : (u8)0;
}

static inline void M724PlayerTouchSet(M724PLAYER *p)
{
    p->unk12C = 1;
}

static inline void M724PlayerHitOr(M724PLAYER *p, u16 m)
{
    p->hit |= m;
}

static inline void M724EnemyPosSet(M724ENEMY *e, Vec pos)
{
    e->pos.x = pos.x;
    e->pos.y = pos.y;
    e->pos.z = pos.z;
}

static inline void M724EnemyFlag46Set(M724ENEMY *e)
{
    e->unk46 = 1;
}

static inline void M724EnemyFlagsOr(M724ENEMY *e, u16 m)
{
    e->flags |= m;
}

/* Enemy A narrow hook: pushes the hit enemy B away, or flags which team player touched it. */
int fn_1_E65C(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b)
{
    Vec diff;
    Vec dir;
    Vec sum;
    f32 mag;
    s32 idx;
    s32 i;

    if (b->type == 6) {
        if (M724EnemyCbodyHit(lbl_1_bss_0.enemyB) == 1 || M724EnemyFlag46(lbl_1_bss_0.enemyB) == 1) {
            PSVECSubtract(&a->point, &b->point, &diff);
            diff.y = 0.0f;
            PSVECNormalize(&diff, &dir);
            mag = PSVECMag(&diff);
            mag = 240.0f - mag;
            a->normPos.x = dir.x * mag;
            a->normPos.z = dir.z * mag;
            PSVECAdd(&a->point, &a->normPos, &sum);
            sum.y = 0.0f;
            M724EnemyPosSet(lbl_1_bss_0.enemyA, sum);
            M724EnemyFlag46Set(lbl_1_bss_0.enemyA);
        }
        M724EnemyFlagsOr(lbl_1_bss_0.enemyA, 0x200);
        return 1;
    }
    if (b->type == 0) {
        idx = 0;
        for (i = 0; i < 3; i++) {
            if (b->paramB == M724PlayerNoGet(lbl_1_bss_0.team[i])) {
                break;
            }
        }
        idx = i;
        if (M724PlayerHasIdB(lbl_1_bss_0.team[idx]) == 1 || M724PlayerFlag66(lbl_1_bss_0.team[idx]) == 1) {
            u16 masks[3] = { 2, 4, 8 };

            M724EnemyFlagsOr(lbl_1_bss_0.enemyA, (u16)masks[idx]); // MATCH HACK
            a->normPos.x = 0.0f;
            a->normPos.z = 0.0f;
        }
    }
    return 0;
}

/* Team player init: creates the MgPlayer, model, light, motions and the two hit bodies. */
void fn_1_A500(M724PLAYER *self)
{
    MGACTOR_PARAM param;
    M724COURSE *list;
    M724HOOK *hook;
    M724HOOK *hook2;
    s32 i;

    param.height = 150.0f;
    param.radius = 40.0f;
    param.param = self->no;
    param.type = 0;
    param.attr = 0;
    param.narrowHook = fn_1_ABD4;
    param.correctHook = NULL;
    self->mg = MgPlayerCreate(self->no, &param, 4, 1, -0x1D, NULL);
    self->mdl = self->mg->actor->mdlId;
    self->winId = self->mg->charNo;
    MgPlayerVibrateCreate(self->mg);
    {
    f32 xs[4] = { 0.0f, 0.0f, -300.0f, 300.0f };
    f32 zs[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    self->pos.x = xs[self->grp];
    self->pos.y = 0.0f;
    self->pos.z = zs[self->grp];
    MgActorPosSet(self->mg->actor, &self->pos);
    self->prevPos.x = self->pos.x;
    self->prevPos.y = self->pos.y;
    self->prevPos.z = self->pos.z;
    Hu3DModelLayerSet(self->mdl, 0);
    Hu3DModelShadowSet(self->mdl);
    Hu3DModelAmbSet(self->mdl, 0.5f, 0.5f, 0.5f);
    self->light = Hu3DLLightCreate(self->mdl, 0.0f, 1000.0f, 100.0f, 0.0f, 0.0f, -1.0f, 0x88, 0x88, 0x88);
    Hu3DLLightInfinitytSet(self->mdl, self->light);
    Hu3DLLightStaticSet(self->mdl, self->light, 1);
    CharEffectLayerSet(3);
    MgPlayerDespawn(self->mg);
    Hu3DModelPosSetV(self->mdl, &self->pos);
    Hu3DModelRotSet(self->mdl, 0.0f, 0.0f, 0.0f);
    for (i = 0; i < 3; i++) {
        (&self->motCaught)[i] = (s16)CharMotionCreate(self->winId, lbl_1_data_220[i]);
    }
    CharMotionDataClose(self->winId);
    self->cbody.radius = 40.0f;
    self->cbody.kind = 1;
    self->cbody.pos = &self->mg->actor->pos;
    list = lbl_1_bss_0.list;
    if (list->objMax < 10) {
        list->objs[list->objMax++] = &self->cbody;
    }
    {
    u8 flip[4] = { 0, 1, 0, 1 };
    M724PMF init;
    self->iscom = 0;
    self->zone = frand() & 3;
    self->spot = frand() % (u32)lbl_1_rodata_880[self->zone];
    self->flipDir = flip[self->grp];
    self->target.x = lbl_1_data_230[self->zone][self->spot * 2];
    self->target.y = 0.0f;
    self->target.z = lbl_1_data_230[self->zone][self->spot * 2 + 1];
    self->wait = frand() % 0x78 + 0x3C;
    self->reach = 100.0f * (3.0f + frandf());
    self->swerve = 120.0f;
    self->comAng = 180.0f;
    self->body[0].kind = 1;
    self->body[0].id = lbl_1_rodata_8A4[self->grp];
    self->body[0].shape = 2;
    self->body[0].mask = 0x100;
    self->body[0].hit = 0;
    self->body[0].radius = 100.0f * (3.5f + frandf());
    self->body[0].pos.x = self->pos.x;
    self->body[0].pos.y = self->pos.y;
    self->body[0].pos.z = self->pos.z;
    hook = lbl_1_bss_0.hook;
    if (hook->count < 0x32) {
        hook->bodies[hook->count++] = &self->body[0];
    }
    self->body[1].kind = 1;
    self->body[1].id = lbl_1_rodata_8B4[self->grp];
    self->body[1].shape = 0;
    self->body[1].mask = lbl_1_rodata_8C4[self->grp] | 0x200;
    self->body[1].hit = 0;
    self->body[1].radius = 200.0f;
    self->body[1].pos.x = self->pos.x;
    self->body[1].pos.y = self->pos.y;
    self->body[1].pos.z = self->pos.z;
    hook2 = lbl_1_bss_0.hook;
    if (hook2->count < 0x32) {
        hook2->bodies[hook2->count++] = &self->body[1];
    }
    init = lbl_1_data_24C;
    self->stateFn = init;
    }
    }
}

/* Team player narrow hook: team players push each other apart on the XZ plane. */
int fn_1_ABD4(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b)
{
    Vec push;
    f32 k;
    s32 i;
    s32 j;
    s32 mine = 0;

    for (i = 0; i < 3; i++) {
        if (a->paramB == M724PlayerNoGet(lbl_1_bss_0.team[i])) {
            break;
        }
    }
    mine = i;
    M724PlayerTouchSet(lbl_1_bss_0.team[mine]);
    if (b->type == 5 || b->type == 6) {
        M724PlayerHitOr(lbl_1_bss_0.team[mine], (u16)lbl_1_rodata_970[b->type - 5]);
    } else if (b->type == 0) {
        s32 other = 0;
        for (j = 0; j < 3; j++) {
            if (b->paramB == M724PlayerNoGet(lbl_1_bss_0.team[j])) {
                break;
            }
        }
        other = j;
        if (M724PlayerHasIdB(lbl_1_bss_0.team[mine]) == 1 && M724PlayerHasIdB(lbl_1_bss_0.team[other]) == 1) {
            return 1;
        }
        if (M724PlayerHasIdB(lbl_1_bss_0.team[mine]) == 1 || M724PlayerFlag66(lbl_1_bss_0.team[mine]) == 1) {
            a->normPos.x = 0.0f;
            a->normPos.z = 0.0f;
            return 0;
        }
        if (M724PlayerHasIdB(lbl_1_bss_0.team[other]) == 1 || M724PlayerFlag66(lbl_1_bss_0.team[other]) == 1) {
            u16 tm[3] = { 2, 4, 8 };
            Vec d;
            M724PlayerHitOr(lbl_1_bss_0.team[mine], (u16)tm[other]);
            if ((M724PlayerHasIdB(lbl_1_bss_0.team[other]) == 1 && M724PlayerFlag66(lbl_1_bss_0.team[mine]) == 0)
                || (M724PlayerFlag66(lbl_1_bss_0.team[other]) == 1 && M724PlayerFlag66(lbl_1_bss_0.team[mine]) == 0)) {
                k = 0.3f;
                push.x = push.y = push.z = 0.0f;
                PSVECSubtract(&b->point, &a->point, &d);
                if (d.x < 0.0f) {
                    push.x = k * (fabsf(b->normPos.x) + fabs(a->normPos.x));
                } else {
                    push.x = k * -(fabsf(b->normPos.x) + fabs(a->normPos.x));
                }
                if (d.z < 0.0f) {
                    push.z = k * (fabsf(b->normPos.z) + fabs(a->normPos.z));
                } else {
                    push.z = k * -(fabsf(b->normPos.z) + fabs(a->normPos.z));
                }
                push.y = 0.0f;
                PSVECAdd(&a->point, &push, &a->point);
                a->normPos.x = 0.0f;
                a->normPos.z = 0.0f;
            }
        }
    }
    return 1;
}

/* Enemy B ctor. */
/* Enemy A: add acc to the velocity and cap its length at 4.0 (the cap also zeroes y). */
void fn_1_E944(M724ENEMY *self, Vec acc)
{
    Vec dir;

    PSVECAdd(&self->vel, &acc, &self->vel);
    if (PSVECMag(&self->vel) > 4.0f) {
        fn_1_250C(&self->vel, &dir);
        self->vel.x = 4.0f * dir.x;
        self->vel.z = 4.0f * dir.z;
    }
}

M724ENEMY *fn_1_F8D4(M724ENEMY *self, s16 *mdlIds, Vec *pos)
{
    u8 *a;
    s32 i;

    fn_1_36C(&self->base, 0x67, 0, 0);
    self->base.vtbl = lbl_1_data_310;
    a = (u8 *)self + 0x1C;
    memset(a + 0x2C, 0, 4);
    memset((u8 *)self + 0x1C, 0, 0x98);
    for (i = 0; i < 1; i++) {
        self->srcMdl[i] = mdlIds[i];
    }
    self->pos.x = pos->x;
    self->pos.y = pos->y;
    self->pos.z = pos->z;
    fn_1_FA80(self);
    return self;
}

/* Enemy B dtor. */
M724ENEMY *fn_1_F9F4(M724ENEMY *self, s16 del)
{
    if (self) {
        self->base.vtbl = lbl_1_data_310;
        MgPlayerColDisable(self->actor);
        Hu3DModelKill(self->mdl);
        if ((u8 *)self + 0x1C) {
            M724DtorNop((u8 *)self + 0x48, 0);
        }
        fn_1_424(&self->base, 0);
        if (del > 0) {
            fn_1_3CBC(self);
        }
    }
    return self;
}

/* Enemy B init: same shape as enemy A init with its own sizes and hook. */
void fn_1_FA80(M724ENEMY *self)
{
    MGACTOR_PARAM param;
    M724PMF init;
    M724HOOK *hook;
    M724COURSE *list;

    self->mdl = Hu3DModelLink(self->srcMdl[0]);
    Hu3DModelAttrReset(self->mdl, 1);
    Hu3DModelAttrSet(self->mdl, 0x40000001);
    Hu3DModelShadowSet(self->mdl);
    param.height = 100.0f;
    param.radius = 90.0f;
    param.param = 5;
    param.type = 6;
    param.narrowHook = fn_1_FC8C;
    param.correctHook = NULL;
    param.correctHookParam = 0;
    param.attr = 0;
    self->actor = MgActorCreate(&param, self->mdl);
    MgActorPosSet(self->actor, &self->pos);
    MgActorGravitySet(self->actor, 500.0f);
    self->body.kind = 1;
    self->body.id = 0x200;
    self->body.shape = 2;
    self->body.mask = 0;
    self->body.hit = 0;
    self->body.radius = 90.0f;
    self->body.pos.x = self->pos.x;
    self->body.pos.y = self->pos.y;
    self->body.pos.z = self->pos.z;
    hook = lbl_1_bss_0.hook;
    if (hook->count < 0x32) {
        hook->bodies[hook->count++] = &self->body;
    }
    self->cbody.radius = 10.0f;
    self->cbody.kind = 0;
    self->cbody.id = self->cbody.prev = -1;
    self->cbody.pos = &self->pos;
    list = lbl_1_bss_0.list;
    if (list->objMax < 10) {
        list->objs[list->objMax++] = &self->cbody;
    }
    self->se = -1;
    init = lbl_1_data_2EC;
    self->stateFn = init;
}

/* Enemy B narrow hook: flags a plain hit on contact with enemy A bodies, or which team player touched it. */
int fn_1_FC8C(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b)
{
    s32 idx;
    s32 i;

    M724EnemyFlagsOr(lbl_1_bss_0.enemyB, 0);
    if (b->type == 5) {
        if (M724EnemyCbodyHit(lbl_1_bss_0.enemyB) == 0) {
            M724EnemyFlagsOr(lbl_1_bss_0.enemyB, 0x100);
        }
        a->normPos.x = 0.0f;
        a->normPos.z = 0.0f;
        return 1;
    }
    if (b->type == 0) {
        idx = 0;
        for (i = 0; i < 3; i++) {
            if (b->paramB == M724PlayerNoGet(lbl_1_bss_0.team[i])) {
                break;
            }
        }
        idx = i;
        if (M724PlayerHasIdB(lbl_1_bss_0.team[idx]) == 1 || M724PlayerFlag66(lbl_1_bss_0.team[idx]) == 1) {
            u16 masks[3] = { 2, 4, 8 };

            M724EnemyFlagsOr(lbl_1_bss_0.enemyB, (u16)masks[idx]); // MATCH HACK
            a->normPos.x = 0.0f;
            a->normPos.z = 0.0f;
        }
    }
    return 0;
}

/* Mini-game shutdown (MgSeq close callback): frees every object in reverse order. */
/* Enemy B: add acc to the velocity and cap its length at 16.0 (the cap also zeroes y). */
void fn_1_FE90(M724ENEMY *self, Vec acc)
{
    Vec dir;

    PSVECAdd(&self->vel, &acc, &self->vel);
    if (PSVECMag(&self->vel) > 16.0f) {
        fn_1_250C(&self->vel, &dir);
        self->vel.x = 16.0f * dir.x;
        self->vel.z = 16.0f * dir.z;
    }
}

#pragma cplusplus on
extern "C" {
#pragma dont_inline on
/* Enemy A vtbl update: run the state, advance by the velocity, tilt the model along it, damp it and keep the loop
 * sound at the enemy's position. */
void fn_1_E9D8(M724ENEMY *self)
{
    Vec rot;
    Vec at;
    Vec *ps;
    extern f32 lbl_1_rodata_AC0;

    if (fn_1_10ED0(&self->stateFn)) {
        M724_RUN(self, self->stateFn);
    }
    self->unk47 = self->unk46;
    self->unk46 = 0;
    self->flags = 0;
    PSVECAdd(&self->pos, &self->vel, &self->pos);
    MgActorPosSet(self->actor, &self->pos);
    self->body.pos.x = self->pos.x;
    self->body.pos.y = self->pos.y;
    self->body.pos.z = self->pos.z;
    Hu3DModelRotGet(self->mdl, &rot);
    rot.x = 5.0f * self->vel.z / 4.0f;
    rot.y = rot.y;
    rot.z = -5.0f * self->vel.x / 4.0f;
    Hu3DModelRotSetV(self->mdl, &rot);
    PSVECScale(&self->vel, &self->vel, lbl_1_rodata_AC0);
    if (self->se != -1) {
        at = self->pos;
        ps = &at;
        fn_1_3698(self->se, ps, -1436.0f, -496.0f, 104.0f, 127.0f, 48.0f, 80.0f, 1);
    }
}
}
#pragma cplusplus reset

/* Enemy A intro state (fade in): after the cue, play the loop sound, slide the enemy in along z, then along a short
 * path, and in the main mode make it solid and switch to the attack state. */
void fn_1_EB7C(M724ENEMY *self)
{
    s32 frame;

    frame = MgSeqFrameNoGet();
    switch (MgSeqModeGet()) {
        case MGSEQ_MODE_FADEIN:
            switch (self->step) {
                case 0:
                    if (frame >= 0x10E) {
                        self->se = HuAudFXPlay(0x5AB);
                        self->step++;
                    }
                    break;
                case 1:
                    frame -= 0x10E;
                    self->pos.z = fn_1_1980(-2000.0f, -370.0f, frame, 0x5A);
                    if (frame >= 0x5A) {
                        self->step++;
                    }
                    break;
                case 2: {
                    frame -= 0x168;
                    {
                    struct {
                        Vec a;
                        Vec b;
                    } path = { { -200.0f, 0.0f, -150.0f }, { 0.0f, 0.0f, -370.0f } };
                    Vec out;
                    Vec to;
                    Vec from;
                    Vec *pFrom;
                    Vec *pTo;

                    from = path.a;
                    pFrom = &from;
                    to = path.b;
                    pTo = &to;
                    fn_1_1B9C(&out, pTo, pFrom, frame, 0x3C);
                    self->pos.x = out.x;
                    self->pos.y = out.y;
                    self->pos.z = out.z;
                    if (frame >= 0x3C) {
                        self->step++;
                    }
                    }
                    break;
                }
            }
            break;
        case MGSEQ_MODE_MAIN: {
            M724PMF next;

            self->cbody.kind = 1;
            next = lbl_1_data_2D4;
            self->stateFn = next;
            break;
        }
    }
}

#pragma cplusplus on
extern "C" {
/* Enemy B vtbl update: same as E9D8 with the tilt and damping constants of the faster enemy. */
void fn_1_FF24(M724ENEMY *self)
{
    extern f32 lbl_1_rodata_B8C;
    Vec rot;
    Vec at;
    Vec *p;

    if (fn_1_10ED0(&self->stateFn)) {
        M724_RUN(self, self->stateFn);
    }
    self->flags = 0;
    PSVECAdd(&self->pos, &self->vel, &self->pos);
    MgActorPosSet(self->actor, &self->pos);
    self->body.pos.x = self->pos.x;
    self->body.pos.y = self->pos.y;
    self->body.pos.z = self->pos.z;
    Hu3DModelRotGet(self->mdl, &rot);
    rot.x = 10.0f * self->vel.z / 16.0f;
    rot.y = rot.y;
    rot.z = -10.0f * self->vel.x / 16.0f;
    Hu3DModelRotSetV(self->mdl, &rot);
    PSVECScale(&self->vel, &self->vel, lbl_1_rodata_B8C);
    if (self->se != -1) {
        at = self->pos;
        p = &at;
        fn_1_3698(self->se, p, -1436.0f, -496.0f, 104.0f, 127.0f, 48.0f, 80.0f, 1);
    }
}
}
#pragma cplusplus reset

/* Enemy B intro state (fade in): the sound cue, then slide in along x, along z and along a short path; in the main
 * mode make it solid, stop it and switch to the attack state. */
void fn_1_100B8(M724ENEMY *self)
{
    s32 frame;

    frame = MgSeqFrameNoGet();
    switch (MgSeqModeGet()) {
        case MGSEQ_MODE_FADEIN:
            switch (self->step) {
                case 0:
                    if (frame >= 0x10E) {
                        self->se = HuAudFXPlay(0x5AC);
                        self->step++;
                    }
                    break;
                case 1:
                    frame -= 0x10E;
                    self->pos.x = fn_1_1980(300.0f, 0.0f, frame, 0x3C);
                    if (frame >= 0x3C) {
                        self->step++;
                    }
                    break;
                case 2:
                    frame -= 0x14A;
                    self->pos.z = fn_1_1980(-2000.0f, -370.0f, frame, 0x46);
                    if (frame >= 0x46) {
                        self->step++;
                    }
                    break;
                case 3: {
                    frame -= 0x190;
                    {
                    struct {
                        Vec a;
                        Vec b;
                    } path = { { 200.0f, 0.0f, -150.0f }, { 0.0f, 0.0f, -370.0f } };
                    Vec out;
                    Vec to;
                    Vec from;
                    Vec *pFrom;
                    Vec *pTo;

                    from = path.a;
                    pFrom = &from;
                    to = path.b;
                    pTo = &to;
                    fn_1_1B9C(&out, pTo, pFrom, frame, 0x28);
                    self->pos.x = out.x;
                    self->pos.y = out.y;
                    self->pos.z = out.z;
                    if (frame >= 0x28) {
                        self->step++;
                    }
                    }
                    break;
                }
            }
            break;
        case MGSEQ_MODE_MAIN: {
            M724PMF next;

            self->cbody.kind = 1;
            next = lbl_1_data_2F8;
            self->stateFn = next;
            break;
        }
    }
    self->vel.x = self->vel.y = self->vel.z = 0.0f;
}
#pragma dont_inline reset

/* Enemy B state: bounce off hits, cap the speed, and once the main mode is over go to the slow down state. */
void fn_1_10308(M724ENEMY *self)
{
    Vec dir;

    fn_1_10A54(self);
    fn_1_104AC(self);
    if (PSVECMag(&self->vel) > 16.0f) {
        fn_1_250C(&self->vel, &dir);
        self->vel.x = 16.0f * dir.x;
        self->vel.z = 16.0f * dir.z;
    }
    if (MgSeqModeGet() != MGSEQ_MODE_MAIN) {
        M724PMF next;

        MgActorColAttrSet(self->actor, 0x20);
        next = lbl_1_data_304;
        self->stateFn = next;
    }
}

/* Enemy B state after the main mode: slow down while still reacting to hits. */
void fn_1_103E8(M724ENEMY *self)
{
    Vec dir;

    self->vel.x *= 0.9f;
    self->vel.z *= 0.9f;
    fn_1_10A54(self);
    fn_1_104AC(self);
    if (PSVECMag(&self->vel) > 16.0f) {
        fn_1_250C(&self->vel, &dir);
        self->vel.x = 16.0f * dir.x;
        self->vel.z = 16.0f * dir.z;
    }
}

#pragma dont_inline on
void fn_1_204(s16 mode, s16 frame)
{
    s32 i;
    M724HOOK *hook;

    fn_1_7C5C(lbl_1_bss_0.solo, 1);
    for (i = 0; i < 3; i++) {
        fn_1_A448(lbl_1_bss_0.team[i], 1);
    }
    fn_1_E3C4(lbl_1_bss_0.enemyA, 1);
    fn_1_F9F4(lbl_1_bss_0.enemyB, 1);
    fn_1_749C(lbl_1_bss_0.list, 1);
    hook = lbl_1_bss_0.hook;
    if (hook) {
        fn_1_3CBC(hook);
    }
    fn_1_5FC(lbl_1_bss_0.game, 1);
    fn_1_40A8();
    if (lbl_1_bss_0.timer) {
        MgTimerKill(lbl_1_bss_0.timer);
    }
    GMesClose();
    HuAudAllStop();
}
#pragma dont_inline reset

/* MgSeq mode hook (mode 4): starts the timer once the sequence reaches frame 0. */
void fn_1_310(s16 mode, s16 frame)
{
    s32 frameNo = MgSeqFrameNoGet();

    if (frameNo == 0 && lbl_1_bss_0.timer) {
        MgTimerModeOnSet(lbl_1_bss_0.timer, 1);
    }
}
