#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamework.h"
#include "game/hsfex.h"
#include "game/hu3d.h"
#include "game/mgactor.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/wipe.h"

/* m736: two teams of two players, each pair tied together by a rope-like fence, race down a track toward -Z.
 * Work structs are guesses from field use. */

extern void *memset(void *dst, int val, u32 n);
extern void OSReport(const char *fmt, ...);

/* Waypoint for COM players (data_34). Positions are (x, z) per team side. */
typedef struct M736Node_s {
    /* 0x00 */ s16 pos[2][2];
    /* 0x08 */ s16 wait;
    /* 0x0A */ s16 tolA[2];
    /* 0x0E */ s16 tolB[2];
    /* 0x12 */ s16 flagA;
    /* 0x14 */ s16 limA[4];
    /* 0x1C */ s16 flagB;
    /* 0x1E */ s16 limB[4];
} M736NODE; /* size 0x26 */

/* Route choice weights (data_15BC). */
typedef struct M736Link_s {
    /* 0x00 */ s16 def;
    /* 0x02 */ s16 weight;
    /* 0x04 */ s16 slot[2];
    /* 0x08 */ s16 unk[2];
    /* 0x0C */ s16 alt[2];
} M736LINK; /* size 0x10 */

/* Waypoint chain (data_177E). */
typedef struct M736Route_s {
    /* 0x00 */ s16 link;
    /* 0x02 */ s16 fallback;
    /* 0x04 */ s16 node[4];
} M736ROUTE; /* size 0xC */

/* Rectangle gate that swaps the two partners' sides (data_196A). */
typedef struct M736Gate_s {
    /* 0x00 */ s16 type;
    /* 0x02 */ s16 x0;
    /* 0x04 */ s16 z0;
    /* 0x06 */ s16 x1;
    /* 0x08 */ s16 z1;
    /* 0x0A */ s16 link;
    /* 0x0C */ s16 node;
    /* 0x0E */ s16 route;
    /* 0x10 */ s16 routeIdx;
} M736GATE; /* size 0x12 */

/* Sequencer-owned object work (fn_1_2F4). */
typedef struct M736Main_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s16 timer;
} M736MAIN; /* size 0xC */

/* Camera work (object fn_1_158C). Two split-screen cameras. */
typedef struct M736Cam_s {
    /* 0x00 */ Vec eye[2];
    /* 0x18 */ Vec tgt[2];
    /* 0x30 */ f32 z[2];
    /* 0x38 */ s32 timer;
    /* 0x3C */ s32 timer2;
} M736CAM; /* size 0x40 */

/* Stage / rocket work (object fn_1_2604). */
typedef struct M736Game_s {
    /* 0x00 */ OMOBJ *mdlObj; /* mdlId[0..5] stage, rocket joint, etc. */
    /* 0x04 */ s16 rocket;
    /* 0x06 */ s16 motA;
    /* 0x08 */ s16 motB;
    /* 0x0A */ s16 timer;
} M736GAME; /* size 0xC */

/* Per-player work (object fn_1_2CA0). */
typedef struct M736Player_s {
    /* 0x00 */ MGPLAYER *mg;
    /* 0x04 */ Vec cur;
    /* 0x10 */ Vec prev;
    /* 0x1C */ s16 win;
    /* 0x1E */ s16 no;
    /* 0x20 */ s16 slot;
    /* 0x22 */ s16 team;
    /* 0x24 */ s16 charNo;
    /* 0x26 */ s16 padNo;
    /* 0x28 */ s32 motion;
    /* 0x2C */ s16 side;
    /* 0x2E */ s16 moving;
    /* 0x30 */ s32 timer;
    /* 0x34 */ f32 speed;
    /* 0x38 */ f32 rotY;
    /* 0x3C */ u32 hit;
    /* 0x40 */ f32 vx;
    /* 0x44 */ f32 unk44;
    /* 0x48 */ f32 vz;
    /* 0x4C */ f32 stkX;
    /* 0x50 */ f32 unk50;
    /* 0x54 */ f32 stkZ;
    /* 0x58 */ s16 iscom;
    /* 0x5A */ s16 dif;
    /* 0x5C */ s16 link;
    /* 0x5E */ s16 route;
    /* 0x60 */ s16 routeIdx;
    /* 0x62 */ s16 node;
    /* 0x64 */ s16 prevNode;
    /* 0x66 */ s16 wait;
    /* 0x68 */ s16 stuck;
    /* 0x6A */ s16 unk6A;
    /* 0x6C */ Vec lastPos;
    /* 0x78 */ f32 speed2;
} M736PLAYER; /* size 0x7C */

/* Per-team work (object fn_1_52F8): the fence tying two players together. */
typedef struct M736Team_s {
    /* 0x000 */ s16 no;
    /* 0x002 */ s16 mdl;
    /* 0x004 */ Vec center;
    /* 0x010 */ Vec unk10;
    /* 0x01C */ Vec fenceA[16];
    /* 0x0DC */ Vec fenceB[16];
    /* 0x19C */ Vec cornerA;
    /* 0x1A8 */ Vec cornerB;
    /* 0x1B4 */ Vec prevCornerA;
    /* 0x1C0 */ Vec prevCornerB;
    /* 0x1CC */ f32 prevAng;
    /* 0x1D0 */ f32 prevRot;
    /* 0x1D4 */ f32 ang;
    /* 0x1D8 */ f32 rot;
    /* 0x1DC */ s16 p[2];
    /* 0x1E0 */ u32 streak;
    /* 0x1E4 */ s32 timer;
    /* 0x1E8 */ u32 hits;
    /* 0x1EC */ f32 imp[4];
} M736TEAM; /* size 0x1FC */

extern void MgPlayerDespawn(MGPLAYER *player);

void fn_1_2F4(s16 mode, s16 frame);
void fn_1_36C(s16 mode, s16 frame);
void fn_1_370(s16 mode, s16 frame);
void fn_1_3E4(s16 mode, s16 frame);
void fn_1_3E8(s16 mode, s16 frame);
void fn_1_43C(s16 mode, s16 frame);
void fn_1_440(s16 mode, s16 frame);
void fn_1_444(s16 mode, s16 frame);
void fn_1_448(s16 mode, s16 frame);
void fn_1_2CC(void);
void fn_1_840(OMOBJ *obj);
void fn_1_964(OMOBJ *obj);
void fn_1_E58(OMOBJ *obj);
void fn_1_158C(OMOBJ *obj);
void fn_1_179C(OMOBJ *obj);
void fn_1_1804(OMOBJ *obj);
void fn_1_1920(OMOBJ *obj);
void fn_1_1CC0(OMOBJ *obj);
void fn_1_1ED0(OMOBJ *obj);
void fn_1_20F4(OMOBJ *obj);
void fn_1_215C(OMOBJ *obj);
void fn_1_2604(OMOBJ *obj);
void fn_1_27A8(OMOBJ *obj);
void fn_1_2838(OMOBJ *obj);
void fn_1_2CA0(OMOBJ *obj);
void fn_1_316C(OMOBJ *obj);
void fn_1_363C(OMOBJ *obj);
void fn_1_3780(OMOBJ *obj);
void fn_1_37D0(OMOBJ *obj);
void fn_1_3AB4(OMOBJ *obj);
void fn_1_3B58(OMOBJ *obj);
void fn_1_3D3C(OMOBJ *obj);
void fn_1_3E70(OMOBJ *obj);
void fn_1_52F8(OMOBJ *obj);
void fn_1_6C8(OMOBJ *obj);
void fn_1_7AEC(OMOBJ *obj);
void fn_1_9474(OMOBJ *obj);
void fn_1_2B30(M736PLAYER *p, s32 motion, f32 speed, u32 attr);
void fn_1_2BAC(M736PLAYER *p);
void fn_1_40E0(OMOBJ *obj);
void fn_1_4F48(M736TEAM *t, Vec *a, Vec *b, Vec *c, Vec *d, s32 flag);

void fn_1_9558(void);
void fn_1_6E08(M736TEAM *t, Vec a, Vec b);
s32 fn_1_5654(M736TEAM *t, f32 dx, f32 dz, s32 a, s32 b, s32 hit, Vec va, Vec vb, s32 side, s32 idx);
s32 fn_1_5F10(M736TEAM *t, f32 dx, f32 dz, s32 a, s32 b, s32 hit, Vec v, s32 side);
s32 fn_1_6218(M736TEAM *t, f32 dx, f32 dz, s32 a, s32 b, s32 hit, Vec v, s32 k, s32 mode);
s32 fn_1_68BC(M736TEAM *t, f32 dx, f32 dz, s32 a, s32 b, s32 hit, Vec va, Vec vb, s32 side, s32 idx);
void fn_1_F68(M736CAM *cam, Vec p1, Vec p2, Vec off, f32 dist);
void fn_1_1350(M736CAM *cam, Vec p, Vec unused, Vec off, f32 dist);
void fn_1_31E0(OMOBJ *obj);

/* Data */
MGSEQPARAM lbl_1_data_0
    = { 0, 1, fn_1_2F4, fn_1_36C, fn_1_370, fn_1_3E4, fn_1_3E8, fn_1_43C, fn_1_440, fn_1_444, fn_1_448 };
