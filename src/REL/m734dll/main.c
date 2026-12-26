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
#include "game/sprite.h"
#include "string.h"
#include "game/wipe.h"

/* m734: two sides of two players ride rides (mg734-null-ride01/02). Work structs are guesses from field use. */

extern void *memset(void *dst, int val, u32 n);
extern void OSReport(const char *fmt, ...);

/* Sequencer-owned object work (fn_1_2F0): intro HUD sprites. */
typedef struct M734Main_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s16 timer;
    u8 pad0A[0xA];
    /* 0x14 */ f32 scale;
    /* 0x18 */ s32 grp;
    /* 0x1C */ s32 sprW;
    /* 0x20 */ struct {
        f32 x;
        f32 y;
        f32 pad;
    } pos[3];
} M734MAIN; /* size 0x44 */

/* Per-player work (object fn_1_5CE0). */
typedef struct M734Player_s {
    /* 0x00 */ MGPLAYER *mg;
    /* 0x04 */ s16 win;
    /* 0x06 */ s16 no;
    /* 0x08 */ s16 slot;
    /* 0x0A */ s16 side; /* which ride the player sits on */
    /* 0x0C */ s16 charNo;
    /* 0x0E */ s16 padNo;
    /* 0x10 */ s32 motion;
    /* 0x14 */ s32 timer;
    /* 0x18 */ f32 lean;
    /* 0x1C */ f32 leanSmooth;
    /* 0x20 */ s16 iscom;
    /* 0x22 */ s16 dif;
    /* 0x24 */ f32 stick;
} M734PLAYER; /* size 0x28 */

/* Ride work (object fn_1_8FFC): a vehicle carrying two players down the course. */
typedef struct M734Ride_s {
    /* 0x00 */ s16 side;
    /* 0x02 */ s16 mdl;
    /* 0x04 */ f32 speed;
    /* 0x08 */ f32 tilt;
    /* 0x0C */ s16 unkC;
    /* 0x0E */ s16 p[2]; /* rider player numbers */
    s16 pad12;
    /* 0x14 */ s32 timer;
    /* 0x18 */ s32 bobCnt;
    /* 0x1C */ s16 state; /* 0 normal, 1 bumped, 2 crashed */
    s16 pad1E;
    /* 0x20 */ f32 decel;
    /* 0x24 */ s32 hitDir;
    /* 0x28 */ f32 hitScale;
    /* 0x2C */ s32 hitTimer;
    /* 0x30 */ f32 bob;
} M734RIDE; /* size 0x34 */

/* Stage work (object fn_1_2114). */
typedef struct M734Stage_s {
    /* 0x00 */ OMOBJ *mdlObj;
    /* 0x04 */ s16 camMdl;
    /* 0x06 */ s16 camMotion;
    /* 0x08 */ s16 timer;
    s16 padA;
} M734STAGE; /* size 0xC */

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
void fn_1_4A4(OMOBJ *obj);
void fn_1_7C0(OMOBJ *obj);
void fn_1_8DC(OMOBJ *obj);
void fn_1_F74(OMOBJ *obj);
void fn_1_1404(OMOBJ *obj);
void fn_1_15D4(OMOBJ *obj);
void fn_1_2114(OMOBJ *obj);
void fn_1_5CE0(OMOBJ *obj);
void fn_1_8FFC(OMOBJ *obj);
void *fn_1_A0(s32 prio, u32 size, OMOBJFUNC func);
void fn_1_140(OMOBJ *obj, OMOBJFUNC func);
void fn_1_31E8(M734STAGE *st, s32 side);
void fn_1_53DC(OMOBJ *obj);

/* Obstacle table entry: grid column, row and kind. */
typedef struct M734Obst_s {
    s16 col;
    s16 row;
    f32 x;
    f32 y;
    s16 kind;
    s16 pad;
} M734OBST; /* size 0x10 */

/* Data */
MGSEQPARAM lbl_1_data_0
    = { 0, 1, fn_1_2F0, fn_1_368, fn_1_36C, fn_1_3E0, fn_1_3E4, fn_1_438, fn_1_43C, fn_1_440, fn_1_444 };
s32 lbl_1_data_28[2] = { -1, 0 };
s16 lbl_1_data_30[4] = { 20, 15, 10, 5 };
f32 lbl_1_data_38[4][3] = { { 0.65f, 0.85f, 0.95f }, { 0.75f, 0.9f, 1.0f }, { 0.8f, 0.95f, 1.0f }, { 0.88f, 0.96f, 1.0f } };
f32 lbl_1_data_68[23] = {
    1.0f, 0.8f, 0.6f, 0.4f, 0.2f, 0.1f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.2f, 0.15f, 0.1f,
    0.05f, 0.8f, 0.85f, 0.9f, 0.95f,
};
s32 lbl_1_data_C4 = 0x4650;
s32 lbl_1_data_C8[2] = { 0, 0 };
M734OBST lbl_1_data_D0[96] = {
    { -3, -5, 0.0f, 0.0f, 0 },
    { 3, -5, 0.0f, 0.0f, 1 },
    { -5, -4, 0.0f, 0.0f, 0 },
    { 5, -4, 0.0f, 0.0f, 1 },
    { -6, -3, 0.0f, 0.0f, 0 },
    { 0, -3, 0.0f, 0.0f, 1 },
    { 6, -3, 0.0f, 0.0f, 2 },
    { -5, -2, 0.0f, 0.0f, 0 },
    { 5, -2, 0.0f, 0.0f, 1 },
    { -5, -1, 0.0f, 0.0f, 0 },
    { -3, -1, 0.0f, 0.0f, 1 },
    { 3, -1, 0.0f, 0.0f, 2 },
    { 5, -1, 0.0f, 0.0f, 3 },
    { -6, 0, 0.0f, 0.0f, 0 },
    { 6, 0, 0.0f, 0.0f, 1 },
    { -3, 1, 0.0f, 0.0f, 0 },
    { 3, 1, 0.0f, 0.0f, 1 },
    { -5, 2, 0.0f, 0.0f, 0 },
    { 5, 2, 0.0f, 0.0f, 1 },
    { 0, 3, 0.0f, 0.0f, 0 },
    { -4, 4, 0.0f, 0.0f, 0 },
    { 4, 4, 0.0f, 0.0f, 1 },
    { -5, 5, 0.0f, 0.0f, 0 },
    { 0, 5, 0.0f, 0.0f, 1 },
    { 5, 5, 0.0f, 0.0f, 2 },
    { -5, 6, 0.0f, 0.0f, 0 },
    { -3, 6, 0.0f, 0.0f, 1 },
    { 3, 6, 0.0f, 0.0f, 2 },
    { 5, 6, 0.0f, 0.0f, 3 },
    { -2, 7, 0.0f, 0.0f, 0 },
    { 0, 7, 0.0f, 0.0f, 1 },
    { 2, 7, 0.0f, 0.0f, 2 },
    { -6, 8, 0.0f, 0.0f, 0 },
    { 6, 8, 0.0f, 0.0f, 1 },
    { -5, 9, 0.0f, 0.0f, 0 },
    { 0, 9, 0.0f, 0.0f, 1 },
    { 5, 9, 0.0f, 0.0f, 2 },
    { -6, 10, 0.0f, 0.0f, 0 },
    { -4, 10, 0.0f, 0.0f, 1 },
    { -2, 10, 0.0f, 0.0f, 2 },
    { 0, 10, 0.0f, 0.0f, 3 },
    { 0, 11, 0.0f, 0.0f, 0 },
    { 2, 11, 0.0f, 0.0f, 1 },
    { 4, 11, 0.0f, 0.0f, 2 },
    { 6, 11, 0.0f, 0.0f, 3 },
    { -6, 12, 0.0f, 0.0f, 0 },
    { -4, 12, 0.0f, 0.0f, 1 },
    { -2, 12, 0.0f, 0.0f, 2 },
    { 0, 12, 0.0f, 0.0f, 3 },
    { 0, 13, 0.0f, 0.0f, 0 },
    { 2, 13, 0.0f, 0.0f, 1 },
    { 4, 13, 0.0f, 0.0f, 2 },
    { 6, 13, 0.0f, 0.0f, 3 },
    { -5, 14, 0.0f, 0.0f, 0 },
    { -2, 14, 0.0f, 0.0f, 1 },
    { 2, 14, 0.0f, 0.0f, 2 },
    { 5, 14, 0.0f, 0.0f, 3 },
    { -3, 15, 0.0f, 0.0f, 0 },
    { 0, 15, 0.0f, 0.0f, 1 },
    { 3, 15, 0.0f, 0.0f, 2 },
    { -6, 16, 0.0f, 0.0f, 0 },
    { -3, 16, 0.0f, 0.0f, 1 },
    { 3, 16, 0.0f, 0.0f, 2 },
    { 6, 16, 0.0f, 0.0f, 3 },
    { -6, 17, 0.0f, 0.0f, 0 },
    { -4, 17, 0.0f, 0.0f, 1 },
    { -1, 17, 0.0f, 0.0f, 2 },
    { 2, 17, 0.0f, 0.0f, 3 },
    { -6, 18, 0.0f, 0.0f, 0 },
    { -3, 18, 0.0f, 0.0f, 1 },
    { 3, 18, 0.0f, 0.0f, 2 },
    { 6, 18, 0.0f, 0.0f, 3 },
    { -6, 19, 0.0f, 0.0f, 0 },
    { -4, 19, 0.0f, 0.0f, 1 },
    { -1, 19, 0.0f, 0.0f, 2 },
    { 2, 19, 0.0f, 0.0f, 3 },
    { -5, 20, 0.0f, 0.0f, 0 },
    { -1, 20, 0.0f, 0.0f, 1 },
    { 6, 20, 0.0f, 0.0f, 2 },
    { -3, 21, 0.0f, 0.0f, 0 },
    { 1, 21, 0.0f, 0.0f, 1 },
    { 4, 21, 0.0f, 0.0f, 2 },
    { -4, 22, 0.0f, 0.0f, 0 },
    { -2, 22, 0.0f, 0.0f, 1 },
    { 2, 22, 0.0f, 0.0f, 2 },
    { 4, 22, 0.0f, 0.0f, 3 },
    { -6, 23, 0.0f, 0.0f, 0 },
    { 0, 23, 0.0f, 0.0f, 1 },
    { 5, 23, 0.0f, 0.0f, 2 },
    { -6, 24, 0.0f, 0.0f, 0 },
    { -3, 24, 0.0f, 0.0f, 1 },
    { 1, 24, 0.0f, 0.0f, 2 },
    { 4, 24, 0.0f, 0.0f, 3 },
    { -5, 25, 0.0f, 0.0f, 0 },
    { 0, 25, 0.0f, 0.0f, 1 },
    { 5, 25, 0.0f, 0.0f, 2 },
};
s16 lbl_1_data_6D0 = 0x60;
s32 lbl_1_data_6D4[11] = { 0, 1, -1, 2, -2, 3, -3, 4, -4, 5, -5 };
Vec lbl_1_data_700 = { 0.0f, 100.0f, 1500.0f };
Vec lbl_1_data_70C = { 0.0f, 1.0f, 0.0f };
f32 lbl_1_data_718[2] = { 100.0f, 100.0f };
f32 lbl_1_data_720 = 1.0f;
f32 lbl_1_data_724[129] = {
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 5.0f, 10.0f,
    15.0f, 15.0f, 15.0f, 15.0f, 15.0f, 15.0f,
    10.0f, 5.0f, 0.0f, 0.0f, -5.0f, -10.0f,
    -15.0f, -15.0f, -15.0f, -15.0f, -15.0f, -15.0f,
    -10.0f, -5.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 10.0f, 1500.0f,
    -170.0f, 10.0f, 1500.0f, 0.0f, 10.0f, 1500.0f,
    170.0f, 10.0f, 1500.0f,
};
s16 lbl_1_data_928[4] = { 1, 0, 3, 2 };
u32 lbl_1_data_930[5] = { 0xAA001F, 0xAA005A, 0xAA005B, 0xAA001F, 0 };
char lbl_1_data_944[] = "mg734-null-ride01";
char lbl_1_data_956[] = "mg734-null-ride02";
char lbl_1_data_968[] = "null-ride01";

