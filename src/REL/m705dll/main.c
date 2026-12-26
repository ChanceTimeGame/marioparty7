#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgactor.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/process.h"
#include "game/sprite.h"

/* m705: minigame with 4 players on a conveyor of rotating platforms. Work structs are guesses from field use. */

extern void *memset(void *dst, int val, u32 n);
extern void OSReport(const char *fmt, ...);

/* Camera work (object fn_1_D5C / fn_1_F50). */
typedef struct M705Cam_s {
    /* 0x00 */ Vec eye;
    /* 0x0C */ Vec target;
    /* 0x18 */ s32 unk18;
} M705CAM; /* size 0x1C */

/* Game manager work (bss_C4). */
typedef struct M705Work_s {
    /* 0x00 */ OMOBJ *mdlObj; /* holds the 0x3A model ids in mdlId */
    /* 0x04 */ s16 camMotion;
    /* 0x06 */ s16 camMotionData;
    /* 0x08 */ s16 camState;
    /* 0x0A */ s16 timer;
    /* 0x0C */ f32 scroll[6];
    /* 0x24 */ u32 score[4];
    /* 0x34 */ s16 mdlA;
    /* 0x36 */ s16 mdlC;
    /* 0x38 */ s16 mdlB;
    /* 0x3A */ s16 mdlD;
    /* 0x3C */ s32 motA;
    /* 0x40 */ s32 motC;
    /* 0x44 */ s32 motB;
    /* 0x48 */ s32 motD;
} M705WORK; /* size 0x4C */

/* Per-player work (bss_AC). */
typedef struct M705Player_s {
    /* 0x00 */ MGPLAYER *mg;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ s16 no;
    /* 0x08 */ s16 slot;
    /* 0x0A */ s16 grp;
    /* 0x0C */ s16 charNo;
    /* 0x0E */ s16 padNo;
    /* 0x10 */ s32 motion;
    /* 0x14 */ s32 timer;
    /* 0x18 */ s16 cursor;
    /* 0x1A */ s16 wait;
    /* 0x1C */ s16 unk1C;
    /* 0x1E */ s16 unk1E;
    /* 0x20 */ f32 unk20;
    /* 0x24 */ s16 unk24[3];
    /* 0x2A */ s16 iscom;
    /* 0x2C */ s16 dif;
    /* 0x2E */ s16 unk2E;
    /* 0x30 */ s16 unk30;
    /* 0x32 */ u8 unk32[2];
} M705PLAYER; /* size 0x34 */

void fn_1_284(s16 mode, s16 frame);
void fn_1_2FC(s16 mode, s16 frame);
void fn_1_300(s16 mode, s16 frame);
void fn_1_374(s16 mode, s16 frame);
void fn_1_378(s16 mode, s16 frame);
void fn_1_3CC(s16 mode, s16 frame);
void fn_1_3D0(s16 mode, s16 frame);
void fn_1_3D4(s16 mode, s16 frame);
void fn_1_3D8(s16 mode, s16 frame);
void fn_1_52C(OMOBJ *obj);
void fn_1_634(OMOBJ *obj);
void fn_1_684(OMOBJ *obj);
void fn_1_D5C(OMOBJ *obj);
void fn_1_11D0(OMOBJ *obj);
void fn_1_2288(OMOBJ *obj);
void fn_1_261C(OMOBJ *obj);
void fn_1_2A9C(MGPLAYER *player);
void fn_1_2B24(MGPLAYER *player);
void fn_1_2E70(OMOBJ *obj);
void fn_1_3158(OMOBJ *obj);
void fn_1_32A0(OMOBJ *obj);
void fn_1_3308(OMOBJ *obj);
void fn_1_37A0(OMOBJ *obj);
void fn_1_46E8(OMOBJ *obj);
void fn_1_510C(OMOBJ *obj);
void fn_1_5B20(OMOBJ *obj);
void fn_1_5CA0(OMOBJ *obj);
void fn_1_260(void);

/* Data */
MGSEQPARAM lbl_1_data_0
    = { 20, 0, fn_1_284, fn_1_2FC, fn_1_300, fn_1_374, fn_1_378, fn_1_3CC, fn_1_3D0, fn_1_3D4, fn_1_3D8 };
s32 lbl_1_data_28[2] = { -1, 0 };
char *lbl_1_data_74[4] = { "mg705-null-cha01", "mg705-null-cha2", "mg705-null-cha3", "mg705-null-cha4" };
char *lbl_1_data_CC[5] = { "mg705-null-A", "mg705-null-A1", "mg705-null-A2", "mg705-null-A3", "mg705-null-A4" };
char *lbl_1_data_128[5] = { "mg705-null-A5", "mg705-null-A6", "mg705-null-A7", "mg705-null-A8", "mg705-null-A9" };
MGSCORE *lbl_1_data_13C[4] = { NULL, NULL, NULL, NULL };
s16 lbl_1_data_14C[4] = { 0, 0, 0, 0 };
Vec lbl_1_data_154 = { 0.0f, 100.0f, 1000.0f };
Vec lbl_1_data_160 = { 0.0f, 1.0f, 0.0f };
Vec lbl_1_data_16C[9] = {
    { 0.0f, 200.0f, 0.0f },
    { -300.0f, 10.0f, 0.0f },
    { -100.0f, 10.0f, 0.0f },
    { 100.0f, 10.0f, 0.0f },
    { 300.0f, 10.0f, 0.0f },
    { 0.0f, 1.0f, 1420.0f },
    { 0.0f, 1.0f, 1310.0f },
    { -135.0f, 1.0f, 1470.0f },
    { 135.0f, 1.0f, 1470.0f },
};
u32 lbl_1_data_1D8[7] = { 0xB00000, 0xB0000B, 0xB0001D, 0xB0001E, 0xB00006, 0xB00007, 0 };
MGPLAYERFUNC lbl_1_data_1F4[18] = { fn_1_2A9C, fn_1_2B24 };
s32 lbl_1_data_23C[4] = { 1, 1, 8, 2 };
HU3DPARMANPARAM lbl_1_data_24C[4] = {
    { 0x28, { 0, 0 }, 0.025f, 90.0f, 90.0f, { 0.0f, 0.05f, 0.0f }, 1.0f, 0.98f, 60.0f, 0.98f, 1,
        { { 0xFF, 0xFF, 0xFF, 0x70 } }, { { 0xFF, 0xFF, 0xFF, 0x30 } } },
    { 0x28, { 0, 0 }, 0.025f, 90.0f, 90.0f, { 0.0f, 0.05f, 0.0f }, 1.0f, 0.98f, 60.0f, 0.98f, 1,
        { { 0xFF, 0xFF, 0xFF, 0x70 } }, { { 0xFF, 0xFF, 0xFF, 0x30 } } },
    { 0x28, { 0, 0 }, 0.2f, 90.0f, 90.0f, { 0.0f, 0.05f, 0.0f }, 1.0f, 0.98f, 60.0f, 0.98f, 1,
        { { 0xFF, 0xFF, 0xFF, 0xFF } }, { { 0xFF, 0xFF, 0xFF, 0x40 } } },
    { 0x28, { 0, 0 }, 0.05f, 90.0f, 90.0f, { 0.0f, 0.05f, 0.0f }, 1.0f, 0.98f, 60.0f, 0.98f, 1,
        { { 0xFF, 0xFF, 0xFF, 0xFF } }, { { 0xFF, 0xFF, 0xFF, 0x40 } } },
};