s32 lbl_1_data_28[2] = { -1, 0 };
s32 lbl_1_data_30 = 0x4650;
M736NODE lbl_1_data_34[140] = {
    { { { -245, 3604 }, { 150, 3252 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -265, 3170 }, { 265, 3170 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -598, 3374 }, { -136, 3095 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -615, 3383 }, { -240, 2995 } }, 0, { 0, 0 }, { 40, 20 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -473, 3282 }, { -169, 2836 } }, 1, { 0, 0 }, { 40, 80 }, 12, { 0, 0, 2435, 2840 }, 0, { 0, 0, 0, 0 } },
    { { { -146, 2774 }, { 276, 2439 } }, 1, { 0, 0 }, { 0, 0 }, 12, { 0, 0, 2435, 2480 }, 0, { 0, 0, 0, 0 } },
    { { { -68, 2679 }, { 425, 2461 } }, 1, { 0, 0 }, { 0, 0 }, 12, { 0, 0, 2435, 2480 }, 8, { 0, 0, 0, 3000 } },
    { { { 90, 2451 }, { 625, 2522 } }, 0, { 0, 0 }, { 0, 0 }, 8, { 0, 0, 0, 2680 }, 0, { 0, 0, 0, 0 } },
    { { { -25, 2374 }, { 481, 2559 } }, 1, { 0, 0 }, { 0, 0 }, 8, { 0, 0, 0, 2680 }, 12, { 0, 0, 2055, 2460 } },
    { { { -252, 2122 }, { 190, 2432 } }, 1, { 0, 0 }, { 0, 0 }, 8, { 0, 0, 0, 2680 }, 12, { 0, 0, 2055, 2460 } },
    { { { -555, 2042 }, { -37, 2195 } }, 1, { 0, 0 }, { 0, 0 }, 8, { 0, 0, 0, 2680 }, 12, { 0, 0, 2055, 2460 } },
    { { { -625, 2149 }, { -89, 2088 } }, 0, { 0, 0 }, { 0, 0 }, 8, { 0, 0, 0, 2680 }, 0, { 0, 0, 0, 0 } },
    { { { -351, 2180 }, { 117, 1912 } }, 1, { 0, 0 }, { 0, 0 }, 13, { 170, 0, 1685, 2110 }, 0, { 0, 0, 0, 0 } },
    { { { -200, 2064 }, { 218, 1723 } }, 1, { 0, 0 }, { 0, 0 }, 13, { 170, 0, 1685, 2110 }, 0, { 0, 0, 0, 0 } },
    { { { 19, 1823 }, { 542, 1688 } }, 1, { 0, 0 }, { 0, 0 }, 13, { 170, 0, 1685, 2110 }, 0, { 0, 0, 0, 0 } },
    { { { 91, 1681 }, { 618, 1799 } }, 0, { 0, 0 }, { 0, 0 }, 9, { 170, 0, 0, 2110 }, 0, { 0, 0, 0, 0 } },
    { { { -73, 1566 }, { 407, 1810 } }, 1, { 0, 0 }, { 0, 0 }, 8, { 0, 0, 0, 2110 }, 8, { 0, 0, 0, 1700 } },
    { { { -151, 1293 }, { 122, 1758 } }, 1, { 0, 0 }, { 0, 0 }, 8, { 0, 0, 0, 2110 }, 8, { 0, 0, 0, 1700 } },
    { { { -195, 1021 }, { -66, 1545 } }, 1, { 0, 0 }, { 0, 0 }, 8, { 0, 0, 0, 2110 }, 8, { 0, 0, 0, 1700 } },
    { { { -65, 677 }, { -140, 1211 } }, 0, { 0, 0 }, { 0, 0 }, 8, { 0, 0, 0, 2110 }, 0, { 0, 0, 0, 0 } },
    { { { -65, 692 }, { -293, 1182 } }, 1, { 0, 0 }, { 0, 0 }, 10, { 0, -270, 0, 1189 }, 0, { 0, 0, 0, 0 } },
    { { { -60, 805 }, { -441, 1186 } }, 1, { 0, 0 }, { 0, 0 }, 10, { 0, -270, 0, 1189 }, 0, { 0, 0, 0, 0 } },
    { { { -60, 965 }, { -550, 1190 } }, 1, { 0, 0 }, { 0, 0 }, 10, { 0, -270, 0, 1189 }, 0, { 0, 0, 0, 0 } },
    { { { -56, 1181 }, { -596, 1155 } }, 0, { 0, 0 }, { 0, 0 }, 8, { 0, 0, 0, 1189 }, 0, { 0, 0, 0, 0 } },
    { { { 40, 1180 }, { -499, 1180 } }, 1, { 0, 2 }, { 0, 2 }, 8, { 0, 0, 0, 1189 }, 12, { 0, 0, 1100, 1189 } },
    { { { 625, 1180 }, { 85, 1180 } }, 0, { 0, 0 }, { 0, 0 }, 8, { 0, 0, 0, 1189 }, 12, { 0, 0, 1100, 1189 } },
    { { { 320, 647 }, { 212, 1176 } }, 1, { 0, 0 }, { 0, 0 }, 1, { 50, 0, 0, 0 }, 3, { 190, 310, 0, 0 } },
    { { { 226, 354 }, { 267, 894 } }, 1, { 0, 0 }, { 0, 0 }, 1, { 180, 0, 0, 0 }, 3, { 190, 310, 0, 0 } },
    { { { 374, -533 }, { 189, -25 } }, 1, { 0, 0 }, { 0, 0 }, 1, { 180, 0, 0, 0 }, 3, { 190, 310, 0, 0 } },
    { { { 501, -665 }, { 170, -239 } }, 1, { 0, 0 }, { 0, 0 }, 1, { 180, 0, 0, 0 }, 1, { 190, 0, 0, 0 } },
    { { { 528, -628 }, { 141, -251 } }, 0, { 0, 0 }, { 0, 0 }, 1, { 180, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 481, -462 }, { 0, -216 } }, 1, { 0, 0 }, { 0, 0 }, 8, { 0, 0, 0, -185 }, 0, { 0, 0, 0, 0 } },
    { { { 334, -313 }, { -192, -193 } }, 1, { 0, 0 }, { 0, 0 }, 10, { 0, 190, 0, -185 }, 0, { 0, 0, 0, 0 } },
    { { { 165, -315 }, { -325, -92 } }, 1, { 0, 0 }, { 0, 0 }, 2, { 0, 190, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -73, -337 }, { -361, 118 } }, 0, { 0, 0 }, { 0, 0 }, 2, { 0, 190, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -94, -684 }, { -140, -156 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 2, { 0, -40, 0, 0 } },
    { { { -190, -1189 }, { -66, -674 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 2, { 0, -40, 0, 0 } },
    { { { -340, -1338 }, { -65, -885 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 2, { 0, -40, 0, 0 } },
    { { { -507, -1373 }, { -40, -1103 } }, 0, { 0, 0 }, { 0, 0 }, 8, { 0, 0, 0, -1060 }, 0, { 0, 0, 0, 0 } },
    { { { -447, -1304 }, { 51, -1098 } }, 1, { 0, 0 }, { 0, 0 }, 8, { 0, 0, 0, -1060 }, 0, { 0, 0, 0, 0 } },
    { { { -308, -1161 }, { 229, -1120 } }, 1, { 0, 0 }, { 0, 0 }, 9, { 60, 0, 0, -1060 }, 0, { 0, 0, 0, 0 } },
    { { { -31, -1173 }, { 488, -1029 } }, 1, { 0, 0 }, { 0, 0 }, 1, { 60, 0, 0, -810 }, 0, { 0, 0, 0, 0 } },
    { { { 275, -1238 }, { 578, -791 } }, 0, { 0, 0 }, { 0, 0 }, -9, { 60, 0, 0, -810 }, 0, { 0, 0, 0, 0 } },
    { { { 220, -1483 }, { 375, -965 } }, 1, { 0, 0 }, { 0, 0 }, 12, { 0, 0, -2600, -810 }, 1, { 185, 0, 0, 0 } },
    { { { 318, -2492 }, { 201, -1965 } }, 1, { 0, 0 }, { 0, 0 }, 12, { 0, 0, -2600, -810 }, 1, { 185, 0, 0, 0 } },
    { { { 511, -2564 }, { 184, -2135 } }, 1, { 0, 0 }, { 0, 0 }, 12, { 0, 0, -2600, -1060 }, 0, { 0, 0, 0, 0 } },
    { { { 609, -2558 }, { 140, -2291 } }, 0, { 0, 0 }, { 0, 0 }, 12, { 0, 0, -2600, -1060 }, 0, { 0, 0, 0, 0 } },
    { { { 428, -2419 }, { -66, -2204 } }, 1, { 0, 0 }, { 0, 0 }, 12, { 0, 0, -2600, -2185 }, 0, { 0, 0, 0, 0 } },
    { { { 139, -2306 }, { -337, -2054 } }, 1, { 0, 0 }, { 0, 0 }, 12, { 0, 0, -2600, -2185 }, 0, { 0, 0, 0, 0 } },
    { { { -170, -2263 }, { -439, -1807 } }, 0, { 0, 0 }, { 0, 0 }, 12, { 0, 0, -2600, -1800 }, 0, { 0, 0, 0, 0 } },
    { { { -170, -2430 }, { -316, -1910 } }, 1, { 0, 0 }, { 0, 0 }, 8, { 0, 0, 0, -1800 }, 2, { 0, -150, 0, 0 } },
    { { { -209, -2460 }, { -305, -1929 } }, 1, { 0, 0 }, { 0, 0 }, 8, { 0, 0, 0, -1800 }, 2, { 0, -150, 0, 0 } },
    { { { -180, -3399 }, { -264, -2865 } }, 1, { 0, 0 }, { 0, 0 }, 8, { 0, 0, 0, -1800 }, 2, { 0, -150, 0, 0 } },
    { { { 270, -3550 }, { -270, -3550 } }, 0, { 0, 0 }, { 0, 0 }, 8, { 0, 0, 0, -2500 }, 0, { 0, 0, 0, 0 } },
    { { { -576, 3188 }, { -190, 2809 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -195, 2832 }, { 185, 2449 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -168, 2833 }, { 184, 2425 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -131, 2817 }, { 157, 2361 } }, 0, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -154, 2829 }, { 240, 2460 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -68, 2679 }, { 425, 2461 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 90, 2451 }, { 625, 2522 } }, 0, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -25, 2374 }, { 481, 2559 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -252, 2122 }, { 190, 2432 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -175, 2037 }, { 110, 2495 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -119, 1954 }, { 50, 2467 } }, 0, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -191, 2115 }, { 163, 2521 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -284, 2079 }, { 153, 2395 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -625, 2149 }, { -89, 2088 } }, 0, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -25, 2374 }, { 481, 2559 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -252, 2122 }, { 190, 2432 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -625, 1741 }, { -286, 2161 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -602, 1115 }, { -591, 1655 } }, 0, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -603, 1649 }, { -376, 2139 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -623, 1915 }, { -169, 2208 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -625, 2149 }, { -89, 2088 } }, 0, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -351, 2180 }, { 117, 1912 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -200, 2064 }, { 218, 1723 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -103, 2130 }, { 156, 1656 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -54, 2099 }, { 120, 1588 } }, 0, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -129, 2181 }, { 102, 1693 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -26, 1867 }, { 484, 1692 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 93, 1681 }, { 620, 1801 } }, 0, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -77, 1572 }, { 407, 1810 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -151, 1293 }, { 122, 1758 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -195, 1021 }, { -66, 1545 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -176, 355 }, { -180, 895 } }, 0, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -164, 666 }, { -191, 1205 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -65, 677 }, { -140, 1211 } }, 0, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 560, 655 }, { 236, 1087 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 622, 332 }, { 217, 689 } }, 0, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 320, 647 }, { 212, 1176 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 225, 323 }, { 220, 863 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 377, -533 }, { 190, -26 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 501, -665 }, { 170, -239 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 528, -628 }, { 141, -251 } }, 0, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 560, 655 }, { 236, 1087 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 182, 364 }, { 586, 722 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 63, 367 }, { 596, 451 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -677, 424 }, { -143, 343 } }, 0, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 126, 344 }, { 623, 557 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 235, 294 }, { 243, 834 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 375, -534 }, { 189, -27 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 501, -665 }, { 170, -239 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 528, -628 }, { 141, -251 } }, 0, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 666, -871 }, { 410, -395 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 630, -911 }, { 426, -411 } }, 0, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 671, -786 }, { 363, -342 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 481, -462 }, { 0, -216 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 314, -291 }, { -216, -192 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 133, -306 }, { -348, -63 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -126, -275 }, { -419, 177 } }, 0, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 342, -323 }, { -176, -173 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 314, -204 }, { -214, -313 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 266, -93 }, { -166, -416 } }, 0, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 314, -271 }, { -220, -202 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 233, -322 }, { -271, -132 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 166, -316 }, { -325, -92 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -73, -337 }, { -361, 118 } }, 0, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -643, -1769 }, { -419, -1277 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -627, -1789 }, { -430, -1286 } }, 0, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -658, -1612 }, { -323, -1188 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -447, -1304 }, { 51, -1097 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -308, -1162 }, { 228, -1114 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -35, -1173 }, { 485, -1033 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 275, -1238 }, { 578, -791 } }, 0, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -447, -1305 }, { 51, -1097 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -212, -1048 }, { 309, -1185 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -128, -995 }, { 314, -1303 } }, 0, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -213, -1149 }, { 326, -1145 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -76, -1152 }, { 455, -1062 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 73, -1181 }, { 563, -954 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 275, -1238 }, { 578, -791 } }, 0, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 107, -1395 }, { 467, -992 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { -432, -1964 }, { -74, -1559 } }, 0, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 117, -1387 }, { 473, -981 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 192, -1458 }, { 395, -957 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 192, -1612 }, { 311, -1086 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 378, -2533 }, { 192, -2026 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 568, -2559 }, { 124, -2251 } }, 0, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
    { { { 166, -1338 }, { 538, -947 } }, 1, { 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, 0, { 0, 0, 0, 0 } },
};
M736LINK lbl_1_data_15BC[28] = {
    { 0, 0, { -1, -1 }, { 0, 0 }, { -1, -1 } },
    { 1, 0, { -1, -1 }, { 0, 0 }, { -1, -1 } },
    { 2, 1, { -1, -1 }, { 0, 0 }, { 15, -1 } },
    { 3, 2, { -1, -1 }, { 0, 0 }, { 19, 17 } },
    { 4, 1, { -1, -1 }, { 0, 0 }, { 21, -1 } },
    { 5, 1, { -1, -1 }, { 0, 0 }, { 23, -1 } },
    { 6, 0, { -1, -1 }, { 0, 0 }, { -1, -1 } },
    { 7, 0, { -1, -1 }, { 0, 0 }, { -1, -1 } },
    { 8, 2, { -1, -1 }, { 0, 0 }, { 27, 25 } },
    { 9, 2, { -1, -1 }, { 0, 0 }, { 31, 29 } },
    { 10, 0, { -1, -1 }, { 0, 0 }, { -1, -1 } },
    { 11, 2, { -1, -1 }, { 0, 0 }, { 35, 33 } },
    { 12, 2, { -1, -1 }, { 0, 0 }, { 39, 37 } },
    { 13, 0, { -1, -1 }, { 0, 0 }, { -1, -1 } },
    { 14, 0, { -1, -1 }, { 0, 0 }, { -1, -1 } },
    { 16, 0, { -1, -1 }, { 0, 0 }, { -1, -1 } },
    { 18, 0, { -1, -1 }, { 0, 0 }, { -1, -1 } },
    { 20, 0, { -1, -1 }, { 0, 0 }, { -1, -1 } },
    { 22, 0, { -1, -1 }, { 0, 0 }, { -1, -1 } },
    { 24, 0, { -1, -1 }, { 0, 0 }, { -1, -1 } },
    { 26, 0, { -1, -1 }, { 0, 0 }, { -1, -1 } },
    { 28, 0, { -1, -1 }, { 0, 0 }, { -1, -1 } },
    { 30, 0, { -1, -1 }, { 0, 0 }, { -1, -1 } },
    { 32, 0, { -1, -1 }, { 0, 0 }, { -1, -1 } },
    { 34, 0, { -1, -1 }, { 0, 0 }, { -1, -1 } },
    { 36, 0, { -1, -1 }, { 0, 0 }, { -1, -1 } },
    { 38, 0, { -1, -1 }, { 0, 0 }, { -1, -1 } },
    { 40, 0, { -1, -1 }, { 0, 0 }, { -1, -1 } },
};
s16 lbl_1_data_177C = 28;
M736ROUTE lbl_1_data_177E[41] = {
    { 1, 1, { 0, -1, -1, -1 } },
    { 2, 3, { 2, -1, -1, -1 } },
    { 3, 7, { 4, 5, 6, -1 } },
    { 4, 11, { 8, 9, 10, -1 } },
    { 5, 15, { 12, 13, 14, -1 } },
    { 6, 19, { 16, 17, 18, -1 } },
    { 7, 23, { 20, 21, 22, -1 } },
    { 8, 25, { 24, -1, -1, -1 } },
    { 9, 30, { 26, 27, 28, 29 } },
    { 10, 34, { 31, 32, 33, -1 } },
    { 11, 38, { 35, 36, 37, -1 } },
    { 12, 42, { 39, 40, 41, -1 } },
    { 13, 46, { 43, 44, 45, -1 } },
    { 14, 49, { 47, 48, -1, -1 } },
    { -1, 53, { 50, 51, 52, -1 } },
    { 15, 57, { 54, 55, 56, -1 } },
    { 3, 60, { 58, 59, -1, -1 } },
    { 16, 64, { 61, 62, 63, -1 } },
    { 4, 67, { 65, 66, -1, -1 } },
    { 17, 71, { 68, 69, 70, -1 } },
    { 4, 74, { 72, 73, -1, -1 } },
    { 18, 78, { 75, 76, 77, -1 } },
    { 5, 81, { 79, 80, -1, -1 } },
    { 19, 85, { 82, 83, 84, -1 } },
    { 6, 87, { 86, -1, -1, -1 } },
    { 20, 89, { 88, -1, -1, -1 } },
    { 9, 94, { 90, 91, 92, 93 } },
    { 21, 98, { 95, 96, 97, -1 } },
    { 9, 103, { 99, 100, 101, 102 } },
    { 22, 105, { 104, -1, -1, -1 } },
    { 10, 110, { 106, 107, 108, 109 } },
    { 23, 113, { 111, 112, -1, -1 } },
    { 10, 117, { 114, 115, 116, -1 } },
    { 24, 119, { 118, -1, -1, -1 } },
    { 12, 124, { 120, 121, 122, 123 } },
    { 25, 127, { 125, 126, -1, -1 } },
    { 12, 131, { 128, 129, 130, -1 } },
    { 26, 133, { 132, -1, -1, -1 } },
    { 13, 138, { 134, 135, 136, 137 } },
    { 27, 141, { 139, 140, -1, -1 } },
    { 13, 144, { 142, 143, -1, -1 } },
};
M736GATE lbl_1_data_196A[7] = {
    { 0, 60, 2600, 0, 2800, 2, 6, 2, 2 },
    { 3, -70, 2200, 100, 2400, 3, 10, 3, 2 },
    { 0, 60, 1800, 0, 2000, 4, 14, 4, 2 },
    { 3, -70, 1400, 100, 1700, 5, 18, 5, 2 },
    { 2, 200, 0, -100, -500, 9, 33, 9, 2 },
    { 0, 200, -1000, -100, -1200, 11, 41, 11, 2 },
    { 2, 200, -2000, -100, -2500, 13, 48, 13, 1 },
};
Vec lbl_1_data_19E8 = { 0.0f, 1200.0f, 750.0f };
Vec lbl_1_data_19F4 = { 0.0f, 2800.0f, 1750.0f };
Vec lbl_1_data_1A00[2] = { { 0.0f, 600.0f, 1800.0f }, { 0.0f, 400.0f, 900.0f } };
Vec lbl_1_data_1A18 = { 0.0f, 1.0f, 0.0f };
Vec lbl_1_data_1A24[2] = { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 3175.0f } };
Vec lbl_1_data_1A3C[4] = {
    { -620.0f, 10.0f, 4029.0f },
    { -250.0f, 10.0f, 3650.0f },
    { -620.0f, 10.0f, 4029.0f },
    { -250.0f, 10.0f, 3650.0f },
};
Vec lbl_1_data_1A6C[4] = {
    { -270.0f, 10.0f, 3175.0f },
    { 270.0f, 10.0f, 3175.0f },
    { -270.0f, 10.0f, 3175.0f },
    { 270.0f, 10.0f, 3175.0f },
};
Vec lbl_1_data_1A9C[4] = {
    { 0.0f, 1.0f, 1420.0f },
    { 0.0f, 1.0f, 1310.0f },
    { -135.0f, 1.0f, 1470.0f },
    { 135.0f, 1.0f, 1470.0f },
};
s16 lbl_1_data_1ACC[4] = { 1, 0, 3, 2 };
u32 lbl_1_data_1AD4[6] = { 0xAA0089, 0xAA008B, 0xB00000, 0xB00006, 0xB00007, 0 };
char lbl_1_data_1AEC[] = "mg736_rocket_move-null1";
char lbl_1_data_1B04[] = "null1";
char lbl_1_data_1B0A[] = "null2";

