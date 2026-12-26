#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamework.h"
#include "game/hsfex.h"
#include "game/data.h"
#include "game/hu3d.h"
#include "game/mgactor.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/pad.h"
#include "game/object.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/wipe.h"
#include "string.h"

/* m714: four players race along a road of "null" waypoints. Work structs are guesses from field use. */

extern void *memset(void *dst, int val, u32 n);
extern void OSReport(const char *fmt, ...);
extern u32 OSGetTick(void);

/* Sequencer-owned object work (fn_1_228). */
typedef struct M714Ctl_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 frame;
    /* 0x08 */ s32 unk8;
} M714CTL; /* size 0xC */

/* Falling snow flake (bss_68). */
typedef struct M714Flake_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec vel;
    /* 0x18 */ Vec rot;
    /* 0x24 */ f32 scale;
    /* 0x28 */ s16 landed;
    /* 0x2A */ s16 mdl;
} M714FLAKE; /* size 0x2C */

/* Race controller work (object fn_1_3C38). */
typedef struct M714Sys_s {
    /* 0x00 */ OMOBJ *stage;
    /* 0x04 */ s16 timer;
    /* 0x06 */ s16 unk6;
} M714SYS; /* size 0x8 */

/* Camera work (object fn_1_29AC). */
typedef struct M714Cam_s {
    /* 0x00 */ Vec eye;
    /* 0x0C */ Vec target;
    /* 0x18 */ f32 center[2];
    /* 0x20 */ u8 unk20[0x18];
    /* 0x38 */ s32 timer;
    /* 0x3C */ s16 unk3C;
    /* 0x3E */ s16 unk3E;
    /* 0x40 */ s16 unk40;
} M714CAM; /* size 0x44 */

/* Per-player work (object fn_1_5AF4). */
typedef struct M714Player_s {
    /* 0x00 */ MGPLAYER *mg;
    /* 0x04 */ s16 win;
    /* 0x06 */ s16 no;
    /* 0x08 */ s16 slot;
    /* 0x0A */ s16 grp;
    /* 0x0C */ s16 charNo;
    /* 0x0E */ s16 padNo;
    /* 0x10 */ s32 motion;
    /* 0x14 */ s32 timer;
    /* 0x18 */ f32 unk18;
    /* 0x1C */ f32 lean;
    /* 0x20 */ f32 leanTgt;
    /* 0x24 */ s16 iscom;
    /* 0x26 */ s16 dif;
    /* 0x28 */ s16 unk28;
    /* 0x2A */ s16 unk2A;
} M714PLAYER; /* size 0x2C */

/* Child node of a model's root object: name and a position at +0x20. */
typedef struct M714Node_s {
    /* 0x00 */ char *name;
    /* 0x04 */ u8 unk4[0x1C];
    /* 0x20 */ Vec pos;
} M714NODE;

/* Per-kart work (object fn_1_9E20). */
typedef struct M714Kart_s {
    /* 0x00 */ s16 no;
    /* 0x02 */ s16 player;
    /* 0x04 */ s16 mdl4;
    /* 0x06 */ s16 mdl6;
    /* 0x08 */ s16 wheel[4];
    /* 0x10 */ s16 dustA[10];
    /* 0x24 */ s16 dustB[15];
    /* 0x42 */ s16 dustC[15];
    /* 0x60 */ u32 dustIdxA;
    /* 0x64 */ u32 dustIdxB;
    /* 0x68 */ f32 dustTimerA;
    /* 0x6C */ f32 dustTimerB;
    /* 0x70 */ u32 count;
    /* 0x74 */ u32 unk74;
    /* 0x78 */ u32 hit;
    /* 0x7C */ s16 state;
    /* 0x7E */ s16 timer;
    /* 0x80 */ Vec startPos;
    /* 0x8C */ f32 startRot;
    /* 0x90 */ s16 mode;
    /* 0x92 */ s16 unk92;
    /* 0x94 */ s32 unk94;
    /* 0x98 */ f32 rot;
    /* 0x9C */ f32 unk9C;
    /* 0xA0 */ f32 unkA0;
    /* 0xA4 */ Vec pos;
    /* 0xB0 */ Vec aim;
    /* 0xBC */ f32 speed;
    /* 0xC0 */ Vec recoil;
    /* 0xCC */ f32 unkCC;
    /* 0xD0 */ MGACTOR *actor;
    /* 0xD4 */ s32 unkD4;
    /* 0xD8 */ u32 wp;
    /* 0xDC */ f32 aimAng;
    /* 0xE0 */ u32 wobbleCnt;
    /* 0xE4 */ f32 wobble;
    /* 0xE8 */ s16 unkE8;
    /* 0xEA */ s16 unkEA;
    /* 0xEC */ u32 wallVibWait;
    /* 0xF0 */ u32 vibWait;
    /* 0xF4 */ s32 unkF4;
    /* 0xF8 */ s32 skidCnt;
} M714KART; /* size 0xFC */

void fn_1_228(s16 mode, s16 frame);
void fn_1_2A0(s16 mode, s16 frame);
void fn_1_2A4(s16 mode, s16 frame);
void fn_1_318(s16 mode, s16 frame);
void fn_1_31C(s16 mode, s16 frame);
void fn_1_370(s16 mode, s16 frame);
void fn_1_374(s16 mode, s16 frame);
void fn_1_378(s16 mode, s16 frame);
void fn_1_37C(s16 mode, s16 frame);
void fn_1_9A0(OMOBJ *obj);
void fn_1_B04(OMOBJ *obj);
void fn_1_C44(OMOBJ *obj);
void fn_1_31D4(s32 a, s32 b);
void fn_1_3980(void);
void fn_1_39E4(void);
void fn_1_5D8C(OMOBJ *obj);
void fn_1_43D8(void);
void fn_1_4710(void);
void fn_1_4358(OMOBJ *obj);
s32 fn_1_3D4(s16 cam, Vec *pos, s16 se);
void fn_1_6740(M714KART *k);
void fn_1_7408(M714KART *k);
void fn_1_9D8C(M714KART *k);
void fn_1_A770(OMOBJ *obj);
void fn_1_B320(OMOBJ *obj);
void fn_1_BC50(OMOBJ *obj);
void fn_1_7D20(M714KART *k, s32 mode);
void fn_1_982C(M714KART *k, s32 i);
void fn_1_9A24(M714KART *k, s32 i);
void fn_1_6878(M714KART *k);
void fn_1_69CC(M714KART *k);
f32 fn_1_6C84(M714KART *k, s32 mode);
s32 fn_1_7184(M714KART *k, s32 mode);
s32 fn_1_727C(M714KART *k, s32 mode);
void fn_1_4E30(OMOBJ *obj);
void fn_1_5904(M714PLAYER *p, s32 motion, f32 speed, u32 attr);
void fn_1_5980(M714PLAYER *p);
void fn_1_5DF4(OMOBJ *obj);
void fn_1_5FB4(OMOBJ *obj);
void fn_1_6160(OMOBJ *obj);
void fn_1_630C(OMOBJ *obj);
void fn_1_64E8(OMOBJ *obj);
void fn_1_6620(OMOBJ *obj);
void fn_1_6660(OMOBJ *obj);
void fn_1_A9A8(s16 which, s16 no);
void fn_1_29AC(OMOBJ *obj);
void fn_1_2B18(OMOBJ *obj);
void fn_1_2434(OMOBJ *obj);
void fn_1_2B9C(OMOBJ *obj);
void fn_1_2D8C(OMOBJ *obj);
void fn_1_2E58(OMOBJ *obj);
void fn_1_2F6C(OMOBJ *obj);
void fn_1_2FC8(OMOBJ *obj);
void fn_1_3C38(OMOBJ *obj);
void fn_1_5AF4(OMOBJ *obj);
void fn_1_9E20(OMOBJ *obj);
void *fn_1_A0(s32 prio, u32 size, OMOBJFUNC func);
void fn_1_140(OMOBJ *obj, OMOBJFUNC func);
void fn_1_204(void);

/* Data */
MGSEQPARAM lbl_1_data_0
    = { 0, 1, fn_1_228, fn_1_2A0, fn_1_2A4, fn_1_318, fn_1_31C, fn_1_370, fn_1_374, fn_1_378, fn_1_37C };
s32 lbl_1_data_28[2] = { -1, 0 };
s32 lbl_1_data_30[4][2] = { { -1, -1 }, { -1, -1 }, { -1, -1 }, { -1, -1 } };
s16 lbl_1_data_50[4] = { -1, -1, -1, -1 };
s16 lbl_1_data_58[4][2] = { { -1, -1 }, { -1, -1 }, { -1, -1 }, { -1, -1 } };
char lbl_1_data_68[] = "mg714-c_null";
char *lbl_1_data_78[1] = { lbl_1_data_68 };
char lbl_1_data_7C[] = "mg714-handle-null";
char *lbl_1_data_90[1] = { lbl_1_data_7C };
char lbl_1_data_94[] = "mg714-fr-null";
char lbl_1_data_A2[] = "mg714-fl-null";
char lbl_1_data_B0[] = "mg714-rr-null";
char lbl_1_data_BE[] = "mg714-rl-null";
char *lbl_1_data_CC[4] = { lbl_1_data_94, lbl_1_data_A2, lbl_1_data_B0, lbl_1_data_BE };
char lbl_1_data_DC[] = "mg714-dust1-null";
char lbl_1_data_ED[] = "mg714-dust2-null";
char lbl_1_data_FE[] = "mg714-dust2-null-b";
char *lbl_1_data_114[3] = { lbl_1_data_DC, lbl_1_data_ED, lbl_1_data_FE };
char lbl_1_data_120[] = "stage-01-null";
char lbl_1_data_12E[] = "stage-02-null";
char lbl_1_data_13C[] = "stage-03-null";
char lbl_1_data_14A[] = "stage-04-null";
char *lbl_1_data_158[4] = { lbl_1_data_120, lbl_1_data_12E, lbl_1_data_13C, lbl_1_data_14A };
char lbl_1_data_168[] = "stage-car-null";
char *lbl_1_data_178[1] = { lbl_1_data_168 };
char lbl_1_data_17C[] = "nulls-start_Null01";
char lbl_1_data_18F[] = "nulls-start_Null02";
char lbl_1_data_1A2[] = "nulls-start_Null03";
char lbl_1_data_1B5[] = "nulls-start_Null04";
char *lbl_1_data_1C8[4] = { lbl_1_data_17C, lbl_1_data_18F, lbl_1_data_1A2, lbl_1_data_1B5 };
char lbl_1_data_1D8[] = "nulls-road_Null01";
char lbl_1_data_1EA[] = "nulls-road_Null02";
char lbl_1_data_1FC[] = "nulls-road_Null03";
char lbl_1_data_20E[] = "nulls-road_Null04";
char lbl_1_data_220[] = "nulls-road_Null05";
char lbl_1_data_232[] = "nulls-road_Null06";
char lbl_1_data_244[] = "nulls-road_Null07";
char lbl_1_data_256[] = "nulls-road_Null08";
char lbl_1_data_268[] = "nulls-road_Null09";
char lbl_1_data_27A[] = "nulls-road_Null10";
char lbl_1_data_28C[] = "nulls-road_Null11";
char lbl_1_data_29E[] = "nulls-road_Null12";
char lbl_1_data_2B0[] = "nulls-road_Null13";
char lbl_1_data_2C2[] = "nulls-road_Null14";
char lbl_1_data_2D4[] = "nulls-road_Null15";
char lbl_1_data_2E6[] = "nulls-road_Null16";
char lbl_1_data_2F8[] = "nulls-road_Null17";
char lbl_1_data_30A[] = "nulls-road_Null18";
char lbl_1_data_31C[] = "nulls-road_Null19";
char lbl_1_data_32E[] = "nulls-road_Null20";
char lbl_1_data_340[] = "nulls-road_Null21";
char lbl_1_data_352[] = "nulls-road_Null22";
char lbl_1_data_364[] = "nulls-road_Null23";
char lbl_1_data_376[] = "nulls-road_Null24";
char lbl_1_data_388[] = "nulls-road_Null25";
char lbl_1_data_39A[] = "nulls-road_Null26";
char lbl_1_data_3AC[] = "nulls-road_Null27";
char lbl_1_data_3BE[] = "nulls-road_Null28";
char lbl_1_data_3D0[] = "nulls-road_Null29";
char lbl_1_data_3E2[] = "nulls-road_Null30";
char lbl_1_data_3F4[] = "nulls-road_Null31";
char lbl_1_data_406[] = "nulls-road_Null32";
char lbl_1_data_418[] = "nulls-road_Null33";
char lbl_1_data_42A[] = "nulls-road_Null34";
char lbl_1_data_43C[] = "nulls-road_Null35";
char lbl_1_data_44E[] = "nulls-road_Null36";
char lbl_1_data_460[] = "nulls-road_Null37";
char lbl_1_data_472[] = "nulls-road_Null38";
char lbl_1_data_484[] = "nulls-road_Null39";
char lbl_1_data_496[] = "nulls-road_Null40";
char lbl_1_data_4A8[] = "nulls-road_Null41";
char lbl_1_data_4BA[] = "nulls-road_Null42";
char lbl_1_data_4CC[] = "nulls-road_Null43";
char lbl_1_data_4DE[] = "nulls-road_Null44";
char lbl_1_data_4F0[] = "nulls-road_Null45";
char lbl_1_data_502[] = "nulls-road_Null46";
char lbl_1_data_514[] = "nulls-road_Null47";
char lbl_1_data_526[] = "nulls-road_Null48";
char lbl_1_data_538[] = "nulls-road_Null49";
char lbl_1_data_54A[] = "nulls-road_Null50";
char *lbl_1_data_55C[50] = { lbl_1_data_1D8, lbl_1_data_1EA, lbl_1_data_1FC, lbl_1_data_20E, lbl_1_data_220, lbl_1_data_232, lbl_1_data_244, lbl_1_data_256, lbl_1_data_268, lbl_1_data_27A, lbl_1_data_28C, lbl_1_data_29E, lbl_1_data_2B0, lbl_1_data_2C2, lbl_1_data_2D4, lbl_1_data_2E6, lbl_1_data_2F8, lbl_1_data_30A, lbl_1_data_31C, lbl_1_data_32E, lbl_1_data_340, lbl_1_data_352, lbl_1_data_364, lbl_1_data_376, lbl_1_data_388, lbl_1_data_39A, lbl_1_data_3AC, lbl_1_data_3BE, lbl_1_data_3D0, lbl_1_data_3E2, lbl_1_data_3F4, lbl_1_data_406, lbl_1_data_418, lbl_1_data_42A, lbl_1_data_43C, lbl_1_data_44E, lbl_1_data_460, lbl_1_data_472, lbl_1_data_484, lbl_1_data_496, lbl_1_data_4A8, lbl_1_data_4BA, lbl_1_data_4CC, lbl_1_data_4DE, lbl_1_data_4F0, lbl_1_data_502, lbl_1_data_514, lbl_1_data_526, lbl_1_data_538, lbl_1_data_54A };
char lbl_1_data_624[] = "mg714_all-kuri-null1";
char lbl_1_data_639[] = "mg714_all-kuri-null2";
char lbl_1_data_64E[] = "mg714_all-kuri-null3";
char lbl_1_data_663[] = "mg714_all-kuri-null4";
char lbl_1_data_678[] = "mg714_all-kuri-null5";
char lbl_1_data_68D[] = "mg714_all-kuri-null6";
char lbl_1_data_6A2[] = "mg714_all-kuri-null7";
char lbl_1_data_6B7[] = "mg714_all-kuri-null8";
char lbl_1_data_6CC[] = "mg714_all-kuri-null9";
char lbl_1_data_6E1[] = "mg714_all-kuri-null10";
char lbl_1_data_6F7[] = "mg714_all-kuri-null11";
char *lbl_1_data_710[11] = { lbl_1_data_624, lbl_1_data_639, lbl_1_data_64E, lbl_1_data_663, lbl_1_data_678, lbl_1_data_68D, lbl_1_data_6A2, lbl_1_data_6B7, lbl_1_data_6CC, lbl_1_data_6E1, lbl_1_data_6F7 };
char lbl_1_data_73C[] = "mg714_all-heyho-null";
char *lbl_1_data_754[1] = { lbl_1_data_73C };
char lbl_1_data_758[] = "stage-kuri-null1";
char lbl_1_data_769[] = "stage-kuri-null2";
char lbl_1_data_77A[] = "stage-kuri-null3";
char lbl_1_data_78B[] = "stage-kuri-null4";
char lbl_1_data_79C[] = "stage-kuri-null5";
char *lbl_1_data_7B0[5] = { lbl_1_data_758, lbl_1_data_769, lbl_1_data_77A, lbl_1_data_78B, lbl_1_data_79C };
char lbl_1_data_7C4[] = "stage-heyho-null1";
char *lbl_1_data_7D8[1] = { lbl_1_data_7C4 };
s16 lbl_1_data_7DC[4] = { 0, 0, 0, 0 };
MGTIMER *lbl_1_data_7E4[4] = { NULL, NULL, NULL, NULL };
s32 lbl_1_data_7F4 = 0x4650;
f32 lbl_1_data_7F8[3] = { 0.0f, 5000.0f, 3000.0f };
Vec lbl_1_data_804 = { 0.0f, 1.0f, 0.0f };
Vec lbl_1_data_810 = { 982.0f, 549.0f, -961.0f };
Vec lbl_1_data_81C[2] = { { 238.0f, 1260.0f, -947.0f }, { 0.0f, 0.0f, 0.0f } };
Vec lbl_1_data_834 = { 0.0f, 136.0f, -73.0f };
Vec lbl_1_data_840 = { 0.0f, 344.0f, 1048.0f };
Vec lbl_1_data_84C[8] = {
    { -300.0f, 100.0f, 300.0f }, { -200.0f, 100.0f, 300.0f }, { -100.0f, 100.0f, 300.0f }, { 100.0f, 100.0f, 300.0f },
    { 0.0f, 1.0f, 1420.0f }, { 0.0f, 1.0f, 1310.0f }, { -135.0f, 1.0f, 1470.0f }, { 135.0f, 1.0f, 1470.0f },
};
u32 lbl_1_data_8AC[6] = { 0xAA001F, 0xAA005A, 0xB00000, 0xB00006, 0xB00007, 0 };
char lbl_1_data_8C4[] = "nulls-number_null";
char lbl_1_data_8D6[] = "handle-null";
char lbl_1_data_8E2[] = "c_null";

