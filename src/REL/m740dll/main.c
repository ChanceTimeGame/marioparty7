/* Hides the Hu3DParticleAttrReset prototype: the original called it undeclared (implicit int), see hu3d.h. */
#define M740DLL_IMPL
#include "dolphin.h"
#define MATH_CPLUSPLUS_INLINE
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
#include "game/sprite.h"
#include "game/wipe.h"

/* m740: two teams of two players ride vehicles down a track toward +Z (a variant of the m736 template).
 * Work structs are guesses from field use. */

extern void *memset(void *dst, int val, u32 n);
extern void OSReport(const char *fmt, ...);
extern u32 OSGetTick(void);

/* Sequencer-owned object work (fn_1_2F0). */
typedef struct M740Main_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s16 timer;
} M740MAIN; /* size 0xC */

/* Camera work (object fn_1_1774). Two split-screen cameras. */
typedef struct M740Cam_s {
    /* 0x00 */ Vec eye[2];
    /* 0x18 */ Vec tgt[2];
    /* 0x30 */ Vec pos[2];
    /* 0x48 */ f32 z[2];
    /* 0x50 */ f32 scale[2];
    /* 0x58 */ s32 timer;
} M740CAM; /* size 0x5C */

/* Per-team work (object fn_1_7728): a vehicle carrying two players. */
typedef struct M740Team_s {
    /* 0x00 */ s16 no;
    /* 0x02 */ s16 p[2];
    /* 0x06 */ s16 mdl[5];
    /* 0x10 */ s16 mot[5][6];
    /* 0x4C */ s32 motion[5];
    /* 0x60 */ s16 unk60;
    /* 0x62 */ s16 idx;
    /* 0x64 */ u16 seat[4];
    /* 0x6C */ u16 order[4];
    /* 0x74 */ u16 seat2[4];
    /* 0x7C */ s16 state;
    s16 pad7E;
    /* 0x80 */ f32 speed;
    /* 0x84 */ f32 zStart;
    u8 pad88[4];
    /* 0x8C */ s16 unk8C;
    /* 0x8E */ u16 tmr;
    /* 0x90 */ s16 unk90;
    s16 pad92;
    /* 0x94 */ s32 unk94;
    /* 0x98 */ s16 part[4];
} M740TEAM; /* size 0xA0 */

/* Per-player work (object fn_1_68BC). */
typedef struct M740Player_s {
    /* 0x00 */ MGPLAYER *mg;
    /* 0x04 */ s16 win;
    /* 0x06 */ s16 no;
    /* 0x08 */ s16 slot;
    /* 0x0A */ s16 team;
    /* 0x0C */ s16 charNo;
    /* 0x0E */ s16 padNo;
    /* 0x10 */ s32 motion;
    /* 0x14 */ s32 timer;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s16 iscom;
    /* 0x22 */ s16 dif;
    /* 0x24 */ s16 wait;
    s16 pad26;
    /* 0x28 */ u32 input;
} M740PLAYER; /* size 0x2C */

/* HUD sprite group state per player side (bss_54). */
typedef struct M740Hud_s {
    /* 0x00 */ s16 grp;
    /* 0x02 */ s16 state;
    /* 0x04 */ s16 timer;
    /* 0x06 */ s16 prev;
    /* 0x08 */ f32 scale;
    /* 0x0C */ u16 idx;
    s16 padE;
} M740HUD; /* size 0x10 */

/* Stage work (bss_1A5C, object fn_1_2E00). */
typedef struct M740Game_s {
    /* 0x00 */ OMOBJ *unk0;
    /* 0x04 */ OMOBJ *mdlObj; /* holds the stage model ids in mdlId */
    /* 0x08 */ s16 timer;
    /* 0x0A */ s16 a[3][2]; /* models that turn to face the team vehicles */
    /* 0x16 */ s16 a2[3][2];
    /* 0x22 */ s16 b[4][2]; /* road vehicle models */
    /* 0x32 */ s16 c[4][2]; /* their shadows */
    /* 0x42 */ s16 state[4][2];
    /* 0x52 */ s16 tm[4][2];
    /* 0x62 */ s16 sidx[4];
    s16 pad6A;
    /* 0x6C */ Vec lim[4][2];
    /* 0xCC */ s32 motA;
    /* 0xD0 */ s32 motB;
    /* 0xD4 */ s16 fx[5][2]; /* winner scene models; the 4-model loop overruns row 2 into row 3 as in the original */
    /* 0xE8 */ s32 mot0;
    /* 0xEC */ s32 mot1;
} M740GAME; /* size 0xF0 */

/* Falling confetti (bss_94). */
typedef struct M740Conf_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec vel;
    /* 0x18 */ Vec rot;
    /* 0x24 */ f32 scale;
    /* 0x28 */ s16 mdl;
    s16 pad2A;
} M740CONF; /* size 0x2C */

void fn_1_2F0(s16 mode, s16 frame);
void fn_1_368(s16 mode, s16 frame);
void fn_1_36C(s16 mode, s16 frame);
void fn_1_3E0(s16 mode, s16 frame);
void fn_1_3E4(s16 mode, s16 frame);
void fn_1_438(s16 mode, s16 frame);
void fn_1_43C(s16 mode, s16 frame);
void fn_1_440(s16 mode, s16 frame);
void fn_1_444(s16 mode, s16 frame);
void fn_1_2CC(void);
void fn_1_7B0(OMOBJ *obj);
void fn_1_A04(OMOBJ *obj);
void fn_1_B20(OMOBJ *obj);
void fn_1_1014(OMOBJ *obj);
void fn_1_1774(OMOBJ *obj);
void fn_1_1898(OMOBJ *obj);
void fn_1_1918(OMOBJ *obj);
void fn_1_19B4(OMOBJ *obj);
void fn_1_1CC0(OMOBJ *obj);
void fn_1_1EF0(OMOBJ *obj);
void fn_1_1FBC(OMOBJ *obj);
void fn_1_203C(OMOBJ *obj);
void fn_1_2E00(OMOBJ *obj);
void fn_1_68BC(OMOBJ *obj);
void fn_1_7728(OMOBJ *obj);
void fn_1_6C30(OMOBJ *obj);
void fn_1_6CB0(OMOBJ *obj);
void fn_1_6D14(OMOBJ *obj);
void fn_1_6D98(OMOBJ *obj);
void fn_1_6E28(OMOBJ *obj);
void fn_1_6F4C(OMOBJ *obj);
void fn_1_6FAC(OMOBJ *obj);
void fn_1_7080(OMOBJ *obj);
void fn_1_7FF8(OMOBJ *obj);
void fn_1_58F0(OMOBJ *obj);
void fn_1_4AD0(OMOBJ *obj);
void fn_1_88C8(OMOBJ *obj);
void fn_1_1168(M740CAM *cam, u16 idx);
void *fn_1_A0(s32 prio, u32 size, OMOBJFUNC func);
void fn_1_140(OMOBJ *obj, OMOBJFUNC func);

/* Data */
MGSEQPARAM lbl_1_data_0
    = { 0, 1, fn_1_2F0, fn_1_368, fn_1_36C, fn_1_3E0, fn_1_3E4, fn_1_438, fn_1_43C, fn_1_440, fn_1_444 };
s32 lbl_1_data_28[2] = { -1, 0 };
s16 lbl_1_data_30[4][2] = { { 70, 90 }, { 60, 80 }, { 50, 75 }, { 30, 60 } };
f32 lbl_1_data_40[4] = { 0.7f, 0.85f, 2.0f, 2.0f };
char lbl_1_data_50[] = "mashin_move_A-Null3";
char lbl_1_data_64[] = "mashin_move_A-Null5";
char lbl_1_data_78[] = "mashin_move_A-Null6";
char lbl_1_data_8C[] = "mashin_move_A-Null4";
char lbl_1_data_A0[] = "mashin_move_A-null7";
char lbl_1_data_B4[] = "mashin_move_A-null8";
char lbl_1_data_C8[] = "mashin_move_A-null9";
char lbl_1_data_DC[24] = "mashin_move_A-null10";
char *lbl_1_data_F4[8] = { lbl_1_data_50, lbl_1_data_64, lbl_1_data_78, lbl_1_data_8C, lbl_1_data_A0, lbl_1_data_B4, lbl_1_data_C8, lbl_1_data_DC };
char lbl_1_data_114[] = "mashin_move_A-null1";
char lbl_1_data_128[] = "mashin_move_A-null2";
char *lbl_1_data_13C[2] = { lbl_1_data_114, lbl_1_data_128 };
char lbl_1_data_144[] = "null1";
char lbl_1_data_14A[] = "null2";
char lbl_1_data_150[] = "null3";
char lbl_1_data_156[] = "null4";
char lbl_1_data_15C[] = "null5";
char lbl_1_data_162[] = "null6";
char lbl_1_data_168[] = "null7";
char lbl_1_data_16E[] = "null8";
char *lbl_1_data_174[8] = { lbl_1_data_144, lbl_1_data_14A, lbl_1_data_150, lbl_1_data_156, lbl_1_data_15C, lbl_1_data_162, lbl_1_data_168, lbl_1_data_16E };
char lbl_1_data_194[] = "null11";
char lbl_1_data_19B[] = "null12";
char lbl_1_data_1A2[10] = "null13";
char *lbl_1_data_1AC[3] = { lbl_1_data_194, lbl_1_data_19B, lbl_1_data_1A2 };
char lbl_1_data_1B8[] = "null16";
char lbl_1_data_1BF[] = "null17";
char lbl_1_data_1C6[] = "null18";
char lbl_1_data_1CD[] = "null20";
char *lbl_1_data_1D4[4] = { lbl_1_data_1B8, lbl_1_data_1BF, lbl_1_data_1C6, lbl_1_data_1CD };
char lbl_1_data_1E4[] = "null24";
char lbl_1_data_1EB[] = "null25";
char lbl_1_data_1F2[] = "null26";
char lbl_1_data_1F9[] = "null27";
char lbl_1_data_200[8] = "null28";
char *lbl_1_data_208[5] = { lbl_1_data_1E4, lbl_1_data_1EB, lbl_1_data_1F2, lbl_1_data_1F9, lbl_1_data_200 };
char lbl_1_data_21C[] = "null29";
char lbl_1_data_223[] = "null34";
char lbl_1_data_22A[10] = "null37";
char *lbl_1_data_234[3] = { lbl_1_data_21C, lbl_1_data_223, lbl_1_data_22A };
char lbl_1_data_240[] = "null30";
char lbl_1_data_247[] = "null33";
char lbl_1_data_24E[10] = "null38";
char *lbl_1_data_258[3] = { lbl_1_data_240, lbl_1_data_247, lbl_1_data_24E };
char lbl_1_data_264[] = "null31";
char lbl_1_data_26B[] = "null35";
char lbl_1_data_272[] = "null39";
char lbl_1_data_279[] = "null43";
char *lbl_1_data_280[4] = { lbl_1_data_264, lbl_1_data_26B, lbl_1_data_272, lbl_1_data_279 };
char lbl_1_data_290[] = "null32";
char lbl_1_data_297[] = "null36";
char lbl_1_data_29E[10] = "null40";
char *lbl_1_data_2A8[3] = { lbl_1_data_290, lbl_1_data_297, lbl_1_data_29E };
char *lbl_1_data_2B4[13] = { lbl_1_data_21C, lbl_1_data_247, lbl_1_data_22A, lbl_1_data_240, lbl_1_data_223, lbl_1_data_24E, lbl_1_data_264, lbl_1_data_26B, lbl_1_data_272, lbl_1_data_279, lbl_1_data_290, lbl_1_data_297, lbl_1_data_29E };
char lbl_1_data_2E8[] = "null44";
char lbl_1_data_2EF[] = "null45";
char lbl_1_data_2F6[] = "null46";
char lbl_1_data_2FD[] = "null47";
char lbl_1_data_304[] = "null48";
char lbl_1_data_30B[] = "null49";
char lbl_1_data_312[] = "null50";
char lbl_1_data_319[] = "null51";
char *lbl_1_data_320[4][2] = { { lbl_1_data_2E8, lbl_1_data_2EF }, { lbl_1_data_2F6, lbl_1_data_2FD }, { lbl_1_data_304, lbl_1_data_30B }, { lbl_1_data_312, lbl_1_data_319 } };
char lbl_1_data_340[] = "null52";
char lbl_1_data_347[9] = "null55";
char *lbl_1_data_350[2] = { lbl_1_data_340, lbl_1_data_347 };
char lbl_1_data_358[] = "null53";
char lbl_1_data_35F[] = "null54";
char lbl_1_data_366[] = "null56";
char lbl_1_data_36D[] = "null57";
char *lbl_1_data_374[4] = { lbl_1_data_358, lbl_1_data_35F, lbl_1_data_366, lbl_1_data_36D };
s32 lbl_1_data_384 = 0x4650;