/* Bss, declared in reverse so it is emitted in address order. */
M736GAME *lbl_1_bss_50;
s16 lbl_1_bss_4C;
M736TEAM *lbl_1_bss_44[2];
M736PLAYER *lbl_1_bss_34[4];
s32 lbl_1_bss_30;
s32 lbl_1_bss_2C;
s16 lbl_1_bss_28;
s32 lbl_1_bss_24;
s16 lbl_1_bss_20;
f32 lbl_1_bss_18[2];
s32 lbl_1_bss_10[2];
MGTIMER *lbl_1_bss_C;
MGTIMER *lbl_1_bss_8;
HUPROCESS *lbl_1_bss_4;
s32 lbl_1_bss_0;

#define PL(i) lbl_1_bss_34[i]

#pragma dont_inline on
void *fn_1_A0(s32 prio, u32 size, OMOBJFUNC func)
{
    OMOBJ *obj;

    obj = omAddObjEx(lbl_1_bss_4, prio, 0, 0, 0, func);
    if (size != 0) {
        obj->data = HuMemDirectMallocNum(HEAP_SYSTEM, size, HU_MEMNUM_OVL);
        memset(obj->data, 0, size);
    } else {
        obj->data = NULL;
    }
    return obj->data;
}

void fn_1_140(OMOBJ *obj, OMOBJFUNC func)
{
    obj->objFunc = func;
}
#pragma dont_inline reset

void ObjectSetup(void)
{
    HU3D_LIGHTID light;

    lbl_1_bss_4 = MgActorObjectSetup();
    light = Hu3DGLightCreate(-1000.0f, 8000.0f, -1000.0f, 1.0f, -8.0f, 1.0f, 0xFF, 0xFF, 0xFF);
    Hu3DGLightInfinitytSet(light);
    {
        Vec pos = { -1000.0f, 8000.0f, -1000.0f };
        Vec up = { 0.0f, 1.0f, 0.0f };
        Vec target = { 0.0f, 0.0f, 0.0f };

        Hu3DShadowMultiCreate(24.0f, 10.0f, 10000.0f, 3);
        Hu3DShadowMultiColSet(0, 0, 0, 3);
        Hu3DShadowMultiPosSet(&pos, &up, &target, 3);
        Hu3DShadowMultiTPLvlSet(0.6f, 3);
        HuPrcChildCreate(fn_1_2CC, 100, 0x3000, 0, lbl_1_bss_4);
    }
}

const u8 lbl_1_rodata_58[4][3] __attribute__((aligned(8))) = { { 0xFF, 0x0F, 0x14 }, { 0x10, 0x97, 0xFF }, { 0x00, 0xF6, 0x0C }, { 0xFC, 0xE4, 0x05 } };
const s32 lbl_1_rodata_64[4] = { 0x3C, 0x2A, 0x22, 0x10 };
const s32 lbl_1_rodata_74[4] = { 0x50, 0x3C, 0x28, 0xA };

const s32 lbl_1_rodata_84[6] = { 0x720000, 0x720002, 0x720009, 0x72000B, 0x72000A, 0x720003 };
const s32 lbl_1_rodata_9C[5] = { 0x720005, 0x720004, 0x720008, 0x720007, 0x720006 };

void fn_1_2CC(void)
{
    MgSeqCreate(&lbl_1_data_0);
    while (1) {
        MgActorExec();
        fn_1_9558();
        HuPrcVSleep();
    }
}

void fn_1_2F4(s16 mode, s16 frame)
{
    OMOBJ *obj;

    obj = omAddObjEx(lbl_1_bss_4, 100, 0, 0, 0, fn_1_6C8);
    obj->data = HuMemDirectMallocNum(HEAP_SYSTEM, 0xC, HU_MEMNUM_OVL);
    memset(obj->data, 0, 0xC);
    MgSeqModeNext();
}

void fn_1_36C(s16 mode, s16 frame)
{
}

void fn_1_370(s16 mode, s16 frame)
{
    if (lbl_1_data_28[0] == -1) {
        if (lbl_1_bss_0 == 5) {
            lbl_1_data_28[0] = HuAudSStreamPlay(0x35);
        }
        lbl_1_bss_0++;
    }
}

void fn_1_3E4(s16 mode, s16 frame)
{
}

void fn_1_3E8(s16 mode, s16 frame)
{
    if (lbl_1_data_28[0] != -1) {
        HuAudSStreamFadeOut(lbl_1_data_28[0], 1000);
        lbl_1_data_28[0] = -1;
    }
}

void fn_1_43C(s16 mode, s16 frame)
{
}

void fn_1_440(s16 mode, s16 frame)
{
}

void fn_1_444(s16 mode, s16 frame)
{
}

void fn_1_448(s16 mode, s16 frame)
{
}

/* Plays a sound panned by the on-screen position of a 3D point. */
void fn_1_44C(s16 cam, Vec *pos, s16 se)
{
    Vec out;
    s16 pan;
    u8 vol;

    Hu3D3Dto2D(pos, cam, &out);
    if (cam == 1) {
        if (out.x > 316.0f) {
            pan = 0x40;
        } else if (out.x < 16.0f) {
            pan = 0x30;
        } else {
            pan = 48.0f + 16.0f * (out.x - 16.0f) / 300.0f;
        }
    } else {
        if (out.x > 624.0f) {
            pan = 0x50;
        } else if (out.x < 324.0f) {
            pan = 0x40;
        } else {
            pan = 64.0f + 16.0f * (out.x - 324.0f) / 300.0f;
        }
    }
    if (out.x > 400.0f) {
        vol = 0x7F;
    } else if (out.x < 40.0f) {
        vol = 0x68;
    } else {
        vol = 104.0f + 23.0f * (out.y - 40.0f) / 360.0f;
    }
    HuAudFXPlayVolPan(se, vol, pan);
}

void fn_1_66C(s32 seNo)
{
    HuAudFXStop(seNo);
}

void fn_1_694(s16 pan, s16 se)
{
    HuAudFXPlayVolPan(se, 0x7F, pan);
}

/* Creates the camera, stage, player and team objects. */
void fn_1_6C8(OMOBJ *obj)
{
    s32 i;
    void *data = obj->data;

    fn_1_A0(0x3C, sizeof(M736CAM), fn_1_158C);
    lbl_1_bss_50 = fn_1_A0(0xA, sizeof(M736GAME), fn_1_2604);
    lbl_1_bss_30 = 0;
    lbl_1_bss_2C = 2;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_34[i] = fn_1_A0(0x14, sizeof(M736PLAYER), fn_1_2CA0);
        lbl_1_bss_34[i]->no = i;
    }
    for (i = 0; i < 2; i++) {
        lbl_1_bss_44[i] = fn_1_A0(0x1E, sizeof(M736TEAM), fn_1_52F8);
        lbl_1_bss_44[i]->no = i;
    }
    lbl_1_data_30 = GWMgRecordGet(5);
    Hu3DReflectNoSet(2);
    lbl_1_bss_28 = -1;
    fn_1_140(obj, fn_1_840);
}

/* Starts the timer, then waits until the first player has reached the first waypoint. */
void fn_1_840(OMOBJ *obj)
{
    M736MAIN *main = obj->data;

    if (MgSeqModeGet() == 2 && MgSeqFrameNoGet() == 1) {
        lbl_1_bss_8 = MgTimerCreate(1);
        MgTimerParamSet(lbl_1_bss_8, 0, 0x4650, lbl_1_data_30);
        MgTimerPosSet(lbl_1_bss_8, 292.0f, 74.0f);
        MgTimerRecordDispOn(lbl_1_bss_8);
    }
    if (MgSeqModeGet() == 2 && MgSeqFrameNoGet() == 5) {
        HuAudFXPlayVolPan(0x60C, 0x7F, 0x40);
    }
    if (MgSeqModeGet() >= 2 && PL(0)->node >= 2) {
        main->timer = 0;
        fn_1_140(obj, fn_1_964);
        return;
    }
}