/* BSS */
s32 lbl_1_bss_334[4];
M734STAGE *lbl_1_bss_330;
s32 lbl_1_bss_328[2];
f32 lbl_1_bss_40[31][6];
s32 lbl_1_bss_3C;
M734RIDE *lbl_1_bss_34[2];
M734PLAYER *lbl_1_bss_24[4];
s32 lbl_1_bss_20;
s32 lbl_1_bss_1C;
s16 lbl_1_bss_18;
s32 lbl_1_bss_14;
s32 lbl_1_bss_10;
MGTIMER *lbl_1_bss_C;
MGTIMER *lbl_1_bss_8;
HUPROCESS *lbl_1_bss_4;
s32 lbl_1_bss_0;


/* Camera work (object fn_1_1404): two split-screen cameras that follow the two sides' rides. */
typedef struct M734Cam_s {
    /* 0x00 */ Vec eye[2];
    /* 0x18 */ Vec tgt[2];
    /* 0x30 */ f32 fov;
    /* 0x34 */ s32 timer;
} M734CAM; /* size 0x38 */

void fn_1_1134(M734CAM *cam, Vec a, Vec b, Vec off, s16 side);
void fn_1_17F8(OMOBJ *obj);
void fn_1_1BD8(OMOBJ *obj);
void fn_1_1D44(OMOBJ *obj);
void fn_1_1E88(OMOBJ *obj);


void fn_1_910C(OMOBJ *obj);
void fn_1_93A0(OMOBJ *obj);
void fn_1_9C5C(OMOBJ *obj);
s32 fn_1_97E0(M734RIDE *r, Vec pos, f32 speed, f32 tilt, s32 *dir, f32 *dev, f32 *snapX, f32 *snapZ);


void fn_1_55E4(OMOBJ *obj);
void fn_1_601C(OMOBJ *obj);
void fn_1_6560(OMOBJ *obj);
void fn_1_6AA0(OMOBJ *obj);
void fn_1_7000(OMOBJ *obj);
void fn_1_75D0(OMOBJ *obj);
void fn_1_79BC(OMOBJ *obj);
void fn_1_7D9C(OMOBJ *obj);
void fn_1_824C(OMOBJ *obj);


#define MDL(i) st->mdlObj->mdlId[i]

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
    {
        Vec pos = { 200.0f, 8000.0f, -500.0f };
        Vec up = { 0.0f, 1.0f, 0.0f };
        Vec target = { 0.0f, 0.0f, 0.0f };

        Hu3DShadowMultiCreate(24.0f, 10.0f, 10000.0f, 3);
        Hu3DShadowMultiColSet(0, 0, 0, 3);
        Hu3DShadowMultiPosSet(&pos, &up, &target, 3);
        Hu3DShadowMultiTPLvlSet(0.5f, 3);
        HuPrcChildCreate(fn_1_2CC, 100, 0x3000, 0, lbl_1_bss_4);
    }
}

const u32 lbl_1_rodata_5C[15] = { 0x700009, 0x70000A, 0x70000B, 0x70000C, 0x70000E, 0x700000, 0x700001, 0x700002, 0x700003, 0x700005, 0x700006, 0x700008, 0x700007, 0x700004, 0x70000F };
const u32 lbl_1_rodata_98[2] = { 0x70000D, 0x70000D };
const u32 lbl_1_rodata_A0[2] = { 0x700011, 0x700012 };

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

    obj = omAddObjEx(lbl_1_bss_4, 100, 0, 0, 0, fn_1_4A4);
    obj->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M734MAIN), HU_MEMNUM_OVL);
    memset(obj->data, 0, sizeof(M734MAIN));
    MgSeqModeNext();
}

void fn_1_368(s16 mode, s16 frame)
{
}

void fn_1_36C(s16 mode, s16 frame)
{
    if (lbl_1_data_28[0] == -1) {
        if (lbl_1_bss_0 == 5) {
            lbl_1_data_28[0] = HuAudSStreamPlay(0x37);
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

void fn_1_448(s32 se)
{
    HuAudFXStop(se);
}

void fn_1_470(s16 pan, s16 se)
{
    HuAudFXPlayVolPan(se, 0x7F, pan);
}

void fn_1_4A4(OMOBJ *obj)
{
    M734MAIN *main = obj->data;
    s32 i;
    s32 k;
    s32 grp;
    ANIMDATA *anim;
    s32 prio;
    s32 layer;
    f32 *p;

    lbl_1_bss_3C = (s32)fn_1_A0(0x28, sizeof(M734CAM), fn_1_1404);
    lbl_1_bss_330 = fn_1_A0(10, sizeof(M734STAGE), fn_1_2114);
    lbl_1_bss_20 = 0;
    lbl_1_bss_1C = 2;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_24[i] = fn_1_A0(0x1E, sizeof(M734PLAYER), fn_1_5CE0);
        lbl_1_bss_24[i]->no = i;
    }
    for (i = 0; i < 2; i++) {
        lbl_1_bss_34[i] = fn_1_A0(0x14, sizeof(M734RIDE), fn_1_8FFC);
        lbl_1_bss_34[i]->side = i;
    }
    main->scale = 0.0f;
    grp = HuSprGrpCreate(3);
    main->grp = grp;
    HuSprGrpPosSet(grp, 288.0f, 0.0f);
    prio = 200;
    layer = 0;
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x700014, 0x10000000, 2));
    main->sprW = anim->pat->sizeX;
    HuSprGrpMemberSet(grp, 0, HuSprCreate(anim, prio + 1, layer));
    p = &main->pos[0].x;
    p[0] = 0.0f;
    p[1] = 240.0f;
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x700015, 0x10000000, 2));
    HuSprGrpMemberSet(grp, 1, HuSprCreate(anim, prio, layer));
    p = &main->pos[1].x;
    p[0] = -8.0f;
    p[1] = 360.0f;
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x700016, 0x10000000, 2));
    HuSprGrpMemberSet(grp, 2, HuSprCreate(anim, prio, layer));
    p = &main->pos[2].x;
    p[0] = 8.0f;
    p[1] = 360.0f;
    for (k = 0; k < 3; k++) {
        HuSprAttrSet(grp, k, 4);
    }
    lbl_1_data_C4 = GWMgRecordGet(4);
    Hu3DReflectNoSet(4);
    lbl_1_bss_18 = -1;
    fn_1_140(obj, fn_1_7C0);
}

void fn_1_7C0(OMOBJ *obj)
{
    M734MAIN *main = obj->data;
    s32 se0;
    s32 se1;

    if (MgSeqModeGet() == 2) {
        lbl_1_bss_8 = MgTimerCreate(1);
        MgTimerParamSet(lbl_1_bss_8, 0, 0x4650, lbl_1_data_C4);
        MgTimerPosSet(lbl_1_bss_8, 292.0f, 74.0f);
        MgTimerRecordDispOn(lbl_1_bss_8);
        se0 = HuAudFXPlayVolPan(0x602, 0x7F, 0x40);
        lbl_1_bss_334[0] = se0;
        se1 = HuAudFXPlayVolPan(0x603, 0x7F, 0x40);
        lbl_1_bss_334[1] = se1;
        main->timer = 0;
        fn_1_140(obj, fn_1_8DC);
        return;
    }
}

/* Main phase: scrolls in the intro HUD, watches the finish line and reports the winning side. */
void fn_1_8DC(OMOBJ *obj)
{
    M734MAIN *main = obj->data;
    Vec posA;
    Vec posB;
    s32 grp;
    s32 i;
    f32 *p;

    main->timer++;
    if (main->timer > 180 && main->timer <= 200) {
        main->scale = (main->timer - 180) / 20.0f;
    } else if (main->timer > 200) {
        main->scale = 1.0f;
    }
    grp = main->grp;
    Hu3DModelPosGet(lbl_1_bss_34[0]->mdl, &posA);
    main->pos[1].y = 360.0f + -240.0f * (posA.z / -204000.0f);
    Hu3DModelPosGet(lbl_1_bss_34[1]->mdl, &posB);
    main->pos[2].y = 360.0f + -240.0f * (posB.z / -204000.0f);
    for (i = 0; i < 3; i++) {
        if (main->scale == 0.0) {
            HuSprAttrSet(grp, i, 4);
        } else {
            HuSprAttrReset(grp, i, 4);
            p = &main->pos[i].x;
            HuSprPosSet(grp, i, p[0], p[1]);
            HuSprScaleSet(grp, i, main->scale, 1.0f);
        }
    }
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
            if (posA.z <= -204000.0f || posB.z <= -204000.0f) {
                if (posA.z < posB.z) {
                    lbl_1_bss_18 = 0;
                } else if (posA.z > posB.z) {
                    lbl_1_bss_18 = 1;
                } else if (frandf() >= 0.5) {
                    lbl_1_bss_18 = 0;
                } else {
                    lbl_1_bss_18 = 1;
                }
                if (MgTimerValueGet(lbl_1_bss_8) < lbl_1_data_C4) {
                    if (GwPlayerConf[lbl_1_bss_34[lbl_1_bss_18]->p[0]].iscom == 0
                        || GwPlayerConf[lbl_1_bss_34[lbl_1_bss_18]->p[1]].iscom == 0) {
                        if (!_CheckFlag(0x10010)) {
                            lbl_1_bss_10 = 1;
                            lbl_1_data_C4 = MgTimerValueGet(lbl_1_bss_8);
                            MgSeqRecordSet(lbl_1_data_C4);
                        }
                    }
                }
                MgTimerModeOffSet(lbl_1_bss_8);
                MgSeqModeNext();
            }
        }
    }
    if (MgSeqModeGet() == 6) {
        if (MgSeqFrameNoGet() == 0) {
            s32 win[4] = { -1, -1, -1, -1 };
            s32 n;
            s32 se0;
            s32 se1;
            s32 j;

            n = 0;
            if (lbl_1_bss_C != NULL && lbl_1_bss_C->stopF == 0) {
                lbl_1_bss_C->stopF = 1;
                lbl_1_bss_C->mode = 1;
            }
            se0 = lbl_1_bss_334[0];
            HuAudFXStop(se0);
            se1 = lbl_1_bss_334[1];
            HuAudFXStop(se1);
            for (j = 0; j < 4; j++) {
                if (lbl_1_bss_18 == lbl_1_bss_24[j]->side) {
                    lbl_1_bss_24[j]->win = 1;
                    win[n] = lbl_1_bss_24[j]->mg->charNo;
                    n++;
                    if (!_CheckFlag(0x10010)) {
                        GwPlayer[j].mgCoinBonus = 10;
                    }
                }
            }
            MgSeqWinSet(win[0], win[1], win[2], win[3]);
            MgTimerModeOffSet(lbl_1_bss_8);
        }
        MgSeqFrameNoGet() == 60; // MATCH HACK
    }
    if (MgSeqModeGet() == 7) {
        main->timer = 0;
        fn_1_140(obj, fn_1_F74);
        return;
    }
}

