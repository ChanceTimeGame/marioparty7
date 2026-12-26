#ifndef BDRESULTDLL_H
#define BDRESULTDLL_H

#include "dolphin.h"
#include "game/hsfex.h"
#include "game/saveload.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/esprite.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/pad.h"
#include "game/window.h"
#include "game/wipe.h"

extern void OSReport(const char *fmt, ...);

/* Result mode, selected in ObjectSetup from GwSystem.tagF and GwSystem.team. */
#define BDR_MODE_SINGLE 0 /* 4 players, no teams */
#define BDR_MODE_TAG 1    /* 4 players in 2 teams */
#define BDR_MODE_TEAM8 2  /* 8 players, 4 teams */

#define BDR_HEAP_NUM 0x10000000 /* second HuDataSelHeapReadNum argument used for every model load */
/* Sprite placement entry: one member of a sprite group. */
typedef struct bdr_sprite_info {
    /* 0x00 */ s16 groupNo;
    /* 0x02 */ s16 memberNo;
    /* 0x04 */ s16 animNo;
    /* 0x06 */ s16 priority;
    /* 0x08 */ s16 bank;
    /* 0x0A */ s16 unk_0A;
    /* 0x0C */ HuVec2f pos;
    /* 0x14 */ HuVec2f scale;
    /* 0x1C */ f32 zRot;
} BDR_SPRITE_INFO; /* sizeof 0x20 */

/* Per-slot layout entry (stride 0xC), filled in by fn_1_4050. */
typedef struct bdr_slot {
    /* 0x00 */ s16 playerNo;
    /* 0x02 */ s16 unk_02[4];
    /* 0x0A */ s16 padBit;
} BDR_SLOT; /* sizeof 0xC */

/* Vertex copy with a normalized height value, used to tint the prop models. */
typedef struct {
    HuVecF pos;
    f32 height;
} BDR_TINT_VTX;

typedef struct {
    /* 0x00 */ s16 state; /* 1 while the prop animates */
    /* 0x04 */ f32 time;
    /* 0x08 */ f32 duration;
    /* 0x0C */ BDR_TINT_VTX *tint;
} BDR_PROP;

typedef struct {
    /* 0x00 */ s16 state;
    /* 0x04 */ f32 time;
    /* 0x08 */ f32 duration;
    /* 0x0C */ s16 order;
    /* 0x0E */ s16 unk_0E;
} BDR_ORDER_SLOT;

typedef struct {
    s16 mdl[2];
    s16 unk_04;
    HUSPR_GROUPID grpId;
    s16 unk_08[15];
    HUWINID win[4];
} BDR_PANEL; /* size 0x2E */

typedef struct {
    s16 animNo; /* index into the anim table, -1 for none */
    s16 prio;
    s16 bank;
    s16 unk_06;
    HuVec2f pos;
    HuVec2f scale;
    f32 zRot;
} BDR_SPR_DESC; /* size 0x1C */

typedef struct {
    HUSPR_GROUPID grpA;
    HUSPRID sprA[30];
    HUSPR_GROUPID grpB;
    HUSPRID sprB[259];
    HUSPR_GROUPID grpC;
    HUSPRID sprC[2];
    s16 unk_24C[4];
} BDR_HUD; /* size 0x254 */

typedef struct {
    s16 unk_00;
    s16 player; /* player slot, indexes the name table in lbl_1_bss_C90 */
    s16 rank; /* 0 is first place */
    s16 unk_06;
    s16 unk_08;
    s16 votes[4]; /* tally per voting slot */
    s16 unk_12[2];
    s16 scores[15];
} BDR_ENTRY; /* size 0x34 */

typedef struct {
    s32 v[4];
} BDR_ORDER;

/* Voice FX table (rodata_10), [sel][character]; copied whole onto the stack by fn_1_A0. */
typedef struct {
    s16 fx[2][12];
} BDR_FXGRID;

/* Per-emblem motion state used by the rank reveal objects (bss_14, 7D8 table). */
typedef struct {
    /* 0x00 */ s16 state;
    /* 0x04 */ f32 time;
    /* 0x08 */ f32 duration;
    /* 0x0C */ Vec current;
    /* 0x18 */ Vec middle;
    /* 0x24 */ Vec target;
    /* 0x30 */ f32 unk_30;
    /* 0x34 */ f32 targetX; /* x the hovering model drifts towards */
    /* 0x38 */ f32 unk_38[2];
} BDR_MOVE_WORK; /* size 0x40 */


