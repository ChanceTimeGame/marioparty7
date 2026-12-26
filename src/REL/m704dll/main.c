#include "dolphin.h"
#include "game/frand.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/hsfload.h"
#include "game/memory.h"
#include "game/mgseq.h"
#include "game/mgactor.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/wipe.h"

/* m704: 4 player race minigame (four split-screen lanes, run to the goal past obstacles), built
 * on the C++ "Sequence Manager Example" template shared with m712 / m754. Classes have a vtable
 * pointer at +4 (M704BASE); state machines use pointer-to-member-function fields (M704PMF) called
 * through the REL's own __ptmf_scall. The world scrolls towards the runners: each player's
 * correct hook (fn_1_7B98) pushes its lane, drum, scenery and obstacles back by the distance run
 * that frame. */

extern void *memset(void *dst, int val, u32 n);
extern void OSReport(const char *fmt, ...);
extern char *strcpy(char *dst, const char *src);
extern int strcmp(const char *a, const char *b);

typedef void (*M704VFUNC)(void *self);

typedef struct M704PMF_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vtIdx; /* -1 for a direct function */
    /* 0x08 */ void *fn;
} M704PMF; /* size 0xC */

/* The module is C++: state calls go through __ptmf_scall. M704StateFn views an M704PMF as a
 * member function pointer. */
#pragma cplusplus on
struct M704PmfObj;
typedef void (M704PmfObj::*M704StateFn)(void);
#pragma cplusplus reset
#define M704_RUN(self, pmf) ((((struct M704PmfObj *)(self))->*(*(M704StateFn *)&(pmf)))())

/* Assign a state function. */
#define M704_SETSTATE(obj, d) \
    do { \
        M704PMF tmp = (d); \
        (obj)->state = tmp; \
    } while (0)

/* Base object (C++ class with a vtable); the OMOBJ's work[0] points back at it. */
typedef struct M704Base_s {
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 */ M704VFUNC *vtbl; /* [2] = update */
    /* 0x08 */ s16 prio;
    /* 0x0A */ u16 mdlcnt;
    /* 0x0C */ u16 mtncnt;
} M704BASE; /* size 0x10 */

#pragma cplusplus on
/* The original's C++ vector class (user operator=, so copies are per member and returned ones go through a
 * temporary). Used by the interpolation and camera helpers copied from m754. */
typedef struct M704Vec {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;

    M704Vec &operator=(const M704Vec &o)
    {
        x = o.x;
        y = o.y;
        z = o.z;
        return *this;
    }
} M704Vec;
#pragma cplusplus reset

/* Second base class of the obstacles (vtable lbl_1_data_590 at +0, subobject at +0x10 of the obstacle).
 * Virtual slots: [2] posGet (fn_1_EA60), [3] scroll(f32 dist) (fn_1_182C0, overridden by the obstacles through
 * this-adjusting thunks fn_1_182D0..182E8), [4] prevSave (fn_1_182B4), [5] radiusGet (fn_1_EA68), [6] (obstacle). */
typedef struct M704Scroll_s {
    /* 0x00 */ M704VFUNC *vtbl;
    /* 0x04 */ f32 pos; /* distance along the lane, scrolled towards the player */
    /* 0x08 */ f32 prevPos;
    /* 0x0C */ f32 radius;
} M704SCROLL; /* size 0x10 */

#pragma cplusplus on
/* C++ view of M704SCROLL (vtable at +0): [2] posGet, [3] scroll, [4] prevSave, [5] radiusGet. */
class M704ScrollV {
public:
    virtual f32 posGet() = 0;
    virtual void scroll(f32 dist) = 0;
    virtual void prevSave() = 0;
    virtual f32 radiusGet() = 0;
};
#pragma cplusplus reset

/* Model load table entry (rodata lbl_1_rodata_18, 32 entries). */
typedef struct M704ModelTbl_s {
    /* 0x00 */ u32 dataNum;
    /* 0x04 */ s32 layer; /* -1 for none */
    /* 0x08 */ u8 shadowMap; /* receives the shadow map (objNames: only these objects) */
    /* 0x09 */ u8 shadow;
    /* 0x0C */ u32 attr;
    /* 0x10 */ Vec pos;
    /* 0x1C */ char **objNames; /* NULL-terminated, or NULL for the whole model */
} M704MODELTBL; /* size 0x20 */

/* Motion load table entry (rodata lbl_1_rodata_418). */
typedef struct M704MotTbl_s {
    /* 0x00 */ u32 dataNum;
    /* 0x04 */ s16 mdl; /* game model slot */
    /* 0x06 */ u8 flag;
} M704MOTTBL; /* size 0x8 */

/* Split screen animation: start and end rectangles (x, y, w, h) of the scissor and the viewport (one per camera). */
typedef struct M704ViewAnim_s {
    /* 0x00 */ f32 scStart[4];
    /* 0x10 */ f32 vpStart[4];
    /* 0x20 */ f32 scEnd[4];
    /* 0x30 */ f32 vpEnd[4];
} M704VIEWANIM; /* size 0x40 */

/* Course layout entry (rodata lbl_1_rodata_1068..143C): one obstacle group placed along a lane. */
typedef struct M704LayoutEnt_s {
    /* 0x00 */ s32 layout; /* index of the layout this entry belongs to */
    /* 0x04 */ f32 dist; /* distance from the start (negative = further down the lane) */
    /* 0x08 */ s16 kind; /* obstacle kind (selects the class / variant) */
    /* 0x0A */ s16 sub;
    /* 0x0C */ s32 param;
    /* 0x10 */ s32 unk10[3];
} M704LAYOUTENT; /* size 0x1C */

typedef struct M704Layout_s {
    /* 0x00 */ const M704LAYOUTENT *ent;
    /* 0x04 */ s32 count;
} M704LAYOUT; /* size 0x8 */

/* Lane floor pattern entry (rodata lbl_1_rodata_E70, used by the lane object). */
typedef struct M704FloorTbl_s {
    /* 0x00 */ const s32 *kinds; /* 4 piece kinds */
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s32 next; /* -1 or a loop count */
} M704FLOORTBL; /* size 0xC */

/* Path key of the per-player item hook object (rodata lbl_1_rodata_1628). */
typedef struct M704PathKey_s {
    /* 0x00 */ s32 frames;
    /* 0x04 */ Vec start;
    /* 0x10 */ Vec end;
    /* 0x1C */ s32 interp; /* low byte: position kind (0 lerp, 1 ease-in, 2 ease-out, 3 x ease-in, y / z ease-out);
                            * M704_PATH_* flags replace an end point's x with the hook's target.x */
    /* 0x20 */ Vec rot;
    /* 0x2C */ Vec rotEnd;
    /* 0x38 */ s32 rotInterp; /* rotation kind: 0 lerp, 1 ease-in, 2 ease-out, other = keep */
    /* 0x3C */ s32 mode;
} M704PATHKEY; /* size 0x40 */

#define M704_PATH_END_TARGET_X 0x100
#define M704_PATH_START_TARGET_X 0x200

/* Collision circle (m754 M754BODY): the player's COM body and the obstacles' (fn_1_182F0 circle overlap, used by the
 * COM reactions C0F4 / C444); the template chain 183CC..19254 is dead. */
typedef struct M704Body_s {
    /* 0x00 */ u8 kind; /* 0 = inactive (cleared first by the owner's ctor) */
    /* 0x01 */ u8 pad1;
    /* 0x02 */ s16 id; /* collision bit of this body */
    /* 0x04 */ s16 shape; /* 0 sphere, 1 wall segment, 2 flat circle (fn_1_189CC) */
    /* 0x06 */ u16 mask; /* bits of the bodies it collides with */
    /* 0x08 */ s16 hit; /* bits of the bodies it touched this frame */
    /* 0x0A */ s16 block; /* bits of the bodies already tested against it this frame */
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec end; /* x = radius for circles and spheres; segment end for walls */
} M704BODY; /* size 0x24 */

/* Body list of the template collision pass fn_1_189CC (dead here: nothing builds one). */
typedef struct M704BodyList_s {
    /* 0x00 */ M704BODY *bodies[50];
    /* 0xC8 */ s32 count;
} M704BODYLIST; /* size 0xCC */

/* ---------------------------------------------------------------------------------------------------------
 * Game manager (heap, 0x364 bytes, lbl_1_bss_0.game). vtable lbl_1_data_184, update fn_1_1540.
 * --------------------------------------------------------------------------------------------------------- */
typedef struct M704Game_s {
    /* 0x000 */ M704BASE base; /* obj->mdlId[0x20]: models from lbl_1_rodata_18 */
    /* 0x010 */ ANIMDATA *anim[2]; /* sprite anims (lbl_1_rodata_420); anim[1] feeds the dust particles */
    /* 0x018 */ s16 colMdl[96]; /* model ids handed to MgActorColMapInit */
    /* 0x0D8 */ u8 unkD8[0x218 - 0xD8];
    /* 0x218 */ s16 floorMdl[2][16]; /* lane floor pieces, one row per kind */
    /* 0x258 */ s16 wallMdl[16];
    /* 0x278 */ s16 obstMdlA[16]; /* fn_1_2094 kind 0 */
    /* 0x298 */ s16 obstMdlB[8]; /* fn_1_2094 kind 1 */
    /* 0x2A8 */ s16 obstMdlC[24]; /* fn_1_2094 kind 2 */
    /* 0x2D8 */ s16 obstShdA[16]; /* fn_1_2100 kind 0 (transparent companions of obstMdlA) */
    /* 0x2F8 */ s16 obstShdB[8]; /* fn_1_2100 kind 1 */
    /* 0x308 */ s16 obstShdC[24]; /* fn_1_2100 kind 2 */
    /* 0x338 */ s16 winMdl[2]; /* winner decoration ("mg704-null_p2" / "mg704-null_p1") */
    /* 0x33C */ s16 bgm; /* -1 when not playing */
    /* 0x33E */ u8 timeMode; /* _CheckFlag(0x30002): every player has a 90 s timer, scored by time */
    /* 0x33F */ u8 done[4]; /* timeMode: player finished or timed out */
    /* 0x344 */ s16 winner; /* player index, -1 for none */
    /* 0x348 */ s32 record; /* best time (GWMgRecordGet(0)) */
    /* 0x34C */ u8 newRecord;
    /* 0x34D */ u8 lastCount; /* race mode: the 30 s last count timer was started */
    /* 0x350 */ s32 phase; /* step inside the current MgSeq mode */
    /* 0x354 */ s32 count;
    /* 0x358 */ u8 unk358[0x360 - 0x358];
    /* 0x360 */ u8 introDone; /* split screen intro finished (fn_1_216C) */
    /* 0x361 */ u8 winView; /* end split screen animation running */
    /* 0x362 */ u8 active; /* set at the end of setup, cleared when the race ends */
} M704GAME; /* size 0x364 */

/* ---------------------------------------------------------------------------------------------------------
 * Player (heap, 0x18C bytes, lbl_1_bss_0.players[i]). vtable lbl_1_data_334, update fn_1_7D6C.
 * --------------------------------------------------------------------------------------------------------- */
typedef struct M704Player_s {
    /* 0x000 */ M704BASE base;
    /* 0x010 */ M704PMF state; /* lbl_1_data_27C intro, 288/2AC/2C4 run, 294/2A0/2B8 hit, 310, 31C finish, 328 */
    /* 0x01C */ MGPLAYER *mg;
    /* 0x020 */ HU3DMODEL *model;
    /* 0x024 */ f32 stk[2]; /* pad input fed to MgPlayerPadSet (fn_1_9B40) */
    /* 0x02C */ u16 btnDown;
    /* 0x02E */ u16 btn;
    /* 0x030 */ s32 no; /* player / lane / camera index */
    /* 0x034 */ s32 rank; /* ctor arg: count of grouped players up to this one (fn_1_4A0 loop in fn_1_990) */
    /* 0x038 */ s32 padNo; /* GwPlayerConf.padNo */
    /* 0x03C */ s32 charNo; /* reported to MgSeqWinSet */
    /* 0x040 */ s16 mdl;
    /* 0x042 */ s16 unk42;
    /* 0x044 */ s16 light;
    /* 0x046 */ u8 unk46[0x4C - 0x46];
    /* 0x04C */ s32 unk4C; /* lane unk9C */
    /* 0x050 */ s32 unk50; /* lane unkA0 */
    /* 0x054 */ f32 unk54; /* lane unkA4 */
    /* 0x058 */ f32 unk58; /* previous unk54 */
    /* 0x05C */ Vec pos;
    /* 0x068 */ Vec prevPos;
    /* 0x074 */ s16 unk74;
    /* 0x076 */ s16 doneStep; /* time mode: step of the finished pose (fn_1_AF14) */
    /* 0x078 */ u8 unk78[0x84 - 0x78];
    /* 0x084 */ f32 unk84; /* stun / pose timer in seconds */
    /* 0x088 */ f32 speed; /* distance run this frame (scrolls the lane) */
    /* 0x08C */ f32 unk8C; /* knockback: 1/3 cos of the stun angle (fn_1_9BF0) */
    /* 0x090 */ s32 unk90; /* lowered by the course distance skipped when the hook carries the player back (fn_1_84B4) */
    /* 0x094 */ u8 unk94[0xA0 - 0x94];
    /* 0x0A0 */ f32 slideSpeed; /* fn_1_84B4: speed (unk8C) for the 1 s after the respawn, 0 or -25/60 */
    /* 0x0A4 */ u8 unkA4[0xB0 - 0xA4];
    /* 0x0B0 */ u16 hitFlags; /* fn_1_7A68: 0x10 hit by collision type 5, 0x20 by type 6; cleared every frame */
    /* 0x0B2 */ u8 padB2[2];
    /* 0x0B4 */ Vec hitPos; /* contact point of the last hit */
    /* 0x0C0 */ u8 unkC0;
    /* 0x0C1 */ u8 unkC1[0xC8 - 0xC1];
    /* 0x0C8 */ u8 unkC8;
    /* 0x0C9 */ u8 unkC9[0xCC - 0xC9];
    /* 0x0CC */ f32 unkCC; /* cleared with unkC0 by the lane clamp (fn_1_AACC) */
    /* 0x0D0 */ struct M704ObstC_s *bumpObst; /* obstacle C whose mesh the actor touched (fn_1_7B98) */
    /* 0x0D4 */ Vec bumpNorm; /* contact normal of that touch */
    /* 0x0E0 */ u8 bumped; /* set by fn_1_7B98 on touching an obstacle C mesh, cleared by fn_1_98C8 */
    /* 0x0E1 */ u8 unkE1;
    /* 0x0E2 */ u8 padE2[2];
    /* 0x0E4 */ s32 mot[4]; /* CharMotionCreate of lbl_1_data_1EC */
    /* 0x0F4 */ u32 curMot;
    /* 0x0F8 */ struct M704Splash_s *splash; /* fn_1_1211C particle object */
    /* 0x0FC */ struct M704Dust_s *dust; /* fn_1_11734 particle object */
    /* 0x100 */ struct M704ItemHook_s *item; /* fn_1_196AC object */
    /* 0x104 */ u8 isCom; /* GwPlayerConf.iscom (fn_1_7D60) */
    /* 0x105 */ u8 pad105;
    /* 0x106 */ s16 dif;
    /* 0x108 */ f32 inStk[2]; /* raw COM / pad input, copied to stk (fn_1_D0E4) */
    /* 0x110 */ u16 inBtnDown;
    /* 0x112 */ u16 inBtn;
    /* 0x114 */ u32 modeAttr; /* MgPlayerModeAttrCheck(mg, 0x13) */
    /* 0x118 */ u8 unk118[0x11C - 0x118];
    /* 0x11C */ s32 comStepC; /* COM obstacle C reaction step (fn_1_C83C) */
    /* 0x120 */ s32 comStepD; /* COM obstacle kind 6 reaction step (fn_1_CCF0) */
    /* 0x124 */ f32 comWait; /* COM: seconds to wait before jumping over an obstacle C (fn_1_C83C) */
    /* 0x128 */ s32 steerMode; /* COM idle steering (fn_1_B3E4): 1 back to the lane centre, 2 drift to 135, 3 to 45 */
    /* 0x12C */ f32 steerTime; /* seconds until steerMode is picked again */
    /* 0x130 */ f32 steerAngle; /* COM stick direction in degrees (90 = straight down the lane) */
    /* 0x134 */ f32 jumpWait; /* COM: seconds left without jumping after a skipped jump (fn_1_B254) */
    /* 0x138 */ s32 obstKind; /* COM: slot kind of the obstacle reacted to this frame, 0 for none */
    /* 0x13C */ M704BODY body; /* COM look-ahead circle: pos = player pos (fn_1_B254), radius end.x = 300 (ctor) */
    /* 0x160 */ u8 unk160[0x18C - 0x160];
} M704PLAYER; /* size 0x18C */

/* ---------------------------------------------------------------------------------------------------------
 * Lane (heap, 0x26C bytes, lbl_1_bss_0.lanes[i]): the scrolling floor of one player. vtable lbl_1_data_3D0,
 * update fn_1_1007C, state lbl_1_data_340 (fn_1_100C4) / lbl_1_data_34C (fn_1_102E0, idle).
 * --------------------------------------------------------------------------------------------------------- */
typedef struct M704LanePiece_s {
    /* 0x00 */ s16 mdl; /* -1 for an empty piece */
    /* 0x02 */ s16 subMdl; /* second model of the piece, -1 for none */
    /* 0x04 */ s16 floorMdl; /* game->floorMdl copy turned with the piece */
    /* 0x06 */ s16 colMdl; /* collision model (MgActorColMapMaskSet) */
    /* 0x08 */ f32 pos; /* scroll angle; the piece is recycled at -135 */
} M704LANEPIECE; /* size 0xC */

typedef struct M704Lane_s {
    /* 0x000 */ M704BASE base;
    /* 0x010 */ M704PMF state;
    /* 0x01C */ s16 no;
    /* 0x01E */ s16 srcMdl[9]; /* game model ids to link (fn_1_990 list) */
    /* 0x030 */ s16 mdl[9][4]; /* linked copies */
    /* 0x078 */ s16 mdlUse[9];
    /* 0x08A */ s16 camNo[4]; /* no * 4 + i */
    /* 0x092 */ s16 kindUse[2];
    /* 0x096 */ s16 light;
    /* 0x098 */ u8 goal; /* runner reached the goal */
    /* 0x099 */ u8 unk99; /* 1: day light cycle (sun light and ambient follow sunDist); 0: fixed / dusk tint */
    /* 0x09A */ u8 pad9A[2];
    /* 0x09C */ s32 block; /* layout block (0..9); the goal is block 8 row 3 */
    /* 0x0A0 */ s32 row; /* row in the block (0..3), one row per 90 of scroll */
    /* 0x0A4 */ f32 rowDist; /* scroll within the row, 0 .. -90 */
    /* 0x0A8 */ f32 amb; /* last day ambient (grey) */
    /* 0x0AC */ Vec ambSave; /* amb when the dusk tint started (start of the tint lerp) */
    /* 0x0B8 */ u8 unkB8[0xC4 - 0xB8];
    /* 0x0C4 */ s32 layout[11][4][2]; /* {layout, param} per block and slot (fn_1_10050, set by the course) */
    /* 0x224 */ M704LANEPIECE piece[4]; /* floor pieces (reset by fn_1_F360) */
    /* 0x254 */ s32 pieceCnt;
    /* 0x258 */ HU3D_LIGHT *lightData; /* &Hu3DLocalLight[lightIdx] */
    /* 0x25C */ s16 lightIdx;
    /* 0x25E */ u8 pad25E[2];
    /* 0x260 */ f32 dist; /* light refDistance (Hu3DLLightPointSet) */
    /* 0x264 */ f32 unk264; /* light refBrightness at setup */
    /* 0x268 */ f32 sunDist; /* scroll since the block start: sun angle (cos / sin of -sunDist degrees) */
} M704LANE; /* size 0x26C */

/* Lane scenery (heap, 0x70 bytes, lbl_1_bss_0.scenery[i]). vtable lbl_1_data_3C4, update fn_1_10EA4,
 * states lbl_1_data_358 (fn_1_10EEC), 364 (fn_1_10FE0), 370 (fn_1_11094, idle). */
typedef struct M704Scenery_s {
    /* 0x00 */ M704BASE base;
    /* 0x10 */ M704PMF state;
    /* 0x1C */ s16 no;
    /* 0x1E */ s16 srcMdl[8];
    /* 0x2E */ s16 mdlA[1]; /* follows pos every frame */
    /* 0x30 */ s16 nearMdl; /* shown with farMdl2 once pos.y passed -2233 (fn_1_10A30) */
    /* 0x32 */ s16 mdlB[2]; /* scrolling pairs: B/C at posC, D/E at posD, 16000 apart, wrap at 16000 */
    /* 0x36 */ s16 mdlC[2];
    /* 0x3A */ u8 pad3A[2];
    /* 0x3C */ f32 posC;
    /* 0x40 */ s16 mdlD[2];
    /* 0x44 */ s16 mdlE[2];
    /* 0x48 */ f32 posD;
    /* 0x4C */ u8 unk4C[0x50 - 0x4C];
    /* 0x50 */ f32 farPos; /* x of farMdl, scrolls and wraps like posC */
    /* 0x54 */ s16 farMdl2; /* shown with nearMdl */
    /* 0x56 */ s16 farMdl; /* shown while pos.y is above -2233 */
    /* 0x58 */ u8 unk58[0x5C - 0x58];
    /* 0x5C */ Vec pos;
    /* 0x68 */ HuVec2f rot; /* x and y spin with the scroll (wrapped to [0, 360)) */
} M704SCENERY; /* size 0x70 */

/* Rotating drum of a lane (heap, 0x28 bytes, lbl_1_bss_0.drums[i]). vtable lbl_1_data_3B8, update fn_1_11480,
 * states lbl_1_data_388 (fn_1_114C8), 394/3AC (fn_1_115FC), 37C/3A0 (fn_1_116C4). */
typedef struct M704Drum_s {
    /* 0x00 */ M704BASE base;
    /* 0x10 */ M704PMF state;
    /* 0x1C */ s16 no;
    /* 0x1E */ s16 srcMdl[1];
    /* 0x20 */ s16 mdl[1];
    /* 0x22 */ u8 pad22[2];
    /* 0x24 */ f32 rot; /* turned by the distance run (fn_1_1133C / fn_1_11380) */
} M704DRUM; /* size 0x28 */

/* Particle effect objects (heap, 0x20 bytes) owned by a player: dust (fn_1_11734, vtable lbl_1_data_3EC,
 * update fn_1_11DBC, hook fn_1_11F70) and splash (fn_1_1211C, vtable lbl_1_data_3E0, update fn_1_125B8,
 * hook fn_1_12750). */
typedef struct M704Dust_s {
    /* 0x00 */ M704BASE base;
    /* 0x10 */ ANIMDATA *anim;
    /* 0x14 */ HU3D_PARTICLE *particle; /* particle->hookData... points back at this object */
    /* 0x18 */ s16 no; /* player / camera index */
    /* 0x1A */ s16 mdl;
    /* 0x1C */ f32 unk1C;
} M704DUST; /* size 0x20 */

typedef struct M704Splash_s {
    /* 0x00 */ M704BASE base;
    /* 0x10 */ ANIMDATA *anim;
    /* 0x14 */ HU3D_PARTICLE *particle;
    /* 0x18 */ s16 no;
    /* 0x1A */ s16 mdl;
    /* 0x1C */ s16 idx; /* next particle slot (fn_1_122F8) */
    /* 0x1E */ u8 pad1E[2];
} M704SPLASH; /* size 0x20 */

/* Obstacle slot of a lane inside the course. */
typedef struct M704Slot_s {
    /* 0x00 */ void *obj; /* obstacle, NULL when free */
    /* 0x04 */ s16 kind;
    /* 0x06 */ u8 pad6[2];
} M704SLOT; /* size 0x8 */

/* Per-lane part of the course (0x164 bytes, at course + 0x18BC + lane * 0x164). */
typedef struct M704CourseLane_s {
    /* 0x000 */ s16 sideMdl[6]; /* obstacle A / B models, used in turn (sideNext) */
    /* 0x00C */ s32 sideNext; /* next sideMdl for an A / B spawn (mod 6) */
    /* 0x010 */ s16 sideLight[6]; /* light id, then its slot in the model's light list */
    /* 0x01C */ u8 unk1C[0x2C - 0x1C];
    /* 0x02C */ s16 markMdl[4]; /* obstacle C models, used in turn (markNext); the dtor (fn_1_12B94) kills markMdl[0..5]: [4] and [5] read markNo[0..1] */
    /* 0x034 */ s16 markNo[4]; /* lane * 4 + index */
    /* 0x03C */ s32 markNext; /* next markMdl / markNo for an obstacle C spawn (mod 4) */
    /* 0x040 */ s16 pool[3][24]; /* obstacle ids per kind (lbl_1_rodata_14C0 counts 4, 2, 6) */
    /* 0x0D0 */ s16 poolCnt[3];
    /* 0x0D6 */ s16 poolNext[3]; /* next pool entry per kind for an obstacle D spawn (mod poolCnt) */
    /* 0x0DC */ s32 entIdx; /* next course entry to spawn (fn_1_137F8) */
    /* 0x0E0 */ M704SLOT slot[16];
    /* 0x160 */ s32 nextSlot; /* fn_1_1336C search start */
} M704COURSELANE; /* size 0x164 */

/* Obstacle group placed on the course (copied from a M704LAYOUTENT by fn_1_130B8). */
typedef struct M704CourseEnt_s {
    /* 0x00 */ s32 layout;
    /* 0x04 */ f32 dist;
    /* 0x08 */ s16 kind;
    /* 0x0A */ u8 padA[2];
    /* 0x0C */ s32 param;
    /* 0x10 */ Vec ofs; /* kinds 2 / 3: start pos of obstacle A / B (z pushed down the lane) */
} M704COURSEENT; /* size 0x1C */

/* Course (heap, 0x1E4C bytes, lbl_1_bss_0.course): obstacle layouts and spawning. vtable lbl_1_data_5A8,
 * update fn_1_137B0, states lbl_1_data_474 (fn_1_137F8 spawn), 49C (fn_1_141A0 clear), 4A8 (fn_1_1435C idle). */
typedef struct M704Course_s {
    /* 0x0000 */ M704BASE base;
    /* 0x0010 */ M704PMF state;
    /* 0x001C */ M704COURSEENT ent[225]; /* obstacle groups of every layout, built by fn_1_130B8 */
    /* 0x18B8 */ s32 entCount;
    /* 0x18BC */ M704COURSELANE lane[4];
} M704COURSE; /* size 0x1E4C */

/* Obstacles (heap). All four classes derive from M704BASE (vtable at +4) and M704SCROLL (subobject at +0x10,
 * vtable = &classVtbl[3]) and own a course lane slot. Class data starts at 0x2C (cleared by the ctor).
 * A: 0xA8 bytes (vtable lbl_1_data_568), B: 0xBC (540), C: 0x5C (518), D: 0x70 (4F0). */
typedef struct M704ObstHead_s {
    /* 0x00 */ M704BASE base;
    /* 0x10 */ M704SCROLL scroll;
    /* 0x20 */ M704PMF state;
} M704OBSTHEAD; /* size 0x2C */

/* Obstacle A: moving actor (MgActorCreate), turning on a circle (cos/sin). */
typedef struct M704ObstA_s {
    /* 0x00 */ M704OBSTHEAD head;
    /* 0x2C */ MGACTOR *actor;
    /* 0x30 */ s16 lane;
    /* 0x32 */ s16 slot;
    /* 0x34 */ s16 mdl;
    /* 0x36 */ u8 pad36[2];
    /* 0x38 */ Vec pos;
    /* 0x44 */ f32 unk44;
    /* 0x48 */ u16 hitFlags; /* 1: touched (fn_1_14830) */
    /* 0x4A */ u8 pad4A[2];
    /* 0x4C */ Vec hitPos;
    /* 0x58 */ M704BODY body; /* collision circle for the COM (pos follows pos, fn_1_14AD0); fn_1_14460 destroys it */
    /* 0x7C */ u8 unk7C[0xA8 - 0x7C];
} M704OBSTA; /* size 0xA8 */

/* Obstacle B: moving actor (MgActorCreate), random start (frand). */
typedef struct M704ObstB_s {
    /* 0x00 */ M704OBSTHEAD head;
    /* 0x2C */ MGACTOR *actor;
    /* 0x30 */ s16 lane;
    /* 0x32 */ s16 slot;
    /* 0x34 */ s16 mdl;
    /* 0x36 */ u8 pad36[2];
    /* 0x38 */ s32 param;
    /* 0x3C */ Vec pos;
    /* 0x48 */ u8 unk48[0x4C - 0x48];
    /* 0x4C */ s16 side; /* fn_1_158E0 when touched: 0 inside the circle radius (hitPos.x), 1 outside */
    /* 0x4E */ u8 pad4E[2];
    /* 0x50 */ f32 unk50;
    /* 0x54 */ f32 rotY;
    /* 0x58 */ f32 unk58;
    /* 0x5C */ u16 hitFlags; /* 1: touched (fn_1_156F4) */
    /* 0x5E */ u8 pad5E[2];
    /* 0x60 */ Vec hitPos;
    /* 0x6C */ M704BODY body; /* collision circle for the COM (pos follows pos, fn_1_15918) */
    /* 0x90 */ u8 unk90[0xBC - 0x90];
} M704OBSTB; /* size 0xBC */

/* Obstacle C: animated wall / gate (motion end check, collision model mask). */
typedef struct M704ObstC_s {
    /* 0x00 */ M704OBSTHEAD head;
    /* 0x2C */ s16 lane;
    /* 0x2E */ s16 slot;
    /* 0x30 */ s16 mdl;
    /* 0x32 */ s16 shdMdl; /* game->wallMdl[idx], drawn transparent */
    /* 0x34 */ s16 colMdl; /* idx + 0x20 (MgActorColMapMaskSet) */
    /* 0x36 */ u8 pad36[2];
    /* 0x38 */ s32 step; /* fn_1_169F4: 0 wait for -70 degrees, 1 delay, 2 motion started */
    /* 0x3C */ f32 timer; /* seconds since step 1 began */
    /* 0x40 */ Vec pos;
    /* 0x4C */ Vec rot;
    /* 0x58 */ f32 unk58;
} M704OBSTC; /* size 0x5C */

/* Obstacle D: swinging / dropping trap with shadow map and timed sounds; 6 model triples from fn_1_2094/2100. */
typedef struct M704ObstD_s {
    /* 0x00 */ M704OBSTHEAD head;
    /* 0x2C */ s16 lane;
    /* 0x2E */ s16 slot;
    /* 0x30 */ s16 mdl[6];
    /* 0x3C */ s16 shdMdl[6];
    /* 0x48 */ s16 colMdl[6];
    /* 0x54 */ s32 kind;
    /* 0x58 */ s32 cnt; /* lbl_1_rodata_156C[kind]: 3 or 6 */
    /* 0x5C */ u8 unk5C[0x68 - 0x5C];
    /* 0x68 */ f32 unk68;
    /* 0x6C */ u8 unk6C[0x70 - 0x6C];
} M704OBSTD; /* size 0x70 */

/* Item hook object of a player (heap, 0x64 bytes, player->item; object "itemhook_I" of the player model).
 * vtable lbl_1_data_600, update fn_1_198F0, states lbl_1_data_5C4 (fn_1_1999C), 5DC (fn_1_19A94 path),
 * 5E8 (fn_1_19F9C), 5B8 / 5F4 (fn_1_1A028, idle). */
typedef struct M704ItemHook_s {
    /* 0x00 */ M704BASE base;
    /* 0x10 */ M704PMF state;
    /* 0x1C */ s16 no;
    /* 0x1E */ s16 srcMdl;
    /* 0x20 */ s16 mdl;
    /* 0x22 */ u8 pad22[4];
    /* 0x26 */ u8 shadow;
    /* 0x27 */ u8 pad27;
    /* 0x28 */ Vec pos;
    /* 0x34 */ Vec hookPos; /* "itemhook_I" object point; a carried player hangs 120 below it (fn_1_84B4) */
    /* 0x40 */ Vec unk40;
    /* 0x4C */ s32 frame; /* frame within the current key */
    /* 0x50 */ s32 key; /* lbl_1_rodata_1628 index */
    /* 0x54 */ s32 mode; /* path key mode: 1 carrying the player, 2 released it (fn_1_84B4) */
    /* 0x58 */ Vec target;
} M704ITEMHOOK; /* size 0x64 */

/* Camera work (lbl_1_bss_78): same system as m754 (fn_1_3884..5F04) with four cameras of 0x70 bytes. */
typedef struct M704Cam_s {
    /* 0x00 */ s16 mdl[16]; /* camera motion models, one per loaded motion */
    /* 0x20 */ s16 cur; /* playing motion index, -1 for none */
    /* 0x22 */ u8 playing;
    /* 0x24 */ s16 mode; /* 0 none, 1 shake, 2 wobble */
    /* 0x28 */ s32 frames;
    /* 0x2C */ f32 amp;
    /* 0x30 */ f32 step;
    /* 0x34 */ f32 t;
    /* 0x38 */ f32 angle;
    /* 0x3C */ u8 stopAtZero;
    /* 0x40 */ Vec pos;
    /* 0x4C */ Vec target;
    /* 0x58 */ Vec savedPos;
    /* 0x64 */ Vec savedTarget;
} M704CAM; /* size 0x70 (field split after 0x3C to confirm against fn_1_4BB8 / fn_1_52EC) */

typedef struct M704CamWork_s {
    /* 0x000 */ s16 mot[16]; /* loaded camera motions */
    /* 0x020 */ s16 motCnt;
    /* 0x022 */ u8 unk22[2];
    /* 0x024 */ M704CAM cam[4];
} M704CAMWORK; /* size 0x1E4 */


/* Body pushed by the walls (fn_1_19190 / fn_1_19254). */
typedef struct M704CBody_s {
    /* 0x00 */ u8 kind; /* 1 = pushed by walls */
    /* 0x01 */ u8 unk1;
    /* 0x02 */ s16 id; /* last wall segment touched */
    /* 0x04 */ s16 prev;
    /* 0x06 */ u8 unk6[2];
    /* 0x08 */ Vec *pos;
    /* 0x0C */ Vec push; /* push direction set by the walls (y unused) */
    /* 0x18 */ f32 radius;
} M704CBODY;

typedef struct M704Seg_s {
    /* 0x00 */ Vec a;
    /* 0x0C */ Vec b;
} M704SEG; /* size 0x18 */

typedef struct M704SegEnt_s {
    /* 0x00 */ M704SEG *seg;
    /* 0x04 */ Vec d;
    /* 0x10 */ f32 lenSq;
} M704SEGENT; /* size 0x14 */

typedef struct M704Walls_s {
    /* 0x000 */ M704SEG *segs;
    /* 0x004 */ s32 count;
    /* 0x008 */ M704SEGENT ent[20];
    /* 0x198 */ Vec center;
    /* 0x1A4 */ M704CBODY *objs[10];
    /* 0x1CC */ s32 objMax;
} M704WALLS; /* size 0x1D0 */

/* Module work (lbl_1_bss_0, 0x70 bytes; ObjectSetup clears the first 0x6C). */
typedef struct M704Work_s {
    /* 0x00 */ OMOBJMAN *man;
    /* 0x04 */ MGTIMER *lastTimer; /* race mode: 30 s last count, started at frame 16200 */
    /* 0x08 */ MGTIMER *timer; /* race mode: record timer (type 1, 18000 frames) */
    /* 0x0C */ MGTIMER *playerTimer[4]; /* time mode: one 90 s timer per player */
    /* 0x1C */ s16 scoreBox[4]; /* time mode */
    /* 0x24 */ M704GAME *game;
    /* 0x28 */ M704PLAYER *players[4];
    /* 0x38 */ M704LANE *lanes[4];
    /* 0x48 */ M704DRUM *drums[4];
    /* 0x58 */ M704SCENERY *scenery[4];
    /* 0x68 */ M704COURSE *course;
} M704WORK; /* size 0x6C (the bss object is padded to 0x70) */

/* ---------------------------------------------------------------------------------------------------------
 * Prototypes, in address order.
 * --------------------------------------------------------------------------------------------------------- */
void ObjectSetup(void);
void fn_1_198(void);
void fn_1_1DC(void);
void fn_1_37C(s16 mode, s16 frame);
void fn_1_39C(s16 mode, s16 frame);
void fn_1_3A0(s16 mode, s16 frame);
void fn_1_3A4(s16 mode, s16 frame);
void fn_1_3A8(s16 mode, s16 frame);
void fn_1_3AC(s16 mode, s16 frame);
void fn_1_3B0(s16 mode, s16 frame);
void fn_1_3B4(s16 mode, s16 frame);
void fn_1_3B8(s16 mode, s16 frame);
void fn_1_3E0(s16 mode, s16 frame);
s32 fn_1_4A0(s32 no);
M704BASE *fn_1_4F8(M704BASE *self, s16 prio, u16 mdlcnt, u16 mtncnt);
M704BASE *fn_1_5B0(M704BASE *self, s16 del);
void fn_1_65C(OMOBJ *obj);
M704GAME *fn_1_6A4(M704GAME *game);
M704GAME *fn_1_788(M704GAME *game, s16 del);
void fn_1_990(M704GAME *game);
void fn_1_1540(M704GAME *game);
void fn_1_1BB8(M704GAME *game);
void fn_1_1DCC(M704GAME *game);
void fn_1_1EC0(M704GAME *game);
void fn_1_1F44(M704GAME *game);
s16 fn_1_2094(M704GAME *game, s32 kind, s32 idx);
s16 fn_1_2100(M704GAME *game, s32 kind, s32 idx);
void fn_1_216C(M704GAME *game);
void fn_1_23D8(M704GAME *game);
void fn_1_2594(M704GAME *game);
void fn_1_276C(M704GAME *game, f32 *x, f32 *y, f32 *w, f32 *h);
f32 fn_1_2940(f32 a, f32 b, s32 cur, s32 max);
f32 fn_1_29A4(f32 a, f32 b, s32 cur, s32 max);
f32 fn_1_2A20(f32 a, f32 b, s32 cur, s32 max);
f32 fn_1_2AA4(f32 p0, f32 p1, f32 p2, f32 t);
f32 fn_1_2B08(f32 pos, f32 *vel);
#pragma cplusplus on
extern "C" M704Vec fn_1_2B5C(Vec a, Vec b, s32 cur, s32 max);
extern "C" M704Vec fn_1_2D78(Vec a, Vec b, s32 cur, s32 max);
extern "C" M704Vec fn_1_2FDC(Vec a, Vec b, s32 cur, s32 max);
#pragma cplusplus reset
void fn_1_3258(Vec *out, Vec *p0, Vec *p1, Vec *p2, f32 t);
void fn_1_34CC(Vec *in, Vec *out);
void fn_1_367C(f32 *angle);
void fn_1_371C(Vec *rot);
f32 fn_1_38F4(f32 x, f32 y);
void fn_1_3A28(f32 *x, f32 *y, f32 max);
void fn_1_3BD0(s32 *x, s32 *y, f32 max);
void fn_1_3E20(f32 *x, f32 *y, f32 max, f32 scale);
void fn_1_3FFC(Vec *pos, s32 cam);
void fn_1_4294(s16 mdl, f32 r, f32 g, f32 b);
void fn_1_4360(s16 mdl, char *name, f32 r, f32 g, f32 b);
void fn_1_4498(s32 seId, Vec *pos, s32 vol, f32 minPan, f32 maxPan, s32 cam);
void *__nw__FUl(u32 size);
void *fn_1_479C(u32 size);
void fn_1_47CC(void *ptr);
void fn_1_47F4(void *ptr);
void fn_1_481C(void);
void fn_1_4858(void);
void fn_1_4BB8(s32 cam);
void fn_1_4D50(void);
void fn_1_4DF8(s32 cam);
void fn_1_4E78(s32 dataNum);
void fn_1_4F88(s16 idx, s32 cam);
void fn_1_5030(s16 idx, s32 cam);
void fn_1_50D8(s32 cam);
s32 fn_1_5144(s32 cam);
void fn_1_51DC(s32 frames, f32 amp, s32 cam);
#pragma cplusplus on
extern "C" void fn_1_52EC(s32 cam);
#pragma cplusplus reset
void fn_1_558C(s32 cam);
void fn_1_5638(s32 cam);
void fn_1_581C(Vec pos, Vec target, s32 cam);
void fn_1_58B0(s32 cam);
#pragma cplusplus on
extern "C" M704Vec fn_1_5D14(Vec eye, Vec target);
#pragma cplusplus reset
void fn_1_5DD0(Vec eye, Vec target, s32 cam);
void fn_1_6358(OMOBJ *obj);
void fn_1_6398(s32 cam);
M704PLAYER *__ct__10M704PlayerFll(M704PLAYER *self, s32 no, s32 rank);
void *fn_1_744C(void *self, s16 del);
M704PLAYER *fn_1_74A4(M704PLAYER *self, s16 del);
void fn_1_756C(M704PLAYER *self);
void fn_1_79B0(M704PLAYER *self, u32 mot, u8 force, u8 once, f32 shift);
s32 fn_1_7A68(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b);
void fn_1_7B98(MGACTOR *actor, int param);
void fn_1_7D60(M704PLAYER *self);
void fn_1_7D6C(M704PLAYER *self);
void fn_1_7DE0(M704PLAYER *self);
void fn_1_8144(M704PLAYER *self);
void fn_1_829C(M704PLAYER *self);
void fn_1_84B4(M704PLAYER *self);
void fn_1_917C(M704PLAYER *self);
void fn_1_92F0(M704PLAYER *self);
void fn_1_92F4(M704PLAYER *self);
void fn_1_98C8(M704PLAYER *self);
void fn_1_99D4(M704PLAYER *self);
void fn_1_9B40(M704PLAYER *self);
u8 fn_1_9BF0(M704PLAYER *self);
u8 fn_1_9FB4(M704PLAYER *self);
#pragma cplusplus on
extern "C" u8 fn_1_A070(M704PLAYER *self);
#pragma cplusplus reset
void fn_1_A21C(M704PLAYER *self);
void fn_1_A3BC(M704PLAYER *self, s16 mot, s16 time, u8 surface);
void fn_1_AACC(M704PLAYER *self);
void fn_1_ACA8(M704PLAYER *self);
void fn_1_AF14(M704PLAYER *self);
void fn_1_B254(M704PLAYER *self);
void fn_1_B3E4(M704PLAYER *self);
void fn_1_B6C8(M704PLAYER *self);
#pragma cplusplus on
extern "C" f32 fn_1_B92C(M704PLAYER *self, M704SLOT *slot);
#pragma cplusplus reset
#pragma cplusplus on
extern "C" f32 fn_1_BA14(M704PLAYER *self, M704SLOT *slot);
#pragma cplusplus reset
M704SLOT *fn_1_BAC4(M704PLAYER *self, f32 dist);
u8 fn_1_BCB4(M704PLAYER *self);
u8 fn_1_C0F4(M704PLAYER *self, M704SLOT *slot, f32 dist);
u8 fn_1_C444(M704PLAYER *self, M704SLOT *slot, f32 dist);
u8 fn_1_C83C(M704PLAYER *self, M704SLOT *slot, f32 dist);
u8 fn_1_C9C0(M704PLAYER *self, M704SLOT *slot, f32 dist);
u8 fn_1_CCF0(M704PLAYER *self, M704SLOT *slot, f32 dist);
void fn_1_D098(M704PLAYER *self);
void fn_1_D0E4(M704PLAYER *self);
s16 fn_1_D1B4(s16 no, s16 charNo, s16 seNo, u8 flag);
void fn_1_D254(MGPLAYER *mg);
void fn_1_D37C(MGPLAYER *mg);
void fn_1_E2EC(MGPLAYER *mg);
void fn_1_E9D4(MGPLAYER *mg);
void fn_1_E9D8(void);
void *fn_1_EA14(void *self, s16 del);
f32 fn_1_EA60(M704SCROLL *self);
f32 fn_1_EA68(M704SCROLL *self);
M704LANE *__ct__8M704LaneFsPs(M704LANE *self, s32 no, s16 *mdl);
M704LANE *fn_1_EB44(M704LANE *self, s16 del);
void fn_1_EC14(M704LANE *self);
void fn_1_F318(M704LANE *self);
void fn_1_F360(M704LANE *self, s32 idx);
void fn_1_F4B8(M704LANE *self, f32 dist);
void fn_1_1001C(M704LANE *self, f32 dist);
void fn_1_10050(M704LANE *self, s32 block, s32 slot, s32 layout, s32 param);
void fn_1_1007C(M704LANE *self);
void fn_1_100C4(M704LANE *self);
void fn_1_102E0(M704LANE *self);
M704SCENERY *__ct__11M704SceneryFsPs(M704SCENERY *self, s16 no, s16 *mdl);
M704SCENERY *fn_1_10398(M704SCENERY *self, s16 del);
void fn_1_10494(M704SCENERY *self);
void fn_1_10A30(M704SCENERY *self, f32 dist);
void fn_1_10E70(M704SCENERY *self, f32 dist);
void fn_1_10EA4(M704SCENERY *self);
void fn_1_10EEC(M704SCENERY *self);
void fn_1_10FE0(M704SCENERY *self);
void fn_1_11094(M704SCENERY *self);
M704DRUM *__ct__8M704DrumFsPs(M704DRUM *self, s16 no, s16 *mdl);
M704DRUM *fn_1_1114C(M704DRUM *self, s16 del);
void fn_1_111DC(M704DRUM *self);
void fn_1_1133C(M704DRUM *self, f32 dist);
void fn_1_11380(M704DRUM *self, f32 dist);
void fn_1_113C8(M704DRUM *self, f32 rot);
void fn_1_11480(M704DRUM *self);
void fn_1_114C8(M704DRUM *self);
void fn_1_115FC(M704DRUM *self);
void fn_1_116C4(M704DRUM *self);
M704DUST *fn_1_11734(M704DUST *self, s16 no);
M704DUST *fn_1_1186C(M704DUST *self, s16 del);
void fn_1_118E4(M704DUST *self, Vec pos);
void fn_1_11C18(M704DUST *self);
void fn_1_11DBC(M704DUST *self);
void fn_1_11F70(HU3DMODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
M704SPLASH *fn_1_1211C(M704SPLASH *self, s16 no);
M704SPLASH *fn_1_12280(M704SPLASH *self, s16 del);
void fn_1_122F8(M704SPLASH *self, Vec *pos, Vec *vel);
void fn_1_12420(M704SPLASH *self);
void fn_1_125B8(M704SPLASH *self);
void fn_1_12750(HU3DMODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
M704COURSE *__ct__10M704CourseFv(M704COURSE *self);
M704COURSE *fn_1_12B94(M704COURSE *self, s16 del);
void fn_1_12C94(M704COURSE *self);
void fn_1_13070(M704COURSE *self);
void fn_1_130B8(M704COURSE *self, s32 layout);
s32 fn_1_1336C(M704COURSE *self, s32 lane);
void fn_1_1354C(M704COURSE *self, s32 lane, s32 slot, s32 kind, void *obj);
void fn_1_135A4(M704COURSE *self, s32 lane, s32 slot);
void fn_1_133E8(M704COURSE *self);
struct M704ObstC_s *fn_1_13600(M704COURSE *self, s32 lane, s32 colMdl);
void fn_1_136A0(M704COURSE *self, s32 lane, f32 dist);
void fn_1_137B0(M704COURSE *self);
void fn_1_137F8(M704COURSE *self);
void fn_1_141A0(M704COURSE *self);
void fn_1_1435C(M704COURSE *self);
M704OBSTA *__ct__9M704ObstAFlllstruct(M704OBSTA *self, s32 lane, s32 slot, s32 mdl, Vec pos);
void *fn_1_14460(void *self, s16 del);
M704OBSTA *fn_1_144B8(M704OBSTA *self, s16 del);
void fn_1_14604(M704OBSTA *self);
s32 fn_1_14830(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b);
void fn_1_148F8(M704OBSTA *self);
void fn_1_14ACC(M704OBSTA *self);
void fn_1_14AD0(M704OBSTA *self);
void fn_1_14B74(M704OBSTA *self, f32 dist);
void fn_1_14CBC(M704OBSTA *self);
void fn_1_14EB4(M704OBSTA *self);
void fn_1_1509C(M704OBSTA *self);
void fn_1_151D4(M704OBSTB *self);
M704OBSTB *__ct__9M704ObstBFllllstruct(M704OBSTB *self, s32 lane, s32 slot, s32 mdl, s32 param, Vec pos);
void *fn_1_152E4(void *self, s16 del);
M704OBSTB *fn_1_1533C(M704OBSTB *self, s16 del);
void fn_1_15488(M704OBSTB *self);
s32 fn_1_156F4(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b);
void fn_1_157BC(M704OBSTB *self);
void fn_1_158E0(M704OBSTB *self);
void fn_1_15918(M704OBSTB *self);
void fn_1_159B0(M704OBSTB *self, f32 dist);
void fn_1_15AEC(M704OBSTB *self);
void fn_1_15CD8(M704OBSTB *self);
void fn_1_15F70(M704OBSTB *self);
void fn_1_160A8(M704OBSTB *self);
M704OBSTC *__ct__9M704ObstCFllllstruct(M704OBSTC *self, s32 lane, s32 slot, s32 mdl, s32 idx, Vec pos);
M704OBSTC *fn_1_16328(M704OBSTC *self, s16 del);
void fn_1_16474(M704OBSTC *self);
void fn_1_16610(M704OBSTC *self);
s32 fn_1_166B4(M704OBSTC *self);
void fn_1_16704(M704OBSTC *self);
void fn_1_16770(M704OBSTC *self, f32 dist);
void fn_1_16820(M704OBSTC *self);
void fn_1_169F4(M704OBSTC *self);
void fn_1_16BE4(M704OBSTC *self);
void fn_1_16D1C(M704OBSTC *self);
M704OBSTD *__ct__9M704ObstDFllPlPlPllf(M704OBSTD *self, s32 lane, s32 slot, s32 *mdl, s32 *shdMdl, s32 *colMdl, s32 kind,
    f32 pos);
M704OBSTD *fn_1_16E7C(M704OBSTD *self, s16 del);
void fn_1_16FF8(M704OBSTD *self);
void fn_1_172F4(M704OBSTD *self);
void fn_1_17398(M704OBSTD *self);
void fn_1_174DC(M704OBSTD *self, f32 dist);
void fn_1_17664(M704OBSTD *self);
void fn_1_17D48(M704OBSTD *self);
#pragma cplusplus on
extern "C" void fn_1_18014(M704OBSTD *self);
#pragma cplusplus reset
void fn_1_180F0(M704OBSTD *self);
void fn_1_18258(void *self);
M704SCROLL *fn_1_1825C(M704SCROLL *self, s16 del);
void fn_1_182B4(M704SCROLL *self);
void fn_1_182C0(M704SCROLL *self, f32 dist);
void fn_1_182D0(M704SCROLL *self, f32 dist);
void fn_1_182D8(M704SCROLL *self, f32 dist);
void fn_1_182E0(M704SCROLL *self, f32 dist);
void fn_1_182E8(M704SCROLL *self, f32 dist);
u8 fn_1_182F0(M704BODY *a, M704BODY *b);
u8 fn_1_183CC(M704BODY *a, M704BODY *b);
u8 fn_1_18488(M704BODY *a, M704BODY *b);
u8 fn_1_18530(Vec *pos, M704BODY *obj);
u8 fn_1_185AC(M704BODY *a, M704BODY *b);
void fn_1_189CC(M704BODYLIST *self);
M704WALLS *fn_1_18F78(M704WALLS *self);
void *fn_1_18FB4(void *self, s16 del);
void fn_1_19000(M704WALLS *self, M704SEG *seg, s32 count);
void fn_1_19190(M704WALLS *self);
void fn_1_19254(M704WALLS *self, s32 obj, s32 seg);
M704ITEMHOOK *fn_1_196AC(M704ITEMHOOK *self, s16 no);
M704ITEMHOOK *fn_1_19758(M704ITEMHOOK *self, s16 del);
void fn_1_197C4(M704ITEMHOOK *self);
void fn_1_19894(M704ITEMHOOK *self, Vec *target);
void fn_1_198F0(M704ITEMHOOK *self);
void fn_1_1999C(M704ITEMHOOK *self);
void fn_1_19A94(M704ITEMHOOK *self);
void fn_1_19F9C(M704ITEMHOOK *self);
void fn_1_1A028(M704ITEMHOOK *self);
s32 fn_1_1A02C(M704PMF *pmf);
s32 fn_1_1A05C(M704PMF *a, M704PMF *b);
void fn_1_1A098(void);
void fn_1_1A0CC(void);
void __ptmf_scall(void);
void fn_1_1A128(void);
M704PMF *fn_1_1A150(s32 adj, M704PMF *src, M704PMF *dst);

MGSEQPARAM lbl_1_data_0
    = { 0, 1, fn_1_37C, fn_1_39C, fn_1_3A0, fn_1_3A4, fn_1_3A8, fn_1_3AC, fn_1_3B0, fn_1_3B4, fn_1_3B8 };
char lbl_1_data_28[] = "******* Sequence Manager Example ObjectSetup *********\n";

/* Object name lists of the model table (shadow map receivers). */
char lbl_1_data_60[] = "mg704-Base10";
char *lbl_1_data_70[] = { lbl_1_data_60, NULL };
char lbl_1_data_78[] = "mg704-Base04";
char lbl_1_data_85[] = "mg704-Base04kabe";
char *lbl_1_data_98[] = { lbl_1_data_78, lbl_1_data_85, NULL };
char *lbl_1_data_A4[] = { lbl_1_data_60, NULL };
char *lbl_1_data_AC[] = { lbl_1_data_60, NULL };
char lbl_1_data_B4[] = "mg704-Base05";
char *lbl_1_data_C4[] = { lbl_1_data_B4, NULL };
char lbl_1_data_CC[] = "mg704-BaseG";
char *lbl_1_data_D8[] = { lbl_1_data_CC, NULL };
/* dtk merged the next three: "mg704-Base09", { "mg704-Base09", NULL } (unused), { lbl_1_data_60, NULL }. */
char lbl_1_data_E0[] = "mg704-Base09";
char *lbl_1_data_F0[] = { lbl_1_data_E0, NULL };
char *lbl_1_data_F8[] = { lbl_1_data_60, NULL };
char lbl_1_data_100[] = "mg704-Base02";
char *lbl_1_data_110[] = { lbl_1_data_100, NULL };
char lbl_1_data_118[] = "mg704-Base03";
char *lbl_1_data_128[] = { lbl_1_data_118, NULL };

extern const M704VIEWANIM lbl_1_rodata_52C[4];
extern const M704VIEWANIM lbl_1_rodata_62C[4];
extern const M704VIEWANIM lbl_1_rodata_72C[4];
extern const M704VIEWANIM lbl_1_rodata_82C[4];
/* End split screen animation, by winner. */
const M704VIEWANIM *lbl_1_data_130[4] = { lbl_1_rodata_52C, lbl_1_rodata_62C, lbl_1_rodata_72C, lbl_1_rodata_82C };

/* Winner decoration objects (in the local initializer lbl_1_rodata_9C0 of fn_1_1540). */
char lbl_1_data_140[] = "mg704-null_p2";
char lbl_1_data_14E[] = "mg704-null_p1";
/* 0x15C: jump table of fn_1_1540 */

M704VFUNC lbl_1_data_184[3] = { NULL, NULL, (M704VFUNC)fn_1_1540 }; /* game vtable */
M704VFUNC lbl_1_data_190[4] = { NULL, NULL, NULL, NULL }; /* M704BASE vtable */
f32 lbl_1_data_1A0[2] = { 980.665f, 0.0f }; /* gravity (fn_1_481C) */
/* MgPlayerCreate motion data numbers. */
u32 lbl_1_data_1A8[17] = { 0xB00000, 0xB00001, 0xB00002, 0xB00003, 0xAA006D, 0xB00005, 0xAA003B, 0xB00008, 0xB0000A,
    0xB00009, 0xB0000D, 0xB0000E, 0xB00010, 0xB00011, 0xB00015, 0xB00015, 0 };
/* Extra player motions (CharMotionCreate -> player->mot). */
u32 lbl_1_data_1EC[4] = { 0xB0001A, 0xB00022, 0xB00006, 0xB00007 };
f32 lbl_1_data_1FC = 980.665f; /* gravity (fn_1_E9D8) */
u8 lbl_1_data_200[2] = { 0, 0 }; /* cleared by every player update (fn_1_7D6C) */
/* Dust / splash effect ranges per ground kind (fn_1_A3BC): {start, end} pairs as s8 plus -1 padding. */
s8 lbl_1_data_202[60] = { 10, 32, -1, -1, 20, 40, -1, -1, 12, 37, -1, -1, 4, 25, -1, -1, 5, 30, -1, -1, 23, 50, -1, -1,
    19, 39, -1, -1, 17, 38, -1, -1, 10, 32, -1, -1, 17, 38, -1, -1, 6, 27, -1, -1, 9, 32, -1, -1, 21, 44, -1, -1, 21,
    44, -1, -1, 21, 44, -1, -1 };
s8 lbl_1_data_23E[62] = { 15, 29, -1, -1, 5, 19, -1, -1, 5, 22, -1, -1, 12, 28, -1, -1, 18, 35, -1, -1, 0, 16, -1, -1,
    12, 28, -1, -1, 14, 30, -1, -1, 10, 32, -1, -1, 14, 30, -1, -1, 6, 23, -1, -1, 4, 20, -1, -1, 16, 32, -1, -1, 16,
    32, -1, -1, 16, 32, -1, -1, 0, 0 };

/* Player states. */
M704PMF lbl_1_data_27C = { 0, -1, fn_1_7DE0 }; /* intro */
M704PMF lbl_1_data_288 = { 0, -1, fn_1_8144 }; /* run */
M704PMF lbl_1_data_294 = { 0, -1, fn_1_92F4 }; /* hit / knocked back */
M704PMF lbl_1_data_2A0 = { 0, -1, fn_1_92F4 };
M704PMF lbl_1_data_2AC = { 0, -1, fn_1_8144 };
M704PMF lbl_1_data_2B8 = { 0, -1, fn_1_92F4 };
M704PMF lbl_1_data_2C4 = { 0, -1, fn_1_8144 };
/* 0x2D0: jump table of fn_1_84B4 */
char lbl_1_data_2EC[] = "dmg704-null-bou2";
char lbl_1_data_2FD[] = "dmg704-null-bou1";
M704PMF lbl_1_data_310 = { 0, -1, fn_1_829C };
M704PMF lbl_1_data_31C = { 0, -1, fn_1_84B4 }; /* goal / finish */
M704PMF lbl_1_data_328 = { 0, -1, fn_1_917C };
M704VFUNC lbl_1_data_334[3] = { NULL, NULL, (M704VFUNC)fn_1_7D6C }; /* player vtable */

/* Lane states. */
M704PMF lbl_1_data_340 = { 0, -1, fn_1_100C4 };
M704PMF lbl_1_data_34C = { 0, -1, fn_1_102E0 };
/* Scenery states. */
M704PMF lbl_1_data_358 = { 0, -1, fn_1_10EEC };
M704PMF lbl_1_data_364 = { 0, -1, fn_1_10FE0 };
M704PMF lbl_1_data_370 = { 0, -1, fn_1_11094 };
/* Drum states. */
M704PMF lbl_1_data_37C = { 0, -1, fn_1_116C4 };
M704PMF lbl_1_data_388 = { 0, -1, fn_1_114C8 };
M704PMF lbl_1_data_394 = { 0, -1, fn_1_115FC };
M704PMF lbl_1_data_3A0 = { 0, -1, fn_1_116C4 };
M704PMF lbl_1_data_3AC = { 0, -1, fn_1_115FC };
M704VFUNC lbl_1_data_3B8[3] = { NULL, NULL, (M704VFUNC)fn_1_11480 }; /* drum vtable */
M704VFUNC lbl_1_data_3C4[3] = { NULL, NULL, (M704VFUNC)fn_1_10EA4 }; /* scenery vtable */
M704VFUNC lbl_1_data_3D0[4] = { NULL, NULL, (M704VFUNC)fn_1_1007C, NULL }; /* lane vtable */
M704VFUNC lbl_1_data_3E0[3] = { NULL, NULL, (M704VFUNC)fn_1_125B8 }; /* splash vtable */
M704VFUNC lbl_1_data_3EC[3] = { NULL, NULL, (M704VFUNC)fn_1_11DBC }; /* dust vtable */

extern const M704LAYOUTENT lbl_1_rodata_1068[5];
extern const M704LAYOUTENT lbl_1_rodata_10F4[6];
extern const M704LAYOUTENT lbl_1_rodata_119C[6];
extern const M704LAYOUTENT lbl_1_rodata_1244[6];
extern const M704LAYOUTENT lbl_1_rodata_12EC[6];
extern const M704LAYOUTENT lbl_1_rodata_1394[3];
extern const M704LAYOUTENT lbl_1_rodata_13E8[3];
extern const M704LAYOUTENT lbl_1_rodata_143C[3];
/* Obstacle layouts (fn_1_130B8), 15 slots, 8 used. */
M704LAYOUT lbl_1_data_3F8[15] = { { lbl_1_rodata_1068, 5 }, { lbl_1_rodata_10F4, 6 }, { lbl_1_rodata_119C, 6 },
    { lbl_1_rodata_1244, 6 }, { lbl_1_rodata_12EC, 6 }, { lbl_1_rodata_1394, 3 }, { lbl_1_rodata_13E8, 3 },
    { lbl_1_rodata_143C, 3 } };
u8 lbl_1_data_470[2] = { 0, 0 }; /* obstacle C sound flags (cleared each frame by fn_1_16820, set by fn_1_169F4) */
u8 lbl_1_data_472[2] = { 0, 0 }; /* obstacle D sound flags (cleared each frame by fn_1_17D48, set by fn_1_17664) */

/* Course states. */
M704PMF lbl_1_data_474 = { 0, -1, fn_1_137F8 };
/* 0x480: jump table of fn_1_130B8 */
M704PMF lbl_1_data_49C = { 0, -1, fn_1_141A0 };
M704PMF lbl_1_data_4A8 = { 0, -1, fn_1_1435C };
/* Obstacle states. */
M704PMF lbl_1_data_4B4 = { 0, -1, fn_1_14EB4 }; /* A */
M704PMF lbl_1_data_4C0 = { 0, -1, fn_1_15CD8 }; /* B */
M704PMF lbl_1_data_4CC = { 0, -1, fn_1_160A8 }; /* B */
M704PMF lbl_1_data_4D8 = { 0, -1, fn_1_169F4 }; /* C */
M704PMF lbl_1_data_4E4 = { 0, -1, fn_1_18014 }; /* D */
/* Obstacle vtables: [0..2] primary (update at [2]); from [3] the M704SCROLL part (the subobject's vtbl points
 * at [3]: [5] posGet, [6] this-adjusting scroll thunk, [7] prevSave, [8] radiusGet), [9] the class scroll. */
M704VFUNC lbl_1_data_4F0[10] = { NULL, NULL, (M704VFUNC)fn_1_17D48, NULL, NULL, (M704VFUNC)fn_1_EA60,
    (M704VFUNC)fn_1_182E8, (M704VFUNC)fn_1_182B4, (M704VFUNC)fn_1_EA68, (M704VFUNC)fn_1_174DC };
M704VFUNC lbl_1_data_518[10] = { NULL, NULL, (M704VFUNC)fn_1_16820, NULL, NULL, (M704VFUNC)fn_1_EA60,
    (M704VFUNC)fn_1_182E0, (M704VFUNC)fn_1_182B4, (M704VFUNC)fn_1_EA68, (M704VFUNC)fn_1_16770 };
M704VFUNC lbl_1_data_540[10] = { NULL, NULL, (M704VFUNC)fn_1_15AEC, NULL, NULL, (M704VFUNC)fn_1_EA60,
    (M704VFUNC)fn_1_182D8, (M704VFUNC)fn_1_182B4, (M704VFUNC)fn_1_EA68, (M704VFUNC)fn_1_159B0 };
M704VFUNC lbl_1_data_568[10] = { NULL, NULL, (M704VFUNC)fn_1_14CBC, NULL, NULL, (M704VFUNC)fn_1_EA60,
    (M704VFUNC)fn_1_182D0, (M704VFUNC)fn_1_182B4, (M704VFUNC)fn_1_EA68, (M704VFUNC)fn_1_14B74 };
M704VFUNC lbl_1_data_590[6] = { NULL, NULL, (M704VFUNC)fn_1_EA60, (M704VFUNC)fn_1_182C0, (M704VFUNC)fn_1_182B4,
    (M704VFUNC)fn_1_EA68 }; /* M704SCROLL vtable */
M704VFUNC lbl_1_data_5A8[4] = { NULL, NULL, (M704VFUNC)fn_1_137B0, NULL }; /* course vtable */
/* Item hook states. */
M704PMF lbl_1_data_5B8 = { 0, -1, fn_1_1A028 };
M704PMF lbl_1_data_5C4 = { 0, -1, fn_1_1999C };
char lbl_1_data_5D0[] = "itemhook_I";
M704PMF lbl_1_data_5DC = { 0, -1, fn_1_19A94 };
M704PMF lbl_1_data_5E8 = { 0, -1, fn_1_19F9C };
M704PMF lbl_1_data_5F4 = { 0, -1, fn_1_1A028 };
M704VFUNC lbl_1_data_600[3] = { NULL, NULL, (M704VFUNC)fn_1_198F0 }; /* item hook vtable */

/* ---------------------------------------------------------------------------------------------------------
 * .bss, declared in reverse so it is emitted in address order.
 * --------------------------------------------------------------------------------------------------------- */
f32 lbl_1_bss_260; /* gravity per frame squared (fn_1_E9D8) */
M704CAMWORK lbl_1_bss_78;
f32 lbl_1_bss_70[2]; /* gravity per frame squared (fn_1_481C, used by fn_1_2B08) */
M704WORK lbl_1_bss_0;

static inline void M704ScrollFini(M704SCROLL *scroll)
{
    if (scroll) {
        scroll->vtbl = lbl_1_data_590;
    }
}

static inline void M704ScrollInit(M704SCROLL *scroll)
{
    scroll->vtbl = lbl_1_data_590;
    memset(&scroll->pos, 0, 0xC);
}

/* Distance the runner moved this frame. */
static inline f32 M704PlayerSpeedGet(M704PLAYER *player)
{
    return player->speed;
}

/* The lane's runner reached the goal. */
static inline u8 M704LaneGoalGet(M704LANE *lane)
{
    return lane->goal;
}


/* ---------------------------------------------------------------------------------------------------------
 * .rodata tables. Literal floats are left to the functions. These rodata objects are local aggregate
 * initializers of the named function (declare them there, not as globals): 94C / 950 / 962 / 964 (fn_1_990
 * model lists), 9C0 (fn_1_1540 winner object names), 9FC, B08 / B30 (camera up vectors), BB8 (fn_1_756C
 * MgPlayer mode function table: [1] fn_1_D37C, [2] fn_1_E2EC, [10] fn_1_E9D4), C30 / C3C / C48, C60 / C68 (fn_1_84B4),
 * D80 (fn_1_ACA8), D9C, DF8, F58 / F64 / F70 (fn_1_F4B8), FE0 (fn_1_12750 colors), 14C0 (fn_1_12C94),
 * 14F0, 14FC / 1514 (fn_1_137F8), 1550, 156C, 1574 (fn_1_16FF8), 15A4 (fn_1_17398), 15D4 (fn_1_17664), 1620, 1768 (item hook).
 * --------------------------------------------------------------------------------------------------------- */
const M704MODELTBL lbl_1_rodata_18[32] = {
    { 0x530000, -1, 1, 0, 0x1, { 0.0f, 0.0f, 0.0f }, lbl_1_data_70 },
    { 0x530001, -1, 1, 0, 0x1, { 0.0f, 0.0f, 0.0f }, lbl_1_data_98 },
    { 0x530002, -1, 1, 0, 0x1, { 0.0f, 0.0f, 0.0f }, lbl_1_data_A4 },
    { 0x530003, -1, 1, 0, 0x1, { 0.0f, 0.0f, 0.0f }, lbl_1_data_AC },
    { 0x530004, -1, 1, 0, 0x1, { 0.0f, 0.0f, 0.0f }, lbl_1_data_70 },
    { 0x530005, -1, 1, 0, 0x1, { 0.0f, 0.0f, 0.0f }, lbl_1_data_D8 },
    { 0x530006, -1, 1, 0, 0x1, { 0.0f, 0.0f, 0.0f }, lbl_1_data_C4 },
    { 0x530007, -1, 1, 0, 0x1, { 0.0f, 0.0f, 0.0f }, lbl_1_data_70 },
    { 0x530008, -1, 1, 0, 0x1, { 0.0f, 0.0f, 0.0f }, lbl_1_data_70 },
    { 0x530009, -1, 1, 0, 0x1, { 0.0f, 0.0f, 0.0f }, lbl_1_data_128 },
    { 0x53000A, -1, 1, 0, 0x1, { 0.0f, 0.0f, 0.0f }, lbl_1_data_98 },
    { 0x53000B, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x53000C, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x53000D, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x530010, -1, 1, 0, 0x1, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x530011, -1, 1, 0, 0x1, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x530012, -1, 1, 0, 0x1, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x530013, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x530014, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x530015, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x53001E, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x53001F, -1, 0, 1, 0x1, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x530020, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x530016, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x530017, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x530018, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x530019, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x53001A, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x53001B, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x53001C, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x53001D, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x530021, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, NULL },
};
const M704MOTTBL lbl_1_rodata_418[1] = { { 0x530022, 31, 1 } };
const u32 lbl_1_rodata_420[3] = { 0x2B0002, 0x2B0004, 0xC0000 }; /* sprite anims (2 loaded) */
/* Intro split screen animation (fn_1_216C), per camera. */
const M704VIEWANIM lbl_1_rodata_42C[4] = {
    { { 0.0f, 0.0f, 640.0f, 480.0f }, { 0.0f, 0.0f, 640.0f, 480.0f },
      { 0.0f, 0.0f, 319.0f, 239.0f }, { 0.0f, 0.0f, 336.0f, 280.0f } },
    { { 642.0f, 0.0f, 0.0f, 480.0f }, { 640.0f, 0.0f, 0.0f, 480.0f },
      { 321.0f, 0.0f, 319.0f, 239.0f }, { 304.0f, 0.0f, 336.0f, 280.0f } },
    { { 0.0f, 482.0f, 640.0f, 0.0f }, { 0.0f, 480.0f, 640.0f, 0.0f },
      { 0.0f, 241.0f, 319.0f, 239.0f }, { 0.0f, 200.0f, 336.0f, 280.0f } },
    { { 642.0f, 482.0f, 0.0f, 0.0f }, { 640.0f, 480.0f, 0.0f, 0.0f },
      { 321.0f, 241.0f, 319.0f, 239.0f }, { 304.0f, 200.0f, 336.0f, 280.0f } }
};
/* End split screen animations by winner (lbl_1_data_130). */
const M704VIEWANIM lbl_1_rodata_52C[4] = {
    { { 0.0f, 0.0f, 319.0f, 239.0f }, { 0.0f, 0.0f, 336.0f, 280.0f },
      { 0.0f, 0.0f, 640.0f, 480.0f }, { 0.0f, 0.0f, 640.0f, 480.0f } },
    { { 321.0f, 0.0f, 319.0f, 239.0f }, { 304.0f, 0.0f, 336.0f, 280.0f },
      { 642.0f, 0.0f, 0.0f, 480.0f }, { 640.0f, 0.0f, 0.0f, 480.0f } },
    { { 0.0f, 241.0f, 319.0f, 239.0f }, { 0.0f, 200.0f, 336.0f, 280.0f },
      { 0.0f, 482.0f, 640.0f, 0.0f }, { 0.0f, 480.0f, 640.0f, 0.0f } },
    { { 321.0f, 241.0f, 319.0f, 239.0f }, { 304.0f, 200.0f, 336.0f, 280.0f },
      { 642.0f, 482.0f, 0.0f, 0.0f }, { 640.0f, 480.0f, 0.0f, 0.0f } }
};
const M704VIEWANIM lbl_1_rodata_62C[4] = {
    { { 0.0f, 0.0f, 319.0f, 239.0f }, { 0.0f, 0.0f, 336.0f, 280.0f },
      { -2.0f, 0.0f, 0.0f, 480.0f }, { 0.0f, 0.0f, 0.0f, 480.0f } },
    { { 321.0f, 0.0f, 319.0f, 239.0f }, { 304.0f, 0.0f, 336.0f, 280.0f },
      { 0.0f, 0.0f, 640.0f, 480.0f }, { 0.0f, 0.0f, 640.0f, 480.0f } },
    { { 0.0f, 241.0f, 319.0f, 239.0f }, { 0.0f, 200.0f, 336.0f, 280.0f },
      { -2.0f, 482.0f, 0.0f, 0.0f }, { 0.0f, 480.0f, 0.0f, 0.0f } },
    { { 321.0f, 241.0f, 319.0f, 239.0f }, { 304.0f, 200.0f, 336.0f, 280.0f },
      { 0.0f, 482.0f, 640.0f, 0.0f }, { 0.0f, 480.0f, 640.0f, 0.0f } }
};
const M704VIEWANIM lbl_1_rodata_72C[4] = {
    { { 0.0f, 0.0f, 319.0f, 239.0f }, { 0.0f, 0.0f, 336.0f, 280.0f },
      { 0.0f, -2.0f, 640.0f, 0.0f }, { 0.0f, 0.0f, 640.0f, 0.0f } },
    { { 321.0f, 0.0f, 319.0f, 239.0f }, { 304.0f, 0.0f, 336.0f, 280.0f },
      { 642.0f, -2.0f, 0.0f, 0.0f }, { 640.0f, 0.0f, 0.0f, 0.0f } },
    { { 0.0f, 241.0f, 319.0f, 239.0f }, { 0.0f, 200.0f, 336.0f, 280.0f },
      { 0.0f, 0.0f, 640.0f, 480.0f }, { 0.0f, 0.0f, 640.0f, 480.0f } },
    { { 321.0f, 241.0f, 319.0f, 239.0f }, { 304.0f, 200.0f, 336.0f, 280.0f },
      { 642.0f, 0.0f, 0.0f, 480.0f }, { 640.0f, 0.0f, 0.0f, 480.0f } }
};
const M704VIEWANIM lbl_1_rodata_82C[4] = {
    { { 0.0f, 0.0f, 319.0f, 239.0f }, { 0.0f, 0.0f, 336.0f, 280.0f },
      { -2.0f, -2.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f } },
    { { 321.0f, 0.0f, 319.0f, 239.0f }, { 304.0f, 0.0f, 336.0f, 280.0f },
      { 0.0f, -2.0f, 640.0f, 0.0f }, { 0.0f, 0.0f, 640.0f, 0.0f } },
    { { 0.0f, 241.0f, 319.0f, 239.0f }, { 0.0f, 200.0f, 336.0f, 280.0f },
      { -2.0f, 0.0f, 0.0f, 480.0f }, { 0.0f, 0.0f, 0.0f, 480.0f } },
    { { 321.0f, 241.0f, 319.0f, 239.0f }, { 304.0f, 200.0f, 336.0f, 280.0f },
      { 0.0f, 0.0f, 640.0f, 480.0f }, { 0.0f, 0.0f, 640.0f, 480.0f } }
};
/* Score box positions (time mode), x/y per player. */
const f32 lbl_1_rodata_92C[8] = { 44.0f, 184.0f, 494.0f, 184.0f, 44.0f, 384.0f, 494.0f, 384.0f };
/* Camera viewports (x, y, w, h) per camera. */
const f32 lbl_1_rodata_A18[16] = { 0.0f, 0.0f, 640.0f, 480.0f, 640.0f, 480.0f, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f,
    640.0f, 480.0f, 0.0f, 0.0f };
/* Camera poses (eye, target) per camera. */
const f32 lbl_1_rodata_A58[24] = { 998.0f, 323.0f, 941.0f, 1000.0f, 225.0f, 0.0f, 998.0f, 323.0f, 941.0f, 1000.0f, 225.0f,
    0.0f, 998.0f, 323.0f, 941.0f, 1000.0f, 225.0f, 0.0f, 998.0f, 323.0f, 941.0f, 1000.0f, 225.0f, 0.0f };
/* Hit reaction (fn_1_9BF0): sound and kind per hit side. */
const s32 lbl_1_rodata_B48[4] = { 0x500, 0x501, 0x500, 0x501 };
const s32 lbl_1_rodata_B58[4] = { 0, 1, 0, 1 };
/* COM tuning per difficulty (fn_1_B254 / B3E4 / C83C / CCF0). */
const f32 lbl_1_rodata_B68[4] = { 50.0f, 70.0f, 85.0f, 90.0f };
const f32 lbl_1_rodata_B78[4] = { 50.0f, 80.0f, 85.0f, 95.0f };
const f32 lbl_1_rodata_B88[4] = { 5.0f, 60.0f, 87.0f, 100.0f };
const f32 lbl_1_rodata_B98[4] = { 5.0f, 60.0f, 87.0f, 100.0f };
const f32 lbl_1_rodata_BA8[4] = { 0.6666667f, 0.5833334f, 0.5f, 0.5f };
/* Lane floor patterns (fn_1_EC14 / fn_1_F4B8). */
const s32 lbl_1_rodata_E00[4] = { 0, 0, 0, 0 };
const s32 lbl_1_rodata_E10[4] = { 2, 2, 2, 3 };
const s32 lbl_1_rodata_E20[4] = { 4, 4, 4, 1 };
const s32 lbl_1_rodata_E30[4] = { 1, 1, 1, 1 };
const s32 lbl_1_rodata_E40[4] = { 1, 7, 6, 1 };
const s32 lbl_1_rodata_E50[4] = { 0, 0, 0, 0 };
const s32 lbl_1_rodata_E60[4] = { 0, 0, 0, 0 };
const M704FLOORTBL lbl_1_rodata_E70[15] = { { lbl_1_rodata_E00, 0, -1 }, { lbl_1_rodata_E50, 0, -1 },
    { lbl_1_rodata_E10, 0, -1 }, { lbl_1_rodata_E60, 0, -1 }, { lbl_1_rodata_E20, 0, -1 }, { lbl_1_rodata_E30, 0, 2 },
    { lbl_1_rodata_E30, 0, 2 }, { lbl_1_rodata_E30, 0, 2 }, { lbl_1_rodata_E40, 0, 2 }, { lbl_1_rodata_E30, 0, 2 },
    { lbl_1_rodata_E30, 0, 2 }, { lbl_1_rodata_E30, 0, 2 }, { lbl_1_rodata_E30, 0, 2 }, { lbl_1_rodata_E30, 0, 2 },
    { lbl_1_rodata_E30, 0, 2 } };
/* Lane sun light colour (fn_1_EC14). */
const GXColor lbl_1_rodata_F24 = { 255, 255, 255, 255 };
/* Obstacle layouts: {layout, dist, kind, sub, param, ...}. */
const M704LAYOUTENT lbl_1_rodata_1068[5] = {
    { 0, -60.0f, 1, 0, 0, { 0, 0, 0 } },
    { 0, -120.0f, 2, 0, 0, { 0, 0, 0 } },
    { 0, -180.0f, 2, 0, 0, { 0, 0, 0 } },
    { 0, -240.0f, 2, 0, 0, { 0, 0, 0 } },
    { 0, -300.0f, 2, 0, 0, { 0, 0, 0 } }
};
const M704LAYOUTENT lbl_1_rodata_10F4[6] = {
    { 1, 0.0f, 2, 0, 0, { 0, 0, 0 } },
    { 1, -60.0f, 2, 0, 0, { 0, 0, 0 } },
    { 1, -120.0f, 3, 0, 0, { 0, 0, 0 } },
    { 1, -180.0f, 2, 0, 0, { 0, 0, 0 } },
    { 1, -240.0f, 2, 0, 0, { 0, 0, 0 } },
    { 1, -300.0f, 3, 0, 0, { 0, 0, 0 } }
};
const M704LAYOUTENT lbl_1_rodata_119C[6] = {
    { 2, 0.0f, 2, 0, 0, { 0, 0, 0 } },
    { 2, -60.0f, 3, 0, 0, { 0, 0, 0 } },
    { 2, -120.0f, 2, 0, 0, { 0, 0, 0 } },
    { 2, -180.0f, 3, 0, 0, { 0, 0, 0 } },
    { 2, -240.0f, 2, 0, 0, { 0, 0, 0 } },
    { 2, -300.0f, 2, 0, 0, { 0, 0, 0 } }
};
const M704LAYOUTENT lbl_1_rodata_1244[6] = {
    { 3, 0.0f, 2, 0, 0, { 0, 0, 0 } },
    { 3, -60.0f, 2, 0, 0, { 0, 0, 0 } },
    { 3, -120.0f, 3, 0, 0, { 0, 0, 0 } },
    { 3, -180.0f, 3, 0, 1, { 0, 0, 0 } },
    { 3, -240.0f, 2, 0, 0, { 0, 0, 0 } },
    { 3, -300.0f, 3, 0, 0, { 0, 0, 0 } }
};
const M704LAYOUTENT lbl_1_rodata_12EC[6] = {
    { 4, 0.0f, 3, 0, 1, { 0, 0, 0 } },
    { 4, -60.0f, 2, 0, 0, { 0, 0, 0 } },
    { 4, -120.0f, 3, 0, 0, { 0, 0, 0 } },
    { 4, -180.0f, 3, 0, 1, { 0, 0, 0 } },
    { 4, -240.0f, 2, 0, 0, { 0, 0, 0 } },
    { 4, -300.0f, 2, 0, 0, { 0, 0, 0 } }
};
const M704LAYOUTENT lbl_1_rodata_1394[3] = {
    { 5, 0.0f, 6, 0, 0, { 0, 0, 0 } },
    { 5, -180.0f, 4, 0, 0, { 0, 0, 0 } },
    { 5, -270.0f, 3, 0, 1, { 0, 0, 0 } }
};
const M704LAYOUTENT lbl_1_rodata_13E8[3] = {
    { 6, 0.0f, 2, 0, 0, { 0, 0, 0 } },
    { 6, -90.0f, 4, 0, 0, { 0, 0, 0 } },
    { 6, -180.0f, 6, 0, 0, { 0, 0, 0 } }
};
const M704LAYOUTENT lbl_1_rodata_143C[3] = {
    { 7, 0.0f, 3, 0, 1, { 0, 0, 0 } },
    { 7, -90.0f, 6, 0, 0, { 0, 0, 0 } },
    { 7, -270.0f, 4, 0, 0, { 0, 0, 0 } }
};
/* Obstacle C / D sounds. */
const s32 lbl_1_rodata_1490[4] = { 0x502, 0x503, 0x502, 0x503 };
const s32 lbl_1_rodata_14A0[4] = { 0x504, 0x505, 0x504, 0x505 };
const s32 lbl_1_rodata_14B0[4] = { 0, 1, 0, 1 };
/* Item hook path keys (fn_1_1999C / fn_1_19A94). */
const M704PATHKEY lbl_1_rodata_1628[5] = {
    { 60, { 1200.0f, 300.0f, 1000.0f }, { 1700.0f, 200.0f, -150.0f }, 259, { 0.0f, 180.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 1, 0 },
    { 60, { 1700.0f, 200.0f, -150.0f }, { 1700.0f, -1000.0f, -150.0f }, 769, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, -1, 1 },
    { 60, { 1700.0f, -1000.0f, -150.0f }, { 1400.0f, 300.0f, -150.0f }, 771, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, -1, 1 },
    { 60, { 1400.0f, 300.0f, -150.0f }, { 1020.0f, 300.0f, -150.0f }, 514, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, -1, 2 },
    { 60, { 1020.0f, 300.0f, -150.0f }, { 3020.0f, 500.0f, -150.0f }, 1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, -1, 2 }
};

/* ---------------------------------------------------------------------------------------------------------
 * Code
 * --------------------------------------------------------------------------------------------------------- */
void ObjectSetup(void)
{
    M704GAME *game;

    OSReport(lbl_1_data_28);
    memset(&lbl_1_bss_0, 0, sizeof(M704WORK));
    lbl_1_bss_0.man = MgActorObjectSetup();
    fn_1_198();
    lbl_1_bss_0.lastTimer = NULL;
    game = lbl_1_bss_0.game;
    if (game->timeMode == 0) {
        lbl_1_bss_0.lastTimer = MgTimerCreate(0);
        MgTimerParamSet(lbl_1_bss_0.lastTimer, 1800, 0, 0);
        MgTimerPosSet(lbl_1_bss_0.lastTimer, 288.0f, 419.0f);
    }
    MgSeqCreate(&lbl_1_data_0);
    MgSeqModeHookAdd(4, fn_1_3E0);
}

/* Create the game manager (it creates everything else). */
void fn_1_198(void)
{
    M704GAME *game = __nw__FUl(sizeof(M704GAME));

    if (game) {
        game = fn_1_6A4(game);
    }
}

/* Close (from fn_1_3B8): delete course, scenery, drums, lanes, players and the game, then the camera work;
 * kill the race timers (record + last count) or the four time mode timers. */
void fn_1_1DC(void)
{
    M704GAME *game;
    u8 c;
    u8 a;
    u8 b;
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    game = lbl_1_bss_0.game;
    a = game->timeMode;
    b = a;
    c = b;
    fn_1_12B94(lbl_1_bss_0.course, 1);
    for (i = 0; i < 4; i++) {
        fn_1_10398(lbl_1_bss_0.scenery[i], 1);
    }
    for (j = 0; j < 4; j++) {
        fn_1_1114C(lbl_1_bss_0.drums[j], 1);
    }
    for (k = 0; k < 4; k++) {
        fn_1_EB44(lbl_1_bss_0.lanes[k], 1);
    }
    for (l = 0; l < 4; l++) {
        fn_1_74A4(lbl_1_bss_0.players[l], 1);
    }
    fn_1_788(lbl_1_bss_0.game, 1);
    fn_1_4D50();
    if (c == 0) {
        MgTimerKill(lbl_1_bss_0.timer);
        if (lbl_1_bss_0.lastTimer) {
            MgTimerKill(lbl_1_bss_0.lastTimer);
        }
    } else {
        s32 n;

        for (n = 0; n < 4; n++) {
            MgTimerKill(lbl_1_bss_0.playerTimer[n]);
        }
    }
}

void fn_1_37C(s16 mode, s16 frame)
{
    MgSeqModeNext();
}

void fn_1_39C(s16 mode, s16 frame) { }
void fn_1_3A0(s16 mode, s16 frame) { }
void fn_1_3A4(s16 mode, s16 frame) { }
void fn_1_3A8(s16 mode, s16 frame) { }
void fn_1_3AC(s16 mode, s16 frame) { }
void fn_1_3B0(s16 mode, s16 frame) { }
void fn_1_3B4(s16 mode, s16 frame) { }

/* Close mode: delete every object, then close the messages and stop all sound. */
void fn_1_3B8(s16 mode, s16 frame)
{
    fn_1_1DC();
    GMesClose();
    HuAudAllStop();
}

/* Mode 4 hook: on frame 0 start the race timer, or in time mode every player timer and score box. */
void fn_1_3E0(s16 mode, s16 frame)
{
    s32 i;
    s32 frameNo;
    M704GAME *game;

    frameNo = MgSeqFrameNoGet();
    if (frameNo == 0) {
        game = lbl_1_bss_0.game;
        if (!game->timeMode) {
            MgTimerModeOnSet(lbl_1_bss_0.timer, 0);
        } else {
            for (i = 0; i < 4; i++) {
                MgTimerModeOnSet(lbl_1_bss_0.playerTimer[i], 2);
                MgScoreBoxDispSet(lbl_1_bss_0.scoreBox[i], 1);
            }
        }
    }
}

/* Number of players up to and including `no` whose GwPlayerConf.grp is set. */
s32 fn_1_4A0(s32 no)
{
    s32 cnt = 0;
    s32 i;

    for (i = 0; i <= no; i++) {
        if (GwPlayerConf[i].grp != 0) {
            cnt++;
        }
    }
    return cnt;
}

/* M704BASE constructor: add the object (update through fn_1_65C) and clear its model ids. */
M704BASE *fn_1_4F8(M704BASE *self, s16 prio, u16 mdlcnt, u16 mtncnt)
{
    s32 i;

    self->vtbl = lbl_1_data_190;
    self->prio = prio;
    self->mdlcnt = mdlcnt;
    self->mtncnt = mtncnt;
    self->obj = omAddObjEx(lbl_1_bss_0.man, prio, mdlcnt, mtncnt, -1, fn_1_65C);
    self->obj->work[0] = (u32)self;
    for (i = 0; i < mdlcnt; i++) {
        self->obj->mdlId[i] = -1;
    }
    return self;
}

/* M704BASE destructor: kill the models and the object. */
M704BASE *fn_1_5B0(M704BASE *self, s16 del)
{
    s32 i;

    if (self) {
        self->vtbl = lbl_1_data_190;
        for (i = 0; i < self->mdlcnt; i++) {
            Hu3DModelKill(self->obj->mdlId[i]);
        }
        if (self->obj) {
            omDelObjEx(lbl_1_bss_0.man, self->obj);
        }
        if (del > 0) {
            fn_1_47CC(self);
        }
    }
    return self;
}

/* Object callback shared by all classes: call the virtual update. */
#pragma cplusplus on
/* C++ view of M704BASE: the original class dispatches update() virtually. */
class M704BaseV {
public:
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 vtable */
    virtual void update() = 0;
};

extern "C" void fn_1_65C(OMOBJ *obj)
{
    M704BaseV *self = (M704BaseV *)obj->work[0];

    self->update();
}
#pragma cplusplus reset

/* Game manager constructor. */
M704GAME *fn_1_6A4(M704GAME *game)
{
    fn_1_4F8(&game->base, 0x6B, 0x20, 1);
    game->base.vtbl = lbl_1_data_184;
    memset(&game->anim, 0, 0x354);
    lbl_1_bss_0.game = game;
    fn_1_990(game);
    return game;
}

/* Game manager destructor: kill the linked lane / obstacle models and the sprite anims. */
M704GAME *fn_1_788(M704GAME *game, s16 del)
{
    s32 i;
    s32 j;
    s32 k;
    s32 a;
    s32 b;
    s32 c;
    s32 n;

    if (game) {
        game->base.vtbl = lbl_1_data_184;
        for (i = 0; i < 2; i++) {
            for (j = 0; j < 16; j++) {
                Hu3DModelKill(game->floorMdl[i][j]);
            }
        }
        for (k = 0; k < 16; k++) {
            Hu3DModelKill(game->wallMdl[k]);
        }
        for (a = 0; a < 16; a++) {
            Hu3DModelKill(game->obstMdlA[a]);
            Hu3DModelKill(game->obstShdA[a]);
        }
        for (b = 0; b < 8; b++) {
            Hu3DModelKill(game->obstMdlB[b]);
            Hu3DModelKill(game->obstShdB[b]);
        }
        for (c = 0; c < 24; c++) {
            Hu3DModelKill(game->obstMdlC[c]);
            Hu3DModelKill(game->obstShdC[c]);
        }
        for (n = 0; n < 2; n++) {
            if (game->anim[n]) {
                HuSprAnimKill(game->anim[n]);
                game->anim[n] = NULL;
            }
        }
        fn_1_5B0(&game->base, 0);
        if (del > 0) {
            fn_1_47CC(game);
        }
    }
    return game;
}

static inline void M704PlayerDifSet(M704PLAYER *player, s16 dif)
{
    player->dif = dif;
}

#pragma cplusplus on
/* C++ views of the classes fn_1_990 creates, for their new-expressions. The constructors are the C functions
 * __ct__* below, operator new is __nw__FUl. The lane constructor is declared with the s16 number the call
 * site passes; its C definition reads it as s32. */
struct M704Player {
    M704PLAYER base;
    M704Player(s32 no, s32 rank);
};

struct M704Lane {
    M704LANE base;
    M704Lane(s16 no, s16 *mdl);
};

struct M704Drum {
    M704DRUM base;
    M704Drum(s16 no, s16 *mdl);
};

struct M704Scenery {
    M704SCENERY base;
    M704Scenery(s16 no, s16 *mdl);
};

struct M704Course {
    M704COURSE base;
    M704Course();
};

extern "C" {
/* Game setup: race / time mode timers, cameras, light, shadow, game models, linked lane and obstacle models,
 * collision map, then the players, lanes, drums, scenery and the course. */
void fn_1_990(M704GAME *game)
{
    s16 light;
    Vec shadowPos;
    Vec shadowUp;
    Vec shadowTarget;
    s16 mdl;
    s32 i;
    s32 p;
    MGTIMER *timer;
    s32 fi;
    s32 fj;
    s32 k;
    s32 a;
    s32 b;
    s32 c;
    s32 l;
    s32 d;
    s32 s;
    HUSPR_GROUPID box;

    game->bgm = -1;
    game->winner = -1;
    game->timeMode = _CheckFlag(0x30002) != 0;
    if (game->timeMode == 0) {
        lbl_1_bss_0.timer = MgTimerCreate(1);
        game->record = GWMgRecordGet(0);
        MgTimerParamSet(lbl_1_bss_0.timer, 0, 18000, game->record);
        MgTimerPosSet(lbl_1_bss_0.timer, 292.0f, 74.0f);
        MgTimerRecordDispOn(lbl_1_bss_0.timer);
    } else {
        for (i = 0; i < 4; i++) {
            timer = MgTimerCreate(2);
            MgTimerPosSet(timer, 6.0f + (20.0f + lbl_1_rodata_92C[i * 2]), 8.0f + (36.0f + lbl_1_rodata_92C[i * 2 + 1]));
            MgTimerParamSet(timer, 0, 5400, 0);
            MgScoreBoxDispSet(timer->boxId, 0);
            timer->boxDispF = FALSE;
            lbl_1_bss_0.playerTimer[i] = timer;
            box = MgScoreBoxCreate(88, 48);
            MgScoreBoxPosSet(box, (s16)lbl_1_rodata_92C[i * 2] + 20, (s16)lbl_1_rodata_92C[i * 2 + 1] + 36);
            MgScoreBoxCharColorSet(box, i);
            MgScoreBoxDispSet(box, 0);
            lbl_1_bss_0.scoreBox[i] = box;
        }
    }
    fn_1_4858();
    Hu3DLighInit();
    light = Hu3DGLightCreate(0.0f, 1000.0f, 1000.0f, 0.0f, -1.0f, -1.0f, 64, 64, 64);
    Hu3DGLightInfinitytSet(light);
    shadowPos.x = 1020.0f;
    shadowPos.y = 15000.0f;
    shadowPos.z = -0.1f;
    shadowUp.x = 0.0f;
    shadowUp.y = 1.0f;
    shadowUp.z = 0.0f;
    shadowTarget.x = 1020.0f;
    shadowTarget.y = 0.0f;
    shadowTarget.z = 0.0f;
    Hu3DShadowMultiCreate(8.5f, 10000.0f, 30000.0f, 15);
    Hu3DShadowMultiTPLvlSet(0.5f, 15);
    Hu3DShadowMultiPosSet(&shadowPos, &shadowUp, &shadowTarget, 15);
    Hu3DShadowMultiColSet(0, 0, 0, 15);
    Hu3DShadowSizeSet(96);
    fn_1_1BB8(game);
    fn_1_1DCC(game);
    fn_1_1EC0(game);
    {
        s16 floorSrc[2] = { 0, 0 };

        floorSrc[0] = game->base.obj->mdlId[12];
        floorSrc[1] = game->base.obj->mdlId[13];
        for (fi = 0; fi < 2; fi++) {
            for (fj = 0; fj < 16; fj++) {
                game->floorMdl[fi][fj] = Hu3DModelLink(floorSrc[fi]);
                Hu3DModelAttrSet(game->floorMdl[fi][fj], 1);
                Hu3DModelAttrSet(game->floorMdl[fi][fj], 0x40000002);
            }
        }
    }
    for (k = 0; k < 16; k++) {
        game->wallMdl[k] = Hu3DModelLink(game->base.obj->mdlId[22]);
        Hu3DModelAttrSet(game->wallMdl[k], 1);
        Hu3DModelAttrSet(game->wallMdl[k], 0x40000002);
    }
    for (a = 0; a < 16; a++) {
        mdl = Hu3DModelLink(game->base.obj->mdlId[14]);
        Hu3DModelAttrSet(mdl, 1);
        Hu3DModelAttrSet(mdl, 0x40000002);
        game->obstMdlA[a] = mdl;
        mdl = Hu3DModelLink(game->base.obj->mdlId[17]);
        Hu3DModelAttrSet(mdl, 1);
        Hu3DModelAttrSet(mdl, 0x40000002);
        Hu3DModelTPLvlSet(mdl, 0.0f);
        game->obstShdA[a] = mdl;
    }
    for (b = 0; b < 8; b++) {
        mdl = Hu3DModelLink(game->base.obj->mdlId[15]);
        Hu3DModelAttrSet(mdl, 1);
        Hu3DModelAttrSet(mdl, 0x40000002);
        game->obstMdlB[b] = mdl;
        mdl = Hu3DModelLink(game->base.obj->mdlId[18]);
        Hu3DModelAttrSet(mdl, 1);
        Hu3DModelAttrSet(mdl, 0x40000002);
        Hu3DModelTPLvlSet(mdl, 0.0f);
        game->obstShdB[b] = mdl;
    }
    for (c = 0; c < 24; c++) {
        mdl = Hu3DModelLink(game->base.obj->mdlId[16]);
        Hu3DModelAttrSet(mdl, 1);
        Hu3DModelAttrSet(mdl, 0x40000002);
        game->obstMdlC[c] = mdl;
        mdl = Hu3DModelLink(game->base.obj->mdlId[19]);
        Hu3DModelAttrSet(mdl, 1);
        Hu3DModelAttrSet(mdl, 0x40000002);
        Hu3DModelTPLvlSet(mdl, 0.0f);
        game->obstShdC[c] = mdl;
    }
    fn_1_1F44(game);
    {
        s32 m;

        for (m = 0; m < 96; m++) {
            MgActorColMapMaskSet(m, 0);
        }
    }
    for (p = 0; p < 4; p++) {
        s32 rank;

        rank = fn_1_4A0(p);
        lbl_1_bss_0.players[p] = (M704PLAYER *)new M704Player(p, rank);
        if (GwPlayerConf[p].iscom) {
            fn_1_7D60(lbl_1_bss_0.players[p]);
            M704PlayerDifSet(lbl_1_bss_0.players[p], GwPlayerConf[p].dif);
        }
    }
    {
        s16 laneSrc[9] = { 0, 0, 0, 0, 0, 0, 0, 0, 0 };

        laneSrc[0] = game->base.obj->mdlId[0];
        laneSrc[1] = game->base.obj->mdlId[1];
        laneSrc[2] = game->base.obj->mdlId[2];
        laneSrc[3] = game->base.obj->mdlId[3];
        laneSrc[4] = game->base.obj->mdlId[6];
        laneSrc[5] = game->base.obj->mdlId[9];
        laneSrc[6] = game->base.obj->mdlId[5];
        laneSrc[7] = game->base.obj->mdlId[10];
        laneSrc[8] = game->base.obj->mdlId[11];
        for (l = 0; l < 4; l++) {
            lbl_1_bss_0.lanes[l] = (M704LANE *)new M704Lane(l, laneSrc);
        }
    }
    {
        s16 drumSrc[1] = { 0 };

        drumSrc[0] = game->base.obj->mdlId[4];
        for (d = 0; d < 4; d++) {
            lbl_1_bss_0.drums[d] = (M704DRUM *)new M704Drum(d, drumSrc);
        }
    }
    {
        s16 scenerySrc[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };

        scenerySrc[0] = game->base.obj->mdlId[23];
        scenerySrc[1] = game->base.obj->mdlId[25];
        scenerySrc[2] = game->base.obj->mdlId[26];
        scenerySrc[3] = game->base.obj->mdlId[27];
        scenerySrc[4] = game->base.obj->mdlId[28];
        scenerySrc[5] = game->base.obj->mdlId[29];
        scenerySrc[6] = game->base.obj->mdlId[24];
        scenerySrc[7] = game->base.obj->mdlId[30];
        for (s = 0; s < 4; s++) {
            lbl_1_bss_0.scenery[s] = (M704SCENERY *)new M704Scenery(s, scenerySrc);
        }
    }
    lbl_1_bss_0.course = (M704COURSE *)new M704Course;
    fn_1_4E78(0x530024);
    game->active = TRUE;
}
}
#pragma cplusplus reset

/* Game update (vtable slot 2): one step of the MgSeq mode. 2: intro (wait for the split screen intro);
 * 3: BGM; 5: race check; 6: results; 7: winner view (race mode) and the new record message; 8: time mode
 * skips the winner pose mode. */
void fn_1_1540(M704GAME *game)
{
    const M704VIEWANIM *anim;
    s32 i;
    s32 j;
    s32 k;
    s32 l;
    s32 frame;
    M704PLAYER *player;
    u8 recordShow;
    HU3D_MODELID src;
    u32 bit;
    s32 t;
    s32 charNo;
    f32 x, y, w, h;
    s16 win[4];
    HuVecF pos;

    switch (MgSeqModeGet()) {
        case 2:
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
        case 3:
            if (game->bgm == -1 && MgSeqFrameNoGet() == 3) {
                game->bgm = HuAudBGMPlay(0x37);
            }
            break;
        case 5:
            if (game->timeMode == 0) {
                fn_1_23D8(game);
            } else {
                fn_1_2594(game);
            }
            break;
        case 6:
            if (game->bgm != -1 && (GMesStatGet(MgSeqTimerGMesIDGet()) & 0x10)) {
                HuAudSStreamFadeOut(game->bgm, 1000);
                game->bgm = -1;
            }
            switch (game->phase) {
                case 0:
                    for (i = 0; i < 4; i++) {
                        if (game->winner == i) {
                            player = lbl_1_bss_0.players[i];
                            charNo = player->charNo;
                            win[i] = charNo;
                            if (!_CheckFlag(0x10010)) {
                                GwPlayer[i].mgCoinBonus = 10;
                            }
                        } else {
                            win[i] = -1;
                        }
                    }
                    if (lbl_1_bss_0.lastTimer && game->lastCount && lbl_1_bss_0.lastTimer->stopF == 0) {
                        lbl_1_bss_0.lastTimer->stopF = 1;
                        lbl_1_bss_0.lastTimer->mode = MGTIMER_MODE_ON;
                    }
                    MgTimerModeOffSet(lbl_1_bss_0.timer);
                    MgSeqWinSet(win[0], win[1], win[2], win[3]);
                    game->phase++;
                    break;
                case 0xFF:
                    for (j = 0; j < 4; j++) {
                        t = MgTimerValueGet(lbl_1_bss_0.playerTimer[j]);
                        GwPlayer[j].mgScore = t;
                    }
                    game->phase++;
                    break;
            }
            break;
        case 7:
            recordShow = 0;
            frame = MgSeqFrameNoGet();
            if (game->timeMode) {
                MgSeqModeNext();
                break;
            }
            switch (game->phase) {
                case 1:
                    if (game->winner != -1) {
                        game->phase++;
                    } else {
                        game->phase = 0xFF;
                    }
                    break;
                case 2:
                    if (GMesStatGet(MgSeqTimerGMesIDGet()) == 0) {
                        WipeCreate(2, 0, 60);
                        game->count = 0;
                        game->phase++;
                    }
                    break;
                case 3:
                    if (WipeCheckEnd() == 0) {
                        game->winView = 1;
                        fn_1_4F88(0, game->winner);
                        {
                            char *names[2] = { lbl_1_data_140, lbl_1_data_14E };

                            src = Hu3DModelCreate(HuDataSelHeapReadNum(0x53000F, 0x10000000, 2));
                            for (k = 0; k < 2; k++) {
                                if (k == 0) {
                                    game->winMdl[k]
                                        = Hu3DModelCreate(HuDataSelHeapReadNum(0x53000E, 0x10000000, 2));
                                } else {
                                    game->winMdl[k] = Hu3DModelLink(game->winMdl[0]);
                                }
                                Hu3DModelObjPosGet(src, names[k], &pos);
                                Hu3DModelPosSetV(game->winMdl[k], &pos);
                            }
                        }
                        Hu3DModelKill(src);
                        for (l = 0; l < 4; l++) {
                            bit = 1 << l;
                            anim = &lbl_1_data_130[game->winner][l];

                            x = anim->vpEnd[0];
                            y = anim->vpEnd[1];
                            w = anim->vpEnd[2];
                            h = anim->vpEnd[3];
                            fn_1_276C(game, &x, &y, &w, &h);
                            Hu3DCameraViewportSet(bit, x, y, w, h, 0.0f, 1.0f);
                            x = anim->scEnd[0];
                            y = anim->scEnd[1];
                            w = anim->scEnd[2];
                            h = anim->scEnd[3];
                            fn_1_276C(game, &x, &y, &w, &h);
                            Hu3DCameraScissorSet(bit, x, y, w, h);
                        }
                        game->count = 0;
                        game->phase++;
                    }
                    break;
                case 4:
                    if (++game->count > 1) {
                        WipeCreate(1, 5, 60);
                        game->phase++;
                    }
                    break;
                case 5:
                    if (WipeCheckEnd() == 0) {
                        game->phase++;
                    }
                    break;
                case 0xFF:
                    if (frame >= 60) {
                        MgSeqModeNext();
                    }
                    break;
            }
            if (frame == 90) {
                if (game->newRecord == 1) {
                    recordShow = 1;
                }
            } else if (frame == 120) {
                if (game->newRecord == 0) {
                    MgSeqModeNext();
                }
            }
            if (recordShow == 1 && game->newRecord == 1) {
                MgTimerRecordSet(lbl_1_bss_0.timer, -1);
            }
            break;
        case 8:
            if (game->timeMode) {
                MgSeqModeNext();
            }
            break;
        case 9:
            break;
    }
    MgActorExec();
    fn_1_216C(game);
    frand();
}

/* Load the 32 game models of lbl_1_rodata_18 into base.obj->mdlId. */
void fn_1_1BB8(M704GAME *game)
{
    s32 i;
    s32 j;

    for (i = 0; i < 32; i++) {
        game->base.obj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_rodata_18[i].dataNum, 0x10000000, 2));
        if (lbl_1_rodata_18[i].layer != -1) {
            Hu3DModelLayerSet(game->base.obj->mdlId[i], lbl_1_rodata_18[i].layer);
        }
        if (lbl_1_rodata_18[i].shadowMap) {
            if (lbl_1_rodata_18[i].objNames == 0) {
                Hu3DModelShadowMapSet(game->base.obj->mdlId[i]);
            } else {
                for (j = 0; lbl_1_rodata_18[i].objNames[j] != 0; j++) {
                    Hu3DModelShadowMapObjSet(game->base.obj->mdlId[i], lbl_1_rodata_18[i].objNames[j]);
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
    }
}

/* Load the game motions of lbl_1_rodata_418 onto their models (flag: start playing it). */
void fn_1_1DCC(M704GAME *game)
{
    s32 i;

    for (i = 0; i < 1; i++) {
        game->base.obj->mtnId[i] = Hu3DJointMotion(
            game->base.obj->mdlId[lbl_1_rodata_418[i].mdl], HuDataSelHeapReadNum(lbl_1_rodata_418[i].dataNum, 0x10000000, 2));
        if (lbl_1_rodata_418[i].flag) {
            Hu3DMotionSet(game->base.obj->mdlId[lbl_1_rodata_418[i].mdl], game->base.obj->mtnId[i]);
        }
    }
}

/* Load and lock the two sprite anims of lbl_1_rodata_420. */
void fn_1_1EC0(M704GAME *game)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        game->anim[i] = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_rodata_420[i], 0x10000000, 2));
        HuSprAnimLock(game->anim[i]);
    }
}

/* Collision map: the floor and wall pieces and the obstacles' transparent companions (96 models). */
void fn_1_1F44(M704GAME *game)
{
    s32 k = 0;
    s32 i;
    s32 j;
    s32 a;
    s32 b;
    s32 c;
    s32 d;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 16; j++) {
            game->colMdl[k] = game->floorMdl[i][j];
            k++;
        }
    }
    for (a = 0; a < 16; a++) {
        game->colMdl[k] = game->wallMdl[a];
        k++;
    }
    for (b = 0; b < 16; b++) {
        game->colMdl[k] = game->obstShdA[b];
        k++;
    }
    for (c = 0; c < 8; c++) {
        game->colMdl[k] = game->obstShdB[c];
        k++;
    }
    for (d = 0; d < 24; d++) {
        game->colMdl[k] = game->obstShdC[d];
        k++;
    }
    MgActorColMapInit(game->colMdl, k, 0x24);
}

/* Model kind getters for the obstacles: kind 0..2 picks the model row, idx the copy. */
#pragma dont_inline on /* fn_1_137F8 calls both out of line */
s16 fn_1_2094(M704GAME *game, s32 kind, s32 idx)
{
    s16 mdl = 0;

    switch (kind) {
        case 0:
            mdl = game->obstMdlA[idx];
            break;
        case 1:
            mdl = game->obstMdlB[idx];
            break;
        case 2:
            mdl = game->obstMdlC[idx];
            break;
    }
    return mdl;
}

s16 fn_1_2100(M704GAME *game, s32 kind, s32 idx)
{
    s16 mdl = 0;

    switch (kind) {
        case 0:
            mdl = game->obstShdA[idx];
            break;
        case 1:
            mdl = game->obstShdB[idx];
            break;
        case 2:
            mdl = game->obstShdC[idx];
            break;
    }
    return mdl;
}
#pragma dont_inline reset

/* Split screen intro while the game is active in MgSeq mode 2: wait 120 frames, open the four views over 60
 * frames (lbl_1_rodata_42C), then set introDone 60 frames later. */
void fn_1_216C(M704GAME *game)
{
    s32 frame;
    s32 i;
    u32 bit;
    const M704VIEWANIM *anim;
    f32 x, y, w, h;

    if (!game->active) {
        return;
    }
    switch (MgSeqModeGet()) {
        case 2:
            frame = MgSeqFrameNoGet();
            switch (game->count) {
                case 0:
                    game->count = 2;
                    break;
                case 2:
                    if (frame >= 120) {
                        game->count++;
                    }
                    break;
                case 3:
                    frame -= 120;
                    for (i = 0; i < 4; i++) {
                        bit = 1 << i;
                        anim = &lbl_1_rodata_42C[i];
                        x = fn_1_2940(anim->vpStart[0], anim->vpEnd[0], frame, 60);
                        y = fn_1_2940(anim->vpStart[1], anim->vpEnd[1], frame, 60);
                        w = fn_1_2940(anim->vpStart[2], anim->vpEnd[2], frame, 60);
                        h = fn_1_2940(anim->vpStart[3], anim->vpEnd[3], frame, 60);
                        fn_1_276C(game, &x, &y, &w, &h);
                        Hu3DCameraViewportSet(bit, x, y, w, h, 0.0f, 1.0f);
                        x = fn_1_2940(anim->scStart[0], anim->scEnd[0], frame, 60);
                        y = fn_1_2940(anim->scStart[1], anim->scEnd[1], frame, 60);
                        w = fn_1_2940(anim->scStart[2], anim->scEnd[2], frame, 60);
                        h = fn_1_2940(anim->scStart[3], anim->scEnd[3], frame, 60);
                        fn_1_276C(game, &x, &y, &w, &h);
                        Hu3DCameraScissorSet(bit, x, y, w, h);
                    }
                    if (frame >= 60) {
                        game->count++;
                    }
                    break;
                case 4:
                    if (frame >= 180) {
                        game->introDone = 1;
                        game->count++;
                    }
                    break;
            }
            break;
    }
}

/* Race mode main check: the winner is a lane that reached the goal (a random one if several did the same
 * frame); a better time by a human winner becomes the record. The 30 s last count starts at frame 16200 and
 * ends the race without a winner when it runs out. */
void fn_1_23D8(M704GAME *game)
{
    s32 count = 0;
    s32 list[4];
    s32 i;
    s32 t;

    for (i = 0; i < 4; i++) {
        if (M704LaneGoalGet(lbl_1_bss_0.lanes[i])) {
            list[count++] = i;
        }
    }
    if (MgSeqFrameNoGet() == 16200 && lbl_1_bss_0.lastTimer) {
        MgTimerModeOnSet(lbl_1_bss_0.lastTimer, 1);
        game->lastCount = 1;
    }
    if (lbl_1_bss_0.lastTimer && MgTimerDoneCheck(lbl_1_bss_0.lastTimer)) {
        game->phase = 0;
        game->active = 0;
        MgSeqModeNext();
    }
    if (count >= 1) {
        game->winner = list[frand() % count];
        MgTimerModeOffSet(lbl_1_bss_0.timer);
        if (!_CheckFlag(0x10010) && GwPlayerConf[game->winner].iscom == 0) {
            t = MgTimerValueGet(lbl_1_bss_0.timer);
            if (t < game->record) {
                game->record = t;
                game->newRecord = 1;
                MgSeqRecordSet(t);
                GWMgRecordSet(0, t);
            }
        }
        game->phase = 0;
        game->active = 0;
        MgSeqModeNext();
    }
}

/* Stop player i's timer the first time it is told to (a macro: the original reloads the timer pointer for
 * every access). */
#define M704_PLAYER_TIMER_STOP(i)                            if (lbl_1_bss_0.playerTimer[i]->stopF == 0) {                 lbl_1_bss_0.playerTimer[i]->stopF = 1;                    lbl_1_bss_0.playerTimer[i]->mode = MGTIMER_MODE_ON;     }

/* Time mode main check: stop each player's timer when that player reaches the goal; end when all four are
 * done or any timer ran out (phase 0xFF tells fn_1_1540 to score by time). */
void fn_1_2594(M704GAME *game)
{
    s32 count = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (game->done[i]) {
            count++;
        } else if (M704LaneGoalGet(lbl_1_bss_0.lanes[i])) {
            M704_PLAYER_TIMER_STOP(i);
            game->done[i] = 1;
            count++;
        }
    }
    for (i = 0; i < 4; i++) {
        if (MgTimerDoneCheck(lbl_1_bss_0.playerTimer[i])) {
            count = 4;
            break;
        }
    }
    if (count >= 4) {
        for (i = 0; i < 4; i++) {
            if (!game->done[i]) {
                M704_PLAYER_TIMER_STOP(i);
                game->done[i] = 1;
            }
        }
        game->phase = 0xFF;
        game->active = 0;
        MgSeqModeNext();
    }
}

/* Clamp a viewport / scissor rectangle to the 640x480 screen. */
void fn_1_276C(M704GAME *game, f32 *x, f32 *y, f32 *w, f32 *h)
{
    if (*x < 0.0f) {
        *w += *x;
        *x = 0.0f;
    } else if (*x > 640.0f) {
        *x = *w = 0.0f;
    }
    if (*y < 0.0f) {
        *h += *y;
        *y = 0.0f;
    } else if (*y > 480.0f) {
        *y = *h = 0.0f;
    }
    *w = (*w < 0.0f) ? 0.0f : ((*w > 640.0f) ? 640.0f : *w);
    *h = (*h < 0.0f) ? 0.0f : ((*h > 480.0f) ? 480.0f : *h);
}

/* MATCH HACK */
f32 fn_1_2940(f32 a, f32 b, s32 cur, s32 max)
{
    (void)cur;
    (void)max;
    (void)a;
    (void)b;
    return a + (b - a) * cur / max;
}

/* MATCH HACK */
f32 fn_1_29A4(f32 a, f32 b, s32 cur, s32 max)
{
    (void)cur;
    (void)max;
    return a + (b - a) * ((cur + 1) * cur >> 1) / ((max + 1) * max >> 1);
}

/* MATCH HACK */
f32 fn_1_2A20(f32 a, f32 b, s32 cur, s32 max)
{
    (void)cur;
    (void)max;
    return a + (b - a) * (cur * (max * 2 - cur + 1) >> 1) / ((max + 1) * max >> 1);
}

/* Quadratic bezier through p0, p1, p2 at t. */
f32 fn_1_2AA4(f32 p0, f32 p1, f32 p2, f32 t)
{
    return p2 * (t * t) + (p0 * ((1.0f - t) * (1.0f - t)) + p1 * (2.0f * (1.0f - t) * t));
}

/* Integrate one step of a falling velocity: returns the new position. */
f32 fn_1_2B08(f32 pos, f32 *vel)
{
    f32 avg = *vel;

    *vel = *vel - lbl_1_bss_70[0];
    avg = 0.5f * (avg + *vel);
    return pos + avg;
}

#pragma auto_inline off /* fn_1_F4B8 / fn_1_19A94 call the vector helpers out of line */
#pragma cplusplus on
/* Linear interpolation of a vector (fn_1_2940 per member). */
extern "C" M704Vec fn_1_2B5C(Vec a, Vec b, s32 cur, s32 max)
{
    M704Vec v;

    v.x = fn_1_2940(a.x, b.x, cur, max);
    v.y = fn_1_2940(a.y, b.y, cur, max);
    v.z = fn_1_2940(a.z, b.z, cur, max);
    return v;
}

/* Ease-in interpolation of two vectors. */
extern "C" M704Vec fn_1_2D78(Vec a, Vec b, s32 cur, s32 max)
{
    M704Vec v;

    v.x = fn_1_29A4(a.x, b.x, cur, max);
    v.y = fn_1_29A4(a.y, b.y, cur, max);
    v.z = fn_1_29A4(a.z, b.z, cur, max);
    return v;
}

/* Ease-out interpolation of two vectors. */
extern "C" M704Vec fn_1_2FDC(Vec a, Vec b, s32 cur, s32 max)
{
    M704Vec v;

    v.x = fn_1_2A20(a.x, b.x, cur, max);
    v.y = fn_1_2A20(a.y, b.y, cur, max);
    v.z = fn_1_2A20(a.z, b.z, cur, max);
    return v;
}
#pragma cplusplus reset
#pragma auto_inline reset

/* Quadratic bezier of three vectors. */
void fn_1_3258(Vec *out, Vec *p0, Vec *p1, Vec *p2, f32 t)
{
    Vec v;

    v.x = fn_1_2AA4(p0->x, p1->x, p2->x, t);
    v.y = fn_1_2AA4(p0->y, p1->y, p2->y, t);
    v.z = fn_1_2AA4(p0->z, p1->z, p2->z, t);
    *out = v;
}

/* Normalize the XZ part of a vector (y cleared). */
void fn_1_34CC(Vec *in, Vec *out)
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
void fn_1_367C(f32 *angle)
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
void fn_1_371C(Vec *rot)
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

static inline f32 M704VecLen2D(f32 x, f32 y)
{
    return sqrtf(x * x + y * y);
}

/* Length of the 2D vector (x, y). */
f32 fn_1_38F4(f32 x, f32 y)
{
    return sqrtf(x * x + y * y);
}

/* Scale the 2D vector (x, y) down so its length is at most max. */
#pragma auto_inline off
void fn_1_3A28(f32 *x, f32 *y, f32 max)
{
    f32 vx;
    f32 vy;
    f32 mag;

    vy = *y;
    vx = *x;
    mag = M704VecLen2D(vx, vy);
    if (mag > max) {
        *x = max * (*x / mag);
        *y = max * (*y / mag);
    }
}
#pragma auto_inline reset

/* Same clamp for an integer vector. */
void fn_1_3BD0(s32 *x, s32 *y, f32 max)
{
    f32 vx;
    f32 vy;
    f32 mag;

    vy = *y;
    vx = *x;
    mag = M704VecLen2D(vx, vy);
    if (mag > max) {
        *x = max * (*x / mag);
        *y = max * (*y / mag);
    }
}

/* Rescale the 2D vector (x, y) to length scale * min(|v|, max) / max, keeping its direction. */
void fn_1_3E20(f32 *x, f32 *y, f32 max, f32 scale)
{
    f32 vx;
    f32 vy;
    f32 len;
    f32 cur;

    vy = *y;
    vx = *x;
    len = M704VecLen2D(vx, vy);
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

/* Turn the XZ direction of pos into camera space of camera cam (for stereo panning). */
#pragma auto_inline off /* the player states and the COM call it out of line */
void fn_1_3FFC(Vec *pos, s32 cam)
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
    fn_1_34CC(&dir, &v);
    mag = PSVECMag(&dir);
    camTarget.x = camPos.x - mag * v.x;
    C_MTXLookAt(mtx, &camPos, &camUp, &camTarget);
    PSMTXMultVecSR(mtx, &n, &n);
    pos->x = n.x;
    pos->y = n.y;
    pos->z = n.z;
}
#pragma auto_inline reset

#pragma dont_inline on
/* Tint every material of a model (r, g, b in 0..1). */
void fn_1_4294(s16 mdl, f32 r, f32 g, f32 b)
{
    HU3DMODEL *model = &Hu3DData[mdl];
    HSF_DATA *hsf = model->hsf;
    HSF_MATERIAL *mat = hsf->material;
    s16 i;

    i = 0;
    while (i < hsf->materialNum) {
        mat->color[0] = 255.0f * r;
        mat->color[1] = 255.0f * g;
        mat->color[2] = 255.0f * b;
        i++;
        mat++;
    }
}
#pragma dont_inline reset

/* Tint the first material of the object called name in a model (r, g, b in 0..1). Unreferenced. */
void fn_1_4360(s16 mdl, char *name, f32 r, f32 g, f32 b)
{
    HU3DMODEL *model = &Hu3DData[mdl];
    HSF_DATA *hsf = model->hsf;
    s16 i;
    HSF_OBJECT *obj;
    HSF_FACE *face;
    HSF_MATERIAL *mat;
    char objName[256];

    strcpy(objName, MakeObjectName((s8 *)name));
    for (obj = hsf->object, i = 0; i < hsf->objectNum; i++, obj++) {
        HSF_OBJECT *o = obj;

        if (strcmp(objName, o->name) == 0) {
            face = o->mesh.face->faces;
            mat = &o->mesh.material[face->mat & 0xFFF];
            mat->color[0] = 255.0f * r;
            mat->color[1] = 255.0f * g;
            mat->color[2] = 255.0f * b;
            break;
        }
    }
}

/* Play a sound with its pan from pos as seen by camera cam, clamped to [minPan, maxPan]. */
void fn_1_4498(s32 seId, Vec *pos, s32 vol, f32 minPan, f32 maxPan, s32 cam)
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
    PSVECSubtract(pos, &camPos, &dir);
    dir.y = 0.0f;
    fn_1_34CC(&dir, &n);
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

#pragma dont_inline on
void *__nw__FUl(u32 size)
{
    return HuMemDirectMallocNum(0, size, 0x10000000);
}

void *fn_1_479C(u32 size)
{
    return HuMemDirectMallocNum(0, size, 0x10000000);
}

void fn_1_47CC(void *ptr)
{
    HuMemDirectFree(ptr);
}

void fn_1_47F4(void *ptr)
{
    HuMemDirectFree(ptr);
}
#pragma dont_inline reset

/* Gravity per frame squared for fn_1_2B08. */
void fn_1_481C(void)
{
    lbl_1_bss_70[0] = (1.0f / 60.0f) * ((1.0f / 60.0f) * lbl_1_data_1A0[0]);
}

#define M704_CAM(i) (&lbl_1_bss_78.cam[i])

/* Camera system init: reset the four cameras, set their viewports, add the camera object, set the start poses. */
void fn_1_4858(void)
{
    s32 i;
    s32 cam;
    s32 j;
    s32 mask;
    s32 k;

    memset(&lbl_1_bss_78, 0, sizeof(M704CAMWORK));
    for (i = 0; i < 16; i++) {
        lbl_1_bss_78.mot[i] = -1;
    }
    lbl_1_bss_78.motCnt = 0;
    for (cam = 0; cam < 4; cam++) {
        fn_1_4BB8(cam);
    }
    Hu3DCameraCreate(15);
    Hu3DCameraPerspectiveSet(15, 45.0f, 100.0f, 70000.0f, 1.2f);
    for (j = 0, mask = 1; j < 4; j++, mask <<= 1) {
        Hu3DCameraViewportSet(mask, lbl_1_rodata_A18[j * 4], lbl_1_rodata_A18[j * 4 + 1], lbl_1_rodata_A18[j * 4 + 2],
            lbl_1_rodata_A18[j * 4 + 3], 0.0f, 1.0f);
        Hu3DCameraScissorSet(mask, (u32)lbl_1_rodata_A18[j * 4], (u32)lbl_1_rodata_A18[j * 4 + 1],
            (u32)lbl_1_rodata_A18[j * 4 + 2], (u32)lbl_1_rodata_A18[j * 4 + 3]);
    }
    omAddObjEx(lbl_1_bss_0.man, 0x7FDA, 0, 0, -1, fn_1_6358);
    for (k = 0; k < 4; k++) {
        Vec eye;
        Vec target;

        eye.x = lbl_1_rodata_A58[k * 6];
        eye.y = lbl_1_rodata_A58[k * 6 + 1];
        eye.z = lbl_1_rodata_A58[k * 6 + 2];
        target.x = lbl_1_rodata_A58[k * 6 + 3];
        target.y = lbl_1_rodata_A58[k * 6 + 4];
        target.z = lbl_1_rodata_A58[k * 6 + 5];
        fn_1_5DD0(eye, target, k);
    }
}

/* Reset one camera: no motion, no shake, default orbit. */
void fn_1_4BB8(s32 cam)
{
    M704CAM *c = M704_CAM(cam);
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

/* Kill every camera motion. */
void fn_1_4D50(void)
{
    s32 i;
    s32 j;

    for (i = 0; i < 4; i++) {
        fn_1_4DF8(i);
    }
    for (j = 0; j < lbl_1_bss_78.motCnt; j++) {
        Hu3DMotionKill(lbl_1_bss_78.mot[j]);
        lbl_1_bss_78.mot[j] = -1;
    }
    lbl_1_bss_78.motCnt = 0;
}

/* Kill a camera's motion models. */
void fn_1_4DF8(s32 cam)
{
    M704CAM *c = M704_CAM(cam);
    s32 i;

    for (i = 0; i < lbl_1_bss_78.motCnt; i++) {
        Hu3DModelKill(c->mdl[i]);
        c->mdl[i] = -1;
    }
}

/* Load a camera motion and create its camera model for every camera. */
void fn_1_4E78(s32 dataNum)
{
    M704CAM *c;
    s32 i;

    if (lbl_1_bss_78.motCnt < 16) {
        lbl_1_bss_78.mot[lbl_1_bss_78.motCnt] = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
        for (i = 0; i < 4; i++) {
            c = M704_CAM(i);
            c->mdl[lbl_1_bss_78.motCnt] = Hu3DModelCameraCreate(lbl_1_bss_78.mot[lbl_1_bss_78.motCnt], 1 << i);
            Hu3DCameraMotionOff(c->mdl[lbl_1_bss_78.motCnt]);
        }
        lbl_1_bss_78.motCnt++;
    }
}

/* Start camera motion idx on camera cam. */
void fn_1_4F88(s16 idx, s32 cam)
{
    M704CAM *c = M704_CAM(cam);

    if (c->mdl[idx] != -1) {
        if (c->cur != -1) {
            Hu3DCameraMotionOff(c->mdl[c->cur]);
        }
        Hu3DCameraMotionStart(c->mdl[idx], 1 << cam);
        c->cur = idx;
        c->playing = 1;
    }
}

/* Turn camera motion idx on for camera cam. */
void fn_1_5030(s16 idx, s32 cam)
{
    M704CAM *c = M704_CAM(cam);

    if (c->mdl[idx] != -1) {
        if (c->cur != -1) {
            Hu3DCameraMotionOff(c->mdl[c->cur]);
        }
        Hu3DCameraMotionOn(c->mdl[idx], 1 << cam);
        c->cur = idx;
        c->playing = 1;
    }
}

/* Stop the camera's motion. */
void fn_1_50D8(s32 cam)
{
    M704CAM *c = M704_CAM(cam);

    if (c->cur != -1) {
        Hu3DCameraMotionOff(c->mdl[c->cur]);
        c->cur = -1;
        c->playing = 1;
    }
}

/* 1 while the camera's motion is playing; updates the playing flag. */
s32 fn_1_5144(s32 cam)
{
    s32 ret = 0;
    M704CAM *c = M704_CAM(cam);

    if (c->playing == 0) {
        return ret;
    }
    if (c->playing == 1) {
        ret = 1;
    }
    c->playing = Hu3DMotionEndCheck(c->mdl[c->cur]) != 0;
    return ret;
}

/* Start a camera shake of amp for frames. */
void fn_1_51DC(s32 frames, f32 amp, s32 cam)
{
    Vec pos;
    Vec target;
    Vec up;
    M704CAM *c = M704_CAM(cam);

    if (c->cur == -1) {
        if (c->mode == 0) {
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

#pragma cplusplus on
/* Camera shake update (mode 1). */
extern "C" void fn_1_52EC(s32 cam)
{
    Vec pos;
    Vec target;
    M704Vec up;
    Vec shake;
    Vec dPos;
    Vec dTarget;
    M704CAM *c = M704_CAM(cam);
    s32 bit = 1 << cam;

    Hu3DCameraPosGet(bit, &pos, (Vec *)&up, &target);
    if (--c->frames < 0) {
        c->mode = 0;
        up = fn_1_5D14(c->savedPos, c->savedTarget);
        Hu3DCameraPosSetV(bit, &c->savedPos, (Vec *)&up, &c->savedTarget);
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
    up = fn_1_5D14(pos, target);
    Hu3DCameraPosSetV(bit, &pos, (Vec *)&up, &target);
}
#pragma cplusplus reset

/* Hold the camera pose and start the wobble (mode 2). */
void fn_1_558C(s32 cam)
{
    Vec pos;
    Vec target;
    Vec up;
    M704CAM *c = M704_CAM(cam);

    if (c->cur == -1) {
        if (c->mode == 0) {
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
void fn_1_5638(s32 cam)
{
    M704CAM *c = M704_CAM(cam);
    Vec pos = c->savedPos;
    Vec target = c->savedTarget;
    Vec up;
    M704Vec tmp;
    f32 s;

    c->angle += 0.5f;
    fn_1_367C(&c->angle);
    s = sin(3.141592653589793 * c->angle / 180.0);
    pos.y += 100.0f * s;
    pos.x += 50.0f * s;
    tmp = fn_1_5D14(pos, target);
    up.x = tmp.x;
    up.y = tmp.y;
    up.z = tmp.z;
    Hu3DCameraPosSetV(1 << cam, &pos, &up, &target);
    fn_1_58B0(cam);
    if (c->stopAtZero == 1) {
        if (c->angle == 0.0f || c->angle == 180.0f) {
            c->stopAtZero = 0;
            c->mode = 0;
        }
    }
}

/* Remember the camera's eye and target, then derive the orbit globals from it. */
void fn_1_581C(Vec pos, Vec target, s32 cam)
{
    M704CAM *c = M704_CAM(cam);

    c->savedPos.x = pos.x;
    c->savedPos.y = pos.y;
    c->savedPos.z = pos.z;
    c->savedTarget.x = target.x;
    c->savedTarget.y = target.y;
    c->savedTarget.z = target.z;
    fn_1_58B0(cam);
}

/* Orbit globals (CenterM / CRotM / CZoomM) from the camera's current pose. */
void fn_1_58B0(s32 cam)
{
    M704CAM *c = M704_CAM(cam);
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
        Vec upc = up;

        dot = PSVECDotProduct(&worldUp, &upc);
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

#pragma cplusplus on
/* Camera up vector for an eye / target pair (world up is +Y). */
extern "C" M704Vec fn_1_5D14(Vec eye, Vec target)
{
    Vec worldUp = { 0.0f, 1.0f, 0.0f };
    M704Vec up;
    Vec dir;
    Vec right;

    PSVECSubtract(&target, &eye, &dir);
    PSVECNormalize(&dir, &dir);
    PSVECCrossProduct(&worldUp, &dir, &right);
    PSVECNormalize(&right, &right);
    PSVECCrossProduct(&dir, &right, (Vec *)&up);
    PSVECNormalize((Vec *)&up, (Vec *)&up);
    return up;
}
#pragma cplusplus reset

/* Set the camera pose from eye and target, then refresh the orbit globals. */
void fn_1_5DD0(Vec eye, Vec target, s32 cam)
{
    M704Vec up = fn_1_5D14(eye, target);

    Hu3DCameraPosSetV(1 << cam, &eye, (Vec *)&up, &target);
    fn_1_58B0(cam);
}

/* Camera object: update the four cameras every frame. */
void fn_1_6358(OMOBJ *obj)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        fn_1_6398(i);
    }
}

/* Per-camera update: follow a playing motion, else place the camera from the orbit globals or run its mode. */
void fn_1_6398(s32 cam)
{
    M704CAM *c = M704_CAM(cam);

    if (c->cur != -1) {
        fn_1_58B0(cam);
    }
    if (c->mode == 0) {
        f32 rx = CRotM[cam].x;
        f32 ry = CRotM[cam].y;
        f32 rz = CRotM[cam].z;
        Vec eye;
        Vec center;
        Vec up;
        Vec u;
        Vec axis;

        eye.x = CenterM[cam].x + CZoomM[cam] * (sin(3.141592653589793 * ry / 180.0) * cos(3.141592653589793 * rx / 180.0));
        eye.y = CenterM[cam].y + CZoomM[cam] * -sin(3.141592653589793 * rx / 180.0);
        eye.z = CenterM[cam].z + CZoomM[cam] * (cos(3.141592653589793 * ry / 180.0) * cos(3.141592653589793 * rx / 180.0));
        center.x = CenterM[cam].x;
        center.y = CenterM[cam].y;
        center.z = CenterM[cam].z;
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
        Hu3DCameraPosSetV(1 << cam, &eye, &up, &center);
    } else if (c->mode != 0) {
        if (c->cur == -1) {
            switch (c->mode) {
                case 1:
                    fn_1_52EC(cam);
                    break;
                case 2:
                    fn_1_5638(cam);
                    break;
            }
        }
    }
}

/* Player constructor. */
#pragma inline_max_size(64)
M704PLAYER *__ct__10M704PlayerFll(M704PLAYER *self, s32 no, s32 rank)
{
    u8 *mem;

    fn_1_4F8(&self->base, 0x65, 0, 0);
    self->base.vtbl = lbl_1_data_334;
    mem = (u8 *)self + 0x104;
    memset(mem + 0x38, 0, 4);
    memset((u8 *)self + 0x1C, 0, 0xE8);
    memset((u8 *)self + 0x104, 0, 0x88);
    self->no = no;
    self->rank = rank;
    self->padNo = GwPlayerConf[no].padNo;
    self->curMot = 4;
    fn_1_756C(self);
    return self;
}
#pragma inline_max_size(512)

static inline void *M704DtorNop(void *self, s16 del)
{
    if (self) {
        if (del > 0) {
            fn_1_47CC(self);
        }
    }
    return self;
}

void *fn_1_744C(void *self, s16 del)
{
    if (self) {
        M704DtorNop((char *)self + 0x38, 0); /* destructor of the member at 0x38 (empty body) */
        if (del > 0) {
            fn_1_47CC(self);
        }
    }
    return self;
}

/* Player destructor. */
#pragma inline_max_size(64)
M704PLAYER *fn_1_74A4(M704PLAYER *self, s16 del)
{
    if (self) {
        self->base.vtbl = lbl_1_data_334;
        fn_1_19758(self->item, 1);
        fn_1_1186C(self->dust, 1);
        fn_1_12280(self->splash, 1);
        Hu3DLLightKill(self->mdl, self->light);
        Hu3DModelKill(self->unk42);
        Hu3DModelKill(self->mdl);
        MgPlayerColDisable(self->mg->actor);
        fn_1_744C((char *)self + 0x104, 0); /* member destructor */
        fn_1_5B0(&self->base, 0);
        if (del > 0) {
            fn_1_47CC(self);
        }
    }
    return self;
}
#pragma inline_max_size(512)

/* Player setup (from the ctor): MgPlayer with the collision hooks, particles, item hook, light and motions;
 * starts in the intro state. */
void fn_1_756C(M704PLAYER *self)
{
    MGACTOR_PARAM param;
    M704SPLASH *splash;
    M704DUST *dust;
    M704ITEMHOOK *item;
    s32 i;

    param.height = 150.0f;
    param.radius = 40.0f;
    param.param = self->no;
    param.type = 0;
    param.attr = 0;
    param.narrowHook = (COL_NARROW_HOOK)fn_1_7A68;
    param.correctHook = fn_1_7B98;
    param.correctHookParam = (int)self;
    self->mg = MgPlayerCreate(self->no, &param, 0x10, 1 << self->no, -0x1D, lbl_1_data_1A8);
    self->mdl = self->mg->actor->mdlId;
    self->charNo = self->mg->charNo;
    self->model = &Hu3DData[self->mdl];
    MgActorColAttrSet(self->mg->actor, 0x100);
    CharModelStepSet(self->charNo, 0);
    CharMotionUpdateSet(self->charNo, 0xB00001, 0);
    CharMotionUpdateSet(self->charNo, 0xB00002, 0);
    CharMotionUpdateSet(self->charNo, 0xAA006D, 0);
    self->unkE1 = 1;
    splash = __nw__FUl(sizeof(M704SPLASH));
    if (splash) {
        splash = fn_1_1211C(splash, self->no);
    }
    self->splash = splash;
    dust = __nw__FUl(sizeof(M704DUST));
    if (dust) {
        dust = fn_1_11734(dust, self->no);
    }
    self->dust = dust;
    {
        MGPLAYER_MODE_FUNC modeFunc[18] = { NULL, fn_1_D37C, fn_1_E2EC, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
            fn_1_E9D4, NULL, NULL, NULL, NULL, NULL, NULL, NULL };

        MgPlayerModeFuncSet(self->mg, modeFunc);
    }
    MgPlayerVibrateCreate(self->mg);
    Hu3DModelCameraSet(self->mdl, 1 << self->no);
    MgActorColMaskSet(self->mg->actor, 1 << self->no);
    self->pos.x = 1020.0f;
    self->pos.y = 0.0f;
    self->pos.z = 0.0f;
    MgActorPosSet(self->mg->actor, &self->pos);
    self->prevPos.x = self->pos.x;
    self->prevPos.y = self->pos.y;
    self->prevPos.z = self->pos.z;
    self->mg->actor->rotY = 180.0f;
    Hu3DModelLayerSet(self->mdl, 3);
    Hu3DModelShadowSet(self->mdl);
    Hu3DModelAmbSet(self->mdl, 0.5f, 0.5f, 0.5f);
    self->light = Hu3DLLightCreate(self->mdl, 2000.0f, 1000.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0xC0, 0xC0, 0xC0);
    Hu3DLLightInfinitytSet(self->mdl, self->light);
    Hu3DLLightStaticSet(self->mdl, self->light, 1);
    CharEffectLayerSet(4);
    for (i = 0; i < 4; i++) {
        self->mot[i] = CharMotionCreate(self->charNo, lbl_1_data_1EC[i]);
    }
    CharMotionDataClose(self->charNo);
    self->isCom = 0;
    self->body.end.x = 300.0f;
    self->body.pos.x = self->pos.x;
    self->body.pos.y = self->pos.y;
    self->body.pos.z = self->pos.z;
    item = __nw__FUl(sizeof(M704ITEMHOOK));
    if (item) {
        item = fn_1_196AC(item, self->no);
    }
    self->item = item;
    M704_SETSTATE(self, lbl_1_data_27C);
}

/* Switch the character motion (unreferenced). */
void fn_1_79B0(M704PLAYER *self, u32 mot, u8 force, u8 once, f32 shift)
{
    if (self->curMot == mot && !force) {
        return;
    }
    CharModelAttrSet(self->charNo, 0x40000002);
    CharMotionShiftSet(self->charNo, mot, 0.0f, shift, !once ? 0x40000001 : 0);
    self->curMot = mot;
}

static inline void M704PlayerHitFlagSet(s32 no, u16 flag)
{
    M704PLAYER *player = lbl_1_bss_0.players[no];

    player->hitFlags |= flag;
}

static inline void M704PlayerHitPosSet(s32 no, Vec pos)
{
    M704PLAYER *player = lbl_1_bss_0.players[no];

    player->hitPos.x = pos.x;
    player->hitPos.y = pos.y;
    player->hitPos.z = pos.z;
}

/* MgActor narrow-phase collision hook of the player: flag hits by collision types 5 and 6 and keep the contact
 * point. paramA is the player index. Returns 0 to ignore type 0. */
s32 fn_1_7A68(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b)
{
    s32 no;

    if (b->type == 0) {
        return 0;
    }
    no = a->paramB;
    switch (b->type) {
        case 5:
            M704PlayerHitFlagSet(no, 0x10);
            M704PlayerHitPosSet(no, b->point);
            break;
        case 6:
            M704PlayerHitFlagSet(no, 0x20);
            M704PlayerHitPosSet(no, b->point);
            break;
    }
    return 1;
}

static inline s32 M704PlayerNoGet(M704PLAYER *player)
{
    return player->no;
}

static inline s32 M704PlayerMgModeGet(M704PLAYER *player)
{
    return player->mg->mode;
}

static inline void M704PlayerBumpSet(M704PLAYER *player, u16 flag, struct M704ObstC_s *obst, Vec *norm)
{
    Vec n;

    player->hitFlags |= flag;
    player->bumpObst = obst;
    n = *norm;
    player->bumpNorm.x = n.x;
    player->bumpNorm.y = n.y;
    player->bumpNorm.z = n.z;
}

/* MgActor correct hook of the player (param = player). The treadmill: the runner stays put and its distance
 * scrolls the course lane, lane, scenery and drum back. Touching an obstacle C mesh (collision meshes
 * 0x20..0x2F) latches that obstacle and the contact normal and stops the run for this frame. */
void fn_1_7B98(MGACTOR *actor, int param)
{
    M704PLAYER *player = (M704PLAYER *)param;
    s32 mode;
    s32 no;
    M704COURSE *course;
    M704LANE *lane;
    M704DRUM *drum;
    M704SCENERY *scenery;
    f32 dist;
    struct M704ObstC_s *obst;

    if (player->bumped == 0 && actor->colMesh >= 0x20 && actor->colMesh < 0x30) {
        mode = M704PlayerMgModeGet(player);
        if (mode != 1 && mode != 2) {
            no = M704PlayerNoGet(player);
            course = lbl_1_bss_0.course;
            lane = lbl_1_bss_0.lanes[no];
            drum = lbl_1_bss_0.drums[no];
            scenery = lbl_1_bss_0.scenery[no];
            dist = M704PlayerSpeedGet(player);
            dist += (-1.25f * actor->colNorm.z) / 10.0f;
            fn_1_136A0(course, M704PlayerNoGet(player), dist);
            fn_1_1001C(lane, dist);
            fn_1_10E70(scenery, dist);
            fn_1_11380(drum, dist);
        }
        obst = fn_1_13600(lbl_1_bss_0.course, M704PlayerNoGet(player), actor->colMesh);
        M704PlayerBumpSet(player, 0x40, obst, &actor->colNorm);
        player->speed = 0.0f;
        player->bumped = 1;
    }
}

/* Mark the player as COM controlled. */
void fn_1_7D60(M704PLAYER *self)
{
    self->isCom = 1;
}

/* Player update (vtable slot 2): run the state function, then the dust / splash effects. */
#pragma cplusplus on
extern "C" void fn_1_7D6C(M704PLAYER *self)
{
    lbl_1_data_200[0] = lbl_1_data_200[1] = 0;
    if (fn_1_1A02C(&self->state)) {
        M704_RUN(self, self->state);
    }
    self->hitFlags = 0;
    fn_1_A21C(self);
}
#pragma cplusplus reset

/* Run speed from the forward stick (stk[1] is negative going forward; full stick 56 = 1.25 units). */
static inline void M704PlayerRunSpeedSet(M704PLAYER *self)
{
    f32 speed = (-1.25f * self->stk[1]) / 56.0f;
    self->speed = speed;
}

/* Intro state: wait 30 frames, walk forward into the lane (camera relative stick), wave (btn 0x100), walk on,
 * stand; switch to the run state when the race starts (MgSeq mode 5). */
void fn_1_7DE0(M704PLAYER *self)
{
    s32 frame;

    fn_1_98C8(self);
    memset(self->stk, 0, sizeof(self->stk) + sizeof(self->btnDown) + sizeof(self->btn));
    fn_1_D098(self);
    switch (MgSeqModeGet()) {
        case 2:
            frame = MgSeqFrameNoGet();
            switch (self->unk74) {
                case 0:
                    if (frame >= 30) {
                        self->unk74++;
                    }
                    break;
                case 1: {
                    Vec dir = { 0.0f, 0.0f, 1.0f };
                    fn_1_3FFC(&dir, 1 << self->no);
                    self->stk[0] = 56.0f * dir.x;
                    self->stk[1] = 56.0f * dir.z;
                    M704PlayerRunSpeedSet(self);
                    frame -= 30;
                    if (frame >= 105) {
                        self->unk74++;
                    }
                    break;
                }
                case 2: {
                    Vec dir = { 0.0f, 0.0f, 1.0f };
                    fn_1_3FFC(&dir, 1 << self->no);
                    self->stk[0] = 56.0f * dir.x;
                    self->stk[1] = 56.0f * dir.z;
                    self->btnDown |= 0x100;
                    M704PlayerRunSpeedSet(self);
                    self->unk74++;
                    break;
                }
                case 3: {
                    Vec dir = { 0.0f, 0.0f, 1.0f };
                    fn_1_3FFC(&dir, 1 << self->no);
                    self->stk[0] = 56.0f * dir.x;
                    self->stk[1] = 56.0f * dir.z;
                    M704PlayerRunSpeedSet(self);
                    frame -= 135;
                    if (frame >= 45) {
                        self->speed = 0.0f;
                        self->unk74++;
                    }
                    break;
                }
            }
            break;
        case 5:
            self->unk74 = 0;
            M704_SETSTATE(self, lbl_1_data_288);
            break;
    }
    fn_1_AACC(self);
    if (self->modeAttr & 0x10) {
        self->btn |= 0x100;
    }
    fn_1_9B40(self);
}

/* Run state: COM brain or pad, obstacle hits, lane clamp, time mode finish pose (AF14), then the scroll speed from
 * the stick (or the push of a wall, unkCC). Leaves for the race over state (294) when the race mode ends. */
void fn_1_8144(M704PLAYER *self)
{
    u8 hit = 0;

    fn_1_98C8(self);
    if (self->isCom == 1) {
        fn_1_B254(self);
    } else {
        fn_1_99D4(self);
    }
    hit = fn_1_9BF0(self);
    fn_1_AACC(self);
    fn_1_AF14(self);
    fn_1_9B40(self);
    if (self->unkC0 == 0) {
        M704PlayerRunSpeedSet(self);
    } else {
        self->speed = self->unkCC;
        self->unkCC = 0.0f;
    }
    if (!hit && MgSeqModeGet() != 5) {
        self->speed = 0.0f;
        self->unk74 = 0;
        self->unk84 = 0.0f;
        M704_SETSTATE(self, lbl_1_data_294);
    }
}

/* Stunned state (set by fn_1_9BF0): knocked back by unk8C while unk84 runs down, a 0.5 s pause, then wait for
 * the MgPlayer stun to end and go back to running (2AC), or to the race over state (2A0) after the race. */
void fn_1_829C(M704PLAYER *self)
{
    fn_1_98C8(self);
    memset(self->stk, 0, sizeof(self->stk) + sizeof(self->btnDown) + sizeof(self->btn));
    switch (self->unk74) {
        case 0:
            if ((self->unk84 -= 1.0f / 60.0f) < 0.0f) {
                self->unk84 = 0.0f;
                self->unk8C = 0.0f;
                self->unk74++;
            }
            break;
        case 1:
            if ((self->unk84 += 1.0f / 60.0f) > 0.5f) {
                self->unk84 = 0.0f;
                self->unk74++;
            }
            break;
        case 2:
            if (self->mg->stunType == 5) {
                self->unk74 = 0;
                if (MgSeqModeGet() != 5) {
                    self->speed = 0.0f;
                    self->unk84 = 0.0f;
                    M704_SETSTATE(self, lbl_1_data_2A0);
                    return;
                }
                M704_SETSTATE(self, lbl_1_data_2AC);
            }
            break;
    }
    self->speed = self->unk8C;
    fn_1_AACC(self);
    fn_1_9FB4(self);
    if (self->pos.y < -10.0f) {
        Hu3DModelShadowReset(self->mdl);
    } else {
        Hu3DModelShadowSet(self->mdl);
    }
    fn_1_9B40(self);
}

static inline s32 M704ItemModeGet(M704PLAYER *player)
{
    M704ITEMHOOK *item = player->item;

    return item->mode;
}

static inline Vec M704ItemHookPosGet(M704PLAYER *player)
{
    M704ITEMHOOK *item = player->item;

    return item->hookPos;
}

static inline void M704PlayerStateSet(M704PLAYER *player, M704PMF state)
{
    player->state = state;
}

static inline void M704ItemFly(M704PLAYER *player, Vec target)
{
    Vec *p = &target;

    fn_1_19894(player->item, p);
}

/* Fallen into a hole (state 31C, set by fn_1_9FB4 below y -100): the item hook carries the player back.
 * 0: keep sliding (ACA8) for 2 s or until y < -500. 1: despawn and hide the player (y -1000), motion mot[1], send
 * the hook (fn_1_19894) to a lane x chosen from the nearest obstacle (kind 5: 860 / 1020, kind 6: 860 / 1020 /
 * 1240, others: x 1400) and scroll back (unk8C) so the respawn point is in front of it; unk90 is lowered by the
 * same distance. 2..4: timed pauses (1 s, 2 s with slideSpeed, 1 s). 5: when the hook releases (mode 2) respawn
 * in MgPlayer mode 2 facing the camera. 6: once the MgPlayer lands (mode 0) back to running (2C4), or to the race
 * over state (2B8) when MgSeq left mode 5. While the hook carries (mode 1) the player hangs 120 below it. */
void fn_1_84B4(M704PLAYER *self)
{
    fn_1_98C8(self);
    memset(self->stk, 0, sizeof(self->stk) + sizeof(self->btnDown) + sizeof(self->btn));
    switch (self->unk74) {
        case 0:
            fn_1_ACA8(self);
            if (self->pos.y < -500.0f) {
                self->unk74++;
            }
            if ((self->unk84 += 1.0f / 60.0f) > 2.0f) {
                self->unk74++;
            }
            break;
        case 1: {
            M704SLOT *slot = fn_1_BAC4(self, -100.0f);
            f32 pos;
            f32 d;

            self->unk8C = 0.0f;
            MgPlayerDespawn(self->mg);
            self->pos.y = -1000.0f;
            fn_1_79B0(self, self->mot[1], 1, 0, 4.0f);
            if (slot != 0) {
                s32 unused = 0; /* MATCH HACK */
                Vec target = self->pos;

                switch (slot->kind) {
                    case 5: {
                        f32 laneX[2] = { 860.0f, 1020.0f };
                        pos = fn_1_B92C(self, slot);

                        if (pos <= -119.0f && pos >= -136.0f) {
                            self->slideSpeed = -25.0f / 60.0f;
                        } else {
                            self->slideSpeed = 0.0f;
                        }
                        if (self->pos.x >= 760.0f && self->pos.x <= 1330.0f) {
                            if (pos >= -106.0f) {
                                d = -95.0f - pos;

                                self->unk8C = d / 60.0f;
                                self->unk90 = self->unk90 - d;
                                target.x = laneX[0];
                            } else if (pos >= -136.0f) {
                                d = -125.0f - pos;

                                self->unk8C = d / 60.0f;
                                self->unk90 = self->unk90 - d;
                                target.x = laneX[1];
                            } else if (pos >= -166.0f) {
                                d = -155.0f - pos;

                                self->unk8C = d / 60.0f;
                                self->unk90 = self->unk90 - d;
                                target.x = laneX[0];
                            }
                        }
                        break;
                    }
                    case 6: {
                        f32 laneX[3] = { 860.0f, 1020.0f, 1240.0f };
                        pos = fn_1_B92C(self, slot);

                        if (pos <= -135.0f && pos >= -150.0f) {
                            self->slideSpeed = -25.0f / 60.0f;
                        } else {
                            self->slideSpeed = 0.0f;
                        }
                        if (self->pos.x >= 760.0f && self->pos.x <= 1330.0f) {
                            if (pos >= -106.0f) {
                                d = -95.0f - pos;

                                self->unk8C = d / 60.0f;
                                self->unk90 = self->unk90 - d;
                                if (target.x < laneX[1]) {
                                    target.x = laneX[0];
                                } else {
                                    target.x = laneX[2];
                                }
                            } else if (pos >= -135.0f) {
                                d = -125.0f - pos;

                                self->unk8C = d / 60.0f;
                                self->unk90 = self->unk90 - d;
                                target.x = laneX[2];
                            } else if (pos >= -150.0f) {
                                d = -140.0f - pos;

                                self->unk8C = d / 60.0f;
                                self->unk90 = self->unk90 - d;
                                target.x = laneX[1];
                            } else if (pos >= -166.0f) {
                                d = -155.0f - pos;

                                self->unk8C = d / 60.0f;
                                self->unk90 = self->unk90 - d;
                                if (target.x < laneX[1]) {
                                    target.x = laneX[0];
                                } else {
                                    target.x = laneX[2];
                                }
                            }
                        } else if (target.x < 1400.0f) {
                            target.x = 1400.0f;
                        }
                        break;
                    }
                    default: {
                        pos = fn_1_B92C(self, slot);

                        if (pos < -80.0f) {
                            self->unk8C = -25.0f / 60.0f;
                        } else {
                            self->unk8C = 0.0f;
                        }
                        if (target.x < 1400.0f) {
                            target.x = 1400.0f;
                        }
                        self->slideSpeed = 0.0f;
                        break;
                    }
                }
                M704ItemFly(self, target);
            } else {
                Vec target = self->pos;

                self->slideSpeed = 0.0f;
                if (target.x < 1400.0f) {
                    target.x = 1400.0f;
                }
                M704ItemFly(self, target);
                if ((self->unk50 >= 2 && self->unk54 < -72.0f) || self->unk50 >= 3) {
                    self->unk8C = (-72.0f - self->unk54) / 60.0f;
                }
            }
            if (self->mg->stunType != 0) {
                self->mg->stunType = 0;
                self->mg->stunAngle = 180.0f;
                self->mg->stunTime = 0.0f;
            }
            Hu3DModelAttrReset(self->mdl, 1);
            Hu3DModelTPLvlSet(self->mdl, 1.0f);
            self->unk84 = 1.0f;
            self->unk74++;
            break;
        }
        case 2:
            if ((self->unk84 -= 1.0f / 60.0f) < 0.0f) {
                self->unk8C = 0.0f;
                self->unk84 = 2.0f;
                self->unk74++;
            }
            break;
        case 3:
            if ((self->unk84 -= 1.0f / 60.0f) < 0.0f) {
                self->unk84 = 1.0f;
                self->unk8C = self->slideSpeed;
                self->unk74++;
            }
            break;
        case 4:
            if ((self->unk84 -= 1.0f / 60.0f) < 0.0f) {
                self->unk8C = 0.0f;
                self->unk74++;
            }
            break;
        case 5:
            if (M704ItemModeGet(self) == 2) {
                Hu3DMotionSet(self->mdl, self->mg->omObj->mtnId[0]);
                MgPlayerModeSet(self->mg, 2);
                self->mg->actor->rotY = 180.0f;
                self->mg->actor->velY = 0.0f;
                self->mg->actor->colGroundAttr &= ~0x407F;
                self->mg->motNo = 3;
                MgPlayerSpawn(self->mg, &self->pos);
                MgPlayerAttrSet(self->mg, 1);
                self->unk74++;
            }
            break;
        case 6:
            if (self->mg->mode == 0) {
                MgPlayerAttrReset(self->mg, 1);
                self->unk74 = 0;
                self->unkC8 = 0;
                if (MgSeqModeGet() != 5) {
                    self->speed = 0.0f;
                    self->unk84 = 0.0f;
                    M704PlayerStateSet(self, lbl_1_data_2B8);
                    return;
                }
                M704PlayerStateSet(self, lbl_1_data_2C4);
            }
            break;
    }
    if (M704ItemModeGet(self) == 1) {
        Vec pos = M704ItemHookPosGet(self);

        pos.y -= 120.0f;
        self->pos.x = pos.x;
        self->pos.y = pos.y;
        self->pos.z = pos.z;
    }
    self->speed = self->unk8C;
    MgActorPosSetRaw(self->mg->actor, &self->pos);
    fn_1_AACC(self);
    Hu3DModelPosSetV(self->mdl, &self->pos);
    Hu3DModelRotSet(self->mdl, 0.0f, 180.0f, 0.0f);
    if (self->pos.y < -30.0f) {
        Hu3DModelShadowReset(self->mdl);
    } else {
        Hu3DModelShadowSet(self->mdl);
    }
    fn_1_9B40(self);
}

static inline s16 M704ObstCMdlGet(M704OBSTC *obst)
{
    return obst->mdl;
}

/* Held by an obstacle C (state 328, set by fn_1_A070): x is kept at least at the "dmg704-null-bou2" point and
 * pulled 20% of the way per frame towards "dmg704-null-bou1" + 500 while the wall carries the player; the fall
 * test (9FB4) takes over once it drops. */
void fn_1_917C(M704PLAYER *self)
{
    M704OBSTC *obst = self->bumpObst;
    s16 mdl = M704ObstCMdlGet(obst);
    Vec objPos;
    f32 d;

    fn_1_98C8(self);
    memset(self->stk, 0, sizeof(self->stk) + sizeof(self->btnDown) + sizeof(self->btn));
    Hu3DModelObjPosGet(mdl, lbl_1_data_2EC, &objPos);
    if (self->pos.x < objPos.x) {
        self->pos.x = objPos.x;
    }
    Hu3DModelObjPosGet(mdl, lbl_1_data_2FD, &objPos);
    d = (500.0f + objPos.x) - self->pos.x;
    if (d > 0.0f) {
        self->pos.x += 0.2f * d;
    }
    self->speed = 0.0f;
    self->unkCC = 0.0f;
    self->unkC0 = 0;
    MgActorPosSetRaw(self->mg->actor, &self->pos);
    fn_1_9FB4(self);
    if (self->pos.y < -10.0f) {
        Hu3DModelShadowReset(self->mdl);
    } else {
        Hu3DModelShadowSet(self->mdl);
    }
    fn_1_9B40(self);
}

void fn_1_92F0(M704PLAYER *self) { }

static inline s32 M704WinnerGet(void)
{
    M704GAME *game = lbl_1_bss_0.game;

    return game->winner;
}

static inline u8 M704WinViewGet(void)
{
    M704GAME *game = lbl_1_bss_0.game;

    return game->winView;
}

/* Race over state (294 / 2A0 / 2B8): pad cleared (only the pad buttons without A/B). Time mode: the finish pose of
 * fn_1_AF14. Race mode, MgSeq modes 6 / 7: no winner: 1 s more of hit tests, wait for the MgPlayer to idle,
 * despawn, face the camera (motion 1, then turn rotY to 0 at 3 degrees per frame, motion 0). With a winner (step
 * 0xFF): once the winner view runs, despawn and stand at (0, 340, 100) facing the camera. Mode 8: on frame
 * `no` the winner plays mot[2] (win), the others mot[3] (lose), once. */
void fn_1_92F4(M704PLAYER *self)
{
    M704GAME *game;

    fn_1_98C8(self);
    MgPlayerPadSet(self->mg, 0, 0, HuPadBtnDown[self->mg->padNo] & ~0x300, HuPadBtn[self->mg->padNo] & ~0x300);
    game = lbl_1_bss_0.game;
    if (game->timeMode) {
        fn_1_AF14(self);
        return;
    }
    switch (MgSeqModeGet()) {
        case 6:
        case 7:
            switch (self->unk74) {
                case 0:
                    if (M704WinnerGet() == -1) {
                        self->unk74++;
                    } else {
                        self->unk74 = 0xFF;
                    }
                    break;
                case 1:
                    self->unk84 += 1.0f / 60.0f;
                    if (self->unk84 > 1.0f) {
                        self->unk74++;
                    } else {
                        fn_1_9BF0(self);
                    }
                    break;
                case 2:
                    if (self->mg->mode == 0) {
                        MgPlayerDespawn(self->mg);
                        Hu3DModelAttrReset(self->mdl, 1);
                        fn_1_79B0(self, self->mg->omObj->mtnId[1], 1, 0, 4.0f);
                        self->unk74++;
                    }
                    break;
                case 3: {
                    f32 step = 3.0f;

                    if (self->mg->actor->rotY > 0.0f) {
                        if ((self->mg->actor->rotY -= step) <= 0.0f) {
                            self->mg->actor->rotY = 0.0f;
                            self->unk74++;
                            fn_1_79B0(self, self->mg->omObj->mtnId[0], 1, 0, 4.0f);
                        }
                    } else {
                        if ((self->mg->actor->rotY += step) >= 0.0f) {
                            self->mg->actor->rotY = 0.0f;
                            self->unk74++;
                            fn_1_79B0(self, self->mg->omObj->mtnId[0], 1, 0, 4.0f);
                        }
                    }
                    Hu3DModelRotSet(self->mdl, 0.0f, self->mg->actor->rotY, 0.0f);
                    break;
                }
                case 0xFF:
                    if (M704WinViewGet()) {
                        MgPlayerDespawn(self->mg);
                        Hu3DModelPosSet(self->mdl, 0.0f, 340.0f, 100.0f);
                        Hu3DModelRotSet(self->mdl, 0.0f, 0.0f, 0.0f);
                        fn_1_79B0(self, self->mg->omObj->mtnId[0], 1, 0, 4.0f);
                        self->unk74++;
                    } else {
                        fn_1_9BF0(self);
                    }
                    break;
            }
            break;
        case 8:
            if (self->no == MgSeqFrameNoGet()) {
                MgPlayerDespawn(self->mg);
                if (self->no == M704WinnerGet()) {
                    fn_1_79B0(self, self->mot[2], 1, 1, 4.0f);
                } else {
                    fn_1_79B0(self, self->mot[3], 1, 1, 4.0f);
                }
            }
            break;
    }
}

static inline s32 M704LaneUnk9CGet(M704LANE *lane)
{
    return lane->block;
}

static inline s32 M704LaneUnkA0Get(M704LANE *lane)
{
    return lane->row;
}

static inline f32 M704LaneUnkA4Get(M704LANE *lane)
{
    return lane->rowDist;
}

/* Player: keep the previous position, read the actor's, and refresh the lane values. */
void fn_1_98C8(M704PLAYER *self)
{
    self->prevPos.x = self->pos.x;
    self->prevPos.y = self->pos.y;
    self->prevPos.z = self->pos.z;
    MgActorPosGet(self->mg->actor, &self->pos);
    self->unk4C = M704LaneUnk9CGet(lbl_1_bss_0.lanes[self->no]);
    self->unk50 = M704LaneUnkA0Get(lbl_1_bss_0.lanes[self->no]);
    self->unk58 = self->unk54;
    self->unk54 = M704LaneUnkA4Get(lbl_1_bss_0.lanes[self->no]);
    self->speed = 0.0f;
    self->bumped = 0;
    self->unkC0 = 0;
}

/* Read the pad into the input: buttons, stick (y clamped to 0..56, no running backwards). */
void fn_1_99D4(M704PLAYER *self)
{
    memset(self->stk, 0, sizeof(self->stk) + sizeof(self->btnDown) + sizeof(self->btn));
    self->btnDown = HuPadBtnDown[self->padNo];
    self->btn = HuPadBtn[self->padNo];
    self->stk[0] = HuPadStkX[self->padNo];
    self->stk[1] = HuPadStkY[self->padNo];
    self->stk[1] = (self->stk[1] > 56.0f) ? 56.0f : ((self->stk[1] < 0.0f) ? 0.0f : self->stk[1]);
}

/* Clear the raw input and latch the MgPlayer mode attribute 0x13. */
/* Feed the stick and buttons (plus the pad's, without A/B) to MgPlayerPadSet. */
void fn_1_9B40(M704PLAYER *self)
{
    MgPlayerPadSet(self->mg, (s8)(s32)self->stk[0], (s8)(s32)self->stk[1],
        self->btnDown | (HuPadBtnDown[self->mg->padNo] & ~0x300), self->btn | (HuPadBtn[self->mg->padNo] & ~0x300));
}

/* Obstacle hits of the run state. Hit by an obstacle A / B (hitFlags 0x10 / 0x20): stun away from the contact
 * point (sides snapped to 60 / 120 degrees), rumble, hit sound once per frame and side group, state 310; while
 * already stunned (stunType 5) only a push flag. Otherwise the pole test (A070), then the fall handling below
 * y -10 (slide to a lane, B92C / BAC4 via ACA8, and the fall test 9FB4). Returns TRUE when the state changed. */
u8 fn_1_9BF0(M704PLAYER *self)
{
    u8 hit = 0;

    if ((self->hitFlags & 0x10) || (self->hitFlags & 0x20)) {
        if (self->mg->stunType != 5) {
            Vec d;
            Vec hitPos = self->hitPos;
            f32 angle;

            PSVECSubtract(&self->pos, &hitPos, &d);
            angle = 57.29578f * atan2f(d.x, d.z);
            if (angle > 60.0f && angle < 120.0f) {
                if (angle < 90.0f) {
                    angle = 60.0f;
                } else {
                    angle = 120.0f;
                }
            } else if (angle > -120.0f && angle < -60.0f) {
                if (angle > -90.0f) {
                    angle = -60.0f;
                } else {
                    angle = -120.0f;
                }
            }
            MgPlayerStunSet(self->mg, 2, angle, 120);
            self->unk84 = 0.75000006f;
            self->unk8C = 0.3333333432674408 * cos(M_PI * angle / 180.0);
            self->unk74 = 0;
            omVibrate(self->no, 45, 7, 3);
            if (!lbl_1_data_200[lbl_1_rodata_B58[self->no]]) {
                HuAudFXPlay(lbl_1_rodata_B48[self->no]);
                lbl_1_data_200[lbl_1_rodata_B58[self->no]] = 1;
            }
            M704_SETSTATE(self, lbl_1_data_310);
            hit = 1;
        } else if (self->stk[1] > 0.0f && self->pos.y < 80.0f && self->pos.z > self->hitPos.z) {
            self->unkCC = 0.0f;
            self->unkC0 = 1;
        }
        return hit;
    }
    if (fn_1_A070(self)) {
        return 1;
    }
    if (self->pos.y < -10.0f) {
        memset(self->stk, 0, sizeof(self->stk) + sizeof(self->btnDown) + sizeof(self->btn));
        fn_1_ACA8(self);
        if (fn_1_9FB4(self)) {
            return 1;
        }
    }
    return hit;
}

/* Player fell below the floor: stop, rumble and go to the fall state. */
u8 fn_1_9FB4(M704PLAYER *self)
{
    if (self->pos.y < -100.0f) {
        self->unk74 = 0;
        self->unk84 = 0.0f;
        self->unkC8 = 1;
        omVibrate(self->no, 20, 20, 0);
        M704_SETSTATE(self, lbl_1_data_31C);
        return 1;
    }
    return 0;
}

/* Pushed by an obstacle C (hitFlags 0x40, bumpObst): early in its motion (time < 18) and at or past the
 * "dmg704-null-bou2" point, the player falls (state 328); otherwise in MgPlayer mode 1 / 2 it is pushed sideways
 * along the contact normal (unkCC, unkC0). Returns TRUE when the state changed. */
#pragma cplusplus on
extern "C" u8 fn_1_A070(M704PLAYER *self)
{
    if (self->hitFlags & 0x40) {
        M704OBSTC *obst = self->bumpObst;
        s16 mdl = M704ObstCMdlGet(obst);
        f32 time = Hu3DMotionTimeGet(mdl);
        s32 mode = self->mg->mode;
        Vec objPos;
        Vec norm;

        Hu3DModelObjPosGet(mdl, lbl_1_data_2EC, &objPos);
        if (self->pos.x >= objPos.x && time < 18.0f) {
            memset(self->stk, 0, sizeof(self->stk) + sizeof(self->btnDown) + sizeof(self->btn));
            self->unk74 = 0;
            self->unk84 = 0.0f;
            self->unkC8 = 1;
            M704_SETSTATE(self, lbl_1_data_328);
            return 1;
        }
        if (mode == 1 || mode == 2) {
            f32 pos;
            f32 push;

            norm = self->bumpNorm;
            pos = ((M704ScrollV *)&obst->head.scroll)->posGet();
            push = -1.25f * -norm.z;
            self->unkCC = push;
            self->unkCC *= 2.0f;
            self->unkC0 = 1;
        }
    }
    return 0;
}
#pragma cplusplus reset

/* Ground effects for this frame: map the model's current and shift motions to MgPlayer motion slots and let
 * fn_1_A3BC emit dust / splash / footsteps for each (surface 0 main motion, 1 shift motion). */
void fn_1_A21C(M704PLAYER *self)
{
    s16 mot;
    s16 shiftMot;
    s32 i;
    s32 j;
    s16 slot;
    s16 shiftSlot;

    if (self->unkE1) {
        mot = -1;
        shiftMot = -1;
        if (self->model->motId != -1) {
            for (i = 0; i < 32; i++) {
                if (self->model->motId == self->mg->omObj->mtnId[i]) {
                    mot = lbl_1_data_1A8[i];
                    slot = i;
                    break;
                }
            }
        }
        if (self->model->motIdShift != -1) {
            for (j = 0; j < 32; j++) {
                if (self->model->motIdShift == self->mg->omObj->mtnId[j]) {
                    shiftMot = lbl_1_data_1A8[j];
                    shiftSlot = j;
                    break;
                }
            }
        }
        /* The original tests mot twice here (the shift branch tests motIdShift and shiftMot). */
        if (mot != -1 && mot != -1) {
            fn_1_A3BC(self, mot, self->model->motWork.time, 0);
        }
        if (self->model->motIdShift != -1 && shiftMot != -1) {
            fn_1_A3BC(self, shiftMot, self->model->motShiftWork.time, 1);
        }
    }
}

static inline void M704SplashEmit(M704PLAYER *player, Vec *vel, Vec *pos)
{
    Vec v;
    Vec p;
    Vec *posP;
    Vec *velP;

    v = *vel;
    velP = &v;
    p = *pos;
    posP = &p;

    fn_1_122F8(player->splash, posP, velP);
}

static inline void M704PlayerDustEmit(M704PLAYER *player)
{
    fn_1_118E4(player->dust, player->model->pos);
}

/* Ground effects of one motion (surface 0: main motion, 1: shift motion) at motion frame time:
 * run (mot 1): every 16th frame a splash, footstep 0xAB on the character's lbl_1_data_202 frames;
 * dash (mot 2): every 8th frame a bigger splash, footstep 0xAF on the lbl_1_data_23E frames;
 * landing (0x6D): dust ring and step sound 0xB3 on frame 1. Runs slower than half speed emit nothing.
 * Character 11 gets its splash 40 units further ahead. */
void fn_1_A3BC(M704PLAYER *self, s16 mot, s16 time, u8 surface)
{
    s32 i;
    s32 j;
    Vec pos;
    Vec vel;

    switch (mot) {
    case 1:
        if (!surface && self->model->motWork.speed <= 0.5) {
            break;
        }
        if (surface && self->model->motShiftWork.speed <= 0.5) {
            break;
        }
        if ((time & 15) == 1) {
            vel.x = 2.0 * -sin(3.141592653589793 * self->model->rot.y / 180.0);
            vel.y = 1.0 + 0.1 * (u32)frandmod(10);
            vel.z = 2.0 * -cos(3.141592653589793 * self->model->rot.y / 180.0);
            pos.x = self->model->pos.x + self->model->scale.x * (-25.0f + 50.0f * frandf());
            pos.y = self->model->pos.y;
            pos.z = self->model->pos.z + self->model->scale.x * (-25.0f + 50.0f * frandf());
            if (self->charNo == 11) {
                pos.x += 40.0 * -sin(3.141592653589793 * self->model->rot.y / 180.0);
                pos.z += 40.0 * -cos(3.141592653589793 * self->model->rot.y / 180.0);
            }
            M704SplashEmit(self, &vel, &pos);
        }
        for (i = 0; i < 4; i++) {
            if (time == lbl_1_data_202[i + self->charNo * 4]) {
                fn_1_D1B4(self->no, self->charNo, 0xAB, 0);
                break;
            }
        }
        break;
    case 2:
        if (!surface && self->model->motWork.speed <= 0.5) {
            break;
        }
        if (surface && self->model->motShiftWork.speed <= 0.5) {
            break;
        }
        if ((time & 7) == 1) {
            vel.x = 4.0 * -sin(3.141592653589793 * self->model->rot.y / 180.0);
            vel.y = 2.0 + 0.1 * (u32)frandmod(10);
            vel.z = 4.0 * -cos(3.141592653589793 * self->model->rot.y / 180.0);
            pos.x = self->model->pos.x + self->model->scale.x * (-25.0f + 50.0f * frandf());
            pos.y = self->model->pos.y;
            pos.z = self->model->pos.z + self->model->scale.x * (-25.0f + 50.0f * frandf());
            if (self->charNo == 11) {
                pos.x += 40.0 * -sin(3.141592653589793 * self->model->rot.y / 180.0);
                pos.z += 40.0 * -cos(3.141592653589793 * self->model->rot.y / 180.0);
            }
            M704SplashEmit(self, &vel, &pos);
        }
        for (j = 0; j < 4; j++) {
            if (time == lbl_1_data_23E[j + self->charNo * 4]) {
                fn_1_D1B4(self->no, self->charNo, 0xAF, 0);
                break;
            }
        }
        break;
    case 0x6D:
        if (time == 1) {
            M704PlayerDustEmit(self);
            fn_1_D1B4(self->no, self->charNo, 0xB3, 0);
        }
        break;
    }
}

/* Keep the player inside its lane: clamp x to 860..1200 (past 1200 only before lane piece 5; from piece 8 on,
 * near the end, the runner is flagged off course (unkC0) and held back), and undo any x jump of 100 or more. */
void fn_1_AACC(M704PLAYER *self)
{
    f32 dx;

    MgActorPosGet(self->mg->actor, &self->pos);
    self->pos.z = 0.0f;
    if (self->pos.x < 860.0f) {
        self->pos.x = 860.0f;
    } else if (self->pos.x > 1200.0f) {
        if (self->unk4C < 5) {
            self->pos.x = 1200.0f;
        } else if (self->unk4C >= 8) {
            if ((self->unk50 >= 2 && self->unk54 <= -82.0f) || self->unk50 >= 3) {
                self->unkC0 = 1;
                self->unkCC = 0.0f;
                if (self->unk58 <= -84.0f || self->unk50 >= 3) {
                    self->pos.x = self->prevPos.x;
                }
            }
        }
    }
    if (!self->unkC8) {
        dx = fabsf(self->pos.x - self->prevPos.x);
        if (dx >= 100.0f) {
            self->pos.x = self->prevPos.x;
        }
    }
    MgActorPosSetRaw(self->mg->actor, &self->pos);
}

/* Fallen off (below y -10): slide sideways to a lane x picked from the nearest obstacle (860 / 1020 / 1240), or
 * towards x 1400 once past 1330. */
void fn_1_ACA8(M704PLAYER *self)
{
    f32 laneX[3] = { 860.0f, 1020.0f, 1240.0f };

    if (self->pos.x <= 1330.0f) {
        M704SLOT *slot = fn_1_BAC4(self, -100.0f);
        f32 pos = fn_1_B92C(self, slot);
        Vec target = self->pos;
        f32 dx;

        if (pos >= -106.0f) {
            if (target.x < laneX[1]) {
                target.x = laneX[0];
            } else {
                target.x = laneX[2];
            }
        } else if (pos >= -135.0f) {
            target.x = laneX[2];
        } else if (pos >= -150.0f) {
            target.x = laneX[1];
        } else if (pos >= -166.0f) {
            if (target.x < laneX[1]) {
                target.x = laneX[0];
            } else {
                target.x = laneX[2];
            }
        }
        dx = target.x - self->pos.x;
        if (dx < -45.0f) {
            self->pos.x -= 7.0f;
        } else if (dx > 45.0f) {
            self->pos.x += 7.0f;
        }
        MgActorPosSetRaw(self->mg->actor, &self->pos);
    } else {
        f32 dx = 1400.0f - self->pos.x;

        if (dx > 0.0f) {
            self->pos.x += 0.1f;
        }
        MgActorPosSetRaw(self->mg->actor, &self->pos);
    }
}

/* Time mode finish pose (called every frame by the run state and the race over state): once game->done[no] is set
 * the input is cleared and doneStep runs: 0: 1 s of hit tests (the original advances unk74 instead of doneStep,
 * so this step never ends), 1: wait for the MgPlayer to idle, despawn, motion 1, 2: turn rotY to 0 at 3 degrees
 * per frame, then motion 0. */
void fn_1_AF14(M704PLAYER *self)
{
    M704GAME *game;
    s32 no;

    no = self->no;
    game = lbl_1_bss_0.game;
    if (game->done[no]) {
        switch (self->doneStep) {
            case 0:
                self->unk84 += 1.0f / 60.0f;
                if (self->unk84 > 1.0f) {
                    self->unk74++;
                } else {
                    fn_1_9BF0(self);
                }
                break;
            case 1:
                if (self->mg->mode == 0) {
                    MgPlayerDespawn(self->mg);
                    Hu3DModelAttrReset(self->mdl, 1);
                    fn_1_79B0(self, self->mg->omObj->mtnId[1], 1, 0, 4.0f);
                    self->doneStep++;
                }
                break;
            case 2: {
                f32 step = 3.0f;

                if (self->mg->actor->rotY > 0.0f) {
                    if ((self->mg->actor->rotY -= step) <= 0.0f) {
                        self->mg->actor->rotY = 0.0f;
                        self->doneStep++;
                        fn_1_79B0(self, self->mg->omObj->mtnId[0], 1, 0, 4.0f);
                    }
                } else {
                    if ((self->mg->actor->rotY += step) >= 0.0f) {
                        self->mg->actor->rotY = 0.0f;
                        self->doneStep++;
                        fn_1_79B0(self, self->mg->omObj->mtnId[0], 1, 0, 4.0f);
                    }
                }
                Hu3DModelRotSet(self->mdl, 0.0f, self->mg->actor->rotY, 0.0f);
                break;
            }
        }
        memset(self->stk, 0, sizeof(self->stk) + sizeof(self->btnDown) + sizeof(self->btn));
    }
}

/* COM brain (run state): steer (B3E4) while a jump wait runs, otherwise react to the obstacle ahead (BCB4) or
 * steer; a wanted jump is dropped by chance per difficulty (lbl_1_rodata_B78), then the input is applied. */
void fn_1_B254(M704PLAYER *self)
{
    fn_1_D098(self);
    self->obstKind = 0;
    self->body.pos.x = self->pos.x;
    self->body.pos.y = self->pos.y;
    self->body.pos.z = self->pos.z;
    if (self->jumpWait > 0.0f) {
        self->jumpWait -= 1.0f / 60.0f;
        fn_1_B3E4(self);
        self->inBtnDown &= ~0x100;
        self->inBtn &= ~0x100;
    } else {
        self->jumpWait = 0.0f;
        if (!fn_1_BCB4(self)) {
            fn_1_B3E4(self);
            self->comStepC = 0;
            self->comStepD = 0;
        }
    }
    if ((self->inBtnDown & 0x100) && self->obstKind != 4 && self->obstKind != 6) {
        if (100.0f * frandf() >= lbl_1_rodata_B78[self->dif]) {
            self->inBtnDown &= ~0x100;
            self->jumpWait = 0.5f;
        }
    }
    if (self->modeAttr & 0x10) {
        self->inBtn |= 0x100;
    }
    fn_1_D0E4(self);
}

/* COM idle steering: every 5 s (or when near a lane edge) pick a mode: back to the lane centre (B6C8, chance
 * lbl_1_rodata_B68 per difficulty) or drift to 135 / 45 degrees; then turn the stick angle into inStk. */
void fn_1_B3E4(M704PLAYER *self)
{
    Vec dir;
    f32 chance;

    dir.x = dir.y = dir.z = 0.0f;
    if (self->pos.x <= 910.0f) {
        self->steerTime = 0.0f;
    } else if (self->pos.x >= 1150.0f) {
        self->steerTime = 0.0f;
    }
    if ((self->steerTime -= 1.0f / 60.0f) < 0.0f) {
        chance = 100.0f * frandf();
        if (chance < lbl_1_rodata_B68[self->dif]) {
            self->steerMode = 1;
        } else {
            s32 modes[2] = { 2, 3 };
            self->steerMode = modes[frand() & 1];
        }
        self->steerTime = 5.0f;
    }
    switch (self->steerMode) {
        case 1:
            fn_1_B6C8(self);
            return;
        case 2:
            if (135.0f != self->steerAngle) {
                f32 d = 135.0f - self->steerAngle;
                self->steerAngle += 0.1f * d;
            }
            break;
        case 3:
            if (45.0f != self->steerAngle) {
                f32 d = 45.0f - self->steerAngle;
                self->steerAngle += 0.1f * d;
            }
            break;
    }
    dir.x = cos(M_PI * self->steerAngle / 180.0);
    dir.z = sin(M_PI * self->steerAngle / 180.0);
    fn_1_3FFC(&dir, 1 << self->no);
    self->inStk[0] = 56.0f * dir.x;
    self->inStk[1] = 56.0f * dir.z;
}

/* COM steering back to the lane centre (x 1020): straight within 30, else up to 45 degrees off. */
void fn_1_B6C8(M704PLAYER *self)
{
    f32 dx;
    Vec dir;
    f32 angle;
    f32 d;

    dx = 1020.0f - self->pos.x;
    dir.x = dir.y = dir.z = 0.0f;
    if (fabsf(dx) < 30.0f) {
        angle = 90.0f;
    } else if (dx >= 0.0f) {
        angle = 90.0f - (45.0f * fabsf(dx)) / 340.0f;
    } else {
        angle = 90.0f + (45.0f * fabsf(dx)) / 340.0f;
    }
    d = angle - self->steerAngle;
    self->steerAngle += 0.1f * d;
    dir.x = cos(M_PI * self->steerAngle / 180.0);
    dir.z = sin(M_PI * self->steerAngle / 180.0);
    fn_1_3FFC(&dir, 1 << self->no);
    self->inStk[0] = 56.0f * dir.x;
    self->inStk[1] = 56.0f * dir.z;
}

#pragma cplusplus on
/* Position of the obstacle in a course slot (kinds 2..6), 0 for an empty slot or anything else. */
extern "C" f32 fn_1_B92C(M704PLAYER *self, M704SLOT *slot)
{
    if (slot == 0) {
        return 0.0f;
    }
    switch (slot->kind) {
        case 2:
            return ((M704ScrollV *)&((M704OBSTHEAD *)slot->obj)->scroll)->posGet();
        case 3:
            return ((M704ScrollV *)&((M704OBSTHEAD *)slot->obj)->scroll)->posGet();
        case 4:
            return ((M704ScrollV *)&((M704OBSTHEAD *)slot->obj)->scroll)->posGet();
        case 5:
        case 6:
            return ((M704ScrollV *)&((M704OBSTHEAD *)slot->obj)->scroll)->posGet();
    }
    return 0.0f;
}
#pragma cplusplus reset

#pragma cplusplus on
/* Radius of the obstacle in a course slot (kinds 2..4), 0 for anything else (unreferenced). */
extern "C" f32 fn_1_BA14(M704PLAYER *self, M704SLOT *slot)
{
    switch (slot->kind) {
        case 2:
            return ((M704ScrollV *)&((M704OBSTHEAD *)slot->obj)->scroll)->radiusGet();
        case 3:
            return ((M704ScrollV *)&((M704OBSTHEAD *)slot->obj)->scroll)->radiusGet();
        case 4:
            return ((M704ScrollV *)&((M704OBSTHEAD *)slot->obj)->scroll)->radiusGet();
    }
    return 0.0f;
}
#pragma cplusplus reset

/* Course slot `slot` of lane `lane`. */
static inline M704SLOT *M704CourseSlotGet(M704COURSE *course, s32 lane, s32 slot)
{
    return &course->lane[lane].slot[slot];
}

/* Nearest obstacle of the player's lane at or past `dist` (kinds 5 / 6 count 90 further), NULL if none. */
M704SLOT *fn_1_BAC4(M704PLAYER *self, f32 dist)
{
    s32 i;
    M704SLOT *best;
    f32 bestPos;

    i = 0;
    best = NULL;
    for (; i < 16; i++) {
        M704SLOT *slot = M704CourseSlotGet(lbl_1_bss_0.course, self->no, i);
        if (slot->obj != 0) {
            f32 pos = fn_1_B92C(self, slot);
            f32 limit = dist;
            switch (slot->kind) {
                case 2:
                case 3:
                case 4:
                    break;
                case 5:
                case 6:
                    limit -= 90.0f;
                    break;
            }
            if (pos < limit) {
                continue;
            }
            if (best == 0 || bestPos > pos) {
                best = slot;
                bestPos = pos;
            }
        }
    }
    return best;
}

/* COM: react to the nearest obstacle ahead (closer than 0, not further than 90 behind) by its kind. Returns TRUE
 * when a reaction set the input. */
u8 fn_1_BCB4(M704PLAYER *self)
{
    M704SLOT *slot = fn_1_BAC4(self, -90.0f);
    f32 pos = fn_1_B92C(self, slot);

    if (slot == 0) {
        return 0;
    }
    if (pos >= 0.0f) {
        return 0;
    }
    self->obstKind = slot->kind;
    switch (slot->kind) {
        case 2:
            return fn_1_C0F4(self, slot, fabsf(pos));
        case 3:
            return fn_1_C444(self, slot, fabsf(pos));
        case 4:
            return fn_1_C83C(self, slot, fabsf(pos));
        case 5:
            return fn_1_C9C0(self, slot, pos);
        case 6:
            return fn_1_CCF0(self, slot, pos);
    }
    return 0;
}

/* COM vs obstacle A: when its circle touches the look-ahead body, steer away from it (more when nearer) and
 * jump when it is within 150 sideways. */
u8 fn_1_C0F4(M704PLAYER *self, M704SLOT *slot, f32 dist)
{
    M704OBSTA *obst = slot->obj;
    M704BODY *body = &obst->body;
    f32 x;
    f32 ofs;
    f32 dx;
    Vec dir;

    if (!fn_1_182F0(&self->body, body)) {
        return 0;
    }
    x = fn_1_BA14(self, slot);
    ofs = (45.0f * dist) / 90.0f;
    dx = fabsf(x - self->pos.x);
    dir.x = dir.y = dir.z = 0.0f;
    if (x < self->pos.x) {
        f32 d = (90.0f - ofs) - self->steerAngle;
        self->steerAngle += 0.2f * d;
    } else {
        f32 d = (90.0f + ofs) - self->steerAngle;
        self->steerAngle += 0.2f * d;
    }
    dir.x = cos(M_PI * self->steerAngle / 180.0);
    dir.z = sin(M_PI * self->steerAngle / 180.0);
    fn_1_3FFC(&dir, 1 << self->no);
    self->inStk[0] = 56.0f * dir.x;
    self->inStk[1] = 56.0f * dir.z;
    if (dx < 150.0 && !(self->modeAttr & 0x10)) {
        self->inBtnDown |= 0x100;
    }
    return 1;
}

/* COM vs obstacle B: when its circle touches the look-ahead body, steer around it (within 50 sideways by the side
 * it was touched from) and jump when it is within 600 and at least 70 ahead. */
static inline s16 M704ObstBSideGet(M704OBSTB *obst)
{
    return obst->side;
}

u8 fn_1_C444(M704PLAYER *self, M704SLOT *slot, f32 dist)
{
    M704OBSTB *obst = slot->obj;
    s16 side;
    M704BODY *body = &obst->body;
    f32 x;
    f32 ofs;
    f32 dx;
    f32 angle;
    f32 d;
    Vec dir;
    Vec a;
    Vec b;
    Vec ab;

    if (!fn_1_182F0(&self->body, body)) {
        return 0;
    }
    x = fn_1_BA14(self, slot);
    side = M704ObstBSideGet(obst);
    ofs = (45.0f * dist) / 90.0f;
    dx = fabsf(x - self->pos.x);
    if (dx < 50.0f) {
        if (side == 0) {
            angle = 90.0f - ofs;
        } else {
            angle = 90.0f + ofs;
        }
    } else if (x < self->pos.x) {
        angle = 90.0f - ofs;
    } else {
        angle = 90.0f + ofs;
    }
    d = angle - self->steerAngle;
    self->steerAngle += 0.2f * d;
    dir.x = cos(M_PI * self->steerAngle / 180.0);
    dir.z = sin(M_PI * self->steerAngle / 180.0);
    fn_1_3FFC(&dir, 1 << self->no);
    self->inStk[0] = 56.0f * dir.x;
    self->inStk[1] = 56.0f * dir.z;
    a.x = self->pos.x;
    a.y = self->pos.y;
    a.z = self->pos.z;
    {
        Vec pos = obst->pos;
        b.x = pos.x;
        b.y = pos.y;
        b.z = pos.z;
    }
    a.y = 0.0f;
    b.y = 0.0f;
    PSVECSubtract(&a, &b, &ab);
    if (PSVECMag(&ab) < 600.0f && dist >= 70.0f && !(self->modeAttr & 0x10)) {
        self->inBtnDown |= 0x100;
    }
    return 1;
}

/* COM vs obstacle C (wall): beyond 80, decide once per wall (lbl_1_rodata_B88 chance) to jump at once or to wait
 * lbl_1_rodata_BA8 seconds first; then jump and keep steering. */
u8 fn_1_C83C(M704PLAYER *self, M704SLOT *slot, f32 dist)
{
    M704OBSTC *obst = slot->obj;
    f32 chance;

    if (dist <= 80.0f) {
        return 0;
    }
    switch (self->comStepC) {
        case 0:
            chance = 100.0f * frandf();
            if (chance >= lbl_1_rodata_B88[self->dif]) {
                self->comStepC = 2;
            } else {
                self->comStepC++;
                self->comWait = lbl_1_rodata_BA8[self->dif];
            }
            break;
        case 1:
            if ((self->comWait -= 1.0f / 60.0f) < 0.0f) {
                self->comWait = 0.0f;
                self->comStepC++;
            }
            break;
        case 2:
            if (!(self->modeAttr & 0x10)) {
                self->inBtnDown |= 0x100;
            }
            fn_1_B3E4(self);
            break;
    }
    return 1;
}

/* COM vs obstacle D (kind 5): jump while it is 115..135 behind the look-ahead point, steer to the lane centre. */
u8 fn_1_C9C0(M704PLAYER *self, M704SLOT *slot, f32 dist)
{
    if (dist <= -115.0f && dist >= -135.0f && !(self->modeAttr & 0x10)) {
        self->inBtnDown |= 0x100;
    }
    fn_1_B6C8(self);
    return 1;
}

/* COM vs obstacle D (kind 6): decide once (lbl_1_rodata_B98 chance) whether to jump it; if so, jump while it is
 * 130..150 behind; always steer to the lane centre. */
u8 fn_1_CCF0(M704PLAYER *self, M704SLOT *slot, f32 dist)
{
    f32 chance;

    switch (self->comStepD) {
        case 0:
            chance = 100.0f * frandf();
            if (chance >= lbl_1_rodata_B98[self->dif]) {
                self->comStepD = 2;
            } else {
                self->comStepD++;
            }
            break;
        case 1:
            if (dist <= -130.0f && dist >= -150.0f && !(self->modeAttr & 0x10)) {
                self->inBtnDown |= 0x100;
            }
            break;
    }
    fn_1_B6C8(self);
    return 1;
}

void fn_1_D098(M704PLAYER *self)
{
    memset(self->inStk, 0, sizeof(self->inStk) + sizeof(self->inBtnDown) + sizeof(self->inBtn));
    self->modeAttr = MgPlayerModeAttrCheck(self->mg, 0x13);
}

/* Feed the raw input to MgPlayerPadSet (plus the pad's, without A/B) and keep it as the current input. */
void fn_1_D0E4(M704PLAYER *self)
{
    MgPlayerPadSet(self->mg, (s8)(s32)self->inStk[0], (s8)(s32)self->inStk[1],
        self->inBtnDown | (HuPadBtnDown[self->mg->padNo] & ~0x300), self->inBtn | (HuPadBtn[self->mg->padNo] & ~0x300));
    self->stk[0] = self->inStk[0];
    self->stk[1] = self->inStk[1];
    self->btnDown = self->inBtnDown;
    self->btn = self->inBtn;
}

/* Play a sound: character voice ids go through _CharFXPlay, ids with bit 15 set are plain sound effects.
 * Bit 0 of flag mutes it (returns -1). */
s16 fn_1_D1B4(s16 no, s16 charNo, s16 seNo, u8 flag)
{
    if (flag & 1) {
        return -1;
    }
    if (!(seNo & 0x8000)) {
        return _CharFXPlay(charNo, seNo, flag);
    }
    seNo &= 0x7FFF;
    if (flag & 1) {
        return -1;
    }
    return HuAudFXPlay(seNo);
}

static inline u8 M704PlayerUnkE1Get(M704PLAYER *player)
{
    return player->unkE1;
}

static inline void M704PlayerDustEmitAt(M704PLAYER *player, Vec pos)
{
    fn_1_118E4(player->dust, pos);
}

/* MgPlayer landing hook: move the model to the actor; on the course floor puff dust and play the step sound,
 * elsewhere use the character's own landing dust. */
void fn_1_D254(MGPLAYER *mg)
{
    s32 no = mg->playerNo;
    Vec pos;

    MgActorPosGet(mg->actor, &pos);
    Hu3DModelPosSet(mg->actor->mdlId, pos.x, pos.y, pos.z);
    if (M704PlayerUnkE1Get(lbl_1_bss_0.players[no]) == 1) {
        M704PlayerDustEmitAt(lbl_1_bss_0.players[no], pos);
        fn_1_D1B4(0, mg->charNo, 0xB3, 0);
    } else {
        CharModelLandDustCreateStep(mg->charNo, &pos);
    }
}

/* Start speed of a jump of height h under the actor's gravity (0 without gravity). */
#define M704_JUMP_VELY(actor, h) \
    ((actor)->gravity ? ((actor)->gravity + (actor)->gravity * ((-1.0f + sqrtf(1.0f + 8.0f * ((h) / (actor)->gravity))) / 2)) : 0)

#define M704_GROUNDED(actor) \
    ((((actor)->colGroundAttr & 0x7F) && (actor)->colNorm.y > 0.0f || ((actor)->colGroundAttr & 0x4000)) && (actor)->velY < 0.001)

static inline void M704PlayerMotSet(MGPLAYER *mg, u16 motNo, f32 start, f32 end, u32 attr)
{
    if (mg->motNo != motNo) {
        CharMotionShiftSet(mg->charNo, mg->omObj->mtnId[motNo], start, end, attr);
        mg->motNo = motNo;
    }
}

/* Landing effects (fn_1_D254 with the player's own number for the sound): on the course floor a dust ring
 * and step sound 0xB3, elsewhere the character's landing dust. */
static inline void M704PlayerLandFx(MGPLAYER *mg)
{
    s32 no = mg->playerNo;
    Vec pos;

    MgActorPosGet(mg->actor, &pos);
    Hu3DModelPosSet(mg->actor->mdlId, pos.x, pos.y, pos.z);
    if (M704PlayerUnkE1Get(lbl_1_bss_0.players[no]) == 1) {
        M704PlayerDustEmitAt(lbl_1_bss_0.players[no], pos);
        fn_1_D1B4(no, mg->charNo, 0xB3, 0);
    } else {
        CharModelLandDustCreateStep(mg->charNo, &pos);
    }
}

/* MgPlayer mode 1 (jump): the engine's PlayerModeJump with the m704 landing effects.
 * 0: start (jump height 25000), 1: rising for up to 10 frames (releasing A cuts it to 4000),
 * 2: airborne, lands into 3 (stick near center: landing pose for 10 frames) or straight back to mode 0;
 * from 2 A / Z hip drop (mode 5) and B kick (mode 4) when allowed. 3: A within the landing pose jumps again. */
void fn_1_D37C(MGPLAYER *mg)
{
    switch (mg->subMode) {
    case 0:
        M704PlayerMotSet(mg, 3, 0.0f, 1.0f, 0);
        mg->actor->velY = M704_JUMP_VELY(mg->actor, 25000.0f);
        MgPlayerModeAttrSet(mg, 0x10);
        mg->timer = 1.0f;
        mg->subMode = 1;
        break;

    case 1:
        mg->actor->velY = M704_JUMP_VELY(mg->actor, 25000.0f) - mg->timer * mg->actor->gravity;
        if (mg->timer >= 10.0f) {
            mg->timer = 0.0f;
            mg->subMode = 2;
        } else if (M704_GROUNDED(mg->actor)) {
            f32 speed;
            Vec dir;
            dir.x = HuPadStkX[mg->padNo] / 5.6f;
            dir.y = 0.0f;
            dir.z = HuPadStkY[mg->padNo] / 5.6f;
            speed = dir.z * dir.z + (dir.x * dir.x + dir.y * dir.y);
            if (speed < 25.0f) {
                M704PlayerMotSet(mg, 4, 0.0f, 5.0f, 0);
                MgPlayerAttrSet(mg, 0x300);
                mg->timer = 10.0f;
                mg->subMode = 3;
            } else {
                MgPlayerModeSet(mg, 0);
                M704PlayerMotSet(mg, 0, 0.0f, 5.0f, 0x40000001);
            }
        } else if (!MgPlayerAttrCheck(mg, 1) && !(HuPadBtn[mg->padNo] & PAD_BUTTON_A)) {
            mg->actor->velY = M704_JUMP_VELY(mg->actor, 4000.0f);
            mg->timer = 0.0f;
            mg->subMode = 2;
        }
        mg->timer += 1.0f;
        break;

    case 2:
        M704PlayerMotSet(mg, 3, 0.0f, 1.0f, 0);
        if (M704_GROUNDED(mg->actor)) {
            f32 speed;
            Vec dir;
            dir.x = HuPadStkX[mg->padNo] / 5.6f;
            dir.y = 0.0f;
            dir.z = HuPadStkY[mg->padNo] / 5.6f;
            speed = dir.z * dir.z + (dir.x * dir.x + dir.y * dir.y);
            if (speed < 25.0f) {
                M704PlayerMotSet(mg, 4, 0.0f, 5.0f, 0);
                MgPlayerAttrSet(mg, 0x300);
                mg->timer = 10.0f;
                mg->subMode = 3;
            } else {
                MgPlayerModeSet(mg, 0);
                M704PlayerMotSet(mg, 0, 0.0f, 5.0f, 0x40000001);
                if (!(CharAttrGet(mg->charNo) & 0x10)) {
                    M704PlayerLandFx(mg);
                }
            }
        } else if (mg->motNo == 3) {
            if (!MgPlayerAttrCheck(mg, 1) && !MgPlayerModeAttrCheck(mg, 0xC)
                && ((HuPadBtnDown[mg->padNo] & PAD_BUTTON_A) || (HuPadBtnDown[mg->padNo] & 0x4000))) {
                if (mg->actionFlag & 0x10) {
                    MgPlayerModeSet(mg, 5);
                }
            } else if (!MgPlayerAttrCheck(mg, 1) && (HuPadBtnDown[mg->padNo] & PAD_BUTTON_B)) {
                if (mg->actionFlag & 8) {
                    MgPlayerModeSet(mg, 4);
                }
            }
        }
        break;

    case 3:
        if (mg->timer <= 9.0f && !MgPlayerModeAttrCheck(mg, 2)) {
            MgPlayerAttrReset(mg, 0x300);
        }
        if (mg->timer > 0.0f) {
            if (!MgPlayerAttrCheck(mg, 1) && (HuPadBtnDown[mg->padNo] & PAD_BUTTON_A)) {
                mg->subMode = 0;
                if (!MgPlayerModeAttrCheck(mg, 2)) {
                    MgPlayerAttrReset(mg, 0x300);
                }
                if (mg->timer >= 6.0f && !(CharAttrGet(mg->charNo) & 0x10)) {
                    M704PlayerLandFx(mg);
                }
            }
            mg->timer -= 1.0f;
        } else {
            MgPlayerModeSet(mg, 0);
            M704PlayerMotSet(mg, 0, 0.0f, 5.0f, 0x40000001);
        }
        break;
    }
}

/* MgPlayer mode 2 (fall): the engine's PlayerModeFall with the m704 landing effects (used by the hole rescue
 * respawn). 0: airborne; on any ground (0x407F) lands into 1 (stick near center: landing pose for 10 frames)
 * or straight back to mode 0 with landing FX; in the air A / Z hip drop (mode 5) and B kick (mode 4) when allowed.
 * 1: A within the landing pose jumps (mode 1). */
void fn_1_E2EC(MGPLAYER *mg)
{
    switch (mg->subMode) {
    case 0:
        M704PlayerMotSet(mg, 3, 0.0f, 1.0f, 0);
        MgPlayerModeAttrSet(mg, 0x10);
        if (mg->actor->colGroundAttr & 0x407F) {
            f32 speed;
            Vec dir;
            dir.x = HuPadStkX[mg->padNo] / 5.6f;
            dir.y = 0.0f;
            dir.z = HuPadStkY[mg->padNo] / 5.6f;
            speed = dir.z * dir.z + (dir.x * dir.x + dir.y * dir.y);
            if (speed < 25.0f) {
                M704PlayerMotSet(mg, 4, 0.0f, 5.0f, 0);
                MgPlayerAttrSet(mg, 0x300);
                mg->timer = 10.0f;
                mg->subMode = 1;
            } else {
                MgPlayerModeSet(mg, 0);
                M704PlayerMotSet(mg, 0, 0.0f, 5.0f, 0x40000001);
                if (!(CharAttrGet(mg->charNo) & 0x10)) {
                    M704PlayerLandFx(mg);
                }
            }
        } else if (mg->motNo == 3) {
            if (!MgPlayerAttrCheck(mg, 1)
                && ((HuPadBtnDown[mg->padNo] & PAD_BUTTON_A) || (HuPadBtnDown[mg->padNo] & 0x4000))) {
                if (mg->actionFlag & 0x10) {
                    MgPlayerModeSet(mg, 5);
                }
            } else if (!MgPlayerAttrCheck(mg, 1) && (HuPadBtnDown[mg->padNo] & PAD_BUTTON_B)) {
                if (mg->actionFlag & 8) {
                    MgPlayerModeSet(mg, 4);
                }
            }
        }
        break;

    case 1:
        if (mg->timer <= 9.0f && !MgPlayerModeAttrCheck(mg, 2)) {
            MgPlayerAttrReset(mg, 0x300);
        }
        if (mg->timer > 0.0f) {
            if (!MgPlayerAttrCheck(mg, 1) && (HuPadBtnDown[mg->padNo] & PAD_BUTTON_A)) {
                if (!MgPlayerModeAttrCheck(mg, 2)) {
                    MgPlayerAttrReset(mg, 0x300);
                }
                if (mg->timer >= 6.0f && !(CharAttrGet(mg->charNo) & 0x10)) {
                    M704PlayerLandFx(mg);
                }
                MgPlayerModeSet(mg, 1);
            }
            mg->timer -= 1.0f;
        } else {
            MgPlayerModeSet(mg, 0);
            M704PlayerMotSet(mg, 0, 0.0f, 5.0f, 0x40000001);
        }
        break;
    }
}

void fn_1_E9D4(MGPLAYER *mg) { }

/* Gravity per frame squared (lbl_1_bss_260). */
void fn_1_E9D8(void)
{
    lbl_1_bss_260 = (1.0f / 60.0f) * ((1.0f / 60.0f) * lbl_1_data_1FC);
}

/* Destructor of an empty class. */
void *fn_1_EA14(void *self, s16 del)
{
    if (self) {
        if (del > 0) {
            fn_1_47CC(self);
        }
    }
    return self;
}

/* M704SCROLL::posGet (vtable slot 2). */
f32 fn_1_EA60(M704SCROLL *self)
{
    return self->pos;
}

/* M704SCROLL::radiusGet (vtable slot 5). */
f32 fn_1_EA68(M704SCROLL *self)
{
    return self->radius;
}

/* Lane constructor: source models from the game list, camera slots no * 4 + i. */
#pragma inline_max_size(64)
M704LANE *__ct__8M704LaneFsPs(M704LANE *self, s32 no, s16 *mdl)
{
    s32 i;
    s32 j;

    fn_1_4F8(&self->base, 0x68, 0, 0);
    self->base.vtbl = lbl_1_data_3D0;
    memset(&self->no, 0, sizeof(M704LANE) - (sizeof(M704BASE) + sizeof(M704PMF)));
    self->no = no;
    for (i = 0; i < 9; i++) {
        self->srcMdl[i] = (s16)mdl[i];
    }
    for (j = 0; j < 4; j++) {
        self->camNo[j] = no * 4 + j;
    }
    fn_1_EC14(self);
    return self;
}
#pragma inline_max_size(512)

/* Lane destructor. */
#pragma inline_max_size(64)
M704LANE *fn_1_EB44(M704LANE *self, s16 del)
{
    s32 i;
    s32 j;

    if (self) {
        self->base.vtbl = lbl_1_data_3D0;
        for (i = 0; i < 9; i++) {
            for (j = 0; j < 4; j++) {
                Hu3DLLightKill(self->mdl[i][j], self->light);
                Hu3DModelKill(self->mdl[i][j]);
            }
        }
        fn_1_5B0(&self->base, 0);
        if (del > 0) {
            fn_1_47CC(self);
        }
    }
    return self;
}
#pragma inline_max_size(512)

static inline s16 M704FloorMdlGet(s32 kind, s32 idx)
{
    M704GAME *game = lbl_1_bss_0.game;

    return game->floorMdl[kind][idx];
}

/* Lane setup (from the ctor): link the source models once per camera slot (models 6..8 only once), hide them and
 * show them on this lane's camera; the first copy gets the lane's sun light, the others share it. Then copy the
 * floor pattern table into layout, place the first three floor pieces and start the scroll state. */
void fn_1_EC14(M704LANE *self)
{
    s32 i;
    s32 j;
    HU3DMODEL *model;
    s32 k;
    s32 b;
    s32 s;
    s32 p;
    s32 n;
    s32 kind;
    s32 param;
    s32 idx;
    s16 mdl;
    s16 col;
    f32 pos;

    for (i = 0; i < 9; i++) {
        for (j = 0; j < 4; j++) {
            if (i >= 6 && j > 0) {
                continue;
            }
            self->mdl[i][j] = Hu3DModelLink(self->srcMdl[i]);
            Hu3DModelAttrSet(self->mdl[i][j], 1);
            Hu3DModelAttrSet(self->mdl[i][j], 0x40000002);
            Hu3DModelAttrSet(self->mdl[i][j], 0x40000001);
            Hu3DModelPosSet(self->mdl[i][j], 0.0f, 10.0f, 0.0f);
            Hu3DMotionTimeSet(self->mdl[i][j], 0.0f);
            Hu3DModelAmbSet(self->mdl[i][j], 1.0f, 1.0f, 1.0f);
            Hu3DModelLayerSet(self->mdl[i][j], 0);
            Hu3DModelCameraSet(self->mdl[i][j], 1 << self->no);
            model = &Hu3DData[self->mdl[i][j]];
            if (i == 0 && j == 0) {
                self->light = Hu3DLLightCreate(self->mdl[i][j], 2000.0f, 500.0f, 0.0f, -1.0f, 1.0f, 0.0f,
                    lbl_1_rodata_F24.r, lbl_1_rodata_F24.g, lbl_1_rodata_F24.b);
                Hu3DLLightPointSet(self->mdl[i][j], self->light, 1500.0f, 0.99f, 2);
                Hu3DLLightStaticSet(self->mdl[i][j], self->light, 1);
                self->dist = 1500.0f;
                self->unk264 = 0.99f;
                self->lightIdx = model->LLightId[self->light];
                self->lightData = &Hu3DLocalLight[self->lightIdx];
            } else {
                for (k = 0; k < 8; k++) {
                    if (model->LLightId[k] == -1) {
                        break;
                    }
                }
                if (k != 8) {
                    model->LLightId[k] = self->lightIdx;
                    model->attr |= 0x1000;
                }
            }
        }
    }
    for (b = 0; b < 11; b++) {
        for (s = 0; s < 4; s++) {
            self->layout[b][s][0] = lbl_1_rodata_E70[b].kinds[s];
            self->layout[b][s][1] = lbl_1_rodata_E70[b].unk4;
        }
    }
    for (p = 0; p < 4; p++) {
        self->piece[p].mdl = -1;
        self->piece[p].subMdl = -1;
        self->piece[p].floorMdl = -1;
        self->piece[p].colMdl = -1;
        self->piece[p].pos = 0.0f;
    }
    for (n = 0; n < 3; n++) {
        pos = -90.0f + 90.0f * n;
        kind = self->layout[0][n][0];
        param = self->layout[0][n][1];
        Hu3DModelAttrReset(self->mdl[kind][n], 1);
        Hu3DModelAttrReset(self->mdl[kind][n], 0x40000002);
        Hu3DModelRotSet(self->mdl[kind][n], 0.0f, pos, 0.0f);
        self->piece[n].mdl = self->mdl[kind][n];
        self->piece[n].subMdl = -1;
        mdl = M704FloorMdlGet(param, self->camNo[n]);
        col = self->camNo[n] + param * 16;
        Hu3DModelRotSet(mdl, 0.0f, pos, 0.0f);
        MgActorColMapMaskSet(col, 1 << self->no);
        self->piece[n].floorMdl = mdl;
        self->piece[n].colMdl = col;
        self->piece[n].pos = pos;
        self->mdlUse[kind]++;
        self->mdlUse[kind] %= 4;
        self->kindUse[param]++;
        self->kindUse[param] %= 4;
    }
    self->pieceCnt = 3;
    self->unk99 = 1;
    M704_SETSTATE(self, lbl_1_data_340);
}

/* Reset the four floor pieces of the lane. */
void fn_1_F318(M704LANE *self)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        fn_1_F360(self, i);
    }
}

/* Reset one floor piece: hide its models, rewind their motions, disable its collision and mark it empty. */
void fn_1_F360(M704LANE *self, s32 idx)
{
    if (self->piece[idx].mdl != -1) {
        Hu3DModelAttrSet(self->piece[idx].mdl, 1);
        Hu3DModelAttrSet(self->piece[idx].mdl, 0x40000002);
        Hu3DMotionTimeSet(self->piece[idx].mdl, 0.0f);
        MgActorColMapMaskSet(self->piece[idx].colMdl, 0);
        if (self->piece[idx].subMdl != -1) {
            Hu3DModelAttrSet(self->piece[idx].subMdl, 1);
            Hu3DModelAttrSet(self->piece[idx].subMdl, 0x40000002);
            Hu3DMotionTimeSet(self->piece[idx].subMdl, 0.0f);
        }
        self->piece[idx].mdl = -1;
        self->piece[idx].subMdl = -1;
        self->piece[idx].floorMdl = -1;
        self->piece[idx].colMdl = -1;
        self->piece[idx].pos = 0.0f;
    }
}

/* Scroll the lane by `dist` (negative = towards the runner). Turns the floor pieces and recycles those past -135;
 * every 90 of scroll starts the next layout row and places its floor piece, after row 3 of block 8 sets the goal.
 * Then the day light: the sun light and the ambient follow sunDist while unk99 is set; the block's floor table
 * `next` picks what happens to unk99 (0: off at sunset, 1: on at sunrise, 2: dusk tint, -1: always on). */
#pragma inline_max_size(30)
void fn_1_F4B8(M704LANE *self, f32 dist)
{
    s32 i;
    s32 row;
    s32 kind;
    s32 mdl;
    s32 param;
    s32 idx;
    s32 col;
    s32 slot;
    s32 j;
    s32 k;
    f32 pos;
    f32 c;
    f32 s;
    f32 piecePos;
    f32 day;
    f32 bright;
    f32 amb;

    if (self->goal == 1) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (self->piece[i].mdl != -1) {
            pos = self->piece[i].pos + dist;
            if (pos <= -135.0f) {
                if (self->piece[i].mdl != -1) {
                    Hu3DModelAttrSet(self->piece[i].mdl, 1);
                    Hu3DModelAttrSet(self->piece[i].mdl, 0x40000002);
                    Hu3DMotionTimeSet(self->piece[i].mdl, 0.0f);
                    MgActorColMapMaskSet(self->piece[i].colMdl, 0);
                    if (self->piece[i].subMdl != -1) {
                        Hu3DModelAttrSet(self->piece[i].subMdl, 1);
                        Hu3DModelAttrSet(self->piece[i].subMdl, 0x40000002);
                        Hu3DMotionTimeSet(self->piece[i].subMdl, 0.0f);
                    }
                    self->piece[i].mdl = -1;
                    self->piece[i].subMdl = -1;
                    self->piece[i].floorMdl = -1;
                    self->piece[i].colMdl = -1;
                    self->piece[i].pos = 0.0f;
                }
            } else {
                Hu3DModelRotSet(self->piece[i].mdl, 0.0f, pos, 0.0f);
                Hu3DModelRotSet(self->piece[i].floorMdl, 0.0f, pos, 0.0f);
                if (self->piece[i].subMdl != -1) {
                    Hu3DModelRotSet(self->piece[i].subMdl, 0.0f, pos, 0.0f);
                }
                self->piece[i].pos = pos;
            }
        }
    }
    self->sunDist += dist;
    self->rowDist += dist;
    if (self->rowDist <= -90.0f) {
        self->rowDist += 90.0f;
        if (++self->row >= 4) {
            self->block++;
            self->row = 0;
            self->sunDist = self->rowDist;
        }
        if (self->block >= 8 && self->row >= 3) {
            self->goal = 1;
            return;
        }
        row = self->row;
        kind = self->layout[self->block][row][0];
        if (kind != -1) {
            mdl = self->mdl[kind][self->mdlUse[kind]];
            param = self->layout[self->block][row][1];
            idx = self->camNo[self->kindUse[param]];
            col = idx + param * 16;
            slot = self->pieceCnt;
            piecePos = 90.0f + self->rowDist;
            Hu3DModelAttrReset(mdl, 1);
            Hu3DModelAttrReset(mdl, 0x40000002);
            Hu3DModelRotSet(mdl, 0.0f, piecePos, 0.0f);
            self->piece[slot].mdl = mdl;
            self->piece[slot].pos = piecePos;
            mdl = M704FloorMdlGet(param, idx);
            Hu3DModelRotSet(mdl, 0.0f, piecePos, 0.0f);
            MgActorColMapMaskSet(col, 1 << self->no);
            self->piece[slot].floorMdl = mdl;
            self->piece[slot].colMdl = col;
            if (kind == 7) {
                mdl = self->mdl[8][0];
                Hu3DModelAttrReset(mdl, 1);
                Hu3DModelAttrReset(mdl, 0x40000002);
                Hu3DModelRotSet(mdl, 0.0f, piecePos, 0.0f);
                self->piece[slot].subMdl = mdl;
            }
            self->pieceCnt++;
            self->pieceCnt %= 4;
            self->mdlUse[kind]++;
            self->mdlUse[kind] %= 4;
            self->kindUse[param]++;
            self->kindUse[param] %= 4;
        }
    }
    c = cos(M_PI * -self->sunDist / 180.0);
    s = sin(M_PI * -self->sunDist / 180.0);
    day = 0.25f * (1.0f + c);
    if (self->unk99 == 1) {
        Vec lightPos;
        Vec lightDir;

        lightPos.x = 2000.0f * c;
        lightPos.y = 500.0f * c;
        lightPos.z = 2000.0f * s;
        lightDir.x = c;
        lightDir.y = 0.0f;
        lightDir.z = -s;
        Hu3DLLightPosSetV(self->mdl[0][0], self->light, &lightPos, &lightDir);
        if (self->sunDist < -90.0f && self->sunDist > -270.0f) {
            bright = 0.01f;
        } else {
            bright = 0.01f + 0.98f * c;
        }
        self->lightData->brightness = bright;
        Hu3DLLightPointSet(self->mdl[0][0], self->light, self->dist, bright, 3);
    }
    if (self->unk99 == 1) {
        amb = 0.5f + 2.0f * (0.75f * day);
        for (j = 0; j < 4; j++) {
            if (self->piece[j].mdl != -1) {
                Hu3DModelAmbSet(self->piece[j].mdl, amb, amb, amb);
            }
        }
        self->amb = amb;
    }
    switch (lbl_1_rodata_E70[self->block].next) {
        case 0:
            if (self->unk99 != 0 && day <= 0.01f) {
                self->unk99 = 0;
            }
            break;
        case 1:
            if (self->unk99 == 0 && day <= 0.01f) {
                self->unk99 = 1;
            }
            break;
        case 2:
            if (self->unk99 != 0 && day >= 0.45f) {
                self->ambSave.x = self->amb;
                self->ambSave.y = self->amb;
                self->ambSave.z = self->amb;
                self->unk99 = 0;
            }
            if (self->unk99 == 0) {
                s32 cur = (self->block - 5) * 360 - (s32)self->sunDist;
                s32 max = 1440;
                s32 r = fn_1_2940(255.0f, 51.0f, cur, max);
                s32 g = fn_1_2940(255.0f, 76.5f, cur, max);
                s32 b = fn_1_2940(255.0f, 127.5f, cur, max);

                Hu3DLLightColorSet(self->mdl[0][0], self->light, r, g, b, 0xFF);
                {
                    Vec ambEnd = { 0.35f, 0.4f, 0.5f };
                    M704Vec ambCol = fn_1_2B5C(self->ambSave, ambEnd, cur, max);
                    Vec tintStart = { 1.0f, 1.0f, 1.0f };
                    Vec tintEnd = { 0.85f, 0.9f, 0.9f };
                    M704Vec tint = fn_1_2B5C(tintStart, tintEnd, cur, max);
                    for (k = 0; k < 4; k++) {
                        if (self->piece[k].mdl != -1) {
                            Hu3DModelAmbSet(self->piece[k].mdl, ambCol.x, ambCol.y, ambCol.z);
                            fn_1_4294(self->piece[k].mdl, tint.x, tint.y, tint.z);
                        }
                    }
                }
            }
            break;
        default:
            self->unk99 = 1;
            break;
    }
}
#pragma inline_max_size(512)

/* Scroll the lane towards the player by `dist`. */
void fn_1_1001C(M704LANE *self, f32 dist)
{
    fn_1_F4B8(self, -dist);
}

/* Set one obstacle slot of a lane block (called by the course while building the layout). */
#pragma dont_inline on /* fn_1_130B8 calls it out of line */
void fn_1_10050(M704LANE *self, s32 block, s32 slot, s32 layout, s32 param)
{
    self->layout[block][slot][0] = layout;
    self->layout[block][slot][1] = param;
}
#pragma dont_inline reset

/* Lane update (vtable slot 2): run the state function. */
#pragma cplusplus on
extern "C" void fn_1_1007C(M704LANE *self)
{
    if (fn_1_1A02C(&self->state)) {
        M704_RUN(self, self->state);
    }
}
#pragma cplusplus reset

/* Lane state 340: scroll by the player's run this frame (F4B8); once the winner view starts, reset every floor
 * piece and go idle (34C). */
void fn_1_100C4(M704LANE *self)
{
    f32 speed = M704PlayerSpeedGet(lbl_1_bss_0.players[self->no]);

    fn_1_F4B8(self, speed);
    if (M704WinViewGet()) {
        fn_1_F318(self);
        M704_SETSTATE(self, lbl_1_data_34C);
    }
}

void fn_1_102E0(M704LANE *self) { }

/* Scenery constructor. */
#pragma inline_max_size(64)
M704SCENERY *__ct__11M704SceneryFsPs(M704SCENERY *self, s16 no, s16 *mdl)
{
    s32 i;

    fn_1_4F8(&self->base, 0x68, 0, 0);
    self->base.vtbl = lbl_1_data_3C4;
    memset(&self->no, 0, sizeof(M704SCENERY) - 0x1C);
    self->no = (s16)no;
    for (i = 0; i < 8; i++) {
        self->srcMdl[i] = (s16)mdl[i];
    }
    fn_1_10494(self);
    return self;
}

/* Scenery setup: link every model into this lane's camera (the scrolling pairs 16000 apart), then state 358. */
void fn_1_10494(M704SCENERY *self)
{
    s16 mdl;
    s32 i;
    s32 j;
    s32 k;
    s32 l;
    s32 m;

    for (i = 0; i < 1; i++) {
        mdl = Hu3DModelLink(self->srcMdl[i]);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DMotionTimeSet(mdl, 0.0f);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DModelCameraSet(mdl, 1 << self->no);
        self->mdlA[i] = mdl;
    }
    mdl = Hu3DModelLink(self->srcMdl[1]);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DMotionTimeSet(mdl, 0.0f);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DModelCameraSet(mdl, 1 << self->no);
    self->nearMdl = mdl;
    for (j = 0; j < 2; j++) {
        mdl = Hu3DModelLink(self->srcMdl[2]);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelPosSet(mdl, -16000.0f * j, 0.0f, 0.0f);
        Hu3DMotionTimeSet(mdl, 0.0f);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DModelCameraSet(mdl, 1 << self->no);
        self->mdlB[j] = mdl;
    }
    for (k = 0; k < 2; k++) {
        mdl = Hu3DModelLink(self->srcMdl[3]);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelPosSet(mdl, -16000.0f * k, 0.0f, 0.0f);
        Hu3DMotionTimeSet(mdl, 0.0f);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DModelCameraSet(mdl, 1 << self->no);
        self->mdlC[k] = mdl;
    }
    for (l = 0; l < 2; l++) {
        mdl = Hu3DModelLink(self->srcMdl[4]);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelPosSet(mdl, -16000.0f * l, 0.0f, 0.0f);
        Hu3DMotionTimeSet(mdl, 0.0f);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DModelCameraSet(mdl, 1 << self->no);
        self->mdlD[l] = mdl;
    }
    for (m = 0; m < 2; m++) {
        mdl = Hu3DModelLink(self->srcMdl[5]);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelPosSet(mdl, -16000.0f * m, 0.0f, 0.0f);
        Hu3DMotionTimeSet(mdl, 0.0f);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DModelCameraSet(mdl, 1 << self->no);
        self->mdlE[m] = mdl;
    }
    mdl = Hu3DModelLink(self->srcMdl[6]);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DMotionTimeSet(mdl, 0.0f);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DModelCameraSet(mdl, 1 << self->no);
    self->farMdl2 = mdl;
    mdl = Hu3DModelLink(self->srcMdl[7]);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DMotionTimeSet(mdl, 0.0f);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DModelCameraSet(mdl, 1 << self->no);
    self->farMdl = mdl;
    M704_SETSTATE(self, lbl_1_data_358);
}

#pragma inline_max_size(512)

/* Scenery destructor. */
#pragma inline_max_size(64)
M704SCENERY *fn_1_10398(M704SCENERY *self, s16 del)
{
    s32 i;
    s32 j;

    if (self) {
        self->base.vtbl = lbl_1_data_3C4;
        for (i = 0; i < 1; i++) {
            Hu3DModelKill(self->mdlA[i]);
        }
        Hu3DModelKill(self->nearMdl);
        for (j = 0; j < 2; j++) {
            Hu3DModelKill(self->mdlB[j]);
            Hu3DModelKill(self->mdlC[j]);
            Hu3DModelKill(self->mdlD[j]);
            Hu3DModelKill(self->mdlE[j]);
        }
        Hu3DModelKill(self->farMdl2);
        fn_1_5B0(&self->base, 0);
        if (del > 0) {
            fn_1_47CC(self);
        }
    }
    return self;
}
#pragma inline_max_size(512)

/* Scenery scroll by `dist` (negative when the player runs, see fn_1_10E70): move the main pieces, spin, and
 * scroll / wrap the side piece pairs; past pos.y -2233 the near set replaces the far one. */
void fn_1_10A30(M704SCENERY *self, f32 dist)
{
    f32 rise;
    f32 step;
    s32 a;
    s32 i;
    s32 j;
    s32 k;
    s32 m;

    rise = 500.0f * dist / 360.0f;
    self->pos.y += rise;
    self->rot.x -= dist;
    fn_1_367C(&self->rot.x);
    self->rot.y -= 0.2f * dist;
    fn_1_367C(&self->rot.y);
    for (a = 0; a < 1; a++) {
        Hu3DModelPosSetV(self->mdlA[a], &self->pos);
    }
    if (self->pos.y < -2233.0f) {
        Hu3DModelPosSetV(self->nearMdl, &self->pos);
        Hu3DModelAttrReset(self->nearMdl, 1);
        Hu3DModelAttrSet(self->farMdl, 1);
        Hu3DModelPosSetV(self->farMdl2, &self->pos);
        Hu3DModelAttrReset(self->farMdl2, 1);
        for (i = 0; i < 2; i++) {
            Hu3DModelAttrSet(self->mdlB[i], 1);
            Hu3DModelAttrSet(self->mdlC[i], 1);
            Hu3DModelAttrSet(self->mdlD[i], 1);
            Hu3DModelAttrSet(self->mdlE[i], 1);
        }
    } else {
        Vec p;

        for (j = 0; j < 2; j++) {
            Hu3DModelAttrReset(self->mdlB[j], 1);
            Hu3DModelAttrReset(self->mdlC[j], 1);
            Hu3DModelAttrReset(self->mdlD[j], 1);
            Hu3DModelAttrReset(self->mdlE[j], 1);
        }
        p = self->pos;
        step = 8000.0f * dist / 360.0f;
        self->posC -= step;
        if (self->posC >= 16000.0f) {
            self->posC -= 16000.0f;
        }
        p.x = self->posC;
        for (k = 0; k < 2; k++) {
            Hu3DModelPosSetV(self->mdlB[k], &p);
            Hu3DModelPosSetV(self->mdlC[k], &p);
            p.x -= 16000.0f;
        }
        step = 8000.0f * dist / 360.0f;
        self->posD -= step;
        if (self->posD >= 16000.0f) {
            self->posD -= 16000.0f;
        }
        p.x = self->posD;
        for (m = 0; m < 2; m++) {
            Hu3DModelPosSetV(self->mdlD[m], &p);
            Hu3DModelPosSetV(self->mdlE[m], &p);
            p.x -= 16000.0f;
        }
        step = 8000.0f * dist / 360.0f;
        self->farPos -= step;
        if (self->farPos >= 16000.0f) {
            self->farPos -= 16000.0f;
        }
        p.x = self->farPos;
        p.x = self->farPos;
        Hu3DModelPosSetV(self->farMdl, &p);
        Hu3DModelAttrReset(self->farMdl, 1);
        Hu3DModelAttrSet(self->nearMdl, 1);
        Hu3DModelAttrSet(self->farMdl2, 1);
    }
}

/* Scroll the scenery towards the player by `dist`. */
void fn_1_10E70(M704SCENERY *self, f32 dist)
{
    fn_1_10A30(self, -dist);
}

/* Scenery update (vtable slot 2). */
#pragma cplusplus on
extern "C" void fn_1_10EA4(M704SCENERY *self)
{
    if (fn_1_1A02C(&self->state)) {
        M704_RUN(self, self->state);
    }
}
#pragma cplusplus reset

/* Scenery: scroll with the runner until the lane reaches the goal. */
void fn_1_10EEC(M704SCENERY *self)
{
    f32 speed = M704PlayerSpeedGet(lbl_1_bss_0.players[self->no]);

    fn_1_10A30(self, speed);
    if (M704LaneGoalGet(lbl_1_bss_0.lanes[self->no]) == 1) {
        M704_SETSTATE(self, lbl_1_data_364);
    }
}

/* Scenery: once the end split screen animation runs, move the far piece next to the scenery and go idle. */
void fn_1_10FE0(M704SCENERY *self)
{
    M704GAME *game = lbl_1_bss_0.game;

    if (game->winView) {
        Hu3DModelPosSet(self->farMdl2, self->pos.x - 200.0f, 1400.0f + self->pos.y, self->pos.z);
        M704_SETSTATE(self, lbl_1_data_370);
    }
}

void fn_1_11094(M704SCENERY *self) { }

/* Drum constructor. */
#pragma inline_max_size(64)
M704DRUM *__ct__8M704DrumFsPs(M704DRUM *self, s16 no, s16 *mdl)
{
    s32 i;

    fn_1_4F8(&self->base, 0x69, 0, 0);
    self->base.vtbl = lbl_1_data_3B8;
    memset(&self->no, 0, sizeof(M704DRUM) - (sizeof(M704BASE) + sizeof(M704PMF)));
    self->no = (s16)no;
    for (i = 0; i < 1; i++) {
        self->srcMdl[i] = (s16)mdl[i];
    }
    fn_1_111DC(self);
    return self;
}
#pragma inline_max_size(512)

/* Drum destructor. */
#pragma inline_max_size(64)
M704DRUM *fn_1_1114C(M704DRUM *self, s16 del)
{
    s32 i;

    if (self) {
        self->base.vtbl = lbl_1_data_3B8;
        for (i = 0; i < 1; i++) {
            Hu3DModelKill(self->mdl[i]);
        }
        fn_1_5B0(&self->base, 0);
        if (del > 0) {
            fn_1_47CC(self);
        }
    }
    return self;
}
#pragma inline_max_size(512)

/* Drum setup: link the drum model into this lane's camera, then wait in state 37C. */
void fn_1_111DC(M704DRUM *self)
{
    s32 i;

    for (i = 0; i < 1; i++) {
        self->mdl[i] = Hu3DModelLink(self->srcMdl[i]);
        Hu3DModelAttrSet(self->mdl[i], 1);
        Hu3DModelAttrSet(self->mdl[i], 0x40000002);
        Hu3DModelAttrSet(self->mdl[i], 0x40000001);
        Hu3DModelPosSet(self->mdl[i], 0.0f, 0.0f, 0.0f);
        Hu3DMotionTimeSet(self->mdl[i], 0.0f);
        Hu3DModelLayerSet(self->mdl[i], 0);
        Hu3DModelCameraSet(self->mdl[i], 1 << self->no);
    }
    M704_SETSTATE(self, lbl_1_data_37C);
}

/* Turn the drum forwards / backwards by `dist`. */
void fn_1_1133C(M704DRUM *self, f32 dist)
{
    self->rot += dist;
    fn_1_367C(&self->rot);
}

void fn_1_11380(M704DRUM *self, f32 dist)
{
    self->rot += -dist;
    fn_1_367C(&self->rot);
}

/* Drum: show the model at rotation rot and start turning. */
void fn_1_113C8(M704DRUM *self, f32 rot)
{
    Hu3DModelAttrReset(self->mdl[0], 1);
    Hu3DModelAttrReset(self->mdl[0], 0x40000002);
    Hu3DModelRotSet(self->mdl[0], 0.0f, rot, 0.0f);
    self->rot = rot;
    M704_SETSTATE(self, lbl_1_data_388);
}

/* Drum update (vtable slot 2). */
#pragma cplusplus on
extern "C" void fn_1_11480(M704DRUM *self)
{
    if (fn_1_1A02C(&self->state)) {
        M704_RUN(self, self->state);
    }
}
#pragma cplusplus reset

/* Drum: turn with the distance run; once the lane reached the goal switch to the end state. */
void fn_1_114C8(M704DRUM *self)
{
    f32 speed = M704PlayerSpeedGet(lbl_1_bss_0.players[self->no]);
    f32 rot;

    self->rot += speed;
    fn_1_367C(&self->rot);
    rot = self->rot;
    Hu3DModelRotSet(self->mdl[0], 0.0f, rot, 0.0f);
    if (M704LaneGoalGet(lbl_1_bss_0.lanes[self->no])) {
        M704_SETSTATE(self, lbl_1_data_394);
    }
}

/* Drum: when the end split screen animation starts, show the model unturned and switch to the end state. */
void fn_1_115FC(M704DRUM *self)
{
    M704GAME *game = lbl_1_bss_0.game;

    if (game->winView) {
        Hu3DModelAttrReset(self->mdl[0], 1);
        Hu3DModelAttrReset(self->mdl[0], 0x40000002);
        Hu3DModelRotSet(self->mdl[0], 0.0f, 0.0f, 0.0f);
        M704_SETSTATE(self, lbl_1_data_3A0);
    }
}

/* Drum state: wait until the lane's runner reached the goal, then stop turning. */
void fn_1_116C4(M704DRUM *self)
{
    M704LANE *lane = lbl_1_bss_0.lanes[self->no];

    if (lane->goal) {
        M704_SETSTATE(self, lbl_1_data_3AC);
    }
}

static inline ANIMDATA *M704AnimGet(s32 i)
{
    M704GAME *game = lbl_1_bss_0.game;

    return game->anim[i];
}

/* Dust particle object constructor: particle model in the player's camera, hook fn_1_11F70. */
#pragma inline_max_size(64)
M704DUST *fn_1_11734(M704DUST *self, s16 no)
{
    fn_1_4F8(&self->base, 0x6C, 0, 0);
    self->base.vtbl = lbl_1_data_3EC;
    memset(&self->anim, 0, sizeof(M704DUST) - sizeof(M704BASE));
    self->no = no;
    self->anim = M704AnimGet(1);
    self->mdl = Hu3DParticleCreate(self->anim, 0xC);
    self->particle = Hu3DData[self->mdl].hookData;
    self->particle->work = self;
    Hu3DParticleBlendModeSet(self->mdl, 0);
    Hu3DModelLayerSet(self->mdl, 4);
    Hu3DModelCameraSet(self->mdl, 1 << self->no);
    Hu3DParticleScaleSet(self->mdl, 0.0f);
    Hu3DParticleTPLvlSet(self->mdl, 0.0f);
    Hu3DParticleHookSet(self->mdl, fn_1_11F70);
    return self;
}
#pragma inline_max_size(512)

#pragma inline_max_size(64)
/* Dust destructor. */
M704DUST *fn_1_1186C(M704DUST *self, s16 del)
{
    if (self) {
        self->base.vtbl = lbl_1_data_3EC;
        self->particle->work = NULL;
        Hu3DModelKill(self->mdl);
        fn_1_5B0(&self->base, 0);
        if (del > 0) {
            fn_1_47CC(self);
        }
    }
    return self;
}
#pragma inline_max_size(512)

/* Emit a ring of dust at pos: every particle gets a direction 30 degrees further round, a random outward speed
 * and a fade rate of 8..11 per frame. */
void fn_1_118E4(M704DUST *self, Vec pos)
{
    HU3D_PARTICLE_DATA *end;
    s32 i;
    HU3D_PARTICLE_DATA *d;
    f32 r;

    Hu3DModelPosSetV(self->mdl, &pos);
    Hu3DParticleScaleSet(self->mdl, 0.0f);
    Hu3DParticleTPLvlSet(self->mdl, 0.0f);
    self->unk1C = pos.x;
    end = self->particle->data + self->particle->maxCnt;
    i = 0;
    for (d = self->particle->data; d != end; d++, i++) {
        r = 6.0f + 6.0f * frandf();
        d->vel.x = r * sin(M_PI * (30.0f * i) / 180.0);
        d->vel.y = 2.0f;
        d->vel.z = r * cos(M_PI * (30.0f * i) / 180.0);
        r = 20.0f + 20.0f * frandf();
        d->pos.x = 20.0 * sin(M_PI * (30.0f * i) / 180.0);
        d->pos.y = 10.0f;
        d->pos.z = 20.0 * cos(M_PI * (30.0f * i) / 180.0);
        d->scale = r;
        d->speedDecay = 0.01 * (20.0f * frandf());
        d->scaleBase = r;
        d->parManId = -(frandmod(4) + 8);
        d->color.r = 0xFF;
        d->color.g = 0xFF;
        d->color.b = 0xFF;
        d->color.a = 0xFF;
    }
}

/* Older dust update (unreferenced, the vtable uses fn_1_11DBC): drift the live particles with the player's run. */
void fn_1_11C18(M704DUST *self)
{
    f32 angle;
    f32 dx;
    f32 dz;
    HU3D_PARTICLE_DATA *end;
    HU3D_PARTICLE_DATA *d;

    angle = 1.5f * M704PlayerSpeedGet(lbl_1_bss_0.players[self->no]);
    dx = self->unk1C + self->unk1C * -cos(M_PI * angle / 180.0);
    dz = 0.3f * (self->unk1C * -sin(M_PI * angle / 180.0));
    end = self->particle->data + self->particle->maxCnt;
    for (d = self->particle->data; d != end; d++) {
        if (d->scale <= 0.0f) {
            continue;
        }
        d->pos.x -= dx;
        d->pos.z += dz;
    }
}

/* Dust update (vtable slot 2): while the particle model is active (dataCnt >= 0), drift the live particles with
 * the player's run (unk1C is the x where they were emitted). */
void fn_1_11DBC(M704DUST *self)
{
    f32 angle;
    f32 dz;
    f32 dx;
    HU3D_PARTICLE_DATA *end;
    HU3D_PARTICLE_DATA *d;

    if (self->particle->dataCnt >= 0) {
        angle = 1.5f * M704PlayerSpeedGet(lbl_1_bss_0.players[self->no]);
        dx = self->unk1C + self->unk1C * -cos(M_PI * angle / 180.0);
        dz = 0.3f * (self->unk1C * -sin(M_PI * angle / 180.0));
        end = self->particle->data + self->particle->maxCnt;
        for (d = self->particle->data; d != end; d++) {
            if (d->scale <= 0.0f) {
                continue;
            }
            d->pos.x -= dx;
            d->pos.z += dz;
        }
    }
}

/* Dust particle hook: slow down, fall (speedDecay is the per frame gravity here), fade by parManId per frame,
 * grow. Hides the particle model (dataCnt -1) once no particle is alive. */
void fn_1_11F70(HU3DMODEL *model, HU3D_PARTICLE *p, Mtx mtx)
{
    HU3D_PARTICLE_DATA *d;
    s16 c;
    s32 alive;
    HU3D_PARTICLE_DATA *end = p->data + p->maxCnt;
    p->count == 0; /* dead test left in the original (cntlzw with an unused result) */

    alive = 0;
    for (d = p->data; d != end; d++) {
        if (d->scale <= 0.0f) {
            continue;
        }
        d->vel.x *= 0.85f;
        d->vel.y *= 0.85f;
        d->vel.z *= 0.85f;
        PSVECAdd(&d->vel, &d->pos, &d->pos);
        d->vel.y += d->speedDecay;
        c = d->color.a + d->parManId;
        if (c < 1) {
            d->scale = 0.0f;
        }
        d->color.a = c;
        if (d->scale) {
            d->scale = d->scaleBase;
            d->scaleBase += 1.0f;
            if (d->scaleBase <= 0.01f) {
                d->scale = 0.0f;
            }
        }
        alive++;
    }
    if (alive == 0) {
        p->dataCnt = -1;
    } else {
        p->dataCnt = 0;
    }
    DCStoreRangeNoSync(p->data, p->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* Splash particle object constructor: particle model in the player's camera, hook fn_1_12750. */
#pragma inline_max_size(64)
M704SPLASH *fn_1_1211C(M704SPLASH *self, s16 no)
{
    fn_1_4F8(&self->base, 0x6C, 0, 0);
    self->base.vtbl = lbl_1_data_3E0;
    memset(&self->anim, 0, sizeof(M704SPLASH) - sizeof(M704BASE));
    self->no = no;
    self->anim = M704AnimGet(0);
    self->mdl = Hu3DParticleCreate(self->anim, 0x40);
    self->particle = Hu3DData[self->mdl].hookData;
    self->particle->work = self;
    Hu3DParticleBlendModeSet(self->mdl, 1);
    Hu3DModelPosSet(self->mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelLayerSet(self->mdl, 4);
    Hu3DModelCameraSet(self->mdl, 1 << self->no);
    Hu3DParticleScaleSet(self->mdl, 0.0f);
    Hu3DParticleTPLvlSet(self->mdl, 0.0f);
    Hu3DParticleHookSet(self->mdl, fn_1_12750);
    return self;
}
#pragma inline_max_size(512)

#pragma inline_max_size(64)
/* Splash destructor. */
M704SPLASH *fn_1_12280(M704SPLASH *self, s16 del)
{
    if (self) {
        self->base.vtbl = lbl_1_data_3E0;
        self->particle->work = NULL;
        Hu3DModelKill(self->mdl);
        fn_1_5B0(&self->base, 0);
        if (del > 0) {
            fn_1_47CC(self);
        }
    }
    return self;
}
#pragma inline_max_size(512)

/* Splash: emit one particle at pos with velocity vel into the next slot of the ring. */
void fn_1_122F8(M704SPLASH *self, Vec *pos, Vec *vel)
{
    HU3D_PARTICLE_DATA *end = self->particle->data + self->particle->maxCnt;
    HU3D_PARTICLE_DATA *d = self->particle->data;
    s32 i;

    for (i = self->idx; i > 0; i--) {
        d++;
    }
    d->pos.x = pos->x;
    d->pos.y = pos->y;
    d->pos.z = pos->z;
    d->vel.x = vel->x;
    d->vel.y = vel->y;
    d->vel.z = vel->z;
    d->scale = 30.0f + 10.0f * frandf();
    d->color.r = 0x80;
    d->color.g = 0x80;
    d->color.b = 0x80;
    d->color.a = 0xFF;
    d->speedDecay = pos->x;
    d->scaleBase = d->scale;
    self->idx++;
    self->idx %= self->particle->maxCnt;
}

/* Older splash update (unreferenced, the vtable uses fn_1_125B8): drift each live particle with the player's run
 * (speedDecay holds the x where it was emitted). */
void fn_1_12420(M704SPLASH *self)
{
    HU3D_PARTICLE_DATA *d;
    f32 angle;
    f32 dx;
    f32 dz;
    HU3D_PARTICLE_DATA *end;

    angle = M704PlayerSpeedGet(lbl_1_bss_0.players[self->no]);
    end = self->particle->data + self->particle->maxCnt;
    for (d = self->particle->data; d != end; d++) {
        if (d->scale <= 0.0f) {
            continue;
        }
        dx = d->speedDecay + d->speedDecay * -cos(M_PI * angle / 180.0);
        dz = 0.3f * (d->speedDecay * -sin(M_PI * angle / 180.0));
        d->pos.x -= dx;
        d->pos.z += dz;
    }
}

/* Splash update (vtable slot 2): same drift as fn_1_12420. */
void fn_1_125B8(M704SPLASH *self)
{
    HU3D_PARTICLE_DATA *d;
    f32 angle;
    f32 dz;
    f32 dx;
    HU3D_PARTICLE_DATA *end;

    angle = M704PlayerSpeedGet(lbl_1_bss_0.players[self->no]);
    end = self->particle->data + self->particle->maxCnt;
    for (d = self->particle->data; d != end; d++) {
        if (d->scale <= 0.0f) {
            continue;
        }
        dx = d->speedDecay + d->speedDecay * -cos(M_PI * angle / 180.0);
        dz = 0.3f * (d->speedDecay * -sin(M_PI * angle / 180.0));
        d->pos.x -= dx;
        d->pos.z += dz;
    }
}

/* Splash particle colour ramp: start colour, end colour and fade speed. */
typedef struct M704Ramp_s {
    /* 0x00 */ u8 from[4];
    /* 0x04 */ u8 to[4];
    /* 0x08 */ f32 rate;
} M704RAMP; /* size 0xC */

/* Splash particle hook: slow down, move, fade the colour toward the ramp end and the alpha out, grow. */
void fn_1_12750(HU3DMODEL *model, HU3D_PARTICLE *p, Mtx mtx)
{
    static const M704RAMP ramp = { { 128, 128, 128, 255 }, { 64, 32, 0, 255 }, 0.02f };
    HU3D_PARTICLE_DATA *d;
    s16 c;
    HU3D_PARTICLE_DATA *q;
    HU3D_PARTICLE_DATA *end = p->data + p->maxCnt;

    if (p->count == 0) {
        for (q = p->data; q != end; q++) {
            q->scale = 0.0f;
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
        c = d->color.r + ramp.rate * (ramp.to[0] - ramp.from[0]);
        if (c < 0) {
            c = 0;
        } else if (c > 255) {
            c = 255;
        }
        d->color.r = c;
        c = d->color.g + ramp.rate * (ramp.to[1] - ramp.from[1]);
        if (c < 0) {
            c = 0;
        } else if (c > 255) {
            c = 255;
        }
        d->color.g = c;
        c = d->color.b + ramp.rate * (ramp.to[2] - ramp.from[2]);
        if (c < 0) {
            c = 0;
        } else if (c > 255) {
            c = 255;
        }
        d->color.b = c;
        c = d->color.a - 5.0;
        if (c < 1) {
            d->scale = 0.0f;
        }
        d->color.a = c;
        if (d->scale) {
            d->scale = d->scaleBase;
            d->scaleBase += 1.0f;
            if (d->scaleBase <= 0.01f) {
                d->scale = 0.0f;
            }
        }
    }
    DCStoreRangeNoSync(p->data, p->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

static inline s16 M704GameMdlGet(s32 i)
{
    M704GAME *game = lbl_1_bss_0.game;

    return game->base.obj->mdlId[i];
}

/* Course constructor. */
#pragma inline_max_size(64)
M704COURSE *__ct__10M704CourseFv(M704COURSE *self)
{
    fn_1_4F8(&self->base, 0x6A, 0, 0);
    self->base.vtbl = lbl_1_data_5A8;
    memset(self->ent, 0, sizeof(M704COURSE) - (sizeof(M704BASE) + sizeof(M704PMF)));
    fn_1_12C94(self);
    return self;
}
#pragma inline_max_size(512)

/* Course destructor: clear the obstacles, then kill the lane side and mark models. */
#pragma inline_max_size(64)
M704COURSE *fn_1_12B94(M704COURSE *self, s16 del)
{
    s32 i;
    s32 j;

    if (self) {
        self->base.vtbl = lbl_1_data_5A8;
        fn_1_133E8(self);
        for (i = 0; i < 4; i++) {
            for (j = 0; j < 6; j++) {
                Hu3DLLightKill(self->lane[i].sideMdl[j], self->lane[i].sideLight[j]);
                Hu3DModelKill(self->lane[i].sideMdl[j]);
                Hu3DModelKill(self->lane[i].markMdl[j]);
            }
        }
        fn_1_5B0(&self->base, 0);
        if (del > 0) {
            fn_1_47CC(self);
        }
    }
    return self;
}
#pragma inline_max_size(512)

/* Build the obstacle layouts of every block. */
/* Course setup: per lane six side models (lane 0's first one owns the light, the others share it through a
 * free LLightId slot), four marks, the obstacle id pools (counts lbl_1_rodata_14C0), the layouts; state 474. */
void fn_1_12C94(M704COURSE *self)
{
    s16 src;
    s16 mdl;
    HU3DMODEL *model;
    s16 light;
    s16 lightNo;
    s32 lane;
    s32 k;
    s32 i;
    s32 markLane;
    s32 mark;
    s32 poolLane;
    s32 kind;
    s32 n;

    src = M704GameMdlGet(20);
    for (lane = 0; lane < 4; lane++) {
        for (i = 0; i < 6; i++) {
            mdl = Hu3DModelLink(src);
            Hu3DModelAttrSet(mdl, 1);
            Hu3DModelAttrSet(mdl, 0x40000002);
            Hu3DModelLayerSet(mdl, 3);
            Hu3DModelCameraSet(mdl, 1 << lane);
            model = &Hu3DData[mdl];
            if (lane == 0 && i == 0) {
                light = Hu3DLLightCreate(mdl, 2000.0f, 500.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0xC0, 0xC0, 0xC0);
                Hu3DLLightInfinitytSet(mdl, light);
                Hu3DLLightStaticSet(mdl, light, 1);
                self->lane[lane].sideLight[i] = light;
                lightNo = model->LLightId[light];
            } else {
                for (k = 0; k < 8; k++) {
                    if (model->LLightId[k] == -1) {
                        break;
                    }
                }
                if (k < 8) {
                    model->LLightId[k] = lightNo;
                    model->attr |= 0x1000;
                    self->lane[lane].sideLight[i] = k;
                }
            }
            self->lane[lane].sideMdl[i] = mdl;
        }
    }
    src = M704GameMdlGet(21);
    for (markLane = 0; markLane < 4; markLane++) {
        for (mark = 0; mark < 4; mark++) {
            mdl = Hu3DModelLink(src);
            Hu3DModelAttrSet(mdl, 1);
            Hu3DModelAttrSet(mdl, 0x40000002);
            Hu3DModelLayerSet(mdl, 3);
            Hu3DModelCameraSet(mdl, 1 << markLane);
            self->lane[markLane].markNo[mark] = markLane * 4 + mark;
            self->lane[markLane].markMdl[mark] = mdl;
        }
    }
    {
        s32 count[3] = { 4, 2, 6 };

        for (poolLane = 0; poolLane < 4; poolLane++) {
            for (kind = 0; kind < 3; kind++) {
                self->lane[poolLane].poolCnt[kind] = count[kind];
                for (n = 0; n < count[kind]; n++) {
                    self->lane[poolLane].pool[kind][n] = poolLane * count[kind] + n;
                }
            }
        }
    }
    fn_1_13070(self);
    M704_SETSTATE(self, lbl_1_data_474);
}

void fn_1_13070(M704COURSE *self)
{
    s32 i;

    for (i = 0; i < 11; i++) {
        fn_1_130B8(self, i);
    }
}

/* Append layout `layout` (lbl_1_data_3F8) to the course entries. Kind 1 is turned into kind 2 at a fixed
 * offset, kinds 2 and 3 get a random offset down the lane, kind 6 marks lane blocks at its distance / 90. */
void fn_1_130B8(M704COURSE *self, s32 layout)
{
    M704LAYOUT *src;
    M704COURSEENT *dst;
    M704LAYOUTENT *ent;
    s32 i;
    s32 j;
    s32 block;

    if (self->entCount >= 225) {
        return;
    }
    src = &lbl_1_data_3F8[layout];
    dst = &self->ent[self->entCount];
    if (src->ent == 0 || src->count <= 0) {
        return;
    }
    for (i = 0; i < src->count; i++) {
        ent = (M704LAYOUTENT *)&src->ent[i];
        dst->layout = layout;
        dst->kind = ent->kind;
        dst->dist = ent->dist;
        dst->param = ent->param;
        dst->ofs.x = dst->ofs.y = dst->ofs.z = 0.0f;
        switch (ent->kind) {
            case 0:
                break;
            case 4:
                break;
            case 1:
                dst->kind = 2;
                dst->ofs.x = 0.0f;
                dst->ofs.y = 0.0f;
                dst->ofs.z = 1040.0f;
                break;
            case 2:
                dst->ofs.x = 0.0f;
                dst->ofs.y = 0.0f;
                dst->ofs.z = -(800.0f + 480.0f * frandf());
                break;
            case 3:
                dst->ofs.x = 0.0f;
                dst->ofs.y = 0.0f;
                dst->ofs.z = -(800.0f + 480.0f * frandf());
                break;
            case 6:
                block = fabs((s32)ent->dist / 90);
                for (j = 0; j < 4; j++) {
                    fn_1_10050(lbl_1_bss_0.lanes[j], layout, block, 5, 1);
                }
            case 5: /* MATCH HACK */
                ent->kind;
        }
        self->entCount++;
        dst++;
    }
}

/* Find the next free obstacle slot of a lane, starting at the last one found. */
s32 fn_1_1336C(M704COURSE *self, s32 lane)
{
    s16 i = self->lane[lane].nextSlot;

    while (self->lane[lane].slot[i].obj) {
        i++;
        i %= 16;
    }
    self->lane[lane].nextSlot = i;
    return i;
}

/* Delete every obstacle of every lane (dtor by slot kind: 2 A, 3 B, 4 C, 5/6 D) and clear the slots. */
void fn_1_133E8(M704COURSE *self)
{
    s32 i;
    s32 j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 16; j++) {
            if (self->lane[i].slot[j].obj == 0) {
                continue;
            }
            switch (self->lane[i].slot[j].kind) {
                case 2:
                    fn_1_144B8((M704OBSTA *)self->lane[i].slot[j].obj, 1);
                    break;
                case 3:
                    fn_1_1533C((M704OBSTB *)self->lane[i].slot[j].obj, 1);
                    break;
                case 4:
                    fn_1_16328((M704OBSTC *)self->lane[i].slot[j].obj, 1);
                    break;
                case 5:
                case 6:
                    fn_1_16E7C((M704OBSTD *)self->lane[i].slot[j].obj, 1);
                    break;
            }
            self->lane[i].slot[j].obj = NULL;
            self->lane[i].slot[j].kind = 0;
        }
    }
}

/* Occupy / free an obstacle slot. */
void fn_1_1354C(M704COURSE *self, s32 lane, s32 slot, s32 kind, void *obj)
{
    if (lane < 0 || lane >= 4) {
        return;
    }
    if (slot < 0 || slot >= 16) {
        return;
    }
    self->lane[lane].slot[slot].obj = obj;
    self->lane[lane].slot[slot].kind = kind;
}

void fn_1_135A4(M704COURSE *self, s32 lane, s32 slot)
{
    if (lane < 0 || lane >= 4) {
        return;
    }
    if (slot < 0 || slot >= 16) {
        return;
    }
    self->lane[lane].slot[slot].obj = NULL;
    self->lane[lane].slot[slot].kind = 0;
}

/* Find the obstacle C (slot kind 4) of a lane whose collision model is `colMdl`, NULL if none. */
M704OBSTC *fn_1_13600(M704COURSE *self, s32 lane, s32 colMdl)
{
    s32 want = colMdl;
    M704SLOT *slot = self->lane[lane].slot;
    M704OBSTC *obj;
    M704OBSTC *found = NULL;
    s32 i;
    s16 mdl;

    for (i = 0; i < 16; i++, slot++) {
        if (slot->obj == 0) {
            continue;
        }
        if (slot->kind != 4) {
            continue;
        }
        obj = slot->obj;
        mdl = obj->colMdl;
        if (want == mdl) {
            found = self->lane[lane].slot[i].obj;
            break;
        }
    }
    return found;
}

#pragma cplusplus on
/* C++ view of an obstacle for its virtual class scroll (primary vtable slot 9, after update at slot 2 and the
 * M704SCROLL part's slots 3..8). */
class M704ObstV {
public:
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 vtable */
    virtual void update() = 0;
    virtual void slot3() = 0;
    virtual void slot4() = 0;
    virtual void slot5() = 0;
    virtual void slot6() = 0;
    virtual void slot7() = 0;
    virtual void slot8() = 0;
    virtual void scroll(f32 dist) = 0;
};
#define M704_OBST_SCROLL(o, dist) ((M704ObstV *)(o))->scroll(dist)

/* Scroll every obstacle of a lane back by `dist` (kinds 2..6; the treadmill, see fn_1_7B98). */
extern "C" void fn_1_136A0(M704COURSE *self, s32 lane, f32 dist)
{
    M704SLOT *slot = self->lane[lane].slot;
    s32 i;

    for (i = 0; i < 16; i++, slot++) {
        if (slot->obj == 0) {
            continue;
        }
        switch (slot->kind) {
            case 2:
                M704_OBST_SCROLL(slot->obj, dist);
                break;
            case 3:
                M704_OBST_SCROLL(slot->obj, dist);
                break;
            case 4:
                M704_OBST_SCROLL(slot->obj, dist);
                break;
            case 5:
            case 6:
                M704_OBST_SCROLL(slot->obj, dist);
                break;
        }
    }
}
#pragma cplusplus reset

/* Course update (vtable slot 2). */
#pragma cplusplus on
extern "C" void fn_1_137B0(M704COURSE *self)
{
    if (fn_1_1A02C(&self->state)) {
        M704_RUN(self, self->state);
    }
}
#pragma cplusplus reset

static inline s32 M704LaneBlockGet(M704LANE *lane)
{
    return lane->block;
}

static inline f32 M704LaneSunDistGet(M704LANE *lane)
{
    return lane->sunDist;
}

/* Course state 474 (spawn): per lane, walk the course entries of the lane's current block whose distance the
 * lane has reached (entries within 30 of the block scroll). Only the first such entry per frame is spawned,
 * later ones in the same frame are skipped. Kinds: 2 obstacle A, 3 B, 4 C (wall, mark models), 5 / 6 D
 * (parts from the id pools). Leaves for state 49C when MgSeq reaches mode 6. */
#pragma cplusplus on
/* C++ views of the obstacle classes for the new-expressions below (constructors __ct__9M704Obst*, see above). */
struct M704ObstA {
    M704OBSTA base;
    M704ObstA(s32 lane, s32 slot, s32 mdl, Vec pos);
};

struct M704ObstB {
    M704OBSTB base;
    M704ObstB(s32 lane, s32 slot, s32 mdl, s32 param, Vec pos);
};

struct M704ObstC {
    M704OBSTC base;
    M704ObstC(s32 lane, s32 slot, s32 mdl, s32 idx, Vec pos);
};

struct M704ObstD {
    M704OBSTD base;
    M704ObstD(s32 lane, s32 slot, s32 *mdl, s32 *shdMdl, s32 *colMdl, s32 kind, f32 pos);
};

static inline void M704CourseStateSet(M704COURSE *self, M704PMF state)
{
    self->state = state;
}

extern "C" void fn_1_137F8(M704COURSE *self)
{
    s32 i;
    M704LANE *lane;
    M704COURSEENT *ent;
    s32 block;
    f32 dist;
    u8 spawned;
    f32 diff;

    for (i = 0; i < 4; i++) {
        if (self->lane[i].entIdx >= self->entCount) {
            continue;
        }
        lane = lbl_1_bss_0.lanes[i];
        ent = &self->ent[self->lane[i].entIdx];
        block = M704LaneBlockGet(lane);
        dist = M704LaneSunDistGet(lane);
        spawned = 0;
        while (block == ent->layout && dist <= ent->dist && self->lane[i].entIdx < self->entCount) {
            diff = ent->dist - dist;
            if (fabsf(diff) > 30.0f) {
                break;
            }
            if (spawned) {
                ent++;
                self->lane[i].entIdx++;
                continue;
            }
            switch (ent->kind) {
                case 2: {
                    s32 slot = fn_1_1336C(self, i);
                    s32 idx = self->lane[i].sideNext;
                    s32 mdl = self->lane[i].sideMdl[idx];
                    M704OBSTA *obst;

                    idx++;
                    idx %= 6;
                    self->lane[i].sideNext = idx;
                    obst = (M704OBSTA *)new M704ObstA(i, slot, mdl, ent->ofs);
                    fn_1_1354C(self, i, slot, 2, obst);
                    break;
                }
                case 3: {
                    s32 slot = fn_1_1336C(self, i);
                    s32 idx = self->lane[i].sideNext;
                    s32 mdl = self->lane[i].sideMdl[idx];
                    s32 param = ent->param;
                    M704OBSTB *obst;

                    idx++;
                    idx %= 6;
                    self->lane[i].sideNext = idx;
                    obst = (M704OBSTB *)new M704ObstB(i, slot, mdl, param, ent->ofs);
                    fn_1_1354C(self, i, slot, 3, obst);
                    break;
                }
                case 4: {
                    s32 slot = fn_1_1336C(self, i);
                    s32 idx = self->lane[i].markNext;
                    s32 mdl = self->lane[i].markMdl[idx];
                    s32 no = self->lane[i].markNo[idx];
                    Vec ofs = { 0.0f, 10.0f, 0.0f };
                    M704OBSTC *obst;

                    idx++;
                    idx %= 4;
                    self->lane[i].markNext = idx;
                    obst = (M704OBSTC *)new M704ObstC(i, slot, mdl, no, ofs);
                    fn_1_1354C(self, i, slot, 4, obst);
                    break;
                }
                case 5:
                case 6: {
                    s32 slot = fn_1_1336C(self, i);
                    s32 kind = ent->kind - 5;
                    s32 mdl[6];
                    s32 shdMdl[6];
                    s32 colMdl[6];
                    s32 partCnt[6] = { 2, 1, 0, 2, 1, 3 }; /* lbl_1_rodata_14FC: parts per pool, 3 per kind */
                    s32 colOfs[3] = { 0x30, 0x40, 0x48 }; /* lbl_1_rodata_1514: collision id base per pool */
                    s32 id;
                    s32 cnt;
                    M704OBSTD *obst;
                    s32 n;
                    s32 idx;
                    s32 k;
                    s32 j;
                    f32 pos;

                    n = 0;
                    for (k = 0; k < 3; k++) {
                        cnt = self->lane[i].poolCnt[k];
                        idx = self->lane[i].poolNext[k];
                        for (j = 0; j < partCnt[kind * 3 + k]; j++) {
                            id = self->lane[i].pool[k][idx];
                            mdl[n] = fn_1_2094(lbl_1_bss_0.game, k, id);
                            shdMdl[n] = fn_1_2100(lbl_1_bss_0.game, k, id);
                            colMdl[n] = id + colOfs[k];
                            n++;
                            idx++;
                            idx %= cnt;
                        }
                        self->lane[i].poolNext[k] = idx;
                    }
                    pos = dist - ent->dist;
                    obst = (M704OBSTD *)new M704ObstD(i, slot, mdl, shdMdl, colMdl, kind, pos);
                    fn_1_1354C(self, i, slot, ent->kind, obst);
                    break;
                }
            }
            ent++;
            self->lane[i].entIdx++;
            spawned = 1;
        }
    }
    if (MgSeqModeGet() == 6) {
        M704CourseStateSet(self, lbl_1_data_49C);
    }
}
#pragma cplusplus reset

/* Course state 49C (race over): once the winner view starts, delete every obstacle of every lane, then state 4A8. */
void fn_1_141A0(M704COURSE *self)
{
    M704GAME *game = lbl_1_bss_0.game;
    s32 j;
    s32 i;

    if (game->winView) {
        for (i = 0; i < 4; i++) {
            for (j = 0; j < 16; j++) {
                if (self->lane[i].slot[j].obj == 0) {
                    continue;
                }
                switch (self->lane[i].slot[j].kind) {
                    case 2:
                        fn_1_144B8((M704OBSTA *)self->lane[i].slot[j].obj, 1);
                        break;
                    case 3:
                        fn_1_1533C((M704OBSTB *)self->lane[i].slot[j].obj, 1);
                        break;
                    case 4:
                        fn_1_16328((M704OBSTC *)self->lane[i].slot[j].obj, 1);
                        break;
                    case 5:
                    case 6:
                        fn_1_16E7C((M704OBSTD *)self->lane[i].slot[j].obj, 1);
                        break;
                }
                self->lane[i].slot[j].obj = NULL;
                self->lane[i].slot[j].kind = 0;
            }
        }
        M704_SETSTATE(self, lbl_1_data_4A8);
    }
}

void fn_1_1435C(M704COURSE *self) { }

/* Obstacle A constructor. */
#pragma inline_max_size(64)
M704OBSTA *__ct__9M704ObstAFlllstruct(M704OBSTA *self, s32 lane, s32 slot, s32 mdl, Vec pos)
{
    u8 *mem;

    fn_1_4F8(&self->head.base, 0x66, 0, 0);
    M704ScrollInit(&self->head.scroll);
    self->head.base.vtbl = lbl_1_data_568;
    self->head.scroll.vtbl = &lbl_1_data_568[3];
    mem = (u8 *)self + 0x2C;
    memset(mem + 0x2C, 0, 4);
    memset((u8 *)self + 0x2C, 0, 0x7C);
    self->lane = lane;
    self->slot = slot;
    self->mdl = mdl;
    self->pos.x = pos.x;
    self->pos.y = pos.y;
    self->pos.z = pos.z;
    fn_1_14604(self);
    return self;
}
#pragma inline_max_size(512)

void *fn_1_14460(void *self, s16 del)
{
    if (self) {
        M704DtorNop((char *)self + 0x2C, 0); /* destructor of the member at 0x2C (empty body) */
        if (del > 0) {
            fn_1_47CC(self);
        }
    }
    return self;
}

/* Obstacle A destructor. */
#pragma inline_max_size(64)
M704OBSTA *fn_1_144B8(M704OBSTA *self, s16 del)
{
    if (self) {
        self->head.base.vtbl = lbl_1_data_568;
        self->head.scroll.vtbl = &lbl_1_data_568[3];
        MgPlayerColDisable(self->actor);
        Hu3DModelAttrSet(self->mdl, 1);
        Hu3DModelAttrSet(self->mdl, 0x40000002);
        Hu3DModelShadowReset(self->mdl);
        fn_1_135A4(lbl_1_bss_0.course, self->lane, self->slot);
        fn_1_14460((char *)self + 0x2C, 0); /* member destructor */
        M704ScrollFini(&self->head.scroll);
        fn_1_5B0(&self->head.base, 0);
        if (del > 0) {
            fn_1_47CC(self);
        }
    }
    return self;
}
#pragma inline_max_size(512)

/* Obstacle A setup (from the ctor): show the model, MgActor (collision type 5, hook fn_1_14830, param 4 + lane * 16
 * + slot) on the lane's collision group, COM body circle (radius 50), scroll radius |pos.z|, state 4B4. */
void fn_1_14604(M704OBSTA *self)
{
    MGACTOR_PARAM param;

    Hu3DModelAttrReset(self->mdl, 1);
    Hu3DModelAttrReset(self->mdl, 0x40000002);
    Hu3DModelAttrSet(self->mdl, 0x40000001);
    Hu3DModelScaleSet(self->mdl, 1.0f, 1.0f, 1.0f);
    Hu3DMotionTimeSet(self->mdl, 0.0f);
    Hu3DModelShadowSet(self->mdl);
    param.height = 80.0f;
    param.radius = 50.0f;
    param.param = self->slot + (self->lane * 16 + 4);
    param.type = 5;
    param.narrowHook = (COL_NARROW_HOOK)fn_1_14830;
    param.correctHook = NULL;
    param.correctHookParam = 0;
    param.attr = 0;
    self->actor = MgActorCreate(&param, self->mdl);
    MgActorColMaskSet(self->actor, 1 << self->lane);
    MgActorPosSet(self->actor, &self->pos);
    MgActorColAttrSet(self->actor, 0x20);
    MgActorColAttrSet(self->actor, 0x100);
    MgActorColAttrSet(self->actor, 2);
    MgActorGravitySet(self->actor, 0.0f);
    self->body.end.x = 50.0f;
    self->body.pos.x = self->pos.x;
    self->body.pos.y = self->pos.y;
    self->body.pos.z = self->pos.z;
    self->head.scroll.radius = fabsf(self->pos.z);
    self->unk44 = 1.0f;
    M704_SETSTATE(&self->head, lbl_1_data_4B4);
}

static inline void *M704CourseObjGet(s32 lane, s32 slot)
{
    M704COURSE *course = lbl_1_bss_0.course;

    return course->lane[lane].slot[slot].obj;
}

static inline void M704ObstHitSet(M704OBSTA *obst, u16 flag, Vec *point)
{
    Vec pos;

    obst->hitFlags |= flag;
    pos = *point;
    obst->hitPos.x = pos.x;
    obst->hitPos.y = pos.y;
    obst->hitPos.z = pos.z;
}
/* Collision hook of an obstacle (paramB = 4 + lane * 16 + slot): on a type 0 contact flag the hit and keep the point. */
s32 fn_1_14830(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b)
{
    s32 idx = a->paramB - 4;
    s32 lane = idx / 16;
    s32 slot = idx % 16;
    M704OBSTA *obst;

    switch (b->type) {
        case 0:
            obst = M704CourseObjGet(lane, slot);
            M704ObstHitSet(obst, 1, &b->point);
            break;
    }
    return 1;
}

void fn_1_14ACC(M704OBSTA *self) { }

/* Obstacle A (unreferenced): scroll with the runner on its circle and fade in (unk44 0..1) over its last
 * 30 degrees before the front. */
void fn_1_148F8(M704OBSTA *self)
{
    f32 speed = M704PlayerSpeedGet(lbl_1_bss_0.players[self->lane]);
    f32 angle;

    self->head.scroll.pos += speed;
    angle = -self->head.scroll.pos - 90.0f;
    self->pos.x = self->head.scroll.radius * cos(3.141592653589793 * angle / 180.0);
    self->pos.z = self->head.scroll.radius * sin(3.141592653589793 * angle / 180.0);
    if (angle > 0.0f) {
        self->unk44 = (30.0f - angle) / 30.0f;
        self->unk44 = (self->unk44 > 1.0f) ? 1.0f : ((self->unk44 < 0.0f) ? 0.0f : self->unk44);
    }
}

/* Obstacle A: keep the actor's height, place it at pos (x, z) and turn it by the scroll distance. */
void fn_1_14AD0(M704OBSTA *self)
{
    Vec pos;

    MgActorPosGet(self->actor, &pos);
    pos.x = self->pos.x;
    pos.z = self->pos.z;
    MgActorPosSetRaw(self->actor, &pos);
    Hu3DModelPosSetV(self->mdl, &pos);
    self->actor->rotY = self->head.scroll.pos;
    Hu3DModelRotSet(self->mdl, 0.0f, self->head.scroll.pos, 0.0f);
    self->body.pos.x = self->pos.x;
    self->body.pos.y = self->pos.y;
    self->body.pos.z = self->pos.z;
}

/* Obstacle A scroll override: move with the lane on its circle, then place it. */
void fn_1_14B74(M704OBSTA *self, f32 dist)
{
    f32 angle;

    self->head.scroll.pos -= dist;
    angle = -self->head.scroll.pos - 90.0f;
    self->pos.x = self->head.scroll.radius * cos(3.141592653589793 * angle / 180.0);
    self->pos.z = self->head.scroll.radius * sin(3.141592653589793 * angle / 180.0);
    fn_1_14AD0(self);
}

/* Obstacle A update (vtable slot 2): run the state, place it, and delete it once it scrolled 135 degrees
 * (past the runner). */
#pragma cplusplus on
#pragma inline_max_size(64)
extern "C" void fn_1_14CBC(M704OBSTA *self)
{
    Vec pos;

    if (fn_1_1A02C(&self->head.state)) {
        M704_RUN(self, self->head.state);
    }
    self->hitFlags = 0;
    MgActorPosGet(self->actor, &pos);
    pos.x = self->pos.x;
    pos.z = self->pos.z;
    MgActorPosSetRaw(self->actor, &pos);
    Hu3DModelPosSetV(self->mdl, &pos);
    self->actor->rotY = self->head.scroll.pos;
    Hu3DModelRotSet(self->mdl, 0.0f, self->head.scroll.pos, 0.0f);
    self->body.pos.x = self->pos.x;
    self->body.pos.y = self->pos.y;
    self->body.pos.z = self->pos.z;
    if (self->head.scroll.pos <= -135.0f) {
        if (self) {
            self->head.base.vtbl = lbl_1_data_568;
            self->head.scroll.vtbl = &lbl_1_data_568[3];
            MgPlayerColDisable(self->actor);
            Hu3DModelAttrSet(self->mdl, 1);
            Hu3DModelAttrSet(self->mdl, 0x40000002);
            Hu3DModelShadowReset(self->mdl);
            fn_1_135A4(lbl_1_bss_0.course, self->lane, self->slot);
            fn_1_14460((char *)self + 0x2C, 0); /* member destructor */
            M704ScrollFini(&self->head.scroll);
            fn_1_5B0(&self->head.base, 0);
            fn_1_47CC(self);
        }
    }
}
#pragma inline_max_size(512)

/* Obstacle A state 4B4: keep the previous position, then scroll on the circle and fade in as in fn_1_148F8. */
extern "C" void fn_1_14EB4(M704OBSTA *self)
{
    f32 speed;
    f32 angle;

    ((M704ScrollV *)&self->head.scroll)->prevSave();
    speed = M704PlayerSpeedGet(lbl_1_bss_0.players[self->lane]);
    self->head.scroll.pos += speed;
    angle = -self->head.scroll.pos - 90.0f;
    self->pos.x = self->head.scroll.radius * cos(3.141592653589793 * angle / 180.0);
    self->pos.z = self->head.scroll.radius * sin(3.141592653589793 * angle / 180.0);
    if (angle > 0.0f) {
        self->unk44 = (30.0f - angle) / 30.0f;
        self->unk44 = (self->unk44 > 1.0f) ? 1.0f : ((self->unk44 < 0.0f) ? 0.0f : self->unk44);
    }
}
#pragma cplusplus reset

/* Obstacle A deleting destructor: drop the actor, hide the model and free the course slot. */
#pragma inline_max_size(64)
void fn_1_1509C(M704OBSTA *self)
{
    if (self) {
        self->head.base.vtbl = lbl_1_data_568;
        self->head.scroll.vtbl = &lbl_1_data_568[3];
        MgPlayerColDisable(self->actor);
        Hu3DModelAttrSet(self->mdl, 1);
        Hu3DModelAttrSet(self->mdl, 0x40000002);
        Hu3DModelShadowReset(self->mdl);
        fn_1_135A4(lbl_1_bss_0.course, self->lane, self->slot);
        fn_1_14460((char *)self + 0x2C, 0); /* member destructor */
        M704ScrollFini(&self->head.scroll);
        fn_1_5B0(&self->head.base, 0);
        fn_1_47CC(self);
    }
}
#pragma inline_max_size(512)

void fn_1_151D4(M704OBSTB *self) { }

/* Obstacle B constructor. */
#pragma inline_max_size(64)
M704OBSTB *__ct__9M704ObstBFllllstruct(M704OBSTB *self, s32 lane, s32 slot, s32 mdl, s32 param, Vec pos)
{
    u8 *mem;

    fn_1_4F8(&self->head.base, 0x66, 0, 0);
    M704ScrollInit(&self->head.scroll);
    self->head.base.vtbl = lbl_1_data_540;
    self->head.scroll.vtbl = &lbl_1_data_540[3];
    mem = (u8 *)self + 0x2C;
    memset(mem + 0x40, 0, 4);
    memset((u8 *)self + 0x2C, 0, 0x90);
    self->lane = lane;
    self->slot = slot;
    self->mdl = mdl;
    self->param = param;
    self->pos.x = pos.x;
    self->pos.y = pos.y;
    self->pos.z = pos.z;
    fn_1_15488(self);
    return self;
}
#pragma inline_max_size(512)

void *fn_1_152E4(void *self, s16 del)
{
    if (self) {
        M704DtorNop((char *)self + 0x40, 0); /* destructor of the member at 0x40 (empty body) */
        if (del > 0) {
            fn_1_47CC(self);
        }
    }
    return self;
}

/* Obstacle B destructor. */
#pragma inline_max_size(64)
M704OBSTB *fn_1_1533C(M704OBSTB *self, s16 del)
{
    if (self) {
        self->head.base.vtbl = lbl_1_data_540;
        self->head.scroll.vtbl = &lbl_1_data_540[3];
        MgPlayerColDisable(self->actor);
        Hu3DModelAttrSet(self->mdl, 1);
        Hu3DModelAttrSet(self->mdl, 0x40000002);
        Hu3DModelShadowReset(self->mdl);
        fn_1_135A4(lbl_1_bss_0.course, self->lane, self->slot);
        fn_1_152E4((char *)self + 0x2C, 0); /* member destructor */
        M704ScrollFini(&self->head.scroll);
        fn_1_5B0(&self->head.base, 0);
        if (del > 0) {
            fn_1_47CC(self);
        }
    }
    return self;
}
#pragma inline_max_size(512)

/* Obstacle B setup (from the ctor): like A (collision type 6, hook fn_1_156F4, param 5 + lane * 16 + slot), random
 * side, turn speed 8 * (1 + param), state 4C0. */
void fn_1_15488(M704OBSTB *self)
{
    MGACTOR_PARAM param;
    f32 speed;

    Hu3DModelAttrReset(self->mdl, 1);
    Hu3DModelAttrReset(self->mdl, 0x40000002);
    Hu3DModelAttrSet(self->mdl, 0x40000001);
    Hu3DMotionTimeSet(self->mdl, 0.0f);
    Hu3DModelShadowSet(self->mdl);
    param.height = 80.0f;
    param.radius = 50.0f;
    param.param = self->slot + (self->lane * 16 + 5);
    param.type = 6;
    param.narrowHook = (COL_NARROW_HOOK)fn_1_156F4;
    param.correctHook = NULL;
    param.correctHookParam = 0;
    param.attr = 0;
    self->actor = MgActorCreate(&param, self->mdl);
    MgActorColMaskSet(self->actor, 1 << self->lane);
    MgActorPosSet(self->actor, &self->pos);
    MgActorColAttrSet(self->actor, 0x20);
    MgActorColAttrSet(self->actor, 0x100);
    MgActorColAttrSet(self->actor, 2);
    MgActorGravitySet(self->actor, 0.0f);
    self->body.end.x = 50.0f;
    self->body.pos.x = self->pos.x;
    self->body.pos.y = self->pos.y;
    self->body.pos.z = self->pos.z;
    self->head.scroll.radius = fabsf(self->pos.z);
    self->side = frand() & 1;
    speed = 1.0f + self->param;
    self->unk50 = 8.0f * speed;
    self->unk58 = 1.0f;
    M704_SETSTATE(&self->head, lbl_1_data_4C0);
}

static inline void M704ObstBHitSet(M704OBSTB *obst, u16 flag, Vec *point)
{
    Vec pos;

    obst->hitFlags |= flag;
    pos = *point;
    obst->hitPos.x = pos.x;
    obst->hitPos.y = pos.y;
    obst->hitPos.z = pos.z;
}

/* Collision hook of obstacle B (paramB = 5 + lane * 16 + slot): on a type 0 contact flag the hit and keep the point. */
s32 fn_1_156F4(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b)
{
    s32 idx = a->paramB - 5;
    s32 lane = idx / 16;
    s32 slot = idx % 16;
    M704OBSTB *obst;

    switch (b->type) {
        case 0:
            obst = M704CourseObjGet(lane, slot);
            M704ObstBHitSet(obst, 1, &b->point);
            break;
    }
    return 0;
}

/* Obstacle B: scroll with the runner and circle around the lane centre (radius = scroll radius). */
void fn_1_157BC(M704OBSTB *self)
{
    f32 angle;
    f32 speed;

    speed = M704PlayerSpeedGet(lbl_1_bss_0.players[self->lane]);
    self->head.scroll.pos += speed;
    angle = -self->head.scroll.pos - 90.0f;
    self->pos.x = self->head.scroll.radius * cos(3.141592653589793 * angle / 180.0);
    self->pos.z = self->head.scroll.radius * sin(3.141592653589793 * angle / 180.0);
    angle = self->head.scroll.pos; /* MATCH HACK */
}

/* Obstacle B: flag 0x4C set while the scroll radius is at least hitPos.x (when touched). */
void fn_1_158E0(M704OBSTB *self)
{
    if (self->hitFlags & 1) {
        if (self->head.scroll.radius < self->hitPos.x) {
            self->side = 0;
        } else {
            self->side = 1;
        }
    }
}

/* Obstacle B: place the actor and the model on the floor at pos, keep pos as the previous position. */
void fn_1_15918(M704OBSTB *self)
{
    Vec pos;

    pos.x = self->pos.x;
    pos.y = 0.0f;
    pos.z = self->pos.z;
    MgActorPosSetRaw(self->actor, &pos);
    Hu3DModelPosSetV(self->mdl, &pos);
    self->actor->rotY = self->rotY;
    self->actor->velY = 0.0f;
    self->body.pos.x = self->pos.x;
    self->body.pos.y = self->pos.y;
    self->body.pos.z = self->pos.z;
}

/* Obstacle B scroll override: move with the lane on its circle, then place it. */
void fn_1_159B0(M704OBSTB *self, f32 dist)
{
    f32 angle;

    self->head.scroll.pos -= dist;
    angle = -self->head.scroll.pos - 90.0f;
    self->pos.x = self->head.scroll.radius * cos(3.141592653589793 * angle / 180.0);
    self->pos.z = self->head.scroll.radius * sin(3.141592653589793 * angle / 180.0);
    fn_1_15918(self);
}

/* Obstacle B update (vtable slot 2): run the state, place it, and delete it once it scrolled 135 degrees
 * (past the runner). */
#pragma cplusplus on
#pragma inline_max_size(64)
extern "C" void fn_1_15AEC(M704OBSTB *self)
{
    Vec pos;

    if (fn_1_1A02C(&self->head.state)) {
        M704_RUN(self, self->head.state);
    }
    self->hitFlags = 0;
    pos.x = self->pos.x;
    pos.y = 0.0f;
    pos.z = self->pos.z;
    MgActorPosSetRaw(self->actor, &pos);
    Hu3DModelPosSetV(self->mdl, &pos);
    self->actor->rotY = self->rotY;
    self->actor->velY = 0.0f;
    self->body.pos.x = self->pos.x;
    self->body.pos.y = self->pos.y;
    self->body.pos.z = self->pos.z;
    if (self->head.scroll.pos <= -135.0f) {
        if (self) {
            self->head.base.vtbl = lbl_1_data_540;
            self->head.scroll.vtbl = &lbl_1_data_540[3];
            MgPlayerColDisable(self->actor);
            Hu3DModelAttrSet(self->mdl, 1);
            Hu3DModelAttrSet(self->mdl, 0x40000002);
            Hu3DModelShadowReset(self->mdl);
            fn_1_135A4(lbl_1_bss_0.course, self->lane, self->slot);
            fn_1_152E4((char *)self + 0x2C, 0); /* member destructor */
            M704ScrollFini(&self->head.scroll);
            fn_1_5B0(&self->head.base, 0);
            fn_1_47CC(self);
        }
    }
}
#pragma inline_max_size(512)

/* Obstacle B state 4C0: sweep across the lane (radius between 800 and 1280, turning back at the ends; a touch
 * sends it away from the toucher), spin, keep the previous position and scroll; state 4CC once the race is over. */
extern "C" void fn_1_15CD8(M704OBSTB *self)
{
    f32 rot;

    if (self->hitFlags & 1) {
        if (self->head.scroll.radius < self->hitPos.x) {
            self->side = 0;
        } else {
            self->side = 1;
        }
    }
    {
        f32 dir[2] = { -1.0f, 1.0f };

        self->head.scroll.radius += self->unk50 * dir[self->side];
    }
    if (self->head.scroll.radius <= 800.0f) {
        self->head.scroll.radius = 800.0f;
        self->side ^= 1;
    } else if (self->head.scroll.radius >= 1280.0f) {
        self->head.scroll.radius = 1280.0f;
        self->side ^= 1;
    }
    rot = self->rotY;
    rot += 12.000001f;
    fn_1_367C(&rot);
    self->rotY = rot;
    ((M704ScrollV *)&self->head.scroll)->prevSave();
    fn_1_157BC(self);
    if (MgSeqModeGet() != 5) {
        M704_SETSTATE(&self->head, lbl_1_data_4CC);
    }
}
#pragma cplusplus reset

/* Obstacle B deleting destructor: drop the actor, hide the model and free the course slot. */
#pragma inline_max_size(64)
void fn_1_15F70(M704OBSTB *self)
{
    if (self) {
        self->head.base.vtbl = lbl_1_data_540;
        self->head.scroll.vtbl = &lbl_1_data_540[3];
        MgPlayerColDisable(self->actor);
        Hu3DModelAttrSet(self->mdl, 1);
        Hu3DModelAttrSet(self->mdl, 0x40000002);
        Hu3DModelShadowReset(self->mdl);
        fn_1_135A4(lbl_1_bss_0.course, self->lane, self->slot);
        fn_1_152E4((char *)self + 0x2C, 0); /* member destructor */
        M704ScrollFini(&self->head.scroll);
        fn_1_5B0(&self->head.base, 0);
        fn_1_47CC(self);
    }
}
#pragma inline_max_size(512)

/* Obstacle B state 4CC (race over): no more sweeping or spinning, only the touch side, previous position and
 * scroll. */
#pragma cplusplus on
extern "C" void fn_1_160A8(M704OBSTB *self)
{
    if (self->hitFlags & 1) {
        if (self->head.scroll.radius < self->hitPos.x) {
            self->side = 0;
        } else {
            self->side = 1;
        }
    }
    ((M704ScrollV *)&self->head.scroll)->prevSave();
    fn_1_157BC(self);
}
#pragma cplusplus reset

static inline s16 M704WallMdlGet(s32 i)
{
    M704GAME *game = lbl_1_bss_0.game;

    return game->wallMdl[i];
}

/* Obstacle C constructor: the transparent companion is game wall model idx, the collision model idx + 0x20. */
#pragma inline_max_size(64)
M704OBSTC *__ct__9M704ObstCFllllstruct(M704OBSTC *self, s32 lane, s32 slot, s32 mdl, s32 idx, Vec pos)
{
    fn_1_4F8(&self->head.base, 0x66, 0, 0);
    M704ScrollInit(&self->head.scroll);
    self->head.base.vtbl = lbl_1_data_518;
    self->head.scroll.vtbl = &lbl_1_data_518[3];
    memset((u8 *)self + 0x2C, 0, 0x30);
    self->lane = lane;
    self->slot = slot;
    self->mdl = mdl;
    self->shdMdl = M704WallMdlGet(idx);
    self->colMdl = idx + 0x20;
    self->pos.x = pos.x;
    self->pos.y = pos.y;
    self->pos.z = pos.z;
    fn_1_16474(self);
    return self;
}
#pragma inline_max_size(512)

/* Obstacle C destructor. */
#pragma inline_max_size(64)
M704OBSTC *fn_1_16328(M704OBSTC *self, s16 del)
{
    if (self) {
        self->head.base.vtbl = lbl_1_data_518;
        self->head.scroll.vtbl = &lbl_1_data_518[3];
        Hu3DModelAttrSet(self->mdl, 1);
        Hu3DModelAttrSet(self->mdl, 0x40000002);
        Hu3DModelAttrSet(self->shdMdl, 1);
        Hu3DModelAttrSet(self->shdMdl, 0x40000002);
        MgActorColMapMaskSet(self->colMdl, 0);
        fn_1_135A4(lbl_1_bss_0.course, self->lane, self->slot);
        M704ScrollFini(&self->head.scroll);
        fn_1_5B0(&self->head.base, 0);
        if (del > 0) {
            fn_1_47CC(self);
        }
    }
    return self;
}
#pragma inline_max_size(512)

/* Obstacle C setup (from the ctor): wall model and its transparent shadow model (only on the lane's camera) at pos
 * turned 90 degrees, motions paused at 0, collision model enabled for the lane, state 4D8. */
void fn_1_16474(M704OBSTC *self)
{
    Hu3DModelAttrReset(self->mdl, 1);
    Hu3DModelAttrSet(self->mdl, 0x40000002);
    Hu3DModelAttrReset(self->mdl, 0x40000001);
    Hu3DMotionTimeSet(self->mdl, 0.0f);
    Hu3DModelPosSetV(self->mdl, &self->pos);
    Hu3DModelRotSet(self->mdl, 0.0f, 90.0f, 0.0f);
    Hu3DModelAttrReset(self->shdMdl, 1);
    Hu3DModelCameraSet(self->shdMdl, 1 << self->lane);
    Hu3DModelAttrSet(self->shdMdl, 0x40000002);
    Hu3DModelAttrReset(self->shdMdl, 0x40000001);
    Hu3DMotionTimeSet(self->shdMdl, 0.0f);
    Hu3DModelPosSetV(self->shdMdl, &self->pos);
    Hu3DModelRotSet(self->shdMdl, 0.0f, 90.0f, 0.0f);
    MgActorColMapMaskSet(self->colMdl, 1 << self->lane);
    self->rot.y = 90.0f;
    self->unk58 = 1.0f;
    M704_SETSTATE(&self->head, lbl_1_data_4D8);
}

/* Distance the lane's runner moved this frame. */
/* Obstacle C: scroll with the runner and turn the wall with the distance. */
void fn_1_16610(M704OBSTC *self)
{
    f32 speed = M704PlayerSpeedGet(lbl_1_bss_0.players[self->lane]);
    f32 rot;

    self->head.scroll.pos += speed;
    rot = -self->head.scroll.pos - 90.0f;
    self->rot.y = -rot;
}

/* Obstacle C: TRUE while its motion is still playing. */
s32 fn_1_166B4(M704OBSTC *self)
{
    s32 ret;

    if (Hu3DMotionEndCheck(self->mdl)) {
        ret = 0;
    } else {
        ret = 1;
    }
    return ret;
}

/* Obstacle C: place both models at pos / rot, the companion half transparent. */
void fn_1_16704(M704OBSTC *self)
{
    Hu3DModelPosSetV(self->mdl, &self->pos);
    Hu3DModelRotSetV(self->mdl, &self->rot);
    Hu3DModelPosSetV(self->shdMdl, &self->pos);
    Hu3DModelRotSetV(self->shdMdl, &self->rot);
    Hu3DModelTPLvlSet(self->shdMdl, 0.0f);
}

/* Obstacle C scroll override: move with the lane and turn with the distance. */
void fn_1_16770(M704OBSTC *self, f32 dist)
{
    f32 rot;

    self->head.scroll.pos -= dist;
    rot = -self->head.scroll.pos - 90.0f;
    self->rot.y = -rot;
    Hu3DModelPosSetV(self->mdl, &self->pos);
    Hu3DModelRotSetV(self->mdl, &self->rot);
    Hu3DModelPosSetV(self->shdMdl, &self->pos);
    Hu3DModelRotSetV(self->shdMdl, &self->rot);
    Hu3DModelTPLvlSet(self->shdMdl, 0.0f);
}

/* Obstacle C update (vtable slot 2): clear the sound flags, run the state, place both models, and delete it once
 * it scrolled 135 degrees (past the runner). */
#pragma cplusplus on
#pragma inline_max_size(64)
extern "C" void fn_1_16820(M704OBSTC *self)
{
    lbl_1_data_470[0] = lbl_1_data_470[1] = 0;
    if (fn_1_1A02C(&self->head.state)) {
        M704_RUN(self, self->head.state);
    }
    Hu3DModelPosSetV(self->mdl, &self->pos);
    Hu3DModelRotSetV(self->mdl, &self->rot);
    Hu3DModelPosSetV(self->shdMdl, &self->pos);
    Hu3DModelRotSetV(self->shdMdl, &self->rot);
    Hu3DModelTPLvlSet(self->shdMdl, 0.0f);
    if (self->head.scroll.pos <= -135.0f) {
        if (self) {
            self->head.base.vtbl = lbl_1_data_518;
            self->head.scroll.vtbl = &lbl_1_data_518[3];
            Hu3DModelAttrSet(self->mdl, 1);
            Hu3DModelAttrSet(self->mdl, 0x40000002);
            Hu3DModelAttrSet(self->shdMdl, 1);
            Hu3DModelAttrSet(self->shdMdl, 0x40000002);
            MgActorColMapMaskSet(self->colMdl, 0);
            fn_1_135A4(lbl_1_bss_0.course, self->lane, self->slot);
            M704ScrollFini(&self->head.scroll);
            fn_1_5B0(&self->head.base, 0);
            fn_1_47CC(self);
        }
    }
}
#pragma inline_max_size(512)

/* Obstacle C state 4D8: keep the previous position and scroll / turn with the runner (fn_1_16610); once the
 * wall reaches -70 degrees wait 0.1 s, then start its motions and play the lane's wall sound (once per screen
 * half and frame, lbl_1_data_470). */
extern "C" void fn_1_169F4(M704OBSTC *self)
{
    ((M704ScrollV *)&self->head.scroll)->prevSave();
    fn_1_16610(self);
    switch (self->step) {
        case 0:
            if (self->head.scroll.pos <= -70.0f) {
                self->step++;
            }
            break;
        case 1:
            if ((self->timer += 1.0f / 60.0f) >= 0.1f) {
                Hu3DModelAttrReset(self->mdl, 0x40000002);
                Hu3DModelAttrReset(self->shdMdl, 0x40000002);
                if (!lbl_1_data_470[lbl_1_rodata_14B0[self->lane]]) {
                    HuAudFXPlay(lbl_1_rodata_14A0[self->lane]);
                    lbl_1_data_470[lbl_1_rodata_14B0[self->lane]] = 1;
                }
                self->step++;
            }
            break;
    }
}
#pragma cplusplus reset

/* Obstacle C deleting destructor: hide both models, disable the collision model and free the course slot. */
#pragma inline_max_size(64)
void fn_1_16BE4(M704OBSTC *self)
{
    if (self) {
        self->head.base.vtbl = lbl_1_data_518;
        self->head.scroll.vtbl = &lbl_1_data_518[3];
        Hu3DModelAttrSet(self->mdl, 1);
        Hu3DModelAttrSet(self->mdl, 0x40000002);
        Hu3DModelAttrSet(self->shdMdl, 1);
        Hu3DModelAttrSet(self->shdMdl, 0x40000002);
        MgActorColMapMaskSet(self->colMdl, 0);
        fn_1_135A4(lbl_1_bss_0.course, self->lane, self->slot);
        M704ScrollFini(&self->head.scroll);
        fn_1_5B0(&self->head.base, 0);
        fn_1_47CC(self);
    }
}
#pragma inline_max_size(512)

void fn_1_16D1C(M704OBSTC *self) { }

/* Obstacle D constructor: per part a model, a shadow model and a collision model id (kind 0: 3 parts, kind 1: 6),
 * scroll position pos. */
#pragma inline_max_size(64)
M704OBSTD *__ct__9M704ObstDFllPlPlPllf(M704OBSTD *self, s32 lane, s32 slot, s32 *mdl, s32 *shdMdl, s32 *colMdl, s32 kind, f32 pos)
{
    s32 i;

    fn_1_4F8(&self->head.base, 0x66, 0, 0);
    M704ScrollInit(&self->head.scroll);
    self->head.base.vtbl = lbl_1_data_4F0;
    self->head.scroll.vtbl = &lbl_1_data_4F0[3];
    memset(&self->lane, 0, sizeof(M704OBSTD) - sizeof(M704OBSTHEAD));
    self->lane = lane;
    self->slot = slot;
    for (i = 0; i < 6; i++) {
        self->mdl[i] = mdl[i];
        self->shdMdl[i] = shdMdl[i];
        self->colMdl[i] = colMdl[i];
    }
    self->kind = kind;
    {
        s32 cnt[2] = { 3, 6 };

        self->cnt = cnt[kind];
    }
    self->head.scroll.pos = pos;
    fn_1_16FF8(self);
    return self;
}
#pragma inline_max_size(512)

/* Obstacle D destructor: hide its model triples, drop the collision masks and free the course slot. */
#pragma inline_max_size(64)
M704OBSTD *fn_1_16E7C(M704OBSTD *self, s16 del)
{
    s16 mdl;
    s32 i;

    if (self) {
        self->head.base.vtbl = lbl_1_data_4F0;
        self->head.scroll.vtbl = &lbl_1_data_4F0[3];
        for (i = 0; i < self->cnt; i++) {
            mdl = self->mdl[i];
            Hu3DModelAttrSet(mdl, 1);
            Hu3DModelAttrSet(mdl, 0x40000002);
            Hu3DModelShadowMapReset(mdl);
            mdl = self->shdMdl[i];
            Hu3DModelAttrSet(mdl, 1);
            Hu3DModelAttrSet(mdl, 0x40000002);
            MgActorColMapMaskSet(self->colMdl[i], 0);
        }
        fn_1_135A4(lbl_1_bss_0.course, self->lane, self->slot);
        M704ScrollFini(&self->head.scroll);
        fn_1_5B0(&self->head.base, 0);
        if (del > 0) {
            fn_1_47CC(self);
        }
    }
    return self;
}
#pragma inline_max_size(512)

/* Obstacle D setup (from the ctor): per part, the model (shadow mapped) and its shadow model at the origin turned
 * 90 degrees plus the kind's swing angle, only on the lane's camera, collision enabled for the lane; then the
 * distance angle and state 4E4. */
void fn_1_16FF8(M704OBSTD *self)
{
    f32 swing[2][6] = { { 0.0f, 60.0f, 30.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 60.0f, 45.0f, 0.0f, 30.0f, 60.0f } };
    f32 rot;
    s16 mdl;
    s32 i;

    for (i = 0; i < self->cnt; i++) {
        mdl = self->mdl[i];
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrSet(mdl, 0x40000002);
        Hu3DModelAttrReset(mdl, 0x40000001);
        Hu3DMotionTimeSet(mdl, 0.0f);
        Hu3DModelShadowMapSet(mdl);
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 90.0f + swing[self->kind][i], 0.0f);
        Hu3DModelCameraSet(mdl, 1 << self->lane);
        mdl = self->shdMdl[i];
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrSet(mdl, 0x40000002);
        Hu3DModelAttrReset(mdl, 0x40000001);
        Hu3DMotionTimeSet(mdl, 0.0f);
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 90.0f + swing[self->kind][i], 0.0f);
        Hu3DModelCameraSet(mdl, 1 << self->lane);
        MgActorColMapMaskSet(self->colMdl[i], 1 << self->lane);
    }
    rot = -self->head.scroll.pos - 90.0f;
    self->unk68 = -rot;
    fn_1_17398(self);
    M704_SETSTATE(&self->head, lbl_1_data_4E4);
}

/* Obstacle D (unreferenced): scroll with the runner and turn with the distance (fn_1_16610 for D). */
void fn_1_172F4(M704OBSTD *self)
{
    f32 speed = M704PlayerSpeedGet(lbl_1_bss_0.players[self->lane]);
    f32 rot;

    self->head.scroll.pos += speed;
    rot = -self->head.scroll.pos - 90.0f;
    self->unk68 = -rot;
}

/* Obstacle D: turn each model pair by the swing angle of its kind plus the distance angle. */
void fn_1_17398(M704OBSTD *self)
{
    f32 swing[2][6] = { { 0.0f, 60.0f, 30.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 60.0f, 45.0f, 0.0f, 30.0f, 60.0f } };
    s32 kind = self->kind;
    s32 i;

    for (i = 0; i < self->cnt; i++) {
        Hu3DModelRotSet(self->mdl[i], 0.0f, self->unk68 + swing[kind][i], 0.0f);
        Hu3DModelRotSet(self->shdMdl[i], 0.0f, self->unk68 + swing[kind][i], 0.0f);
    }
}

/* Obstacle D scroll override: move with the lane and turn with the distance. */
void fn_1_174DC(M704OBSTD *self, f32 dist)
{
    f32 rot;

    self->head.scroll.pos -= dist;
    rot = -self->head.scroll.pos - 90.0f;
    self->unk68 = -rot;
    fn_1_17398(self);
}

static inline Vec M704PlayerPosGet(M704PLAYER *player)
{
    return player->pos;
}

/* Obstacle D part trigger: within 85 of the runner, show the part and, the first time its shadow model shows,
 * play the lane's D sound (once per screen half and frame, lbl_1_data_472). */
static inline void M704ObstDPartTrigger(M704OBSTD *self, s32 i, f32 dist)
{
    if (dist <= 85.0f) {
        Hu3DModelAttrReset(self->mdl[i], 0x40000002);
        if (Hu3DModelMotionAttrGet(self->shdMdl[i]) == 0x40000002) {
            Hu3DModelAttrReset(self->shdMdl[i], 0x40000002);
            if (!lbl_1_data_472[lbl_1_rodata_14B0[self->lane]]) {
                HuAudFXPlay(lbl_1_rodata_1490[self->lane]);
                lbl_1_data_472[lbl_1_rodata_14B0[self->lane]] = 1;
            }
        }
    }
}

/* Obstacle D motion and sound step (from state 4E4): skipped past 90 degrees or while the runner jumps / falls.
 * In the kind's angle windows pick up to two parts and their x distance to the runner (part x positions 860 /
 * 1020 / 1240), trigger them (M704ObstDPartTrigger), then drop the collision of every part whose shadow motion
 * passed frame 3. */
void fn_1_17664(M704OBSTD *self)
{
    s32 mode;
    s32 part0;
    s32 part1;
    s32 i;

    if (self->head.scroll.pos > 90.0f) {
        return;
    }
    mode = M704PlayerMgModeGet(lbl_1_bss_0.players[self->lane]);
    if (mode == 1 || mode == 2) {
        return;
    }
    {
        Vec pos = M704PlayerPosGet(lbl_1_bss_0.players[self->lane]);
        f32 angle = self->head.scroll.pos;
        f32 dist0 = 1000.0f;
        f32 dist1 = 1000.0f;
        Vec partX = { 860.0f, 1020.0f, 1240.0f };

        switch (self->kind) {
            case 0:
                if (angle <= -92.0f && angle >= -103.0f) {
                    dist0 = fabsf(partX.x - pos.x);
                    part0 = 0;
                } else if (angle <= -122.0f && angle >= -133.0f) {
                    dist0 = fabsf(partX.y - pos.x);
                    part0 = 2;
                } else if (angle <= -152.0f && angle >= -163.0f) {
                    dist0 = fabsf(partX.x - pos.x);
                    part0 = 2;
                }
                break;
            case 1:
                if (angle <= -92.0f && angle >= -103.0f) {
                    dist0 = fabsf(partX.x - pos.x);
                    part0 = 0;
                    dist1 = fabsf(partX.z - pos.x);
                    part1 = 3;
                } else if (angle <= -122.0f && angle >= -133.0f) {
                    dist0 = fabsf(partX.z - pos.x);
                    part0 = 4;
                } else if (angle <= -137.0f && angle >= -148.0f) {
                    dist0 = fabsf(partX.y - pos.x);
                    part0 = 2;
                } else if (angle <= -152.0f && angle >= -163.0f) {
                    dist0 = fabsf(partX.x - pos.x);
                    part0 = 1;
                    dist1 = fabsf(partX.z - pos.x);
                    part1 = 5;
                }
                break;
        }
        M704ObstDPartTrigger(self, part0, dist0);
        M704ObstDPartTrigger(self, part1, dist1);
    }
    for (i = 0; i < 6; i++) {
        if (Hu3DMotionTimeGet(self->shdMdl[i]) >= 3.0f) {
            MgActorColMapMaskSet(self->colMdl[i], 0);
        }
    }
}

/* Obstacle D update (vtable slot 2): clear the sound flags, run the state, turn the parts, and delete it once it
 * scrolled 225 degrees (past the runner). */
#pragma cplusplus on
#pragma inline_max_size(64)
extern "C" void fn_1_17D48(M704OBSTD *self)
{
    s32 i;
    s16 mdl;

    lbl_1_data_472[0] = lbl_1_data_472[1] = 0;
    if (fn_1_1A02C(&self->head.state)) {
        M704_RUN(self, self->head.state);
    }
    {
        f32 swing[2][6] = { { 0.0f, 60.0f, 30.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 60.0f, 45.0f, 0.0f, 30.0f, 60.0f } };
        s32 kind = self->kind;
        s32 j;

        for (j = 0; j < self->cnt; j++) {
            Hu3DModelRotSet(self->mdl[j], 0.0f, self->unk68 + swing[kind][j], 0.0f);
            Hu3DModelRotSet(self->shdMdl[j], 0.0f, self->unk68 + swing[kind][j], 0.0f);
        }
    }
    if (self->head.scroll.pos <= -225.0f) {
        if (self) {
            self->head.base.vtbl = lbl_1_data_4F0;
            self->head.scroll.vtbl = &lbl_1_data_4F0[3];
            for (i = 0; i < self->cnt; i++) {
                mdl = self->mdl[i];
                Hu3DModelAttrSet(mdl, 1);
                Hu3DModelAttrSet(mdl, 0x40000002);
                Hu3DModelShadowMapReset(mdl);
                mdl = self->shdMdl[i];
                Hu3DModelAttrSet(mdl, 1);
                Hu3DModelAttrSet(mdl, 0x40000002);
                MgActorColMapMaskSet(self->colMdl[i], 0);
            }
            fn_1_135A4(lbl_1_bss_0.course, self->lane, self->slot);
            M704ScrollFini(&self->head.scroll);
            fn_1_5B0(&self->head.base, 0);
            fn_1_47CC(self);
        }
    }
}
#pragma inline_max_size(512)
#pragma cplusplus reset

#pragma cplusplus on
/* Obstacle D: keep the previous position, scroll with the runner, turn with the distance, then update. */
extern "C" void fn_1_18014(M704OBSTD *self)
{
    f32 rot;
    f32 speed;

    ((M704ScrollV *)&self->head.scroll)->prevSave();
    speed = M704PlayerSpeedGet(lbl_1_bss_0.players[self->lane]);
    self->head.scroll.pos += speed;
    rot = -self->head.scroll.pos - 90.0f;
    self->unk68 = -rot;
    fn_1_17664(self);
}
#pragma cplusplus reset

/* Obstacle D deleting destructor (unreferenced): hide its model pairs, drop the collision masks and free the
 * course slot. */
#pragma inline_max_size(64)
void fn_1_180F0(M704OBSTD *self)
{
    s32 i;
    s16 mdl;

    if (self) {
        self->head.base.vtbl = lbl_1_data_4F0;
        self->head.scroll.vtbl = &lbl_1_data_4F0[3];
        for (i = 0; i < self->cnt; i++) {
            mdl = self->mdl[i];
            Hu3DModelAttrSet(mdl, 1);
            Hu3DModelAttrSet(mdl, 0x40000002);
            Hu3DModelShadowMapReset(mdl);
            mdl = self->shdMdl[i];
            Hu3DModelAttrSet(mdl, 1);
            Hu3DModelAttrSet(mdl, 0x40000002);
            MgActorColMapMaskSet(self->colMdl[i], 0);
        }
        fn_1_135A4(lbl_1_bss_0.course, self->lane, self->slot);
        M704ScrollFini(&self->head.scroll);
        fn_1_5B0(&self->head.base, 0);
        fn_1_47CC(self);
    }
}
#pragma inline_max_size(512)

void fn_1_18258(void *self) { }

/* M704SCROLL destructor. */
M704SCROLL *fn_1_1825C(M704SCROLL *self, s16 del)
{
    if (self) {
        self->vtbl = lbl_1_data_590;
        if (del > 0) {
            fn_1_47CC(self);
        }
    }
    return self;
}

/* M704SCROLL::prevSave (vtable slot 4). */
void fn_1_182B4(M704SCROLL *self)
{
    self->prevPos = self->pos;
}

/* M704SCROLL::scroll (vtable slot 3), base version. */
void fn_1_182C0(M704SCROLL *self, f32 dist)
{
    self->pos -= dist;
}

/* this-adjusting thunks (the M704SCROLL subobject is at +0x10) to the obstacles' scroll
 * overrides. */
asm void fn_1_182D0(M704SCROLL *self, f32 dist)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_14B74
}

asm void fn_1_182D8(M704SCROLL *self, f32 dist)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_159B0
}

asm void fn_1_182E0(M704SCROLL *self, f32 dist)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_16770
}

asm void fn_1_182E8(M704SCROLL *self, f32 dist)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_174DC
}

/* Circle overlap in XZ (radius in end.x). */
u8 fn_1_182F0(M704BODY *a, M704BODY *b)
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

/* Sphere overlap. */
u8 fn_1_183CC(M704BODY *a, M704BODY *b)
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
u8 fn_1_18488(M704BODY *a, M704BODY *b)
{
    f32 top;
    f32 diff;

    if (!fn_1_185AC(a, b)) {
        return 0;
    }
    top = a->pos.y - a->end.x;
    diff = top - b->pos.y;
    if (0.0f < diff) {
        return 0;
    }
    return 1;
}

/* TRUE when the XZ point is inside the object's circle (template code, unused here). */
u8 fn_1_18530(Vec *pos, M704BODY *obj)
{
    f32 dx = pos->x - obj->pos.x;
    f32 dz = pos->z - obj->pos.z;
    f32 r = obj->end.x;

    if (dx * dx + dz * dz > r * r) {
        return 0;
    }
    return 1;
}

/* Circle `a` (pos + radius end.x) against the XZ segment of `b` (pos to end). */
#pragma inline_max_size(64)
u8 fn_1_185AC(M704BODY *a, M704BODY *b)
{
    f32 cross;
    f32 dist;
    Vec seg;
    Vec ap;
    Vec n;
    Vec nn;
    Vec d;
    Vec hit;

    if (fn_1_18530(&b->pos, a)) {
        return 1;
    }
    if (fn_1_18530(&b->end, a)) {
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
        fn_1_34CC(&n, &nn);
        d.x = b->pos.x - a->pos.x;
        d.z = b->pos.z - a->pos.z;
        dist = fabsf(nn.x * d.x + nn.z * d.z);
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

/* Body collision pass: clear the hit bits, then test every body pair once and record which ids touched
 * (template code, unused here). */
void fn_1_189CC(M704BODYLIST *self)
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
                            if (self->bodies[j]->shape == 0) {
                                if (fn_1_183CC(self->bodies[i], self->bodies[j]) == 1) {
                                    self->bodies[i]->hit |= self->bodies[j]->id;
                                    self->bodies[j]->hit |= self->bodies[i]->id;
                                }
                            } else if (self->bodies[j]->shape == 1) {
                                if (fn_1_18488(self->bodies[i], self->bodies[j]) == 1) {
                                    self->bodies[i]->hit |= self->bodies[j]->id;
                                    self->bodies[j]->hit |= self->bodies[i]->id;
                                }
                            } else if (self->bodies[j]->shape == 2) {
                                if (fn_1_182F0(self->bodies[i], self->bodies[j]) == 1) {
                                    self->bodies[i]->hit |= self->bodies[j]->id;
                                    self->bodies[j]->hit |= self->bodies[i]->id;
                                }
                            }
                            break;
                        case 1:
                            break;
                        case 2:
                            if (self->bodies[j]->shape == 2) {
                                if (fn_1_182F0(self->bodies[i], self->bodies[j]) == 1) {
                                    self->bodies[i]->hit |= self->bodies[j]->id;
                                    self->bodies[j]->hit |= self->bodies[i]->id;
                                }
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

/* Wall list constructor / destructor (template code, unused here). */
M704WALLS *fn_1_18F78(M704WALLS *self)
{
    memset(self, 0, sizeof(M704WALLS));
    return self;
}

void *fn_1_18FB4(void *self, s16 del)
{
    if (self) {
        if (del > 0) {
            fn_1_47CC(self);
        }
    }
    return self;
}

/* Build the wall segment table and the centre of the segment midpoints (template code, unused here). */
void fn_1_19000(M704WALLS *self, M704SEG *seg, s32 count)
{
    M704SEGENT *ent = self->ent;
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

/* Push every segment-kind body out of the walls (template code, unused here). */
void fn_1_19190(M704WALLS *self)
{
    s32 i;
    s32 j;

    for (i = 0; i < self->objMax; i++) {
        self->objs[i]->prev = self->objs[i]->id;
        self->objs[i]->id = -1;
        if (self->objs[i]->kind == 1) {
            for (j = 0; j < self->count; j++) {
                fn_1_19254(self, i, j);
            }
        }
    }
}

/* Push body `obj` out of wall segment `seg`, towards the side facing the wall centre. */
#pragma inline_max_size(64)
void fn_1_19254(M704WALLS *self, s32 obj, s32 seg)
{
    M704CBODY *body = self->objs[obj];
    M704SEGENT *ent = &self->ent[seg];
    M704SEG *wall = ent->seg;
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
    dist = fn_1_38F4(d.x, d.z);
    if (dist < body->radius) {
        center = self->center;
        toBody.x = center.x - body->pos->x;
        toBody.y = 0.0f;
        toBody.z = center.z - body->pos->z;
        distBody = fn_1_38F4(toBody.x, toBody.z);
        toFoot.x = center.x - foot.x;
        toFoot.y = 0.0f;
        toFoot.z = center.z - foot.z;
        distFoot = fn_1_38F4(toFoot.x, toFoot.z);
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
        fn_1_34CC(&d, &nrm);
        body->pos->x = foot.x + nrm.x * body->radius;
        body->pos->z = foot.z + nrm.z * body->radius;
        body->id = seg;
    }
}
#pragma inline_max_size(512)

/* Item hook object constructor: the hook model is a link of game model 31. */
#pragma inline_max_size(64)
M704ITEMHOOK *fn_1_196AC(M704ITEMHOOK *self, s16 no)
{
    fn_1_4F8(&self->base, 0x67, 0, 0);
    self->base.vtbl = lbl_1_data_600;
    memset(&self->no, 0, sizeof(M704ITEMHOOK) - (sizeof(M704BASE) + sizeof(M704PMF)));
    self->no = (s16)no;
    self->srcMdl = M704GameMdlGet(31);
    fn_1_197C4(self);
    return self;
}
#pragma inline_max_size(512)

#pragma inline_max_size(64)
/* Item hook destructor. */
M704ITEMHOOK *fn_1_19758(M704ITEMHOOK *self, s16 del)
{
    if (self) {
        self->base.vtbl = lbl_1_data_600;
        Hu3DModelKill(self->mdl);
        fn_1_5B0(&self->base, 0);
        if (del > 0) {
            fn_1_47CC(self);
        }
    }
    return self;
}
#pragma inline_max_size(512)

/* Item hook setup: link a copy of the source model, show it only in the player's camera, go idle. */
void fn_1_197C4(M704ITEMHOOK *self)
{
    self->mdl = Hu3DModelLink(self->srcMdl);
    Hu3DModelAttrSet(self->mdl, 1);
    Hu3DModelAttrSet(self->mdl, 0x40000002);
    Hu3DMotionTimeSet(self->mdl, 0.0f);
    Hu3DModelShadowReset(self->mdl);
    Hu3DModelLayerSet(self->mdl, 3);
    Hu3DModelCameraSet(self->mdl, 1 << self->no);
    self->shadow = 0;
    M704_SETSTATE(self, lbl_1_data_5B8);
}

/* Item hook: fly to `target` (path state). */
void fn_1_19894(M704ITEMHOOK *self, Vec *target)
{
    self->target.x = target->x;
    self->target.y = target->y;
    self->target.z = target->z;
    M704_SETSTATE(self, lbl_1_data_5C4);
}

#pragma cplusplus on
/* Item hook update: run the state; while shown, follow the "itemhook_I" object and cast a shadow above the floor. */
extern "C" void fn_1_198F0(M704ITEMHOOK *self)
{
    if (fn_1_1A02C(&self->state)) {
        M704_RUN(self, self->state);
    }
    if (self->shadow) {
        Hu3DModelObjPosGet(self->mdl, lbl_1_data_5D0, &self->hookPos);
        Hu3DModelPosSetV(self->mdl, &self->pos);
        Hu3DModelRotSetV(self->mdl, &self->unk40);
        if (self->pos.y < 0.0f) {
            Hu3DModelShadowReset(self->mdl);
        } else {
            Hu3DModelShadowSet(self->mdl);
        }
    }
}
#pragma cplusplus reset

/* Item hook: show the model with its shadow and start the path at key 0. */
void fn_1_1999C(M704ITEMHOOK *self)
{
    Hu3DModelAttrReset(self->mdl, 1);
    Hu3DModelAttrReset(self->mdl, 0x40000002);
    Hu3DModelAttrSet(self->mdl, 0x40000001);
    Hu3DModelShadowSet(self->mdl);
    Hu3DMotionTimeSet(self->mdl, 0.0f);
    self->unk40.x = lbl_1_rodata_1628[0].rot.x;
    self->unk40.y = lbl_1_rodata_1628[0].rot.y;
    self->unk40.z = lbl_1_rodata_1628[0].rot.z;
    self->key = 0;
    self->frame = 0;
    self->mode = 0;
    self->shadow = 1;
    M704_SETSTATE(self, lbl_1_data_5DC);
}

/* Item hook: hide the model, drop the shadow, go idle. */
#pragma cplusplus on
/* State change through a by-value ptmf (the copy lands among the call temporaries). */
static void M704ItemHookStateSet(M704ITEMHOOK *self, M704PMF state)
{
    self->state = state;
}

#pragma inline_max_size(38) /* fn_1_29A4 / fn_1_2A20 stay calls */
/* Item hook path state: step the current key; the position follows start -> end and the rotation rot -> rotEnd
 * by the key's interpolation kinds; at the key's end take the next key, and after the last one go to 5E8 (hide). */
extern "C" void fn_1_19A94(M704ITEMHOOK *self)
{
    s32 key = self->key;
    Vec start = lbl_1_rodata_1628[key].start;
    Vec end = lbl_1_rodata_1628[key].end;
    Vec rot = lbl_1_rodata_1628[key].rot;
    Vec rotEnd = lbl_1_rodata_1628[key].rotEnd;
    s32 frames = lbl_1_rodata_1628[key].frames;

    self->frame++;
    if (lbl_1_rodata_1628[key].interp & M704_PATH_END_TARGET_X) {
        end.x = self->target.x;
    }
    if (lbl_1_rodata_1628[key].interp & M704_PATH_START_TARGET_X) {
        start.x = self->target.x;
    }
    switch (lbl_1_rodata_1628[key].interp & 0xFF) {
        case 0:
            *(M704Vec *)&self->pos = fn_1_2B5C(start, end, self->frame, frames);
            break;
        case 1:
            *(M704Vec *)&self->pos = fn_1_2D78(start, end, self->frame, frames);
            break;
        case 2:
            *(M704Vec *)&self->pos = fn_1_2FDC(start, end, self->frame, frames);
            break;
        case 3:
            self->pos.x = fn_1_29A4(start.x, end.x, self->frame, frames);
            self->pos.y = fn_1_2A20(start.y, end.y, self->frame, frames);
            self->pos.z = fn_1_2A20(start.z, end.z, self->frame, frames);
            break;
    }
    switch (lbl_1_rodata_1628[key].rotInterp) {
        case 0:
            *(M704Vec *)&self->unk40 = fn_1_2B5C(rot, rotEnd, self->frame, frames);
            break;
        case 1:
            *(M704Vec *)&self->unk40 = fn_1_2D78(rot, rotEnd, self->frame, frames);
            break;
        case 2:
            *(M704Vec *)&self->unk40 = fn_1_2FDC(rot, rotEnd, self->frame, frames);
            break;
    }
    if (self->frame >= frames) {
        self->frame = 0;
        self->mode = lbl_1_rodata_1628[key].mode;
        if (++self->key >= 5) {
            self->key = 0;
            M704ItemHookStateSet(self, lbl_1_data_5E8);
        }
    }
}
#pragma inline_max_size(512)
#pragma cplusplus reset

void fn_1_19F9C(M704ITEMHOOK *self)
{
    Hu3DModelAttrSet(self->mdl, 1);
    Hu3DModelAttrSet(self->mdl, 0x40000002);
    Hu3DModelShadowReset(self->mdl);
    self->shadow = 0;
    M704_SETSTATE(self, lbl_1_data_5F4);
}

void fn_1_1A028(M704ITEMHOOK *self) { }

/* Runtime ptmf helpers (__ptmf_test / __ptmf_cmpr). */
asm s32 fn_1_1A02C(M704PMF *pmf)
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

/* C equivalent: return !(a->adj == b->adj && a->vtIdx == b->vtIdx && a->fn == b->fn). */
asm s32 fn_1_1A05C(M704PMF *a, M704PMF *b)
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

/* Member call thunks (__ptmf_call / __ptmf_call4). */
asm void fn_1_1A098(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r3, r3, r0
    blt lbl_1A0C4
    lwzx r12, r3, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r3, r3, r0
lbl_1A0C4:
    mtctr r12
    bctr
}

asm void fn_1_1A0CC(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r4, r4, r0
    blt lbl_1A0F8
    lwzx r12, r4, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r4, r4, r0
lbl_1A0F8:
    mtctr r12
    bctr
}

/* fn_1_1A100, renamed in symbols.txt. */
asm void __ptmf_scall(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r3, r3, r0
    cmpwi r11, 0
    blt lbl_1A120
    lwzx r12, r3, r12
    lwzx r12, r12, r11
lbl_1A120:
    mtctr r12
    bctr
}

asm void fn_1_1A128(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r4, r4, r0
    cmpwi r11, 0
    blt lbl_1A148
    lwzx r12, r4, r12
    lwzx r12, r12, r11
lbl_1A148:
    mtctr r12
    bctr
}

/* Binds a ptmf to an object adjustment (__ptmf_cast). */
M704PMF *fn_1_1A150(s32 adj, M704PMF *src, M704PMF *dst)
{
    dst->adj = src->adj + adj;
    dst->vtIdx = src->vtIdx;
    dst->fn = src->fn;
    return dst;
}