/* Bss, declared in reverse so it is emitted in address order. */
s16 lbl_1_bss_C8[4][6];
M705WORK *lbl_1_bss_C4;
s16 lbl_1_bss_BC[4];
M705PLAYER *lbl_1_bss_AC[4];
s32 lbl_1_bss_A8;
s16 lbl_1_bss_A4;
ANIMDATA *lbl_1_bss_94[4];
ANIMDATA *lbl_1_bss_90;
s32 lbl_1_bss_8C;
s16 lbl_1_bss_C[4][16];
s32 lbl_1_bss_8;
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
    lbl_1_bss_4 = MgActorObjectSetup();
    {
        Vec pos = { -100.0f, 8000.0f, 0.0f };
        Vec up = { 0.0f, 1.0f, 0.0f };
        Vec target = { 0.0f, 0.0f, 0.0f };

        Hu3DShadowMultiCreate(24.0f, 10.0f, 10000.0f, 1);
        Hu3DShadowMultiColSet(0, 0, 0, 1);
        Hu3DShadowMultiPosSet(&pos, &up, &target, 1);
        Hu3DShadowMultiTPLvlSet(0.5f, 1);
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

    obj = omAddObjEx(lbl_1_bss_4, 100, 0, 0, 0, fn_1_52C);
    obj->data = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    memset(obj->data, 0, 4);
    MgSeqModeNext();
}

void fn_1_2FC(s16 mode, s16 frame)
{
}