/* Finish phase: shows the record, plays the win sounds and advances the sequencer. */
void fn_1_F74(OMOBJ *obj)
{
    M734MAIN *main = obj->data;
    s32 grp;
    s32 i;
    s32 se2;
    s32 se3;
    s32 se0;
    s32 se1;

    main->timer++;
    if (main->timer > 60 && lbl_1_bss_10 != 0) {
        MgTimerRecordSet(lbl_1_bss_8, -1);
    }
    if (main->timer == 60 && lbl_1_bss_18 != -1) {
        grp = main->grp;
        main->scale = 0.0f;
        for (i = 0; i < 3; i++) {
            HuSprAttrSet(grp, i, 4);
        }
        se0 = HuAudFXPlayVolPan(0x604, 0x7F, 0x40);
        lbl_1_bss_334[2] = se0;
        se1 = HuAudFXPlayVolPan(0x607, 0x7F, 0x40);
        lbl_1_bss_334[3] = se1;
    }
    if (MgSeqModeGet() == 7) {
        if (lbl_1_bss_18 == -1) {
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
        se2 = lbl_1_bss_334[2];
        HuAudFXStop(se2);
        se3 = lbl_1_bss_334[3];
        HuAudFXStop(se3);
    }
}

/* Aims camera 1 (side 0), camera 2 (side 1) or both (side 2) at the ride positions a/b, offset by off. */
void fn_1_1134(M734CAM *cam, Vec a, Vec b, Vec off, s16 side)
{
    Vec shadow;
    Vec up;
    Vec target;

    if (side != 1) {
        Hu3DCameraPerspectiveSet(1, cam->fov, 50.0f, 50000.0f, 1.2f);
        cam->tgt[0].x = a.x;
        cam->tgt[0].y = lbl_1_data_718[0];
        cam->tgt[0].z = a.z;
        cam->eye[0].x = cam->tgt[0].x + off.x;
        cam->eye[0].y = cam->tgt[0].y + off.y;
        cam->eye[0].z = cam->tgt[0].z + off.z;
        Hu3DCameraPosSetV(1, &cam->eye[0], &lbl_1_data_70C, &cam->tgt[0]);
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        target = cam->tgt[0];
        shadow.x = 500.0f + target.x;
        shadow.y = 3200.0f + target.y;
        shadow.z = 1200.0f + target.z;
        Hu3DShadowMultiPosSet(&shadow, &up, &target, 1);
    }
    if (side != 0) {
        Hu3DCameraPerspectiveSet(2, cam->fov, 50.0f, 50000.0f, 1.2f);
        cam->tgt[1].x = b.x;
        cam->tgt[1].y = lbl_1_data_718[1];
        cam->tgt[1].z = b.z;
        cam->eye[1].x = cam->tgt[1].x + off.x;
        cam->eye[1].y = cam->tgt[1].y + off.y;
        cam->eye[1].z = cam->tgt[1].z + off.z;
        Hu3DCameraPosSetV(2, &cam->eye[1], &lbl_1_data_70C, &cam->tgt[1]);
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        target = cam->tgt[1];
        shadow.x = 500.0f + target.x;
        shadow.y = 3200.0f + target.y;
        shadow.z = 1200.0f + target.z;
        Hu3DShadowMultiPosSet(&shadow, &up, &target, 2);
    }
}

void fn_1_1404(OMOBJ *obj)
{
    M734CAM *cam = obj->data;
    Vec off;
    Vec posA;
    Vec posB;

    Hu3DCameraCreate(3);
    Hu3DCameraPerspectiveSet(3, 45.0f, 50.0f, 50000.0f, 1.2f);
    Hu3DCameraViewportSet(3, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    off.x = lbl_1_data_700.x;
    off.y = lbl_1_data_700.y;
    off.z = lbl_1_data_700.z;
    Hu3DModelPosGet(lbl_1_bss_34[0]->mdl, &posA);
    Hu3DModelPosGet(lbl_1_bss_34[1]->mdl, &posB);
    cam->fov = 22.5f;
    fn_1_1134(cam, posA, posB, off, 0);
    Hu3DCameraScissorSet(2, 0, 0, 0, 0);
    cam->timer = 0;
    fn_1_140(obj, fn_1_15D4);
}

/* Intro camera: eases from the start pose to the ride pose. */
void fn_1_15D4(OMOBJ *obj)
{
    M734CAM *cam = obj->data;
    Vec off;
    Vec posA;
    Vec posB;
    f32 t;

    if (cam->timer < 80) {
        t = cam->timer / 80.0f;
        off.x = lbl_1_data_700.x;
        off.y = 300.0f + (lbl_1_data_700.y - 300.0f) * t;
        off.z = 100.0f + (lbl_1_data_700.z - 100.0f) * t;
    } else {
        off.x = lbl_1_data_700.x;
    off.y = lbl_1_data_700.y;
    off.z = lbl_1_data_700.z;
    }
    Hu3DModelPosGet(lbl_1_bss_34[0]->mdl, &posA);
    Hu3DModelPosGet(lbl_1_bss_34[1]->mdl, &posB);
    cam->fov = 22.5f;
    fn_1_1134(cam, posA, posB, off, 0);
    if (cam->timer <= 10) {
        MgSeqModeChangeOff();
    }
    cam->timer++;
    if (cam->timer > 120) {
        cam->timer = 0;
        fn_1_140(obj, fn_1_17F8);
        return;
    }
}

/* Splits the screen into the two side cameras over 60 frames. */
void fn_1_17F8(OMOBJ *obj)
{
    M734CAM *cam = obj->data;
    Vec off;
    Vec posA;
    Vec posB;
    f32 t;
    f32 split;
    f32 vpW;
    f32 vpX0;
    f32 vpX1;

    t = cam->timer / 60.0f;
    split = 640.0f + -320.0f * t;
    vpW = 640.0f * t;
    vpX0 = (640.0f + -304.0f * t) / 2.0f - 320.0f;
    vpX1 = 640.0f - 3.0f * vpW / 4.0f - 8.0f * t;
    off.x = lbl_1_data_700.x;
    off.y = lbl_1_data_700.y;
    off.z = lbl_1_data_700.z;
    Hu3DModelPosGet(lbl_1_bss_34[0]->mdl, &posA);
    Hu3DModelPosGet(lbl_1_bss_34[1]->mdl, &posB);
    cam->fov = 22.5f + 27.5f * t;
    fn_1_1134(cam, posA, posB, off, 2);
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
        MgSeqModeNext();
        cam->timer = 0;
        fn_1_140(obj, fn_1_1BD8);
        return;
    }
}

/* Race camera: follows both rides until a side wins. */
void fn_1_1BD8(OMOBJ *obj)
{
    M734CAM *cam = obj->data;
    Vec off;
    Vec posA;
    Vec posB;

    off.x = lbl_1_data_700.x;
    off.y = lbl_1_data_700.y;
    off.z = lbl_1_data_700.z;
    Hu3DModelPosGet(lbl_1_bss_34[0]->mdl, &posA);
    Hu3DModelPosGet(lbl_1_bss_34[1]->mdl, &posB);
    cam->fov = 50.0f;
    fn_1_1134(cam, posA, posB, off, 2);
    if (MgSeqModeGet() == 5 && MgSeqFrameNoGet() == 1) {
    }
    if (MgSeqModeGet() == 6 && lbl_1_bss_18 != -1) {
        cam->timer = 0;
        fn_1_140(obj, fn_1_1D44);
        return;
    }
}

/* Result camera: keeps following until the sequencer reaches the result phase. */
void fn_1_1D44(OMOBJ *obj)
{
    M734CAM *cam = obj->data;
    Vec off;
    Vec posA;
    Vec posB;

    off.x = lbl_1_data_700.x;
    off.y = lbl_1_data_700.y;
    off.z = lbl_1_data_700.z;
    Hu3DModelPosGet(lbl_1_bss_34[0]->mdl, &posA);
    Hu3DModelPosGet(lbl_1_bss_34[1]->mdl, &posB);
    cam->fov = 50.0f;
    fn_1_1134(cam, posA, posB, off, 2);
    if (MgSeqModeGet() == 7) {
        cam->timer = 0;
        fn_1_140(obj, fn_1_1E88);
    } else {
        cam->timer++;
    }
}

/* Wipes to the winning side's full-screen camera. */
void fn_1_1E88(OMOBJ *obj)
{
    M734CAM *cam = obj->data;
    Vec off;
    Vec posA;
    Vec posB;

    Hu3DModelPosGet(lbl_1_bss_34[0]->mdl, &posA);
    Hu3DModelPosGet(lbl_1_bss_34[1]->mdl, &posB);
    if (cam->timer == 0) {
        WipeCreate(2, 0, 60);
    } else if (cam->timer == 60) {
        if (lbl_1_bss_18 == 0) {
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
    if (cam->timer < 60) {
        off.x = lbl_1_data_700.x;
    off.y = lbl_1_data_700.y;
    off.z = lbl_1_data_700.z;
        cam->fov = 50.0f;
        fn_1_1134(cam, posA, posB, off, 2);
    }
    cam->timer++;
}

/* Stage setup: loads the course models and links the per-camera copies of the scenery. */
void fn_1_2114(OMOBJ *obj)
{
    M734STAGE *st = obj->data;
    s16 colMdl[104];
    s32 i;
    s32 n;
    void *data;
    s16 mot;

    frandom(OSGetTick());
    st->mdlObj = omAddObjEx(lbl_1_bss_4, 0x7FDA, 0x1D1, 0, -1, NULL);
    for (i = 0; i < 15; i++) {
        MDL(i) = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_rodata_5C[i], 0x10000000, 2));
        Hu3DModelAttrSet(MDL(i), 1);
    }
    MDL(0x1CF) = Hu3DModelLink(MDL(14));
    Hu3DModelAttrSet(MDL(14), 1);
    Hu3DModelAttrSet(MDL(0x1CF), 1);
    Hu3DModelCameraSet(MDL(14), 1);
    Hu3DModelCameraSet(MDL(0x1CF), 2);
    for (i = 0; i < 2; i++) {
        MDL(0x1D0 + i) = Hu3DModelLink(MDL(0));
        Hu3DModelAttrSet(MDL(0x1D0 + i), 1);
        if (i == 0) {
            Hu3DModelCameraSet(MDL(0x1D0 + i), 1);
        } else {
            Hu3DModelCameraSet(MDL(0x1D0 + i), 2);
        }
        data = HuDataSelHeapReadNum(0x700013, 0x10000000, 2);
        mot = Hu3DJointMotion(MDL(0x1D0 + i), data);
        Hu3DMotionSet(MDL(0x1D0 + i), mot);
    }
    n = 15;
    for (i = 0; i < 6; i++) {
        MDL(n) = Hu3DModelLink(MDL(5));
        Hu3DModelCameraSet(MDL(n), 1);
        Hu3DModelAttrReset(MDL(n++), 1);
    }
    for (i = 0; i < 6; i++) {
        MDL(n) = Hu3DModelLink(MDL(5));
        Hu3DModelCameraSet(MDL(n), 2);
        Hu3DModelAttrReset(MDL(n++), 1);
    }
    for (i = 0; i < 6; i++) {
        MDL(n) = Hu3DModelLink(MDL(6));
        Hu3DModelCameraSet(MDL(n), 1);
        Hu3DModelAttrSet(MDL(n++), 1);
    }
    for (i = 0; i < 6; i++) {
        MDL(n) = Hu3DModelLink(MDL(6));
        Hu3DModelCameraSet(MDL(n), 2);
        Hu3DModelAttrSet(MDL(n++), 1);
    }
    for (i = 0; i < 6; i++) {
        MDL(n) = Hu3DModelLink(MDL(7));
        Hu3DModelCameraSet(MDL(n), 1);
        Hu3DModelAttrSet(MDL(n++), 1);
    }
    for (i = 0; i < 6; i++) {
        MDL(n) = Hu3DModelLink(MDL(7));
        Hu3DModelCameraSet(MDL(n), 2);
        Hu3DModelAttrSet(MDL(n++), 1);
    }
    for (i = 0; i < 6; i++) {
        MDL(n) = Hu3DModelLink(MDL(8));
        Hu3DModelCameraSet(MDL(n), 1);
        Hu3DModelAttrSet(MDL(n++), 1);
    }
    for (i = 0; i < 6; i++) {
        MDL(n) = Hu3DModelLink(MDL(8));
        Hu3DModelCameraSet(MDL(n), 2);
        Hu3DModelAttrSet(MDL(n++), 1);
    }
    for (i = 0; i < 20; i++) {
        MDL(n) = Hu3DModelLink(MDL(0));
        Hu3DModelAttrSet(MDL(n), 1);
        Hu3DModelCameraSet(MDL(n++), 1);
        MDL(n) = Hu3DModelLink(MDL(2));
        Hu3DModelAttrSet(MDL(n), 1);
        Hu3DModelCameraSet(MDL(n++), 1);
        MDL(n) = Hu3DModelLink(MDL(4));
        Hu3DModelAttrSet(MDL(n), 1);
        Hu3DModelCameraSet(MDL(n++), 1);
    }
    for (i = 0; i < 30; i++) {
        MDL(n) = Hu3DModelLink(MDL(1));
        Hu3DModelAttrSet(MDL(n), 1);
        Hu3DModelCameraSet(MDL(n++), 1);
        MDL(n) = Hu3DModelLink(MDL(3));
        Hu3DModelAttrSet(MDL(n), 1);
        Hu3DModelCameraSet(MDL(n++), 1);
        MDL(n) = Hu3DModelLink(MDL(4));
        Hu3DModelAttrSet(MDL(n), 1);
        Hu3DModelCameraSet(MDL(n++), 1);
    }
    for (i = 0; i < 20; i++) {
        MDL(n) = Hu3DModelLink(MDL(0));
        Hu3DModelAttrSet(MDL(n), 1);
        Hu3DModelCameraSet(MDL(n++), 2);
        MDL(n) = Hu3DModelLink(MDL(2));
        Hu3DModelAttrSet(MDL(n), 1);
        Hu3DModelCameraSet(MDL(n++), 2);
        MDL(n) = Hu3DModelLink(MDL(4));
        Hu3DModelAttrSet(MDL(n), 1);
        Hu3DModelCameraSet(MDL(n++), 2);
    }
    for (i = 0; i < 30; i++) {
        MDL(n) = Hu3DModelLink(MDL(1));
        Hu3DModelAttrSet(MDL(n), 1);
        Hu3DModelCameraSet(MDL(n++), 2);
        MDL(n) = Hu3DModelLink(MDL(3));
        Hu3DModelAttrSet(MDL(n), 1);
        Hu3DModelCameraSet(MDL(n++), 2);
        MDL(n) = Hu3DModelLink(MDL(4));
        Hu3DModelAttrSet(MDL(n), 1);
        Hu3DModelCameraSet(MDL(n++), 2);
    }
    for (i = 0; i < 2; i++) {
        MDL(n) = Hu3DModelLink(MDL(13));
        Hu3DModelCameraSet(MDL(n), 1);
        Hu3DModelAttrReset(MDL(n++), 1);
    }
    for (i = 0; i < 2; i++) {
        MDL(n) = Hu3DModelLink(MDL(13));
        Hu3DModelCameraSet(MDL(n), 2);
        Hu3DModelAttrReset(MDL(n++), 1);
    }
    for (i = 0; i < 12; i++) {
        MDL(n) = Hu3DModelLink(MDL(12));
        Hu3DModelCameraSet(MDL(n), 1);
        Hu3DModelAttrSet(MDL(n++), 1);
    }
    for (i = 0; i < 12; i++) {
        MDL(n) = Hu3DModelLink(MDL(11));
        Hu3DModelCameraSet(MDL(n), 1);
        Hu3DModelAttrSet(MDL(n++), 1);
    }
    for (i = 0; i < 12; i++) {
        MDL(n) = Hu3DModelLink(MDL(10));
        Hu3DModelCameraSet(MDL(n), 1);
        Hu3DModelAttrSet(MDL(n++), 1);
    }
    for (i = 0; i < 12; i++) {
        MDL(n) = Hu3DModelLink(MDL(9));
        Hu3DModelCameraSet(MDL(n), 1);
        Hu3DModelAttrSet(MDL(n++), 1);
    }
    for (i = 0; i < 12; i++) {
        MDL(n) = Hu3DModelLink(MDL(12));
        Hu3DModelCameraSet(MDL(n), 2);
        Hu3DModelAttrSet(MDL(n++), 1);
    }
    for (i = 0; i < 12; i++) {
        MDL(n) = Hu3DModelLink(MDL(11));
        Hu3DModelCameraSet(MDL(n), 2);
        Hu3DModelAttrSet(MDL(n++), 1);
    }
    for (i = 0; i < 12; i++) {
        MDL(n) = Hu3DModelLink(MDL(10));
        Hu3DModelCameraSet(MDL(n), 2);
        Hu3DModelAttrSet(MDL(n++), 1);
    }
    for (i = 0; i < 12; i++) {
        MDL(n) = Hu3DModelLink(MDL(9));
        Hu3DModelCameraSet(MDL(n), 2);
        Hu3DModelAttrSet(MDL(n++), 1);
    }
    st->camMdl = Hu3DMotionCreate(HuDataSelHeapReadNum(0x700010, 0x10000000, 2));
    n = 0;
    MgActorColMapInit(colMdl, n, 4);
    for (i = 0; i < lbl_1_data_6D0; i++) {
        lbl_1_data_D0[i].x = 400.0f * frandf() + -300.0f;
        lbl_1_data_D0[i].y = 360.0f * frandf();
    }
    for (i = 0; i < 31; i++) {
        for (n = 0; n < 1; n++) {
            lbl_1_bss_40[i][n] = 13.0f * (frandf() - 0.5f);
            (lbl_1_bss_40[i] + n)[1] = 8000.0f * (1.0f + 2.0f * frandf()) / 4.0f;
            (lbl_1_bss_40[i] + n)[2] = 360.0f * frandf();
        }
        for (n = 0; n < 1; n++) {
            (lbl_1_bss_40[i] + n)[3] = 13.0f * (frandf() - 0.5f);
            (lbl_1_bss_40[i] + n)[4] = 8000.0f * (1.0f + 2.0f * frandf()) / 4.0f;
            (lbl_1_bss_40[i] + n)[5] = 360.0f * frandf();
        }
    }
    st->timer = 0;
    fn_1_140(obj, fn_1_53DC);
}

/* Scrolls the scenery around one side's ride: wraps the ground tiles, scatters decoration and places the
 * obstacles of the next few rows. Each side owns its own set of linked models (selected by camera). */
void fn_1_31E8(M734STAGE *st, s32 side)
{
    Vec pos;
    s32 groupA;
    s32 groupB;
    s32 groupC;
    s32 groupD;
    s32 cellBase;
    s32 rowIdx;
    s32 tile;
    s32 edge;
    s32 j;
    s32 r;
    s32 k;
    s32 mdlBase;
    s32 cb;
    s32 colNow;
    s32 ca;
    s32 rowStart;
    s32 tree;
    s32 cell;
    s32 n;
    s32 treeBase;
    s32 treeB;
    s16 mdlIdx;
    f32 cz;
    f32 colF;
    f32 rot;
    f32 cx;
    f32 cy;
    f32 col;
    f32 cf;
    f32 fadeF;

    Hu3DModelPosGet(lbl_1_bss_34[(s16)side]->mdl, &pos);
    if ((s16)side == 0) {
        Hu3DModelPosSet(MDL(14), pos.x, 0.0f, 300.0f + pos.z);
    } else {
        Hu3DModelPosSet(MDL(0x1CF), pos.x, 0.0f, 300.0f + pos.z);
    }
    if ((s16)side == 0) {
        mdlBase = 15;
        groupA = 0x1B;
        groupB = 0x27;
        groupC = 0x33;
        groupD = 0x16B;
        treeBase = 0x16F;
        treeB = 0x193;
    } else {
        mdlBase = 0x15;
        groupA = 0x21;
        groupB = 0x2D;
        groupC = 0x39;
        groupD = 0x16D;
        treeBase = 0x19F;
        treeB = 0x1C3;
    }
    if (-208000.0f > pos.z) {
        rowIdx = (s32)((208000.0f + pos.z) / 40000.0f) - 1;
    } else {
        rowIdx = (s32)((208000.0f + pos.z) / 40000.0f);
    }
    if (pos.x >= 0.0f) {
        colF = 16000.0f * (s32)((8000.0f + pos.x) / 16000.0f);
    } else {
        colF = 16000.0f * (s32)((pos.x - 8000.0f) / 16000.0f);
    }
    tile = edge = n = 0;
    if (lbl_1_bss_18 != -1 && (MgSeqModeGet() > 7 || (MgSeqModeGet() == 7 && MgSeqFrameNoGet() >= 60))) {
        for (k = 0; k < 6; k++) {
            Hu3DModelAttrSet(MDL(mdlBase + k), 1);
        }
    } else {
        for (k = -1; k <= 1; k++) {
            cz = -208000.0f + 40000.0f * rowIdx;
            if (rowIdx >= 1) {
                Hu3DModelPosSet(MDL(mdlBase + tile++), colF + 16000.0f * k, 0.0f, cz);
            }
            cz = -208000.0f + 40000.0f * (rowIdx + 1);
            if (rowIdx >= 0) {
                Hu3DModelPosSet(MDL(mdlBase + tile++), colF + 16000.0f * k, 0.0f, cz);
            }
            if (rowIdx < 1) {
                Hu3DModelAttrReset(MDL(groupA + edge), 1);
                Hu3DModelPosSet(MDL(groupA + edge++), colF + 16000.0f * k, 0.0f, -208000.0f);
            }
            if (-196000.0f > pos.z) {
                cz = -208000.0f;
                Hu3DModelAttrReset(MDL(groupB + n), 1);
                Hu3DModelPosSet(MDL(groupB + n), colF + 16000.0f * k, 0.0f, cz);
                Hu3DModelAttrReset(MDL(groupC + n), 1);
                Hu3DModelPosSet(MDL(groupC + n++), colF + 16000.0f * k, 0.0f, cz);
                cz = -248000.0f;
                Hu3DModelAttrReset(MDL(groupB + n), 1);
                Hu3DModelPosSet(MDL(groupB + n), colF + 16000.0f * k, 0.0f, cz);
                Hu3DModelAttrReset(MDL(groupC + n), 1);
                Hu3DModelPosSet(MDL(groupC + n++), colF + 16000.0f * k, 0.0f, cz);
            }
        }
    }
    Hu3DModelAttrSet(MDL((s16)side + 0x1D0), 1);
    if (lbl_1_bss_18 != -1 && (MgSeqModeGet() > 7 || (MgSeqModeGet() == 7 && MgSeqFrameNoGet() >= 60))) {
        Hu3DModelPosSet(MDL(groupD), pos.x, 0.0f, pos.z);
        Hu3DModelPosSet(MDL(groupD + 1), pos.x - 60000.0f, 0.0f, pos.z);
    } else {
        colF = pos.x / 60000.0f;
        if (colF >= 0.0f) {
            colF = 60000.0f * (s32)colF;
        } else {
            colF = 60000.0f * ((s32)colF - 1);
        }
        Hu3DModelPosSet(MDL(groupD), colF, 0.0f, pos.z);
        Hu3DModelPosSet(MDL(groupD + 1), 60000.0f + colF, 0.0f, pos.z);
    }
    colNow = (s32)(pos.x / 250.0f);
    if (colNow >= 0) {
        colF = (colNow + 7) / 14 * 14;
    } else {
        colF = (colNow - 7) / 14 * 14;
    }
    if ((s16)side == 0) {
        mdlBase = 0x3F;
    } else {
        mdlBase = 0xD5;
    }
    rowStart = (s32)((80000.0f + (-400.0f - pos.z)) / 8000.0f) - 9;
    ca = cb = 0;
    for (r = 0; r < 0x24; r++) {
        Hu3DModelAttrSet(MDL(treeBase + r), 1);
    }
    for (r = rowStart + 5; r < rowStart + 7; r++) {
        if (r >= 0x1F) {
            break;
        }
        if (r == rowStart + 5) {
            if (r >= 0x15) {
                tree = treeBase + 0x18;
            } else if (r >= 0xB) {
                tree = treeBase + 0xC;
            } else {
                tree = treeBase;
            }
            for (j = 0; j < 1; j++) {
                if (ca >= 12) {
                    break;
                }
                cf = colF + lbl_1_bss_40[r][j];
                for (k = 0; k < 3; k++) {
                    col = cf + lbl_1_data_6D4[k] * 14;
                    if (col > colNow - 12 && col < colNow + 12) {
                        cx = 250.0f * col;
                        cz = 8000.0f * -(f32)rowStart + (lbl_1_bss_40[r] + j)[1];
                        cy = 0.0f;
                        Hu3DModelPosSet(MDL(tree + ca), cx, cy, cz);
                        rot = (lbl_1_bss_40[r] + j)[2];
                        Hu3DModelRotSet(MDL(tree + ca), 0.0f, rot, 0.0f);
                        Hu3DModelAttrReset(MDL(tree + ca), 1);
                        ca++;
                    }
                    if (ca >= 12) {
                        break;
                    }
                }
            }
            for (j = 0; j < 1; j++) {
                if (cb >= 12) {
                    break;
                }
                cf = colF + (lbl_1_bss_40[r] + j)[3];
                for (k = 0; k < 3; k++) {
                    col = cf + lbl_1_data_6D4[k] * 14;
                    if (col > colNow - 12 && col < colNow + 12) {
                        cx = 250.0f * col;
                        cz = 8000.0f * -(f32)rowStart + (lbl_1_bss_40[r] + j)[4];
                        cy = 0.0f;
                        Hu3DModelPosSet(MDL(treeB + cb), cx, cy, cz);
                        rot = (lbl_1_bss_40[r] + j)[5];
                        Hu3DModelRotSet(MDL(treeB + cb), 0.0f, rot, 0.0f);
                        Hu3DModelAttrReset(MDL(treeB + cb), 1);
                        cb++;
                    }
                    if (cb >= 12) {
                        break;
                    }
                }
            }
        } else if (r == rowStart + 6) {
            if (r >= 0x15) {
                tree = treeBase + 0x18;
            } else if (r >= 0xB) {
                tree = treeBase + 0xC;
            } else {
                tree = treeBase;
            }
            for (j = 0; j < 1; j++) {
                if (ca >= 12) {
                    break;
                }
                cf = colF + lbl_1_bss_40[r][j];
                for (k = 0; k < 5; k++) {
                    col = cf + lbl_1_data_6D4[k] * 14;
                    if (col > colNow - 24 && col < colNow + 24) {
                        cx = 250.0f * col;
                        cz = 8000.0f * -(f32)(rowStart + 1) + (lbl_1_bss_40[r] + j)[1];
                        cy = 0.0f;
                        Hu3DModelPosSet(MDL(tree + ca), cx, cy, cz);
                        rot = (lbl_1_bss_40[r] + j)[2];
                        Hu3DModelRotSet(MDL(tree + ca), 0.0f, rot, 0.0f);
                        Hu3DModelAttrReset(MDL(tree + ca), 1);
                        ca++;
                    }
                    if (ca >= 12) {
                        break;
                    }
                }
            }
            for (j = 0; j < 1; j++) {
                if (cb >= 12) {
                    break;
                }
                cf = colF + (lbl_1_bss_40[r] + j)[3];
                for (k = 0; k < 5; k++) {
                    col = cf + lbl_1_data_6D4[k] * 14;
                    if (col > colNow - 24 && col < colNow + 24) {
                        cx = 250.0f * col;
                        cz = 8000.0f * -(f32)(rowStart + 1) + (lbl_1_bss_40[r] + j)[4];
                        cy = 0.0f;
                        Hu3DModelPosSet(MDL(treeB + cb), cx, cy, cz);
                        rot = (lbl_1_bss_40[r] + j)[5];
                        Hu3DModelRotSet(MDL(treeB + cb), 0.0f, rot, 0.0f);
                        Hu3DModelAttrReset(MDL(treeB + cb), 1);
                        cb++;
                    }
                    if (cb >= 12) {
                        break;
                    }
                }
            }
        }
    }
    for (; cb < 12; cb++) {
        Hu3DModelAttrSet(MDL(treeB + cb), 1);
    }
    if (lbl_1_data_C8[(s16)side] > 0) {
        lbl_1_data_C8[(s16)side]--;
    } else {
        Hu3DModelAttrSet(MDL((s16)side + 0x1D0), 1);
    }
    j = 0;
    cb = 20;
    fadeF = (s32)(799600.0f - pos.z) % 8000 / 8000.0f;
    for (r = 0; r < lbl_1_data_6D0; r++) {
        if (lbl_1_data_D0[r].row < rowStart) {
            continue;
        }
        if (lbl_1_data_D0[r].row < rowStart + 1) {
            cellBase = (s32)(colF + lbl_1_data_D0[r].col);
            for (k = 0; k < 3; k++) {
                cell = cellBase + lbl_1_data_6D4[k] * 14;
                if (cell > colNow - 12 && cell < colNow + 12) {
                    cx = 250.0f * cell;
                    cz = 8000.0f * -(f32)lbl_1_data_D0[r].row;
                    cy = lbl_1_data_D0[r].x;
                    if (lbl_1_data_C8[(s16)side] > 0 && k == 0 && lbl_1_bss_328[(s16)side] == r) {
                        mdlIdx = (s16)(side + 0x1D0);
                        Hu3DModelAttrSet(MDL(j * 3 + mdlBase), 1);
                    } else {
                        mdlIdx = (s16)(mdlBase + j * 3);
                    }
                    Hu3DModelPosSet(MDL(mdlIdx), cx, cy, cz);
                    rot = lbl_1_data_D0[r].y;
                    Hu3DModelRotSet(MDL(mdlIdx), 0.0f, rot, 0.0f);
                    Hu3DModelAttrReset(MDL(mdlIdx), 1);
                    Hu3DModelTPLvlSet(MDL(mdlIdx), 1.0f);
                    Hu3DModelPosSet(MDL(mdlBase + j * 3 + 1), cx, 0.0f, cz);
                    rot = lbl_1_data_D0[r].y;
                    Hu3DModelRotSet(MDL(mdlBase + j * 3 + 1), 0.0f, rot, 0.0f);
                    Hu3DModelAttrReset(MDL(mdlBase + j * 3 + 1), 1);
                    Hu3DModelTPLvlSet(MDL(mdlBase + j * 3 + 1), 1.0f);
                    cy = 0.0f;
                    Hu3DModelPosSet(MDL(mdlBase + j * 3 + 2), cx, cy, cz);
                    rot = lbl_1_data_D0[r].y;
                    Hu3DModelRotSet(MDL(mdlBase + j * 3 + 2), 0.0f, rot, 0.0f);
                    Hu3DModelAttrReset(MDL(mdlBase + j * 3 + 2), 1);
                    Hu3DModelTPLvlSet(MDL(mdlBase + j * 3 + 2), 1.0f);
                    j++;
                    if (j >= 0x32) {
                        return;
                    }
                }
            }
        } else if (lbl_1_data_D0[r].row < rowStart + 2) {
            cellBase = (s32)(colF + lbl_1_data_D0[r].col);
            for (k = 0; k < 5; k++) {
                cell = cellBase + lbl_1_data_6D4[k] * 14;
                if (cell > colNow - 24 && cell < colNow + 24) {
                    cx = 250.0f * cell;
                    cz = 8000.0f * -(f32)lbl_1_data_D0[r].row;
                    cy = lbl_1_data_D0[r].x;
                    Hu3DModelPosSet(MDL(mdlBase + j * 3), cx, cy, cz);
                    rot = lbl_1_data_D0[r].y;
                    Hu3DModelRotSet(MDL(mdlBase + j * 3), 0.0f, rot, 0.0f);
                    Hu3DModelAttrReset(MDL(mdlBase + j * 3), 1);
                    Hu3DModelTPLvlSet(MDL(mdlBase + j * 3), 1.0f);
                    Hu3DModelPosSet(MDL(mdlBase + j * 3 + 1), cx, 0.0f, cz);
                    rot = lbl_1_data_D0[r].y;
                    Hu3DModelRotSet(MDL(mdlBase + j * 3 + 1), 0.0f, rot, 0.0f);
                    Hu3DModelAttrReset(MDL(mdlBase + j * 3 + 1), 1);
                    Hu3DModelTPLvlSet(MDL(mdlBase + j * 3 + 1), 1.0f);
                    cy = 0.0f;
                    Hu3DModelPosSet(MDL(mdlBase + j * 3 + 2), cx, cy, cz);
                    rot = lbl_1_data_D0[r].y;
                    Hu3DModelRotSet(MDL(mdlBase + j * 3 + 2), 0.0f, rot, 0.0f);
                    Hu3DModelAttrReset(MDL(mdlBase + j * 3 + 2), 1);
                    Hu3DModelTPLvlSet(MDL(mdlBase + j * 3 + 2), 1.0f);
                    j++;
                    if (j >= 0x32) {
                        return;
                    }
                }
            }
        } else if (lbl_1_data_D0[r].row == rowStart + 2) {
            if (j >= cb) {
                cb = j + 1;
            }
            cellBase = (s32)(colF + lbl_1_data_D0[r].col);
            for (k = 0; k < 7; k++) {
                cell = cellBase + lbl_1_data_6D4[k] * 14;
                if (cell > colNow - 36 && cell < colNow + 36) {
                    cx = 250.0f * cell;
                    cz = 8000.0f * -(f32)lbl_1_data_D0[r].row;
                    cy = lbl_1_data_D0[r].x;
                    Hu3DModelPosSet(MDL(mdlBase + cb * 3), cx, cy, cz);
                    rot = lbl_1_data_D0[r].y;
                    Hu3DModelRotSet(MDL(mdlBase + cb * 3), 0.0f, rot, 0.0f);
                    Hu3DModelAttrReset(MDL(mdlBase + cb * 3), 1);
                    Hu3DModelTPLvlSet(MDL(mdlBase + cb * 3), fadeF);
                    Hu3DModelPosSet(MDL(mdlBase + cb * 3 + 1), cx, 0.0f, cz);
                    rot = lbl_1_data_D0[r].y;
                    Hu3DModelRotSet(MDL(mdlBase + cb * 3 + 1), 0.0f, rot, 0.0f);
                    Hu3DModelAttrReset(MDL(mdlBase + cb * 3 + 1), 1);
                    Hu3DModelTPLvlSet(MDL(mdlBase + cb * 3 + 1), fadeF);
                    cy = 0.0f;
                    Hu3DModelPosSet(MDL(mdlBase + cb * 3 + 2), cx, cy, cz);
                    rot = lbl_1_data_D0[r].y;
                    Hu3DModelRotSet(MDL(mdlBase + cb * 3 + 2), 0.0f, rot, 0.0f);
                    Hu3DModelAttrReset(MDL(mdlBase + cb * 3 + 2), 1);
                    Hu3DModelTPLvlSet(MDL(mdlBase + cb * 3 + 2), fadeF);
                    cb++;
                    if (cb >= 0x32) {
                        return;
                    }
                }
            }
        }
    }
    for (; j < 0x14; j++) {
        Hu3DModelAttrSet(MDL(mdlBase + j * 3), 1);
        Hu3DModelAttrSet(MDL(mdlBase + j * 3 + 1), 1);
        Hu3DModelAttrSet(MDL(mdlBase + j * 3 + 2), 1);
    }
    for (; cb < 0x32; cb++) {
        Hu3DModelAttrSet(MDL(mdlBase + cb * 3), 1);
        Hu3DModelAttrSet(MDL(mdlBase + cb * 3 + 1), 1);
        Hu3DModelAttrSet(MDL(mdlBase + cb * 3 + 2), 1);
    }
}

/* Stage update (object fn_1_2114): runs the stage animation and the winner's camera cut. */
void fn_1_53DC(OMOBJ *obj)
{
    M734STAGE *st = obj->data;

    fn_1_31E8(st, 0);
    fn_1_31E8(st, 1);
    if (MgSeqModeGet() == 5) {
        if (MgSeqFrameNoGet() == 0) {
            Hu3DMotionTimeSet(st->mdlObj->mdlId[14], 0.0f);
            Hu3DMotionTimeSet(st->mdlObj->mdlId[0x1CF], 0.0f);
            Hu3DModelAttrReset(st->mdlObj->mdlId[14], 1);
            Hu3DModelAttrReset(st->mdlObj->mdlId[0x1CF], 1);
        }
        if (MgSeqFrameNoGet() == 60) {
            Hu3DModelAttrSet(st->mdlObj->mdlId[14], 1);
            Hu3DModelAttrSet(st->mdlObj->mdlId[0x1CF], 1);
        }
    }
    if (MgSeqModeGet() == 6 && MgSeqFrameNoGet() == 0) {
        if (lbl_1_bss_18 == 0) {
            Hu3DMotionTimeSet(st->mdlObj->mdlId[14], 0.0f);
        } else if (lbl_1_bss_18 == 1) {
            Hu3DMotionTimeSet(st->mdlObj->mdlId[0x1CF], 0.0f);
        }
    }
    if (MgSeqModeGet() == 6) {
        if (lbl_1_bss_18 == 0) {
            Hu3DModelAttrReset(st->mdlObj->mdlId[14], 1);
        } else if (lbl_1_bss_18 == 1) {
            Hu3DModelAttrReset(st->mdlObj->mdlId[0x1CF], 1);
        }
    }
    if (MgSeqModeGet() == 7) {
        st->timer = 0;
        fn_1_140(obj, fn_1_55E4);
    } else {
        st->timer++;
    }
}

/* Stage result phase: keeps animating, then plays the winner's camera and effect models. */
void fn_1_55E4(OMOBJ *obj)
{
    M734STAGE *st = obj->data;
    u16 cam;

    if (st->timer < 60) {
        fn_1_31E8(st, 0);
        fn_1_31E8(st, 1);
    }
    st->timer++;
    if (st->timer == 60 && lbl_1_bss_18 != -1) {
        if (lbl_1_bss_10 != 0) {
            GWMgRecordSet(4, lbl_1_data_C4);
        }
        if (lbl_1_bss_18 == 0) {
            cam = 1;
        } else {
            cam = 2;
        }
        st->camMotion = Hu3DModelCameraCreate(st->camMdl, cam);
        Hu3DCameraMotionOn(st->camMotion, cam);
        Hu3DCameraMotionStart(st->camMotion, cam);
        Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_rodata_A0[0], 0x10000000, 2));
        Hu3DModelAttrSet(Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_rodata_A0[1], 0x10000000, 2)), 0x40000001);
    }
    st->timer > (s16)60; // MATCH HACK
}