u32 lbl_1_data_388[12] = { 0x760045, 0x760046, 0x760047, 0x760048, 0x760049, 0x76004A, 0x76004B, 0x76004C, 0x76004D, 0x76004E, 0x76004F, 0x760050 };
u32 lbl_1_data_3B8[4] = { 0x760041, 0x760042, 0x760043, 0x760044 };
u16 lbl_1_data_3C8[6] = { 0x100, 0x200, 0x400, 0x800, 0x40, 0x20 };
u16 lbl_1_data_3D4[6] = { 0xE60, 0xD60, 0xB60, 0x760, 0xF20, 0xF40 };
f32 lbl_1_data_3E0[4][2] = { { 80.0f, 190.0f }, { 170.0f, 200.0f }, { 354.0f, 190.0f }, { 444.0f, 200.0f } };
Vec lbl_1_data_400 = { 800.0f, 1300.0f, 600.0f };
Vec lbl_1_data_40C = { 900.0f, 1140.0f, 1850.0f };
Vec lbl_1_data_418 = { 0.0f, 0.0f, 0.0f };
Vec lbl_1_data_424 = { -130.0f, 0.0f, -340.0f };
Vec lbl_1_data_430 = { -260.0f, 0.0f, -680.0f };
Vec lbl_1_data_43C = { 0.0f, 0.0f, 0.0f };
Vec lbl_1_data_448 = { 0.0f, 1.0f, 0.0f };
Vec lbl_1_data_454 = { 0.0f, 0.0f, -5400.0f };
Vec lbl_1_data_460 = { 0.0f, 500.0f, 1800.0f };
u16 lbl_1_data_46C[2] = { 1, 2 };
Vec lbl_1_data_470[2] = { { 0.0f, 0.0f, 5800.0f }, { 0.0f, 0.0f, 5800.0f } };
Vec lbl_1_data_488 = { 0.0f, 0.0f, -5350.0f };
Vec lbl_1_data_494[4] = { { -150.0f, 1.0f, -4500.0f }, { 150.0f, 1.0f, -4500.0f }, { -150.0f, 1.0f, -4500.0f }, { 150.0f, 1.0f, -4500.0f } };
u32 lbl_1_data_4C4[5] = { 0xAA009B, 0xB00000, 0xB00006, 0xAA0031, 0 };
s16 lbl_1_data_4D8 = 1;

/* BSS */
s32 lbl_1_bss_1A84[2];
u16 lbl_1_bss_1A78[6];
M740GAME *lbl_1_bss_1A5C[7];
M740CONF lbl_1_bss_94[150];
M740HUD lbl_1_bss_54[4];
M740CAM *lbl_1_bss_44[4];
M740PLAYER *lbl_1_bss_30[5];
s32 lbl_1_bss_2C;
s32 lbl_1_bss_28;
s16 lbl_1_bss_24;
M740TEAM *lbl_1_bss_1C[2];
ANIMDATA *lbl_1_bss_18;
s32 lbl_1_bss_14;
s32 lbl_1_bss_10;
MGTIMER *lbl_1_bss_C;
MGTIMER *lbl_1_bss_8;
HUPROCESS *lbl_1_bss_4;
s32 lbl_1_bss_0;

const u8 lbl_1_rodata_50[4][3] = { { 0xFF, 0x0F, 0x14 }, { 0x10, 0x97, 0xFF }, { 0x00, 0xF6, 0x0C }, { 0xFC, 0xE4, 0x05 } };
const u32 lbl_1_rodata_5C[15] = { 0x760000, 0x76000A, 0x76000E, 0x76000B, 0x76000C, 0x76000D, 0x760001, 0x760002, 0x760003, 0x760004, 0x760005, 0x760006, 0x760007, 0x760008, 0x760009 };
const u32 lbl_1_rodata_98[2][5] = { { 0x760014, 0x760015, 0x760016, 0x760017, 0x760018 }, { 0x76000F, 0x760010, 0x760011, 0x760012, 0x760013 } };
const u32 lbl_1_rodata_C0[5][6] = { { 0x760023, 0x760024, 0x760025, 0x760026, 0x760027, 0x760028 }, { 0x760029, 0x76002A, 0x76002B, 0x76002C, 0x76002D, 0x76002E }, { 0x76002F, 0x760030, 0x760031, 0x760032, 0x760033, 0x760034 }, { 0x760035, 0x760036, 0x760037, 0x760038, 0x760039, 0x76003A }, { 0x76003B, 0x76003C, 0x76003D, 0x76003E, 0x76003F, 0x760040 } };
const f32 lbl_1_rodata_138[51][2] = { { 7000.0f, -7000.0f }, { 5000.0f, -1500.0f }, { 3000.0f, -7000.0f }, { 3000.0f, -7000.0f }, { 1000.0f, -7000.0f }, { 7000.0f, 5000.0f }, { 7000.0f, 4000.0f }, { 7000.0f, 2000.0f }, { 7000.0f, -3000.0f }, { 7000.0f, -4500.0f }, { 4000.0f, -7000.0f }, { -4000.0f, -7000.0f }, { -4000.0f, -7000.0f }, { 7000.0f, 4500.0f }, { 7000.0f, 3500.0f }, { 7000.0f, -4500.0f }, { 7000.0f, 4500.0f }, { 7000.0f, 1500.0f }, { 7000.0f, -2000.0f }, { 5500.0f, -4500.0f }, { 7000.0f, 3000.0f }, { 7000.0f, -1000.0f }, { 7000.0f, -3500.0f }, { 4000.0f, -7000.0f }, { -4000.0f, -7000.0f }, { 9000.0f, 7000.0f }, { 7000.0f, -3000.0f }, { 7000.0f, -7000.0f }, { 7000.0f, 4500.0f }, { 7000.0f, -2000.0f }, { -1500.0f, -7000.0f }, { 7000.0f, 4000.0f }, { 7000.0f, -4500.0f }, { -4000.0f, -7000.0f }, { 4500.0f, 1500.0f }, { 7000.0f, 2500.0f }, { 7000.0f, -7000.0f }, { -4000.0f, -7000.0f }, { 9000.0f, 7000.0f }, { 7000.0f, -3000.0f }, { 7000.0f, -7000.0f }, { 7000.0f, 4500.0f }, { 7000.0f, -2000.0f }, { -2500.0f, -7000.0f }, { 7000.0f, 4000.0f }, { 7000.0f, -4500.0f }, { -4000.0f, -7000.0f }, { 4500.0f, 1500.0f }, { 7000.0f, 2500.0f }, { 7000.0f, -7000.0f }, { -4000.0f, -7000.0f } };
const s16 lbl_1_rodata_2D0[51][2] = { { 1, 15 }, { 2, 16 }, { 3, 17 }, { 4, 18 }, { 5, 19 }, { 20, 28 }, { 21, 29 }, { 22, 30 }, { 23, 31 }, { 24, 32 }, { 25, 33 }, { 26, 34 }, { 27, 35 }, { 36, 39 }, { 37, 40 }, { 38, 41 }, { 42, 46 }, { 43, 47 }, { 44, 48 }, { 45, 49 }, { 50, 55 }, { 51, 56 }, { 52, 57 }, { 53, 58 }, { 54, 59 }, { 60, 63 }, { 61, 64 }, { 62, 65 }, { 66, 69 }, { 67, 70 }, { 68, 71 }, { 72, 76 }, { 73, 77 }, { 74, 78 }, { 75, 79 }, { 80, 83 }, { 81, 84 }, { 82, 85 }, { 86, 99 }, { 87, 100 }, { 88, 101 }, { 89, 102 }, { 90, 103 }, { 91, 104 }, { 92, 105 }, { 93, 106 }, { 94, 107 }, { 95, 108 }, { 96, 109 }, { 97, 110 }, { 98, 111 } };
const f32 lbl_1_rodata_39C[2] = { 10.0f, -10.0f };
const f32 lbl_1_rodata_3A4[4] = { 16.0f, 18.0f, -16.0f, -18.0f };
const u32 lbl_1_rodata_3B4[10] = { 0x760019, 0x76001A, 0x76001B, 0x76001C, 0x76001D, 0x76001E, 0x76001F, 0x760020, 0x760021, 0x760022 };

void fn_1_2CC(void)
{
    MgSeqCreate(&lbl_1_data_0);
    while (1) {
        MgActorExec();
        HuPrcVSleep();
    }
}

void fn_1_2F0(s16 mode, s16 frame)
{
    OMOBJ *obj;

    obj = omAddObjEx(lbl_1_bss_4, 100, 0, 0, 0, fn_1_7B0);
    obj->data = HuMemDirectMallocNum(HEAP_SYSTEM, 0xC, HU_MEMNUM_OVL);
    memset(obj->data, 0, 0xC);
    MgSeqModeNext();
}

void fn_1_368(s16 mode, s16 frame)
{
}

void fn_1_36C(s16 mode, s16 frame)
{
    if (lbl_1_data_28[0] == -1) {
        if (lbl_1_bss_0 == 5) {
            lbl_1_data_28[0] = HuAudSStreamPlay(0x3D);
        }
        lbl_1_bss_0++;
    }
}

void fn_1_3E0(s16 mode, s16 frame)
{
}

void fn_1_3E4(s16 mode, s16 frame)
{
    if (lbl_1_data_28[0] != -1) {
        HuAudSStreamFadeOut(lbl_1_data_28[0], 1000);
        lbl_1_data_28[0] = -1;
    }
}