/* Bss, declared in reverse so it is emitted in address order. */
s16 lbl_1_bss_48DA[4];
s16 lbl_1_bss_48D8;
s32 lbl_1_bss_48D4;
Vec lbl_1_bss_467C[50];
f32 lbl_1_bss_45B4[50];
Vec lbl_1_bss_4584[4];
f32 lbl_1_bss_4574[4];
s16 lbl_1_bss_455E[11];
s16 lbl_1_bss_4548[11];
s16 lbl_1_bss_4546[1];
s16 lbl_1_bss_4544;
s32 lbl_1_bss_4540;
s32 lbl_1_bss_453C;
s32 lbl_1_bss_4538;
M714SYS *lbl_1_bss_4530[2];
s16 lbl_1_bss_4528[4];
M714FLAKE lbl_1_bss_68[400];
M714CAM *lbl_1_bss_64;
s16 lbl_1_bss_60;
M714PLAYER *lbl_1_bss_50[4];
s32 lbl_1_bss_4C;
s16 lbl_1_bss_48;
M714KART *lbl_1_bss_38[4];
s16 lbl_1_bss_18[4][4];
s32 lbl_1_bss_14;
s32 lbl_1_bss_10;
MGTIMER *lbl_1_bss_C;
MGTIMER *lbl_1_bss_8;
HUPROCESS *lbl_1_bss_4;
s32 lbl_1_bss_0;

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
    light = Hu3DGLightCreate(0.0f, 1000.0f, 1000.0f, -1.0f, -1.0f, -1.0f, 0xFF, 0xFF, 0xFF);
    Hu3DGLightInfinitytSet(light);
    HuPrcChildCreate(fn_1_204, 100, 0x3000, 0, lbl_1_bss_4);
}
const u8 lbl_1_rodata_20[4][3] = { { 0xFF, 0x0F, 0x14 }, { 0x10, 0x97, 0xFF }, { 0x00, 0xF6, 0x0C }, { 0xFC, 0xE4, 0x05 } };

const s32 lbl_1_rodata_2C[4] = { 120, 80, 65, 40 };

const f32 lbl_1_rodata_3C[4] = { 5.8f, 3.5f, 2.8f, 2.0f };

const f32 lbl_1_rodata_4C[4] = { 24.32f, 34.96f, 38.0f, 38.0f };

const s16 lbl_1_rodata_5C[4] = { 0x56A, 0x56B, 0x56C, 0x56D };

const s16 lbl_1_rodata_64[4] = { 0x56F, 0x570, 0x571, 0x572 };

const u32 lbl_1_rodata_6C[4] = { 0x5D0001, 0x5D0000, 0x5D000A, 0x5D0011 };

const u32 lbl_1_rodata_7C[4] = { 0x5D0002, 0x5D0004, 0x5D0003, 0x5D0005 };

const f32 lbl_1_rodata_8C[14][4] = {
    { 0.0f, -18.0f, 0.0f, 1.1f },
    { 0.0f, -18.0f, 0.0f, 1.1f },
    { 5.0f, -20.0f, 5.0f, 0.9f },
    { 8.0f, -12.0f, -7.0f, 1.3f },
    { 0.0f, 5.0f, 0.0f, 1.3f },
    { 0.0f, -24.0f, 7.0f, 0.9f },
    { 0.0f, -18.0f, 0.0f, 1.0f },
    { 8.0f, -16.0f, -8.0f, 1.1f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 8.0f, -16.0f, -8.0f, 1.1f },
    { 10.0f, -12.0f, -6.0f, 1.2f },
    { 0.0f, -12.0f, -2.0f, 1.1f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
};

const f32 lbl_1_rodata_16C[14][2] = {
    { 0.0f, 0.0f },
    { 0.0f, 0.0f },
    { 0.0f, -5.0f },
    { 0.0f, 0.0f },
    { 0.0f, -5.0f },
    { 0.0f, -5.0f },
    { 0.0f, 0.0f },
    { 0.0f, 0.0f },
    { -15.0f, 20.0f },
    { 0.0f, 0.0f },
    { 10.0f, 0.0f },
    { 0.0f, 0.0f },
    { 0.0f, 0.0f },
    { 0.0f, 0.0f },
};

const u32 lbl_1_rodata_1DC[10] = { 0x5D0012, 0x5D0013, 0x5D0014, 0x5D0015, 0x5D0016, 0x5D0017, 0x5D0018, 0x5D0019, 0x5D001A, 0x5D001B };

void fn_1_204(void)
{
    MgSeqCreate(&lbl_1_data_0);
    while (1) {
        MgActorExec();
        HuPrcVSleep();
    }
}

void fn_1_228(s16 mode, s16 frame)
{
    OMOBJ *obj;

    obj = omAddObjEx(lbl_1_bss_4, 100, 0, 0, 0, fn_1_9A0);
    obj->data = HuMemDirectMallocNum(HEAP_SYSTEM, 0xC, HU_MEMNUM_OVL);
    memset(obj->data, 0, 0xC);
    MgSeqModeNext();
}

void fn_1_2A0(s16 mode, s16 frame)
{
}

void fn_1_2A4(s16 mode, s16 frame)
{
    if (lbl_1_data_28[0] == -1) {
        if (lbl_1_bss_0 == 5) {
            lbl_1_data_28[0] = HuAudSStreamPlay(0x49);
        }
        lbl_1_bss_0++;
    }
}

void fn_1_318(s16 mode, s16 frame)
{
}

void fn_1_31C(s16 mode, s16 frame)
{
    if (lbl_1_data_28[0] != -1) {
        HuAudSStreamFadeOut(lbl_1_data_28[0], 1000);
        lbl_1_data_28[0] = -1;
    }
}

void fn_1_370(s16 mode, s16 frame)
{
}

void fn_1_374(s16 mode, s16 frame)
{
}

void fn_1_378(s16 mode, s16 frame)
{
}

void fn_1_37C(s16 mode, s16 frame)
{
}

/* Wraps an angle into [-pi, pi]. */
f32 fn_1_380(f32 ang)
{
    if (ang > 3.141592653589793) {
        ang = ang - 6.283185307179586;
    }
    if (ang < -3.141592653589793) {
        ang += 6.283185307179586;
    }
    return ang;
}

/* Plays a sound with volume/pan from where a 3D position lands on the screen. */
s32 fn_1_3D4(s16 cam, Vec *pos, s16 se)
{
    s16 pan;
    u8 vol;
    Vec scr;

    Hu3D3Dto2D(pos, cam, &scr);
    if (cam == 1) {
        if (scr.x > 540.0f) {
            pan = 0x50;
        } else if (scr.x < 30.0f) {
            pan = 0x30;
        } else {
            pan = 48.0f + (32.0f * (scr.x - 30.0f)) / 510.0f;
        }
    }
    if (scr.x > 380.0f) {
        vol = 0x7F;
    } else if (scr.x < 60.0f) {
        vol = 0x68;
    } else {
        vol = 104.0f + (23.0f * (scr.y - 60.0f)) / 320.0f;
    }
    return HuAudFXPlayVolPan(se, vol, pan);
}

/* Updates volume/pan of a playing sound from where a 3D position lands on the screen. */
void fn_1_560(s16 cam, Vec *pos, s32 se)
{
    s16 pan;
    u8 vol;
    Vec scr;

    Hu3D3Dto2D(pos, cam, &scr);
    if (cam == 1) {
        if (scr.x > 540.0f) {
            pan = 0x50;
        } else if (scr.x < 30.0f) {
            pan = 0x30;
        } else {
            pan = 48.0f + (32.0f * (scr.x - 30.0f)) / 510.0f;
        }
    }
    if (scr.x > 380.0f) {
        vol = 0x7F;
    } else if (scr.x < 60.0f) {
        vol = 0x68;
    } else {
        vol = 104.0f + (23.0f * (scr.y - 60.0f)) / 320.0f;
    }
    HuAudFXPanning(se, pan);
    HuAudFXVolSet(se, vol);
}

void fn_1_6FC(s32 seNo)
{
    HuAudFXStop(seNo);
}

void fn_1_724(s16 pan, s16 se)
{
    HuAudFXPlayVolPan(se, 0x7F, pan);
}

/* Updates a player's pickup counter sprites; the newest one shrinks in as the hit timer runs out. */
void fn_1_758(s32 no)
{
    s32 n;
    s32 i;
    s32 last;
    f32 t;

    n = lbl_1_bss_38[no]->count;
    if (n > 5) {
        n = 5;
    }
    for (i = 0; i < n; i++) {
        HuSprScaleSet(lbl_1_bss_4528[no], i, 1.0f, 1.0f);
        HuSprTPLvlSet(lbl_1_bss_4528[no], i, 1.0f);
        HuSprAttrReset(lbl_1_bss_4528[no], i, 4);
    }
    for (; i < 5; i++) {
        HuSprAttrSet(lbl_1_bss_4528[no], i, 4);
    }
    if (lbl_1_bss_38[no]->hit != 0) {
        lbl_1_bss_38[no]->hit--;
        last = n - 1;
        t = (f32)lbl_1_bss_38[no]->hit / 15.0f;
        HuSprScaleSet(lbl_1_bss_4528[no], last, 1.0f + 1.5f * t, 1.0f + 1.5f * t);
        HuSprTPLvlSet(lbl_1_bss_4528[no], last, 1.0f - t);
    }
}

void fn_1_9A0(OMOBJ *obj)
{
    s32 i;

    lbl_1_bss_64 = fn_1_A0(60, sizeof(M714CAM), fn_1_29AC);
    lbl_1_bss_4530[0] = fn_1_A0(10, 8, fn_1_3C38);
    lbl_1_bss_4C = 1;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_50[i] = fn_1_A0(30, sizeof(M714PLAYER), fn_1_5AF4);
        lbl_1_bss_50[i]->no = i;
    }
    for (i = 0; i < 4; i++) {
        lbl_1_bss_38[i] = fn_1_A0(20, sizeof(M714KART), fn_1_9E20);
        lbl_1_bss_38[i]->no = i;
    }
    lbl_1_data_7F4 = GWMgRecordGet(3);
    Hu3DReflectNoSet(4);
    lbl_1_bss_48 = -1;
    fn_1_140(obj, fn_1_B04);
}

