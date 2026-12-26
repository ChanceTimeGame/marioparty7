#include "dolphin.h"
#include "game/frand.h"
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
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"

/* m747: minigame built on the "Sequence Manager Example" template (same engine code as m754/m712).
 * C++ classes with a vtable pointer at +4. Objects are heap allocated. Work structs are guesses from field use. */

extern void *memset(void *dst, int val, u32 n);
extern void OSReport(const char *fmt, ...);

typedef void (*M747VFUNC)(void *self);

/* Base object (C++ class with a vtable); the OMOBJ's work[0] points back at it. */
typedef struct M747Base_s {
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 */ M747VFUNC *vtbl; /* [2] = update */
    /* 0x08 */ s16 prio;
    /* 0x0A */ u16 mdlcnt;
    /* 0x0C */ u16 mtncnt;
} M747BASE; /* size 0x10 */

/* Game manager object (bss_0.game). */
typedef struct M747GameMdl_s {
    /* 0x00 */ s16 mdl;
    /* 0x02 */ u8 flag;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ s16 state;
    /* 0x06 */ s16 unk6;
    /* 0x08 */ f32 tm;
    /* 0x0C */ f32 wait;
} M747GAMEMDL; /* size 0x10 */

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
} M747GAME; /* size 0x128 */

/* Module work (bss_0). */
typedef struct M747Work_s {
    /* 0x00 */ OMOBJMAN *man;
    /* 0x04 */ M747GAME *game;
    /* 0x08 */ void *list;
    /* 0x0C */ void *course[3];
    /* 0x18 */ void *player[2];
    /* 0x20 */ void *obj[8];
} M747WORK; /* size 0x40 */

/* Per-camera work. */
typedef struct M747Cam_s {
    /* 0x00 */ s16 mdl[16]; /* camera motion models, one per loaded motion */
    /* 0x20 */ s16 cur; /* playing motion index, -1 for none */
    /* 0x22 */ u8 playing;
    /* 0x24 */ s16 mode; /* 0 none, 1 shake, 2 wobble, 3 offset */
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
} M747CAM; /* size 0x70 */

typedef struct M747CamWork_s {
    /* 0x00 */ s16 mot[16]; /* loaded camera motions */
    /* 0x20 */ s16 motCnt;
    /* 0x22 */ u8 unk22[2];
    /* 0x24 */ M747CAM cam[1];
} M747CAMWORK; /* size 0x94 */

/* Pointer list with 30 slots (bss_0.list). */
typedef struct M747List_s {
    /* 0x00 */ void *list[30];
    /* 0x78 */ s32 unk78;
} M747LIST; /* size 0x7C */

typedef struct M747Seg_s {
    /* 0x00 */ Vec a;
    /* 0x0C */ Vec b;
} M747SEG; /* size 0x18 */

typedef struct M747SegEnt_s {
    /* 0x00 */ M747SEG *seg;
    /* 0x04 */ Vec d; /* a - b (y unused) */
    /* 0x10 */ f32 lenSq;
} M747SEGENT; /* size 0x14 */

/* Course (heap object, 0x1D0 bytes): wall segments plus up to 10 tracked objects. */
typedef struct M747Course_s {
    /* 0x000 */ M747SEG *segs;
    /* 0x004 */ s32 count;
    /* 0x008 */ M747SEGENT ent[20];
    /* 0x198 */ Vec center;
    /* 0x1A4 */ void *objs[10];
    /* 0x1CC */ s32 unk1CC;
} M747COURSE; /* size 0x1D0 */

void fn_1_144(s16 mode, s16 frame);
void fn_1_164(s16 mode, s16 frame);
void fn_1_168(s16 mode, s16 frame);
void fn_1_16C(s16 mode, s16 frame);
void fn_1_170(s16 mode, s16 frame);
void fn_1_174(s16 mode, s16 frame);
void fn_1_178(s16 mode, s16 frame);
void fn_1_17C(s16 mode, s16 frame);
void fn_1_180(s16 mode, s16 frame);

/* Data */
MGSEQPARAM lbl_1_data_0
    = { 15, 0, fn_1_144, fn_1_164, fn_1_168, fn_1_16C, fn_1_170, fn_1_174, fn_1_178, fn_1_17C, fn_1_180 };
char lbl_1_data_28[] = "******* Sequence Manager Example ObjectSetup *********\n";

/* Bss, declared in reverse so it is emitted in address order. */
f32 lbl_1_bss_E0;
M747CAMWORK lbl_1_bss_48;
f32 lbl_1_bss_40[2];
M747WORK lbl_1_bss_0;
#define M747_CAM(i) (&lbl_1_bss_48.cam[i])

static inline f32 M747VecLen2D(f32 x, f32 y)
{
    return sqrtf(x * x + y * y);
}

/* Pointer-to-member-function style state entry: {this adjust, virtual index (-1 = direct), function}. */
typedef struct M747Pmf_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 idx;
    /* 0x08 */ void *fn;
} M747PMF; /* size 0xC */

/* Physics body registered with the list (bss_0.list) while a ball is alive. */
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
} M747BODY; /* size 0x50 */

/* Tail of M747BODY from pos on (copied as one block). */
typedef struct M747BodyRest_s {
    u32 data[(0x50 - 0xC) / 4];
} M747BODYREST;

/* Field-wise copy of a collision body (all but unk1). */
#define M747_BODY_COPY(dst, src)     do {         (dst).kind = (src).kind;         (dst).id = (src).id;         (dst).shape = (src).shape;         (dst).mask = (src).mask;         (dst).hit = (src).hit;         (dst).block = (src).block;         *(M747BODYREST *)&(dst).pos = *(M747BODYREST *)&(src).pos;     } while (0)

/* Body registered with a course. */
typedef struct M747CBody_s {
    /* 0x00 */ u8 kind;
    /* 0x01 */ u8 unk1;
    /* 0x02 */ s16 id;
    /* 0x04 */ s16 prev;
    /* 0x06 */ u8 unk6[2];
    /* 0x08 */ Vec *pos;
    /* 0x0C */ Vec push; /* push direction set by the walls (y unused) */
    /* 0x18 */ f32 radius;
} M747CBODY; /* size 0x1C */

/* Ball (heap object, 0xEC bytes); created 8 times. */
typedef struct M747Obj_s {
    /* 0x00 */ M747BASE base;
    /* 0x10 */ M747PMF state;
    /* 0x1C */ MGACTOR *actor;
    /* 0x20 */ s16 no;
    /* 0x22 */ s16 colMdl;
    /* 0x24 */ s16 mdl[2];
    /* 0x28 */ s16 unk28; /* 0 while the ball is in play */
    /* 0x2A */ u8 unk2A[2];
    /* 0x2C */ Vec pos;
    /* 0x38 */ Vec startPos;
    /* 0x44 */ Vec vel;
    /* 0x50 */ Vec prevPos;
    /* 0x5C */ u8 unk5C[4];
    /* 0x60 */ f32 quat[4];
    /* 0x70 */ u8 unk70[4];
    /* 0x74 */ s16 unk74;
    /* 0x76 */ u8 hitFlag; /* cleared every frame by the hit helper */
    /* 0x77 */ u8 dropped; /* set when the ball starts to fall off the arena */
    /* 0x78 */ s16 listIdx;
    /* 0x7A */ u8 unk7A[2];
    /* 0x7C */ M747BODY body;
    /* 0xCC */ s16 courseIdx;
    /* 0xCE */ u8 unkCE[2];
    /* 0xD0 */ M747CBODY cbody;
} M747OBJ; /* size 0xEC */

/* Player controller (heap object, 0x168 bytes); one per team. */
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
    /* 0x68 */ u8 unk68[0x74 - 0x68];
    /* 0x74 */ Vec effPos;
    /* 0x80 */ u8 unk80[4];
    /* 0x84 */ s16 hitTimer;
    /* 0x86 */ u8 unk86[2];
    /* 0x88 */ s32 punchTimer; /* frames in the punch mode */
    /* 0x8C */ s32 unk8C;
    /* 0x90 */ u8 unk90[8];
    /* 0x98 */ f32 fallRot;
    /* 0x9C */ u8 unk9C[0xA8 - 0x9C];
    /* 0xA8 */ f32 motSpeed;
    /* 0xAC */ s32 mot[5];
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
    /* 0x164 */ s32 comWait; /* frames spent facing away from the ball */
} M747PLAYER; /* size 0x168 */

/* Prototypes */
void fn_1_C7F8(M747OBJ *obj);
M747LIST *fn_1_73E4(M747LIST *self);
M747COURSE *fn_1_793C(M747COURSE *self);
void fn_1_79C4(M747COURSE *self, M747SEG *seg, s32 count);
M747PLAYER *fn_1_8124(M747PLAYER *self, s32 no, s32 grp);
M747OBJ *fn_1_C238(M747OBJ *self, s16 no, s16 *mdl, Vec *pos);
void fn_1_11F4(M747GAME *game);
void fn_1_1458(M747GAME *game);
void fn_1_154C(M747GAME *game);
void fn_1_9E28(void);
void fn_1_A17C(void);
void fn_1_DA88(void);
void fn_800A7FB0(Quaternion *src, Quaternion *dst);
void fn_1_7CBC(M747COURSE *self, s32 obj, s32 seg);
void fn_1_DA8C(M747OBJ *self);
void fn_1_E9DC(M747OBJ *self);
void fn_1_E61C(M747OBJ *self, s32 team);
void fn_1_DF08(M747OBJ *self, s32 other);
void fn_1_B4E8(M747PLAYER *self);
void fn_1_100(void);
void fn_1_144(s16 mode, s16 frame);
void fn_1_180(s16 mode, s16 frame);
M747BASE *fn_1_288(M747BASE *self, s16 prio, u16 mdlcnt, u16 mtncnt);
M747BASE *fn_1_340(M747BASE *self, s16 del);
void fn_1_3EC(OMOBJ *obj);
M747GAME *fn_1_434(M747GAME *game);
M747GAME *fn_1_518(M747GAME *game, s16 del);
void fn_1_604(M747GAME *game);
void fn_1_B60(M747GAME *game);
void fn_1_11F4(M747GAME *game);
void fn_1_1458(M747GAME *game);
void fn_1_154C(M747GAME *game);
void fn_1_15D0(M747GAME *game);
f32 fn_1_1B68(f32 a, f32 b, s32 cur, s32 max);
f32 fn_1_1BCC(f32 a, f32 b, s32 cur, s32 max);
f32 fn_1_1C48(f32 a, f32 b, s32 cur, s32 max);
f32 fn_1_1CCC(f32 p0, f32 p1, f32 p2, f32 t);
f32 fn_1_1D30(f32 pos, f32 *vel);
#pragma cplusplus on
/* The original's C++ vector class: it has a user constructor, so assigning one copies field by field (lfs/stfs). */
typedef struct M747Vec {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;

    M747Vec &operator=(const M747Vec &o)
    {
        x = o.x;
        y = o.y;
        z = o.z;
        return *this;
    }
} M747Vec;
extern "C" M747Vec fn_1_1D84(Vec a, Vec b, s32 cur, s32 max);
#pragma cplusplus reset
void fn_1_1FA0(Vec *out, Vec *a, Vec *b, s32 cur, s32 max);
void fn_1_2204(Vec *out, Vec *a, Vec *b, s32 cur, s32 max);
void fn_1_2480(Vec *out, Vec *p0, Vec *p1, Vec *p2, f32 t);
u8 fn_1_6FC4(M747BODY *a, M747BODY *b);
void fn_1_26F4(Vec *in, Vec *out);
void fn_1_28A4(f32 *angle);
void fn_1_2944(Vec *rot);
f32 fn_1_2B1C(f32 x, f32 y);
void fn_1_2DF8(s32 *x, s32 *y, f32 max);
void fn_1_3048(f32 *x, f32 *y, f32 max, f32 scale);
void fn_1_3224(Vec *pos, s32 cam);
void fn_1_34BC(s32 seId, Vec pos, f32 volMin, f32 volMax, f32 panMin, f32 panMax, s32 cam);
void fn_1_3B24(s32 seId, Vec *pos, f32 volMin, f32 volMax, f32 panMin, f32 panMax, s32 cam);
f32 fn_1_3EC8(Vec *pos, s32 cam);
void fn_1_3850(s32 seId, Vec *pos, s32 vol, f32 minPan, f32 maxPan, s32 cam);
void *fn_1_40F4(u32 size);
void *fn_1_4124(u32 size);
void fn_1_4154(void *ptr);
void fn_1_417C(void *ptr);
void fn_1_41A4(void);
void fn_1_41E0(void);
void fn_1_4540(s32 cam);
void fn_1_46D8(void);
void fn_1_4780(s32 cam);
void fn_1_4800(s32 dataNum);
void fn_1_4910(s16 idx, s32 cam);
void fn_1_49B8(s16 idx, s32 cam);
void fn_1_4A60(s32 cam);
s32 fn_1_4ACC(s32 cam);
void fn_1_4B64(s32 frames, f32 amp, s32 cam);
void fn_1_4C74(s32 cam);
void fn_1_4F14(s32 cam);
void fn_1_4FC0(s32 cam);
void fn_1_51A4(Vec *pos, Vec *target, s32 cam);
void fn_1_5238(s32 cam);
#pragma cplusplus on
extern "C" M747Vec fn_1_569C(Vec eye, Vec target);
#pragma cplusplus reset
void fn_1_5758(Vec eye, Vec target, s32 cam);
void fn_1_5CE0(OMOBJ *obj);
void fn_1_5D20(s32 cam);
s32 fn_1_6D08(M747BODY *a, M747BODY *b);
s32 fn_1_6DE4(M747BODY *a, M747BODY *b);
s32 fn_1_6EA0(M747BODY *a, M747BODY *b);
s32 fn_1_6F48(Vec *pos, M747BODY *obj);
M747LIST *fn_1_73E4(M747LIST *self);
s16 fn_1_7420(M747LIST *self, void *item);
void fn_1_7474(M747LIST *self, s16 idx);
void fn_1_74A4(M747LIST *self);
M747COURSE *fn_1_793C(M747COURSE *self);
void *fn_1_7978(void *self, s16 del);
void fn_1_79C4(M747COURSE *self, M747SEG *seg, s32 count);
s16 fn_1_7B54(M747COURSE *self, void *obj);
void fn_1_7BB4(M747COURSE *self, s16 idx);
void fn_1_7BE8(M747COURSE *self);
M747PLAYER *fn_1_8124(M747PLAYER *self, s32 no, s32 grp);
void *fn_1_81F0(void *self, s16 del);
M747PLAYER *fn_1_8248(M747PLAYER *self, s16 del);
void fn_1_82E0(M747PLAYER *self);
void fn_1_8788(M747PLAYER *self, u32 mot, u8 force, u8 once, f32 shift);
void fn_1_8840(M747PLAYER *self);
void fn_1_88C8(M747PLAYER *self);
void fn_1_89B8(M747PLAYER *self);
void fn_1_8E8C(M747PLAYER *self);
void fn_1_8FF4(M747PLAYER *self);
void fn_1_9190(register M747PLAYER *thisP);
s32 fn_1_AA08(void);
void fn_1_AA10(M747PLAYER *self);
void fn_1_AAAC(M747PLAYER *self);
void fn_1_AFCC(M747PLAYER *self);
void fn_1_B000(M747PLAYER *self);
void fn_1_B22C(M747PLAYER *self);
void fn_1_BA8C(M747PLAYER *self);
void fn_1_BAB0(MGPLAYER *p);
void fn_1_BCA0(MGPLAYER *p);
void fn_1_BDFC(MGPLAYER *p);
void fn_1_BF6C(MGPLAYER *p);
void fn_1_C130(void);
void fn_1_C1B8(M747BODY *dst, M747OBJ *src);
void *fn_1_C16C(void *self, s16 del);
M747OBJ *fn_1_C238(M747OBJ *self, s16 no, s16 *mdl, Vec *pos);
void *fn_1_C330(void *self, s16 del);
void *fn_1_C388(void *obj, s16 del);
void fn_1_C47C(M747OBJ *self);
void fn_1_C70C(M747OBJ *self, Vec from, Vec p);
void fn_1_C7F8(M747OBJ *self);
void fn_1_C838(M747OBJ *self);
void fn_1_CAC8(register M747OBJ *thisP);
asm s32 fn_1_EE44(M747PMF *pmf);
asm s32 fn_1_EE74(M747PMF *a, M747PMF *b);
asm void fn_1_EEB0(void);
asm void fn_1_EEE4(void);
asm void fn_1_EF18(void);
asm void fn_1_EF40(void);
M747PMF *fn_1_EF68(M747PMF *dst, M747PMF *src, M747PMF *out);
void fn_1_2C50(f32 *x, f32 *y, f32 max);


/* Model load table entry (rodata, 0x20 bytes). */
typedef struct M747Model_s {
    /* 0x00 */ u32 dataNum;
    /* 0x04 */ s32 layer; /* -1 for none */
    /* 0x08 */ u8 shadowMap;
    /* 0x09 */ u8 shadow;
    /* 0x0C */ u32 attr;
    /* 0x10 */ Vec pos;
    /* 0x1C */ char **shadowObjs;
} M747MODEL; /* size 0x20 */

/* Motion load table entry (rodata, 8 bytes). */
typedef struct M747Motion_s {
    /* 0x00 */ u32 dataNum;
    /* 0x04 */ s16 mdl; /* index into the model table */
    /* 0x06 */ u8 attach;
} M747MOTION; /* size 8 */

void fn_1_91D8(M747PLAYER *self);
void fn_1_9904(M747PLAYER *self);
void fn_1_9E2C(M747PLAYER *self);
void fn_1_A180(M747PLAYER *self);
void fn_1_CB30(M747OBJ *self);
void fn_1_CF08(M747OBJ *self);
void fn_1_D1EC(M747OBJ *self);
void fn_1_D70C(M747OBJ *self);

char *lbl_1_data_6C[2] = { "mg747-2F", NULL };