void fn_1_438(s16 mode, s16 frame)
{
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

/* Plays a sound panned by the on-screen position of a 3D point. */
void fn_1_448(s16 cam, Vec *pos, s16 se)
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

void fn_1_668(s32 seNo)
{
    HuAudFXStop(seNo);
}

void fn_1_690(s16 pan, s16 se)
{
    HuAudFXPlayVolPan(se, 0x7F, pan);
}

/* Shuffles the six-entry order table (bss_1A78). */
void fn_1_6C4(void)
{
    s32 k;
    s32 i;
    s32 j;
    s32 r;
    u16 tmp;

    for (i = 0; i < 6; i++) {
        lbl_1_bss_1A78[i] = i;
    }
    for (j = 0; j < 10; j++) {
        for (i = 0; i < 6; i++) {
            r = frandmod(6);
            tmp = lbl_1_bss_1A78[i];
            lbl_1_bss_1A78[i] = lbl_1_bss_1A78[r];
            lbl_1_bss_1A78[r] = tmp;
        }
    }
}

/* Creates the camera, game, player and team objects. */
void fn_1_7B0(OMOBJ *obj)
{
    s32 k;
    s32 i;
    s32 j;
    s32 r;
    u16 tmp;

    frandom(OSGetTick());
    for (i = 0; i < 6; i++) {
        lbl_1_bss_1A78[i] = i;
    }
    for (j = 0; j < 10; j++) {
        for (i = 0; i < 6; i++) {
            r = frandmod(6);
            tmp = lbl_1_bss_1A78[i];
            lbl_1_bss_1A78[i] = lbl_1_bss_1A78[r];
            lbl_1_bss_1A78[r] = tmp;
        }
    }
    lbl_1_bss_44[0] = fn_1_A0(0x3C, sizeof(M740CAM), fn_1_1774);
    lbl_1_bss_1A5C[0] = fn_1_A0(0xA, 0xF0, fn_1_2E00);
    lbl_1_bss_2C = 0;
    lbl_1_bss_28 = 2;
    for (k = 0; k < 4; k++) {
        lbl_1_bss_30[k] = fn_1_A0(0x1E, sizeof(M740PLAYER), fn_1_68BC);
        lbl_1_bss_30[k]->no = k;
    }
    for (k = 0; k < 2; k++) {
        lbl_1_bss_1C[k] = fn_1_A0(0x14, sizeof(M740TEAM), fn_1_7728);
        lbl_1_bss_1C[k]->no = k;
    }
    lbl_1_data_384 = GWMgRecordGet(6);
    Hu3DReflectNoSet(0);
    lbl_1_bss_24 = -1;
    lbl_1_bss_18 = HuSprAnimRead(HuDataReadNum(0x760058, 0x10000000));
    fn_1_140(obj, fn_1_A04);
}

/* Starts the timer and the engine loops, then runs the main phase. */
void fn_1_A04(OMOBJ *obj)
{
    M740MAIN *main = obj->data;
    s32 se0;
    s32 se1;

    if (MgSeqModeGet() == 2) {
        lbl_1_bss_8 = MgTimerCreate(1);
        MgTimerParamSet(lbl_1_bss_8, 0, 0x4650, lbl_1_data_384);
        MgTimerPosSet(lbl_1_bss_8, 292.0f, 74.0f);
        MgTimerRecordDispOn(lbl_1_bss_8);
        se0 = HuAudFXPlayVolPan(0x62B, 0x7F, 0x40);
        lbl_1_bss_1A84[0] = se0;
        se1 = HuAudFXPlayVolPan(0x62C, 0x7F, 0x40);
        lbl_1_bss_1A84[1] = se1;
        main->timer = 0;
        fn_1_140(obj, fn_1_B20);
        return;
    }
}

/* Main phase: watches for the first team past the finish line and reports the winners. */
void fn_1_B20(OMOBJ *obj)
{
    M740MAIN *main = obj->data;
    Vec posA;
    Vec posB;

    main->timer++;
    Hu3DModelPosGet(lbl_1_bss_1C[0]->mdl[0], &posA);
    Hu3DModelPosGet(lbl_1_bss_1C[1]->mdl[0], &posB);
    if (MgSeqModeGet() == 5) {
        if (lbl_1_bss_14 == 0) {
            MgSeqModeChangeOff();
            lbl_1_bss_14 = 1;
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
            if (posA.z <= -4400.0f || posB.z <= -4400.0f) {
                if (posA.z < posB.z) {
                    lbl_1_bss_24 = 0;
                } else if (posA.z > posB.z) {
                    lbl_1_bss_24 = 1;
                } else if (frandf() >= 0.5f) {
                    lbl_1_bss_24 = 0;
                } else {
                    lbl_1_bss_24 = 1;
                }
                if (MgTimerValueGet(lbl_1_bss_8) < lbl_1_data_384) {
                    if (GwPlayerConf[lbl_1_bss_1C[lbl_1_bss_24]->p[0]].iscom == 0
                        || GwPlayerConf[lbl_1_bss_1C[lbl_1_bss_24]->p[1]].iscom == 0) {
                        if (!_CheckFlag(0x10010)) {
                            lbl_1_bss_10 = 1;
                            lbl_1_data_384 = MgTimerValueGet(lbl_1_bss_8);
                            MgSeqRecordSet(lbl_1_data_384);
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
            if (lbl_1_bss_24 == lbl_1_bss_30[i]->team) {
                lbl_1_bss_30[i]->win = 1;
                win[n] = lbl_1_bss_30[i]->mg->charNo;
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
        fn_1_140(obj, fn_1_1014);
        return;
    }
}

/* Finish phase: runs the result delay then advances the sequencer, stopping the engine loops. */
void fn_1_1014(OMOBJ *obj)
{
    M740MAIN *main = obj->data;
    s32 se0;
    s32 se1;

    main->timer++;
    if (main->timer > 60 && lbl_1_bss_10 != 0) {
        MgTimerRecordSet(lbl_1_bss_8, -1);
    }
    main->timer == 60;
    if (MgSeqModeGet() == 7) {
        if (lbl_1_bss_24 == -1) {
            if (MgSeqFrameNoGet() == 60) {
                MgSeqModeNext();
            }
        } else if (lbl_1_bss_10 != 0) {
            if (MgSeqFrameNoGet() == 270) {
                MgSeqModeNext();
            }
        } else if (MgSeqFrameNoGet() == 150) {
            MgSeqModeNext();
        }
    }
    MgSeqModeGet() == 8;
    if (MgSeqModeGet() == 10) {
        se0 = lbl_1_bss_1A84[0];
        HuAudFXStop(se0);
        se1 = lbl_1_bss_1A84[1];
        HuAudFXStop(se1);
    }
}

/* Places camera idx behind its team, easing the Z toward the team and aiming the shadow light. */
void fn_1_1168(M740CAM *cam, u16 idx)
{
    Vec shadow;
    Vec up;
    Vec tgt;
    u16 camNo;

    if (idx == 0) {
        camNo = 1;
    } else {
        camNo = 2;
    }
    if (cam->z[idx] > 100.0f + cam->pos[idx].z) {
        f32 s1;

        s1 = cam->scale[idx] * lbl_1_bss_1C[idx]->speed;
        cam->z[idx] -= 7.0f * sqrtf(s1);
    } else if (cam->z[idx] > -10.0f + cam->pos[idx].z) {
        f32 s2;
        f32 k;

        k = (cam->z[idx] - cam->pos[idx].z - -10.0f) / 110.0f;
        s2 = cam->scale[idx] * lbl_1_bss_1C[idx]->speed;
        cam->z[idx] -= k * (7.0f * sqrtf(s2));
    }
    cam->tgt[idx].x = cam->pos[idx].x + lbl_1_data_43C.x;
    cam->tgt[idx].y = 200.0f + lbl_1_data_43C.y;
    cam->tgt[idx].z = cam->z[idx] + lbl_1_data_43C.z;
    cam->eye[idx].x = cam->tgt[idx].x + lbl_1_data_418.x - lbl_1_data_43C.x;
    cam->eye[idx].y = cam->tgt[idx].y + lbl_1_data_418.y - lbl_1_data_43C.y;
    cam->eye[idx].z = cam->tgt[idx].z + lbl_1_data_418.z - lbl_1_data_43C.z;
    Hu3DCameraPosSetV(camNo, &cam->eye[idx], &lbl_1_data_448, &cam->tgt[idx]);
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    tgt = cam->pos[idx];
    shadow.x = -400.0f + tgt.x;
    shadow.y = 6000.0f + tgt.y;
    shadow.z = -200.0f + tgt.z;
    Hu3DShadowMultiPosSet(&shadow, &up, &tgt, camNo);
}

/* True once the camera has caught up with the team. */
u16 fn_1_1728(M740CAM *cam, u16 idx)
{
    if (cam->z[idx] <= 10.0f + cam->pos[idx].z) {
        return 1;
    }
    return 0;
}

/* Camera setup: three cameras (full, and one per team). */
void fn_1_1774(OMOBJ *obj)
{
    M740CAM *cam = obj->data;

    Hu3DCameraCreate(3);
    Hu3DCameraPerspectiveSet(3, 45.0f, 200.0f, 15000.0f, 1.2f);
    Hu3DCameraScissorSet(2, 0, 0, 0, 0);
    lbl_1_data_418 = lbl_1_data_400;
    lbl_1_data_43C = lbl_1_data_424;
    cam->z[0] = cam->z[1] = cam->pos[0].z = cam->pos[1].z = lbl_1_data_470[0].z;
    cam->scale[0] = cam->scale[1] = 1.0f;
    cam->timer = 0;
    fn_1_140(obj, fn_1_1898);
}

void fn_1_1898(OMOBJ *obj)
{
    M740CAM *cam = obj->data;

    fn_1_1168(cam, 0);
    fn_1_1168(cam, 1);
    cam->timer++;
    if (cam->timer > 30) {
        cam->timer = 0;
        fn_1_140(obj, fn_1_1918);
        return;
    }
}

void fn_1_1918(OMOBJ *obj)
{
    M740CAM *cam = obj->data;

    if (cam->timer <= 10) {
        MgSeqModeChangeOff();
    }
    fn_1_1168(cam, 0);
    fn_1_1168(cam, 1);
    cam->timer++;
    if (lbl_1_bss_1C[0]->state == 2) {
        cam->timer = 0;
        fn_1_140(obj, fn_1_19B4);
        return;
    }
}

/* Splits the screen between the two teams. */
void fn_1_19B4(OMOBJ *obj)
{
    M740CAM *cam = obj->data;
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
    fn_1_1168(cam, 0);
    fn_1_1168(cam, 1);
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

/* Pulls the camera offset from the close to the far preset. */
void fn_1_1CC0(OMOBJ *obj)
{
    M740CAM *cam = obj->data;
    f32 k;

    k = cam->timer / 80.0f;
    cam->timer++;
    lbl_1_data_418.x = lbl_1_data_400.x + k * (lbl_1_data_40C.x - lbl_1_data_400.x);
    lbl_1_data_418.y = lbl_1_data_400.y + k * (lbl_1_data_40C.y - lbl_1_data_400.y);
    lbl_1_data_418.z = lbl_1_data_400.z + k * (lbl_1_data_40C.z - lbl_1_data_400.z);
    lbl_1_data_43C.x = lbl_1_data_424.x + k * (lbl_1_data_430.x - lbl_1_data_424.x);
    lbl_1_data_43C.y = lbl_1_data_424.y + k * (lbl_1_data_430.y - lbl_1_data_424.y);
    lbl_1_data_43C.z = lbl_1_data_424.z + k * (lbl_1_data_430.z - lbl_1_data_424.z);
    fn_1_1168(cam, 0);
    fn_1_1168(cam, 1);
    if (cam->timer > 80) {
        cam->timer = 0;
        fn_1_140(obj, fn_1_1EF0);
        return;
    }
}

/* Race camera: starts the race after 30 frames, follows both teams until a winner is decided. */
void fn_1_1EF0(OMOBJ *obj)
{
    M740CAM *cam = obj->data;
    u8 unused[4] = { 0, 0, 0, 0x80 };

    cam->timer++;
    if (cam->timer == 30) {
        MgSeqModeNext();
    }
    if (MgSeqModeGet() == 6 && lbl_1_bss_24 != -1) {
        cam->timer = 0;
        fn_1_140(obj, fn_1_1FBC);
    } else {
        fn_1_1168(cam, 0);
        fn_1_1168(cam, 1);
    }
}

void fn_1_1FBC(OMOBJ *obj)
{
    M740CAM *cam = obj->data;

    fn_1_1168(cam, 0);
    fn_1_1168(cam, 1);
    if (MgSeqModeGet() == 7) {
        cam->timer = 0;
        fn_1_140(obj, fn_1_203C);
    } else {
        cam->timer++;
    }
}

/* Winner camera: wipes to a single camera that follows the winning team. */
void fn_1_203C(OMOBJ *obj)
{
    M740CAM *cam = obj->data;
    u16 camNo;
    Vec shadow;
    Vec up;
    Vec tgt;

    if (cam->timer == 0) {
        WipeCreate(2, 0, 60);
    } else if (cam->timer == 60) {
        if (lbl_1_bss_24 == 0) {
            Hu3DCameraScissorSet(2, 0, 0, 0, 0);
            Hu3DCameraKill(2);
            Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
            Hu3DCameraScissorSet(1, 0, 0, 640, 480);
        } else {
            Hu3DCameraScissorSet(1, 0, 0, 0, 0);
            Hu3DCameraKill(1);
            Hu3DCameraViewportSet(2, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
            Hu3DCameraScissorSet(2, 0, 0, 640, 480);
        }
        WipeCreate(1, 5, 60);
    }
    if (cam->timer >= 60) {
        if (lbl_1_bss_24 == 0) {
            camNo = 1;
        } else {
            camNo = 2;
        }
        cam->tgt[lbl_1_bss_24].x = lbl_1_data_454.x;
        cam->tgt[lbl_1_bss_24].y = lbl_1_data_454.y;
        cam->tgt[lbl_1_bss_24].z = lbl_1_data_454.z;
        cam->eye[lbl_1_bss_24].x = cam->tgt[lbl_1_bss_24].x + lbl_1_data_460.x;
        cam->eye[lbl_1_bss_24].y = cam->tgt[lbl_1_bss_24].y + lbl_1_data_460.y;
        cam->eye[lbl_1_bss_24].z = cam->tgt[lbl_1_bss_24].z + lbl_1_data_460.z;
        Hu3DCameraPosSetV(camNo, &cam->eye[lbl_1_bss_24], &lbl_1_data_448, &cam->tgt[lbl_1_bss_24]);
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        tgt = cam->pos[lbl_1_bss_24];
        shadow.x = -400.0f + tgt.x;
        shadow.y = 6000.0f + tgt.y;
        shadow.z = -200.0f + tgt.z;
        Hu3DShadowMultiPosSet(&shadow, &up, &tgt, camNo);
    }
    cam->timer++;
}

void fn_1_2434(void)
{
}

/* Shows only the stage pieces whose Z range contains the camera of the given side. */
void fn_1_2438(M740GAME *game, s16 side)
{
    s32 i;
    s32 visible = 0;
    f32 z;

    if (MgSeqModeGet() < 5 && side == 1 && lbl_1_bss_1C[0]->state < 2) {
        for (i = 0; i < 0x33; i++) {
            Hu3DModelAttrSet(game->mdlObj->mdlId[lbl_1_rodata_2D0[i][side]], 1);
        }
    } else {
        z = lbl_1_bss_44[0]->z[side];
        for (i = 0; i < 0x33; i++) {
            if (z <= lbl_1_rodata_138[i][0] && z >= lbl_1_rodata_138[i][1]) {
                Hu3DModelAttrReset(game->mdlObj->mdlId[lbl_1_rodata_2D0[i][side]], 1);
                visible++;
            } else {
                Hu3DModelAttrSet(game->mdlObj->mdlId[lbl_1_rodata_2D0[i][side]], 1);
            }
        }
        if (MgSeqModeGet() > 7 || (MgSeqModeGet() == 7 && MgSeqFrameNoGet() >= 60)) {
            Hu3DModelAttrSet(game->mdlObj->mdlId[lbl_1_rodata_2D0[2][side]], 1);
            Hu3DModelAttrSet(game->mdlObj->mdlId[lbl_1_rodata_2D0[3][side]], 1);
        }
    }
}

/* Creates the four HUD sprite groups (one per player). */
void fn_1_267C(void)
{
    ANIMDATA *anim12[12];
    ANIMDATA *anim4[4];
    ANIMDATA *sprA;
    s32 i;
    s32 j;
    HUSPR_GROUPID grp;

    for (i = 0; i < 12; i++) {
        anim12[i] = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_data_388[i], 0x10000000, 2));
    }
    for (i = 0; i < 4; i++) {
        anim4[i] = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_data_3B8[i], 0x10000000, 2));
    }
    sprA = HuSprAnimRead(HuDataSelHeapReadNum(0x760051, 0x10000000, 2));
    for (i = 0; i < 4; i++) {
        grp = lbl_1_bss_54[i].grp = HuSprGrpCreate(15);
        HuSprGrpPosSet(grp, lbl_1_data_3E0[i][0], lbl_1_data_3E0[i][1]);
        for (j = 0; j < 12; j++) {
            HuSprGrpMemberSet(grp, j, HuSprCreate(anim12[j], 60, 0));
            HuSprPosSet(grp, j, 0.0f, -5.0f);
            HuSprAttrSet(grp, j, 4);
        }
        for (j = 0; j < 2; j++) {
            HuSprGrpMemberSet(grp, j + 12, HuSprCreate(anim4[j + (i % 2) * 2], 70, 0));
            HuSprAttrSet(grp, j + 12, 4);
            HuSprTPLvlSet(grp, j + 12, 0.75f);
        }
        HuSprGrpMemberSet(grp, 14, HuSprCreate(sprA, 50, 0));
        HuSprAttrSet(grp, 14, 4);
        lbl_1_bss_54[i].prev = -1;
        lbl_1_bss_54[i].state = 4;
        lbl_1_bss_54[i].scale = 0.0f;
    }
}

/* Updates the HUD sprite animations. */
void fn_1_2938(void)
{
    s32 i;
    M740HUD *h;
    s16 idx2;
    f32 tp;

    for (i = 0; i < 4; i++) {
        h = &lbl_1_bss_54[i];
        idx2 = h->idx * 2;
        switch (h->state) {
            case 0:
                break;
            case 1:
                h->scale += 0.2;
                if (h->scale >= 1.0f) {
                    h->scale = 1.0f;
                    h->state = 0;
                }
                HuSprScaleSet(h->grp, idx2, h->scale, h->scale);
                HuSprScaleSet(h->grp, 12, h->scale, h->scale);
                break;
            case 2:
                h->timer--;
                if (h->timer <= 0) {
                    HuSprAttrSet(h->grp, h->prev + 1, 4);
                    HuSprAttrSet(h->grp, 13, 4);
                    h->state = 4;
                    h->scale = 0.0f;
                }
                break;
            case 3:
                tp = 3.0f * h->timer / 60.0f;
                if (tp > 1.0f) {
                    tp = 1.0f;
                }
                HuSprTPLvlSet(h->grp, 14, tp);
                h->timer--;
                if (h->timer <= 0) {
                    HuSprAttrSet(h->grp, 14, 4);
                    h->state = 0;
                }
                break;
            case 4:
                HuSprAttrSet(h->grp, 13, 4);
                break;
        }
    }
}

/* Sets the HUD state of one player side. */
void fn_1_2B70(s16 player, s16 side, s16 state)
{
    M740HUD *h;
    s16 idx2;
    s32 i;

    h = &lbl_1_bss_54[side + player * 2];
    h->state = state;
    idx2 = h->idx * 2;
    for (i = 0; i < 12; i++) {
        HuSprAttrSet(h->grp, i, 4);
    }
    for (i = 0; i < 2; i++) {
        HuSprAttrSet(h->grp, i + 12, 4);
    }
    HuSprAttrSet(h->grp, 14, 4);
    switch (state) {
        case 1:
            h->scale = 0.0f;
            HuSprAttrReset(h->grp, idx2, 4);
            HuSprAttrReset(h->grp, 12, 4);
            HuSprScaleSet(h->grp, idx2, 0.0f, 0.0f);
            HuSprScaleSet(h->grp, 12, 0.0f, 0.0f);
            h->prev = idx2;
            break;
        case 2:
            h->timer = 8;
            h->scale = 1.0f;
            HuSprAttrReset(h->grp, idx2 + 1, 4);
            HuSprAttrReset(h->grp, 13, 4);
            HuSprScaleSet(h->grp, 12, h->scale, h->scale);
            break;
        case 3:
            h->timer = 60;
            h->scale = 1.0f;
            HuSprAttrReset(h->grp, idx2, 4);
            HuSprAttrReset(h->grp, 12, 4);
            HuSprAttrReset(h->grp, 14, 4);
            HuSprScaleSet(h->grp, idx2, h->scale, h->scale);
            HuSprScaleSet(h->grp, 12, h->scale, h->scale);
            break;
    }
}

void fn_1_2DB0(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        HuSprGrpKill(lbl_1_bss_54[i].grp);
    }
}

/* Builds the stage: models, linked copies placed on the joints of the map, the traffic and the animals. */
void fn_1_2E00(OMOBJ *obj)
{
    M740GAME *g = obj->data;
    s16 col[100];
    Mtx mtx;
    Vec trans;
    Vec rot;
    s32 n;
    s32 i;
    s32 j;
    HU3D_MODELID mA;
    HU3D_MODELID mB;
    f32 maxT;

    g->mdlObj = omAddObjEx(lbl_1_bss_4, 0x7FDA, 0x73, 0, -1, NULL);
    for (i = 0; i < 15; i++) {
        g->mdlObj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_rodata_5C[i], 0x10000000, 2));
        Hu3DModelAttrSet(g->mdlObj->mdlId[i], 1);
    }
    Hu3DModelShadowMapSet(g->mdlObj->mdlId[0]);
    Hu3DModelAttrReset(g->mdlObj->mdlId[0], 1);
    n = 15;
    g->mdlObj->mdlId[n] = Hu3DModelLink(g->mdlObj->mdlId[1]);
    Hu3DModelShadowMapSet(g->mdlObj->mdlId[1]);
    Hu3DModelCameraSet(g->mdlObj->mdlId[1], 1);
    Hu3DModelShadowMapSet(g->mdlObj->mdlId[n]);
    Hu3DModelCameraSet(g->mdlObj->mdlId[n++], 2);
    g->mdlObj->mdlId[n] = Hu3DModelLink(g->mdlObj->mdlId[2]);
    Hu3DModelCameraSet(g->mdlObj->mdlId[2], 1);
    Hu3DModelCameraSet(g->mdlObj->mdlId[n++], 2);
    g->mdlObj->mdlId[n] = Hu3DModelLink(g->mdlObj->mdlId[3]);
    Hu3DModelCameraSet(g->mdlObj->mdlId[3], 1);
    Hu3DModelCameraSet(g->mdlObj->mdlId[n++], 2);
    g->mdlObj->mdlId[n] = Hu3DModelLink(g->mdlObj->mdlId[4]);
    Hu3DModelShadowMapSet(g->mdlObj->mdlId[4]);
    Hu3DModelCameraSet(g->mdlObj->mdlId[4], 1);
    Hu3DModelShadowMapSet(g->mdlObj->mdlId[n]);
    Hu3DModelCameraSet(g->mdlObj->mdlId[n++], 2);
    g->mdlObj->mdlId[n] = Hu3DModelLink(g->mdlObj->mdlId[5]);
    Hu3DModelCameraSet(g->mdlObj->mdlId[5], 1);
    Hu3DModelCameraSet(g->mdlObj->mdlId[n++], 2);
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 8; j++) {
            g->mdlObj->mdlId[n] = Hu3DModelLink(g->mdlObj->mdlId[6]);
            Hu3DModelObjMtxGet(g->mdlObj->mdlId[0], lbl_1_data_174[j], mtx);
            Hu3DMtxTransGet(mtx, &trans);
            Hu3DMtxRotGet(mtx, &rot);
            Hu3DModelPosSetV(g->mdlObj->mdlId[n], &trans);
            Hu3DModelRotSetV(g->mdlObj->mdlId[n], &rot);
            Hu3DModelCameraSet(g->mdlObj->mdlId[n++], lbl_1_data_46C[i]);
        }
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 3; j++) {
            g->mdlObj->mdlId[n] = Hu3DModelLink(g->mdlObj->mdlId[7]);
            Hu3DModelObjMtxGet(g->mdlObj->mdlId[0], lbl_1_data_1AC[j], mtx);
            Hu3DMtxTransGet(mtx, &trans);
            Hu3DMtxRotGet(mtx, &rot);
            Hu3DModelPosSetV(g->mdlObj->mdlId[n], &trans);
            Hu3DModelRotSetV(g->mdlObj->mdlId[n], &rot);
            Hu3DModelShadowMapSet(g->mdlObj->mdlId[n]);
            Hu3DModelCameraSet(g->mdlObj->mdlId[n++], lbl_1_data_46C[i]);
        }
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            g->mdlObj->mdlId[n] = Hu3DModelLink(g->mdlObj->mdlId[8]);
            Hu3DModelObjMtxGet(g->mdlObj->mdlId[0], lbl_1_data_1D4[j], mtx);
            Hu3DMtxTransGet(mtx, &trans);
            Hu3DMtxRotGet(mtx, &rot);
            Hu3DModelPosSetV(g->mdlObj->mdlId[n], &trans);
            Hu3DModelRotSetV(g->mdlObj->mdlId[n], &rot);
            Hu3DModelCameraSet(g->mdlObj->mdlId[n++], lbl_1_data_46C[i]);
        }
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 5; j++) {
            g->mdlObj->mdlId[n] = Hu3DModelLink(g->mdlObj->mdlId[9]);
            Hu3DModelObjMtxGet(g->mdlObj->mdlId[0], lbl_1_data_208[j], mtx);
            Hu3DMtxTransGet(mtx, &trans);
            Hu3DMtxRotGet(mtx, &rot);
            Hu3DModelPosSetV(g->mdlObj->mdlId[n], &trans);
            Hu3DModelRotSetV(g->mdlObj->mdlId[n], &rot);
            Hu3DModelAttrSet(g->mdlObj->mdlId[n], 0x40000001);
            Hu3DModelCameraSet(g->mdlObj->mdlId[n++], lbl_1_data_46C[i]);
        }
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 3; j++) {
            g->mdlObj->mdlId[n] = Hu3DModelLink(g->mdlObj->mdlId[10]);
            Hu3DModelObjMtxGet(g->mdlObj->mdlId[0], lbl_1_data_234[j], mtx);
            Hu3DMtxTransGet(mtx, &trans);
            Hu3DMtxRotGet(mtx, &rot);
            Hu3DModelPosSetV(g->mdlObj->mdlId[n], &trans);
            Hu3DModelRotSetV(g->mdlObj->mdlId[n], &rot);
            Hu3DModelCameraSet(g->mdlObj->mdlId[n++], lbl_1_data_46C[i]);
        }
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 3; j++) {
            g->mdlObj->mdlId[n] = Hu3DModelLink(g->mdlObj->mdlId[11]);
            Hu3DModelObjMtxGet(g->mdlObj->mdlId[0], lbl_1_data_258[j], mtx);
            Hu3DMtxTransGet(mtx, &trans);
            Hu3DMtxRotGet(mtx, &rot);
            Hu3DModelPosSetV(g->mdlObj->mdlId[n], &trans);
            Hu3DModelRotSetV(g->mdlObj->mdlId[n], &rot);
            Hu3DModelCameraSet(g->mdlObj->mdlId[n++], lbl_1_data_46C[i]);
        }
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            g->mdlObj->mdlId[n] = Hu3DModelLink(g->mdlObj->mdlId[12]);
            Hu3DModelObjMtxGet(g->mdlObj->mdlId[0], lbl_1_data_280[j], mtx);
            Hu3DMtxTransGet(mtx, &trans);
            Hu3DMtxRotGet(mtx, &rot);
            Hu3DModelPosSetV(g->mdlObj->mdlId[n], &trans);
            Hu3DModelRotSetV(g->mdlObj->mdlId[n], &rot);
            Hu3DModelCameraSet(g->mdlObj->mdlId[n++], lbl_1_data_46C[i]);
        }
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 3; j++) {
            g->mdlObj->mdlId[n] = Hu3DModelLink(g->mdlObj->mdlId[13]);
            Hu3DModelObjMtxGet(g->mdlObj->mdlId[0], lbl_1_data_2A8[j], mtx);
            Hu3DMtxTransGet(mtx, &trans);
            Hu3DMtxRotGet(mtx, &rot);
            Hu3DModelPosSetV(g->mdlObj->mdlId[n], &trans);
            Hu3DModelRotSetV(g->mdlObj->mdlId[n], &rot);
            Hu3DModelCameraSet(g->mdlObj->mdlId[n++], lbl_1_data_46C[i]);
        }
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 13; j++) {
            g->mdlObj->mdlId[n] = Hu3DModelLink(g->mdlObj->mdlId[14]);
            Hu3DModelObjMtxGet(g->mdlObj->mdlId[0], lbl_1_data_2B4[j], mtx);
            Hu3DMtxTransGet(mtx, &trans);
            Hu3DMtxRotGet(mtx, &rot);
            Hu3DModelPosSetV(g->mdlObj->mdlId[n], &trans);
            Hu3DModelRotSetV(g->mdlObj->mdlId[n], &rot);
            Hu3DModelCameraSet(g->mdlObj->mdlId[n++], lbl_1_data_46C[i]);
        }
    }
    Hu3DModelAttrSet(g->mdlObj->mdlId[2], 0x40000001);
    Hu3DModelAttrSet(g->mdlObj->mdlId[5], 0x40000001);
    Hu3DModelAttrSet(g->mdlObj->mdlId[16], 0x40000001);
    Hu3DModelAttrSet(g->mdlObj->mdlId[19], 0x40000001);
    for (i = 6; i < 15; i++) {
        Hu3DModelAttrSet(g->mdlObj->mdlId[i], 1);
    }
    n = 0;
    MgActorColMapInit(col, n, 4);
    fn_1_267C();
    g->a[0][0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x760052, 0x10000000, 2));
    g->a2[0][0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x760057, 0x10000000, 2));
    g->motA = Hu3DJointMotion(g->a[0][0], HuDataSelHeapReadNum(0x760053, 0x10000000, 2));
    Hu3DMotionSet(g->a[0][0], g->motA);
    maxT = Hu3DMotionMaxTimeGet(g->a[0][0]);
    Hu3DMotionTimeSet(g->a[0][0], maxT * frandf());
    Hu3DModelAttrSet(g->a[0][0], 0x40000001);
    Hu3DModelPosGet(g->mdlObj->mdlId[36], &trans);
    trans.y = 110.0f;
    Hu3DModelPosSetV(g->a[0][0], &trans);
    Hu3DModelCameraSet(g->a[0][0], 1);
    trans.y = 120.0f;
    Hu3DModelPosSetV(g->a2[0][0], &trans);
    Hu3DModelCameraSet(g->a2[0][0], 1);
    g->a[0][1] = Hu3DModelLink(g->a[0][0]);
    g->a2[0][1] = Hu3DModelLink(g->a2[0][0]);
    trans.y = 110.0f;
    Hu3DModelPosSetV(g->a[0][1], &trans);
    Hu3DModelCameraSet(g->a[0][1], 2);
    trans.y = 120.0f;
    Hu3DModelPosSetV(g->a2[0][1], &trans);
    Hu3DModelCameraSet(g->a2[0][1], 2);
    Hu3DMotionTimeSet(g->a[0][1], maxT * frandf());
    for (i = 1; i < 3; i++) {
        Hu3DModelPosGet(g->mdlObj->mdlId[i + 36], &trans);
        for (n = 0; n < 2; n++) {
            g->a[i][n] = Hu3DModelLink(g->a[0][0]);
            g->a2[i][n] = Hu3DModelLink(g->a2[0][0]);
            trans.y = 110.0f;
            Hu3DModelPosSetV(g->a[i][n], &trans);
            Hu3DModelCameraSet(g->a[i][n], lbl_1_data_46C[n]);
            trans.y = 120.0f;
            Hu3DModelPosSetV(g->a2[i][n], &trans);
            Hu3DModelCameraSet(g->a2[i][n], lbl_1_data_46C[n]);
            Hu3DMotionTimeSet(g->a[i][n], maxT * frandf());
        }
    }
    for (i = 0; i < 4; i++) {
        Hu3DModelObjPosGet(lbl_1_bss_1A5C[0]->mdlObj->mdlId[0], lbl_1_data_320[i][0], &trans);
        g->lim[i][0] = trans;
        Hu3DModelObjPosGet(lbl_1_bss_1A5C[0]->mdlObj->mdlId[0], lbl_1_data_320[i][1], &trans);
        g->lim[i][1] = trans;
    }
    mA = Hu3DModelCreate(HuDataSelHeapReadNum(0x760054, 0x10000000, 2));
    mB = Hu3DModelCreate(HuDataSelHeapReadNum(0x760057, 0x10000000, 2));
    Hu3DModelScaleSet(mB, 1.2f, 1.0f, 1.2f);
    g->motB = Hu3DJointMotion(mA, HuDataSelHeapReadNum(0x760055, 0x10000000, 2));
    Hu3DMotionSet(mA, g->motB);
    maxT = Hu3DMotionMaxTimeGet(mA);
    Hu3DModelAttrSet(mA, 0x40000001);
    for (i = 0; i < 4; i++) {
        trans = g->lim[i][0];
        for (n = 0; n < 2; n++) {
            g->state[i][n] = 0;
            g->b[i][n] = Hu3DModelCreate(HuDataSelHeapReadNum(0x760054, 0x10000000, 2));
            g->motB = Hu3DJointMotion(g->b[i][n], HuDataSelHeapReadNum(0x760055, 0x10000000, 2));
            Hu3DMotionSet(g->b[i][n], g->motB);
            Hu3DModelAttrSet(g->b[i][n], 0x40000001);
            g->c[i][n] = Hu3DModelLink(mB);
            trans.y = 0.0f;
            Hu3DModelPosSetV(g->b[i][n], &trans);
            Hu3DModelCameraSet(g->b[i][n], lbl_1_data_46C[n]);
            trans.y = 10.0f;
            Hu3DModelPosSetV(g->c[i][n], &trans);
            Hu3DModelCameraSet(g->c[i][n], lbl_1_data_46C[n]);
            Hu3DMotionTimeSet(g->b[i][n], maxT * frandf());
        }
    }
    Hu3DModelAttrSet(mA, 1);
    Hu3DModelAttrSet(mB, 1);
    g->state[0][0] = g->state[0][1] = 2;
    g->state[1][0] = g->state[1][1] = 0;
    g->state[2][0] = g->state[2][1] = 0;
    g->state[3][0] = g->state[3][1] = 3;
    g->sidx[0] = 1;
    Hu3DModelRotSet(g->b[0][0], 0.0f, 180.0f, 0.0f);
    Hu3DModelRotSet(g->b[0][1], 0.0f, 180.0f, 0.0f);
    g->sidx[1] = 0;
    g->sidx[2] = 0;
    g->sidx[3] = 1;
    Hu3DModelRotSet(g->b[3][0], 0.0f, 270.0f, 0.0f);
    Hu3DModelRotSet(g->b[3][1], 0.0f, 270.0f, 0.0f);
    for (i = 0; i < 4; i++) {
        for (n = 0; n < 2; n++) {
            g->tm[i][n] = 0;
        }
    }
    g->timer = 0;
    fn_1_140(obj, fn_1_4AD0);
}