void fn_1_B04(OMOBJ *obj)
{
    M714CTL *ctl = obj->data;

    if (MgSeqModeGet() == MGSEQ_MODE_FADEIN) {
        if (!_CheckFlag(0x30002)) {
            lbl_1_bss_8 = MgTimerCreate(1);
            MgTimerParamSet(lbl_1_bss_8, 0, 0x4650, lbl_1_data_7F4);
            MgTimerPosSet(lbl_1_bss_8, 292.0f, 74.0f);
            MgTimerRecordDispOn(lbl_1_bss_8);
        } else {
            lbl_1_bss_8 = MgTimerCreate(2);
            MgTimerParamSet(lbl_1_bss_8, 0, 0x4650, 0);
            MgTimerPosSet(lbl_1_bss_8, 292.0f, 62.0f);
            MgTimerRecordDispOn(lbl_1_bss_8);
        }
        fn_1_140(obj, fn_1_C44);
        return;
    }
}

/* Finish time of a kart in the solo variant (frames). */
static inline s32 fn_1_TimeGet(s32 no)
{
    return lbl_1_bss_38[no]->unk94;
}

/* Race manager: builds the HUD on the first frame, runs the lap/finish rules and picks the winner. */
void fn_1_C44(OMOBJ *obj)
{
    ANIMDATA *anim2;
    ANIMDATA *anim1;
    M714CTL *ctl = obj->data;
    s32 i;
    s32 j;
    s32 n;

    if (_CheckFlag(0x30002)) {
        for (i = 0; i < 4; i++) {
            if (lbl_1_bss_38[i]->mode == 1 && lbl_1_bss_38[i]->unk92 > 0) {
                lbl_1_bss_38[i]->unk92--;
            }
        }
    }
    if (MgSeqModeGet() == MGSEQ_MODE_MAIN) {
        if (lbl_1_bss_14 == 0) {
            MgSeqModeChangeOff();
            lbl_1_bss_14 = 1;
            for (i = 0; i < 4; i++) {
                s32 sizeX = 0x98;
                s32 boxPos[4][2] = { { 94, 59 }, { 482, 59 }, { 94, 421 }, { 482, 421 } };
                s32 grpPos[4][2] = { { 74, 58 }, { 462, 58 }, { 74, 420 }, { 462, 420 } };
                s32 tmrPos[4][2] = { { 122, 66 }, { 510, 66 }, { 122, 428 }, { 510, 428 } };
                u8 charNo = lbl_1_bss_50[i]->charNo;
                HUSPRID spr;

                lbl_1_data_7DC[i] = MgScoreBoxCreateCharMulti(sizeX, 0x30, 1, &charNo);
                MgScoreBoxPosSet(lbl_1_data_7DC[i], boxPos[i][0], boxPos[i][1]);
                MgScoreBoxColorSet(lbl_1_data_7DC[i], lbl_1_rodata_20[i][0], lbl_1_rodata_20[i][1], lbl_1_rodata_20[i][2]);
                anim1 = HuSprAnimRead(HuDataSelHeapReadNum(0xBA000E, HU_MEMNUM_OVL, HEAP_DATA));
                anim2 = HuSprAnimRead(HuDataSelHeapReadNum(0xBA000F, HU_MEMNUM_OVL, HEAP_DATA));
                lbl_1_bss_4528[i] = HuSprGrpCreate(10);
                for (j = 0; j < 5; j++) {
                    spr = HuSprCreate(anim1, 0x30, 0);
                    HuSprGrpMemberSet(lbl_1_bss_4528[i], j, spr);
                    HuSprPosSet(lbl_1_bss_4528[i], j, 20.0f * j, 0.0f);
                    spr = HuSprCreate(anim2, 0x31, 0);
                    HuSprGrpMemberSet(lbl_1_bss_4528[i], j + 5, spr);
                    HuSprPosSet(lbl_1_bss_4528[i], j + 5, 20.0f * j, 0.0f);
                }
                HuSprGrpPosSet(lbl_1_bss_4528[i], grpPos[i][0], grpPos[i][1]);
                HuSprGrpDrawNoSet(lbl_1_bss_4528[i], 0);
                HuSprGrpAttrSet(lbl_1_bss_4528[i], 4);
                if (_CheckFlag(0x30002)) {
                    lbl_1_data_7E4[i] = MgTimerCreate(2);
                    MgTimerParamSet(lbl_1_data_7E4[i], 0, 0x1518, 0);
                    MgTimerPosSet(lbl_1_data_7E4[i], tmrPos[i][0], tmrPos[i][1]);
                    MgTimerModeOnSet(lbl_1_data_7E4[i], 2);
                    MgScoreBoxDispSet(lbl_1_data_7E4[i]->boxId, 0);
                    lbl_1_data_7E4[i]->boxDispF = 0;
                    MgTimerRecordDispOff(lbl_1_data_7E4[i]);
                }
            }
            MgTimerModeOnSet(lbl_1_bss_8, 0);
        } else {
            if (!_CheckFlag(0x30002)) {
                for (i = 0; i < 4; i++) {
                    HuSprGrpAttrReset(lbl_1_bss_4528[i], 4);
                    fn_1_758(i);
                }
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
            } else {
                for (i = 0; i < 4; i++) {
                    if (lbl_1_bss_38[i]->unk92 > 0) {
                        HuSprGrpAttrReset(lbl_1_bss_4528[i], 4);
                        fn_1_758(i);
                        MgTimerRecordDispOff(lbl_1_data_7E4[i]);
                    } else {
                        HuSprGrpAttrSet(lbl_1_bss_4528[i], 4);
                        MgTimerRecordDispOn(lbl_1_data_7E4[i]);
                    }
                }
            }
            if (!_CheckFlag(0x30002)) {
                if (lbl_1_bss_38[0]->count >= 5 || lbl_1_bss_38[1]->count >= 5 || lbl_1_bss_38[2]->count >= 5
                    || lbl_1_bss_38[3]->count >= 5) {
                    for (i = 0; i < 4; i++) {
                        n = 0;
                        if (lbl_1_bss_38[i]->count >= 5) {
                            lbl_1_bss_48 = i;
                            n = 1;
                            for (j = i + 1; j < 4; j++) {
                                if (lbl_1_bss_38[j]->count >= 5) {
                                    n++;
                                }
                            }
                        }
                        if (n == 1) {
                            break;
                        }
                        if (n > 1) {
                            n = frandmod(n);
                            if (n == 0) {
                                break;
                            }
                            for (j = i + 1; j < 4; j++) {
                                if (lbl_1_bss_38[j]->count >= 5) {
                                    n--;
                                }
                                if (n == 0) {
                                    lbl_1_bss_48 = j;
                                    break;
                                }
                            }
                            break;
                        }
                    }
                    if (MgTimerValueGet(lbl_1_bss_8) < lbl_1_data_7F4
                        && GwPlayerConf[lbl_1_bss_38[lbl_1_bss_48]->player].iscom == 0 && !_CheckFlag(0x10010)) {
                        lbl_1_bss_10 = 1;
                        lbl_1_data_7F4 = MgTimerValueGet(lbl_1_bss_8);
                        MgSeqRecordSet(lbl_1_data_7F4);
                    }
                    MgTimerModeOffSet(lbl_1_bss_8);
                    MgSeqModeNext();
                }
            } else {
                s32 done = 0;

                for (i = 0; i < 4; i++) {
                    if (lbl_1_bss_38[i]->mode == 0) {
                        if (lbl_1_bss_38[i]->count >= 5) {
                            lbl_1_bss_38[i]->mode = 1;
                            if (lbl_1_data_7E4[i]->stopF == 0) {
                                lbl_1_data_7E4[i]->stopF = 1;
                                lbl_1_data_7E4[i]->mode = 1;
                            }
                            lbl_1_bss_38[i]->unk94 = MgTimerValueGet(lbl_1_data_7E4[i]);
                        } else if (MgTimerValueGet(lbl_1_bss_8) == 0x1518) {
                            lbl_1_bss_38[i]->mode = 1;
                            lbl_1_bss_38[i]->unk94 = 0x1518;
                            if (lbl_1_data_7E4[i]->stopF == 0) {
                                lbl_1_data_7E4[i]->stopF = 1;
                                lbl_1_data_7E4[i]->mode = 1;
                            }
                        }
                    }
                    done += lbl_1_bss_38[i]->mode;
                }
                if (done == 4) {
                    MgTimerModeOffSet(lbl_1_bss_8);
                    MgSeqModeNext();
                }
            }
        }
    }
    if (MgSeqModeGet() == MGSEQ_MODE_FINISH) {
        if (!_CheckFlag(0x30002)) {
            for (i = 0; i < 4; i++) {
                HuSprGrpAttrReset(lbl_1_bss_4528[i], 4);
                fn_1_758(i);
            }
            if (MgSeqFrameNoGet() == 0) {
                s32 win[4] = { -1, -1, -1, -1 };
                s32 p;
                s32 winNum = 0;

                if (lbl_1_bss_C != NULL && lbl_1_bss_C->stopF == 0) {
                    lbl_1_bss_C->stopF = 1;
                    lbl_1_bss_C->mode = 1;
                }
                for (p = 0; p < 4; p++) {
                    if ((s16)lbl_1_bss_48 == lbl_1_bss_50[p]->no) {
                        lbl_1_bss_50[p]->win = 1;
                        win[winNum] = lbl_1_bss_50[p]->mg->charNo;
                        winNum++;
                        if (!_CheckFlag(0x10010)) {
                            GwPlayer[p].mgCoinBonus = 10;
                        }
                    }
                }
                MgSeqWinSet(win[0], win[1], win[2], win[3]);
                MgTimerModeOffSet(lbl_1_bss_8);
            }
        } else {
            for (i = 0; i < 4; i++) {
                if (lbl_1_bss_38[i]->unk92 > 0) {
                    HuSprGrpAttrReset(lbl_1_bss_4528[i], 4);
                    fn_1_758(i);
                } else {
                    HuSprGrpAttrSet(lbl_1_bss_4528[i], 4);
                    MgTimerRecordDispOn(lbl_1_data_7E4[i]);
                }
            }
        }
    }
    if (MgSeqModeGet() == MGSEQ_MODE_PREWIN) {
        if (!_CheckFlag(0x30002)) {
            ctl->frame = 0;
            fn_1_140(obj, fn_1_2434);
        } else {
            for (i = 0; i < 4; i++) {
                GwPlayer[i].mgScore = fn_1_TimeGet(i);
            }
            MgSeqModeSet(9);
        }
    }
}