/* Puts both riders of a side on the ride's seat joints and leans them with the ride. */
void fn_1_5748(s16 side)
{
    Mtx mtx;
    Vec trans;
    Vec rot;
    f32 lean;
    HU3D_MODEL *model;

    lean = 20.0f * lbl_1_bss_24[lbl_1_bss_34[side]->p[0]]->leanSmooth / 7.5f;
    Hu3DModelObjMtxGet(lbl_1_bss_34[side]->mdl, lbl_1_data_944, mtx);
    Hu3DMtxTransGet(mtx, &trans);
    Hu3DMtxRotGet(mtx, &rot);
    model = &Hu3DData[lbl_1_bss_24[lbl_1_bss_34[side]->p[0]]->mg->actor->mdlId];
    mtxRot(model->mtx, 0.0f, 180.0f, -lean);
    mtxRotCat(model->mtx, rot.x, rot.y, rot.z);
    Hu3DModelPosSetV(lbl_1_bss_24[lbl_1_bss_34[side]->p[0]]->mg->actor->mdlId, &trans);
    Hu3DModelAttrReset(lbl_1_bss_24[lbl_1_bss_34[side]->p[0]]->mg->actor->mdlId, 1);
    lean = 20.0f * lbl_1_bss_24[lbl_1_bss_34[side]->p[1]]->leanSmooth / 7.5f;
    Hu3DModelObjMtxGet(lbl_1_bss_34[side]->mdl, lbl_1_data_956, mtx);
    Hu3DMtxTransGet(mtx, &trans);
    Hu3DMtxRotGet(mtx, &rot);
    model = &Hu3DData[lbl_1_bss_24[lbl_1_bss_34[side]->p[1]]->mg->actor->mdlId];
    mtxRot(model->mtx, 0.0f, 180.0f, -lean);
    mtxRotCat(model->mtx, rot.x, rot.y, rot.z);
    Hu3DModelPosSetV(lbl_1_bss_24[lbl_1_bss_34[side]->p[1]]->mg->actor->mdlId, &trans);
    Hu3DModelAttrReset(lbl_1_bss_24[lbl_1_bss_34[side]->p[1]]->mg->actor->mdlId, 1);
}