const M747MODEL lbl_1_rodata_10[9] = {
    { 0x7D0000, -1, 0, 0, 0x40000002, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x7D0001, -1, 0, 0, 0x40000002, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x7D0002, 3, 1, 0, 0x40000002, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x7D0003, 3, 1, 0, 0x40000002, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x7D0005, 3, 1, 0, 0x40000001, { 0.0f, 0.0f, 0.0f }, lbl_1_data_6C },
    { 0x7D0006, -1, 0, 0, 1, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x7D0007, -1, 0, 0, 1, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x7D0008, -1, 0, 0, 1, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x7D0004, -1, 0, 0, 1, { 0.0f, 0.0f, 0.0f }, NULL },
};
const M747MOTION lbl_1_rodata_130[3] = {
    { 0x7D0009, 7, 0 },
    { 0x7D000A, 7, 0 },
    { 0x7D000B, 7, 1 },
};
const s16 lbl_1_rodata_148[2] = { 0, 1 };
const Vec lbl_1_rodata_14C[12] = {
    { -640.0f, 0.0f, -512.0f },
    { -775.0f, 0.0f, -325.0f },
    { -775.0f, 0.0f, 325.0f },
    { -640.0f, 0.0f, 512.0f },
    { -775.0f, 0.0f, -375.0f },
    { -775.0f, 0.0f, 375.0f },
    { -640.0f, 0.0f, 512.0f },
    { -50.0f, 0.0f, 512.0f },
    { -50.0f, 0.0f, 512.0f },
    { -50.0f, 0.0f, -512.0f },
    { -50.0f, 0.0f, -512.0f },
    { -640.0f, 0.0f, -512.0f },
};
const Vec lbl_1_rodata_1DC[12] = {
    { 640.0f, 0.0f, 512.0f },
    { 775.0f, 0.0f, 325.0f },
    { 775.0f, 0.0f, -425.0f },
    { 640.0f, 0.0f, -512.0f },
    { 50.0f, 0.0f, -512.0f },
    { 50.0f, 0.0f, 512.0f },
    { 50.0f, 0.0f, 512.0f },
    { 640.0f, 0.0f, 512.0f },
    { 775.0f, 0.0f, 375.0f },
    { 775.0f, 0.0f, -375.0f },
    { 640.0f, 0.0f, -512.0f },
    { 50.0f, 0.0f, -512.0f },
};
const Vec lbl_1_rodata_26C[16] = {
    { -640.0f, 0.0f, -512.0f },
    { -775.0f, 0.0f, -325.0f },
    { -775.0f, 0.0f, 325.0f },
    { -640.0f, 0.0f, 512.0f },
    { 640.0f, 0.0f, 512.0f },
    { 775.0f, 0.0f, 325.0f },
    { 775.0f, 0.0f, -425.0f },
    { 640.0f, 0.0f, -512.0f },
    { -775.0f, 0.0f, -375.0f },
    { -775.0f, 0.0f, 375.0f },
    { -640.0f, 0.0f, 512.0f },
    { 640.0f, 0.0f, 512.0f },
    { 775.0f, 0.0f, 375.0f },
    { 775.0f, 0.0f, -375.0f },
    { 640.0f, 0.0f, -512.0f },
    { -640.0f, 0.0f, -512.0f },
};
const s32 lbl_1_rodata_32C[3] = { 6, 6, 8 };
const Vec lbl_1_rodata_338[4] = { { 0.0f, 836.0f, 1290.0f }, { 0.0f, 75.0f, 0.0f }, { 0.0f, 1830.0f, 2380.0f }, { 0.0f, 167.0f, -122.0f } };
const Vec *lbl_1_data_74[3] = { lbl_1_rodata_14C, lbl_1_rodata_1DC, lbl_1_rodata_26C };

M747VFUNC lbl_1_data_E4[3] = { NULL, NULL, (M747VFUNC)fn_1_B60 };
M747VFUNC lbl_1_data_F0[4] = { NULL, NULL, NULL, NULL };
f32 lbl_1_data_100[2] = { 980.665f, 0.0f };
u32 lbl_1_data_108[9] = { 0xAA0040, 0xAA0041, 0xAA0042, 0xAA0043, 0xAA008C, 0xAA008D, 0xB0001B, 0xB00004, 0 };
u32 lbl_1_data_12C[5] = { 0xB00000, 0xB00001, 0xB00018, 0xB0001F, 0xAA0031 };
f32 lbl_1_data_140 = 980.665f;
M747PMF lbl_1_data_144 = { 0, -1, (void *)fn_1_91D8 };
char lbl_1_data_150[] = "f-itemhook-r";
M747PMF lbl_1_data_160 = { 0, -1, (void *)fn_1_9E2C };
M747PMF lbl_1_data_16C = { 0, -1, (void *)fn_1_9904 };
M747PMF lbl_1_data_178 = { 0, -1, (void *)fn_1_A180 };
M747PMF lbl_1_data_184 = { 0, -1, (void *)fn_1_A180 };
M747PMF lbl_1_data_190 = { 0, -1, (void *)fn_1_9904 };
M747VFUNC lbl_1_data_1D4[3] = { NULL, NULL, (M747VFUNC)fn_1_9190 };
M747PMF lbl_1_data_1E0 = { 0, -1, (void *)fn_1_CB30 };
M747PMF lbl_1_data_1EC = { 0, -1, (void *)fn_1_CF08 };
M747PMF lbl_1_data_1F8 = { 0, -1, (void *)fn_1_D1EC };
M747PMF lbl_1_data_204 = { 0, -1, (void *)fn_1_D70C };
M747PMF lbl_1_data_210 = { 0, -1, (void *)fn_1_D70C };
M747PMF lbl_1_data_21C = { 0, -1, (void *)fn_1_DA88 };
M747PMF lbl_1_data_228 = { 0, -1, (void *)fn_1_D70C };
M747PMF lbl_1_data_234 = { 0, -1, (void *)fn_1_DA88 };
M747PMF lbl_1_data_240 = { 0, -1, (void *)fn_1_DA88 };
M747VFUNC lbl_1_data_24C[3] = { NULL, NULL, (M747VFUNC)fn_1_CAC8 };
const s32 lbl_1_rodata_6A0[2] = { 1, 2 };
void fn_1_4154(void *ptr);

void ObjectSetup(void)
{
    OSReport(lbl_1_data_28);
    memset(&lbl_1_bss_0, 0, sizeof(M747WORK));
    lbl_1_bss_0.man = MgActorObjectSetup();
    fn_1_100();
    MgSeqCreate(&lbl_1_data_0);
}

/* Push body `obj` out of wall segment `seg`: find the closest point of the wall, and if the body overlaps it,
 * move the body to the side of the wall that faces the course center and record the push direction. */
void fn_1_7CBC(M747COURSE *self, s32 obj, s32 seg)
{
    M747CBODY *body = self->objs[obj];
    M747SEGENT *ent = &self->ent[seg];
    M747SEG *wall = ent->seg;
    Vec d = ent->d;
    Vec foot;
    Vec toBody;
    Vec toFoot;
    Vec nrm;
    Vec center;
    f32 lenSq;
    f32 numer;
    f32 t;
    f32 distBody;
    f32 distFoot;
    f32 q;
    f32 dist;
    f32 wallDist;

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
    dist = fn_1_2B1C(d.x, d.z);
    wallDist = fn_1_2B1C(foot.x, foot.z);
    if (dist < body->radius) {
        center = self->center;
        toBody.x = center.x - body->pos->x;
        toBody.y = 0.0f;
        toBody.z = center.z - body->pos->z;
        distBody = fn_1_2B1C(toBody.x, toBody.z);
        toFoot.x = center.x - foot.x;
        toFoot.y = 0.0f;
        toFoot.z = center.z - foot.z;
        distFoot = fn_1_2B1C(toFoot.x, toFoot.z);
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
        fn_1_26F4(&d, &nrm);
        body->pos->x = foot.x + nrm.x * body->radius;
        body->pos->z = foot.z + nrm.z * body->radius;
        body->id = seg;
    }
}

void fn_1_100(void)
{
    M747GAME *game = fn_1_40F4(sizeof(M747GAME));

    if (game) {
        game = fn_1_434(game);
    }
}

void fn_1_144(s16 mode, s16 frame)
{
    MgSeqModeNext();
}

void fn_1_164(s16 mode, s16 frame) { }

void fn_1_168(s16 mode, s16 frame) { }

void fn_1_16C(s16 mode, s16 frame) { }

void fn_1_170(s16 mode, s16 frame) { }

void fn_1_174(s16 mode, s16 frame) { }

void fn_1_178(s16 mode, s16 frame) { }

void fn_1_17C(s16 mode, s16 frame) { }

/* Close phase: delete every object, kill sound. */
void fn_1_180(s16 mode, s16 frame)
{
    void *list;
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 7; i++) {
        fn_1_C388(lbl_1_bss_0.obj[i], 1);
    }
    for (j = 0; j < 2; j++) {
        fn_1_8248(lbl_1_bss_0.player[j], 1);
    }
    for (k = 0; k < 3; k++) {
        fn_1_7978(lbl_1_bss_0.course[k], 1);
    }
    list = lbl_1_bss_0.list;
    if (list) {
        fn_1_4154(list);
    }
    fn_1_518(lbl_1_bss_0.game, 1);
    fn_1_46D8();
    GMesClose();
    HuAudAllStop();
}

/* m747 2B8 */
M747BASE *fn_1_288(M747BASE *self, s16 prio, u16 mdlcnt, u16 mtncnt)
{
    s32 i;

    self->vtbl = lbl_1_data_F0;
    self->prio = prio;
    self->mdlcnt = mdlcnt;
    self->mtncnt = mtncnt;
    self->obj = omAddObjEx(lbl_1_bss_0.man, prio, mdlcnt, mtncnt, -1, fn_1_3EC);
    self->obj->work[0] = (u32)self;
    for (i = 0; i < mdlcnt; i++) {
        self->obj->mdlId[i] = -1;
    }
    return self;
}

/* m747 370 */
M747BASE *fn_1_340(M747BASE *self, s16 del)
{
    s32 i;

    if (self) {
        self->vtbl = lbl_1_data_F0;
        for (i = 0; i < self->mdlcnt; i++) {
            Hu3DModelKill(self->obj->mdlId[i]);
        }
        if (self->obj) {
            omDelObjEx(lbl_1_bss_0.man, self->obj);
        }
        if (del > 0) {
            fn_1_4154(self);
        }
    }
    return self;
}

/* m747 41C */
/* Object callback shared by all classes: call the virtual update. */
#pragma cplusplus on
/* C++ view of M747BASE: the original class dispatches update() virtually. */
class M747BaseV {
public:
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 vtable */
    virtual void update() = 0;
};

extern "C" void fn_1_3EC(OMOBJ *obj)
{
    M747BaseV *self = (M747BaseV *)obj->work[0];

    self->update();
}
#pragma cplusplus reset

void fn_1_604(M747GAME *game);

M747GAME *fn_1_434(M747GAME *game)
{
    fn_1_288(&game->base, 0x67, 9, 3);
    game->base.vtbl = lbl_1_data_E4;
    memset(&game->bgm, 0, 0x118);
    lbl_1_bss_0.game = game;
    fn_1_604(game);
    return game;
}

M747GAME *fn_1_518(M747GAME *game, s16 del)
{
    s32 i;

    if (game) {
        game->base.vtbl = lbl_1_data_E4;
        for (i = 0; i < 15; i++) {
            Hu3DModelKill(game->mdl[i].mdl);
        }
        fn_1_340(&game->base, 0);
        if (del > 0) {
            fn_1_4154(game);
        }
    }
    return game;
}

/* Game setup: lights, models, motions, courses, players and balls. */
void fn_1_604(M747GAME *game)
{
    Vec shadowPos;
    Vec shadowUp;
    Vec shadowTarget;
    s16 mdl;
    s32 ci;
    s32 grp;
    s32 pi;
    s32 mi;
    s32 oi;
    M747LIST *list;
    M747COURSE *course;
    M747PLAYER *plr;
    M747OBJ *ob;
    M747PLAYER *plA;
    M747PLAYER *plB;
    s16 dif;

    game->bgm = -1;
    game->winner = -1;
    fn_1_41E0();
    Hu3DLighInit();
    shadowPos.x = 0.0f;
    shadowPos.y = 15000.0f;
    shadowPos.z = 0.0f;
    shadowUp.x = 0.0f;
    shadowUp.y = 1.0f;
    shadowUp.z = 0.0f;
    shadowTarget.x = 0.0f;
    shadowTarget.y = 0.0f;
    shadowTarget.z = -0.1f;
    Hu3DShadowCreate(8.5f, 5000.0f, 18000.0f);
    Hu3DShadowPosSet(&shadowPos, &shadowUp, &shadowTarget);
    fn_1_11F4(game);
    fn_1_1458(game);
    fn_1_154C(game);
    Hu3DModelLightInfoSet(game->base.obj->mdlId[4], 1);
    Hu3DModelTPLvlSet(game->base.obj->mdlId[0], 0.0f);
    Hu3DModelTPLvlSet(game->base.obj->mdlId[1], 0.0f);
    MgActorColMapMaskSet(0, 2);
    MgActorColMapMaskSet(1, 1);
    list = fn_1_40F4(sizeof(M747LIST));
    if (list) {
        list = fn_1_73E4(list);
    }
    lbl_1_bss_0.list = list;
    for (ci = 0; ci < 3; ci++) {
        course = fn_1_40F4(sizeof(M747COURSE));
        if (course) {
            course = fn_1_793C(course);
        }
        lbl_1_bss_0.course[ci] = course;
        fn_1_79C4(lbl_1_bss_0.course[ci], (M747SEG *)lbl_1_data_74[ci], lbl_1_rodata_32C[ci]);
    }
    for (pi = 0; pi < 4; pi++) {
        grp = GwPlayerConf[pi].grp;
        if (grp >= 0 && grp < 2 && !lbl_1_bss_0.player[grp]) {
            plr = fn_1_40F4(sizeof(M747PLAYER));
            if (plr) {
                plr = fn_1_8124(plr, pi, grp);
            }
            lbl_1_bss_0.player[grp] = plr;
            if (GwPlayerConf[pi].iscom) {
                plA = lbl_1_bss_0.player[grp];
                plA->isCom = 1;
                dif = GwPlayerConf[pi].dif;
                plB = lbl_1_bss_0.player[grp];
                plB->dif = dif;
            }
        }
    }
    {
        s16 colMdl[1] = { 0 };

        colMdl[0] = game->base.obj->mdlId[6];
        {
            Vec offs[8] = { { 0.0f, 0.0f, 0.0f }, { -200.0f, 0.0f, -300.0f }, { -200.0f, 0.0f, 300.0f },
            { -550.0f, 0.0f, -150.0f }, { 200.0f, 0.0f, -300.0f }, { 200.0f, 0.0f, 300.0f },
            { 550.0f, 0.0f, 150.0f }, { -200.0f, 0.0f, 150.0f } };

            for (oi = 0; oi < 8; oi++) {
            ob = fn_1_40F4(sizeof(M747OBJ));
            if (ob) {
                ob = fn_1_C238(ob, oi, colMdl, &offs[oi]);
            }
            lbl_1_bss_0.obj[oi] = ob;
            }
        }
    }
    {
    char *names[15] = { "c01", "c02", "c03", "c04", "c05", "c06", "c07", "c08", "c09", "c10", "c11", "c12", "c13", "c14",
        "c15" };
    Mtx mtx;
    for (mi = 0; mi < 15; mi++) {
        mdl = Hu3DModelLink(game->base.obj->mdlId[7]);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelLayerSet(mdl, 3);
        Hu3DModelAttrSet(mdl, 0x40000001);
        Hu3DModelAttrSet(mdl, 0x40000002);
        Hu3DModelShadowSet(mdl);
        Hu3DModelCameraSet(mdl, 1);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelObjMtxGet(game->base.obj->mdlId[8], names[mi], mtx);
        Hu3DModelMtxSet(mdl, &mtx);
        game->mdl[mi].mdl = mdl;
        game->mdl[mi].flag = 0;
        game->mdl[mi].tm = frandf();
    }
    }
    game->ready = 1;
}