/* Main phase: watches for the first team past the finish line and reports the winners. */
void fn_1_964(OMOBJ *obj)
{
    M736MAIN *main = obj->data;
    Vec posA;
    Vec posB;
    main->timer++;
    Hu3DModelPosGet(lbl_1_bss_44[0]->mdl, &posA);
    Hu3DModelPosGet(lbl_1_bss_44[1]->mdl, &posB);
    if (MgSeqModeGet() == 5) {
        if (lbl_1_bss_24 == 0) {
            MgSeqModeChangeOff();
            lbl_1_bss_24 = 1;
            MgTimerModeOnSet(lbl_1_bss_8, 0);
        } else {
            if (MgTimerValueGet(lbl_1_bss_8) == 0x3F48) {
                lbl_1_bss_C = MgTimerCreate(0);
                MgTimerParamSet(lbl_1_bss_C, 0x708, 0, 0);
                MgTimerPosSet(lbl_1_bss_C, 288.0f, 418.0f);
                MgTimerRecordDispOn(lbl_1_bss_C);
                MgTimerModeOnSet(lbl_1_bss_C, 1);
            }
            if (MgTimerValueGet(lbl_1_bss_8) == 0x4650) {
                MgSeqModeNext();
            }
            if (posA.z <= -3150.0f || posB.z <= -3150.0f) {
                if (posA.z < posB.z) {
                    lbl_1_bss_28 = 0;
                } else if (posA.z > posB.z) {
                    lbl_1_bss_28 = 1;
                } else if (frandf() >= 0.5f) {
                    lbl_1_bss_28 = 0;
                } else {
                    lbl_1_bss_28 = 1;
                }
                if (MgTimerValueGet(lbl_1_bss_8) < lbl_1_data_30) {
                    if (GwPlayerConf[lbl_1_bss_44[lbl_1_bss_28]->p[0]].iscom == 0
                        || GwPlayerConf[lbl_1_bss_44[lbl_1_bss_28]->p[1]].iscom == 0) {
                        if (!_CheckFlag(0x10010)) {
                            lbl_1_bss_10[0] = 1;
                            lbl_1_data_30 = MgTimerValueGet(lbl_1_bss_8);
                            MgSeqRecordSet(lbl_1_data_30);
                        }
                    }
                }
                MgTimerModeOffSet(lbl_1_bss_8);
                MgSeqModeNext();
            }
        }
    }
    if (MgSeqModeGet() == 6 && MgSeqFrameNoGet() == 0) {
        s32 win[4] = { -1, -1, -1, -1 };
        s32 n;
        s32 i;

        n = 0;
        if (lbl_1_bss_C != NULL && lbl_1_bss_C->stopF == 0) {
            lbl_1_bss_C->stopF = 1;
            lbl_1_bss_C->mode = 1;
        }
        for (i = 0; i < 4; i++) {
            if (lbl_1_bss_28 == PL(i)->team) {
                PL(i)->win = 1;
                win[n] = PL(i)->mg->charNo;
                n++;
                if (!_CheckFlag(0x10010)) {
                    GwPlayer[i].mgCoinBonus = 10;
                }
            }
        }
        MgSeqWinSet(win[0], win[1], win[2], win[3]);
        MgTimerModeOffSet(lbl_1_bss_8);
    }
    if (MgSeqModeGet() == 7) {
        main->timer = 0;
        fn_1_140(obj, fn_1_E58);
        return;
    }
}

/* Finish phase: runs the result delay then advances the sequencer. */
void fn_1_E58(OMOBJ *obj)
{
    M736MAIN *main = obj->data;

    main->timer++;
    if (main->timer > 60 && lbl_1_bss_10[0] != 0) {
        MgTimerRecordSet(lbl_1_bss_8, -1);
    }
    main->timer == 60;
    if (MgSeqModeGet() == 7) {
        if (lbl_1_bss_28 == -1) {
            if (MgSeqFrameNoGet() == 60) {
                MgSeqModeNext();
            }
        } else if (lbl_1_bss_10[0] != 0) {
            if (MgSeqFrameNoGet() == 270) {
                MgSeqModeNext();
            }
        } else if (MgSeqFrameNoGet() == 150) {
            MgSeqModeNext();
        }
    }
    MgSeqModeGet() == 8;
}

/* Smooths the Z of the two camera targets and places both cameras and shadow lights. */
void fn_1_F68(M736CAM *cam, Vec p1, Vec p2, Vec off, f32 dist)
{
    Vec tgt;
    Vec pos;
    Vec up;

    if (MgSeqModeGet() < 5) {
        cam->z[0] = p1.z;
    } else {
        if (p1.z > 20.0f + cam->z[0]) {
            cam->z[0] += 4.0f;
        }
        if (p1.z < cam->z[0] - 20.0f) {
            cam->z[0] -= 4.0f;
        }
    }
    cam->tgt[0].x = p1.x;
    cam->tgt[0].y = p1.y;
    cam->tgt[0].z = cam->z[0];
    cam->eye[0].x = cam->tgt[0].x + off.x;
    cam->eye[0].y = cam->tgt[0].y + off.y;
    cam->eye[0].z = cam->tgt[0].z + off.z;
    Hu3DCameraPosSetV(1, &cam->eye[0], &lbl_1_data_1A18, &cam->tgt[0]);
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    tgt = cam->tgt[0];
    pos.x = tgt.x - 1000.0f * dist / 4000.0f;
    pos.y = tgt.y + 8000.0f * dist / 4000.0f;
    pos.z = tgt.z - 1000.0f * dist / 4000.0f;
    Hu3DShadowMultiPosSet(&pos, &up, &tgt, 1);
    if (MgSeqModeGet() < 5) {
        cam->z[1] = p2.z;
    } else {
        if (p2.z > 20.0f + cam->z[1]) {
            cam->z[1] += 4.0f;
        }
        if (p2.z < cam->z[1] - 20.0f) {
            cam->z[1] -= 4.0f;
        }
    }
    cam->tgt[1].x = p2.x;
    cam->tgt[1].y = p2.y;
    cam->tgt[1].z = cam->z[1];
    cam->eye[1].x = cam->tgt[1].x + off.x;
    cam->eye[1].y = off.y;
    cam->eye[1].z = cam->tgt[1].z + off.z;
    Hu3DCameraPosSetV(2, &cam->eye[1], &lbl_1_data_1A18, &cam->tgt[1]);
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    tgt = cam->tgt[1];
    pos.x = tgt.x - 1000.0f * dist / 4000.0f;
    pos.y = tgt.y + 8000.0f * dist / 4000.0f;
    pos.z = tgt.z - 1000.0f * dist / 4000.0f;
    Hu3DShadowMultiPosSet(&pos, &up, &tgt, 2);
}

/* Single full-screen camera that follows a point and aims the shadow light with the rocket height. */
void fn_1_1350(M736CAM *cam, Vec p, Vec unused, Vec off, f32 dist)
{
    Vec tgt;
    Vec pos;
    Vec up;
    Vec v;

    cam->tgt[0].x = p.x;
    cam->tgt[0].y = p.y;
    cam->tgt[0].z = p.z;
    cam->eye[0].x = cam->tgt[0].x + off.x;
    cam->eye[0].y = cam->tgt[0].y + off.y;
    cam->eye[0].z = cam->tgt[0].z + off.z;
    Hu3DCameraPosSetV(1, &cam->eye[0], &lbl_1_data_1A18, &cam->tgt[0]);
    Hu3DModelPosGet(lbl_1_bss_50->mdlObj->mdlId[2], &v);
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    tgt = cam->tgt[0];
    pos.x = tgt.x - 400.0f * dist / 4000.0f - 400.0f * (2.0f * v.y) / 8000.0f;
    pos.y = 2.0f * v.y + (tgt.y + 8000.0f * dist / 4000.0f);
    pos.z = tgt.z - 400.0f * dist / 4000.0f - 400.0f * (2.0f * v.y) / 8000.0f;
    Hu3DShadowMultiPosSet(&pos, &up, &tgt, 1);
}

/* Camera setup: three cameras (full, and one per team). */
void fn_1_158C(OMOBJ *obj)
{
    M736CAM *cam = obj->data;

    Hu3DCameraCreate(3);
    Hu3DCameraPerspectiveSet(3, 45.0f, 400.0f, 5000.0f, 1.2f);
    Hu3DCameraViewportSet(3, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    lbl_1_data_1A24[0].x = (lbl_1_data_1A3C[0].x + lbl_1_data_1A3C[1].x) / 2.0f;
    lbl_1_data_1A24[0].z = (lbl_1_data_1A3C[0].z + lbl_1_data_1A3C[1].z) / 2.0f;
    cam->z[0] = lbl_1_data_1A24[0].z;
    cam->z[1] = lbl_1_data_1A24[0].z;
    fn_1_F68(cam, lbl_1_data_1A24[0], lbl_1_data_1A24[0], lbl_1_data_19E8, lbl_1_data_19E8.y);
    Hu3DCameraScissorSet(2, 0, 0, 0, 0);
    cam->timer = 0;
    fn_1_140(obj, fn_1_179C);
}

void fn_1_179C(OMOBJ *obj)
{
    M736CAM *cam = obj->data;

    cam->timer++;
    if (cam->timer > 30) {
        cam->timer = 0;
        fn_1_140(obj, fn_1_1804);
        return;
    }
}

void fn_1_1804(OMOBJ *obj)
{
    M736CAM *cam = obj->data;
    Vec v;

    if (cam->timer <= 10) {
        MgSeqModeChangeOff();
    }
    Hu3DModelPosGet(lbl_1_bss_44[0]->mdl, &v);
    v.y = 0.0f;
    fn_1_F68(cam, v, v, lbl_1_data_19E8, lbl_1_data_19E8.y);
    if (PL(0)->node >= 2) {
        cam->timer = 0;
        fn_1_140(obj, fn_1_1920);
        return;
    }
}

/* Splits the screen between the two teams. */
void fn_1_1920(OMOBJ *obj)
{
    M736CAM *cam = obj->data;
    Vec v;
    f32 t;
    f32 vpW;
    f32 vpX0;
    f32 vpX1;
    f32 split;

    t = cam->timer / 60.0f;
    split = 640.0f + -320.0f * t;
    vpW = 640.0f * t;
    vpX0 = (640.0f + -304.0f * t) / 2.0f - 320.0f;
    vpX1 = 640.0f - 3.0f * vpW / 4.0f - 8.0f * t;
    Hu3DModelPosGet(lbl_1_bss_44[0]->mdl, &v);
    v.x = 0.0f;
    v.y = 0.0f;
    fn_1_F68(cam, v, v, lbl_1_data_19E8, lbl_1_data_19E8.y);
    Hu3DCameraViewportSet(1, vpX0, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    if (split > 2.0f) {
        Hu3DCameraScissorSet(1, 0, 0, (u32)split - 1, 480);
    } else {
        Hu3DCameraScissorSet(1, 0, 0, 0, 480);
    }
    if (cam->timer >= 1) {
        Hu3DCameraViewportSet(2, vpX1, 0.0f, vpW, 480.0f, 0.0f, 1.0f);
        if (split > 2.0f) {
            Hu3DCameraScissorSet(2, (u32)split + 1, 0, 639 - (u32)split, 480);
        } else {
            Hu3DCameraScissorSet(2, 0, 0, 0, 480);
        }
    }
    cam->timer++;
    if (cam->timer > 60) {
        cam->timer = 0;
        fn_1_140(obj, fn_1_1CC0);
        return;
    }
}

/* Pans the camera out along the track. */
void fn_1_1CC0(OMOBJ *obj)
{
    M736CAM *cam = obj->data;
    Vec v;
    Vec t;
    f32 k;

    k = cam->timer / 80.0f;
    cam->timer++;
    Hu3DModelPosGet(lbl_1_bss_44[0]->mdl, &v);
    v.z += -300.0f * k;
    v.x = 0.0f;
    v.y = 0.0f;
    t.x = lbl_1_data_19E8.x + k * (lbl_1_data_19F4.x - lbl_1_data_19E8.x);
    t.y = lbl_1_data_19E8.y + k * (lbl_1_data_19F4.y - lbl_1_data_19E8.y);
    t.z = lbl_1_data_19E8.z + k * (lbl_1_data_19F4.z - lbl_1_data_19E8.z);
    fn_1_F68(cam, v, v, t, t.y);
    if (cam->timer > 80) {
        MgSeqModeNext();
        cam->timer = 0;
        fn_1_140(obj, fn_1_1ED0);
        return;
    }
}

/* Race camera: follows both teams until the finish. */
void fn_1_1ED0(OMOBJ *obj)
{
    M736CAM *cam = obj->data;
    Vec a;
    Vec b;

    if (MgSeqModeGet() == 6) {
        if (lbl_1_bss_28 == -1) {
            fn_1_140(obj, NULL);
            return;
        }
        if (lbl_1_bss_28 == 0) {
            lbl_1_bss_4C = 1;
        } else {
            lbl_1_bss_4C = 2;
        }
        cam->timer = 0;
        fn_1_140(obj, fn_1_20F4);
        return;
    }
    Hu3DModelPosGet(lbl_1_bss_44[0]->mdl, &a);
    a.z += -300.0f;
    a.x = 0.0f;
    a.y = 0.0f;
    if (a.z > 2875.0f) {
        a.z = 2875.0f;
    }
    Hu3DModelPosGet(lbl_1_bss_44[1]->mdl, &b);
    b.z += -300.0f;
    b.x = 0.0f;
    b.y = 0.0f;
    if (b.z > 2875.0f) {
        b.z = 2875.0f;
    }
    fn_1_F68(cam, a, b, lbl_1_data_19F4, lbl_1_data_19F4.y);
}

void fn_1_20F4(OMOBJ *obj)
{
    M736CAM *cam = obj->data;

    if (MgSeqModeGet() == 7) {
        cam->timer = 0;
        fn_1_140(obj, fn_1_215C);
    } else {
        cam->timer++;
    }
}

/* Winner camera: wipes to a single camera that follows the winning team. */
void fn_1_215C(OMOBJ *obj)
{
    M736CAM *cam = obj->data;
    Vec tgt;
    Vec off;
    f32 dist;

    if (cam->timer == 0) {
        WipeCreate(2, 0, 60);
    } else if (cam->timer == 60) {
        Hu3DCameraKill(2);
        Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
        Hu3DCameraScissorSet(1, 0, 0, 640, 480);
        WipeCreate(1, 5, 60);
    }
    if (cam->timer >= 60) {
        if (lbl_1_bss_20 == 1) {
            lbl_1_bss_20++;
            cam->timer2 = 0;
        } else if (lbl_1_bss_20 > 1) {
            cam->timer2++;
        }
        if (lbl_1_bss_28 == 0) {
            Hu3DModelPosGet(PL(lbl_1_bss_44[0]->p[0])->mg->actor->mdlId, &tgt);
        } else {
            Hu3DModelPosGet(PL(lbl_1_bss_44[1]->p[0])->mg->actor->mdlId, &tgt);
        }
        off = lbl_1_data_1A00[0];
        tgt.y = 400.0f;
        tgt.x = 0.0f;
        dist = 1000.0f + (off.y + tgt.y);
        fn_1_1350(cam, tgt, tgt, off, dist);
    }
    cam->timer++;
}

void fn_1_25DC(void)
{
    MgActorColMapMaskSet(0, 7);
}

/* Loads the stage models and the collision map. */
void fn_1_2604(OMOBJ *obj)
{
    M736GAME *g = obj->data;
    s16 col[100];
    s32 n;
    s32 i;

    frandom(OSGetTick());
    g->mdlObj = omAddObjEx(lbl_1_bss_4, 0x7FDA, 6, 0, -1, NULL);
    for (i = 0; i < 6; i++) {
        g->mdlObj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_rodata_84[i], HU_MEMNUM_OVL, HEAP_DATA));
    }
    Hu3DModelShadowMapSet(g->mdlObj->mdlId[0]);
    Hu3DModelAttrSet(g->mdlObj->mdlId[5], 1);
    Hu3DModelLayerSet(g->mdlObj->mdlId[3], 1);
    g->motA = Hu3DJointMotion(g->mdlObj->mdlId[2], HuDataSelHeapReadNum(0x72000C, HU_MEMNUM_OVL, HEAP_DATA));
    g->motB = Hu3DJointMotion(g->mdlObj->mdlId[2], HuDataSelHeapReadNum(0x72000D, HU_MEMNUM_OVL, HEAP_DATA));
    n = 0;
    col[n++] = g->mdlObj->mdlId[5];
    MgActorColMapInit(col, n, 4);
    MgActorColMapMaskSet(0, 7);
    g->timer = 0;
    fn_1_140(obj, fn_1_27A8);
}