/* Switches the player's character motion (no-op if already playing). */
void fn_1_5AE8(M734PLAYER *p, s32 motion, f32 speed, u32 attr, f32 start)
{
    if (p->motion != motion) {
        p->motion = motion;
        CharMotionShiftSet(p->charNo, p->mg->omObj->mtnId[motion], start, speed, attr);
    }
}

/* Eases the lean value toward the stick-driven target and blends the lean motion. */
void fn_1_5B60(M734PLAYER *p)
{
    f32 target;
    f32 blend;

    target = 7.5f * p->lean;
    if (p->leanSmooth > target) {
        if (p->leanSmooth > 1.0f + target) {
            p->leanSmooth -= 1.0f;
        } else {
            p->leanSmooth = target;
        }
        if (p->leanSmooth < -7.5f) {
            p->leanSmooth = -7.5f;
        }
    } else if (p->leanSmooth < target) {
        if (p->leanSmooth < target - 1.0f) {
            p->leanSmooth += 1.0f;
        } else {
            p->leanSmooth = target;
        }
        if (p->leanSmooth > 7.5f) {
            p->leanSmooth = 7.5f;
        }
    }
    blend = 7.5f - p->leanSmooth;
    CharMotionShiftSet(p->charNo, p->mg->omObj->mtnId[1], blend, 0.0f, 0);
}