/* Game manager update (vtable slot 2): drives the sequencer phases and the per-frame systems. */
void fn_1_B60(M747GAME *game)
{
    s32 i;
    s32 iEnd;
    s32 iMain;
    s32 l;
    s32 r;
    s32 team;
    M747PLAYER *pl;
    s32 j;
    s32 lMain;
    s32 rMain;
    s32 frame;
    M747OBJ *oMain;
    M747OBJ *oVel;
    M747OBJ *oCnt;
    s32 winFrame;
    s32 flagNo;
    s32 winTmp;
    s32 noTmp;
    s16 win[4];
    Vec pMain;
    Vec p;
    Vec vMain;
    Vec vVel;
    Vec vCnt;

    switch (MgSeqModeGet()) {
        case MGSEQ_MODE_FADEIN:
            switch (game->phase) {
                case 0:
                    MgSeqModeChangeOff();
                    game->sfx = HuAudFXPlay(0x669);
                    game->phase++;
                    break;
                case 1:
                    if (game->introDone) {
                        game->phase = 0;
                        HuAudFXStop(game->sfx);
                        MgSeqModeNext();
                    }
                    break;
            }
            break;
        case MGSEQ_MODE_START:
            if (game->bgm == -1 && MgSeqFrameNoGet() == 4) {
                game->bgm = HuAudBGMPlay(0x35);
            }
            break;
        case MGSEQ_MODE_MAIN:
            lMain = 0;
            rMain = 0;
            for (iMain = 0; iMain < 7; iMain++) {
                oMain = lbl_1_bss_0.obj[iMain];
                vMain = oMain->pos;
                pMain.x = vMain.x;
                pMain.y = vMain.y;
                pMain.z = vMain.z;
                if (pMain.x < -0.0001f) {
                    lMain++;
                } else if (pMain.x > 0.0001f) {
                    rMain++;
                }
            }
            if (lMain != 3 || rMain != 3) {
                game->unbalanced = 1;
            } else {
                game->unbalanced = 0;
            }
            break;
        case MGSEQ_MODE_FINISH:
            if (game->bgm != -1) {
                if (GMesStatGet(MgSeqTimerGMesIDGet()) & 0x10) {
                    HuAudSStreamFadeOut(game->bgm, 1000);
                    game->bgm = -1;
                }
            }
            switch (game->phase) {
                case 0:
                    if (game->unbalanced) {
                        game->phase++;
                    } else {
                        game->phase = 100;
                    }
                    break;
                case 1:
                    for (i = 0; i < 7; i++) {
                        oVel = lbl_1_bss_0.obj[i];
                        vVel = oVel->vel;
                        p.x = vVel.x;
                        p.y = vVel.y;
                        p.z = vVel.z;
                        if (PSVECMag(&p) > 0.0f) {
                            break;
                        }
                    }
                    if (i == 7) {
                        l = 0;
                        r = 0;
                        for (i = 0; i < 7; i++) {
                            oCnt = lbl_1_bss_0.obj[i];
                            vCnt = oCnt->pos;
                            p.x = vCnt.x;
                            p.y = vCnt.y;
                            p.z = vCnt.z;
                            if (p.x < -0.0001f) {
                                l++;
                            } else if (p.x > 0.0001f) {
                                r++;
                            }
                        }
                        if (l < r) {
                            team = 0;
                        } else if (l > r) {
                            team = 1;
                        } else {
                            team = frand() & 1;
                        }
                        for (i = 0; i < 4; i++) {
                            if (team == i) {
                                pl = (&lbl_1_bss_0.player[0])[i];
                                winTmp = pl->winId;
                                win[i] = winTmp;
                                noTmp = pl->no;
                                flagNo = noTmp;
                                if (!_CheckFlag(0x10010)) {
                                    GwPlayer[flagNo].mgCoinBonus = 10;
                                }
                            } else {
                                win[i] = -1;
                            }
                        }
                        MgSeqWinSet(win[0], win[1], win[2], win[3]);
                        game->winner = team;
                        game->phase = 0xFF;
                    }
                    break;
                case 100:
                    MgSeqWinSet(-1, -1, -1, -1);
                    game->phase = 0xFF;
                    break;
            }
            break;
        case MGSEQ_MODE_PREWIN:
            frame = MgSeqFrameNoGet();
            if (frame == 0) {
                game->phase = 0;
            }
            switch (game->phase) {
                case 0:
                    if (frame >= 60) {
                        MgSeqModeNext();
                        game->phase++;
                    }
                    break;
            }
            break;
        case MGSEQ_MODE_WINNER:
            winFrame = MgSeqFrameNoGet();
            if (winFrame == 0) {
                if (game->winner != -1) {
                    {
                        s32 hide[2] = { 2, 3 };

                        Hu3DModelAttrReset(game->base.obj->mdlId[hide[game->winner]], 0x40000002);
                    }
                    {
                        s32 show[2] = { 0, 1 };

                        Hu3DModelAttrReset(game->base.obj->mdlId[show[game->winner]], 0x40000002);
                    }
                    {
                        s32 snd[2] = { 0x668, 0x667 };

                        HuAudFXPlay(snd[game->winner]);
                    }
                } else {
                    Hu3DModelAttrReset(game->base.obj->mdlId[2], 0x40000002);
                    Hu3DModelAttrReset(game->base.obj->mdlId[3], 0x40000002);
                    Hu3DModelAttrReset(game->base.obj->mdlId[0], 0x40000002);
                    Hu3DModelAttrReset(game->base.obj->mdlId[1], 0x40000002);
                    HuAudFXPlay(0x667);
                    HuAudFXPlay(0x668);
                }
                game->sfx = HuAudFXPlay(0x669);
            }
            break;
        case MGSEQ_MODE_FADEOUT:
            if (MgSeqFrameNoGet() == 0) {
                HuAudFXStop(game->sfx);
            }
            break;
    }
    MgActorExec();
    for (j = 0; j < 3; j++) {
        fn_1_7BE8(lbl_1_bss_0.course[j]);
    }
    fn_1_74A4(lbl_1_bss_0.list);
    fn_1_15D0(game);
    for (iEnd = 0; iEnd < 8; iEnd++) {
        if (lbl_1_bss_0.obj[iEnd]) {
            fn_1_C7F8(lbl_1_bss_0.obj[iEnd]);
        }
    }
}

/* Load and set up the 9 stage models. */
void fn_1_11F4(M747GAME *game)
{
    s32 i;
    s32 j;

    for (i = 0; i < 9; i++) {
        game->base.obj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_rodata_10[i].dataNum, 0x10000000, 2));
        if (lbl_1_rodata_10[i].layer != -1) {
            Hu3DModelLayerSet(game->base.obj->mdlId[i], lbl_1_rodata_10[i].layer);
        }
        if (lbl_1_rodata_10[i].shadowMap) {
            if (lbl_1_rodata_10[i].shadowObjs == 0) {
                Hu3DModelShadowMapSet(game->base.obj->mdlId[i]);
            } else {
                for (j = 0; lbl_1_rodata_10[i].shadowObjs[j] != 0; j++) {
                    Hu3DModelShadowMapObjSet(game->base.obj->mdlId[i], lbl_1_rodata_10[i].shadowObjs[j]);
                }
            }
        }
        if (lbl_1_rodata_10[i].shadow) {
            Hu3DModelShadowSet(game->base.obj->mdlId[i]);
        }
        if (lbl_1_rodata_10[i].attr) {
            Hu3DModelAttrSet(game->base.obj->mdlId[i], lbl_1_rodata_10[i].attr);
        }
        if (i == 0) {
            omSetTra(game->base.obj, lbl_1_rodata_10[i].pos.x, lbl_1_rodata_10[i].pos.y, lbl_1_rodata_10[i].pos.z);
        } else {
            Hu3DModelPosSetV(game->base.obj->mdlId[i], (Vec *)&lbl_1_rodata_10[i].pos);
        }
    }
}

/* Load the 3 joint motions. */
void fn_1_1458(M747GAME *game)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        game->base.obj->mtnId[i] = Hu3DJointMotion(game->base.obj->mdlId[lbl_1_rodata_130[i].mdl],
            HuDataSelHeapReadNum(lbl_1_rodata_130[i].dataNum, 0x10000000, 2));
        if (lbl_1_rodata_130[i].attach) {
            Hu3DMotionSet(game->base.obj->mdlId[lbl_1_rodata_130[i].mdl], game->base.obj->mtnId[i]);
        }
    }
}

/* Register the 2 collision models with the actor system. */
void fn_1_154C(M747GAME *game)
{
    s16 colMdl[2];
    s32 i;

    for (i = 0; i < 2; i++) {
        colMdl[i] = game->base.obj->mdlId[lbl_1_rodata_148[i]];
    }
    MgActorColMapInit(colMdl, 2, 12);
}