/* Steers the road vehicles around the corners of the stage. */
void fn_1_41C4(M740GAME *g)
{
    Vec posA;
    Vec posB;
    Vec v;
    s32 i;
    s32 j;
    s16 sidx;
    f32 rot;
    f32 yaw;
    f32 dz;
    f32 dx;
    f32 ang;
    f32 dir;

    for (i = 0; i < 2; i++) {
        Hu3DModelPosGet(lbl_1_bss_1C[i]->mdl[0], &posA);
        for (j = 0; j < 3; j++) {
            Hu3DModelPosGet(g->a[j][i], &posB);
            dx = posA.x - posB.x;
            dz = posA.z - posB.z;
            ang = atan2(dz, dx);
            dir = ang;
            rot = dir;
            yaw = 90.0 + 180.0 * (-rot / M_PI);
            Hu3DModelRotSet(g->a[j][i], 0.0f, yaw, 0.0f);
        }
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            Hu3DModelPosGet(g->b[j][i], &v);
            sidx = g->sidx[j];
            switch (g->state[j][i]) {
                case 0:
                    if (g->tm[j][i] > 0) {
                        g->tm[j][i]--;
                        rot = 180.0f - 180.0f * g->tm[j][i] / 30.0f;
                        Hu3DModelRotSet(g->b[j][i], 0.0f, rot, 0.0f);
                        if (g->tm[j][i] == 0) {
                            g->state[j][i] = 2;
                        }
                    } else if (g->lim[j][1 - sidx].z > v.z) {
                        v.z += 5.0f;
                        if (g->lim[j][1 - sidx].z < v.z) {
                            v.z = g->lim[j][1 - sidx].z;
                            g->tm[j][i] = 30;
                        }
                    }
                    break;
                case 1:
                    if (g->tm[j][i] > 0) {
                        g->tm[j][i]--;
                        rot = 270.0f - 180.0f * g->tm[j][i] / 30.0f;
                        Hu3DModelRotSet(g->b[j][i], 0.0f, rot, 0.0f);
                        if (g->tm[j][i] == 0) {
                            g->state[j][i] = 3;
                        }
                    } else if (g->lim[j][1 - sidx].x > v.x) {
                        v.x += 5.0f;
                        if (g->lim[j][1 - sidx].x < v.x) {
                            v.x = g->lim[j][1 - sidx].x;
                            g->tm[j][i] = 30;
                        }
                    }
                    break;
                case 2:
                    if (g->tm[j][i] > 0) {
                        g->tm[j][i]--;
                        rot = -(180.0f * g->tm[j][i] / 30.0f);
                        Hu3DModelRotSet(g->b[j][i], 0.0f, rot, 0.0f);
                        if (g->tm[j][i] == 0) {
                            g->state[j][i] = 0;
                        }
                    } else if (g->lim[j][sidx].z < v.z) {
                        v.z -= 5.0f;
                        if (g->lim[j][sidx].z > v.z) {
                            v.z = g->lim[j][sidx].z;
                            g->tm[j][i] = 30;
                        }
                    }
                    break;
                case 3:
                    if (g->tm[j][i] > 0) {
                        g->tm[j][i]--;
                        rot = 90.0f - 180.0f * g->tm[j][i] / 30.0f;
                        Hu3DModelRotSet(g->b[j][i], 0.0f, rot, 0.0f);
                        if (g->tm[j][i] == 0) {
                            g->state[j][i] = 1;
                        }
                    } else if (g->lim[j][sidx].x < v.x) {
                        v.x -= 5.0f;
                        if (g->lim[j][sidx].x > v.x) {
                            v.x = g->lim[j][sidx].x;
                            g->tm[j][i] = 30;
                        }
                    }
                    break;
            }
            Hu3DModelPosSetV(g->b[j][i], &v);
            v.y = 10.0f;
            Hu3DModelPosSetV(g->c[j][i], &v);
        }
    }
}