/* Trail effect work (one per trail model, 0x2C bytes) */
typedef struct bdr_trail {
    /* 0x00 */ Vec *points;
    /* 0x04 */ Vec base;
    /* 0x10 */ Vec velocity;
    /* 0x1C */ s16 modelIndex;
    /* 0x1E */ s16 state;
    /* 0x20 */ s16 pointCount;
    /* 0x22 */ s16 delay;
    /* 0x24 */ GXColor color;
    /* 0x28 */ s16 moving;
    /* 0x2A */ s16 reserved;
} BDR_TRAIL;


/* Prototypes, address order */
void fn_1_A0(s16 chr, s16 sel);
void fn_1_1D0(s32 slot);
void fn_1_2BC(s32 slot);
void fn_1_1014(void);
void fn_1_10A0(OMOBJ *obj);
void fn_1_110C(OMOBJ *obj);
void fn_1_1150(void);
void fn_1_1478(void);
void fn_1_1530(void);
s32 fn_1_1A0C(s32 a, s32 b);
void fn_1_1AA0(void);
void fn_1_1BC8(void);
void fn_1_1F40(void);
s32 fn_1_2320(u8 mask);
void fn_1_28AC(s16 who);
s16 fn_1_29E0(u8 *mask);
void fn_1_2AF8(void);
s32 fn_1_3248(void);
void fn_1_364C(void);
void fn_1_3768(void);
void fn_1_3944(void);
void fn_1_3984(void);
void fn_1_3A70(void);
void fn_1_3B2C(void);
void fn_1_3DF4(void);
void fn_1_4050(void);
void fn_1_612C(OMOBJ *obj);
void fn_1_633C(OMOBJ *obj);
void fn_1_63CC(OMOBJ *obj);
void fn_1_6C4C(s16 side);
void fn_1_7160(OMOBJ *obj);
void fn_1_7938(void);
void fn_1_797C(OMOBJ *obj);
void fn_1_7F80(void);
void fn_1_8158(void);
s32 fn_1_835C(s16 slot, u8 *mask);
void fn_1_84E4(void);
void fn_1_8528(OMOBJ *obj);
void fn_1_8B2C(s16 count, u8 mask);
void fn_1_8FF0(s16 slot, s16 kind);
void fn_1_9A50(u8 a, u8 mask);
void fn_1_9BD0(OMOBJ *obj);
void fn_1_9FD0(s16 index);
void fn_1_A1FC(OMOBJ *obj);
void fn_1_A35C(void);
s16 fn_1_29E0(u8 *mask);
void fn_1_2AF8(void);
s32 fn_1_3248(void);
void fn_1_364C(void);
void fn_1_3768(void);
void fn_1_3944(void);
void fn_1_3984(void);
void fn_1_3A70(void);
void fn_1_3B2C(void);
void fn_1_3DF4(void);
void fn_1_4050(void);
void fn_1_612C(OMOBJ *obj);
void fn_1_633C(OMOBJ *obj);
void fn_1_63CC(OMOBJ *obj);
void fn_1_6C4C(s16 side);
void fn_1_7160(OMOBJ *obj);
void fn_1_7938(void);
void fn_1_7F80(void);
void fn_1_8158(void);
s32 fn_1_835C(s16 slot, u8 *mask);
void fn_1_84E4(void);
void fn_1_8528(OMOBJ *obj);
void fn_1_8B2C(s16 count, u8 mask);
void fn_1_8FF0(s16 slot, s16 kind);
void fn_1_9A50(u8 a, u8 mask);
void fn_1_9BD0(OMOBJ *obj);
void fn_1_9FD0(s16 index);
void fn_1_A1FC(OMOBJ *obj);
void fn_1_A35C(void);
void fn_1_A44C(void);
void fn_1_A978(OMOBJ *obj);
void fn_1_AB90(OMOBJ *obj);
void fn_1_ACAC(OMOBJ *obj);
void fn_1_AE90(void);
void fn_1_B0C4(s16 side, s16 value);
void fn_1_B324(void);
void fn_1_B38C(OMOBJ *obj);
void fn_1_B434(OMOBJ *obj, s16 index, Vec *pos);
void fn_1_B4F0(OMOBJ *obj);
void fn_1_B8C8(void);
void fn_1_B95C(u8 mask);
void fn_1_BA78(OMOBJ *obj);
void fn_1_C25C(void);
void fn_1_C318(void);
s16 fn_1_C8A4(void);
void fn_1_C9E4(OMOBJ *obj);
void fn_1_CAEC(s32 idx, f32 speed, s32 attr);
void fn_1_CB90(s32 slot, s32 motionNo, f32 speed, u32 attr);
void fn_1_CC60(s32 count);
void fn_1_CD6C(void);
void fn_1_CE0C(void);
void fn_1_CE44(OMOBJ *obj);
void fn_1_D028(OMOBJ *obj);
void fn_1_D098(void);
void fn_1_D108(void);
void fn_1_D1FC(OMOBJ *obj);
void fn_1_D3D4(OMOBJ *obj);
void fn_1_D4B4(void);
void fn_1_DE24(void);
void fn_1_DE98(OMOBJ *obj);
void fn_1_E518(OMOBJ *obj);
void fn_1_E5A8(OMOBJ *obj);
void fn_1_E688(void);
void fn_1_F4E8(void);
void fn_1_F570(OMOBJ *obj);
void fn_1_FFEC(void);
void fn_1_FFF0(OMOBJ *obj);
void fn_1_100D0(void);
void fn_1_10F48(void);
void fn_1_10FD0(OMOBJ *obj);
void fn_1_11A3C(void);
void fn_1_11A40(OMOBJ *obj);
void fn_1_11F78(void);
void fn_1_1234C(void);
void fn_1_123A4(OMOBJ *obj);
void fn_1_12958(void);
void fn_1_12970(OMOBJ *obj);
void fn_1_12ED0(void);
void fn_1_132C4(void);
void fn_1_1331C(OMOBJ *obj);
void fn_1_138D0(void);
void fn_1_138E8(OMOBJ *obj);
void fn_1_13E48(void);
void fn_1_1423C(void);
void fn_1_14294(OMOBJ *obj);
void fn_1_14848(void);
void fn_1_1484C(OMOBJ *obj);
void fn_1_148BC(void);
void fn_1_14948(void);
void fn_1_14A5C(OMOBJ *obj);
void fn_1_14BCC(void);
void fn_1_14C1C(s16 slotNo);
void fn_1_14CE0(s16 slotNo);
void fn_1_14E60(void);
void fn_1_14EE0(OMOBJ *obj);
void fn_1_1502C(OMOBJ *obj);
void fn_1_15218(HUSPRITE *sp);
void fn_1_15F54(void);
void fn_1_16020(void);
void fn_1_166BC(void);
void fn_1_166F4(void);
void fn_1_16728(s32 groupId, s32 memberNo);
void fn_1_16798(void);
void fn_1_168D4(void);
void fn_1_16944(void);
void fn_1_16AC4(void);
void fn_1_16B08(void);
void fn_1_16B4C(OMCAMERAVIEW *view, s32 frames, u32 cameraSelection);
void fn_1_16BAC(OMCAMERAVIEW *view, s32 frames, u32 cameraSelection);
void fn_1_16BE4(void);
void fn_1_16D58(void);
void fn_1_16E20(GWPLAYERCONF *dst, GWPLAYERCONF *src);
void fn_1_16E80(u32 mess);
void fn_1_16EB4(u32 mess, s16 speed);
void fn_1_16F00(s32 kind, s32 low);
void fn_1_1700C(void);
void fn_1_17048(void);
void fn_1_170B0(void);
void fn_1_17100(void);
void fn_1_17148(void);
s16 fn_1_17188(s16 choiceNo);
void fn_1_171BC(u32 mess, s16 insertNo);
void fn_1_171F8(void);
f32 fn_1_1721C(f32 start, f32 end, f32 time, f32 duration);
f32 fn_1_17304(f32 start, f32 end, f32 time, f32 duration);
f32 fn_1_173FC(f32 start, f32 peak, f32 time, f32 duration);
f32 fn_1_174D0(f32 start, f32 peak, f32 time, f32 duration);
void fn_1_175A4(HUSPR_GROUPID groupId, s32 attr);
void fn_1_17624(HUSPR_GROUPID groupId, s32 attr);
void fn_1_176A4(HUSPR_GROUPID groupId, s32 memberNo, s16 value);
void fn_1_177F8(s16 groupId, s32 memberNo, s16 value);
void fn_1_1794C(Vec *out, Vec *p0, Vec *p1, Vec *p2, f32 t);
f32 fn_1_179F4(f32 p0, f32 p1, f32 p2, f32 t);
void fn_1_17A50(Vec *vec, f32 x, f32 y, f32 z);
f32 fn_1_17A60(f32 start, f32 end, f32 time, f32 duration);
void fn_1_17AA4(s16 modelId, Vec *offsetA, Vec *offsetB);
void fn_1_17B90(s16 modelId);
f32 fn_1_17BC8(f32 f1, f32 f2, f32 f3);
void fn_1_17BF8(Vec *cur, Vec *target, f32 steps);
void fn_1_17D3C(f32 colorIndex);
void fn_1_17DE0(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx matrix);
void fn_1_18388(void);
void fn_1_184A0(void);
void fn_1_184CC(s16 index, Vec *position, f32 alpha);
void fn_1_1856C(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx matrix);
void fn_1_1865C(void);
void fn_1_18740(void);
void fn_1_1876C(void);
void fn_1_1880C(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx matrix);
void fn_1_18CF4(void);
void fn_1_18DD8(void);
void fn_1_18E04(s16 index, s16 parManId, Vec *velocity, f32 accelX, GXColor *color);
void fn_1_18EDC(s16 index, s16 parManId, Vec *velocity, f32 accelX, GXColor *color, f32 accelY);
void fn_1_18FF4(s16 index, s16 parManId, Vec *velocity, f32 accelX, GXColor *color);
void fn_1_19160(s16 index);
void fn_1_191C0(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx matrix);
void fn_1_196D4(void);
void fn_1_19840(void);
void fn_1_19898(s16 index, Vec *position);
void fn_1_1999C(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx matrix);
void fn_1_19EFC(void);
void fn_1_1A0E8(void);
void fn_1_1A16C(BDR_TRAIL *work);
void fn_1_1A2F8(BDR_TRAIL *work);
void fn_1_1A42C(HU3D_MODEL *model, Mtx *matrix);
void fn_1_1AF50(void);
void fn_1_1B130(void);
void fn_1_1B1E0(s16 index, Vec *position, f32 verticalOffset);
void fn_1_1B248(s16 index, GXColor *color, Vec *position);
void fn_1_1B398(Vec *position);
void fn_1_1B738(s16 index);
void fn_1_1B7A4(s16 index, f32 velocityZ);
void fn_1_1B808(s16 index, Vec *position);
void fn_1_1B878(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx matrix);
void fn_1_1BB9C(void);
void fn_1_1BC80(void);
void fn_1_1BCAC(Vec *pos);
void fn_1_1BCF4(void);
void fn_1_1BD24(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx matrix);
void fn_1_1C1E0(void);
void fn_1_1C2D8(void);
void fn_1_1C304(void);
void fn_1_1C768(void);
void fn_1_1C838(f32 f1);
void fn_1_1C8DC(s16 index, Vec *position, f32 alpha);
void fn_1_1C998(s16 idx, s16 parManId, Vec *vel, f32 accel, u8 *color);
void fn_1_1CB20(s16 idx);
void fn_1_1CB9C(s16 idx, s16 parManId, Vec *vel, f32 accel, u8 *color);
void fn_1_1CC90(s16 index, Vec *position, GXColor *color, f32 velocityY, f32 velocityZ, f32 accelX, s16 mode);
void fn_1_1CE08(s16 group, Vec *pos);
void fn_1_1D11C(s16 index, Vec *position, const GXColor *color);
void fn_1_1D330(s16 index, s16 parManId, Vec *velocity, f32 accelX, GXColor *color);
void fn_1_1D888(s16 index);
void fn_1_1D99C(s16 index, Vec *position, f32 verticalAccel);
void fn_1_1DB50(void);
void fn_1_1DB54(Vec *position);
void fn_1_1DC18(void);
void fn_1_1DC48(void);
void fn_1_1DC8C(void);
void fn_1_1DCF4(void);
void fn_1_1DD5C(void);
void fn_1_1DDC4(void);
void fn_1_1DE2C(void);
void fn_1_1DEC4(s32 nameA, s32 nameB, s32 nameC);
/* MATCH HACK */
s32 fn_1_1DF74();
s32 fn_1_1E03C();
s32 fn_1_1E0B8();
s32 fn_1_1E1EC();

void fn_1_1E3E4(void);
void fn_1_1E44C(s32 first, s32 alt);
void fn_1_1E508(s32 arg);
void fn_1_1E594(void);
void fn_1_1E5F8(s32 arg);

#endif
