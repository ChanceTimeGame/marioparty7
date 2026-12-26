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
#include "game/mgscore.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/wipe.h"

/* m728: two teams race down a lane (split screen, one camera per team).
 * Work structs are guesses from field use. */

extern void *memset(void *dst, int val, u32 n);
extern void OSReport(const char *fmt, ...);

/* Sequencer-owned object work (fn_1_284). */
typedef struct M728Main_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s16 timer;
} M728MAIN; /* size 0xC */

/* Camera work (object fn_1_F58). Two split-screen cameras. */
typedef struct M728Cam_s {
    /* 0x00 */ Vec eye[2];
    /* 0x18 */ Vec tgt[2];
    /* 0x30 */ s32 timer;
} M728CAM; /* size 0x34 */

/* One lane tile (bss_44->tiles0 / tiles1), one model set per team side. */
typedef struct M728Tile_s {
    /* 0x00 */ u16 active[2];
    /* 0x04 */ s16 col[2]; /* collision model ids */
    /* 0x08 */ Vec pos;
    /* 0x14 */ Vec rot;
    /* 0x20 */ s16 mdl[2];
    /* 0x24 */ s16 mdlB[2];
    /* 0x28 */ s16 a[2];
    /* 0x2C */ s16 b[2];
    /* 0x30 */ s16 c[2];
    /* 0x34 */ u16 d[2];
    /* 0x38 */ u16 flag[2];
} M728TILE; /* size 0x3C */

/* Game manager work (bss_44, object fn_1_2F24). */
typedef struct M728Game_s {
    /* 0x00 */ s16 n0;
    /* 0x02 */ s16 n1;
    /* 0x04 */ s16 left[2];
    /* 0x08 */ s16 sel[2];
    /* 0x0C */ s16 score[2];
    /* 0x10 */ M728TILE *tiles0;
    /* 0x14 */ M728TILE *tiles1;
    /* 0x18 */ s16 mdlF;
    /* 0x1A */ s16 mdlG[2];
    /* 0x1E */ s16 mdlE[2];
    /* 0x22 */ s16 mdl[4];
    /* 0x2A */ s16 mdl2[4];
    /* 0x32 */ s16 pad32;
    /* 0x34 */ OMOBJ *mdlObj;
    /* 0x38 */ s16 unk38;
    s16 pad3A;
} M728GAME; /* size 0x3C */

/* Per-player work (object fn_1_4678). */
typedef struct M728Player_s {
    /* 0x00 */ MGPLAYER *mg;
    /* 0x04 */ Vec pos;
    /* 0x10 */ f32 rotStart;
    /* 0x14 */ Vec pos2;
    /* 0x20 */ s16 win;
    /* 0x22 */ s16 no;
    /* 0x24 */ s16 order;
    /* 0x26 */ s16 team;
    /* 0x28 */ s16 charNo;
    s16 pad2A;
    /* 0x2C */ s32 motion;
    /* 0x30 */ s32 timer;
    /* 0x34 */ s16 state;
    /* 0x36 */ s16 sub;
    /* 0x38 */ s16 hookMdl;
    s16 pad3A;
    /* 0x3C */ f32 speed;
    /* 0x40 */ s16 iscom;
    /* 0x42 */ s16 dif;
    /* 0x44 */ M728TILE *target;
    /* 0x48 */ Vec tgtPos;
    /* 0x54 */ s16 moveTime;
    /* 0x56 */ s16 moveCnt;
    /* 0x58 */ Vec lastPos;
    /* 0x64 */ s16 wait;
    /* 0x66 */ s16 unk66;
    /* 0x68 */ s16 mode;
    s16 pad6A;
    /* 0x6C */ M728TILE *hist[2];
} M728PLAYER; /* size 0x74 */

void fn_1_260(void);
void fn_1_284(s16 mode, s16 frame);
void fn_1_2FC(s16 mode, s16 frame);
void fn_1_300(s16 mode, s16 frame);
void fn_1_374(s16 mode, s16 frame);
void fn_1_378(s16 mode, s16 frame);
void fn_1_3CC(s16 mode, s16 frame);
void fn_1_3D0(s16 mode, s16 frame);
void fn_1_3D4(s16 mode, s16 frame);
void fn_1_3D8(s16 mode, s16 frame);
void fn_1_5C0(OMOBJ *obj);
void fn_1_990(OMOBJ *obj);
void fn_1_9EC(OMOBJ *obj);
s32 fn_1_EC0(OMOBJ *obj);
void fn_1_F58(OMOBJ *obj);
void fn_1_11D4(OMOBJ *obj);
void fn_1_183C(OMOBJ *obj);
void fn_1_1C48(OMOBJ *obj);
void fn_1_1C98(OMOBJ *obj);
void fn_1_1D64(OMOBJ *obj);
void fn_1_1DCC(OMOBJ *obj);
void fn_1_2F24(OMOBJ *obj);
void fn_1_37F4(OMOBJ *obj);
void fn_1_3EA8(OMOBJ *obj);
void fn_1_4C44(OMOBJ *obj);
void fn_1_689C(OMOBJ *obj);
void fn_1_63BC(OMOBJ *obj);
void fn_1_2108(s32 idx, s16 mdl);
void fn_1_82C4(M728PLAYER *p, s16 mode);
void fn_1_7840(OMOBJ *obj);
void fn_1_8A9C(OMOBJ *obj);
void fn_1_4074(s16 team, M728TILE *tile);
M728TILE *fn_1_6418(M728PLAYER *p);
M728TILE *fn_1_6664(M728PLAYER *p);
void fn_1_7A78(OMOBJ *obj);
void fn_1_7B8C(OMOBJ *obj);
void fn_1_7BDC(OMOBJ *obj);
void fn_1_4268(MGPLAYER *p);
void fn_1_44A0(MGPLAYER *p);
void fn_1_3DC(s16 cam, Vec *pos, s16 se);
void fn_1_1FA8(s32 idx, s16 mdl);
void fn_1_22AC(const u8 map[8][5], M728GAME *game);
void fn_1_2A7C(s32 mode, M728GAME *game);
void fn_1_2BC0(M728GAME *game);
void fn_1_2E58(M728GAME *game);
void fn_1_4678(OMOBJ *obj);
void *fn_1_A0(s32 prio, u32 size, OMOBJFUNC func);
void fn_1_140(OMOBJ *obj, OMOBJFUNC func);

/* Data */
MGSEQPARAM lbl_1_data_0
    = { 30, 0, fn_1_284, fn_1_2FC, fn_1_300, fn_1_374, fn_1_378, fn_1_3CC, fn_1_3D0, fn_1_3D4, fn_1_3D8 };
s32 lbl_1_data_28[2] = { -1, 0 };
f32 lbl_1_data_30[2][4][4] = { 30.0f, 9.0f, 43.0f, 9.0f, 20.0f, 7.0f, 25.0f, 7.0f, 10.0f, 5.0f, 10.0f, 5.0f, 0.0f, 0.0f, 2.0f, 0.0f, 30.0f, 9.0f, 45.0f, 9.0f, 20.0f, 7.0f, 27.0f, 7.0f, 10.0f, 5.0f, 13.0f, 5.0f, 5.0f, 0.0f, 6.0f, 0.0f };
f32 lbl_1_data_B0[4] = { 0.2f, 0.15f, 0.1f, 0.05f };
char lbl_1_data_C0[] = "mg728-null-01";
char lbl_1_data_CE[] = "mg728-null-02";
char lbl_1_data_DC[] = "mg728-null-03";
char lbl_1_data_EA[] = "mg728-null-04";
char lbl_1_data_F8[] = "mg728-null-05";
char lbl_1_data_106[] = "mg728-null-06";
char lbl_1_data_114[] = "mg728-null-07";
char lbl_1_data_122[] = "mg728-null-08";
char lbl_1_data_130[] = "mg728-null-09";
char lbl_1_data_13E[] = "mg728-null-10";
char lbl_1_data_14C[] = "mg728-null-11";
char lbl_1_data_15A[] = "mg728-null-12";
char lbl_1_data_168[] = "mg728-null-13";
char lbl_1_data_176[] = "mg728-null-14";
char lbl_1_data_184[] = "mg728-null-15";
char lbl_1_data_192[] = "mg728-null-16";
char lbl_1_data_1A0[] = "mg728-null-17";
char lbl_1_data_1AE[] = "mg728-null-18";
char lbl_1_data_1BC[] = "mg728-null-19";
char lbl_1_data_1CA[] = "mg728-null-20";
char lbl_1_data_1D8[] = "mg728-null-21";
char lbl_1_data_1E6[] = "mg728-null-22";
char lbl_1_data_1F4[] = "mg728-null-23";
char lbl_1_data_202[] = "mg728-null-24";
char lbl_1_data_210[] = "mg728-null-25";
char lbl_1_data_21E[] = "mg728-null-26";
char lbl_1_data_22C[] = "mg728-null-27";
char lbl_1_data_23A[] = "mg728-null-28";
char lbl_1_data_248[] = "mg728-null-29";
char lbl_1_data_256[] = "mg728-null-30";
char lbl_1_data_264[] = "mg728-null-31";
char lbl_1_data_272[] = "mg728-null-32";
char lbl_1_data_280[] = "mg728-null-33";
char lbl_1_data_28E[] = "mg728-null-34";
char lbl_1_data_29C[] = "mg728-null-35";
char lbl_1_data_2AA[] = "mg728-null-36";
char lbl_1_data_2B8[] = "mg728-null-37";
char lbl_1_data_2C6[] = "mg728-null-38";
char lbl_1_data_2D4[] = "mg728-null-39";
char lbl_1_data_2E2[] = "mg728-null-40";
char *lbl_1_data_2F0[8][5] = {
    { lbl_1_data_C0, lbl_1_data_CE, lbl_1_data_DC, lbl_1_data_EA, lbl_1_data_F8 },
    { lbl_1_data_106, lbl_1_data_114, lbl_1_data_122, lbl_1_data_130, lbl_1_data_13E },
    { lbl_1_data_14C, lbl_1_data_15A, lbl_1_data_168, lbl_1_data_176, lbl_1_data_184 },
    { lbl_1_data_192, lbl_1_data_1A0, lbl_1_data_1AE, lbl_1_data_1BC, lbl_1_data_1CA },
    { lbl_1_data_1D8, lbl_1_data_1E6, lbl_1_data_1F4, lbl_1_data_202, lbl_1_data_210 },
    { lbl_1_data_21E, lbl_1_data_22C, lbl_1_data_23A, lbl_1_data_248, lbl_1_data_256 },
    { lbl_1_data_264, lbl_1_data_272, lbl_1_data_280, lbl_1_data_28E, lbl_1_data_29C },
    { lbl_1_data_2AA, lbl_1_data_2B8, lbl_1_data_2C6, lbl_1_data_2D4, lbl_1_data_2E2 },
};
char lbl_1_data_390[] = "mg728-ranp-Flare1";
char lbl_1_data_3A2[] = "mg728-ranp-Flare2";
char lbl_1_data_3B4[] = "mg728-ranp-Flare3";
char lbl_1_data_3C6[] = "mg728-ranp-Flare4";
char lbl_1_data_3D8[] = "mg728-ranp-Flare5";
char lbl_1_data_3EA[] = "mg728-ranp-Flare6";
char *lbl_1_data_3FC[6] = { lbl_1_data_390, lbl_1_data_3A2, lbl_1_data_3B4, lbl_1_data_3C6, lbl_1_data_3D8, lbl_1_data_3EA };
char lbl_1_data_62C[] = "mg728-null-mapS";
char lbl_1_data_63C[] = "mg728-null-mapE";
char lbl_1_data_64C[] = "null-r";
char lbl_1_data_653[] = "mg728-null-rail";
char lbl_1_data_663[] = "mg728-null-ride01";
char lbl_1_data_675[] = "mg728-tr-tiya";
char lbl_1_data_683[] = "mg728-tr-tiya2";
char lbl_1_data_692[] = "f-itemhook-r";
MGSCORE *lbl_1_data_414[2];
s16 lbl_1_data_41C[2];
Vec lbl_1_data_470 = { 0.0f, 600.0f, 1000.0f };
Vec lbl_1_data_47C = { 0.0f, 1039.2305f, 600.0f };
Vec lbl_1_data_488 = { 0.0f, 1991.8584f, 1150.0f };
Vec lbl_1_data_494 = { 0.0f, 1.0f, 0.0f };
Vec lbl_1_data_4A0 = { 0.0f, 0.0f, 0.0f };
Vec lbl_1_data_4AC = { 0.0f, 0.0f, 0.0f };
Vec lbl_1_data_4B8 = { 0.0f, 0.0f, 0.0f };
Vec lbl_1_data_4C4 = { 0.0f, 0.0f, 0.0f };
Vec lbl_1_data_4D0 = { 0.0f, 0.0f, 3300.0f };
Vec lbl_1_data_4DC = { 0.0f, -530.0f, 220.0f };
Vec lbl_1_data_4E8 = { 0.0f, 360.0f, 1800.0f };
u32 lbl_1_data_420[20] = { 0x00040000, 0x41C80000, 0x00000000, 0x41F00000, 0x00000000, 0xBF800000, 0x00000000, 0x42200000, 0x3F333333, 0x41200000, 0x3F733333, 0x0002FFFF, 0xFFFFFFFF, 0x40FF0000, 0x00000000, 0x0000FF80, 0x8000FF40, 0x20000000, 0x00000000, 0x00000000 };
Vec lbl_1_data_4F4[4] = { { 0.0f, 10.0f, 1500.0f }, { -170.0f, 10.0f, 1500.0f }, { 0.0f, 10.0f, 1500.0f }, { 170.0f, 10.0f, 1500.0f } };
f32 lbl_1_data_524 = 400.0f;
f32 lbl_1_data_528 = 1350.0f;
Vec lbl_1_data_52C[4] = { { 0.0f, 10.0f, 500.0f }, { -300.0f, 10.0f, 500.0f }, { 0.0f, 10.0f, 500.0f }, { 300.0f, 10.0f, 500.0f } };
char lbl_1_data_55C[] = "mg728-c01";
char lbl_1_data_566[] = "mg728-c02";
char lbl_1_data_570[] = "mg728-c03";
char lbl_1_data_57A[] = "mg728-c04";
u32 lbl_1_data_5C4[8] = { 0xAA0040, 0xAA0041, 0xAA0042, 0xAA006A, 0xB00000, 0xB00006, 0xAA0031, 0 };
MGPLAYER_MODE_FUNC lbl_1_data_5E4[18] = { fn_1_4268, NULL, NULL, fn_1_44A0 };
char *lbl_1_data_584[4] = { lbl_1_data_55C, lbl_1_data_566, lbl_1_data_570, lbl_1_data_57A };
Vec lbl_1_data_594[4] = { { 0.0f, 1.0f, 800.0f }, { 0.0f, 1.0f, 710.0f }, { -135.0f, 1.0f, 870.0f }, { 135.0f, 1.0f, 870.0f } };