/* Stage update: shows the pieces near each camera, drives traffic and the HUD. */
void fn_1_4AD0(OMOBJ *obj)
{
    M740GAME *g = obj->data;

    fn_1_2438(g, 0);
    fn_1_2438(g, 1);
    fn_1_41C4(g);
    fn_1_2938();
    MgSeqModeGet() == 5;
    if (MgSeqModeGet() == 6 && lbl_1_data_4D8 == 1) {
        fn_1_2DB0();
        lbl_1_data_4D8 = 0;
    }
    if (MgSeqModeGet() == 7) {
        g->timer = 0;
        fn_1_140(obj, fn_1_58F0);
    } else {
        g->timer++;
    }
}

/* Creates the falling confetti models (bss_94). */
void fn_1_4EB0(void)
{
    s32 i;

    for (i = 0; i < 10; i++) {
        lbl_1_bss_94[i].mdl = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_rodata_3B4[i], 0x10000000, 2));
        Hu3DModelScaleSet(lbl_1_bss_94[i].mdl, 0.75f, 1.0f, 0.75f);
    }
    for (; i < 150; i++) {
        lbl_1_bss_94[i].mdl = Hu3DModelLink(lbl_1_bss_94[i % 10].mdl);
        Hu3DModelScaleSet(lbl_1_bss_94[i].mdl, 0.75f, 1.0f, 0.75f);
    }
    for (i = 0; i < 150; i++) {
        lbl_1_bss_94[i].pos.x = 1200.0f * (frandf() - 0.5f);
        lbl_1_bss_94[i].pos.z = -4800.0f + 1000.0f * (frandf() - 0.5f);
        lbl_1_bss_94[i].pos.y = 10.0f + 540.0f * frandf();
        lbl_1_bss_94[i].pos.y += 540.0f;
        lbl_1_bss_94[i].rot.x = 360.0f * frandf();
        lbl_1_bss_94[i].rot.y = 360.0f * frandf();
        lbl_1_bss_94[i].rot.z = 360.0f * frandf();
        lbl_1_bss_94[i].vel.x = lbl_1_bss_94[i].vel.z = 0.0f;
        lbl_1_bss_94[i].vel.y = 1.5f;
        lbl_1_bss_94[i].scale = 1.0f;
        Hu3DModelCameraSet(lbl_1_bss_94[i].mdl, lbl_1_data_46C[lbl_1_bss_24]);
    }
}