void fn_1_27A8(OMOBJ *obj)
{
    M736GAME *g = obj->data;

    MgSeqModeGet() == 5;
    MgSeqModeGet() == 6;
    if (MgSeqModeGet() == 7) {
        g->timer = 0;
        fn_1_140(obj, fn_1_2838);
    } else {
        g->timer++;
    }
}

/* Winner rocket launch. */
void fn_1_2838(OMOBJ *obj)
{
    M736GAME *g = obj->data;
    Vec v;
    s16 mdl;

    g->timer++;
    if (g->timer == 60 && lbl_1_bss_28 != -1) {
        if (lbl_1_bss_10[0] != 0) {
            GWMgRecordSet(5, lbl_1_data_30);
        }
        Hu3DMotionSet(g->mdlObj->mdlId[2], g->motA);
        Hu3DModelShadowSet(g->mdlObj->mdlId[2]);
        Hu3DModelAttrSet(g->mdlObj->mdlId[3], 1);
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_rodata_9C[2], HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelShadowMapSet(mdl);
        g->rocket = Hu3DModelCreate(
            HuDataSelHeapReadNum(lbl_1_rodata_9C[lbl_1_bss_28 + 3], HU_MEMNUM_OVL, HEAP_DATA));
        HuAudFXPlayVolPan(0x60B, 0x7F, 0x40);
    }
    if (g->timer >= 60 && lbl_1_bss_28 != -1) {
        if (Hu3DMotionEndCheck(g->mdlObj->mdlId[2])) {
            lbl_1_bss_20++;
            Hu3DMotionSet(g->mdlObj->mdlId[2], g->motB);
            Hu3DMotionTimeSet(g->mdlObj->mdlId[2], 0.0f);
        }
        Hu3DModelObjPosGet(g->mdlObj->mdlId[2], lbl_1_data_1AEC, &v);
        Hu3DModelPosSetV(g->rocket, &v);
    }
    if ((MgSeqModeGet() == 8 && MgSeqFrameNoGet() >= 60) || MgSeqModeGet() > 8) {
        Hu3DModelPosGet(g->mdlObj->mdlId[2], &v);
        v.y += 2.0f * lbl_1_bss_18[0];
        Hu3DModelPosSetV(g->mdlObj->mdlId[2], &v);
        Hu3DModelPosGet(g->mdlObj->mdlId[4], &v);
        v.y += 2.0f * lbl_1_bss_18[0];
        Hu3DModelPosSetV(g->mdlObj->mdlId[4], &v);
        lbl_1_bss_18[0] += 0.03f;
        Hu3DModelObjPosGet(g->mdlObj->mdlId[2], lbl_1_data_1AEC, &v);
        Hu3DModelPosSetV(g->rocket, &v);
    }
}

/* Switches the motion of the player work. */
void fn_1_2B30(M736PLAYER *p, s32 motion, f32 speed, u32 attr)
{
    if (p->motion != motion) {
        p->motion = motion;
        CharMotionShiftSet(p->charNo, p->mg->omObj->mtnId[motion], 0.0f, speed, attr);
    }
}

/* Idle/run motion from the moving flag. */
void fn_1_2BAC(M736PLAYER *p)
{
    s16 m;

    if (p->moving == 0) {
        m = 0;
        p->speed = 1.0f;
    } else {
        m = 1;
        p->speed = 1.5f;
    }
    if (p->motion != m) {
        fn_1_2B30(p, m, 5.0f, 0x40000001);
    }
    CharMotionSpeedSet(p->charNo, p->speed);
    Hu3DMotionSpeedSet(p->mg->actor->mdlId, p->speed);
}

/* Player setup: team and side assignment, character, collision. */
void fn_1_2CA0(OMOBJ *obj)
{
    M736PLAYER *p = obj->data;
    MGPLAYERPARAM param = { 0.0f, 0.0f, 0, 0, NULL, 0, 0, NULL };
    s32 cam;
    s32 left;

    p->timer = 0;
    p->charNo = GwPlayerConf[p->no].charNo;
    left = 1;
    if (GwPlayerConf[p->no].grp != 0 && GwPlayerConf[p->no].grp != 2) {
        left = 0;
    }
    p->team = left ? 0 : 1;
    p->padNo = GwPlayerConf[p->no].padNo;
    p->dif = GwPlayerConf[p->no].dif;
    p->win = 0;
    cam = p->team == 0 ? 1 : 2;
    if (p->team == 0) {
        lbl_1_bss_44[0]->p[lbl_1_bss_30] = p->no;
        lbl_1_data_1ACC[1 - lbl_1_bss_30] = p->no;
        p->side = p->slot = lbl_1_bss_30++;
    } else {
        lbl_1_bss_44[1]->p[lbl_1_bss_2C - 2] = p->no;
        lbl_1_data_1ACC[5 - lbl_1_bss_2C] = p->no;
        p->side = p->slot = lbl_1_bss_2C++;
    }
    param.height = 150.0f;
    param.radius = 26.0f;
    param.param = p->no;
    param.type = 0;
    param.attr = 0;
    param.correctHookParam = 0;
    param.narrowHook = NULL;
    param.correctHook = NULL;
    p->mg = MgPlayerCreate(p->no, &param, 4, cam, 1, lbl_1_data_1AD4);
    p->speed = 1.0f;
    p->iscom = GwPlayerConf[p->no].iscom;
    p->link = 0;
    p->route = 0;
    p->routeIdx = 0;
    p->node = 0;
    p->speed2 = 0.0f;
    p->prevNode = -1;
    p->hit = 0;
    p->stkX = p->stkZ = 0.0f;
    MgPlayerComStkOn(p->mg);
    MgActorColMaskSet(p->mg->actor, p->team == 0 ? 1 : 2);
    Hu3DModelCameraSet(p->mg->actor->mdlId, cam);
    MgPlayerDespawn(p->mg);
    Hu3DModelShadowSet(p->mg->actor->mdlId);
    Hu3DModelPosSetV(p->mg->actor->mdlId, &lbl_1_data_1A3C[p->slot]);
    p->prev = lbl_1_data_1A3C[p->slot];
    p->prev.y = 0.0f;
    if ((p->slot & 1) == 0) {
        Hu3DModelRotSet(p->mg->actor->mdlId, 0.0f, 90.0f, 0.0f);
    } else {
        Hu3DModelRotSet(p->mg->actor->mdlId, 0.0f, -90.0f, 0.0f);
    }
    Hu3DModelAttrSet(p->mg->actor->mdlId, 1);
    fn_1_140(obj, fn_1_316C);
}

void fn_1_316C(OMOBJ *obj)
{
    M736PLAYER *p = obj->data;

    if (MgSeqModeGet() == 2) {
        Hu3DModelAttrReset(p->mg->actor->mdlId, 1);
        p->timer = 0;
        fn_1_140(obj, fn_1_363C);
        return;
    }
}

/* Walks a player along the waypoint chain until the race starts (intro run-in). */
void fn_1_31E0(OMOBJ *obj)
{
    M736PLAYER *p = obj->data;
    Vec pos;
    Vec diff;
    Vec tgt;
    Vec v;
    f32 mag;
    f32 spd;

    Hu3DModelPosGet(p->mg->actor->mdlId, &pos);
    pos.y = 0.0f;
    if (p->node < 2) {
        if (p->slot == 0 || p->slot == 2) {
            tgt.x = lbl_1_data_34[p->node].pos[0][0];
            tgt.z = lbl_1_data_34[p->node].pos[0][1];
        } else {
            tgt.x = lbl_1_data_34[p->node].pos[1][0];
            tgt.z = lbl_1_data_34[p->node].pos[1][1];
        }
        tgt.y = 0.0f;
        PSVECSubtract(&pos, &tgt, &diff);
        mag = PSVECSquareMag(&diff);
        if (mag < 256.0f) {
            if (p->routeIdx == -1) {
                p->link = lbl_1_data_177E[p->route].link;
                p->route = lbl_1_data_15BC[p->link].def;
                p->routeIdx = 0;
                p->node = lbl_1_data_177E[p->route].node[p->routeIdx];
            } else {
                p->routeIdx++;
                if (lbl_1_data_177E[p->route].node[p->routeIdx] == -1) {
                    p->node = lbl_1_data_177E[p->route].fallback;
                    p->routeIdx = -1;
                } else {
                    p->node = lbl_1_data_177E[p->route].node[p->routeIdx];
                }
            }
            if (p->node >= 2) {
                CharMotionShiftSet(p->mg->charNo, p->mg->omObj->mtnId[0], 0.0f, 5.0f, 0x40000001);
            }
            return;
        } else {
            PSVECNormalize(&diff, &diff);
            if (mag < 6400.0f) {
                spd = 10.0f + 70.0f * (mag / 6400.0f);
            } else {
                spd = 80.0f;
            }
            if (spd > 10.0f + p->speed2) {
                p->speed2 += 10.0f;
            } else {
                p->speed2 = spd;
            }
            PSVECScale(&diff, &diff, p->speed2);
            Hu3DModelPosGet(p->mg->actor->mdlId, &v);
            v.x -= 0.125f * diff.x;
            v.y = 0.0f;
            v.z -= 0.125f * diff.z;
            Hu3DModelPosSetV(p->mg->actor->mdlId, &v);
        }
    }
}