/* BSS */
s16 lbl_1_bss_74;
f32 lbl_1_bss_70;
f32 lbl_1_bss_6C;
f32 lbl_1_bss_68;
f32 lbl_1_bss_64;
f32 lbl_1_bss_60;
f32 lbl_1_bss_5C;
f32 lbl_1_bss_58;
f32 lbl_1_bss_54;
f32 lbl_1_bss_50;
f32 lbl_1_bss_4C;
f32 lbl_1_bss_48;
M728GAME *lbl_1_bss_44;
void *lbl_1_bss_40;
ANIMDATA *lbl_1_bss_3C;
s16 lbl_1_bss_2A[4][2];
s16 lbl_1_bss_28;
M728PLAYER *lbl_1_bss_18[4];
s32 lbl_1_bss_14;
s16 lbl_1_bss_12;
s16 lbl_1_bss_10;
s32 lbl_1_bss_C;
s32 lbl_1_bss_8;
HUPROCESS *lbl_1_bss_4;
s32 lbl_1_bss_0;

const u8 lbl_1_rodata_48[4][3] = { { 0xFF, 0x0F, 0x14 }, { 0x10, 0x97, 0xFF }, { 0x00, 0xF6, 0x0C }, { 0xFC, 0xE4, 0x05 } };

const u32 lbl_1_rodata_54[5] = { 0x6A0000, 0x6A0001, 0x6A0007, 0x6A0017, 0x6A0016 };
const u8 lbl_1_rodata_68[8][5] = {
    { 1, 1, 1, 1, 1 },
    { 1, 1, 1, 1, 1 },
    { 1, 1, 2, 1, 1 },
    { 1, 1, 1, 1, 1 },
    { 1, 1, 1, 1, 1 },
    { 1, 2, 1, 2, 1 },
    { 1, 1, 1, 1, 1 },
    { 1, 1, 1, 1, 1 }
};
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
    lbl_1_bss_4 = MgActorObjectSetup();
    {
        Vec pos = { -100.0f, 8000.0f, 0.0f };
        Vec up = { 0.0f, 1.0f, 0.0f };
        Vec target = { 0.0f, 0.0f, 0.0f };

        Hu3DShadowMultiCreate(24.0f, 10.0f, 10000.0f, 3);
        Hu3DShadowMultiColSet(0, 0, 0, 3);
        Hu3DShadowMultiPosSet(&pos, &up, &target, 3);
        Hu3DShadowMultiTPLvlSet(0.5f, 3);
        HuPrcChildCreate(fn_1_260, 100, 0x3000, 0, lbl_1_bss_4);
    }
}

void fn_1_260(void)
{
    MgSeqCreate(&lbl_1_data_0);
    while (1) {
        MgActorExec();
        HuPrcVSleep();
    }
}

void fn_1_284(s16 mode, s16 frame)
{
    OMOBJ *obj;

    obj = omAddObjEx(lbl_1_bss_4, 100, 0, 0, 0, fn_1_5C0);
    obj->data = HuMemDirectMallocNum(HEAP_SYSTEM, 0xC, HU_MEMNUM_OVL);
    memset(obj->data, 0, 0xC);
    MgSeqModeNext();
}

void fn_1_2FC(s16 mode, s16 frame)
{
}

void fn_1_300(s16 mode, s16 frame)
{
    if (lbl_1_data_28[0] == -1) {
        if (lbl_1_bss_0 == 0x11) {
            lbl_1_data_28[0] = HuAudSStreamPlay(0x39);
        }
        lbl_1_bss_0++;
    }
}

void fn_1_374(s16 mode, s16 frame)
{
}

void fn_1_378(s16 mode, s16 frame)
{
    if (lbl_1_data_28[0] != -1) {
        HuAudSStreamFadeOut(lbl_1_data_28[0], 1000);
        lbl_1_data_28[0] = -1;
    }
}

void fn_1_3CC(s16 mode, s16 frame)
{
}

void fn_1_3D0(s16 mode, s16 frame)
{
}

void fn_1_3D4(s16 mode, s16 frame)
{
}

void fn_1_3D8(s16 mode, s16 frame)
{
}

/* Plays a sound panned by the on-screen position of a 3D point. */
void fn_1_3DC(s16 cam, Vec *pos, s16 se)
{
    Vec out;
    s16 pan;

    Hu3D3Dto2D(pos, cam, &out);
    if (cam == 1) {
        if (out.x > 384.0f) {
            pan = 0x40;
        } else if (out.x < 191.0f) {
            pan = 0x30;
        } else {
            pan = (s16)(48.0f + 16.0f * (out.x - 191.0f) / 193.0f);
        }
    } else {
        if (out.x > 384.0f) {
            pan = 0x50;
        } else if (out.x < 191.0f) {
            pan = 0x40;
        } else {
            pan = (s16)(64.0f + 16.0f * (out.x - 191.0f) / 193.0f);
        }
    }
    HuAudFXPlayVolPan(se, 0x7F, pan);
}

void fn_1_564(s32 seNo)
{
    HuAudFXStop(seNo);
}

void fn_1_58C(s16 pan, s16 se)
{
    HuAudFXPlayVolPan(se, 0x7F, pan);
}