/* Moves the confetti and respawns the ones that have landed or faded. */
void fn_1_520C(void)
{
    s32 i;

    for (i = 0; i < 150; i++) {
        lbl_1_bss_94[i].vel.x += frandf() - 0.5f;
        if (lbl_1_bss_94[i].vel.x < -lbl_1_bss_94[i].vel.y) {
            lbl_1_bss_94[i].vel.x = -lbl_1_bss_94[i].vel.y;
        } else if (lbl_1_bss_94[i].vel.x > lbl_1_bss_94[i].vel.y) {
            lbl_1_bss_94[i].vel.x = lbl_1_bss_94[i].vel.y;
        }
        lbl_1_bss_94[i].vel.z += frandf() - 0.5f;
        if (lbl_1_bss_94[i].vel.z < -1.5f) {
            lbl_1_bss_94[i].vel.z = -1.5f;
        } else if (lbl_1_bss_94[i].vel.z > 1.5f) {
            lbl_1_bss_94[i].vel.z = 1.5f;
        }
        if (lbl_1_bss_94[i].pos.y < 550.0f && lbl_1_bss_94[i].pos.y > 10.0f) {
            lbl_1_bss_94[i].vel.y += 0.05f;
        }
        if (lbl_1_bss_94[i].pos.y < 110.0f && lbl_1_bss_94[i].pos.y > 10.0f) {
            lbl_1_bss_94[i].scale -= 0.015f;
        }
        lbl_1_bss_94[i].pos.x += lbl_1_bss_94[i].vel.x;
        lbl_1_bss_94[i].pos.y -= 1.5f + lbl_1_bss_94[i].vel.y;
        lbl_1_bss_94[i].pos.z += lbl_1_bss_94[i].vel.z;
        lbl_1_bss_94[i].rot.x += 0.05f * (5.0f + 110.0f * frandf());
        if (lbl_1_bss_94[i].rot.x > 180.0f) {
            lbl_1_bss_94[i].rot.x -= 360.0f;
        }
        lbl_1_bss_94[i].rot.y += 0.1f * (5.0f + 110.0f * frandf());
        if (lbl_1_bss_94[i].rot.y > 180.0f) {
            lbl_1_bss_94[i].rot.y -= 360.0f;
        }
        if (lbl_1_bss_94[i].scale <= 0.0f || lbl_1_bss_94[i].pos.y <= 10.0f) {
            lbl_1_bss_94[i].pos.x = 1200.0f * (frandf() - 0.5f);
            lbl_1_bss_94[i].pos.z = -4800.0f + 1000.0f * (frandf() - 0.5f);
            lbl_1_bss_94[i].pos.y = 10.0f + 540.0f * frandf();
            lbl_1_bss_94[i].pos.y += 540.0f;
            lbl_1_bss_94[i].vel.x = lbl_1_bss_94[i].vel.z = 0.0f;
            lbl_1_bss_94[i].vel.y = 1.5f;
            lbl_1_bss_94[i].scale = 1.0f;
        }
        Hu3DModelPosSetV(lbl_1_bss_94[i].mdl, &lbl_1_bss_94[i].pos);
        Hu3DModelRotSetV(lbl_1_bss_94[i].mdl, &lbl_1_bss_94[i].rot);
        Hu3DModelTPLvlSet(lbl_1_bss_94[i].mdl, lbl_1_bss_94[i].scale);
    }
}

/* Result phase: after the finish only the winner's side stays; the winner scene models are created. */
void fn_1_58F0(OMOBJ *obj)
{
    M740GAME *g = obj->data;
    Vec pos;
    s32 i;

    if (lbl_1_bss_24 != -1 && g->timer >= 60) {
        fn_1_2438(g, lbl_1_bss_24);
    } else {
        fn_1_2438(g, 0);
        fn_1_2438(g, 1);
        fn_1_41C4(g);
    }
    if (lbl_1_bss_24 != -1 && g->timer == 60) {
        for (i = 0; i < 0x33; i++) {
            Hu3DModelAttrSet(g->mdlObj->mdlId[lbl_1_rodata_2D0[i][1 - lbl_1_bss_24]], 1);
        }
    }
    g->timer++;
    if (g->timer == 60 && lbl_1_bss_24 != -1) {
        for (i = 0; i < 3; i++) {
            Hu3DModelKill(g->a[i][1 - lbl_1_bss_24]);
            Hu3DModelKill(g->a2[i][1 - lbl_1_bss_24]);
            Hu3DModelKill(g->a[i][lbl_1_bss_24]);
            Hu3DModelKill(g->a2[i][lbl_1_bss_24]);
        }
        for (i = 0; i < 4; i++) {
            Hu3DModelKill(g->b[i][1 - lbl_1_bss_24]);
            Hu3DModelKill(g->c[i][1 - lbl_1_bss_24]);
            Hu3DModelKill(g->b[i][lbl_1_bss_24]);
            Hu3DModelKill(g->c[i][lbl_1_bss_24]);
        }
    }
    if (lbl_1_bss_24 != -1 && g->timer == 60) {
        for (i = 0; i < 2; i++) {
            g->fx[0][i] = Hu3DModelCreate(HuDataSelHeapReadNum(0x760052, 0x10000000, 2));
            g->fx[1][i] = Hu3DModelCreate(HuDataSelHeapReadNum(0x760057, 0x10000000, 2));
            g->mot0 = Hu3DJointMotion(g->fx[0][i], HuDataSelHeapReadNum(0x760053, 0x10000000, 2));
            Hu3DMotionSet(g->fx[0][i], g->mot0);
            Hu3DModelAttrSet(g->fx[0][i], 0x40000001);
            Hu3DModelObjPosGet(lbl_1_bss_1A5C[0]->mdlObj->mdlId[0], lbl_1_data_350[i], &pos);
            pos.y = 0.0f;
            Hu3DModelPosSetV(g->fx[0][i], &pos);
            Hu3DModelRotSet(g->fx[0][i], 0.0f, lbl_1_rodata_39C[i], 0.0f);
            Hu3DModelCameraSet(g->fx[0][i], lbl_1_data_46C[lbl_1_bss_24]);
            pos.y = 10.0f;
            Hu3DModelPosSetV(g->fx[1][i], &pos);
            Hu3DModelCameraSet(g->fx[1][i], lbl_1_data_46C[lbl_1_bss_24]);
            Hu3DMotionTimeSet(g->fx[0][i], Hu3DMotionMaxTimeGet(g->fx[0][i]) * frandf());
        }
        for (i = 0; i < 4; i++) {
            g->fx[2][i] = Hu3DModelCreate(HuDataSelHeapReadNum(0x760054, 0x10000000, 2));
            g->fx[3][i] = Hu3DModelCreate(HuDataSelHeapReadNum(0x760057, 0x10000000, 2));
            g->mot1 = Hu3DJointMotion(g->fx[2][i], HuDataSelHeapReadNum(0x760056, 0x10000000, 2));
            Hu3DMotionSet(g->fx[2][i], g->mot1);
            Hu3DModelAttrSet(g->fx[2][i], 0x40000001);
            Hu3DModelObjPosGet(lbl_1_bss_1A5C[0]->mdlObj->mdlId[0], lbl_1_data_374[i], &pos);
            pos.y = 0.0f;
            Hu3DModelPosSetV(g->fx[2][i], &pos);
            Hu3DModelRotSet(g->fx[2][i], 0.0f, lbl_1_rodata_3A4[i], 0.0f);
            Hu3DModelCameraSet(g->fx[2][i], lbl_1_data_46C[lbl_1_bss_24]);
            pos.y = 10.0f;
            Hu3DModelPosSetV(g->fx[3][i], &pos);
            Hu3DModelCameraSet(g->fx[3][i], lbl_1_data_46C[lbl_1_bss_24]);
            Hu3DMotionTimeSet(g->fx[2][i], Hu3DMotionMaxTimeGet(g->fx[2][i]) * frandf());
        }
    }
    if (g->timer == 60 && lbl_1_bss_24 != -1) {
        if (lbl_1_bss_10 != 0) {
            GWMgRecordSet(6, lbl_1_data_384);
        }
        fn_1_4EB0();
    }
    if (g->timer > 60 && lbl_1_bss_24 != -1) {
        fn_1_520C();
    }
}

/* Switches the player to a motion if it is not already playing. */
void fn_1_6840(M740PLAYER *p, s32 motion, f32 speed, u32 attr)
{
    if (p->motion != motion) {
        p->motion = motion;
        CharMotionShiftSet(p->charNo, p->mg->omObj->mtnId[motion], 0.0f, speed, attr);
    }
}