/* Player setup: side and seat assignment, character model. */
void fn_1_5CE0(OMOBJ *obj)
{
    M734PLAYER *p = obj->data;
    MGPLAYERPARAM param = { 0.0f, 0.0f, 0, 0, NULL, 0, 0, NULL };
    s32 cam;
    s32 left;

    p->timer = 0;
    p->charNo = GwPlayerConf[p->no].charNo;
    left = 1;
    if (GwPlayerConf[p->no].grp != 0 && GwPlayerConf[p->no].grp != 2) {
        left = 0;
    }
    p->side = left ? 0 : 1;
    p->padNo = GwPlayerConf[p->no].padNo;
    p->dif = GwPlayerConf[p->no].dif;
    p->win = 0;
    cam = p->side == 0 ? 1 : 2;
    if (p->side == 0) {
        lbl_1_bss_34[0]->p[lbl_1_bss_20] = p->no;
        lbl_1_data_928[1 - lbl_1_bss_20] = p->no;
        p->slot = lbl_1_bss_20++;
    } else {
        lbl_1_bss_34[1]->p[lbl_1_bss_1C - 2] = p->no;
        lbl_1_data_928[5 - lbl_1_bss_1C] = p->no;
        p->slot = lbl_1_bss_1C++;
    }
    param.height = 150.0f;
    param.radius = 40.0f;
    param.param = p->no;
    param.type = 0;
    param.attr = 0;
    param.correctHookParam = 0;
    param.narrowHook = NULL;
    param.correctHook = NULL;
    p->mg = MgPlayerCreate(p->no, &param, 0x10, cam, 1, lbl_1_data_930);
    p->iscom = GwPlayerConf[p->no].iscom;
    p->leanSmooth = 0.0f;
    MgPlayerComStkOn(p->mg);
    Hu3DModelCameraSet(p->mg->actor->mdlId, cam);
    MgPlayerDespawn(p->mg);
    p->motion = 1;
    fn_1_140(obj, fn_1_601C);
}

/* Intro: the rider follows the ride's seat joint. */
void fn_1_601C(OMOBJ *obj)
{
    M734PLAYER *p = obj->data;

    p->timer++;
    fn_1_5B60(p);
    fn_1_5748(p->side);
    if (MgSeqModeGet() == 5) {
        p->timer = 0;
        fn_1_140(obj, fn_1_6560);
        return;
    }
}

void fn_1_6560(OMOBJ *obj)
{
    M734PLAYER *p = obj->data;

    fn_1_5B60(p);
    fn_1_5748(p->side);
    if (MgSeqModeGet() == 5) {
        MgPlayerComStkOff(p->mg);
        p->timer = 0;
        fn_1_140(obj, fn_1_6AA0);
        return;
    }
}

/* Race: COM players run their AI, everyone leans with the ride. */
void fn_1_6AA0(OMOBJ *obj)
{
    M734PLAYER *p = obj->data;

    p->timer++;
    if (p->iscom != 0) {
        fn_1_824C(obj);
    }
    fn_1_5B60(p);
    fn_1_5748(p->side);
    if (MgSeqModeGet() == 6) {
        MgPlayerComStkOn(p->mg);
        p->timer = 0;
        fn_1_140(obj, fn_1_7000);
        return;
    }
}