/* Intro: players run in from the start line. */
void fn_1_363C(OMOBJ *obj)
{
    M736PLAYER *p = obj->data;
    Vec v;

    p->timer++;
    v.x = v.y = v.z = 0.0f;
    if (p->timer >= 60) {
        if (p->timer == 60) {
            fn_1_2B30(p, 1, 1.0f, 0x40000001);
        }
        fn_1_31E0(obj);
    }
    if (p->timer == 260) {
        fn_1_2B30(p, 0, 5.0f, 0x40000001);
    }
    if (MgSeqModeGet() == 5) {
        p->timer = 0;
        fn_1_140(obj, fn_1_3780);
        return;
    }
}

void fn_1_3780(OMOBJ *obj)
{
    M736PLAYER *p = obj->data;

    if (MgSeqModeGet() == 5) {
        fn_1_140(obj, fn_1_37D0);
        return;
    }
}

s16 fn_1_3FDC(M736PLAYER *p);
s16 fn_1_4098(M736PLAYER *p);

/* Race: human stick or COM waypoint movement. */
void fn_1_37D0(OMOBJ *obj)
{
    M736PLAYER *p = obj->data;
    Vec v;
    f32 stkX;
    f32 stkY;

    p->timer++;
    p->moving = 0;
    p->stkX = p->stkZ = 0.0f;
    if (p->iscom != 0) {
        fn_1_40E0(obj);
    } else {
        stkX = HuPadStkXf[p->padNo];
        stkY = HuPadStkYf[p->padNo];
        Hu3DModelPosGet(p->mg->actor->mdlId, &v);
        v.x += 10.0f * stkX;
        v.y = 0.0f;
        v.z -= 10.0f * stkY;
        Hu3DModelPosSetV(p->mg->actor->mdlId, &v);
        p->stkX = 10.0f * stkX;
        p->stkZ = 10.0f * -stkY;
        p->cur = v;
        if (0.0f != stkX || 0.0f != stkY) {
            p->moving = 1;
        }
    }
    fn_1_2BAC(p);
    if (MgSeqModeGet() == 6) {
        fn_1_2B30(p, 0, 1.0f, 0);
        fn_1_140(obj, fn_1_3AB4);
        return;
    }
}

void fn_1_3AB4(OMOBJ *obj)
{
    M736PLAYER *p = obj->data;
    Vec rot;

    if (MgSeqModeGet() == 7) {
        p->timer = 0;
        if (lbl_1_bss_28 != -1) {
            fn_1_140(obj, fn_1_3B58);
            return;
        } else {
            Hu3DModelRotGet(p->mg->actor->mdlId, &rot);
            p->rotY = rot.y;
            fn_1_140(obj, fn_1_3D3C);
            return;
        }
    }
}

/* Winner side: players hop onto the rocket. */
void fn_1_3B58(OMOBJ *obj)
{
    M736PLAYER *p = obj->data;
    Vec pos;

    if (p->timer >= 60) {
        if (p->slot == 0 || p->slot == 2) {
            Hu3DModelObjPosGet(lbl_1_bss_50->mdlObj->mdlId[4], lbl_1_data_1B04, &pos);
        } else {
            Hu3DModelObjPosGet(lbl_1_bss_50->mdlObj->mdlId[4], lbl_1_data_1B0A, &pos);
        }
        Hu3DModelPosSetV(p->mg->actor->mdlId, &pos);
    }
    p->timer++;
    if (p->timer == 60) {
        if (p->win != 0) {
            Hu3DModelCameraSet(p->mg->actor->mdlId, 1);
            Hu3DModelPosSetV(p->mg->actor->mdlId, &lbl_1_data_1A9C[p->slot]);
        } else {
            Hu3DModelCameraSet(p->mg->actor->mdlId, 2);
        }
        Hu3DModelRotSet(p->mg->actor->mdlId, 0.0f, 0.0f, 0.0f);
        fn_1_2B30(p, 2, 1.0f, 0);
    }
    if (MgSeqModeGet() == 8) {
        fn_1_140(obj, fn_1_3E70);
        return;
    }
}

/* Draw: players turn around. */
void fn_1_3D3C(OMOBJ *obj)
{
    M736PLAYER *p = obj->data;

    p->timer++;
    if (p->timer == 60) {
        fn_1_2B30(p, 2, 5.0f, 0x40000001);
    }
    if (p->timer <= 90) {
        Hu3DModelRotSet(p->mg->actor->mdlId, 0.0f, p->rotY * (90 - p->timer) / 30.0f, 0.0f);
    }
    if (MgSeqModeGet() == 8) {
        fn_1_140(obj, fn_1_3E70);
        return;
    }
}

/* Winner phase: cheer or sulk on the rocket. */
void fn_1_3E70(OMOBJ *obj)
{
    M736PLAYER *p = obj->data;
    Vec pos;

    if (lbl_1_bss_28 != -1) {
        if (p->slot == 0 || p->slot == 2) {
            Hu3DModelObjPosGet(lbl_1_bss_50->mdlObj->mdlId[4], lbl_1_data_1B04, &pos);
        } else {
            Hu3DModelObjPosGet(lbl_1_bss_50->mdlObj->mdlId[4], lbl_1_data_1B0A, &pos);
        }
        Hu3DModelPosSetV(p->mg->actor->mdlId, &pos);
    }
    if (p->win != 0) {
        fn_1_2B30(p, 3, 4.0f, 0);
    } else {
        fn_1_2B30(p, 4, 4.0f, 0);
    }
}

/* COM wait time after reaching a waypoint. */
s16 fn_1_3FDC(M736PLAYER *p)
{
    if (PL(lbl_1_data_1ACC[p->slot])->iscom != 0) {
        return lbl_1_rodata_64[p->dif] + (frandmod(4) | 0) + 1; // MATCH HACK
    } else {
        return lbl_1_rodata_74[p->dif] + (frandmod(4) | 0) + 1; // MATCH HACK
    }
}

s16 fn_1_4098(M736PLAYER *p)
{
    switch (p->dif) {
        case 0:
            return 3;
        case 1:
            return 2;
        case 2:
            return 1;
        default:
            return 0;
    }
}

/* COM movement: follows the waypoint chain and waits for its partner. */
void fn_1_40E0(OMOBJ *obj)
{
    M736PLAYER *p;
    M736PLAYER *partner;
    Vec pos;
    Vec diff;
    Vec delta;
    Vec tgt;
    Vec v;
    f32 mag;
    f32 spd;
    s16 ok;

    ok = 1;
    p = obj->data;
    partner = PL(lbl_1_data_1ACC[p->slot]);
    if (partner->iscom != 0 && p->wait > 0) {
        p->wait--;
        return;
    }
    Hu3DModelPosGet(p->mg->actor->mdlId, &pos);
    pos.y = 0.0f;
    if (p->node == -1) {
        return;
    }
    if (p->prevNode == partner->node && partner->iscom != 0) {
        return;
    }
    if (p->side == 0 || p->side == 2) {
        tgt.x = lbl_1_data_34[p->node].pos[0][0];
        tgt.z = lbl_1_data_34[p->node].pos[0][1];
    } else {
        tgt.x = lbl_1_data_34[p->node].pos[1][0];
        tgt.z = lbl_1_data_34[p->node].pos[1][1];
    }
    tgt.y = 0.0f;
    PSVECSubtract(&pos, &tgt, &diff);
    mag = PSVECSquareMag(&diff);
    if (p->side == 0 || p->side == 2) {
        if (ok == 1 && lbl_1_data_34[p->node].tolA[0] > 0) {
            if (pos.x < tgt.x - lbl_1_data_34[p->node].tolA[0] || pos.x > tgt.x + lbl_1_data_34[p->node].tolA[0]) {
                ok = 0;
            }
        }
        if (ok == 1 && lbl_1_data_34[p->node].tolA[1] > 0) {
            if (pos.z < tgt.z - lbl_1_data_34[p->node].tolA[1] || pos.z > tgt.z + lbl_1_data_34[p->node].tolA[1]) {
                ok = 0;
            }
        }
    } else {
        if (ok == 1 && lbl_1_data_34[p->node].tolB[0] > 0) {
            if (pos.x < tgt.x - lbl_1_data_34[p->node].tolB[0] || pos.x > tgt.x + lbl_1_data_34[p->node].tolB[0]) {
                ok = 0;
            }
        }
        if (ok == 1 && lbl_1_data_34[p->node].tolB[1] > 0) {
            if (pos.z < tgt.z - lbl_1_data_34[p->node].tolB[1] || pos.z > tgt.z + lbl_1_data_34[p->node].tolB[1]) {
                ok = 0;
            }
        }
    }
    if (ok == 1) {
        if ((partner->iscom != 0 && mag > 256.0f) || (partner->iscom == 0 && mag > 40000.0f)) {
            ok = 0;
        }
    }
    if (ok == 1) {
        if ((p->wait = lbl_1_data_34[p->node].wait) <= 0) {
            p->wait = fn_1_3FDC(p);
        } else {
            p->wait = fn_1_4098(p);
        }
        p->prevNode = p->node;
        if (p->routeIdx == -1) {
            p->link = lbl_1_data_177E[p->route].link;
            if (p->link == -1) {
                p->node = -1;
                return;
            }
            {
                s16 alt;

                if ((alt = lbl_1_data_15BC[p->link].slot[p->team]) != -1) {
                    p->route = lbl_1_data_15BC[p->link].alt[alt];
                } else {
                    p->route = lbl_1_data_15BC[p->link].def;
                }
            }
            p->routeIdx = 0;
            p->node = lbl_1_data_177E[p->route].node[0];
        } else {
            p->routeIdx++;
            if (p->routeIdx >= 4 || lbl_1_data_177E[p->route].node[p->routeIdx] == -1) {
                p->node = lbl_1_data_177E[p->route].fallback;
                p->routeIdx = -1;
            } else {
                p->node = lbl_1_data_177E[p->route].node[p->routeIdx];
            }
        }
        return;
    }
    if (partner->iscom == 0) {
        if ((p->side & 1) != 0) {
            if ((lbl_1_data_34[p->node].flagB & 1) != 0) {
                if ((f32)lbl_1_data_34[p->node].limB[0] > partner->prev.x) {
                    return;
                }
            }
            if ((lbl_1_data_34[p->node].flagB & 2) != 0) {
                if ((f32)lbl_1_data_34[p->node].limB[1] < partner->prev.x) {
                    return;
                }
            }
            if ((lbl_1_data_34[p->node].flagB & 4) != 0) {
                if ((f32)lbl_1_data_34[p->node].limB[2] > partner->prev.z) {
                    return;
                }
            }
            if ((lbl_1_data_34[p->node].flagB & 8) != 0) {
                if ((f32)lbl_1_data_34[p->node].limB[3] < partner->prev.z) {
                    return;
                }
            }
        } else {
            if ((lbl_1_data_34[p->node].flagA & 1) != 0) {
                if ((f32)lbl_1_data_34[p->node].limA[0] > partner->prev.x) {
                    return;
                }
            }
            if ((lbl_1_data_34[p->node].flagA & 2) != 0) {
                if ((f32)lbl_1_data_34[p->node].limA[1] < partner->prev.x) {
                    return;
                }
            }
            if ((lbl_1_data_34[p->node].flagA & 4) != 0) {
                if ((f32)lbl_1_data_34[p->node].limA[2] > partner->prev.z) {
                    return;
                }
            }
            if ((lbl_1_data_34[p->node].flagA & 8) != 0) {
                if ((f32)lbl_1_data_34[p->node].limA[3] < partner->prev.z) {
                    return;
                }
            }
        }
    }
    if (partner->iscom == 0 && p->wait > 0) {
        p->wait--;
        return;
    }
    PSVECSubtract(&pos, &p->lastPos, &delta);
    delta.y = 0.0f;
    if (PSVECSquareMag(&delta) < 4.0f) {
        p->stuck++;
        if (p->stuck > 4) {
            p->wait = 12;
            return;
        }
    } else {
        p->lastPos = pos;
        p->stuck = 0;
    }
    PSVECNormalize(&diff, &diff);
    if (mag < 6400.0f) {
        spd = 10.0f + 70.0f * (mag / 6400.0f);
    } else {
        spd = 80.0f;
    }
    if (spd > 10.0f + p->speed2) {
        p->speed2 += 10.0f;
    } else {
        p->speed2 = spd;
    }
    PSVECScale(&diff, &diff, p->speed2);
    Hu3DModelPosGet(p->mg->actor->mdlId, &v);
    v.x -= diff.x / 8.0f;
    v.y = 0.0f;
    v.z -= diff.z / 8.0f;
    Hu3DModelPosSetV(p->mg->actor->mdlId, &v);
    p->stkX = -diff.x / 8.0f;
    p->stkZ = -diff.z / 8.0f;
    p->cur = v;
    if (0.0f != diff.x || 0.0f != diff.z) {
        p->moving = 1;
    }
}

/* Lays out the fence between two players. a/b are the player positions (adjusted in place),
 * c/d receive the outer corners. */
