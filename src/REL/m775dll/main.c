/* fn_1_E92C / fn_1_10EA4 convert frandf's result as an int (xoris 0x8000):
 * the original called it unprototyped, so the headers' f32 prototype is
 * renamed away here and an int one declared after the includes. */
#define frandf frandf_f32
#include "dolphin.h"
#include "string.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamemes.h"
#include "game/gamework.h"
#include "game/hsfformat.h"
#include "game/hsfload.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/mgseq.h"
#include "game/mgtimer.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/printfunc.h"
#undef frandf

s32 frandf(void);

/* m775: 2 vs 2 split-screen team race down a long course (start near z = 0, goal near z = -6960,
 * four sections of 1740 units). Teams are GwPlayerConf.grp 0 and 1; slots 0-1 are team 0, slots
 * 2-3 team 1. Each team has its own camera (bit 1 / bit 2, viewports in lbl_1_data_22C..264). The
 * code is flat-global (like m755): globals keep their lbl_1_* names and are typed from their
 * accesses. Most per-team code is written twice (team 0, team 1). */

extern void OSReport(const char *fmt, ...);
extern double atan2(double y, double x);
extern double sin(double x);
extern double cos(double x);

/* One course object / character entry (slot characters in lbl_1_bss_1654,
 * obstacles, effects...). The original passes these BY VALUE (callers copy
 * 0x78 bytes with a 15 x 8-byte loop; the callee gets a pointer to the copy).
 * Only pos and the s32 flags seen so far are known:
 *   unk24/unk28: obstacle hit flag / push side (0 = -x, 1 = +x), unk28 also the
 *   push side of a slot character; unk4C: obstacle state (0 = idle). */
typedef struct M775Obj_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 unkC;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ f32 unk14; /* unkC..unk14: obstacle walk start position */
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 unk24;
    /* 0x28 */ s32 unk28;
    /* 0x2C */ s32 unk2C;
    /* 0x30 */ s32 unk30;
    /* 0x34 */ s32 unk34;
    /* 0x38 */ s32 unk38;
    /* 0x3C */ s32 unk3C;
    /* 0x40 */ s32 unk40;
    /* 0x44 */ s32 unk44;
    /* 0x48 */ s32 unk48;
    /* 0x4C */ s32 unk4C;
    /* 0x50 */ s32 unk50;
    /* 0x54 */ s32 unk54;
    /* 0x58 */ s32 unk58;
    /* 0x5C */ s32 unk5C;
    /* 0x60 */ s32 unk60;
    /* 0x64 */ s32 unk64;
    /* 0x68 */ s32 unk68;
    /* 0x6C */ s32 unk6C;
    /* 0x70 */ s32 unk70;
    /* 0x74 */ s32 unk74;
} M775OBJ; /* size 0x78 */

/* Per-slot work (lbl_1_bss_74[4]); fn_1_22B4C and fn_1_15C18 index it by
 * slot. Roles from the COM steering in fn_1_22B4C. */
typedef struct M775SlotWork_s {
    /* 0x00 */ s32 unk0;  /* where the move started: 0 left edge, 1 right edge, 3 ahead, 2 behind */
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s32 unk8;  /* wait frame counter (state 1), up to lbl_1_bss_23E0[slot] */
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14; /* steering state: 0 pick target, 1 wait, 2 move */
    /* 0x18 */ s32 unk18; /* lane index into fn_1_22B4C's target x tables */
    /* 0x1C */ Vec unk1C; /* position when the target was picked */
    /* 0x28 */ f32 unk28; /* target x */
    /* 0x2C */ f32 unk2C;
    /* 0x30 */ f32 unk30; /* target z */
} M775SLOTWORK; /* size 0x34 */

/* Winner team in lbl_1_data_84. */
#define M775_WIN_NONE -1
#define M775_WIN_TEAM0 1
#define M775_WIN_TEAM1 2

/* Hu3DModelAttrSet / Reset bit pausing a model's cluster motions. */
#define M775_CLUSTER_PAUSE 0xC0000002
/* Hu3DModelAttrSet / Reset bit hiding a model. */
#define M775_DISPOFF 1
/* Obstacles in the team's current set: bss_144[team][1 + bss_144[team][0]]. */
#define M775_OBST_COUNT(team) ((&lbl_1_bss_144[team][1])[lbl_1_bss_144[team][0]])

/* Prototypes, address order. */
void ObjectSetup(void);
void fn_1_3DC(s16 mode, s16 frame);  /* MgSeq init */
void fn_1_3354(s16 mode, s16 frame); /* MgSeq fadeIn */
void fn_1_4A04(s16 mode, s16 frame); /* MgSeq start */
void fn_1_4A58(s16 mode, s16 frame); /* MgSeq main */
void fn_1_5988(s16 mode, s16 frame); /* MgSeq finish */
void fn_1_6DAC(s16 mode, s16 frame); /* MgSeq preWin */
void fn_1_782C(s16 mode, s16 frame); /* MgSeq winner */
void fn_1_7D48(OMOBJ *obj);
void fn_1_E590(void);
void fn_1_E92C(M775OBJ a, M775OBJ b, s32 slot, s32 otherSlot, s32 mode, s32 flag);
void fn_1_10EA4(M775OBJ a, M775OBJ b, s32 slot, s32 otherSlot, s32 mode, s32 flag);
void fn_1_11B9C(s32 slot, s32 n);
void fn_1_12754(M775OBJ a, s32 idx, s32 team);
void fn_1_13810(M775OBJ a, s32 slot, s32 owner, s32 n);
void fn_1_1583C(M775OBJ a, M775OBJ b, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void fn_1_15C18(M775OBJ a, M775OBJ b, s32 idx);
void fn_1_15FAC(M775OBJ a, M775OBJ b, s32 slot);
M775OBJ fn_1_1633C(M775OBJ obj, s32 idx, s32 team);
void fn_1_1830C(s32 team, s32 count);
void fn_1_190B8(s32 arg0, s32 arg1);
void fn_1_19E94(M775OBJ a, s32 idx, s32 team);
void fn_1_1A4DC(s32 team);
void fn_1_1ECC8(s32 team, s32 idx);
M775OBJ fn_1_1F794(M775OBJ obj, s32 team);
void fn_1_20644(M775OBJ a, M775OBJ b, M775OBJ c, s32 p0, s32 p1, s32 p2, s32 group, s32 team);
void fn_1_20DDC(M775OBJ a, M775OBJ b, M775OBJ c, s32 p0, s32 p1, s32 p2, s32 team);
void fn_1_21578(M775OBJ a, M775OBJ b, M775OBJ c, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
void fn_1_22B4C(s32 slot);
void fn_1_25254(s32 slot);
void fn_1_2791C(s32 slot);
void fn_1_282E0(s32 mode, s32 idx);
void fn_1_28844(s32 team, s32 group);
void fn_1_29614(s32 seId, Vec pos);
void fn_1_29718(Vec *in, Vec *out);
void fn_1_298C8(s32 winner, s32 frame);
void fn_1_2A040(s32 winner, s32 frame);
void fn_1_2A828(void);
void fn_1_2AB84(s32 frame);
void fn_1_2B01C(s32 frame);
void fn_1_2B1F8(s32 seId, Vec pos, s32 cam, s32 flag);
f32 fn_1_2B6C8(f32 a, f32 b, s32 cur, s32 max);
void fn_1_2B72C(s16 model, char *objName, f32 r, f32 g, f32 b);
void fn_1_2B864(s32 slot, s32 idx);
void fn_1_2BAD4(void);
double fn_1_2BB78(double x);

s16 lbl_1_data_0 = -1; /* unreferenced */
s32 lbl_1_data_4[4] = { 0, 0, 0, 0 };
s32 lbl_1_data_14[2] = { 0, 0 };
s32 lbl_1_data_1C[4] = { 0, 0, 0, 0 };
s32 lbl_1_data_2C[4] = { 0, 0, 0, 0 };
s32 lbl_1_data_3C[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
s32 lbl_1_data_5C[2] = { 3, 3 };
s32 lbl_1_data_64[2] = { 0, 0 };
s32 lbl_1_data_6C[2] = { 0, 0 }; /* per team: frame counter compared with 170 / 220 in fn_1_1A4DC */
s32 lbl_1_data_74[2] = { -1, -1 };
s32 lbl_1_data_7C[2] = { 0, 0 };
s32 lbl_1_data_84 = M775_WIN_NONE; /* winner team: set by fn_1_7D48 when a goal object takes 45 hits, read by finish/preWin/winner */
s32 lbl_1_data_88[2] = { 0, 0 };
/* per team, per goal piece group: cleared when fn_1_1F794 hangs the group, set by fn_1_28844.
 * dtk merged it with the next word (18000) into one 0x14 object. */
s32 lbl_1_data_90[2][2] = { { 0, 0 }, { 0, 0 } };
s32 lbl_1_data_A0 = 18000;
s32 lbl_1_data_A4[2] = { 0, 0 };
s32 lbl_1_data_AC[2] = { -1, -1 };
s32 lbl_1_data_B4[6] = { 180, 180, 9, 9, 0, 0 };
s32 lbl_1_data_CC[2] = { 0, 0 };
s32 lbl_1_data_D4[6] = { 0, 0, 0, 0, 0, 0 };
s32 lbl_1_data_EC[4] = { 180, 180, 180, 180 };
s32 lbl_1_data_FC[2] = { 0, 0 };
s32 lbl_1_data_104[4] = { 0, 0, 0, 0 };
s32 lbl_1_data_114[4] = { 0, 0, 0, 0 };
s32 lbl_1_data_124[4] = { 0, 0, 0, 0 };
s32 lbl_1_data_134[2] = { 0, 0 };
s32 lbl_1_data_13C[2] = { 0, 0 };
s32 lbl_1_data_144[4] = { 0, 0, 0, 0 };
s32 lbl_1_data_154[2] = { 1, 1 };
f32 lbl_1_data_15C[4] = { 180.0f, 180.0f, 180.0f, 180.0f }; /* per slot: rotY */
f32 lbl_1_data_16C[4] = { 1.0f, 1.0f, 1.0f, 1.0f }; /* tp levels (fade in finish) */
f32 lbl_1_data_17C[10] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
f32 lbl_1_data_1A4[2] = { 1.0f, 1.0f };
f32 lbl_1_data_1AC[10] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
f32 lbl_1_data_1D4[10] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
f32 lbl_1_data_1FC[2][6] = { { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } };
/* Camera 1 / camera 2 viewport state: [0] team 0 camera, [1] team 1 camera. */
f32 lbl_1_data_22C[2] = { 0.0f, 0.0f };     /* viewport x */
f32 lbl_1_data_234[2] = { 0.0f, 0.0f };     /* viewport y */
f32 lbl_1_data_23C[2] = { 640.0f, 640.0f }; /* viewport w (aspect = w / h) */
f32 lbl_1_data_244[2] = { 480.0f, 480.0f }; /* viewport h */
f32 lbl_1_data_24C[2] = { 640.0f, 640.0f };
f32 lbl_1_data_254[2] = { 0.0f, 0.0f };
f32 lbl_1_data_25C[2] = { 0.0f, 0.0f };
f32 lbl_1_data_264[2] = { 480.0f, 480.0f };
f32 lbl_1_data_26C[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
f32 lbl_1_data_27C[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
f32 lbl_1_data_28C[5] = { 0.0f, -1740.0f, -3480.0f, -5220.0f, -6960.0f }; /* section boundaries (z) */
f32 lbl_1_data_2A0 = 1150.0f;
f32 lbl_1_data_2A4[4] = { -456.0f, -2096.0f, -3836.0f, -5586.0f }; /* per section z */
f32 lbl_1_data_2B4 = 80.0f;
f32 lbl_1_data_2B8 = 40.0f;
f32 lbl_1_data_2BC[4] = { 50.0f, -1690.0f, -3430.0f, -5170.0f }; /* per section z */
f32 lbl_1_data_2CC[2] = { 1.0f, 1.0f };
f32 lbl_1_data_2D4[4] = { 1500.0f, 1500.0f, 1500.0f, 1500.0f };
Vec lbl_1_data_2E4[17] = { /* unreferenced (dtk merged it into data_2D4); goal area points */
    { 0.0f, 50.0f, -6700.0f },
    { -40.0f, 30.0f, -6760.0f },
    { -80.0f, 10.0f, -6760.0f },
    { -120.0f, 30.0f, -6760.0f },
    { -160.0f, 50.0f, -6760.0f },
    { -120.0f, 70.0f, -6760.0f },
    { -80.0f, 90.0f, -6760.0f },
    { -40.0f, 70.0f, -6760.0f },
    { 0.0f, 50.0f, -6760.0f },
    { 40.0f, 30.0f, -6760.0f },
    { 80.0f, 10.0f, -6760.0f },
    { 120.0f, 30.0f, -6760.0f },
    { 160.0f, 50.0f, -6760.0f },
    { 120.0f, 70.0f, -6760.0f },
    { 80.0f, 90.0f, -6760.0f },
    { 40.0f, 70.0f, -6760.0f },
    { 0.0f, 50.0f, -6760.0f },
};
Vec lbl_1_data_3B0[3] = { { 0.0f, 1483.0f, -4090.0f }, { 0.0f, 1483.0f, -4090.0f }, { 0.0f, 0.564045f, -0.825744f } };
Vec lbl_1_data_3D4 = { 0.0f, 0.0f, -5130.0f };
char *lbl_1_data_408[2] = { "mg755cha-null-EF01", "mg755cha-null-EF02" };
char *lbl_1_data_424[2] = { "g068m3-head", "null" };
char *lbl_1_data_438[2] = { "g068m2-head", "null" };
char *lbl_1_data_478[4] = { "g068m2-null01", "g068m2-null2", "g068m2-null3", "g068m2-null4" };
s32 lbl_1_data_488 = -1; /* BGM handle */
MGSEQPARAM lbl_1_data_48C = { 0, 0, fn_1_3DC, fn_1_3354, fn_1_4A04, fn_1_4A58, fn_1_5988, fn_1_6DAC, fn_1_782C, NULL, NULL };

/* .bss, declared in reverse address order. */
s16 lbl_1_bss_2E24[4];     /* per slot: character model id */
s16 lbl_1_bss_2DB4[4][14]; /* per slot: character motion ids */
s16 lbl_1_bss_2DAA[5];
s16 lbl_1_bss_2D96[10]; /* team 0 side models (Hu3DModelLink copies) */
s16 lbl_1_bss_2D82[10]; /* team 1 side models */
s16 lbl_1_bss_2D7A[4];
s16 lbl_1_bss_2D2A[10][4];
s16 lbl_1_bss_2CDA[10][4];
s16 lbl_1_bss_2CD0[5];
s16 lbl_1_bss_2CC6[5];
s16 lbl_1_bss_2CBC[5];
s16 lbl_1_bss_2C9C[2][8];
s16 lbl_1_bss_2C9A;
s16 lbl_1_bss_2C98;
s16 lbl_1_bss_2C94[2];
s16 lbl_1_bss_2C90[2];
s16 lbl_1_bss_2C80[4][2];
s16 lbl_1_bss_2C7C[2];
s16 lbl_1_bss_2C6C[2][4];
s16 lbl_1_bss_2C6A;
s16 lbl_1_bss_2C52[2][6];
s16 lbl_1_bss_2C4A[4]; /* per slot: charNo */
s16 lbl_1_bss_2C42[4]; /* per player: padNo */
s16 lbl_1_bss_2C2E[10];
s16 lbl_1_bss_2C26[4];
s16 lbl_1_bss_2C1E[4];
s16 lbl_1_bss_2C0E[4][2];
s16 lbl_1_bss_2BFA[2][5];
s16 lbl_1_bss_2BF8;
s16 lbl_1_bss_2BF2[3];
s16 lbl_1_bss_2BE6[6];
s16 lbl_1_bss_2BE4;
s16 lbl_1_bss_2BE2; /* intro camera motion */
s16 lbl_1_bss_2BE0; /* intro camera model */
s16 lbl_1_bss_2BCC[10];
s16 lbl_1_bss_2BB8[10];
s32 lbl_1_bss_2BA4[5];
s32 lbl_1_bss_2B54[2][10];
s32 lbl_1_bss_2B44[2][2]; /* per team, per goal piece group: chaser driver armed */
s32 lbl_1_bss_2B3C[2];
s32 lbl_1_bss_2B38;
s32 lbl_1_bss_2B30[2];
s32 lbl_1_bss_2B20[4];
s32 lbl_1_bss_2B10[4];
s32 lbl_1_bss_2AE8[10];
s32 lbl_1_bss_2AC0[10];
s32 lbl_1_bss_29F8[10][5];
s32 lbl_1_bss_29F4;
s32 lbl_1_bss_29E4[4]; /* unreferenced (dtk merged it into bss_2994) */
s32 lbl_1_bss_2994[2][10]; /* per team, per obstacle: state (2 = head drop) */
s32 lbl_1_bss_28CC[10][5];
s32 lbl_1_bss_28A4[2][5];
s32 lbl_1_bss_2894[4]; /* per player: team (GwPlayerConf.grp) */
s32 lbl_1_bss_2884[4]; /* per player: player number */
s32 lbl_1_bss_2874[4]; /* per slot: player number (slots 0-1 team 0, 2-3 team 1) */
s32 lbl_1_bss_2864[4]; /* [0..1] / [2..3]: player numbers of team 0 / team 1 */
s32 lbl_1_bss_2854[4];
s32 lbl_1_bss_2850;
s32 lbl_1_bss_2848[2];
s32 lbl_1_bss_2840[2]; /* unreferenced so far (tail of dtk's 2818) */
s32 lbl_1_bss_2818[2][5]; /* per team, per piece group: [2] = chaser driver on (team 1; team 0 is bss_28A4) */
s32 lbl_1_bss_27E8[2][6];
s32 lbl_1_bss_27C8[2][4];
s32 lbl_1_bss_2778[2][10];
s32 lbl_1_bss_2728[2][10];
s32 lbl_1_bss_2724; /* goal SE played */
s32 lbl_1_bss_2718[3];
s32 lbl_1_bss_26E8[2]; /* unused, follows bss_26C0 */
s32 lbl_1_bss_26C0[2][10]; /* [team][obstacle] dropping in */
s32 lbl_1_bss_2670[2][10];
s32 lbl_1_bss_2620[2][10];
s32 lbl_1_bss_25D0[2][10];
s32 lbl_1_bss_2580[2][10];
s32 lbl_1_bss_2578[2];
s32 lbl_1_bss_2550[10];
s32 lbl_1_bss_2528[10];
s32 lbl_1_bss_2508[8];
f32 lbl_1_bss_24A8[24];
f32 lbl_1_bss_2498[4];
f32 lbl_1_bss_2488[4];
f32 lbl_1_bss_2478[4];
f32 lbl_1_bss_2468[4];
f32 lbl_1_bss_2458[4];
f32 lbl_1_bss_2448[4];
f32 lbl_1_bss_2438[4];
f32 lbl_1_bss_2430[2];
f32 lbl_1_bss_2428[2];
f32 lbl_1_bss_2418[4];
f32 lbl_1_bss_23F0[10];
f32 lbl_1_bss_23E0[4];
f32 lbl_1_bss_23D0[4];
f32 lbl_1_bss_23C0[4];
f32 lbl_1_bss_2398[10];
f32 lbl_1_bss_2348[2][10];
f32 lbl_1_bss_2318[2][6];
Vec lbl_1_bss_2300[2];
Vec lbl_1_bss_22D0[4];
Vec lbl_1_bss_22A0[4];
MGTIMER *lbl_1_bss_228C[5]; /* [0]: race timer (30 s countdown shown from frame 16200 of main) */
OMOBJ *lbl_1_bss_2288; /* camera 2 view object (omOutViewMulti) */
OMOBJMAN *lbl_1_bss_2284;
M775OBJ lbl_1_bss_2194[2];
M775OBJ lbl_1_bss_1CE4[10];
M775OBJ lbl_1_bss_1834[10];
M775OBJ lbl_1_bss_1654[4]; /* per slot: character (pos) */
M775OBJ lbl_1_bss_1294[4][2];
M775OBJ lbl_1_bss_C04[14];
M775OBJ lbl_1_bss_754[10];
M775OBJ lbl_1_bss_1B4[2][6];
f32 lbl_1_bss_194[2][4];
s32 lbl_1_bss_144[2][10]; /* per team: [0] current index, [9] section reached (goal at 3);
                           * [1 + [0]] is read as (&[t][1])[[t][0]] (that form matches) */
M775SLOTWORK lbl_1_bss_74[4];
Vec lbl_1_bss_68; /* shadow camera position */
Vec lbl_1_bss_5C;
Vec lbl_1_bss_50; /* shadow camera up */
Vec lbl_1_bss_44; /* shadow camera target */
Vec lbl_1_bss_38;
f32 lbl_1_bss_34;
s32 lbl_1_bss_30;
s32 lbl_1_bss_2C;
s32 lbl_1_bss_28;
s32 lbl_1_bss_24;
s32 lbl_1_bss_20;
s32 lbl_1_bss_1C;
s32 lbl_1_bss_14[2];
s32 lbl_1_bss_8[3]; /* [0]: game state (1 goal reached, 3 winner shown) */
s32 lbl_1_bss_4;
s32 lbl_1_bss_0; /* unreferenced (dtk pad) */

void ObjectSetup(void)
{
    HU3D_LIGHTID light;

    OSReport("******* Sequence Manager Example ObjectSetup *********\n");
    lbl_1_bss_2284 = omInitObjMan(50, 0x2000);
    omGameSysInit(lbl_1_bss_2284);
    lbl_1_bss_2BE2 = Hu3DMotionCreate(HuDataSelHeapReadNum(0x990000, HU_MEMNUM_OVL, HEAP_DATA));
    lbl_1_bss_2BE0 = Hu3DModelCameraCreate(lbl_1_bss_2BE2, 1);
    Hu3DCameraMotionOn(lbl_1_bss_2BE0, 1);
    lbl_1_bss_228C[0] = MgTimerCreate(0);
    MgTimerParamSet(lbl_1_bss_228C[0], 1800, 0, 0);
    MgTimerPosSet(lbl_1_bss_228C[0], 288.0f, 61.0f);
    lbl_1_bss_68.x = 0.0f;
    lbl_1_bss_68.y = 10000.0f;
    lbl_1_bss_68.z = -6960.0f;
    lbl_1_bss_50.x = 0.0f;
    lbl_1_bss_50.y = 1.0f;
    lbl_1_bss_50.z = 0.0f;
    lbl_1_bss_44.x = 0.1f;
    lbl_1_bss_44.y = 0.0f;
    lbl_1_bss_44.z = -7000.0f;
    Hu3DShadowMultiCreate(8.5f, 100.0f, 30000.0f, 3);
    Hu3DShadowMultiTPLvlSet(0.5f, 3);
    Hu3DShadowMultiPosSet(&lbl_1_bss_68, &lbl_1_bss_50, &lbl_1_bss_44, 3);
    Hu3DShadowMultiColSet(0, 0, 0, 3);
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 45.0f, 20.0f, 25000.0f, lbl_1_data_23C[0] / lbl_1_data_244[0]);
    light = Hu3DGLightCreate(0.0f, 1000.0f, 1000.0f, 0.0f, -1.0f, -1.0f, 255, 255, 255);
    Hu3DGLightInfinitytSet(light);
    omAddObjEx(lbl_1_bss_2284, 0x7FDA, 0, 0, -1, fn_1_7D48);
    MgSeqCreate(&lbl_1_data_48C);
}

/* Motion data numbers for CharModelMotListCreate in fn_1_3DC (.data after
 * ObjectSetup's string; fn_1_3DC's kumosu strings follow it). */
u32 lbl_1_data_4EC[15] = { 0xAA00BC, 0xAA00BD, 0xAA00BE, 0xAA00BF, 0xAA00C0, 0xAA00C1, 0xAA00C2, 0xAA00C3,
    0xAA00C4, 0xB00000, 0xB00001, 0xB00002, 0xAA000B, 0xAA0031, 0 };

#define M775_READ(num) HuDataSelHeapReadNum((num), HU_MEMNUM_OVL, HEAP_DATA)

/* MgSeq init. Assigns slots from GwPlayerConf (group 0 -> slots 0-1, group 1
 * -> slots 2-3; a third player of one group overflows into the other), then
 * creates every model and motion of the course: characters with their carried
 * nulls (2D7A), the item models (2C26/2C1E, 2C80/2C0E), the section scenery
 * (2DAA/2CD0/2CC6/2CBC, 5 sections), the obstacles of both teams (1CE4 /
 * 1834, only 0-2 placed, the rest parked at (1000, -500, 1000)), the goal
 * objects (2C7C/2C90/2C94, pieces 2C52, hooks 2C9C), the four kumosu markers
 * per team (2C6C) and the intro model 2BF8; assigns each to the camera of
 * its team (bit 1 team 0, bit 2 team 1), then starts the fade in. */
void fn_1_3DC(s16 mode, s16 frame)
{
    s32 team0Full = 0;
    s32 slot1 = 2;
    s32 slot0 = 0;
    s32 cnt0 = 0;
    s32 cnt1 = 0;
    Vec objPos[4];
    f32 startX[4] = { -100.0f, 100.0f, -100.0f, 100.0f };
    f32 sectionZ[4] = { 0.0f, -1900.0f, -3800.0f, -5700.0f }; /* unused */
    char *hookName[4];
    char *kumosuName[4] = { "mg775-null-kumosu01", "mg775-null-kumosu02", "mg775-null-kumosu03", "mg775-null-kumosu04" };
    Vec pos;
    f32 time;
    s32 i;
    s32 j;
    s32 k;
    s32 player;
    s32 padNo;

    for (player = 0; player < 4; player++) {
        if (team0Full == 0) {
            if (GwPlayerConf[player].grp == 0) {
                padNo = GwPlayerConf[player].padNo;
                lbl_1_bss_2C42[player] = (s16)padNo;
                lbl_1_bss_2C4A[slot0] = GwPlayerConf[player].charNo;
                lbl_1_bss_2894[player] = 0;
                lbl_1_bss_2884[player] = player;
                lbl_1_bss_2874[slot0] = player;
                slot0++;
                if (slot0 == 2) {
                    team0Full = 1;
                }
            } else if (slot1 < 4) {
                padNo = GwPlayerConf[player].padNo;
                lbl_1_bss_2C42[player] = (s16)padNo;
                lbl_1_bss_2C4A[slot1] = GwPlayerConf[player].charNo;
                lbl_1_bss_2894[player] = 1;
                lbl_1_bss_2884[player] = player;
                lbl_1_bss_2874[slot1] = player;
                slot1++;
            } else {
                padNo = GwPlayerConf[player].padNo;
                lbl_1_bss_2C42[player] = (s16)padNo;
                lbl_1_bss_2C4A[slot0] = GwPlayerConf[player].charNo;
                lbl_1_bss_2894[player] = 0;
                lbl_1_bss_2884[player] = player;
                lbl_1_bss_2874[slot0] = player;
                slot0++;
            }
        } else {
            padNo = GwPlayerConf[player].padNo;
            lbl_1_bss_2C42[player] = (s16)padNo;
            lbl_1_bss_2C4A[slot1] = GwPlayerConf[player].charNo;
            lbl_1_bss_2894[player] = 1;
            lbl_1_bss_2884[player] = player;
            lbl_1_bss_2874[slot1] = player;
            slot1++;
        }
    }
    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_2894[i] == 0 && cnt0 == 0) {
            lbl_1_bss_2864[0] = i;
            cnt0++;
        } else if (lbl_1_bss_2894[i] == 0) {
            lbl_1_bss_2864[1] = i;
        } else if (lbl_1_bss_2894[i] == 1 && cnt1 == 0) {
            lbl_1_bss_2864[2] = i;
            cnt1++;
        } else if (lbl_1_bss_2894[i] == 1) {
            lbl_1_bss_2864[3] = i;
        }
    }
    for (i = 0; i < 4; i++) {
        lbl_1_bss_2E24[i] = CharModelMotListCreate(lbl_1_bss_2C4A[i], 4, lbl_1_data_4EC, lbl_1_bss_2DB4[i]);
        CharMotionSet(lbl_1_bss_2C4A[i], lbl_1_bss_2DB4[i][0]);
        Hu3DModelPosSet(lbl_1_bss_2E24[i], startX[i], 0.0f, lbl_1_data_2A0);
        Hu3DModelRotSet(lbl_1_bss_2E24[i], 0.0f, 180.0f, 0.0f);
        Hu3DModelAttrSet(lbl_1_bss_2E24[i], 0x40000001);
        Hu3DModelLayerSet(lbl_1_bss_2E24[i], 4);
        Hu3DModelShadowSet(lbl_1_bss_2E24[i]);
        lbl_1_bss_1654[i].pos.x = startX[i];
        lbl_1_bss_1654[i].pos.y = 0.0f;
        lbl_1_bss_1654[i].pos.z = 500.0f;
        lbl_1_bss_22A0[i].x = 1000.0f;
        if (i == 0) {
            lbl_1_bss_2D7A[0] = Hu3DModelCreate(M775_READ(0x990026));
        } else if (i == 1) {
            lbl_1_bss_2D7A[1] = Hu3DModelLink(lbl_1_bss_2D7A[0]);
        } else if (i == 2) {
            lbl_1_bss_2D7A[2] = Hu3DModelCreate(M775_READ(0x990029));
        } else if (i == 3) {
            lbl_1_bss_2D7A[3] = Hu3DModelLink(lbl_1_bss_2D7A[2]);
        }
        Hu3DModelLayerSet(lbl_1_bss_2D7A[i], 4);
        Hu3DModelShadowSet(lbl_1_bss_2D7A[i]);
        hookName[i] = CharModelItemHookGet(lbl_1_bss_2C4A[i], 4, 0);
        Hu3DModelHookSet(lbl_1_bss_2E24[i], hookName[i], lbl_1_bss_2D7A[i]);
    }
    CharEffectLayerSet(5);
    for (i = 0; i < 4; i++) {
        if (i < 2) {
            lbl_1_bss_2C26[i] = Hu3DModelCreate(M775_READ(0x990027));
        } else {
            lbl_1_bss_2C26[i] = Hu3DModelCreate(M775_READ(0x99002A));
        }
        lbl_1_bss_2C1E[i] = Hu3DModelCreate(M775_READ(0x99002B));
        Hu3DModelLayerSet(lbl_1_bss_2C26[i], 4);
        Hu3DModelAttrSet(lbl_1_bss_2C26[i], 1);
        Hu3DModelLayerSet(lbl_1_bss_2C1E[i], 4);
        Hu3DModelAttrSet(lbl_1_bss_2C1E[i], 1);
        if (i < 2) {
            Hu3DModelObjPosGet(lbl_1_bss_2E24[i], lbl_1_data_408[0], &objPos[i]);
        } else {
            Hu3DModelObjPosGet(lbl_1_bss_2E24[i], lbl_1_data_408[1], &objPos[i]);
        }
        Hu3DModelPosSetV(lbl_1_bss_2C26[i], &objPos[i]);
        for (j = 0; j < 2; j++) {
            if (i == 0 && j == 0) {
                lbl_1_bss_2C80[i][j] = Hu3DModelCreate(M775_READ(0x990025));
                lbl_1_bss_2C0E[i][j] = Hu3DModelCreate(M775_READ(0x99002C));
            } else if (i < 2) {
                lbl_1_bss_2C80[i][j] = Hu3DModelLink(lbl_1_bss_2C80[0][0]);
                lbl_1_bss_2C0E[i][j] = Hu3DModelLink(lbl_1_bss_2C0E[0][0]);
            }
            if (i == 2 && j == 0) {
                lbl_1_bss_2C80[i][j] = Hu3DModelCreate(M775_READ(0x990028));
                lbl_1_bss_2C0E[i][j] = Hu3DModelCreate(M775_READ(0x99002C));
            } else if (i >= 2) {
                lbl_1_bss_2C80[i][j] = Hu3DModelLink(lbl_1_bss_2C80[2][0]);
                lbl_1_bss_2C0E[i][j] = Hu3DModelLink(lbl_1_bss_2C0E[2][0]);
            }
            Hu3DModelLayerSet(lbl_1_bss_2C80[i][j], 4);
            Hu3DModelAttrSet(lbl_1_bss_2C80[i][j], 1);
            Hu3DModelLayerSet(lbl_1_bss_2C0E[i][j], 5);
            Hu3DModelAttrSet(lbl_1_bss_2C0E[i][j], 0x400000);
            Hu3DModelAttrSet(lbl_1_bss_2C0E[i][j], 1);
            lbl_1_bss_1294[i][j].pos.x = objPos[i].x;
            lbl_1_bss_1294[i][j].pos.y = objPos[i].y;
            lbl_1_bss_1294[i][j].pos.z = objPos[i].z;
            Hu3DModelPosSetV(lbl_1_bss_2C80[i][j], &lbl_1_bss_1294[i][j].pos);
            lbl_1_bss_1294[i][j].unk4C = 0;
        }
    }
    lbl_1_bss_2DAA[0] = Hu3DModelCreate(M775_READ(0x990003));
    lbl_1_bss_2DAA[1] = Hu3DModelCreate(M775_READ(0x990006));
    lbl_1_bss_2DAA[2] = Hu3DModelCreate(M775_READ(0x990009));
    lbl_1_bss_2DAA[3] = Hu3DModelCreate(M775_READ(0x99000C));
    lbl_1_bss_2DAA[4] = Hu3DModelCreate(M775_READ(0x99000F));
    lbl_1_bss_2CD0[0] = Hu3DModelCreate(M775_READ(0x990004));
    lbl_1_bss_2CD0[1] = Hu3DModelCreate(M775_READ(0x990007));
    lbl_1_bss_2CD0[2] = Hu3DModelCreate(M775_READ(0x99000A));
    lbl_1_bss_2CD0[3] = Hu3DModelCreate(M775_READ(0x99000D));
    lbl_1_bss_2CD0[4] = Hu3DModelCreate(M775_READ(0x990010));
    lbl_1_bss_2CC6[0] = Hu3DModelCreate(M775_READ(0x990005));
    lbl_1_bss_2CC6[1] = Hu3DModelCreate(M775_READ(0x990008));
    lbl_1_bss_2CC6[4] = Hu3DModelCreate(M775_READ(0x990011));
    lbl_1_bss_2CBC[2] = Hu3DModelCreate(M775_READ(0x99000B));
    lbl_1_bss_2CBC[3] = Hu3DModelCreate(M775_READ(0x99000E));
    lbl_1_bss_2CBC[4] = Hu3DModelCreate(M775_READ(0x990012));
    lbl_1_bss_2C9A = Hu3DModelCreate(M775_READ(0x990013));
    lbl_1_bss_2C98 = Hu3DModelCreate(M775_READ(0x990014));
    for (i = 0; i < 5; i++) {
        Hu3DModelLayerSet(lbl_1_bss_2DAA[i], 2);
        Hu3DModelAttrSet(lbl_1_bss_2DAA[i], 0x40000002);
        Hu3DModelShadowMapSet(lbl_1_bss_2DAA[i]);
        Hu3DModelLayerSet(lbl_1_bss_2CD0[i], 2);
        Hu3DModelAttrSet(lbl_1_bss_2CD0[i], 0x40000002);
        if (i == 0 || i == 1 || i == 4) {
            Hu3DModelLayerSet(lbl_1_bss_2CC6[i], 2);
            Hu3DModelAttrSet(lbl_1_bss_2CC6[i], 0x40000002);
        }
        if (i == 2 || i == 3 || i == 4) {
            Hu3DModelLayerSet(lbl_1_bss_2CBC[i], 2);
            Hu3DModelAttrSet(lbl_1_bss_2CBC[i], 0x40000002);
        }
    }
    Hu3DModelLayerSet(lbl_1_bss_2C9A, 2);
    Hu3DModelShadowMapSet(lbl_1_bss_2C9A);
    Hu3DModelAttrSet(lbl_1_bss_2C9A, 0x40000001);
    Hu3DModelLayerSet(lbl_1_bss_2C98, 2);
    Hu3DModelAttrSet(lbl_1_bss_2C98, 0x40000001);
    for (i = 0; i < 2; i++) {
        lbl_1_bss_144[i][1] = 3;
        lbl_1_bss_144[i][2] = 5;
        lbl_1_bss_144[i][3] = 7;
        lbl_1_bss_144[i][4] = 10;
        lbl_1_bss_144[i][5] = 30;
        lbl_1_bss_144[i][6] = 20;
        lbl_1_bss_144[i][7] = 10;
        lbl_1_bss_144[i][8] = 10;
        lbl_1_bss_194[i][1] = 300.0f;
        lbl_1_bss_194[i][0] = -300.0f;
        lbl_1_bss_194[i][3] = 670.0f;
        lbl_1_bss_194[i][2] = -400.0f;
    }
    lbl_1_bss_1CE4[0].pos.x = 100.0f;
    lbl_1_bss_1CE4[0].pos.y = 1200.0f;
    lbl_1_bss_1CE4[0].pos.z = -100.0f;
    lbl_1_bss_1CE4[1].pos.x = -100.0f;
    lbl_1_bss_1CE4[1].pos.y = 1200.0f;
    lbl_1_bss_1CE4[1].pos.z = 50.0f;
    lbl_1_bss_1CE4[2].pos.x = 0.0f;
    lbl_1_bss_1CE4[2].pos.y = 1200.0f;
    lbl_1_bss_1CE4[2].pos.z = -300.0f;
    lbl_1_bss_1CE4[0].unk50 = 0;
    lbl_1_bss_1CE4[1].unk50 = 1;
    lbl_1_bss_1CE4[2].unk50 = 0;
    lbl_1_bss_2550[0] = 1;
    lbl_1_bss_2550[1] = 1;
    lbl_1_bss_2550[2] = 1;
    lbl_1_bss_1834[0].pos.x = 100.0f;
    lbl_1_bss_1834[0].pos.y = 1200.0f;
    lbl_1_bss_1834[0].pos.z = -100.0f;
    lbl_1_bss_1834[1].pos.x = -100.0f;
    lbl_1_bss_1834[1].pos.y = 1200.0f;
    lbl_1_bss_1834[1].pos.z = 50.0f;
    lbl_1_bss_1834[2].pos.x = 0.0f;
    lbl_1_bss_1834[2].pos.y = 1200.0f;
    lbl_1_bss_1834[2].pos.z = -300.0f;
    lbl_1_bss_1834[0].unk50 = 0;
    lbl_1_bss_1834[1].unk50 = 1;
    lbl_1_bss_1834[2].unk50 = 0;
    lbl_1_bss_2528[0] = 1;
    lbl_1_bss_2528[1] = 1;
    lbl_1_bss_2528[2] = 1;
    for (i = 3; i < 10; i++) {
        lbl_1_bss_1CE4[i].pos.x = 1000.0f;
        lbl_1_bss_1CE4[i].pos.y = -500.0f;
        lbl_1_bss_1CE4[i].pos.z = 1000.0f;
        lbl_1_bss_1834[i].pos.x = 1000.0f;
        lbl_1_bss_1834[i].pos.y = -500.0f;
        lbl_1_bss_1834[i].pos.z = 1000.0f;
        lbl_1_bss_2550[i] = 0;
        lbl_1_bss_2528[i] = 0;
    }
    lbl_1_bss_2BE6[0] = Hu3DModelCreate(M775_READ(0x990017));
    lbl_1_bss_2BE4 = Hu3DModelCreate(M775_READ(0x990018));
    Hu3DModelCameraSet(lbl_1_bss_2BE6[0], 0);
    Hu3DModelCameraSet(lbl_1_bss_2BE4, 0);
    for (k = 0; k < 10; k++) {
        lbl_1_bss_C04[k].pos.x = lbl_1_bss_1CE4[k].pos.x;
        lbl_1_bss_C04[k].pos.y = lbl_1_bss_1CE4[k].pos.y;
        lbl_1_bss_C04[k].pos.z = lbl_1_bss_1CE4[k].pos.z;
        lbl_1_bss_754[k].pos.x = lbl_1_bss_1834[k].pos.x;
        lbl_1_bss_754[k].pos.y = lbl_1_bss_1834[k].pos.y;
        lbl_1_bss_754[k].pos.z = lbl_1_bss_1834[k].pos.z;
        lbl_1_bss_2348[0][k] = 30.0f;
        lbl_1_bss_2348[1][k] = 30.0f;
        if (k == 0) {
            lbl_1_bss_2D96[k] = Hu3DModelCreate(M775_READ(0x990017));
            lbl_1_bss_2D82[k] = Hu3DModelCreate(M775_READ(0x990017));
            lbl_1_bss_2C2E[0] = Hu3DJointMotion(lbl_1_bss_2D96[0], M775_READ(0x99001C));
            lbl_1_bss_2C2E[5] = Hu3DJointMotion(lbl_1_bss_2D82[0], M775_READ(0x99001C));
            lbl_1_bss_2C2E[1] = Hu3DJointMotion(lbl_1_bss_2D96[0], M775_READ(0x99001D));
            lbl_1_bss_2C2E[6] = Hu3DJointMotion(lbl_1_bss_2D82[0], M775_READ(0x99001D));
            lbl_1_bss_2C2E[3] = Hu3DJointMotion(lbl_1_bss_2D96[0], M775_READ(0x99001E));
            lbl_1_bss_2C2E[8] = Hu3DJointMotion(lbl_1_bss_2D82[0], M775_READ(0x99001E));
            lbl_1_bss_2C2E[4] = Hu3DJointMotion(lbl_1_bss_2D96[0], M775_READ(0x99001F));
            lbl_1_bss_2C2E[9] = Hu3DJointMotion(lbl_1_bss_2D82[0], M775_READ(0x99001F));
            lbl_1_bss_2D2A[k][0] = Hu3DModelCreate(M775_READ(0x99001B));
            lbl_1_bss_2CDA[k][0] = Hu3DModelCreate(M775_READ(0x99001B));
            lbl_1_bss_2BCC[k] = Hu3DModelCreate(M775_READ(0x990032));
            lbl_1_bss_2BB8[k] = Hu3DModelCreate(M775_READ(0x990032));
        } else if (k < 10) {
            lbl_1_bss_1CE4[k].unk70 = 0;
            lbl_1_bss_1834[k].unk70 = 0;
            lbl_1_bss_2D96[k] = Hu3DModelLink(lbl_1_bss_2D96[0]);
            lbl_1_bss_2D82[k] = Hu3DModelLink(lbl_1_bss_2D82[0]);
            lbl_1_bss_2BCC[k] = Hu3DModelLink(lbl_1_bss_2BCC[0]);
            lbl_1_bss_2BB8[k] = Hu3DModelLink(lbl_1_bss_2BB8[0]);
            lbl_1_bss_2D2A[k][0] = Hu3DModelCreate(M775_READ(0x99001B));
            lbl_1_bss_2CDA[k][0] = Hu3DModelCreate(M775_READ(0x99001B));
        }
        if (k < 10) {
            Hu3DModelLayerSet(lbl_1_bss_2D96[k], 3);
            Hu3DMotionSet(lbl_1_bss_2D96[k], lbl_1_bss_2C2E[3]);
            Hu3DModelAttrSet(lbl_1_bss_2D96[k], 0x40000002);
            Hu3DModelPosSet(lbl_1_bss_2D96[k], lbl_1_bss_1CE4[k].pos.x, lbl_1_bss_1CE4[k].pos.y, lbl_1_bss_1CE4[k].pos.z);
            Hu3DModelPosSet(lbl_1_bss_2BCC[k], lbl_1_bss_1CE4[k].pos.x, lbl_1_bss_1CE4[k].pos.y, lbl_1_bss_1CE4[k].pos.z);
            lbl_1_bss_1CE4[k].unk54 = 0;
            lbl_1_bss_1CE4[k].unk40 = 0;
            Hu3DModelLayerSet(lbl_1_bss_2D82[k], 3);
            Hu3DMotionSet(lbl_1_bss_2D82[k], lbl_1_bss_2C2E[8]);
            Hu3DModelAttrSet(lbl_1_bss_2D82[k], 0x40000002);
            Hu3DModelPosSet(lbl_1_bss_2D82[k], lbl_1_bss_1834[k].pos.x, lbl_1_bss_1834[k].pos.y, lbl_1_bss_1834[k].pos.z);
            Hu3DModelPosSet(lbl_1_bss_2BB8[k], lbl_1_bss_1834[k].pos.x, lbl_1_bss_1834[k].pos.y, lbl_1_bss_1834[k].pos.z);
            lbl_1_bss_1834[k].unk54 = 0;
            lbl_1_bss_1834[k].unk40 = 0;
            Hu3DModelLayerSet(lbl_1_bss_2D2A[k][0], 5);
            Hu3DModelAttrSet(lbl_1_bss_2D2A[k][0], 1);
            Hu3DModelPosSet(lbl_1_bss_2D2A[k][0], lbl_1_bss_C04[k].pos.x, lbl_1_bss_C04[k].pos.y, lbl_1_bss_C04[k].pos.z);
            Hu3DModelLayerSet(lbl_1_bss_2CDA[k][0], 5);
            Hu3DModelAttrSet(lbl_1_bss_2CDA[k][0], 1);
            Hu3DModelPosSet(lbl_1_bss_2CDA[k][0], lbl_1_bss_754[k].pos.x, lbl_1_bss_754[k].pos.y, lbl_1_bss_754[k].pos.z);
            Hu3DModelAttrSet(lbl_1_bss_2D96[k], 1);
            Hu3DModelAttrSet(lbl_1_bss_2D82[k], 1);
            Hu3DModelLayerSet(lbl_1_bss_2BCC[k], 3);
            Hu3DModelLayerSet(lbl_1_bss_2BB8[k], 3);
        }
    }
    lbl_1_bss_2BF8 = Hu3DModelCreate(M775_READ(0x99002D));
    lbl_1_bss_2BF2[0] = Hu3DJointMotion(lbl_1_bss_2BF8, M775_READ(0x99002E));
    lbl_1_bss_2BF2[1] = Hu3DJointMotion(lbl_1_bss_2BF8, M775_READ(0x99002F));
    lbl_1_bss_2BF2[2] = Hu3DModelCreate(M775_READ(0x990030));
    Hu3DMotionSet(lbl_1_bss_2BF8, lbl_1_bss_2BF2[0]);
    Hu3DModelTPLvlSet(lbl_1_bss_2BF2[2], 0.0f);
    Hu3DModelLayerSet(lbl_1_bss_2BF8, 3);
    Hu3DModelAttrSet(lbl_1_bss_2BF8, 0x40000001);
    Hu3DModelAttrSet(lbl_1_bss_2BF2[2], 0x40000002);
    Hu3DModelShadowSet(lbl_1_bss_2BF8);
    Hu3DModelPosSet(lbl_1_bss_2BF8, 0.0f, 50.0f, -6760.0f);
    for (i = 0; i < 2; i++) {
        lbl_1_bss_2C7C[i] = Hu3DModelCreate(M775_READ(0x990019));
        lbl_1_bss_2C90[i] = Hu3DModelCreate(M775_READ(0x99001A));
        lbl_1_bss_2C94[i] = Hu3DModelLink(lbl_1_bss_2BCC[0]);
        lbl_1_bss_2BFA[i][0] = Hu3DJointMotion(lbl_1_bss_2C7C[i], M775_READ(0x990020));
        lbl_1_bss_2BFA[i][1] = Hu3DJointMotion(lbl_1_bss_2C7C[i], M775_READ(0x990021));
        lbl_1_bss_2BFA[i][3] = Hu3DJointMotion(lbl_1_bss_2C7C[i], M775_READ(0x990022));
        lbl_1_bss_2BFA[i][4] = Hu3DJointMotion(lbl_1_bss_2C7C[i], M775_READ(0x990023));
        Hu3DMotionSet(lbl_1_bss_2C7C[i], lbl_1_bss_2BFA[i][3]);
        Hu3DModelScaleSet(lbl_1_bss_2C7C[i], 2.8f, 2.8f, 2.8f);
        Hu3DModelLayerSet(lbl_1_bss_2C7C[i], 3);
        Hu3DModelLayerSet(lbl_1_bss_2C90[i], 3);
        Hu3DModelLayerSet(lbl_1_bss_2C94[i], 3);
        Hu3DMotionTimeSet(lbl_1_bss_2C90[i], 0.0f);
        Hu3DModelAttrSet(lbl_1_bss_2C7C[i], 0x40000002);
        Hu3DModelAttrSet(lbl_1_bss_2C90[i], 0x40000002);
        lbl_1_bss_2194[i].pos.x = 0.0f;
        lbl_1_bss_2194[i].pos.y = 1500.0f;
        lbl_1_bss_2194[i].pos.z = -5400.0f;
        lbl_1_bss_2300[i].x = 0.0f;
        lbl_1_bss_2300[i].y = 1500.0f;
        lbl_1_bss_2300[i].z = -5400.0f;
        Hu3DModelPosSet(lbl_1_bss_2C7C[i], lbl_1_bss_2194[i].pos.x, lbl_1_bss_2194[i].pos.y, lbl_1_bss_2194[i].pos.z);
        Hu3DModelPosSet(lbl_1_bss_2C94[i], lbl_1_bss_2194[i].pos.x, 0.0f, lbl_1_bss_2194[i].pos.z);
        Hu3DModelAttrSet(lbl_1_bss_2C94[i], 1);
        Hu3DModelAttrSet(lbl_1_bss_2C90[i], 1);
        for (j = 0; j < 6; j++) {
            lbl_1_bss_2318[i][j] = 30.0f;
            lbl_1_bss_2C52[i][j] = Hu3DModelCreate(M775_READ(0x99001B));
            Hu3DModelLayerSet(lbl_1_bss_2C52[i][j], 5);
            Hu3DModelAttrSet(lbl_1_bss_2C52[i][j], 1);
        }
    }
    lbl_1_bss_2C9C[0][0] = Hu3DModelCreate(M775_READ(0x990031));
    lbl_1_bss_2C9C[1][0] = Hu3DModelCreate(M775_READ(0x990031));
    for (i = 0; i < 8; i++) {
        if (i > 0) {
            lbl_1_bss_2C9C[0][i] = Hu3DModelLink(lbl_1_bss_2C9C[0][0]);
            lbl_1_bss_2C9C[1][i] = Hu3DModelLink(lbl_1_bss_2C9C[1][0]);
        }
        Hu3DModelLayerSet(lbl_1_bss_2C9C[0][i], 3);
        Hu3DModelAttrSet(lbl_1_bss_2C9C[0][i], 1);
        Hu3DModelAttrSet(lbl_1_bss_2C9C[0][i], 0x40000002);
        Hu3DModelLayerSet(lbl_1_bss_2C9C[1][i], 3);
        Hu3DModelAttrSet(lbl_1_bss_2C9C[1][i], 1);
        Hu3DModelAttrSet(lbl_1_bss_2C9C[1][i], 0x40000002);
    }
    Hu3DModelShadowDispOff(lbl_1_bss_2C7C[0]);
    Hu3DModelShadowDispOff(lbl_1_bss_2C7C[1]);
    lbl_1_bss_2C6A = Hu3DModelCreate(M775_READ(0x990016));
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            if (j == 0) {
                lbl_1_bss_2C6C[i][j] = Hu3DModelCreate(M775_READ(0x990015));
            } else {
                lbl_1_bss_2C6C[i][j] = Hu3DModelCreate(M775_READ(0x990015));
            }
            Hu3DModelLayerSet(lbl_1_bss_2C6C[i][j], 3);
            time = Hu3DMotionTimeGet(lbl_1_bss_2C6C[i][j]);
            Hu3DMotionClusterTimeSet(lbl_1_bss_2C6C[i][j], 0, 0.0f);
            Hu3DModelAttrSet(lbl_1_bss_2C6C[i][j], M775_CLUSTER_PAUSE);
            Hu3DModelObjPosGet(lbl_1_bss_2C6A, kumosuName[j], &pos);
            Hu3DModelPosSetV(lbl_1_bss_2C6C[i][j], &pos);
            lbl_1_bss_27C8[i][j] = 0;
        }
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 2; j++) {
            if (i < 2) {
                Hu3DModelCameraSet(lbl_1_bss_2E24[i], 1);
                Hu3DModelCameraSet(lbl_1_bss_2C80[i][j], 1);
                Hu3DModelCameraSet(lbl_1_bss_2C0E[i][j], 1);
            } else {
                Hu3DModelCameraSet(lbl_1_bss_2E24[i], 2);
                Hu3DModelCameraSet(lbl_1_bss_2C80[i][j], 2);
                Hu3DModelCameraSet(lbl_1_bss_2C0E[i][j], 2);
            }
        }
        Hu3DModelCameraSet(lbl_1_bss_2C6C[0][i], 1);
        Hu3DModelCameraSet(lbl_1_bss_2C6C[1][i], 2);
        if (i < 2) {
            Hu3DModelCameraSet(lbl_1_bss_2C26[i], 1);
            Hu3DModelCameraSet(lbl_1_bss_2C1E[i], 1);
        } else {
            Hu3DModelCameraSet(lbl_1_bss_2C26[i], 2);
            Hu3DModelCameraSet(lbl_1_bss_2C1E[i], 2);
        }
    }
    Hu3DModelCameraSet(lbl_1_bss_2C9A, 1);
    Hu3DModelCameraSet(lbl_1_bss_2C98, 1);
    for (i = 0; i < 5; i++) {
        Hu3DModelCameraSet(lbl_1_bss_2DAA[i], 1);
        Hu3DModelCameraSet(lbl_1_bss_2CD0[i], 1);
        if (i == 0 || i == 1 || i == 4) {
            Hu3DModelCameraSet(lbl_1_bss_2CC6[i], 1);
        }
        if (i == 2 || i == 3 || i == 4) {
            Hu3DModelCameraSet(lbl_1_bss_2CBC[i], 1);
        }
    }
    for (i = 0; i < 10; i++) {
        Hu3DModelCameraSet(lbl_1_bss_2D96[i], 1);
        Hu3DModelCameraSet(lbl_1_bss_2D82[i], 2);
        Hu3DModelCameraSet(lbl_1_bss_2D2A[i][0], 1);
        Hu3DModelCameraSet(lbl_1_bss_2CDA[i][0], 2);
        Hu3DModelCameraSet(lbl_1_bss_2BCC[i], 1);
        Hu3DModelCameraSet(lbl_1_bss_2BB8[i], 2);
    }
    Hu3DModelCameraSet(lbl_1_bss_2C94[0], 1);
    Hu3DModelCameraSet(lbl_1_bss_2C94[1], 2);
    Hu3DModelCameraSet(lbl_1_bss_2C7C[0], 1);
    Hu3DModelCameraSet(lbl_1_bss_2C7C[1], 2);
    Hu3DModelCameraSet(lbl_1_bss_2C90[0], 1);
    Hu3DModelCameraSet(lbl_1_bss_2C90[1], 2);
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 8; j++) {
            if (i == 0 && j < 6) {
                Hu3DModelCameraSet(lbl_1_bss_2C52[i][j], 1);
            } else if (i == 1 && j < 6) {
                Hu3DModelCameraSet(lbl_1_bss_2C52[i][j], 2);
            }
            if (i == 0) {
                Hu3DModelCameraSet(lbl_1_bss_2C9C[i][j], 1);
            } else {
                Hu3DModelCameraSet(lbl_1_bss_2C9C[i][j], 2);
            }
        }
    }
    Hu3DModelCameraSet(lbl_1_bss_2BF8, 3);
    MgSeqModeNext();
}

/* MgSeq fadeIn. Frames 0..0x103: intro camera motion (bss_2BE0, camera 1)
 * while the shadow camera drifts in z; 0x105..0x14A: faster drift. 0x149:
 * hide the side models, create camera 2 (right half) with its own view object
 * and point both team cameras (CenterM / CZoomM / CRotM [0] and [1]) at the
 * course. 0x19A..0x1C2: draw camera 1 and 2 viewports and shrink them toward
 * the split (viewport [0], scissor [1] values). 0x1C3..0x1FE: kill the intro
 * camera model and walk the four characters in from z 1150. 0x21C..0x24D:
 * drop the first three obstacles of each team in from above (SE 0x754 at
 * 0x23A). 0x24E: final positions, items on the hands, MgSeqModeNext. */
void fn_1_3354(s16 mode, s16 frame)
{
    Vec itemPos[4];
    Vec camPos;
    Vec camTarget;
    Vec dir;
    f32 slotX[4] = { -100.0f, 100.0f, -100.0f, 100.0f };
    s32 i;
    s32 j;

    MgSeqModeChangeOff();
    if (frame >= 0 && frame < 0x104) {
        if (frame == 0) {
            HuAudFXPlay(0x761);
            Hu3DCameraMotionStart(lbl_1_bss_2BE0, 1);
        }
        lbl_1_bss_68.x = 0.0f;
        lbl_1_bss_68.y = 10000.0f;
        lbl_1_bss_68.z += 53.0 / 130.0;
        lbl_1_bss_50.x = 0.0f;
        lbl_1_bss_50.y = 1.0f;
        lbl_1_bss_50.z = 0.0f;
        lbl_1_bss_44.x = 0.1f;
        lbl_1_bss_44.y = 0.0f;
        lbl_1_bss_44.z += 89.0 / 130.0;
        Hu3DShadowMultiPosSet(&lbl_1_bss_68, &lbl_1_bss_50, &lbl_1_bss_44, 1);
    }
    if (frame > 0x104 && frame <= 0x14A) {
        lbl_1_bss_68.x = 0.0f;
        lbl_1_bss_68.y = 10000.0f;
        lbl_1_bss_68.z += 696.0 / 7.0;
        lbl_1_bss_50.x = 0.0f;
        lbl_1_bss_50.y = 1.0f;
        lbl_1_bss_50.z = 0.0f;
        lbl_1_bss_44.x = 0.1f;
        lbl_1_bss_44.y = 0.0f;
        lbl_1_bss_44.z += 696.0 / 7.0;
        Hu3DShadowMultiPosSet(&lbl_1_bss_68, &lbl_1_bss_50, &lbl_1_bss_44, 1);
    }
    if (frame == 0x149) {
        for (i = 0; i < 10; i++) {
            if (i < 4) {
                Hu3DModelShadowDispOff(lbl_1_bss_2E24[i]);
            }
            if (i > 2) {
                Hu3DModelShadowDispOff(lbl_1_bss_2D96[i]);
                Hu3DModelShadowDispOff(lbl_1_bss_2D82[i]);
            }
            Hu3DModelAttrSet(lbl_1_bss_2BCC[i], 1);
            Hu3DModelAttrSet(lbl_1_bss_2BB8[i], 1);
        }
        Hu3DCameraCreate(2);
        Hu3DCameraPerspectiveSet(3, 45.0f, 20.0f, 25000.0f, lbl_1_data_23C[0] / lbl_1_data_244[0]);
        Hu3DCameraViewportSet(2, lbl_1_data_24C[0], lbl_1_data_254[0], lbl_1_data_25C[0], lbl_1_data_264[0], 0.0f, 1.0f);
        Hu3DCameraScissorSet(2, lbl_1_data_24C[0], lbl_1_data_254[0], lbl_1_data_25C[0], lbl_1_data_264[0]);
        lbl_1_bss_2288 = omAddObjEx(lbl_1_bss_2284, 0x7FDA, 0, 0, -1, omOutViewMulti);
        lbl_1_bss_2288->work[0] = 2;
        camPos.x = 0.0f;
        camPos.y = 1483.0f;
        camPos.z = 1130.0f;
        camTarget.x = 0.0f;
        camTarget.y = 0.0f;
        camTarget.z = 117.0f;
        lbl_1_bss_68.x = 0.0f;
        lbl_1_bss_68.y = 10000.0f;
        lbl_1_bss_68.z = 0.0f;
        lbl_1_bss_5C.x = 0.0f;
        lbl_1_bss_5C.y = 10000.0f;
        lbl_1_bss_5C.z = 0.0f;
        lbl_1_bss_50.x = 0.0f;
        lbl_1_bss_50.y = 1.0f;
        lbl_1_bss_50.z = 0.0f;
        lbl_1_bss_44.x = 0.1f;
        lbl_1_bss_44.y = 0.0f;
        lbl_1_bss_44.z = -0.1f;
        lbl_1_bss_38.x = 0.1f;
        lbl_1_bss_38.y = 0.0f;
        lbl_1_bss_38.z = -0.1f;
        Hu3DShadowMultiPosSet(&lbl_1_bss_68, &lbl_1_bss_50, &lbl_1_bss_44, 3);
        for (i = 0; i < 2; i++) {
            CenterM[i].x = 0.0f;
            CenterM[i].z = 117.0f;
            CenterM[i].y = 0.0f;
            PSVECSubtract(&camPos, &camTarget, &dir);
            CZoomM[i] = sqrtf(dir.z * dir.z + (dir.x * dir.x + dir.y * dir.y));
            CRotM[i].x = 180.0 * (atan2(-dir.y, sqrtf(dir.x * dir.x + dir.z * dir.z)) / M_PI);
            CRotM[i].y = 180.0 * (atan2(dir.x, dir.z) / M_PI);
        }
        for (i = 0; i < 5; i++) {
            Hu3DModelCameraSet(lbl_1_bss_2DAA[i], 3);
            Hu3DModelCameraSet(lbl_1_bss_2CD0[i], 3);
            if (i == 0 || i == 1 || i == 4) {
                Hu3DModelCameraSet(lbl_1_bss_2CC6[i], 3);
            }
            if (i == 2 || i == 3 || i == 4) {
                Hu3DModelCameraSet(lbl_1_bss_2CBC[i], 3);
            }
        }
    }
    if (frame <= 0x1C2 && frame >= 0x19A) {
        Hu3DCameraPerspectiveSet(3, 45.0f, 20.0f, 25000.0f, lbl_1_data_23C[0] / lbl_1_data_244[0]);
        Hu3DCameraViewportSet(1, lbl_1_data_22C[0], lbl_1_data_234[0], lbl_1_data_23C[0], lbl_1_data_244[0], 0.0f, 1.0f);
        Hu3DCameraViewportSet(2, lbl_1_data_24C[0], lbl_1_data_254[0], lbl_1_data_25C[0], lbl_1_data_264[0], 0.0f, 1.0f);
        Hu3DCameraScissorSet(1, lbl_1_data_22C[1], lbl_1_data_234[1], lbl_1_data_23C[1], lbl_1_data_244[1]);
        Hu3DCameraScissorSet(2, lbl_1_data_24C[1], lbl_1_data_254[1], lbl_1_data_25C[1], lbl_1_data_264[1]);
        if (lbl_1_data_23C[0] > 334.0f) {
            lbl_1_data_23C[0] -= 7.65;
        }
        if (lbl_1_data_23C[1] > 318.0f) {
            lbl_1_data_23C[1] -= 8.05;
        }
        if (lbl_1_data_24C[0] > 304.0f) {
            lbl_1_data_24C[0] -= 8.4;
        }
        if (lbl_1_data_25C[0] < 334.0f) {
            lbl_1_data_25C[0] += 8.35;
        }
        if (lbl_1_data_24C[1] > 322.0f) {
            lbl_1_data_24C[1] -= 7.95;
        }
        if (lbl_1_data_25C[1] < 318.0f) {
            lbl_1_data_25C[1] += 7.95;
        }
        if (frame == 0x1C2) {
            for (i = 0; i < 10; i++) {
                Hu3DModelShadowDispOn(lbl_1_bss_2D96[i]);
                Hu3DModelShadowDispOn(lbl_1_bss_2D82[i]);
                if (i < 4) {
                    Hu3DModelShadowDispOn(lbl_1_bss_2E24[i]);
                    Hu3DModelShadowDispOn(lbl_1_bss_2D7A[i]);
                }
            }
        }
    }
    if (frame >= 0x1C3 && frame < 0x1FF) {
        if (frame == 0x1C3) {
            Hu3DModelKill(lbl_1_bss_2BE0);
            for (i = 2; i < 5; i++) {
                if (i == 2 || i == 3 || i == 4) {
                    Hu3DModelCameraSet(lbl_1_bss_2CBC[i], 0);
                }
                Hu3DModelCameraSet(lbl_1_bss_2DAA[i], 0);
                Hu3DModelCameraSet(lbl_1_bss_2CD0[i], 0);
            }
            Hu3DModelCameraSet(lbl_1_bss_2CC6[4], 0);
            Hu3DModelCameraSet(lbl_1_bss_2BF8, 0);
            Hu3DModelCameraSet(lbl_1_bss_2C9A, 0);
            Hu3DModelCameraSet(lbl_1_bss_2C98, 0);
        }
        lbl_1_data_2A0 -= 10.0;
        for (i = 0; i < 4; i++) {
            lbl_1_bss_1654[i].pos.z = lbl_1_data_2A0;
            Hu3DModelPosSet(lbl_1_bss_2E24[i], slotX[i], 0.0f, lbl_1_data_2A0);
        }
        if (frame == 0x1C3) {
            for (i = 0; i < 4; i++) {
                CharMotionSet(lbl_1_bss_2C4A[i], lbl_1_bss_2DB4[i][2]);
            }
        }
    }
    if (frame >= 0x1FE && frame < 0x21C) {
        if (frame == 0x1FE) {
            for (i = 0; i < 4; i++) {
                CharMotionSet(lbl_1_bss_2C4A[i], lbl_1_bss_2DB4[i][0]);
            }
        }
    } else if (frame >= 0x21C && frame < 0x24E) {
        if (frame == 0x21C) {
            for (i = 0; i < 3; i++) {
                Hu3DModelAttrReset(lbl_1_bss_2D96[i], 1);
                Hu3DModelAttrReset(lbl_1_bss_2D82[i], 1);
            }
        } else if (frame == 0x221) {
            for (i = 0; i < 10; i++) {
                Hu3DModelAttrReset(lbl_1_bss_2BCC[i], 1);
                Hu3DModelAttrReset(lbl_1_bss_2BB8[i], 1);
                if (i < 3) {
                    Hu3DModelPosSet(lbl_1_bss_2BCC[i], lbl_1_bss_1CE4[i].pos.x, 0.0f, lbl_1_bss_1CE4[i].pos.z);
                    Hu3DModelPosSet(lbl_1_bss_2BB8[i], lbl_1_bss_1834[i].pos.x, 0.0f, lbl_1_bss_1834[i].pos.z);
                }
            }
        } else if (frame == 0x23A) {
            for (i = 0; i < 3; i++) {
                Hu3DModelAttrReset(lbl_1_bss_2D96[i], 0x40000002);
                Hu3DModelAttrReset(lbl_1_bss_2D82[i], 0x40000002);
            }
            fn_1_2B1F8(0x754, lbl_1_bss_1CE4[0].pos, 1, 0);
            fn_1_2B1F8(0x754, lbl_1_bss_1834[0].pos, 2, 0);
        }
        if (frame < 0x23A) {
            for (i = 0; i < 3; i++) {
                lbl_1_bss_1CE4[i].pos.y -= 40.0;
                lbl_1_bss_1834[i].pos.y -= 40.0;
                Hu3DModelPosSetV(lbl_1_bss_2D96[i], &lbl_1_bss_1CE4[i].pos);
                Hu3DModelPosSetV(lbl_1_bss_2D82[i], &lbl_1_bss_1834[i].pos);
            }
        }
    } else if (frame >= 0x24E) {
        for (i = 0; i < 3; i++) {
            lbl_1_bss_1CE4[i].pos.y = 0.0f;
            lbl_1_bss_1834[i].pos.y = 0.0f;
            lbl_1_bss_2550[i] = 1;
            lbl_1_bss_2528[i] = 1;
            Hu3DModelPosSetV(lbl_1_bss_2D96[i], &lbl_1_bss_1CE4[i].pos);
            Hu3DModelPosSetV(lbl_1_bss_2BCC[i], &lbl_1_bss_1CE4[i].pos);
            Hu3DModelPosSetV(lbl_1_bss_2D82[i], &lbl_1_bss_1834[i].pos);
            Hu3DModelPosSetV(lbl_1_bss_2BB8[i], &lbl_1_bss_1834[i].pos);
        }
        for (i = 0; i < 4; i++) {
            if (i < 2) {
                Hu3DModelObjPosGet(lbl_1_bss_2E24[i], lbl_1_data_408[0], &itemPos[i]);
            } else {
                Hu3DModelObjPosGet(lbl_1_bss_2E24[i], lbl_1_data_408[1], &itemPos[i]);
            }
            Hu3DModelPosSetV(lbl_1_bss_2C26[i], &itemPos[i]);
            for (j = 0; j < 2; j++) {
                lbl_1_bss_1294[i][j].pos.x = itemPos[i].x;
                lbl_1_bss_1294[i][j].pos.y = itemPos[i].y;
                lbl_1_bss_1294[i][j].pos.z = itemPos[i].z;
                Hu3DModelPosSetV(lbl_1_bss_2C80[i][j], &lbl_1_bss_1294[i][j].pos);
            }
        }
        MgSeqModeNext();
    }
}

/* MgSeq start: start the BGM once, at frame 3. */
void fn_1_4A04(s16 mode, s16 frame)
{
    if (lbl_1_data_488 == -1 && frame == 3) {
        lbl_1_data_488 = HuAudBGMPlay(0x39);
    }
}

/* MgSeq main. Every frame: blink the item hooks of a team whose goal object
 * is nearly broken, restart the hook effects of a moving goal object, and on
 * frame 0 set the COM tuning per slot from its difficulty. When fn_1_7D48
 * reports a goal (bss_8[0] == 1) it moves the winner's models to camera 0,
 * shows the winners' items and goes to finish. Turns the race timer's
 * countdown on at frame 16200 and goes to finish when it runs out. Then, per
 * team, advances the obstacle set (bss_2B3C) once every obstacle of the
 * current set has been out of |x| <= 500 for 60 frames. */
void fn_1_4A58(s16 mode, s16 frame)
{
    f32 comSpeed[4] = { 1.0f, 1.4f, 1.8f, 2.0f };
    f32 comWait[4] = { 60.0f, 30.0f, 22.0f, 12.0f };
    f32 unusedRange[2] = { -10.0f, 10.0f };
    f32 unusedScale[9] = { 1.0f, 0.8f, 0.1f, 1.0f, 0.6f, 0.1f, 1.0f, 0.3f, 0.1f };
    Vec hookPos[4];
    s32 i;
    s32 j;
    s32 k;
    s32 m;

    lbl_1_bss_4 = 1;

    /* Item hooks: shown while the goal object is damaged (20 < hits < 36),
     * blinking every 4 frames while it is about to break (36..44). */
    if (lbl_1_data_7C[0] > 20 && lbl_1_data_7C[0] < 36) {
        Hu3DModelHookSet(lbl_1_bss_2C7C[0], "g068m2-itemhook_M", lbl_1_bss_2C90[0]);
        Hu3DModelAttrReset(lbl_1_bss_2C90[0], M775_DISPOFF);
    } else if (lbl_1_data_7C[0] < 45 && lbl_1_data_7C[0] >= 36) {
        if (frame % 4 == 0 && lbl_1_data_CC[0] == 0) {
            Hu3DModelAttrSet(lbl_1_bss_2C90[0], M775_DISPOFF);
            lbl_1_data_CC[0] = 1;
        } else if (frame % 4 == 0 && lbl_1_data_CC[0] == 1) {
            Hu3DModelAttrReset(lbl_1_bss_2C90[0], M775_DISPOFF);
            lbl_1_data_CC[0] = 0;
        }
    }
    if (lbl_1_data_7C[1] > 20 && lbl_1_data_7C[1] < 36) {
        Hu3DModelHookSet(lbl_1_bss_2C7C[1], "g068m2-itemhook_M", lbl_1_bss_2C90[1]);
        Hu3DModelAttrReset(lbl_1_bss_2C90[1], M775_DISPOFF);
    } else if (lbl_1_data_7C[1] < 45 && lbl_1_data_7C[1] >= 36) {
        if (frame % 4 == 0 && lbl_1_data_CC[1] == 0) {
            Hu3DModelAttrSet(lbl_1_bss_2C90[1], M775_DISPOFF);
            lbl_1_data_CC[1] = 1;
        } else if (frame % 4 == 0 && lbl_1_data_CC[1] == 1) {
            Hu3DModelAttrReset(lbl_1_bss_2C90[1], M775_DISPOFF);
            lbl_1_data_CC[1] = 0;
        }
    }

    /* Goal section: when the goal object moved, restart the hook effect of
     * every null below y = -1. */
    for (i = 0; i < 2; i++) {
        if (lbl_1_bss_144[i][9] == 3) {
            if (lbl_1_bss_2194[i].pos.x != lbl_1_bss_2300[i].x || lbl_1_bss_2194[i].pos.z != lbl_1_bss_2300[i].z) {
                for (j = 0; j < 4; j++) {
                    Hu3DModelObjPosGet(lbl_1_bss_2C7C[i], lbl_1_data_478[j], &hookPos[j]);
                    if (hookPos[j].y < -1.0) {
                        fn_1_2B864(i, j);
                    }
                }
                lbl_1_bss_2300[i].x = lbl_1_bss_2194[i].pos.x;
                lbl_1_bss_2300[i].z = lbl_1_bss_2194[i].pos.z;
            }
        }
    }

    /* Frame 0: COM tuning by difficulty. */
    if (frame == 0) {
        for (i = 0; i < 4; i++) {
            if (GwPlayerConf[lbl_1_bss_2874[i]].iscom) {
                lbl_1_bss_2854[i] = 1;
                lbl_1_bss_2850 = GwPlayerConf[lbl_1_bss_2874[i]].dif;
                if (lbl_1_bss_2850 == 0) {
                    lbl_1_bss_23F0[i] = comSpeed[0];
                    lbl_1_bss_23E0[i] = comWait[0];
                    lbl_1_data_124[i] = 40;
                    lbl_1_bss_74[i].unk18 = 0;
                    lbl_1_bss_24A8[i] = 90.0f;
                    lbl_1_bss_2508[i] = 80;
                } else if (lbl_1_bss_2850 == 1) {
                    lbl_1_bss_23F0[i] = comSpeed[1];
                    lbl_1_bss_23E0[i] = comWait[1];
                    lbl_1_data_124[i] = 30;
                    lbl_1_bss_74[i].unk18 = 1;
                    lbl_1_bss_24A8[i] = 80.0f;
                    lbl_1_bss_2508[i] = 90;
                } else if (lbl_1_bss_2850 == 2) {
                    lbl_1_bss_23F0[i] = comSpeed[2];
                    lbl_1_bss_23E0[i] = comWait[2];
                    lbl_1_data_124[i] = 20;
                    lbl_1_bss_74[i].unk18 = 2;
                    lbl_1_bss_24A8[i] = 60.0f;
                    lbl_1_bss_2508[i] = 110;
                } else if (lbl_1_bss_2850 == 3) {
                    lbl_1_bss_23F0[i] = comSpeed[3];
                    lbl_1_bss_23E0[i] = comWait[3];
                    lbl_1_data_124[i] = 15;
                    lbl_1_bss_74[i].unk18 = 3;
                    lbl_1_bss_24A8[i] = 60.0f;
                    lbl_1_bss_2508[i] = 150;
                }
            } else {
                lbl_1_bss_2854[i] = 0;
            }
        }
    }

    /* Goal reached: winner's models to camera 0, item-down poses, finish. */
    if (lbl_1_bss_8[0] == 1) {
        for (i = 0; i < 10; i++) {
            if (i < 6) {
                Hu3DModelCameraSet(lbl_1_bss_2C52[lbl_1_data_84 - 1][i], 0);
            }
            if (lbl_1_data_84 == M775_WIN_TEAM0) {
                Hu3DModelCameraSet(lbl_1_bss_2D96[i], 0);
                Hu3DModelCameraSet(lbl_1_bss_2D2A[i][0], 0);
            } else {
                Hu3DModelCameraSet(lbl_1_bss_2D82[i], 0);
                Hu3DModelCameraSet(lbl_1_bss_2CDA[i][0], 0);
            }
        }
        if (lbl_1_data_84 == M775_WIN_TEAM0) {
            lbl_1_bss_2B10[0] = 0;
            lbl_1_bss_2B10[1] = 0;
            lbl_1_data_4[0] = 0;
            lbl_1_data_4[1] = 0;
            CharMotionSet(lbl_1_bss_2C4A[0], lbl_1_bss_2DB4[0][0]);
            CharMotionSet(lbl_1_bss_2C4A[1], lbl_1_bss_2DB4[1][0]);
            Hu3DModelAttrReset(lbl_1_bss_2E24[0], M775_DISPOFF);
            Hu3DModelAttrReset(lbl_1_bss_2E24[1], M775_DISPOFF);
            Hu3DModelAttrSet(lbl_1_bss_2C80[0][0], M775_DISPOFF);
            Hu3DModelAttrSet(lbl_1_bss_2C80[0][1], M775_DISPOFF);
            Hu3DModelAttrSet(lbl_1_bss_2C80[1][0], M775_DISPOFF);
            Hu3DModelAttrSet(lbl_1_bss_2C80[1][1], M775_DISPOFF);
        } else {
            lbl_1_bss_2B10[2] = 0;
            lbl_1_bss_2B10[3] = 0;
            lbl_1_data_4[2] = 0;
            lbl_1_data_4[3] = 0;
            CharMotionSet(lbl_1_bss_2C4A[2], lbl_1_bss_2DB4[2][0]);
            CharMotionSet(lbl_1_bss_2C4A[3], lbl_1_bss_2DB4[3][0]);
            Hu3DModelAttrReset(lbl_1_bss_2E24[2], M775_DISPOFF);
            Hu3DModelAttrReset(lbl_1_bss_2E24[3], M775_DISPOFF);
            Hu3DModelAttrSet(lbl_1_bss_2C80[2][0], M775_DISPOFF);
            Hu3DModelAttrSet(lbl_1_bss_2C80[2][1], M775_DISPOFF);
            Hu3DModelAttrSet(lbl_1_bss_2C80[3][0], M775_DISPOFF);
            Hu3DModelAttrSet(lbl_1_bss_2C80[3][1], M775_DISPOFF);
        }
        MgSeqModeNext();
    }

    /* Time limit: countdown shown from frame 16200, finish when it ends. */
    if (frame == 16200) {
        MgTimerModeOnSet(lbl_1_bss_228C[0], 1);
    }
    if (MgTimerDoneCheck(lbl_1_bss_228C[0]) == 1) {
        MgSeqModeNext();
    }

    /* Obstacle sets: next set once all of the current one is off course. */
    if (lbl_1_bss_144[0][9] < 3 && lbl_1_bss_2B3C[0] < M775_OBST_COUNT(0)) {
        for (k = 0; k < M775_OBST_COUNT(0); k++) {
            if (!(lbl_1_bss_1CE4[k].pos.x >= -500.0 && lbl_1_bss_1CE4[k].pos.x <= 500.0)) {
                lbl_1_bss_2C++;
            }
        }
        if (lbl_1_bss_2C >= M775_OBST_COUNT(0)) {
            if (lbl_1_bss_2B3C[0] != M775_OBST_COUNT(0)) {
                if (lbl_1_bss_24 < 60) {
                    lbl_1_bss_24++;
                } else if (lbl_1_bss_24 >= 60) {
                    lbl_1_bss_2B3C[0] = M775_OBST_COUNT(0);
                }
            }
        } else {
            lbl_1_bss_2C = 0;
        }
    }
    if (lbl_1_bss_144[1][9] < 3 && lbl_1_bss_2B3C[1] < M775_OBST_COUNT(1)) {
        for (m = 0; m < M775_OBST_COUNT(1); m++) {
            if (!(lbl_1_bss_1834[m].pos.x >= -500.0 && lbl_1_bss_1834[m].pos.x <= 500.0)) {
                lbl_1_bss_30++;
            }
        }
        if (lbl_1_bss_30 >= M775_OBST_COUNT(1)) {
            if (lbl_1_bss_2B3C[1] != M775_OBST_COUNT(1)) {
                if (lbl_1_bss_28 < 60) {
                    lbl_1_bss_28++;
                } else if (lbl_1_bss_28 >= 60) {
                    lbl_1_bss_2B3C[1] = M775_OBST_COUNT(1);
                }
            }
        } else {
            lbl_1_bss_30 = 0;
        }
    }
}

/* Viewport ([0]) and scissor ([1]) of both team cameras from lbl_1_data_22C..264. */
#define M775_VIEWPORTS_SET()                                                                                          \
    Hu3DCameraViewportSet(1, lbl_1_data_22C[0], lbl_1_data_234[0], lbl_1_data_23C[0], lbl_1_data_244[0], 0.0f, 1.0f); \
    Hu3DCameraViewportSet(2, lbl_1_data_24C[0], lbl_1_data_254[0], lbl_1_data_25C[0], lbl_1_data_264[0], 0.0f, 1.0f); \
    Hu3DCameraScissorSet(1, lbl_1_data_22C[1], lbl_1_data_234[1], lbl_1_data_23C[1], lbl_1_data_244[1]);             \
    Hu3DCameraScissorSet(2, lbl_1_data_24C[1], lbl_1_data_254[1], lbl_1_data_25C[1], lbl_1_data_264[1])

/* MgSeq finish. Time up (data_84 == -1): fn_1_2AB84 every frame. Frame 0:
 * timer record off, loop SEs stopped (fn_1_2BAD4), fn_1_2A828, characters
 * shown at full motion speed; on time up only (no winner): game state 1, side
 * models and the goal objects (bss_2C7C) switch motion, fallen side models
 * hidden (a goal already set game state 1 in fn_1_7D48).
 * Frames 1-59: fn_1_2B01C fades. Frames 30-69: the winning team's camera
 * plays the finish camera motion and its viewport grows to full screen while
 * the other one shrinks; frame 70 snaps them. Frames 31-120: the winning
 * goal object blinks (every 4th, then every 2nd frame) and stays hidden.
 * Every frame: fallen obstacles of both teams keep falling (fn_1_1ECC8), and
 * the BGM fades out once the timer message is done. */
void fn_1_5988(s16 mode, s16 frame)
{
    s32 team;
    s32 i;
    s32 j;
    s16 camModel;
    s16 motId;

    if (lbl_1_data_84 == M775_WIN_NONE) {
        fn_1_2AB84(frame);
    }
    if (frame == 0) {
        MgTimerRecordDispOff(lbl_1_bss_228C[0]);
        fn_1_2BAD4();
        fn_1_2A828();
        for (i = 0; i < 4; i++) {
            Hu3DMotionSpeedSet(lbl_1_bss_2E24[i], 1.0f);
            Hu3DModelAttrReset(lbl_1_bss_2E24[i], M775_DISPOFF);
        }
        if (lbl_1_data_84 == M775_WIN_NONE) {
            lbl_1_bss_8[0] = 1;
            for (i = 0; i < 10; i++) {
                Hu3DMotionSet(lbl_1_bss_2D96[i], lbl_1_bss_2C2E[0]);
                Hu3DMotionSet(lbl_1_bss_2D82[i], lbl_1_bss_2C2E[5]);
                if (lbl_1_bss_1CE4[i].unk48 != 0) {
                    Hu3DModelAttrSet(lbl_1_bss_2D96[i], M775_DISPOFF);
                }
                if (lbl_1_bss_1834[i].unk48 != 0) {
                    Hu3DModelAttrSet(lbl_1_bss_2D82[i], M775_DISPOFF);
                }
            }
            Hu3DMotionSet(lbl_1_bss_2C7C[0], lbl_1_bss_2BFA[0][0]);
            Hu3DMotionSet(lbl_1_bss_2C7C[1], lbl_1_bss_2BFA[1][0]);
        }
    } else if (frame < 60) {
        fn_1_2B01C(frame);
    }
    if (frame < 70 && frame >= 30) {
        if (frame == 30) {
            motId = Hu3DMotionCreate(M775_READ(0x990001));
            if (lbl_1_data_84 == M775_WIN_TEAM0) {
                camModel = Hu3DModelCameraCreate(motId, 1);
                Hu3DCameraMotionOn(camModel, 1);
                Hu3DCameraMotionStart(camModel, 1);
            } else if (lbl_1_data_84 == M775_WIN_TEAM1) {
                camModel = Hu3DModelCameraCreate(motId, 2);
                Hu3DCameraMotionOn(camModel, 2);
                Hu3DCameraMotionStart(camModel, 2);
            }
        }
        if (lbl_1_data_84 == M775_WIN_TEAM0) {
            Hu3DCameraPerspectiveSet(3, 45.0f, 20.0f, 25000.0f, lbl_1_data_23C[0] / lbl_1_data_244[0]);
            M775_VIEWPORTS_SET();
            if (lbl_1_data_23C[0] < 640.0f) {
                lbl_1_data_23C[0] += 7.65;
            }
            if (lbl_1_data_23C[1] < 640.0f) {
                lbl_1_data_23C[1] += 8.05;
            }
            if (lbl_1_data_24C[0] < 640.0f) {
                lbl_1_data_24C[0] += 8.4;
            }
            if (lbl_1_data_25C[0] > 0.0f) {
                lbl_1_data_25C[0] -= 8.35;
            }
            if (lbl_1_data_24C[1] < 640.0f) {
                lbl_1_data_24C[1] += 7.95;
            }
            if (lbl_1_data_25C[1] > 0.0f) {
                lbl_1_data_25C[1] -= 7.95;
            }
        } else if (lbl_1_data_84 == M775_WIN_TEAM1) {
            Hu3DCameraPerspectiveSet(3, 45.0f, 20.0f, 25000.0f, lbl_1_data_25C[0] / lbl_1_data_264[0]);
            M775_VIEWPORTS_SET();
            if (lbl_1_data_23C[0] > 0.0f) {
                lbl_1_data_23C[0] -= 8.35;
            }
            if (lbl_1_data_23C[1] > 0.0f) {
                lbl_1_data_23C[1] -= 7.95;
            }
            if (lbl_1_data_24C[0] > 0.0f) {
                lbl_1_data_24C[0] -= 7.6;
            }
            if (lbl_1_data_25C[0] < 640.0f) {
                lbl_1_data_25C[0] += 7.65;
            }
            if (lbl_1_data_24C[1] > 0.0f) {
                lbl_1_data_24C[1] -= 8.05;
            }
            if (lbl_1_data_25C[1] < 640.0f) {
                lbl_1_data_25C[1] += 8.05;
            }
        }
    } else if (frame == 70) {
        if (lbl_1_data_84 == M775_WIN_TEAM0) {
            lbl_1_data_23C[0] = 640.0f;
            lbl_1_data_23C[1] = 640.0f;
            lbl_1_data_22C[0] = 0.0f;
            lbl_1_data_22C[1] = 0.0f;
            lbl_1_data_25C[0] = 0.0f;
            lbl_1_data_25C[1] = 0.0f;
            lbl_1_data_24C[0] = 640.0f;
            lbl_1_data_24C[1] = 640.0f;
            Hu3DCameraPerspectiveSet(3, 45.0f, 20.0f, 25000.0f, lbl_1_data_23C[0] / lbl_1_data_244[0]);
            M775_VIEWPORTS_SET();
        } else if (lbl_1_data_84 == M775_WIN_TEAM1) {
            lbl_1_data_23C[0] = 0.0f;
            lbl_1_data_23C[1] = 0.0f;
            lbl_1_data_22C[0] = 0.0f;
            lbl_1_data_22C[1] = 0.0f;
            lbl_1_data_25C[0] = 640.0f;
            lbl_1_data_25C[1] = 640.0f;
            lbl_1_data_24C[0] = 0.0f;
            lbl_1_data_24C[1] = 0.0f;
            Hu3DCameraPerspectiveSet(3, 45.0f, 20.0f, 25000.0f, lbl_1_data_25C[0] / lbl_1_data_264[0]);
            M775_VIEWPORTS_SET();
        }
    }
    if (frame > 30 && frame <= 80 && lbl_1_data_84 > 0) {
        if (lbl_1_bss_29F4 > 48) {
            lbl_1_bss_29F4 = 0;
        } else {
            lbl_1_bss_29F4++;
            if (lbl_1_bss_29F4 % 4 == 0 && (Hu3DModelAttrGet(lbl_1_bss_2C7C[lbl_1_data_84 - 1]) & M775_DISPOFF)) {
                Hu3DModelAttrReset(lbl_1_bss_2C7C[lbl_1_data_84 - 1], M775_DISPOFF);
            } else if (lbl_1_bss_29F4 % 4 == 0 && Hu3DModelAttrGet(lbl_1_bss_2C7C[lbl_1_data_84 - 1]) != 1) {
                Hu3DModelAttrSet(lbl_1_bss_2C7C[lbl_1_data_84 - 1], M775_DISPOFF);
            }
        }
    }
    if (frame > 80 && frame <= 120 && lbl_1_data_84 > 0) {
        if (lbl_1_bss_29F4 > 38) {
            Hu3DModelAttrSet(lbl_1_bss_2C7C[lbl_1_data_84 - 1], M775_DISPOFF);
        } else {
            lbl_1_bss_29F4++;
            if (lbl_1_bss_29F4 % 2 == 0 && (Hu3DModelAttrGet(lbl_1_bss_2C7C[lbl_1_data_84 - 1]) & M775_DISPOFF)) {
                Hu3DModelAttrReset(lbl_1_bss_2C7C[lbl_1_data_84 - 1], M775_DISPOFF);
            } else if (lbl_1_bss_29F4 % 2 == 0 && Hu3DModelAttrGet(lbl_1_bss_2C7C[lbl_1_data_84 - 1]) != 1) {
                Hu3DModelAttrSet(lbl_1_bss_2C7C[lbl_1_data_84 - 1], M775_DISPOFF);
            }
        }
    }
    for (team = 0; team < 2; team++) {
        if (lbl_1_data_64[team] > 0 && lbl_1_bss_144[team][9] != 3) {
            for (j = 3; j <= lbl_1_bss_2B3C[team] + 2; j++) {
                if (team == 0 && lbl_1_bss_1CE4[j].pos.y > 0.0) {
                    fn_1_1ECC8(team, j);
                }
                if (team == 1 && lbl_1_bss_1834[j].pos.y > 0.0) {
                    fn_1_1ECC8(team, j);
                }
            }
        }
        if (lbl_1_data_64[team] > 0 && lbl_1_data_88[team] > 0 && lbl_1_bss_144[team][9] == 3) {
            for (j = 0; j < lbl_1_data_88[team]; j++) {
                if (team == 0 && lbl_1_bss_1CE4[j].pos.y > 0.0) {
                    fn_1_1ECC8(0, j);
                }
                if (team == 1 && lbl_1_bss_1834[j].pos.y > 0.0) {
                    fn_1_1ECC8(1, j);
                }
            }
        }
    }
    if (lbl_1_data_488 != -1) {
        if (GMesStatGet(MgSeqTimerGMesIDGet()) & 0x10) {
            HuAudSStreamFadeOut(lbl_1_data_488, 1000);
            lbl_1_data_488 = -1;
        }
    }
}

/* MgSeq preWin. Frames < 90: winners walk off (fn_1_298C8); 90..209: walk on
 * (fn_1_2A040). Frame 90: winner camera motion 0x990002 on the winner camera
 * bit (team 0 bit 1, team 1 bit 2); time up instead resets all side models to
 * their idle motion. Game state 2. Frame 210: winners to motion 9; 240..269:
 * motion 10 at 240, the two winners spin in opposite directions by 6 degrees
 * a frame (data_B4[0..1], the left one clockwise), frame 269 faces them front
 * and back to motion 9. Leaves after frame 300 (team win) or 60 (time up). */
void fn_1_6DAC(s16 mode, s16 frame)
{
    s32 i;
    s16 camModel;
    s16 motId;

    MgSeqModeChangeOff();
    if (frame < 90) {
        fn_1_298C8(lbl_1_data_84, frame);
    }
    if (frame >= 90 && frame < 210) {
        fn_1_2A040(lbl_1_data_84, frame);
    }
    if (frame == 90) {
        motId = Hu3DMotionCreate(M775_READ(0x990002));
        if (lbl_1_data_84 == M775_WIN_TEAM0) {
            camModel = Hu3DModelCameraCreate(motId, 1);
            Hu3DCameraMotionOn(camModel, 1);
            Hu3DCameraMotionStart(camModel, 1);
        } else if (lbl_1_data_84 == M775_WIN_TEAM1) {
            camModel = Hu3DModelCameraCreate(motId, 2);
            Hu3DCameraMotionOn(camModel, 2);
            Hu3DCameraMotionStart(camModel, 2);
        } else if (lbl_1_data_84 == M775_WIN_NONE) {
            for (i = 0; i < 10; i++) {
                Hu3DMotionSet(lbl_1_bss_2D96[i], lbl_1_bss_2C2E[0]);
                Hu3DMotionSet(lbl_1_bss_2D82[i], lbl_1_bss_2C2E[5]);
            }
        }
        lbl_1_bss_8[0] = 2;
    } else if (frame == 210) {
        if (lbl_1_data_84 == M775_WIN_TEAM0) {
            CharMotionShiftSet(lbl_1_bss_2C4A[0], lbl_1_bss_2DB4[0][9], 0.0f, 8.0f, 0);
            CharMotionShiftSet(lbl_1_bss_2C4A[1], lbl_1_bss_2DB4[1][9], 0.0f, 8.0f, 0);
        } else if (lbl_1_data_84 == M775_WIN_TEAM1) {
            CharMotionShiftSet(lbl_1_bss_2C4A[2], lbl_1_bss_2DB4[2][9], 0.0f, 8.0f, 0);
            CharMotionShiftSet(lbl_1_bss_2C4A[3], lbl_1_bss_2DB4[3][9], 0.0f, 8.0f, 0);
        }
    } else if (frame >= 240 && frame < 270) {
        if (lbl_1_data_84 == M775_WIN_TEAM0) {
            if (frame == 240) {
                CharMotionShiftSet(lbl_1_bss_2C4A[0], lbl_1_bss_2DB4[0][10], 0.0f, 8.0f, 0);
                CharMotionShiftSet(lbl_1_bss_2C4A[1], lbl_1_bss_2DB4[1][10], 0.0f, 8.0f, 0);
            }
            Hu3DModelRotSet(lbl_1_bss_2E24[0], 0.0f, lbl_1_data_B4[0], 0.0f);
            Hu3DModelRotSet(lbl_1_bss_2E24[1], 0.0f, lbl_1_data_B4[1], 0.0f);
            if (lbl_1_bss_1654[0].pos.x < lbl_1_bss_1654[1].pos.x) {
                lbl_1_data_B4[0] += 6.0;
                lbl_1_data_B4[1] -= 6.0;
            } else {
                lbl_1_data_B4[0] -= 6.0;
                lbl_1_data_B4[1] += 6.0;
            }
            if (frame == 269) {
                Hu3DModelRotSet(lbl_1_bss_2E24[0], 0.0f, 0.0f, 0.0f);
                Hu3DModelRotSet(lbl_1_bss_2E24[1], 0.0f, 0.0f, 0.0f);
                CharMotionShiftSet(lbl_1_bss_2C4A[0], lbl_1_bss_2DB4[0][9], 0.0f, 8.0f, 0);
                CharMotionShiftSet(lbl_1_bss_2C4A[1], lbl_1_bss_2DB4[1][9], 0.0f, 8.0f, 0);
            }
        } else if (lbl_1_data_84 == M775_WIN_TEAM1) {
            if (frame == 240) {
                CharMotionShiftSet(lbl_1_bss_2C4A[2], lbl_1_bss_2DB4[2][10], 0.0f, 8.0f, 0);
                CharMotionShiftSet(lbl_1_bss_2C4A[3], lbl_1_bss_2DB4[3][10], 0.0f, 8.0f, 0);
            }
            Hu3DModelRotSet(lbl_1_bss_2E24[2], 0.0f, lbl_1_data_B4[0], 0.0f);
            Hu3DModelRotSet(lbl_1_bss_2E24[3], 0.0f, lbl_1_data_B4[1], 0.0f);
            if (lbl_1_bss_1654[2].pos.x < lbl_1_bss_1654[3].pos.x) {
                lbl_1_data_B4[0] += 6.0;
                lbl_1_data_B4[1] -= 6.0;
            } else {
                lbl_1_data_B4[0] -= 6.0;
                lbl_1_data_B4[1] += 6.0;
            }
            if (frame == 269) {
                Hu3DModelRotSet(lbl_1_bss_2E24[2], 0.0f, 0.0f, 0.0f);
                Hu3DModelRotSet(lbl_1_bss_2E24[3], 0.0f, 0.0f, 0.0f);
                CharMotionShiftSet(lbl_1_bss_2C4A[2], lbl_1_bss_2DB4[2][9], 0.0f, 8.0f, 0);
                CharMotionShiftSet(lbl_1_bss_2C4A[3], lbl_1_bss_2DB4[3][9], 0.0f, 8.0f, 0);
            }
        }
    }
    if (lbl_1_data_84 > 0 && frame > 300) {
        MgSeqModeNext();
    } else if (lbl_1_data_84 < 0 && frame > 60) {
        MgSeqModeNext();
        return;
    }
}

/* MgSeq winner. Frame 0: game state 3, then for the winning team (data_84):
 * 10 coins to each of its players (GwPlayer mgCoinBonus, skipped under flag
 * 0x10010), the winner message with its two characters (left one first, by
 * slot x), win motions (12) and jingle 0x68. Draw / time up: draw message,
 * motion 13 for everyone, jingle 0x6A, no coins. Frame 4: winner voices. */
void fn_1_782C(s16 mode, s16 frame)
{
    s16 none = -1;
    s32 i;

    if (frame == 0) {
        lbl_1_bss_8[0] = 3;
        if (lbl_1_data_84 == M775_WIN_TEAM0) {
            for (i = 0; i < 4; i++) {
                if (GwPlayerConf[i].grp == 0 && !_CheckFlag(0x10010)) {
                    GwPlayer[i].mgCoinBonus = 10;
                }
            }
            if (lbl_1_bss_1654[0].pos.x < lbl_1_bss_1654[1].pos.x) {
                GMesCreate(4, 3, lbl_1_bss_2C4A[0], lbl_1_bss_2C4A[1], none, none, none, none, none, none);
            } else {
                GMesCreate(4, 3, lbl_1_bss_2C4A[1], lbl_1_bss_2C4A[0], none, none, none, none, none, none);
            }
            CharMotionShiftSet(lbl_1_bss_2C4A[0], lbl_1_bss_2DB4[0][12], 0.0f, 8.0f, 0);
            CharMotionShiftSet(lbl_1_bss_2C4A[1], lbl_1_bss_2DB4[1][12], 0.0f, 8.0f, 0);
            HuAudJinglePlay(0x68);
        } else if (lbl_1_data_84 == M775_WIN_TEAM1) {
            for (i = 0; i < 4; i++) {
                if (GwPlayerConf[i].grp == 1 && !_CheckFlag(0x10010)) {
                    GwPlayer[i].mgCoinBonus = 10;
                }
            }
            if (lbl_1_bss_1654[2].pos.x < lbl_1_bss_1654[3].pos.x) {
                GMesCreate(4, 3, lbl_1_bss_2C4A[2], lbl_1_bss_2C4A[3], none, none, none, none, none, none);
            } else {
                GMesCreate(4, 3, lbl_1_bss_2C4A[3], lbl_1_bss_2C4A[2], none, none, none, none, none, none);
            }
            CharMotionShiftSet(lbl_1_bss_2C4A[2], lbl_1_bss_2DB4[2][12], 0.0f, 8.0f, 0);
            CharMotionShiftSet(lbl_1_bss_2C4A[3], lbl_1_bss_2DB4[3][12], 0.0f, 8.0f, 0);
            HuAudJinglePlay(0x68);
        } else {
            GMesCreate(2, 2);
            CharMotionShiftSet(lbl_1_bss_2C4A[0], lbl_1_bss_2DB4[0][13], 0.0f, 8.0f, 0);
            CharMotionShiftSet(lbl_1_bss_2C4A[1], lbl_1_bss_2DB4[1][13], 0.0f, 8.0f, 0);
            CharMotionShiftSet(lbl_1_bss_2C4A[2], lbl_1_bss_2DB4[2][13], 0.0f, 8.0f, 0);
            CharMotionShiftSet(lbl_1_bss_2C4A[3], lbl_1_bss_2DB4[3][13], 0.0f, 8.0f, 0);
            HuAudJinglePlay(0x6A);
        }
    } else if (frame == 4) {
        if (lbl_1_data_84 == M775_WIN_TEAM0) {
            CharFXPlay(lbl_1_bss_2C4A[0], 0x1FF);
            CharFXPlay(lbl_1_bss_2C4A[1], 0x1FF);
        } else if (lbl_1_data_84 == M775_WIN_TEAM1) {
            CharFXPlay(lbl_1_bss_2C4A[2], 0x1FF);
            CharFXPlay(lbl_1_bss_2C4A[3], 0x1FF);
        }
    }
}

/* Main object (OMOBJ func, added by ObjectSetup, never deleted): runs every frame for the whole
 * minigame. 1. Section signs (bss_2C6C[team][sec]) and the carried items' respawn / pickup
 * motions (bss_2778 / 27E8 state, bss_2348 / 2318 timers), team 0 then team 1 (normal sections or
 * the goal section bss_144[team][9] == 3). 2. While the race runs (bss_4 == 1, bss_8[0] == 0):
 * per slot, move from the pad (player) or the COM steering (fn_1_22B4C / fn_1_25254), clamp to
 * the section box bss_194[team], push against the teammate, carry and throw items (A /
 * fn_1_2791C), item-hit stun (data_4 1 / 2) and blink. 3. Obstacles of both teams (fn_1_1633C
 * wander, fn_1_282E0 head drop, obstacle pushes), the goal chaser (fn_1_1F794 / fn_1_28844),
 * character vs obstacle / chaser pushes, fallen obstacles removed, section cleared -> fn_1_1A4DC,
 * goal object hit 45 times -> winner (data_84, bss_8[0]). 4. bss_8[0] == 3: winner flower
 * animation. */
void fn_1_7D48(OMOBJ *obj)
{
    s32 laneMate[4] = { 1, 0, 3, 2 };
    s32 unusedWait[4] = { 60, 40, 20, 10 };
    s32 unusedStep[2] = { 8, 16 };
    s32 unusedDir[2] = { 1, 0 };
    s32 unusedTbl[2][10] = { { 5, 10, 15, 20, 25, 30, 35, 40, 45, 50 }, { 5, 10, 15, 20, 25, 30, 35, 40, 45, 50 } };
    f32 unusedDist[4] = { 50.0f, 200.0f, 300.0f, 400.0f };
    Vec headPos[2][10];
    Vec goalPos[2];
    Vec hookPos[4];
    Vec flowerPos;
    f32 motTime;
    f32 speed;
    s32 slot;
    s32 i;
    s32 j;
    s32 k;
    s32 n;
    s32 mate;
    s32 obst;
    s32 other;
    s32 chaser;
    s32 fell;
    s32 cnt0;
    s32 cnt1;
    s32 fade0;
    s32 fade1;
    s32 team;
    s32 idx;

    /* Section sign of team 0: swings while walking in, else rests at 0. */
    if (lbl_1_bss_27C8[0][lbl_1_bss_144[0][9]] == 1) {
        if (lbl_1_data_A4[0] == 0) {
            HuAudFXPlay(0x75F);
            lbl_1_data_A4[0] = 1;
        }
        if (lbl_1_bss_2398[0] >= 0.0 && lbl_1_bss_2398[0] < 30.0) {
            lbl_1_bss_2398[0] += 1.0;
        } else {
            lbl_1_bss_2398[0] = 30.0f;
        }
        Hu3DModelAttrSet(lbl_1_bss_2C6C[0][lbl_1_bss_144[0][9]], M775_CLUSTER_PAUSE);
        Hu3DMotionClusterTimeSet(lbl_1_bss_2C6C[0][lbl_1_bss_144[0][9]], 0, lbl_1_bss_2398[0]);
        Hu3DModelAttrReset(lbl_1_bss_2C6C[0][lbl_1_bss_144[0][9]], M775_CLUSTER_PAUSE);
    } else {
        for (k = 0; k < 4; k++) {
            if (lbl_1_bss_27C8[0][k] == 0) {
                Hu3DMotionClusterTimeSet(lbl_1_bss_2C6C[0][k], 0, 0.0f);
                Hu3DModelAttrSet(lbl_1_bss_2C6C[0][k], M775_CLUSTER_PAUSE);
            }
        }
    }
    if (lbl_1_bss_27C8[1][lbl_1_bss_144[1][9]] == 1) {
        if (lbl_1_data_A4[1] == 0) {
            HuAudFXPlay(0x75F);
            lbl_1_data_A4[1] = 1;
        }
        if (lbl_1_bss_2398[1] >= 0.0 && lbl_1_bss_2398[1] < 30.0) {
            lbl_1_bss_2398[1] += 1.0;
        } else {
            lbl_1_bss_2398[1] = 30.0f;
        }
        Hu3DModelAttrSet(lbl_1_bss_2C6C[1][lbl_1_bss_144[1][9]], M775_CLUSTER_PAUSE);
        Hu3DMotionClusterTimeSet(lbl_1_bss_2C6C[1][lbl_1_bss_144[1][9]], 0, lbl_1_bss_2398[1]);
        Hu3DModelAttrReset(lbl_1_bss_2C6C[1][lbl_1_bss_144[1][9]], M775_CLUSTER_PAUSE);
    } else {
        for (k = 0; k < 4; k++) {
            if (lbl_1_bss_27C8[1][k] == 0) {
                Hu3DMotionClusterTimeSet(lbl_1_bss_2C6C[1][k], 0, 0.0f);
                Hu3DModelAttrSet(lbl_1_bss_2C6C[1][k], M775_CLUSTER_PAUSE);
            }
        }
    }

    /* Team 0 items: state 1 = respawn motion (14..30), 2 = thrown (timer to 0). */
    if (lbl_1_bss_144[0][9] < 3) {
        for (i = 0; i < (&lbl_1_bss_144[0][1])[lbl_1_bss_144[0][9]]; i++) { /* indexed by section, not set */
            if (lbl_1_bss_2778[0][i] == 1) {
                if (lbl_1_bss_2348[0][i] > 14.0 && lbl_1_bss_2348[0][i] <= 30.0) {
                    lbl_1_bss_2348[0][i] -= 1.0;
                } else {
                    lbl_1_bss_2348[0][i] = 14.0f;
                }
                Hu3DModelAttrSet(lbl_1_bss_2D2A[i][0], M775_CLUSTER_PAUSE);
                Hu3DMotionClusterTimeSet(lbl_1_bss_2D2A[i][0], 0, lbl_1_bss_2348[0][i]);
                Hu3DModelAttrReset(lbl_1_bss_2D2A[i][0], M775_CLUSTER_PAUSE);
            } else if (lbl_1_bss_2778[0][i] == 2) {
                if (lbl_1_bss_2348[0][i] > 0.0) {
                    lbl_1_bss_2348[0][i] -= 1.0;
                    if (lbl_1_data_4[0] == 2 && lbl_1_bss_1654[0].unk60 == i) {
                        lbl_1_bss_C04[i].pos.x = lbl_1_bss_1654[0].pos.x;
                        lbl_1_bss_C04[i].pos.y = lbl_1_bss_1654[0].pos.y;
                        lbl_1_bss_C04[i].pos.z = lbl_1_bss_1654[0].pos.z;
                        Hu3DModelPosSet(lbl_1_bss_2D2A[i][0], lbl_1_bss_C04[i].pos.x, lbl_1_bss_C04[i].pos.y, lbl_1_bss_C04[i].pos.z);
                    }
                    if (lbl_1_data_4[1] == 2 && lbl_1_bss_1654[1].unk60 == i) {
                        lbl_1_bss_C04[i].pos.x = lbl_1_bss_1654[1].pos.x;
                        lbl_1_bss_C04[i].pos.y = lbl_1_bss_1654[1].pos.y;
                        lbl_1_bss_C04[i].pos.z = lbl_1_bss_1654[1].pos.z;
                        Hu3DModelPosSet(lbl_1_bss_2D2A[i][0], lbl_1_bss_C04[i].pos.x, lbl_1_bss_C04[i].pos.y, lbl_1_bss_C04[i].pos.z);
                    }
                } else {
                    lbl_1_bss_2348[0][i] = 0.0f;
                }
                Hu3DModelAttrSet(lbl_1_bss_2D2A[i][0], M775_CLUSTER_PAUSE);
                Hu3DMotionClusterTimeSet(lbl_1_bss_2D2A[i][0], 0, lbl_1_bss_2348[0][i]);
                Hu3DModelAttrReset(lbl_1_bss_2D2A[i][0], M775_CLUSTER_PAUSE);
            }
            if (lbl_1_bss_2778[0][i] != 0) {
                if (lbl_1_bss_C04[i].unk68 > 0 && lbl_1_bss_C04[i].unk68 < 15) {
                    lbl_1_bss_C04[i].unk68++;
                } else if (lbl_1_bss_C04[i].unk68 >= 15) {
                    lbl_1_bss_2778[0][i] = 0;
                    lbl_1_bss_C04[i].unk68 = 0;
                    lbl_1_bss_C04[i].unk4C = 0;
                    lbl_1_bss_2348[0][i] = 30.0f;
                    Hu3DModelAttrSet(lbl_1_bss_2D2A[i][0], 1);
                }
            }
        }
    } else {
        for (i = 0; i < 6; i++) {
            if (lbl_1_bss_27E8[0][i] == 1) {
                if (lbl_1_bss_2318[0][i] > 14.0 && lbl_1_bss_2318[0][i] <= 30.0) {
                    lbl_1_bss_2318[0][i] -= 1.0;
                } else {
                    lbl_1_bss_2318[0][i] = 14.0f;
                }
                Hu3DModelAttrSet(lbl_1_bss_2C52[0][i], M775_CLUSTER_PAUSE);
                Hu3DMotionClusterTimeSet(lbl_1_bss_2C52[0][i], 0, lbl_1_bss_2318[0][i]);
                Hu3DModelAttrReset(lbl_1_bss_2C52[0][i], M775_CLUSTER_PAUSE);
            } else if (lbl_1_bss_27E8[0][i] == 2) {
                if (lbl_1_bss_2318[0][i] > 0.0) {
                    lbl_1_bss_2318[0][i] -= 1.0;
                } else {
                    lbl_1_bss_2318[0][i] = 0.0f;
                }
                Hu3DModelAttrSet(lbl_1_bss_2C52[0][i], M775_CLUSTER_PAUSE);
                Hu3DMotionClusterTimeSet(lbl_1_bss_2C52[0][i], 0, lbl_1_bss_2318[0][i]);
                Hu3DModelAttrReset(lbl_1_bss_2C52[0][i], M775_CLUSTER_PAUSE);
            }
            if (lbl_1_bss_27E8[0][i] != 0) {
                if (lbl_1_bss_1B4[0][i].unk68 > 0 && lbl_1_bss_1B4[0][i].unk68 < 15) {
                    lbl_1_bss_1B4[0][i].unk68++;
                } else if (lbl_1_bss_1B4[0][i].unk68 >= 15) {
                    lbl_1_bss_27E8[0][i] = 0;
                    lbl_1_bss_1B4[0][i].unk68 = 0;
                    lbl_1_bss_1B4[0][i].unk4C = 0;
                    lbl_1_bss_2318[0][i] = 30.0f;
                    Hu3DModelAttrSet(lbl_1_bss_2C52[0][i], 1);
                }
            }
        }
    }
    /* Team 1 items (the thrown-item follow block reuses team 0's counter i). */
    if (lbl_1_bss_144[1][9] < 3) {
        for (j = 0; j < (&lbl_1_bss_144[1][1])[lbl_1_bss_144[1][9]]; j++) {
            if (lbl_1_bss_2778[1][j] == 1) {
                if (lbl_1_bss_2348[1][j] > 14.0 && lbl_1_bss_2348[1][j] <= 30.0) {
                    lbl_1_bss_2348[1][j] -= 1.0;
                } else {
                    lbl_1_bss_2348[1][j] = 14.0f;
                }
                Hu3DModelAttrSet(lbl_1_bss_2CDA[j][0], M775_CLUSTER_PAUSE);
                Hu3DMotionClusterTimeSet(lbl_1_bss_2CDA[j][0], 0, lbl_1_bss_2348[1][j]);
                Hu3DModelAttrReset(lbl_1_bss_2CDA[j][0], M775_CLUSTER_PAUSE);
            } else if (lbl_1_bss_2778[1][j] == 2) {
                if (lbl_1_bss_2348[1][j] > 0.0) {
                    lbl_1_bss_2348[1][j] -= 1.0;
                    if (lbl_1_data_4[2] == 2 && lbl_1_bss_1654[2].unk60 == i) {
                        lbl_1_bss_C04[i].pos.x = lbl_1_bss_1654[2].pos.x;
                        lbl_1_bss_C04[i].pos.y = lbl_1_bss_1654[2].pos.y;
                        lbl_1_bss_C04[i].pos.z = lbl_1_bss_1654[2].pos.z;
                        Hu3DModelPosSet(lbl_1_bss_2D2A[i][0], lbl_1_bss_C04[i].pos.x, lbl_1_bss_C04[i].pos.y, lbl_1_bss_C04[i].pos.z);
                    }
                    if (lbl_1_data_4[3] == 2 && lbl_1_bss_1654[3].unk60 == i) {
                        lbl_1_bss_C04[i].pos.x = lbl_1_bss_1654[3].pos.x;
                        lbl_1_bss_C04[i].pos.y = lbl_1_bss_1654[3].pos.y;
                        lbl_1_bss_C04[i].pos.z = lbl_1_bss_1654[3].pos.z;
                        Hu3DModelPosSet(lbl_1_bss_2D2A[i][0], lbl_1_bss_C04[i].pos.x, lbl_1_bss_C04[i].pos.y, lbl_1_bss_C04[i].pos.z);
                    }
                } else {
                    lbl_1_bss_2348[1][j] = 0.0f;
                }
                Hu3DModelAttrSet(lbl_1_bss_2CDA[j][0], M775_CLUSTER_PAUSE);
                Hu3DMotionClusterTimeSet(lbl_1_bss_2CDA[j][0], 0, lbl_1_bss_2348[1][j]);
                Hu3DModelAttrReset(lbl_1_bss_2CDA[j][0], M775_CLUSTER_PAUSE);
            }
            if (lbl_1_bss_2778[1][j] != 0) {
                if (lbl_1_bss_754[j].unk68 > 0 && lbl_1_bss_754[j].unk68 < 15) {
                    lbl_1_bss_754[j].unk68++;
                } else if (lbl_1_bss_754[j].unk68 >= 15) {
                    lbl_1_bss_2778[1][j] = 0;
                    lbl_1_bss_754[j].unk68 = 0;
                    lbl_1_bss_754[j].unk4C = 0;
                    lbl_1_bss_2348[1][j] = 30.0f;
                    Hu3DModelAttrSet(lbl_1_bss_2CDA[j][0], 1);
                }
            }
        }
    } else {
        for (j = 0; j < 6; j++) {
            if (lbl_1_bss_27E8[1][j] == 1) {
                if (lbl_1_bss_2318[1][j] > 14.0 && lbl_1_bss_2318[1][j] <= 30.0) {
                    lbl_1_bss_2318[1][j] -= 1.0;
                } else {
                    lbl_1_bss_2318[1][j] = 14.0f;
                }
                Hu3DModelAttrSet(lbl_1_bss_2C52[1][j], M775_CLUSTER_PAUSE);
                Hu3DMotionClusterTimeSet(lbl_1_bss_2C52[1][j], 0, lbl_1_bss_2318[1][j]);
                Hu3DModelAttrReset(lbl_1_bss_2C52[1][j], M775_CLUSTER_PAUSE);
            } else if (lbl_1_bss_27E8[1][j] == 2) {
                if (lbl_1_bss_2318[1][j] > 0.0) {
                    lbl_1_bss_2318[1][j] -= 1.0;
                } else {
                    lbl_1_bss_2318[1][j] = 0.0f;
                }
                Hu3DModelAttrSet(lbl_1_bss_2C52[1][j], M775_CLUSTER_PAUSE);
                Hu3DMotionClusterTimeSet(lbl_1_bss_2C52[1][j], 0, lbl_1_bss_2318[1][j]);
                Hu3DModelAttrReset(lbl_1_bss_2C52[1][j], M775_CLUSTER_PAUSE);
            }
            if (lbl_1_bss_27E8[1][j] != 0) {
                if (lbl_1_bss_1B4[1][j].unk68 > 0 && lbl_1_bss_1B4[1][j].unk68 < 15) {
                    lbl_1_bss_1B4[1][j].unk68++;
                } else if (lbl_1_bss_1B4[1][j].unk68 >= 15) {
                    lbl_1_bss_27E8[1][j] = 0;
                    lbl_1_bss_1B4[1][j].unk68 = 0;
                    lbl_1_bss_1B4[1][j].unk4C = 0;
                    lbl_1_bss_2318[1][j] = 30.0f;
                    Hu3DModelAttrSet(lbl_1_bss_2C52[1][j], 1);
                }
            }
        }
    }

    if (lbl_1_bss_4 == 1 && lbl_1_bss_8[0] < 1) {
        for (slot = 0; slot < 4; slot++) {
            if (slot < 2) {
                lbl_1_bss_2B38 = 0;
            } else {
                lbl_1_bss_2B38 = 1;
            }
            /* Movement: stick (player) or COM steering. */
            if (lbl_1_bss_2854[slot] == 0 && lbl_1_bss_8[0] == 0) {
                if (slot < 2 && lbl_1_bss_2B3C[0] != M775_OBST_COUNT(0)) {
                    if (lbl_1_data_4[slot] == 0) {
                        lbl_1_bss_2468[slot] = HuPadStkX[lbl_1_bss_2C42[lbl_1_bss_2874[slot]]] / 5.6f;
                        lbl_1_bss_2458[slot] = HuPadStkY[lbl_1_bss_2C42[lbl_1_bss_2874[slot]]] / 5.6f;
                    }
                } else {
                    lbl_1_bss_2468[0] = 0.0f;
                    lbl_1_bss_2458[0] = 0.0f;
                    lbl_1_bss_2468[1] = 0.0f;
                    lbl_1_bss_2458[1] = 0.0f;
                }
                if (slot >= 2 && lbl_1_bss_2B3C[1] != M775_OBST_COUNT(1)) {
                    if (lbl_1_data_4[slot] == 0) {
                        lbl_1_bss_2468[slot] = HuPadStkX[lbl_1_bss_2C42[lbl_1_bss_2874[slot]]] / 5.6f;
                        lbl_1_bss_2458[slot] = HuPadStkY[lbl_1_bss_2C42[lbl_1_bss_2874[slot]]] / 5.6f;
                    }
                } else {
                    lbl_1_bss_2468[2] = 0.0f;
                    lbl_1_bss_2458[2] = 0.0f;
                    lbl_1_bss_2468[3] = 0.0f;
                    lbl_1_bss_2458[3] = 0.0f;
                }
                lbl_1_bss_1654[slot].pos.x += lbl_1_bss_2468[slot];
                lbl_1_bss_1654[slot].pos.z -= lbl_1_bss_2458[slot];
                if (0.0f != lbl_1_bss_2468[slot] || 0.0f != lbl_1_bss_2458[slot]) {
                    speed = lbl_1_bss_2468[slot] * lbl_1_bss_2468[slot] + lbl_1_bss_2458[slot] * lbl_1_bss_2458[slot];
                    if (speed > 25.0f) {
                        if (lbl_1_data_3C[slot] != 1) {
                            CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][2]);
                            lbl_1_data_3C[slot] = 1;
                        }
                    } else if (speed > 0.001) {
                        if (lbl_1_data_3C[slot] != 2) {
                            CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][1]);
                            lbl_1_data_3C[slot] = 2;
                        }
                    }
                } else if (lbl_1_data_3C[slot] != 0 && lbl_1_data_4[slot] == 0 && 0.0f == lbl_1_bss_2468[slot] && 0.0f == lbl_1_bss_2458[slot]) {
                    if (slot < 2 && lbl_1_bss_2B3C[0] != M775_OBST_COUNT(0)) {
                        CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][0]);
                    } else if (slot >= 2 && lbl_1_bss_2B3C[1] != M775_OBST_COUNT(1)) {
                        CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][0]);
                    }
                    lbl_1_data_3C[slot] = 0;
                }
            } else if (lbl_1_bss_2854[slot] == 1 && lbl_1_bss_8[0] == 0 && lbl_1_data_4[slot] == 0) {
                if (slot < 2 && lbl_1_bss_144[0][9] < 3) {
                    fn_1_22B4C(slot);
                } else if (slot >= 2 && lbl_1_bss_144[1][9] < 3) {
                    fn_1_22B4C(slot);
                } else if (slot < 2 && lbl_1_bss_144[0][9] == 3) {
                    fn_1_25254(slot);
                } else if (slot >= 2 && lbl_1_bss_144[1][9] == 3) {
                    fn_1_25254(slot);
                }
            }
            /* Carried items follow; everything stays inside the section box. */
            for (n = 0; n < 2; n++) {
                if (lbl_1_bss_1294[slot][n].unk38 != 1) {
                    lbl_1_bss_1294[slot][n].pos.x += lbl_1_bss_2468[slot];
                    lbl_1_bss_1294[slot][n].pos.z -= lbl_1_bss_2458[slot];
                    if (lbl_1_bss_1654[slot].pos.x > lbl_1_bss_194[lbl_1_bss_2B38][1]) {
                        lbl_1_bss_1294[slot][n].pos.x = lbl_1_bss_194[lbl_1_bss_2B38][1];
                    }
                    if (lbl_1_bss_1654[slot].pos.x < lbl_1_bss_194[lbl_1_bss_2B38][0]) {
                        lbl_1_bss_1294[slot][n].pos.x = lbl_1_bss_194[lbl_1_bss_2B38][0];
                    }
                    if (lbl_1_bss_1654[slot].pos.z > lbl_1_bss_194[lbl_1_bss_2B38][3]) {
                        lbl_1_bss_1294[slot][n].pos.z = lbl_1_bss_194[lbl_1_bss_2B38][3];
                    }
                    if (lbl_1_bss_1654[slot].pos.z < lbl_1_bss_194[lbl_1_bss_2B38][2]) {
                        lbl_1_bss_1294[slot][n].pos.z = lbl_1_bss_194[lbl_1_bss_2B38][2];
                    }
                }
            }
            if (lbl_1_bss_1654[slot].pos.x > lbl_1_bss_194[lbl_1_bss_2B38][1]) {
                lbl_1_bss_1654[slot].pos.x = lbl_1_bss_194[lbl_1_bss_2B38][1];
            }
            if (lbl_1_bss_1654[slot].pos.x < lbl_1_bss_194[lbl_1_bss_2B38][0]) {
                lbl_1_bss_1654[slot].pos.x = lbl_1_bss_194[lbl_1_bss_2B38][0];
            }
            if (lbl_1_bss_1654[slot].pos.z > lbl_1_bss_194[lbl_1_bss_2B38][3]) {
                lbl_1_bss_1654[slot].pos.z = lbl_1_bss_194[lbl_1_bss_2B38][3];
            }
            if (lbl_1_bss_1654[slot].pos.z < lbl_1_bss_194[lbl_1_bss_2B38][2]) {
                lbl_1_bss_1654[slot].pos.z = lbl_1_bss_194[lbl_1_bss_2B38][2];
            }
            if (slot == 0 || slot == 1) {
                fn_1_E92C(lbl_1_bss_1654[slot], lbl_1_bss_1654[laneMate[slot]], slot, laneMate[slot], 0, 0);
            } else if (slot == 2 || slot == 3) {
                fn_1_E92C(lbl_1_bss_1654[slot], lbl_1_bss_1654[laneMate[slot]], slot, laneMate[slot], 0, 0);
            }
            if (slot < 2) {
                Hu3DModelObjPosGet(lbl_1_bss_2E24[slot], lbl_1_data_408[0], &hookPos[slot]);
            } else {
                Hu3DModelObjPosGet(lbl_1_bss_2E24[slot], lbl_1_data_408[1], &hookPos[slot]);
            }
            Hu3DModelPosSetV(lbl_1_bss_2C26[slot], &hookPos[slot]);
            Hu3DModelPosSet(lbl_1_bss_2E24[slot], lbl_1_bss_1654[slot].pos.x, lbl_1_bss_1654[slot].pos.y, lbl_1_bss_1654[slot].pos.z);
            for (n = 0; n < 2; n++) {
                if (lbl_1_bss_1294[slot][n].unk38 != 1) {
                    lbl_1_bss_1294[slot][n].pos.x = hookPos[slot].x;
                    lbl_1_bss_1294[slot][n].pos.y = hookPos[slot].y;
                    lbl_1_bss_1294[slot][n].pos.z = hookPos[slot].z;
                    Hu3DModelPosSet(lbl_1_bss_2C80[slot][n], lbl_1_bss_1294[slot][n].pos.x, lbl_1_bss_1294[slot][n].pos.y, lbl_1_bss_1294[slot][n].pos.z);
                }
            }
            /* Throw: A (player) or the COM timer bss_74[player].unkC. */
            if (lbl_1_bss_2854[slot] == 0 && lbl_1_bss_8[0] == 0) {
                if (slot < 2 && lbl_1_bss_2B3C[0] != M775_OBST_COUNT(0) && lbl_1_data_4[slot] == 0 && lbl_1_data_6C[0] == 0) {
                    if (HuPadBtnDown[lbl_1_bss_2C42[lbl_1_bss_2874[slot]]] == PAD_BUTTON_A) {
                        if (lbl_1_bss_1294[slot][0].unk4C == 0 && lbl_1_bss_2B20[slot] == 0) {
                            lbl_1_bss_2BA4[slot] = 0;
                            lbl_1_bss_1294[slot][lbl_1_bss_2BA4[slot]].unk38 = 1;
                            Hu3DModelAttrReset(lbl_1_bss_2C80[slot][lbl_1_bss_2BA4[slot]], 1);
                            Hu3DMotionTimeSet(lbl_1_bss_2C26[slot], 0.0f);
                            Hu3DModelAttrReset(lbl_1_bss_2C26[slot], 1);
                            Hu3DModelPosSetV(lbl_1_bss_2C1E[slot], &hookPos[slot]);
                            Hu3DMotionTimeSet(lbl_1_bss_2C1E[slot], 0.0f);
                            Hu3DModelAttrReset(lbl_1_bss_2C1E[slot], 1);
                            lbl_1_bss_1294[slot][0].unk4C = 1;
                            lbl_1_bss_2B20[slot] = 1;
                            fn_1_2B1F8(0x752, lbl_1_bss_1654[slot].pos, 1, 0);
                        } else if (lbl_1_bss_1294[slot][1].unk4C == 0 && lbl_1_bss_2B20[slot] == 0) {
                            lbl_1_bss_2BA4[slot] = 1;
                            lbl_1_bss_1294[slot][lbl_1_bss_2BA4[slot]].unk38 = 1;
                            Hu3DModelAttrReset(lbl_1_bss_2C80[slot][lbl_1_bss_2BA4[slot]], 1);
                            Hu3DMotionTimeSet(lbl_1_bss_2C26[slot], 0.0f);
                            Hu3DModelAttrReset(lbl_1_bss_2C26[slot], 1);
                            Hu3DModelPosSetV(lbl_1_bss_2C1E[slot], &hookPos[slot]);
                            Hu3DMotionTimeSet(lbl_1_bss_2C1E[slot], 0.0f);
                            Hu3DModelAttrReset(lbl_1_bss_2C1E[slot], 1);
                            lbl_1_bss_1294[slot][1].unk4C = 1;
                            lbl_1_bss_2B20[slot] = 1;
                            fn_1_2B1F8(0x752, lbl_1_bss_1654[slot].pos, 1, 0);
                        }
                    }
                    if (lbl_1_bss_2B20[slot] >= 15) {
                        lbl_1_bss_2B20[slot] = 0;
                    } else if (lbl_1_bss_2B20[slot] > 0) {
                        lbl_1_bss_2B20[slot]++;
                    }
                }
                if (slot >= 2 && lbl_1_bss_2B3C[1] != M775_OBST_COUNT(1) && lbl_1_data_4[slot] == 0 && lbl_1_data_6C[1] == 0) {
                    if (HuPadBtnDown[lbl_1_bss_2C42[lbl_1_bss_2874[slot]]] == PAD_BUTTON_A) {
                        if (lbl_1_bss_1294[slot][0].unk4C == 0 && lbl_1_bss_2B20[slot] == 0) {
                            lbl_1_bss_2BA4[slot] = 0;
                            lbl_1_bss_1294[slot][lbl_1_bss_2BA4[slot]].unk38 = 1;
                            Hu3DModelAttrReset(lbl_1_bss_2C80[slot][lbl_1_bss_2BA4[slot]], 1);
                            Hu3DMotionTimeSet(lbl_1_bss_2C26[slot], 0.0f);
                            Hu3DModelAttrReset(lbl_1_bss_2C26[slot], 1);
                            Hu3DModelPosSetV(lbl_1_bss_2C1E[slot], &hookPos[slot]);
                            Hu3DMotionTimeSet(lbl_1_bss_2C1E[slot], 0.0f);
                            Hu3DModelAttrReset(lbl_1_bss_2C1E[slot], 1);
                            lbl_1_bss_1294[slot][0].unk4C = 1;
                            lbl_1_bss_2B20[slot] = 1;
                            fn_1_2B1F8(0x752, lbl_1_bss_1654[slot].pos, 2, 1);
                        } else if (lbl_1_bss_1294[slot][1].unk4C == 0 && lbl_1_bss_2B20[slot] == 0) {
                            lbl_1_bss_2BA4[slot] = 1;
                            lbl_1_bss_1294[slot][lbl_1_bss_2BA4[slot]].unk38 = 1;
                            Hu3DModelAttrReset(lbl_1_bss_2C80[slot][lbl_1_bss_2BA4[slot]], 1);
                            Hu3DMotionTimeSet(lbl_1_bss_2C26[slot], 0.0f);
                            Hu3DModelAttrReset(lbl_1_bss_2C26[slot], 1);
                            Hu3DModelPosSetV(lbl_1_bss_2C1E[slot], &hookPos[slot]);
                            Hu3DMotionTimeSet(lbl_1_bss_2C1E[slot], 0.0f);
                            Hu3DModelAttrReset(lbl_1_bss_2C1E[slot], 1);
                            lbl_1_bss_1294[slot][1].unk4C = 1;
                            lbl_1_bss_2B20[slot] = 1;
                            fn_1_2B1F8(0x752, lbl_1_bss_1654[slot].pos, 2, 1);
                        }
                    }
                    if (lbl_1_bss_2B20[slot] >= 15) {
                        lbl_1_bss_2B20[slot] = 0;
                    } else if (lbl_1_bss_2B20[slot] > 0) {
                        lbl_1_bss_2B20[slot]++;
                    }
                }
            } else if (lbl_1_bss_2854[slot] == 1 && lbl_1_bss_8[0] == 0 && lbl_1_data_4[slot] == 0) {
                if (slot == 0) {
                    mate = 1;
                } else if (slot == 1) {
                    mate = 0;
                } else if (slot == 2) {
                    mate = 3;
                } else if (slot == 3) {
                    mate = 2;
                }
                if (lbl_1_bss_74[lbl_1_bss_2874[slot]].unkC == 0) {
                    lbl_1_data_114[slot] = lbl_1_data_124[slot] + frandmod(20);
                }
                if (lbl_1_bss_74[lbl_1_bss_2874[slot]].unkC > lbl_1_data_114[slot]) {
                    /* Hold the throw while the teammate is in line ahead. */
                    if (slot < 2 && 90.0 > fn_1_2BB78(lbl_1_bss_1654[0].pos.x - lbl_1_bss_1654[1].pos.x)
                        && lbl_1_bss_1654[slot].pos.z > lbl_1_bss_1654[mate].pos.z) {
                        lbl_1_bss_74[lbl_1_bss_2874[slot]].unkC -= 10;
                    } else if (slot >= 2 && 90.0 > fn_1_2BB78(lbl_1_bss_1654[2].pos.x - lbl_1_bss_1654[3].pos.x)
                        && lbl_1_bss_1654[slot].pos.z > lbl_1_bss_1654[mate].pos.z) {
                        lbl_1_bss_74[lbl_1_bss_2874[slot]].unkC -= 10;
                    } else {
                        fn_1_2791C(slot);
                        lbl_1_bss_74[lbl_1_bss_2874[slot]].unkC = 0;
                    }
                } else {
                    lbl_1_bss_74[lbl_1_bss_2874[slot]].unkC++;
                }
            }
            if (lbl_1_bss_1294[slot][0].unk38 != 0) {
                fn_1_11B9C(slot, 0);
            }
            if (lbl_1_bss_1294[slot][1].unk38 != 0) {
                fn_1_11B9C(slot, 1);
            }
            /* Hit stun: data_4 1 = hit by an item (120 frames), 2 = holding a
             * felled obstacle's head / the goal piece (180 frames, then drop it). */
            if (lbl_1_data_4[slot] == 1 && lbl_1_bss_2B10[slot] == 0) {
                if (lbl_1_data_1C[slot] == 0) {
                    lbl_1_bss_2468[slot] = 0.0f;
                    lbl_1_bss_2458[slot] = 0.0f;
                    CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][3]);
                }
                if (lbl_1_data_2C[slot] == 0) {
                    lbl_1_bss_23D0[slot] = Hu3DMotionMaxTimeGet(lbl_1_bss_2E24[slot]);
                    lbl_1_bss_23C0[slot] = Hu3DMotionTimeGet(lbl_1_bss_2E24[slot]);
                    if (lbl_1_bss_23D0[slot] <= 1.0 + lbl_1_bss_23C0[slot]) {
                        CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][8]);
                        lbl_1_data_2C[slot] = 1;
                    }
                }
                if (lbl_1_data_1C[slot] <= 4) {
                    omVibrate(lbl_1_bss_2874[slot], 20, 7, 3);
                }
                lbl_1_data_1C[slot]++;
                if (lbl_1_data_2C[slot] == 1) {
                    if (lbl_1_bss_2418[slot] >= 120.0) {
                        CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][0]);
                        lbl_1_data_4[slot] = 0;
                        lbl_1_data_1C[slot] = 0;
                        lbl_1_data_3C[slot] = 0;
                        lbl_1_data_2C[slot] = 0;
                        lbl_1_data_26C[slot] = 1.0f;
                        lbl_1_data_27C[slot] = 1.0f;
                        lbl_1_bss_2418[slot] = 0.0f;
                        if (slot < 2) {
                            lbl_1_bss_2B10[slot] = 1;
                        } else if (slot >= 2) {
                            lbl_1_bss_2B10[slot] = 1;
                        }
                    } else {
                        lbl_1_bss_2418[slot] += lbl_1_data_27C[slot];
                    }
                }
            } else if (lbl_1_data_4[slot] == 2 && lbl_1_bss_2B10[slot] == 0) {
                if (lbl_1_data_1C[slot] == 0) {
                    lbl_1_bss_2468[slot] = 0.0f;
                    lbl_1_bss_2458[slot] = 0.0f;
                    CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][3]);
                }
                if (lbl_1_data_2C[slot] == 0) {
                    lbl_1_bss_23D0[slot] = Hu3DMotionMaxTimeGet(lbl_1_bss_2E24[slot]);
                    lbl_1_bss_23C0[slot] = Hu3DMotionTimeGet(lbl_1_bss_2E24[slot]);
                    if (lbl_1_bss_23D0[slot] <= 1.0 + lbl_1_bss_23C0[slot]) {
                        CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][8]);
                        lbl_1_data_2C[slot] = 1;
                    }
                }
                if (lbl_1_data_1C[slot] <= 4) {
                    omVibrate(lbl_1_bss_2874[slot], 20, 7, 3);
                }
                lbl_1_data_1C[slot]++;
                if (lbl_1_data_2C[slot] == 1) {
                    if (lbl_1_bss_2418[slot] >= 180.0) {
                        CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][0]);
                        lbl_1_data_4[slot] = 0;
                        lbl_1_data_1C[slot] = 0;
                        lbl_1_data_3C[slot] = 0;
                        lbl_1_data_2C[slot] = 0;
                        lbl_1_data_26C[slot] = 1.0f;
                        lbl_1_data_27C[slot] = 1.0f;
                        lbl_1_bss_2418[slot] = 0.0f;
                        if (slot < 2) {
                            lbl_1_bss_2B10[slot] = 1;
                            if (lbl_1_bss_144[0][9] != 3) {
                                Hu3DModelAttrSet(lbl_1_bss_2D2A[lbl_1_bss_1654[slot].unk60][0], 1);
                                Hu3DModelObjPosGet(lbl_1_bss_2D96[lbl_1_bss_1654[slot].unk60], lbl_1_data_424[0], &headPos[0][lbl_1_bss_1654[slot].unk60]);
                                Hu3DModelPosSetV(lbl_1_bss_2D2A[lbl_1_bss_1654[slot].unk60][0], &headPos[0][lbl_1_bss_1654[slot].unk60]);
                                lbl_1_bss_1CE4[lbl_1_bss_1654[slot].unk60].unk3C = 1;
                                lbl_1_bss_C04[lbl_1_bss_1654[slot].unk60].unk38 = 0;
                                lbl_1_bss_C04[lbl_1_bss_1654[slot].unk60].unk4C = 0;
                                lbl_1_bss_2348[0][lbl_1_bss_1654[slot].unk60] = 30.0f;
                                lbl_1_bss_2778[0][lbl_1_bss_1654[slot].unk60] = 0;
                                lbl_1_bss_C04[lbl_1_bss_1654[slot].unk60].unk68 = 0;
                                lbl_1_bss_29F8[lbl_1_bss_1654[slot].unk60][2] = 0;
                            } else {
                                Hu3DModelObjPosGet(lbl_1_bss_2C7C[0], lbl_1_data_438[0], &goalPos[0]);
                                Hu3DModelAttrSet(lbl_1_bss_2C52[0][lbl_1_bss_1654[slot].unk60], 1);
                                lbl_1_bss_1B4[0][lbl_1_bss_1654[slot].unk60].pos.x = goalPos[0].x;
                                lbl_1_bss_1B4[0][lbl_1_bss_1654[slot].unk60].pos.y = 0.0f;
                                lbl_1_bss_1B4[0][lbl_1_bss_1654[slot].unk60].pos.z = goalPos[0].z;
                                Hu3DModelPosSetV(lbl_1_bss_2C52[0][lbl_1_bss_1654[slot].unk60], &lbl_1_bss_1B4[0][lbl_1_bss_1654[slot].unk60].pos);
                                lbl_1_bss_1B4[0][lbl_1_bss_1654[slot].unk60].unk38 = 0;
                                lbl_1_bss_1B4[0][lbl_1_bss_1654[slot].unk60].unk4C = 0;
                                lbl_1_bss_2318[0][lbl_1_bss_1654[slot].unk60] = 30.0f;
                                lbl_1_bss_27E8[0][lbl_1_bss_1654[slot].unk60] = 0;
                                lbl_1_bss_1B4[0][lbl_1_bss_1654[slot].unk60].unk68 = 0;
                            }
                        } else if (slot >= 2) {
                            lbl_1_bss_2B10[slot] = 1;
                            if (lbl_1_bss_144[1][9] != 3) {
                                Hu3DModelAttrSet(lbl_1_bss_2CDA[lbl_1_bss_1654[slot].unk60][0], 1);
                                Hu3DModelObjPosGet(lbl_1_bss_2D82[lbl_1_bss_1654[slot].unk60], lbl_1_data_424[0], &headPos[1][lbl_1_bss_1654[slot].unk60]);
                                Hu3DModelPosSetV(lbl_1_bss_2CDA[lbl_1_bss_1654[slot].unk60][0], &headPos[1][lbl_1_bss_1654[slot].unk60]);
                                lbl_1_bss_1834[lbl_1_bss_1654[slot].unk60].unk3C = 1;
                                lbl_1_bss_754[lbl_1_bss_1654[slot].unk60].unk38 = 0;
                                lbl_1_bss_754[lbl_1_bss_1654[slot].unk60].unk4C = 0;
                                lbl_1_bss_2348[1][lbl_1_bss_1654[slot].unk60] = 30.0f;
                                lbl_1_bss_2778[1][lbl_1_bss_1654[slot].unk60] = 0;
                                lbl_1_bss_754[lbl_1_bss_1654[slot].unk60].unk68 = 0;
                                lbl_1_bss_28CC[lbl_1_bss_1654[slot].unk60][2] = 0;
                            } else {
                                Hu3DModelObjPosGet(lbl_1_bss_2C7C[1], lbl_1_data_438[0], &goalPos[1]);
                                Hu3DModelAttrSet(lbl_1_bss_2C52[1][lbl_1_bss_1654[slot].unk60], 1);
                                lbl_1_bss_1B4[1][lbl_1_bss_1654[slot].unk60].pos.x = goalPos[1].x;
                                lbl_1_bss_1B4[1][lbl_1_bss_1654[slot].unk60].pos.y = 0.0f;
                                lbl_1_bss_1B4[1][lbl_1_bss_1654[slot].unk60].pos.z = goalPos[1].z;
                                Hu3DModelPosSetV(lbl_1_bss_2C52[1][lbl_1_bss_1654[slot].unk60], &lbl_1_bss_1B4[1][lbl_1_bss_1654[slot].unk60].pos);
                                lbl_1_bss_1B4[1][lbl_1_bss_1654[slot].unk60].unk38 = 0;
                                lbl_1_bss_1B4[1][lbl_1_bss_1654[slot].unk60].unk4C = 0;
                                lbl_1_bss_2318[1][lbl_1_bss_1654[slot].unk60] = 30.0f;
                                lbl_1_bss_27E8[1][lbl_1_bss_1654[slot].unk60] = 0;
                                lbl_1_bss_1B4[1][lbl_1_bss_1654[slot].unk60].unk68 = 0;
                            }
                        }
                    } else {
                        lbl_1_bss_2418[slot] += lbl_1_data_27C[slot];
                    }
                }
            }
            /* Invincibility blink after a stun. */
            if (lbl_1_bss_2B10[slot] > 0) {
                if (lbl_1_bss_2B10[slot] > 60) {
                    lbl_1_data_4[slot] = 0;
                    lbl_1_bss_2B10[slot] = 0;
                    Hu3DModelAttrReset(lbl_1_bss_2E24[slot], 1);
                } else {
                    lbl_1_bss_2B10[slot]++;
                    if (Hu3DModelAttrGet(lbl_1_bss_2E24[slot]) & 1) {
                        Hu3DModelAttrReset(lbl_1_bss_2E24[slot], 1);
                    } else {
                        Hu3DModelAttrSet(lbl_1_bss_2E24[slot], 1);
                    }
                }
            }
        }

        /* Team 0 obstacles. */
        for (obst = 0; obst < lbl_1_data_5C[0]; obst++) {
            if (lbl_1_data_14[0] == 0 && lbl_1_bss_1CE4[obst].pos.y <= 2.0 && lbl_1_bss_1CE4[obst].pos.y >= -2.0) {
                lbl_1_bss_1CE4[obst] = fn_1_1633C(lbl_1_bss_1CE4[obst], obst, 0);
                if (lbl_1_bss_C04[obst].unk4C == 1) {
                    if (lbl_1_bss_1CE4[obst].unk4C == 1 && lbl_1_bss_29F8[obst][2] != 1) {
                        lbl_1_bss_29F8[obst][2] = 1;
                        lbl_1_bss_2994[0][obst] = 2;
                    }
                    fn_1_282E0(0, obst);
                }
                Hu3DModelPosSet(lbl_1_bss_2D96[obst], lbl_1_bss_1CE4[obst].pos.x, lbl_1_bss_1CE4[obst].pos.y, lbl_1_bss_1CE4[obst].pos.z);
                Hu3DModelPosSet(lbl_1_bss_2BCC[obst], lbl_1_bss_1CE4[obst].pos.x, lbl_1_bss_1CE4[obst].pos.y, lbl_1_bss_1CE4[obst].pos.z);
            }
            if (lbl_1_bss_1CE4[obst].unk48 == 1 && lbl_1_bss_1CE4[obst].pos.y >= -10.0) {
                Hu3DMotionShiftSet(lbl_1_bss_2D96[obst], lbl_1_bss_2C2E[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                lbl_1_bss_1CE4[obst].unk44 = 0;
                lbl_1_bss_29F8[obst][1] = 0;
                lbl_1_bss_1CE4[obst].unk48 = 0;
                lbl_1_bss_1CE4[obst].unk54 = 0;
                lbl_1_bss_1CE4[obst].unk3C = 1;
                lbl_1_bss_1CE4[obst].unk38 = 1;
            }
            for (other = 0; other < M775_OBST_COUNT(0); other++) {
                if (obst != other && lbl_1_bss_1CE4[other].pos.y >= 0.0f && lbl_1_bss_1CE4[other].pos.y <= 50.0
                    && 50.0 >= fn_1_2BB78(lbl_1_bss_1CE4[obst].pos.y - lbl_1_bss_1CE4[other].pos.y)) {
                    fn_1_E92C(lbl_1_bss_1CE4[obst], lbl_1_bss_1CE4[other], obst, other, 1, 1);
                }
            }
            if (lbl_1_bss_2B54[0][obst] == 1) {
                fn_1_19E94(lbl_1_bss_C04[obst], obst, 0);
            }
        }
        /* Team 1 obstacles. */
        for (obst = 0; obst < lbl_1_data_5C[1]; obst++) {
            if (lbl_1_data_14[1] == 0 && lbl_1_bss_1834[obst].pos.y <= 2.0 && lbl_1_bss_1834[obst].pos.y >= -2.0) {
                lbl_1_bss_1834[obst] = fn_1_1633C(lbl_1_bss_1834[obst], obst, 1);
                if (lbl_1_bss_754[obst].unk4C == 1) {
                    if (lbl_1_bss_1834[obst].unk4C == 1 && lbl_1_bss_28CC[obst][2] != 1) {
                        lbl_1_bss_28CC[obst][2] = 1;
                        lbl_1_bss_2994[1][obst] = 2;
                    }
                    fn_1_282E0(1, obst);
                }
                Hu3DModelPosSet(lbl_1_bss_2D82[obst], lbl_1_bss_1834[obst].pos.x, lbl_1_bss_1834[obst].pos.y, lbl_1_bss_1834[obst].pos.z);
                Hu3DModelPosSet(lbl_1_bss_2BB8[obst], lbl_1_bss_1834[obst].pos.x, lbl_1_bss_1834[obst].pos.y, lbl_1_bss_1834[obst].pos.z);
            }
            if (lbl_1_bss_1834[obst].unk48 == 1 && lbl_1_bss_1834[obst].pos.y >= -10.0) {
                Hu3DMotionShiftSet(lbl_1_bss_2D82[obst], lbl_1_bss_2C2E[5], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                lbl_1_bss_1834[obst].unk44 = 0;
                lbl_1_bss_28CC[obst][1] = 0;
                lbl_1_bss_1834[obst].unk48 = 0;
                lbl_1_bss_1834[obst].unk54 = 0;
                lbl_1_bss_1834[obst].unk3C = 1;
                lbl_1_bss_1834[obst].unk38 = 1;
            }
            for (other = 0; other < M775_OBST_COUNT(1); other++) {
                if (obst != other && lbl_1_bss_1834[other].pos.y >= 0.0f && lbl_1_bss_1834[other].pos.y <= 50.0
                    && 50.0 >= fn_1_2BB78(lbl_1_bss_1834[obst].pos.y - lbl_1_bss_1834[other].pos.y)) {
                    fn_1_E92C(lbl_1_bss_1834[obst], lbl_1_bss_1834[other], obst, other, 1, 2);
                }
            }
            if (lbl_1_bss_2B54[1][obst] == 1) {
                fn_1_19E94(lbl_1_bss_754[obst], obst, 1);
            }
        }

        /* Goal section: the chaser and its two piece groups (3 pieces each). */
        if (lbl_1_bss_144[0][9] == 3 && lbl_1_data_7C[0] < 45) {
            lbl_1_bss_2194[0] = fn_1_1F794(lbl_1_bss_2194[0], 0);
            chaser = 0;
            if (lbl_1_bss_1B4[0][0].unk4C >= 1 || lbl_1_bss_1B4[0][1].unk4C >= 1 || lbl_1_bss_1B4[0][2].unk4C >= 1) {
                if (lbl_1_bss_2B44[0][chaser] == 1 && lbl_1_bss_28A4[chaser][2] != 1) {
                    lbl_1_bss_1B4[0][0].unk4C == 1;
                    lbl_1_bss_28A4[chaser][2] = 1;
                    lbl_1_bss_2848[0] = 2;
                }
                if (lbl_1_bss_28A4[chaser][2] == 1) {
                    fn_1_28844(0, chaser);
                }
            }
            if (lbl_1_bss_1B4[0][3].unk4C >= 1 || lbl_1_bss_1B4[0][4].unk4C >= 1 || lbl_1_bss_1B4[0][5].unk4C >= 1) {
                if (lbl_1_bss_2B44[0][1] == 1 && lbl_1_bss_28A4[1][2] != 1) {
                    lbl_1_bss_1B4[0][0].unk4C == 1;
                    lbl_1_bss_28A4[1][2] = 1;
                    lbl_1_bss_2848[0] = 2;
                }
                if (lbl_1_bss_28A4[1][2] == 1) {
                    fn_1_28844(0, 1);
                }
            }
            if (lbl_1_bss_2194[0].unk6C != 1) {
                Hu3DModelPosSet(lbl_1_bss_2C7C[0], lbl_1_bss_2194[0].pos.x, lbl_1_bss_2194[0].pos.y, lbl_1_bss_2194[0].pos.z);
                Hu3DModelPosSet(lbl_1_bss_2C94[0], lbl_1_bss_2194[0].pos.x, lbl_1_bss_2194[0].pos.y, lbl_1_bss_2194[0].pos.z);
            }
        }
        if (lbl_1_bss_144[1][9] == 3 && lbl_1_data_7C[1] < 45) {
            lbl_1_bss_2194[1] = fn_1_1F794(lbl_1_bss_2194[1], 1);
            chaser = 0;
            if (lbl_1_bss_1B4[1][0].unk4C >= 1 || lbl_1_bss_1B4[1][1].unk4C >= 1 || lbl_1_bss_1B4[1][2].unk4C >= 1) {
                if (lbl_1_bss_2B44[1][chaser] == 1 && lbl_1_bss_2818[chaser][2] != 1) {
                    lbl_1_bss_1B4[0][0].unk4C == 1;
                    lbl_1_bss_2818[chaser][2] = 1;
                    lbl_1_bss_2848[1] = 2;
                }
                if (lbl_1_bss_2818[chaser][2] == 1) {
                    fn_1_28844(1, chaser);
                }
            }
            if (lbl_1_bss_1B4[1][3].unk4C >= 1 || lbl_1_bss_1B4[1][4].unk4C >= 1 || lbl_1_bss_1B4[1][5].unk4C >= 1) {
                if (lbl_1_bss_2B44[1][1] == 1 && lbl_1_bss_2818[1][2] != 1) {
                    lbl_1_bss_1B4[0][0].unk4C == 1;
                    lbl_1_bss_2818[1][2] = 1;
                    lbl_1_bss_2848[1] = 2;
                }
                if (lbl_1_bss_2818[1][2] == 1) {
                    fn_1_28844(1, 1);
                }
            }
            if (lbl_1_bss_2194[1].unk6C != 1) {
                Hu3DModelPosSet(lbl_1_bss_2C7C[1], lbl_1_bss_2194[1].pos.x, lbl_1_bss_2194[1].pos.y, lbl_1_bss_2194[1].pos.z);
                Hu3DModelPosSet(lbl_1_bss_2C94[1], lbl_1_bss_2194[1].pos.x, lbl_1_bss_2194[1].pos.y, lbl_1_bss_2194[1].pos.z);
            }
        }

        /* Characters vs obstacles (mode 2) and vs the chaser (mode 3). */
        for (slot = 0; slot < 4; slot++) {
            if (slot < 2) {
                for (k = 0; k < lbl_1_data_5C[0]; k++) {
                    if (lbl_1_data_FC[0] == 0) {
                        fn_1_E92C(lbl_1_bss_1654[slot], lbl_1_bss_1CE4[k], slot, k, 2, 0);
                    }
                }
                if (lbl_1_bss_144[0][9] == 3) {
                    fn_1_E92C(lbl_1_bss_1654[slot], lbl_1_bss_2194[0], slot, 0, 3, 0);
                }
            } else {
                for (k = 0; k < lbl_1_data_5C[1]; k++) {
                    if (lbl_1_data_FC[1] == 0) {
                        fn_1_E92C(lbl_1_bss_1654[slot], lbl_1_bss_1834[k], slot, k, 2, 0);
                    }
                }
                if (lbl_1_bss_144[1][9] == 3) {
                    fn_1_E92C(lbl_1_bss_1654[slot], lbl_1_bss_2194[1], slot, 1, 3, 0);
                }
            }
        }

        /* Felled obstacles: once the fall motion ended, park them away and
         * recount data_64[team] (obstacles still standing above y 10). */
        for (fell = 0; fell < M775_OBST_COUNT(0); fell++) {
            if (lbl_1_bss_1CE4[fell].unk54 == 1) {
                if (Hu3DMotionShiftMaxTimeGet(lbl_1_bss_2D96[fell]) <= Hu3DMotionShiftTimeGet(lbl_1_bss_2D96[fell]) && lbl_1_bss_1CE4[fell].pos.y > -10.0) {
                    Hu3DModelAttrSet(lbl_1_bss_2D96[fell], 1);
                    lbl_1_bss_1CE4[fell].pos.x = 1000.0f;
                    lbl_1_bss_1CE4[fell].pos.y = -500.0f;
                    lbl_1_bss_1CE4[fell].pos.z = 1000.0f;
                    Hu3DModelPosSet(lbl_1_bss_2D96[fell], lbl_1_bss_1CE4[fell].pos.x, lbl_1_bss_1CE4[fell].pos.y, lbl_1_bss_1CE4[fell].pos.z);
                    Hu3DModelPosSet(lbl_1_bss_2BCC[fell], lbl_1_bss_1CE4[fell].pos.x, lbl_1_bss_1CE4[fell].pos.y, lbl_1_bss_1CE4[fell].pos.z);
                    lbl_1_data_74[0] = -1;
                    for (cnt0 = 0; cnt0 < M775_OBST_COUNT(0); cnt0++) {
                        if (lbl_1_bss_1CE4[cnt0].pos.y > 10.0) {
                            lbl_1_data_64[0]++;
                        }
                    }
                }
            }
        }
        for (fell = 0; fell < M775_OBST_COUNT(1); fell++) {
            if (lbl_1_bss_1834[fell].unk54 == 1) {
                if (Hu3DMotionShiftMaxTimeGet(lbl_1_bss_2D82[fell]) <= Hu3DMotionShiftTimeGet(lbl_1_bss_2D82[fell]) && lbl_1_bss_1834[fell].pos.y > -10.0) {
                    Hu3DModelAttrSet(lbl_1_bss_2D82[fell], 1);
                    lbl_1_bss_1834[fell].pos.x = 1000.0f;
                    lbl_1_bss_1834[fell].pos.y = -500.0f;
                    lbl_1_bss_1834[fell].pos.z = 1000.0f;
                    Hu3DModelPosSet(lbl_1_bss_2D82[fell], lbl_1_bss_1834[fell].pos.x, lbl_1_bss_1834[fell].pos.y, lbl_1_bss_1834[fell].pos.z);
                    Hu3DModelPosSet(lbl_1_bss_2BB8[fell], lbl_1_bss_1834[fell].pos.x, lbl_1_bss_1834[fell].pos.y, lbl_1_bss_1834[fell].pos.z);
                    lbl_1_data_74[1] = -1;
                    for (cnt1 = 0; cnt1 < M775_OBST_COUNT(1); cnt1++) {
                        if (lbl_1_bss_1834[cnt1].pos.y > 10.0) {
                            lbl_1_data_64[1]++;
                        }
                    }
                }
            }
        }

        /* Section cleared: stop, run the transition, fade the items out. */
        if (lbl_1_bss_2B3C[0] >= M775_OBST_COUNT(0)) {
            if (lbl_1_data_6C[0] == 0) {
                lbl_1_data_FC[0] = 1;
                CharMotionSet(lbl_1_bss_2C4A[0], lbl_1_bss_2DB4[0][0]);
                CharMotionSet(lbl_1_bss_2C4A[1], lbl_1_bss_2DB4[1][0]);
            }
            if (lbl_1_bss_144[0][9] < 3) {
                fn_1_1A4DC(0);
            }
            for (fade0 = 0; fade0 < M775_OBST_COUNT(0); fade0++) {
                if (lbl_1_data_FC[0] == 1 && lbl_1_data_1AC[fade0] > 0.0 && lbl_1_bss_2348[0][fade0] < 30.0f) {
                    Hu3DModelTPLvlSet(lbl_1_bss_2D2A[fade0][0], lbl_1_data_1AC[fade0]);
                    lbl_1_data_1AC[fade0] -= 1.0 / 30.0;
                }
            }
        }
        if (lbl_1_bss_2B3C[1] >= M775_OBST_COUNT(1)) {
            if (lbl_1_data_6C[1] == 0) {
                lbl_1_data_FC[1] = 1;
                CharMotionSet(lbl_1_bss_2C4A[2], lbl_1_bss_2DB4[2][0]);
                CharMotionSet(lbl_1_bss_2C4A[3], lbl_1_bss_2DB4[3][0]);
            }
            if (lbl_1_bss_144[1][9] < 3) {
                fn_1_1A4DC(1);
            }
            for (fade1 = 0; fade1 < M775_OBST_COUNT(1); fade1++) {
                if (lbl_1_data_FC[1] == 1 && lbl_1_data_1D4[fade1] > 0.0 && lbl_1_bss_2348[1][fade1] < 30.0f) {
                    Hu3DModelTPLvlSet(lbl_1_bss_2CDA[fade1][0], lbl_1_data_1D4[fade1]);
                    lbl_1_data_1D4[fade1] -= 1.0 / 30.0;
                }
            }
        }

        /* Goal object hit 45 times: that team wins (main sees bss_8[0] == 1). */
        if (lbl_1_data_7C[0] >= 45) {
            Hu3DModelAttrReset(lbl_1_bss_2C90[0], 1);
            Hu3DMotionTimeSet(lbl_1_bss_2C90[0], 1.0f);
            if (lbl_1_bss_8[0] == 0) {
                Hu3DMotionShiftSet(lbl_1_bss_2C7C[0], lbl_1_bss_2BFA[0][4], 0.0f, 8.0f, 0);
                Hu3DModelAttrSet(lbl_1_bss_2C94[0], 1);
            }
            if (19.0 == Hu3DMotionTimeGet(lbl_1_bss_2C7C[0])) {
                Hu3DMotionTimeSet(lbl_1_bss_2C7C[0], 19.0f);
                Hu3DModelAttrSet(lbl_1_bss_2C7C[0], HU3D_MOTATTR_PAUSE);
            }
            lbl_1_data_26C[0] = 1.0f;
            lbl_1_data_26C[1] = 1.0f;
            lbl_1_bss_27C8[0][lbl_1_bss_144[0][9]] = 1;
            lbl_1_bss_8[0] = 1;
            lbl_1_data_84 = M775_WIN_TEAM0;
            if (lbl_1_bss_2724 == 0) {
                HuAudFXPlay(0x75D);
                lbl_1_bss_2724 = 1;
            }
        }
        if (lbl_1_data_7C[1] >= 45) {
            Hu3DModelAttrReset(lbl_1_bss_2C90[1], 1);
            Hu3DMotionTimeSet(lbl_1_bss_2C90[1], 1.0f);
            if (lbl_1_bss_8[0] == 0) {
                Hu3DMotionShiftSet(lbl_1_bss_2C7C[1], lbl_1_bss_2BFA[1][4], 0.0f, 8.0f, 0);
                Hu3DModelAttrSet(lbl_1_bss_2C94[1], 1);
            }
            if (19.0 == Hu3DMotionTimeGet(lbl_1_bss_2C7C[1])) {
                Hu3DMotionTimeSet(lbl_1_bss_2C7C[1], 19.0f);
                Hu3DModelAttrSet(lbl_1_bss_2C7C[1], HU3D_MOTATTR_PAUSE);
            }
            lbl_1_data_26C[2] = 1.0f;
            lbl_1_data_26C[3] = 1.0f;
            lbl_1_bss_27C8[1][lbl_1_bss_144[1][9]] = 1;
            lbl_1_bss_8[0] = 1;
            lbl_1_data_84 = M775_WIN_TEAM1;
            if (lbl_1_bss_2724 == 0) {
                HuAudFXPlay(0x75D);
                lbl_1_bss_2724 = 1;
            }
        }

        /* Obstacles still standing after a fell: reset them (fn_1_1ECC8). */
        for (team = 0; team < 2; team++) {
            if (lbl_1_data_64[team] > 0 && lbl_1_bss_144[team][9] != 3) {
                for (idx = 3; idx <= lbl_1_bss_2B3C[team] + 2; idx++) {
                    if (team == 0 && lbl_1_bss_1CE4[idx].pos.y > 0.0) {
                        fn_1_1ECC8(team, idx);
                    }
                    if (team == 1 && lbl_1_bss_1834[idx].pos.y > 0.0) {
                        fn_1_1ECC8(team, idx);
                    }
                }
            }
            if (lbl_1_data_64[team] > 0 && lbl_1_data_88[team] > 0 && lbl_1_bss_144[team][9] == 3) {
                for (idx = 0; idx < lbl_1_data_88[team]; idx++) {
                    if (team == 0 && lbl_1_bss_1CE4[idx].pos.y > 0.0) {
                        fn_1_1ECC8(0, idx);
                    }
                    if (team == 1 && lbl_1_bss_1834[idx].pos.y > 0.0) {
                        fn_1_1ECC8(1, idx);
                    }
                }
            }
        }
    }

    /* Winner shown (bss_8[0] == 3): the flower bss_2BF8 rides the
     * "mg775hana-gomi-hana" null of bss_2BF2[2] and spins on its motion. */
    if (lbl_1_bss_8[0] == 3) {
        Hu3DMotionSpeedSet(lbl_1_bss_2BF8, 1.8f);
        Hu3DModelAttrReset(lbl_1_bss_2BF2[2], HU3D_MOTATTR_PAUSE);
        Hu3DMotionCalc(lbl_1_bss_2BF2[2]);
        Hu3DModelObjPosGet(lbl_1_bss_2BF2[2], "mg775hana-gomi-hana", &flowerPos);
        Hu3DModelPosSetV(lbl_1_bss_2BF8, &flowerPos);
        Hu3DModelAttrSet(lbl_1_bss_2BF2[2], HU3D_MOTATTR_LOOP);
        motTime = Hu3DMotionTimeGet(lbl_1_bss_2BF2[2]);
        if (motTime < 20.0f && lbl_1_bss_14[0] == 0) {
            lbl_1_bss_34 -= 2.25;
            Hu3DModelRotSet(lbl_1_bss_2BF8, 0.0f, lbl_1_bss_34, 0.0f);
        } else if (20.0f == motTime) {
            lbl_1_bss_34 = 315.0f;
            Hu3DModelRotSet(lbl_1_bss_2BF8, 0.0f, lbl_1_bss_34, 0.0f);
            lbl_1_bss_14[0] = 1;
        }
        if (motTime >= 22.0f && motTime < 62.0f) {
            lbl_1_bss_34 += 2.25;
            Hu3DModelRotSet(lbl_1_bss_2BF8, 0.0f, lbl_1_bss_34, 0.0f);
        } else if (62.0f == motTime) {
            lbl_1_bss_34 = 405.0f;
            Hu3DModelRotSet(lbl_1_bss_2BF8, 0.0f, lbl_1_bss_34, 0.0f);
        }
        if (motTime >= 113.0f && motTime < 154.0f) {
            lbl_1_bss_34 -= 90.0 / 41.0;
            Hu3DModelRotSet(lbl_1_bss_2BF8, 0.0f, lbl_1_bss_34, 0.0f);
        } else if (155.0f == motTime) {
            lbl_1_bss_34 = 315.0f;
            Hu3DModelRotSet(lbl_1_bss_2BF8, 0.0f, lbl_1_bss_34, 0.0f);
        }
        lbl_1_bss_1C++;
    }
}

/* Unreferenced debug camera control for cameras 0 and 1 (pad 0): d-pad moves
 * the center, buttons 0x2000 / 0x4000 zoom, the C stick rotates; prints
 * camera 1's position, up and target. */
void fn_1_E590(void)
{
    Vec pos;
    Vec up;
    Vec target;
    s32 i;

    for (i = 0; i < 2; i++) {
        CenterM[i].x += 25.0 * (((HuPadBtn[0] & PAD_BUTTON_RIGHT) != 0) - ((HuPadBtn[0] & PAD_BUTTON_LEFT) != 0));
        CenterM[i].z -= 25.0 * (((HuPadBtn[0] & PAD_BUTTON_UP) != 0) - ((HuPadBtn[0] & PAD_BUTTON_DOWN) != 0));
        CZoomM[i] += (HuPadBtn[0] & 0x2000) / 500.0;
        CZoomM[i] -= (HuPadBtn[0] & 0x4000) / 500.0;
        CRotM[i].y += HuPadSubStkX[0] / 32.0;
        CRotM[i].x += HuPadSubStkY[0] / -32.0;
    }
    fontcolor = 15;
    Hu3DCameraPosGet(1, &pos, &up, &target);
    print8(64, 392, 2.0f, "%f,%f,%f", pos.x, pos.y, pos.z);
    print8(64, 408, 2.0f, "%f,%f,%f", up.x, up.y, up.z);
    print8(64, 424, 2.0f, "%f,%f,%f", target.x, target.y, target.z);
}

/* Push-apart of slot character a (a copy of lbl_1_bss_1654[slot]) and object b (index otherSlot
 * in the table the mode names; called 8x from fn_1_7D48). When closer than the mode's xz radius
 * (160; 220 mode 1; 180 mode 2 for team 1; 225 mode 3) and within 110 in y, they are pushed apart
 * along their xz direction (a random one when exactly on top of each other); push = radius -
 * distance. mode 0 (b = character otherSlot): both move push / 2. If otherSlot is frozen
 * (lbl_1_data_4) only slot moves, undoing its own step (lbl_1_bss_2468 / 2458) and refreshing its
 * carried models (lbl_1_bss_1294); else both characters take the new x / z and otherSlot's
 * carried models and lbl_1_bss_2C26 model follow it. mode 2 (b = lbl_1_bss_1CE4 / lbl_1_bss_1834
 * entry of slot's team): only a moves, per axis by push * |dir| / 2 when below b, else by push *
 * dir; b's x / z are written back to the team table; any of the team's items (lbl_1_bss_C04 /
 * lbl_1_bss_754, timer lbl_1_bss_2348 == 0) within 80 of slot is put back on the carrier (data_4
 * = 0, data_1C = 5); then fn_1_10EA4 against the teammate, and slot freezes (data_4 = 1) unless
 * lbl_1_bss_2B10[slot]. mode 1 (b = team table entry): both move push / 2; flag 1 / 2 (team 0 /
 * 1) writes both into lbl_1_bss_1CE4 / lbl_1_bss_1834, clamps entry otherSlot into the course
 * (|x| <= 250, section z range data_2A4..data_2BC of lbl_1_bss_144[team][9]; unk38 = 1 when
 * clamped) and may restart its motion lbl_1_bss_2C2E[1 / 6] at 1.5x. mode 3 (b =
 * lbl_1_bss_2194[team], the team's big object): first fn_1_15FAC pushes slot off the big object;
 * then like mode 2 with the full push, against the six pieces lbl_1_bss_1B4[team] (timer
 * lbl_1_bss_2318); the big object only moves while lbl_1_bss_2194[team].unk6C != 1 and pieces 0
 * and 4 are not in state 2. */
void fn_1_E92C(M775OBJ a, M775OBJ b, s32 slot, s32 otherSlot, s32 mode, s32 flag)
{
    s32 team; /* set, never read */
    s32 i;
    s32 j;
    s32 mate;
    f32 range;
    f32 dist;
    f32 angle;
    f32 unusedR1; /* set to 200 / 220 in mode 3, never read */
    f32 unusedR2;
    Vec objPos[4];
    Vec itemPos1;
    Vec itemPos0;
    Vec mdlPos;
    Vec dir;

    if (slot < 2) {
        team = 0;
    } else {
        team = 1;
    }
    range = 160.0f;
    if (mode == 1) {
        range = 220.0f;
    } else if (slot > 1 && mode == 2) {
        range = 180.0f;
    } else if (mode == 3) {
        range = 225.0f;
        unusedR1 = 200.0f;
        unusedR2 = 220.0f;
        if (slot < 2 && lbl_1_data_4[slot] == 0) {
            fn_1_15FAC(lbl_1_bss_1654[slot], lbl_1_bss_2194[0], slot);
        } else if (slot >= 2 && lbl_1_data_4[slot] == 0) {
            fn_1_15FAC(lbl_1_bss_1654[slot], lbl_1_bss_2194[1], slot);
        }
    }
    dist = sqrtf((a.pos.x - b.pos.x) * (a.pos.x - b.pos.x) + (a.pos.z - b.pos.z) * (a.pos.z - b.pos.z));
    if (110.0 > fabs(a.pos.y - b.pos.y) && range > dist) {
        dir.x = a.pos.x - b.pos.x;
        dir.y = 0.0f;
        dir.z = a.pos.z - b.pos.z;
        if (0.0 == dist) {
            angle = 360.0f * frandf();
            dir.x = cos(M_PI * angle / 180.0);
            dir.z = sin(M_PI * angle / 180.0);
        } else {
            dir.x /= dist;
            dir.z /= dist;
        }
        dist = range - dist;
        if (mode == 0) {
            a.pos.x = a.pos.x + dir.x * dist / 2.0f;
            a.pos.z = a.pos.z + dir.z * dist / 2.0f;
            b.pos.x = b.pos.x - dir.x * dist / 2.0f;
            b.pos.z = b.pos.z - dir.z * dist / 2.0f;
            if (lbl_1_data_4[otherSlot] != 0) {
                lbl_1_bss_1654[slot].pos.x -= lbl_1_bss_2468[slot];
                lbl_1_bss_1654[slot].pos.z += lbl_1_bss_2458[slot];
                Hu3DModelPosSetV(lbl_1_bss_2E24[slot], &lbl_1_bss_1654[slot].pos);
                if (lbl_1_bss_1294[slot][0].unk38 == 0) {
                    if (slot < 2) {
                        Hu3DModelObjPosGet(lbl_1_bss_2E24[slot], lbl_1_data_408[0], &objPos[slot]);
                        lbl_1_bss_1294[slot][0].pos.x = objPos[slot].x;
                        lbl_1_bss_1294[slot][0].pos.y = objPos[slot].y;
                        lbl_1_bss_1294[slot][0].pos.z = objPos[slot].z;
                    } else if (slot >= 2) {
                        Hu3DModelObjPosGet(lbl_1_bss_2E24[slot], lbl_1_data_408[1], &objPos[slot]);
                        lbl_1_bss_1294[slot][0].pos.x = objPos[slot].x;
                        lbl_1_bss_1294[slot][0].pos.y = objPos[slot].y;
                        lbl_1_bss_1294[slot][0].pos.z = objPos[slot].z;
                    }
                }
                if (lbl_1_bss_1294[slot][1].unk38 == 0) {
                    if (slot < 2) {
                        Hu3DModelObjPosGet(lbl_1_bss_2E24[slot], lbl_1_data_408[0], &objPos[slot]);
                        lbl_1_bss_1294[slot][1].pos.x = objPos[slot].x;
                        lbl_1_bss_1294[slot][1].pos.y = objPos[slot].y;
                        lbl_1_bss_1294[slot][1].pos.z = objPos[slot].z;
                    } else if (slot >= 2) {
                        Hu3DModelObjPosGet(lbl_1_bss_2E24[slot], lbl_1_data_408[1], &objPos[slot]);
                        lbl_1_bss_1294[slot][1].pos.x = objPos[slot].x;
                        lbl_1_bss_1294[slot][1].pos.y = objPos[slot].y;
                        lbl_1_bss_1294[slot][1].pos.z = objPos[slot].z;
                    }
                }
            } else {
                lbl_1_bss_1654[slot].pos.x = a.pos.x;
                lbl_1_bss_1654[slot].pos.z = a.pos.z;
                lbl_1_bss_1654[otherSlot].pos.x = b.pos.x;
                lbl_1_bss_1654[otherSlot].pos.z = b.pos.z;
                for (j = 0; j < 2; j++) {
                    if (lbl_1_bss_1294[otherSlot][j].unk38 != 1) {
                        if (otherSlot < 2) {
                            Hu3DModelObjPosGet(lbl_1_bss_2E24[otherSlot], lbl_1_data_408[0], &objPos[otherSlot]);
                        } else {
                            Hu3DModelObjPosGet(lbl_1_bss_2E24[otherSlot], lbl_1_data_408[1], &objPos[otherSlot]);
                        }
                        lbl_1_bss_1294[otherSlot][j].pos.x = objPos[otherSlot].x;
                        lbl_1_bss_1294[otherSlot][j].pos.y = objPos[otherSlot].y;
                        lbl_1_bss_1294[otherSlot][j].pos.z = objPos[otherSlot].z;
                    }
                }
                if (otherSlot < 2) {
                    Hu3DModelObjPosGet(lbl_1_bss_2E24[otherSlot], lbl_1_data_408[0], &mdlPos);
                } else {
                    Hu3DModelObjPosGet(lbl_1_bss_2E24[otherSlot], lbl_1_data_408[1], &mdlPos);
                }
                Hu3DModelPosSetV(lbl_1_bss_2C26[otherSlot], &mdlPos);
                Hu3DModelPosSetV(lbl_1_bss_2E24[otherSlot], &lbl_1_bss_1654[otherSlot].pos);
                for (j = 0; j < 2; j++) {
                    if (lbl_1_bss_1294[otherSlot][j].unk38 != 1) {
                        Hu3DModelPosSetV(lbl_1_bss_2C80[otherSlot][j], &lbl_1_bss_1294[otherSlot][j].pos);
                    }
                }
            }
        } else if (mode == 2) {
            lbl_1_bss_22D0[slot].x = a.pos.x;
            lbl_1_bss_22D0[slot].y = a.pos.y;
            lbl_1_bss_22D0[slot].z = a.pos.z;
            if (a.pos.x < b.pos.x) {
                a.pos.x -= dist * fabs(dir.x) / 2.0;
            } else {
                a.pos.x += dir.x * dist;
            }
            if (a.pos.z < b.pos.z) {
                a.pos.z -= dist * fabs(dir.z) / 2.0;
            } else {
                a.pos.z += dir.z * dist;
            }
            lbl_1_bss_1654[slot].pos.x = a.pos.x;
            lbl_1_bss_1654[slot].pos.z = a.pos.z;
            if (slot < 2) {
                lbl_1_bss_1CE4[otherSlot].pos.x = b.pos.x;
                lbl_1_bss_1CE4[otherSlot].pos.z = b.pos.z;
                Hu3DModelPosSetV(lbl_1_bss_2D96[otherSlot], &lbl_1_bss_1CE4[otherSlot].pos);
                Hu3DModelPosSetV(lbl_1_bss_2BCC[otherSlot], &lbl_1_bss_1CE4[otherSlot].pos);
                for (i = 0; i < (&lbl_1_bss_144[0][1])[lbl_1_bss_144[0][9]]; i++) {
                    if (0.0 == lbl_1_bss_2348[0][i]) {
                        Hu3DModelObjPosGet(lbl_1_bss_2D96[otherSlot], lbl_1_data_424[0], &itemPos0);
                        if (80.0 > fabs(lbl_1_bss_C04[i].pos.x - lbl_1_bss_1654[slot].pos.x)
                            && 80.0 > fabs(lbl_1_bss_C04[i].pos.z - lbl_1_bss_1654[slot].pos.z)) {
                            lbl_1_data_4[slot] = 0;
                            lbl_1_data_1C[slot] = 5;
                            lbl_1_data_2C[slot] = 0;
                            lbl_1_bss_2418[slot] = 0.0f;
                            Hu3DModelAttrSet(lbl_1_bss_2D2A[i][0], 1);
                            lbl_1_bss_C04[i].pos.x = itemPos0.x;
                            lbl_1_bss_C04[i].pos.y = 0.0f;
                            lbl_1_bss_C04[i].pos.z = itemPos0.z;
                            Hu3DModelPosSetV(lbl_1_bss_2D2A[i][0], &lbl_1_bss_C04[i].pos);
                            lbl_1_bss_2348[0][i] = 30.0f;
                            lbl_1_bss_2778[0][i] = 0;
                            lbl_1_bss_C04[i].unk68 = 0;
                            lbl_1_bss_1CE4[i].unk3C = 1;
                            if (lbl_1_bss_C04[i].unk38 == 1) {
                                lbl_1_bss_C04[i].unk38 = 0;
                            }
                            if (lbl_1_bss_C04[i].unk4C == 1) {
                                lbl_1_bss_C04[i].unk4C = 0;
                                lbl_1_bss_1CE4[i].unk4C = 0;
                            }
                        }
                    }
                }
                if (slot == 0) {
                    mate = 1;
                } else {
                    mate = 0;
                }
                fn_1_10EA4(lbl_1_bss_1654[slot], lbl_1_bss_1654[mate], slot, mate, 0, 0);
            } else {
                lbl_1_bss_1834[otherSlot].pos.x = b.pos.x;
                lbl_1_bss_1834[otherSlot].pos.z = b.pos.z;
                Hu3DModelPosSetV(lbl_1_bss_2D82[otherSlot], &lbl_1_bss_1834[otherSlot].pos);
                Hu3DModelPosSetV(lbl_1_bss_2BB8[otherSlot], &lbl_1_bss_1834[otherSlot].pos);
                for (i = 0; i < (&lbl_1_bss_144[1][1])[lbl_1_bss_144[1][9]]; i++) {
                    if (0.0 == lbl_1_bss_2348[1][i]) {
                        Hu3DModelObjPosGet(lbl_1_bss_2D82[otherSlot], lbl_1_data_424[0], &itemPos1);
                        if (80.0 > fabs(lbl_1_bss_754[i].pos.x - lbl_1_bss_1654[slot].pos.x)
                            && 80.0 > fabs(lbl_1_bss_754[i].pos.z - lbl_1_bss_1654[slot].pos.z)) {
                            lbl_1_data_4[slot] = 0;
                            lbl_1_data_1C[slot] = 5;
                            lbl_1_data_2C[slot] = 0;
                            lbl_1_bss_2418[slot] = 0.0f;
                            Hu3DModelAttrSet(lbl_1_bss_2CDA[i][0], 1);
                            lbl_1_bss_754[i].pos.x = itemPos1.x;
                            lbl_1_bss_754[i].pos.y = 0.0f;
                            lbl_1_bss_754[i].pos.z = itemPos1.z;
                            Hu3DModelPosSetV(lbl_1_bss_2CDA[i][0], &lbl_1_bss_754[i].pos);
                            lbl_1_bss_2348[1][i] = 30.0f;
                            lbl_1_bss_2778[1][i] = 0;
                            lbl_1_bss_754[i].unk68 = 0;
                            lbl_1_bss_1834[i].unk3C = 1;
                            if (lbl_1_bss_754[i].unk38 == 1) {
                                lbl_1_bss_754[i].unk38 = 0;
                            }
                            if (lbl_1_bss_754[i].unk4C == 1) {
                                lbl_1_bss_754[i].unk4C = 0;
                                lbl_1_bss_1834[i].unk4C = 0;
                            }
                        }
                    }
                }
                if (slot == 2) {
                    mate = 3;
                } else {
                    mate = 2;
                }
                fn_1_10EA4(lbl_1_bss_1654[slot], lbl_1_bss_1654[mate], slot, mate, 0, 0);
            }
            if (lbl_1_bss_2B10[slot] == 0 && lbl_1_data_4[slot] == 0) {
                lbl_1_data_4[slot] = 1;
            }
        } else if (mode == 1) {
            a.pos.x = a.pos.x + dir.x * dist / 2.0f;
            a.pos.z = a.pos.z + dir.z * dist / 2.0f;
            b.pos.x = b.pos.x - dir.x * dist / 2.0f;
            b.pos.z = b.pos.z - dir.z * dist / 2.0f;
            if (flag == 1) {
                lbl_1_bss_1CE4[slot].pos.x = a.pos.x;
                lbl_1_bss_1CE4[slot].pos.z = a.pos.z;
                lbl_1_bss_1CE4[otherSlot].pos.x = b.pos.x;
                lbl_1_bss_1CE4[otherSlot].pos.z = b.pos.z;
                if (lbl_1_bss_1CE4[otherSlot].pos.x > 250.0) {
                    lbl_1_bss_1CE4[otherSlot].pos.x = 250.0f;
                    lbl_1_bss_1CE4[otherSlot].unk38 = 1;
                }
                if (lbl_1_bss_1CE4[otherSlot].pos.x < -250.0) {
                    lbl_1_bss_1CE4[otherSlot].pos.x = -250.0f;
                    lbl_1_bss_1CE4[otherSlot].unk38 = 1;
                }
                if (lbl_1_bss_1CE4[otherSlot].pos.z < lbl_1_data_2A4[lbl_1_bss_144[0][9]]) {
                    lbl_1_bss_1CE4[otherSlot].pos.z = lbl_1_data_2A4[lbl_1_bss_144[0][9]];
                    lbl_1_bss_1CE4[otherSlot].unk38 = 1;
                }
                if (lbl_1_bss_1CE4[otherSlot].pos.z > lbl_1_data_2BC[lbl_1_bss_144[0][9]]) {
                    lbl_1_bss_1CE4[otherSlot].pos.z = lbl_1_data_2BC[lbl_1_bss_144[0][9]];
                    lbl_1_bss_1CE4[otherSlot].unk38 = 1;
                }
                if (lbl_1_bss_29F8[otherSlot][1] != 1 && lbl_1_bss_1CE4[otherSlot].unk54 == 0 && lbl_1_bss_2550[otherSlot] == 1
                    && lbl_1_bss_1CE4[otherSlot].unk38 != 2) {
                    Hu3DMotionSet(lbl_1_bss_2D96[otherSlot], lbl_1_bss_2C2E[1]);
                    Hu3DMotionSpeedSet(lbl_1_bss_2D96[otherSlot], 1.5f);
                    Hu3DModelAttrSet(lbl_1_bss_2D96[otherSlot], HU3D_MOTATTR_LOOP);
                }
                Hu3DModelPosSetV(lbl_1_bss_2D96[otherSlot], &lbl_1_bss_1CE4[otherSlot].pos);
                Hu3DModelPosSetV(lbl_1_bss_2BCC[otherSlot], &lbl_1_bss_1CE4[otherSlot].pos);
            } else if (flag == 2) {
                lbl_1_bss_1834[slot].pos.x = a.pos.x;
                lbl_1_bss_1834[slot].pos.z = a.pos.z;
                lbl_1_bss_1834[otherSlot].pos.x = b.pos.x;
                lbl_1_bss_1834[otherSlot].pos.z = b.pos.z;
                if (lbl_1_bss_1834[otherSlot].pos.x > 250.0) {
                    lbl_1_bss_1834[otherSlot].pos.x = 250.0f;
                    lbl_1_bss_1834[otherSlot].unk38 = 1;
                }
                if (lbl_1_bss_1834[otherSlot].pos.x < -250.0) {
                    lbl_1_bss_1834[otherSlot].pos.x = -250.0f;
                    lbl_1_bss_1834[otherSlot].unk38 = 1;
                }
                if (lbl_1_bss_1834[otherSlot].pos.z < lbl_1_data_2A4[lbl_1_bss_144[1][9]]) {
                    lbl_1_bss_1834[otherSlot].pos.z = lbl_1_data_2A4[lbl_1_bss_144[1][9]];
                    lbl_1_bss_1834[otherSlot].unk38 = 1;
                }
                if (lbl_1_bss_1834[otherSlot].pos.z > lbl_1_data_2BC[lbl_1_bss_144[1][9]]) {
                    lbl_1_bss_1834[otherSlot].pos.z = lbl_1_data_2BC[lbl_1_bss_144[1][9]];
                    lbl_1_bss_1834[otherSlot].unk38 = 1;
                }
                if (lbl_1_bss_28CC[otherSlot][1] != 1 && lbl_1_bss_1834[otherSlot].unk54 == 0 && lbl_1_bss_2528[otherSlot] == 1
                    && lbl_1_bss_1834[otherSlot].unk38 != 2) {
                    Hu3DMotionSet(lbl_1_bss_2D82[otherSlot], lbl_1_bss_2C2E[6]);
                    Hu3DMotionSpeedSet(lbl_1_bss_2D82[otherSlot], 1.5f);
                    Hu3DModelAttrSet(lbl_1_bss_2D82[otherSlot], HU3D_MOTATTR_LOOP);
                }
                Hu3DModelPosSetV(lbl_1_bss_2D82[otherSlot], &lbl_1_bss_1834[otherSlot].pos);
                Hu3DModelPosSetV(lbl_1_bss_2BB8[otherSlot], &lbl_1_bss_1834[otherSlot].pos);
            }
        } else if (mode == 3) {
            if (a.pos.x < b.pos.x) {
                a.pos.x -= dist * fabs(dir.x);
            } else {
                a.pos.x += dir.x * dist;
            }
            if (a.pos.z < b.pos.z) {
                a.pos.z -= dist * fabs(dir.z);
            } else {
                a.pos.z += dir.z * dist;
            }
            lbl_1_bss_1654[slot].pos.x = a.pos.x;
            lbl_1_bss_1654[slot].pos.z = a.pos.z;
            if (slot < 2) {
                if (lbl_1_bss_2194[0].unk6C != 1 && lbl_1_bss_1B4[0][0].unk4C != 2 && lbl_1_bss_1B4[0][4].unk4C != 2) {
                    lbl_1_bss_2194[0].pos.x = b.pos.x;
                    lbl_1_bss_2194[0].pos.z = b.pos.z;
                    Hu3DModelPosSetV(lbl_1_bss_2C7C[0], &lbl_1_bss_2194[0].pos);
                    Hu3DModelPosSetV(lbl_1_bss_2C94[0], &lbl_1_bss_2194[0].pos);
                }
                for (i = 0; i < 6; i++) {
                    if (0.0 == lbl_1_bss_2318[0][i]) {
                        Hu3DModelObjPosGet(lbl_1_bss_2C7C[0], lbl_1_data_438[0], &itemPos0);
                        if (80.0 > fabs(lbl_1_bss_1B4[0][i].pos.x - lbl_1_bss_1654[slot].pos.x)
                            && 80.0 > fabs(lbl_1_bss_1B4[0][i].pos.z - lbl_1_bss_1654[slot].pos.z)) {
                            Hu3DModelAttrSet(lbl_1_bss_2C52[0][i], 1);
                            lbl_1_bss_1B4[0][i].pos.x = itemPos0.x;
                            lbl_1_bss_1B4[0][i].pos.y = 0.0f;
                            lbl_1_bss_1B4[0][i].pos.z = itemPos0.z;
                            Hu3DModelPosSetV(lbl_1_bss_2C52[0][i], &lbl_1_bss_1B4[0][i].pos);
                            lbl_1_bss_2318[0][i] = 30.0f;
                            lbl_1_bss_27E8[0][i] = 0;
                            lbl_1_bss_1B4[0][i].unk68 = 0;
                            if (lbl_1_bss_1B4[0][i].unk38 == 1) {
                                lbl_1_bss_1B4[0][i].unk38 = 0;
                            }
                            if (lbl_1_bss_1B4[0][i].unk4C == 1) {
                                lbl_1_bss_1B4[0][i].unk4C = 0;
                            }
                        }
                    }
                }
                if (slot == 0) {
                    mate = 1;
                } else {
                    mate = 0;
                }
                fn_1_10EA4(lbl_1_bss_1654[slot], lbl_1_bss_1654[mate], slot, mate, 0, 0);
            } else {
                if (lbl_1_bss_2194[1].unk6C != 1 && lbl_1_bss_1B4[1][0].unk4C != 2 && lbl_1_bss_1B4[1][4].unk4C != 2) {
                    lbl_1_bss_2194[1].pos.x = b.pos.x;
                    lbl_1_bss_2194[1].pos.z = b.pos.z;
                    Hu3DModelPosSetV(lbl_1_bss_2C7C[1], &lbl_1_bss_2194[1].pos);
                    Hu3DModelPosSetV(lbl_1_bss_2C94[1], &lbl_1_bss_2194[1].pos);
                }
                for (i = 0; i < 6; i++) {
                    if (0.0 == lbl_1_bss_2318[1][i]) {
                        Hu3DModelObjPosGet(lbl_1_bss_2C7C[1], lbl_1_data_438[0], &itemPos1);
                        if (80.0 > fabs(lbl_1_bss_1B4[1][i].pos.x - lbl_1_bss_1654[slot].pos.x)
                            && 80.0 > fabs(lbl_1_bss_1B4[1][i].pos.z - lbl_1_bss_1654[slot].pos.z)) {
                            Hu3DModelAttrSet(lbl_1_bss_2C52[1][i], 1);
                            lbl_1_bss_1B4[1][i].pos.x = itemPos1.x;
                            lbl_1_bss_1B4[1][i].pos.y = 0.0f;
                            lbl_1_bss_1B4[1][i].pos.z = itemPos1.z;
                            Hu3DModelPosSetV(lbl_1_bss_2C52[1][i], &lbl_1_bss_1B4[1][i].pos);
                            lbl_1_bss_2318[1][i] = 30.0f;
                            lbl_1_bss_27E8[1][i] = 0;
                            lbl_1_bss_1B4[1][i].unk68 = 0;
                            if (lbl_1_bss_1B4[1][i].unk38 == 1) {
                                lbl_1_bss_1B4[1][i].unk38 = 0;
                            }
                            if (lbl_1_bss_1B4[1][i].unk4C == 1) {
                                lbl_1_bss_1B4[1][i].unk4C = 0;
                            }
                        }
                    }
                }
                if (slot == 2) {
                    mate = 3;
                } else {
                    mate = 2;
                }
                fn_1_10EA4(lbl_1_bss_1654[slot], lbl_1_bss_1654[mate], slot, mate, 0, 0);
            }
            if (lbl_1_bss_2B10[slot] == 0 && lbl_1_data_4[slot] == 0) {
                lbl_1_data_4[slot] = 1;
            }
        }
    }
}

/* Teammate separation after a fn_1_E92C mode 2 / 3 push (called with
 * a = lbl_1_bss_1654[slot], b = lbl_1_bss_1654[otherSlot], mode 0): when the
 * two characters are closer than range (160; 220 mode 1, 180 team 1 mode 2,
 * 225 mode 3) in xz and within 110 in y, both move apart by half the
 * overlap and the new x / z go back to lbl_1_bss_1654. otherSlot's carried
 * models (lbl_1_bss_1294, lbl_1_bss_2C80), its lbl_1_bss_2C26 model and its
 * character model follow. Then, like fn_1_E92C mode 2, any of slot's team
 * items (lbl_1_bss_C04 / lbl_1_bss_754, timer lbl_1_bss_2348 == 0) within 80
 * of the new slot position is put back on the carrier (data_4 = 0,
 * data_1C = 5). Unlike fn_1_E92C it never sets data_4 = 1. flag unused. */
void fn_1_10EA4(M775OBJ a, M775OBJ b, s32 slot, s32 otherSlot, s32 mode, s32 flag)
{
    s32 i;
    s32 j;
    f32 range;
    f32 dist;
    f32 angle;
    f32 unusedR1; /* set to 200 / 220 in mode 3, never read */
    f32 unusedR2;
    Vec objPos[4];
    Vec itemPos1;
    Vec itemPos0;
    Vec mdlPos;
    Vec dir;

    range = 160.0f;
    if (mode == 1) {
        range = 220.0f;
    } else if (slot > 1 && mode == 2) {
        range = 180.0f;
    } else if (mode == 3) {
        range = 225.0f;
        unusedR1 = 200.0f;
        unusedR2 = 220.0f;
    }
    dist = sqrtf((a.pos.x - b.pos.x) * (a.pos.x - b.pos.x) + (a.pos.z - b.pos.z) * (a.pos.z - b.pos.z));
    if (110.0 > fabs(a.pos.y - b.pos.y) && range > dist) {
        dir.x = a.pos.x - b.pos.x;
        dir.y = 0.0f;
        dir.z = a.pos.z - b.pos.z;
        if (0.0 == dist) {
            angle = 360.0f * frandf();
            dir.x = cos(M_PI * angle / 180.0);
            dir.z = sin(M_PI * angle / 180.0);
        } else {
            dir.x /= dist;
            dir.z /= dist;
        }
        dist = range - dist;
        a.pos.x += dir.x * dist / 2.0f;
        a.pos.z += dir.z * dist / 2.0f;
        b.pos.x -= dir.x * dist / 2.0f;
        b.pos.z -= dir.z * dist / 2.0f;
        lbl_1_bss_1654[slot].pos.x = a.pos.x;
        lbl_1_bss_1654[slot].pos.z = a.pos.z;
        lbl_1_bss_1654[otherSlot].pos.x = b.pos.x;
        lbl_1_bss_1654[otherSlot].pos.z = b.pos.z;
        for (j = 0; j < 2; j++) {
            if (lbl_1_bss_1294[otherSlot][j].unk38 != 1) {
                if (otherSlot < 2) {
                    Hu3DModelObjPosGet(lbl_1_bss_2E24[otherSlot], lbl_1_data_408[0], &objPos[otherSlot]);
                } else {
                    Hu3DModelObjPosGet(lbl_1_bss_2E24[otherSlot], lbl_1_data_408[1], &objPos[otherSlot]);
                }
                lbl_1_bss_1294[otherSlot][j].pos.x = objPos[otherSlot].x;
                lbl_1_bss_1294[otherSlot][j].pos.y = objPos[otherSlot].y;
                lbl_1_bss_1294[otherSlot][j].pos.z = objPos[otherSlot].z;
            }
        }
        if (otherSlot < 2) {
            Hu3DModelObjPosGet(lbl_1_bss_2E24[otherSlot], lbl_1_data_408[0], &mdlPos);
        } else {
            Hu3DModelObjPosGet(lbl_1_bss_2E24[otherSlot], lbl_1_data_408[1], &mdlPos);
        }
        Hu3DModelPosSetV(lbl_1_bss_2C26[otherSlot], &mdlPos);
        Hu3DModelPosSetV(lbl_1_bss_2E24[otherSlot], &lbl_1_bss_1654[otherSlot].pos);
        for (j = 0; j < 2; j++) {
            if (lbl_1_bss_1294[otherSlot][j].unk38 != 1) {
                Hu3DModelPosSetV(lbl_1_bss_2C80[otherSlot][j], &lbl_1_bss_1294[otherSlot][j].pos);
            }
        }
        if (slot < 2) {
            for (i = 0; i < (&lbl_1_bss_144[0][1])[lbl_1_bss_144[0][9]]; i++) {
                if (0.0 == lbl_1_bss_2348[0][i]) {
                    Hu3DModelObjPosGet(lbl_1_bss_2D96[otherSlot], lbl_1_data_424[0], &itemPos0);
                    if (80.0 > fabs(lbl_1_bss_C04[i].pos.x - lbl_1_bss_1654[slot].pos.x)
                        && 80.0 > fabs(lbl_1_bss_C04[i].pos.z - lbl_1_bss_1654[slot].pos.z)) {
                        lbl_1_data_4[slot] = 0;
                        lbl_1_data_1C[slot] = 5;
                        lbl_1_data_2C[slot] = 0;
                        lbl_1_bss_2418[slot] = 0.0f;
                        Hu3DModelAttrSet(lbl_1_bss_2D2A[i][0], 1);
                        lbl_1_bss_C04[i].pos.x = itemPos0.x;
                        lbl_1_bss_C04[i].pos.y = 0.0f;
                        lbl_1_bss_C04[i].pos.z = itemPos0.z;
                        Hu3DModelPosSetV(lbl_1_bss_2D2A[i][0], &lbl_1_bss_C04[i].pos);
                        lbl_1_bss_2348[0][i] = 30.0f;
                        lbl_1_bss_2778[0][i] = 0;
                        lbl_1_bss_C04[i].unk68 = 0;
                        lbl_1_bss_1CE4[i].unk3C = 1;
                        if (lbl_1_bss_C04[i].unk38 == 1) {
                            lbl_1_bss_C04[i].unk38 = 0;
                        }
                        if (lbl_1_bss_C04[i].unk4C == 1) {
                            lbl_1_bss_C04[i].unk4C = 0;
                            lbl_1_bss_1CE4[i].unk4C = 0;
                        }
                    }
                }
            }
        } else {
            for (i = 0; i < (&lbl_1_bss_144[1][1])[lbl_1_bss_144[1][9]]; i++) {
                if (0.0 == lbl_1_bss_2348[1][i]) {
                    Hu3DModelObjPosGet(lbl_1_bss_2D82[otherSlot], lbl_1_data_424[0], &itemPos1);
                    if (80.0 > fabs(lbl_1_bss_754[i].pos.x - lbl_1_bss_1654[slot].pos.x)
                        && 80.0 > fabs(lbl_1_bss_754[i].pos.z - lbl_1_bss_1654[slot].pos.z)) {
                        lbl_1_data_4[slot] = 0;
                        lbl_1_data_1C[slot] = 5;
                        lbl_1_data_2C[slot] = 0;
                        lbl_1_bss_2418[slot] = 0.0f;
                        Hu3DModelAttrSet(lbl_1_bss_2CDA[i][0], 1);
                        lbl_1_bss_754[i].pos.x = itemPos1.x;
                        lbl_1_bss_754[i].pos.y = 0.0f;
                        lbl_1_bss_754[i].pos.z = itemPos1.z;
                        Hu3DModelPosSetV(lbl_1_bss_2CDA[i][0], &lbl_1_bss_754[i].pos);
                        lbl_1_bss_2348[1][i] = 30.0f;
                        lbl_1_bss_2778[1][i] = 0;
                        lbl_1_bss_754[i].unk68 = 0;
                        lbl_1_bss_1834[i].unk3C = 1;
                        if (lbl_1_bss_754[i].unk38 == 1) {
                            lbl_1_bss_754[i].unk38 = 0;
                        }
                        if (lbl_1_bss_754[i].unk4C == 1) {
                            lbl_1_bss_754[i].unk4C = 0;
                            lbl_1_bss_1834[i].unk4C = 0;
                        }
                    }
                }
            }
        }
    }
}

/* Item burst + respawn in the thrower's hand: play the burst effect
 * lbl_1_bss_2C0E[slot][n] where the item is, move the item back to the hand
 * null (lbl_1_data_408[hand]) of the slot's character, hide it, clear its
 * flight flag unk38 and play SE 0x762 there. */
#define M775_ITEM_RETURN(slot, n, hand, cam, flag)                                              \
    {                                                                                           \
        lbl_1_bss_1294[slot][n].unk38 = 0;                                                      \
        Hu3DModelPosSetV(lbl_1_bss_2C0E[slot][n], &lbl_1_bss_1294[slot][n].pos);                \
        Hu3DMotionTimeSet(lbl_1_bss_2C0E[slot][n], 0.0f);                                       \
        Hu3DModelAttrReset(lbl_1_bss_2C0E[slot][n], 1);                                         \
        Hu3DModelAttrReset(lbl_1_bss_2C0E[slot][n], 0x40000002);                                \
        Hu3DModelObjPosGet(lbl_1_bss_2E24[slot], lbl_1_data_408[hand], &handPos[slot]);         \
        lbl_1_bss_1294[slot][n].pos.x = handPos[slot].x;                                        \
        lbl_1_bss_1294[slot][n].pos.y = handPos[slot].y;                                        \
        lbl_1_bss_1294[slot][n].pos.z = handPos[slot].z;                                        \
        Hu3DModelPosSetV(lbl_1_bss_2C80[slot][n], &lbl_1_bss_1294[slot][n].pos);                \
        Hu3DModelAttrSet(lbl_1_bss_2C80[slot][n], 1);                                           \
        lbl_1_bss_1294[slot][n].unk4C = 0;                                                      \
        fn_1_2B1F8(0x762, handPos[slot], cam, flag);                                            \
    }

/* Flight of thrown item n of slot (called by fn_1_7D48 while
 * lbl_1_bss_1294[slot][n].unk38 != 0): the item moves 20 units toward -z per
 * frame and fn_1_13810 checks hits, with the teammate as owner. The item is
 * recalled to the hand (team 0 null EF01 on camera 1, team 1 EF02 on
 * camera 2) once its z drops to lbl_1_bss_194[team][2] (section back edge),
 * or to that edge + 1900 once the section's obstacles are all felled
 * (lbl_1_bss_2B3C[team] == count). */
void fn_1_11B9C(s32 slot, s32 n)
{
    s32 mate[4] = { 1, 0, 3, 2 };
    Vec handPos[4];
    s32 team;

    if (slot < 2) {
        team = 0;
    } else {
        team = 1;
    }
    lbl_1_bss_1294[slot][n].pos.z -= 20.0;
    Hu3DModelPosSetV(lbl_1_bss_2C80[slot][n], &lbl_1_bss_1294[slot][n].pos);
    fn_1_13810(lbl_1_bss_1294[slot][n], slot, mate[slot], n);
    if (slot < 2 && lbl_1_bss_2B3C[0] == M775_OBST_COUNT(0)) {
        if (lbl_1_bss_1294[slot][n].pos.z <= 1900.0 + lbl_1_bss_194[team][2]) {
            M775_ITEM_RETURN(slot, n, 0, 1, 0);
        }
    } else if (slot < 2) {
        if (lbl_1_bss_1294[slot][n].pos.z <= lbl_1_bss_194[team][2]) {
            M775_ITEM_RETURN(slot, n, 0, 1, 0);
        }
    }
    if (slot >= 2 && lbl_1_bss_2B3C[1] == M775_OBST_COUNT(1)) {
        if (lbl_1_bss_1294[slot][n].pos.z <= 1900.0 + lbl_1_bss_194[team][2]) {
            M775_ITEM_RETURN(slot, n, 1, 2, 1);
        }
    } else if (slot >= 2) {
        if (lbl_1_bss_1294[slot][n].pos.z <= lbl_1_bss_194[team][2]) {
            M775_ITEM_RETURN(slot, n, 1, 2, 1);
        }
    }
}

#undef M775_ITEM_RETURN

/* Item idx of team (a = copy of its entry, lbl_1_bss_C04 for team 0 or lbl_1_bss_754 for team 1,
 * models lbl_1_bss_2D2A / 2CDA[idx][0]) after it moved: - near (< 30 xz) any other standing
 * obstacle i of the current set (y in 0..10): the item is hidden and put back on its own obstacle
 * idx (lbl_1_bss_1CE4 / 1834[idx]), which restarts (unk3C = 1); the item's flight state,
 * lbl_1_bss_2B54 / 2348 / 2778[team][idx] are reset. - per character slot of the team (0-1 /
 * 2-3): unless frozen (data_4), the slot is checked against the item (fn_1_15C18); within 60 of a
 * free slot (lbl_1_bss_2B10 == 0, data_4 == 0) the slot picks it up: item snapped to the slot,
 * lbl_1_bss_1654[slot].unk60 = idx, data_4[slot] = 2 (holding), lbl_1_bss_2778[team][idx] = 2 and
 * SE 0x753. */
void fn_1_12754(M775OBJ a, s32 idx, s32 team)
{
    s32 i;
    s32 slot;
    f32 distObj;
    f32 distSlot;

    if (team == 0) {
        for (i = 0; i < M775_OBST_COUNT(0); i++) {
            if (idx != i && lbl_1_bss_1CE4[i].pos.y >= 0.0 && lbl_1_bss_1CE4[i].pos.y <= 10.0) {
                distObj = sqrtf((a.pos.x - lbl_1_bss_1CE4[i].pos.x) * (a.pos.x - lbl_1_bss_1CE4[i].pos.x)
                    + (a.pos.z - lbl_1_bss_1CE4[i].pos.z) * (a.pos.z - lbl_1_bss_1CE4[i].pos.z));
                if (30.0 > distObj) {
                    Hu3DModelAttrSet(lbl_1_bss_2D2A[idx][0], 1);
                    lbl_1_bss_C04[idx].pos.x = lbl_1_bss_1CE4[idx].pos.x;
                    lbl_1_bss_C04[idx].pos.y = lbl_1_bss_1CE4[idx].pos.y;
                    lbl_1_bss_C04[idx].pos.z = lbl_1_bss_1CE4[idx].pos.z;
                    Hu3DModelPosSet(lbl_1_bss_2D2A[idx][0], lbl_1_bss_C04[idx].pos.x, lbl_1_bss_C04[idx].pos.y, lbl_1_bss_C04[idx].pos.z);
                    lbl_1_bss_1CE4[idx].unk3C = 1;
                    lbl_1_bss_1CE4[idx].unk4C = 0;
                    lbl_1_bss_1CE4[idx].unk2C = 0;
                    lbl_1_bss_C04[idx].unk38 = 0;
                    lbl_1_bss_C04[idx].unk4C = 0;
                    lbl_1_bss_2B54[0][idx] = 0;
                    lbl_1_bss_2348[0][idx] = 30.0f;
                    lbl_1_bss_2778[0][idx] = 0;
                    lbl_1_bss_C04[idx].unk68 = 0;
                }
            }
        }
        for (slot = 0; slot < 2; slot++) {
            if (lbl_1_data_4[slot] == 0) {
                fn_1_15C18(lbl_1_bss_1654[slot], lbl_1_bss_C04[idx], slot);
            }
            distSlot = sqrtf((a.pos.x - lbl_1_bss_1654[slot].pos.x) * (a.pos.x - lbl_1_bss_1654[slot].pos.x)
                + (a.pos.z - lbl_1_bss_1654[slot].pos.z) * (a.pos.z - lbl_1_bss_1654[slot].pos.z));
            if (lbl_1_bss_2B10[slot] == 0 && 60.0 > distSlot && lbl_1_data_4[slot] == 0) {
                lbl_1_bss_C04[idx].pos.x = lbl_1_bss_1654[slot].pos.x;
                lbl_1_bss_C04[idx].pos.y = lbl_1_bss_1654[slot].pos.y;
                lbl_1_bss_C04[idx].pos.z = lbl_1_bss_1654[slot].pos.z;
                Hu3DModelPosSet(lbl_1_bss_2D2A[idx][0], lbl_1_bss_C04[idx].pos.x, lbl_1_bss_C04[idx].pos.y, lbl_1_bss_C04[idx].pos.z);
                lbl_1_bss_1654[slot].unk60 = idx;
                lbl_1_bss_2AE8[idx] = 0;
                lbl_1_bss_2B54[0][idx] = 0;
                lbl_1_data_4[slot] = 2;
                lbl_1_bss_2778[team][idx] = 2;
                fn_1_2B1F8(0x753, lbl_1_bss_1654[slot].pos, 2, 1);
            } else if (lbl_1_bss_2B10[slot] == 0 && 60.0 > distSlot && lbl_1_data_4[slot] == 0) {
                lbl_1_bss_2778[team][idx] = 2;
            }
        }
    } else {
        for (i = 0; i < M775_OBST_COUNT(1); i++) {
            if (idx != i && lbl_1_bss_1834[i].pos.y >= 0.0 && lbl_1_bss_1834[i].pos.y <= 10.0) {
                distObj = sqrtf((a.pos.x - lbl_1_bss_1834[i].pos.x) * (a.pos.x - lbl_1_bss_1834[i].pos.x)
                    + (a.pos.z - lbl_1_bss_1834[i].pos.z) * (a.pos.z - lbl_1_bss_1834[i].pos.z));
                if (30.0 > distObj) {
                    Hu3DModelAttrSet(lbl_1_bss_2CDA[idx][0], 1);
                    lbl_1_bss_754[idx].pos.x = lbl_1_bss_1834[idx].pos.x;
                    lbl_1_bss_754[idx].pos.y = lbl_1_bss_1834[idx].pos.y;
                    lbl_1_bss_754[idx].pos.z = lbl_1_bss_1834[idx].pos.z;
                    Hu3DModelPosSet(lbl_1_bss_2CDA[idx][0], lbl_1_bss_754[idx].pos.x, lbl_1_bss_754[idx].pos.y, lbl_1_bss_754[idx].pos.z);
                    lbl_1_bss_1834[idx].unk4C = 0;
                    lbl_1_bss_1834[idx].unk3C = 1;
                    lbl_1_bss_1834[idx].unk2C = 0;
                    lbl_1_bss_754[idx].unk38 = 0;
                    lbl_1_bss_754[idx].unk4C = 0;
                    lbl_1_bss_2B54[1][idx] = 0;
                    lbl_1_bss_2348[1][idx] = 30.0f;
                    lbl_1_bss_2778[1][idx] = 0;
                    lbl_1_bss_754[idx].unk68 = 0;
                }
            }
        }
        for (slot = 2; slot < 4; slot++) {
            if (lbl_1_data_4[slot] == 0) {
                fn_1_15C18(lbl_1_bss_1654[slot], lbl_1_bss_754[idx], slot);
            }
            distSlot = sqrtf((a.pos.x - lbl_1_bss_1654[slot].pos.x) * (a.pos.x - lbl_1_bss_1654[slot].pos.x)
                + (a.pos.z - lbl_1_bss_1654[slot].pos.z) * (a.pos.z - lbl_1_bss_1654[slot].pos.z));
            if (lbl_1_bss_2B10[slot] == 0 && 60.0 > distSlot && lbl_1_data_4[slot] == 0) {
                lbl_1_bss_754[idx].pos.x = lbl_1_bss_1654[slot].pos.x;
                lbl_1_bss_754[idx].pos.y = lbl_1_bss_1654[slot].pos.y;
                lbl_1_bss_754[idx].pos.z = lbl_1_bss_1654[slot].pos.z;
                Hu3DModelPosSet(lbl_1_bss_2CDA[idx][0], lbl_1_bss_754[idx].pos.x, lbl_1_bss_754[idx].pos.y, lbl_1_bss_754[idx].pos.z);
                lbl_1_bss_1654[slot].unk60 = idx;
                lbl_1_bss_2AC0[idx] = 0;
                lbl_1_bss_2B54[1][idx] = 0;
                lbl_1_data_4[slot] = 2;
                lbl_1_bss_2778[team][idx] = 2;
                fn_1_2B1F8(0x753, lbl_1_bss_1654[slot].pos, 2, 1);
            } else if (lbl_1_bss_2B10[slot] == 0 && 60.0 > distSlot && lbl_1_data_4[slot] == 0) {
                lbl_1_bss_2778[team][idx] = 2;
            }
        }
    }
}

/* Thrown item n of slot (a = copy of lbl_1_bss_1294[slot][n]) landing on something; owner =
 * character slot the item was thrown at (from fn_1_11B9C). Each team half (slot < 2: obstacles
 * lbl_1_bss_1CE4 / models lbl_1_bss_2D96, else lbl_1_bss_1834 / lbl_1_bss_2D82) does: - per
 * obstacle i of the current section: within 80 (xz) and 400 (y) of a standing obstacle (unk54 ==
 * 0, y 0, lbl_1_bss_2550 / 2528[i] == 1) the item bursts (effect lbl_1_bss_2C0E[slot][n] played,
 * carried model lbl_1_bss_2C80[slot][n] hidden) and the obstacle takes a hit (unk40). Once the
 * hits pass its limit unk70 it falls (motion lbl_1_bss_2C2E[4 / 9], lbl_1_bss_2994[team][i] = 4,
 * unk54 = 1) and the team's cleared count lbl_1_bss_2B3C[team] goes up; otherwise it only
 * flinches (unk44 / unk48). Unless the section is cleared the item respawns in the thrower's
 * hand. - within 80 of the owner character: burst, and the owner is frozen (lbl_1_data_4[owner] =
 * 1) unless the section is cleared. - in the last section (lbl_1_bss_144[team][9] == 3), within
 * 200 of the goal object lbl_1_bss_2194[team]: burst and lbl_1_data_7C[team]++. */
void fn_1_13810(M775OBJ a, s32 slot, s32 owner, s32 n)
{
    Vec objPos[4];
    s32 i;
    f32 distObj;
    f32 distOwner;
    f32 distGoal;

    if (slot < 2) {
        for (i = 0; i < (&lbl_1_bss_144[0][1])[lbl_1_bss_144[0][0]]; i++) {
            distObj = sqrtf((a.pos.x - lbl_1_bss_1CE4[i].pos.x) * (a.pos.x - lbl_1_bss_1CE4[i].pos.x)
                + (a.pos.z - lbl_1_bss_1CE4[i].pos.z) * (a.pos.z - lbl_1_bss_1CE4[i].pos.z));
            distOwner = sqrtf((a.pos.x - lbl_1_bss_1654[owner].pos.x) * (a.pos.x - lbl_1_bss_1654[owner].pos.x)
                + (a.pos.z - lbl_1_bss_1654[owner].pos.z) * (a.pos.z - lbl_1_bss_1654[owner].pos.z));
            if (400.0 >= fabs(a.pos.y - lbl_1_bss_1CE4[i].pos.y) && 80.0 > distObj && Hu3DModelAttrGet(lbl_1_bss_2D96[i]) != 1
                && lbl_1_bss_1CE4[i].unk54 == 0 && (s32)lbl_1_bss_1CE4[i].pos.y == 0 && lbl_1_bss_2550[i] == 1) {
                Hu3DModelPosSetV(lbl_1_bss_2C0E[slot][n], &lbl_1_bss_1294[slot][n].pos);
                Hu3DMotionTimeSet(lbl_1_bss_2C0E[slot][n], 0.0f);
                Hu3DModelAttrReset(lbl_1_bss_2C0E[slot][n], 1);
                Hu3DModelAttrReset(lbl_1_bss_2C0E[slot][n], HU3D_MOTATTR_PAUSE);
                Hu3DModelAttrSet(lbl_1_bss_2C80[slot][n], 1);
                lbl_1_bss_1CE4[i].unk40++;
                if (lbl_1_bss_1CE4[i].unk70 < lbl_1_bss_1CE4[i].unk40 && lbl_1_bss_2550[i] == 1) {
                    lbl_1_bss_20++;
                    Hu3DMotionShiftSet(lbl_1_bss_2D96[i], lbl_1_bss_2C2E[4], 0.0f, 19.0f, 0);
                    Hu3DMotionSpeedSet(lbl_1_bss_2D96[i], 1.0f);
                    lbl_1_bss_2B3C[0]++;
                    lbl_1_bss_2994[0][i] = 4;
                    lbl_1_bss_1CE4[i].unk48 = 0;
                    lbl_1_bss_1CE4[i].unk54 = 1;
                    lbl_1_bss_1294[slot][n].unk38 = 0;
                    lbl_1_bss_1CE4[i].unk38 = 0;
                    lbl_1_bss_2550[i] = 0;
                    if (lbl_1_bss_2B3C[0] != (&lbl_1_bss_144[0][1])[lbl_1_bss_144[0][0]]) {
                        Hu3DModelObjPosGet(lbl_1_bss_2E24[slot], lbl_1_data_408[0], &objPos[slot]);
                        lbl_1_bss_1294[slot][n].pos.x = objPos[slot].x;
                        lbl_1_bss_1294[slot][n].pos.y = objPos[slot].y;
                        lbl_1_bss_1294[slot][n].pos.z = objPos[slot].z;
                        lbl_1_bss_1294[slot][n].unk4C = 0;
                    }
                    if (lbl_1_data_5C[0] < (&lbl_1_bss_144[0][1])[lbl_1_bss_144[0][0]]) {
                        lbl_1_data_5C[0] = lbl_1_bss_2B3C[0] + 3;
                    }
                    fn_1_2B1F8(0x757, lbl_1_bss_1CE4[i].pos, 1, 0);
                } else if (lbl_1_bss_2550[i] == 1) {
                    lbl_1_bss_1CE4[i].unk54 != 1;
                    lbl_1_bss_1294[slot][n].unk38 = 0;
                    if (lbl_1_bss_2B3C[0] != (&lbl_1_bss_144[0][1])[lbl_1_bss_144[0][0]]) {
                        Hu3DModelObjPosGet(lbl_1_bss_2E24[slot], lbl_1_data_408[0], &objPos[slot]);
                        lbl_1_bss_1294[slot][n].pos.x = objPos[slot].x;
                        lbl_1_bss_1294[slot][n].pos.y = objPos[slot].y;
                        lbl_1_bss_1294[slot][n].pos.z = objPos[slot].z;
                        lbl_1_bss_1294[slot][n].unk4C = 0;
                        lbl_1_bss_1CE4[i].unk44 = 1;
                        lbl_1_bss_1CE4[i].unk48 = 1;
                    }
                    fn_1_2B1F8(0x757, lbl_1_bss_1CE4[i].pos, 1, 0);
                }
            }
        }
        if (80.0 > distOwner) {
            Hu3DModelPosSetV(lbl_1_bss_2C0E[slot][n], &lbl_1_bss_1294[slot][n].pos);
            Hu3DMotionTimeSet(lbl_1_bss_2C0E[slot][n], 0.0f);
            Hu3DModelAttrReset(lbl_1_bss_2C0E[slot][n], 1);
            Hu3DModelAttrReset(lbl_1_bss_2C0E[slot][n], HU3D_MOTATTR_PAUSE);
            Hu3DModelAttrSet(lbl_1_bss_2C80[slot][n], 1);
            lbl_1_bss_1294[slot][n].unk38 = 0;
            lbl_1_bss_1294[slot][n].unk4C = 0;
            fn_1_2B1F8(0x762, lbl_1_bss_1294[slot][n].pos, 1, 0);
            if (lbl_1_bss_2B3C[0] != (&lbl_1_bss_144[0][1])[lbl_1_bss_144[0][0]]) {
                Hu3DModelObjPosGet(lbl_1_bss_2E24[slot], lbl_1_data_408[0], &objPos[slot]);
                lbl_1_bss_1294[slot][n].pos.x = objPos[slot].x;
                lbl_1_bss_1294[slot][n].pos.y = objPos[slot].y;
                lbl_1_bss_1294[slot][n].pos.z = objPos[slot].z;
                if (lbl_1_data_4[owner] == 0) {
                    lbl_1_data_4[owner] = 1;
                }
            }
        }
        if (lbl_1_bss_144[0][9] == 3) {
            distGoal = sqrtf((a.pos.x - lbl_1_bss_2194[0].pos.x) * (a.pos.x - lbl_1_bss_2194[0].pos.x)
                + (a.pos.z - lbl_1_bss_2194[0].pos.z) * (a.pos.z - lbl_1_bss_2194[0].pos.z));
            if (400.0 >= fabs(a.pos.y - lbl_1_bss_2194[0].pos.y) && 200.0 > distGoal) {
                Hu3DModelPosSetV(lbl_1_bss_2C0E[slot][n], &lbl_1_bss_1294[slot][n].pos);
                Hu3DMotionTimeSet(lbl_1_bss_2C0E[slot][n], 0.0f);
                Hu3DModelAttrReset(lbl_1_bss_2C0E[slot][n], 1);
                Hu3DModelAttrReset(lbl_1_bss_2C0E[slot][n], HU3D_MOTATTR_PAUSE);
                Hu3DModelAttrSet(lbl_1_bss_2C80[slot][n], 1);
                lbl_1_bss_1294[slot][n].unk38 = 0;
                Hu3DModelObjPosGet(lbl_1_bss_2E24[slot], lbl_1_data_408[0], &objPos[slot]);
                lbl_1_bss_1294[slot][n].pos.x = objPos[slot].x;
                lbl_1_bss_1294[slot][n].pos.y = objPos[slot].y;
                lbl_1_bss_1294[slot][n].pos.z = objPos[slot].z;
                lbl_1_bss_1294[slot][n].unk4C = 0;
                lbl_1_data_7C[0]++;
                fn_1_2B1F8(0x757, lbl_1_bss_2194[0].pos, 1, 0);
            }
        }
    } else {
        for (i = 0; i < (&lbl_1_bss_144[1][1])[lbl_1_bss_144[1][0]]; i++) {
            distObj = sqrtf((a.pos.x - lbl_1_bss_1834[i].pos.x) * (a.pos.x - lbl_1_bss_1834[i].pos.x)
                + (a.pos.z - lbl_1_bss_1834[i].pos.z) * (a.pos.z - lbl_1_bss_1834[i].pos.z));
            distOwner = sqrtf((a.pos.x - lbl_1_bss_1654[owner].pos.x) * (a.pos.x - lbl_1_bss_1654[owner].pos.x)
                + (a.pos.z - lbl_1_bss_1654[owner].pos.z) * (a.pos.z - lbl_1_bss_1654[owner].pos.z));
            if (400.0 >= fabs(a.pos.y - lbl_1_bss_1834[i].pos.y) && 80.0 > distObj && Hu3DModelAttrGet(lbl_1_bss_2D82[i]) != 1
                && lbl_1_bss_1834[i].unk54 == 0 && (s32)lbl_1_bss_1834[i].pos.y == 0 && lbl_1_bss_2528[i] == 1) {
                Hu3DModelPosSetV(lbl_1_bss_2C0E[slot][n], &lbl_1_bss_1294[slot][n].pos);
                Hu3DMotionTimeSet(lbl_1_bss_2C0E[slot][n], 0.0f);
                Hu3DModelAttrReset(lbl_1_bss_2C0E[slot][n], 1);
                Hu3DModelAttrReset(lbl_1_bss_2C0E[slot][n], HU3D_MOTATTR_PAUSE);
                Hu3DModelAttrSet(lbl_1_bss_2C80[slot][n], 1);
                lbl_1_bss_1834[i].unk40++;
                if (lbl_1_bss_1834[i].unk70 < lbl_1_bss_1834[i].unk40 && lbl_1_bss_2528[i] == 1) {
                    Hu3DMotionShiftSet(lbl_1_bss_2D82[i], lbl_1_bss_2C2E[9], 0.0f, 19.0f, 0);
                    Hu3DMotionSpeedSet(lbl_1_bss_2D82[i], 1.0f);
                    lbl_1_bss_2B3C[1]++;
                    lbl_1_bss_2994[1][i] = 4;
                    lbl_1_bss_1834[i].unk48 = 0;
                    lbl_1_bss_1834[i].unk54 = 1;
                    lbl_1_bss_1294[slot][n].unk38 = 0;
                    lbl_1_bss_2528[i] = 0;
                    lbl_1_bss_1834[i].unk38 = 0;
                    if (lbl_1_bss_2B3C[1] != (&lbl_1_bss_144[1][1])[lbl_1_bss_144[1][0]]) {
                        Hu3DModelObjPosGet(lbl_1_bss_2E24[slot], lbl_1_data_408[1], &objPos[slot]);
                        lbl_1_bss_1294[slot][n].pos.x = objPos[slot].x;
                        lbl_1_bss_1294[slot][n].pos.y = objPos[slot].y;
                        lbl_1_bss_1294[slot][n].pos.z = objPos[slot].z;
                        lbl_1_bss_1294[slot][n].unk4C = 0;
                    }
                    if (lbl_1_data_5C[1] < (&lbl_1_bss_144[1][1])[lbl_1_bss_144[1][0]]) {
                        lbl_1_data_5C[1] = lbl_1_bss_2B3C[1] + 3;
                    }
                    fn_1_2B1F8(0x757, lbl_1_bss_1834[i].pos, 2, 1);
                } else if (lbl_1_bss_2528[i] == 1) {
                    lbl_1_bss_1834[i].unk54 != 1;
                    lbl_1_bss_1294[slot][n].unk38 = 0;
                    if (lbl_1_bss_2B3C[1] != (&lbl_1_bss_144[1][1])[lbl_1_bss_144[1][0]]) {
                        Hu3DModelObjPosGet(lbl_1_bss_2E24[slot], lbl_1_data_408[1], &objPos[slot]);
                        lbl_1_bss_1294[slot][n].pos.x = objPos[slot].x;
                        lbl_1_bss_1294[slot][n].pos.y = objPos[slot].y;
                        lbl_1_bss_1294[slot][n].pos.z = objPos[slot].z;
                        lbl_1_bss_1294[slot][n].unk4C = 0;
                        lbl_1_bss_1834[i].unk44 = 1;
                        lbl_1_bss_1834[i].unk48 = 1;
                    }
                    fn_1_2B1F8(0x757, lbl_1_bss_1834[i].pos, 2, 1);
                }
            }
        }
        if (80.0 > distOwner) {
            Hu3DModelPosSetV(lbl_1_bss_2C0E[slot][n], &lbl_1_bss_1294[slot][n].pos);
            Hu3DMotionTimeSet(lbl_1_bss_2C0E[slot][n], 0.0f);
            Hu3DModelAttrReset(lbl_1_bss_2C0E[slot][n], 1);
            Hu3DModelAttrReset(lbl_1_bss_2C0E[slot][n], HU3D_MOTATTR_PAUSE);
            Hu3DModelAttrSet(lbl_1_bss_2C80[slot][n], 1);
            lbl_1_bss_1294[slot][n].unk38 = 0;
            lbl_1_bss_1294[slot][n].unk4C = 0;
            fn_1_2B1F8(0x762, lbl_1_bss_1294[slot][n].pos, 2, 1);
            if (lbl_1_bss_2B3C[1] != (&lbl_1_bss_144[1][1])[lbl_1_bss_144[1][0]]) {
                Hu3DModelObjPosGet(lbl_1_bss_2E24[slot], lbl_1_data_408[1], &objPos[slot]);
                lbl_1_bss_1294[slot][n].pos.x = objPos[slot].x;
                lbl_1_bss_1294[slot][n].pos.y = objPos[slot].y;
                lbl_1_bss_1294[slot][n].pos.z = objPos[slot].z;
                if (lbl_1_data_4[owner] == 0) {
                    lbl_1_data_4[owner] = 1;
                }
            }
        }
        if (lbl_1_bss_144[1][9] == 3) {
            distGoal = sqrtf((a.pos.x - lbl_1_bss_2194[1].pos.x) * (a.pos.x - lbl_1_bss_2194[1].pos.x)
                + (a.pos.z - lbl_1_bss_2194[1].pos.z) * (a.pos.z - lbl_1_bss_2194[1].pos.z));
            if (400.0 >= fabs(a.pos.y - lbl_1_bss_2194[1].pos.y) && 200.0 > distGoal) {
                Hu3DModelPosSetV(lbl_1_bss_2C0E[slot][n], &lbl_1_bss_1294[slot][n].pos);
                Hu3DMotionTimeSet(lbl_1_bss_2C0E[slot][n], 0.0f);
                Hu3DModelAttrReset(lbl_1_bss_2C0E[slot][n], 1);
                Hu3DModelAttrReset(lbl_1_bss_2C0E[slot][n], HU3D_MOTATTR_PAUSE);
                Hu3DModelAttrSet(lbl_1_bss_2C80[slot][n], 1);
                lbl_1_bss_1294[slot][n].unk38 = 0;
                Hu3DModelObjPosGet(lbl_1_bss_2E24[slot], lbl_1_data_408[1], &objPos[slot]);
                lbl_1_bss_1294[slot][n].pos.x = objPos[slot].x;
                lbl_1_bss_1294[slot][n].pos.y = objPos[slot].y;
                lbl_1_bss_1294[slot][n].pos.z = objPos[slot].z;
                lbl_1_bss_1294[slot][n].unk4C = 0;
                lbl_1_data_7C[1]++;
                fn_1_2B1F8(0x757, lbl_1_bss_2194[1].pos, 2, 1);
            }
        }
    }
}

/* Obstacle idx of a team's set (team 0: lbl_1_bss_1CE4, else lbl_1_bss_1834
 * checks, see below) against character a: when a is within 80 in x of the
 * obstacle b and model lbl_1_bss_2C80[mdlRow][mdlCol] is shown, marks the
 * obstacle hit (unk24) and picks its push side (unk28) from the x order,
 * forced inward near the course edges (|x| >= 200). */
void fn_1_1583C(M775OBJ a, M775OBJ b, s32 idx, s32 team, s32 mdlRow, s32 mdlCol)
{
    if (80.0 > fabs(a.pos.x - b.pos.x)) {
        if (Hu3DModelAttrGet(lbl_1_bss_2C80[mdlRow][mdlCol]) != 1) { /* 1: display off */
            if (team == 0) {
                if (lbl_1_bss_1CE4[idx].unk4C == 0 && a.pos.x > b.pos.x) {
                    lbl_1_bss_1CE4[idx].unk28 = 0;
                    lbl_1_bss_1CE4[idx].unk24 = 1;
                } else if (lbl_1_bss_1CE4[idx].unk4C == 0 && a.pos.x <= b.pos.x) {
                    lbl_1_bss_1CE4[idx].unk28 = 1;
                    lbl_1_bss_1CE4[idx].unk24 = 1;
                }
                if (lbl_1_bss_1CE4[idx].pos.x <= -200.0f) {
                    lbl_1_bss_1CE4[idx].unk28 = 0;
                    lbl_1_bss_1CE4[idx].unk24 = 1;
                } else if (lbl_1_bss_1CE4[idx].pos.x >= 200.0f) {
                    lbl_1_bss_1CE4[idx].unk28 = 1;
                    lbl_1_bss_1CE4[idx].unk24 = 1;
                }
            } else {
                if (lbl_1_bss_1CE4[idx].unk4C == 0 && a.pos.x < b.pos.x) {
                    lbl_1_bss_1834[idx].unk28 = 0;
                    lbl_1_bss_1834[idx].unk24 = 1;
                } else if (lbl_1_bss_1CE4[idx].unk4C == 0 && a.pos.x >= b.pos.x) {
                    lbl_1_bss_1834[idx].unk28 = 1;
                    lbl_1_bss_1834[idx].unk24 = 1;
                }
                if (lbl_1_bss_1CE4[idx].pos.x <= -200.0f) {
                    lbl_1_bss_1CE4[idx].unk28 = 0;
                    lbl_1_bss_1CE4[idx].unk24 = 1;
                } else if (lbl_1_bss_1CE4[idx].pos.x >= 200.0f) {
                    lbl_1_bss_1CE4[idx].unk28 = 1;
                    lbl_1_bss_1CE4[idx].unk24 = 1;
                }
            }
        }
    }
}

/* Slot character idx (lbl_1_bss_1654[idx]) at a against object b
 * (lbl_1_bss_C04 entry): within 60 in x and lbl_1_bss_2508[idx] in z, the
 * character is pushed 60 sideways away from b (target x in
 * lbl_1_bss_74[idx].unk28, clamped to +-200, unk14 = 2 starts the push); near
 * the course edges it is pushed inward instead. */
void fn_1_15C18(M775OBJ a, M775OBJ b, s32 idx)
{
    if (60.0 > fabs(a.pos.x - b.pos.x)) {
        if (lbl_1_bss_2508[idx] > fabs(a.pos.z - b.pos.z)) {
            if (a.pos.x >= b.pos.x) {
                lbl_1_bss_1654[idx].unk28 = 0;
                lbl_1_bss_74[idx].unk28 = 60.0 + lbl_1_bss_1654[idx].pos.x;
                if (lbl_1_bss_74[idx].unk28 > 200.0f) {
                    lbl_1_bss_74[idx].unk28 = 200.0f;
                }
                lbl_1_bss_74[idx].unk14 = 2;
            } else {
                lbl_1_bss_1654[idx].unk28 = 1;
                lbl_1_bss_74[idx].unk28 = lbl_1_bss_1654[idx].pos.x - 60.0;
                if (lbl_1_bss_74[idx].unk28 < -200.0f) {
                    lbl_1_bss_74[idx].unk28 = -200.0f;
                }
                lbl_1_bss_74[idx].unk14 = 2;
            }
            if (-200.0 > a.pos.x - 80.0) {
                lbl_1_bss_1654[idx].unk28 = 0;
                lbl_1_bss_74[idx].unk28 = 60.0 + lbl_1_bss_1654[idx].pos.x;
                lbl_1_bss_74[idx].unk14 = 2;
            } else if (200.0 < 80.0 + a.pos.x) {
                lbl_1_bss_1654[idx].unk28 = 1;
                lbl_1_bss_74[idx].unk28 = lbl_1_bss_1654[idx].pos.x - 60.0;
                lbl_1_bss_74[idx].unk14 = 2;
            }
        }
    }
}

/* Slot character slot at a against the other team's object b
 * (lbl_1_bss_2194 entry): within 60 in x and 500 in z the character is pushed
 * 190 sideways away from b (clamped to +-200; near the edges it is put at the
 * inner edge) and lbl_1_data_144[slot] is set. */
void fn_1_15FAC(M775OBJ a, M775OBJ b, s32 slot)
{
    if (60.0 > fabs(a.pos.x - b.pos.x)) {
        if (500.0 > fabs(a.pos.z - b.pos.z)) {
            if (a.pos.x >= b.pos.x) {
                lbl_1_bss_1654[slot].unk28 = 0;
                lbl_1_bss_74[slot].unk28 = 190.0 + lbl_1_bss_1654[slot].pos.x;
                if (lbl_1_bss_74[slot].unk28 > 200.0) {
                    lbl_1_bss_74[slot].unk28 = 200.0f;
                }
                lbl_1_bss_74[slot].unk14 = 2;
                lbl_1_data_144[slot] = 1;
            } else {
                lbl_1_bss_1654[slot].unk28 = 1;
                lbl_1_bss_74[slot].unk28 = lbl_1_bss_1654[slot].pos.x - 190.0;
                if (lbl_1_bss_74[slot].unk28 < -200.0) {
                    lbl_1_bss_74[slot].unk28 = -200.0f;
                }
                lbl_1_bss_74[slot].unk14 = 2;
                lbl_1_data_144[slot] = 1;
            }
            if (-200.0 > a.pos.x - 80.0) {
                lbl_1_bss_1654[slot].unk28 = 0;
                lbl_1_bss_74[slot].unk28 = -200.0f;
                lbl_1_bss_74[slot].unk14 = 2;
                lbl_1_data_144[slot] = 1;
            } else if (200.0 < 80.0 + a.pos.x) {
                lbl_1_bss_1654[slot].unk28 = 1;
                lbl_1_bss_74[slot].unk28 = 200.0f;
                lbl_1_bss_74[slot].unk14 = 2;
                lbl_1_data_144[slot] = 1;
            }
        }
    }
}

/* Obstacle idx of a team (team 0: lbl_1_bss_1CE4 / models lbl_1_bss_2D96,
 * team 1: lbl_1_bss_1834 / lbl_1_bss_2D82): one frame of its wandering. The
 * caller passes a copy of the entry and stores the result back over it, so
 * writes to the global entry inside are overwritten by obj on return except
 * for fields obj does not change. Does nothing once fallen (unk54).
 * unk38 is the move state:
 *   0: pick a direction (unk28: 0 +x, 1 -x, 2 -z, 3 +z; random, turned away
 *      from teammates and the course edges / section ends), a distance index
 *      unk24 and a wait index unk64, remember the start position, go to 2.
 *   1: wait waitTbl[unk64] frames; on the first frame go back to the idle
 *      loop motion and, unless the head is already off (C04 / 754 unk4C),
 *      put the head model at the "g068m3-head" hook and mark it dropped.
 *   2+: walk stepTbl[unk50] per frame in direction unk28 until distTbl[unk24]
 *      from the start, then go to 1. Walking toward another obstacle within
 *      220 x 180 picks the first free direction instead (2620 / 2670 /
 *      25D0 / 2580 [team][idx] mark blocked +x / -x / -z / +z); all four
 *      blocked goes to 1. Carried items (lbl_1_bss_1294) of the team's
 *      characters are hit-tested with fn_1_1583C. Clamped to |x| <= 230 and
 *      the current section's z range. unk48 != 0 skips the walk but not the
 *      hit test and clamps. */
M775OBJ fn_1_1633C(M775OBJ obj, s32 idx, s32 team)
{
    s32 unusedA[4] = { 1, 0, 3, 2 };
    s32 waitTbl[4] = { 40, 40, 50, 50 };
    s32 stepTbl[2] = { 16, 24 };
    s32 unusedB[2] = { 1, 0 };
    f32 distTbl[4] = { 50.0f, 200.0f, 300.0f, 400.0f };
    s32 i;
    s32 j;
    s32 k;
    s32 l;
    Vec hookPos[2][10];

    if (obj.unk54 == 0) {
        if (obj.unk38 == 0) {
            lbl_1_bss_2620[team][idx] = 0;
            lbl_1_bss_2670[team][idx] = 0;
            lbl_1_bss_25D0[team][idx] = 0;
            lbl_1_bss_2580[team][idx] = 0;
            obj.unk28 = frandmod(4);
            if (team == 0) {
                for (i = 0; i < lbl_1_bss_144[0][1]; i++) {
                    if (obj.unk28 == 1 && obj.pos.x <= -50.0 && obj.pos.x >= lbl_1_bss_1CE4[i].pos.x) {
                        obj.unk28 = 0;
                    } else if (obj.unk28 == 0 && obj.pos.x >= 50.0 && obj.pos.x <= lbl_1_bss_1CE4[i].pos.x) {
                        obj.unk28 = 1;
                    }
                }
            } else {
                for (i = 0; i < lbl_1_bss_144[1][2]; i++) {
                    if (obj.unk28 == 1 && obj.pos.x <= -50.0 && obj.pos.x >= lbl_1_bss_1834[i].pos.x) {
                        obj.unk28 = 0;
                    } else if (obj.unk28 == 0 && obj.pos.x >= 50.0 && obj.pos.x <= lbl_1_bss_1834[i].pos.x) {
                        obj.unk28 = 1;
                    }
                }
            }
            obj.unk24 = frandmod(4);
            obj.unk64 = frandmod(3);
            obj.unkC = obj.pos.x;
            obj.unk10 = obj.pos.y;
            obj.unk14 = obj.pos.z;
            obj.unk38 = 2;
            if (80.0 >= fabs(-250.0 - obj.pos.x)) {
                obj.unk28 = 0;
            } else {
                if (80.0 >= fabs(250.0 - obj.pos.x)) {
                    obj.unk28 = 1;
                } else {
                    if (80.0 >= fabs(lbl_1_data_2A4[lbl_1_bss_144[team][9]] - obj.pos.z)) {
                        obj.unk28 = 3;
                    } else {
                        if (80.0 >= fabs(lbl_1_data_2BC[lbl_1_bss_144[team][9]] - obj.pos.z)) {
                            obj.unk28 = 2;
                        }
                    }
                }
            }
        } else if (obj.unk38 == 1) {
            if (obj.unk3C == 0) {
                if (team == 0) {
                    lbl_1_bss_29F8[idx][1] = 0;
                    Hu3DMotionShiftSet(lbl_1_bss_2D96[idx], lbl_1_bss_2C2E[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                    Hu3DMotionSpeedSet(lbl_1_bss_2D96[idx], 1.0f);
                    if (lbl_1_bss_C04[idx].unk4C == 0) {
                        Hu3DModelObjPosGet(lbl_1_bss_2D96[idx], lbl_1_data_424[0], &hookPos[0][idx]);
                        lbl_1_bss_C04[idx].pos.x = hookPos[0][idx].x;
                        lbl_1_bss_C04[idx].pos.y = 0.0f;
                        lbl_1_bss_C04[idx].pos.z = hookPos[0][idx].z;
                        Hu3DModelPosSet(lbl_1_bss_2D2A[idx][0], lbl_1_bss_C04[idx].pos.x, lbl_1_bss_C04[idx].pos.y,
                                        lbl_1_bss_C04[idx].pos.z);
                        lbl_1_bss_C04[idx].unk38 = 1;
                        lbl_1_bss_C04[idx].unk4C = 1;
                        lbl_1_bss_1CE4[idx].unk4C = 1;
                        obj.unk4C = 1;
                        lbl_1_bss_1CE4[idx].unk2C = 0;
                        lbl_1_bss_29F8[idx][2] = 0;
                        lbl_1_bss_2348[0][idx] = 30.0f;
                    }
                } else {
                    lbl_1_bss_28CC[idx][1] = 0;
                    Hu3DMotionShiftSet(lbl_1_bss_2D82[idx], lbl_1_bss_2C2E[5], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                    Hu3DMotionSpeedSet(lbl_1_bss_2D82[idx], 1.0f);
                    if (lbl_1_bss_754[idx].unk4C == 0) {
                        Hu3DModelObjPosGet(lbl_1_bss_2D82[idx], lbl_1_data_424[0], &hookPos[1][idx]);
                        lbl_1_bss_754[idx].pos.x = hookPos[1][idx].x;
                        lbl_1_bss_754[idx].pos.y = 0.0f;
                        lbl_1_bss_754[idx].pos.z = hookPos[1][idx].z;
                        Hu3DModelPosSet(lbl_1_bss_2CDA[idx][0], lbl_1_bss_754[idx].pos.x, lbl_1_bss_754[idx].pos.y,
                                        lbl_1_bss_754[idx].pos.z);
                        lbl_1_bss_754[idx].unk38 = 1;
                        lbl_1_bss_754[idx].unk4C = 1;
                        lbl_1_bss_1834[idx].unk4C = 1;
                        obj.unk4C = 1;
                        lbl_1_bss_1834[idx].unk2C = 0;
                        lbl_1_bss_28CC[idx][2] = 0;
                        lbl_1_bss_2348[1][idx] = 30.0f;
                    }
                }
                obj.unk3C++;
            }
            if (waitTbl[obj.unk64] > obj.unk3C) {
                obj.unk3C++;
                if (team == 0) {
                    lbl_1_bss_1CE4[idx].unk3C++;
                } else {
                    lbl_1_bss_1834[idx].unk3C++;
                }
            } else {
                obj.unk38 = 0;
                obj.unk3C = 0;
                if (team == 0) {
                    lbl_1_bss_1CE4[idx].unk38 = 0;
                } else {
                    lbl_1_bss_1834[idx].unk38 = 0;
                }
            }
        } else {
            if (obj.unk48 == 0) {
                if (lbl_1_bss_29F8[idx][1] != 1 && team == 0) {
                    Hu3DMotionSet(lbl_1_bss_2D96[idx], lbl_1_bss_2C2E[1]);
                    Hu3DMotionSpeedSet(lbl_1_bss_2D96[idx], 1.5f);
                    Hu3DModelAttrSet(lbl_1_bss_2D96[idx], HU3D_MOTATTR_LOOP);
                    lbl_1_bss_29F8[idx][1] = 1;
                    lbl_1_bss_2994[0][idx] = 1;
                } else if (lbl_1_bss_28CC[idx][1] != 1 && team == 1) {
                    Hu3DMotionSet(lbl_1_bss_2D82[idx], lbl_1_bss_2C2E[6]);
                    Hu3DMotionSpeedSet(lbl_1_bss_2D82[idx], 1.5f);
                    Hu3DModelAttrSet(lbl_1_bss_2D82[idx], HU3D_MOTATTR_LOOP);
                    lbl_1_bss_28CC[idx][1] = 1;
                    lbl_1_bss_2994[1][idx] = 1;
                }
                if (obj.unk28 == 0) {
                    if (distTbl[obj.unk24] > fabs(obj.pos.x - obj.unkC)) {
                        obj.pos.x += stepTbl[obj.unk50];
                    } else {
                        obj.unk38 = 1;
                        if (team == 0) {
                            lbl_1_bss_1CE4[idx].unk38 = 1;
                        } else {
                            lbl_1_bss_1834[idx].unk38 = 1;
                        }
                    }
                    for (j = 0; j < lbl_1_data_5C[team]; j++) {
                        if (idx != j) {
                            if (team == 0 && 40.0 + obj.pos.x >= lbl_1_bss_1CE4[j].pos.x && lbl_1_bss_1CE4[j].unk54 == 0) {
                                obj.unk28 = 3;
                            } else if (team == 1 && 40.0 + obj.pos.x >= lbl_1_bss_1834[j].pos.x
                                       && lbl_1_bss_1834[j].unk54 == 0) {
                                obj.unk28 = 3;
                            }
                        }
                    }
                } else if (obj.unk28 == 1) {
                    if (distTbl[obj.unk24] > fabs(obj.pos.x - obj.unkC)) {
                        obj.pos.x -= stepTbl[obj.unk50];
                    } else {
                        obj.unk38 = 1;
                        if (team == 0) {
                            lbl_1_bss_1CE4[idx].unk38 = 1;
                        } else {
                            lbl_1_bss_1834[idx].unk38 = 1;
                        }
                    }
                    for (j = 0; j < lbl_1_data_5C[team]; j++) {
                        if (idx != j) {
                            if (team == 0 && obj.pos.x - 40.0 <= lbl_1_bss_1CE4[j].pos.x && lbl_1_bss_1CE4[j].unk54 == 0) {
                                obj.unk28 = 3;
                            } else if (team == 1 && obj.pos.x - 40.0 <= lbl_1_bss_1834[j].pos.x
                                       && lbl_1_bss_1834[j].unk54 == 0) {
                                obj.unk28 = 3;
                            }
                        }
                    }
                } else if (obj.unk28 == 2) {
                    if (distTbl[obj.unk24] > fabs(obj.pos.z - obj.unk14)) {
                        obj.pos.z -= stepTbl[obj.unk50];
                    } else {
                        obj.unk38 = 1;
                        if (team == 0) {
                            lbl_1_bss_1CE4[idx].unk38 = 1;
                        } else {
                            lbl_1_bss_1834[idx].unk38 = 1;
                        }
                    }
                } else if (obj.unk28 == 3) {
                    if (distTbl[obj.unk24] > fabs(obj.pos.z - obj.unk14)) {
                        obj.pos.z += stepTbl[obj.unk50];
                    } else {
                        obj.unk38 = 1;
                        if (team == 0) {
                            lbl_1_bss_1CE4[idx].unk38 = 1;
                        } else {
                            lbl_1_bss_1834[idx].unk38 = 1;
                        }
                    }
                }
                if (team == 0) {
                    for (j = 0; j < lbl_1_data_5C[team]; j++) {
                        if (idx != j) {
                            if (180.0 >= fabs(obj.pos.z - lbl_1_bss_1CE4[j].pos.z)) {
                                if (220.0 >= fabs(obj.pos.x - lbl_1_bss_1CE4[j].pos.x)) {
                                    lbl_1_bss_2578[0] = 1;
                                    if (obj.pos.x < lbl_1_bss_1CE4[j].pos.x) {
                                        if (220.0 >= fabs(obj.pos.x - lbl_1_bss_1CE4[j].pos.x)) {
                                            lbl_1_bss_2670[team][idx] = 1;
                                        }
                                        if (obj.pos.x < -200.0f) {
                                            lbl_1_bss_2670[team][idx] = 1;
                                        }
                                    }
                                    if (obj.pos.x > lbl_1_bss_1CE4[j].pos.x) {
                                        if (220.0 >= fabs(obj.pos.x - lbl_1_bss_1CE4[j].pos.x)) {
                                            lbl_1_bss_2620[team][idx] = 1;
                                        }
                                        if (obj.pos.x > 200.0f) {
                                            lbl_1_bss_2620[team][idx] = 1;
                                        }
                                    }
                                    if (160.0 >= fabs(obj.pos.x - lbl_1_bss_1CE4[j].pos.x) && obj.pos.z < lbl_1_bss_1CE4[j].pos.z) {
                                        if (180.0 >= fabs(obj.pos.z - lbl_1_bss_1CE4[j].pos.z)) {
                                            lbl_1_bss_2580[team][idx] = 1;
                                        }
                                    }
                                    if (160.0 >= fabs(obj.pos.x - lbl_1_bss_1CE4[j].pos.x) && obj.pos.z > lbl_1_bss_1CE4[j].pos.z) {
                                        if (180.0 >= fabs(obj.pos.z - lbl_1_bss_1CE4[j].pos.z)) {
                                            lbl_1_bss_25D0[team][idx] = 1;
                                        }
                                    }
                                }
                            }
                        }
                    }
                    if (lbl_1_bss_2578[0] == 1) {
                        if (lbl_1_bss_2620[team][idx] == 0) {
                            obj.unk28 = 1;
                        } else if (lbl_1_bss_2670[team][idx] == 0) {
                            obj.unk28 = 0;
                        } else if (lbl_1_bss_25D0[team][idx] == 0) {
                            obj.unk28 = 2;
                        } else if (lbl_1_bss_2580[team][idx] == 0) {
                            obj.unk28 = 3;
                        } else {
                            obj.unk38 = 1;
                            lbl_1_bss_1CE4[idx].unk38 = 1;
                        }
                        lbl_1_bss_2578[0] = 0;
                    }
                } else {
                    for (j = 0; j < lbl_1_data_5C[team]; j++) {
                        if (idx != j) {
                            if (180.0 >= fabs(obj.pos.z - lbl_1_bss_1834[j].pos.z)) {
                                if (220.0 >= fabs(obj.pos.x - lbl_1_bss_1834[j].pos.x)) {
                                    lbl_1_bss_2578[1] = 1;
                                    if (obj.pos.x < lbl_1_bss_1834[j].pos.x) {
                                        if (220.0 >= fabs(obj.pos.x - lbl_1_bss_1834[j].pos.x)) {
                                            lbl_1_bss_2670[team][idx] = 1;
                                        }
                                        if (obj.pos.x < -200.0f) {
                                            lbl_1_bss_2670[team][idx] = 1;
                                        }
                                    }
                                    if (obj.pos.x > lbl_1_bss_1834[j].pos.x) {
                                        if (220.0 >= fabs(obj.pos.x - lbl_1_bss_1834[j].pos.x)) {
                                            lbl_1_bss_2620[team][idx] = 1;
                                        }
                                        if (obj.pos.x > 200.0f) {
                                            lbl_1_bss_2620[team][idx] = 1;
                                        }
                                    }
                                    /* The team 1 half tests z order first and
                                     * uses 180 (not 160) for the x gap. */
                                    if (obj.pos.z < lbl_1_bss_1834[j].pos.z) {
                                        if (180.0 >= fabs(obj.pos.x - lbl_1_bss_1834[j].pos.x)) {
                                            if (180.0 >= fabs(obj.pos.z - lbl_1_bss_1834[j].pos.z)) {
                                                lbl_1_bss_2580[team][idx] = 1;
                                            }
                                        }
                                    }
                                    if (obj.pos.z > lbl_1_bss_1834[j].pos.z) {
                                        if (180.0 >= fabs(obj.pos.x - lbl_1_bss_1834[j].pos.x)) {
                                            if (180.0 >= fabs(obj.pos.z - lbl_1_bss_1834[j].pos.z)) {
                                                lbl_1_bss_25D0[team][idx] = 1;
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                    if (lbl_1_bss_2578[1] == 1) {
                        if (lbl_1_bss_2620[team][idx] == 0) {
                            obj.unk28 = 1;
                        } else if (lbl_1_bss_2670[team][idx] == 0) {
                            obj.unk28 = 0;
                        } else if (lbl_1_bss_25D0[team][idx] == 0) {
                            obj.unk28 = 2;
                        } else if (lbl_1_bss_2580[team][idx] == 0) {
                            obj.unk28 = 3;
                        } else {
                            obj.unk38 = 1;
                            lbl_1_bss_1834[idx].unk38 = 1;
                        }
                        lbl_1_bss_2578[1] = 0;
                    }
                }
            }
            for (k = 0; k < 4; k++) {
                for (l = 0; l < 2; l++) {
                    if (team == 0 && k < 2 && lbl_1_bss_1294[k][l].unk38 == 1) {
                        fn_1_1583C(obj, lbl_1_bss_1294[k][l], idx, 0, k, l);
                    } else if (team == 1 && k >= 2 && lbl_1_bss_1294[k][l].unk38 == 1) {
                        fn_1_1583C(obj, lbl_1_bss_1294[k][l], idx, 1, k, l);
                    }
                }
            }
            if (obj.pos.x > 230.0) {
                obj.pos.x = 230.0f;
                obj.unk38 = 1;
                if (team == 0) {
                    lbl_1_bss_1CE4[idx].unk38 = 1;
                } else {
                    lbl_1_bss_1834[idx].unk38 = 1;
                }
            }
            if (obj.pos.x < -230.0) {
                obj.pos.x = -230.0f;
                obj.unk38 = 1;
                if (team == 0) {
                    lbl_1_bss_1CE4[idx].unk38 = 1;
                } else {
                    lbl_1_bss_1834[idx].unk38 = 1;
                }
            }
            if (obj.pos.z < 5.0f + lbl_1_data_2A4[lbl_1_bss_144[team][9]]) {
                obj.pos.z = lbl_1_data_2A4[lbl_1_bss_144[team][9]];
                obj.unk38 = 1;
                if (team == 0) {
                    lbl_1_bss_1CE4[idx].unk38 = 1;
                } else {
                    lbl_1_bss_1834[idx].unk38 = 1;
                }
            }
            if (obj.pos.z > lbl_1_data_2BC[lbl_1_bss_144[team][9]]) {
                obj.pos.z = lbl_1_data_2BC[lbl_1_bss_144[team][9]];
                obj.unk38 = 1;
                if (team == 0) {
                    lbl_1_bss_1CE4[idx].unk38 = 1;
                } else {
                    lbl_1_bss_1834[idx].unk38 = 1;
                }
            }
        }
    }
    return obj;
}

/* Team 0 obstacle set-up for the next section (called by fn_1_1A4DC at
 * frame 170 of a section change, before bss_144[0][0] / [0][9] advance, so
 * "next" = [0][9] + 1 and the next set's count = bss_144[0][2 + [0][0]]).
 * The params (team 0, that count) are ignored; everything is re-read.
 * Next section 1: obstacles 1-2 become big (1.4) bss_2BE4 links, unk70 = 2.
 * Next section 2: 1-2 become normal bss_2BE6 links (unk70 = 0) and 0, 5, 6
 * big bss_2BE4 links (unk70 = 2). Sections other than 3 place 0-2 fixed and
 * the rest of the set in a -200 / 0 / 200 x pattern 400 behind the section
 * start (data_28C); unused entries are parked at (1000, -500, 1000).
 * Section 3 puts the whole set in two columns (x -100 / 100) on camera 0.
 * Then every obstacle is reset (state, item on it, motion, TP level) and the
 * used ones are placed at their new positions (only 0-2 get attr bit 1
 * cleared here). */
void fn_1_1830C(s32 team, s32 count)
{
    s32 i;
    s32 j;
    s32 k;

    if (lbl_1_bss_144[0][9] + 1 == 1) {
        lbl_1_bss_2D96[1] = Hu3DModelLink(lbl_1_bss_2BE4);
        lbl_1_bss_2D96[2] = Hu3DModelLink(lbl_1_bss_2BE4);
        Hu3DModelScaleSet(lbl_1_bss_2D96[1], 1.4f, 1.4f, 1.4f);
        Hu3DModelScaleSet(lbl_1_bss_2D96[2], 1.4f, 1.4f, 1.4f);
        Hu3DModelCameraSet(lbl_1_bss_2D96[1], 1);
        Hu3DModelCameraSet(lbl_1_bss_2D96[2], 1);
        lbl_1_bss_1CE4[1].unk70 = 2;
        lbl_1_bss_1CE4[2].unk70 = 2;
    } else if (lbl_1_bss_144[0][9] + 1 == 2) {
        lbl_1_bss_2D96[1] = Hu3DModelLink(lbl_1_bss_2BE6[0]);
        lbl_1_bss_2D96[2] = Hu3DModelLink(lbl_1_bss_2BE6[0]);
        Hu3DModelScaleSet(lbl_1_bss_2D96[1], 1.0f, 1.0f, 1.0f);
        Hu3DModelScaleSet(lbl_1_bss_2D96[2], 1.0f, 1.0f, 1.0f);
        Hu3DModelCameraSet(lbl_1_bss_2D96[1], 1);
        Hu3DModelCameraSet(lbl_1_bss_2D96[2], 1);
        lbl_1_bss_1CE4[1].unk70 = 0;
        lbl_1_bss_1CE4[2].unk70 = 0;
        lbl_1_bss_2D96[0] = Hu3DModelLink(lbl_1_bss_2BE4);
        lbl_1_bss_2D96[5] = Hu3DModelLink(lbl_1_bss_2BE4);
        lbl_1_bss_2D96[6] = Hu3DModelLink(lbl_1_bss_2BE4);
        Hu3DModelScaleSet(lbl_1_bss_2D96[0], 1.4f, 1.4f, 1.4f);
        Hu3DModelScaleSet(lbl_1_bss_2D96[5], 1.4f, 1.4f, 1.4f);
        Hu3DModelScaleSet(lbl_1_bss_2D96[6], 1.4f, 1.4f, 1.4f);
        Hu3DModelCameraSet(lbl_1_bss_2D96[0], 1);
        Hu3DModelCameraSet(lbl_1_bss_2D96[5], 1);
        Hu3DModelCameraSet(lbl_1_bss_2D96[6], 1);
        lbl_1_bss_1CE4[0].unk70 = 2;
        lbl_1_bss_1CE4[5].unk70 = 2;
        lbl_1_bss_1CE4[6].unk70 = 2;
    }
    if (lbl_1_bss_144[0][9] + 1 != 3) {
        lbl_1_bss_1CE4[0].pos.x = 100.0f;
        lbl_1_bss_1CE4[0].pos.y = 1200.0f;
        lbl_1_bss_1CE4[0].pos.z = -100.0 + lbl_1_data_28C[lbl_1_bss_144[0][9] + 1];
        lbl_1_bss_1CE4[1].pos.x = -100.0f;
        lbl_1_bss_1CE4[1].pos.y = 1200.0f;
        lbl_1_bss_1CE4[1].pos.z = 50.0 + lbl_1_data_28C[lbl_1_bss_144[0][9] + 1];
        lbl_1_bss_1CE4[2].pos.x = 0.0f;
        lbl_1_bss_1CE4[2].pos.y = 1200.0f;
        lbl_1_bss_1CE4[2].pos.z = -300.0 + lbl_1_data_28C[lbl_1_bss_144[0][9] + 1];
        lbl_1_bss_1CE4[0].unk50 = 0;
        lbl_1_bss_1CE4[1].unk50 = 1;
        lbl_1_bss_1CE4[2].unk50 = 0;
        for (j = 3; j < (&lbl_1_bss_144[0][1])[lbl_1_bss_144[0][0] + 1]; j++) {
            if (j % 2 == 0) {
                lbl_1_bss_1CE4[j].pos.x = -200.0f;
                lbl_1_bss_1CE4[j].pos.y = 1000.0f;
                lbl_1_bss_1CE4[j].pos.z = -400.0 + lbl_1_data_28C[lbl_1_bss_144[0][9] + 1];
            } else if (j % 3 == 0) {
                lbl_1_bss_1CE4[j].pos.x = 0.0f;
                lbl_1_bss_1CE4[j].pos.y = 1000.0f;
                lbl_1_bss_1CE4[j].pos.z = -400.0 + lbl_1_data_28C[lbl_1_bss_144[0][9] + 1];
            } else {
                lbl_1_bss_1CE4[j].pos.x = 200.0f;
                lbl_1_bss_1CE4[j].pos.y = 1000.0f;
                lbl_1_bss_1CE4[j].pos.z = -400.0 + lbl_1_data_28C[lbl_1_bss_144[0][9] + 1];
            }
        }
        for (j = (&lbl_1_bss_144[0][1])[lbl_1_bss_144[0][0] + 1]; j < 10; j++) {
            lbl_1_bss_1CE4[j].pos.x = 1000.0f;
            lbl_1_bss_1CE4[j].pos.y = -500.0f;
            lbl_1_bss_1CE4[j].pos.z = 1000.0f;
        }
    } else {
        for (j = 0; j < (&lbl_1_bss_144[0][1])[lbl_1_bss_144[0][0] + 1]; j++) {
            if (j % 2 == 0) {
                lbl_1_bss_1CE4[j].pos.x = -100.0f;
                lbl_1_bss_1CE4[j].pos.y = 1000.0f;
                lbl_1_bss_1CE4[j].pos.z = -400.0 + lbl_1_data_28C[lbl_1_bss_144[0][9] + 1];
            } else {
                lbl_1_bss_1CE4[j].pos.x = 100.0f;
                lbl_1_bss_1CE4[j].pos.y = 1000.0f;
                lbl_1_bss_1CE4[j].pos.z = -400.0 + lbl_1_data_28C[lbl_1_bss_144[0][9] + 1];
            }
            Hu3DModelCameraSet(lbl_1_bss_2D96[j], 0);
        }
    }
    for (i = 0; i < 10; i++) {
        lbl_1_bss_1CE4[i].unk40 = 0;
        lbl_1_bss_1CE4[i].unk38 = 1;
        lbl_1_bss_1CE4[i].unk4C = 0;
        lbl_1_bss_C04[i].pos.x = lbl_1_bss_1CE4[i].pos.x;
        lbl_1_bss_C04[i].pos.y = lbl_1_bss_1CE4[i].pos.y;
        lbl_1_bss_C04[i].pos.z = lbl_1_bss_1CE4[i].pos.z;
        lbl_1_bss_C04[i].unk38 = 0;
        lbl_1_bss_C04[i].unk4C = 0;
        lbl_1_bss_2348[0][i] = 30.0f;
        lbl_1_bss_2778[0][i] = 0;
        lbl_1_bss_C04[i].unk68 = 0;
        lbl_1_bss_2994[0][i] = 0;
        lbl_1_bss_1CE4[i].unk3C = 10;
        lbl_1_bss_1CE4[i].unk28 = 0;
        lbl_1_bss_1CE4[i].unk2C = 0;
        lbl_1_bss_26C0[0][i] = 0;
        lbl_1_bss_2550[i] = 0;
        lbl_1_bss_1CE4[i].unk54 = 0;
        lbl_1_data_1AC[i] = 1.0f;
        Hu3DModelTPLvlSet(lbl_1_bss_2D2A[i][0], lbl_1_data_1AC[i]);
        Hu3DMotionSet(lbl_1_bss_2D96[i], lbl_1_bss_2C2E[3]);
        Hu3DModelAttrSet(lbl_1_bss_2D96[i], 0x40000002);
        Hu3DModelAttrSet(lbl_1_bss_2D2A[i][0], 1);
        if (i < (&lbl_1_bss_144[0][1])[lbl_1_bss_144[0][0] + 1]) {
            if (i < 3) {
                Hu3DModelAttrReset(lbl_1_bss_2D96[i], 1);
            }
            Hu3DModelPosSet(lbl_1_bss_2D96[i], lbl_1_bss_1CE4[i].pos.x, lbl_1_bss_1CE4[i].pos.y, lbl_1_bss_1CE4[i].pos.z);
            Hu3DModelPosSet(lbl_1_bss_2BCC[i], lbl_1_bss_1CE4[i].pos.x, lbl_1_bss_1CE4[i].pos.y, lbl_1_bss_1CE4[i].pos.z);
            Hu3DModelPosSet(lbl_1_bss_2D2A[i][0], lbl_1_bss_C04[i].pos.x, lbl_1_bss_C04[i].pos.y, lbl_1_bss_C04[i].pos.z);
        }
        for (k = 0; k < 5; k++) {
            lbl_1_bss_29F8[i][k] = 0;
        }
    }
}

/* Team 1 twin of fn_1_1830C (called with team 1): same flow on the team 1 arrays (2D82, 1834,
 * 754, 2CDA, 2BB8, 2528, 26C0[10..], 28CC, data_1D4, motion 2C2E[8]) with camera 2 instead of 1. */
void fn_1_190B8(s32 team, s32 count)
{
    s32 i;
    s32 j;
    s32 k;

    if (lbl_1_bss_144[1][9] + 1 == 1) {
        lbl_1_bss_2D82[1] = Hu3DModelLink(lbl_1_bss_2BE4);
        lbl_1_bss_2D82[2] = Hu3DModelLink(lbl_1_bss_2BE4);
        Hu3DModelScaleSet(lbl_1_bss_2D82[1], 1.4f, 1.4f, 1.4f);
        Hu3DModelScaleSet(lbl_1_bss_2D82[2], 1.4f, 1.4f, 1.4f);
        Hu3DModelCameraSet(lbl_1_bss_2D82[1], 2);
        Hu3DModelCameraSet(lbl_1_bss_2D82[2], 2);
        lbl_1_bss_1834[1].unk70 = 2;
        lbl_1_bss_1834[2].unk70 = 2;
    } else if (lbl_1_bss_144[1][9] + 1 == 2) {
        lbl_1_bss_2D82[1] = Hu3DModelLink(lbl_1_bss_2BE6[0]);
        lbl_1_bss_2D82[2] = Hu3DModelLink(lbl_1_bss_2BE6[0]);
        Hu3DModelScaleSet(lbl_1_bss_2D82[1], 1.0f, 1.0f, 1.0f);
        Hu3DModelScaleSet(lbl_1_bss_2D82[2], 1.0f, 1.0f, 1.0f);
        Hu3DModelCameraSet(lbl_1_bss_2D82[1], 2);
        Hu3DModelCameraSet(lbl_1_bss_2D82[2], 2);
        lbl_1_bss_1834[1].unk70 = 0;
        lbl_1_bss_1834[2].unk70 = 0;
        lbl_1_bss_2D82[0] = Hu3DModelLink(lbl_1_bss_2BE4);
        lbl_1_bss_2D82[5] = Hu3DModelLink(lbl_1_bss_2BE4);
        lbl_1_bss_2D82[6] = Hu3DModelLink(lbl_1_bss_2BE4);
        Hu3DModelScaleSet(lbl_1_bss_2D82[0], 1.4f, 1.4f, 1.4f);
        Hu3DModelScaleSet(lbl_1_bss_2D82[5], 1.4f, 1.4f, 1.4f);
        Hu3DModelScaleSet(lbl_1_bss_2D82[6], 1.4f, 1.4f, 1.4f);
        Hu3DModelCameraSet(lbl_1_bss_2D82[0], 2);
        Hu3DModelCameraSet(lbl_1_bss_2D82[5], 2);
        Hu3DModelCameraSet(lbl_1_bss_2D82[6], 2);
        lbl_1_bss_1834[0].unk70 = 2;
        lbl_1_bss_1834[5].unk70 = 2;
        lbl_1_bss_1834[6].unk70 = 2;
    }
    if (lbl_1_bss_144[1][9] + 1 != 3) {
        lbl_1_bss_1834[0].pos.x = 100.0f;
        lbl_1_bss_1834[0].pos.y = 1200.0f;
        lbl_1_bss_1834[0].pos.z = -100.0 + lbl_1_data_28C[lbl_1_bss_144[1][9] + 1];
        lbl_1_bss_1834[1].pos.x = -100.0f;
        lbl_1_bss_1834[1].pos.y = 1200.0f;
        lbl_1_bss_1834[1].pos.z = 50.0 + lbl_1_data_28C[lbl_1_bss_144[1][9] + 1];
        lbl_1_bss_1834[2].pos.x = 0.0f;
        lbl_1_bss_1834[2].pos.y = 1200.0f;
        lbl_1_bss_1834[2].pos.z = -300.0 + lbl_1_data_28C[lbl_1_bss_144[1][9] + 1];
        lbl_1_bss_1834[0].unk50 = 0;
        lbl_1_bss_1834[1].unk50 = 1;
        lbl_1_bss_1834[2].unk50 = 0;
        for (j = 3; j < (&lbl_1_bss_144[1][1])[lbl_1_bss_144[1][0] + 1]; j++) {
            if (j % 2 == 0) {
                lbl_1_bss_1834[j].pos.x = -200.0f;
                lbl_1_bss_1834[j].pos.y = 1000.0f;
                lbl_1_bss_1834[j].pos.z = -400.0 + lbl_1_data_28C[lbl_1_bss_144[1][9] + 1];
            } else if (j % 3 == 0) {
                lbl_1_bss_1834[j].pos.x = 0.0f;
                lbl_1_bss_1834[j].pos.y = 1000.0f;
                lbl_1_bss_1834[j].pos.z = -400.0 + lbl_1_data_28C[lbl_1_bss_144[1][9] + 1];
            } else {
                lbl_1_bss_1834[j].pos.x = 200.0f;
                lbl_1_bss_1834[j].pos.y = 1000.0f;
                lbl_1_bss_1834[j].pos.z = -400.0 + lbl_1_data_28C[lbl_1_bss_144[1][9] + 1];
            }
        }
        for (j = (&lbl_1_bss_144[team][1])[lbl_1_bss_144[team][0] + 1]; j < 10; j++) {
            lbl_1_bss_1834[j].pos.x = 1000.0f;
            lbl_1_bss_1834[j].pos.y = -500.0f;
            lbl_1_bss_1834[j].pos.z = -1000.0f;
        }
    } else {
        for (j = 0; j < (&lbl_1_bss_144[team][1])[lbl_1_bss_144[team][0] + 1]; j++) {
            if (j % 2 == 0) {
                lbl_1_bss_1834[j].pos.x = -100.0f;
                lbl_1_bss_1834[j].pos.y = 0.0f;
                lbl_1_bss_1834[j].pos.z = -400.0 + lbl_1_data_28C[lbl_1_bss_144[1][9] + 1];
            } else {
                lbl_1_bss_1834[j].pos.x = 100.0f;
                lbl_1_bss_1834[j].pos.y = 0.0f;
                lbl_1_bss_1834[j].pos.z = -400.0 + lbl_1_data_28C[lbl_1_bss_144[1][9] + 1];
            }
            Hu3DModelCameraSet(lbl_1_bss_2D82[j], 0);
        }
    }
    for (i = 0; i < 10; i++) {
        lbl_1_bss_1834[i].unk40 = 0;
        lbl_1_bss_1834[i].unk38 = 1;
        lbl_1_bss_1834[i].unk4C = 0;
        lbl_1_bss_754[i].pos.x = lbl_1_bss_1834[i].pos.x;
        lbl_1_bss_754[i].pos.y = lbl_1_bss_1834[i].pos.y;
        lbl_1_bss_754[i].pos.z = lbl_1_bss_1834[i].pos.z;
        lbl_1_bss_754[i].unk38 = 0;
        lbl_1_bss_754[i].unk4C = 0;
        lbl_1_bss_2348[1][i] = 30.0f;
        lbl_1_bss_2778[1][i] = 0;
        lbl_1_bss_754[i].unk68 = 0;
        lbl_1_bss_2994[1][i] = 0;
        lbl_1_bss_1834[i].unk3C = 10;
        lbl_1_bss_1834[i].unk28 = 0;
        lbl_1_bss_1834[i].unk2C = 0;
        lbl_1_bss_26C0[1][i] = 0;
        lbl_1_bss_2528[i] = 0;
        lbl_1_data_1D4[i] = 1.0f;
        lbl_1_bss_1834[i].unk54 = 0;
        Hu3DModelTPLvlSet(lbl_1_bss_2CDA[i][0], lbl_1_data_1D4[i]);
        Hu3DMotionSet(lbl_1_bss_2D82[i], lbl_1_bss_2C2E[8]);
        Hu3DModelAttrSet(lbl_1_bss_2D82[i], 0x40000002);
        Hu3DModelAttrSet(lbl_1_bss_2CDA[i][0], 1);
        if (i < (&lbl_1_bss_144[team][1])[lbl_1_bss_144[team][0] + 1]) {
            if (i < 3) {
                Hu3DModelAttrReset(lbl_1_bss_2D82[i], 1);
            }
            Hu3DModelPosSet(lbl_1_bss_2D82[i], lbl_1_bss_1834[i].pos.x, lbl_1_bss_1834[i].pos.y, lbl_1_bss_1834[i].pos.z);
            Hu3DModelPosSet(lbl_1_bss_2BB8[i], lbl_1_bss_1834[i].pos.x, lbl_1_bss_1834[i].pos.y, lbl_1_bss_1834[i].pos.z);
            Hu3DModelPosSet(lbl_1_bss_2CDA[i][0], lbl_1_bss_754[i].pos.x, lbl_1_bss_754[i].pos.y, lbl_1_bss_754[i].pos.z);
        }
        for (k = 0; k < 5; k++) {
            lbl_1_bss_28CC[i][k] = 0;
        }
    }
}

/* Rolling item idx of team (a = copy of lbl_1_bss_C04 / 754[idx]; called by
 * fn_1_7D48 while lbl_1_bss_2B54[team][idx] == 1): moves it 8 units +z per
 * frame and, unless lbl_1_data_FC[team] is set, runs its collisions
 * (fn_1_12754). Past 80 behind the section's back edge (bss_194[team][3]) it
 * stops: not rolling, unk68 = 1, lbl_1_bss_2778[team][idx] = 2. Once its
 * obstacle has fallen (unk54 == 1) with lbl_1_data_FC[team] == 1 the item
 * fades out over 30 frames (data_1AC / 1D4 TP level), then is hidden, reset
 * to 1.0 and put back on its obstacle. */
void fn_1_19E94(M775OBJ a, s32 idx, s32 team)
{
    a.pos.z += 8.0;
    if (team == 0) {
        lbl_1_bss_C04[idx].pos.z = a.pos.z;
        if (lbl_1_data_FC[0] == 0) {
            fn_1_12754(lbl_1_bss_C04[idx], idx, 0);
        }
        if (lbl_1_bss_C04[idx].pos.z > 80.0f + lbl_1_bss_194[team][3]) {
            lbl_1_bss_C04[idx].unk38 = 0;
            lbl_1_bss_2B54[0][idx] = 0;
            lbl_1_bss_C04[idx].unk68 = 1;
            lbl_1_bss_2778[team][idx] = 2;
        }
        if (lbl_1_bss_1CE4[idx].unk54 == 1 && lbl_1_data_FC[0] == 1) {
            if (lbl_1_data_1AC[idx] > 0.0f) {
                Hu3DModelTPLvlSet(lbl_1_bss_2D2A[idx][0], lbl_1_data_1AC[idx]);
                lbl_1_data_1AC[idx] -= 1.0 / 30.0;
            } else {
                Hu3DModelAttrSet(lbl_1_bss_2D2A[idx][0], 1);
                lbl_1_data_1AC[idx] = 1.0f;
                lbl_1_bss_C04[idx].unk38 = 0;
                lbl_1_bss_C04[idx].pos.x = lbl_1_bss_1CE4[idx].pos.x;
                lbl_1_bss_C04[idx].pos.y = lbl_1_bss_1CE4[idx].pos.y;
                lbl_1_bss_C04[idx].pos.z = lbl_1_bss_1CE4[idx].pos.z;
                lbl_1_bss_C04[idx].unk4C = 0;
                lbl_1_bss_2B54[0][idx] = 0;
            }
        }
        Hu3DModelPosSetV(lbl_1_bss_2D2A[idx][0], &lbl_1_bss_C04[idx].pos);
    } else {
        lbl_1_bss_754[idx].pos.z = a.pos.z;
        if (lbl_1_data_FC[1] == 0) {
            fn_1_12754(lbl_1_bss_754[idx], idx, 1);
        }
        if (lbl_1_bss_754[idx].pos.z > 80.0f + lbl_1_bss_194[team][3]) {
            lbl_1_bss_754[idx].unk38 = 0;
            lbl_1_bss_2B54[1][idx] = 0;
            lbl_1_bss_754[idx].unk68 = 1;
            lbl_1_bss_2778[team][idx] = 2;
        }
        if (lbl_1_bss_1834[idx].unk54 == 1 && lbl_1_data_FC[1] == 1) {
            if (lbl_1_data_1D4[idx] > 0.0f) {
                Hu3DModelTPLvlSet(lbl_1_bss_2CDA[idx][0], lbl_1_data_1D4[idx]);
                lbl_1_data_1D4[idx] -= 1.0 / 30.0;
            } else {
                Hu3DModelAttrSet(lbl_1_bss_2CDA[idx][0], 1);
                lbl_1_data_1D4[idx] = 1.0f;
                lbl_1_bss_754[idx].unk38 = 0;
                lbl_1_bss_754[idx].pos.x = lbl_1_bss_1834[idx].pos.x;
                lbl_1_bss_754[idx].pos.y = lbl_1_bss_1834[idx].pos.y;
                lbl_1_bss_754[idx].pos.z = lbl_1_bss_1834[idx].pos.z;
                lbl_1_bss_754[idx].unk4C = 0;
                lbl_1_bss_2B54[1][idx] = 0;
            }
        }
        Hu3DModelPosSetV(lbl_1_bss_2CDA[idx][0], &lbl_1_bss_754[idx].pos);
    }
}

/* Per-team section progress, run every frame for team 0 and team 1 by
 * fn_1_7D48. While lbl_1_bss_2B30[team] == 0 the team is in its section
 * transition, timed by lbl_1_data_6C[team]: frames 0-59 walk both characters
 * to the next section start (zStart) and turn them, 60 lets them act again
 * (data_14), 62 switches the section models' cameras, 91 idles, 110-169
 * walk on to zWalk while the team camera and shadow camera follow, 170-254
 * show the new section: the obstacles drop in (fn_1_1830C / fn_1_190B8 on
 * frame 170) or, before the goal section, the goal object grows and drops
 * with a camera shake. The transition ends at frame 220 (obstacles) or 260
 * (goal section) by setting lbl_1_bss_2B30[team]. Then one frame with
 * lbl_1_bss_2B30[team] set re-attaches the carried items, advances the
 * section (bss_144[team][0] / [9]), resets the steering state and clears
 * lbl_1_bss_2B30[team] so the next transition can start. */
void fn_1_1A4DC(s32 team)
{
    f32 zBack[4] = { -2196.0f, -3936.0f, -5676.0f, -7416.0f };
    f32 zFront[4] = { -1070.0f, -2810.0f, -4550.0f, -6290.0f };
    f32 zWalk0[4] = { -1170.0f, -2910.0f, -4650.0f, -6390.0f };
    f32 zStart0[4] = { 325.0f, -1540.0f, -3280.0f, -5020.0f };
    f32 zShadow0[4] = { -1640.0f, -3380.0f, -5120.0f, -6860.0f };
    f32 zShadow1[4] = { -1740.0f, -3480.0f, -5220.0f, -6960.0f };
    f32 xOfs[4] = { 30.0f, -30.0f, 0.0f, 0.0f };
    Vec hookPos[8];
    Vec itemPos[4];
    Vec pos;
    Vec dir;
    s32 i;
    s32 j;
    s32 k;
    s32 other;

    if (team == 0) {
        if (lbl_1_bss_2B30[0] == 0) {
            for (i = 0; i < 2; i++) {
                if (i == 0) {
                    other = 1;
                } else {
                    other = 0;
                }
                lbl_1_bss_194[0][2] = zBack[lbl_1_bss_144[0][9]];
                if (lbl_1_data_6C[0] < 60) {
                    if (lbl_1_data_6C[0] == 0) {
                        lbl_1_data_64[0] = 0;
                        lbl_1_data_4[0] = 0;
                        lbl_1_data_4[1] = 0;
                        lbl_1_data_1C[0] = 0;
                        lbl_1_data_1C[1] = 0;
                        CharMotionSet(lbl_1_bss_2C4A[0], lbl_1_bss_2DB4[0][1]);
                        CharMotionSet(lbl_1_bss_2C4A[1], lbl_1_bss_2DB4[1][1]);
                        if (lbl_1_bss_1654[i].pos.x <= lbl_1_bss_1654[other].pos.x && lbl_1_data_134[0] == 0) {
                            lbl_1_bss_2448[i] = (-60.0 - lbl_1_bss_1654[i].pos.x) / 60.0;
                            lbl_1_data_134[0] = 1;
                        } else {
                            lbl_1_bss_2448[i] = (60.0 - lbl_1_bss_1654[i].pos.x) / 60.0;
                        }
                        lbl_1_bss_2438[i] = (zStart0[lbl_1_bss_144[0][9]] - lbl_1_bss_1654[i].pos.z) / 60.0f;
                        lbl_1_bss_27C8[0][lbl_1_bss_144[0][9]] = 1;
                    }
                    if (lbl_1_bss_1654[i].pos.z < zStart0[lbl_1_bss_144[0][9]] - 50.0) {
                        lbl_1_data_104[i] = 1;
                    }
                    if (lbl_1_data_104[i] == 1 && lbl_1_data_6C[0] < 15) {
                        lbl_1_data_15C[i] -= 12.0;
                        Hu3DModelRotSet(lbl_1_bss_2E24[i], 0.0f, lbl_1_data_15C[i], 0.0f);
                    } else if (lbl_1_data_104[i] == 1 && lbl_1_data_6C[0] >= 15) {
                        lbl_1_data_15C[i] = 0.0f;
                        Hu3DModelRotSet(lbl_1_bss_2E24[i], 0.0f, 0.0f, 0.0f);
                    }
                    lbl_1_bss_1654[i].pos.x += lbl_1_bss_2448[i];
                    lbl_1_bss_1654[i].pos.z += lbl_1_bss_2438[i];
                    Hu3DModelObjPosGet(lbl_1_bss_2E24[i], lbl_1_data_408[0], &pos);
                    Hu3DModelPosSetV(lbl_1_bss_2C26[i], &pos);
                    Hu3DModelPosSet(lbl_1_bss_2E24[i], lbl_1_bss_1654[i].pos.x, lbl_1_bss_1654[i].pos.y, lbl_1_bss_1654[i].pos.z);
                } else if (lbl_1_data_6C[0] < 75 && lbl_1_data_6C[0] >= 60) {
                    if (lbl_1_data_104[i] == 1) {
                        lbl_1_data_15C[i] += 12.0;
                        Hu3DModelRotSet(lbl_1_bss_2E24[i], 0.0f, lbl_1_data_15C[i], 0.0f);
                    }
                    if (lbl_1_data_6C[0] == 60) {
                        lbl_1_data_14[0] = 1;
                    } else if (lbl_1_data_6C[0] == 62) {
                        lbl_1_data_4[0] = 0;
                        lbl_1_data_4[1] = 0;
                        lbl_1_data_1C[0] = 0;
                        lbl_1_data_1C[1] = 0;
                        if (lbl_1_bss_144[0][9] < 3) {
                            if (lbl_1_bss_144[0][9] <= lbl_1_bss_144[1][9]) {
                                Hu3DModelCameraSet(lbl_1_bss_2DAA[lbl_1_bss_144[0][9] + 2], 3);
                                Hu3DModelCameraSet(lbl_1_bss_2CD0[lbl_1_bss_144[0][9] + 2], 3);
                            } else {
                                Hu3DModelCameraSet(lbl_1_bss_2DAA[lbl_1_bss_144[0][9] + 2], 1);
                                Hu3DModelCameraSet(lbl_1_bss_2CD0[lbl_1_bss_144[0][9] + 2], 1);
                            }
                            if (lbl_1_bss_144[0][9] == 2) {
                                Hu3DModelCameraSet(lbl_1_bss_2CC6[lbl_1_bss_144[0][9] + 2], 3);
                                Hu3DModelCameraSet(lbl_1_bss_2CBC[lbl_1_bss_144[0][9] + 2], 3);
                                Hu3DModelCameraSet(lbl_1_bss_2C9A, 3);
                                Hu3DModelCameraSet(lbl_1_bss_2C98, 3);
                                Hu3DModelCameraSet(lbl_1_bss_2BF8, 3);
                                Hu3DModelShadowDispOn(lbl_1_bss_2C7C[0]);
                            }
                        }
                        if (lbl_1_data_104[0] == 0 && lbl_1_data_104[1] == 0) {
                            lbl_1_data_6C[0] = 75;
                        }
                    }
                } else if (lbl_1_data_6C[0] == 91) {
                    lbl_1_data_15C[i] = 180.0f;
                    Hu3DModelRotSet(lbl_1_bss_2E24[i], 0.0f, lbl_1_data_15C[i], 0.0f);
                    CharMotionShiftSet(lbl_1_bss_2C4A[0], lbl_1_bss_2DB4[0][0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                    CharMotionShiftSet(lbl_1_bss_2C4A[1], lbl_1_bss_2DB4[1][0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                } else if (lbl_1_data_6C[0] >= 110 && lbl_1_data_6C[0] < 170) {
                    if (lbl_1_data_6C[0] == 110) {
                        CharMotionSet(lbl_1_bss_2C4A[0], lbl_1_bss_2DB4[0][2]);
                        CharMotionSet(lbl_1_bss_2C4A[1], lbl_1_bss_2DB4[1][2]);
                        lbl_1_bss_2438[i] = (zWalk0[lbl_1_bss_144[0][9]] - lbl_1_bss_1654[i].pos.z) / 60.0f;
                        lbl_1_bss_2430[0] = -29.0f;
                        lbl_1_bss_2428[0] = 29.0f;
                    }
                    lbl_1_bss_1654[i].pos.z += lbl_1_bss_2438[i];
                    if (i == 0) {
                        CenterM[0].z += lbl_1_bss_2430[0];
                        lbl_1_bss_68.x = 0.0f;
                        lbl_1_bss_68.y = 10000.0f;
                        lbl_1_bss_68.z -= lbl_1_bss_2428[0];
                        lbl_1_bss_50.x = 0.0f;
                        lbl_1_bss_50.y = 1.0f;
                        lbl_1_bss_50.z = 0.0f;
                        lbl_1_bss_44.x = 0.1f;
                        lbl_1_bss_44.y = 0.0f;
                        lbl_1_bss_44.z -= lbl_1_bss_2428[0];
                        Hu3DShadowMultiPosSet(&lbl_1_bss_68, &lbl_1_bss_50, &lbl_1_bss_44, 1);
                    }
                    Hu3DModelObjPosGet(lbl_1_bss_2E24[i], lbl_1_data_408[0], &pos);
                    Hu3DModelPosSetV(lbl_1_bss_2C26[i], &pos);
                    Hu3DModelPosSet(lbl_1_bss_2E24[i], lbl_1_bss_1654[i].pos.x, lbl_1_bss_1654[i].pos.y, lbl_1_bss_1654[i].pos.z);
                    if (lbl_1_data_6C[0] == 124) {
                        lbl_1_bss_27C8[0][lbl_1_bss_144[0][9]] = 0;
                        lbl_1_bss_2398[0] = 0.0f;
                    }
                } else if (lbl_1_data_6C[0] >= 170 && lbl_1_data_6C[0] < 255) {
                    CharMotionSet(lbl_1_bss_2C4A[0], lbl_1_bss_2DB4[0][0]);
                    CharMotionSet(lbl_1_bss_2C4A[1], lbl_1_bss_2DB4[1][0]);
                    if (lbl_1_bss_144[0][9] == 2) {
                        /* Before the goal section: the goal object grows, then
                         * drops in with a camera shake. */
                        if (lbl_1_data_6C[0] < 245) {
                            if (lbl_1_data_6C[0] < 195) {
                                lbl_1_data_2CC[0] += 0.7 * 0.08;
                                Hu3DModelScaleSet(lbl_1_bss_2C94[0], lbl_1_data_2CC[0], lbl_1_data_2CC[0], lbl_1_data_2CC[0]);
                            } else if (i == 0) {
                                if (lbl_1_data_6C[0] < 199) {
                                    lbl_1_data_3B0[0].y += 15.0;
                                    CenterM[0].y += 15.0;
                                } else if (lbl_1_data_6C[0] < 202) {
                                    lbl_1_data_3B0[0].y -= 20.0;
                                    CenterM[0].y -= 20.0;
                                } else if (lbl_1_data_6C[0] < 206) {
                                    lbl_1_data_3B0[0].y -= 15.0;
                                    CenterM[0].y -= 15.0;
                                } else if (lbl_1_data_6C[0] < 209) {
                                    lbl_1_data_3B0[0].y += 20.0;
                                    CenterM[0].y += 20.0;
                                } else if (lbl_1_data_6C[0] < 213) {
                                    lbl_1_data_3B0[0].y += 10.0;
                                    CenterM[0].y += 10.0;
                                } else if (lbl_1_data_6C[0] < 216) {
                                    lbl_1_data_3B0[0].y -= 13.333333333333334;
                                    CenterM[0].y -= 13.333333333333334;
                                } else if (lbl_1_data_6C[0] < 220) {
                                    lbl_1_data_3B0[0].y -= 10.0;
                                    CenterM[0].y -= 10.0;
                                } else if (lbl_1_data_6C[0] < 223) {
                                    lbl_1_data_3B0[0].y += 13.333333333333334;
                                    CenterM[0].y += 13.333333333333334;
                                } else if (lbl_1_data_6C[0] < 227) {
                                    lbl_1_data_3B0[0].y += 5.0;
                                    CenterM[0].y += 5.0;
                                } else if (lbl_1_data_6C[0] < 230) {
                                    lbl_1_data_3B0[0].y -= 6.666666666666667;
                                    CenterM[0].y -= 6.666666666666667;
                                }
                                PSVECSubtract(&lbl_1_data_3B0[0], &lbl_1_data_3D4, &dir);
                                CZoomM[0] = sqrtf(dir.z * dir.z + (dir.x * dir.x + dir.y * dir.y));
                                CRotM[0].x = 180.0 * (atan2(-dir.y, sqrtf(dir.x * dir.x + dir.z * dir.z)) / M_PI);
                                CRotM[0].y = 180.0 * (atan2(dir.x, dir.z) / M_PI);
                                lbl_1_data_D4[0]++;
                                if (lbl_1_data_D4[0] == 2) {
                                    lbl_1_data_D4[0] = 0;
                                }
                            }
                            if (lbl_1_data_6C[0] == 170) {
                                Hu3DModelAttrReset(lbl_1_bss_2C94[0], 1);
                            } else if (lbl_1_data_6C[0] == 195) {
                                Hu3DModelAttrReset(lbl_1_bss_2C7C[0], HU3D_MOTATTR_PAUSE);
                                omVibrate(lbl_1_bss_2874[i], 20, 20, 0);
                                for (i = 0; i < 4; i++) {
                                    Hu3DModelObjPosGet(lbl_1_bss_2C7C[0], lbl_1_data_478[i], &hookPos[i]);
                                    Hu3DModelPosSetV(lbl_1_bss_2C9C[0][i], &hookPos[i]);
                                    Hu3DModelAttrReset(lbl_1_bss_2C9C[0][i], 1);
                                    Hu3DModelAttrReset(lbl_1_bss_2C9C[0][i], HU3D_MOTATTR_PAUSE);
                                }
                            } else if (lbl_1_data_6C[0] == 239) {
                                lbl_1_bss_2194[0].pos.y = 0.0f;
                                Hu3DModelPosSet(lbl_1_bss_2C7C[0], lbl_1_bss_2194[0].pos.x, lbl_1_bss_2194[0].pos.y, lbl_1_bss_2194[0].pos.z);
                                Hu3DModelPosSet(lbl_1_bss_2C94[0], lbl_1_bss_2194[0].pos.x, lbl_1_bss_2194[0].pos.y, lbl_1_bss_2194[0].pos.z);
                            }
                            if (i == 0 && lbl_1_data_6C[0] < 195) {
                                lbl_1_bss_2194[0].pos.y -= 60.0;
                                Hu3DModelPosSetV(lbl_1_bss_2C7C[0], &lbl_1_bss_2194[0].pos);
                            }
                        }
                    } else if (lbl_1_data_6C[0] <= 220) {
                        /* Obstacle section: the obstacles drop in. */
                        if (lbl_1_data_6C[0] == 170) {
                            if (i == 0) {
                                lbl_1_data_FC[0] = 0;
                                fn_1_1830C(0, (&lbl_1_bss_144[0][1])[lbl_1_bss_144[0][0] + 1]);
                            }
                        } else if (lbl_1_data_6C[0] == 175) {
                            for (j = 0; j < 3; j++) {
                                Hu3DModelAttrReset(lbl_1_bss_2BCC[j], 1);
                                Hu3DModelPosSet(lbl_1_bss_2BCC[j], lbl_1_bss_1CE4[j].pos.x, 0.0f, lbl_1_bss_1CE4[j].pos.z);
                            }
                        } else if (lbl_1_data_6C[0] == 200) {
                            if (i == 0) {
                                for (j = 0; j < 3; j++) {
                                    Hu3DModelAttrReset(lbl_1_bss_2D96[j], HU3D_MOTATTR_PAUSE);
                                }
                            }
                            fn_1_2B1F8(0x754, lbl_1_bss_1CE4[0].pos, 1, 0);
                        } else if (lbl_1_data_6C[0] == 220) {
                            for (j = 0; j < 3; j++) {
                                lbl_1_bss_1CE4[j].pos.y = 0.0f;
                                lbl_1_bss_2550[j] = 1;
                                Hu3DModelPosSetV(lbl_1_bss_2D96[j], &lbl_1_bss_1CE4[j].pos);
                                Hu3DModelPosSetV(lbl_1_bss_2BCC[j], &lbl_1_bss_1CE4[j].pos);
                                Hu3DMotionSet(lbl_1_bss_2D96[j], lbl_1_bss_2C2E[0]);
                                Hu3DModelAttrSet(lbl_1_bss_2D96[j], HU3D_MOTATTR_LOOP);
                            }
                            lbl_1_bss_2B30[0] = 1;
                            lbl_1_data_6C[0] = 0;
                            i = 2;
                            lbl_1_bss_1294[0][0].unk4C = 0;
                            lbl_1_bss_1294[0][1].unk4C = 0;
                            lbl_1_bss_1294[1][0].unk4C = 0;
                            lbl_1_bss_1294[1][1].unk4C = 0;
                            /* Dead: i was just set to 2. */
                            if (i == 0) {
                                lbl_1_bss_68.x = 0.0f;
                                lbl_1_bss_68.y = 10000.0f;
                                lbl_1_bss_68.z = zShadow0[lbl_1_bss_144[0][9]];
                                lbl_1_bss_50.x = 0.0f;
                                lbl_1_bss_50.y = 1.0f;
                                lbl_1_bss_50.z = 0.0f;
                                lbl_1_bss_44.x = 0.1f;
                                lbl_1_bss_44.y = 0.0f;
                                lbl_1_bss_44.z = zShadow0[lbl_1_bss_144[0][9]];
                                Hu3DShadowMultiPosSet(&lbl_1_bss_68, &lbl_1_bss_50, &lbl_1_bss_44, 1);
                                lbl_1_bss_27C8[0][lbl_1_bss_144[0][9]] = 0;
                            }
                        }
                        if (i == 0 && lbl_1_data_6C[0] < 200) {
                            for (j = 0; j < 3; j++) {
                                lbl_1_bss_1CE4[j].pos.y -= 40.0;
                                Hu3DModelPosSetV(lbl_1_bss_2D96[j], &lbl_1_bss_1CE4[j].pos);
                            }
                        }
                    }
                } else if (lbl_1_bss_144[0][9] == 2 && lbl_1_data_6C[0] >= 260) {
                    lbl_1_bss_2B30[0] = 1;
                    lbl_1_data_6C[0] = 0;
                    i = 2;
                    lbl_1_bss_1294[0][0].unk4C = 0;
                    lbl_1_bss_1294[0][1].unk4C = 0;
                    lbl_1_bss_1294[1][0].unk4C = 0;
                    lbl_1_bss_1294[1][1].unk4C = 0;
                    /* Dead: i was just set to 2. */
                    if (i == 0) {
                        lbl_1_bss_68.x = 0.0f;
                        lbl_1_bss_68.y = 10000.0f;
                        lbl_1_bss_68.z = zShadow0[lbl_1_bss_144[0][9]];
                        lbl_1_bss_50.x = 0.0f;
                        lbl_1_bss_50.y = 1.0f;
                        lbl_1_bss_50.z = 0.0f;
                        lbl_1_bss_44.x = 0.1f;
                        lbl_1_bss_44.y = 0.0f;
                        lbl_1_bss_44.z = zShadow0[lbl_1_bss_144[0][9]];
                        Hu3DShadowMultiPosSet(&lbl_1_bss_68, &lbl_1_bss_50, &lbl_1_bss_44, 1);
                        lbl_1_bss_27C8[0][lbl_1_bss_144[0][9]] = 0;
                        lbl_1_bss_2398[0] = 0.0f;
                    }
                }
            }
            if (lbl_1_bss_2B30[0] == 0) {
                lbl_1_data_6C[0]++;
            }
        } else {
            /* Transition done: re-attach the carried items and advance the
             * section. */
            lbl_1_data_134[0] = 0;
            lbl_1_data_FC[0] = 0;
            lbl_1_bss_20 = 0;
            lbl_1_bss_194[0][3] = zFront[lbl_1_bss_144[0][9]];
            for (i = 0; i < 2; i++) {
                if (lbl_1_data_104[i] == 1) {
                    lbl_1_data_104[i] = 0;
                }
                for (k = 0; k < 2; k++) {
                    Hu3DModelObjPosGet(lbl_1_bss_2E24[i], lbl_1_data_408[0], &itemPos[i]);
                    lbl_1_bss_1294[i][k].pos.x = itemPos[i].x;
                    lbl_1_bss_1294[i][k].pos.y = itemPos[i].y;
                    lbl_1_bss_1294[i][k].pos.z = itemPos[i].z;
                    Hu3DModelPosSet(lbl_1_bss_2C80[i][k], lbl_1_bss_1294[i][k].pos.x, lbl_1_bss_1294[i][k].pos.y, lbl_1_bss_1294[i][k].pos.z);
                }
            }
            Hu3DModelObjPosGet(lbl_1_bss_2E24[0], lbl_1_data_408[0], &pos);
            Hu3DModelPosSetV(lbl_1_bss_2C26[0], &pos);
            Hu3DModelObjPosGet(lbl_1_bss_2E24[1], lbl_1_data_408[0], &pos);
            Hu3DModelPosSetV(lbl_1_bss_2C26[1], &pos);
            Hu3DModelPosSet(lbl_1_bss_2E24[0], lbl_1_bss_1654[0].pos.x, lbl_1_bss_1654[0].pos.y, lbl_1_bss_1654[0].pos.z);
            Hu3DModelPosSet(lbl_1_bss_2E24[1], lbl_1_bss_1654[1].pos.x, lbl_1_bss_1654[1].pos.y, lbl_1_bss_1654[1].pos.z);
            lbl_1_bss_2B3C[0] = 0;
            lbl_1_bss_144[0][0]++;
            if (lbl_1_bss_144[0][9] < lbl_1_bss_144[1][9]) {
                Hu3DModelCameraSet(lbl_1_bss_2DAA[lbl_1_bss_144[0][9]], 0);
                if (lbl_1_bss_144[0][0] == 1 || lbl_1_bss_144[0][0] == 2) {
                    Hu3DModelCameraSet(lbl_1_bss_2CC6[lbl_1_bss_144[0][0] - 1], 0);
                }
                if (lbl_1_bss_144[0][9] > 0) {
                    Hu3DModelCameraSet(lbl_1_bss_2CD0[lbl_1_bss_144[0][9] - 1], 0);
                }
            } else {
                Hu3DModelCameraSet(lbl_1_bss_2DAA[lbl_1_bss_144[0][9]], 2);
                if (lbl_1_bss_144[0][0] == 1 || lbl_1_bss_144[0][0] == 2) {
                    Hu3DModelCameraSet(lbl_1_bss_2CC6[lbl_1_bss_144[0][0] - 1], 2);
                }
                if (lbl_1_bss_144[0][9] > 0) {
                    Hu3DModelCameraSet(lbl_1_bss_2CD0[lbl_1_bss_144[0][9] - 1], 2);
                }
            }
            if (lbl_1_bss_144[0][9] <= lbl_1_bss_144[1][9]) {
                if (lbl_1_bss_144[0][0] == 1 || lbl_1_bss_144[0][0] == 2) {
                    Hu3DModelCameraSet(lbl_1_bss_2CBC[lbl_1_bss_144[0][0] + 1], 3);
                }
            } else {
                if (lbl_1_bss_144[0][0] == 1 || lbl_1_bss_144[0][0] == 2) {
                    Hu3DModelCameraSet(lbl_1_bss_2CBC[lbl_1_bss_144[0][0] + 1], 1);
                }
            }
            lbl_1_bss_2B10[0] = 0;
            lbl_1_bss_2B10[1] = 0;
            lbl_1_data_2C[0] = 0;
            lbl_1_data_2C[1] = 0;
            lbl_1_bss_2418[0] = 0.0f;
            lbl_1_bss_2418[1] = 0.0f;
            lbl_1_data_3C[0] = 0;
            lbl_1_data_3C[1] = 0;
            lbl_1_bss_74[0].unk14 = 0;
            lbl_1_bss_74[1].unk14 = 0;
            lbl_1_bss_144[0][9]++;
            lbl_1_bss_2B30[0] = 0;
            lbl_1_data_14[0] = 0;
            lbl_1_data_A4[0] = 0;
            lbl_1_data_154[0]++;
            lbl_1_bss_24 = 0;
            if (lbl_1_bss_144[0][0] == 3) {
                Hu3DMotionSet(lbl_1_bss_2BF8, lbl_1_bss_2BF2[1]);
            }
        }
    } else if (team == 1) {
        if (lbl_1_bss_2B30[1] == 0) {
            for (i = 2; i < 4; i++) {
                if (i == 2) {
                    other = 3;
                } else {
                    other = 2;
                }
                lbl_1_bss_194[1][2] = zBack[lbl_1_bss_144[1][9]];
                if (lbl_1_data_6C[1] < 60) {
                    if (lbl_1_data_6C[1] == 0) {
                        lbl_1_data_64[1] = 0;
                        lbl_1_data_4[2] = 0;
                        lbl_1_data_4[3] = 0;
                        lbl_1_data_1C[2] = 0;
                        lbl_1_data_1C[3] = 0;
                        CharMotionSet(lbl_1_bss_2C4A[2], lbl_1_bss_2DB4[2][1]);
                        CharMotionSet(lbl_1_bss_2C4A[3], lbl_1_bss_2DB4[3][1]);
                        if (lbl_1_bss_1654[i].pos.x <= lbl_1_bss_1654[other].pos.x && lbl_1_data_134[1] == 0) {
                            lbl_1_bss_2448[i] = (-60.0 - lbl_1_bss_1654[i].pos.x) / 60.0;
                            lbl_1_data_134[1] = 1;
                        } else {
                            lbl_1_bss_2448[i] = (60.0 - lbl_1_bss_1654[i].pos.x) / 60.0;
                        }
                        lbl_1_bss_2438[i] = (zStart0[lbl_1_bss_144[1][9]] - lbl_1_bss_1654[i].pos.z) / 60.0f;
                    }
                    if (lbl_1_bss_1654[i].pos.z < zStart0[lbl_1_bss_144[1][9]] - 50.0) {
                        lbl_1_data_104[i] = 1;
                    }
                    if (lbl_1_data_104[i] == 1 && lbl_1_data_6C[1] < 15) {
                        lbl_1_data_15C[i] -= 12.0;
                        Hu3DModelRotSet(lbl_1_bss_2E24[i], 0.0f, lbl_1_data_15C[i], 0.0f);
                    } else if (lbl_1_data_104[i] == 1 && lbl_1_data_6C[1] >= 15) {
                        lbl_1_data_15C[i] = 0.0f;
                        Hu3DModelRotSet(lbl_1_bss_2E24[i], 0.0f, 0.0f, 0.0f);
                    }
                    lbl_1_bss_1654[i].pos.x += lbl_1_bss_2448[i];
                    lbl_1_bss_1654[i].pos.z += lbl_1_bss_2438[i];
                    Hu3DModelObjPosGet(lbl_1_bss_2E24[i], lbl_1_data_408[1], &pos);
                    Hu3DModelPosSetV(lbl_1_bss_2C26[i], &pos);
                    Hu3DModelPosSet(lbl_1_bss_2E24[i], lbl_1_bss_1654[i].pos.x, lbl_1_bss_1654[i].pos.y, lbl_1_bss_1654[i].pos.z);
                    lbl_1_bss_27C8[1][lbl_1_bss_144[1][9]] = 1;
                } else if (lbl_1_data_6C[1] >= 60 && lbl_1_data_6C[1] < 75) {
                    if (lbl_1_data_104[i] == 1) {
                        lbl_1_data_15C[i] += 12.0;
                        Hu3DModelRotSet(lbl_1_bss_2E24[i], 0.0f, lbl_1_data_15C[i], 0.0f);
                    }
                    if (lbl_1_data_6C[1] == 60) {
                        lbl_1_data_14[1] = 1;
                    } else if (lbl_1_data_6C[1] == 62) {
                        lbl_1_data_4[2] = 0;
                        lbl_1_data_4[3] = 0;
                        lbl_1_data_1C[2] = 0;
                        lbl_1_data_1C[3] = 0;
                        if (lbl_1_bss_144[1][9] < 3) {
                            if (lbl_1_bss_144[1][9] <= lbl_1_bss_144[0][9]) {
                                Hu3DModelCameraSet(lbl_1_bss_2DAA[lbl_1_bss_144[1][9] + 2], 3);
                                Hu3DModelCameraSet(lbl_1_bss_2CD0[lbl_1_bss_144[1][9] + 2], 3);
                            } else {
                                Hu3DModelCameraSet(lbl_1_bss_2DAA[lbl_1_bss_144[1][9] + 2], 2);
                                Hu3DModelCameraSet(lbl_1_bss_2CD0[lbl_1_bss_144[1][9] + 2], 2);
                            }
                            if (lbl_1_bss_144[1][9] == 2) {
                                Hu3DModelCameraSet(lbl_1_bss_2CC6[lbl_1_bss_144[1][9] + 2], 3);
                                Hu3DModelCameraSet(lbl_1_bss_2CBC[lbl_1_bss_144[1][9] + 2], 3);
                                Hu3DModelCameraSet(lbl_1_bss_2BF8, 3);
                                Hu3DModelCameraSet(lbl_1_bss_2C9A, 3);
                                Hu3DModelShadowDispOn(lbl_1_bss_2C7C[1]);
                            }
                        }
                        if (lbl_1_data_104[2] == 0 && lbl_1_data_104[3] == 0) {
                            lbl_1_data_6C[1] = 75;
                        }
                    }
                } else if (lbl_1_data_6C[1] == 91) {
                    lbl_1_data_15C[i] = 180.0f;
                    Hu3DModelRotSet(lbl_1_bss_2E24[i], 0.0f, lbl_1_data_15C[i], 0.0f);
                    CharMotionShiftSet(lbl_1_bss_2C4A[2], lbl_1_bss_2DB4[2][0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                    CharMotionShiftSet(lbl_1_bss_2C4A[3], lbl_1_bss_2DB4[3][0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                } else if (lbl_1_data_6C[1] >= 110 && lbl_1_data_6C[1] < 170) {
                    if (lbl_1_data_6C[1] == 110) {
                        CharMotionSet(lbl_1_bss_2C4A[2], lbl_1_bss_2DB4[2][2]);
                        CharMotionSet(lbl_1_bss_2C4A[3], lbl_1_bss_2DB4[3][2]);
                        lbl_1_bss_2438[i] = (zWalk0[lbl_1_bss_144[1][9]] - lbl_1_bss_1654[i].pos.z) / 60.0f;
                        lbl_1_bss_2430[1] = -29.0f;
                        lbl_1_bss_2428[1] = 29.0f;
                    }
                    lbl_1_bss_1654[i].pos.z += lbl_1_bss_2438[i];
                    if (i == 2) {
                        CenterM[1].z += lbl_1_bss_2430[1];
                        lbl_1_bss_5C.x = 0.0f;
                        lbl_1_bss_5C.y = 10000.0f;
                        lbl_1_bss_5C.z -= lbl_1_bss_2428[1];
                        lbl_1_bss_50.x = 0.0f;
                        lbl_1_bss_50.y = 1.0f;
                        lbl_1_bss_50.z = 0.0f;
                        lbl_1_bss_38.x = 0.1f;
                        lbl_1_bss_38.y = 0.0f;
                        lbl_1_bss_38.z -= lbl_1_bss_2428[1];
                        Hu3DShadowMultiPosSet(&lbl_1_bss_5C, &lbl_1_bss_50, &lbl_1_bss_38, 2);
                    }
                    Hu3DModelObjPosGet(lbl_1_bss_2E24[i], lbl_1_data_408[1], &pos);
                    Hu3DModelPosSetV(lbl_1_bss_2C26[i], &pos);
                    Hu3DModelPosSet(lbl_1_bss_2E24[i], lbl_1_bss_1654[i].pos.x, lbl_1_bss_1654[i].pos.y, lbl_1_bss_1654[i].pos.z);
                    if (lbl_1_data_6C[1] == 124) {
                        lbl_1_bss_27C8[1][lbl_1_bss_144[1][9]] = 0;
                        lbl_1_bss_2398[1] = 0.0f;
                    }
                } else if (lbl_1_data_6C[1] >= 170 && lbl_1_data_6C[1] < 255) {
                    CharMotionSet(lbl_1_bss_2C4A[2], lbl_1_bss_2DB4[2][0]);
                    CharMotionSet(lbl_1_bss_2C4A[3], lbl_1_bss_2DB4[3][0]);
                    if (lbl_1_bss_144[1][9] == 2) {
                        /* Before the goal section: the goal object grows, then
                         * drops in with a camera shake. */
                        if (lbl_1_data_6C[1] < 245) {
                            if (lbl_1_data_6C[1] < 195) {
                                lbl_1_data_2CC[1] += 0.7 * 0.08;
                                Hu3DModelScaleSet(lbl_1_bss_2C94[1], lbl_1_data_2CC[1], lbl_1_data_2CC[1], lbl_1_data_2CC[1]);
                            } else if (i == 2) {
                                if (lbl_1_data_6C[1] < 199) {
                                    lbl_1_data_3B0[1].y += 15.0;
                                    CenterM[1].y += 15.0;
                                } else if (lbl_1_data_6C[1] < 202) {
                                    lbl_1_data_3B0[1].y -= 20.0;
                                    CenterM[1].y -= 20.0;
                                } else if (lbl_1_data_6C[1] < 206) {
                                    lbl_1_data_3B0[1].y -= 15.0;
                                    CenterM[1].y -= 15.0;
                                } else if (lbl_1_data_6C[1] < 209) {
                                    lbl_1_data_3B0[1].y += 20.0;
                                    CenterM[1].y += 20.0;
                                } else if (lbl_1_data_6C[1] < 213) {
                                    lbl_1_data_3B0[1].y += 10.0;
                                    CenterM[1].y += 10.0;
                                } else if (lbl_1_data_6C[1] < 216) {
                                    lbl_1_data_3B0[1].y -= 13.333333333333334;
                                    CenterM[1].y -= 13.333333333333334;
                                } else if (lbl_1_data_6C[1] < 220) {
                                    lbl_1_data_3B0[1].y -= 10.0;
                                    CenterM[1].y -= 10.0;
                                } else if (lbl_1_data_6C[1] < 223) {
                                    lbl_1_data_3B0[1].y += 13.333333333333334;
                                    CenterM[1].y += 13.333333333333334;
                                } else if (lbl_1_data_6C[1] < 227) {
                                    lbl_1_data_3B0[1].y += 5.0;
                                    CenterM[1].y += 5.0;
                                } else if (lbl_1_data_6C[1] < 230) {
                                    lbl_1_data_3B0[1].y -= 6.666666666666667;
                                    CenterM[1].y -= 6.666666666666667;
                                }
                                PSVECSubtract(&lbl_1_data_3B0[1], &lbl_1_data_3D4, &dir);
                                CZoomM[1] = sqrtf(dir.z * dir.z + (dir.x * dir.x + dir.y * dir.y));
                                CRotM[1].x = 180.0 * (atan2(-dir.y, sqrtf(dir.x * dir.x + dir.z * dir.z)) / M_PI);
                                CRotM[1].y = 180.0 * (atan2(dir.x, dir.z) / M_PI);
                                lbl_1_data_D4[1]++;
                                if (lbl_1_data_D4[1] == 2) {
                                    lbl_1_data_D4[1] = 0;
                                }
                            }
                            if (lbl_1_data_6C[1] == 170) {
                                Hu3DModelAttrReset(lbl_1_bss_2C94[1], 1);
                            } else if (lbl_1_data_6C[1] == 195) {
                                Hu3DModelAttrReset(lbl_1_bss_2C7C[1], HU3D_MOTATTR_PAUSE);
                                omVibrate(lbl_1_bss_2874[i], 20, 20, 0);
                                for (i = 0; i < 4; i++) {
                                    Hu3DModelObjPosGet(lbl_1_bss_2C7C[1], lbl_1_data_478[i], &hookPos[i]);
                                    Hu3DModelPosSetV(lbl_1_bss_2C9C[1][i], &hookPos[i]);
                                    Hu3DModelAttrReset(lbl_1_bss_2C9C[1][i], 1);
                                    Hu3DModelAttrReset(lbl_1_bss_2C9C[1][i], HU3D_MOTATTR_PAUSE);
                                }
                            } else if (lbl_1_data_6C[1] == 239) {
                                lbl_1_bss_2194[1].pos.y = 0.0f;
                                Hu3DModelPosSet(lbl_1_bss_2C7C[1], lbl_1_bss_2194[1].pos.x, lbl_1_bss_2194[1].pos.y, lbl_1_bss_2194[1].pos.z);
                                Hu3DModelPosSet(lbl_1_bss_2C94[1], lbl_1_bss_2194[1].pos.x, lbl_1_bss_2194[1].pos.y, lbl_1_bss_2194[1].pos.z);
                            }
                            if (i == 2 && lbl_1_data_6C[1] < 195) {
                                lbl_1_bss_2194[1].pos.y -= 60.0;
                                Hu3DModelPosSetV(lbl_1_bss_2C7C[1], &lbl_1_bss_2194[1].pos);
                            }
                        }
                    } else if (lbl_1_data_6C[1] <= 220) {
                        /* Obstacle section: the obstacles drop in. */
                        if (lbl_1_data_6C[1] == 170) {
                            if (i == 2) {
                                lbl_1_data_FC[1] = 0;
                                fn_1_190B8(1, (&lbl_1_bss_144[1][1])[lbl_1_bss_144[1][0] + 1]);
                            }
                        } else if (lbl_1_data_6C[1] == 175) {
                            for (j = 0; j < 3; j++) {
                                Hu3DModelAttrReset(lbl_1_bss_2BB8[j], 1);
                                Hu3DModelPosSet(lbl_1_bss_2BB8[j], lbl_1_bss_1834[j].pos.x, 0.0f, lbl_1_bss_1834[j].pos.z);
                            }
                        } else if (lbl_1_data_6C[1] == 200) {
                            if (i == 2) {
                                for (j = 0; j < 3; j++) {
                                    Hu3DModelAttrReset(lbl_1_bss_2D82[j], HU3D_MOTATTR_PAUSE);
                                }
                            }
                            fn_1_2B1F8(0x754, lbl_1_bss_1834[0].pos, 2, 0);
                        } else if (lbl_1_data_6C[1] == 220) {
                            for (j = 0; j < 3; j++) {
                                lbl_1_bss_1834[j].pos.y = 0.0f;
                                lbl_1_bss_2528[j] = 1;
                                Hu3DModelPosSetV(lbl_1_bss_2D82[j], &lbl_1_bss_1834[j].pos);
                                Hu3DModelPosSetV(lbl_1_bss_2BB8[j], &lbl_1_bss_1834[j].pos);
                                Hu3DMotionSet(lbl_1_bss_2D82[j], lbl_1_bss_2C2E[5]);
                                Hu3DModelAttrSet(lbl_1_bss_2D82[j], HU3D_MOTATTR_LOOP);
                            }
                            lbl_1_bss_2B30[1] = 1;
                            lbl_1_data_6C[1] = 0;
                            i = 4;
                            lbl_1_bss_1294[2][0].unk4C = 0;
                            lbl_1_bss_1294[2][1].unk4C = 0;
                            lbl_1_bss_1294[3][0].unk4C = 0;
                            lbl_1_bss_1294[3][1].unk4C = 0;
                            /* Dead: i was just set to 4; it also writes the team 0 shadow
                             * camera and sets (not clears) bss_27C8. */
                            if (i == 2) {
                                lbl_1_bss_68.x = 0.0f;
                                lbl_1_bss_68.y = 10000.0f;
                                lbl_1_bss_68.z = zShadow0[lbl_1_bss_144[1][9]];
                                lbl_1_bss_50.x = 0.0f;
                                lbl_1_bss_50.y = 1.0f;
                                lbl_1_bss_50.z = 0.0f;
                                lbl_1_bss_44.x = 0.1f;
                                lbl_1_bss_44.y = 0.0f;
                                lbl_1_bss_44.z = zShadow0[lbl_1_bss_144[1][9]];
                                Hu3DShadowMultiPosSet(&lbl_1_bss_68, &lbl_1_bss_50, &lbl_1_bss_44, 2);
                                lbl_1_bss_27C8[1][lbl_1_bss_144[1][9]] = 1;
                            }
                        }
                        if (i == 2 && lbl_1_data_6C[1] < 200) {
                            for (j = 0; j < 3; j++) {
                                lbl_1_bss_1834[j].pos.y -= 40.0;
                                Hu3DModelPosSetV(lbl_1_bss_2D82[j], &lbl_1_bss_1834[j].pos);
                            }
                        }
                    }
                } else if (lbl_1_bss_144[1][9] == 2 && lbl_1_data_6C[1] >= 260) {
                    lbl_1_bss_2B30[1] = 1;
                    lbl_1_data_6C[1] = 0;
                    i = 4;
                    lbl_1_bss_1294[2][0].unk4C = 0;
                    lbl_1_bss_1294[2][1].unk4C = 0;
                    lbl_1_bss_1294[3][0].unk4C = 0;
                    lbl_1_bss_1294[3][1].unk4C = 0;
                    /* Dead: i was just set to 4. */
                    if (i == 2) {
                        lbl_1_bss_5C.x = 0.0f;
                        lbl_1_bss_5C.y = 10000.0f;
                        lbl_1_bss_5C.z = zShadow0[lbl_1_bss_144[1][9]];
                        lbl_1_bss_50.x = 0.0f;
                        lbl_1_bss_50.y = 1.0f;
                        lbl_1_bss_50.z = 0.0f;
                        lbl_1_bss_38.x = 0.1f;
                        lbl_1_bss_38.y = 0.0f;
                        lbl_1_bss_38.z = zShadow0[lbl_1_bss_144[1][9]];
                        Hu3DShadowMultiPosSet(&lbl_1_bss_5C, &lbl_1_bss_50, &lbl_1_bss_38, 2);
                        lbl_1_bss_27C8[1][lbl_1_bss_144[1][9]] = 0;
                        lbl_1_bss_2398[1] = 0.0f;
                    }
                }
            }
            if (lbl_1_bss_2B30[1] == 0) {
                lbl_1_data_6C[1]++;
            }
        } else {
            /* Transition done: re-attach the carried items and advance the
             * section. */
            lbl_1_data_134[1] = 0;
            lbl_1_data_FC[1] = 0;
            lbl_1_bss_194[1][3] = zFront[lbl_1_bss_144[1][9]];
            for (i = 2; i < 4; i++) {
                if (lbl_1_data_104[i] == 1) {
                    lbl_1_data_104[i] = 0;
                }
                for (k = 0; k < 2; k++) {
                    Hu3DModelObjPosGet(lbl_1_bss_2E24[i], lbl_1_data_408[1], &itemPos[i]);
                    lbl_1_bss_1294[i][k].pos.x = itemPos[i].x;
                    lbl_1_bss_1294[i][k].pos.y = itemPos[i].y;
                    lbl_1_bss_1294[i][k].pos.z = itemPos[i].z;
                    Hu3DModelPosSet(lbl_1_bss_2C80[i][k], lbl_1_bss_1294[i][k].pos.x, lbl_1_bss_1294[i][k].pos.y, lbl_1_bss_1294[i][k].pos.z);
                }
            }
            Hu3DModelObjPosGet(lbl_1_bss_2E24[2], lbl_1_data_408[1], &pos);
            Hu3DModelPosSetV(lbl_1_bss_2C26[2], &pos);
            Hu3DModelObjPosGet(lbl_1_bss_2E24[3], lbl_1_data_408[1], &pos);
            Hu3DModelPosSetV(lbl_1_bss_2C26[3], &pos);
            Hu3DModelPosSet(lbl_1_bss_2E24[2], lbl_1_bss_1654[2].pos.x, lbl_1_bss_1654[2].pos.y, lbl_1_bss_1654[2].pos.z);
            Hu3DModelPosSet(lbl_1_bss_2E24[3], lbl_1_bss_1654[3].pos.x, lbl_1_bss_1654[3].pos.y, lbl_1_bss_1654[3].pos.z);
            lbl_1_bss_2B3C[1] = 0;
            lbl_1_bss_144[1][0]++;
            if (lbl_1_bss_144[1][9] < lbl_1_bss_144[0][9]) {
                Hu3DModelCameraSet(lbl_1_bss_2DAA[lbl_1_bss_144[1][9]], 0);
                if (lbl_1_bss_144[1][0] == 1 || lbl_1_bss_144[1][0] == 2) {
                    Hu3DModelCameraSet(lbl_1_bss_2CC6[lbl_1_bss_144[1][0] - 1], 0);
                }
                if (lbl_1_bss_144[1][9] > 0) {
                    Hu3DModelCameraSet(lbl_1_bss_2CD0[lbl_1_bss_144[1][9] - 1], 0);
                }
            } else {
                Hu3DModelCameraSet(lbl_1_bss_2DAA[lbl_1_bss_144[1][9]], 1);
                if (lbl_1_bss_144[1][0] == 1 || lbl_1_bss_144[1][0] == 2) {
                    Hu3DModelCameraSet(lbl_1_bss_2CC6[lbl_1_bss_144[1][0] - 1], 1);
                }
                if (lbl_1_bss_144[1][9] > 0) {
                    Hu3DModelCameraSet(lbl_1_bss_2CD0[lbl_1_bss_144[1][9] - 1], 1);
                }
            }
            if (lbl_1_bss_144[1][9] <= lbl_1_bss_144[0][9]) {
                if (lbl_1_bss_144[1][0] == 1 || lbl_1_bss_144[1][0] == 2) {
                    Hu3DModelCameraSet(lbl_1_bss_2CBC[lbl_1_bss_144[1][0] + 1], 3);
                }
            } else {
                if (lbl_1_bss_144[1][0] == 1 || lbl_1_bss_144[1][0] == 2) {
                    Hu3DModelCameraSet(lbl_1_bss_2CBC[lbl_1_bss_144[1][0] + 1], 2);
                }
            }
            lbl_1_bss_2B10[2] = 0;
            lbl_1_bss_2B10[3] = 0;
            lbl_1_data_2C[2] = 0;
            lbl_1_data_2C[3] = 0;
            lbl_1_bss_2418[2] = 0.0f;
            lbl_1_bss_2418[3] = 0.0f;
            lbl_1_data_3C[2] = 0;
            lbl_1_data_3C[3] = 0;
            lbl_1_bss_74[2].unk14 = 0;
            lbl_1_bss_74[3].unk14 = 0;
            lbl_1_bss_144[1][9]++;
            lbl_1_bss_2B30[1] = 0;
            lbl_1_data_14[1] = 0;
            lbl_1_data_A4[1] = 0;
            lbl_1_data_154[1]++;
            lbl_1_bss_28 = 0;
            if (lbl_1_bss_144[1][0] == 3) {
                Hu3DMotionSet(lbl_1_bss_2BF8, lbl_1_bss_2BF2[1]);
            }
        }
    }
}
/* Falling side object idx of team team (team 0: lbl_1_bss_1CE4 / model
 * lbl_1_bss_2D96, team 1: lbl_1_bss_1834 / lbl_1_bss_2D82). Called once per
 * frame while it drops: the first call plays SE 0x754 (latched in
 * lbl_1_bss_2728[team][idx]); while above the ground it falls 40 per frame
 * and is nudged +6 z away from any other object of the team within 220 in x
 * and z, its shadow model (2BCC / 2BB8) following on the ground. On landing
 * (y == 0) it marks the object live (2550 / 2528), starts the idle motion,
 * snaps the paired 2D2A / 2CDA model to C04 / 754 and decrements the team's
 * falling count lbl_1_data_64[team]. */
void fn_1_1ECC8(s32 team, s32 idx)
{
    s32 i;

    if (team == 0) {
        if (lbl_1_bss_2728[0][idx] == 0) {
            fn_1_2B1F8(0x754, lbl_1_bss_1CE4[idx].pos, 1, 0);
            lbl_1_bss_2728[0][idx] = 1;
        }
        Hu3DModelShadowDispOn(lbl_1_bss_2D96[idx]);
        Hu3DModelAttrReset(lbl_1_bss_2D96[idx], 1);
        if (lbl_1_bss_1CE4[idx].pos.y > 0.0f) {
            lbl_1_bss_1CE4[idx].unk54 = 0;
            for (i = 0; i < lbl_1_data_5C[0]; i++) {
                if (i != idx) {
                    if (220.0 >= fabs(lbl_1_bss_1CE4[idx].pos.x - lbl_1_bss_1CE4[i].pos.x)) {
                        if (220.0 >= fabs(lbl_1_bss_1CE4[idx].pos.z - lbl_1_bss_1CE4[i].pos.z)) {
                            lbl_1_bss_1CE4[idx].pos.z += 6.0;
                        }
                    }
                }
            }
            if (lbl_1_bss_26C0[0][idx] == 0) {
                lbl_1_bss_26C0[0][idx] = 1;
            }
            lbl_1_bss_1CE4[idx].pos.y -= 40.0;
            Hu3DModelPosSet(lbl_1_bss_2D96[idx], lbl_1_bss_1CE4[idx].pos.x, lbl_1_bss_1CE4[idx].pos.y,
                lbl_1_bss_1CE4[idx].pos.z);
            Hu3DModelPosSet(lbl_1_bss_2BCC[idx], lbl_1_bss_1CE4[idx].pos.x, 0.0f, lbl_1_bss_1CE4[idx].pos.z);
        }
        if (0.0f == lbl_1_bss_1CE4[idx].pos.y) {
            lbl_1_bss_1CE4[idx].unk54 = 0;
            lbl_1_bss_2550[idx] = 1;
            Hu3DMotionSet(lbl_1_bss_2D96[idx], lbl_1_bss_2C2E[3]);
            Hu3DModelAttrReset(lbl_1_bss_2D96[idx], 0x40000002);
            lbl_1_bss_1CE4[idx].pos.y = 0.0f;
            lbl_1_bss_C04[idx].pos.y = 0.0f;
            Hu3DModelPosSet(lbl_1_bss_2D96[idx], lbl_1_bss_1CE4[idx].pos.x, lbl_1_bss_1CE4[idx].pos.y,
                lbl_1_bss_1CE4[idx].pos.z);
            Hu3DModelPosSet(lbl_1_bss_2BCC[idx], lbl_1_bss_1CE4[idx].pos.x, lbl_1_bss_1CE4[idx].pos.y,
                lbl_1_bss_1CE4[idx].pos.z);
            Hu3DModelPosSet(lbl_1_bss_2D2A[idx][0], lbl_1_bss_C04[idx].pos.x, lbl_1_bss_C04[idx].pos.y,
                lbl_1_bss_C04[idx].pos.z);
            lbl_1_data_64[0]--;
            lbl_1_bss_2728[0][idx] = 0;
        }
    } else {
        if (lbl_1_bss_2728[1][idx] == 0) {
            fn_1_2B1F8(0x754, lbl_1_bss_1834[idx].pos, 2, 1);
            lbl_1_bss_2728[1][idx] = 1;
        }
        Hu3DModelShadowDispOn(lbl_1_bss_2D82[idx]);
        Hu3DModelAttrReset(lbl_1_bss_2D82[idx], 1);
        if (lbl_1_bss_1834[idx].pos.y > 0.0f) {
            lbl_1_bss_1834[idx].unk54 = 0;
            for (i = 0; i < lbl_1_data_5C[1]; i++) {
                if (i != idx) {
                    if (220.0 >= fabs(lbl_1_bss_1834[idx].pos.x - lbl_1_bss_1834[i].pos.x)) {
                        if (220.0 >= fabs(lbl_1_bss_1834[idx].pos.z - lbl_1_bss_1834[i].pos.z)) {
                            lbl_1_bss_1834[idx].pos.z += 6.0;
                        }
                    }
                }
            }
            lbl_1_bss_1834[idx].pos.y -= 40.0;
            Hu3DModelPosSet(lbl_1_bss_2D82[idx], lbl_1_bss_1834[idx].pos.x, lbl_1_bss_1834[idx].pos.y,
                lbl_1_bss_1834[idx].pos.z);
            Hu3DModelPosSet(lbl_1_bss_2BB8[idx], lbl_1_bss_1834[idx].pos.x, 0.0f, lbl_1_bss_1834[idx].pos.z);
            if (lbl_1_bss_26C0[1][idx] == 0) {
                lbl_1_bss_26C0[1][idx] = 1;
            }
        }
        if (0.0f == lbl_1_bss_1834[idx].pos.y) {
            lbl_1_bss_1834[idx].unk54 = 0;
            lbl_1_bss_2528[idx] = 1;
            Hu3DMotionSet(lbl_1_bss_2D82[idx], lbl_1_bss_2C2E[8]);
            Hu3DModelAttrReset(lbl_1_bss_2D82[idx], 0x40000002);
            lbl_1_bss_1834[idx].pos.y = 0.0f;
            lbl_1_bss_754[idx].pos.y = 0.0f;
            Hu3DModelPosSet(lbl_1_bss_2D82[idx], lbl_1_bss_1834[idx].pos.x, lbl_1_bss_1834[idx].pos.y,
                lbl_1_bss_1834[idx].pos.z);
            Hu3DModelPosSet(lbl_1_bss_2BB8[idx], lbl_1_bss_1834[idx].pos.x, lbl_1_bss_1834[idx].pos.y,
                lbl_1_bss_1834[idx].pos.z);
            Hu3DModelPosSet(lbl_1_bss_2CDA[idx][0], lbl_1_bss_754[idx].pos.x, lbl_1_bss_754[idx].pos.y,
                lbl_1_bss_754[idx].pos.z);
            lbl_1_data_64[1]--;
            lbl_1_bss_2728[1][idx] = 0;
        }
    }
}
/* Goal chaser step of team team ("g068m2-head", model lbl_1_bss_2C7C[team]).
 * Returns obj by value; fn_1_7D48 stores the result back in
 * lbl_1_bss_2194[team]. State in obj.unk38: 0 picks a direction (unk28: 0 +x,
 * 1 -x, forced away from the +-200 edges) and distance index (unk24), saves
 * the start x in unkC and goes to 2; 2 walks unk28 by speedTbl[unk50] until
 * distTbl[unk24] is covered or the x / section z box is hit, then 1; 1 on
 * frame 0 plays the drop motion and hangs the next unthrown group of three
 * goal pieces (lbl_1_bss_1B4[team][0..2], else [3..5]) on the head nulls
 * (state 1 or 2 by frandmod(10) < 7, arming lbl_1_bss_2B44[team][group]),
 * then waits waitTbl[0] frames (frozen while lbl_1_bss_2194[team].unk2C) and
 * goes back to 0. lbl_1_bss_2194[team].unk6C == 1 stops the walk. */
M775OBJ fn_1_1F794(M775OBJ obj, s32 team)
{
    s32 unusedA[4] = { 1, 0, 3, 2 };
    s32 waitTbl[4] = { 60, 40, 20, 10 };
    s32 unusedB[2] = { 1, 0 };
    f32 speedTbl[2] = { 4.0f, 6.0f };
    f32 distTbl[4] = { 150.0f, 200.0f, 300.0f, 400.0f };
    s32 i;
#ifdef TARGET_PC
    Vec headPos[6];
#else
    Vec headPos[3];
#endif

    if (obj.unk54 == 0) {
        if (obj.unk38 == 0) {
            obj.unk24 = frandmod(2);
            obj.unk28 = frandmod(2);
            obj.unkC = obj.pos.x;
            obj.unk10 = obj.pos.y;
            obj.unk14 = obj.pos.z;
            obj.unk38 = 2;
            obj.unk3C = 0;
            if (160.0 >= fabs(-200.0 - obj.pos.x)) {
                obj.unk28 = 0;
            } else if (160.0 >= fabs(200.0 - obj.pos.x)) {
                obj.unk28 = 1;
            }
        } else if (obj.unk38 == 1) {
            if (obj.unk3C == 0) {
                Hu3DMotionShiftSet(lbl_1_bss_2C7C[team], lbl_1_bss_2BFA[team][0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                if (lbl_1_bss_1B4[team][0].unk4C != 1 && lbl_1_bss_1B4[team][1].unk4C != 1
                    && lbl_1_bss_1B4[team][2].unk4C != 1) {
                    if (team == 0) {
                        lbl_1_bss_28A4[team][1] = 0;
                    } else {
                        lbl_1_bss_2818[team][1] = 0;
                    }
                    for (i = 0; i < 3; i++) {
                        Hu3DModelObjPosGet(lbl_1_bss_2C7C[team], lbl_1_data_438[0], &headPos[i]);
                        lbl_1_bss_1B4[team][i].pos.x = headPos[i].x;
                        lbl_1_bss_1B4[team][i].pos.y = 0.0f;
                        lbl_1_bss_1B4[team][i].pos.z = headPos[i].z;
                        Hu3DModelPosSetV(lbl_1_bss_2C52[team][i], &lbl_1_bss_1B4[team][i].pos);
                    }
                    lbl_1_bss_2B44[team][0] = 1;
                    if (frandmod(10) < 7) {
                        lbl_1_bss_1B4[team][0].unk4C = 1;
                        lbl_1_bss_1B4[team][1].unk4C = 1;
                        lbl_1_bss_1B4[team][2].unk4C = 1;
                        lbl_1_bss_1B4[team][0].unk38 = 1;
                        lbl_1_bss_1B4[team][1].unk38 = 1;
                        lbl_1_bss_1B4[team][2].unk38 = 1;
                        if (team == 0) {
                            lbl_1_bss_28A4[0][2] = 0;
                            lbl_1_bss_28A4[1][2] = 0;
                        } else {
                            lbl_1_bss_2818[0][2] = 0;
                            lbl_1_bss_2818[1][2] = 0;
                        }
                        lbl_1_data_90[team][0] = 0;
                        lbl_1_bss_2318[team][0] = 30.0f;
                        lbl_1_bss_2318[team][1] = 30.0f;
                        lbl_1_bss_2318[team][2] = 30.0f;
                    } else {
                        lbl_1_bss_1B4[team][0].unk4C = 2;
                        lbl_1_bss_1B4[team][1].unk4C = 2;
                        lbl_1_bss_1B4[team][2].unk4C = 2;
                        lbl_1_bss_1B4[team][0].unk38 = 2;
                        lbl_1_bss_1B4[team][1].unk38 = 2;
                        lbl_1_bss_1B4[team][2].unk38 = 2;
                        if (team == 0) {
                            lbl_1_bss_28A4[0][2] = 0;
                            lbl_1_bss_28A4[1][2] = 0;
                        } else {
                            lbl_1_bss_2818[0][2] = 0;
                            lbl_1_bss_2818[1][2] = 0;
                        }
                        lbl_1_data_90[team][0] = 0;
                    }
                } else if (lbl_1_bss_1B4[team][3].unk4C != 1 && lbl_1_bss_1B4[team][4].unk4C != 1
                           && lbl_1_bss_1B4[team][5].unk4C != 1) {
                    if (team == 0) {
                        lbl_1_bss_28A4[team][1] = 0;
                    } else {
                        lbl_1_bss_2818[team][1] = 0;
                    }
                    for (i = 3; i < 6; i++) {
                        Hu3DModelObjPosGet(lbl_1_bss_2C7C[team], lbl_1_data_438[0], &headPos[i]);
                        lbl_1_bss_1B4[team][i].pos.x = headPos[i].x;
                        lbl_1_bss_1B4[team][i].pos.y = 0.0f;
                        lbl_1_bss_1B4[team][i].pos.z = headPos[i].z;
                        Hu3DModelPosSetV(lbl_1_bss_2C52[team][i], &lbl_1_bss_1B4[team][i].pos);
                    }
                    lbl_1_bss_2B44[team][1] = 1;
                    if (frandmod(10) < 7) {
                        lbl_1_bss_1B4[team][3].unk4C = 1;
                        lbl_1_bss_1B4[team][4].unk4C = 1;
                        lbl_1_bss_1B4[team][5].unk4C = 1;
                        lbl_1_bss_1B4[team][3].unk38 = 1;
                        lbl_1_bss_1B4[team][4].unk38 = 1;
                        lbl_1_bss_1B4[team][5].unk38 = 1;
                        if (team == 0) {
                            lbl_1_bss_28A4[1][2] = 0;
                        } else {
                            lbl_1_bss_2818[1][2] = 0;
                        }
                        lbl_1_data_90[team][1] = 0;
                        lbl_1_bss_2318[team][3] = 30.0f;
                        lbl_1_bss_2318[team][4] = 30.0f;
                        lbl_1_bss_2318[team][5] = 30.0f;
                    } else {
                        lbl_1_bss_1B4[team][3].unk4C = 2;
                        lbl_1_bss_1B4[team][4].unk4C = 2;
                        lbl_1_bss_1B4[team][5].unk4C = 2;
                        lbl_1_bss_1B4[team][3].unk38 = 2;
                        lbl_1_bss_1B4[team][4].unk38 = 2;
                        lbl_1_bss_1B4[team][5].unk38 = 2;
                        if (team == 0) {
                            lbl_1_bss_28A4[1][2] = 0;
                        } else {
                            lbl_1_bss_2818[1][2] = 0;
                        }
                        lbl_1_data_90[team][1] = 0;
                    }
                } else if (team == 0) {
                    lbl_1_bss_28A4[team][1] = 0;
                } else {
                    lbl_1_bss_2818[team][1] = 0;
                }
            }
            if (waitTbl[0] > obj.unk3C) {
                if (lbl_1_bss_2194[team].unk2C == 0) {
                    obj.unk3C++;
                }
            } else {
                obj.unk38 = 0;
                obj.unk4C = 0;
            }
        } else if (lbl_1_bss_2194[team].unk6C != 1) {
            if (team == 0 && lbl_1_bss_28A4[team][1] != 1) {
                Hu3DMotionShiftSet(lbl_1_bss_2C7C[team], lbl_1_bss_2BFA[team][1], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                lbl_1_bss_28A4[team][1] = 1;
                lbl_1_bss_2848[team] = 1;
            }
            if (team == 1 && lbl_1_bss_2818[team][1] != 1) {
                Hu3DMotionShiftSet(lbl_1_bss_2C7C[team], lbl_1_bss_2BFA[team][1], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                lbl_1_bss_2818[team][1] = 1;
                lbl_1_bss_2848[team] = 1;
            }
            if (obj.unk28 == 0) {
                if (distTbl[obj.unk24] > fabs(obj.pos.x - obj.unkC)) {
                    obj.pos.x += speedTbl[obj.unk50];
                } else {
                    obj.unk38 = 1;
                }
            } else if (obj.unk28 == 1) {
                if (distTbl[obj.unk24] > fabs(obj.pos.x - obj.unkC)) {
                    obj.pos.x -= speedTbl[obj.unk50];
                } else {
                    obj.unk38 = 1;
                }
            }
            if (obj.pos.x > 165.0) {
                obj.pos.x = 165.0f;
                obj.unk38 = 1;
            }
            if (obj.pos.x < -145.0) {
                obj.pos.x = -145.0f;
                obj.unk38 = 1;
            }
            if (obj.pos.z < lbl_1_data_2A4[lbl_1_bss_144[team][9]]) {
                obj.pos.z = lbl_1_data_2A4[lbl_1_bss_144[team][9]];
                obj.unk38 = 1;
            }
            if (obj.pos.z > lbl_1_data_2BC[lbl_1_bss_144[team][9]]) {
                obj.pos.z = lbl_1_data_2BC[lbl_1_bss_144[team][9]];
                obj.unk38 = 1;
            }
        }
    }
    return obj;
}


/* Goal chaser run of team team for piece group group (pieces p0..p2 of
 * lbl_1_bss_1B4[team], here 0-2 or 3-5), called by fn_1_28844 while piece p0
 * is in state 2 (a and b and c are copies of the pieces, unused). Counts
 * lbl_1_data_13C[team] frames. Phase 1 (lbl_1_bss_2194[team].unk6C == 0):
 * run motion, the chaser walks +z 16 per frame until z >= -4750 or 50
 * frames pass, then unk6C = 1. Phase 2: waits until unk74 reaches 15, then
 * walks -z 8 per frame; at z <= -5400 it resets the pieces (unk38 / unk4C =
 * 0), the chaser (unk6C, unk74, unk2C), the driver flags of the group and
 * lbl_1_data_AC[team] = -1, and plays the idle motion. Both chaser models
 * follow the chaser position. */
void fn_1_20644(M775OBJ a, M775OBJ b, M775OBJ c, s32 p0, s32 p1, s32 p2, s32 group, s32 team)
{
    s32 waitMax = 15;

    if (lbl_1_bss_1B4[team][p0].unk4C == 2) {
        lbl_1_data_13C[team]++;
        if (lbl_1_bss_2194[team].unk6C == 0) {
            if (team == 0 && lbl_1_bss_28A4[group][1] != 1) {
                Hu3DMotionShiftSet(lbl_1_bss_2C7C[team], lbl_1_bss_2BFA[team][1], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                lbl_1_bss_28A4[group][1] = 1;
                lbl_1_bss_2848[team] = 1;
            } else if (team == 1 && lbl_1_bss_2818[group][1] != 1) {
                Hu3DMotionShiftSet(lbl_1_bss_2C7C[team], lbl_1_bss_2BFA[team][1], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                lbl_1_bss_2818[group][1] = 1;
                lbl_1_bss_2848[team] = 1;
            }
            if (lbl_1_bss_2194[team].pos.z < -4750.0) {
                lbl_1_bss_2194[team].pos.z += 16.0;
            } else {
                lbl_1_bss_2194[team].unk6C = 1;
                lbl_1_bss_2848[team] = 0;
                if (team == 0) {
                    lbl_1_bss_28A4[group][1] = 0;
                } else {
                    lbl_1_bss_2818[group][1] = 0;
                }
            }
            if (lbl_1_data_13C[team] > 50) {
                lbl_1_bss_2194[team].unk6C = 1;
                lbl_1_bss_2848[team] = 0;
                if (team == 0) {
                    lbl_1_bss_28A4[group][1] = 0;
                } else {
                    lbl_1_bss_2818[group][1] = 0;
                }
            }
        } else {
            if (team == 0 && lbl_1_bss_28A4[group][1] != 1) {
                Hu3DMotionShiftSet(lbl_1_bss_2C7C[team], lbl_1_bss_2BFA[team][1], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                lbl_1_bss_28A4[group][1] = 1;
                lbl_1_bss_2848[team] = 1;
            } else if (team == 1 && lbl_1_bss_2818[group][1] != 1) {
                Hu3DMotionShiftSet(lbl_1_bss_2C7C[team], lbl_1_bss_2BFA[team][1], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                lbl_1_bss_2818[group][1] = 1;
                lbl_1_bss_2848[team] = 1;
            }
            if (waitMax > lbl_1_bss_2194[team].unk74) {
                lbl_1_bss_2194[team].unk74++;
            } else {
                lbl_1_bss_2194[team].pos.z -= 8.0;
            }
            if (lbl_1_bss_2194[team].pos.z <= -5400.0) {
                lbl_1_data_13C[team] = 0;
                lbl_1_bss_2194[team].unk74 = 0;
                lbl_1_bss_1B4[team][p0].unk38 = 0;
                lbl_1_bss_1B4[team][p1].unk38 = 0;
                lbl_1_bss_1B4[team][p2].unk38 = 0;
                lbl_1_bss_1B4[team][p0].unk4C = 0;
                lbl_1_bss_1B4[team][p1].unk4C = 0;
                lbl_1_bss_1B4[team][p2].unk4C = 0;
                lbl_1_bss_2194[team].unk6C = 0;
                lbl_1_bss_2194[team].unk2C = 0;
                if (team == 0) {
                    Hu3DMotionShiftSet(lbl_1_bss_2C7C[team], lbl_1_bss_2BFA[team][0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                    lbl_1_bss_28A4[group][2] = 0;
                    lbl_1_bss_28A4[group][1] = 0;
                } else {
                    Hu3DMotionShiftSet(lbl_1_bss_2C7C[team], lbl_1_bss_2BFA[team][0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                    lbl_1_bss_2818[group][2] = 0;
                    lbl_1_bss_2818[group][1] = 0;
                }
                lbl_1_data_AC[team] = -1;
            }
        }
        Hu3DModelPosSetV(lbl_1_bss_2C7C[team], &lbl_1_bss_2194[team].pos);
        Hu3DModelPosSetV(lbl_1_bss_2C94[team], &lbl_1_bss_2194[team].pos);
    }
}

/* Flight of goal piece group p0..p2 of team team (a / b / c are copies of
 * lbl_1_bss_1B4[team][p0..p2]), called by fn_1_28844 every frame of a piece
 * group in state 1. Every piece still flying (unk38 == 1) moves +z 8 per
 * frame, p0 also -x 4 and p2 +x 4 (they fan out), and is shown; x / z of all
 * three copies are written back. Then fn_1_21578 lets the team's slots dodge
 * or pick up the pieces. A flying piece that leaves the section box
 * (80 past lbl_1_bss_194[team][3] in z, p0 past [0] - 80 in x, p2 past
 * [1] + 80 in x) lands: unk38 = 0, item state lbl_1_bss_27E8 = 2 (thrown,
 * fades out), chaser unfrozen (lbl_1_bss_2194[team].unk2C = 0), unk68 fade
 * counter started. Finally all three piece models follow their objects. */
void fn_1_20DDC(M775OBJ a, M775OBJ b, M775OBJ c, s32 p0, s32 p1, s32 p2, s32 team)
{
    if (lbl_1_bss_1B4[team][p0].unk38 == 1) {
        a.pos.x -= 4.0;
        a.pos.z += 8.0;
        Hu3DModelAttrReset(lbl_1_bss_2C52[team][p0], 1);
    }
    if (lbl_1_bss_1B4[team][p1].unk38 == 1) {
        b.pos.z += 8.0;
        Hu3DModelAttrReset(lbl_1_bss_2C52[team][p1], 1);
    }
    if (lbl_1_bss_1B4[team][p2].unk38 == 1) {
        c.pos.x += 4.0;
        c.pos.z += 8.0;
        Hu3DModelAttrReset(lbl_1_bss_2C52[team][p2], 1);
    }
    lbl_1_bss_1B4[team][p0].pos.x = a.pos.x;
    lbl_1_bss_1B4[team][p0].pos.z = a.pos.z;
    lbl_1_bss_1B4[team][p1].pos.x = b.pos.x;
    lbl_1_bss_1B4[team][p1].pos.z = b.pos.z;
    lbl_1_bss_1B4[team][p2].pos.x = c.pos.x;
    lbl_1_bss_1B4[team][p2].pos.z = c.pos.z;
    fn_1_21578(lbl_1_bss_1B4[team][p0], lbl_1_bss_1B4[team][p1], lbl_1_bss_1B4[team][p2], p0, p1, p2, team);
    if (lbl_1_bss_1B4[team][p1].unk38 == 1 && lbl_1_bss_1B4[team][p1].pos.z > 80.0f + lbl_1_bss_194[team][3]) {
        lbl_1_bss_1B4[team][p1].unk38 = 0;
        lbl_1_bss_27E8[team][p1] = 2;
        lbl_1_bss_2194[team].unk2C = 0;
        if (lbl_1_bss_1B4[team][p1].unk68 == 0) {
            lbl_1_bss_1B4[team][p1].unk68 = 1;
        }
    }
    if (lbl_1_bss_1B4[team][p0].unk38 == 1
        && (lbl_1_bss_1B4[team][p0].pos.x < lbl_1_bss_194[team][0] - 80.0f
            || lbl_1_bss_1B4[team][p0].pos.z > 80.0f + lbl_1_bss_194[team][3])) {
        lbl_1_bss_1B4[team][p0].unk38 = 0;
        lbl_1_bss_27E8[team][p0] = 2;
        lbl_1_bss_2194[team].unk2C = 0;
        if (lbl_1_bss_1B4[team][p0].unk68 == 0) {
            lbl_1_bss_1B4[team][p0].unk68 = 1;
        }
    }
    if (lbl_1_bss_1B4[team][p2].unk38 == 1
        && (lbl_1_bss_1B4[team][p2].pos.x > 80.0f + lbl_1_bss_194[team][1]
            || lbl_1_bss_1B4[team][p2].pos.z > 80.0f + lbl_1_bss_194[team][3])) {
        lbl_1_bss_1B4[team][p2].unk38 = 0;
        lbl_1_bss_27E8[team][p2] = 2;
        lbl_1_bss_2194[team].unk2C = 0;
        if (lbl_1_bss_1B4[team][p2].unk68 == 0) {
            lbl_1_bss_1B4[team][p2].unk68 = 1;
        }
    }
    Hu3DModelPosSetV(lbl_1_bss_2C52[team][p0], &lbl_1_bss_1B4[team][p0].pos);
    Hu3DModelPosSetV(lbl_1_bss_2C52[team][p1], &lbl_1_bss_1B4[team][p1].pos);
    Hu3DModelPosSetV(lbl_1_bss_2C52[team][p2], &lbl_1_bss_1B4[team][p2].pos);
}

/* Goal pieces p0..p2 (lbl_1_bss_1B4[team][p], copies a / b / c) against the
 * team's two slot characters. A free slot (lbl_1_data_4[slot] == 0) within
 * 60 in x and lbl_1_bss_2508[slot] in z of a piece re-targets its steering
 * 60 to the side away from it (clamped to x +-200, pushed back in from the
 * +-200 edges), state 2. Then a free, not blinking slot within 60 of a piece
 * picks it up: piece snaps to the slot, lbl_1_bss_1654[slot].unk60 = piece,
 * data_4[slot] = 2 (carrying), lbl_1_bss_27E8[team][p] = 2. */
void fn_1_21578(M775OBJ a, M775OBJ b, M775OBJ c, s32 p0, s32 p1, s32 p2, s32 team)
{
    M775OBJ chr0;
    M775OBJ piece0;
    M775OBJ chr1;
    M775OBJ piece1;
    M775OBJ chr2;
    M775OBJ piece2;
    f32 distA;
    f32 distB;
    f32 distC;
    s32 slot;
    s32 start;
    s32 end;

    if (team == 0) {
        start = 0;
        end = 2;
    }
    else {
        start = 2;
        end = 4;
    }
    for (slot = start; slot < end; slot++) {
        distA = sqrtf((a.pos.x - lbl_1_bss_1654[slot].pos.x) * (a.pos.x - lbl_1_bss_1654[slot].pos.x)
            + (a.pos.z - lbl_1_bss_1654[slot].pos.z) * (a.pos.z - lbl_1_bss_1654[slot].pos.z));
        distB = sqrtf((b.pos.x - lbl_1_bss_1654[slot].pos.x) * (b.pos.x - lbl_1_bss_1654[slot].pos.x)
            + (b.pos.z - lbl_1_bss_1654[slot].pos.z) * (b.pos.z - lbl_1_bss_1654[slot].pos.z));
        distC = sqrtf((c.pos.x - lbl_1_bss_1654[slot].pos.x) * (c.pos.x - lbl_1_bss_1654[slot].pos.x)
            + (c.pos.z - lbl_1_bss_1654[slot].pos.z) * (c.pos.z - lbl_1_bss_1654[slot].pos.z));
        if (lbl_1_data_4[slot] == 0) {
            piece0 = lbl_1_bss_1B4[team][p0];
            chr0 = lbl_1_bss_1654[slot];
            if (60.0 > fabs(chr0.pos.x - piece0.pos.x)
                && lbl_1_bss_2508[slot] > fabs(chr0.pos.z - piece0.pos.z)) {
                if (chr0.pos.x >= piece0.pos.x) {
                    lbl_1_bss_1654[slot].unk28 = 0;
                    lbl_1_bss_74[slot].unk28 = 60.0 + lbl_1_bss_1654[slot].pos.x;
                    if (lbl_1_bss_74[slot].unk28 > 200.0f) {
                        lbl_1_bss_74[slot].unk28 = 200.0f;
                    }
                    lbl_1_bss_74[slot].unk14 = 2;
                }
                else {
                    lbl_1_bss_1654[slot].unk28 = 1;
                    lbl_1_bss_74[slot].unk28 = lbl_1_bss_1654[slot].pos.x - 60.0;
                    if (lbl_1_bss_74[slot].unk28 < -200.0f) {
                        lbl_1_bss_74[slot].unk28 = -200.0f;
                    }
                    lbl_1_bss_74[slot].unk14 = 2;
                }
                if (-200.0 > chr0.pos.x - 80.0) {
                    lbl_1_bss_1654[slot].unk28 = 0;
                    lbl_1_bss_74[slot].unk28 = 60.0 + lbl_1_bss_1654[slot].pos.x;
                    lbl_1_bss_74[slot].unk14 = 2;
                }
                else if (200.0 < 80.0 + chr0.pos.x) {
                    lbl_1_bss_1654[slot].unk28 = 1;
                    lbl_1_bss_74[slot].unk28 = lbl_1_bss_1654[slot].pos.x - 60.0;
                    lbl_1_bss_74[slot].unk14 = 2;
                }
            }
            piece1 = lbl_1_bss_1B4[team][p1];
            chr1 = lbl_1_bss_1654[slot];
            if (60.0 > fabs(chr1.pos.x - piece1.pos.x)
                && lbl_1_bss_2508[slot] > fabs(chr1.pos.z - piece1.pos.z)) {
                if (chr1.pos.x >= piece1.pos.x) {
                    lbl_1_bss_1654[slot].unk28 = 0;
                    lbl_1_bss_74[slot].unk28 = 60.0 + lbl_1_bss_1654[slot].pos.x;
                    if (lbl_1_bss_74[slot].unk28 > 200.0f) {
                        lbl_1_bss_74[slot].unk28 = 200.0f;
                    }
                    lbl_1_bss_74[slot].unk14 = 2;
                }
                else {
                    lbl_1_bss_1654[slot].unk28 = 1;
                    lbl_1_bss_74[slot].unk28 = lbl_1_bss_1654[slot].pos.x - 60.0;
                    if (lbl_1_bss_74[slot].unk28 < -200.0f) {
                        lbl_1_bss_74[slot].unk28 = -200.0f;
                    }
                    lbl_1_bss_74[slot].unk14 = 2;
                }
                if (-200.0 > chr1.pos.x - 80.0) {
                    lbl_1_bss_1654[slot].unk28 = 0;
                    lbl_1_bss_74[slot].unk28 = 60.0 + lbl_1_bss_1654[slot].pos.x;
                    lbl_1_bss_74[slot].unk14 = 2;
                }
                else if (200.0 < 80.0 + chr1.pos.x) {
                    lbl_1_bss_1654[slot].unk28 = 1;
                    lbl_1_bss_74[slot].unk28 = lbl_1_bss_1654[slot].pos.x - 60.0;
                    lbl_1_bss_74[slot].unk14 = 2;
                }
            }
            piece2 = lbl_1_bss_1B4[team][p2];
            chr2 = lbl_1_bss_1654[slot];
            if (60.0 > fabs(chr2.pos.x - piece2.pos.x)
                && lbl_1_bss_2508[slot] > fabs((double)(chr2.pos.z - piece2.pos.z))) {
                if (chr2.pos.x >= piece2.pos.x) {
                    lbl_1_bss_1654[slot].unk28 = 0;
                    lbl_1_bss_74[slot].unk28 = 60.0 + lbl_1_bss_1654[slot].pos.x;
                    if (lbl_1_bss_74[slot].unk28 > 200.0f) {
                        lbl_1_bss_74[slot].unk28 = 200.0f;
                    }
                    lbl_1_bss_74[slot].unk14 = 2;
                }
                else {
                    lbl_1_bss_1654[slot].unk28 = 1;
                    lbl_1_bss_74[slot].unk28 = lbl_1_bss_1654[slot].pos.x - 60.0;
                    if (lbl_1_bss_74[slot].unk28 < -200.0f) {
                        lbl_1_bss_74[slot].unk28 = -200.0f;
                    }
                    lbl_1_bss_74[slot].unk14 = 2;
                }
                if (-200.0 > chr2.pos.x - 80.0) {
                    lbl_1_bss_1654[slot].unk28 = 0;
                    lbl_1_bss_74[slot].unk28 = 60.0 + lbl_1_bss_1654[slot].pos.x;
                    lbl_1_bss_74[slot].unk14 = 2;
                }
                else if (200.0 < 80.0 + chr2.pos.x) {
                    lbl_1_bss_1654[slot].unk28 = 1;
                    lbl_1_bss_74[slot].unk28 = lbl_1_bss_1654[slot].pos.x - 60.0;
                    lbl_1_bss_74[slot].unk14 = 2;
                }
            }
        }
        if (lbl_1_bss_2B10[slot] == 0 && 60.0 > distA && lbl_1_data_4[slot] == 0) {
            lbl_1_bss_1B4[team][p0].pos.x = lbl_1_bss_1654[slot].pos.x;
            lbl_1_bss_1B4[team][p0].pos.y = lbl_1_bss_1654[slot].pos.y;
            lbl_1_bss_1B4[team][p0].pos.z = lbl_1_bss_1654[slot].pos.z;
            Hu3DModelPosSet(lbl_1_bss_2C52[team][p0], lbl_1_bss_1B4[team][p0].pos.x, lbl_1_bss_1B4[team][p0].pos.y,
                lbl_1_bss_1B4[team][p0].pos.z);
            lbl_1_bss_1654[slot].unk60 = p0;
            lbl_1_bss_2718[p0] = 1;
            lbl_1_bss_1B4[team][p0].unk38 = 0;
            lbl_1_bss_2194[team].unk2C = 0;
            lbl_1_data_4[slot] = 2;
            lbl_1_bss_27E8[team][p0] = 2;
        }
        if (lbl_1_bss_2B10[slot] == 0 && 60.0 > distB && lbl_1_data_4[slot] == 0) {
            lbl_1_bss_1B4[team][p1].pos.x = lbl_1_bss_1654[slot].pos.x;
            lbl_1_bss_1B4[team][p1].pos.y = lbl_1_bss_1654[slot].pos.y;
            lbl_1_bss_1B4[team][p1].pos.z = lbl_1_bss_1654[slot].pos.z;
            Hu3DModelPosSet(lbl_1_bss_2C52[team][p1], lbl_1_bss_1B4[team][p1].pos.x, lbl_1_bss_1B4[team][p1].pos.y,
                lbl_1_bss_1B4[team][p1].pos.z);
            lbl_1_bss_1654[slot].unk60 = p1;
            lbl_1_bss_2718[p1] = 1;
            lbl_1_bss_1B4[team][p1].unk38 = 0;
            lbl_1_bss_2194[team].unk2C = 0;
            lbl_1_data_4[slot] = 2;
            lbl_1_bss_27E8[team][p1] = 2;
        }
        if (lbl_1_bss_2B10[slot] == 0 && 60.0 > distC && lbl_1_data_4[slot] == 0) {
            lbl_1_bss_1B4[team][p2].pos.x = lbl_1_bss_1654[slot].pos.x;
            lbl_1_bss_1B4[team][p2].pos.y = lbl_1_bss_1654[slot].pos.y;
            lbl_1_bss_1B4[team][p2].pos.z = lbl_1_bss_1654[slot].pos.z;
            Hu3DModelPosSet(lbl_1_bss_2C52[team][p2], lbl_1_bss_1B4[team][p2].pos.x, lbl_1_bss_1B4[team][p2].pos.y,
                lbl_1_bss_1B4[team][p2].pos.z);
            lbl_1_bss_1654[slot].unk60 = p2;
            lbl_1_bss_2718[p2] = 1;
            lbl_1_bss_1B4[team][p2].unk38 = 0;
            lbl_1_bss_2194[team].unk2C = 0;
            lbl_1_data_4[slot] = 2;
            lbl_1_bss_27E8[team][p2] = 2;
        }
    }
}

/* Steering of slot character slot (0-1 team 0, 2-3 team 1), run while its
 * team's lbl_1_bss_2B3C differs from the next entry of lbl_1_bss_144.
 * State machine in lbl_1_bss_74[slot].unk14: 0 picks a target x (course edge
 * +-250 or a lane x from tblA / tblB, whichever is farther), a target z
 * (dodge the teammate, never fall 300 behind the section front
 * lbl_1_bss_194[..][3]); 2 steps 10 per frame toward it (x / z speed in
 * lbl_1_bss_2468 / 2458, run / walk motion by speed, motion state in
 * lbl_1_data_3C), keeps 170 x 100 away from the teammate; reaching the target
 * x goes to 1, which idles lbl_1_bss_23E0[slot] frames, then back to 0.
 * lbl_1_data_4[slot] != 0 freezes the slot. The team 1 half uses smaller z
 * gaps (80 / 100 instead of 160 / 120) and drops a few checks. */
void fn_1_22B4C(s32 slot)
{
    f32 tblA[4] = { -100.0f, -80.0f, -50.0f, 0.0f };
    f32 tblB[4] = { 100.0f, 80.0f, 50.0f, -50.0f };
    s32 other;
    f32 distA;
    f32 distB;
    f32 speed;

    if (slot < 2 && lbl_1_bss_2B3C[0] != (&lbl_1_bss_144[0][1])[lbl_1_bss_144[0][0]]) {
        if (slot == 0) {
            other = 1;
        } else {
            other = 0;
        }
        if (lbl_1_bss_74[slot].unk14 == 0 && lbl_1_data_4[slot] == 0) {
            if (lbl_1_bss_1654[slot].pos.x <= lbl_1_bss_1654[other].pos.x) {
                distA = fabs(-250.0 - lbl_1_bss_1654[slot].pos.x);
                distB = fabs(tblB[lbl_1_bss_74[slot].unk18] - lbl_1_bss_1654[slot].pos.x);
                if (distA > distB) {
                    lbl_1_bss_74[slot].unk28 = -250.0f;
                } else {
                    lbl_1_bss_74[slot].unk28 = tblB[lbl_1_bss_74[slot].unk18];
                }
                if (160.0 > fabs(lbl_1_bss_1654[slot].pos.z - lbl_1_bss_1654[other].pos.z)) {
                    if (frandmod(2) == 1) {
                        lbl_1_bss_74[slot].unk30 = lbl_1_bss_1654[slot].pos.z - 120.0;
                    } else {
                        lbl_1_bss_74[slot].unk30 = 120.0 + lbl_1_bss_1654[slot].pos.z;
                    }
                }
                if (lbl_1_bss_194[lbl_1_bss_2B38][3] - 300.0 >= lbl_1_bss_1654[slot].pos.z) {
                    lbl_1_bss_74[slot].unk30 = 100.0 + lbl_1_bss_1654[slot].pos.z;
                }
                if (200.0 >= fabs(lbl_1_bss_1654[slot].pos.x - lbl_1_bss_1654[other].pos.x)
                    && 160.0 >= fabs(lbl_1_bss_1654[slot].pos.z - lbl_1_bss_1654[other].pos.z)) {
                    if (lbl_1_bss_1654[slot].pos.x < lbl_1_bss_1654[other].pos.x) {
                        lbl_1_bss_74[slot].unk28 = -250.0f;
                    } else {
                        lbl_1_bss_74[slot].unk28 = 250.0f;
                    }
                }
            } else {
                distA = fabs(tblA[lbl_1_bss_74[slot].unk18] - lbl_1_bss_1654[slot].pos.x);
                distB = fabs(250.0 - lbl_1_bss_1654[slot].pos.x);
                if (distA > distB) {
                    lbl_1_bss_74[slot].unk28 = tblA[lbl_1_bss_74[slot].unk18];
                } else {
                    lbl_1_bss_74[slot].unk28 = 250.0f;
                }
                if (160.0 > fabs(lbl_1_bss_1654[slot].pos.z - lbl_1_bss_1654[other].pos.z)) {
                    if (frandmod(2) == 1) {
                        lbl_1_bss_74[slot].unk30 = lbl_1_bss_1654[slot].pos.z - 120.0;
                    } else {
                        lbl_1_bss_74[slot].unk30 = 120.0 + lbl_1_bss_1654[slot].pos.z;
                    }
                }
                if (200.0 >= fabs(lbl_1_bss_1654[slot].pos.x - lbl_1_bss_1654[other].pos.x)
                    && 160.0 >= fabs(lbl_1_bss_1654[slot].pos.z - lbl_1_bss_1654[other].pos.z)) {
                    if (lbl_1_bss_1654[slot].pos.x < lbl_1_bss_1654[other].pos.x) {
                        lbl_1_bss_74[slot].unk28 = -250.0f;
                    } else {
                        lbl_1_bss_74[slot].unk28 = 250.0f;
                    }
                }
            }
            lbl_1_bss_74[slot].unk1C.x = lbl_1_bss_1654[slot].pos.x;
            lbl_1_bss_74[slot].unk1C.y = lbl_1_bss_1654[slot].pos.y;
            lbl_1_bss_74[slot].unk1C.z = lbl_1_bss_1654[slot].pos.z;
            lbl_1_bss_74[slot].unk14 = 2;
            lbl_1_bss_74[slot].unk8 = 0;
            if (80.0 >= fabs(-250.0 - lbl_1_bss_1654[slot].pos.x)) {
                lbl_1_bss_74[slot].unk0 = 0;
            } else if (80.0 >= fabs(250.0 - lbl_1_bss_1654[slot].pos.x)) {
                lbl_1_bss_74[slot].unk0 = 1;
            } else if (lbl_1_bss_1654[slot].pos.z > lbl_1_bss_194[lbl_1_bss_2B38][3]) {
                lbl_1_bss_74[slot].unk0 = 3;
            } else if (lbl_1_bss_1654[slot].pos.z < lbl_1_bss_194[lbl_1_bss_2B38][2]) {
                lbl_1_bss_74[slot].unk0 = 2;
            }
        } else if (lbl_1_bss_74[slot].unk14 == 1) {
            if (lbl_1_data_4[slot] == 0) {
                CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][0]);
                if (lbl_1_bss_23E0[slot] > lbl_1_bss_74[slot].unk8) {
                    lbl_1_bss_2468[slot] = 0.0f;
                    lbl_1_bss_2458[slot] = 0.0f;
                    lbl_1_bss_74[slot].unk8++;
                } else {
                    lbl_1_data_3C[slot] = 0;
                    lbl_1_bss_74[slot].unk14 = 0;
                    lbl_1_data_2D4[slot] = 1000.0f;
                }
            }
        } else if (lbl_1_data_4[slot] == 0) {
            if (10.0 <= fabs(lbl_1_bss_74[slot].unk28 - lbl_1_bss_1654[slot].pos.x)) {
                if (lbl_1_bss_74[slot].unk28 > lbl_1_bss_1654[slot].pos.x) {
                    lbl_1_bss_1654[slot].unkC = lbl_1_bss_1654[slot].pos.x;
                    lbl_1_bss_2468[slot] = 10.0f;
                    lbl_1_bss_1654[slot].pos.x += lbl_1_bss_2468[slot];
                    Hu3DModelPosSetV(lbl_1_bss_2E24[slot], &lbl_1_bss_1654[slot].pos);
                } else {
                    lbl_1_bss_1654[slot].unkC = lbl_1_bss_1654[slot].pos.x;
                    lbl_1_bss_2468[slot] = -10.0f;
                    lbl_1_bss_1654[slot].pos.x += lbl_1_bss_2468[slot];
                    Hu3DModelPosSetV(lbl_1_bss_2E24[slot], &lbl_1_bss_1654[slot].pos);
                }
            } else {
                lbl_1_bss_2468[slot] = 0.0f;
                lbl_1_bss_74[slot].unk14 = 1;
            }
            if (170.0 >= fabs(lbl_1_bss_1654[slot].pos.x - lbl_1_bss_1654[other].pos.x)
                && 100.0 >= fabs(lbl_1_bss_1654[slot].pos.z - lbl_1_bss_1654[other].pos.z)) {
                if (lbl_1_bss_1654[slot].pos.x < lbl_1_bss_1654[other].pos.x) {
                    lbl_1_bss_2468[slot] = -10.0f;
                    lbl_1_bss_74[slot].unk28 = -250.0f;
                } else {
                    lbl_1_bss_2468[slot] = 10.0f;
                    lbl_1_bss_74[slot].unk28 = 250.0f;
                }
            }
            if (10.0 <= fabs(lbl_1_bss_74[slot].unk30 - lbl_1_bss_1654[slot].pos.z)) {
                if (lbl_1_bss_74[slot].unk30 > lbl_1_bss_1654[slot].pos.z) {
                    lbl_1_bss_2458[slot] = 10.0f;
                    lbl_1_bss_1654[slot].pos.z += lbl_1_bss_2458[slot];
                    Hu3DModelPosSetV(lbl_1_bss_2E24[slot], &lbl_1_bss_1654[slot].pos);
                } else {
                    lbl_1_bss_2458[slot] = -10.0f;
                    lbl_1_bss_1654[slot].pos.z += lbl_1_bss_2458[slot];
                    Hu3DModelPosSetV(lbl_1_bss_2E24[slot], &lbl_1_bss_1654[slot].pos);
                }
            } else {
                lbl_1_bss_2458[slot] = 0.0f;
            }
            if (lbl_1_bss_194[lbl_1_bss_2B38][3] - 300.0 >= lbl_1_bss_1654[slot].pos.z) {
                lbl_1_bss_74[slot].unk30 = 100.0 + lbl_1_bss_1654[slot].pos.z;
                lbl_1_bss_2458[slot] = 10.0f;
            }
            if (0.0f != lbl_1_bss_2468[slot] || 0.0f != lbl_1_bss_2458[slot]) {
                speed = lbl_1_bss_2468[slot] * lbl_1_bss_2468[slot] + lbl_1_bss_2458[slot] * lbl_1_bss_2458[slot];
                if (speed > 25.0f) {
                    if (lbl_1_data_3C[slot] != 1) {
                        CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][2]);
                        lbl_1_data_3C[slot] = 1;
                    }
                } else if (speed > 0.001) {
                    if (lbl_1_data_3C[slot] != 2) {
                        CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][1]);
                        lbl_1_data_3C[slot] = 2;
                    }
                }
            } else if (lbl_1_data_3C[slot] != 0 && lbl_1_data_4[slot] == 0 && 0.0f == lbl_1_bss_2468[slot]
                       && 0.0f == lbl_1_bss_2458[slot]) {
                if (slot >= 2 && lbl_1_bss_2B3C[1] != (&lbl_1_bss_144[1][1])[lbl_1_bss_144[1][0]]) {
                    CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][0]);
                }
                lbl_1_data_3C[slot] = 0;
            }
        }
    }
    if (slot >= 2 && lbl_1_bss_2B3C[1] != (&lbl_1_bss_144[1][1])[lbl_1_bss_144[1][0]]) {
        if (slot == 2) {
            other = 3;
        } else {
            other = 2;
        }
        if (lbl_1_bss_74[slot].unk14 == 0 && lbl_1_data_4[slot] == 0) {
            if (lbl_1_bss_1654[slot].pos.x <= lbl_1_bss_1654[other].pos.x) {
                distA = fabs(-250.0 - lbl_1_bss_1654[slot].pos.x);
                distB = fabs(tblB[lbl_1_bss_74[slot].unk18] - lbl_1_bss_1654[slot].pos.x);
                if (distA > distB) {
                    lbl_1_bss_74[slot].unk28 = -250.0f;
                } else {
                    lbl_1_bss_74[slot].unk28 = tblB[lbl_1_bss_74[slot].unk18];
                }
                if (80.0 > fabs(lbl_1_bss_1654[slot].pos.z - lbl_1_bss_1654[other].pos.z)) {
                    if (frandmod(2) == 1) {
                        lbl_1_bss_74[slot].unk30 = lbl_1_bss_1654[slot].pos.z - 100.0;
                    } else {
                        lbl_1_bss_74[slot].unk30 = 100.0 + lbl_1_bss_1654[slot].pos.z;
                    }
                }
                if (200.0 >= fabs(lbl_1_bss_1654[slot].pos.x - lbl_1_bss_1654[other].pos.x)
                    && 80.0 >= fabs(lbl_1_bss_1654[slot].pos.z - lbl_1_bss_1654[other].pos.z)) {
                    if (lbl_1_bss_1654[slot].pos.x < lbl_1_bss_1654[other].pos.x) {
                        lbl_1_bss_74[slot].unk28 = -250.0f;
                    } else {
                        lbl_1_bss_74[slot].unk28 = 250.0f;
                    }
                }
            } else {
                distA = fabs(tblA[lbl_1_bss_74[slot].unk18] - lbl_1_bss_1654[slot].pos.x);
                distB = fabs(250.0 - lbl_1_bss_1654[slot].pos.x);
                if (distA > distB) {
                    lbl_1_bss_74[slot].unk28 = tblA[lbl_1_bss_74[slot].unk18];
                } else {
                    lbl_1_bss_74[slot].unk28 = 250.0f;
                }
                if (80.0 > fabs(lbl_1_bss_1654[slot].pos.z - lbl_1_bss_1654[other].pos.z)) {
                    if (frandmod(2) == 1) {
                        lbl_1_bss_74[slot].unk30 = lbl_1_bss_1654[slot].pos.z - 100.0;
                    } else {
                        lbl_1_bss_74[slot].unk30 = 100.0 + lbl_1_bss_1654[slot].pos.z;
                    }
                }
            }
            lbl_1_bss_74[slot].unk1C.x = lbl_1_bss_1654[slot].pos.x;
            lbl_1_bss_74[slot].unk1C.y = lbl_1_bss_1654[slot].pos.y;
            lbl_1_bss_74[slot].unk1C.z = lbl_1_bss_1654[slot].pos.z;
            lbl_1_bss_74[slot].unk14 = 2;
            lbl_1_bss_74[slot].unk8 = 0;
            if (80.0 >= fabs(-250.0 - lbl_1_bss_1654[slot].pos.x)) {
                lbl_1_bss_74[slot].unk0 = 0;
            } else if (80.0 >= fabs(250.0 - lbl_1_bss_1654[slot].pos.x)) {
                lbl_1_bss_74[slot].unk0 = 1;
            } else if (lbl_1_bss_1654[slot].pos.z > lbl_1_bss_194[lbl_1_bss_2B38][3]) {
                lbl_1_bss_74[slot].unk0 = 3;
            } else if (lbl_1_bss_1654[slot].pos.z < lbl_1_bss_194[lbl_1_bss_2B38][2]) {
                lbl_1_bss_74[slot].unk0 = 2;
            }
        } else if (lbl_1_bss_74[slot].unk14 == 1) {
            if (lbl_1_data_4[slot] == 0) {
                if (lbl_1_bss_74[slot].unk8 == 0) {
                    CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][0]);
                }
                if (lbl_1_bss_23E0[slot] > lbl_1_bss_74[slot].unk8) {
                    lbl_1_bss_2468[slot] = 0.0f;
                    lbl_1_bss_2458[slot] = 0.0f;
                    lbl_1_bss_74[slot].unk8++;
                } else {
                    lbl_1_data_3C[slot] = 0;
                    lbl_1_bss_74[slot].unk14 = 0;
                    lbl_1_data_2D4[slot] = 1000.0f;
                }
            }
        } else if (lbl_1_data_4[slot] == 0) {
            if (10.0 <= fabs(lbl_1_bss_74[slot].unk28 - lbl_1_bss_1654[slot].pos.x)) {
                if (lbl_1_bss_74[slot].unk28 > lbl_1_bss_1654[slot].pos.x) {
                    lbl_1_bss_1654[slot].unkC = lbl_1_bss_1654[slot].pos.x;
                    lbl_1_bss_2468[slot] = 10.0f;
                    lbl_1_bss_1654[slot].pos.x += lbl_1_bss_2468[slot];
                    Hu3DModelPosSetV(lbl_1_bss_2E24[slot], &lbl_1_bss_1654[slot].pos);
                } else {
                    lbl_1_bss_1654[slot].unkC = lbl_1_bss_1654[slot].pos.x;
                    lbl_1_bss_2468[slot] = -10.0f;
                    lbl_1_bss_1654[slot].pos.x += lbl_1_bss_2468[slot];
                    Hu3DModelPosSetV(lbl_1_bss_2E24[slot], &lbl_1_bss_1654[slot].pos);
                }
            } else {
                lbl_1_bss_2468[slot] = 0.0f;
                lbl_1_bss_2458[slot] = 0.0f;
                lbl_1_bss_74[slot].unk14 = 1;
            }
            if (170.0 >= fabs(lbl_1_bss_1654[slot].pos.x - lbl_1_bss_1654[other].pos.x)
                && 100.0 >= fabs(lbl_1_bss_1654[slot].pos.z - lbl_1_bss_1654[other].pos.z)) {
                if (lbl_1_bss_1654[slot].pos.x < lbl_1_bss_1654[other].pos.x) {
                    lbl_1_bss_2468[slot] = -10.0f;
                    lbl_1_bss_74[slot].unk28 = -250.0f;
                } else {
                    lbl_1_bss_2468[slot] = 10.0f;
                    lbl_1_bss_74[slot].unk28 = 250.0f;
                }
            }
            if (10.0 <= fabs(lbl_1_bss_74[slot].unk30 - lbl_1_bss_1654[slot].pos.z)) {
                if (lbl_1_bss_74[slot].unk30 > lbl_1_bss_1654[slot].pos.z) {
                    lbl_1_bss_2458[slot] = 10.0f;
                    lbl_1_bss_1654[slot].pos.z += lbl_1_bss_2458[slot];
                    Hu3DModelPosSetV(lbl_1_bss_2E24[slot], &lbl_1_bss_1654[slot].pos);
                } else {
                    lbl_1_bss_2458[slot] = -10.0f;
                    lbl_1_bss_1654[slot].pos.z += lbl_1_bss_2458[slot];
                    Hu3DModelPosSetV(lbl_1_bss_2E24[slot], &lbl_1_bss_1654[slot].pos);
                }
            } else {
                lbl_1_bss_2458[slot] = 0.0f;
            }
            if (lbl_1_bss_194[lbl_1_bss_2B38][3] - 300.0 >= lbl_1_bss_1654[slot].pos.z) {
                lbl_1_bss_74[slot].unk30 = 100.0 + lbl_1_bss_1654[slot].pos.z;
                lbl_1_bss_2458[slot] = 10.0f;
            }
            if (0.0f != lbl_1_bss_2468[slot] || 0.0f != lbl_1_bss_2458[slot]) {
                speed = lbl_1_bss_2468[slot] * lbl_1_bss_2468[slot] + lbl_1_bss_2458[slot] * lbl_1_bss_2458[slot];
                if (speed > 25.0f) {
                    if (lbl_1_data_3C[slot] != 1) {
                        CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][2]);
                        lbl_1_data_3C[slot] = 1;
                    }
                } else if (speed > 0.001) {
                    if (lbl_1_data_3C[slot] != 2) {
                        CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][1]);
                        lbl_1_data_3C[slot] = 2;
                    }
                }
            } else if (lbl_1_data_3C[slot] != 0 && lbl_1_data_4[slot] == 0 && 0.0f == lbl_1_bss_2468[slot]
                       && 0.0f == lbl_1_bss_2458[slot]) {
                if (slot >= 2 && lbl_1_bss_2B3C[1] != (&lbl_1_bss_144[1][1])[lbl_1_bss_144[1][0]]) {
                    CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][0]);
                }
                lbl_1_data_3C[slot] = 0;
            }
        }
    }
}

/* Steering of slot character slot in the last section (the goal section,
 * lbl_1_bss_144[team][9] == 3), where the team's chaser lbl_1_bss_2194[team]
 * runs along with it. Same state machine as fn_1_22B4C (lbl_1_bss_74[slot].unk14:
 * 1 wait, 2 move; no pick state here). Every frame, when the chaser has moved
 * more than lbl_1_bss_24A8[slot] in x since the last pick (lbl_1_bss_22A0[slot].x)
 * and lbl_1_data_144[slot] is clear, a new x window is centred 85 to the
 * teammate's side of the chaser (lbl_1_bss_2498 centre, lbl_1_bss_2488 /
 * lbl_1_bss_2478 left / right edges, clamped to +-250) and the slot moves to
 * the left edge. It also dodges the teammate in z (80, capped at the section
 * front lbl_1_bss_194[..][3]), steps 10 off the course edges and never falls
 * 360 behind the front. Reaching the target x swaps to the other window edge.
 * The team 1 half drops the "not moving in z" check of the z dodge. */
void fn_1_25254(s32 slot)
{
    s32 other;
    f32 speed;

    if (slot < 2) {
        if (slot == 0) {
            other = 1;
        } else {
            other = 0;
        }
        if (lbl_1_data_4[slot] == 0 && lbl_1_bss_24A8[slot] < fabs(lbl_1_bss_22A0[slot].x - lbl_1_bss_2194[0].pos.x)
            && lbl_1_data_144[slot] == 0) {
            if (lbl_1_bss_1654[slot].pos.x < lbl_1_bss_1654[other].pos.x) {
                lbl_1_bss_2498[slot] = lbl_1_bss_2194[0].pos.x - 85.0;
                lbl_1_bss_2488[slot] = lbl_1_bss_2498[slot] - lbl_1_data_2B4;
                lbl_1_bss_2478[slot] = lbl_1_data_2B8 + lbl_1_bss_2498[slot];
            } else if (lbl_1_bss_1654[slot].pos.x > lbl_1_bss_1654[other].pos.x) {
                lbl_1_bss_2498[slot] = 85.0 + lbl_1_bss_2194[0].pos.x;
                lbl_1_bss_2488[slot] = lbl_1_bss_2498[slot] - lbl_1_data_2B8;
                lbl_1_bss_2478[slot] = lbl_1_data_2B4 + lbl_1_bss_2498[slot];
            } else if (lbl_1_bss_1654[slot].pos.x == lbl_1_bss_1654[other].pos.x) {
                if (lbl_1_bss_1654[slot].pos.z > lbl_1_bss_1654[other].pos.z) {
                    lbl_1_bss_2498[slot] = 85.0 + lbl_1_bss_2194[0].pos.x;
                    lbl_1_bss_2488[slot] = lbl_1_bss_2498[slot] - lbl_1_data_2B8;
                    lbl_1_bss_2478[slot] = lbl_1_data_2B4 + lbl_1_bss_2498[slot];
                } else {
                    lbl_1_bss_2498[slot] = lbl_1_bss_2194[0].pos.x - 85.0;
                    lbl_1_bss_2488[slot] = lbl_1_bss_2498[slot] - lbl_1_data_2B4;
                    lbl_1_bss_2478[slot] = lbl_1_data_2B8 + lbl_1_bss_2498[slot];
                }
            }
            if (lbl_1_bss_2488[slot] < -250.0) {
                lbl_1_bss_2488[slot] = -250.0f;
            }
            if (lbl_1_bss_2478[slot] > 250.0) {
                lbl_1_bss_2478[slot] = 250.0f;
            }
            lbl_1_bss_74[slot].unk28 = lbl_1_bss_2488[slot];
            lbl_1_bss_22A0[slot].x = lbl_1_bss_2194[0].pos.x;
            lbl_1_bss_74[slot].unk1C.x = lbl_1_bss_1654[slot].pos.x;
            lbl_1_bss_74[slot].unk1C.y = lbl_1_bss_1654[slot].pos.y;
            lbl_1_bss_74[slot].unk1C.z = lbl_1_bss_1654[slot].pos.z;
            lbl_1_bss_74[slot].unk14 = 2;
            lbl_1_bss_74[slot].unk8 = 0;
            lbl_1_data_3C[slot] = 0;
        }
        if (160.0 > fabs(lbl_1_bss_1654[slot].pos.z - lbl_1_bss_1654[other].pos.z) && 0.0 == lbl_1_bss_2458[slot]) {
            if (lbl_1_bss_1654[slot].pos.z > lbl_1_bss_1654[other].pos.z) {
                if (80.0 + lbl_1_bss_1654[slot].pos.z < lbl_1_bss_194[lbl_1_bss_2B38][3]) {
                    lbl_1_bss_74[slot].unk30 = 80.0 + lbl_1_bss_1654[slot].pos.z;
                } else {
                    lbl_1_bss_74[slot].unk30 = lbl_1_bss_194[lbl_1_bss_2B38][3];
                }
            } else {
                lbl_1_bss_74[slot].unk30 = lbl_1_bss_1654[slot].pos.z - 80.0;
            }
        }
        if (80.0 >= fabs(-250.0 - lbl_1_bss_1654[slot].pos.x) && lbl_1_data_144[slot] == 0) {
            lbl_1_bss_74[slot].unk0 = 0;
            lbl_1_bss_74[slot].unk28 = 10.0 + lbl_1_bss_1654[slot].pos.x;
        } else if (80.0 >= fabs(250.0 - lbl_1_bss_1654[slot].pos.x) && lbl_1_data_144[slot] == 0) {
            lbl_1_bss_74[slot].unk0 = 1;
            lbl_1_bss_74[slot].unk28 = lbl_1_bss_1654[slot].pos.x - 10.0;
        }
        if (lbl_1_bss_194[lbl_1_bss_2B38][3] - 360.0 >= lbl_1_bss_1654[slot].pos.z) {
            lbl_1_bss_74[slot].unk30 = 100.0 + lbl_1_bss_1654[slot].pos.z;
        }
        if (lbl_1_bss_74[slot].unk14 == 1) {
            if (lbl_1_data_4[slot] == 0) {
                if (lbl_1_bss_74[slot].unk8 == 0) {
                    CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][0]);
                }
                if (lbl_1_bss_23E0[slot] > lbl_1_bss_74[slot].unk8) {
                    lbl_1_bss_2468[slot] = 0.0f;
                    lbl_1_bss_2458[slot] = 0.0f;
                    lbl_1_bss_74[slot].unk8++;
                } else {
                    lbl_1_data_3C[slot] = 0;
                    lbl_1_bss_74[slot].unk14 = 0;
                    lbl_1_data_2D4[slot] = 1000.0f;
                }
            }
        } else if (lbl_1_data_4[slot] == 0) {
            if (10.0 <= fabs(lbl_1_bss_74[slot].unk28 - lbl_1_bss_1654[slot].pos.x)) {
                if (lbl_1_bss_74[slot].unk28 > lbl_1_bss_1654[slot].pos.x) {
                    lbl_1_bss_1654[slot].unkC = lbl_1_bss_1654[slot].pos.x;
                    lbl_1_bss_2468[slot] = 10.0f;
                    lbl_1_bss_1654[slot].pos.x += lbl_1_bss_2468[slot];
                    Hu3DModelPosSetV(lbl_1_bss_2E24[slot], &lbl_1_bss_1654[slot].pos);
                } else {
                    lbl_1_bss_1654[slot].unkC = lbl_1_bss_1654[slot].pos.x;
                    lbl_1_bss_2468[slot] = -10.0f;
                    lbl_1_bss_1654[slot].pos.x += lbl_1_bss_2468[slot];
                    Hu3DModelPosSetV(lbl_1_bss_2E24[slot], &lbl_1_bss_1654[slot].pos);
                }
            } else {
                if (10.0 > fabs(lbl_1_bss_2488[slot] - lbl_1_bss_1654[slot].pos.x)) {
                    lbl_1_bss_74[slot].unk28 = lbl_1_bss_2478[slot];
                } else if (10.0 > fabs(lbl_1_bss_2478[slot] - lbl_1_bss_1654[slot].pos.x)) {
                    lbl_1_bss_74[slot].unk28 = lbl_1_bss_2488[slot];
                }
                lbl_1_bss_2468[slot] = 0.0f;
                lbl_1_data_144[slot] = 0;
            }
            if (10.0 <= fabs(lbl_1_bss_74[slot].unk30 - lbl_1_bss_1654[slot].pos.z)) {
                if (lbl_1_bss_74[slot].unk30 > lbl_1_bss_1654[slot].pos.z) {
                    lbl_1_bss_2458[slot] = 10.0f;
                    lbl_1_bss_1654[slot].pos.z += lbl_1_bss_2458[slot];
                    Hu3DModelPosSetV(lbl_1_bss_2E24[slot], &lbl_1_bss_1654[slot].pos);
                } else {
                    lbl_1_bss_2458[slot] = -10.0f;
                    lbl_1_bss_1654[slot].pos.z += lbl_1_bss_2458[slot];
                    Hu3DModelPosSetV(lbl_1_bss_2E24[slot], &lbl_1_bss_1654[slot].pos);
                }
            } else {
                lbl_1_bss_2458[slot] = 0.0f;
            }
            if (lbl_1_bss_194[lbl_1_bss_2B38][3] - 300.0 >= lbl_1_bss_1654[slot].pos.z) {
                lbl_1_bss_2458[slot] = 10.0f;
            }
            if (0.0f != lbl_1_bss_2468[slot] || 0.0f != lbl_1_bss_2458[slot]) {
                speed = lbl_1_bss_2468[slot] * lbl_1_bss_2468[slot] + lbl_1_bss_2458[slot] * lbl_1_bss_2458[slot];
                if (speed > 25.0f) {
                    if (lbl_1_data_3C[slot] != 1) {
                        CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][2]);
                        lbl_1_data_3C[slot] = 1;
                    }
                } else if (speed > 0.001) {
                    if (lbl_1_data_3C[slot] != 2) {
                        CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][1]);
                        lbl_1_data_3C[slot] = 2;
                    }
                }
            } else if (lbl_1_data_3C[slot] != 0 && lbl_1_data_4[slot] == 0 && 0.0f == lbl_1_bss_2468[slot]
                       && 0.0f == lbl_1_bss_2458[slot]) {
                if (slot >= 2 && lbl_1_bss_2B3C[1] != (&lbl_1_bss_144[1][1])[lbl_1_bss_144[1][0]]) {
                    CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][0]);
                }
                lbl_1_data_3C[slot] = 0;
                lbl_1_bss_74[slot].unk14 = 1;
                lbl_1_bss_74[slot].unk8 = 0;
            }
        }
    }
    if (slot >= 2) {
        if (slot == 2) {
            other = 3;
        } else {
            other = 2;
        }
        if (lbl_1_data_4[slot] == 0 && lbl_1_bss_24A8[slot] < fabs(lbl_1_bss_22A0[slot].x - lbl_1_bss_2194[1].pos.x)
            && lbl_1_data_144[slot] == 0) {
            if (lbl_1_bss_1654[slot].pos.x < lbl_1_bss_1654[other].pos.x) {
                lbl_1_bss_2498[slot] = lbl_1_bss_2194[1].pos.x - 85.0;
                lbl_1_bss_2488[slot] = lbl_1_bss_2498[slot] - lbl_1_data_2B4;
                lbl_1_bss_2478[slot] = lbl_1_data_2B8 + lbl_1_bss_2498[slot];
            } else if (lbl_1_bss_1654[slot].pos.x > lbl_1_bss_1654[other].pos.x) {
                lbl_1_bss_2498[slot] = 85.0 + lbl_1_bss_2194[1].pos.x;
                lbl_1_bss_2488[slot] = lbl_1_bss_2498[slot] - lbl_1_data_2B8;
                lbl_1_bss_2478[slot] = lbl_1_data_2B4 + lbl_1_bss_2498[slot];
            } else if (lbl_1_bss_1654[slot].pos.x == lbl_1_bss_1654[other].pos.x) {
                if (lbl_1_bss_1654[slot].pos.z > lbl_1_bss_1654[other].pos.z) {
                    lbl_1_bss_2498[slot] = 85.0 + lbl_1_bss_2194[1].pos.x;
                    lbl_1_bss_2488[slot] = lbl_1_bss_2498[slot] - lbl_1_data_2B8;
                    lbl_1_bss_2478[slot] = lbl_1_data_2B4 + lbl_1_bss_2498[slot];
                } else {
                    lbl_1_bss_2498[slot] = lbl_1_bss_2194[1].pos.x - 85.0;
                    lbl_1_bss_2488[slot] = lbl_1_bss_2498[slot] - lbl_1_data_2B4;
                    lbl_1_bss_2478[slot] = lbl_1_data_2B8 + lbl_1_bss_2498[slot];
                }
            }
            if (lbl_1_bss_2488[slot] < -250.0) {
                lbl_1_bss_2488[slot] = -250.0f;
            }
            if (lbl_1_bss_2478[slot] > 250.0) {
                lbl_1_bss_2478[slot] = 250.0f;
            }
            lbl_1_bss_74[slot].unk28 = lbl_1_bss_2488[slot];
            lbl_1_bss_22A0[slot].x = lbl_1_bss_2194[1].pos.x;
            lbl_1_bss_74[slot].unk1C.x = lbl_1_bss_1654[slot].pos.x;
            lbl_1_bss_74[slot].unk1C.y = lbl_1_bss_1654[slot].pos.y;
            lbl_1_bss_74[slot].unk1C.z = lbl_1_bss_1654[slot].pos.z;
            lbl_1_bss_74[slot].unk14 = 2;
            lbl_1_bss_74[slot].unk8 = 0;
            lbl_1_data_3C[slot] = 0;
        }
        if (160.0 > fabs(lbl_1_bss_1654[slot].pos.z - lbl_1_bss_1654[other].pos.z)) {
            if (lbl_1_bss_1654[slot].pos.z > lbl_1_bss_1654[other].pos.z) {
                if (80.0 + lbl_1_bss_1654[slot].pos.z < lbl_1_bss_194[lbl_1_bss_2B38][3]) {
                    lbl_1_bss_74[slot].unk30 = 80.0 + lbl_1_bss_1654[slot].pos.z;
                } else {
                    lbl_1_bss_74[slot].unk30 = lbl_1_bss_194[lbl_1_bss_2B38][3];
                }
            } else {
                lbl_1_bss_74[slot].unk30 = lbl_1_bss_1654[slot].pos.z - 80.0;
            }
        }
        if (80.0 >= fabs(-250.0 - lbl_1_bss_1654[slot].pos.x) && lbl_1_data_144[slot] == 0) {
            lbl_1_bss_74[slot].unk0 = 0;
            lbl_1_bss_74[slot].unk28 = 10.0 + lbl_1_bss_1654[slot].pos.x;
        } else if (80.0 >= fabs(250.0 - lbl_1_bss_1654[slot].pos.x) && lbl_1_data_144[slot] == 0) {
            lbl_1_bss_74[slot].unk0 = 1;
            lbl_1_bss_74[slot].unk28 = lbl_1_bss_1654[slot].pos.x - 10.0;
        }
        if (lbl_1_bss_194[lbl_1_bss_2B38][3] - 360.0 >= lbl_1_bss_1654[slot].pos.z) {
            lbl_1_bss_74[slot].unk30 = 100.0 + lbl_1_bss_1654[slot].pos.z;
        }
        if (lbl_1_bss_74[slot].unk14 == 1) {
            if (lbl_1_data_4[slot] == 0) {
                if (lbl_1_bss_74[slot].unk8 == 0) {
                    CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][0]);
                }
                if (lbl_1_bss_23E0[slot] > lbl_1_bss_74[slot].unk8) {
                    lbl_1_bss_2468[slot] = 0.0f;
                    lbl_1_bss_2458[slot] = 0.0f;
                    lbl_1_bss_74[slot].unk8++;
                } else {
                    lbl_1_data_3C[slot] = 0;
                    lbl_1_bss_74[slot].unk14 = 0;
                    lbl_1_data_2D4[slot] = 1000.0f;
                }
            }
        } else if (lbl_1_data_4[slot] == 0) {
            if (10.0 <= fabs(lbl_1_bss_74[slot].unk28 - lbl_1_bss_1654[slot].pos.x)) {
                if (lbl_1_bss_74[slot].unk28 > lbl_1_bss_1654[slot].pos.x) {
                    lbl_1_bss_1654[slot].unkC = lbl_1_bss_1654[slot].pos.x;
                    lbl_1_bss_2468[slot] = 10.0f;
                    lbl_1_bss_1654[slot].pos.x += lbl_1_bss_2468[slot];
                    Hu3DModelPosSetV(lbl_1_bss_2E24[slot], &lbl_1_bss_1654[slot].pos);
                } else {
                    lbl_1_bss_1654[slot].unkC = lbl_1_bss_1654[slot].pos.x;
                    lbl_1_bss_2468[slot] = -10.0f;
                    lbl_1_bss_1654[slot].pos.x += lbl_1_bss_2468[slot];
                    Hu3DModelPosSetV(lbl_1_bss_2E24[slot], &lbl_1_bss_1654[slot].pos);
                }
            } else {
                if (10.0 > fabs(lbl_1_bss_2488[slot] - lbl_1_bss_1654[slot].pos.x)) {
                    lbl_1_bss_74[slot].unk28 = lbl_1_bss_2478[slot];
                } else if (10.0 > fabs(lbl_1_bss_2478[slot] - lbl_1_bss_1654[slot].pos.x)) {
                    lbl_1_bss_74[slot].unk28 = lbl_1_bss_2488[slot];
                }
                lbl_1_bss_2468[slot] = 0.0f;
                lbl_1_data_144[slot] = 0;
            }
            if (10.0 <= fabs(lbl_1_bss_74[slot].unk30 - lbl_1_bss_1654[slot].pos.z)) {
                if (lbl_1_bss_74[slot].unk30 > lbl_1_bss_1654[slot].pos.z) {
                    lbl_1_bss_2458[slot] = 10.0f;
                    lbl_1_bss_1654[slot].pos.z += lbl_1_bss_2458[slot];
                    Hu3DModelPosSetV(lbl_1_bss_2E24[slot], &lbl_1_bss_1654[slot].pos);
                } else {
                    lbl_1_bss_2458[slot] = -10.0f;
                    lbl_1_bss_1654[slot].pos.z += lbl_1_bss_2458[slot];
                    Hu3DModelPosSetV(lbl_1_bss_2E24[slot], &lbl_1_bss_1654[slot].pos);
                }
            } else {
                lbl_1_bss_2458[slot] = 0.0f;
            }
            if (lbl_1_bss_194[lbl_1_bss_2B38][3] - 300.0 >= lbl_1_bss_1654[slot].pos.z) {
                lbl_1_bss_2458[slot] = 10.0f;
            }
            if (0.0f != lbl_1_bss_2468[slot] || 0.0f != lbl_1_bss_2458[slot]) {
                speed = lbl_1_bss_2468[slot] * lbl_1_bss_2468[slot] + lbl_1_bss_2458[slot] * lbl_1_bss_2458[slot];
                if (speed > 25.0f) {
                    if (lbl_1_data_3C[slot] != 1) {
                        CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][2]);
                        lbl_1_data_3C[slot] = 1;
                    }
                } else if (speed > 0.001) {
                    if (lbl_1_data_3C[slot] != 2) {
                        CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][1]);
                        lbl_1_data_3C[slot] = 2;
                    }
                }
            } else if (lbl_1_data_3C[slot] != 0 && lbl_1_data_4[slot] == 0 && 0.0f == lbl_1_bss_2468[slot]
                       && 0.0f == lbl_1_bss_2458[slot]) {
                if (slot >= 2 && lbl_1_bss_2B3C[1] != (&lbl_1_bss_144[1][1])[lbl_1_bss_144[1][0]]) {
                    CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][0]);
                }
                lbl_1_data_3C[slot] = 0;
                lbl_1_bss_74[slot].unk14 = 1;
                lbl_1_bss_74[slot].unk8 = 0;
            }
        }
    }
}

/* Throw prep of slot (COM throw in fn_1_7D48): while slot's team still has
 * obstacles standing this section (lbl_1_bss_2B3C[team] below the set count)
 * and slot is not stunned (data_4), the first item not yet thrown
 * (lbl_1_bss_1294[slot][n].unk4C == 0, n = 0 then 1) and no throw cooldown
 * (lbl_1_bss_2B20) gets thrown: it starts at the hand null
 * (lbl_1_data_408[team]) with model lbl_1_bss_2C80[slot][n] shown,
 * lbl_1_bss_2BA4[slot] = n, unk38 = 1 (off the hand), and the throw effects
 * lbl_1_bss_2C26 / lbl_1_bss_2C1E[slot] restart from frame 0. */
void fn_1_2791C(s32 slot)
{
    Vec objPos[4];

    if (slot < 2 && lbl_1_bss_2B3C[0] != M775_OBST_COUNT(0)) {
        Hu3DModelObjPosGet(lbl_1_bss_2E24[slot], lbl_1_data_408[0], &objPos[slot]);
        if (lbl_1_data_4[slot] == 0) {
            if (lbl_1_bss_1294[slot][0].unk4C == 0 && lbl_1_bss_2B20[slot] == 0) {
                lbl_1_bss_1294[slot][0].pos.x = objPos[slot].x;
                lbl_1_bss_1294[slot][0].pos.y = objPos[slot].y;
                lbl_1_bss_1294[slot][0].pos.z = objPos[slot].z;
                lbl_1_bss_2BA4[slot] = 0;
                lbl_1_bss_1294[slot][lbl_1_bss_2BA4[slot]].unk38 = 1;
                Hu3DModelPosSetV(lbl_1_bss_2C80[slot][lbl_1_bss_2BA4[slot]], &objPos[slot]);
                Hu3DModelAttrReset(lbl_1_bss_2C80[slot][lbl_1_bss_2BA4[slot]], 1);
                Hu3DMotionTimeSet(lbl_1_bss_2C26[slot], 0.0f);
                Hu3DModelAttrReset(lbl_1_bss_2C26[slot], 1);
                Hu3DModelPosSetV(lbl_1_bss_2C1E[slot], &objPos[slot]);
                Hu3DMotionTimeSet(lbl_1_bss_2C1E[slot], 0.0f);
                Hu3DModelAttrReset(lbl_1_bss_2C1E[slot], 1);
                lbl_1_bss_1294[slot][0].unk4C = 1;
            } else if (lbl_1_bss_1294[slot][1].unk4C == 0 && lbl_1_bss_2B20[slot] == 0) {
                lbl_1_bss_1294[slot][1].pos.x = objPos[slot].x;
                lbl_1_bss_1294[slot][1].pos.y = objPos[slot].y;
                lbl_1_bss_1294[slot][1].pos.z = objPos[slot].z;
                lbl_1_bss_2BA4[slot] = 1;
                lbl_1_bss_1294[slot][lbl_1_bss_2BA4[slot]].unk38 = 1;
                Hu3DModelPosSetV(lbl_1_bss_2C80[slot][lbl_1_bss_2BA4[slot]], &objPos[slot]);
                Hu3DModelAttrReset(lbl_1_bss_2C80[slot][lbl_1_bss_2BA4[slot]], 1);
                Hu3DMotionTimeSet(lbl_1_bss_2C26[slot], 0.0f);
                Hu3DModelAttrReset(lbl_1_bss_2C26[slot], 1);
                Hu3DModelPosSetV(lbl_1_bss_2C1E[slot], &objPos[slot]);
                Hu3DMotionTimeSet(lbl_1_bss_2C1E[slot], 0.0f);
                Hu3DModelAttrReset(lbl_1_bss_2C1E[slot], 1);
                lbl_1_bss_1294[slot][1].unk4C = 1;
            }
        }
    } else if (slot >= 2 && lbl_1_bss_2B3C[1] != M775_OBST_COUNT(1)) {
        Hu3DModelObjPosGet(lbl_1_bss_2E24[slot], lbl_1_data_408[1], &objPos[slot]);
        if (lbl_1_data_4[slot] == 0) {
            if (lbl_1_bss_1294[slot][0].unk4C == 0 && lbl_1_bss_2B20[slot] == 0) {
                lbl_1_bss_1294[slot][0].pos.x = objPos[slot].x;
                lbl_1_bss_1294[slot][0].pos.y = objPos[slot].y;
                lbl_1_bss_1294[slot][0].pos.z = objPos[slot].z;
                lbl_1_bss_2BA4[slot] = 0;
                lbl_1_bss_1294[slot][lbl_1_bss_2BA4[slot]].unk38 = 1;
                Hu3DModelPosSetV(lbl_1_bss_2C80[slot][lbl_1_bss_2BA4[slot]], &objPos[slot]);
                Hu3DModelAttrReset(lbl_1_bss_2C80[slot][lbl_1_bss_2BA4[slot]], 1);
                Hu3DMotionTimeSet(lbl_1_bss_2C26[slot], 0.0f);
                Hu3DModelAttrReset(lbl_1_bss_2C26[slot], 1);
                Hu3DModelPosSetV(lbl_1_bss_2C1E[slot], &objPos[slot]);
                Hu3DMotionTimeSet(lbl_1_bss_2C1E[slot], 0.0f);
                Hu3DModelAttrReset(lbl_1_bss_2C1E[slot], 1);
                lbl_1_bss_1294[slot][0].unk4C = 1;
            } else if (lbl_1_bss_1294[slot][1].unk4C == 0 && lbl_1_bss_2B20[slot] == 0) {
                lbl_1_bss_1294[slot][1].pos.x = objPos[slot].x;
                lbl_1_bss_1294[slot][1].pos.y = objPos[slot].y;
                lbl_1_bss_1294[slot][1].pos.z = objPos[slot].z;
                lbl_1_bss_2BA4[slot] = 1;
                lbl_1_bss_1294[slot][lbl_1_bss_2BA4[slot]].unk38 = 1;
                Hu3DModelPosSetV(lbl_1_bss_2C80[slot][lbl_1_bss_2BA4[slot]], &objPos[slot]);
                Hu3DModelAttrReset(lbl_1_bss_2C80[slot][lbl_1_bss_2BA4[slot]], 1);
                Hu3DMotionTimeSet(lbl_1_bss_2C26[slot], 0.0f);
                Hu3DModelAttrReset(lbl_1_bss_2C26[slot], 1);
                Hu3DModelPosSetV(lbl_1_bss_2C1E[slot], &objPos[slot]);
                Hu3DMotionTimeSet(lbl_1_bss_2C1E[slot], 0.0f);
                Hu3DModelAttrReset(lbl_1_bss_2C1E[slot], 1);
                lbl_1_bss_1294[slot][1].unk4C = 1;
            }
        }
    }
}

/* Head-drop step of obstacle idx of a team (team 0: lbl_1_bss_1CE4 / models
 * lbl_1_bss_2D96, team 1: lbl_1_bss_1834 / lbl_1_bss_2D82), run while its
 * state lbl_1_bss_2994 is 2 and unk54 is clear. Frame 10 of the unk2C counter:
 * drops the head model (lbl_1_bss_2D2A / 2CDA) at the "g068m3-head" hook
 * (C04 / 754 entry), sets the lbl_1_bss_2778 / 2B54 flags and plays SE 0x756
 * on that team's camera. From frame 23: back to the loop motion and idle. */
void fn_1_282E0(s32 team, s32 idx)
{
    Vec hookPos[2][10];

    if (team == 0 && lbl_1_bss_2994[0][idx] == 2 && lbl_1_bss_1CE4[idx].unk54 == 0) {
        lbl_1_bss_1CE4[idx].unk2C++;
        if (lbl_1_bss_1CE4[idx].unk2C == 10) {
            Hu3DModelObjPosGet(lbl_1_bss_2D96[idx], lbl_1_data_424[0], &hookPos[0][idx]);
            lbl_1_bss_C04[idx].pos.x = hookPos[0][idx].x;
            lbl_1_bss_C04[idx].pos.y = lbl_1_bss_1CE4[idx].pos.y;
            lbl_1_bss_C04[idx].pos.z = hookPos[0][idx].z;
            Hu3DModelPosSetV(lbl_1_bss_2D2A[idx][0], &lbl_1_bss_C04[idx].pos);
            Hu3DModelAttrReset(lbl_1_bss_2D2A[idx][0], 1);
            lbl_1_bss_2778[0][idx] = 1;
            lbl_1_bss_2B54[0][idx] = 1;
            fn_1_2B1F8(0x756, lbl_1_bss_1CE4[idx].pos, 1, 0);
        } else if (lbl_1_bss_1CE4[idx].unk2C >= 23) {
            Hu3DMotionShiftSet(lbl_1_bss_2D96[idx], lbl_1_bss_2C2E[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            lbl_1_bss_2994[0][idx] = 0;
            lbl_1_bss_1CE4[idx].unk4C = 0;
            lbl_1_bss_1CE4[idx].unk2C = 0;
            lbl_1_bss_29F8[idx][1] = 0;
        }
    }
    if (team == 1 && lbl_1_bss_2994[1][idx] == 2 && lbl_1_bss_1834[idx].unk54 == 0) {
        lbl_1_bss_1834[idx].unk2C++;
        if (lbl_1_bss_1834[idx].unk2C == 10) {
            Hu3DModelObjPosGet(lbl_1_bss_2D82[idx], lbl_1_data_424[0], &hookPos[1][idx]);
            lbl_1_bss_754[idx].pos.x = hookPos[1][idx].x;
            lbl_1_bss_754[idx].pos.y = lbl_1_bss_1834[idx].pos.y;
            lbl_1_bss_754[idx].pos.z = hookPos[1][idx].z;
            Hu3DModelPosSetV(lbl_1_bss_2CDA[idx][0], &lbl_1_bss_754[idx].pos);
            Hu3DModelAttrReset(lbl_1_bss_2CDA[idx][0], 1);
            lbl_1_bss_2778[1][idx] = 1;
            lbl_1_bss_2B54[1][idx] = 1;
            fn_1_2B1F8(0x756, lbl_1_bss_1834[idx].pos, 2, 1);
        } else if (lbl_1_bss_1834[idx].unk2C >= 23) {
            Hu3DMotionShiftSet(lbl_1_bss_2D82[idx], lbl_1_bss_2C2E[5], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            lbl_1_bss_2994[1][idx] = 0;
            lbl_1_bss_1834[idx].unk4C = 0;
            lbl_1_bss_1834[idx].unk2C = 0;
            lbl_1_bss_28CC[idx][1] = 0;
        }
    }
}

/* Goal chaser driver of team team for piece group group (0: pieces 0-2, 1: pieces 3-5 of
 * lbl_1_bss_1B4[team]), called by fn_1_7D48 while the group's driver flag is on. When the chaser
 * was just triggered (lbl_1_bss_2848[team] == 2) and lbl_1_data_AC[team] is not the other group,
 * the group takes the chaser (data_AC[team] = group) and counts lbl_1_bss_2194[team].unk2C: on
 * frame 10 it sets lbl_1_data_90[team][group] and, if the group's first piece hangs (unk4C == 1),
 * puts every piece not thrown into respawn state (lbl_1_bss_27E8 = 1) with SE 0x759 (team 0) /
 * 0x75A (team 1), else plays SE 0x75B / 0x75C. From frame 23 the chaser goes back to its idle
 * motion and releases (2848, unk2C, bss_2B44[team][0], data_AC = -1, bss_28A4[team][1]). Then,
 * once data_90[team][group] is set, a first piece in state 2 runs the chaser (fn_1_20644), else
 * the pieces fly (fn_1_20DDC). */
void fn_1_28844(s32 team, s32 group)
{
    s32 other;

    if (group == 0) {
        other = 1;
    } else {
        other = 0;
    }
    if (team == 0) {
        if (lbl_1_data_AC[0] != other && lbl_1_bss_2848[team] == 2) {
            lbl_1_data_AC[0] = group;
            lbl_1_bss_2194[team].unk2C++;
            if (10.0 == lbl_1_bss_2194[team].unk2C) {
                if (lbl_1_data_AC[0] == 0) {
                    lbl_1_data_90[0][0] = 1;
                    if (lbl_1_bss_1B4[0][0].unk4C == 1) {
                        if (lbl_1_bss_27E8[team][0] != 2) {
                            lbl_1_bss_27E8[team][0] = 1;
                        }
                        if (lbl_1_bss_27E8[team][1] != 2) {
                            lbl_1_bss_27E8[team][1] = 1;
                        }
                        if (lbl_1_bss_27E8[team][2] != 2) {
                            lbl_1_bss_27E8[team][2] = 1;
                        }
                        HuAudFXPlay(0x759);
                    } else {
                        HuAudFXPlay(0x75B);
                    }
                } else if (lbl_1_data_AC[0] == 1) {
                    lbl_1_data_90[0][1] = 1;
                    if (lbl_1_bss_1B4[0][3].unk4C == 1) {
                        if (lbl_1_bss_27E8[team][3] != 2) {
                            lbl_1_bss_27E8[team][3] = 1;
                        }
                        if (lbl_1_bss_27E8[team][4] != 2) {
                            lbl_1_bss_27E8[team][4] = 1;
                        }
                        if (lbl_1_bss_27E8[team][5] != 2) {
                            lbl_1_bss_27E8[team][5] = 1;
                        }
                        HuAudFXPlay(0x759);
                    } else {
                        HuAudFXPlay(0x75B);
                    }
                }
            } else if (23.0 <= lbl_1_bss_2194[team].unk2C) {
                Hu3DMotionShiftSet(lbl_1_bss_2C7C[0], lbl_1_bss_2BFA[0][0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                lbl_1_bss_2848[0] = 0;
                lbl_1_bss_2194[team].unk2C = 0;
                lbl_1_bss_2B44[team][0] = 0;
                lbl_1_data_AC[0] = -1;
                lbl_1_bss_28A4[0][1] = 0;
            }
        }
        if (group == 0 && lbl_1_data_90[0][0] == 1) {
            if (lbl_1_bss_1B4[0][0].unk4C == 2) {
                fn_1_20644(lbl_1_bss_1B4[0][0], lbl_1_bss_1B4[0][1], lbl_1_bss_1B4[0][2], 0, 1, 2, 0, 0);
            } else {
                fn_1_20DDC(lbl_1_bss_1B4[0][0], lbl_1_bss_1B4[0][1], lbl_1_bss_1B4[0][2], 0, 1, 2, 0);
            }
        } else if (group == 1 && lbl_1_data_90[0][1] == 1) {
            if (lbl_1_bss_1B4[0][3].unk4C == 2) {
                fn_1_20644(lbl_1_bss_1B4[0][3], lbl_1_bss_1B4[0][4], lbl_1_bss_1B4[0][5], 3, 4, 5, 1, 0);
            } else {
                fn_1_20DDC(lbl_1_bss_1B4[0][3], lbl_1_bss_1B4[0][4], lbl_1_bss_1B4[0][5], 3, 4, 5, 0);
            }
        }
    } else if (team == 1) {
        if (lbl_1_data_AC[1] != other && lbl_1_bss_2848[team] == 2) {
            lbl_1_data_AC[1] = group;
            lbl_1_bss_2194[team].unk2C++;
            if (10.0 == lbl_1_bss_2194[team].unk2C) {
                if (lbl_1_data_AC[1] == 0) {
                    lbl_1_data_90[1][0] = 1;
                    if (lbl_1_bss_1B4[1][0].unk4C == 1) {
                        if (lbl_1_bss_27E8[team][0] != 2) {
                            lbl_1_bss_27E8[team][0] = 1;
                        }
                        if (lbl_1_bss_27E8[team][1] != 2) {
                            lbl_1_bss_27E8[team][1] = 1;
                        }
                        if (lbl_1_bss_27E8[team][2] != 2) {
                            lbl_1_bss_27E8[team][2] = 1;
                        }
                        HuAudFXPlay(0x75A);
                    } else {
                        HuAudFXPlay(0x75C);
                    }
                } else if (lbl_1_data_AC[1] == 1) {
                    lbl_1_data_90[1][1] = 1;
                    if (lbl_1_bss_1B4[1][3].unk4C == 1) {
                        if (lbl_1_bss_27E8[team][3] != 2) {
                            lbl_1_bss_27E8[team][3] = 1;
                        }
                        if (lbl_1_bss_27E8[team][4] != 2) {
                            lbl_1_bss_27E8[team][4] = 1;
                        }
                        if (lbl_1_bss_27E8[team][5] != 2) {
                            lbl_1_bss_27E8[team][5] = 1;
                        }
                        HuAudFXPlay(0x75A);
                    } else {
                        HuAudFXPlay(0x75C);
                    }
                }
            } else if (23.0 <= lbl_1_bss_2194[team].unk2C) {
                Hu3DMotionShiftSet(lbl_1_bss_2C7C[1], lbl_1_bss_2BFA[1][0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                lbl_1_bss_2848[1] = 0;
                lbl_1_bss_2194[team].unk2C = 0;
                lbl_1_bss_2B44[team][0] = 0;
                lbl_1_data_AC[1] = -1;
                lbl_1_bss_28A4[1][1] = 0;
            }
        }
        if (group == 0 && lbl_1_data_90[1][0] == 1) {
            if (lbl_1_bss_1B4[1][0].unk4C == 2) {
                fn_1_20644(lbl_1_bss_1B4[1][0], lbl_1_bss_1B4[1][1], lbl_1_bss_1B4[1][2], 0, 1, 2, 0, 1);
            } else {
                fn_1_20DDC(lbl_1_bss_1B4[1][0], lbl_1_bss_1B4[1][1], lbl_1_bss_1B4[1][2], 0, 1, 2, 1);
            }
        } else if (group == 1 && lbl_1_data_90[1][1] == 1) {
            if (lbl_1_bss_1B4[1][3].unk4C == 2) {
                fn_1_20644(lbl_1_bss_1B4[1][3], lbl_1_bss_1B4[1][4], lbl_1_bss_1B4[1][5], 3, 4, 5, 1, 1);
            } else {
                fn_1_20DDC(lbl_1_bss_1B4[1][3], lbl_1_bss_1B4[1][4], lbl_1_bss_1B4[1][5], 3, 4, 5, 1);
            }
        }
    }
}

/* Unreferenced: plays seId at full volume, panned by where pos sits relative
 * to camera 1 (horizontal look-at, XZ direction). */
void fn_1_29614(s32 seId, Vec pos)
{
    Vec camPos;
    Vec camUp;
    Vec camTarget;
    Vec dir;
    Vec n;
    Mtx mtx;
    s32 vol = 127;
    s32 camNo = 1;
    f32 pan;

    Hu3DCameraPosGet(camNo, &camPos, &camUp, &camTarget);
    camTarget.y = camPos.y;
    PSVECSubtract(&pos, &camPos, &dir);
    dir.y = 0.0f;
    fn_1_29718(&dir, &n);
    C_MTXLookAt(mtx, &camPos, &camUp, &camTarget);
    PSMTXMultVecSR(mtx, &n, &n);
    pan = 127.0f * (1.0f + n.x) / 2.0f;
    HuAudFXPlayVolPan(seId, vol, (s16)pan);
}

/* Normalizes the XZ part of in into out (y = 0); a zero XZ length gives a zero vector. */
void fn_1_29718(Vec *in, Vec *out)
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

/* preWin part 1 (frames 30..89): the winning team's two characters walk off
 * to x = +-80 (whoever is left of the partner goes left) and z = -5000 over
 * 60 frames with motion 11; once past z = -5000 (data_104[slot]) they turn
 * 12 degrees a frame for frames 30..44 and face rot 0 at frame 45. Frame 30
 * also moves the section front bss_194[team][2] to -6960. */
void fn_1_298C8(s32 winner, s32 frame)
{
    s32 slot;
    s32 partner;

    if (winner == M775_WIN_TEAM0) {
        for (slot = 0; slot < 2; slot++) {
            if (slot == 0) {
                partner = 1;
            } else {
                partner = 0;
            }
            if (frame >= 30 && frame < 90) {
                if (frame == 30) {
                    lbl_1_bss_194[0][2] = -6960.0f;
                    if (lbl_1_bss_1654[slot].pos.x < lbl_1_bss_1654[partner].pos.x) {
                        lbl_1_bss_2448[slot] = (-80.0 - lbl_1_bss_1654[slot].pos.x) / 60.0;
                    } else {
                        lbl_1_bss_2448[slot] = (80.0 - lbl_1_bss_1654[slot].pos.x) / 60.0;
                    }
                    lbl_1_bss_2438[slot] = (-5000.0 - lbl_1_bss_1654[slot].pos.z) / 60.0;
                    CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][11]);
                }
                if (-5000.0 > lbl_1_bss_1654[slot].pos.z) {
                    lbl_1_data_104[slot] = 1;
                }
                if (lbl_1_data_104[slot] == 1 && frame >= 30 && frame < 45) {
                    lbl_1_data_15C[slot] -= 12.0;
                    Hu3DModelRotSet(lbl_1_bss_2E24[slot], 0.0f, lbl_1_data_15C[slot], 0.0f);
                } else if (lbl_1_data_104[slot] == 1 && frame == 45) {
                    Hu3DModelRotSet(lbl_1_bss_2E24[slot], 0.0f, 0.0f, 0.0f);
                }
                lbl_1_bss_1654[slot].pos.x += lbl_1_bss_2448[slot];
                lbl_1_bss_1654[slot].pos.z += lbl_1_bss_2438[slot];
                Hu3DModelPosSet(lbl_1_bss_2E24[slot], lbl_1_bss_1654[slot].pos.x, lbl_1_bss_1654[slot].pos.y, lbl_1_bss_1654[slot].pos.z);
            }
        }
    } else if (winner == M775_WIN_TEAM1) {
        for (slot = 2; slot < 4; slot++) {
            if (slot == 2) {
                partner = 3;
            } else {
                partner = 2;
            }
            if (frame >= 30 && frame < 90) {
                if (frame == 30) {
                    lbl_1_bss_194[1][2] = -6960.0f;
                    if (lbl_1_bss_1654[slot].pos.x < lbl_1_bss_1654[partner].pos.x) {
                        lbl_1_bss_2448[slot] = (-80.0 - lbl_1_bss_1654[slot].pos.x) / 60.0;
                    } else {
                        lbl_1_bss_2448[slot] = (80.0 - lbl_1_bss_1654[slot].pos.x) / 60.0;
                    }
                    lbl_1_bss_2438[slot] = (-5000.0 - lbl_1_bss_1654[slot].pos.z) / 60.0;
                    CharMotionSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][11]);
                }
                if (-5000.0 > lbl_1_bss_1654[slot].pos.z) {
                    lbl_1_data_104[slot] = 1;
                }
                if (lbl_1_data_104[slot] == 1 && frame >= 30 && frame < 45) {
                    lbl_1_data_15C[slot] -= 12.0;
                    Hu3DModelRotSet(lbl_1_bss_2E24[slot], 0.0f, lbl_1_data_15C[slot], 0.0f);
                } else if (lbl_1_data_104[slot] == 1 && frame == 45) {
                    Hu3DModelRotSet(lbl_1_bss_2E24[slot], 0.0f, 0.0f, 0.0f);
                }
                lbl_1_bss_1654[slot].pos.x += lbl_1_bss_2448[slot];
                lbl_1_bss_1654[slot].pos.z += lbl_1_bss_2438[slot];
                Hu3DModelPosSet(lbl_1_bss_2E24[slot], lbl_1_bss_1654[slot].pos.x, lbl_1_bss_1654[slot].pos.y, lbl_1_bss_1654[slot].pos.z);
            }
        }
    }
}

/* preWin part 2 (frames 90..209): the winning team's characters walk on to
 * z = -6390 over 120 frames (motion 11 shifted in over 8 frames, looping);
 * the team camera (CenterM[team].z) slides to -5955 alongside and the first
 * slot of the team also drags the shadow camera (bss_68 / bss_44 z) back by
 * 14.5 a frame. Characters past z = -5000 turn back 12 degrees a frame for
 * frames 90..104 and face 180 at frame 105. */
void fn_1_2A040(s32 winner, s32 frame)
{
    s32 slot;

    if (winner == M775_WIN_TEAM0) {
        for (slot = 0; slot < 2; slot++) {
            if (frame >= 90 && frame < 210) {
                if (frame == 90) {
                    CharMotionShiftSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][11], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                    lbl_1_bss_2438[slot] = (-6390.0 - lbl_1_bss_1654[slot].pos.z) / 120.0;
                    lbl_1_bss_2430[0] = (-5955.0 - CenterM[0].z) / 120.0;
                    lbl_1_bss_2428[0] = 14.5f;
                }
                lbl_1_bss_1654[slot].pos.z += lbl_1_bss_2438[slot];
                if (slot == 0) {
                    CenterM[0].z += lbl_1_bss_2430[0];
                    lbl_1_bss_68.x = 0.0f;
                    lbl_1_bss_68.y = 10000.0f;
                    lbl_1_bss_68.z -= lbl_1_bss_2428[0];
                    lbl_1_bss_50.x = 0.0f;
                    lbl_1_bss_50.y = 1.0f;
                    lbl_1_bss_50.z = 0.0f;
                    lbl_1_bss_44.x = 0.1f;
                    lbl_1_bss_44.y = 0.0f;
                    lbl_1_bss_44.z -= lbl_1_bss_2428[0];
                    Hu3DShadowMultiPosSet(&lbl_1_bss_68, &lbl_1_bss_50, &lbl_1_bss_44, 1);
                }
                if (lbl_1_data_104[slot] == 1 && frame >= 90 && frame < 105) {
                    lbl_1_data_15C[slot] += 12.0;
                    Hu3DModelRotSet(lbl_1_bss_2E24[slot], 0.0f, lbl_1_data_15C[slot], 0.0f);
                } else if (lbl_1_data_104[slot] == 1 && frame == 105) {
                    Hu3DModelRotSet(lbl_1_bss_2E24[slot], 0.0f, 180.0f, 0.0f);
                }
                Hu3DModelPosSet(lbl_1_bss_2E24[slot], lbl_1_bss_1654[slot].pos.x, lbl_1_bss_1654[slot].pos.y, lbl_1_bss_1654[slot].pos.z);
            }
        }
    } else if (winner == M775_WIN_TEAM1) {
        for (slot = 2; slot < 4; slot++) {
            if (frame >= 90 && frame < 210) {
                if (frame == 90) {
                    CharMotionShiftSet(lbl_1_bss_2C4A[slot], lbl_1_bss_2DB4[slot][11], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                    lbl_1_bss_2438[slot] = (-6390.0 - lbl_1_bss_1654[slot].pos.z) / 120.0;
                    lbl_1_bss_2430[1] = (-5955.0 - CenterM[1].z) / 120.0;
                    lbl_1_bss_2428[1] = 14.5f;
                }
                lbl_1_bss_1654[slot].pos.z += lbl_1_bss_2438[slot];
                if (slot == 2) {
                    CenterM[1].z += lbl_1_bss_2430[1];
                    lbl_1_bss_5C.x = 0.0f;
                    lbl_1_bss_5C.y = 10000.0f;
                    lbl_1_bss_5C.z -= lbl_1_bss_2428[1];
                    lbl_1_bss_50.x = 0.0f;
                    lbl_1_bss_50.y = 1.0f;
                    lbl_1_bss_50.z = 0.0f;
                    lbl_1_bss_38.x = 0.1f;
                    lbl_1_bss_38.y = 0.0f;
                    lbl_1_bss_38.z -= lbl_1_bss_2428[1];
                    Hu3DShadowMultiPosSet(&lbl_1_bss_5C, &lbl_1_bss_50, &lbl_1_bss_38, 2);
                }
                if (lbl_1_data_104[slot] == 1 && frame >= 90 && frame < 105) {
                    lbl_1_data_15C[slot] += 12.0;
                    Hu3DModelRotSet(lbl_1_bss_2E24[slot], 0.0f, lbl_1_data_15C[slot], 0.0f);
                } else if (lbl_1_data_104[slot] == 1 && frame == 105) {
                    Hu3DModelRotSet(lbl_1_bss_2E24[slot], 0.0f, 180.0f, 0.0f);
                }
                Hu3DModelPosSet(lbl_1_bss_2E24[slot], lbl_1_bss_1654[slot].pos.x, lbl_1_bss_1654[slot].pos.y, lbl_1_bss_1654[slot].pos.z);
            }
        }
    }
}

/* Finish (frame 0): smoke at the winning team's item hooks, hides their items
 * (lbl_1_bss_2D7A) and sets motions: winners motion 9, losers motion 0.
 * Time up (no winner): just shows the four characters again. */
void fn_1_2A828(void)
{
    char *hook[2];
    Vec pos[2];
    s32 i;

    if (lbl_1_data_84 == M775_WIN_TEAM0) {
        hook[0] = CharModelItemHookGet(lbl_1_bss_2C4A[0], 4, 0);
        Hu3DModelObjPosGet(lbl_1_bss_2E24[0], hook[0], &pos[0]);
        CharEffectSmokeCreateScale(1, &pos[0], 1.0f);
        hook[1] = CharModelItemHookGet(lbl_1_bss_2C4A[0], 4, 0);
        Hu3DModelObjPosGet(lbl_1_bss_2E24[1], hook[1], &pos[1]);
        CharEffectSmokeCreateScale(1, &pos[1], 1.0f);
        Hu3DModelHookReset(lbl_1_bss_2E24[0]);
        Hu3DModelAttrSet(lbl_1_bss_2D7A[0], 1);
        CharMotionSet(lbl_1_bss_2C4A[0], lbl_1_bss_2DB4[0][9]);
        Hu3DModelHookReset(lbl_1_bss_2E24[1]);
        Hu3DModelAttrSet(lbl_1_bss_2D7A[1], 1);
        CharMotionSet(lbl_1_bss_2C4A[1], lbl_1_bss_2DB4[1][9]);
        CharMotionSet(lbl_1_bss_2C4A[2], lbl_1_bss_2DB4[2][0]);
        CharMotionSet(lbl_1_bss_2C4A[3], lbl_1_bss_2DB4[3][0]);
        CharEffectLayerSet(5);
    } else if (lbl_1_data_84 == M775_WIN_TEAM1) {
        hook[0] = CharModelItemHookGet(lbl_1_bss_2C4A[2], 4, 0);
        Hu3DModelObjPosGet(lbl_1_bss_2E24[2], hook[0], &pos[0]);
        CharEffectSmokeCreateScale(2, &pos[0], 1.0f);
        hook[1] = CharModelItemHookGet(lbl_1_bss_2C4A[3], 4, 0);
        Hu3DModelObjPosGet(lbl_1_bss_2E24[3], hook[1], &pos[1]);
        CharEffectSmokeCreateScale(2, &pos[1], 1.0f);
        Hu3DModelHookReset(lbl_1_bss_2E24[2]);
        Hu3DModelAttrSet(lbl_1_bss_2D7A[2], 1);
        CharMotionSet(lbl_1_bss_2C4A[2], lbl_1_bss_2DB4[2][9]);
        Hu3DModelHookReset(lbl_1_bss_2E24[3]);
        Hu3DModelAttrSet(lbl_1_bss_2D7A[3], 1);
        CharMotionSet(lbl_1_bss_2C4A[3], lbl_1_bss_2DB4[3][9]);
        CharMotionSet(lbl_1_bss_2C4A[0], lbl_1_bss_2DB4[0][0]);
        CharMotionSet(lbl_1_bss_2C4A[1], lbl_1_bss_2DB4[1][0]);
        CharEffectLayerSet(5);
    }
    if (lbl_1_data_84 == M775_WIN_NONE) {
        for (i = 0; i < 4; i++) {
            lbl_1_data_4[i] = 0;
            Hu3DModelAttrReset(lbl_1_bss_2E24[i], 1);
        }
    }
}

/* Time up (no winner), run by finish every frame: frames 31..89 spin all four
 * characters (motion 10, rotY lbl_1_data_EC += 3) and fade the course
 * models out (data_16C / 17C / 1A4 TP levels); frame 89 faces them forward
 * with motion 9. Frame 0: smoke at every item hook, items hidden, motion 9. */
void fn_1_2AB84(s32 frame)
{
    s32 i;
    s32 j;
    s32 k;
    s32 l;
    char *hook[4];
    Vec pos[4];

    if (frame > 30 && frame < 90) {
        for (i = 0; i < 4; i++) {
            if (frame == 31) {
                CharMotionSet(lbl_1_bss_2C4A[i], lbl_1_bss_2DB4[i][10]);
            }
            Hu3DModelRotSet(lbl_1_bss_2E24[i], 0.0f, lbl_1_data_EC[i], 0.0f);
            lbl_1_data_EC[i] += 3.0;
            if (frame == 89) {
                Hu3DModelRotSet(lbl_1_bss_2E24[i], 0.0f, 0.0f, 0.0f);
                CharMotionSet(lbl_1_bss_2C4A[i], lbl_1_bss_2DB4[i][9]);
            }
            if (frame < 90) {
                lbl_1_data_16C[i] -= 1.0 / 60.0;
                Hu3DModelTPLvlSet(lbl_1_bss_2C80[i][0], lbl_1_data_16C[i]);
                Hu3DModelTPLvlSet(lbl_1_bss_2C80[i][1], lbl_1_data_16C[i]);
            }
        }
        for (j = 0; j < 10; j++) {
            if (frame < 90) {
                lbl_1_data_17C[j] -= 1.0 / 60.0;
                Hu3DModelTPLvlSet(lbl_1_bss_2D2A[j][0], lbl_1_data_17C[j]);
                Hu3DModelTPLvlSet(lbl_1_bss_2CDA[j][0], lbl_1_data_17C[j]);
            }
        }
        for (k = 0; k < 2; k++) {
            if (frame < 90) {
                lbl_1_data_1A4[k] -= 1.0 / 60.0;
                for (l = 0; l < 6; l++) {
                    Hu3DModelTPLvlSet(lbl_1_bss_2C52[k][l], lbl_1_data_1A4[k]);
                }
            }
        }
    }
    if (frame == 0) {
        for (i = 0; i < 4; i++) {
            hook[i] = CharModelItemHookGet(lbl_1_bss_2C4A[i], 4, 0);
            Hu3DModelObjPosGet(lbl_1_bss_2E24[i], hook[i], &pos[i]);
            if (i < 2) {
                CharEffectSmokeCreateScale(1, &pos[i], 1.0f);
            } else {
                CharEffectSmokeCreateScale(2, &pos[i], 1.0f);
            }
            Hu3DModelHookReset(lbl_1_bss_2E24[i]);
            Hu3DModelAttrSet(lbl_1_bss_2D7A[i], 1);
            CharMotionSet(lbl_1_bss_2C4A[i], lbl_1_bss_2DB4[i][9]);
        }
    }
}

/* Finish fade (frame unused): lowers the TP levels of the course models
 * (data_16C, data_17C, data_1FC) by 1/60 per call. */
void fn_1_2B01C(s32 frame)
{
    s32 i;
    s32 j;

    for (i = 0; i < 10; i++) {
        if (i < 4) {
            lbl_1_data_16C[i] -= 1.0 / 60.0;
            Hu3DModelTPLvlSet(lbl_1_bss_2C80[i][0], lbl_1_data_16C[i]);
            Hu3DModelTPLvlSet(lbl_1_bss_2C80[i][1], lbl_1_data_16C[i]);
        }
        lbl_1_data_17C[i] -= 1.0 / 60.0;
        Hu3DModelTPLvlSet(lbl_1_bss_2D2A[i][0], lbl_1_data_17C[i]);
        Hu3DModelTPLvlSet(lbl_1_bss_2CDA[i][0], lbl_1_data_17C[i]);
        if (i < 2) {
            for (j = 0; j < 6; j++) {
                lbl_1_data_1FC[i][j] -= 1.0 / 60.0;
                Hu3DModelTPLvlSet(lbl_1_bss_2C52[i][j], lbl_1_data_1FC[i][j]);
            }
        }
    }
}

/* Plays seId panned by pos as seen from camera bit cam (the pan is mapped into
 * that camera's scissor, so each split-screen half pans on its own side) with
 * volume 0x68..0x7F from the screen y of pos (lower on screen = louder).
 * flag 0 clamps the pan to 48..64 (left half), else 64..80 (right half). */
void fn_1_2B1F8(s32 seId, Vec pos, s32 cam, s32 flag)
{
    Vec camPos;
    Vec camUp;
    Vec camTarget;
    Vec dir;
    Vec v;
    Mtx mtx;
    f32 panMin;
    f32 panMax;
    s32 volMin = 0x68;
    s32 volMax = 0x7F;
    f32 vol = volMax - volMin;
    f32 pan;
    s32 i;
    u32 bit;

    if (flag == 0) {
        panMin = 48.0f;
        panMax = 64.0f;
    } else {
        panMin = 64.0f;
        panMax = 80.0f;
    }
    Hu3DCameraPosGet(cam, &camPos, &camUp, &camTarget);
    camTarget.y = camPos.y;
    PSVECSubtract(&pos, &camPos, &dir);
    dir.y = 0.0f;
    fn_1_29718(&dir, &v);
    C_MTXLookAt(mtx, &camPos, &camUp, &camTarget);
    PSMTXMultVecSR(mtx, &v, &v);
    pan = 127.0f * (1.0f + v.x) / 2.0f;
    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (cam & bit) {
            HU3D_CAMERA *c = &Hu3DCamera[i];
            f32 x0 = fn_1_2B6C8(0.0f, 1.0f, c->scissorX, 640);
            f32 w = fn_1_2B6C8(0.0f, 1.0f, c->scissorX + c->scissorW, 640) - x0;

            pan = 127.0f * (x0 + pan * w);
            break;
        }
    }
    if (pan < panMin) {
        pan = panMin;
    } else if (pan > panMax) {
        pan = panMax;
    }
    Hu3D3Dto2D(&pos, cam, &v);
    if (v.y < 0.0f) {
        v.y = 0.0f;
    } else if (v.y > 480.0f) {
        v.y = 480.0f;
    }
    vol = volMin + v.y / 480.0f * vol;
    HuAudFXPlayVolPan(seId, vol, pan);
}

/* Linear interpolation from a to b at cur / max. */
f32 fn_1_2B6C8(f32 a, f32 b, s32 cur, s32 max)
{
    return a + (b - a) * cur / max;
}

/* Unreferenced debug: sets the material color (r, g, b in 0..1) of the first
 * face of the object named objName in model (the original is declared
 * with an s16 return but returns nothing). */
void fn_1_2B72C(s16 model, char *objName, f32 r, f32 g, f32 b)
{
    HU3D_MODEL *modelP = &Hu3DData[model];
    HSF_DATA *hsf = modelP->hsf;
    s16 i;
    HSF_OBJECT *obj;
    HSF_FACE *face;
    HSF_MATERIAL *mat;
    char name[256];

    strcpy(name, MakeObjectName((s8 *)objName));
    for (obj = hsf->object, i = 0; i < hsf->objectNum; i++, obj++) {
        HSF_OBJECT *o = obj;

        if (strcmp(name, o->name) == 0) {
            face = o->mesh.face->faces;
            mat = &o->mesh.material[face->mat & 0xFFF];
            mat->color[0] = 255.0f * r;
            mat->color[1] = 255.0f * g;
            mat->color[2] = 255.0f * b;
            break;
        }
    }
}

/* Item hook idx (0..3, "g068m2-null01..4") of a team's item model
 * lbl_1_bss_2C7C[team]: while hook model lbl_1_bss_2C9C[team][idx] plays its
 * motion (0 < time < 49) the copy [idx + 4] is restarted at the hook instead,
 * else model [idx] itself is moved there, shown and restarted at time 0. */
void fn_1_2B864(s32 team, s32 idx)
{
    Vec pos[8];

    if (0.0f < Hu3DMotionTimeGet(lbl_1_bss_2C9C[team][idx]) && 49.0f > Hu3DMotionTimeGet(lbl_1_bss_2C9C[team][idx])) {
        Hu3DModelObjPosGet(lbl_1_bss_2C7C[team], lbl_1_data_478[idx], &pos[idx + 4]);
        Hu3DModelPosSetV(lbl_1_bss_2C9C[team][idx + 4], &pos[idx + 4]);
        Hu3DModelAttrReset(lbl_1_bss_2C9C[team][idx + 4], 1);
        Hu3DMotionTimeSet(lbl_1_bss_2C9C[team][idx + 4], 0.0f);
        Hu3DModelAttrReset(lbl_1_bss_2C9C[team][idx + 4], HU3D_MOTATTR_PAUSE);
    } else {
        Hu3DModelObjPosGet(lbl_1_bss_2C7C[team], lbl_1_data_478[idx], &pos[idx]);
        Hu3DModelPosSetV(lbl_1_bss_2C9C[team][idx], &pos[idx]);
        Hu3DModelAttrReset(lbl_1_bss_2C9C[team][idx], 1);
        Hu3DMotionTimeSet(lbl_1_bss_2C9C[team][idx], 0.0f);
        Hu3DModelAttrReset(lbl_1_bss_2C9C[team][idx], HU3D_MOTATTR_PAUSE);
    }
}

/* Stops the looping SEs 0x752..0x762 (finish). */
void fn_1_2BAD4(void)
{
    HuAudFXStop(0x752);
    HuAudFXStop(0x753);
    HuAudFXStop(0x754);
    HuAudFXStop(0x755);
    HuAudFXStop(0x756);
    HuAudFXStop(0x757);
    HuAudFXStop(0x758);
    HuAudFXStop(0x759);
    HuAudFXStop(0x75A);
    HuAudFXStop(0x75B);
    HuAudFXStop(0x75C);
    HuAudFXStop(0x75D);
    HuAudFXStop(0x75E);
    HuAudFXStop(0x75F);
    HuAudFXStop(0x760);
    HuAudFXStop(0x761);
    HuAudFXStop(0x762);
}

/* Debug: |x|. */
double fn_1_2BB78(double x)
{
    return __fabs(x);
}