/* Finish phase: settles the riders until the result starts. */
void fn_1_7000(OMOBJ *obj)
{
    M734PLAYER *p = obj->data;

    p->timer++;
    if (p->timer < 5) {
        fn_1_5B60(p);
    }
    fn_1_5748(p->side);
    if (p->timer == 5) {
        fn_1_5AE8(p, 0, 1.0f, 0x40000001, 0.0f);
    }
    if (MgSeqModeGet() == 7) {
        p->timer = 0;
        if (lbl_1_bss_18 != -1) {
            fn_1_140(obj, fn_1_75D0);
            return;
        } else {
            fn_1_140(obj, fn_1_79BC);
            return;
        }
    }
}

void fn_1_75D0(OMOBJ *obj)
{
    M734PLAYER *p = obj->data;

    fn_1_5748(p->side);
    p->timer++;
    if (MgSeqModeGet() == 8) {
        p->timer = 0;
        fn_1_140(obj, fn_1_7D9C);
        return;
    }
}

void fn_1_79BC(OMOBJ *obj)
{
    M734PLAYER *p = obj->data;

    fn_1_5748(p->side);
    if (MgSeqModeGet() == 8) {
        p->timer = 0;
        fn_1_140(obj, fn_1_7D9C);
        return;
    }
}

/* Result: winners cheer, losers sulk. */
void fn_1_7D9C(OMOBJ *obj)
{
    M734PLAYER *p = obj->data;

    fn_1_5748(p->side);
    if (p->win != 0) {
        if (p->timer <= 1) {
            fn_1_5AE8(p, 2, 4.0f, 0, 0.0f);
        } else if (Hu3DMotionEndCheck(p->mg->actor->mdlId)) {
            Hu3DMotionTimeSet(p->mg->actor->mdlId, 10.0f);
        }
    } else {
        fn_1_5AE8(p, 3, 4.0f, 0, 0.0f);
    }
    p->timer++;
}

/* COM steering: finds the widest gaps in the upcoming obstacle row and aims the stick at one of them.
 * A COM player whose partner is human just copies the partner's stick. */
void fn_1_824C(OMOBJ *obj)
{
    s32 pick = 0;
    M734PLAYER *p = obj->data;
    f32 gaps[20];
    f32 width[20];
    s32 idx[20];
    Vec pos;
    s32 n;
    s32 i;
    s32 j;
    s32 k;
    s32 xi;
    s32 frames;
    s32 cx;
    s32 wBest;
    s32 colBase;
    s32 best;
    s32 row;
    s32 cell;
    s32 tmp;
    f32 zr;
    f32 speed;
    f32 accN;
    f32 accDist;
    f32 twoZr;
    f32 twoSpeed;
    f32 rest;
    f32 stick;
    f32 m;
    f32 wMax;
    f32 swap;
    f32 rnd;

    if (lbl_1_bss_24[lbl_1_data_928[p->slot]]->iscom == 0) {
        p->stick = lbl_1_bss_24[lbl_1_data_928[p->slot]]->stick;
        return;
    }
    if (p->timer % lbl_1_data_30[p->dif] != 0) {
        return;
    }
    if (lbl_1_bss_34[p->side]->state != 0) {
        return;
    }
    Hu3DModelPosGet(lbl_1_bss_34[p->side]->mdl, &pos);
    if (-208000.0f > pos.z) {
        p->stick = 0.0f;
        return;
    }
    zr = (s32)(800000.0f + pos.z) % 8000;
    twoZr = 2.0f * zr;
    speed = lbl_1_bss_34[p->side]->speed;
    twoSpeed = 2.0f * speed;
    accN = (177.77777f - speed) / 1.4814814f;
    accDist = speed * accN + 1.4814814f * (accN * (accN - 1.0f)) / 2.0f;
    if (zr >= accDist) {
        rest = (zr - accDist) / 177.77777f;
        frames = (s32)(accN + rest);
    } else {
        frames = (s32)((1.4814814f + (sqrtf((twoSpeed - 1.4814814f) * (twoSpeed - 1.4814814f) - 5.9259257f * (twoSpeed - twoZr)) - twoSpeed)) / 2.9629629f);
    }
    if (frames == 0) {
        return;
    }
    row = -(s32)(pos.z / 8000.0f) + 1;
    xi = (s32)(pos.x / 250.0f);
    if (xi >= 0) {
        colBase = (xi + 7) / 14 * 14;
    } else {
        colBase = (xi - 7) / 14 * 14;
    }
    n = 0;
    gaps[n++] = pos.x - 30.0f * frames - 400.0f;
    for (j = 0; j < lbl_1_data_6D0; j++) {
        if (row == lbl_1_data_D0[j].row) {
            cell = colBase + lbl_1_data_D0[j].col;
            for (k = -1; k <= 1; k++) {
                cx = (s32)(250.0f * (cell + k * 14));
                if (cx > pos.x - 30.0f * frames - 400.0f && cx < 400.0f + (pos.x + 30.0f * frames)) {
                    gaps[n++] = cx;
                }
            }
        }
    }
    gaps[n++] = 400.0f + (pos.x + 30.0f * frames);
    for (i = 0; i < n - 1; i++) {
        m = gaps[i];
        best = i;
        for (j = i + 1; j < n; j++) {
            if (gaps[j] < m) {
                m = gaps[j];
                best = j;
            }
        }
        swap = gaps[i];
        gaps[i] = m;
        gaps[best] = swap;
    }
    for (i = 0; i < n; i++) {
        idx[i] = i;
    }
    for (i = 0; i < n - 1; i++) {
        width[i] = gaps[i + 1] - gaps[i];
    }
    for (i = 0; i < n - 2; i++) {
        wMax = width[idx[i]];
        wBest = i;
        for (j = i + 1; j < n - 1; j++) {
            if (width[idx[j]] > wMax) {
                wMax = width[idx[j]];
                wBest = j;
            }
        }
        tmp = idx[i];
        idx[i] = idx[wBest];
        idx[wBest] = tmp;
    }
    rnd = lbl_1_data_68[frames / 5] + frandf();
    switch (p->dif) {
    case 0:
        if (n >= 4) {
            if (frandf() > lbl_1_data_38[0][2]) {
                pick = 3;
            } else if (frandf() > lbl_1_data_38[0][1]) {
                pick = 2;
            } else if (frandf() > lbl_1_data_38[0][0]) {
                pick = 1;
            }
        } else if (n >= 3) {
            if (frandf() > lbl_1_data_38[0][1]) {
                pick = 2;
            } else if (frandf() > lbl_1_data_38[0][0]) {
                pick = 1;
            }
        } else if (n >= 2) {
            if (frandf() > lbl_1_data_38[0][0]) {
                pick = 1;
            }
        }
        break;
    case 1:
    case 2:
    case 3:
        if (n >= 3) {
            if (frandf() > lbl_1_data_38[p->dif][1]) {
                pick = 2;
            } else if (frandf() > lbl_1_data_38[p->dif][0]) {
                pick = 1;
            }
        } else if (n >= 2) {
            if (frandf() > lbl_1_data_38[p->dif][0]) {
                pick = 1;
            }
        }
        break;
    }
    stick = ((gaps[idx[pick]] + gaps[idx[pick] + 1]) / 2.0f - pos.x) / frames / 30.0f;
    if (width[idx[pick]] < 800.0f && frames <= 5) {
        if (stick > 0.0f) {
            stick = 1.0f;
        }
        if (stick < 0.0f) {
            stick = -1.0f;
        }
    }
    if (stick > 1.0f) {
        stick = 1.0f;
    }
    if (stick < -1.0f) {
        stick = -1.0f;
    }
    p->stick = stick;
}

/* Creates the ride model for one side. */
void fn_1_8FFC(OMOBJ *obj)
{
    M734RIDE *r = obj->data;
    s32 cam;

    r->mdl = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_rodata_98[r->side], 0x10000000, 2));
    Hu3DModelShadowSet(r->mdl);
    if (r->side == 0) {
        cam = 1;
    } else {
        cam = 2;
    }
    Hu3DModelCameraSet(r->mdl, cam);
    Hu3DModelPosSet(r->mdl, 0.0f, 0.0f, 56888.887f);
    r->tilt = 0.0f;
    r->speed = 177.77777f;
    r->state = 0;
    r->bob = 0.0f;
    r->timer = 0;
    fn_1_140(obj, fn_1_910C);
}

/* Nudges the rider placeholder joint of the ride model, then starts the countdown idle. */
void fn_1_910C(OMOBJ *obj)
{
    M734RIDE *r = obj->data;
    HU3D_MODEL *model;
    HSF_DATA *hsf;
    HSF_OBJECT *root;
    HSF_OBJECT *o;
    f32 ofs;
    u32 i;

    model = &Hu3DData[r->mdl];
    hsf = model->hsf;
    root = hsf->root;
    for (i = 0; i < root->mesh.childNum; i++) {
        o = root->mesh.child[i];
        if (strcmp(lbl_1_data_968, o->name) == 0) {
            if (lbl_1_bss_24[r->p[0]]->charNo == 8) {
                ofs = -20.0f;
            }
            o->mesh.base.pos.y += ofs;
        }
    }
    r->timer = 0;
    fn_1_140(obj, fn_1_93A0);
}

/* Keeps the ride's animation speed in step with its forward speed. */
void fn_1_9200(M734RIDE *r)
{
    f32 speed = r->speed;
    f32 motSpeed;

    if (speed < -1.4814814f) {
        motSpeed = 0.0f;
    } else {
        motSpeed = 12.0f * speed / 177.77777f;
        motSpeed += 2.0f * (0.5f * (0.5f - frandf()));
    }
    Hu3DMotionSpeedSet(r->mdl, motSpeed);
    if (Hu3DMotionEndCheck(r->mdl)) {
        Hu3DMotionTimeSet(r->mdl, 0.0f);
    }
}

/* Moves cur toward target at a rate that grows with |rate|. */
f32 fn_1_92F8(f32 cur, f32 target, f32 rate)
{
    if (rate < 0.0f) {
        rate = -rate;
    }
    if (target > cur) {
        cur += (2.0f + rate / 30.0f) * lbl_1_data_720;
        if (cur > target) {
            cur = target;
        }
    } else {
        cur -= (2.0f + rate / 30.0f) * lbl_1_data_720;
        if (cur < target) {
            cur = target;
        }
    }
    return cur;
}

/* Countdown phase: the ride weaves side to side on a scripted track until the race starts. */
void fn_1_93A0(OMOBJ *obj)
{
    M734RIDE *r = obj->data;
    Vec pos;
    f32 lean;
    f32 target;

    lbl_1_data_720 = 0.5f;
    Hu3DModelPosGet(r->mdl, &pos);
    lean = lbl_1_data_724[r->timer * 45 / 320];
    if (lean > 0.0f) {
        lbl_1_bss_24[r->p[0]]->lean = lbl_1_bss_24[r->p[1]]->lean = 0.7f;
    } else if (lean < 0.0f) {
        lbl_1_bss_24[r->p[0]]->lean = lbl_1_bss_24[r->p[1]]->lean = -0.7f;
    }
    target = 0.7f * (90.0f * -(lean / 30.0f));
    r->tilt = fn_1_92F8(r->tilt, target, lean);
    Hu3DModelRotSet(r->mdl, 0.0f, 0.0f, r->tilt);
    pos.x += lean;
    r->bobCnt += frandmod(8);
    pos.y = 60.0 * sin(3.141592653589793 * r->bobCnt / 200.0);
    pos.z -= r->speed;
    Hu3DModelPosSetV(r->mdl, &pos);
    fn_1_9200(r);
    r->timer++;
    if (MgSeqModeGet() == 5) {
        r->timer = 0;
        fn_1_140(obj, fn_1_9C5C);
        return;
    }
}