void fn_1_4F48(M736TEAM *t, Vec *a, Vec *b, Vec *c, Vec *d, s32 flag)
{
    Vec mid;
    f32 s;
    f32 ang;
    f32 dz;
    f32 dx;
    f32 a1;
    f32 a2;
    s32 i;

    mid.x = (a->x + b->x) / 2.0f;
    mid.z = (a->z + b->z) / 2.0f;
    mid.y = 0.0f;
    t->center = mid;
    dx = a->x - b->x;
    dz = a->z - b->z;
    a1 = atan2(dz, dx);
    a2 = a1;
    ang = a2;
    t->ang = ang;
    s = 270.0 * cos(ang);
    a->x = mid.x + s;
    b->x = mid.x - s;
    s = 270.0 * sin(ang);
    a->z = mid.z + s;
    b->z = mid.z - s;
    s = 296.0 * cos(ang);
    c->x = mid.x + s;
    d->x = mid.x - s;
    s = 296.0 * sin(ang);
    c->z = mid.z + s;
    d->z = mid.z - s;
    t->cornerA = *c;
    t->cornerB = *d;
    if (flag == 0) {
        for (i = 0; i < 16; i++) {
            s = ((296.0f * (i + 1)) / 17.0f) * cos(ang);
            t->fenceA[i].x = mid.x + s;
            t->fenceB[i].x = mid.x - s;
            s = ((296.0f * (i + 1)) / 17.0f) * sin(ang);
            t->fenceA[i].z = mid.z + s;
            t->fenceB[i].z = mid.z - s;
        }
    }
    t->rot = 90.0 + 180.0 * (-ang / 3.141592653589793);
    Hu3DModelPosSet(t->mdl, mid.x, mid.y, mid.z);
}

/* Team setup: fence model, side assignment of the pair and the COM route slots. */
void fn_1_52F8(OMOBJ *obj)
{
    M736TEAM *t = obj->data;
    MGACTOR_PARAM unused = { 0.0f, 0.0f, 0, 0, NULL, 0, 0, NULL };
    Vec a;
    Vec b;
    Vec c;
    Vec d;
    s16 n;
    s16 total;
    s16 i;
    s16 j;
    s16 k;
    s16 rnd;
    s16 wt;

    t->mdl = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_rodata_9C[t->no], HU_MEMNUM_OVL, HEAP_DATA));
    t->streak = 0;
    Hu3DModelShadowSet(t->mdl);
    Hu3DModelCameraSet(t->mdl, t->no == 0 ? 1 : 2);
    a = lbl_1_data_1A6C[PL(t->p[0])->slot];
    b = lbl_1_data_1A6C[PL(t->p[1])->slot];
    fn_1_4F48(t, &a, &b, &c, &d, 1);
    if (PL(t->p[0])->iscom != 0 && PL(t->p[1])->iscom != 0) {
        n = 6 - PL(t->p[0])->dif - PL(t->p[1])->dif;
        total = 0;
        for (i = 0; i < lbl_1_data_177C; i++) {
            total += lbl_1_data_15BC[i].weight;
        }
        for (i = 0; i < n; i++) {
            rnd = frandmod(total);
            j = k = 0;
            do {
                wt = lbl_1_data_15BC[j].weight;
                if (wt > 0) {
                    if (rnd >= wt) {
                        rnd -= wt;
                        j++;
                    } else {
                        if (lbl_1_data_15BC[j].slot[t->no] == -1) {
                            lbl_1_data_15BC[j].slot[t->no] = rnd;
                            break;
                        }
                        rnd++;
                    }
                } else {
                    j++;
                    if (j == lbl_1_data_177C) {
                        j = 0;
                        k++;
                    }
                }
            } while (k < 2);
        }
    }
    fn_1_140(obj, fn_1_7AEC);
}

/* Fence hit test along a segment between two points; spreads the impulse over the two players
 * by where the hit lies on the segment. */
s32 fn_1_5654(M736TEAM *t, f32 dx, f32 dz, s32 a, s32 b, s32 hit, Vec va, Vec vb, s32 side, s32 idx)
{
    MGACTOR_COLMAP_POLY poly;
    Vec p1;
    Vec p2;
    Vec n;
    Vec h;
    f32 d1sq;
    f32 d2sq;
    f32 d1;
    f32 d2;
    f32 frac;
    f32 w1;
    f32 w2;

    p1.x = va.x + dx;
    p1.z = va.z + dz;
    p2.x = vb.x + dx;
    p2.z = vb.z + dz;
    if (MgActorColMapPolyGet(&p1, &p2, t->no == 0 ? 3 : 4, &poly) == 1) {
        n = poly.obj->mesh.face->faces[poly.triNo].normal;
        h = poly.pos;
        d1sq = (h.x - p1.x) * (h.x - p1.x) + (h.z - p1.z) * (h.z - p1.z);
        d1 = sqrtf(d1sq);
        d2sq = (h.x - p2.x) * (h.x - p2.x) + (h.z - p2.z) * (h.z - p2.z);
        d2 = sqrtf(d2sq);
        if (side == 0) {
            frac = d1 / (d1 + d2);
            if (frac < 0.25f) {
                w1 = 1.0f + 2.0f * frac / 3.0f;
                w2 = 2.0f * frac;
            } else if (frac < 0.5f) {
                w1 = 1.3333334f - 2.0f * frac / 3.0f;
                w2 = 2.0f * frac;
            } else if (frac < 0.75f) {
                w1 = 2.0f - 2.0f * frac;
                w2 = 0.6666667f + 2.0f * frac / 3.0f;
            } else {
                w1 = 2.0f - 2.0f * frac;
                w2 = 1.6666666f - 2.0f * frac / 3.0f;
            }
        } else {
            frac = d2 / (d1 + d2);
            if (frac < 0.25f) {
                w2 = 1.0f + 2.0f * frac / 3.0f;
                w1 = 2.0f * frac;
            } else if (frac < 0.5f) {
                w2 = 1.3333334f - 2.0f * frac / 3.0f;
                w1 = 2.0f * frac;
            } else if (frac < 0.75f) {
                w2 = 2.0f - 2.0f * frac;
                w1 = 0.6666667f + 2.0f * frac / 3.0f;
            } else {
                w2 = 2.0f - 2.0f * frac;
                w1 = 1.6666666f - 2.0f * frac / 3.0f;
            }
        }
        t->imp[0] += 3.0f * (n.x * w1);
        t->imp[1] += 3.0f * (n.z * w1);
        t->imp[2] += 3.0f * (n.x * w2);
        t->imp[3] += 3.0f * (n.z * w2);
        if (hit == 0) {
            PL(a)->vx = 0.0f;
            PL(a)->vz = 0.0f;
            PL(b)->vx = 0.0f;
            PL(b)->vz = 0.0f;
        }
        PL(a)->vx += n.x * w1;
        PL(a)->vz += n.z * w1;
        PL(b)->vx += n.x * w2;
        PL(b)->vz += n.z * w2;
        PL(a)->hit = 2;
        PL(b)->hit = 2;
        t->hits++;
        hit = 1;
    }
    return hit;
}

/* Fence hit test with a single segment, pushing only one player. */
s32 fn_1_5F10(M736TEAM *t, f32 dx, f32 dz, s32 a, s32 b, s32 hit, Vec v, s32 side)
{
    MGACTOR_COLMAP_POLY poly;
    Vec p1;
    Vec p2;
    Vec n;

    p1.x = v.x + dx;
    p1.z = v.z + dz;
    p2.x = v.x - dx;
    p2.z = v.z - dz;
    if (MgActorColMapPolyGet(&p1, &p2, t->no == 0 ? 3 : 4, &poly) == 1) {
        n = poly.obj->mesh.face->faces[poly.triNo].normal;
        if (hit == 0) {
            PL(a)->vx = 0.0f;
            PL(a)->vz = 0.0f;
            PL(b)->vx = 0.0f;
            PL(b)->vz = 0.0f;
        }
        if (side == 0) {
            t->imp[0] += 3.0f * n.x;
            t->imp[1] += 3.0f * n.z;
            PL(a)->vx += n.x;
            PL(a)->vz += n.z;
            PL(a)->hit = 2;
        } else {
            t->imp[2] += 3.0f * n.x;
            t->imp[3] += 3.0f * n.z;
            PL(b)->vx += n.x;
            PL(b)->vz += n.z;
            PL(b)->hit = 2;
        }
        t->hits++;
        hit = 1;
    }
    return hit;
}

/* Fence post hit test: weight by the post index along the fence. */
s32 fn_1_6218(M736TEAM *t, f32 dx, f32 dz, s32 a, s32 b, s32 hit, Vec v, s32 k, s32 mode)
{
    MGACTOR_COLMAP_POLY poly;
    Vec p1;
    Vec p2;
    Vec n;
    f32 f28;
    f32 f27;
    f32 frac;
    f32 w1;
    f32 w2;

    p1.x = v.x + dx;
    p1.z = v.z + dz;
    p2.x = v.x - dx;
    p2.z = v.z - dz;
    if (MgActorColMapPolyGet(&p1, &p2, t->no == 0 ? 3 : 4, &poly) == 1) {
        n = poly.obj->mesh.face->faces[poly.triNo].normal;
        if (hit == 0) {
            PL(a)->vx = 0.0f;
            PL(a)->vz = 0.0f;
            PL(b)->vx = 0.0f;
            PL(b)->vz = 0.0f;
        }
        f28 = (17 - k) / 17;
        f27 = 1.0f - f28;
        if (k >= 0) {
            frac = f28 / (f28 + f27);
            if (frac < 0.25f) {
                w1 = 1.0f + 2.0f * frac / 3.0f;
                w2 = 2.0f * frac;
            } else if (frac < 0.5f) {
                w1 = 1.3333334f - 2.0f * frac / 3.0f;
                w2 = 2.0f * frac;
            } else if (frac < 0.75f) {
                w1 = 2.0f - 2.0f * frac;
                w2 = 0.6666667f + 2.0f * frac / 3.0f;
            } else {
                w1 = 2.0f - 2.0f * frac;
                w2 = 1.6666666f - 2.0f * frac / 3.0f;
            }
        } else {
            frac = f27 / (f28 + f27);
            if (frac < 0.25f) {
                w2 = 1.0f + 2.0f * frac / 3.0f;
                w1 = 2.0f * frac;
            } else if (frac < 0.5f) {
                w2 = 1.3333334f - 2.0f * frac / 3.0f;
                w1 = 2.0f * frac;
            } else if (frac < 0.75f) {
                w2 = 2.0f - 2.0f * frac;
                w1 = 0.6666667f + 2.0f * frac / 3.0f;
            } else {
                w2 = 2.0f - 2.0f * frac;
                w1 = 1.6666666f - 2.0f * frac / 3.0f;
            }
        }
        t->imp[0] += 3.0f * (n.x * w1);
        t->imp[1] += 3.0f * (n.z * w1);
        t->imp[2] += 3.0f * (n.x * w2);
        t->imp[3] += 3.0f * (n.z * w2);
        PL(a)->vx += n.x * w1;
        PL(a)->vz += n.z * w1;
        PL(b)->vx += n.x * w2;
        PL(b)->vz += n.z * w2;
        PL(a)->hit = 2;
        PL(b)->hit = 2;
        t->hits++;
        hit = 1;
    }
    return hit;
}

/* Hit test of the line from va+d to vb, then the reverse. */
s32 fn_1_68BC(M736TEAM *t, f32 dx, f32 dz, s32 a, s32 b, s32 hit, Vec va, Vec vb, s32 side, s32 idx)
{
    MGACTOR_COLMAP_POLY poly;
    Vec p1;
    Vec p2;

    p1.x = va.x + dx;
    p1.z = va.z + dz;
    p2.x = vb.x;
    p2.z = vb.z;
    if (MgActorColMapPolyGet(&p1, &p2, t->no == 0 ? 3 : 4, &poly) == 1) {
        Vec n;

        n = poly.obj->mesh.face->faces[poly.triNo].normal;
        if (hit == 0) {
            PL(a)->vx = 0.0f;
            PL(a)->vz = 0.0f;
            PL(b)->vx = 0.0f;
            PL(b)->vz = 0.0f;
        }
        if (side == 0) {
            t->imp[0] += 3.0f * n.x;
            t->imp[1] += 3.0f * n.z;
            PL(a)->vx += n.x;
            PL(a)->vz += n.z;
            PL(a)->hit = 2;
        } else {
            t->imp[2] += 3.0f * n.x;
            t->imp[3] += 3.0f * n.z;
            PL(b)->vx += n.x;
            PL(b)->vz += n.z;
            PL(b)->hit = 2;
        }
        t->hits++;
        hit = 1;
    }
    if (MgActorColMapPolyGet(&p2, &p1, t->no == 0 ? 3 : 4, &poly) == 1) {
        Vec n;

        n = poly.obj->mesh.face->faces[poly.triNo].normal;
        if (hit == 0) {
            PL(a)->vx = 0.0f;
            PL(a)->vz = 0.0f;
            PL(b)->vx = 0.0f;
            PL(b)->vz = 0.0f;
        }
        if (side == 0) {
            t->imp[0] += 3.0f * n.x;
            t->imp[1] += 3.0f * n.z;
            PL(a)->vx += n.x;
            PL(a)->vz += n.z;
            PL(a)->hit = 2;
        } else {
            t->imp[2] += 3.0f * n.x;
            t->imp[3] += 3.0f * n.z;
            PL(b)->vx += n.x;
            PL(b)->vz += n.z;
            PL(b)->hit = 2;
        }
        t->hits++;
        hit = 1;
    }
    return hit;
}