/* Creates the managers, the players and the stage models, and reads the track end points. */
void fn_1_5C0(OMOBJ *obj)
{
    Vec pos;
    s32 i;
    HU3D_MODELID rail;
    HU3D_MODELID mapS;
    HU3D_MODELID mapE;

    fn_1_A0(0x3C, 0x34, fn_1_F58);
    lbl_1_bss_44 = fn_1_A0(0xA, 0x3C, fn_1_2F24);
    lbl_1_bss_14 = 1;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_18[i] = fn_1_A0(0x14, sizeof(M728PLAYER), fn_1_4678);
        lbl_1_bss_18[i]->no = i;
    }
    Hu3DReflectNoSet(2);
    lbl_1_bss_12 = -1;
    lbl_1_bss_10 = 0;
    lbl_1_bss_74 = Hu3DModelCreate(HuDataSelHeapReadNum(0x6A0008, HU_MEMNUM_OVL, HEAP_DATA));
    rail = Hu3DModelCreate(HuDataSelHeapReadNum(0x6A0009, HU_MEMNUM_OVL, HEAP_DATA));
    mapS = Hu3DModelCreate(HuDataSelHeapReadNum(0x6A000A, HU_MEMNUM_OVL, HEAP_DATA));
    mapE = Hu3DModelCreate(HuDataSelHeapReadNum(0x6A000B, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelObjPosGet(mapS, lbl_1_data_62C, &pos);
    lbl_1_bss_70 = pos.x;
    lbl_1_bss_68 = pos.z;
    Hu3DModelObjPosGet(mapE, lbl_1_data_63C, &pos);
    lbl_1_bss_6C = pos.x;
    lbl_1_bss_64 = pos.z;
    Hu3DModelObjPosGet(lbl_1_bss_74, lbl_1_data_1F4, &pos);
    lbl_1_bss_60 = pos.x;
    lbl_1_bss_5C = pos.z;
    Hu3DModelObjPosGet(rail, lbl_1_data_64C, &pos);
    lbl_1_bss_58 = 10.0f + pos.z;
    lbl_1_data_4A0.x = lbl_1_data_4AC.x = lbl_1_data_4B8.x = lbl_1_data_4C4.x = lbl_1_bss_60;
    lbl_1_data_4C4.z = lbl_1_bss_5C;
    lbl_1_data_4D0.x = lbl_1_bss_60;
    lbl_1_data_4D0.z = lbl_1_bss_5C;
    lbl_1_data_4A0.z = 4100.0f;
    lbl_1_data_4AC.z = 2100.0f;
    lbl_1_data_4B8.z = 1500.0f;
    lbl_1_bss_54 = 80.0f + lbl_1_bss_70;
    lbl_1_bss_50 = lbl_1_bss_6C - 80.0f;
    lbl_1_bss_4C = 80.0f + lbl_1_bss_68;
    lbl_1_bss_48 = lbl_1_bss_64 - 80.0f;
    fn_1_140(obj, fn_1_990);
}

void fn_1_990(OMOBJ *obj)
{
    M728MAIN *work = obj->data;

    if (MgSeqModeGet() == 2) {
        work->timer = 0;
        fn_1_140(obj, fn_1_9EC);
        return;
    }
}

/* Builds the two team score boxes on mode 5, then ends the game and records the winning team on mode 6. */
void fn_1_9EC(OMOBJ *obj)
{
    M728MAIN *work = obj->data;
    s32 i;
    s32 j;
    s32 n;
 

    if (MgSeqModeGet() == 5 && lbl_1_bss_8 == 0) {
        lbl_1_bss_8 = 1;
        for (i = 0; i < 2; i++) {
            s32 posA[2][2] = { { 0x32, 0x3B }, { 0x210, 0x3B } };
            s32 posB[2][2] = { { 0x26, 0x3B }, { 0x204, 0x3B } };

            lbl_1_data_41C[i] = MgScoreBoxCreate(0x38, 0x30);
            MgScoreBoxPosSet(lbl_1_data_41C[i], posA[i][0], posA[i][1]);
            MgScoreBoxColorSet(lbl_1_data_41C[i], lbl_1_rodata_48[i][0], lbl_1_rodata_48[i][1], lbl_1_rodata_48[i][2]);
            lbl_1_data_414[i] = MgScoreCreate(0xBA001A, -1, 1);
            MgScoreUnitSet(lbl_1_data_414[i], 0x10);
            MgScoreDigitNumSet(lbl_1_data_414[i], 2);
            MgScorePosSet(lbl_1_data_414[i], posB[i][0], posB[i][1]);
            MgScoreColorSet(lbl_1_data_414[i], 0xFF, 0xD8, 0x15);
        }
    }
    if (MgSeqModeGet() == 6) {
        s32 win[4] = { -1, -1, -1, -1 };
		n = 0;
        work->timer++;
        if (lbl_1_bss_C == 0 && lbl_1_bss_10 != 0) {
            lbl_1_bss_C = 1;
            if (lbl_1_bss_44->score[0] > lbl_1_bss_44->score[1]) {
                lbl_1_bss_12 = 0;
            } else if (lbl_1_bss_44->score[0] < lbl_1_bss_44->score[1]) {
                lbl_1_bss_12 = 1;
            } else {
                lbl_1_bss_12 = 2;
            }
            for (j = 0; j < 4; j++) {
                if (lbl_1_bss_12 == lbl_1_bss_18[j]->team) {
                    lbl_1_bss_18[j]->win = 1;
                    win[n] = lbl_1_bss_18[j]->mg->charNo;
                    n++;
                    if (!_CheckFlag(0x10010)) {
                        GwPlayer[j].mgCoinBonus = 10;
                    }
                }
            }
            MgSeqWinSet(win[0], win[1], win[2], win[3]);
        }
    }
    if (MgSeqModeGet() == 7) {
        work->timer = 0;
        fn_1_140(obj, (OMOBJFUNC)fn_1_EC0);
        return;
    }
}

s32 fn_1_EC0(OMOBJ *obj)
{
    M728MAIN *work = obj->data;

    work->timer++;
    if (MgSeqModeGet() == 7) {
        if (lbl_1_bss_12 == 2) {
            if (MgSeqFrameNoGet() == 0x5A) {
                MgSeqModeNext();
            }
        } else if (MgSeqFrameNoGet() == 0x96) {
            MgSeqModeNext();
        }
    }
    MgSeqModeGet() == 8;
}

/* Camera setup: two split-screen cameras that follow the track. */
void fn_1_F58(OMOBJ *obj)
{
    M728CAM *cam = obj->data;

    Hu3DCameraCreate(3);
    Hu3DCameraPerspectiveSet(3, 45.0f, 10.0f, 15000.0f, 1.2f);
    Hu3DCameraViewportSet(1, -152.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraViewportSet(2, 152.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    cam->tgt[0].x = lbl_1_data_4A0.x;
    cam->tgt[0].y = 0.0f;
    cam->tgt[0].z = lbl_1_data_4A0.z;
    cam->eye[0].x = cam->tgt[0].x + lbl_1_data_470.x;
    cam->eye[0].y = cam->tgt[0].y + lbl_1_data_470.y;
    cam->eye[0].z = cam->tgt[0].z + lbl_1_data_470.z;
    Hu3DCameraPosSetV(1, &cam->eye[0], &lbl_1_data_494, &cam->tgt[0]);
    cam->tgt[1].x = lbl_1_data_4A0.x;
    cam->tgt[1].y = 0.0f;
    cam->tgt[1].z = lbl_1_data_4A0.z;
    cam->eye[1].x = cam->tgt[1].x + lbl_1_data_470.x;
    cam->eye[1].y = cam->tgt[1].y + lbl_1_data_470.y;
    cam->eye[1].z = cam->tgt[1].z + lbl_1_data_470.z;
    Hu3DCameraPosSetV(2, &cam->eye[1], &lbl_1_data_494, &cam->tgt[1]);
    Hu3DCameraScissorSet(1, 0, 0, 0x13F, 0x1E0);
    Hu3DCameraScissorSet(2, 0x141, 0, 0x13F, 0x1E0);
    cam->timer = 0;
    fn_1_140(obj, fn_1_11D4);
}

/* Opening fly-in: camera slides along the first track points. */
void fn_1_11D4(OMOBJ *obj)
{
    M728CAM *cam = obj->data;
    f32 t;
    Vec pos;
    Vec up;
    Vec target;

    if (cam->timer == 1) {
        HuAudFXPlayVolPan(0x5CF, 0x7F, 0x40);
    }
    if (cam->timer == 0x3C) {
        HuAudFXPlayVolPan(0x5D0, 0x7F, 0x40);
    }
    if (cam->timer <= 10) {
        MgSeqModeChangeOff();
    }
    if (cam->timer <= 0x3C) {
        f32 s;

        s = cam->timer / 60.0f;
        cam->tgt[0].x = lbl_1_data_4A0.x + s * (lbl_1_data_4AC.x - lbl_1_data_4A0.x);
        cam->tgt[0].y = 0.0f;
        cam->tgt[0].z = lbl_1_data_4A0.z + s * (lbl_1_data_4AC.z - lbl_1_data_4A0.z);
        cam->eye[0].x = cam->tgt[0].x + lbl_1_data_470.x;
        cam->eye[0].y = cam->tgt[0].y + lbl_1_data_470.y;
        cam->eye[0].z = cam->tgt[0].z + lbl_1_data_470.z;
        Hu3DCameraPosSetV(1, &cam->eye[0], &lbl_1_data_494, &cam->tgt[0]);
        cam->tgt[1].x = lbl_1_data_4A0.x + s * (lbl_1_data_4AC.x - lbl_1_data_4A0.x);
        cam->tgt[1].y = 0.0f;
        cam->tgt[1].z = lbl_1_data_4A0.z + s * (lbl_1_data_4AC.z - lbl_1_data_4A0.z);
        cam->eye[1].x = cam->tgt[1].x + lbl_1_data_470.x;
        cam->eye[1].y = cam->tgt[1].y + lbl_1_data_470.y;
        cam->eye[1].z = cam->tgt[1].z + lbl_1_data_470.z;
        Hu3DCameraPosSetV(2, &cam->eye[1], &lbl_1_data_494, &cam->tgt[1]);
    } else if (cam->timer <= 0x78) {
        t = (cam->timer - 0x3C) / 60.0f;
        cam->tgt[0].x = lbl_1_data_4AC.x + t * (lbl_1_data_4B8.x - lbl_1_data_4AC.x);
        cam->tgt[0].y = 0.0f;
        cam->tgt[0].z = lbl_1_data_4AC.z + t * (lbl_1_data_4B8.z - lbl_1_data_4AC.z);
        cam->eye[0].x = cam->tgt[0].x + lbl_1_data_470.x;
        cam->eye[0].y = cam->tgt[0].y + lbl_1_data_470.y + t * (lbl_1_data_47C.y - lbl_1_data_470.y);
        cam->eye[0].z = cam->tgt[0].z + lbl_1_data_470.z + t * (lbl_1_data_47C.z - lbl_1_data_470.z);
        Hu3DCameraPosSetV(1, &cam->eye[0], &lbl_1_data_494, &cam->tgt[0]);
        cam->tgt[1].x = lbl_1_data_4AC.x + t * (lbl_1_data_4B8.x - lbl_1_data_4AC.x);
        cam->tgt[1].y = 0.0f;
        cam->tgt[1].z = lbl_1_data_4AC.z + t * (lbl_1_data_4B8.z - lbl_1_data_4AC.z);
        cam->eye[1].x = cam->tgt[1].x + lbl_1_data_470.x;
        cam->eye[1].y = cam->tgt[1].y + lbl_1_data_470.y + t * (lbl_1_data_47C.y - lbl_1_data_470.y);
        cam->eye[1].z = cam->tgt[1].z + lbl_1_data_470.z + t * (lbl_1_data_47C.z - lbl_1_data_470.z);
        Hu3DCameraPosSetV(2, &cam->eye[1], &lbl_1_data_494, &cam->tgt[1]);
    }
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    target = cam->tgt[0];
    pos.x = target.x - 800.0f;
    pos.y = 4000.0f + target.y;
    pos.z = target.z - 800.0f;
    Hu3DShadowMultiPosSet(&pos, &up, &target, 1);
    target = cam->tgt[1];
    pos.x = target.x - 800.0f;
    pos.y = 4000.0f + target.y;
    pos.z = target.z - 800.0f;
    Hu3DShadowMultiPosSet(&pos, &up, &target, 2);
    cam->timer++;
    if (cam->timer > 300) {
        cam->timer = 0;
        fn_1_140(obj, fn_1_183C);
        return;
    }
}

/* Camera moves down the second part of the track. */
void fn_1_183C(OMOBJ *obj)
{
    M728CAM *cam = obj->data;
    f32 t;
    Vec pos;
    Vec up;
    Vec target;

    t = cam->timer / 100.0f;
    cam->tgt[0].x = lbl_1_data_4B8.x + t * (lbl_1_data_4C4.x - lbl_1_data_4B8.x);
    cam->tgt[0].y = 0.0f;
    cam->tgt[0].z = lbl_1_data_4B8.z + t * (lbl_1_data_4C4.z - lbl_1_data_4B8.z);
    cam->eye[0].x = cam->tgt[0].x + lbl_1_data_47C.x;
    cam->eye[0].y = cam->tgt[0].y + lbl_1_data_47C.y + t * (lbl_1_data_488.y - lbl_1_data_47C.y);
    cam->eye[0].z = cam->tgt[0].z + lbl_1_data_47C.z + t * (lbl_1_data_488.z - lbl_1_data_47C.z);
    Hu3DCameraPosSetV(1, &cam->eye[0], &lbl_1_data_494, &cam->tgt[0]);
    cam->tgt[1].x = lbl_1_data_4B8.x + t * (lbl_1_data_4C4.x - lbl_1_data_4B8.x);
    cam->tgt[1].y = 0.0f;
    cam->tgt[1].z = lbl_1_data_4B8.z + t * (lbl_1_data_4C4.z - lbl_1_data_4B8.z);
    cam->eye[1].x = cam->tgt[1].x + lbl_1_data_47C.x;
    cam->eye[1].y = cam->tgt[1].y + lbl_1_data_47C.y + t * (lbl_1_data_488.y - lbl_1_data_47C.y);
    cam->eye[1].z = cam->tgt[1].z + lbl_1_data_47C.z + t * (lbl_1_data_488.z - lbl_1_data_47C.z);
    Hu3DCameraPosSetV(2, &cam->eye[1], &lbl_1_data_494, &cam->tgt[1]);
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    target = cam->tgt[0];
    pos.x = target.x - 800.0f;
    pos.y = 4000.0f + target.y;
    pos.z = target.z - 800.0f;
    Hu3DShadowMultiPosSet(&pos, &up, &target, 1);
    target = cam->tgt[1];
    pos.x = target.x - 800.0f;
    pos.y = 4000.0f + target.y;
    pos.z = target.z - 800.0f;
    Hu3DShadowMultiPosSet(&pos, &up, &target, 2);
    cam->timer++;
    if (cam->timer > 100) {
        MgSeqModeNext();
        cam->timer = 0;
        fn_1_140(obj, fn_1_1C48);
        return;
    }
}

void fn_1_1C48(OMOBJ *obj)
{
    void *work;

    if (MgSeqModeGet() == 5) {
        work = obj->data;
        fn_1_140(obj, fn_1_1C98);
        return;
    }
}

/* Waits for the finish; picks which team the camera shows (bss_28). */
void fn_1_1C98(OMOBJ *obj)
{
    M728CAM *cam = obj->data;

    if (MgSeqModeGet() == 6 && lbl_1_bss_12 != -1) {
        if (lbl_1_bss_12 == 2) {
            fn_1_140(obj, NULL);
        } else {
            if (lbl_1_bss_12 == 0) {
                lbl_1_bss_28 = 1;
            } else {
                lbl_1_bss_28 = 2;
            }
            cam->timer = 0;
            fn_1_140(obj, fn_1_1D64);
            return;
        }
    }
}

void fn_1_1D64(OMOBJ *obj)
{
    M728CAM *cam = obj->data;

    cam->timer++;
    if (MgSeqModeGet() == 7) {
        cam->timer = 0;
        fn_1_140(obj, fn_1_1DCC);
        return;
    }
}

/* Winner scene: wipes to the winning team's podium camera. */
void fn_1_1DCC(OMOBJ *obj)
{
    M728CAM *cam = obj->data;
    Vec objPos;
    Vec target;
    Vec pos;
    Vec up;

    if (cam->timer == 0) {
        WipeCreate(2, 0, 60);
    } else if (cam->timer == 60) {
        Hu3DCameraKill(2);
        Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
        Hu3DCameraScissorSet(1, 0, 0, 640, 480);
        Hu3DCameraPosSetV(1, &lbl_1_data_4E8, &lbl_1_data_494, &lbl_1_data_4DC);
        Hu3DModelObjPosGet(lbl_1_bss_44->mdlObj->mdlId[1], lbl_1_data_584[0], &objPos);
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        target = objPos;
        pos.x = target.x - 300.0f;
        pos.y = 4000.0f + target.y;
        pos.z = target.z - 300.0f;
        Hu3DShadowMultiPosSet(&pos, &up, &target, 1);
        WipeCreate(1, 5, 60);
    }
    cam->timer++;
}

/* Links a stage model for team slot idx (bss_44->mdl) and places it on the lane. */
void fn_1_1FA8(s32 idx, s16 mdl)
{
    Vec pos;

    pos.y = 0.0f;
    pos.z = lbl_1_data_528;
    switch (idx) {
    case 1:
        pos.x = -170.0f;
        break;
    case 3:
        pos.x = 170.0f;
        break;
    default:
        pos.x = 0.0f;
        break;
    }
    lbl_1_bss_44->mdl[idx] = Hu3DModelLink(mdl);
    Hu3DModelAttrReset(lbl_1_bss_44->mdl[idx], 1);
    Hu3DModelPosSetV(lbl_1_bss_44->mdl[idx], &pos);
    Hu3DModelShadowSet(lbl_1_bss_44->mdl[idx]);
    Hu3DModelCameraSet(lbl_1_bss_44->mdl[idx], idx == 0 ? 1 : 2);
}

/* Same as fn_1_1FA8 but for the animated models (bss_44->mdl2). */
void fn_1_2108(s32 idx, s16 mdl)
{
    Vec pos;

    pos.y = 0.0f;
    pos.z = lbl_1_data_528;
    switch (idx) {
    case 1:
        pos.x = -170.0f;
        break;
    case 3:
        pos.x = 170.0f;
        break;
    default:
        pos.x = 0.0f;
        break;
    }
    lbl_1_bss_44->mdl2[idx] = Hu3DModelLink(mdl);
    Hu3DModelAttrReset(lbl_1_bss_44->mdl2[idx], 1);
    Hu3DModelAttrReset(lbl_1_bss_44->mdl2[idx], 0x40000002);
    Hu3DMotionSet(lbl_1_bss_44->mdl2[idx], 0);
    Hu3DMotionCalc(lbl_1_bss_44->mdl2[idx]);
    Hu3DModelPosSetV(lbl_1_bss_44->mdl2[idx], &pos);
    Hu3DModelCameraSet(lbl_1_bss_44->mdl2[idx], idx == 0 ? 1 : 2);
}

/* Builds the lane tiles (bss_44->tiles0/tiles1) and the lane models from the layout table. */
void fn_1_22AC(const u8 map[8][5], M728GAME *game)
{
    M728TILE *t0;
    int k; /* int, not s32 (long): s16 * int stored to an s16 is done without sign extensions */
    M728TILE *t1;
    HU3D_MODELID mdlA;
    s32 j;
    s32 i;
    s16 n0;
    s16 idx0;
    s16 idx1;
    HU3D_MODELID mdlB;
    s16 stride;
    s16 n1;
    HU3D_MODELID mdlC;
    const u8 (*tbl)[5] = map;
    Vec pos0;
    Vec pos1;
    Vec pos2;
    Vec pos3;

    mdlA = Hu3DModelCreate(HuDataSelHeapReadNum(0x6A000D, HU_MEMNUM_OVL, HEAP_DATA));
    game->mdlE[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x6A000E, HU_MEMNUM_OVL, HEAP_DATA));
    game->mdlE[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0x6A000F, HU_MEMNUM_OVL, HEAP_DATA));
    mdlC = Hu3DModelCreate(HuDataSelHeapReadNum(0x6A000C, HU_MEMNUM_OVL, HEAP_DATA));
    mdlB = Hu3DModelCreate(HuDataSelHeapReadNum(0x6A0012, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelAttrSet(mdlA, 0x40000002);
    Hu3DModelAttrSet(mdlA, 1);
    Hu3DModelAttrSet(game->mdlE[0], 1);
    Hu3DModelAttrSet(game->mdlE[1], 1);
    Hu3DModelAttrSet(mdlC, 1);
    Hu3DModelAttrSet(mdlB, 1);
    n1 = 3;
    n0 = 0x25;
    stride = 0x28;
    game->n0 = n0;
    game->n1 = n1;
    game->left[1] = n0;
    game->left[0] = n0;
    t0 = game->tiles0 = HuMemDirectMallocNum(HEAP_SYSTEM, n0 * sizeof(M728TILE), HU_MEMNUM_OVL);
    t1 = game->tiles1 = HuMemDirectMallocNum(HEAP_SYSTEM, n1 * sizeof(M728TILE), HU_MEMNUM_OVL);
    idx0 = idx1 = 0;
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 5; j++) {
            switch (tbl[i][j]) {
            case 1:
                Hu3DModelObjPosGet(lbl_1_bss_74, lbl_1_data_2F0[i][j], &t0->pos);
                t0->rot.x = t0->rot.z = 0.0f;
                t0->rot.y = 360.0f * frandf();
                for (k = 0; k < 2; k++) {
                    t0->active[k] = 1;
                    t0->mdl[k] = Hu3DModelLink(mdlA);
                    t0->mdlB[k] = Hu3DModelLink(mdlB);
                    t0->a[k] = 0;
                    t0->b[k] = 0;
                    t0->c[k] = 0;
                    t0->d[k] = 0;
                    Hu3DModelAttrSet(t0->mdl[k], 0x40000002);
                    Hu3DModelAttrSet(t0->mdl[k], 1);
                    Hu3DModelPosSetV(t0->mdl[k], &t0->pos);
                    Hu3DModelPosSetV(t0->mdlB[k], &t0->pos);
                    Hu3DModelRotSetV(t0->mdl[k], &t0->rot);
                    Hu3DModelShadowSet(t0->mdl[k]);
                    Hu3DModelCameraSet(t0->mdl[k], k == 0 ? 1 : 2);
                    t0->col[k] = idx0 + 1 + stride * k;
                    game->mdlObj->mdlId[k * stride + 0x11 + idx0] = t0->mdlB[k];
                }
                idx0++;
                t0++;
                break;
            case 2:
                Hu3DModelObjPosGet(lbl_1_bss_74, lbl_1_data_2F0[i][j], &t1->pos);
                t1->rot.x = t1->rot.z = 0.0f;
                t1->rot.y = 360.0f * frandf();
                for (k = 0; k < 2; k++) {
                    t1->active[k] = 0;
                    t1->mdl[k] = Hu3DModelLink(mdlC);
                    t1->mdlB[k] = Hu3DModelLink(mdlB);
                    Hu3DModelAttrSet(t1->mdl[k], 1);
                    Hu3DModelPosSetV(t1->mdl[k], &t1->pos);
                    Hu3DModelPosSetV(t1->mdlB[k], &t1->pos);
                    Hu3DModelRotSetV(t1->mdl[k], &t1->rot);
                    Hu3DModelShadowSet(t1->mdl[k]);
                    Hu3DModelCameraSet(t1->mdl[k], k == 0 ? 1 : 2);
                    t1->col[k] = n0 * (k + 1) + 1 + idx1 + n1 * k;
                    game->mdlObj->mdlId[k * stride + 0x11 + n0 + idx1] = t1->mdlB[k];
                }
                idx1++;
                t1++;
                break;
            }
        }
    }
    pos0.y = 0.0f;
    pos0.z = lbl_1_data_528;
    pos0.x = 0.0f;
    lbl_1_bss_44->mdl[0] = Hu3DModelLink(mdlA);
    Hu3DModelAttrReset(lbl_1_bss_44->mdl[0], 1);
    Hu3DModelPosSetV(lbl_1_bss_44->mdl[0], &pos0);
    Hu3DModelShadowSet(lbl_1_bss_44->mdl[0]);
    Hu3DModelCameraSet(lbl_1_bss_44->mdl[0], 1);
    pos1.y = 0.0f;
    pos1.z = lbl_1_data_528;
    pos1.x = -170.0f;
    lbl_1_bss_44->mdl[1] = Hu3DModelLink(mdlA);
    Hu3DModelAttrReset(lbl_1_bss_44->mdl[1], 1);
    Hu3DModelPosSetV(lbl_1_bss_44->mdl[1], &pos1);
    Hu3DModelShadowSet(lbl_1_bss_44->mdl[1]);
    Hu3DModelCameraSet(lbl_1_bss_44->mdl[1], 2);
    pos2.y = 0.0f;
    pos2.z = lbl_1_data_528;
    pos2.x = 0.0f;
    lbl_1_bss_44->mdl[2] = Hu3DModelLink(mdlA);
    Hu3DModelAttrReset(lbl_1_bss_44->mdl[2], 1);
    Hu3DModelPosSetV(lbl_1_bss_44->mdl[2], &pos2);
    Hu3DModelShadowSet(lbl_1_bss_44->mdl[2]);
    Hu3DModelCameraSet(lbl_1_bss_44->mdl[2], 2);
    pos3.y = 0.0f;
    pos3.z = lbl_1_data_528;
    pos3.x = 170.0f;
    lbl_1_bss_44->mdl[3] = Hu3DModelLink(mdlA);
    Hu3DModelAttrReset(lbl_1_bss_44->mdl[3], 1);
    Hu3DModelPosSetV(lbl_1_bss_44->mdl[3], &pos3);
    Hu3DModelShadowSet(lbl_1_bss_44->mdl[3]);
    Hu3DModelCameraSet(lbl_1_bss_44->mdl[3], 2);
}

/* Hides the models of the tiles that the layout table marks (mode 0: only the last row). */
void fn_1_2A7C(s32 mode, M728GAME *game)
{
    M728TILE *t0 = game->tiles0;
    M728TILE *t1 = game->tiles1;
    s32 i;
    s32 j;

    if (mode == 0) {
        for (i = 0; i < 8; i++) {
            for (j = 0; j < 5; j++) {
                if (lbl_1_rodata_68[i][j] == 1) {
                    if (i == 7) {
                        Hu3DModelAttrReset(t0->mdl[0], 1);
                        Hu3DModelAttrReset(t0->mdl[1], 1);
                    }
                    t0++;
                } else {
                    t1++;
                }
            }
        }
    } else {
        for (i = 0; i < 8; i++) {
            for (j = 0; j < 5; j++) {
                if (lbl_1_rodata_68[i][j] == 1) {
                    Hu3DModelAttrReset(t0->mdl[0], 1);
                    Hu3DModelAttrReset(t0->mdl[1], 1);
                    t0++;
                } else {
                    Hu3DModelAttrReset(t1->mdl[0], 1);
                    Hu3DModelAttrReset(t1->mdl[1], 1);
                    t1++;
                }
            }
        }
    }
}

/* Picks, per team, which tiles are hazards (flag 2) and which are bonus tiles (flag 1). */
void fn_1_2BC0(M728GAME *game)
{
    M728TILE *tile;
    volatile s32 n1;
    volatile s32 n0;
    s32 team;
    s32 i;
    s32 k;
    s32 c;

    n0 = frandmod(2) + 2;
    n1 = frandmod(2) + 2;
    for (team = 0; team < 2; team++) {
        game->score[team] = 0;
        for (i = 0; i < game->n0; i++) {
            tile = &game->tiles0[i];
            tile->flag[team] = 0;
        }
        game->sel[team] = 2;
        k = frandmod(14);
        tile = &game->tiles0[k];
        tile->flag[team] = 2;
        k = frandmod(10);
        tile = &game->tiles0[k + 14];
        tile->flag[team] = 2;
        c = n0;
        for (i = 0; i < c; i++) {
            k = frandmod(14);
            while (1) {
                tile = &game->tiles0[k];
                if (tile->flag[team] == 0) {
                    tile->flag[team] = 1;
                    break;
                }
                k = (k + 1) % 14;
            }
        }
        c = n1;
        for (i = 0; i < c; i++) {
            k = frandmod(10);
            while (1) {
                tile = &game->tiles0[k + 14];
                if (tile->flag[team] == 0) {
                    tile->flag[team] = 1;
                    break;
                }
                k = (k + 1) % 10;
            }
        }
        c = 2;
        for (i = 0; i < c; i++) {
            k = frandmod(13);
            while (1) {
                tile = &game->tiles0[k + 24];
                if (tile->flag[team] == 0) {
                    tile->flag[team] = 1;
                    break;
                }
                k = (k + 1) % 13;
            }
        }
    }
}

void fn_1_2E58(M728GAME *game)
{
    s32 i;

    MgActorColMapMaskSet(0, 3);
    for (i = 0; i < game->n0; i++) {
        MgActorColMapMaskSet(game->tiles0[i].col[0], 1);
        MgActorColMapMaskSet(game->tiles0[i].col[1], 2);
    }
    for (i = 0; i < game->n1; i++) {
        MgActorColMapMaskSet(game->tiles1[i].col[0], 1);
        MgActorColMapMaskSet(game->tiles1[i].col[1], 2);
    }
}

/* Game manager: loads the stage and lane models, the tiles, collision and particles. */
void fn_1_2F24(OMOBJ *obj)
{
    M728GAME *game = obj->data;
    s16 n1;
    s16 n0;
    s16 stride;
    s32 i;
    s32 j;
    s32 n;
    Vec railPos;
    Vec pos;
    COL_ATTRPARAM param;
    s16 list[100];

    frandom(OSGetTick());
    n0 = 3;
    n1 = 0x25;
    stride = 0x28;
    game->mdlF = Hu3DModelCreate(HuDataSelHeapReadNum(0x6A0013, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelAttrSet(game->mdlF, 0x40000002);
    Hu3DModelAttrSet(game->mdlF, 1);
    game->mdlG[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x6A0011, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelAttrSet(game->mdlG[0], 0x40000002);
    Hu3DModelAttrSet(game->mdlG[0], 1);
    game->mdlG[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0x6A0010, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelAttrSet(game->mdlG[1], 0x40000002);
    Hu3DModelAttrSet(game->mdlG[1], 1);
    game->mdlObj = omAddObjEx(lbl_1_bss_4, 0x7FDA, stride * 2 + 0x11, 0, -1, NULL);
    for (i = 0; i < 5; i++) {
        game->mdlObj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_rodata_54[i], HU_MEMNUM_OVL, HEAP_DATA));
    }
    for (i = 1; i < 6; i++) {
        game->mdlObj->mdlId[i + 4] = Hu3DModelLink(game->mdlObj->mdlId[4]);
    }
    for (i = 0; i < 6; i++) {
        Hu3DModelObjPosGet(game->mdlObj->mdlId[1], lbl_1_data_3FC[i], &pos);
        Hu3DModelPosSetV(game->mdlObj->mdlId[i + 4], &pos);
        Hu3DModelCameraSet(game->mdlObj->mdlId[i + 4], 3);
        Hu3DModelAttrSet(game->mdlObj->mdlId[i + 4], 0x40000001);
    }
    Hu3DModelLightInfoSet(game->mdlObj->mdlId[0], 1);
    Hu3DModelShadowMapSet(game->mdlObj->mdlId[0]);
    Hu3DModelAttrSet(game->mdlObj->mdlId[2], 1);
    Hu3DModelAttrSet(game->mdlObj->mdlId[3], 1);
    game->mdlObj->mdlId[10] = Hu3DModelCreate(HuDataSelHeapReadNum(0x6A0002, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelObjPosGet(game->mdlObj->mdlId[10], lbl_1_data_653, &railPos);
    game->mdlObj->mdlId[11] = Hu3DModelLink(game->mdlObj->mdlId[10]);
    game->mdlObj->mdlId[12] = Hu3DModelLink(game->mdlObj->mdlId[10]);
    Hu3DModelShadowMapSet(game->mdlObj->mdlId[10]);
    Hu3DModelCameraSet(game->mdlObj->mdlId[10], 3);
    Hu3DModelShadowMapSet(game->mdlObj->mdlId[11]);
    Hu3DModelShadowMapSet(game->mdlObj->mdlId[12]);
    game->mdlObj->mdlId[13] = Hu3DModelCreate(HuDataSelHeapReadNum(0x6A0003, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelCameraSet(game->mdlObj->mdlId[13], 1);
    game->mdlObj->mdlId[14] = Hu3DModelCreate(HuDataSelHeapReadNum(0x6A0004, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelCameraSet(game->mdlObj->mdlId[14], 2);
    game->mdlObj->mdlId[15] = Hu3DModelCreate(HuDataSelHeapReadNum(0x6A0005, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelCameraSet(game->mdlObj->mdlId[15], 2);
    game->mdlObj->mdlId[16] = Hu3DModelCreate(HuDataSelHeapReadNum(0x6A0006, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelCameraSet(game->mdlObj->mdlId[16], 2);
    pos.y = pos.z = 0.0f;
    pos.x = -railPos.x;
    Hu3DModelPosSetV(game->mdlObj->mdlId[11], &pos);
    Hu3DModelPosSetV(game->mdlObj->mdlId[14], &pos);
    pos.x = railPos.x;
    Hu3DModelPosSetV(game->mdlObj->mdlId[12], &pos);
    Hu3DModelPosSetV(game->mdlObj->mdlId[16], &pos);
    Hu3DModelCameraSet(game->mdlObj->mdlId[11], 2);
    Hu3DModelCameraSet(game->mdlObj->mdlId[12], 2);
    for (i = 0; i < 4; i++) {
        Hu3DModelShadowSet(game->mdlObj->mdlId[i + 13]);
        Hu3DModelAttrSet(game->mdlObj->mdlId[i + 13], 0x40000002);
    }
    fn_1_22AC(lbl_1_rodata_68, game);
    fn_1_2A7C(0, game);
    fn_1_2BC0(game);
    n = 0;
    list[n++] = game->mdlObj->mdlId[2];
    for (i = 0; i < 2; i++) {
        for (j = 0; j < stride; j++) {
            list[n++] = game->mdlObj->mdlId[i * stride + 0x11 + j];
        }
    }
    MgActorColMapInit(list, n, 4);
    MgActorColMapAttrParamGet(&param, 1);
    param.type = 1;
    param.speed = 1.0f;
    param.yDeviate = 0.0f;
    param.maxDot = 0.0f;
    param.attr = 0;
    MgActorColMapAttrParamSet(&param, 1);
    fn_1_2E58(game);
    for (i = 0; i < 4; i++) {
        Hu3DModelAttrReset(game->mdlObj->mdlId[i + 13], 0x40000002);
    }
    for (i = 0; i < 4; i++) {
        for (n = 0; n < 2; n++) {
            lbl_1_bss_40 = HuDataSelHeapReadNum(0x2B0001, HU_MEMNUM_OVL, HEAP_DATA);
            lbl_1_bss_3C = HuSprAnimRead(lbl_1_bss_40);
            lbl_1_bss_2A[i][n] = Hu3DParManCreate(lbl_1_bss_3C, 100, (HU3D_PARMAN_PARAM *)lbl_1_data_420);
            Hu3DParManAttrSet(lbl_1_bss_2A[i][n], 0x828);
            Hu3DParticleBlendModeSet(Hu3DParManModelIDGet(lbl_1_bss_2A[i][n]), 1);
            Hu3DParManRotSet(lbl_1_bss_2A[i][n], 0.0f, 0.0f, 0.0f);
            Hu3DModelLayerSet(Hu3DParManModelIDGet(lbl_1_bss_2A[i][n]), 1);
            if (i == 0) {
                Hu3DModelCameraSet(Hu3DParManModelIDGet(lbl_1_bss_2A[i][n]), 1);
            } else {
                Hu3DModelCameraSet(Hu3DParManModelIDGet(lbl_1_bss_2A[i][n]), 2);
            }
        }
    }
    game->unk38 = 0;
    fn_1_140(obj, fn_1_37F4);
}

/* Main-phase tile loop: effects, score and sound for the collected tiles. */
void fn_1_37F4(OMOBJ *obj)
{
    M728GAME *game = obj->data;
    M728TILE *tile;
    s32 i;
    s32 k;
    s32 active;
    s16 mdlA;
    s16 mdlB;
    Vec pos;

    if (game->unk38 == 0x3C) {
        for (i = 0; i < 4; i++) {
            for (k = 0; k < 2; k++) {
                Hu3DParManAttrSet(lbl_1_bss_2A[i][k], 1);
            }
        }
    }
    if (game->unk38 == 0x5A) {
        for (i = 0; i < 4; i++) {
            for (k = 0; k < 2; k++) {
                Hu3DParManKill(lbl_1_bss_2A[i][k]);
            }
        }
    }
    if (game->unk38 == 0x78) {
        for (i = 0; i < 4; i++) {
            Hu3DModelKill(game->mdlObj->mdlId[i + 13]);
        }
    }
    if (game->unk38 == 0x13B) {
        Hu3DModelKill(game->mdlObj->mdlId[10]);
        Hu3DModelKill(game->mdlObj->mdlId[11]);
        Hu3DModelKill(game->mdlObj->mdlId[12]);
    }
    if (game->unk38 == 0x140) {
        fn_1_2A7C(1, game);
    }
    MgSeqModeGet() == 5;
    if (MgSeqModeGet() == 7) {
        game->unk38 = 0;
        fn_1_140(obj, fn_1_3EA8);
        return;
    }
    active = 0;
    for (i = 0; i < game->n0; i++) {
        for (k = 0; k < 2; k++) {
            tile = &game->tiles0[i];
            mdlA = tile->a[k];
            mdlB = tile->b[k];
            if (mdlA != 0) {
                active++;
                if (Hu3DMotionEndCheck(mdlA)) {
                    Hu3DModelKill(mdlA);
                    tile->a[k] = 0;
                    tile->c[k] = 1;
                    game->left[k]--;
                    if (tile->flag[k] == 2) {
                        tile->flag[k] = 0;
                        game->score[k] += 3;
                        game->sel[k]--;
                    } else if (tile->flag[k] == 1) {
                        tile->flag[k] = 0;
                        game->score[k] += 1;
                    }
                    if (lbl_1_data_414[k] != 0) {
                        MgScoreValueIntSet(lbl_1_data_414[k], game->score[k]);
                    }
                }
            }
            if (mdlB != 0) {
                if (Hu3DMotionTimeGet(mdlB) == 30.0f) {
                    Hu3DModelPosGet(mdlB, &pos);
                    if (k == 0) {
                        if (tile->flag[k] == 1) {
                            fn_1_3DC(1, &pos, 0x5D4);
                        } else {
                            fn_1_3DC(1, &pos, 0x5D5);
                        }
                    } else if (tile->flag[k] == 1) {
                        fn_1_3DC(2, &pos, 0x5D4);
                    } else {
                        fn_1_3DC(2, &pos, 0x5D5);
                    }
                }
                if (Hu3DMotionEndCheck(mdlB)) {
                    Hu3DModelKill(mdlB);
                    tile->b[k] = 0;
                }
            }
        }
    }
    if (MgSeqModeGet() == 6) {
        if (MgSeqFrameNoGet() >= 0x24 && active == 0) {
            lbl_1_bss_10 = 1;
        }
    }
    game->unk38++;
}

/* Result phase: restores the models and lets the manager object end. */
void fn_1_3EA8(OMOBJ *obj)
{
    M728GAME *game = obj->data;
    M728TILE *tile;
    M728TILE *tile1;
    s32 i;
    s32 k;
    s16 mdlA;
    s16 mdlB;

    game->unk38++;
    if (game->unk38 >= 0x3C && lbl_1_bss_12 != -1) {
        if (lbl_1_bss_12 != 2) {
            Hu3DModelAttrReset(game->mdlObj->mdlId[3], 1);
            Hu3DModelAttrSet(game->mdlObj->mdlId[3], 0x40000001);
            Hu3DModelAttrReset(game->mdlObj->mdlId[3], 0x40000002);
            for (i = 0; i < game->n0; i++) {
                tile = &game->tiles0[i];
                MgActorColMapMaskSet(tile->col[0], 0);
                MgActorColMapMaskSet(tile->col[1], 0);
                Hu3DModelAttrSet(tile->mdl[0], 1);
                Hu3DModelAttrSet(tile->mdl[1], 1);
                for (k = 0; k < 2; k++) {
                    mdlA = tile->a[k];
                    mdlB = tile->b[k];
                    if (mdlA != 0) {
                        Hu3DModelAttrSet(mdlA, 1);
                    }
                    if (mdlB != 0) {
                        Hu3DModelAttrSet(mdlB, 1);
                    }
                }
            }
            for (i = 0; i < game->n1; i++) {
                tile1 = &game->tiles1[i];
                MgActorColMapMaskSet(tile1->col[0], 0);
                MgActorColMapMaskSet(tile1->col[1], 0);
                Hu3DModelAttrSet(tile1->mdl[0], 1);
                Hu3DModelAttrSet(tile1->mdl[1], 1);
            }
        }
        fn_1_140(obj, NULL);
        return;
    }
}

/* Puts the effect models on a tile for team k when a player runs over it. */
void fn_1_4074(s16 team, M728TILE *tile)
{
    s16 k = team;
    s32 n;

    tile->a[k] = Hu3DModelLink(lbl_1_bss_44->mdlF);
    Hu3DModelPosSetV(tile->a[k], &tile->pos);
    Hu3DModelRotSetV(tile->a[k], &tile->rot);
    Hu3DModelAttrReset(tile->a[k], 0x40000002);
    Hu3DModelAttrReset(tile->a[k], 1);
    Hu3DModelCameraSet(tile->a[k], k == 0 ? 1 : 2);
    if ((n = tile->flag[k]) > 0) {
        tile->b[k] = Hu3DModelLink(lbl_1_bss_44->mdlG[n - 1]);
        Hu3DModelPosSetV(tile->b[k], &tile->pos);
        Hu3DModelAttrReset(tile->b[k], 0x40000002);
        Hu3DModelAttrReset(tile->b[k], 1);
        Hu3DModelCameraSet(tile->b[k], k == 0 ? 1 : 2);
    }
    MgActorColMapMaskSet(tile->col[k], 0);
    Hu3DModelAttrSet(tile->mdl[k], 1);
    tile->active[k] = 0;
}

/* Player mode 0: walk/run motion by speed, jump on button. */
void fn_1_4268(MGPLAYER *p)
{
    s16 mot;
    f32 spd;

    if (p->actor->colGroundAttr & 0x407F) {
        if (MgPlayerAttrCheck(p, 1) == 0 && (HuPadBtnDown[p->padNo] & 0x100)) {
            MgPlayerModeSet(p, 3);
        } else if (p->actionFlag & 1) {
            spd = p->actor->push.x * p->actor->push.x + p->actor->push.z * p->actor->push.z;
            if (spd > 25.0f) {
                mot = 2;
                lbl_1_bss_18[p->playerNo]->speed = 1.6f;
            } else if (spd > 0.001) {
                mot = 1;
                lbl_1_bss_18[p->playerNo]->speed = 1.1f;
            } else {
                mot = 0;
                lbl_1_bss_18[p->playerNo]->speed = 1.1f;
            }
            if (p->motNo != mot) {
                CharMotionShiftSet(p->charNo, p->omObj->mtnId[mot], 0.0f, 5.0f, 0x40000001);
                p->motNo = mot;
            }
        }
    }
    CharMotionSpeedSet(p->charNo, lbl_1_bss_18[p->playerNo]->speed);
    Hu3DMotionSpeedSet(p->actor->mdlId, lbl_1_bss_18[p->playerNo]->speed);
}

/* Player mode 3: jump animation. */
void fn_1_44A0(MGPLAYER *p)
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

/* Switches the player to a motion if it is not already playing. */
void fn_1_45FC(M728PLAYER *p, s32 motion, f32 speed, u32 attr)
{
    if (p->motion != motion) {
        p->motion = motion;
        CharMotionShiftSet(p->charNo, p->mg->omObj->mtnId[motion], 0.0f, speed, attr);
    }
}

/* Player setup: team, character, hook model and start position. */
void fn_1_4678(OMOBJ *obj)
{
    M728PLAYER *p = obj->data;
    MGPLAYERPARAM param = { 0.0f, 0.0f, 0, 0, NULL, 0, 0, NULL };
    s32 cam;
    char *hook;

    p->timer = 0;
    p->charNo = GwPlayerConf[p->no].charNo;
    p->team = GwPlayerConf[p->no].grp == 0 ? 0 : 1;
    p->dif = GwPlayerConf[p->no].dif;
    p->state = 0;
    p->win = 0;
    cam = p->team == 0 ? 1 : 2;
    if (p->team == 0) {
        p->order = 0;
    } else {
        p->order = lbl_1_bss_14++;
    }
    ((f32 *)&param)[0] = 150.0f;
    ((f32 *)&param)[1] = 80.0f;
    param.param = p->no;
    param.type = 0;
    param.attr = 0;
    param.correctHookParam = 0;
    param.narrowHook = NULL;
    param.correctHook = NULL;
    p->mg = MgPlayerCreate(p->no, &param, 4, cam, 1, lbl_1_data_5C4);
    MgPlayerModeFuncSet(p->mg, lbl_1_data_5E4);
    p->speed = 1.1f;
    p->iscom = GwPlayerConf[p->no].iscom;
    p->target = NULL;
    p->unk66 = 0;
    p->mode = 0;
    p->hist[0] = p->hist[1] = NULL;
    MgPlayerComStkOn(p->mg);
    MgActorColMaskSet(p->mg->actor, p->team == 0 ? 1 : 2);
    Hu3DModelCameraSet(p->mg->actor->mdlId, cam);
    hook = CharModelItemHookGet(p->charNo, 4, 0);
    if (p->team == 0) {
        p->hookMdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x6A0014, HU_MEMNUM_OVL, HEAP_DATA));
    } else {
        p->hookMdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x6A0015, HU_MEMNUM_OVL, HEAP_DATA));
    }
    Hu3DModelHookSet(p->mg->actor->mdlId, hook, p->hookMdl);
    Hu3DModelShadowSet(p->mg->actor->mdlId);
    Hu3DModelShadowSet(p->hookMdl);
    MgActorPosSet(p->mg->actor, &lbl_1_data_4F4[p->order]);
    p->pos = lbl_1_data_4F4[p->order];
    p->pos.y = 0.0f;
    MgActorRotYSet(p->mg->actor, 180.0f);
    if (p->motion != 0) {
        p->motion = 0;
        CharMotionShiftSet(p->charNo, p->mg->omObj->mtnId[0], 0.0f, 5.0f, 0x40000001);
    }
    p->mg->actor->gravity = 0.0f;
    Hu3DModelAttrSet(p->mg->actor->mdlId, 1);
    fn_1_140(obj, fn_1_4C44);
}

/* Places the player on the start lane model. */
void fn_1_4A80(M728PLAYER *p)
{
    Vec pos;
    Vec q;

    Hu3DMotionCalc(lbl_1_bss_44->mdlObj->mdlId[p->order + 13]);
    Hu3DModelObjPosGet(lbl_1_bss_44->mdlObj->mdlId[p->order + 13], lbl_1_data_663, &pos);
    pos.z += -60.0f;
    MgActorPosSetRaw(p->mg->actor, &pos);
    MgActorRotYSet(p->mg->actor, 180.0f);
    Hu3DModelPosSetV(p->mg->actor->mdlId, &pos);
    Hu3DModelAttrReset(p->mg->actor->mdlId, 1);
    p->pos2 = pos;
    Hu3DModelObjPosGet(lbl_1_bss_44->mdlObj->mdlId[p->order + 13], lbl_1_data_675, &q);
    Hu3DParManPosSet(lbl_1_bss_2A[p->order][0], q.x, q.y, q.z);
    Hu3DModelObjPosGet(lbl_1_bss_44->mdlObj->mdlId[p->order + 13], lbl_1_data_683, &q);
    Hu3DParManPosSet(lbl_1_bss_2A[p->order][1], q.x, q.y, q.z);
}

/* Player intro: placement on the ride, jump arc onto the lane, pop-in effects, walk to the start. */
void fn_1_4C44(OMOBJ *obj)
{
    M728PLAYER *p = obj->data;
    Vec v;
    f32 mid;
    f32 t2;
    f32 rot;
    f32 k;
    f32 t;

    p->timer++;
    v.x = v.y = v.z = 0.0f;
    if (p->timer < 0x3C) {
        fn_1_4A80(p);
    } else if (p->timer == 0x3C) {
        fn_1_4A80(p);
        omVibrate(p->mg->playerNo, 7, 7, 3);
        p->pos2.y += 20.0f;
        p->pos2.z -= 10.0f;
        v = p->pos2;
        MgActorPosSetRaw(p->mg->actor, &v);
    } else if (p->timer == 0x3D) {
        p->pos2.y += 20.0f;
        p->pos2.z -= 10.0f;
        v = p->pos2;
        MgActorPosSetRaw(p->mg->actor, &v);
    } else if (p->timer < 0x70) {
        v.x = p->pos2.x;
        v.z = p->pos2.z + (p->timer - 0x34) * (lbl_1_data_4F4[p->order].z - p->pos2.z) / 60.0f;
        mid = (p->pos2.z + lbl_1_data_4F4[p->order].z) / 2.0f;
        k = 200.0f / ((mid - lbl_1_data_4F4[p->order].z) * (mid - lbl_1_data_4F4[p->order].z));
        v.y = 200.0f - k * ((mid - v.z) * (mid - v.z));
        MgActorPosSetRaw(p->mg->actor, &v);
    } else if (p->timer == 0x70) {
        omVibrate(p->mg->playerNo, 4, 7, 3);
        MgActorPosSetRaw(p->mg->actor, &lbl_1_data_4F4[p->order]);
        p->pos = lbl_1_data_4F4[p->order];
        p->pos.y = 0.0f;
    } else if (p->timer == 0x78) {
        MgPlayerModeSet(p->mg, 3);
    } else if (p->timer < 0x12C) {
        if (p->timer - 0x78 == 0x12) {
            Hu3DModelKill(lbl_1_bss_44->mdl[p->order]);
            lbl_1_bss_44->mdl[p->order] = 0;
            if (p->order == 0) {
                v.x = 0.0f;
                v.y = 0.0f;
                v.z = lbl_1_data_528;
                fn_1_3DC(1, &v, 0x5D1);
                omVibrate(p->mg->playerNo, 10, 7, 3);
                fn_1_2108(p->order, lbl_1_bss_44->mdlF);
            } else {
                switch (p->order) {
                case 1:
                    v.x = -170.0f;
                    break;
                case 3:
                    v.x = 170.0f;
                    break;
                default:
                    v.x = 0.0f;
                    break;
                }
                v.y = 0.0f;
                v.z = lbl_1_data_528;
                fn_1_3DC(2, &v, 0x5D2);
                omVibrate(p->mg->playerNo, 5, 7, 3);
                fn_1_1FA8(p->order, lbl_1_bss_44->mdlE[0]);
            }
        } else if (p->timer - 0x78 == 0x38) {
            if (p->order != 0) {
                MgPlayerModeSet(p->mg, 3);
            }
        } else if (p->timer - 0x78 == 0x4A) {
            if (p->order != 0) {
                Hu3DModelKill(lbl_1_bss_44->mdl[p->order]);
                lbl_1_bss_44->mdl[p->order] = 0;
                switch (p->order) {
                case 1:
                    v.x = -170.0f;
                    break;
                case 3:
                    v.x = 170.0f;
                    break;
                default:
                    v.x = 0.0f;
                    break;
                }
                v.y = 0.0f;
                v.z = lbl_1_data_528;
                fn_1_3DC(2, &v, 0x5D2);
                omVibrate(p->mg->playerNo, 5, 7, 3);
                fn_1_1FA8(p->order, lbl_1_bss_44->mdlE[1]);
            }
        } else if (p->timer - 0x78 == 0x70) {
            if (p->order != 0) {
                MgPlayerModeSet(p->mg, 3);
            }
        } else if (p->timer - 0x78 == 0x82) {
            if (p->order != 0) {
                Hu3DModelKill(lbl_1_bss_44->mdl[p->order]);
                lbl_1_bss_44->mdl[p->order] = 0;
                switch (p->order) {
                case 1:
                    v.x = -170.0f;
                    break;
                case 3:
                    v.x = 170.0f;
                    break;
                default:
                    v.x = 0.0f;
                    break;
                }
                v.y = 0.0f;
                v.z = lbl_1_data_528;
                fn_1_3DC(2, &v, 0x5D1);
                omVibrate(p->mg->playerNo, 10, 7, 3);
                fn_1_2108(p->order, lbl_1_bss_44->mdlF);
            }
        }
        if (lbl_1_bss_44->mdl2[p->order] != 0) {
            if (Hu3DMotionEndCheck(lbl_1_bss_44->mdl2[p->order])) {
                Hu3DModelKill(lbl_1_bss_44->mdl2[p->order]);
                lbl_1_bss_44->mdl2[p->order] = 0;
            }
        }
    } else if (p->timer == 0x12C) {
        MgActorColAttrSet(p->mg->actor, 6);
        fn_1_45FC(p, 1, 1.0f, 0x40000001);
    } else if (p->timer <= 0x190) {
        if (p->timer < 0x154) {
            t = (p->timer - 0x12C) / 40.0f;
            v.z = lbl_1_data_4F4[p->order].z - lbl_1_data_524 * t;
            v.x = lbl_1_data_4F4[p->order].x;
            MgActorPosSetRaw(p->mg->actor, &v);
            p->pos = v;
        } else {
            t2 = (p->timer - 0x154) / 60.0f;
            v.z = lbl_1_data_4F4[p->order].z - lbl_1_data_524 + t2 * (lbl_1_data_52C[p->order].z - (lbl_1_data_4F4[p->order].z - lbl_1_data_524));
            v.x = lbl_1_data_4F4[p->order].x + t2 * (lbl_1_data_52C[p->order].x - lbl_1_data_4F4[p->order].x);
            MgActorPosSetRaw(p->mg->actor, &v);
            p->pos = v;
            rot = 90.0 + 180.0 * (-atan2f(lbl_1_data_52C[p->order].z - (lbl_1_data_4F4[p->order].z - lbl_1_data_524), lbl_1_data_52C[p->order].x - lbl_1_data_4F4[p->order].x) / 3.141592653589793);
            MgActorRotYSet(p->mg->actor, rot);
        }
        if (p->timer == 0x190) {
            MgActorRotYSet(p->mg->actor, 180.0f);
            fn_1_45FC(p, 0, 5.0f, 0x40000001);
        }
    }
    if (MgSeqModeGet() == 5) {
        MgActorColAttrReset(p->mg->actor, 6);
        p->mg->actor->gravity = 150.0f;
        p->timer = 0;
        fn_1_140(obj, fn_1_63BC);
        return;
    }
}

void fn_1_63BC(OMOBJ *obj)
{
    M728PLAYER *p = obj->data;

    if (MgSeqModeGet() == 5) {
        MgPlayerComStkOff(p->mg);
        fn_1_140(obj, fn_1_689C);
        return;
    }
}

/* Finds the tile in tiles0 right in front of the player (80 units ahead), if it is active for the player's team. */
M728TILE *fn_1_6418(M728PLAYER *p)
{
    Vec *ppos = &p->mg->actor->pos;
    f32 rot = p->mg->actor->rotY;
    Vec off;
    M728TILE *tile;
    f32 dx;
    f32 dz;
    s32 i;

    off.x = 80.0 * sin(3.141592653589793 * rot / 180.0);
    off.y = 0.0f;
    off.z = 80.0 * cos(3.141592653589793 * rot / 180.0);
    off.x += ppos->x;
    off.y += ppos->y;
    off.z += ppos->z;
    for (i = 0; i < lbl_1_bss_44->n0; i++) {
        tile = &lbl_1_bss_44->tiles0[i];
        if (tile->active[p->team] != 0) {
            dx = off.x - tile->pos.x;
            dz = off.z - tile->pos.z;
            if (dx < 10.0f + lbl_1_bss_58 && -dx < 10.0f + lbl_1_bss_58 && dz < 10.0f + lbl_1_bss_58 && -dz < 10.0f + lbl_1_bss_58) {
                return tile;
            }
        }
    }
    return NULL;
}

/* Same as fn_1_6418 for tiles1 (no active check). */
M728TILE *fn_1_6664(M728PLAYER *p)
{
    Vec *ppos = &p->mg->actor->pos;
    f32 rot = p->mg->actor->rotY;
    Vec off;
    M728TILE *tile;
    f32 dx;
    f32 dz;
    s32 i;

    off.x = 80.0 * sin(3.141592653589793 * rot / 180.0);
    off.y = 0.0f;
    off.z = 80.0 * cos(3.141592653589793 * rot / 180.0);
    off.x += ppos->x;
    off.y += ppos->y;
    off.z += ppos->z;
    for (i = 0; i < lbl_1_bss_44->n1; i++) {
        tile = &lbl_1_bss_44->tiles1[i];
        dx = off.x - tile->pos.x;
        dz = off.z - tile->pos.z;
        if (dx < 10.0f + lbl_1_bss_58 && -dx < 10.0f + lbl_1_bss_58 && dz < 10.0f + lbl_1_bss_58 && -dz < 10.0f + lbl_1_bss_58) {
            return tile;
        }
    }
    return NULL;
}


/* Player main control: jump hits on the lane tiles, COM input, field clamp, finish. */
void fn_1_689C(OMOBJ *obj)
{
    M728PLAYER *p = obj->data;
    Vec pos;

    if (p->mg->mode == 3) {
        if (p->state == 0) {
            p->state = 2;
            p->sub = 0;
        } else if (p->state == 2) {
            if (p->sub == 0x12) {
                M728TILE *tile = fn_1_6418(p);
                s32 k;

                if (tile != NULL) {
                    if (p->order == 0) {
                        k = 0;
                        tile->d[k] = 3;
                    } else {
                        k = 1;
                        tile->d[k]++;
                    }
                    if (tile->d[k] >= 3) {
                        if (p->team == 0) {
                            fn_1_3DC(1, &tile->pos, 0x5D1);
                        } else {
                            fn_1_3DC(2, &tile->pos, 0x5D1);
                        }
                        fn_1_4074(p->team, tile);
                        omVibrate(p->mg->playerNo, 10, 7, 3);
                        p->state = 1;
                    } else if (tile->d[k] >= 1) {
                        fn_1_3DC(2, &tile->pos, 0x5D2);
                        omVibrate(p->mg->playerNo, 5, 7, 3);
                        Hu3DModelKill(tile->mdl[k]);
                        if (tile->d[k] == 1) {
                            tile->mdl[k] = Hu3DModelLink(lbl_1_bss_44->mdlE[0]);
                        } else {
                            tile->mdl[k] = Hu3DModelLink(lbl_1_bss_44->mdlE[1]);
                        }
                        Hu3DModelAttrSet(tile->mdl[k], 0x40000002);
                        Hu3DModelAttrReset(tile->mdl[k], 1);
                        Hu3DModelPosSetV(tile->mdl[k], &tile->pos);
                        Hu3DModelRotSetV(tile->mdl[k], &tile->rot);
                        Hu3DModelShadowSet(tile->mdl[k]);
                        Hu3DModelCameraSet(tile->mdl[k], k == 0 ? 1 : 2);
                    }
                }
            }
            if (p->sub == 0xE) {
                f32 rotY;
                M728TILE *tile2 = fn_1_6664(p);
                s16 eff;

                if (tile2 != NULL) {
                    s32 k; // MATCH HACK

                    if (p->order == 0) {
                        k = 0;
                    } else {
                        k = 1;
                    }
                    if (p->team == 0) {
                        fn_1_3DC(1, &tile2->pos, 0x5D3);
                    } else {
                        fn_1_3DC(2, &tile2->pos, 0x5D3);
                    }
                    omVibrate(p->mg->playerNo, 15, 7, 3);
                    CharModelAttrSet(p->mg->charNo, 0x40000002);
                    CharModelAttrSet(p->mg->charNo, 0x40000004);
                    CharModelAttrReset(p->mg->charNo, 0x40000002);
                    if (p->order == 0) {
                        eff = 1;
                    } else {
                        eff = 2;
                    }
                    {
                        Vec hitPos;
                        Vec rot;
                        MgActorPosGet(p->mg->actor, &hitPos);
                        hitPos.y = 200.0f;
                        MgActorRotYGet(p->mg->actor, &rotY);
                        hitPos.x += 80.0 * sin(3.141592653589793 * rotY / 180.0);
                        hitPos.z += 80.0 * cos(3.141592653589793 * rotY / 180.0);
                        rot.z = 0.0f;
                        rot.y = 180.0f + rotY;
                        rot.x = 0.0f;
                        CharEffectHitCreate(eff, &hitPos, &rot);
                    }
                }
            }
            p->sub++;
        }
    } else {
        p->state = 0;
        p->sub = 0;
        if (p->iscom != 0) {
            fn_1_8A9C(obj);
        }
    }
    MgActorPosGet(p->mg->actor, &pos);
    if (p->pos.z < pos.z && pos.z > lbl_1_bss_48) {
        pos.z = lbl_1_bss_48 - 5.0f;
    }
    if (p->pos.z > pos.z && pos.z < lbl_1_bss_4C) {
        pos.z = 5.0f + lbl_1_bss_4C;
    }
    if (p->pos.x < pos.x && pos.x > lbl_1_bss_50) {
        pos.x = lbl_1_bss_50 - 5.0f;
    }
    if (p->pos.x > pos.x && pos.x < lbl_1_bss_54) {
        pos.x = 5.0f + lbl_1_bss_54;
    }
    p->pos = pos;
    MgActorPosSetRaw(p->mg->actor, &pos);
    if (MgSeqModeGet() == 6) {
        MgPlayerComStkOn(p->mg);
        MgActorColAttrSet(p->mg->actor, 4);
        MgActorRotYGet(p->mg->actor, &p->rotStart);
        if (p->motion != 0) {
            p->motion = 0;
            CharMotionShiftSet(p->charNo, p->mg->omObj->mtnId[0], 0.0f, 1.0f, 0x40000001);
        }
        p->timer = 0;
        fn_1_140(obj, fn_1_7840);
        return;
    }
}

/* Finish animation: spin, smoke puff, hop. */
void fn_1_7840(OMOBJ *obj)
{
    M728PLAYER *p = obj->data;
    s16 cam;
    Vec pos;

    p->timer++;
    if (p->timer == 1 && p->motion != 1) {
        p->motion = 1;
        CharMotionShiftSet(p->charNo, p->mg->omObj->mtnId[1], 0.0f, 1.0f, 0x40000001);
    }
    if (p->timer <= 0x2D) {
        MgActorRotYSet(p->mg->actor, p->rotStart * (0x2D - p->timer) / 45.0f);
    }
    if (p->timer == 0x3C) {
        if (p->order == 0) {
            cam = 1;
        } else {
            cam = 2;
        }
        Hu3DModelObjPosGet(p->mg->actor->mdlId, lbl_1_data_692, &pos);
        pos.y += 100.0f;
        CharEffectSmokeCreateScale(cam, &pos, 1.0f);
        Hu3DModelHookReset(p->mg->actor->mdlId);
        Hu3DModelAttrSet(p->hookMdl, 1);
    }
    if (p->timer == 0x46 && p->motion != 4) {
        p->motion = 4;
        CharMotionShiftSet(p->charNo, p->mg->omObj->mtnId[4], 0.0f, 2.0f, 0x40000001);
    }
    if (MgSeqModeGet() == 7) {
        p->timer = 0;
        if (lbl_1_bss_12 != 2) {
            fn_1_140(obj, fn_1_7A78);
            return;
        }
        fn_1_140(obj, fn_1_7B8C);
        return;
    }
}

void fn_1_7A78(OMOBJ *obj)
{
    M728PLAYER *p = obj->data;
    Vec pos;

    p->timer++;
    if (p->timer == 0x3C) {
        if (p->win != 0) {
            Hu3DModelCameraSet(p->mg->actor->mdlId, 1);
            Hu3DModelObjPosGet(lbl_1_bss_44->mdlObj->mdlId[1], lbl_1_data_584[p->order], &pos);
            MgActorPosSet(p->mg->actor, &pos);
        } else {
            Hu3DModelCameraSet(p->mg->actor->mdlId, 2);
        }
        MgActorRotYSet(p->mg->actor, 0.0f);
    }
    if (MgSeqModeGet() == 8) {
        MgPlayerDespawn(p->mg);
        fn_1_140(obj, fn_1_7BDC);
        return;
    }
}

void fn_1_7B8C(OMOBJ *obj)
{
    void *work = obj->data;

    if (MgSeqModeGet() == 8) {
        fn_1_140(obj, fn_1_7BDC);
        return;
    }
}

/* Winner/loser pose. */
void fn_1_7BDC(OMOBJ *obj)
{
    M728PLAYER *p = obj->data;

    if (p->win != 0) {
        if (p->motion != 5) {
            p->motion = 5;
            CharMotionShiftSet(p->charNo, p->mg->omObj->mtnId[5], 0.0f, 4.0f, 0);
        }
    } else if (p->motion != 6) {
        p->motion = 6;
        CharMotionShiftSet(p->charNo, p->mg->omObj->mtnId[6], 0.0f, 4.0f, 0);
    }
}

/* Remembers a tile as recently targeted (two-entry history). */
void fn_1_7CB0(M728PLAYER *p, M728TILE *tile)
{
    if (p->hist[0] != NULL) {
        if (p->hist[1] != NULL) {
            p->hist[0] = p->hist[1];
            p->hist[1] = tile;
        } else {
            p->hist[1] = tile;
        }
    } else if (p->hist[1] != NULL) {
        p->hist[0] = p->hist[1];
        p->hist[1] = tile;
    } else {
        p->hist[0] = tile;
    }
}

s16 fn_1_7D10(M728PLAYER *p, M728TILE *tile)
{
    if (p->hist[0] == tile || p->hist[1] == tile) {
        return 1;
    }
    return 0;
}

void fn_1_7D38(M728PLAYER *p)
{
    p->hist[0] = p->hist[1] = NULL;
}

/* COM: picks a random tile in tiles0 that was not targeted recently and is active for the team. */
M728TILE *fn_1_7D48(M728PLAYER *p)
{
    M728TILE *tile = NULL;
    s16 i;
    s16 r;

    for (i = 0; i < 0x20; i++) {
        r = frandmod(lbl_1_bss_44->n0);
        if (r < lbl_1_bss_44->n0) {
            tile = &lbl_1_bss_44->tiles0[r];
            if (fn_1_7D10(p, tile)) {
                tile = NULL;
            } else if (tile->active[p->team] != 0) {
                break;
            }
        }
    }
    return tile;
}

/* COM: nearest tile that is active for team 0 and not recently targeted. */
M728TILE *fn_1_7E30(M728PLAYER *p)
{
    M728TILE *best = NULL;
    f32 min = 3.4028235e+37f;
    M728TILE *tile;
    f32 sq;
    Vec d;
    s16 i;

    for (i = 0; i < lbl_1_bss_44->n0; i++) {
        tile = &lbl_1_bss_44->tiles0[i];
        if (tile->active[0] != 0 && p->target != tile && !fn_1_7D10(p, tile)) {
            PSVECSubtract(&tile->pos, &p->pos, &d);
            d.y = 0.0f;
            sq = PSVECSquareMag(&d);
            if (sq < min) {
                min = sq;
                best = tile;
            }
        }
    }
    return best;
}

/* Same for team 1, skipping tiles another team 1 player is already heading for. */
M728TILE *fn_1_7F5C(M728PLAYER *p)
{
    M728TILE *best = NULL;
    f32 min = 3.4028235e+37f;
    M728TILE *tile;
    f32 sq;
    Vec d;
    s16 i;
    s16 j;
    s16 found;

    for (i = 0; i < lbl_1_bss_44->n0; i++) {
        tile = &lbl_1_bss_44->tiles0[i];
        if (tile->active[1] != 0) {
            found = 0;
            if (p->target != tile && !fn_1_7D10(p, tile)) {
                for (j = 0; j < 4; j++) {
                    if (lbl_1_bss_18[j]->team != 0 && p->order != lbl_1_bss_18[j]->order && lbl_1_bss_18[j]->target == tile) {
                        found = 1;
                        break;
                    }
                }
                if (found == 0) {
                    PSVECSubtract(&tile->pos, &p->pos, &d);
                    d.y = 0.0f;
                    sq = PSVECSquareMag(&d);
                    if (sq < min) {
                        min = sq;
                        best = tile;
                    }
                }
            }
        }
    }
    return best;
}

/* COM reaction time (frames) from the team/difficulty table. */
s16 fn_1_812C(M728PLAYER *p)
{
    return lbl_1_data_30[p->team][p->dif][0] + (s16)(lbl_1_data_30[p->team][p->dif][0] * (0.5f - frandf()));
}

s16 fn_1_81F8(M728PLAYER *p)
{
    return lbl_1_data_30[p->team][p->dif][2] + (s16)(lbl_1_data_30[p->team][p->dif][2] * (0.5f - frandf()));
}

/* COM: true if a team 1 player (other than this one) is within 85 units. */
s32 fn_1_8858(M728PLAYER *p)
{
    Vec a;
    Vec b;
    Vec d;
    s32 i;

    if (p->team == 0) {
        return 0;
    }
    a = p->pos;
    a.y = 0.0f;
    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_18[i]->team != 0 && p->order != lbl_1_bss_18[i]->order) {
            b = lbl_1_bss_18[i]->pos;
            b.y = 0.0f;
            PSVECSubtract(&a, &b, &d);
            if (PSVECSquareMag(&d) < 7225.0f) {
                return 1;
            }
        }
    }
    return 0;
}

/* COM: nearest tile that is active for the player's team. */
M728TILE *fn_1_8994(M728PLAYER *p)
{
    M728TILE *best = NULL;
    f32 min = 3.4028235e+37f;
    s16 i;
    M728TILE *tile;
    f32 sq;
    Vec d;

    for (i = 0; i < lbl_1_bss_44->n0; i++) {
        tile = &lbl_1_bss_44->tiles0[i];
        if (tile->active[p->team] != 0) {
            PSVECSubtract(&tile->pos, &p->pos, &d);
            d.y = 0.0f;
            sq = PSVECSquareMag(&d);
            if (sq < min) {
                min = sq;
                best = tile;
            }
        }
    }
    return best;
}

/* COM: picks the next destination. mode 0: a tile (random or nearest), mode 1: wander near the player. */
#pragma inline_max_size(200)
void fn_1_82C4(M728PLAYER *p, s16 mode)
{
    s32 team;
    Vec d1;
    Vec d2;

    if (mode != 0) {
        team = p->team; // MATCH HACK
        MgActorPosGet(p->mg->actor, &p->tgtPos);
        p->tgtPos.y = 0.0f;
        switch (mode) {
        case 1:
            if (p->tgtPos.x < (lbl_1_bss_6C + lbl_1_bss_70) / 2.0f) {
                p->tgtPos.x = p->tgtPos.x + 2.0f * lbl_1_bss_58;
            } else {
                p->tgtPos.x = p->tgtPos.x - 2.0f * lbl_1_bss_58;
            }
            if (p->tgtPos.x < lbl_1_bss_70 - 100.0f) {
                p->tgtPos.x = lbl_1_bss_70 - 100.0f;
            } else if (p->tgtPos.x > 100.0f + lbl_1_bss_6C) {
                p->tgtPos.x = 100.0f + lbl_1_bss_6C;
            }
            if (p->tgtPos.z < (lbl_1_bss_64 + lbl_1_bss_68) / 2.0f) {
                p->tgtPos.z = p->tgtPos.z + 2.0f * lbl_1_bss_58;
            } else {
                p->tgtPos.z = p->tgtPos.z - 2.0f * lbl_1_bss_58;
            }
            if (p->tgtPos.z < lbl_1_bss_68 - 100.0f) {
                p->tgtPos.z = lbl_1_bss_68 - 100.0f;
            } else if (p->tgtPos.z > 100.0f + lbl_1_bss_64) {
                p->tgtPos.z = 100.0f + lbl_1_bss_64;
            }
            break;
        }
        PSVECSubtract(&p->tgtPos, &p->mg->actor->pos, &d1);
        p->moveTime = (s16)(s32)(1.4f * (PSVECMag(&d1) / 5.6f));
        p->moveCnt = 0;
    } else {
        if (frandf() < lbl_1_data_B0[p->dif]) {
            p->target = fn_1_7D48(p);
        } else if (p->team == 0) {
            p->target = fn_1_7E30(p);
        } else {
            p->target = fn_1_7F5C(p);
        }
        if (p->target != NULL) {
            PSVECSubtract(&p->target->pos, &p->mg->actor->pos, &d2);
            p->moveTime = (s16)(s32)(1.4f * (PSVECMag(&d2) / 5.6f));
            p->moveCnt = 0;
        }
    }
    p->mode = mode;
}
#pragma inline_max_size(512) /* back to the default */

/* COM input for a player: walk to the current tile target, jump when next to it, pick new targets. */
void fn_1_8A9C(OMOBJ *obj)
{
    M728PLAYER *p = obj->data;
    Vec tpos;
    Vec aPos;
    Vec dir;

    if (p->wait > 0) {
        p->wait--;
    } else if (p->mode != 0) {
        aPos = p->mg->actor->pos;
        aPos.y = 0.0f;
        PSVECSubtract(&aPos, &p->tgtPos, &dir);
        if (PSVECSquareMag(&dir) < 3600.0f) {
            p->mode++;
            if (p->mode >= 3) {
                p->target = NULL;
                p->mode = 0;
            } else {
                fn_1_82C4(p, p->mode);
            }
        } else {
            p->moveTime--;
            if (p->moveTime <= 0) {
                p->wait = fn_1_812C(p);
                fn_1_82C4(p, 1);
                p->unk66 = 0;
            } else {
                Vec d2;

                if (p->mg->actor->colGroundAttr & 0x100) {
                    u16 n = p->mg->actor->colMesh;

                    if (p->team == 1) {
                        n -= 0x28;
                    }
                    if (n >= 1 && n < lbl_1_bss_44->n0 + 1) {
                        p->target = &lbl_1_bss_44->tiles0[n - 1];
                        PSVECSubtract(&p->target->pos, &p->mg->actor->pos, &dir);
                        p->moveTime = (s16)(s32)(1.4f * (PSVECMag(&dir) / 5.6f));
                        p->moveCnt = 0;
                        p->unk66 = 0;
                        p->mode = 0;
                        return;
                    }
                }
                if (fn_1_8858(p)) {
                    fn_1_82C4(p, 1);
                    p->unk66 = 0;
                    return;
                }
                PSVECSubtract(&aPos, &p->lastPos, &d2);
                d2.y = 0.0f;
                if (PSVECSquareMag(&d2) < 50.0f) {
                    p->moveCnt++;
                    if (p->moveCnt > 10) {
                        p->wait = fn_1_812C(p);
                        fn_1_82C4(p, 1);
                        p->unk66 = 0;
                        return;
                    }
                } else {
                    p->lastPos = aPos;
                    p->moveCnt = 0;
                }
                PSVECNormalize(&dir, &dir);
                PSVECScale(&dir, &dir, 80.0f);
                MgPlayerPadSet(p->mg, -dir.x, dir.z, 0, 0);
            }
        }
    } else if (p->target == NULL) {
        fn_1_82C4(p, 0);
        p->unk66 = 1;
    } else if (p->target->active[p->team] == 0) {
        p->target = NULL;
    } else {
        tpos = p->target->pos;
        aPos = p->mg->actor->pos;
        tpos.y = aPos.y = 0.0f;
        PSVECSubtract(&aPos, &tpos, &dir);
        if (dir.x < 80.0f + lbl_1_bss_58 && -dir.x < 80.0f + lbl_1_bss_58 && dir.z < 80.0f + lbl_1_bss_58 && -dir.z < 80.0f + lbl_1_bss_58) {
            if (fn_1_8994(p) == p->target) {
                PSVECNormalize(&dir, &dir);
                PSVECScale(&dir, &dir, 80.0f);
                if (p->mg->actor->colGroundAttr & 0x100) {
                    u16 n = p->mg->actor->colMesh;

                    if (p->team == 1) {
                        n -= 0x28;
                    }
                    if (n >= 1 && n < lbl_1_bss_44->n0 + 1) {
                        MgPlayerPadSet(p->mg, -dir.x, dir.z, 0x100, 0x100);
                        p->wait = fn_1_81F8(p);
                        if (p->unk66 != 0) {
                            fn_1_7D38(p);
                        }
                    } else {
                        MgPlayerPadSet(p->mg, -dir.x, dir.z, 0, 0);
                    }
                } else {
                    MgPlayerPadSet(p->mg, -dir.x, dir.z, 0, 0);
                }
            } else {
                p->target = fn_1_8994(p);
                tpos = p->target->pos;
                PSVECSubtract(&aPos, &tpos, &dir);
                PSVECNormalize(&dir, &dir);
                PSVECScale(&dir, &dir, 80.0f);
                MgPlayerPadSet(p->mg, -dir.x, dir.z, 0x100, 0x100);
                p->wait = fn_1_81F8(p);
                if (p->unk66 != 0) {
                    fn_1_7D38(p);
                }
            }
        } else {
            p->moveTime--;
            if (p->moveTime <= 0) {
                p->wait = fn_1_812C(p);
                if (p->target != NULL) {
                    fn_1_7CB0(p, p->target);
                }
                fn_1_82C4(p, 1);
                p->unk66 = 0;
            } else {
                Vec d2;

                if (p->mg->actor->colGroundAttr & 0x100) {
                    u16 n = p->mg->actor->colMesh;

                    if (p->team == 1) {
                        n -= 0x28;
                    }
                    if (n >= 1 && n < lbl_1_bss_44->n0 + 1) {
                        p->target = &lbl_1_bss_44->tiles0[n - 1];
                        PSVECSubtract(&p->target->pos, &p->mg->actor->pos, &dir);
                        p->moveTime = (s16)(s32)(1.4f * (PSVECMag(&dir) / 5.6f));
                        p->moveCnt = 0;
                        p->unk66 = 0;
                        p->mode = 0;
                        return;
                    }
                }
                if (fn_1_8858(p)) {
                    fn_1_82C4(p, 1);
                    p->unk66 = 0;
                    return;
                }
                PSVECSubtract(&aPos, &p->lastPos, &d2);
                d2.y = 0.0f;
                if (PSVECSquareMag(&d2) < 50.0f) {
                    p->moveCnt++;
                    if (p->moveCnt > 10) {
                        p->wait = fn_1_812C(p);
                        if (p->target != NULL) {
                            fn_1_7CB0(p, p->target);
                        }
                        fn_1_82C4(p, 1);
                        p->unk66 = 0;
                        return;
                    }
                } else {
                    p->lastPos = aPos;
                    p->moveCnt = 0;
                }
                PSVECNormalize(&dir, &dir);
                PSVECScale(&dir, &dir, 80.0f);
                MgPlayerPadSet(p->mg, -dir.x, dir.z, 0, 0);
            }
        }
    }
}