/* Checks the ride against the obstacle grid. Returns 2 for a head-on hit, 1 for a glancing hit, 0 for none. */
s32 fn_1_97E0(M734RIDE *r, Vec pos, f32 speed, f32 tilt, s32 *dir, f32 *dev, f32 *snapX, f32 *snapZ)
{
    s32 row;
    s32 rowPos;
    s32 colBase;
    s32 i;
    s32 k;
    s32 cell;
    s32 xi;
    f32 wide;
    f32 narrow;
    f32 cx;

    row = -(s32)(pos.z / 8000.0f) + 1;
    rowPos = 8000 - (s32)(80000.0f - pos.z) % 8000;
    if (rowPos <= 204.0f + speed) {
        wide = 400.0 * cos(3.141592653589793 * tilt / 180.0);
        narrow = 150.0f;
        xi = (s32)(pos.x / 250.0f);
        if (xi >= 0) {
            colBase = (xi + 7) / 14 * 14;
        } else {
            colBase = (xi - 7) / 14 * 14;
        }
        for (i = 0; i < lbl_1_data_6D0; i++) {
            if (row == lbl_1_data_D0[i].row) {
                cell = colBase + lbl_1_data_D0[i].col;
                for (k = -1; k <= 1; k++) {
                    cx = 250.0f * (cell + k * 14);
                    if (pos.x - narrow <= cx && pos.x + narrow >= cx) {
                        *snapX = cx;
                        *snapZ = 80.0f + (pos.z - 204.0f);
                        lbl_1_bss_328[r->side] = i;
                        lbl_1_data_C8[r->side] = 90;
                        Hu3DMotionTimeSet(lbl_1_bss_330->mdlObj->mdlId[r->side + 0x1D0], 0.0f);
                        return 2;
                    } else if (pos.x - wide <= cx && pos.x + wide >= cx) {
                        *snapZ = 80.0f + (pos.z - 204.0f);
                        if (pos.x <= cx) {
                            *dir = -1;
                            *snapX = pos.x + (cx - pos.x) / 2.0f;
                        } else {
                            *dir = 1;
                            *snapX = pos.x + (cx - pos.x) / 2.0f;
                        }
                        if (pos.x > cx) {
                            *dev = pos.x - cx;
                        } else {
                            *dev = cx - pos.x;
                        }
                        if (wide != 0.0f) {
                            *dev /= wide;
                        }
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

f32 fn_1_9C40(s32 idx)
{
    return lbl_1_bss_24[idx]->stick;
}

static s32 fn_1_9C5C_play(s32 se)
{
    return HuAudFXPlayVolPan(se, 0x7F, 0x40);
}

static void fn_1_9C5C_stop(s32 se)
{
    HuAudFXStop(se);
}

/* Race phase: steers the ride from the two riders' sticks and handles obstacle hits. */
void fn_1_9C5C(OMOBJ *obj)
{
    M734RIDE *r = obj->data;
    Vec pos;
    Vec effPos;
    Vec effVel;
    f32 stickA;
    f32 stickB;
    f32 dev;
    f32 snapX;
    f32 snapZ;
    f32 move;
    f32 target;
    f32 dist;
    s32 dir;
    s16 res;
    s16 cam;

    lbl_1_data_720 = 1.0f;
    r->timer++;
    fn_1_9200(r);
    if (r->side == lbl_1_bss_18) {
        if (MgSeqModeGet() > 7 || (MgSeqModeGet() == 7 && MgSeqFrameNoGet() >= 60)) {
            if (MgSeqModeGet() == 7 && MgSeqFrameNoGet() == 60) {
                Hu3DModelPosSet(r->mdl, 815.0f, -3101.0f, -10108.0f);
                r->speed = 52.491665f;
            } else {
                Hu3DModelPosGet(r->mdl, &pos);
                pos.x += 12.15f;
                pos.y += 1.2729167f;
                pos.z += -52.491665f;
                Hu3DModelPosSetV(r->mdl, &pos);
            }
            return;
        }
    }
    if (MgSeqModeGet() < 5) {
        return;
    }
    Hu3DModelPosGet(r->mdl, &pos);
    if (r->state == 2) {
        r->speed += r->decel;
        if (r->speed >= 0.0f) {
            r->speed = 0.0f;
            r->state = 0;
            if (MgSeqModeGet() == 5) {
                if (r->side == 0) {
                    lbl_1_bss_334[0] = fn_1_9C5C_play(0x602);
                } else {
                    lbl_1_bss_334[1] = fn_1_9C5C_play(0x603);
                }
            }
        }
        pos.z -= r->speed;
        lbl_1_bss_24[r->p[0]]->lean = lbl_1_bss_24[r->p[1]]->lean = 0.0f;
    } else if (r->state == 1) {
        pos.x += 5.0f * r->hitDir * r->hitScale;
        pos.z -= r->speed;
        target = 0.7f * (90.0f * -(5.0f * r->hitDir / 30.0f));
        r->tilt = fn_1_92F8(r->tilt, target, 5.0f * r->hitDir);
        Hu3DModelRotSet(r->mdl, 0.0f, 0.0f, r->tilt);
        r->hitTimer--;
        if (r->hitTimer <= 0) {
            r->state = 0;
            if (MgSeqModeGet() == 5) {
                if (r->side == 0) {
                    lbl_1_bss_334[0] = fn_1_9C5C_play(0x602);
                } else {
                    lbl_1_bss_334[1] = fn_1_9C5C_play(0x603);
                }
            }
        }
        lbl_1_bss_24[r->p[0]]->lean = lbl_1_bss_24[r->p[1]]->lean = 0.0f;
    } else {
        if (lbl_1_bss_24[r->p[0]]->iscom != 0) {
            stickA = fn_1_9C40(r->p[0]);
        } else {
            stickA = HuPadStkXf[lbl_1_bss_24[r->p[0]]->padNo];
            lbl_1_bss_24[r->p[0]]->stick = stickA;
        }
        if (lbl_1_bss_24[r->p[1]]->iscom != 0) {
            stickB = fn_1_9C40(r->p[1]);
        } else {
            stickB = HuPadStkXf[lbl_1_bss_24[r->p[1]]->padNo];
            lbl_1_bss_24[r->p[1]]->stick = stickB;
        }
        if (MgSeqModeGet() >= 7) {
            if (r->side == lbl_1_bss_18) {
                if (r->speed > 35.555553f) {
                    r->speed -= 3.7037036f;
                }
                if (MgSeqModeGet() == 7 && MgSeqFrameNoGet() == 60) {
                    pos.z = -224000.0f;
                }
            }
            move = 0.0f;
            lbl_1_bss_24[r->p[0]]->lean = lbl_1_bss_24[r->p[1]]->lean = 0.0f;
        } else if (MgSeqModeGet() >= 6) {
            if (r->side == lbl_1_bss_18) {
                if (r->speed > 35.555553f) {
                    r->speed -= 3.7037036f;
                }
            } else if (r->speed > 17.777777f) {
                r->speed -= 4.444444f;
            }
            move = 0.0f;
            lbl_1_bss_24[r->p[0]]->lean = lbl_1_bss_24[r->p[1]]->lean = 0.0f;
        } else {
            r->speed += 1.4814814f;
            if (r->speed > 177.77777f) {
                r->speed = 177.77777f;
            }
            dist = stickA - stickB;
            if (dist < 0.0f) {
                dist = -dist;
            }
            r->speed -= 0.5925926f * dist;
            r->speed *= 1.0f - 0.005f * dist;
            move = 10.0f * (stickA + stickB);
            if (stickA * stickB > 0.0f) {
                move *= 1.5f;
            }
            lbl_1_bss_24[r->p[0]]->lean = stickA;
            lbl_1_bss_24[r->p[1]]->lean = stickB;
        }
        target = 0.7f * (90.0f * -(move / 30.0f));
        r->tilt = fn_1_92F8(r->tilt, target, move);
        Hu3DModelRotSet(r->mdl, 0.0f, 0.0f, r->tilt);
        pos.x += move;
        pos.z -= r->speed;
        res = fn_1_97E0(r, pos, r->speed, target, &dir, &dev, &snapX, &snapZ);
        if (res == 2) {
            if (r->side == 0) {
                fn_1_9C5C_stop(lbl_1_bss_334[0]);
                if (MgSeqModeGet() == 5) {
                    HuAudFXPlayVolPan(0x605, 0x7F, 0x40);
                }
            } else {
                fn_1_9C5C_stop(lbl_1_bss_334[1]);
                if (MgSeqModeGet() == 5) {
                    HuAudFXPlayVolPan(0x606, 0x7F, 0x40);
                }
            }
            if (MgSeqModeGet() == 5) {
                omVibrate(r->p[0], 20, 7, 3);
                omVibrate(r->p[1], 20, 7, 3);
            }
            r->state = 2;
            r->hitTimer = 60;
            r->decel = r->speed / 60.0f;
            if (r->speed > 29.62963f) {
                r->speed = -r->speed;
            } else {
                r->speed = -29.62963f;
            }
            if (r->side == 0) {
                cam = 1;
            } else {
                cam = 2;
            }
            effPos.x = snapX;
            effPos.y = 200.0f + pos.y;
            effPos.z = snapZ;
            effVel.z = 100.0f;
            effVel.y = 0.0f;
            effVel.x = 0.0f;
            CharEffectHitCreate(cam, &effPos, &effVel);
            effPos.y -= 50.0f;
            effPos.x += 50.0f;
            CharEffectHitCreate(cam, &effPos, &effVel);
            effPos.x -= 100.0f;
            CharEffectHitCreate(cam, &effPos, &effVel);
            CharEffectLayerSet(1);
        } else if (res == 1) {
            if (r->side == 0) {
                fn_1_9C5C_stop(lbl_1_bss_334[0]);
                if (MgSeqModeGet() == 5) {
                    HuAudFXPlayVolPan(0x605, 0x7F, 0x40);
                }
            } else {
                fn_1_9C5C_stop(lbl_1_bss_334[1]);
                if (MgSeqModeGet() == 5) {
                    HuAudFXPlayVolPan(0x606, 0x7F, 0x40);
                }
            }
            if (MgSeqModeGet() == 5) {
                omVibrate(r->p[0], 10, 7, 3);
                omVibrate(r->p[1], 10, 7, 3);
            }
            r->state = 1;
            r->hitTimer = 30;
            r->speed = 0.2f * r->speed * (0.5f + dev / 2.0f);
            if (r->speed < 7.4074073f) {
                r->speed = 7.4074073f;
            }
            r->hitDir = dir;
            r->hitScale = 1.0f - 0.8f * dev;
            if (r->side == 0) {
                cam = 1;
            } else {
                cam = 2;
            }
            if (cos(3.141592653589793 * r->tilt / 180.0) != 0.0) {
                effPos.x = snapX;
                effPos.y = 100.0 + (pos.y + (snapX - pos.x) * sin(3.141592653589793 * r->tilt / 180.0) / cos(3.141592653589793 * r->tilt / 180.0));
                effPos.z = snapZ;
                effVel.z = 100.0f;
                effVel.y = 0.0f;
                effVel.x = 0.0f;
                CharEffectHitCreate(cam, &effPos, &effVel);
                CharEffectLayerSet(1);
            }
        }
    }
    r->bobCnt += frandmod(8);
    pos.y = 60.0 * sin(3.141592653589793 * r->bobCnt / 200.0);
    lbl_1_data_718[r->side] = 100.0f + r->bob;
    Hu3DModelPosSetV(r->mdl, &pos);
}