void fn_1_300(s16 mode, s16 frame)
{
    if (lbl_1_data_28[0] == -1) {
        if (lbl_1_bss_0 == 5) {
            lbl_1_data_28[0] = HuAudSStreamPlay(0x35);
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

const u8 lbl_1_rodata_48[4][3] = { { 0xFF, 0x0F, 0x14 }, { 0x10, 0x97, 0xFF }, { 0x00, 0xF6, 0x0C }, { 0xFC, 0xE4, 0x05 } };
const f32 lbl_1_rodata_54[4] = { 0.4f, 0.6f, 0.8f, 1.0f };
const s32 lbl_1_rodata_64[16] = { 0x540001, 0x540002, 0x540003, 0x540004, 0x540005, 0x540006, 0x540007, 0x540008,
    0x540009, 0x54001C, 0x540013, 0x540000, 0x54000A, 0x54000B, 0x54000C, 0x54000D };
const s32 lbl_1_rodata_A4[6] = { 2, 3, 4, 5, 7, 7 };
const s32 lbl_1_rodata_BC[6] = { 1, 1, 1, 1, 1, 1 };
const f32 lbl_1_rodata_D4[6][2] = { { -46.0f, -1929.0f }, { -140.0f, -1674.0f }, { -215.0f, -1280.0f },
    { -393.0f, -591.0f }, { -327.0f, 805.0f }, { -409.0f, 1149.0f } };
const f32 lbl_1_rodata_104[6] = { 100.0f, 300.0f, 600.0f, 400.0f, 200.0f, 500.0f };
const f32 lbl_1_rodata_11C[6] = { 2.0f, 3.0f, 5.0f, 8.0f, 17.0f, 30.0f };
const s16 lbl_1_rodata_134[6] = { 0, 1, 2, 1, 3, 1 };

/* Plays a sound panned by the on-screen x position of a 3D point. */
void fn_1_3DC(s16 cam, Vec *pos, s16 se)
{
    Vec out;
    s16 pan;

    Hu3D3Dto2D(pos, cam, &out);
    if (cam == 1) {
        if (out.x > 449.0f) {
            pan = 0x50;
        } else if (out.x < 126.0f) {
            pan = 0x30;
        } else {
            pan = 48.0f + 32.0f * (out.x - 126.0f) / 323.0f;
        }
    }
    HuAudFXPlayVolPan(se, 0x7F, pan);
}

void fn_1_4D0(s32 seNo)
{
    HuAudFXStop(seNo);
}

void fn_1_4F8(s16 pan, s16 se)
{
    HuAudFXPlayVolPan(se, 0x7F, pan);
}

void fn_1_52C(OMOBJ *obj)
{
    s32 i;

    fn_1_A0(0x3C, 0x1C, fn_1_D5C);
    lbl_1_bss_C4 = fn_1_A0(0xA, 0x4C, fn_1_11D0);
    lbl_1_bss_A8 = 1;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_AC[i] = fn_1_A0(0x1E, 0x34, fn_1_2E70);
        lbl_1_bss_AC[i]->no = i;
        lbl_1_bss_C4->score[i] = 0;
    }
    Hu3DReflectNoSet(4);
    lbl_1_bss_A4 = 0;
    fn_1_140(obj, fn_1_634);
}

void fn_1_634(OMOBJ *obj)
{
    void *work = obj->data;

    if (MgSeqModeGet() == 2) {
        fn_1_140(obj, fn_1_684);
        return;
    }
}

/* Builds the score boxes on mode 5, shows the scores and writes the results on mode 6. */
void fn_1_684(OMOBJ *obj)
{
    M705WORK *work = obj->data;
    s32 i;
    s32 j;
    s32 k;
    s16 spr;
    s32 prio;
    s32 slot;
    s16 score;
    u8 chars[1];

    if (MgSeqModeGet() == 5) {
        if (lbl_1_bss_8 == 0) {
            lbl_1_bss_8 = 1;
            for (i = 0; i < 4; i++) {
                prio = 0x88;
                {
                    s32 posA[4][2] = { { 0x56, 0x3B }, { 0x1EA, 0x3B }, { 0x56, 0x1A5 }, { 0x1EA, 0x1A5 } };
                    s32 posB[4][2] = { { 0x4A, 0x3B }, { 0x1E2, 0x3B }, { 0x4A, 0x1A5 }, { 0x1E2, 0x1A5 } };
                    ANIMDATA *anim[2];

                    chars[0] = lbl_1_bss_AC[i]->charNo;
                    lbl_1_data_14C[i] = MgScoreBoxCreateCharMulti(prio, 0x30, 1, chars);
                    MgScoreBoxPosSet(lbl_1_data_14C[i], posA[i][0], posA[i][1]);
                    MgScoreBoxColorSet(lbl_1_data_14C[i], lbl_1_rodata_48[i][0], lbl_1_rodata_48[i][1], lbl_1_rodata_48[i][2]);
                    lbl_1_data_13C[i] = MgScoreCreate(0xBA001A, -1, 1);
                    MgScoreUnitSet(lbl_1_data_13C[i], 0x10);
                    MgScoreDigitNumSet(lbl_1_data_13C[i], 2);
                    MgScorePosSet(lbl_1_data_13C[i], posB[i][0] + 0x28, posB[i][1]);
                    MgScoreColorSet(lbl_1_data_13C[i], 0xFF, 0xD8, 0x15);
                    anim[0] = HuSprAnimRead(HuDataSelHeapReadNum(0x540015, HU_MEMNUM_OVL, HEAP_DATA));
                    anim[1] = HuSprAnimRead(HuDataSelHeapReadNum(0x540016, HU_MEMNUM_OVL, HEAP_DATA));
                    lbl_1_bss_BC[i] = HuSprGrpCreate(4);
                    j = 0;
                    spr = HuSprCreate(anim[0], 0x31, 0);
                    HuSprGrpMemberSet(lbl_1_bss_BC[i], j, spr);
                    HuSprPosSet(lbl_1_bss_BC[i], j, 0.0f, 0.0f);
                    j++;
                    spr = HuSprCreate(anim[1], 0x31, 0xF);
                    HuSprGrpMemberSet(lbl_1_bss_BC[i], j, spr);
                    HuSprPosSet(lbl_1_bss_BC[i], j, 20.0f, 0.0f);
                    j++;
                    HuSprGrpPosSet(lbl_1_bss_BC[i], posB[i][0], posB[i][1]);
                    HuSprGrpDrawNoSet(lbl_1_bss_BC[i], 0);
                    HuSprGrpAttrSet(lbl_1_bss_BC[i], 4);
                }
            }
        } else {
            for (i = 0; i < 4; i++) {
                HuSprGrpAttrReset(lbl_1_bss_BC[i], 4);
                MgScoreValueIntSet(lbl_1_data_13C[i], lbl_1_bss_C4->score[i]);
            }
        }
    }
    if (MgSeqModeGet() == 6) {
        for (i = 0; i < 4; i++) {
            HuSprGrpAttrReset(lbl_1_bss_BC[i], 4);
            MgScoreValueIntSet(lbl_1_data_13C[i], lbl_1_bss_C4->score[i]);
        }
        if (lbl_1_bss_A4 != 0) {
            for (k = 0; k < 4; k++) {
                if (lbl_1_bss_C4->score[lbl_1_bss_AC[k]->slot] != 0) {
                    lbl_1_bss_AC[k]->unk4 = 1;
                    score = lbl_1_bss_C4->score[lbl_1_bss_AC[k]->slot];
                    slot = lbl_1_bss_AC[k]->slot;
                    GwPlayer[slot].mgCoin = score;
                }
            }
            fn_1_140(obj, NULL);
            return;
        }
    }
}

/* Sets up the camera and the shadow light. */
void fn_1_D5C(OMOBJ *obj)
{
    M705CAM *cam = obj->data;
    Vec pos;
    Vec up;
    Vec target;

    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 45.0f, 50.0f, 15000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    cam->target.x = lbl_1_data_16C[0].x;
    cam->target.y = lbl_1_data_16C[0].y;
    cam->target.z = lbl_1_data_16C[0].z;
    cam->eye.x = cam->target.x + lbl_1_data_154.x;
    cam->eye.y = cam->target.y + lbl_1_data_154.y;
    cam->eye.z = cam->target.z + lbl_1_data_154.z;
    Hu3DCameraPosSetV(1, &cam->eye, &lbl_1_data_160, &cam->target);
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    target = cam->target;
    pos.x = 100.0f + target.x;
    pos.y = 2000.0f + target.y;
    pos.z = target.z;
    Hu3DShadowMultiPosSet(&pos, &up, &target, 1);
    fn_1_140(obj, NULL);
}

/* Unreferenced: same camera setup as fn_1_D5C without the camera creation. */
void fn_1_F50(OMOBJ *obj)
{
    M705CAM *cam = obj->data;
    Vec pos;
    Vec up;
    Vec target;
    GXColor color = { 0, 0, 0, 0x80 };

    cam->target.x = lbl_1_data_16C[0].x;
    cam->target.y = lbl_1_data_16C[0].y;
    cam->target.z = lbl_1_data_16C[0].z;
    cam->eye.x = cam->target.x + lbl_1_data_154.x;
    cam->eye.y = cam->target.y + lbl_1_data_154.y;
    cam->eye.z = cam->target.z + lbl_1_data_154.z;
    Hu3DCameraPosSetV(1, &cam->eye, &lbl_1_data_160, &cam->target);
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    target = cam->target;
    pos.x = 100.0f + target.x;
    pos.y = 2000.0f + target.y;
    pos.z = target.z;
    Hu3DShadowMultiPosSet(&pos, &up, &target, 1);
}

/* Shuffles the 6 values of a slot table (each even index is swapped with a random even index). */
void fn_1_10D0(s16 p)
{
    s32 i;
    s32 j;
    s32 k;
    s32 tmp;

    for (i = 0; i < 5; i++) {
        for (j = 0; j < 6; j++) {
            if (j % 2 == 0) {
                k = frandmod(3) * 2;
                tmp = lbl_1_bss_C8[p][k];
                lbl_1_bss_C8[p][k] = lbl_1_bss_C8[p][j];
                lbl_1_bss_C8[p][j] = tmp;
            }
        }
    }
}

/* Creates all models, particles and the collision map. */
void fn_1_11D0(OMOBJ *obj)
{
    M705WORK *work = obj->data;
    Vec pos2;
    s16 colList[96];
    COL_ATTRPARAM colParam;
    Vec pos;
    f32 maxTime;
    s32 i;
    s32 j;

    frandom(OSGetTick());
    work->mdlObj = omAddObjEx(lbl_1_bss_4, 0x7FDA, 0x3A, 0, -1, NULL);
    for (i = 0; i < 16; i++) {
        work->mdlObj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_rodata_64[i], HU_MEMNUM_OVL, HEAP_DATA));
    }
    for (j = 0; j < 4; j++) {
        Hu3DModelScaleSet(work->mdlObj->mdlId[j + 0xC], 1.2f, 1.2f, 1.2f);
    }
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 4; j++) {
            work->mdlObj->mdlId[0x10 + i * 4 + j] = Hu3DModelLink(work->mdlObj->mdlId[j + 0xC]);
            Hu3DModelScaleSet(work->mdlObj->mdlId[0x10 + i * 4 + j], 1.2f, 1.2f, 1.2f);
        }
    }
    Hu3DModelLayerSet(work->mdlObj->mdlId[0], 6);
    Hu3DModelLayerSet(work->mdlObj->mdlId[1], 6);
    Hu3DModelLayerSet(work->mdlObj->mdlId[2], 3);
    Hu3DModelLayerSet(work->mdlObj->mdlId[3], 2);
    Hu3DModelLayerSet(work->mdlObj->mdlId[4], 0);
    Hu3DModelLayerSet(work->mdlObj->mdlId[8], 1);
    Hu3DModelCameraSet(work->mdlObj->mdlId[0], 1);
    Hu3DModelCameraSet(work->mdlObj->mdlId[1], 1);
    Hu3DModelCameraSet(work->mdlObj->mdlId[2], 1);
    Hu3DModelCameraSet(work->mdlObj->mdlId[3], 1);
    Hu3DModelCameraSet(work->mdlObj->mdlId[4], 1);
    Hu3DModelCameraSet(work->mdlObj->mdlId[8], 1);
    for (j = 0; j < 3; j++) {
        work->mdlObj->mdlId[j + 0x1C] = Hu3DModelLink(work->mdlObj->mdlId[7]);
        Hu3DModelLayerSet(work->mdlObj->mdlId[j + 0x1C], lbl_1_rodata_A4[0]);
        Hu3DModelCameraSet(work->mdlObj->mdlId[j + 0x1C], lbl_1_rodata_BC[0]);
    }
    for (j = 0; j < 3; j++) {
        work->mdlObj->mdlId[j + 0x1F] = Hu3DModelLink(work->mdlObj->mdlId[6]);
        Hu3DModelLayerSet(work->mdlObj->mdlId[j + 0x1F], lbl_1_rodata_A4[1]);
        Hu3DModelCameraSet(work->mdlObj->mdlId[j + 0x1F], lbl_1_rodata_BC[1]);
    }
    for (i = 2; i < 6; i++) {
        for (j = 0; j < 3; j++) {
            work->mdlObj->mdlId[0x1C + i * 3 + j] = Hu3DModelLink(work->mdlObj->mdlId[5]);
            Hu3DModelLayerSet(work->mdlObj->mdlId[0x1C + i * 3 + j], lbl_1_rodata_A4[i]);
            Hu3DModelCameraSet(work->mdlObj->mdlId[0x1C + i * 3 + j], lbl_1_rodata_BC[i]);
        }
    }
    Hu3DModelAttrSet(work->mdlObj->mdlId[5], 1);
    Hu3DModelAttrSet(work->mdlObj->mdlId[6], 1);
    Hu3DModelAttrSet(work->mdlObj->mdlId[7], 1);
    Hu3DModelShadowMapSet(work->mdlObj->mdlId[0]);
    Hu3DModelAttrSet(work->mdlObj->mdlId[11], 1);
    Hu3DModelAttrSet(work->mdlObj->mdlId[10], 1);
    for (i = 0; i < 4; i++) {
        Hu3DModelObjPosGet(lbl_1_bss_C4->mdlObj->mdlId[10], lbl_1_data_74[i], &pos);
        pos.y += 295.96802f;
        for (j = 0; j < 4; j++) {
            Hu3DModelPosSetV(work->mdlObj->mdlId[0xC + i * 4 + j], &pos);
            Hu3DModelAttrSet(work->mdlObj->mdlId[0xC + i * 4 + j], 1);
            Hu3DModelLayerSet(work->mdlObj->mdlId[0xC + i * 4 + j], 6);
            Hu3DModelCameraSet(work->mdlObj->mdlId[0xC + i * 4 + j], 1);
        }
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 3; j++) {
            work->mdlObj->mdlId[0x2E + i * 4 + j] = Hu3DModelLink(work->mdlObj->mdlId[9]);
            Hu3DModelLayerSet(work->mdlObj->mdlId[0x2E + i * 4 + j], 6);
            Hu3DModelCameraSet(work->mdlObj->mdlId[0x2E + i * 4 + j], 1);
            Hu3DModelAttrSet(work->mdlObj->mdlId[0x2E + i * 4 + j], 1);
        }
    }
    Hu3DModelAttrSet(work->mdlObj->mdlId[9], 1);
    for (i = 0; i < 6; i++) {
        work->scroll[i] = lbl_1_rodata_104[i] + 50.0f * frandf();
    }
    j = 0;
    colList[j++] = work->mdlObj->mdlId[11];
    MgActorColMapInit(colList, j, 4);
    MgActorColMapAttrParamGet(&colParam, 1);
    colParam.type = 1;
    colParam.speed = 1.0f;
    colParam.yDeviate = 0.0f;
    colParam.maxDot = 0.0f;
    colParam.attr = 0;
    MgActorColMapAttrParamSet(&colParam, 1);
    MgActorColMapMaskSet(0xB, 1);
    Hu3DModelLightInfoSet(work->mdlObj->mdlId[4], 1);
    work->camMotionData = Hu3DMotionCreate(HuDataSelHeapReadNum(0x540014, HU_MEMNUM_OVL, HEAP_DATA));
    work->camState = 0;
    Hu3DParManInit();
    lbl_1_bss_94[0] = HuDataSelHeapReadNum(0x540017, HU_MEMNUM_OVL, HEAP_DATA);
    lbl_1_bss_90 = HuSprAnimRead(lbl_1_bss_94[0]);
    for (i = 0; i < 16; i++) {
        for (j = 0; j < 4; j++) {
            lbl_1_bss_C[j][i] = Hu3DParManCreate(lbl_1_bss_90, lbl_1_data_23C[i % 4], &lbl_1_data_24C[i % 4]);
        }
        for (j = 0; j < 4; j++) {
            Hu3DParManAttrReset(lbl_1_bss_C[j][i], 0xFF);
            Hu3DParManAttrSet(lbl_1_bss_C[j][i], 1);
            if (i % 4 >= 2) {
                Hu3DParticleBlendModeSet(Hu3DParManModelIDGet(lbl_1_bss_C[j][i]), 1);
            } else {
                Hu3DParticleBlendModeSet(Hu3DParManModelIDGet(lbl_1_bss_C[j][i]), 0);
            }
            Hu3DParManRotSet(lbl_1_bss_C[j][i], 0.0f, 0.0f, 0.0f);
            Hu3DModelLayerSet(Hu3DParManModelIDGet(lbl_1_bss_C[j][i]), 7);
            Hu3DModelCameraSet(Hu3DParManModelIDGet(lbl_1_bss_C[j][i]), 1);
        }
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 6; j++) {
            lbl_1_bss_C8[i][j] = lbl_1_rodata_134[j];
        }
        fn_1_10D0(i);
    }
    work->mdlA = Hu3DModelCreate(HuDataSelHeapReadNum(0x540018, HU_MEMNUM_OVL, HEAP_DATA));
    work->motA = Hu3DJointMotion(work->mdlA, HuDataSelHeapReadNum(0x540019, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DMotionSet(work->mdlA, work->motA);
    maxTime = Hu3DMotionMaxTimeGet(work->mdlA);
    Hu3DMotionTimeSet(work->mdlA, maxTime * frandf());
    Hu3DModelAttrSet(work->mdlA, HU3D_MOTATTR_LOOP);
    Hu3DModelObjPosGet(work->mdlObj->mdlId[2], lbl_1_data_CC[0], &pos2);
    Hu3DModelPosSetV(work->mdlA, &pos2);
    Hu3DModelScaleSet(work->mdlA, 0.6f, 0.6f, 0.6f);
    Hu3DModelLayerSet(work->mdlA, 3);
    Hu3DModelCameraSet(work->mdlA, 1);
    work->mdlB = Hu3DModelCreate(HuDataSelHeapReadNum(0x54001A, HU_MEMNUM_OVL, HEAP_DATA));
    work->motB = Hu3DJointMotion(work->mdlB, HuDataSelHeapReadNum(0x54001B, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DMotionSet(work->mdlB, work->motB);
    maxTime = Hu3DMotionMaxTimeGet(work->mdlB);
    Hu3DMotionTimeSet(work->mdlB, maxTime * frandf());
    Hu3DModelAttrSet(work->mdlB, HU3D_MOTATTR_LOOP);
    Hu3DModelObjPosGet(work->mdlObj->mdlId[2], lbl_1_data_CC[1], &pos2);
    Hu3DModelPosSetV(work->mdlB, &pos2);
    Hu3DModelScaleSet(work->mdlB, 0.6f, 0.6f, 0.6f);
    Hu3DModelLayerSet(work->mdlB, 3);
    Hu3DModelCameraSet(work->mdlB, 1);
    work->mdlC = Hu3DModelCreate(HuDataSelHeapReadNum(0x540018, HU_MEMNUM_OVL, HEAP_DATA));
    work->motC = Hu3DJointMotion(work->mdlC, HuDataSelHeapReadNum(0x540019, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DMotionSet(work->mdlC, work->motC);
    maxTime = Hu3DMotionMaxTimeGet(work->mdlC);
    Hu3DMotionTimeSet(work->mdlC, maxTime * frandf());
    Hu3DModelAttrSet(work->mdlC, HU3D_MOTATTR_LOOP);
    Hu3DModelObjPosGet(work->mdlObj->mdlId[3], lbl_1_data_128[0], &pos2);
    Hu3DModelPosSetV(work->mdlC, &pos2);
    Hu3DModelScaleSet(work->mdlC, 0.45f, 0.45f, 0.45f);
    Hu3DModelLayerSet(work->mdlC, 2);
    Hu3DModelCameraSet(work->mdlC, 1);
    work->mdlD = Hu3DModelCreate(HuDataSelHeapReadNum(0x54001A, HU_MEMNUM_OVL, HEAP_DATA));
    work->motD = Hu3DJointMotion(work->mdlD, HuDataSelHeapReadNum(0x54001B, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DMotionSet(work->mdlD, work->motD);
    maxTime = Hu3DMotionMaxTimeGet(work->mdlD);
    Hu3DMotionTimeSet(work->mdlD, maxTime * frandf());
    Hu3DModelAttrSet(work->mdlD, HU3D_MOTATTR_LOOP);
    Hu3DModelObjPosGet(work->mdlObj->mdlId[3], lbl_1_data_128[1], &pos2);
    Hu3DModelPosSetV(work->mdlD, &pos2);
    Hu3DModelScaleSet(work->mdlD, 0.45f, 0.45f, 0.45f);
    Hu3DModelLayerSet(work->mdlD, 2);
    Hu3DModelCameraSet(work->mdlD, 1);
    work->timer = 0;
    fn_1_140(obj, fn_1_2288);
}

/* Scrolls the 6 platform rows. */
void fn_1_2120(M705WORK *work)
{
    s32 i;
    s32 j;

    for (i = 0; i < 6; i++) {
        work->scroll[i] += 0.3f * lbl_1_rodata_11C[i];
        if (work->scroll[i] > 3200.0f) {
            work->scroll[i] -= 3200.0f;
        }
        for (j = 0; j < 3; j++) {
            Hu3DModelPosSet(work->mdlObj->mdlId[0x1C + i * 3 + j], 3200.0f * (j - 1) + work->scroll[i],
                lbl_1_rodata_D4[i][0], lbl_1_rodata_D4[i][1]);
        }
    }
}

void fn_1_2288(OMOBJ *obj)
{
    M705WORK *work = obj->data;
    s32 k;
    s32 i;
    s32 j;
    s32 n;
    s32 slot;

    for (i = 0; i < 6; i++) {
        work->scroll[i] += 0.3f * lbl_1_rodata_11C[i];
        if (work->scroll[i] > 3200.0f) {
            work->scroll[i] -= 3200.0f;
        }
        for (j = 0; j < 3; j++) {
            Hu3DModelPosSet(work->mdlObj->mdlId[0x1C + i * 3 + j], 3200.0f * (j - 1) + work->scroll[i],
                lbl_1_rodata_D4[i][0], lbl_1_rodata_D4[i][1]);
        }
    }
    if (work->timer == 0) {
        work->camMotion = Hu3DModelCameraCreate(work->camMotionData, 1);
        Hu3DCameraMotionOn(work->camMotion, 1);
        Hu3DCameraMotionStart(work->camMotion, 1);
        work->camState = 1;
    }
    if (MgSeqModeGet() == 2) {
        if (work->camState == 1 && Hu3DMotionEndCheck(work->camMotion)) {
            for (k = 0; k < 4; k++) {
                Hu3DModelAttrReset(work->mdlObj->mdlId[k * 4 + 0xC], 1);
                Hu3DMotionTimeSet(work->mdlObj->mdlId[k * 4 + 0xC], 0.0f);
            }
            HuAudFXPlayVolPan(0x20, 0x7F, 0x40);
            work->camState = 2;
        }
        if (work->camState == 2 && Hu3DMotionEndCheck(work->mdlObj->mdlId[12])) {
            MgSeqModeNext();
        }
    }
    if (MgSeqModeGet() == 5 || MgSeqModeGet() == 6) {
        for (k = 0; k < 4; k++) {
            slot = lbl_1_bss_AC[k]->slot;
            for (n = 0; n < 4; n++) {
                Hu3DModelAttrSet(work->mdlObj->mdlId[0xC + slot * 4 + n], 1);
            }
            Hu3DModelAttrReset(work->mdlObj->mdlId[0xC + slot * 4 + lbl_1_bss_C8[slot][lbl_1_bss_AC[k]->cursor]], 1);
        }
    }
    if (MgSeqModeGet() == 6 && MgSeqFrameNoGet() >= 0x28) {
        lbl_1_bss_A4 = 1;
    }
    if (MgSeqModeGet() == 7) {
        work->timer = 0;
        fn_1_140(obj, fn_1_261C);
    } else {
        work->timer++;
    }
}

void fn_1_261C(OMOBJ *obj)
{
    M705WORK *work = obj->data;
    s32 i;
    s32 j;
    u32 attr;
    f32 maxTime;
    f32 tp;

    work->timer++;
    if (MgSeqModeGet() == 7) {
        if (work->timer == 0x3C) {
            for (i = 0; i < 4; i++) {
                for (j = 0; j < 4; j++) {
                    attr = Hu3DModelAttrGet(work->mdlObj->mdlId[0xC + i * 4 + j]);
                    if ((attr & 1) == 0) {
                        maxTime = Hu3DMotionMaxTimeGet(work->mdlObj->mdlId[0xC + i * 4 + j]);
                        Hu3DMotionTimeSet(work->mdlObj->mdlId[0xC + i * 4 + j], maxTime);
                        Hu3DModelAttrSet(work->mdlObj->mdlId[0xC + i * 4 + j], HU3D_MOTATTR_PAUSE);
                        Hu3DModelAttrSet(work->mdlObj->mdlId[0xC + i * 4 + j], 0x40000004);
                        Hu3DModelAttrReset(work->mdlObj->mdlId[0xC + i * 4 + j], HU3D_MOTATTR_PAUSE);
                    }
                }
            }
        }
        if (work->timer > 0x3C) {
            maxTime = Hu3DMotionMaxTimeGet(work->mdlObj->mdlId[12]);
            if (work->timer < (s32)maxTime + 0x3C) {
                tp = 5.0f * ((s32)maxTime + 0x3C - work->timer) / maxTime;
                if (tp > 1.0f) {
                    tp = 1.0f;
                }
                for (i = 0; i < 4; i++) {
                    for (j = 0; j < 4; j++) {
                        Hu3DModelTPLvlSet(work->mdlObj->mdlId[0xC + i * 4 + j], tp);
                    }
                }
            }
            if (work->timer == (s32)maxTime + 0x3C) {
                for (i = 0; i < 4; i++) {
                    for (j = 0; j < 4; j++) {
                        Hu3DModelAttrSet(work->mdlObj->mdlId[0xC + i * 4 + j], 1);
                    }
                }
                MgSeqModeNext();
            }
        }
    }
    if (MgSeqModeGet() == 8 && MgSeqFrameNoGet() == 1) {
        if (work->score[0] == 0 && work->score[1] == 0 && work->score[2] == 0 && work->score[3] == 0) {
            HuAudJinglePlay(0x69);
        } else {
            HuAudJinglePlay(0x68);
        }
    }
    fn_1_2120(work);
}

/* Player mode 0 callback: wait for the button. */
void fn_1_2A9C(MGPLAYER *player)
{
    if ((player->actor->colGroundAttr & 0x407F) && !MgPlayerAttrCheck(player, 1)) {
        if (HuPadBtnDown[player->padNo] & 0x100) {
            MgPlayerModeSet(player, 1);
        }
    }
}

/* Player mode 1 callback: the press animation. */
void fn_1_2B24(MGPLAYER *player)
{
    s32 val;

    switch (player->subMode) {
        case 0:
            if (player->motNo != 1) {
                CharMotionShiftSet(player->charNo, player->omObj->mtnId[1], 0.0f, 5.0f, 0);
                player->motNo = 1;
            }
            player->timer = 40.0f;
            MgPlayerAttrSet(player, 0x300);
            player->subMode = 1;
            break;
        case 1:
            if (player->timer > 0.0f) {
                player->timer -= 1.0f;
            } else {
                player->subMode = 2;
            }
            break;
        case 2:
            val = lbl_1_bss_C8[lbl_1_bss_AC[player->playerNo]->slot][lbl_1_bss_AC[player->playerNo]->cursor];
            if (val == 0) {
                if (player->motNo != 3) {
                    CharMotionShiftSet(player->charNo, player->omObj->mtnId[3], 0.0f, 5.0f, 0);
                    player->motNo = 3;
                }
            } else {
                if (player->motNo != 2) {
                    CharMotionShiftSet(player->charNo, player->omObj->mtnId[2], 0.0f, 5.0f, 0);
                    player->motNo = 2;
                }
            }
            player->timer = val * 10 + 90;
            player->subMode = 3;
            break;
        case 3:
            if (player->timer > 0.0f) {
                player->timer -= 1.0f;
            } else {
                MgPlayerAttrReset(player, 0x300);
                player->subMode = 4;
            }
            break;
        case 4:
            if (player->motNo != 0) {
                CharMotionShiftSet(player->charNo, player->omObj->mtnId[0], 0.0f, 5.0f, 0x40000001);
                player->motNo = 0;
            }
            MgPlayerModeSet(player, 0);
            break;
    }
}

/* Switches the motion of the player work. */
void fn_1_2DF4(M705PLAYER *p, s32 motion, f32 speed, u32 attr)
{
    if (p->motion != motion) {
        p->motion = motion;
        CharMotionShiftSet(p->charNo, p->mg->omObj->mtnId[motion], 0.0f, speed, attr);
    }
}

void fn_1_2E70(OMOBJ *obj)
{
    M705PLAYER *p = obj->data;
    MGPLAYERPARAM param = { 0.0f, 0.0f, 0, 0, NULL, 0, 0, NULL };
    s32 i;

    p->timer = 0;
    p->charNo = GwPlayerConf[p->no].charNo;
    p->grp = GwPlayerConf[p->no].grp;
    p->padNo = GwPlayerConf[p->no].padNo;
    p->dif = GwPlayerConf[p->no].dif;
    p->unk1C = 0;
    p->unk4 = 0;
    p->slot = p->no;
    p->cursor = 0;
    p->wait = 0;
    for (i = 0; i < 3; i++) {
        p->unk24[i] = 0;
    }
    param.height = 10.0f;
    param.radius = 10.0f;
    param.param = p->no;
    param.type = 0;
    param.attr = 0;
    param.correctHookParam = 0;
    param.narrowHook = 0;
    param.correctHook = 0;
    p->mg = MgPlayerCreate(p->no, &param, 4, 1, 2, lbl_1_data_1D8);
    MgPlayerModeFuncSet(p->mg, lbl_1_data_1F4);
    p->unk20 = 1.0f;
    p->iscom = GwPlayerConf[p->no].iscom;
    p->unk30 = 0;
    MgPlayerComStkOn(p->mg);
    MgActorColMaskSet(p->mg->actor, 1);
    Hu3DModelLayerSet(p->mg->actor->mdlId, 6);
    Hu3DModelCameraSet(p->mg->actor->mdlId, 1);
    CharEffectLayerSet(6);
    Hu3DModelShadowSet(p->mg->actor->mdlId);
    if (p->motion != 0) {
        p->motion = 0;
        CharMotionShiftSet(p->charNo, p->mg->omObj->mtnId[0], 0.0f, 5.0f, 0x40000001);
    }
    MgActorColAttrReset(p->mg->actor, 6);
    p->mg->actor->gravity = 0.0f;
    fn_1_140(obj, fn_1_3158);
}

void fn_1_3158(OMOBJ *obj)
{
    M705PLAYER *p = obj->data;
    Vec pos;
    s32 i;

    if (p->timer == 0) {
        Hu3DModelObjPosGet(lbl_1_bss_C4->mdlObj->mdlId[10], lbl_1_data_74[p->slot], &pos);
        MgActorPosSet(p->mg->actor, &pos);
        for (i = 0; i < 16; i++) {
            Hu3DParManPosSet(lbl_1_bss_C[p->slot][i], pos.x, 70.0f, 40.0f + pos.z);
        }
        MgActorColAttrReset(p->mg->actor, 6);
        p->mg->actor->gravity = 150.0f;
    }
    if (MgSeqModeGet() == 2) {
        p->timer = 0;
        fn_1_140(obj, fn_1_32A0);
    } else {
        p->timer++;
    }
}

void fn_1_32A0(OMOBJ *obj)
{
    M705PLAYER *p = obj->data;

    if (MgSeqModeGet() == 5) {
        p->timer = 0;
        fn_1_140(obj, fn_1_3308);
    } else {
        p->timer++;
    }
}

void fn_1_3308(OMOBJ *obj)
{
    M705PLAYER *p = obj->data;

    if (MgSeqModeGet() == 5) {
        MgPlayerComStkOff(p->mg);
        fn_1_140(obj, fn_1_37A0);
        return;
    }
}

/* Advances the slot cursor every 6 frames and reshuffles the table after a full cycle. */
void fn_1_3364(M705PLAYER *p)
{
    if (p->wait > 0) {
        p->wait--;
    } else {
        p->cursor++;
        if (p->cursor >= 6) {
            p->cursor = 0;
            fn_1_10D0(p->slot);
        }
        p->wait = 6;
    }
}

/* Updates the 3 stacked marker models above a slot. */
void fn_1_34AC(M705PLAYER *p)
{
    Vec pos;
    f32 rotY;
    f32 tp;
    s32 i;

    for (i = 0; i < 3; i++) {
        Hu3DModelObjPosGet(lbl_1_bss_C4->mdlObj->mdlId[10], lbl_1_data_74[p->slot], &pos);
        if (p->unk24[i] > 0) {
            pos.y = 80.0f + 200.0f * p->unk24[i] / 15.0f;
            Hu3DModelPosSetV(lbl_1_bss_C4->mdlObj->mdlId[0x2E + p->slot * 4 + i], &pos);
            rotY = p->unk24[i] * 5 + i * 30;
            Hu3DModelRotSet(lbl_1_bss_C4->mdlObj->mdlId[0x2E + p->slot * 4 + i], 0.0f, rotY, 0.0f);
            tp = 5.0f * p->unk24[i] / 15.0f;
            if (tp > 1.0f) {
                tp = 1.0f;
            }
            Hu3DModelTPLvlSet(lbl_1_bss_C4->mdlObj->mdlId[0x2E + p->slot * 4 + i], tp);
            Hu3DModelAttrReset(lbl_1_bss_C4->mdlObj->mdlId[0x2E + p->slot * 4 + i], 1);
            p->unk24[i]--;
        } else {
            Hu3DModelAttrSet(lbl_1_bss_C4->mdlObj->mdlId[0x2E + p->slot * 4 + i], 1);
        }
    }
}

/* Main player loop: slot machine cursor, scoring and effects. */
void fn_1_37A0(OMOBJ *obj)
{
    M705PLAYER *p = obj->data;
    Vec pos;
    s32 j;

    if (p->mg->mode == 1) {
        if (p->unk1C == 0) {
            p->unk1C = 2;
            p->unk1E = 0;
            fn_1_3364(p);
        } else if (p->unk1C == 2) {
            if (p->unk1E < 0x1A) {
                fn_1_3364(p);
            }
            if (p->unk1E == 0x1A) {
                if (lbl_1_bss_C4->score[p->slot] < 99) {
                    lbl_1_bss_C4->score[p->slot] += lbl_1_bss_C8[p->slot][p->cursor];
                }
                Hu3DModelPosGet(lbl_1_bss_C4->mdlObj->mdlId[p->slot * 4 + 0xC], &pos);
                fn_1_3DC(1, &pos, 0x1B);
                omVibrate(p->mg->playerNo, 8, 7, 3);
                for (j = 0; j < 4; j++) {
                    Hu3DMotionTimeSet(lbl_1_bss_C4->mdlObj->mdlId[0xC + p->slot * 4 + j], 0.0f);
                }
                p->unk1C = 1;
            }
            p->unk1E++;
        } else if (p->unk1C == 1) {
            if (p->unk1E == 0x29 && lbl_1_bss_C8[p->slot][p->cursor] > 0) {
                p->unk24[0] = 15;
                Hu3DModelPosGet(lbl_1_bss_C4->mdlObj->mdlId[p->slot * 4 + 0xC], &pos);
                fn_1_3DC(1, &pos, 2);
            }
            if (p->unk1E == 0x33 && lbl_1_bss_C8[p->slot][p->cursor] > 1) {
                p->unk24[1] = 15;
                Hu3DModelPosGet(lbl_1_bss_C4->mdlObj->mdlId[p->slot * 4 + 0xC], &pos);
                fn_1_3DC(1, &pos, 2);
            }
            if (p->unk1E == 0x3D && lbl_1_bss_C8[p->slot][p->cursor] > 2) {
                p->unk24[2] = 15;
                Hu3DModelPosGet(lbl_1_bss_C4->mdlObj->mdlId[p->slot * 4 + 0xC], &pos);
                fn_1_3DC(1, &pos, 2);
            }
            if (p->unk1E == lbl_1_bss_C8[p->slot][p->cursor] * 10 + 0x29) {
                if (lbl_1_bss_C8[p->slot][p->cursor] > 0) {
                    for (j = 0; j < 16; j++) {
                        Hu3DParticleAnimModeSet(Hu3DParManModelIDGet(lbl_1_bss_C[p->slot][j]), j);
                        Hu3DParManAttrReset(lbl_1_bss_C[p->slot][j], 1);
                        Hu3DParManAttrSet(lbl_1_bss_C[p->slot][j], 0x64);
                    }
                }
            } else if (p->unk1E == lbl_1_bss_C8[p->slot][p->cursor] * 10 + 0x82) {
                for (j = 0; j < 16; j++) {
                    Hu3DParManAttrReset(lbl_1_bss_C[p->slot][j], 0x64);
                    Hu3DParManAttrSet(lbl_1_bss_C[p->slot][j], 1);
                }
            }
            p->unk1E++;
        }
    } else {
        if (p->unk1C != 0) {
            fn_1_10D0(p->slot);
            p->cursor = 0;
            p->unk1C = 0;
            p->unk1E = 0;
        }
        fn_1_3364(p);
        if (p->iscom != 0) {
            fn_1_5CA0(obj);
        }
    }
    fn_1_34AC(p);
    if (MgSeqModeGet() == 6) {
        MgPlayerComStkOn(p->mg);
        MgActorColAttrSet(p->mg->actor, 4);
        fn_1_140(obj, fn_1_46E8);
        return;
    }
}

void fn_1_46E8(OMOBJ *obj)
{
    M705PLAYER *p = obj->data;
    Vec pos;
    s32 j;

    if (p->unk1C == 2) {
        if (p->unk1E == 0x1A) {
            if (lbl_1_bss_C4->score[p->slot] < 99) {
                lbl_1_bss_C4->score[p->slot] += lbl_1_bss_C8[p->slot][p->cursor];
            }
            Hu3DModelPosGet(lbl_1_bss_C4->mdlObj->mdlId[p->slot * 4 + 0xC], &pos);
            fn_1_3DC(1, &pos, 0x1B);
            omVibrate(p->mg->playerNo, 8, 7, 3);
            for (j = 0; j < 4; j++) {
                Hu3DMotionTimeSet(lbl_1_bss_C4->mdlObj->mdlId[0xC + p->slot * 4 + j], 0.0f);
            }
            p->unk1C = 1;
        }
        p->unk1E++;
    } else if (p->unk1C == 1) {
        if (p->unk1E == 0x29 && lbl_1_bss_C8[p->slot][p->cursor] > 0) {
            p->unk24[0] = 15;
            Hu3DModelPosGet(lbl_1_bss_C4->mdlObj->mdlId[p->slot * 4 + 0xC], &pos);
            fn_1_3DC(1, &pos, 2);
        }
        if (p->unk1E == 0x33 && lbl_1_bss_C8[p->slot][p->cursor] > 1) {
            p->unk24[1] = 15;
            Hu3DModelPosGet(lbl_1_bss_C4->mdlObj->mdlId[p->slot * 4 + 0xC], &pos);
            fn_1_3DC(1, &pos, 2);
        }
        if (p->unk1E == 0x3D && lbl_1_bss_C8[p->slot][p->cursor] > 2) {
            p->unk24[2] = 15;
            Hu3DModelPosGet(lbl_1_bss_C4->mdlObj->mdlId[p->slot * 4 + 0xC], &pos);
            fn_1_3DC(1, &pos, 2);
        }
        if (p->unk1E == lbl_1_bss_C8[p->slot][p->cursor] * 10 + 0x29) {
            if (lbl_1_bss_C8[p->slot][p->cursor] > 0) {
                for (j = 0; j < 16; j++) {
                    Hu3DParticleAnimModeSet(Hu3DParManModelIDGet(lbl_1_bss_C[p->slot][j]), j);
                    Hu3DParManAttrReset(lbl_1_bss_C[p->slot][j], 1);
                    Hu3DParManAttrSet(lbl_1_bss_C[p->slot][j], 0x64);
                }
            }
        } else if (p->unk1E == lbl_1_bss_C8[p->slot][p->cursor] * 10 + 0x82) {
            for (j = 0; j < 16; j++) {
                Hu3DParManAttrReset(lbl_1_bss_C[p->slot][j], 0x64);
                Hu3DParManAttrSet(lbl_1_bss_C[p->slot][j], 1);
            }
        }
        p->unk1E++;
    }
    fn_1_34AC(p);
    if (MgSeqModeGet() == 7 && lbl_1_bss_A4 != 0) {
        p->timer = 0;
        fn_1_140(obj, fn_1_510C);
        return;
    }
}

void fn_1_510C(OMOBJ *obj)
{
    M705PLAYER *p = obj->data;
    Vec pos;
    s32 j;

    p->timer++;

    if (p->unk1C == 2) {
        if (p->unk1E == 0x1A) {
            if (lbl_1_bss_C4->score[p->slot] < 99) {
                lbl_1_bss_C4->score[p->slot] += lbl_1_bss_C8[p->slot][p->cursor];
            }
            Hu3DModelPosGet(lbl_1_bss_C4->mdlObj->mdlId[p->slot * 4 + 0xC], &pos);
            fn_1_3DC(1, &pos, 0x1B);
            omVibrate(p->mg->playerNo, 8, 7, 3);
            for (j = 0; j < 4; j++) {
                Hu3DMotionTimeSet(lbl_1_bss_C4->mdlObj->mdlId[0xC + p->slot * 4 + j], 0.0f);
            }
            p->unk1C = 1;
        }
        p->unk1E++;
    } else if (p->unk1C == 1) {
        if (p->unk1E == 0x29 && lbl_1_bss_C8[p->slot][p->cursor] > 0) {
            p->unk24[0] = 15;
            Hu3DModelPosGet(lbl_1_bss_C4->mdlObj->mdlId[p->slot * 4 + 0xC], &pos);
            fn_1_3DC(1, &pos, 2);
        }
        if (p->unk1E == 0x33 && lbl_1_bss_C8[p->slot][p->cursor] > 1) {
            p->unk24[1] = 15;
            Hu3DModelPosGet(lbl_1_bss_C4->mdlObj->mdlId[p->slot * 4 + 0xC], &pos);
            fn_1_3DC(1, &pos, 2);
        }
        if (p->unk1E == 0x3D && lbl_1_bss_C8[p->slot][p->cursor] > 2) {
            p->unk24[2] = 15;
            Hu3DModelPosGet(lbl_1_bss_C4->mdlObj->mdlId[p->slot * 4 + 0xC], &pos);
            fn_1_3DC(1, &pos, 2);
        }
        if (p->unk1E == lbl_1_bss_C8[p->slot][p->cursor] * 10 + 0x29) {
            if (lbl_1_bss_C8[p->slot][p->cursor] > 0) {
                for (j = 0; j < 16; j++) {
                    Hu3DParticleAnimModeSet(Hu3DParManModelIDGet(lbl_1_bss_C[p->slot][j]), j);
                    Hu3DParManAttrReset(lbl_1_bss_C[p->slot][j], 1);
                    Hu3DParManAttrSet(lbl_1_bss_C[p->slot][j], 0x64);
                }
            }
        } else if (p->unk1E == lbl_1_bss_C8[p->slot][p->cursor] * 10 + 0x82) {
            for (j = 0; j < 16; j++) {
                Hu3DParManAttrReset(lbl_1_bss_C[p->slot][j], 0x64);
                Hu3DParManAttrSet(lbl_1_bss_C[p->slot][j], 1);
            }
        }
        p->unk1E++;
    }
    fn_1_34AC(p);
    if (MgSeqModeGet() == 8) {
        fn_1_140(obj, fn_1_5B20);
        return;
    }
}


void fn_1_5B20(OMOBJ *obj)
{
    M705PLAYER *p = obj->data;

    if (p->unk4 != 0) {
        if (p->motion != 4) {
            p->motion = 4;
            CharMotionShiftSet(p->charNo, p->mg->omObj->mtnId[4], 0.0f, 4.0f, 0);
        }
    } else {
        if (p->motion != 5) {
            p->motion = 5;
            CharMotionShiftSet(p->charNo, p->mg->omObj->mtnId[5], 0.0f, 4.0f, 0);
        }
    }
}

s16 fn_1_5BF4(void)
{
    return frandmod(30);
}

s16 fn_1_5C1C(void)
{
    return frandmod(30) + 45;
}

s32 fn_1_5C48(M705PLAYER *p)
{
    if (frandf() > lbl_1_rodata_54[p->dif]) {
        return 0;
    }
    return 1;
}

/* COM input: press the button at random intervals, more often at higher difficulty. */
void fn_1_5CA0(OMOBJ *obj)
{
    M705PLAYER *p = obj->data;
    s16 press;
    s16 t1;
    s16 t2;

    if (p->mg->mode != 1) {
        if (p->unk2E > 0) {
            p->unk2E--;
        } else {
            if (frandf() > lbl_1_rodata_54[p->dif]) {
                press = 0;
            } else {
                press = 1;
            }
            if (press == 0) {
                t1 = frandmod(30) + 45;
                p->unk2E = t1;
            } else {
                MgPlayerPadSet(p->mg, 0, 0, 0x100, 0x100);
                t2 = frandmod(30);
                p->unk2E = t2;
            }
        }
    }
}