/* Gate check: when the pair passes through a gate rectangle the two partners swap sides and
 * COM route state is reset to the gate's entry. */
void fn_1_6E08(M736TEAM *t, Vec a, Vec b)
{
    s32 i;
    s32 crossed;

    for (i = 0; i < 7; i++) {
        crossed = 0;
        switch (lbl_1_data_196A[i].type) {
            case 0:
                if (a.x > lbl_1_data_196A[i].x0 && a.z < lbl_1_data_196A[i].z0 && b.x < lbl_1_data_196A[i].x1
                    && b.z > lbl_1_data_196A[i].z1) {
                    PL(t->p[0])->side = 1;
                    PL(t->p[1])->side = 0;
                    crossed = 1;
                }
                if (b.x > lbl_1_data_196A[i].x0 && b.z < lbl_1_data_196A[i].z0 && a.x < lbl_1_data_196A[i].x1
                    && a.z > lbl_1_data_196A[i].z1) {
                    PL(t->p[0])->side = 0;
                    PL(t->p[1])->side = 1;
                    crossed = 2;
                }
                break;
            case 1:
                if (a.x < lbl_1_data_196A[i].x0 && a.z < lbl_1_data_196A[i].z0 && b.x > lbl_1_data_196A[i].x1
                    && b.z > lbl_1_data_196A[i].z1) {
                    PL(t->p[0])->side = 1;
                    PL(t->p[1])->side = 0;
                    crossed = 1;
                }
                if (b.x < lbl_1_data_196A[i].x0 && b.z < lbl_1_data_196A[i].z0 && a.x > lbl_1_data_196A[i].x1
                    && a.z > lbl_1_data_196A[i].z1) {
                    PL(t->p[0])->side = 0;
                    PL(t->p[1])->side = 1;
                    crossed = 2;
                }
                break;
            case 2:
                if (a.x > lbl_1_data_196A[i].x0 && a.z < lbl_1_data_196A[i].z0 && b.x < lbl_1_data_196A[i].x1
                    && b.z > lbl_1_data_196A[i].z1) {
                    PL(t->p[0])->side = 0;
                    PL(t->p[1])->side = 1;
                    crossed = 1;
                }
                if (b.x > lbl_1_data_196A[i].x0 && b.z < lbl_1_data_196A[i].z0 && a.x < lbl_1_data_196A[i].x1
                    && a.z > lbl_1_data_196A[i].z1) {
                    PL(t->p[0])->side = 1;
                    PL(t->p[1])->side = 0;
                    crossed = 2;
                }
                break;
            case 3:
                if (a.x < lbl_1_data_196A[i].x0 && a.z < lbl_1_data_196A[i].z0 && b.x > lbl_1_data_196A[i].x1
                    && b.z > lbl_1_data_196A[i].z1) {
                    PL(t->p[0])->side = 0;
                    PL(t->p[1])->side = 1;
                    crossed = 1;
                }
                if (b.x < lbl_1_data_196A[i].x0 && b.z < lbl_1_data_196A[i].z0 && a.x > lbl_1_data_196A[i].x1
                    && a.z > lbl_1_data_196A[i].z1) {
                    PL(t->p[0])->side = 1;
                    PL(t->p[1])->side = 0;
                    crossed = 2;
                }
                break;
        }
        if (crossed != 0) {
            PL(t->p[0])->link = lbl_1_data_196A[i].link;
            PL(t->p[1])->link = lbl_1_data_196A[i].link;
            PL(t->p[0])->node = lbl_1_data_196A[i].node;
            PL(t->p[1])->node = lbl_1_data_196A[i].node;
            PL(t->p[0])->route = lbl_1_data_196A[i].route;
            PL(t->p[1])->route = lbl_1_data_196A[i].route;
            PL(t->p[0])->routeIdx = lbl_1_data_196A[i].routeIdx;
            PL(t->p[1])->routeIdx = lbl_1_data_196A[i].routeIdx;
            PL(t->p[0])->prevNode = -1;
            PL(t->p[1])->prevNode = -1;
        }
    }
}

/* Team update: moves the pair, rebuilds the fence and resolves fence collisions. */
void fn_1_7AEC(OMOBJ *obj)
{
    M736TEAM *t = obj->data;
    s32 i0;
    s32 i1;
    Vec posA;
    Vec posB;
    Vec e; // MATCH HACK
    Vec f; // MATCH HACK
    Vec c;
    Vec d;
    f32 sn;
    f32 cs;
    s32 hit;
    s32 hit2; // MATCH HACK
    s32 i;
    f32 ax;
    f32 az;
    f32 bx;
    f32 bz;

    if (MgSeqModeGet() == 7) {
        t->timer = 0;
        fn_1_140(obj, fn_1_9474);
        return;
    }
    i0 = t->p[0];
    Hu3DModelPosGet(PL(i0)->mg->actor->mdlId, &posA);
    i1 = t->p[1];
    Hu3DModelPosGet(PL(i1)->mg->actor->mdlId, &posB);
    if ((PL(i0)->iscom != 0 && PL(i1)->iscom == 0) || (PL(i0)->iscom == 0 && PL(i1)->iscom != 0)) {
        fn_1_6E08(t, posA, posB);
    }
    ax = posA.x - 0.1f * (posB.x - PL(i1)->prev.x);
    az = posA.z - 0.1f * (posB.z - PL(i1)->prev.z);
    bx = posB.x - 0.1f * (posA.x - PL(i0)->prev.x);
    bz = posB.z - 0.1f * (posA.z - PL(i0)->prev.z);
    posA.x = ax;
    posA.z = az;
    posB.x = bx;
    posB.z = bz;
    if (PL(i0)->hit != 0) {
        PL(i0)->hit--;
        posA.x += PL(i0)->vx;
        posA.z += PL(i0)->vz;
    } else {
        PL(i0)->vx = 0.0f;
        PL(i0)->vz = 0.0f;
    }
    if (PL(i1)->hit != 0) {
        PL(i1)->hit--;
        posB.x += PL(i1)->vx;
        posB.z += PL(i1)->vz;
    } else {
        PL(i1)->vx = 0.0f;
        PL(i1)->vz = 0.0f;
    }
    if (MgSeqModeGet() == 5) {
        if (posA.z > 3560.0f) {
            posA.z = 3560.0f;
        }
        if (posB.z > 3560.0f) {
            posB.z = 3560.0f;
        }
    }
    fn_1_4F48(t, &posA, &posB, &c, &d, 0);
    hit = hit2 = 0;
    t->hits = 0;
    t->imp[0] = t->imp[2] = t->imp[1] = t->imp[3] = 0.0f;
    e.y = f.y = 65.0f;
    sn = 58.0 * sin(t->ang);
    cs = 58.0 * cos(t->ang);
    hit = fn_1_5654(t, -sn, cs, i0, i1, hit, c, d, 0, 0);
    hit = fn_1_5654(t, sn, -cs, i0, i1, hit, d, c, 1, 1);
    hit = fn_1_5654(t, -sn, cs, i0, i1, hit, d, c, 1, 2);
    hit = fn_1_5654(t, sn, -cs, i0, i1, hit, c, d, 0, 3);
    hit = fn_1_5F10(t, sn, -cs, i0, i1, hit, c, 0);
    hit = fn_1_5F10(t, -sn, cs, i0, i1, hit, d, 1);
    hit = fn_1_5F10(t, -sn, cs, i0, i1, hit, c, 0);
    hit = fn_1_5F10(t, sn, -cs, i0, i1, hit, d, 1);
    hit = fn_1_6218(t, sn, -cs, i0, i1, hit, t->center, 0, 4);
    hit = fn_1_6218(t, -sn, cs, i0, i1, hit, t->center, 0, 5);
    hit = fn_1_68BC(t, sn, -cs, i0, i1, hit, c, posA, 0, 0);
    hit = fn_1_68BC(t, -sn, cs, i0, i1, hit, d, posB, 1, 1);
    hit = fn_1_68BC(t, -sn, cs, i0, i1, hit, c, posA, 0, 2);
    hit = fn_1_68BC(t, sn, -cs, i0, i1, hit, d, posB, 1, 3);
    sn = 46.4f * sin(t->ang);
    cs = 46.4f * cos(t->ang);
    hit = fn_1_5654(t, -sn, cs, i0, i1, hit, c, d, 0, 0);
    hit = fn_1_5654(t, sn, -cs, i0, i1, hit, d, c, 1, 1);
    hit = fn_1_5654(t, -sn, cs, i0, i1, hit, d, c, 1, 2);
    hit = fn_1_5654(t, sn, -cs, i0, i1, hit, c, d, 0, 3);
    sn = 58.0 * sin(t->ang);
    cs = 58.0 * cos(t->ang);
    for (i = 0; i < 16; i++) {
        c = t->fenceA[i];
        d = t->fenceB[i];
        hit = fn_1_6218(t, sn, -cs, i0, i1, hit, c, i + 1, 0);
        hit = fn_1_6218(t, -sn, cs, i0, i1, hit, d, -(i + 1), 1);
        hit = fn_1_6218(t, -sn, cs, i0, i1, hit, c, i + 1, 2);
        hit = fn_1_6218(t, sn, -cs, i0, i1, hit, d, -(i + 1), 3);
    }
    if (hit == 1) {
        t->streak++;
        posA.x = PL(i0)->prev.x + (posA.x - PL(i0)->prev.x) / (1.0f + t->streak);
        posA.z = PL(i0)->prev.z + (posA.z - PL(i0)->prev.z) / (1.0f + t->streak);
        posB.x = PL(i1)->prev.x + (posB.x - PL(i1)->prev.x) / (1.0f + t->streak);
        posB.z = PL(i1)->prev.z + (posB.z - PL(i1)->prev.z) / (1.0f + t->streak);
        posA.x += t->imp[0] / t->hits;
        posA.z += t->imp[1] / t->hits;
        posB.x += t->imp[2] / t->hits;
        posB.z += t->imp[3] / t->hits;
        fn_1_4F48(t, &posA, &posB, &c, &d, 1);
    } else {
        t->streak = 0;
    }
    Hu3DModelPosSetV(PL(i0)->mg->actor->mdlId, &posA);
    Hu3DModelPosSetV(PL(i1)->mg->actor->mdlId, &posB);
    PL(i0)->prev = posA;
    PL(i1)->prev = posB;
    t->prevCornerA = t->cornerA;
    t->prevCornerB = t->cornerB;
    t->prevAng = t->ang;
    t->prevRot = t->rot;
    t->timer++;
}

/* Post-race: hides the fence of the winner or sinks it on a draw. */
void fn_1_9474(OMOBJ *obj)
{
    M736TEAM *t = obj->data;
    Vec v;

    t->timer++;
    if (t->timer == 60 && lbl_1_bss_28 != -1) {
        Hu3DModelAttrSet(t->mdl, 1);
        fn_1_140(obj, NULL);
    } else if (t->timer > 60 && lbl_1_bss_28 == -1) {
        Hu3DModelPosGet(t->mdl, &v);
        if (v.y > -65.0f) {
            v.y -= 5.0f;
            Hu3DModelPosSetV(t->mdl, &v);
        }
    }
}

/* Keeps the fence models facing along the pair axis. */
void fn_1_9558(void)
{
    if ((MgSeqModeGet() != 7 || MgSeqFrameNoGet() < 60) && MgSeqModeGet() >= 2 && MgSeqModeGet() <= 7
        && (MgSeqModeGet() != 2 || MgSeqFrameNoGet() >= 3)) {
        Hu3DModelRotSet(PL(lbl_1_bss_44[0]->p[0])->mg->actor->mdlId, 0.0f, 180.0f + lbl_1_bss_44[0]->rot, 0.0f);
        Hu3DModelRotSet(PL(lbl_1_bss_44[0]->p[1])->mg->actor->mdlId, 0.0f, lbl_1_bss_44[0]->rot, 0.0f);
        Hu3DModelRotSet(PL(lbl_1_bss_44[1]->p[0])->mg->actor->mdlId, 0.0f, 180.0f + lbl_1_bss_44[1]->rot, 0.0f);
        Hu3DModelRotSet(PL(lbl_1_bss_44[1]->p[1])->mg->actor->mdlId, 0.0f, lbl_1_bss_44[1]->rot, 0.0f);
        Hu3DModelRotSet(lbl_1_bss_44[0]->mdl, 0.0f, lbl_1_bss_44[0]->rot - 90.0f, 0.0f);
        Hu3DModelRotSet(lbl_1_bss_44[1]->mdl, 0.0f, lbl_1_bss_44[1]->rot - 90.0f, 0.0f);
    }
}