/* Intro camera and the 15 background characters' dance animation. */
static inline void M747VecCopy(Vec *dst, Vec *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

#pragma cplusplus on
extern "C" void fn_1_15D0(M747GAME *game)
{
    if (!game->ready) {
        return;
    }
    switch (MgSeqModeGet()) {
        case MGSEQ_MODE_FADEIN: {
            s32 i;
            s32 frame = MgSeqFrameNoGet();

            switch (game->introPhase) {
                case 0:
                    if (frame >= 210) {
                        game->introPhase++;
                    }
                    break;
                case 1: {
                    const Vec *camTbl = lbl_1_rodata_338;
                    M747Vec eye;
                    M747Vec target;

                    frame -= 210;
                    eye = fn_1_1D84(camTbl[0], camTbl[2], frame, 60);
                    target = fn_1_1D84(camTbl[1], camTbl[3], frame, 60);
                    fn_1_5758(*(Vec *)&eye, *(Vec *)&target, 0);
                    if (frame >= 60) {
                        game->introPhase++;
                    }
                    break;
                }
                case 2:
                    frame -= 270;
                    if (frame >= 30) {
                        game->introDone = 1;
                        game->introPhase++;
                    }
                    break;
            }
            for (i = 0; i < 15; i++) {
                if (!game->mdl[i].flag) {
                    if ((game->mdl[i].tm -= 1.0f / 60.0f) < 0.0f) {
                        game->mdl[i].flag = 1;
                        Hu3DModelAttrReset(game->mdl[i].mdl, 0x40000002);
                    }
                }
            }
            break;
        }
        case MGSEQ_MODE_PREWIN: {
            s32 frame = MgSeqFrameNoGet();

            if (frame == 0) {
                s32 i;
                const f32 tbl[3][16] = {
                    { 0.10000001f, 0.10000001f, 0.25f, 0.3f, 0.2f, 0.15f, 0.05f, 0.0f, 0.05f, 0.15f, 0.2f, 0.3f, 0.4f, 0.35f, 0.25f,
                        0.1f },
                    { 0.4f, 0.2f, 0.05f, 0.0f, 0.1f, 0.15f, 0.25f, 0.3f, 0.35f, 0.45f, 0.5f, 0.6f, 0.7f, 0.65f, 0.55f,
                        0.1f },
                    { 0.3f, 0.5f, 0.65f, 0.7f, 0.6f, 0.55f, 0.45f, 0.4f, 0.35f, 0.25f, 0.2f, 0.1f, 0.0f, 0.05f, 0.15f,
                        0.1f },
                };
                s32 row = game->winner + 1;

                for (i = 0; i < 15; i++) {
                    Hu3DModelAttrReset(game->mdl[i].mdl, 0x40000001);
                    game->mdl[i].state = 0;
                    game->mdl[i].wait = tbl[row][i];
                    game->mdl[i].tm = tbl[row][15];
                }
            } else {
                s32 i;

                for (i = 0; i < 15; i++) {
                    if (game->mdl[i].flag && Hu3DMotionEndCheck(game->mdl[i].mdl)) {
                        if (game->winner != -1) {
                            Hu3DMotionShiftSet(game->mdl[i].mdl, game->base.obj->mtnId[0], 0.0f, 5.0f, 0x40000001);
                        } else {
                            Hu3DMotionShiftSet(game->mdl[i].mdl, game->base.obj->mtnId[2], 0.0f, 5.0f, 0x40000001);
                            game->mdl[i].state = 100;
                        }
                        game->mdl[i].flag = 0;
                    }
                }
            }
            break;
        }
        case MGSEQ_MODE_WINNER:
        case MGSEQ_MODE_FADEOUT: {
            s32 i;
            s32 frame = MgSeqFrameNoGet();

            for (i = 0; i < 15; i++) {
                switch (game->mdl[i].state) {
                    case 0:
                        if ((game->mdl[i].wait -= 1.0f / 60.0f) >= 0.0f) {
                            break;
                        }
                        Hu3DMotionShiftSet(game->mdl[i].mdl, game->base.obj->mtnId[1], 0.0f, 5.0f, 0);
                        Hu3DModelAttrReset(game->mdl[i].mdl, 0x40000001);
                        game->mdl[i].state++;
                        break;
                    case 1:
                        if (Hu3DMotionEndCheck(game->mdl[i].mdl)) {
                            Hu3DMotionShiftSet(game->mdl[i].mdl, game->base.obj->mtnId[0], 0.0f, 5.0f, 0x40000001);
                            game->mdl[i].wait = game->mdl[i].tm;
                            game->mdl[i].state = 0;
                        }
                        break;
                }
            }
            break;
        }
    }
}

#pragma cplusplus reset

/* Linear step from a to b at cur/max. */
static inline f32 M747Lerp(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * cur / max;
}

/* m747 1E44 */
/* Out-of-line lerp. */
#pragma auto_inline off
f32 fn_1_1B68(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * cur / max;
}
#pragma auto_inline reset

/* m747 1EA8 */
f32 fn_1_1BCC(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * ((cur + 1) * cur >> 1) / ((max + 1) * max >> 1);
}

/* m747 1F24 */
f32 fn_1_1C48(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * (cur * (max * 2 - cur + 1) >> 1) / ((max + 1) * max >> 1);
}

/* m747 1FA8 */
/* Quadratic bezier through p0, p1, p2 at t. */
f32 fn_1_1CCC(f32 p0, f32 p1, f32 p2, f32 t)
{
    return p2 * (t * t) + (p0 * ((1.0f - t) * (1.0f - t)) + p1 * (2.0f * (1.0f - t) * t));
}

/* m747 200C */
/* Integrate one step of a falling velocity: returns the new position. */
f32 fn_1_1D30(f32 pos, f32 *vel)
{
    f32 old = *vel;

    *vel = *vel - lbl_1_bss_40[0];
    old = 0.5f * (old + *vel);
    return pos + old;
}

/* m747 2060 */
/* Linear interpolation of two vectors by cur/max. */
#pragma cplusplus on
extern "C" M747Vec fn_1_1D84(Vec a, Vec b, s32 cur, s32 max)
{
    M747Vec v;

    v.x = M747Lerp(a.x, b.x, cur, max);
    v.y = M747Lerp(a.y, b.y, cur, max);
    v.z = M747Lerp(a.z, b.z, cur, max);
    return v;
}
#pragma cplusplus reset

/* m747 227C */
/* Ease-in interpolation of two vectors. */
void fn_1_1FA0(Vec *out, Vec *a, Vec *b, s32 cur, s32 max)
{
    Vec v;

    v.x = fn_1_1BCC(a->x, b->x, cur, max);
    v.y = fn_1_1BCC(a->y, b->y, cur, max);
    v.z = fn_1_1BCC(a->z, b->z, cur, max);
    *out = v;
}

/* m747 24E0 */
/* Ease-out interpolation of two vectors. */
void fn_1_2204(Vec *out, Vec *a, Vec *b, s32 cur, s32 max)
{
    Vec v;

    v.x = fn_1_1C48(a->x, b->x, cur, max);
    v.y = fn_1_1C48(a->y, b->y, cur, max);
    v.z = fn_1_1C48(a->z, b->z, cur, max);
    *out = v;
}

/* m747 275C */
/* Quadratic bezier of three vectors. */
void fn_1_2480(Vec *out, Vec *p0, Vec *p1, Vec *p2, f32 t)
{
    Vec v;

    v.x = fn_1_1CCC(p0->x, p1->x, p2->x, t);
    v.y = fn_1_1CCC(p0->y, p1->y, p2->y, t);
    v.z = fn_1_1CCC(p0->z, p1->z, p2->z, t);
    *out = v;
}

/* m747 6A18 */
/* Circle `a` (pos + radius) against the XZ segment of `b` (pos to radius/endZ). */
static inline u8 M747XZInside(Vec *pos, M747BODY *obj)
{
    f32 dx = pos->x - obj->pos.x;
    f32 dz = pos->z - obj->pos.z;
    f32 r = obj->radius;

    return dx * dx + dz * dz > r * r ? 0 : 1;
}

u8 fn_1_6FC4(M747BODY *a, M747BODY *b)
{
    f32 cross;
    f32 dist;
    Vec seg;
    Vec ap;
    Vec n;
    Vec nn;
    Vec d;
    Vec hit;

    if (M747XZInside(&b->pos, a)) {
        return 1;
    }
    if (M747XZInside((Vec *)&b->radius, a)) {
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
        fn_1_26F4(&n, &nn);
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

/* Normalize the XZ part of a vector into out (y = 0). */
static inline void M747VecNormXZ(Vec *in, Vec *out)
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

/* m747 29D0 */
#pragma auto_inline off
void fn_1_26F4(Vec *in, Vec *out)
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

/* m747 2B80 */
/* Wrap an angle into [0, 360). */
#pragma dont_inline on
void fn_1_28A4(f32 *angle)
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

/* m747 2C20 */
/* Wrap each component of a rotation vector into [0, 360). */
void fn_1_2944(Vec *rot)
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

/* Length of an XZ vector (sqrt of the sum of squares). */
f32 fn_1_2B1C(f32 x, f32 y)
{
    return sqrtf(x * x + y * y);
}

void fn_1_2DF8(s32 *x, s32 *y, f32 max)
{
    f32 vx;
    f32 vy;
    f32 mag;

    vy = *y;
    vx = *x;
    mag = M747VecLen2D(vx, vy);
    if (mag > max) {
        *x = max * (*x / mag);
        *y = max * (*y / mag);
    }
}

/* m747 3324 */
void fn_1_3048(f32 *x, f32 *y, f32 max, f32 scale)
{
    f32 vx;
    f32 vy;
    f32 mag;
    f32 cur;

    vy = *y;
    vx = *x;
    mag = M747VecLen2D(vx, vy);
    cur = mag;
    if (cur != 0.0f) {
        if (cur > max) {
            cur = max;
        }
        scale *= cur / max;
        *x = scale * (*x / mag);
        *y = scale * (*y / mag);
    }
}

/* m747 3500 */
/* Transform the XZ direction at `pos` into camera space (used for stereo panning). */
void fn_1_3224(Vec *pos, s32 cam)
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
    M747VecNormXZ(&dir, &v);
    mag = PSVECMag(&dir);
    camTarget.x = camPos.x - mag * v.x;
    C_MTXLookAt(mtx, &camPos, &camUp, &camTarget);
    PSMTXMultVecSR(mtx, &n, &n);
    pos->x = n.x;
    pos->y = n.y;
    pos->z = n.z;
}

/* m747 fn_1_34BC */
void fn_1_34BC(s32 seId, Vec pos, f32 volMin, f32 volMax, f32 panMin, f32 panMax, s32 cam)
{
    Vec camPos;
    Vec camUp;
    Vec camTarget;
    Vec dir;
    Vec n;
    Mtx mtx;
    f32 pan;
    f32 volRange;
    f32 inv;
    f32 mag;

    volRange = volMax - volMin;
    Hu3DCameraPosGet(cam, &camPos, &camUp, &camTarget);
    camTarget.y = camPos.y;
    PSVECSubtract(&pos, &camPos, &dir);
    dir.y = 0.0f;
    mag = sqrtf(dir.x * dir.x + dir.z * dir.z);
    if (mag == 0.0f) {
        n.x = 0.0f;
        n.y = 0.0f;
        n.z = 0.0f;
    } else {
        inv = 1.0f / mag;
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
    Hu3D3Dto2D(&pos, (s16)cam, &n);
    if (n.y < 0.0f) {
        n.y = 0.0f;
    } else if (n.y > 480.0f) {
        n.y = 480.0f;
    }
    volRange = volMin + (n.y / 480.0f) * volRange;
    HuAudFXPlayVolPan(seId, volRange, pan);
}

/* m747 3850 */
/* Play sound `seId` panned by where `pos` is relative to camera `cam`; pan is clamped to [minPan, maxPan]. */
void fn_1_3850(s32 seId, Vec *pos, s32 vol, f32 minPan, f32 maxPan, s32 cam)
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
    M747VecNormXZ(&dir, &n);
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

/* m747 fn_1_3B24 */
void fn_1_3B24(s32 seId, Vec *pos, f32 volMin, f32 volMax, f32 panMin, f32 panMax, s32 cam)
{
    Vec camPos;
    Vec camUp;
    Vec camTarget;
    Vec dir;
    Vec n;
    Mtx mtx;
    f32 inv;
    f32 mag;
    f32 pan;
    f32 volRange;

    volRange = volMax - volMin;
    Hu3DCameraPosGet(cam, &camPos, &camUp, &camTarget);
    camTarget.y = camPos.y;
    PSVECSubtract(pos, &camPos, &dir);
    dir.y = 0.0f;
    mag = sqrtf(dir.x * dir.x + dir.z * dir.z);
    if (mag == 0.0f) {
        n.x = 0.0f;
        n.y = 0.0f;
        n.z = 0.0f;
    } else {
        inv = 1.0f / mag;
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
    Hu3D3Dto2D(pos, cam, &n);
    if (n.y < 0.0f) {
        n.y = 0.0f;
    } else if (n.y > 480.0f) {
        n.y = 480.0f;
    }
    volRange = volMin + (n.y / 480.0f) * volRange;
    HuAudFXPanning(seId, pan);
    HuAudFXVolSet(seId, volRange);
}

/* m747 3EC8 */
/* Depth (camera space z) of the direction from camera `cam` to `pos`. */
f32 fn_1_3EC8(Vec *pos, s32 cam)
{
    Vec camPos;
    Vec camUp;
    Vec camTarget;
    Vec dir;
    Vec n;
    Mtx mtx;
    f32 inv;
    f32 mag;

    Hu3DCameraPosGet(cam, &camPos, &camUp, &camTarget);
    camTarget.y = camPos.y;
    PSVECSubtract(pos, &camPos, &dir);
    dir.y = 0.0f;
    mag = sqrtf(dir.x * dir.x + dir.z * dir.z);
    if (mag == 0.0f) {
        n.x = 0.0f;
        n.y = 0.0f;
        n.z = 0.0f;
    } else {
        inv = 1.0f / mag;
        n.x = dir.x * inv;
        n.y = 0.0f;
        n.z = dir.z * inv;
    }
    C_MTXLookAt(mtx, &camPos, &camUp, &camTarget);
    PSMTXMultVecSR(mtx, &dir, &n);
    return n.z;
}

/* m747 3798 */
void *fn_1_40F4(u32 size)
{
    return HuMemDirectMallocNum(0, size, 0x10000000);
}

/* m747 37C8 */
void *fn_1_4124(u32 size)
{
    return HuMemDirectMallocNum(0, size, 0x10000000);
}

#pragma dont_inline on
/* m747 37F8 */
void fn_1_4154(void *ptr)
{
    HuMemDirectFree(ptr);
}
#pragma dont_inline reset

/* m747 3820 */
void fn_1_417C(void *ptr)
{
    HuMemDirectFree(ptr);
}

/* m747 3848 */
void fn_1_41A4(void)
{
    lbl_1_bss_40[0] = (1.0f / 60.0f) * ((1.0f / 60.0f) * lbl_1_data_100[0]);
}

/* m747 3884 */
const f32 view[16] = { 2.0f, 2.0f, 636.0f, 476.0f, 322.0f, 2.0f, 0.0f, 0.0f, 636.0f, 476.0f, 0.0f, 0.0f, 636.0f,
    476.0f, 0.0f, 0.0f };

const f32 pose[24] = { 0.0f, 836.0f, 1290.0f, 0.0f, 75.0f, 0.0f, 0.0f, 1577.0f, 1401.0f, 0.0f, 150.0f, 0.0f, 0.0f,
    1577.0f, 1401.0f, 0.0f, 150.0f, 0.0f, 0.0f, 1577.0f, 1401.0f, 0.0f, 150.0f, 0.0f };

void fn_1_41E0(void)
{
    s32 i;
    s32 p;
    s32 c;
    s32 m;
    s32 mask;

    memset(&lbl_1_bss_48, 0, sizeof(M747CAMWORK));
    for (c = 0; c < 16; c++) {
        lbl_1_bss_48.mot[c] = -1;
    }
    lbl_1_bss_48.motCnt = 0;
    for (m = 0; m < 1; m++) {
        fn_1_4540(m);
    }
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 30.0f, 100.0f, 70000.0f, 1.2f);
    for (i = 0, mask = 1; i < 1; i++, mask <<= 1) {
        Hu3DCameraViewportSet(mask, view[i * 4], view[i * 4 + 1], view[i * 4 + 2], view[i * 4 + 3], 0.0f, 1.0f);
        Hu3DCameraScissorSet(mask, (u32)view[i * 4], (u32)view[i * 4 + 1], (u32)view[i * 4 + 2],
            (u32)view[i * 4 + 3]);
    }
    omAddObjEx(lbl_1_bss_0.man, 0x7FDA, 0, 0, -1, fn_1_5CE0);
    for (p = 0; p < 1; p++) {
        Vec eye;
        Vec target;

        eye.x = pose[p * 6];
        eye.y = pose[p * 6 + 1];
        eye.z = pose[p * 6 + 2];
        target.x = pose[p * 6 + 3];
        target.y = pose[p * 6 + 4];
        target.z = pose[p * 6 + 5];
        fn_1_5758(eye, target, p);
    }
}

/* m747 3BF4 */
void fn_1_4540(s32 cam)
{
    M747CAM *c = M747_CAM(cam);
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

/* m747 3D8C */
/* Kill all camera motions. */
void fn_1_46D8(void)
{
    s32 i;
    s32 j;

    for (i = 0; i < 1; i++) {
        fn_1_4780(i);
    }
    for (j = 0; j < lbl_1_bss_48.motCnt; j++) {
        Hu3DMotionKill(lbl_1_bss_48.mot[j]);
        lbl_1_bss_48.mot[j] = -1;
    }
    lbl_1_bss_48.motCnt = 0;
}

/* m747 3E34 */
void fn_1_4780(s32 cam)
{
    M747CAM *c = M747_CAM(cam);
    s32 i;

    for (i = 0; i < lbl_1_bss_48.motCnt; i++) {
        Hu3DModelKill(c->mdl[i]);
        c->mdl[i] = -1;
    }
}

/* m747 3EB4 */
/* Load a camera motion from data number `dataNum` and create its model for both cameras. */
void fn_1_4800(s32 dataNum)
{
    M747CAM *c;
    s32 i;

    if (lbl_1_bss_48.motCnt < 16) {
        lbl_1_bss_48.mot[lbl_1_bss_48.motCnt] = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
        for (i = 0; i < 1; i++) {
            c = M747_CAM(i);
            c->mdl[lbl_1_bss_48.motCnt] = Hu3DModelCameraCreate(lbl_1_bss_48.mot[lbl_1_bss_48.motCnt], 1 << i);
            Hu3DCameraMotionOff(c->mdl[lbl_1_bss_48.motCnt]);
        }
        lbl_1_bss_48.motCnt++;
    }
}

/* m747 3FC4 */
/* Start camera motion `idx` on camera `cam`, stopping the current one. */
void fn_1_4910(s16 idx, s32 cam)
{
    M747CAM *c = M747_CAM(cam);

    if (c->mdl[idx] != -1) {
        if (c->cur != -1) {
            Hu3DCameraMotionOff(c->mdl[c->cur]);
        }
        Hu3DCameraMotionStart(c->mdl[idx], 1 << cam);
        c->cur = idx;
        c->playing = 1;
    }
}

/* m747 406C */
void fn_1_49B8(s16 idx, s32 cam)
{
    M747CAM *c = M747_CAM(cam);

    if (c->mdl[idx] != -1) {
        if (c->cur != -1) {
            Hu3DCameraMotionOff(c->mdl[c->cur]);
        }
        Hu3DCameraMotionOn(c->mdl[idx], 1 << cam);
        c->cur = idx;
        c->playing = 1;
    }
}

/* m747 4114 */
/* Stop the current camera motion. */
void fn_1_4A60(s32 cam)
{
    M747CAM *c = M747_CAM(cam);

    if (c->cur != -1) {
        Hu3DCameraMotionOff(c->mdl[c->cur]);
        c->cur = -1;
        c->playing = 1;
    }
}

/* m747 4180 */
/* TRUE once a started camera motion has ended. */
s32 fn_1_4ACC(s32 cam)
{
    s32 ret = 0;
    M747CAM *c = M747_CAM(cam);

    if (c->playing == 0) {
        return ret;
    }
    if (c->playing == 1) {
        ret = 1;
    }
    c->playing = Hu3DMotionEndCheck(c->mdl[c->cur]) != 0;
    return ret;
}

/* m747 4224 */
/* Start a camera shake of `frames` frames with amplitude `amp`. */
void fn_1_4B64(s32 frames, f32 amp, s32 cam)
{
    Vec pos;
    Vec target;
    Vec up;
    M747CAM *c = M747_CAM(cam);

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

/* m747 4334 */
/* Per-frame camera shake update. */
#pragma cplusplus on
extern "C" void fn_1_4C74(s32 cam)
{
    Vec pos;
    Vec target;
    M747Vec up;
    Vec shake;
    Vec dPos;
    Vec dTarget;
    M747CAM *c = M747_CAM(cam);
    s32 bit = 1 << cam;

    Hu3DCameraPosGet(bit, &pos, (Vec *)&up, &target);
    if (--c->frames < 0) {
        c->mode = 0;
        up = fn_1_569C(c->savedPos, c->savedTarget);
        Hu3DCameraPosSetV(bit, &c->savedPos, (Vec *)&up, &c->savedTarget);
    } else {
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
        up = fn_1_569C(pos, target);
        Hu3DCameraPosSetV(bit, &pos, (Vec *)&up, &target);
    }
}
#pragma cplusplus reset

/* m747 45D4 */
/* Hold the camera at its current position (wobble mode 2). */
void fn_1_4F14(s32 cam)
{
    Vec pos;
    Vec target;
    Vec up;
    M747CAM *c = M747_CAM(cam);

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

/* m747 4680 */
/* Wobble the camera around the saved position (mode 2 update). */
void fn_1_4FC0(s32 cam)
{
    M747CAM *c = M747_CAM(cam);
    Vec pos = c->savedPos;
    Vec target = c->savedTarget;
    Vec up;
    M747Vec tmp;
    f32 s;

    c->angle += 0.5f;
    fn_1_28A4(&c->angle);
    s = sin(3.141592653589793 * c->angle / 180.0);
    pos.y += 100.0f * s;
    pos.x += 50.0f * s;
    tmp = fn_1_569C(pos, target);
    up.x = tmp.x;
    up.y = tmp.y;
    up.z = tmp.z;
    Hu3DCameraPosSetV(1 << cam, &pos, &up, &target);
    fn_1_5238(cam);
    if (c->stopAtZero == 1) {
        if (c->angle == 0.0f || c->angle == 180.0f) {
            c->stopAtZero = 0;
            c->mode = 0;
        }
    }
}

/* Camera set: store the look-at pair and derive the orbit camera state. */
void fn_1_51A4(Vec *pos, Vec *target, s32 cam)
{
    M747CAM *c = M747_CAM(cam);

    c->savedPos.x = pos->x;
    c->savedPos.y = pos->y;
    c->savedPos.z = pos->z;
    c->savedTarget.x = target->x;
    c->savedTarget.y = target->y;
    c->savedTarget.z = target->z;
    fn_1_5238(cam);
}

/* m747 4BA4 */
/* Derive the orbit camera globals (CenterM/CRotM/CZoomM) from the current camera. */
void fn_1_5238(s32 cam)
{
    M747CAM *c = M747_CAM(cam);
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

/* m747 57BC */
/* Compute the camera up vector for eye looking at target. */
#pragma cplusplus on
extern "C" M747Vec fn_1_569C(Vec eye, Vec target)
{
    Vec worldUp = { 0.0f, 1.0f, 0.0f };
    M747Vec up;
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

/* m747 5878 */
/* Set the camera pose from eye and target, then derive the orbit globals from it. */
void fn_1_5758(Vec eye, Vec target, s32 cam)
{
    M747Vec up = fn_1_569C(eye, target);

    Hu3DCameraPosSetV(1 << cam, &eye, (Vec *)&up, &target);
    fn_1_5238(cam);
}

/* m747 5EC4 */
/* Camera object: update both cameras every frame. */
void fn_1_5CE0(OMOBJ *obj)
{
    s32 i;

    for (i = 0; i < 1; i++) {
        fn_1_5D20(i);
    }
}

/* Camera per-frame update: rebuild the orbit camera (mode 0), shake (mode 1) or wobble (mode 2). */
void fn_1_5D20(s32 cam)
{
    M747CAM *c = M747_CAM(cam);

    if (c->cur != -1) {
        fn_1_5238(cam);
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
                    fn_1_4C74(cam);
                    break;
                case 2:
                    fn_1_4FC0(cam);
                    break;
            }
        }
    }
}

/* m747 675C */
/* Circle overlap test on the XZ plane between two objects (position = trans, radius = rot.x). */
s32 fn_1_6D08(M747BODY *a, M747BODY *b)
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

/* m747 6838 */
/* Sphere overlap test between two objects (position = trans, radius = rot.x). */
#pragma auto_inline off
s32 fn_1_6DE4(M747BODY *a, M747BODY *b)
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
#pragma auto_inline reset

/* m747 68F4 */
/* Circle test plus a height test: TRUE when `a` is not above `b`. */
s32 fn_1_6EA0(M747BODY *a, M747BODY *b)
{
    f32 top;
    f32 diff;

    if (!fn_1_6FC4(a, b)) {
        return 0;
    }
    top = a->pos.y - a->radius;
    diff = top - b->pos.y;
    if (0.0f < diff) {
        return 0;
    }
    return 1;
}

/* m747 699C */
/* TRUE when the XZ point is inside the object's circle (position = trans, radius = rot.x). */
s32 fn_1_6F48(Vec *pos, M747BODY *obj)
{
    f32 dx = pos->x - obj->pos.x;
    f32 dz = pos->z - obj->pos.z;
    f32 r = obj->radius;

    if (dx * dx + dz * dz > r * r) {
        return 0;
    }
    return 1;
}

/* m747 6E38 */
M747LIST *fn_1_73E4(M747LIST *self)
{
    memset(self, 0, sizeof(M747LIST));
    return self;
}

#pragma dont_inline on
/* m747 6E74 */
/* Add an item to the first free slot; returns the slot or -1. */
s16 fn_1_7420(M747LIST *self, void *item)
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
    self->list[i] = item;
    return i;
}
#pragma dont_inline reset

#pragma dont_inline on
/* m747 6EC8 */
void fn_1_7474(M747LIST *self, s16 idx)
{
    if (idx < 0 || idx >= 30) {
        return;
    }
    self->list[idx] = NULL;
}
#pragma dont_inline reset

/* Body collision pass: clear the hit bits, then test every body pair and record which ids touched. */
void fn_1_74A4(M747LIST *self)
{
    s32 i;
    s32 j;
    M747BODY *a;
    M747BODY *b;

    for (i = 0; i < 30; i++) {
        if (self->list[i]) {
            ((M747BODY *)self->list[i])->block = 0;
            ((M747BODY *)self->list[i])->hit = 0;
        }
    }
    for (i = 0; i < 30; i++) {
        a = self->list[i];
        if (a && a->kind && a->mask) {
            for (j = 0; j < 30; j++) {
                b = self->list[j];
                if (b && !(a->block & b->id) && b->kind && i != j && (a->mask & b->id)) {
                    switch (a->shape) {
                        case 0:
                            switch (b->shape) {
                                case 0: {
                                    f32 rb;
                                    f32 ra;
                                    Vec d;
                                    Vec pb;
                                    Vec pa;
                                    u8 hit;

                                    pa = a->pos;
                                    pb = b->pos;
                                    ra = a->radius;
                                    rb = b->radius;
                                    PSVECSubtract(&pa, &pb, &d);
                                    if (PSVECMag(&d) > ra + rb) {
                                        hit = 0;
                                    } else {
                                        hit = 1;
                                    }
                                    if (hit == 1) {
                                        a->hit |= b->id;
                                        b->hit |= a->id;
                                    }
                                    break;
                                }
                                case 1: {
                                    f32 diff;
                                    f32 top;
                                    u8 hit;

                                    if (!fn_1_6FC4(a, b)) {
                                        hit = 0;
                                    } else {
                                        top = a->pos.y - a->radius;
                                        diff = top - b->pos.y;
                                        if (0.0f < diff) {
                                            hit = 0;
                                        } else {
                                            hit = 1;
                                        }
                                    }
                                    if (hit == 1) {
                                        a->hit |= b->id;
                                        b->hit |= a->id;
                                    }
                                    break;
                                }
                                case 2: {
                                    f32 rb;
                                    f32 ra;
                                    Vec d;
                                    Vec pb;
                                    Vec pa;
                                    u8 hit;

                                    pa = a->pos;
                                    pb = b->pos;
                                    pa.y = 0.0f;
                                    pb.y = 0.0f;
                                    ra = a->radius;
                                    rb = b->radius;
                                    PSVECSubtract(&pa, &pb, &d);
                                    if (PSVECMag(&d) > ra + rb) {
                                        hit = 0;
                                    } else {
                                        hit = 1;
                                    }
                                    if (hit == 1) {
                                        a->hit |= b->id;
                                        b->hit |= a->id;
                                    }
                                    break;
                                }
                            }
                            break;
                        case 1:
                            break;
                        case 2:
                            switch (b->shape) {
                                case 2: {
                                    f32 rb;
                                    f32 ra;
                                    Vec d;
                                    Vec pb;
                                    Vec pa;
                                    u8 hit;
    
                                    pa = a->pos;
                                    pb = b->pos;
                                    pa.y = 0.0f;
                                    pb.y = 0.0f;
                                    ra = a->radius;
                                    rb = b->radius;
                                    PSVECSubtract(&pa, &pb, &d);
                                    if (PSVECMag(&d) > ra + rb) {
                                        hit = 0;
                                    } else {
                                        hit = 1;
                                    }
                                    if (hit == 1) {
                                        a->hit |= b->id;
                                        b->hit |= a->id;
                                    }
                                    break;
                                }
                            }
                            break;
                    }
                    a->block |= b->id;
                    b->block |= a->id;
                }
            }
        }
    }
}

/* m747 7390 */
M747COURSE *fn_1_793C(M747COURSE *self)
{
    memset(self, 0, sizeof(M747COURSE));
    return self;
}

/* m747 73CC */
void *fn_1_7978(void *self, s16 del)
{
    if (self) {
        if (del > 0) {
            fn_1_4154(self);
        }
    }
    return self;
}

/* m747 7418 */
/* Build the per-segment table and the course center. */
void fn_1_79C4(M747COURSE *self, M747SEG *seg, s32 count)
{
    M747SEGENT *ent = self->ent;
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

#pragma dont_inline on
/* m747 75A8 */
/* Add a tracked object to the first free slot; returns the slot or -1. */
s16 fn_1_7B54(M747COURSE *self, void *obj)
{
    s32 i;

    for (i = 0; i < 10; i++) {
        if (!self->objs[i]) {
            break;
        }
    }
    if (i < 10) {
        self->objs[i] = obj;
    } else {
        return -1;
    }
    return i;
}
#pragma dont_inline reset

#pragma dont_inline on
/* m747 7608 */
void fn_1_7BB4(M747COURSE *self, s16 idx)
{
    if (idx < 0 || idx >= 10) {
        return;
    }
    self->objs[idx] = NULL;
}
#pragma dont_inline reset

/* Per-frame course update: for every registered solid body, test it against every wall segment. */
void fn_1_7BE8(M747COURSE *self)
{
    s32 i;
    s32 j;
    M747CBODY *b;

    for (i = 0; i < 10; i++) {
        if (self->objs[i]) {
            ((M747CBODY *)self->objs[i])->prev = ((M747CBODY *)self->objs[i])->id;
            ((M747CBODY *)self->objs[i])->id = -1;
            if (((M747CBODY *)self->objs[i])->kind == 1) {
                for (j = 0; j < self->count; j++) {
                    fn_1_7CBC(self, i, j);
                }
            }
        }
    }
}

#pragma inline_depth(0)
M747PLAYER *fn_1_8124(M747PLAYER *self, s32 no, s32 grp)
{
    u8 *mem;

    fn_1_288(&self->base, 0x65, 0, 0);
    self->base.vtbl = lbl_1_data_1D4;
    mem = (u8 *)self + 0x1C;
    memset(mem + 0xC4, 0, 4);
    memset((u8 *)self + 0x1C, 0, 0x114);
    memset((u8 *)self + 0x130, 0, 0x38);
    self->no = no;
    self->grp = grp;
    self->padNo = GwPlayerConf[no].padNo;
    self->curMot = 5;
    fn_1_82E0(self);
    return self;
}

void *fn_1_81F0(void *self, s16 del)
{
    if (self) {
        if (&((M747PLAYER *)self)->cbody) {
            (void)self; // MATCH HACK
        }
        if (del > 0) {
            fn_1_4154(self);
        }
    }
    return self;
}

M747PLAYER *fn_1_8248(M747PLAYER *self, s16 del)
{
    if (self) {
        self->base.vtbl = lbl_1_data_1D4;
        Hu3DLLightKill(self->mdl, self->light);
        Hu3DModelKill(self->mdl);
        Hu3DModelKill(self->mdl2);
        if (&self->mg && &self->body) {
            (void)self; // MATCH HACK
        }
        fn_1_340(&self->base, 0);
        if (del > 0) {
            fn_1_4154(self);
        }
    }
    return self;
}
#pragma inline_depth(smart)

/* Player setup: minigame player, models, light, motions and physics bodies. */
void fn_1_82E0(M747PLAYER *self)
{
    MGACTOR_PARAM param;
    M747GAME *game;
    s32 i;
    s16 mdlIdx;
    s16 mdlA;
    s16 mdlB;

    param.height = 150.0f;
    param.radius = 50.0f;
    param.param = self->grp;
    param.type = 0;
    param.attr = 0;
    param.narrowHook = (void *)fn_1_AA08;
    param.correctHook = NULL;
    self->mg = MgPlayerCreate(self->no, &param, 4, 1, 0x21, lbl_1_data_108);
    self->mdl = self->mg->actor->mdlId;
    self->winId = self->mg->charNo;
    MgPlayerVibrateCreate(self->mg);
    self->mg->omObj->work[3] = (u32)self;
    MgActorGravitySet(self->mg->actor, 80.0f);
    MgActorColMaskSet(self->mg->actor, 1 << self->grp);
    game = lbl_1_bss_0.game;
    mdlA = game->base.obj->mdlId[5];
    mdlB = mdlA;
    mdlIdx = mdlB;
    self->mdl2 = Hu3DModelLink(mdlIdx);
    Hu3DModelHookSet(self->mdl, lbl_1_data_150, self->mdl2);
    Hu3DModelAttrReset(self->mdl2, 1);
    Hu3DModelShadowSet(self->mdl2);
    {
        MGPLAYER_MODE_FUNC funcs[18] = { fn_1_BAB0, NULL, fn_1_BF6C, fn_1_BCA0, NULL, NULL, fn_1_BDFC, NULL, NULL,
            NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL };
        MgPlayerModeFuncSet(self->mg, funcs);
        {
            f32 startX[2] = { -300.0f, 300.0f };
            f32 startZ[2] = { 150.0f, 50.0f };

            self->pos.x = startX[self->grp];
            self->pos.y = 0.0f;
            self->pos.z = startZ[self->grp];
        }
    }
    MgActorPosSet(self->mg->actor, &self->pos);
    self->prevPos.x = self->pos.x;
    self->prevPos.y = self->pos.y;
    self->prevPos.z = self->pos.z;
    Hu3DModelLayerSet(self->mdl, 3);
    Hu3DModelShadowSet(self->mdl);
    Hu3DModelAmbSet(self->mdl, 0.5f, 0.5f, 0.5f);
    self->light = Hu3DLLightCreate(self->mdl, 0.0f, 1000.0f, 0.0f, 0.0f, -1.0f, -1.0f, 0xC0, 0xC0, 0xC0);
    Hu3DLLightInfinitytSet(self->mdl, self->light);
    Hu3DLLightStaticSet(self->mdl, self->light, 1);
    CharEffectLayerSet(7);
    MgPlayerDespawn(self->mg);
    Hu3DModelPosSetV(self->mdl, &self->pos);
    Hu3DModelRotSet(self->mdl, 0.0f, 0.0f, 0.0f);
    self->body.kind = 1;
    self->body.id = lbl_1_rodata_6A0[self->grp];
    self->body.shape = 0;
    self->body.mask = 0;
    self->body.hit = 0;
    self->body.radius = 40.0f;
    self->body.pos.x = self->pos.x;
    self->body.pos.y = self->pos.y;
    self->body.pos.z = self->pos.z;
    fn_1_7420(lbl_1_bss_0.list, &self->body);
    for (i = 0; i < 5; i++) {
        self->mot[i] = CharMotionCreate(self->winId, lbl_1_data_12C[i]);
    }
    CharMotionDataClose(self->winId);
    self->cbody.radius = 50.0f;
    self->cbody.kind = 1;
    self->cbody.pos = &self->mg->actor->pos;
    fn_1_7B54(lbl_1_bss_0.course[self->grp], &self->cbody);
    {
        f32 dirZ[2] = { 0.0f, 180.0f };

        self->isCom = 0;
        self->unk140 = dirZ[self->grp];
    }
    {
        M747PMF st = lbl_1_data_144;

        self->state = st;
    }
}

/* Set the character motion, optionally forcing a restart. */
void fn_1_8788(M747PLAYER *self, u32 mot, u8 force, u8 once, f32 shift)
{
    if (self->curMot == mot && !force) {
        return;
    }
    CharModelAttrSet(self->winId, 0x40000002);
    CharMotionShiftSet(self->winId, mot, 0.0f, shift, !once ? 0x40000001 : 0);
    self->curMot = mot;
}

void fn_1_8840(M747PLAYER *self)
{
    self->prevPos.x = self->pos.x;
    self->prevPos.y = self->pos.y;
    self->prevPos.z = self->pos.z;
    MgActorPosGet(self->mg->actor, &self->pos);
    self->body.pos.x = self->pos.x;
    self->body.pos.y = self->pos.y;
    self->body.pos.z = self->pos.z;
    self->modeAttr = (u16)MgPlayerModeAttrCheck(self->mg, 0x13);
    self->mode = self->mg->mode;
}

/* Read the pad of this player into the stick/button state. */
void fn_1_88C8(M747PLAYER *self)
{
    memset(&self->stk, 0, 0xC);
    self->btnDown = HuPadBtnDown[self->padNo];
    self->btn = HuPadBtn[self->padNo];
    self->stk[0] = HuPadStkX[self->padNo];
    self->stk[1] = HuPadStkY[self->padNo];
}

/* Feed the stick/button state to the minigame player. */
void fn_1_89B8(M747PLAYER *self)
{
    MgPlayerPadSet(self->mg, (s8)(s32)self->stk[0], (s8)(s32)self->stk[1],
        self->btnDown | (HuPadBtnDown[self->mg->padNo] & ~0x300), self->btn | (HuPadBtn[self->mg->padNo] & ~0x300));
}

#pragma dont_inline on
/* Player punch: hit every ball inside a circle in front of the player, then play the hit effect and sound. */
void fn_1_8A68(M747PLAYER *self)
{
    M747BODY hitBody;
    M747BODY ballBody;
    M747BODY tmp;
    Vec pos;
    Vec fwd;
    Vec effPos;
    Vec effRot;
    Vec b;
    Vec a;
    Vec snd;
    Vec *pa;
    Vec *pb;
    Vec *ps;
    f32 ang;
    u8 hit;
    s32 i;

    memset(&hitBody, 0, 4);
    memset(&ballBody, 0, 4);
    pos = self->pos;
    ang = self->mg->actor->rotY;
    hit = 0;
    pos.x += 60.0 * sin(3.141592653589793 * ang / 180.0);
    pos.z += 60.0 * cos(3.141592653589793 * ang / 180.0);
    fwd.x = 30.0 * sin(3.141592653589793 * ang / 180.0);
    fwd.y = 0.0f;
    fwd.z = 30.0 * cos(3.141592653589793 * ang / 180.0);
    hitBody.shape = 0;
    hitBody.radius = 60.0f;
    hitBody.pos.x = pos.x;
    hitBody.pos.y = pos.y;
    hitBody.pos.z = pos.z;
    for (i = 0; i < 7; i++) {
        fn_1_C1B8(&tmp, lbl_1_bss_0.obj[i]);
        M747_BODY_COPY(ballBody, tmp);
        if ((u8)fn_1_6DE4(&hitBody, &ballBody)) {
            fn_1_C70C(lbl_1_bss_0.obj[i], pos, fwd);
            hit = 1;
        }
    }
    if (hit) {
        effPos = self->pos;
        effPos.x += 120.0 * sin(3.141592653589793 * ang / 180.0);
        effPos.z += 120.0 * cos(3.141592653589793 * ang / 180.0);
        effRot.x = effRot.y = effRot.z = 0.0f;
        effRot.y = ang - 180.0f;
        CharEffectHitCreate(1, &effPos, &effRot);
        omVibrate(self->no, 15, 7, 3);
        fn_1_34BC(0x665, effPos, 104.0f, 127.0f, 48.0f, 80.0f, 1);
    }
}
#pragma dont_inline reset

const s32 lbl_1_rodata_6A8[7] = { 4, 8, 16, 32, 64, 128, 256 };

/* Knock the player over when a fast ball hits. */
void fn_1_8E8C(M747PLAYER *self)
{
    s32 i;
    s32 hit;
    M747OBJ *o;
    Vec p;
    Vec v;
    M747PMF st;

    if (self->mg->stunType != 5) {
        hit = self->body.hit;
        for (i = 0; i < 7; i++) {
            if (hit & lbl_1_rodata_6A8[i]) {
                o = (M747OBJ *)lbl_1_bss_0.obj[i];
                v = o->vel;
                p.x = v.x;
                p.y = v.y;
                p.z = v.z;
                if (PSVECMag(&p) >= 10.0f) {
                    self->hitTimer = 0;
                    MgPlayerStunSet(self->mg, 1, 0.0f, -1);
                    st = lbl_1_data_160;
                    self->state = st;
                    omVibrate(self->no, 30, 20, 0);
                    break;
                }
            }
        }
    }
}

/* Push the player out of the ball it overlaps. */
void fn_1_8FF4(M747PLAYER *self)
{
    Vec pos;
    Vec opos;
    Vec d;
    Vec n;
    Vec scaled;
    Vec v;
    f32 pen;
    s32 i;
    s32 hit;
    M747OBJ *o;

    hit = self->body.hit;
    MgActorPosGet(self->mg->actor, &pos);
    for (i = 0; i < 7; i++) {
        if (hit & lbl_1_rodata_6A8[i]) {
            break;
        }
    }
    if (i == 7) {
        return;
    }
    o = lbl_1_bss_0.obj[i];
    v = o->pos;
    opos.x = v.x;
    opos.y = v.y;
    opos.z = v.z;
    PSVECSubtract(&pos, &opos, &d);
    pen = 100.0f - PSVECMag(&d);
    pen = fabsf(pen);
    fn_1_26F4(&d, &n);
    PSVECScale(&n, &scaled, 0.5 * pen);
    PSVECAdd(&pos, &scaled, &pos);
    self->pos.x = pos.x;
    self->pos.y = pos.y;
    self->pos.z = pos.z;
    MgActorPosSetRaw(self->mg->actor, &pos);
}

/* Copy the position of an object. */
static inline void M747ObjPosGet(M747OBJ *o, Vec *dst)
{
    *dst = o->pos;
}

/* fn_1_8FF4 with half the push (used while the player is down). */
static inline void M747PlayerPushOutHalf(M747PLAYER *self)
{
    Vec pos;
    Vec opos;
    Vec d;
    Vec n;
    Vec scaled;
    Vec v;
    f32 pen;
    s32 i;
    s32 hit;

    hit = self->body.hit;
    MgActorPosGet(self->mg->actor, &pos);
    for (i = 0; i < 7; i++) {
        if (hit & lbl_1_rodata_6A8[i]) {
            break;
        }
    }
    if (i == 7) {
        return;
    }
    M747ObjPosGet(lbl_1_bss_0.obj[i], &v);
    opos.x = v.x;
    opos.y = v.y;
    opos.z = v.z;
    PSVECSubtract(&pos, &opos, &d);
    pen = 100.0f - PSVECMag(&d);
    pen = fabsf(pen);
    fn_1_26F4(&d, &n);
    PSVECScale(&n, &scaled, 0.5 * pen);
    PSVECAdd(&pos, &scaled, &pos);
    self->pos.x = pos.x;
    self->pos.y = pos.y;
    self->pos.z = pos.z;
    MgActorPosSetRaw(self->mg->actor, &pos);
}

/* Static object update: run the state function when one is set. */
void fn_1_9190(register M747PLAYER *thisP)
{
    if (fn_1_EE44(&thisP->state)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x10
            bl fn_1_EF18
            nop
        }
    }
}

/* Player state: intro (FADEIN) walk-in and punch demo, then hand over to the normal state in MAIN. */

/* Switch the player state machine to `st`. */
static inline void M747PlayerStateSet(M747PLAYER *self, M747PMF st)
{
    self->state = st;
}

void fn_1_91D8(M747PLAYER *self)
{
    s32 frame = MgSeqFrameNoGet();

    MgPlayerPadSet(self->mg, 0, 0, HuPadBtnDown[self->mg->padNo] & ~0x300, HuPadBtn[self->mg->padNo] & ~0x300);
    switch (MgSeqModeGet()) {
        case 2:
            switch (self->hitTimer) {
                case 0:
                    if (self->grp == 0) {
                        self->hitTimer++;
                    } else {
                        self->hitTimer = 100;
                    }
                    break;
                case 1:
                    if (frame >= 60) {
                        u32 mot;

                        self->hitTimer++;
                        mot = self->mg->omObj->mtnId[1];
                        fn_1_8788(self, mot, TRUE, FALSE, 4.0f);
                    }
                    break;
                case 2:
                    frame -= 60;
                    self->mg->actor->rotY = fn_1_1B68(0.0f, 90.0f, frame, 60);
                    Hu3DModelRotSet(self->mdl, 0.0f, self->mg->actor->rotY, 0.0f);
                    if (frame >= 60) {
                        u32 mot;

                        self->hitTimer++;
                        mot = self->mg->omObj->mtnId[0];
                        fn_1_8788(self, mot, FALSE, FALSE, 4.0f);
                    }
                    break;
                case 3:
                    if (frame >= 150) {
                        u32 mot;

                        self->hitTimer++;
                        mot = self->mg->omObj->mtnId[3];
                        fn_1_8788(self, mot, FALSE, TRUE, 4.0f);
                    }
                    break;
                case 4:
                    if (frame >= 168) {
                        Vec fwd;
                        Vec effPos;
                        Vec effRot;

                        fwd.x = fwd.y = fwd.z = 0.0f;
                        fwd.x = 30.0f;
                        fn_1_C70C(lbl_1_bss_0.obj[7], self->pos, fwd);
                        omVibrate(self->no, 15, 7, 3);
                        effPos = self->pos;
                        effPos.x += 120.0f;
                        effRot.x = effRot.y = effRot.z = 0.0f;
                        effRot.y = 270.0f;
                        CharEffectHitCreate(1, &effPos, &effRot);
                        fn_1_34BC(0x665, effPos, 104.0f, 127.0f, 48.0f, 80.0f, 1);
                        self->hitTimer++;
                    }
                    break;
                case 5:
                    if (frame >= 186) {
                        u32 mot;

                        mot = self->mg->omObj->mtnId[0];
                        fn_1_8788(self, mot, FALSE, FALSE, 4.0f);
                        MgPlayerSpawn(self->mg, &self->pos);
                        MgPlayerComStkOn(self->mg);
                        self->hitTimer = 200;
                    }
                    break;
                case 100:
                    if (frame >= 171) {
                        u32 mot;

                        self->hitTimer++;
                        self->punchTimer = 0;
                        mot = self->mg->omObj->mtnId[4];
                        fn_1_8788(self, mot, FALSE, TRUE, 4.0f);
                    }
                    break;
                case 101:
                    if (Hu3DMotionEndCheck(self->mdl)) {
                        u32 mot;

                        mot = self->mg->omObj->mtnId[0];
                        fn_1_8788(self, mot, FALSE, FALSE, 4.0f);
                        MgPlayerSpawn(self->mg, &self->pos);
                        MgPlayerComStkOn(self->mg);
                        self->hitTimer = 200;
                    }
                    break;
                case 200: {
                    f32 xs[4] = { -300.0f, 300.0f, 0.0f, 0.0f };
                    Vec dest = { 0.0f, 0.0f, 0.0f };

                    dest.x = xs[self->grp];
                    if (MgActorVecChase(self->mg, &dest, 6.0f, 5.0f) == 1) {
                        f32 rot[2] = { 90.0f, -90.0f };

                        self->hitTimer++;
                        MgPlayerComStkOff(self->mg);
                        MgActorRotYSet(self->mg->actor, rot[self->grp]);
                    }
                    break;
                }
            }
            break;
        case 5:
            M747PlayerStateSet(self, lbl_1_data_16C);
            break;
    }
}


/* Player state 0: update from the actor, read the pad or run the COM, punch, get hit, push out of balls. */
void fn_1_9904(M747PLAYER *self)
{
    M747PMF st;

    fn_1_8840(self);
    if (self->isCom == 1) {
        fn_1_AA10(self);
    } else {
        fn_1_88C8(self);
    }
    if (self->mode == 3) {
        if (++self->punchTimer == 0x12) {
            fn_1_8A68(self);
        }
    } else {
        self->punchTimer = 0;
    }
    fn_1_8E8C(self);
    fn_1_8FF4(self);
    fn_1_89B8(self);
    if (MgSeqModeGet() != 5) {
        self->hitTimer = 0;
        st = lbl_1_data_178;
        self->state = st;
    }
}

void fn_1_9E28(void) { }

/* Player state while knocked down: no input, wait for the stun to end, then push out of balls. */
void fn_1_9E2C(M747PLAYER *self)
{
    fn_1_8840(self);
    memset(&self->stk, 0, 0xC);
    if (self->mode != 6) {
        if (MgSeqModeGet() != 5) {
            self->hitTimer = 0;
            {
                M747PMF s1 = lbl_1_data_184;

                self->state = s1;
            }
        } else {
            {
                M747PMF s2 = lbl_1_data_190;

                self->state = s2;
            }
        }
    }
    fn_1_8FF4(self);
    fn_1_89B8(self);
}

void fn_1_A17C(void) { }

/* Player state outside MAIN (intro and result): no input, push out of balls, then play the end motions:
 * mode 6/7 (FINISH, PREWIN) turn the player upright and fall back, mode 8 (WINNER) picks win or lose pose. */
static inline s16 M747WinnerGet(void)
{
    M747GAME *game = lbl_1_bss_0.game;
    return game->winner;
}

void fn_1_A180(M747PLAYER *self)
{
    s32 w;

    fn_1_8840(self);
    memset(&self->stk, 0, 0xC);
    M747PlayerPushOutHalf(self);
    fn_1_89B8(self);
    switch (MgSeqModeGet()) {
        case 6:
            if (MgSeqFrameNoGet() == 0x41) {
                Hu3DModelHookReset(self->mdl);
                Hu3DModelObjPosGet(self->mdl, lbl_1_data_150, &self->effPos);
                self->effPos.z += 40.0f;
                self->effPos.y += 60.0f;
                CharEffectSmokeCreateScale(1, &self->effPos, 1.0f);
                CharEffectLayerSet(3);
                Hu3DModelAttrSet(self->mdl2, 1);
                if (self->hitTimer == 3) {
                    u32 mot = self->mot[0];

                    fn_1_8788(self, mot, TRUE, FALSE, 4.0f);
                } else {
                    u32 mot = self->mot[1];

                    fn_1_8788(self, mot, TRUE, FALSE, 4.0f);
                    self->hitTimer = 12;
                }
            }
        case 7:
            switch (self->hitTimer) {
                case 0:
                    if (self->mg->mode == 0) {
                        MgPlayerDespawn(self->mg);
                        Hu3DModelAttrReset(self->mdl, 1);
                        self->fallRot = self->mg->actor->rotY;
                        self->punchTimer = self->unk8C = 0;
                        self->hitTimer++;
                    }
                    break;
                case 1: {
                    u32 mot = self->mg->omObj->mtnId[1];

                    fn_1_8788(self, mot, FALSE, FALSE, 4.0f);
                    self->hitTimer++;
                    break;
                }
                case 2:
                case 12: {
                    f32 step = 3.0f;

                    if (self->mg->actor->rotY > 0.0f) {
                        if ((self->mg->actor->rotY -= step) <= 0.0f) {
                            self->mg->actor->rotY = 0.0f;
                            if (self->hitTimer == 2) {
                                u32 mot = self->mg->omObj->mtnId[0];

                                fn_1_8788(self, mot, TRUE, FALSE, 4.0f);
                            } else {
                                u32 mot = self->mot[0];

                                fn_1_8788(self, mot, TRUE, FALSE, 4.0f);
                            }
                            self->hitTimer++;
                        }
                    } else {
                        if ((self->mg->actor->rotY += step) >= 0.0f) {
                            self->mg->actor->rotY = 0.0f;
                            if (self->hitTimer == 2) {
                                u32 mot = self->mg->omObj->mtnId[0];

                                fn_1_8788(self, mot, TRUE, FALSE, 4.0f);
                            } else {
                                u32 mot = self->mot[0];

                                fn_1_8788(self, mot, TRUE, FALSE, 4.0f);
                            }
                            self->hitTimer++;
                        }
                    }
                    Hu3DModelRotSet(self->mdl, 0.0f, self->mg->actor->rotY, 0.0f);
                    break;
                }
                case 3:
                case 13:
                    break;
            }
            break;
        case 8:
            if (MgSeqFrameNoGet() == 0) {
                w = M747WinnerGet();

                MgPlayerDespawn(self->mg);
                self->hitTimer = 0;
                if (self->grp == w) {
                    u32 mot = self->mot[3];

                    fn_1_8788(self, mot, TRUE, TRUE, 4.0f);
                } else {
                    self->mg->stunType = 0;
                    MgPlayerSpawn(self->mg, &self->pos);
                    MgPlayerModeSet(self->mg, 2);
                    omVibrate(self->no, 55, 7, 3);
                }
            }
            break;
    }
}

s32 fn_1_AA08(void)
{
    return 1;
}

/* COM player update: decide a stick direction, or count down the reaction timer. */
void fn_1_AA10(M747PLAYER *self)
{
    fn_1_AFCC(self);
    self->comFlag = 0;
    if (self->comTimer <= 0.0f && !self->comFlag) {
        fn_1_AAAC(self);
        fn_1_B4E8(self);
    } else {
        self->comTimer -= 1.0f / 60.0f;
    }
    fn_1_B22C(self);
    fn_1_BA8C(self);
}

/* Move `tp` 50 units sideways (90 degrees off the direction `td`). */
static inline void M747ComPosOffset(Vec *tp, Vec *td)
{
    f32 ang = 90.0f + 57.29578f * atan2f(td->z, td->x);

    fn_1_28A4(&ang);
    tp->x += 50.0 * cos(3.141592653589793 * ang / 180.0);
    tp->z += 50.0 * sin(3.141592653589793 * ang / 180.0);
}

/* COM: pick one of the nearest slow balls on the team's half and a point behind it to run to. */
void fn_1_AAAC(M747PLAYER *self)
{
    Vec cand[16];
    Vec dir[16];
    s32 idx[16];
    Vec tp;
    Vec td;
    s32 count = 0;
    f32 best = 10000.0f;
    Vec me = self->pos;
    Vec pp;
    Vec d;
    Vec p;
    s32 n = 0;
    f32 rng[2][2] = { { -825.0f, 0.0f }, { 0.0f, 825.0f } };
    s32 team = self->grp;
    f32 lo = rng[team][0];
    f32 hi = rng[team][1];
    s32 i;
    f32 dist;

    me.y = 0.0f;
    for (i = 0; i < 7; i++) {
        {
            M747OBJ *o = lbl_1_bss_0.obj[i];
            Vec v = o->vel;

            p.x = v.x;
            p.y = v.y;
            p.z = v.z;
        }
        {
            M747OBJ *o = lbl_1_bss_0.obj[i];
            Vec v = o->pos;

            pp.x = v.x;
            pp.y = v.y;
            pp.z = v.z;
        }
        if (pp.x < lo || pp.x > hi) {
            continue;
        }
        count++;
        if (PSVECMag(&p) >= 20.0f) {
            continue;
        }
        pp.y = 0.0f;
        PSVECSubtract(&pp, &me, &d);
        dist = PSVECMag(&d);
        if (dist < 10.0f + best) {
            if (best - dist >= 100.0f) {
                n = 0;
                idx[n] = i;
                cand[n].x = pp.x;
                cand[n].y = pp.y;
                cand[n].z = pp.z;
                dir[n].x = d.x;
                dir[n].y = d.y;
                dir[n].z = d.z;
                best = dist;
                n++;
            } else {
                idx[n] = i;
                cand[n].x = pp.x;
                cand[n].y = pp.y;
                cand[n].z = pp.z;
                dir[n].x = d.x;
                dir[n].y = d.y;
                dir[n].z = d.z;
                best = dist;
                n++;
            }
        }
    }
    if (best != 10000.0f) {
        s32 r = frand() % n;
        s32 sel = idx[r];

        tp.x = cand[r].x;
        tp.y = cand[r].y;
        tp.z = cand[r].z;
        td.x = dir[r].x;
        td.y = dir[r].y;
        td.z = dir[r].z;
        M747ComPosOffset(&tp, &td);
        self->comTarget = sel;
        self->comPos.x = tp.x;
        self->comPos.y = tp.y;
        self->comPos.z = tp.z;
        self->comDist = best;
        self->comCount = count;
        self->comFlag = 1;
    }
}

void fn_1_AFCC(M747PLAYER *self)
{
    memset(&self->inStk, 0, 0xC);
}

/* Smoothly turn the COM facing angle towards the stick direction and rebuild the stick. */
void fn_1_B000(M747PLAYER *self)
{
    Vec v = { 0.0f, 0.0f, 0.0f };
    f32 ang;
    f32 target;
    f32 diff;
    f32 absd;
    f32 mag;

    v.x = self->inStk[0];
    v.z = self->inStk[1];
    ang = self->unk140;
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
    fn_1_28A4(&ang);
    self->unk140 = ang;
    self->inStk[0] = mag * cos(3.141592653589793 * ang / 180.0);
    self->inStk[1] = mag * sin(3.141592653589793 * ang / 180.0);
}

/* COM: run towards the chosen point. */
void fn_1_B22C(M747PLAYER *self)
{
    Vec d;

    if (self->comFlag) {
        PSVECSubtract(&self->comPos, &self->pos, &d);
        self->inStk[0] = 5.6f * d.x;
        self->inStk[1] = 5.6f * -d.z;
        fn_1_2C50(&self->inStk[0], &self->inStk[1], 56.0f);
        fn_1_B000(self);
    }
}

const f32 lbl_1_rodata_6C4[4] = { 2.25f, 1.5f, 0.75f, 0.0f };
const f32 lbl_1_rodata_6D4[4] = { 2.0f, 1.25f, 0.5f, 0.0f };

/* Whether a ball is free (C++ bool: the ternary stays a byte, no int promotion). */
#pragma cplusplus on
static inline bool M747BallFree(M747OBJ *o)
{
    return o->cbody.id != -1 ? true : false;
}
#pragma cplusplus reset

/* Velocity of the COM's target ball. */
static inline Vec M747ComTargetVel(M747PLAYER *self)
{
    M747OBJ *o = lbl_1_bss_0.obj[self->comTarget];

    return o->vel;
}

/* COM: when facing a usable angle and the target ball is slow, press A (jump/push) if the ball is in reach. */
void fn_1_B4E8(M747PLAYER *self)
{
    M747BODY hitBody;
    M747BODY ballBody;
    M747BODY tmp;

    if (self->mode == 3) {
        return;
    }
    if (self->comCount >= 4 || M747BallFree(lbl_1_bss_0.obj[self->comTarget]) == 1) {
        f32 tbl[2][5] = { { 180.0f, 90.0f, 270.0f, 135.0f, 225.0f }, { 0.0f, 90.0f, 270.0f, 45.0f, 315.0f } };
        s32 grp = self->grp;
        s32 j;
        f32 absd;

        for (j = 0; j < 5; j++) {
            absd = fabsf(tbl[grp][j] - self->unk140);
            if (absd > 180.0f) {
                absd = 360.0f - absd;
            }
            if (absd < 20.0f) {
                return;
            }
        }
        self->comWait = 0;
    } else {
        f32 tbl[2] = { 0.0f, 180.0f };
        s32 grp = self->grp;
        f32 absd;

        absd = fabsf(tbl[grp] - self->unk140);
        if (absd > 180.0f) {
            absd = 360.0f - absd;
        }
        if (absd >= 80.0f && self->comWait < 60) {
            self->comWait++;
            return;
        }
    }
    {
        Vec vel = M747ComTargetVel(self);
        Vec p;
        Vec reach;
        f32 ang;

        if (PSVECMag(&vel) >= 2.0f) {
            return;
        }
        memset(&hitBody, 0, 4);
        memset(&ballBody, 0, 4);
        p = self->pos;
        ang = self->mg->actor->rotY;
        p.x += 60.0 * sin(3.141592653589793 * ang / 180.0);
        p.z += 60.0 * cos(3.141592653589793 * ang / 180.0);
        reach.x = 30.0 * sin(3.141592653589793 * ang / 180.0);
        reach.y = 0.0f;
        reach.z = 30.0 * cos(3.141592653589793 * ang / 180.0);
        hitBody.shape = 0;
        hitBody.radius = 30.000002f;
        hitBody.pos.x = p.x;
        hitBody.pos.y = p.y;
        hitBody.pos.z = p.z;
        fn_1_C1B8(&tmp, lbl_1_bss_0.obj[self->comTarget]);
        M747_BODY_COPY(ballBody, tmp);
        if ((u8)fn_1_6DE4(&hitBody, &ballBody)) {
            self->inBtnDown |= 0x100;
            self->comTimer = lbl_1_rodata_6D4[self->dif] + frandf() * (lbl_1_rodata_6C4[self->dif] - lbl_1_rodata_6D4[self->dif]);
        }
    }
}

void fn_1_BA8C(M747PLAYER *self)
{
    self->stk[0] = self->inStk[0];
    self->stk[1] = self->inStk[1];
    self->btnDown = self->inBtnDown;
    self->btn = self->inBtn;
}

/* Player mode 0: idle/walk/run motion by speed, jump on A. */
void fn_1_BAB0(MGPLAYER *p)
{
    M747PLAYER *pl = (M747PLAYER *)p->omObj->work[3];
    f32 old = pl->motSpeed;
    f32 speed = old;
    s16 mot;
    f32 spd;

    if (p->actor->colGroundAttr & 0x407F) {
        if (MgPlayerAttrCheck(p, 1) == 0 && (HuPadBtnDown[p->padNo] & 0x100)) {
            MgPlayerModeSet(p, 3);
        } else if (p->actionFlag & 1) {
            spd = p->actor->push.x * p->actor->push.x + p->actor->push.z * p->actor->push.z;
            if (spd > 25.0f) {
                mot = 2;
                speed = 1.0f;
            } else if (spd > 0.001) {
                mot = 1;
                speed = 1.0f;
            } else {
                mot = 0;
                speed = 1.0f;
            }
            if (p->motNo != mot) {
                CharMotionShiftSet(p->charNo, p->omObj->mtnId[mot], 0.0f, 5.0f, 0x40000001);
                p->motNo = mot;
            }
        }
    }
    CharMotionSpeedSet(p->charNo, speed);
    Hu3DMotionSpeedSet(p->actor->mdlId, speed);
    pl->motSpeed = speed;
}

/* Player mode 3: jump animation. */
void fn_1_BCA0(MGPLAYER *p)
{
    switch (p->subMode) {
        case 0:
            if (p->motNo != 3) {
                CharMotionShiftSet(p->charNo, p->omObj->mtnId[3], 0.0f, 5.0f, 0);
                p->motNo = 3;
            }
            p->timer = 36.0f;
            MgPlayerAttrSet(p, 0x300);
            p->subMode = 1;
            break;
        case 1:
            if (p->timer > 0.0f) {
                p->timer -= 1.0f;
            } else {
                MgPlayerAttrReset(p, 0x300);
                p->subMode = 2;
            }
            break;
        case 2:
            if (p->motNo != 0) {
                CharMotionShiftSet(p->charNo, p->omObj->mtnId[0], 0.0f, 5.0f, 0x40000001);
                p->motNo = 0;
            }
            MgPlayerModeSet(p, 0);
            break;
    }
}

/* Player mode 6: knocked down, then get back up. */
void fn_1_BDFC(MGPLAYER *p)
{
    switch (p->subMode) {
        case 0:
            if (p->motNo != 5) {
                CharMotionShiftSet(p->charNo, p->omObj->mtnId[5], 0.0f, 5.0f, 0);
                p->motNo = 5;
            }
            p->timer = 30.0f;
            MgPlayerAttrSet(p, 0x300);
            p->stunType = 6;
            p->subMode = 1;
            break;
        case 1:
            if (p->timer > 0.0f) {
                p->timer -= 1.0f;
            } else {
                p->subMode = 2;
            }
            break;
        case 2:
            p->stunType = 5;
            p->stunTime = 90.0f;
            MgPlayerAttrReset(p, 0x300);
            MgPlayerModeSet(p, 0);
            CharMotionShiftSet(p->charNo, p->omObj->mtnId[0], 0.0f, 5.0f, 0x40000001);
            p->motNo = 0;
            break;
    }
}

/* Player mode 2: lock the stick; hold still when the stick is nearly neutral. */
void fn_1_BF6C(MGPLAYER *p)
{
    Vec stk;
    f32 mag;

    switch (p->subMode) {
        case 0:
            CharMotionShiftSet(p->charNo, p->omObj->mtnId[6], 0.0f, 20.0f, 0x40000001);
            MgPlayerModeAttrSet(p, 0x10);
            if (p->actor->colGroundAttr & 0x407F) {
                stk.x = HuPadStkX[p->padNo] / 5.6f;
                stk.y = 0.0f;
                stk.z = HuPadStkY[p->padNo] / 5.6f;
                mag = stk.z * stk.z + (stk.x * stk.x + stk.y * stk.y);
                if (mag < 25.0f) {
                    MgPlayerAttrSet(p, 0x300);
                    p->timer = 10.0f;
                    p->subMode = 1;
                }
            }
            break;
        case 1:
            break;
    }
}

void fn_1_C130(void)
{
    lbl_1_bss_E0 = 0.0166666675f * (0.0166666675f * lbl_1_data_140);
}

void *fn_1_C16C(void *self, s16 del)
{
    if (self) {
        if (del > 0) {
            fn_1_4154(self);
        }
    }
    return self;
}

/* Copy the collision body of ball `src` into `dst` (everything but unk1). No caller uses a result. */
void fn_1_C1B8(M747BODY *dst, M747OBJ *src)
{
    M747BODY *b;
    M747BODY *a;

    dst->kind = src->body.kind;
    dst->id = src->body.id;
    dst->shape = src->body.shape;
    dst->mask = src->body.mask;
    dst->hit = src->body.hit;
    dst->block = src->body.block;
    *(M747BODYREST *)&dst->pos = *(M747BODYREST *)&src->body.pos;
    a = dst;
    b = a;
    (void)b; // MATCH HACK
}

const s32 lbl_1_rodata_8A0[7] = { 4, 8, 16, 32, 64, 128, 256 };

void fn_1_C47C(M747OBJ *self);

#pragma inline_depth(0)
M747OBJ *fn_1_C238(M747OBJ *self, s16 no, s16 *mdl, Vec *pos)
{
    s32 i;
    u8 *mem;
    Vec *src;
    Vec *dst;
    Vec *q;

    fn_1_288(&self->base, 0x66, 0, 0);
    self->base.vtbl = lbl_1_data_24C;
    mem = (u8 *)self + 0x1C;
    memset(mem + 0x60, 0, 4);
    memset((u8 *)self + 0x1C, 0, 0xD0);
    self->no = no;
    for (i = 0; i < 1; i++) {
        (&self->colMdl)[i] = mdl[i];
    }
    self->startPos.x = pos->x;
    self->startPos.y = pos->y;
    self->startPos.z = pos->z;
    src = &self->startPos;
    dst = src;
    q = dst;
    self->pos.x = q->x;
    self->pos.y = q->y;
    self->pos.z = q->z;
    fn_1_C47C(self);
    return self;
}

void *fn_1_C330(void *self, s16 del)
{
    if (self) {
        if (&((M747OBJ *)self)->quat) {
            (void)self; // MATCH HACK
        }
        if (del > 0) {
            fn_1_4154(self);
        }
    }
    return self;
}

#define C388_SELF ((M747OBJ *)obj)

void *fn_1_C388(void *obj, s16 del)
{
    s32 i;

    if (obj) {
        C388_SELF->base.vtbl = lbl_1_data_24C;
        MgPlayerColDisable(C388_SELF->actor);
        for (i = 0; i < 2; i++) {
            Hu3DModelKill(C388_SELF->mdl[i]);
        }
        fn_1_7474(lbl_1_bss_0.list, C388_SELF->listIdx);
        fn_1_7BB4(lbl_1_bss_0.course[2], C388_SELF->courseIdx);
        lbl_1_bss_0.obj[C388_SELF->no] = NULL;
        if (&C388_SELF->actor && &C388_SELF->body) {
            (void)obj; // MATCH HACK
        }
        fn_1_340(&C388_SELF->base, 0);
        if (del > 0) {
            fn_1_4154(obj);
        }
    }
    return obj;
}
#pragma inline_depth(smart)

/* Ball setup: models, actor, physics bodies. */
void fn_1_C47C(M747OBJ *self)
{
    MGACTOR_PARAM param;

    self->mdl[0] = Hu3DModelLink(self->colMdl);
    Hu3DModelAttrReset(self->mdl[0], 1);
    Hu3DModelLayerSet(self->mdl[0], 3);
    Hu3DModelAttrSet(self->mdl[0], 0x40000001);
    Hu3DModelShadowSet(self->mdl[0]);
    Hu3DModelCameraSet(self->mdl[0], 1);
    Hu3DModelRotSet(self->mdl[0], 0.0f, 0.0f, 0.0f);
    self->mdl[1] = Hu3DModelLink(self->colMdl);
    Hu3DModelAttrSet(self->mdl[1], 1);
    param.height = 100.0f;
    param.radius = 1.0f;
    param.param = self->no;
    param.type = 6;
    param.narrowHook = NULL;
    param.correctHook = NULL;
    param.correctHookParam = 0;
    param.attr = 0;
    self->actor = MgActorCreate(&param, self->mdl[1]);
    MgActorPosSet(self->actor, &self->pos);
    MgActorColAttrSet(self->actor, 4);
    MgActorGravitySet(self->actor, 80.0f);
    self->body.kind = 1;
    self->body.id = lbl_1_rodata_8A0[self->no];
    self->body.shape = 0;
    self->body.mask = 0x1FF;
    self->body.hit = 0;
    self->body.radius = 50.0f;
    self->body.pos.x = self->pos.x;
    self->body.pos.y = self->pos.y;
    self->body.pos.z = self->pos.z;
    self->listIdx = fn_1_7420(lbl_1_bss_0.list, &self->body);
    self->cbody.radius = 60.0f;
    self->cbody.kind = 0;
    self->cbody.id = self->cbody.prev = -1;
    self->cbody.pos = &self->pos;
    self->courseIdx = fn_1_7B54(lbl_1_bss_0.course[2], &self->cbody);
    self->quat[0] = 0.0f;
    self->quat[1] = 0.0f;
    self->quat[2] = 0.0f;
    self->quat[3] = 1.0f;
    if (self->no == 7) {
        self->cbody.kind = 1;
    }
    {
        M747PMF st = lbl_1_data_1E0;

        self->state = st;
    }
}

#pragma dont_inline on
/* Add an impulse to the ball velocity, capping its speed. */
void fn_1_C70C(M747OBJ *self, Vec from, Vec p)
{
    Vec n;
    Vec v;
    f32 mag;

    mag = PSVECMag(&self->vel);
    fn_1_26F4(&p, &n);
    v.x = n.x * mag;
    v.y = 0.0f;
    v.z = n.z * mag;
    PSVECAdd(&v, &p, &self->vel);
    if (PSVECMag(&self->vel) > 60.0f) {
        fn_1_26F4(&self->vel, &n);
        self->vel.x = 60.0f * n.x;
        self->vel.z = 60.0f * n.z;
    }
}
#pragma dont_inline reset

void fn_1_C7F8(M747OBJ *self)
{
    Mtx mtx;

    PSMTXQuat(mtx, (Quaternion *)self->quat);
    Hu3DModelMtxSet(self->mdl[0], &mtx);
}

#pragma dont_inline on
/* Ball step: move by the velocity, roll the model, apply friction. */
void fn_1_C838(M747OBJ *self)
{
    Vec cur;
    Vec modelPos;
    Vec d;
    Quaternion q;
    Vec axisIn;
    Vec up;
    Vec nrm;
    Vec axis;
    Vec nv;
    f32 dist;
    f32 ang;
    f32 speed;

    MgActorPosGet(self->actor, &cur);
    self->pos.y = cur.y;
    PSVECAdd(&self->pos, &self->vel, &self->pos);
    modelPos = self->pos;
    modelPos.y += 60.0f;
    Hu3DModelPosSetV(self->mdl[0], &modelPos);
    MgActorPosSetRaw(self->actor, &self->pos);
    self->body.pos.x = self->pos.x;
    self->body.pos.y = self->pos.y;
    self->body.pos.z = self->pos.z;
    PSVECSubtract(&self->pos, &self->startPos, &d);
    d.y = 0.0f;
    dist = PSVECMag(&d);
    if (dist > 0.0f) {
        static const Vec axisInit = { 0.0f, -50.0f, 0.0f };
        static const Vec upInit = { 0.0f, -1.0f, 0.0f };

        axisIn = axisInit;
        axisIn.x = d.x;
        axisIn.z = d.z;
        up = upInit;
        ang = 3.141592653589793 * (2.0 * (dist / 314.1592653589793));
        PSVECNormalize(&axisIn, &nrm);
        PSVECCrossProduct(&nrm, &up, &axis);
        C_QUATRotAxisRad(&q, &axis, ang);
        PSQUATMultiply(&q, (Quaternion *)self->quat, &q);
        fn_800A7FB0(&q, &q);
        self->quat[0] = q.x;
        self->quat[1] = q.y;
        self->quat[2] = q.z;
        self->quat[3] = q.w;
    }
    speed = PSVECMag(&self->vel);
    speed -= 0.15f;
    if (speed < 0.0f) {
        speed = 0.0f;
    }
    fn_1_26F4(&self->vel, &nv);
    self->vel.x = nv.x * speed;
    self->vel.y = 0.0f;
    self->vel.z = nv.z * speed;
    self->startPos.x = self->pos.x;
    self->startPos.y = self->pos.y;
    self->startPos.z = self->pos.z;
}
#pragma dont_inline reset

void fn_1_CAC8(register M747OBJ *thisP)
{
    thisP->prevPos.x = thisP->vel.x;
    thisP->prevPos.y = thisP->vel.y;
    thisP->prevPos.z = thisP->vel.z;
    if (fn_1_EE44(&thisP->state)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x10
            bl fn_1_EF18
            nop
        }
    }
    thisP->unk74 = 0;
}

#pragma dont_inline on
/* Ball state 0: despawn the spare ball (no 7) when the game starts, switch to the playing state at mode 5,
 * and step the ball every frame. */
void fn_1_CB30(M747OBJ *self)
{
    s32 frame = MgSeqFrameNoGet();
    M747PMF st;
    Vec nv;
    Vec axis;
    Vec nrm;
    Vec up;
    Vec axisIn;
    Quaternion q;
    Vec d;
    Vec modelPos;
    Vec cur;
    f32 dist;
    f32 ang;
    f32 speed;

    switch (MgSeqModeGet()) {
        case 2:
            switch (self->unk28) {
                case 0:
                    if (self->no == 7 && self->cbody.id != -1) {
                    if (self) {
                        s32 i;

                        self->base.vtbl = lbl_1_data_24C;
                        MgPlayerColDisable(self->actor);
                        for (i = 0; i < 2; i++) {
                            Hu3DModelKill(self->mdl[i]);
                        }
                        fn_1_7474(lbl_1_bss_0.list, self->listIdx);
                        fn_1_7BB4(lbl_1_bss_0.course[2], self->courseIdx);
                        lbl_1_bss_0.obj[self->no] = NULL;
                        if (&self->actor && &self->body) {
                            (void)self; // MATCH HACK
                        }
                        fn_1_340(&self->base, 0);
                        fn_1_4154(self);
                    }
                    }
                    break;
            }
            break;
        case 5:
            self->cbody.kind = 1;
            st = lbl_1_data_1EC;
            self->state = st;
            break;
    }
    MgActorPosGet(self->actor, &cur);
    self->pos.y = cur.y;
    PSVECAdd(&self->pos, &self->vel, &self->pos);
    modelPos = self->pos;
    modelPos.y += 60.0f;
    Hu3DModelPosSetV(self->mdl[0], &modelPos);
    MgActorPosSetRaw(self->actor, &self->pos);
    self->body.pos.x = self->pos.x;
    self->body.pos.y = self->pos.y;
    self->body.pos.z = self->pos.z;
    PSVECSubtract(&self->pos, &self->startPos, &d);
    d.y = 0.0f;
    dist = PSVECMag(&d);
    if (dist > 0.0f) {
        static const Vec axisInit = { 0.0f, -50.0f, 0.0f };
        static const Vec upInit = { 0.0f, -1.0f, 0.0f };

        axisIn = axisInit;
        axisIn.x = d.x;
        axisIn.z = d.z;
        up = upInit;
        ang = 3.141592653589793 * (2.0 * (dist / 314.1592653589793));
        PSVECNormalize(&axisIn, &nrm);
        PSVECCrossProduct(&nrm, &up, &axis);
        C_QUATRotAxisRad(&q, &axis, ang);
        PSQUATMultiply(&q, (Quaternion *)self->quat, &q);
        fn_800A7FB0(&q, &q);
        self->quat[0] = q.x;
        self->quat[1] = q.y;
        self->quat[2] = q.z;
        self->quat[3] = q.w;
    }
    speed = PSVECMag(&self->vel);
    speed -= 0.15f;
    if (speed < 0.0f) {
        speed = 0.0f;
    }
    fn_1_26F4(&self->vel, &nv);
    self->vel.x = nv.x * speed;
    self->vel.y = 0.0f;
    self->vel.z = nv.z * speed;
    self->startPos.x = self->pos.x;
    self->startPos.y = self->pos.y;
    self->startPos.z = self->pos.z;
}
#pragma dont_inline reset

#pragma inline_depth(1)
/* Ball state 1 (playing): collide with players and balls, move; goes to state 2 when the mode is not 5. */
void fn_1_CF08(M747OBJ *self)
{
    M747PMF tmp;
    Vec nv;
    Vec axis;
    Vec nrm;
    Vec up;
    Vec axisIn;
    Quaternion q;
    Vec d;
    Vec modelPos;
    Vec cur;
    f32 dist;
    f32 ang;
    f32 speed;

    fn_1_E9DC(self);
    fn_1_DA8C(self);
    MgActorPosGet(self->actor, &cur);
    self->pos.y = cur.y;
    PSVECAdd(&self->pos, &self->vel, &self->pos);
    modelPos = self->pos;
    modelPos.y += 60.0f;
    Hu3DModelPosSetV(self->mdl[0], &modelPos);
    MgActorPosSetRaw(self->actor, &self->pos);
    self->body.pos.x = self->pos.x;
    self->body.pos.y = self->pos.y;
    self->body.pos.z = self->pos.z;
    PSVECSubtract(&self->pos, &self->startPos, &d);
    d.y = 0.0f;
    dist = PSVECMag(&d);
    if (dist > 0.0f) {
        static const Vec axisInit = { 0.0f, -50.0f, 0.0f };
        static const Vec upInit = { 0.0f, -1.0f, 0.0f };

        axisIn = axisInit;
        axisIn.x = d.x;
        axisIn.z = d.z;
        up = upInit;
        ang = 3.141592653589793 * (2.0 * (dist / 314.1592653589793));
        PSVECNormalize(&axisIn, &nrm);
        PSVECCrossProduct(&nrm, &up, &axis);
        C_QUATRotAxisRad(&q, &axis, ang);
        PSQUATMultiply(&q, (Quaternion *)self->quat, &q);
        fn_800A7FB0(&q, &q);
        self->quat[0] = q.x;
        self->quat[1] = q.y;
        self->quat[2] = q.z;
        self->quat[3] = q.w;
    }
    speed = PSVECMag(&self->vel);
    speed -= 0.15f;
    if (speed < 0.0f) {
        speed = 0.0f;
    }
    fn_1_26F4(&self->vel, &nv);
    self->vel.x = nv.x * speed;
    self->vel.y = 0.0f;
    self->vel.z = nv.z * speed;
    self->startPos.x = self->pos.x;
    self->startPos.y = self->pos.y;
    self->startPos.z = self->pos.z;
    if (MgSeqModeGet() != 5) {
        tmp = lbl_1_data_1F8;
        self->state = tmp;
    }
}
#pragma inline_depth(smart)

#pragma inline_depth(1)
/* Ball state 2 (after the game): slow down, and when the result is shown let balls fall off the losing side. */
void fn_1_D1EC(M747OBJ *self)
{
    M747PMF st204;
    M747PMF st210;
    M747PMF st21C;
    M747PMF st228;
    M747PMF st234;
    Vec nv;
    Vec axis;
    Vec nrm;
    Vec up;
    Vec axisIn;
    Quaternion q;
    Vec d;
    Vec modelPos;
    Vec cur;
    f32 dist;
    f32 ang;
    f32 speed;

    self->vel.x *= 0.9f;
    self->vel.z *= 0.9f;
    fn_1_E9DC(self);
    fn_1_DA8C(self);
    MgActorPosGet(self->actor, &cur);
    self->pos.y = cur.y;
    PSVECAdd(&self->pos, &self->vel, &self->pos);
    modelPos = self->pos;
    modelPos.y += 60.0f;
    Hu3DModelPosSetV(self->mdl[0], &modelPos);
    MgActorPosSetRaw(self->actor, &self->pos);
    self->body.pos.x = self->pos.x;
    self->body.pos.y = self->pos.y;
    self->body.pos.z = self->pos.z;
    PSVECSubtract(&self->pos, &self->startPos, &d);
    d.y = 0.0f;
    dist = PSVECMag(&d);
    if (dist > 0.0f) {
        static const Vec axisInit = { 0.0f, -50.0f, 0.0f };
        static const Vec upInit = { 0.0f, -1.0f, 0.0f };

        axisIn = axisInit;
        axisIn.x = d.x;
        axisIn.z = d.z;
        up = upInit;
        ang = 3.141592653589793 * (2.0 * (dist / 314.1592653589793));
        PSVECNormalize(&axisIn, &nrm);
        PSVECCrossProduct(&nrm, &up, &axis);
        C_QUATRotAxisRad(&q, &axis, ang);
        PSQUATMultiply(&q, (Quaternion *)self->quat, &q);
        fn_800A7FB0(&q, &q);
        self->quat[0] = q.x;
        self->quat[1] = q.y;
        self->quat[2] = q.z;
        self->quat[3] = q.w;
    }
    speed = PSVECMag(&self->vel);
    speed -= 0.15f;
    if (speed < 0.0f) {
        speed = 0.0f;
    }
    fn_1_26F4(&self->vel, &nv);
    self->vel.x = nv.x * speed;
    self->vel.y = 0.0f;
    self->vel.z = nv.z * speed;
    self->startPos.x = self->pos.x;
    self->startPos.y = self->pos.y;
    self->startPos.z = self->pos.z;
    if (MgSeqModeGet() == 8) {
        s32 winner = M747WinnerGet();

        if (winner == -1) {
            MgActorGravitySet(self->actor, 80.0f);
            self->actor->velY = 0.0f;
            self->actor->push.y = 0.0f;
            self->dropped = 1;
            st204 = lbl_1_data_204;
            self->state = st204;
        } else if (winner == 0) {
            if (self->pos.x > 0.0f) {
                MgActorGravitySet(self->actor, 80.0f);
                self->actor->velY = 0.0f;
                self->actor->push.y = 0.0f;
                st210 = lbl_1_data_210;
                self->state = st210;
            } else {
                st21C = lbl_1_data_21C;
                self->state = st21C;
            }
        } else {
            if (self->pos.x < 0.0f) {
                MgActorGravitySet(self->actor, 80.0f);
                self->actor->velY = 0.0f;
                self->actor->push.y = 0.0f;
                st228 = lbl_1_data_228;
                self->state = st228;
            } else {
                st234 = lbl_1_data_234;
                self->state = st234;
            }
        }
    }
}
#pragma inline_depth(smart)

/* Ball state 3 (falling): keep moving; stop casting a shadow when it is low, hand over to state 6 far below. */
void fn_1_D70C(M747OBJ *self)
{
    M747PMF st;
    Vec nv;
    Vec axis;
    Vec nrm;
    Vec up;
    Vec axisIn;
    Quaternion q;
    Vec d;
    Vec modelPos;
    Vec cur;
    f32 dist;
    f32 ang;
    f32 speed;

    MgActorPosGet(self->actor, &self->pos);
    MgActorPosGet(self->actor, &cur);
    self->pos.y = cur.y;
    PSVECAdd(&self->pos, &self->vel, &self->pos);
    modelPos = self->pos;
    modelPos.y += 60.0f;
    Hu3DModelPosSetV(self->mdl[0], &modelPos);
    MgActorPosSetRaw(self->actor, &self->pos);
    self->body.pos.x = self->pos.x;
    self->body.pos.y = self->pos.y;
    self->body.pos.z = self->pos.z;
    PSVECSubtract(&self->pos, &self->startPos, &d);
    d.y = 0.0f;
    dist = PSVECMag(&d);
    if (dist > 0.0f) {
        static const Vec axisInit = { 0.0f, -50.0f, 0.0f };
        static const Vec upInit = { 0.0f, -1.0f, 0.0f };

        axisIn = axisInit;
        axisIn.x = d.x;
        axisIn.z = d.z;
        up = upInit;
        ang = 3.141592653589793 * (2.0 * (dist / 314.1592653589793));
        PSVECNormalize(&axisIn, &nrm);
        PSVECCrossProduct(&nrm, &up, &axis);
        C_QUATRotAxisRad(&q, &axis, ang);
        PSQUATMultiply(&q, (Quaternion *)self->quat, &q);
        fn_800A7FB0(&q, &q);
        self->quat[0] = q.x;
        self->quat[1] = q.y;
        self->quat[2] = q.z;
        self->quat[3] = q.w;
    }
    speed = PSVECMag(&self->vel);
    speed -= 0.15f;
    if (speed < 0.0f) {
        speed = 0.0f;
    }
    fn_1_26F4(&self->vel, &nv);
    self->vel.x = nv.x * speed;
    self->vel.y = 0.0f;
    self->vel.z = nv.z * speed;
    self->startPos.x = self->pos.x;
    self->startPos.y = self->pos.y;
    self->startPos.z = self->pos.z;
    if (self->dropped == 0 && self->pos.y < -60.0f && fabsf(self->pos.x) < 80.0f) {
        Hu3DModelShadowReset(self->mdl[0]);
    }
    if (self->pos.y < -5000.0f) {
        st = lbl_1_data_240;
        self->state = st;
    }
}

void fn_1_DA88(void) { }

const s32 lbl_1_rodata_898[2] = { 1, 2 };
const f32 lbl_1_rodata_918[8] = { -1.0f, 1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, -1.0f };
const f32 lbl_1_rodata_938[8] = { -1.0f, 0.0f, 0.0f, 0.7f, 1.0f, 0.0f, 0.0f, -0.7f };
const f32 lbl_1_rodata_958[4] = { 90.0f, 180.0f, 270.0f, 0.0f };

#pragma inline_depth(1)
/* Ball vs. wall: reflect the velocity off the wall segment touched this frame (0-3 diagonal walls, 4-7 end walls)
 * and play the hit effect and sound when the ball is fast enough. */
void fn_1_DA8C(M747OBJ *self)
{
    s32 k;
    f32 speed;
    Vec pos;
    Vec rot;
    Vec v;
    Vec nrm;
    Vec inc;
    Vec out;
    Vec hpos;
    Vec hrot;
    Vec snd;
    Vec hsnd;
    Vec *ps;
    Vec *hps;

    if (self->cbody.id != -1 && self->cbody.id != self->cbody.prev) {
        switch (self->cbody.id) {
            case 4:
            case 5:
            case 6:
            case 7:
                k = self->cbody.id - 4;
                self->vel.x *= lbl_1_rodata_918[k * 2];
                self->vel.z *= lbl_1_rodata_918[k * 2 + 1];
                if (PSVECMag(&self->vel) >= 5.0f) {
                    pos.x = 20.0f * lbl_1_rodata_938[k * 2];
                    pos.y = 0.0f;
                    pos.z = 20.0f * lbl_1_rodata_938[k * 2 + 1];
                    rot.x = 0.0f;
                    rot.y = lbl_1_rodata_958[k];
                    rot.z = 0.0f;
                    PSVECAdd(&pos, &self->pos, &pos);
                    CharEffectHitCreate(1, &pos, &rot);
                    fn_1_34BC(0x666, pos, 104.0f, 127.0f, 48.0f, 80.0f, 1);
                }
                break;
            case 0:
            case 1:
            case 2:
            case 3:
                speed = fn_1_2B1C(self->vel.z, self->vel.x);
                v.x = self->cbody.push.x;
                v.y = 0.0f;
                v.z = self->cbody.push.z;
                fn_1_26F4(&v, &nrm);
                v.x = -self->vel.x;
                v.y = 0.0f;
                v.z = -self->vel.z;
                fn_1_26F4(&v, &inc);
                v.x = 2.0f * nrm.x - inc.x;
                v.y = 0.0f;
                v.z = 2.0f * nrm.z - inc.z;
                fn_1_26F4(&v, &out);
                PSVECScale(&out, &self->vel, speed);
                if (PSVECMag(&self->vel) >= 5.0f) {
                    hpos.x = 5.0f * -nrm.x;
                    hpos.y = 0.0f;
                    hpos.z = 5.0f * -nrm.z;
                    hrot.x = 0.0f;
                    hrot.y = 57.29578f * atan2f(self->cbody.push.x, self->cbody.push.z);
                    hrot.z = 0.0f;
                    PSVECAdd(&hpos, &self->pos, &hpos);
                    CharEffectHitCreate(1, &hpos, &hrot);
                    fn_1_34BC(0x666, hpos, 104.0f, 127.0f, 48.0f, 80.0f, 1);
                }
                break;
        }
    }
}
#pragma inline_depth(smart)

/* Last frame position of player `team`. */
static inline Vec M747PlayerPrevPos(s32 team)
{
    M747PLAYER *pl = lbl_1_bss_0.player[team];

    return pl->prevPos;
}

/* Ball bounces off the player `team`: the velocity turns around the line between them and the ball is pushed out. */
void fn_1_E61C(M747OBJ *self, s32 team)
{
    Vec pos = self->pos;
    Vec plPos = M747PlayerPrevPos(team);
    Vec vel = self->vel;
    Vec d;
    Vec sc;
    Vec d2;
    Vec n;
    f32 mag = PSVECMag(&vel);
    f32 ang1;
    f32 refl;
    f32 ang2;
    f32 diff;
    f32 absd;
    f32 push;

    if (mag != 0.0f) {
        PSVECSubtract(&plPos, &pos, &d);
        ang1 = 57.29578f * atan2f(d.z, d.x);
        ang2 = 57.29578f * atan2f(vel.z, vel.x);
        diff = ang1 - ang2;
        absd = fabsf(diff);
        if (absd > 180.0f) {
            absd = 360.0f - absd;
        }
        refl = ang2 - diff;
        mag = absd * mag / 180.0f;
        vel.x = mag * cos(3.141592653589793 * refl / 180.0);
        vel.y = 0.0f;
        vel.z = mag * sin(3.141592653589793 * refl / 180.0);
    } else {
        vel.x = vel.y = vel.z = 0.0f;
    }
    PSVECSubtract(&pos, &plPos, &d2);
    push = 100.0f - PSVECMag(&d2);
    push = 2.0f + fabsf(push);
    fn_1_26F4(&d2, &n);
    PSVECScale(&n, &sc, 0.3f * push);
    PSVECAdd(&pos, &sc, &pos);
    M747VecCopy(&self->vel, &vel);
    M747VecCopy(&self->pos, &pos);
}


/* Position and previous position of ball `i`. */
static inline Vec M747ObjPos(s32 i)
{
    M747OBJ *o = lbl_1_bss_0.obj[i];

    return o->pos;
}

static inline Vec M747ObjPrevPos(s32 i)
{
    M747OBJ *o = lbl_1_bss_0.obj[i];

    return o->prevPos;
}

/* Ball to ball collision: `self` bounces off ball `other` (index into bss_0.obj) and also gets the other ball's
 * velocity added; only `self` is changed. */
void fn_1_DF08(M747OBJ *self, s32 other)
{
    Vec pos = self->pos;
    Vec opos = M747ObjPos(other);
    Vec vel = self->vel;
    Vec ovel = M747ObjPrevPos(other);
    Vec sum;
    f32 mag = PSVECMag(&vel);
    f32 omag = PSVECMag(&ovel);
    Vec d1;
    Vec d2;
    Vec n1;
    Vec n2;
    Vec sc;
    f32 ang1;
    f32 refl;
    f32 ang2;
    f32 diff;
    f32 absd;
    f32 push;

    PSVECSubtract(&opos, &pos, &d1);
    fn_1_26F4(&d1, &n1);
    PSVECSubtract(&pos, &opos, &d2);
    fn_1_26F4(&d2, &n2);
    if (mag != 0.0f) {
        ang1 = 57.29578f * atan2f(d1.z, d1.x);
        ang2 = 57.29578f * atan2f(vel.z, vel.x);
        diff = ang1 - ang2;
        absd = fabsf(diff);
        if (absd > 180.0f) {
            absd = 360.0f - absd;
        }
        refl = ang2 - diff;
        mag = absd * mag / 180.0f;
        vel.x = mag * cos(3.141592653589793 * refl / 180.0);
        vel.y = 0.0f;
        vel.z = mag * sin(3.141592653589793 * refl / 180.0);
    } else {
        vel.x = vel.y = vel.z = 0.0f;
    }
    if (omag != 0.0f) {
        f32 orefl;
        f32 oang1 = 57.29578f * atan2f(d2.z, d2.x);
        f32 oang2 = 57.29578f * atan2f(ovel.z, ovel.x);
        f32 oabsd = fabsf(oang1 - oang2);

        if (oabsd > 180.0f) {
            oabsd = 360.0f - oabsd;
        }
        orefl = oang1;
        omag = (180.0f - oabsd) * omag / 180.0f;
        ovel.x = omag * cos(3.141592653589793 * orefl / 180.0);
        ovel.y = 0.0f;
        ovel.z = omag * sin(3.141592653589793 * orefl / 180.0);
    } else {
        ovel.x = ovel.y = ovel.z = 0.0f;
    }
    push = 100.0f - PSVECMag(&d2);
    push = 2.0f + fabsf(push);
    PSVECScale(&n2, &sc, push);
    PSVECAdd(&pos, &sc, &pos);
    if (PSVECMag(&self->vel) >= 5.0f) {
        Vec effPos;
        Vec effRot;
        Vec snd;
        Vec *pSnd;

        effPos.x = 50.0f * n1.x;
        effPos.y = 0.0f;
        effPos.z = 50.0f * n1.z;
        effRot.x = 0.0f;
        effRot.y = 57.29578f * atan2f(d2.x, d2.z);
        effRot.z = 0.0f;
        PSVECAdd(&effPos, &self->pos, &effPos);
        CharEffectHitCreate(1, &effPos, &effRot);
        fn_1_34BC(0x666, effPos, 104.0f, 127.0f, 48.0f, 80.0f, 1);
    }
    sum.x = vel.x;
    sum.y = vel.y;
    sum.z = vel.z;
    PSVECAdd(&sum, &ovel, &sum);
    self->vel.x = sum.x;
    self->vel.y = sum.y;
    self->vel.z = sum.z;
    M747VecCopy(&self->pos, &pos);
}

/* Ball hit helper: bounce off the player that touched it, then run the ball to ball collision for each ball that
 * touched it. */
void fn_1_E9DC(M747OBJ *self)
{
    s32 i;
    s32 j;

    self->hitFlag = 0;
    for (i = 0; i < 2; i++) {
        if (self->body.hit & lbl_1_rodata_898[i]) {
            fn_1_E61C(self, i);
            break;
        }
    }
    for (j = 0; j < 7; j++) {
        if (j != self->no && (self->body.hit & lbl_1_rodata_8A0[j])) {
            fn_1_DF08(self, j);
        }
    }
}

/* Pointer to member function helpers (C++ ABI thunks). */
asm s32 fn_1_EE44(M747PMF *pmf)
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

asm s32 fn_1_EE74(M747PMF *a, M747PMF *b)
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

asm void fn_1_EEB0(void)
{
    nofralloc
    lwz r0, 0x0(r12)
    lwz r11, 0x4(r12)
    lwz r12, 0x8(r12)
    cmpwi r11, 0x0
    add r3, r3, r0
    blt l_a
    lwzx r12, r3, r12
    add r12, r12, r11
    lwz r0, 0x4(r12)
    lwz r12, 0x0(r12)
    add r3, r3, r0
l_a:
    mtctr r12
    bctr
}

asm void fn_1_EEE4(void)
{
    nofralloc
    lwz r0, 0x0(r12)
    lwz r11, 0x4(r12)
    lwz r12, 0x8(r12)
    cmpwi r11, 0x0
    add r4, r4, r0
    blt l_a
    lwzx r12, r4, r12
    add r12, r12, r11
    lwz r0, 0x4(r12)
    lwz r12, 0x0(r12)
    add r4, r4, r0
l_a:
    mtctr r12
    bctr
}

asm void fn_1_EF18(void)
{
    nofralloc
    lwz r0, 0x0(r12)
    lwz r11, 0x4(r12)
    lwz r12, 0x8(r12)
    add r3, r3, r0
    cmpwi r11, 0x0
    blt l_a
    lwzx r12, r3, r12
    lwzx r12, r12, r11
l_a:
    mtctr r12
    bctr
}

asm void fn_1_EF40(void)
{
    nofralloc
    lwz r0, 0x0(r12)
    lwz r11, 0x4(r12)
    lwz r12, 0x8(r12)
    add r4, r4, r0
    cmpwi r11, 0x0
    blt l_a
    lwzx r12, r4, r12
    lwzx r12, r12, r11
l_a:
    mtctr r12
    bctr
}

M747PMF *fn_1_EF68(M747PMF *dst, M747PMF *src, M747PMF *out)
{
    out->adj = src->adj + (s32)dst;
    out->idx = src->idx;
    out->fn = src->fn;
    return out;
}

void fn_1_2C50(f32 *x, f32 *y, f32 max)
{
    f32 vx;
    f32 vy;
    f32 mag;

    vy = *y;
    vx = *x;
    mag = M747VecLen2D(vx, vy);
    if (mag > max) {
        *x = max * (*x / mag);
        *y = max * (*y / mag);
    }
}