void fn_1_2434(OMOBJ *obj)
{
    M714CTL *ctl = obj->data;
    s32 i;

    ctl->frame++;
    if (ctl->frame > 60 && lbl_1_bss_10 != 0) {
        MgTimerRecordSet(lbl_1_bss_8, -1);
    }
    if (ctl->frame == 60) {
        for (i = 0; i < 4; i++) {
            MgScoreBoxDispSet(lbl_1_data_7DC[i], 0);
            HuSprGrpAttrSet(lbl_1_bss_4528[i], 4);
        }
    }
    if (MgSeqModeGet() == MGSEQ_MODE_PREWIN) {
        if (lbl_1_bss_48 == -1) {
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
    MgSeqModeGet() == MGSEQ_MODE_WINNER;
    MgSeqModeGet() == MGSEQ_MODE_CLOSE;
}

/* Places the camera 500 units behind/above a point, offset by a vector. */
void fn_1_259C(M714CAM *cam, Vec *pos, f32 ang, Vec *offs)
{
    cam->target.x = pos->x;
    cam->target.y = pos->y;
    cam->target.z = pos->z;
    cam->eye.x = offs->x + (cam->target.x - 500.0 * cos(ang));
    cam->eye.y = 500.0f + cam->target.y;
    cam->eye.z = offs->z + (cam->target.z + 500.0 * sin(ang));
    Hu3DCameraPosSetV(1, &cam->eye, &lbl_1_data_804, &cam->target);
}

/* Frames all four players: eye and target from the player X/Z extents. */
void fn_1_2698(Vec *eye, Vec *target)
{
    f32 maxX = 0.0f;
    f32 minX = 0.0f;
    f32 maxZ = 0.0f;
    f32 minZ = 0.0f;
    f32 dist;
    f32 shift;
    Vec pos;
    Vec ext;
    s16 i;

    for (i = 0; i < 4; i++) {
        MgActorPosGet(lbl_1_bss_38[i]->actor, &pos);
        if (pos.x > maxX) {
            maxX = pos.x;
        }
        if (pos.x < minX) {
            minX = pos.x;
        }
        if (pos.z > maxZ) {
            maxZ = pos.z;
        }
        if (pos.z < minZ) {
            minZ = pos.z;
        }
    }
    if (maxX > 2040.0f) {
        maxX = 2040.0f;
    }
    if (minX < -1980.0f) {
        minX = -1980.0f;
    }
    target->x = (maxX + minX) / 2.0f;
    target->y = 0.0f;
    target->z = (maxZ + minZ) / 2.0f;
    ext.x = maxX - minX;
    ext.y = 0.0f;
    ext.z = 3100.0f;
    dist = ext.x;
    ext.z *= 0.9f;
    if (ext.z > dist) {
        dist = ext.z;
    }
    if (dist < 1500.0f) {
        dist = 1500.0f;
    }
    dist += 1125.0f;
    target->y += 100.0f;
    if (ext.x > ext.z) {
        shift = 0.1f * (ext.x - ext.z);
    }
    target->z -= shift;
    target->z += 200.0f;
    target->z = 300.0f;
    eye->x = target->x;
    eye->y = target->y + dist * cos(0.5235987755982988);
    eye->z = target->z + dist * sin(0.5235987755982988);
}

void fn_1_29AC(OMOBJ *obj)
{
    M714CAM *cam = obj->data;

    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 45.0f, 20.0f, 15000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    cam->target.x = lbl_1_data_810.x;
    cam->target.y = lbl_1_data_810.y;
    cam->target.z = lbl_1_data_810.z;
    cam->eye.x = lbl_1_data_81C[0].x;
    cam->eye.y = lbl_1_data_81C[0].y;
    cam->eye.z = lbl_1_data_81C[0].z;
    Hu3DCameraPosSetV(1, &cam->eye, &lbl_1_data_804, &cam->target);
    cam->unk3C = 0;
    cam->unk3E = 1;
    cam->unk40 = 2;
    cam->timer = 0;
    fn_1_140(obj, fn_1_2B18);
}

void fn_1_2B18(OMOBJ *obj)
{
    M714CAM *cam = obj->data;

    cam->timer++;
    if (cam->timer <= 10) {
        MgSeqModeChangeOff();
    }
    if (lbl_1_bss_38[3]->state == 2) {
        cam->timer = 0;
        fn_1_140(obj, fn_1_2B9C);
        return;
    }
}

/* Camera pulls from the intro shot to the players' framing over 60 frames. */
void fn_1_2B9C(OMOBJ *obj)
{
    M714CAM *cam = obj->data;
    f32 t;
    Vec eye;
    Vec tgt;

    t = (f32)cam->timer / 60.0f;
    fn_1_2698(&eye, &tgt);
    cam->target.x = lbl_1_data_810.x + t * (tgt.x - lbl_1_data_810.x);
    cam->target.y = lbl_1_data_810.y + t * (tgt.y - lbl_1_data_810.y);
    cam->target.z = lbl_1_data_810.z + t * (tgt.z - lbl_1_data_810.z);
    cam->eye.x = lbl_1_data_81C[0].x + t * (eye.x - lbl_1_data_81C[0].x);
    cam->eye.y = lbl_1_data_81C[0].y + t * (eye.y - lbl_1_data_81C[0].y);
    cam->eye.z = lbl_1_data_81C[0].z + t * (eye.z - lbl_1_data_81C[0].z);
    Hu3DCameraPosSetV(1, &cam->eye, &lbl_1_data_804, &cam->target);
    cam->center[0] = tgt.x;
    cam->center[1] = tgt.z;
    cam->timer++;
    if (cam->timer > 60) {
        cam->timer = 0;
        MgSeqModeNext();
        fn_1_140(obj, fn_1_2D8C);
        return;
    }
}

void fn_1_2D8C(OMOBJ *obj)
{
    M714CAM *cam = obj->data;
    Vec eye;
    Vec tgt;

    fn_1_2698(&eye, &tgt);
    Hu3DCameraPosSetV(1, &eye, &lbl_1_data_804, &tgt);
    cam->center[0] = tgt.x;
    cam->center[1] = tgt.z;
    if (MgSeqModeGet() == MGSEQ_MODE_MAIN) {
        M714CAM *c2 = obj->data;
        Hu3DMotionShiftSet(lbl_1_bss_4546[0], lbl_1_bss_4538, 0.0f, 4.0f, 0);
        fn_1_140(obj, fn_1_2E58);
        return;
    }
}

void fn_1_2E58(OMOBJ *obj)
{
    M714CAM *cam = obj->data;
    Vec eye;
    Vec tgt;

    if (cam->unk3C == 0) {
        fn_1_2698(&eye, &tgt);
        Hu3DCameraPosSetV(1, &eye, &lbl_1_data_804, &tgt);
    }
    if (MgSeqModeGet() == MGSEQ_MODE_FINISH && lbl_1_bss_48 != -1) {
        lbl_1_bss_60 = 1;
        cam->timer = 0;
        fn_1_140(obj, fn_1_2F6C);
    } else if (MgSeqModeGet() == MGSEQ_MODE_MAIN) {
        if (Hu3DMotionEndCheck(lbl_1_bss_4546[0])) {
            Hu3DMotionShiftSet(lbl_1_bss_4546[0], lbl_1_bss_453C, 0.0f, 4.0f, 0x40000001);
        }
    }
}

void fn_1_2F6C(OMOBJ *obj)
{
    M714CAM *cam = obj->data;

    if (MgSeqModeGet() == MGSEQ_MODE_PREWIN) {
        cam->timer = 0;
        fn_1_140(obj, fn_1_2FC8);
        return;
    }
}

/* Result camera: wipes out, cuts to the winner shot with a shadow camera, wipes in. */
void fn_1_2FC8(OMOBJ *obj)
{
    M714CAM *cam = obj->data;
    Vec tgt;
    Vec pos;
    Vec up;

    if (cam->timer == 0) {
        WipeCreate(2, 0, 60);
    } else if (cam->timer == 60) {
        cam->target.x = lbl_1_data_834.x;
        cam->target.y = lbl_1_data_834.y;
        cam->target.z = lbl_1_data_834.z;
        cam->eye.x = cam->target.x + lbl_1_data_840.x;
        cam->eye.y = cam->target.y + lbl_1_data_840.y;
        cam->eye.z = cam->target.z + lbl_1_data_840.z;
        Hu3DCameraPosSetV(1, &cam->eye, &lbl_1_data_804, &cam->target);
        Hu3DShadowMultiCreate(30.0f, 20.0f, 5000.0f, 1);
        Hu3DShadowMultiColSet(0, 0, 0, 1);
        Hu3DShadowMultiTPLvlSet(0.5f, 1);
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        tgt.x = lbl_1_data_834.x;
        tgt.y = lbl_1_data_834.y;
        tgt.z = lbl_1_data_834.z;
        pos.x = tgt.x - 100.0f;
        pos.y = 3000.0f + tgt.y;
        pos.z = tgt.z;
        Hu3DShadowMultiPosSet(&pos, &up, &tgt, 1);
        WipeCreate(1, 5, 60);
    }
    cam->timer++;
}

/* Kart-kart bump: sound, rumble, and a turn away from the other kart. */
void fn_1_31D4(s32 a, s32 b)
{
    f32 ax;
    f32 az;
    f32 bx;
    f32 bz;
    f32 d2;
    f32 angA;
    f32 angB;
    f32 diff;
    Vec pa;
    Vec pb;

    ax = lbl_1_bss_38[a]->aim.x;
    az = lbl_1_bss_38[a]->aim.z;
    bx = lbl_1_bss_38[b]->aim.x;
    bz = lbl_1_bss_38[b]->aim.z;
    d2 = (bx - ax) * (bx - ax) + (bz - az) * (bz - az);
    if (d2 > 36.0f) {
        if (MgSeqModeGet() == MGSEQ_MODE_MAIN) {
            if (lbl_1_bss_48DA[a] == 0) {
                fn_1_3D4(1, &lbl_1_bss_38[a]->pos, 0x573);
                lbl_1_bss_48DA[a] = 30;
            }
            if (lbl_1_bss_38[a]->vibWait == 0) {
                omVibrate(lbl_1_bss_38[a]->player, 8.0f + sqrtf(d2) / 16.0f, 7, 3);
                lbl_1_bss_38[a]->vibWait = 45;
            }
            if (lbl_1_bss_38[b]->vibWait == 0) {
                omVibrate(lbl_1_bss_38[b]->player, 8.0f + sqrtf(d2) / 16.0f, 7, 3);
                lbl_1_bss_38[b]->vibWait = 45;
            }
        }
        pa = lbl_1_bss_38[a]->pos;
        pb = lbl_1_bss_38[b]->pos;
        angA = atan2f(pb.z - pa.z, pb.x - pa.x);
        angB = atan2f(bz - az, bx - ax);
        diff = fn_1_380(angB - angA);
        if (diff > 0.0f) {
            lbl_1_bss_38[a]->rot += 0.061086523819801536;
        } else {
            lbl_1_bss_38[a]->rot -= 0.061086523819801536;
        }
        lbl_1_bss_38[a]->aim.x = 0.45f * ax + 0.55f * bx;
        lbl_1_bss_38[a]->aim.z = 0.45f * az + 0.55f * bz;
    }
}

void fn_1_3980(void)
{
    s32 i;
    s32 j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            lbl_1_bss_18[i][j] = 0;
        }
    }
}

/* Marks karts whose bodies overlap, then resolves each touching pair. */
void fn_1_39E4(void)
{
    s32 i;
    s32 j;
    f32 dy;
    f32 dx;
    f32 dz;

    fn_1_3980();
    for (i = 0; i < 3; i++) {
        for (j = i + 1; j < 4; j++) {
            dy = lbl_1_bss_38[i]->pos.y - lbl_1_bss_38[j]->pos.y;
            if (dy > -100.0f && dy < 100.0f) {
                dx = lbl_1_bss_38[i]->pos.x - lbl_1_bss_38[j]->pos.x;
                dz = lbl_1_bss_38[i]->pos.z - lbl_1_bss_38[j]->pos.z;
                if (dx * dx + dz * dz < 25600.0f) {
                    lbl_1_bss_18[i][j] = lbl_1_bss_18[j][i] = 1;
                }
            }
        }
    }
    for (i = 0; i < 3; i++) {
        for (j = i + 1; j < 4; j++) {
            if (lbl_1_bss_18[i][j] != 0) {
                fn_1_31D4(i, j);
            }
        }
    }
}