/* Player setup: team and side assignment, character, vehicle seat. */
void fn_1_68BC(OMOBJ *obj)
{
    M740PLAYER *p = obj->data;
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
    p->unk18 = 0;
    p->unk1C = 0;
    cam = p->team == 0 ? 1 : 2;
    if (p->team == 0) {
        lbl_1_bss_1C[0]->p[lbl_1_bss_2C] = p->no;
        p->slot = lbl_1_bss_2C++;
    } else {
        lbl_1_bss_1C[1]->p[lbl_1_bss_28 - 2] = p->no;
        p->slot = lbl_1_bss_28++;
    }
    param.height = 150.0f;
    param.radius = 40.0f;
    param.param = p->no;
    param.type = 0;
    param.attr = 0;
    param.correctHookParam = 0;
    param.narrowHook = NULL;
    param.correctHook = NULL;
    p->mg = MgPlayerCreate(p->no, &param, 4, cam, 1, lbl_1_data_4C4);
    p->iscom = GwPlayerConf[p->no].iscom;
    MgPlayerComStkOn(p->mg);
    Hu3DModelCameraSet(p->mg->actor->mdlId, cam);
    MgPlayerDespawn(p->mg);
    Hu3DModelShadowSet(p->mg->actor->mdlId);
    p->mg->actor->gravity = 0.0f;
    Hu3DModelAttrSet(p->mg->actor->mdlId, 1);
    fn_1_6840(p, 0, 5.0f, 0x40000001);
    fn_1_140(obj, fn_1_6C30);
}

void fn_1_6C30(OMOBJ *obj)
{
    M740PLAYER *p = obj->data;

    p->timer++;
    if (MgSeqModeGet() == 5) {
        p->mg->actor->gravity = 0.0f;
        p->timer = 0;
        fn_1_140(obj, fn_1_6CB0);
        return;
    }
}

void fn_1_6CB0(OMOBJ *obj)
{
    M740PLAYER *p = obj->data;

    if (MgSeqModeGet() == 5) {
        MgPlayerComStkOff(p->mg);
        p->timer = 0;
        fn_1_140(obj, fn_1_6D14);
        return;
    }
}

void fn_1_6D14(OMOBJ *obj)
{
    M740PLAYER *p = obj->data;

    p->timer++;
    if (p->iscom != 0) {
        fn_1_7080(obj);
    }
    if (MgSeqModeGet() == 6) {
        MgPlayerComStkOn(p->mg);
        p->timer = 0;
        fn_1_140(obj, fn_1_6D98);
        return;
    }
}

void fn_1_6D98(OMOBJ *obj)
{
    M740PLAYER *p = obj->data;

    p->timer++;
    if (MgSeqModeGet() == 7) {
        p->timer = 0;
        if (lbl_1_bss_24 != -1) {
            fn_1_140(obj, fn_1_6E28);
            return;
        } else {
            fn_1_140(obj, fn_1_6F4C);
            return;
        }
    }
}

void fn_1_6E28(OMOBJ *obj)
{
    M740PLAYER *p = obj->data;

    p->timer++;
    if (p->timer == 60) {
        fn_1_6840(p, 1, 5.0f, 0x40000001);
    }
    if (p->timer >= 60) {
        Hu3DModelPosSetV(p->mg->actor->mdlId, &lbl_1_data_494[p->slot]);
        Hu3DModelRotSet(p->mg->actor->mdlId, 0.0f, 180.0f, 0.0f);
    }
    if (MgSeqModeGet() == 8) {
        fn_1_140(obj, fn_1_6FAC);
        return;
    }
}

void fn_1_6F4C(OMOBJ *obj)
{
    M740PLAYER *p = obj->data;

    p->timer++;
    if (MgSeqModeGet() == 8) {
        fn_1_140(obj, fn_1_6FAC);
        return;
    }
}

/* Result motion: winners cheer, losers sulk. */
void fn_1_6FAC(OMOBJ *obj)
{
    M740PLAYER *p = obj->data;

    if (p->win != 0) {
        fn_1_6840(p, 2, 4.0f, 0);
    } else {
        fn_1_6840(p, 3, 4.0f, 0);
    }
}

/* COM input: picks the next stick direction after a random wait. */
void fn_1_7080(OMOBJ *obj)
{
    M740PLAYER *p = obj->data;
    M740TEAM *t;

    if (p->wait > 0) {
        p->wait--;
        p->input = 0;
        return;
    }
    if (frandf() > lbl_1_data_40[p->dif]) {
        p->input = lbl_1_data_3C8[frandmod(6)];
    } else {
        t = lbl_1_bss_1C[p->team];
        p->input = lbl_1_data_3C8[t->order[t->idx / 3]];
    }
    p->wait = lbl_1_data_30[p->dif][0] + frandmod(lbl_1_data_30[p->dif][1] - lbl_1_data_30[p->dif][0]);
}

/* Dust particle hook: spawns a ring, then drifts and fades the particles. */
void fn_1_71D8(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx)
{
    HU3D_PARTICLE_DATA *data;
    s16 i;
    f32 ang;
    f32 r;
    s16 dec;

    if (particleP->count >= 32) {
        particleP->attr |= 2;
        return;
    }
    if (particleP->count == 0) {
        return;
    }
    if (particleP->count == 1) {
        data = particleP->data;
        for (i = 0; i < particleP->maxCnt; i++, data++) {
            ang = 360.0f * i / particleP->maxCnt;
            r = 110.0f + 30.0f * frandf();
            data->pos.x = r * sin(M_PI * ang / 180.0);
            data->pos.y = 5.0f;
            data->pos.z = 20.0 + r * cos(M_PI * ang / 180.0);
            r = 5.0f + frandf();
            data->vel.x = r * sin(M_PI * ang / 180.0);
            data->vel.y = 0.0f;
            data->vel.z = r * cos(M_PI * ang / 180.0);
            data->color.a = 0xFF;
            data->scale = 40.0f + 25.0f * frandf();
        }
    }
    data = particleP->data;
    for (i = 0; i < particleP->maxCnt; i++, data++) {
        PSVECAdd(&data->vel, &data->pos, &data->pos);
        data->vel.x *= 0.85f;
        data->vel.z *= 0.85f;
        dec = 9;
        if (data->color.a > dec) {
            data->color.a -= dec;
        } else {
            data->color.a = 0;
        }
        data->scale *= 1.04f;
    }
}

/* Places the dust particle emitter at a vehicle joint and restarts it. */
void fn_1_74FC(M740TEAM *t, s32 idx)
{
    Vec pos;

    Hu3DModelObjPosGet(t->mdl[idx + 1], lbl_1_data_F4[idx + 4], &pos);
    Hu3DModelPosSetV(t->part[idx], &pos);
    Hu3DParticleAttrReset(t->part[idx], 2);
    Hu3DParticleCntSet(t->part[idx], 0);
    Hu3DModelAttrReset(t->part[idx], 1);
    Hu3DParticleAnimModeSet(t->part[idx], 0);
}

/* Starts a motion on one vehicle part. */
void fn_1_75C4(M740TEAM *t, s32 motion, s32 idx, u32 attr)
{
    f32 time;

    Hu3DMotionSet(t->mdl[idx], t->mot[idx][motion]);
    if (attr == 0x40000001) {
        Hu3DModelAttrSet(t->mdl[idx], 0x40000001);
    } else {
        Hu3DModelAttrReset(t->mdl[idx], 0x40000001);
    }
    t->motion[idx] = motion;
    if (motion == 5) {
        time = Hu3DMotionTimeGet(t->mdl[0]);
        Hu3DMotionTimeSet(t->mdl[idx], time);
    }
}

/* Sets the motion speed of every vehicle part. */
void fn_1_76AC(M740TEAM *t, f32 speed)
{
    s32 i;

    if (speed != t->speed) {
        for (i = 0; i < 5; i++) {
            Hu3DMotionSpeedSet(t->mdl[i], speed);
        }
        t->speed = speed;
    }
}

/* Creates a team: the vehicle models, their motions and the dust particles. */
void fn_1_7728(OMOBJ *obj)
{
    M740TEAM *t = obj->data;
    s32 i;
    s32 j;

    t->unk94 = 0;
    for (i = 0; i < 5; i++) {
        t->mdl[i] = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_rodata_98[t->no][i], 0x10000000, 2));
        if (t->no == 0) {
            Hu3DModelCameraSet(t->mdl[i], 1);
        } else {
            Hu3DModelCameraSet(t->mdl[i], 2);
        }
        Hu3DModelShadowSet(t->mdl[i]);
        for (j = 0; j < 6; j++) {
            t->mot[i][j] = Hu3DJointMotion(t->mdl[i], HuDataSelHeapReadNum(lbl_1_rodata_C0[i][j], 0x10000000, 2));
        }
        fn_1_75C4(t, 0, i, 0x40000001);
        Hu3DMotionSpeedSet(t->mdl[i], 3.0f);
    }
    Hu3DModelPosSetV(t->mdl[0], &lbl_1_data_470[t->no]);
    t->zStart = lbl_1_data_470[t->no].z;
    t->unk60 = 0;
    t->state = 0;
    t->unk8C = 1;
    t->unk90 = 0;
    t->speed = 2.9f;
    for (i = 0; i < 4; i++) {
        t->seat[i] = i;
        t->seat2[i] = i % 2;
    }
    for (i = 0; i < 4; i++) {
        t->order[i] = lbl_1_bss_1A78[i];
    }
    t->idx = -1;
    for (i = 0; i < 4; i++) {
        t->part[i] = Hu3DParticleCreate(lbl_1_bss_18, 12);
        Hu3DModelScaleSet(t->part[i], 1.0f, 1.0f, 1.0f);
        Hu3DModelLayerSet(t->part[i], 1);
        Hu3DParticleColSet(t->part[i], 255, 255, 255);
        Hu3DParticleScaleSet(t->part[i], 1.0f);
        Hu3DParticleBlendModeSet(t->part[i], 0);
        Hu3DParticleHookSet(t->part[i], fn_1_71D8);
        Hu3DModelAttrSet(t->part[i], 1);
        Hu3DParticleTPLvlSet(t->part[i], 1.0f);
        Hu3DParticleCntSet(t->part[i], 0);
        Hu3DParticleAnimModeSet(t->part[i], 0);
        if (t->no == 0) {
            Hu3DModelCameraSet(t->part[i], 1);
        } else {
            Hu3DModelCameraSet(t->part[i], 2);
        }
    }
    fn_1_140(obj, fn_1_7FF8);
}

/* Shuffles the seat and order tables of a team. */
void fn_1_7B4C(M740TEAM *t)
{
    s32 k;
    s32 i;
    s32 r;
    u16 tmp;

    for (k = 0; k < 10; k++) {
        for (i = 0; i < 4; i++) {
            r = frandmod(4);
            tmp = t->seat[i];
            t->seat[i] = t->seat[r];
            t->seat[r] = tmp;
        }
        for (i = 0; i < 4; i++) {
            r = frandmod(4);
            tmp = t->order[i];
            t->order[i] = t->order[r];
            t->order[r] = tmp;
        }
    }
}

/* Attaches the players and the vehicle parts to the animated vehicle joints. */
void fn_1_7C30(s16 team, s16 mode)
{
    Mtx mtx;
    Vec trans;
    Vec rot;
    HU3D_MODEL *m;
    s32 i;

    Hu3DMotionCalc(lbl_1_bss_1C[team]->mdl[0]);
    if (mode == 0) {
        for (i = 0; i < 2; i++) {
            Hu3DModelObjMtxGet(lbl_1_bss_1C[team]->mdl[0], lbl_1_data_13C[i], mtx);
            Hu3DMtxTransGet(mtx, &trans);
            Hu3DMtxRotGet(mtx, &rot);
            m = &Hu3DData[lbl_1_bss_30[lbl_1_bss_1C[team]->p[i]]->mg->actor->mdlId];
            mtxRot(m->mtx, 0.0f, 180.0f, 0.0f);
            mtxRotCat(m->mtx, rot.x, rot.y, rot.z);
            Hu3DModelPosSetV(lbl_1_bss_30[lbl_1_bss_1C[team]->p[i]]->mg->actor->mdlId, &trans);
            Hu3DModelAttrReset(lbl_1_bss_30[lbl_1_bss_1C[team]->p[i]]->mg->actor->mdlId, 1);
        }
    } else {
        Hu3DModelPosGet(lbl_1_bss_1C[team]->mdl[0], &trans);
    }
    lbl_1_bss_44[0]->pos[team] = trans;
    if (mode == 1) {
        Hu3DModelRotSet(lbl_1_bss_1C[team]->mdl[0], 0.0f, 135.0f, 0.0f);
    }
    for (i = 0; i < 4; i++) {
        Hu3DModelObjMtxGet(lbl_1_bss_1C[team]->mdl[0], lbl_1_data_F4[i], mtx);
        Hu3DMtxTransGet(mtx, &trans);
        Hu3DMtxRotGet(mtx, &rot);
        m = &Hu3DData[lbl_1_bss_1C[team]->mdl[i + 1]];
        mtxRot(m->mtx, 0.0f, 0.0f, 0.0f);
        mtxRotCat(m->mtx, rot.x, rot.y, rot.z);
        Hu3DModelPosSetV(lbl_1_bss_1C[team]->mdl[i + 1], &trans);
    }
}