/* Stage setup: course models, the null-linked decorations and the goal gate. */
void fn_1_3C38(OMOBJ *obj)
{
    M714SYS *sys = obj->data;
    s32 i;
    f32 maxTime;
    Vec pos;
    Vec rot;
    COL_ATTRPARAM param;
    Mtx mtx;
    s16 id[100];

    frandom(OSGetTick());
    sys->stage = omAddObjEx(lbl_1_bss_4, 0x7FDA, 4, 0, -1, NULL);
    for (i = 0; i < 4; i++) {
        sys->stage->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_rodata_6C[i], HU_MEMNUM_OVL, HEAP_DATA));
    }
    Hu3DModelAttrSet(sys->stage->mdlId[1], 1);
    Hu3DModelAttrSet(sys->stage->mdlId[2], 1);
    Hu3DModelAttrSet(sys->stage->mdlId[3], 1);
    id[0] = sys->stage->mdlId[1];
    MgActorColMapInit(id, 1, 8);
    MgActorColMapAttrParamGet(&param, 0x101);
    param.type = 1;
    param.speed = 1.0f;
    param.yDeviate = 0.0f;
    param.maxDot = 0.0f;
    param.attr = 0;
    MgActorColMapAttrParamSet(&param, 0x101);
    MgActorColMapMaskSet(1, 1);
    lbl_1_bss_455E[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x5D000B, HU_MEMNUM_OVL, HEAP_DATA));
    lbl_1_bss_4548[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x5D001D, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelScaleSet(lbl_1_bss_4548[0], 0.8f, 1.0f, 0.8f);
    lbl_1_bss_4540 = Hu3DJointMotion(lbl_1_bss_455E[0], HuDataSelHeapReadNum(0x5D000C, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DMotionSet(lbl_1_bss_455E[0], lbl_1_bss_4540);
    maxTime = Hu3DMotionMaxTimeGet(lbl_1_bss_455E[0]);
    Hu3DMotionTimeSet(lbl_1_bss_455E[0], maxTime * frandf());
    Hu3DModelAttrSet(lbl_1_bss_455E[0], 0x40000001);
    Hu3DModelObjMtxGet(sys->stage->mdlId[0], lbl_1_data_710[0], mtx);
    Hu3DMtxTransGet(mtx, &pos);
    Hu3DMtxRotGet(mtx, &rot);
    Hu3DModelPosSetV(lbl_1_bss_455E[0], &pos);
    Hu3DModelRotSetV(lbl_1_bss_455E[0], &rot);
    Hu3DModelCameraSet(lbl_1_bss_455E[0], 1);
    pos.y += 10.0f;
    Hu3DModelPosSetV(lbl_1_bss_4548[0], &pos);
    Hu3DModelLayerSet(lbl_1_bss_4548[0], 1);
    Hu3DModelCameraSet(lbl_1_bss_4548[0], 1);
    for (i = 1; i < 11; i++) {
        lbl_1_bss_455E[i] = Hu3DModelLink(lbl_1_bss_455E[0]);
        lbl_1_bss_4548[i] = Hu3DModelLink(lbl_1_bss_4548[0]);
        Hu3DModelScaleSet(lbl_1_bss_4548[i], 0.8f, 1.0f, 0.8f);
        Hu3DModelObjMtxGet(sys->stage->mdlId[0], lbl_1_data_710[i], mtx);
        Hu3DMtxTransGet(mtx, &pos);
        Hu3DMtxRotGet(mtx, &rot);
        Hu3DModelPosSetV(lbl_1_bss_455E[i], &pos);
        Hu3DModelRotSetV(lbl_1_bss_455E[i], &rot);
        Hu3DModelCameraSet(lbl_1_bss_455E[i], 1);
        Hu3DMotionTimeSet(lbl_1_bss_455E[i], maxTime * frandf());
        pos.y += 10.0f;
        Hu3DModelPosSetV(lbl_1_bss_4548[i], &pos);
        Hu3DModelLayerSet(lbl_1_bss_4548[i], 1);
        Hu3DModelCameraSet(lbl_1_bss_4548[i], 1);
    }
    lbl_1_bss_4546[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x5D000D, HU_MEMNUM_OVL, HEAP_DATA));
    lbl_1_bss_4544 = Hu3DModelCreate(HuDataSelHeapReadNum(0x5D001D, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelScaleSet(lbl_1_bss_4544, 1.0f, 1.0f, 1.0f);
    lbl_1_bss_453C = Hu3DJointMotion(lbl_1_bss_4546[0], HuDataSelHeapReadNum(0x5D0010, HU_MEMNUM_OVL, HEAP_DATA));
    lbl_1_bss_4538 = Hu3DJointMotion(lbl_1_bss_4546[0], HuDataSelHeapReadNum(0x5D000E, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DMotionSet(lbl_1_bss_4546[0], lbl_1_bss_453C);
    Hu3DModelAttrSet(lbl_1_bss_4546[0], 0x40000001);
    Hu3DModelObjMtxGet(sys->stage->mdlId[0], lbl_1_data_754[0], mtx);
    Hu3DMtxTransGet(mtx, &pos);
    Hu3DMtxRotGet(mtx, &rot);
    Hu3DModelPosSetV(lbl_1_bss_4546[0], &pos);
    Hu3DModelRotSetV(lbl_1_bss_4546[0], &rot);
    Hu3DModelCameraSet(lbl_1_bss_4546[0], 1);
    pos.y += 10.0f;
    Hu3DModelPosSetV(lbl_1_bss_4544, &pos);
    Hu3DModelLayerSet(lbl_1_bss_4544, 1);
    Hu3DModelCameraSet(lbl_1_bss_4544, 1);
    sys->timer = 0;
    fn_1_140(obj, fn_1_4358);
}

#pragma dont_inline on
void fn_1_4358(OMOBJ *obj)
{
    M714SYS *sys = obj->data;

    fn_1_39E4();
    MgSeqModeGet() == MGSEQ_MODE_MAIN;
    if (MgSeqModeGet() == MGSEQ_MODE_PREWIN) {
        sys->timer = 0;
        fn_1_140(obj, fn_1_4E30);
    } else {
        sys->timer++;
    }
}

/* Creates the falling snow models (bss_68). */
void fn_1_43D8(void)
{
    s32 i;

    for (i = 0; i < 10; i++) {
        lbl_1_bss_68[i].mdl = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_rodata_1DC[i], HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelScaleSet(lbl_1_bss_68[i].mdl, 0.75f, 1.0f, 0.75f);
    }
    for (; i < 400; i++) {
        lbl_1_bss_68[i].mdl = Hu3DModelLink(lbl_1_bss_68[i % 10].mdl);
        Hu3DModelScaleSet(lbl_1_bss_68[i].mdl, 0.75f, 1.0f, 0.75f);
    }
    for (i = 0; i < 400; i++) {
        lbl_1_bss_68[i].pos.x = 320.0f * (frandf() - 0.5f);
        lbl_1_bss_68[i].pos.z = -150.0f + 300.0f * (frandf() - 0.5f);
        lbl_1_bss_68[i].pos.y = 90.0f + 2410.0f * frandf();
        lbl_1_bss_68[i].pos.y += 400.0f;
        lbl_1_bss_68[i].rot.x = 360.0f * frandf();
        lbl_1_bss_68[i].rot.y = 360.0f * frandf();
        lbl_1_bss_68[i].rot.z = 360.0f * frandf();
        lbl_1_bss_68[i].vel.x = lbl_1_bss_68[i].vel.z = 0.0f;
        lbl_1_bss_68[i].vel.y = 0.9f;
        lbl_1_bss_68[i].landed = 0;
        Hu3DModelCameraSet(lbl_1_bss_68[i].mdl, 1);
    }
}

/* Moves the snow; a flake that reaches the ground stops there. */
void fn_1_4710(void)
{
    s32 i;

    for (i = 0; i < 400; i++) {
        if (lbl_1_bss_68[i].landed == 0) {
            if (lbl_1_bss_68[i].pos.y < 400.0f) {
                lbl_1_bss_68[i].vel.x += 0.5f * (frandf() - 0.5f);
                if (lbl_1_bss_68[i].vel.x < -lbl_1_bss_68[i].vel.y) {
                    lbl_1_bss_68[i].vel.x = -lbl_1_bss_68[i].vel.y;
                } else if (lbl_1_bss_68[i].vel.x > lbl_1_bss_68[i].vel.y) {
                    lbl_1_bss_68[i].vel.x = lbl_1_bss_68[i].vel.y;
                }
                lbl_1_bss_68[i].vel.z += 0.5f * (frandf() - 0.5f);
                if (lbl_1_bss_68[i].vel.z < -0.9f) {
                    lbl_1_bss_68[i].vel.z = -0.9f;
                } else if (lbl_1_bss_68[i].vel.z > 0.9f) {
                    lbl_1_bss_68[i].vel.z = 0.9f;
                }
            }
            if (lbl_1_bss_68[i].pos.y < 2500.0f && lbl_1_bss_68[i].pos.y > 90.0f) {
                lbl_1_bss_68[i].vel.y += 0.01f;
            }
            if (lbl_1_bss_68[i].pos.y < 400.0f) {
                lbl_1_bss_68[i].pos.x += lbl_1_bss_68[i].vel.x;
            }
            lbl_1_bss_68[i].pos.y -= 0.9f + lbl_1_bss_68[i].vel.y;
            if (lbl_1_bss_68[i].pos.y < 400.0f) {
                if (lbl_1_bss_68[i].pos.y > 90.0f) {
                    lbl_1_bss_68[i].pos.z += lbl_1_bss_68[i].vel.z;
                } else {
                    lbl_1_bss_68[i].pos.z += 2.0f;
                }
            }
            lbl_1_bss_68[i].rot.x += 0.05f * (5.0f + 110.0f * frandf());
            if (lbl_1_bss_68[i].rot.x > 180.0f) {
                lbl_1_bss_68[i].rot.x -= 360.0f;
            }
            lbl_1_bss_68[i].rot.y += 0.1f * (5.0f + 110.0f * frandf());
            if (lbl_1_bss_68[i].rot.y > 180.0f) {
                lbl_1_bss_68[i].rot.y -= 360.0f;
            }
            if (lbl_1_bss_68[i].pos.z <= -50.0f && lbl_1_bss_68[i].pos.y <= 90.0f) {
                lbl_1_bss_68[i].pos.y = 100.0f;
                lbl_1_bss_68[i].rot.x = lbl_1_bss_68[i].rot.y = lbl_1_bss_68[i].rot.z = 0.0f;
                lbl_1_bss_68[i].landed = 1;
            }
            if (lbl_1_bss_68[i].pos.y <= 0.0f) {
                lbl_1_bss_68[i].pos.y = 10.0f;
                lbl_1_bss_68[i].rot.x = lbl_1_bss_68[i].rot.y = lbl_1_bss_68[i].rot.z = 0.0f;
                lbl_1_bss_68[i].landed = 1;
            }
        }
        Hu3DModelPosSetV(lbl_1_bss_68[i].mdl, &lbl_1_bss_68[i].pos);
        Hu3DModelRotSetV(lbl_1_bss_68[i].mdl, &lbl_1_bss_68[i].rot);
    }
}

#pragma dont_inline reset

/* Result scene: after one second the winner and the other karts are placed on the podium nulls. */
void fn_1_4E30(OMOBJ *obj)
{
    M714SYS *sys = obj->data;
    Vec pos;
    Vec rot;
    Mtx mtx;
    HU3D_MODEL *m;
    s32 i;
    s32 j;
    s32 k;

    fn_1_39E4();
    sys->timer++;
    if (sys->timer == 60 && lbl_1_bss_48 != -1) {
        Hu3DModelKill(lbl_1_bss_4546[0]);
    }
    if (sys->timer >= 60 && sys->timer <= 60 && lbl_1_bss_48 != -1) {
        for (i = 0; i < 1; i++) {
            lbl_1_bss_4546[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0x5D000D, HU_MEMNUM_OVL, HEAP_DATA));
            lbl_1_bss_453C = Hu3DJointMotion(lbl_1_bss_4546[i], HuDataSelHeapReadNum(0x5D0010, HU_MEMNUM_OVL, HEAP_DATA));
            Hu3DMotionSet(lbl_1_bss_4546[i], lbl_1_bss_453C);
            Hu3DModelAttrSet(lbl_1_bss_4546[i], 0x40000001);
        }
    }
    if (sys->timer == 60 && lbl_1_bss_48 != -1) {
        for (k = 0; k < 10; k++) {
            lbl_1_bss_68[k].mdl = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_rodata_1DC[k], HU_MEMNUM_OVL, HEAP_DATA));
            Hu3DModelScaleSet(lbl_1_bss_68[k].mdl, 0.75f, 1.0f, 0.75f);
        }
        for (; k < 400; k++) {
            lbl_1_bss_68[k].mdl = Hu3DModelLink(lbl_1_bss_68[k % 10].mdl);
            Hu3DModelScaleSet(lbl_1_bss_68[k].mdl, 0.75f, 1.0f, 0.75f);
        }
        for (k = 0; k < 400; k++) {
            lbl_1_bss_68[k].pos.x = 320.0f * (frandf() - 0.5f);
            lbl_1_bss_68[k].pos.z = -150.0f + 300.0f * (frandf() - 0.5f);
            lbl_1_bss_68[k].pos.y = 90.0f + 2410.0f * frandf();
            lbl_1_bss_68[k].pos.y += 400.0f;
            lbl_1_bss_68[k].rot.x = 360.0f * frandf();
            lbl_1_bss_68[k].rot.y = 360.0f * frandf();
            lbl_1_bss_68[k].rot.z = 360.0f * frandf();
            lbl_1_bss_68[k].vel.x = lbl_1_bss_68[k].vel.z = 0.0f;
            lbl_1_bss_68[k].vel.y = 0.9f;
            lbl_1_bss_68[k].landed = 0;
            Hu3DModelCameraSet(lbl_1_bss_68[k].mdl, 1);
        }
        Hu3DModelShadowMapSet(sys->stage->mdlId[3]);
        if (lbl_1_bss_10 != 0) {
            GWMgRecordSet(3, lbl_1_data_7F4);
        }
    }
    if (sys->timer == 60 && lbl_1_bss_48 != -1) {
        Hu3DModelAttrSet(sys->stage->mdlId[0], 1);
        Hu3DModelAttrReset(sys->stage->mdlId[3], 1);
        for (i = 0; i < 11; i++) {
            Hu3DModelAttrSet(lbl_1_bss_455E[i], 1);
            Hu3DModelAttrSet(lbl_1_bss_4548[i], 1);
        }
        for (i = 0; i < 5; i++) {
            Hu3DModelObjMtxGet(sys->stage->mdlId[3], lbl_1_data_7B0[i], mtx);
            Hu3DMtxTransGet(mtx, &pos);
            Hu3DMtxRotGet(mtx, &rot);
            Hu3DModelPosSetV(lbl_1_bss_455E[i], &pos);
            Hu3DModelRotSetV(lbl_1_bss_455E[i], &rot);
            Hu3DModelShadowSet(lbl_1_bss_455E[i]);
            Hu3DModelAttrReset(lbl_1_bss_455E[i], 1);
        }
        for (i = 0; i < 1; i++) {
            Hu3DModelObjMtxGet(sys->stage->mdlId[3], lbl_1_data_7D8[i], mtx);
            Hu3DMtxTransGet(mtx, &pos);
            Hu3DMtxRotGet(mtx, &rot);
            Hu3DModelPosSetV(lbl_1_bss_4546[i], &pos);
            Hu3DModelRotSetV(lbl_1_bss_4546[i], &rot);
            Hu3DModelShadowSet(lbl_1_bss_4546[i]);
            Hu3DModelAttrReset(lbl_1_bss_4546[i], 1);
        }
        for (i = 0; i < 4; i++) {
            Hu3DModelAttrSet(lbl_1_bss_38[i]->mdl4, 1);
            Hu3DModelAttrSet(lbl_1_bss_38[i]->mdl6, 1);
            for (j = 0; j < 4; j++) {
                Hu3DModelAttrSet(lbl_1_bss_38[i]->wheel[j], 1);
            }
        }
        Hu3DModelObjMtxGet(sys->stage->mdlId[3], lbl_1_data_158[0], mtx);
        Hu3DMtxTransGet(mtx, &pos);
        Hu3DMtxRotGet(mtx, &rot);
        m = &Hu3DData[lbl_1_bss_50[lbl_1_bss_48]->mg->actor->mdlId];
        mtxRot(m->mtx, 0.0f, 0.0f, 0.0f);
        mtxRotCat(m->mtx, rot.x, rot.y, rot.z);
        Hu3DModelPosSetV(lbl_1_bss_50[lbl_1_bss_48]->mg->actor->mdlId, &pos);
        j = 0;
        for (i = 1; i < 4; i++) {
            if (j == lbl_1_bss_48) {
                j++;
            }
            Hu3DModelObjMtxGet(sys->stage->mdlId[3], lbl_1_data_158[i], mtx);
            Hu3DMtxTransGet(mtx, &pos);
            Hu3DMtxRotGet(mtx, &rot);
            m = &Hu3DData[lbl_1_bss_50[j]->mg->actor->mdlId];
            mtxRot(m->mtx, 0.0f, 0.0f, 0.0f);
            mtxRotCat(m->mtx, rot.x, rot.y, rot.z);
            Hu3DModelPosSetV(lbl_1_bss_50[j]->mg->actor->mdlId, &pos);
            j++;
        }
        Hu3DModelObjMtxGet(sys->stage->mdlId[3], lbl_1_data_178[0], mtx);
        Hu3DMtxTransGet(mtx, &pos);
        Hu3DMtxRotGet(mtx, &rot);
        Hu3DModelPosSetV(lbl_1_bss_38[lbl_1_bss_48]->mdl4, &pos);
        Hu3DModelRotSetV(lbl_1_bss_38[lbl_1_bss_48]->mdl4, &rot);
        Hu3DModelAttrReset(lbl_1_bss_38[lbl_1_bss_48]->mdl4, 1);
        Hu3DModelAttrReset(lbl_1_bss_38[lbl_1_bss_48]->mdl6, 1);
        for (j = 0; j < 4; j++) {
            Hu3DModelAttrReset(lbl_1_bss_38[lbl_1_bss_48]->wheel[j], 1);
        }
    }
    if (sys->timer >= 60 && lbl_1_bss_48 != -1) {
        fn_1_4710();
    }
}

/* Switches the player to a motion if it is not already playing. */
void fn_1_5904(M714PLAYER *p, s32 motion, f32 speed, u32 attr)
{
    if (p->motion != motion) {
        p->motion = motion;
        CharMotionShiftSet(p->charNo, p->mg->omObj->mtnId[motion], 0.0f, speed, attr);
    }
}

/* Eases the lean toward its target and blends the lean motion. */
void fn_1_5980(M714PLAYER *p)
{
    f32 blend;

    if (p->lean > p->leanTgt) {
        if (p->lean > 1.0f + p->leanTgt) {
            p->lean -= 1.0f;
        } else {
            p->lean = p->leanTgt;
        }
        if (p->lean < -7.5f) {
            p->lean = -7.5f;
        }
    } else if (p->lean < p->leanTgt) {
        if (p->lean < p->leanTgt - 1.0f) {
            p->lean += 1.0f;
        } else {
            p->lean = p->leanTgt;
        }
        if (p->lean > 7.5f) {
            p->lean = 7.5f;
        }
    }
    blend = 7.5f - p->lean;
    CharMotionShiftSet(p->charNo, p->mg->omObj->mtnId[1], blend, 0.0f, 0);
}

/* Player setup: character, pad, kart link and the actor. */
void fn_1_5AF4(OMOBJ *obj)
{
    M714PLAYER *p = obj->data;
    MGPLAYERPARAM param = { 0.0f, 0.0f, 0, 0, NULL, 0, 0, NULL };

    p->timer = 0;
    p->charNo = GwPlayerConf[p->no].charNo;
    p->grp = GwPlayerConf[p->no].grp;
    p->padNo = GwPlayerConf[p->no].padNo;
    p->dif = GwPlayerConf[p->no].dif;
    p->win = 0;
    p->slot = p->no;
    lbl_1_bss_38[p->no]->player = p->no;
    param.height = 100.0f;
    param.radius = 50.0f;
    param.param = p->no;
    param.type = 0;
    param.attr = 0;
    param.correctHookParam = 0;
    param.narrowHook = NULL;
    param.correctHook = NULL;
    p->mg = MgPlayerCreate(p->no, &param, 4, 1, 1, lbl_1_data_8AC);
    p->unk18 = 1.0f;
    p->iscom = GwPlayerConf[p->no].iscom;
    p->unk28 = 0;
    p->leanTgt = p->lean = 0.0f;
    MgPlayerComStkOn(p->mg);
    fn_1_5904(p, 0, 1.0f, 0);
    MgPlayerDespawn(p->mg);
    MgActorPosSet(p->mg->actor, &lbl_1_data_84C[p->slot]);
    p->mg->actor->gravity = 0.0f;
    Hu3DModelAttrSet(p->mg->actor->mdlId, 1);
    fn_1_140(obj, fn_1_5D8C);
}

void fn_1_5D8C(OMOBJ *obj)
{
    M714PLAYER *p = obj->data;

    fn_1_A9A8(0, p->no);
    if (MgSeqModeGet() == MGSEQ_MODE_FADEIN) {
        p->timer = 0;
        fn_1_140(obj, fn_1_5DF4);
        return;
    }
}

void fn_1_5DF4(OMOBJ *obj)
{
    M714PLAYER *p = obj->data;

    p->timer++;
    fn_1_5980(p);
    fn_1_A9A8(0, p->no);
    if (MgSeqModeGet() == MGSEQ_MODE_MAIN) {
        p->timer = 0;
        fn_1_140(obj, fn_1_5FB4);
        return;
    }
}

void fn_1_5FB4(OMOBJ *obj)
{
    M714PLAYER *p = obj->data;

    fn_1_5980(p);
    fn_1_A9A8(0, p->no);
    if (MgSeqModeGet() == MGSEQ_MODE_MAIN) {
        fn_1_140(obj, fn_1_6160);
        return;
    }
}

void fn_1_6160(OMOBJ *obj)
{
    M714PLAYER *p = obj->data;

    fn_1_5980(p);
    fn_1_A9A8(0, p->no);
    if (MgSeqModeGet() == MGSEQ_MODE_FINISH) {
        fn_1_140(obj, fn_1_630C);
        return;
    }
}

void fn_1_630C(OMOBJ *obj)
{
    M714PLAYER *p = obj->data;

    fn_1_5980(p);
    fn_1_A9A8(0, p->no);
    if (MgSeqModeGet() == MGSEQ_MODE_PREWIN) {
        p->timer = 0;
        if (lbl_1_bss_48 != -1) {
            fn_1_140(obj, fn_1_64E8);
            return;
        } else {
            fn_1_140(obj, fn_1_6620);
        }
        return;
    }
}

void fn_1_64E8(OMOBJ *obj)
{
    M714PLAYER *p = obj->data;

    if (lbl_1_bss_48 == -1) {
        fn_1_A9A8(0, p->no);
    } else if (MgSeqModeGet() > MGSEQ_MODE_PREWIN
        || (MgSeqModeGet() == MGSEQ_MODE_PREWIN && MgSeqFrameNoGet() >= 60)) {
        if (p->win != 0) {
            fn_1_A9A8(1, p->no);
        }
    } else {
        fn_1_A9A8(0, p->no);
    }
    p->timer++;
    if (p->timer == 60) {
        Hu3DModelShadowSet(p->mg->actor->mdlId);
        fn_1_5904(p, 2, 4.0f, 0);
    }
    if (MgSeqModeGet() == MGSEQ_MODE_WINNER) {
        fn_1_140(obj, fn_1_6660);
        return;
    }
}

void fn_1_6620(OMOBJ *obj)
{
    M714PLAYER *p = obj->data;

    fn_1_A9A8(0, p->no);
}

void fn_1_6660(OMOBJ *obj)
{
    M714PLAYER *p = obj->data;

    if (p->win != 0) {
        fn_1_5904(p, 3, 4.0f, 0);
        fn_1_A9A8(1, p->no);
    } else {
        fn_1_5904(p, 4, 4.0f, 0);
    }
}

/* Picks the road waypoint nearest to a kart and aims two ahead. */
void fn_1_6740(M714KART *k)
{
    f32 d2;
    f32 best = 100000000.0f;
    Vec pos;
    s32 i;

    pos = k->pos;
    for (i = 0; i < lbl_1_bss_48D4; i++) {
        d2 = (lbl_1_bss_467C[i].x - pos.x) * (lbl_1_bss_467C[i].x - pos.x)
            + (lbl_1_bss_467C[i].z - pos.z) * (lbl_1_bss_467C[i].z - pos.z);
        if (d2 < best) {
            best = d2;
            k->wp = i;
        }
    }
    k->wp = (lbl_1_bss_48D4 + k->wp + 2) % lbl_1_bss_48D4;
}

/* Advances the kart's waypoint when it is close, steps back when it is far. */
void fn_1_6878(M714KART *k)
{
    f32 d2;
    Vec pos;

    pos = k->pos;
    d2 = (lbl_1_bss_467C[k->wp].x - pos.x) * (lbl_1_bss_467C[k->wp].x - pos.x)
        + (lbl_1_bss_467C[k->wp].z - pos.z) * (lbl_1_bss_467C[k->wp].z - pos.z);
    if (d2 < 360000.0f) {
        k->wp = (lbl_1_bss_48D4 + k->wp + 1) % lbl_1_bss_48D4;
    } else if (d2 > 1440000.0f) {
        k->wp = (lbl_1_bss_48D4 + k->wp - 1) % lbl_1_bss_48D4;
    }
}

/* Heading toward the kart's current waypoint, blended with the next one. */
void fn_1_69CC(M714KART *k)
{
    f32 ang0;
    f32 ang1;
    f32 diff;
    f32 mix;
    s32 next;

    ang0 = atan2f((lbl_1_bss_467C[k->wp].z - k->pos.z), (lbl_1_bss_467C[k->wp].x - k->pos.x));
    next = (lbl_1_bss_48D4 + k->wp + 1) % lbl_1_bss_48D4;
    ang1 = atan2f((lbl_1_bss_467C[next].z - k->pos.z), (lbl_1_bss_467C[next].x - k->pos.x));
    diff = fn_1_380(ang0 - ang1);
    mix = 0.0f;
    k->aimAng = fn_1_380(ang0 + diff * mix);
}

/* Steering input: COM karts steer toward the waypoint heading, players read the stick. */
f32 fn_1_6C84(M714KART *k, s32 mode)
{
    f32 diff;
    f32 steer;
    f32 rot;

    if (_CheckFlag(0x30002) && k->mode == 1) {
        return 0.0f;
    }
    rot = k->rot;
    diff = fn_1_380(k->aimAng - rot);
    if (diff > 1.5707963267948966 || diff < -1.5707963267948966) {
        steer = 57.29577951308232 * (diff / 2.8f);
        if (steer > 2.5f) {
            steer = 2.5f;
        }
        if (steer < -2.5f) {
            steer = -2.5f;
        }
        return steer;
    }
    switch (mode) {
        case 1:
        case 3:
            rot = k->rot;
            diff = fn_1_380(k->aimAng - rot);
            steer = 57.29577951308232 * (diff / 2.8f);
            if (steer > 1.0f) {
                steer = 1.0f;
            }
            if (steer < -1.0f) {
                steer = -1.0f;
            }
            if (k->speed > 14.0f) {
                if (k->wobbleCnt != 0) {
                    k->wobbleCnt--;
                } else {
                    k->wobble = lbl_1_rodata_3C[lbl_1_bss_50[k->player]->dif] * (0.5f - frandf());
                    k->wobbleCnt = lbl_1_rodata_2C[lbl_1_bss_50[k->player]->dif];
                }
            } else {
                k->wobble = 0.0f;
                k->wobbleCnt = 0;
            }
            if (MgSeqModeGet() == MGSEQ_MODE_MAIN) {
                steer += k->wobble;
            }
            if (steer > 1.0f) {
                steer = 1.0f;
            }
            if (steer < -1.0f) {
                steer = -1.0f;
            }
            return steer;
        case 2:
            rot = k->rot;
            diff = fn_1_380(k->aimAng - rot);
            steer = 57.29577951308232 * (diff / 2.8f);
            if (steer > 1.0f) {
                steer = 1.0f;
            }
            if (steer < -1.0f) {
                steer = -1.0f;
            }
            return steer;
        default:
            return HuPadStkXf[lbl_1_bss_50[k->player]->padNo];
    }
}

/* Is the kart accelerating? COM karts decide from speed, players from the A button. */
s32 fn_1_7184(M714KART *k, s32 mode)
{
    if (_CheckFlag(0x30002) && k->mode == 1) {
        return 0;
    }
    switch (mode) {
        case 1:
            if (k->speed > lbl_1_rodata_4C[lbl_1_bss_50[k->player]->dif]) {
                return 0;
            }
            return 1;
        case 2:
        case 3:
            return 1;
        default:
            return HuPadBtnRep[lbl_1_bss_50[k->player]->padNo] & 0x100;
    }
}

/* Is the kart braking? Only COM karts in a sharp, fast turn. */
s32 fn_1_727C(M714KART *k, s32 mode)
{
    f32 diff;
    f32 ratio;

    if (_CheckFlag(0x30002) && k->mode == 1) {
        return 1;
    }
    switch (mode) {
        case 1:
            diff = fn_1_380(k->aimAng - k->rot);
            ratio = k->speed / 38.0f;
            if (ratio > 0.9f && (diff < -0.39269908169872414 || diff > 0.39269908169872414)) {
                k->skidCnt++;
                return 1;
            }
            return 0;
        case 2:
        case 3:
            return 0;
        default:
            return 0;
    }
}

/* Kart engine sound: two looping sounds are swapped by speed and follow the kart on screen. */
void fn_1_7408(M714KART *k)
{

    if (k->speed > 6.0f) {
        if (lbl_1_data_30[k->no][0] != -1) {
            fn_1_6FC(lbl_1_data_30[k->no][0]);
            lbl_1_data_30[k->no][0] = -1;
            lbl_1_data_58[0][0] = -1;
        }
        if (lbl_1_data_50[k->no] == 0 && lbl_1_data_58[k->no][1] == -1) {
            lbl_1_data_58[k->no][1] = 5;
        }
    } else {
        if (lbl_1_data_30[k->no][1] != -1) {
            fn_1_6FC(lbl_1_data_30[k->no][1]);
            lbl_1_data_30[k->no][1] = -1;
            lbl_1_data_58[k->no][1] = -1;
        }
        if (lbl_1_data_50[k->no] == 1 && lbl_1_data_58[k->no][0] == -1) {
            lbl_1_data_58[k->no][0] = 5;
        }
    }
    if (lbl_1_data_58[k->no][1] > 0) {
        lbl_1_data_58[k->no][1]--;
    }
    if (lbl_1_data_58[k->no][1] == 0) {
        lbl_1_data_30[k->no][1] = fn_1_3D4(1, &k->pos, lbl_1_rodata_64[k->no]);
        lbl_1_data_50[k->no] = 1;
        lbl_1_data_58[k->no][1]--;
    }
    if (lbl_1_data_58[k->no][0] > 0) {
        lbl_1_data_58[k->no][0]--;
    }
    if (lbl_1_data_58[k->no][0] == 0) {
        lbl_1_data_30[k->no][0] = fn_1_3D4(1, &k->pos, lbl_1_rodata_5C[k->no]);
        lbl_1_data_50[k->no] = 0;
        lbl_1_data_58[k->no][0]--;
    }
    if (lbl_1_data_50[k->no] == 1) {
        fn_1_560(1, &k->pos, lbl_1_data_30[k->no][1]);
    }
    if (lbl_1_data_50[k->no] == 0) {
        fn_1_560(1, &k->pos, lbl_1_data_30[k->no][0]);
    }
}

/* Kart drive step: waypoint steering, speed and drift, wall and kart collisions, then moves the actor. */
void fn_1_7D20(M714KART *k, s32 mode)
{
    f32 steer;
    f32 sq;
    f32 scale;
    u32 code;
    f32 ang;
    s32 i;
    Vec p;
    Vec vel;
    Vec step;
    Vec a;
    Vec b;

    fn_1_6878(k);
    fn_1_69CC(k);
    steer = fn_1_6C84(k, mode);
    lbl_1_bss_50[k->player]->leanTgt = 7.5f * steer;
    if (fn_1_727C(k, mode)) {
        steer *= 2.0f;
        steer += 0.2f * fn_1_380(k->rot - k->unk9C);
    }
    if (fn_1_7184(k, mode)) {
        steer *= 1.5f;
        steer += 0.01f * fn_1_380(k->rot - k->unk9C);
    }
    k->rot = fn_1_380(k->rot + 3.141592653589793 * (2.8f * steer) / 180.0);
    MgActorRotYSet(k->actor, 90.0 - 180.0f * k->rot / 3.141592653589793);
    if (mode != 3) {
        if (fn_1_727C(k, mode)) {
            k->unkA0 += -0.1f;
        }
        if (fn_1_7184(k, mode)) {
            k->unkA0 += 0.4f;
        }
        k->unkA0 += -0.1f;
        if (k->unkA0 > 3.6f) {
            k->unkA0 = 3.6f;
        }
        if (k->unkA0 < 0.0f) {
            k->unkA0 = 0.0f;
        }
    }
    sq = k->aim.x * k->aim.x + k->aim.z * k->aim.z;
    if (sq < 56.25f) {
        if (mode != 3 && fn_1_7184(k, mode)) {
            k->aim.x += 2.5 * cos(k->rot);
            k->aim.z += 2.5 * sin(k->rot);
        }
    } else if (sq < 256.0f) {
        if (mode != 3 && fn_1_7184(k, mode)) {
            k->aim.x += 1.5 * cos(k->rot);
            k->aim.z += 1.5 * sin(k->rot);
        }
    } else {
        k->aim.x += k->unkA0 * cos(k->rot);
        k->aim.z += k->unkA0 * sin(k->rot);
    }
    if (fn_1_727C(k, mode)) {
        sq = k->aim.x * k->aim.x + k->aim.z * k->aim.z;
        if (sq < 4.0f) {
            k->aim.x = 0.0f;
            k->aim.z = 0.0f;
        } else {
            sq = sqrtf(sq);
            scale = (sq - 2.0f) / sq;
            k->aim.x *= scale;
            k->aim.z *= scale;
        }
    }
    sq = k->aim.x * k->aim.x + k->aim.z * k->aim.z;
    if (sq < 36.0f) {
        k->unk9C = k->rot;
    } else {
        k->unk9C = atan2f(k->aim.z, k->aim.x);
    }
    if (sq > 1444.0f) {
        sq = sqrtf(sq);
        k->aim.x = k->aim.x * (38.0f / sq);
        k->aim.z = k->aim.z * (38.0f / sq);
    }
    if (MgActorColCodeSet(k->actor, &code) && (code & 0x100)) {
        k->unkF4++;
        k->unkA0 += -0.35f;
        sq = k->aim.x * k->aim.x + k->aim.z * k->aim.z;
        if (sq > 36.0f && MgSeqModeGet() == MGSEQ_MODE_MAIN) {
            if (lbl_1_bss_48DA[k->no] == 0) {
                fn_1_3D4(1, &k->pos, 0x573);
                lbl_1_bss_48DA[k->no] = 30;
            }
            if (k->wallVibWait == 0) {
                omVibrate(k->player, 6.0f + sqrtf(sq) / 12.0f, 4, 4);
                k->wallVibWait = 18;
            }
        }
        if (sq < 2.25f) {
            k->aim.x = 0.0f;
            k->aim.z = 0.0f;
        } else {
            sq = sqrtf(sq);
            scale = (sq - 1.5f) / sq;
            k->aim.x *= scale;
            k->aim.z *= scale;
        }
    }
    MgActorPosGet(k->actor, &p);
    k->recoil = p;
    p.x += k->aim.x;
    p.z += k->aim.z;
    k->pos = p;
    vel.x = k->aim.x;
    vel.y = 0.0f;
    vel.z = k->aim.z;
    for (i = 0; i < 4; i++) {
        if (i != k->no && lbl_1_bss_18[k->no][i] != 0) {
            a = k->pos;
            b = lbl_1_bss_38[i]->pos;
            ang = atan2f(b.z - a.z, b.x - a.x);
            vel.x -= (160.2f * cos(ang) - (b.x - a.x)) / 2.0;
            vel.z -= (160.2f * sin(ang) - (b.z - a.z)) / 2.0;
        }
    }
    MgActorVelSet(k->actor, &vel);
    PSVECSubtract(&k->recoil, &p, &step);
    PSVECScale(&step, &step, 20.0f);
    k->recoil = step;
    sq = k->aim.x * k->aim.x + k->aim.z * k->aim.z;
    if (sq < 0.64000005f) {
        k->aim.x = 0.0f;
        k->aim.z = 0.0f;
    } else {
        sq = sqrtf(sq);
        scale = (sq - 0.8f) / sq;
        k->aim.x *= scale;
        k->aim.z *= scale;
    }
    k->speed = sqrtf(k->aim.x * k->aim.x + k->aim.z * k->aim.z);
    fn_1_7408(k);
    if (lbl_1_bss_48DA[k->no] > 0) {
        lbl_1_bss_48DA[k->no]--;
    }
}

/* Dust puff of the rear wheels (first null): follows the kart while it is racing. */
void fn_1_982C(M714KART *k, s32 i)
{
    Vec pos;
    Vec rot;
    Mtx mtx;
    HU3D_MODEL *m;
    f32 scale;

    if (lbl_1_bss_48 != -1
        && (MgSeqModeGet() > MGSEQ_MODE_PREWIN || (MgSeqModeGet() == MGSEQ_MODE_PREWIN && MgSeqFrameNoGet() >= 60))) {
        Hu3DModelAttrSet(k->dustA[i], 1);
    } else {
        Hu3DModelObjMtxGet(k->mdl4, lbl_1_data_114[0], mtx);
        Hu3DMtxTransGet(mtx, &pos);
        Hu3DMtxRotGet(mtx, &rot);
        m = &Hu3DData[k->dustA[i]];
        mtxRot(m->mtx, 0.0f, 0.0f, 0.0f);
        mtxRotCat(m->mtx, rot.x, rot.y, rot.z);
        Hu3DModelPosSetV(k->dustA[i], &pos);
        Hu3DMotionTimeSet(k->dustA[i], 0.0f);
        scale = 0.5f + 0.3f * k->unkA0 / 3.6f;
        scale *= 1.0f + 0.5f * (0.5f - frandf());
        Hu3DModelScaleSet(k->dustA[i], scale, scale, scale);
        Hu3DModelAttrReset(k->dustA[i], 1);
    }
}

/* Dust puffs behind the two other wheels (second and third null). */
void fn_1_9A24(M714KART *k, s32 i)
{
    Vec pos;
    Vec rot;
    Mtx mtx;
    HU3D_MODEL *m;
    f32 scale;

    if (lbl_1_bss_48 != -1
        && (MgSeqModeGet() > MGSEQ_MODE_PREWIN || (MgSeqModeGet() == MGSEQ_MODE_PREWIN && MgSeqFrameNoGet() >= 60))) {
        Hu3DModelAttrSet(k->dustB[i], 1);
        Hu3DModelAttrSet(k->dustC[i], 1);
    } else {
        Hu3DModelObjMtxGet(k->mdl4, lbl_1_data_114[1], mtx);
        Hu3DMtxTransGet(mtx, &pos);
        Hu3DMtxRotGet(mtx, &rot);
        m = &Hu3DData[k->dustB[i]];
        mtxRot(m->mtx, 0.0f, 0.0f, 0.0f);
        mtxRotCat(m->mtx, rot.x, rot.y, rot.z);
        Hu3DModelPosSetV(k->dustB[i], &pos);
        scale = 1.6f * (k->speed - 12.0f) / 38.0f;
        scale *= 1.0f + 0.5f * (0.5f - frandf());
        Hu3DModelScaleSet(k->dustB[i], scale, scale, scale);
        Hu3DMotionTimeSet(k->dustB[i], 0.0f);
        Hu3DModelAttrReset(k->dustB[i], 1);
        Hu3DModelObjMtxGet(k->mdl4, lbl_1_data_114[2], mtx);
        Hu3DMtxTransGet(mtx, &pos);
        Hu3DMtxRotGet(mtx, &rot);
        m = &Hu3DData[k->dustC[i]];
        mtxRot(m->mtx, 0.0f, 0.0f, 0.0f);
        mtxRotCat(m->mtx, rot.x, rot.y, rot.z);
        Hu3DModelPosSetV(k->dustC[i], &pos);
        scale = 1.6f * (k->speed - 12.0f) / 38.0f;
        scale *= 1.0f + 0.5f * (0.5f - frandf());
        Hu3DModelScaleSet(k->dustC[i], scale, scale, scale);
        Hu3DMotionTimeSet(k->dustC[i], 0.0f);
        Hu3DModelAttrReset(k->dustC[i], 1);
    }
}

/* Hides every dust model of a kart. */
void fn_1_9D8C(M714KART *k)
{
    s32 i;

    for (i = 0; i < 10; i++) {
        Hu3DModelAttrSet(k->dustA[i], 1);
    }
    for (i = 0; i < 15; i++) {
        Hu3DModelAttrSet(k->dustB[i], 1);
        Hu3DModelAttrSet(k->dustC[i], 1);
    }
}

/* Kart setup: models, actor, dust, then places the kart on its start slot of the road. */
void fn_1_9E20(OMOBJ *obj)
{
    M714KART *k = obj->data;
    MGACTOR_PARAM param = { 0.0f, 0.0f, 0, 0, NULL, 0, 0, NULL };
    Vec pos;
    Vec rot;
    Mtx mtx;
    s32 i;
    f32 best;
    f32 d2;

    k->unkD4 = 0;
    k->mdl4 = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_rodata_7C[k->no], HU_MEMNUM_OVL, HEAP_DATA));
    k->unkCC = 80.0f;
    param.height = 250.0f;
    param.radius = k->unkCC;
    param.param = k->no + 4;
    param.type = 5;
    param.attr = 0;
    param.correctHookParam = 0;
    param.narrowHook = NULL;
    param.correctHook = NULL;
    k->actor = MgActorCreate(&param, k->mdl4);
    MgActorColMaskSet(k->actor, 1);
    Hu3DModelLayerSet(k->mdl4, 1);
    MgActorGravitySet(k->actor, 150.0f);
    k->state = 0;
    k->count = k->unk74 = k->hit = 0;
    k->wobbleCnt = 0;
    k->wobble = 0.0f;
    k->unkEA = k->unkE8 = 0;
    k->unkF4 = k->skidCnt = 0;
    k->mode = 0;
    k->unk92 = 15;
    k->unk94 = 0;
    k->unkA0 = 0.0f;
    k->aim.x = 0.0f;
    k->aim.y = 0.0f;
    k->aim.z = 0.0f;
    MgActorColAttrSet(k->actor, 4);
    k->mdl6 = Hu3DModelCreate(HuDataSelHeapReadNum(0x5D0006, HU_MEMNUM_OVL, HEAP_DATA));
    k->wheel[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x5D0007, HU_MEMNUM_OVL, HEAP_DATA));
    for (i = 1; i < 4; i++) {
        k->wheel[i] = Hu3DModelLink(k->wheel[0]);
    }
    k->dustA[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x5D0008, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DMotionSpeedSet(k->dustA[0], 3.0f);
    Hu3DModelLayerSet(k->dustA[0], 2);
    Hu3DModelCameraSet(k->dustA[0], 1);
    for (i = 1; i < 10; i++) {
        k->dustA[i] = Hu3DModelLink(k->dustA[0]);
        Hu3DMotionSpeedSet(k->dustA[i], 3.0f);
        Hu3DModelLayerSet(k->dustA[i], 2);
        Hu3DModelCameraSet(k->dustA[i], 1);
    }
    k->dustB[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x5D0009, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DMotionSpeedSet(k->dustB[0], 2.0f);
    Hu3DModelLayerSet(k->dustB[0], 1);
    Hu3DModelCameraSet(k->dustB[0], 1);
    k->dustC[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x5D0009, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DMotionSpeedSet(k->dustC[0], 2.0f);
    Hu3DModelLayerSet(k->dustC[0], 1);
    Hu3DModelCameraSet(k->dustC[0], 1);
    for (i = 1; i < 15; i++) {
        k->dustB[i] = Hu3DModelLink(k->dustB[0]);
        Hu3DMotionSpeedSet(k->dustB[i], 2.0f);
        Hu3DModelLayerSet(k->dustB[i], 1);
        Hu3DModelCameraSet(k->dustB[i], 1);
        Hu3DModelAttrSet(k->dustB[i], 1);
        k->dustC[i] = Hu3DModelLink(k->dustC[0]);
        Hu3DMotionSpeedSet(k->dustC[i], 2.0f);
        Hu3DModelLayerSet(k->dustC[i], 1);
        Hu3DModelCameraSet(k->dustC[i], 1);
        Hu3DModelAttrSet(k->dustC[i], 1);
    }
    Hu3DModelObjPosGet(lbl_1_bss_4530[0]->stage->mdlId[2], lbl_1_data_8C4, &pos);
    lbl_1_bss_48D4 = 0.1f + pos.x;
    for (i = 0; i < lbl_1_bss_48D4; i++) {
        Hu3DModelObjMtxGet(lbl_1_bss_4530[0]->stage->mdlId[2], lbl_1_data_55C[i], mtx);
        Hu3DMtxTransGet(mtx, &pos);
        Hu3DMtxRotGet(mtx, &rot);
        lbl_1_bss_467C[i] = pos;
        lbl_1_bss_45B4[i] = 3.141592653589793 * (90.0f + rot.y) / 180.0;
    }
    for (i = 0; i < 4; i++) {
        Hu3DModelObjMtxGet(lbl_1_bss_4530[0]->stage->mdlId[2], lbl_1_data_1C8[i], mtx);
        Hu3DMtxTransGet(mtx, &lbl_1_bss_4584[i]);
        Hu3DMtxRotGet(mtx, &rot);
        lbl_1_bss_4574[i] = 3.141592653589793 * (90.0f + rot.y) / 180.0;
    }
    k->pos = lbl_1_bss_467C[lbl_1_bss_48D4 * 3 / 5 - lbl_1_bss_48D4 * k->no / 8];
    k->pos.y += 50.0f;
    k->rot = k->unk9C = lbl_1_bss_45B4[lbl_1_bss_48D4 * 3 / 5 - lbl_1_bss_48D4 * k->no / 8];
    MgActorPosSet(k->actor, &k->pos);
    MgActorRotYSet(k->actor, 90.0 - 180.0f * k->rot / 3.141592653589793);
    fn_1_6740(k);
    k->dustTimerA = frandf();
    k->dustIdxA = 0;
    k->dustTimerB = frandf();
    k->dustIdxB = 0;
    k->wallVibWait = k->vibWait = 0;
    lbl_1_data_50[k->no] = -1;
    lbl_1_bss_48DA[k->no] = 0;
    fn_1_140(obj, fn_1_A770);
}

/* Kart start: scales the body, then shifts the handle and "c_null" nodes to this character's seat. */
void fn_1_A770(OMOBJ *obj)
{
    M714KART *k = obj->data;
    HU3D_MODEL *m;
    HSF_DATA *hsf;
    HSF_OBJECT *root;
    M714NODE *node;
    f32 scale;
    s32 i;

    scale = lbl_1_rodata_8C[lbl_1_bss_50[k->player]->charNo][3];
    Hu3DModelScaleSet(k->mdl6, scale, scale, scale);
    m = &Hu3DData[k->mdl4];
    hsf = m->hsf;
    root = hsf->root;
    for (i = 0; i < root->mesh.childNum; i++) {
        node = (M714NODE *)root->mesh.child[i];
        if (strcmp(lbl_1_data_8D6, node->name) == 0) {
            node->pos.x += lbl_1_rodata_8C[lbl_1_bss_50[k->player]->charNo][0];
            node->pos.y += lbl_1_rodata_8C[lbl_1_bss_50[k->player]->charNo][1];
            node->pos.z += lbl_1_rodata_8C[lbl_1_bss_50[k->player]->charNo][2];
        }
        if (strcmp(lbl_1_data_8E2, node->name) == 0) {
            node->pos.x += lbl_1_rodata_16C[lbl_1_bss_50[k->player]->charNo][0];
            node->pos.y += lbl_1_rodata_16C[lbl_1_bss_50[k->player]->charNo][1];
        }
    }
    fn_1_140(obj, fn_1_B320);
}

/* Puts the rider, handle and wheels on the kart's animated nulls and spawns the dust. */
void fn_1_A9A8(s16 which, s16 no)
{
    Mtx mtx;
    Vec pos;
    Vec rot;
    HU3D_MODEL *m;
    s32 i;
    s32 charNo;
    f32 turn;

    charNo = lbl_1_bss_50[lbl_1_bss_38[no]->player]->charNo;
    if (which == 0) {
        Hu3DModelObjMtxGet(lbl_1_bss_38[no]->mdl4, lbl_1_data_78[0], mtx);
        Hu3DMtxTransGet(mtx, &pos);
        Hu3DMtxRotGet(mtx, &rot);
        m = &Hu3DData[lbl_1_bss_50[lbl_1_bss_38[no]->player]->mg->actor->mdlId];
        mtxRot(m->mtx, 0.0f, 0.0f, 0.0f);
        mtxRotCat(m->mtx, rot.x, rot.y, rot.z);
        Hu3DModelPosSetV(lbl_1_bss_50[lbl_1_bss_38[no]->player]->mg->actor->mdlId, &pos);
        Hu3DModelAttrReset(lbl_1_bss_50[lbl_1_bss_38[no]->player]->mg->actor->mdlId, 1);
    }
    Hu3DModelObjMtxGet(lbl_1_bss_38[no]->mdl4, lbl_1_data_90[0], mtx);
    Hu3DMtxTransGet(mtx, &pos);
    Hu3DMtxRotGet(mtx, &rot);
    m = &Hu3DData[lbl_1_bss_38[no]->mdl6];
    mtxRot(m->mtx, 0.0f, 0.0f, 0.0f);
    if (0.0f == rot.z && rot.x < 0.0f) {
        rot.x = -rot.x;
    }
    mtxRotCat(m->mtx, rot.x, rot.y, rot.z);
    Hu3DModelPosSetV(lbl_1_bss_38[no]->mdl6, &pos);
    if (which == 0) {
        Hu3DModelAttrReset(lbl_1_bss_38[no]->mdl6, 1);
    }
    for (i = 0; i < 4; i++) {
        Hu3DModelObjMtxGet(lbl_1_bss_38[no]->mdl4, lbl_1_data_CC[i], mtx);
        Hu3DMtxTransGet(mtx, &pos);
        Hu3DMtxRotGet(mtx, &rot);
        m = &Hu3DData[lbl_1_bss_38[no]->wheel[i]];
        mtxRot(m->mtx, 0.0f, 0.0f, 0.0f);
        mtxRotCat(m->mtx, rot.x, rot.y, rot.z);
        Hu3DModelPosSetV(lbl_1_bss_38[no]->wheel[i], &pos);
        if (which == 0) {
            Hu3DModelAttrReset(lbl_1_bss_38[no]->wheel[i], 1);
        }
    }
    lbl_1_bss_38[no]->dustTimerA += 0.5f + 0.5f * lbl_1_bss_38[no]->unkA0 / 3.6f;
    if (lbl_1_bss_38[no]->dustTimerA >= 1.0f) {
        fn_1_982C(lbl_1_bss_38[no], lbl_1_bss_38[no]->dustIdxA);
        lbl_1_bss_38[no]->dustIdxA = (lbl_1_bss_38[no]->dustIdxA + 1) % 10;
        lbl_1_bss_38[no]->dustTimerA = 0.0f;
    }
    turn = fn_1_380(lbl_1_bss_38[no]->unk9C - lbl_1_bss_38[no]->rot);
    if (lbl_1_bss_38[no]->speed >= 12.0f) {
        lbl_1_bss_38[no]->dustTimerB += 1.0f;
        if (lbl_1_bss_38[no]->dustTimerB >= 1.0f) {
            fn_1_9A24(lbl_1_bss_38[no], lbl_1_bss_38[no]->dustIdxB);
            lbl_1_bss_38[no]->dustIdxB = (lbl_1_bss_38[no]->dustIdxB + 1) % 15;
            lbl_1_bss_38[no]->dustTimerB = 0.0f;
        }
    }
}

/* Kart grid phase: the kart drives from its start slot to the line, then waits for the start. */
void fn_1_B320(OMOBJ *obj)
{
    M714KART *k = obj->data;
    f32 t;
    f32 arc;
    f32 best;
    f32 d2;
    s32 i;
    Vec p;
    Vec v;
    Vec vel;
    Vec pos;

    if (MgSeqModeGet() == MGSEQ_MODE_FADEIN && MgSeqFrameNoGet() == 5) {
        lbl_1_data_30[k->no][1] = fn_1_3D4(1, &k->pos, lbl_1_rodata_64[k->no]);
        lbl_1_data_50[k->no] = 1;
    }
    if (MgSeqModeGet() < MGSEQ_MODE_MAIN) {
        if (k->state == 0) {
            fn_1_7D20(k, 2);
            if (k->wp == lbl_1_bss_48D4 % lbl_1_bss_48D4) {
                k->state = 1;
                MgActorPosGet(k->actor, &p);
                k->startPos = p;
                k->startRot = k->rot;
                k->timer = 60;
            }
        } else {
            if (k->timer >= 0) {
                t = (f32)k->timer * (f32)k->timer / 3600.0f;
                arc = 500.0f * t * (1.0f - t);
                k->pos.x = lbl_1_bss_4584[k->no].x + t * (k->startPos.x - lbl_1_bss_4584[k->no].x);
                k->pos.z = lbl_1_bss_4584[k->no].z + t * (k->startPos.z - lbl_1_bss_4584[k->no].z) - arc;
                k->pos.y = 1.0f + lbl_1_bss_4584[k->no].y;
                k->rot = k->unk9C = lbl_1_bss_4574[k->no] + t * fn_1_380(k->startRot - lbl_1_bss_4574[k->no]);
                MgActorRotYSet(k->actor, 90.0 - 180.0f * k->rot / 3.141592653589793);
                MgActorPosSetRaw(k->actor, &k->pos);
                k->speed = 38.0f * (f32)k->timer / 60.0f;
                if (k->timer < 16) {
                    lbl_1_bss_50[k->player]->leanTgt /= 1.5f;
                }
                k->timer--;
            } else {
                lbl_1_bss_50[k->player]->leanTgt = lbl_1_bss_50[k->player]->lean = 0.0f;
                k->state = 2;
                MgActorGravitySet(k->actor, 150.0f);
                k->rot = k->unk9C = lbl_1_bss_4574[k->no];
                MgActorRotYSet(k->actor, 90.0 - 180.0f * k->rot / 3.141592653589793);
                v.x = v.y = v.z = 0.0f;
                MgActorVelSet(k->actor, &v);
                k->actor->push.x = k->actor->push.y = k->actor->push.x = 0.0f;
                k->unkA0 = 0.0f;
                k->aim.x = 0.0f;
                k->aim.y = 0.0f;
                k->aim.z = 0.0f;
                k->speed = 0.0f;
            }
            fn_1_7408(k);
        }
    }
    if (MgSeqModeGet() == MGSEQ_MODE_MAIN) {
        MgActorGravitySet(k->actor, 150.0f);
        vel.x = vel.y = vel.z = 0.0f;
        MgActorVelSet(k->actor, &vel);
        k->actor->push.x = k->actor->push.y = k->actor->push.x = 0.0f;
        k->rot = k->unk9C = lbl_1_bss_4574[k->no];
        MgActorRotYSet(k->actor, 90.0 - 180.0f * k->rot / 3.141592653589793);
        fn_1_6740(k);
        k->unkA0 = 0.0f;
        k->aim.x = 0.0f;
        k->aim.y = 0.0f;
        k->aim.z = 0.0f;
        fn_1_7408(k);
        k->unkD4 = 0;
        fn_1_140(obj, fn_1_BC50);
        return;
    }
}

/* Kart race state: lap tracking over the waypoints, then the drive step. */
void fn_1_BC50(OMOBJ *obj)
{
    M714KART *k = obj->data;
    s32 h;
    s32 i;

    k->unkD4++;
    if (MgSeqModeGet() >= MGSEQ_MODE_PREWIN) {
        if (lbl_1_bss_48 == -1) {
            fn_1_7D20(k, 3);
        } else {
            if (MgSeqModeGet() == MGSEQ_MODE_PREWIN && MgSeqFrameNoGet() == 60) {
                MgPlayerDespawnSet(k->actor);
                h = lbl_1_data_30[k->no][lbl_1_data_50[k->no]];
                fn_1_6FC(h);
                for (i = 0; i < 10; i++) {
                    Hu3DModelAttrSet(k->dustA[i], 1);
                }
                for (i = 0; i < 15; i++) {
                    Hu3DModelAttrSet(k->dustB[i], 1);
                    Hu3DModelAttrSet(k->dustC[i], 1);
                }
            }
            if (MgSeqModeGet() == MGSEQ_MODE_PREWIN && MgSeqFrameNoGet() <= 60) {
                fn_1_7D20(k, 3);
            }
        }
    } else if (MgSeqModeGet() == MGSEQ_MODE_FINISH) {
        fn_1_7D20(k, 3);
    } else if (MgSeqModeGet() == MGSEQ_MODE_MAIN) {
        if (k->wp == lbl_1_bss_48D4 / 3) {
            if (k->unk74 == 0) {
                k->unk74++;
            } else if (k->unk74 == 2) {
                k->unk74--;
            }
        }
        if (k->wp == lbl_1_bss_48D4 * 2 / 3) {
            if (k->unk74 == 1) {
                k->unk74++;
            } else if (k->unk74 == 0) {
                k->unk74--;
            }
        }
        if (k->wp >= (lbl_1_bss_48D4 + 1) % lbl_1_bss_48D4 && k->wp <= (lbl_1_bss_48D4 + 3) % lbl_1_bss_48D4
            && k->pos.x < lbl_1_bss_4584[0].x) {
            if (k->unk74 == 2) {
                k->unk74++;
                if (k->unk74 == 3) {
                    k->count++;
                    k->unk74 = 0;
                    k->hit = 15;
                    if (k->no == 0 || k->no == 2) {
                        HuAudFXPlayVolPan(0x574, 0x7F, 0x40);
                    } else {
                        HuAudFXPlayVolPan(0x575, 0x7F, 0x40);
                    }
                }
            } else if (k->unk74 == 1) {
                k->unk74--;
            }
        }
        fn_1_7D20(k, lbl_1_bss_50[k->player]->iscom);
        if (k->wallVibWait != 0) {
            k->wallVibWait--;
        }
        if (k->vibWait != 0) {
            k->vibWait--;
        }
    }
}