/* Team intro: the vehicle parts start up one after another. */
void fn_1_7FF8(OMOBJ *obj)
{
    M740TEAM *t = obj->data;
    s32 i;
    Vec pos;

    t->unk94++;
    if (t->unk94 == 5) {
        for (i = 0; i < 5; i++) {
            fn_1_75C4(t, 4, i, 0x40000001);
        }
    } else if (t->unk94 == 60) {
        if (t->no == 0) {
            HuAudFXPlayVolPan(0x62D, 0x7F, 0x40);
        }
        fn_1_75C4(t, 1, 1, 0);
    } else if (t->unk94 == 100) {
        if (t->no == 0) {
            HuAudFXPlayVolPan(0x62D, 0x7F, 0x40);
        }
        fn_1_75C4(t, 1, 4, 0);
    } else if (t->unk94 == 140) {
        if (t->no == 0) {
            HuAudFXPlayVolPan(0x62D, 0x7F, 0x40);
        }
        fn_1_75C4(t, 1, 2, 0);
    } else if (t->unk94 == 180) {
        if (t->no == 0) {
            HuAudFXPlayVolPan(0x62D, 0x7F, 0x40);
        }
        fn_1_75C4(t, 1, 3, 0);
    }
    if (t->unk94 > 60 && t->motion[1] == 1) {
        if (Hu3DMotionEndCheck(t->mdl[1])) {
            fn_1_75C4(t, 5, 1, 0x40000001);
            fn_1_74FC(t, 0);
            if (t->no == 0) {
                HuAudFXPlayVolPan(0x635, 0x7F, 0x40);
            }
        }
    }
    if (t->unk94 > 100 && t->motion[4] == 1) {
        if (Hu3DMotionEndCheck(t->mdl[4])) {
            fn_1_75C4(t, 5, 4, 0x40000001);
            fn_1_74FC(t, 3);
            if (t->no == 0) {
                HuAudFXPlayVolPan(0x635, 0x7F, 0x40);
            }
        }
    }
    if (t->unk94 > 140 && t->motion[2] == 1) {
        if (Hu3DMotionEndCheck(t->mdl[2])) {
            fn_1_75C4(t, 5, 2, 0x40000001);
            fn_1_74FC(t, 1);
            if (t->no == 0) {
                HuAudFXPlayVolPan(0x635, 0x7F, 0x40);
            }
        }
    }
    if (t->unk94 > 180) {
        if (t->state == 0) {
            if (Hu3DMotionEndCheck(t->mdl[3])) {
                for (i = 0; i < 5; i++) {
                    fn_1_75C4(t, 2, i, 0);
                }
                fn_1_74FC(t, 2);
                if (t->no == 0) {
                    HuAudFXPlayVolPan(0x635, 0x7F, 0x40);
                }
                t->state = 1;
            }
        } else if (t->state == 1) {
            if (Hu3DMotionEndCheck(t->mdl[0])) {
                Hu3DModelPosGet(t->mdl[0], &pos);
                t->zStart -= 538.29f;
                pos.z = t->zStart;
                Hu3DModelPosSetV(t->mdl[0], &pos);
                for (i = 0; i < 5; i++) {
                    fn_1_75C4(t, 4, i, 0x40000001);
                }
                fn_1_7C30(t->no, 0);
                for (i = 0; i < 2; i++) {
                    fn_1_74FC(t, i);
                }
                if (t->no == 0) {
                    HuAudFXPlayVolPan(0x635, 0x7F, 0x40);
                }
                fn_1_1168(lbl_1_bss_44[0], t->no);
                t->state = 2;
                t->unk60 = 0;
            }
        }
    }
    if (MgSeqModeGet() == 5) {
        fn_1_76AC(t, 3.0f);
        t->unk94 = 0;
        fn_1_140(obj, fn_1_88C8);
    } else {
        fn_1_7C30(t->no, 0);
    }
}

/* Reads the pad: stick/button input mapped onto the three-button layout. */
u16 fn_1_8840(M740PLAYER *p)
{
    s32 pad = p->padNo;
    u16 btn;

    btn = HuPadBtnDown[pad];
    if (btn & 0x4000) {
        btn |= 0x40;
    }
    if (btn & 0x2000) {
        btn |= 0x20;
    }
    return btn;
}

/* Input of a player slot (COM or pad). */
u16 fn_1_88A8(s32 idx)
{
    return lbl_1_bss_30[idx]->input;
}

/* Main team loop: the team steps through its 4 seat prompts, then the finish line approach. */
void fn_1_88C8(OMOBJ *obj)
{
    M740TEAM *t = obj->data;
    Vec pos;
    s32 i;
    s32 side;
    M740PLAYER *pl;
    s32 part;
    u32 want;
    u32 in2;
    u32 in1;
    s32 plNo;
    s32 cnt;

    if (MgSeqModeGet() >= 5) {
        Hu3DModelPosGet(t->mdl[0], &pos);
        fn_1_76AC(t, 3.0f);
        switch (t->idx) {
            case -1:
                fn_1_7B4C(t);
                t->idx = 0;
                break;
            case 0:
            case 3:
            case 6:
            case 9:
                side = t->seat2[t->idx / 3];
                pl = lbl_1_bss_30[t->p[side]];
                lbl_1_bss_54[side + t->no * 2].idx = t->order[t->idx / 3];
                if (MgSeqModeGet() == 5) {
                    fn_1_2B70(t->no, side, 1);
                    if (pl->iscom != 0) {
                        pl->wait = lbl_1_data_30[pl->dif][0] + frandmod(lbl_1_data_30[pl->dif][1] - lbl_1_data_30[pl->dif][0]);
                    }
                }
                t->idx += 1;
                break;
            case 1:
            case 4:
            case 7:
            case 10:
                side = t->seat2[t->idx / 3];
                plNo = t->p[side];
                pl = lbl_1_bss_30[plNo];
                want = t->order[t->idx / 3];
                if (pl->unk18 > 0) {
                    pl->unk18--;
                    fn_1_76AC(t, 10.0f);
                    break;
                }
                if (pl->iscom != 0) {
                    in2 = in1 = fn_1_88A8(plNo);
                } else {
                    in2 = in1 = fn_1_8840(pl);
                }
                if (MgSeqModeGet() == 5) {
                    if (in1 & lbl_1_data_3D4[want]) {
                        if (t->no == 0) {
                            HuAudFXPlayVolPan(0x633, 0x7F, 0x40);
                        } else {
                            HuAudFXPlayVolPan(0x634, 0x7F, 0x40);
                        }
                        omVibrate(plNo, 30, 7, 3);
                        fn_1_2B70(t->no, side, 3);
                        pl->unk18 = 60;
                    } else if (in2 & lbl_1_data_3C8[want]) {
                        if (t->no == 0) {
                            HuAudFXPlayVolPan(0x631, 0x7F, 0x40);
                            HuAudFXPlayVolPan(0x62D, 0x7F, 0x40);
                        } else {
                            HuAudFXPlayVolPan(0x632, 0x7F, 0x40);
                            HuAudFXPlayVolPan(0x62E, 0x7F, 0x40);
                        }
                        fn_1_2B70(t->no, side, 2);
                        part = t->seat[t->idx / 3] + 1;
                        fn_1_75C4(t, 1, part, 0);
                        pl->input = 0;
                        t->idx += 1;
                    }
                }
                break;
            case 2:
            case 5:
            case 8:
            case 11:
                side = t->seat2[t->idx / 3];
                pl = lbl_1_bss_30[t->p[side]];
                part = t->seat[t->idx / 3] + 1;
                if (Hu3DMotionEndCheck(t->mdl[part])) {
                    fn_1_75C4(t, 5, part, 0x40000001);
                    fn_1_74FC(t, part - 1);
                    if (t->no == 0) {
                        HuAudFXPlayVolPan(0x635, 0x7F, 0x40);
                    } else {
                        HuAudFXPlayVolPan(0x636, 0x7F, 0x40);
                    }
                    t->idx += 1;
                }
                break;
            case 12:
                for (i = 0; i < 5; i++) {
                    fn_1_75C4(t, (t->unk8C + 2), i, 0);
                }
                if (t->unk8C == 1) {
                    fn_1_76AC(t, 2.0f);
                    if (t->no == 0) {
                        HuAudFXPlayVolPan(0x62F, 0x7F, 0x40);
                    } else {
                        HuAudFXPlayVolPan(0x630, 0x7F, 0x40);
                    }
                }
                t->tmr = 0;
                lbl_1_bss_44[0]->scale[t->no] = 1.0f + 2.0f * t->unk8C;
                t->idx += 1;
                break;
            case 13:
                t->tmr += 1;
                if (t->unk8C == 1) {
                    fn_1_76AC(t, 2.0f);
                    if (t->tmr == 22.0f) {
                        for (i = 2; i < 4; i++) {
                            fn_1_74FC(t, i);
                        }
                        omVibrate(t->p[0], 10, 7, 3);
                        omVibrate(t->p[1], 10, 7, 3);
                        if (t->no == 0) {
                            HuAudFXPlayVolPan(0x635, 0x7F, 0x40);
                        } else {
                            HuAudFXPlayVolPan(0x636, 0x7F, 0x40);
                        }
                    }
                    if (t->tmr == 23.0f) {
                        for (i = 0; i < 2; i++) {
                            fn_1_74FC(t, i);
                        }
                    }
                }
                cnt = 0;
                for (i = 1; i < 5; i++) {
                    if (Hu3DMotionEndCheck(t->mdl[i])) {
                        cnt++;
                    }
                }
                if (cnt >= 4) {
                    Hu3DModelPosGet(t->mdl[0], &pos);
                    if (t->unk8C == 0) {
                        t->zStart -= 538.29f;
                    } else {
                        t->zStart -= 1614.8699f;
                    }
                    pos.z = t->zStart;
                    Hu3DModelPosSetV(t->mdl[0], &pos);
                    for (i = 0; i < 5; i++) {
                        fn_1_75C4(t, 4, i, 0x40000001);
                    }
                    fn_1_7C30(t->no, 0);
                    if (t->unk8C != 1) {
                        for (i = 0; i < 4; i++) {
                            fn_1_74FC(t, i);
                        }
                        if (t->no == 0) {
                            HuAudFXPlayVolPan(0x635, 0x7F, 0x40);
                        } else {
                            HuAudFXPlayVolPan(0x636, 0x7F, 0x40);
                        }
                    }
                    fn_1_1168(lbl_1_bss_44[0], t->no);
                    t->idx += 1;
                    t->unk8C = 1;
                }
                break;
            case 14:
                if (fn_1_1728(lbl_1_bss_44[0], t->no) == 1) {
                    t->idx = -1;
                }
                break;
        }
    }
    if (lbl_1_bss_24 != -1) {
        if (MgSeqModeGet() == 7 && MgSeqFrameNoGet() == 60 && t->no != lbl_1_bss_24) {
            for (i = 0; i < 5; i++) {
                Hu3DModelAttrSet(t->mdl[i], 1);
            }
        }
        if (MgSeqModeGet() > 7 || (MgSeqModeGet() == 7 && MgSeqFrameNoGet() >= 60)) {
            Hu3DModelPosSetV(t->mdl[0], &lbl_1_data_488);
            fn_1_7C30(t->no, 1);
        } else {
            fn_1_7C30(t->no, 0);
        }
    } else {
        fn_1_7C30(t->no, 0);
    }
}
