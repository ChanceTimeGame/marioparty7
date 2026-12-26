#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgactor.h"
#include "game/mgseq.h"
#include "game/mg/colman.h"
#include "game/mgtimer.h"
#include "game/window.h"
#include "game/misc.h"
#include "game/pad.h"
#include "game/printfunc.h"
#include "game/flag.h"
#include "game/object.h"
#include "game/wipe.h"

/*
 * m733: 1 vs 3 minigame. Three "hoping" objects (lbl_1_bss_788[0..2]) are chased; the minigame ends when all
 * three are below the kill height (team of 3 loses, bss_6BC = 1) or when the 30 second MgTimer runs out.
 * Winners get mgCoinBonus = 10. MgSeqWinSet is never called.
 * Guessed names: the objects keep their position as floats in work[1..3].
 */

extern void OSReport(const char *fmt, ...);

#define M733_PLAYERS 4
#define M733_NODE_COUNT 34

/* Position of a hoping object, kept in OMOBJ.work[1..3] as floats. */
#define M733_OBJ_POS(obj) ((Vec *)&(obj)->pos)

/* Per-player fire particle effect (inside the lbl_1_bss_88 blob at +0x54). */
typedef struct M733Fire_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ s16 parMan;
    /* 0x04 */ s16 partModel;
} M733FIRE; /* size 0x6 */

/* Arm segment: two linked models that follow null objects of the arm motion. */
typedef struct M733Arm_s {
    /* 0x00 */ s16 id[2]; /* motion ids: [0] in modes 2, 3, 5, [1] otherwise */
    /* 0x04 */ s16 model[2];
    /* 0x08 */ s32 nullBase;
} M733ARM; /* size 0xC */

/* Per-player slot of the blob at +0x74. */
typedef struct M733Slot_s {
    /* 0x00 */ s16 charNo;
    /* 0x02 */ s16 state; /* fn_1_84E4 phase: 0 wait for landing, 1 jump, 2 wait to be high enough */
    /* 0x04 */ s32 launched;
    /* 0x08 */ s32 active; /* set once the object has a look-ahead target */
    /* 0x0C */ f32 clear[3];
} M733SLOT; /* size 0x18 */

typedef struct M733Blob88_s {
    /* 0x00 */ s16 model[6];
    /* 0x0C */ s16 id[14]; /* model/motion ids handed to fn_1_CA64; id[0] is the arm model, id[9..12] fire models */
    /* 0x28 */ OMOBJ *armObj;
    /* 0x2C */ s32 armsShown;
    /* 0x30 */ M733ARM arm[3];
    /* 0x54 */ M733FIRE fire[M733_PLAYERS];
    /* 0x6C */ ANIMDATA *fireAnim;
    /* 0x70 */ OMOBJ *fireObj;
    /* 0x74 */ M733SLOT slot[3];
} M733BLOB88; /* size 0xBC */

/* Particle effect parameters; only the float at +0x10 is written at run time. */
typedef struct M733ParData_s {
    /* 0x00 */ u32 unk0[4];
    /* 0x10 */ f32 dirX;
    /* 0x14 */ u32 unk14[15]; /* dirY, dirZ live in the first two words */
} M733PARDATA; /* size 0x50 */

void fn_1_3C4(s16 mode, s16 frame);
void fn_1_1C34(s16 mode, s16 frame);
void fn_1_2234(s16 mode, s16 frame);
void fn_1_228C(s16 mode, s16 frame);
void fn_1_6204(s16 mode, s16 frame);
void fn_1_63E4(s16 mode, s16 frame);
void fn_1_7124(s16 mode, s16 frame);
void fn_1_7458(OMOBJ *obj);
void fn_1_84E4(void);
void fn_1_C23C(Vec *in, Vec *out);
void fn_1_CF38(OMOBJ *obj);
void fn_1_D124(OMOBJ *obj);
void fn_1_B900(OMOBJ *obj);
void fn_1_8B20(OMOBJ *obj);
void fn_1_B514(OMOBJ *obj);
void fn_1_3E4(void);
void fn_1_ADFC(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b);

/* Data */
s32 lbl_1_data_5C = 1;  /* next team-of-3 slot in bss_6D4/bss_708 while listing winners */
s32 lbl_1_data_188 = -1; /* BGM stream id, -1 = none */
char *lbl_1_data_7C8[2] = { "mg733-null-fireA", "mg733-null-fireB" };
#define M733_PAR_INIT { { 0x00060000, 0x41600000, 0x42200000, 0x41200000 }, 0x00000000, \
    { 0x00000000, 0x00000000, 0x42C80000, 0x3F8E147B, 0x43960000, 0x3F7D70A4, 0x00023030, 0x08FF4030, 0x08FF0000, \
      0x00000000, 0x00000404, 0x00400804, 0x00400000, 0x00000000, 0x00000000 } }
M733PARDATA lbl_1_data_7D0[M733_PLAYERS] = { M733_PAR_INIT, M733_PAR_INIT, M733_PAR_INIT, M733_PAR_INIT };
MGSEQPARAM lbl_1_data_550 = { 0, 2, fn_1_3C4, fn_1_1C34, fn_1_2234, fn_1_228C, fn_1_6204, fn_1_63E4,
    fn_1_7124, NULL, NULL };
char *lbl_1_data_77C[10] = { "mg733-null-armL1", "mg733-null-armL2", "mg733-null-armL3", "mg733-null-armL4",
    "mg733-null-armL5", "mg733-null-armR1", "mg733-null-armR2", "mg733-null-armR3", "mg733-null-armR4",
    "mg733-null-armR5" };
char *lbl_1_data_4B8[M733_NODE_COUNT] = { /* names of the map hook nulls */
    "mg733-null-R01", "mg733-null-R2", "mg733-null-R3", "mg733-null-R4", "mg733-null-R5", "mg733-null-R6",
    "mg733-null-R7", "mg733-null-R8", "mg733-null-R9", "mg733-null-R10", "mg733-null-R11", "mg733-null-R12",
    "mg733-null-R13", "mg733-null-R14", "mg733-null-R15", "mg733-null-R16", "mg733-null-R17", "mg733-null-R18",
    "mg733-null-R19", "mg733-null-R20", "mg733-null-R21", "mg733-null-R22", "mg733-null-R23", "mg733-null-R24",
    "mg733-null-R25", "mg733-null-R26", "mg733-null-R27", "mg733-null-R28", "mg733-null-R29", "mg733-null-R30",
    "mg733-null-R31", "mg733-null-R32", "mg733-null-R33", "mg733-null-R34",
};

/* Bss, only the entries used by the functions in this file. Declared in reverse address order. */
MGTIMER *lbl_1_bss_7A8;
HUPROCESS *lbl_1_bss_7A4;
MGACTOR *lbl_1_bss_788[6];
s16 lbl_1_bss_77C;
s16 lbl_1_bss_75C[3];
s16 lbl_1_bss_708[M733_PLAYERS][6];
s16 lbl_1_bss_6EA[3];
s16 lbl_1_bss_6E4[3];
s16 lbl_1_bss_6D4[M733_PLAYERS];
s32 lbl_1_bss_6BC[M733_PLAYERS];
s32 lbl_1_bss_6AC[M733_PLAYERS];
M733BLOB88 lbl_1_bss_88;
s16 lbl_1_bss_84;
s32 lbl_1_bss_C;
s32 lbl_1_bss_8;
s32 lbl_1_bss_3D8;
s16 lbl_1_bss_6E2;

/* Object setup: timer, camera, shadow, then hand over to the sequencer. */
void ObjectSetup(void)
{
    s16 i;

    OSReport("******* Sequence Manager Example ObjectSetup *********\n");
    lbl_1_bss_7A8 = MgTimerCreate(0);
    MgTimerParamSet(lbl_1_bss_7A8, 1800, 0, 0);
    MgTimerPosSet(lbl_1_bss_7A8, 524.0f, 61.0f);
    lbl_1_bss_7A4 = MgActorObjectSetup();
    CRot.x = -65.0f;
    CRot.y = 0.0f;
    CRot.z = 0.0f;
    Center.x = 0.0f;
    Center.y = -200.0f;
    Center.z = 0.0f;
    CZoom = 3015.0f;
    Hu3DCameraCreate(1);
    {
        s32 camMotData[3] = { 0x6F0016, 0x6F001D, 0x6F001E };

        for (i = 0; i < 3; i++) {
            lbl_1_bss_6EA[i] = Hu3DMotionCreate(HuDataSelHeapReadNum(camMotData[i], HU_MEMNUM_OVL, 2));
            lbl_1_bss_6E4[i] = Hu3DModelCameraCreate(lbl_1_bss_6EA[i], 1);
            Hu3DCameraMotionOff(lbl_1_bss_6E4[i]);
        }
    }
    {
        Vec shadowPos;
        Vec shadowUp;
        Vec shadowTarget;

        shadowPos.x = 0.0f;
        shadowPos.y = 11600.0f;
        shadowPos.z = 0.0f;
        shadowUp.x = 0.0f;
        shadowUp.y = 1.0f;
        shadowUp.z = 0.0f;
        shadowTarget.x = 0.0f;
        shadowTarget.y = 0.0f;
        shadowTarget.z = -0.1f;
        Hu3DShadowCreate(8.5f, 1000.0f, 30000.0f);
        Hu3DShadowTPLvlSet(0.5f);
        Hu3DShadowPosSet(&shadowPos, &shadowUp, &shadowTarget);
        Hu3DShadowSizeSet(232);
    }
    omAddObjEx(lbl_1_bss_7A4, 0x7FDA, 0, 0, -1, fn_1_7458);
    MgSeqCreate(&lbl_1_data_550);
}

/* Mode INIT: nothing to set up, go straight on. */
void fn_1_3C4(s16 mode, s16 frame)
{
    MgSeqModeNext();
}

/* Mode START: starts the BGM on frame 17. */
void fn_1_2234(s16 mode, s16 frame)
{
    fn_1_84E4();
    if (lbl_1_data_188 == -1 && frame == 17) {
        lbl_1_data_188 = HuAudBGMPlay(0x38);
    }
}

/* Mode FINISH: spin the finish banner, play the finish SE on frame 0, fade the BGM out with the message. */
void fn_1_6204(s16 mode, s16 frame)
{
    f32 t = Hu3DMotionTimeGet(lbl_1_bss_77C);

    if (t < 10.0f) {
        t += 1.0f;
    } else if (t > 10.0f) {
        t -= 1.0f;
    }
    Hu3DMotionTimeSet(lbl_1_bss_77C, t);
    Hu3DModelAttrSet(lbl_1_bss_77C, 0x40000002);
    if (frame == 0) {
        ColMapMaskSet(1, lbl_1_bss_3D8);
        MgTimerRecordDispOff(lbl_1_bss_7A8);
        Hu3DModelAttrReset(lbl_1_bss_6E2, 1);
        HuAudFXPlay(0x5FF);
        Hu3DModelAttrSet(lbl_1_bss_6E2, 0x40000004);
        Hu3DMotionSpeedSet(lbl_1_bss_6E2, 2.0f);
    }
    lbl_1_bss_8 = 1;
    if (Hu3DMotionTimeGet(lbl_1_bss_6E2) == 0.0) {
        HuAudFXStop(0x5FF);
    }
    if (lbl_1_data_188 != -1 && (GMesStatGet(MgSeqTimerGMesIDGet()) & 0x10)) {
        HuAudSStreamFadeOut(lbl_1_data_188, 1000);
        lbl_1_data_188 = -1;
    }
    if (frame == 100) {
        HuAudFXAllStop();
    }
}

/* Mode WINNER: on frame 0 award the 10 coin bonus to the winning side and start the winner message.
 * bss_6BC[0] == 1 means the team of 3 lost, so the soloist (grp 0) wins. Otherwise the team members win. */
void fn_1_7124(s16 mode, s16 frame)
{
    s32 i;
    Vec pos[2];
    s32 winners[3];
    s16 none = -1;

    if (frame == 0) {
        if (lbl_1_bss_6BC[0] == 1) {
            for (i = 0; i < M733_PLAYERS; i++) {
                if (GwPlayerConf[i].grp == 0) {
                    if (!_CheckFlag(0x10010)) {
                        GwPlayer[i].mgCoinBonus = 10;
                    }
                    GMesCreate(4, 3, GwPlayerConf[i].charNo, none, none, none, none, none, none, none);
                    CharMotionShiftSet(lbl_1_bss_6D4[0], lbl_1_bss_708[0][3], 0.0f, 8.0f, 0);
                }
            }
            HuAudJinglePlay(0x68);
        } else {
            for (i = 0; i < M733_PLAYERS; i++) {
                if (GwPlayerConf[i].grp != 0) {
                    if (!_CheckFlag(0x10010)) {
                        GwPlayer[i].mgCoinBonus = 10;
                    }
                    CharMotionShiftSet(lbl_1_bss_6D4[lbl_1_data_5C], lbl_1_bss_708[lbl_1_data_5C][3], 0.0f, 8.0f, 0);
                    winners[lbl_1_bss_C] = i;
                    lbl_1_bss_C++;
                    lbl_1_data_5C++;
                } else {
                    CharMotionShiftSet(lbl_1_bss_6D4[0], lbl_1_bss_708[0][4], 0.0f, 8.0f, 0);
                }
            }
            GMesCreate(4, 3, GwPlayerConf[winners[0]].charNo, GwPlayerConf[winners[1]].charNo,
                GwPlayerConf[winners[2]].charNo, none, none, none, none, none);
            HuAudJinglePlay(0x68);
        }
        Hu3DModelPosGet(lbl_1_bss_75C[0], pos);
    }
    frame == 180; // MATCH HACK
}

#pragma dont_inline on
/* Move an actor's model to its position and spawn landing dust. */
void fn_1_C0B8(MGACTOR *actor)
{
    Vec pos;

    MgActorPosGet(actor, &pos);
    Hu3DModelPosSet(actor->mdlId, pos.x, pos.y, pos.z);
    CharModelLandDustCreate(lbl_1_bss_6D4[lbl_1_bss_6AC[actor->param]], &pos);
}


/* Play a sound effect panned by where pos is relative to the camera. */
void fn_1_C138(s32 seId, Vec pos)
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
    fn_1_C23C(&dir, &n);
    C_MTXLookAt(mtx, &camPos, &camUp, &camTarget);
    PSMTXMultVecSR(mtx, &n, &n);
    pan = 127.0f * (1.0f + n.x) / 2.0f;
    HuAudFXPlayVolPan(seId, vol, (s16)pan);
}

#pragma dont_inline reset

/* Normalize the XZ part of a vector into out (y = 0). */
void fn_1_C23C(Vec *in, Vec *out)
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

#pragma dont_inline on
/* Index of the map node closest (XZ) to hoping object n - 1, or -1. */
s32 fn_1_C3EC(s32 n)
{
    f32 d;
    s32 best = -1;
    f32 bestDist = 100000000.0f;
    Vec ref = *M733_OBJ_POS(lbl_1_bss_788[n - 1]);
    Vec p;
    Vec bestPt;
    s32 i;

    for (i = 0; i < M733_NODE_COUNT; i++) {
        Hu3DModelObjPosGet(lbl_1_bss_84, lbl_1_data_4B8[i], &p);
        d = (p.x - ref.x) * (p.x - ref.x) + (p.z - ref.z) * (p.z - ref.z);
        if (bestDist > d) {
            bestPt = p;
            best = i;
            bestDist = d;
        }
    }
    return best;
}
#pragma dont_inline reset

/* Aim each player's fire particle from its two hook nulls. */
void fn_1_D124(OMOBJ *obj)
{
    s32 i;
    s32 j;
    s16 model;
    s16 parMan;
    Vec p[2];
    Vec dir;

    for (i = 0; i < M733_PLAYERS; i++) {
        model = lbl_1_bss_88.fire[i].model;
        parMan = lbl_1_bss_88.fire[i].parMan;
        for (j = 0; j < 2; j++) {
            Hu3DModelObjPosGet(model, lbl_1_data_7C8[j], &p[j]);
        }
        Hu3DParManPosSet(parMan, p[0].x, p[0].y, p[0].z);
        PSVECSubtract(&p[1], &p[0], &dir);
        PSVECNormalize(&dir, &dir);
        *(Vec *)&lbl_1_data_7D0[i].dirX = dir;
        Hu3DParManVecSet(parMan, dir.x, dir.y, dir.z);
    }
}

/* Normalize in into out. If in is (nearly) zero, make a small random direction instead. Returns 1 if in was used. */
s32 fn_1_8DB8(Vec *in, Vec *out)
{
    s32 ok;

    if (PSVECSquareMag(in) < 0.000001) {
        out->x = 0.01f * ((f32)frandmod(20) - 10.0f);
        out->z = 0.01f * ((f32)frandmod(20) - 10.0f);
        out->y = frandmod(1) ? 0.01f : -0.01f;
        PSVECNormalize(out, out);
        ok = 0;
    } else {
        PSVECNormalize(in, out);
        ok = 1;
    }
    return ok;
}

/* Keep the two arm models of each arm segment on the arm motion's null objects; hide them while the arm is hidden. */
void fn_1_CF38(OMOBJ *obj)
{
    static const s32 armOff[2] = { 0, 5 };
    Mtx mtx;
    s16 motion;
    s16 mdl;
    s32 base;
    s32 shown;
    s32 i;
    s32 j;

    motion = lbl_1_bss_88.id[0];
    if (!(Hu3DModelAttrGet(motion) & 1)) {
        shown = lbl_1_bss_88.armsShown;
        for (i = 0; i < 3; i++) {
            base = lbl_1_bss_88.arm[i].nullBase;
            switch (MgSeqModeGet()) {
                case 2:
                case 3:
                case 5:
                    motion = lbl_1_bss_88.arm[i].id[0];
                    break;
                default:
                    motion = lbl_1_bss_88.arm[i].id[1];
                    break;
            }
            Hu3DMotionCalc(motion);
            for (j = 0; j < 2; j++) {
                Hu3DModelObjMtxGet(motion, lbl_1_data_77C[base + armOff[j]], mtx);
                mdl = lbl_1_bss_88.arm[i].model[j];
                Hu3DModelMtxSet(mdl, (Mtx *)mtx);
                if (shown == 0) {
                    Hu3DModelAttrReset(mdl, 1);
                }
            }
        }
        lbl_1_bss_88.armsShown = 1;
    } else if (lbl_1_bss_88.armsShown != 0) {
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 2; j++) {
                mdl = lbl_1_bss_88.arm[i].model[j];
                Hu3DModelAttrSet(mdl, 1);
            }
        }
        lbl_1_bss_88.armsShown = 0;
    }
}

typedef struct M733ModelDef_s {
    /* 0x00 */ s32 dataNum;
    /* 0x04 */ s32 linkIdx; /* -1: load from dataNum, else link to blob model[linkIdx] */
    /* 0x08 */ s32 layer;
    /* 0x0C */ Vec pos;
} M733MODELDEF; /* size 0x18 */

static const M733MODELDEF m733ModelDefs[6] = {
    { 0x6F001F, -1, 3, { 0.0f, 0.0f, 0.0f } }, { 0, 0, 3, { 0.0f, 0.0f, 0.0f } },
    { 0, 0, 3, { 0.0f, 0.0f, 0.0f } },         { 0x6F0020, -1, 3, { 0.0f, 0.0f, 0.0f } },
    { 0, 3, 3, { 0.0f, 0.0f, 0.0f } },         { 0, 3, 3, { 0.0f, 0.0f, 0.0f } },
};

static const s32 m733ArmNullBase[12] = { 2, 2, 2, 2, 3, 2, 2, 2, 2, 2, 2, 2 };

/* Create the maps' arm/fire models and fill lbl_1_bss_88. ids: n model/motion ids, chars: character per arm. */
void fn_1_CA64(OMOBJMAN *man, s32 *ids, s32 n, s16 *chars)
{
    Vec p[2];
    Vec dir;
    ANIMDATA *anim;
    s16 fireModel;
    s16 mdl;
    HU3D_PARMANID parMan;
    s32 i;
    s32 j;

    memset(&lbl_1_bss_88, 0, sizeof(lbl_1_bss_88));
    for (i = 0; i < 6; i++) {
        if (m733ModelDefs[i].linkIdx == -1) {
            mdl = Hu3DModelCreate(HuDataSelHeapReadNum(m733ModelDefs[i].dataNum, HU_MEMNUM_OVL, 2));
        } else {
            mdl = Hu3DModelLink(lbl_1_bss_88.model[m733ModelDefs[i].linkIdx]);
        }
        Hu3DModelLayerSet(mdl, m733ModelDefs[i].layer);
        Hu3DModelPosSetV(mdl, (HuVecF *)&m733ModelDefs[i].pos);
        Hu3DModelAttrReset(mdl, 1);
        lbl_1_bss_88.model[i] = mdl;
    }
    for (i = 0; i < n; i++) {
        lbl_1_bss_88.id[i] = ids[i];
    }
    {
    s32 idOff[2] = { 3, 6 };
    s32 modelOff[2] = { 0, 3 };
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 2; j++) {
            lbl_1_bss_88.arm[i].id[j] = ids[i + idOff[j]];
        }
        for (j = 0; j < 2; j++) {
            lbl_1_bss_88.arm[i].model[j] = lbl_1_bss_88.model[i + modelOff[j]];
        }
        lbl_1_bss_88.arm[i].nullBase = m733ArmNullBase[chars[i]];
        lbl_1_bss_88.slot[i].charNo = chars[i];
    }
    }
    lbl_1_bss_88.armObj = omAddObjEx(man, 0x2000, 0, 0, -1, fn_1_CF38);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x6F0021, HU_MEMNUM_OVL, 2));
    for (i = 0; i < M733_PLAYERS; i++) {
        fireModel = lbl_1_bss_88.id[9 + i];
        parMan = Hu3DParManCreate(anim, 500, (HU3D_PARMAN_PARAM *)&lbl_1_data_7D0[i]);
        mdl = Hu3DParManModelIDGet(parMan);
        Hu3DParManAttrSet(parMan, 100);
        Hu3DParManAttrReset(parMan, 1);
        Hu3DParticleBlendModeSet(Hu3DParManModelIDGet(parMan), 1);
        for (j = 0; j < 2; j++) {
            Hu3DModelObjPosGet(fireModel, lbl_1_data_7C8[j], &p[j]);
        }
        Hu3DParManPosSet(parMan, p[0].x, p[0].y, p[0].z);
        Hu3DParManRotSet(parMan, 0.0f, 0.0f, 0.0f);
        Hu3DParManVecSet(parMan, 0.0f, -1.0f, 0.0f);
        PSVECSubtract(&p[1], &p[0], &dir);
        PSVECNormalize(&dir, &dir);
        *(Vec *)&lbl_1_data_7D0[i].dirX = dir;
        Hu3DModelLayerSet(mdl, 7);
        lbl_1_bss_88.fire[i].model = fireModel;
        lbl_1_bss_88.fire[i].parMan = parMan;
        lbl_1_bss_88.fire[i].partModel = mdl;
    }
    lbl_1_bss_88.fireAnim = anim;
    lbl_1_bss_88.fireObj = omAddObjEx(man, 0x2001, 0, 0, -1, fn_1_D124);
}

s32 lbl_1_bss_48C[M733_PLAYERS];

/* Walk the map graph around the node *prev for hoping object n - 1: sample 8 points on each of the two edges after it,
 * keep the one nearest the object (XZ), store its node in *prev and bss_48C[n - 1], and the distance in *outDist.
 * Returns the compass sector (0..7) of the object seen from the nearest point. */
s32 fn_1_C524(s32 n, s32 *prev, f32 *outDist)
{
    f32 ang;
    s32 dir;
    s32 best = -1;
    f32 bestDist = 100000000.0f;
    Vec ref = *M733_OBJ_POS(lbl_1_bss_788[n - 1]);
    Vec q;
    Vec p1;
    Vec p2;
    Vec bestPt;
    f32 d;
    s32 a;
    s32 b;
    s32 k;
    s32 t;

    for (k = -2; k < 2; k++) {
        a = (*prev + k + M733_NODE_COUNT) % M733_NODE_COUNT;
        Hu3DModelObjPosGet(lbl_1_bss_84, lbl_1_data_4B8[a], &p1);
        b = (*prev + k + M733_NODE_COUNT + 1) % M733_NODE_COUNT;
        Hu3DModelObjPosGet(lbl_1_bss_84, lbl_1_data_4B8[b], &p2);
        for (t = 0; t < 8; t++) {
            q.x = p1.x + t * (p2.x - p1.x) / 8.0f;
            q.z = p1.z + t * (p2.z - p1.z) / 8.0f;
            d = (q.x - ref.x) * (q.x - ref.x) + (q.z - ref.z) * (q.z - ref.z);
            if (bestDist > d) {
                bestPt = q;
                best = b;
                bestDist = d;
                lbl_1_bss_48C[n - 1] = best;
            }
        }
    }
    ang = atan2f(bestPt.z - ref.z, bestPt.x - ref.x);
    if (ang > -2.748893571891069 && ang <= -1.9634954084936207) {
        dir = 7;
    } else if (ang > -1.9634954084936207 && ang <= -1.1780972450961724) {
        dir = 2;
    } else if (ang > -1.1780972450961724 && ang <= -0.39269908169872414) {
        dir = 5;
    } else if (ang > -0.39269908169872414 && ang <= 0.39269908169872414) {
        dir = 1;
    } else if (ang > 0.39269908169872414 && ang <= 1.1780972450961724) {
        dir = 4;
    } else if (ang > 1.1780972450961724 && ang <= 1.9634954084936207) {
        dir = 3;
    } else if (ang > 1.9634954084936207 && ang <= 2.748893571891069) {
        dir = 6;
    } else {
        dir = 0;
    }
    *outDist = sqrtf(bestDist);
    *prev = best;
    return dir;
}

/* Debug free camera: pad 0 moves the camera center, zoom and rotation. Loops twice but only reads pad 0. */
void fn_1_8B20(OMOBJ *obj)
{
    Vec camPos;
    Vec camUp;
    Vec camTarget;
    s32 i;

    for (i = 0; i < 2; i++) {
        Center.x += 25.0 * (((HuPadBtn[0] & 2) != 0) - ((HuPadBtn[0] & 1) != 0));
        Center.y += 25.0 * (((HuPadBtn[0] & 8) != 0) - ((HuPadBtn[0] & 4) != 0));
        CZoom -= HuPadStkX[0] / 2.0;
        CRot.y += HuPadSubStkX[0] / 32.0;
        CRot.x += HuPadSubStkY[0] / -32.0;
    }
    fontcolor = 15;
    Hu3DCameraPosGet(1, &camPos, &camUp, &camTarget);
}

OMOBJ *lbl_1_bss_7A0;

/* Object func: set up the full-screen camera, start the camera object (B900) and the debug pad camera (8B20), and
 * derive Center, CZoom and CRot from the current camera pose. */
void fn_1_B514(OMOBJ *obj)
{
    Vec camPos;
    Vec camTarget;
    Vec camUp;
    Vec d;

    Hu3DCameraPerspectiveSet(1, 45.0f, 20.0f, 100000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    lbl_1_bss_7A0 = omAddObjEx(lbl_1_bss_7A4, 0x7FDA, 0, 0, -1, fn_1_B900);
    omAddObjEx(lbl_1_bss_7A4, 0x7FDA, 0, 0, -1, fn_1_8B20);
    Hu3DCameraPosGet(1, &camPos, &camUp, &camTarget);
    Center.x = camTarget.x;
    Center.y = camTarget.y;
    Center.z = camTarget.z;
    PSVECSubtract(&camPos, &camTarget, &d);
    CZoom = sqrtf(d.z * d.z + (d.x * d.x + d.y * d.y));
    CRot.x = 180.0 * (atan2(-d.y, sqrtf(d.x * d.x + d.z * d.z)) / 3.141592653589793);
    CRot.y = 180.0 * (atan2(d.x, d.z) / 3.141592653589793);
}

/* Per-hoping-object (3) collision state, written by the narrow hook fn_1_ADFC. */
s32 lbl_1_data_8[3];     /* grab/owner flag, copied to the hit partner */
s32 lbl_1_data_14[3];    /* armed flag (1 = may be pushed) */
s32 lbl_1_data_20[3];    /* set once a push was recorded */
s32 lbl_1_data_2C[3];    /* copy of data_8 at hit time */
s32 lbl_1_data_38[3] = { -1, -1, -1 }; /* last hit partner (b->type) */
s32 lbl_1_data_44[3];
s32 lbl_1_data_50[3] = { -1, -1, -1 }; /* last object that hit this one (a->type) */
f32 lbl_1_bss_540[3];
f32 lbl_1_bss_534[3];
f32 lbl_1_bss_528[3];
f32 lbl_1_bss_51C[3];
f32 lbl_1_bss_510[3];
f32 lbl_1_bss_504[3];
f32 lbl_1_bss_4F8[3];
f32 lbl_1_bss_4EC[3];
f32 lbl_1_bss_4E0[3];
f32 lbl_1_bss_4D4[3];

/* Narrow-phase collision hook between hoping objects a and b (type = hoping index). When closer than 9 units and a is
 * armed, record where each should be pushed to (separated by 100 units on x and z) and the pre-hit positions. */
void fn_1_ADFC(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b)
{
    if (81.0 >= sqrtf((b->point.x - a->point.x) * (b->point.x - a->point.x)
                      + (b->point.z - a->point.z) * (b->point.z - a->point.z))) {
        if (lbl_1_data_20[a->type] == 0 && lbl_1_data_14[a->type] == 1) {
            lbl_1_bss_540[a->type] = lbl_1_bss_788[a->type]->rotY - 180.0f;
            lbl_1_bss_504[b->type] = lbl_1_bss_788[a->type]->rotY;
            if (0.0f < b->point.x - a->point.x) {
                lbl_1_bss_534[a->type] = a->point.x - (100.0 - fabs(b->point.x - a->point.x));
                lbl_1_bss_4F8[b->type] = b->point.x + (100.0 - fabs(b->point.x - a->point.x));
            } else {
                lbl_1_bss_534[a->type] = a->point.x + (100.0 - fabs(b->point.x - a->point.x));
                lbl_1_bss_4F8[b->type] = b->point.x - (100.0 - fabs(b->point.x - a->point.x));
            }
            if (0.0f < b->point.z - a->point.z) {
                lbl_1_bss_528[a->type] = a->point.z - (100.0 - fabs(b->point.z - a->point.z));
                lbl_1_bss_4EC[b->type] = b->point.z + (100.0 - fabs(b->point.z - a->point.z));
            } else {
                lbl_1_bss_528[a->type] = a->point.z + (100.0 - fabs(b->point.z - a->point.z));
                lbl_1_bss_4EC[b->type] = b->point.z - (100.0 - fabs(b->point.z - a->point.z));
            }
            lbl_1_bss_51C[a->type] = a->point.x;
            lbl_1_bss_510[a->type] = a->point.z;
            lbl_1_data_2C[a->type] = lbl_1_data_8[a->type];
            lbl_1_bss_4E0[b->type] = b->point.x;
            lbl_1_bss_4D4[b->type] = b->point.z;
            if (lbl_1_data_8[a->type] != 0) {
                lbl_1_data_44[b->type] = lbl_1_data_8[a->type];
                lbl_1_data_8[b->type] = lbl_1_data_8[a->type];
                lbl_1_data_20[a->type] = 1;
            }
        }
        lbl_1_data_38[b->type] = b->type;
        if (a->type != lbl_1_data_50[b->type]) {
            lbl_1_data_50[b->type] = a->type;
        }
    }
}

/* More hoping object state, shared by fn_1_8F18 and fn_1_9974. */
s32 lbl_1_bss_668[4];  /* input source per player slot (0 = pad, 1 = COM); slot 0 is the soloist */
s32 lbl_1_bss_47C[4];  /* pad slot per player */
s16 lbl_1_bss_6CC[4];  /* pad number per slot */
f32 lbl_1_bss_4C8[3];  /* COM stick x */
f32 lbl_1_bss_4BC[3];  /* COM stick y */
Vec lbl_1_bss_448[3];  /* look-ahead target */
Vec lbl_1_bss_400[3];  /* position when the target was set */
s32 lbl_1_data_64[3];  /* heading was set */
s32 lbl_1_data_1E0[3];    /* move SE latch per hoping object */

/* Heading (degrees) and animation state of a hoping object live past the end of OMOBJ. */
#define M733_OBJ_ANGLE(obj) ((obj)->rotY)
#define M733_OBJ_STATE(obj) ((obj)->colMesh)

/* Per-frame update of hoping object 0 (driven by player 1): stick or COM input gives a heading, and the object
 * is moved by hit knock-back (data_20 / data_38) or by its look-ahead target. Plays the move SE (0x600) while moving. */
void fn_1_8F18(void)
{
    s32 moved = 0;
    f32 ang;
    Vec dir;
    Vec in;
    f32 sx;
    f32 sy;
    f32 mag;

    if (lbl_1_data_14[0] != 0) {
        if (lbl_1_bss_668[1] == 0) {
            sx = HuPadStkX[lbl_1_bss_6CC[lbl_1_bss_47C[1]]];
            sy = HuPadStkY[lbl_1_bss_6CC[lbl_1_bss_47C[1]]];
            if (fabsf(sx) < 30.0f) {
                sx = 0.0f;
            }
            if (fabsf(sy) < 30.0f) {
                sy = 0.0f;
            }
            in.x = sx / 5.6f;
            in.y = 0.0f;
            in.z = -1.0 * (sy / 5.6f);
        } else if (lbl_1_bss_668[1] == 1) {
            in.x = lbl_1_bss_4C8[0] / 5.6f;
            in.y = 0.0f;
            in.z = -1.0 * (lbl_1_bss_4BC[0] / 5.6f);
            if (in.z == -0.0) {
                in.z = 0.0f;
            }
        }
        mag = in.z * in.z + (in.x * in.x + in.y * in.y);
        if (mag >= 0.001) {
            fn_1_8DB8(&in, &dir);
            if (dir.z > 1.0f) {
                dir.z = 1.0f;
            } else if (dir.z < -1.0f) {
                dir.z = -1.0f;
            }
            ang = acosf(dir.z);
            if (dir.x < 0.0f) {
                ang = -ang;
            }
            M733_OBJ_ANGLE(lbl_1_bss_788[0]) = 180.0f * ang / 3.141592653589793;
            lbl_1_data_64[0] = 1;
        }
        if (in.x != 0.0 || in.z != 0.0) {
            moved = 1;
        }
        if (moved == 1) {
            lbl_1_bss_448[0].x = M733_OBJ_POS(lbl_1_bss_788[0])->x
                + 80.0 * sin(3.141592653589793 * M733_OBJ_ANGLE(lbl_1_bss_788[0]) / 180.0);
            lbl_1_bss_448[0].z = M733_OBJ_POS(lbl_1_bss_788[0])->z
                + 80.0 * cos(3.141592653589793 * M733_OBJ_ANGLE(lbl_1_bss_788[0]) / 180.0);
            lbl_1_bss_400[0].x = M733_OBJ_POS(lbl_1_bss_788[0])->x;
            lbl_1_bss_400[0].y = M733_OBJ_POS(lbl_1_bss_788[0])->y;
            lbl_1_bss_400[0].z = M733_OBJ_POS(lbl_1_bss_788[0])->z;
            lbl_1_data_8[0] = 1;
            lbl_1_bss_88.slot[0].active = 1;
        }
        if (lbl_1_data_20[0] == 1) {
            M733_OBJ_POS(lbl_1_bss_788[0])->x += (lbl_1_bss_534[0] - lbl_1_bss_51C[0])
                / (f32)(21 - lbl_1_data_2C[0]);
            M733_OBJ_POS(lbl_1_bss_788[0])->z += (lbl_1_bss_528[0] - lbl_1_bss_510[0])
                / (f32)(21 - lbl_1_data_2C[0]);
            lbl_1_data_8[0]++;
        } else if (lbl_1_data_38[0] == 0) {
            M733_OBJ_POS(lbl_1_bss_788[0])->x += (lbl_1_bss_4F8[0] - lbl_1_bss_4E0[0])
                / (f32)(41 - lbl_1_data_44[0]);
            M733_OBJ_POS(lbl_1_bss_788[0])->z += (lbl_1_bss_4EC[0] - lbl_1_bss_4D4[0])
                / (f32)(41 - lbl_1_data_44[0]);
            lbl_1_data_8[0]++;
        } else if (lbl_1_data_20[0] == 0 && lbl_1_bss_88.slot[0].active != 0) {
            M733_OBJ_POS(lbl_1_bss_788[0])->x += (lbl_1_bss_448[0].x - lbl_1_bss_400[0].x) / 20.0;
            M733_OBJ_POS(lbl_1_bss_788[0])->z += (lbl_1_bss_448[0].z - lbl_1_bss_400[0].z) / 20.0;
            lbl_1_data_8[0]++;
        }
        if (lbl_1_data_8[0] > 20) {
            lbl_1_data_8[0] = 20;
        }
    }
    if (M733_OBJ_STATE(lbl_1_bss_788[0]) == 0 || M733_OBJ_STATE(lbl_1_bss_788[0]) == 1) {
        if (lbl_1_data_1E0[0] == 0) {
            fn_1_C138(0x600, *M733_OBJ_POS(lbl_1_bss_788[0]));
            lbl_1_data_1E0[0] = 1;
        }
    } else {
        lbl_1_data_1E0[0] = 0;
    }
}

/* Per-frame update of hoping object 1 (driven by player 2): stick or COM input gives a heading, and the object
 * is moved by hit knock-back (data_20 / data_38) or by its look-ahead target. Plays the move SE (0x600) while moving. */
void fn_1_9974(void)
{
    s32 moved = 0;
    f32 ang;
    Vec dir;
    Vec in;
    f32 sx;
    f32 sy;
    f32 mag;

    if (lbl_1_data_14[1] != 0) {
        if (lbl_1_bss_668[2] == 0) {
            sx = HuPadStkX[lbl_1_bss_6CC[lbl_1_bss_47C[2]]];
            sy = HuPadStkY[lbl_1_bss_6CC[lbl_1_bss_47C[2]]];
            if (fabsf(sx) < 30.0f) {
                sx = 0.0f;
            }
            if (fabsf(sy) < 30.0f) {
                sy = 0.0f;
            }
            in.x = sx / 5.6f;
            in.y = 0.0f;
            in.z = -1.0 * (sy / 5.6f);
        } else if (lbl_1_bss_668[2] == 1) {
            in.x = lbl_1_bss_4C8[1] / 5.6f;
            in.y = 0.0f;
            in.z = -1.0 * (lbl_1_bss_4BC[1] / 5.6f);
            if (in.z == -0.0) {
                in.z = 0.0f;
            }
        }
        mag = in.z * in.z + (in.x * in.x + in.y * in.y);
        if (mag >= 0.001) {
            fn_1_8DB8(&in, &dir);
            if (dir.z > 1.0f) {
                dir.z = 1.0f;
            } else if (dir.z < -1.0f) {
                dir.z = -1.0f;
            }
            ang = acosf(dir.z);
            if (dir.x < 0.0f) {
                ang = -ang;
            }
            M733_OBJ_ANGLE(lbl_1_bss_788[1]) = 180.0f * ang / 3.141592653589793;
            lbl_1_data_64[1] = 1;
        }
        if (in.x != 0.0 || in.z != 0.0) {
            moved = 1;
        }
        if (moved == 1) {
            lbl_1_bss_448[1].x = M733_OBJ_POS(lbl_1_bss_788[1])->x
                + 80.0 * sin(3.141592653589793 * M733_OBJ_ANGLE(lbl_1_bss_788[1]) / 180.0);
            lbl_1_bss_448[1].z = M733_OBJ_POS(lbl_1_bss_788[1])->z
                + 80.0 * cos(3.141592653589793 * M733_OBJ_ANGLE(lbl_1_bss_788[1]) / 180.0);
            lbl_1_bss_400[1].x = M733_OBJ_POS(lbl_1_bss_788[1])->x;
            lbl_1_bss_400[1].y = M733_OBJ_POS(lbl_1_bss_788[1])->y;
            lbl_1_bss_400[1].z = M733_OBJ_POS(lbl_1_bss_788[1])->z;
            lbl_1_data_8[1] = 1;
            lbl_1_bss_88.slot[1].active = 1;
        }
        if (lbl_1_data_20[1] == 1) {
            M733_OBJ_POS(lbl_1_bss_788[1])->x += (lbl_1_bss_534[1] - lbl_1_bss_51C[1])
                / (f32)(21 - lbl_1_data_2C[1]);
            M733_OBJ_POS(lbl_1_bss_788[1])->z += (lbl_1_bss_528[1] - lbl_1_bss_510[1])
                / (f32)(21 - lbl_1_data_2C[1]);
            lbl_1_data_8[1]++;
        } else if (lbl_1_data_38[1] == 1) {
            M733_OBJ_POS(lbl_1_bss_788[1])->x += (lbl_1_bss_4F8[1] - lbl_1_bss_4E0[1])
                / (f32)(41 - lbl_1_data_44[1]);
            M733_OBJ_POS(lbl_1_bss_788[1])->z += (lbl_1_bss_4EC[1] - lbl_1_bss_4D4[1])
                / (f32)(41 - lbl_1_data_44[1]);
            lbl_1_data_8[1]++;
        } else if (lbl_1_data_20[1] == 0 && lbl_1_bss_88.slot[1].active != 0) {
            M733_OBJ_POS(lbl_1_bss_788[1])->x += (lbl_1_bss_448[1].x - lbl_1_bss_400[1].x) / 20.0;
            M733_OBJ_POS(lbl_1_bss_788[1])->z += (lbl_1_bss_448[1].z - lbl_1_bss_400[1].z) / 20.0;
            lbl_1_data_8[1]++;
        }
        if (lbl_1_data_8[1] > 20) {
            lbl_1_data_8[1] = 20;
        }
    }
    if (M733_OBJ_STATE(lbl_1_bss_788[1]) == 0 || M733_OBJ_STATE(lbl_1_bss_788[1]) == 1) {
        if (lbl_1_data_1E0[1] == 0) {
            fn_1_C138(0x600, *M733_OBJ_POS(lbl_1_bss_788[1]));
            lbl_1_data_1E0[1] = 1;
        }
    } else {
        lbl_1_data_1E0[1] = 0;
    }
}

/* Per-frame update of hoping object 2 (driven by player 3): stick or COM input gives a heading, and the object
 * is moved by hit knock-back (data_20 / data_38) or by its look-ahead target. Plays the move SE (0x600) while moving. */
void fn_1_A3B8(void)
{
    s32 moved = 0;
    f32 ang;
    Vec dir;
    Vec in;
    f32 sx;
    f32 sy;
    f32 mag;

    if (lbl_1_data_14[2] != 0) {
        if (lbl_1_bss_668[3] == 0) {
            sx = HuPadStkX[lbl_1_bss_6CC[lbl_1_bss_47C[3]]];
            sy = HuPadStkY[lbl_1_bss_6CC[lbl_1_bss_47C[3]]];
            if (fabsf(sx) < 30.0f) {
                sx = 0.0f;
            }
            if (fabsf(sy) < 30.0f) {
                sy = 0.0f;
            }
            in.x = sx / 5.6f;
            in.y = 0.0f;
            in.z = -1.0 * (sy / 5.6f);
        } else if (lbl_1_bss_668[3] == 1) {
            in.x = lbl_1_bss_4C8[2] / 5.6f;
            in.y = 0.0f;
            in.z = -1.0 * (lbl_1_bss_4BC[2] / 5.6f);
            if (in.z == -0.0) {
                in.z = 0.0f;
            }
        }
        mag = in.z * in.z + (in.x * in.x + in.y * in.y);
        if (mag >= 0.001) {
            fn_1_8DB8(&in, &dir);
            if (dir.z > 1.0f) {
                dir.z = 1.0f;
            } else if (dir.z < -1.0f) {
                dir.z = -1.0f;
            }
            ang = acosf(dir.z);
            if (dir.x < 0.0f) {
                ang = -ang;
            }
            M733_OBJ_ANGLE(lbl_1_bss_788[2]) = 180.0f * ang / 3.141592653589793;
            lbl_1_data_64[2] = 1;
        }
        if (in.x != 0.0 || in.z != 0.0) {
            moved = 1;
        }
        if (moved == 1) {
            lbl_1_bss_448[2].x = M733_OBJ_POS(lbl_1_bss_788[2])->x
                + 80.0 * sin(3.141592653589793 * M733_OBJ_ANGLE(lbl_1_bss_788[2]) / 180.0);
            lbl_1_bss_448[2].z = M733_OBJ_POS(lbl_1_bss_788[2])->z
                + 80.0 * cos(3.141592653589793 * M733_OBJ_ANGLE(lbl_1_bss_788[2]) / 180.0);
            lbl_1_bss_400[2].x = M733_OBJ_POS(lbl_1_bss_788[2])->x;
            lbl_1_bss_400[2].y = M733_OBJ_POS(lbl_1_bss_788[2])->y;
            lbl_1_bss_400[2].z = M733_OBJ_POS(lbl_1_bss_788[2])->z;
            lbl_1_data_8[2] = 1;
            lbl_1_bss_88.slot[2].active = 1;
        }
        if (lbl_1_data_20[2] == 1) {
            M733_OBJ_POS(lbl_1_bss_788[2])->x += (lbl_1_bss_534[2] - lbl_1_bss_51C[2])
                / (f32)(21 - lbl_1_data_2C[2]);
            M733_OBJ_POS(lbl_1_bss_788[2])->z += (lbl_1_bss_528[2] - lbl_1_bss_510[2])
                / (f32)(21 - lbl_1_data_2C[2]);
            lbl_1_data_8[2]++;
        } else if (lbl_1_data_38[2] == 2) {
            M733_OBJ_POS(lbl_1_bss_788[2])->x += (lbl_1_bss_4F8[2] - lbl_1_bss_4E0[2])
                / (f32)(41 - lbl_1_data_44[2]);
            M733_OBJ_POS(lbl_1_bss_788[2])->z += (lbl_1_bss_4EC[2] - lbl_1_bss_4D4[2])
                / (f32)(41 - lbl_1_data_44[2]);
            lbl_1_data_8[2]++;
        } else if (lbl_1_data_20[2] == 0 && lbl_1_bss_88.slot[2].active != 0) {
            M733_OBJ_POS(lbl_1_bss_788[2])->x += (lbl_1_bss_448[2].x - lbl_1_bss_400[2].x) / 20.0;
            M733_OBJ_POS(lbl_1_bss_788[2])->z += (lbl_1_bss_448[2].z - lbl_1_bss_400[2].z) / 20.0;
            lbl_1_data_8[2]++;
        }
        if (lbl_1_data_8[2] > 20) {
            lbl_1_data_8[2] = 20;
        }
    }
    if (M733_OBJ_STATE(lbl_1_bss_788[2]) == 0 || M733_OBJ_STATE(lbl_1_bss_788[2]) == 1) {
        if (lbl_1_data_1E0[2] == 0) {
            fn_1_C138(0x600, *M733_OBJ_POS(lbl_1_bss_788[2]));
            lbl_1_data_1E0[2] = 1;
        }
    } else {
        lbl_1_data_1E0[2] = 0;
    }
}

/* Bss/data used by the setup function fn_1_3E4. */
s16 lbl_1_bss_780;
s16 lbl_1_bss_77E;
s16 lbl_1_bss_776[3];
s16 lbl_1_bss_76A[6];
s16 lbl_1_bss_762[4];
s16 lbl_1_bss_748[10];
s16 lbl_1_bss_746;
s16 lbl_1_bss_744;
s16 lbl_1_bss_742;
s16 lbl_1_bss_73A[4];
s16 lbl_1_bss_738;
s16 lbl_1_bss_702[3];
s16 lbl_1_bss_6FE;
s16 lbl_1_bss_6FC;
s16 lbl_1_bss_6F0[6];
s16 lbl_1_bss_6E0;
s16 lbl_1_bss_6DE;
s16 lbl_1_bss_6DC;
s32 lbl_1_bss_69C[M733_PLAYERS];
s32 lbl_1_bss_68C[M733_PLAYERS];
s32 lbl_1_bss_478;
Vec lbl_1_bss_424[3];
s16 lbl_1_bss_3E2[3];
Mtx lbl_1_bss_318[4];
s32 lbl_1_bss_34[3];
s32 lbl_1_data_198[6][3] = { { 0, 1, 2 }, { 0, 2, 1 }, { 1, 0, 2 }, { 1, 2, 0 }, { 2, 0, 1 }, { 2, 1, 0 } };
f32 lbl_1_data_14C[4];
f32 lbl_1_data_15C[4] = { 0.0f, 90.0f, 180.0f, 270.0f };
f32 lbl_1_data_16C[4];
char *lbl_1_data_21C[4] = { "mg733-tes", "mg733-tes2", "mg733-tes3", "mg733-tes_moto" };
char *lbl_1_data_250[2] = { "mg733-gomi-cara1", "mg733-gomi-cara2" };
u32 lbl_1_data_5B0[7] = { 0x00AA0099, 0x00AA007E, 0x00B00022, 0x00B00006, 0x00AA0031, 0x00B00000, 0 };

/* Setup of the whole scene, run once from the object func fn_1_7458: sorts the players into the soloist (grp 0, slot 0)
 * and the team of 3, creates every model, the three hoping actors at a random permutation of the three start points,
 * hooks the character models and effects to them, then lets fn_1_CA64 build the blob.
 * bss_6AC[player] = slot, bss_68C[slot] = player; bss_47C[slot] = player; bss_6D4[slot] = char of that slot. */
void fn_1_3E4(void)
{
    s32 team = 1;
    s32 found = 0;
    s32 pad;
    f32 start[3][3] = { { 363.60785f, 198.70285f, -157.86974f }, { -396.52777f, 70.56192f, -61.238548f },
        { -0.002712f, 66.34689f, -422.54993f } };
    MGACTOR_PARAM pSolo;
    MGACTOR_PARAM pUnused;
    MGACTOR_PARAM pHoping;
    s32 ids[13];
    s16 chars[3];
    char *hooks[2] = { "mg733h-hoping-null3", "mg733h-hoping-null1" };
    char *efHook = "mg733-gomi-ef";
    s32 i;
    s32 p;
    s32 j;
    s32 k;
    s32 n;

    pSolo.height = 150.0f;
    pSolo.radius = 40.0f;
    pSolo.param = 0;
    pSolo.type = 0;
    pSolo.attr = 0;
    pSolo.correctHookParam = 0;
    pSolo.narrowHook = (COL_NARROW_HOOK)fn_1_ADFC;
    pSolo.correctHook = NULL;
    pUnused.height = 500.0f;
    pUnused.radius = 150.0f;
    pUnused.param = 5;
    pUnused.type = 5;
    pUnused.attr = 0;
    pUnused.correctHookParam = 0;
    pUnused.narrowHook = NULL;
    pUnused.correctHook = NULL;
    pHoping.height = 500.0f;
    pHoping.radius = 40.0f;
    pHoping.param = 0;
    pHoping.type = 0;
    pHoping.attr = 0;
    pHoping.correctHookParam = 0;
    pHoping.narrowHook = (COL_NARROW_HOOK)fn_1_ADFC;
    pHoping.correctHook = NULL;
    for (p = 0; p < M733_PLAYERS; p++) {
        if (found == 0) {
            if (GwPlayerConf[p].grp == 0) {
                pad = GwPlayerConf[p].padNo;
                lbl_1_bss_6CC[p] = (s16)pad;
                lbl_1_bss_6D4[0] = GwPlayerConf[p].charNo;
                lbl_1_bss_6AC[p] = 0;
                lbl_1_bss_69C[p] = p;
                found = 1;
                lbl_1_bss_47C[0] = p;
            } else {
                pad = GwPlayerConf[p].padNo;
                lbl_1_bss_6CC[p] = (s16)pad;
                lbl_1_bss_6D4[team] = GwPlayerConf[p].charNo;
                lbl_1_bss_6AC[p] = GwPlayerConf[p].padNo;
                lbl_1_bss_69C[p] = p;
                lbl_1_bss_47C[team] = p;
                team++;
            }
        } else {
            pad = GwPlayerConf[p].padNo;
                lbl_1_bss_6CC[p] = (s16)pad;
            lbl_1_bss_6D4[team] = GwPlayerConf[p].charNo;
            lbl_1_bss_6AC[p] = GwPlayerConf[p].padNo;
            lbl_1_bss_69C[p] = p;
            lbl_1_bss_47C[team] = p;
            team++;
        }
    }
    for (i = 0; i < M733_PLAYERS; i++) {
        if (lbl_1_bss_6AC[i] == 0) {
            lbl_1_bss_68C[0] = i;
        } else if (lbl_1_bss_6AC[i] == 1) {
            lbl_1_bss_68C[1] = i;
        } else if (lbl_1_bss_6AC[i] == 2) {
            lbl_1_bss_68C[2] = i;
        } else if (lbl_1_bss_6AC[i] == 3) {
            lbl_1_bss_68C[3] = i;
        }
    }
    lbl_1_bss_77C = CharModelMotListCreate(lbl_1_bss_6D4[0], 0x10, lbl_1_data_5B0, lbl_1_bss_708[0]);
    CharMotionSet(lbl_1_bss_6D4[0], lbl_1_bss_708[0][1]);
    Hu3DMotionTimeSet(lbl_1_bss_77C, 10.0f);
    Hu3DModelAttrSet(lbl_1_bss_77C, 0x40000002);
    Hu3DModelShadowSet(lbl_1_bss_77C);
    Hu3DModelPosSet(lbl_1_bss_77C, 0.0f, 50.0f, 0.0f);
    lbl_1_bss_780 = Hu3DModelCreate(HuDataSelHeapReadNum(0x6F0001, HU_MEMNUM_OVL, 2));
    Hu3DModelLayerSet(lbl_1_bss_780, 4);
    Hu3DModelAttrSet(lbl_1_bss_780, 0x40000001);
    lbl_1_bss_77E = Hu3DModelCreate(HuDataSelHeapReadNum(0x6F0002, HU_MEMNUM_OVL, 2));
    Hu3DModelLayerSet(lbl_1_bss_77E, 4);
    Hu3DModelAttrSet(lbl_1_bss_77E, 0x40000001);
    Hu3DModelShadowMapSet(lbl_1_bss_77E);
    Hu3DModelPosSet(lbl_1_bss_780, 0.0f, 50.0f, 0.0f);
    Hu3DModelPosSet(lbl_1_bss_77E, 0.0f, 50.0f, 0.0f);
    lbl_1_bss_6DC = Hu3DModelCreate(HuDataSelHeapReadNum(0x6F0017, HU_MEMNUM_OVL, 2));
    Hu3DModelPosSet(lbl_1_bss_6DC, 0.0f, 50.0f, 0.0f);
    Hu3DModelAttrSet(lbl_1_bss_6DC, 0x40000002);
    for (i = 0; i < 3; i++) {
        chars[i] = GwPlayerConf[lbl_1_bss_6AC[i + 1]].charNo;
        lbl_1_bss_776[i] = CharModelMotListCreate(lbl_1_bss_6D4[i + 1], 0x10, lbl_1_data_5B0, lbl_1_bss_708[i + 1]);
        CharMotionSet(lbl_1_bss_6D4[i + 1], lbl_1_bss_708[i + 1][0]);
        Hu3DModelAttrSet(lbl_1_bss_776[i], 0x40000001);
        Hu3DModelShadowSet(lbl_1_bss_776[i]);
        if (chars[i] == 7 || chars[i] == 11 || chars[i] == 9) {
            lbl_1_bss_702[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0x6F000D, HU_MEMNUM_OVL, 2));
        } else {
            lbl_1_bss_702[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0x6F000C, HU_MEMNUM_OVL, 2));
        }
        lbl_1_bss_75C[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0x6F0010, HU_MEMNUM_OVL, 2));
        Hu3DModelShadowSet(lbl_1_bss_75C[i]);
    }
    lbl_1_bss_748[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x6F0000, HU_MEMNUM_OVL, 2));
    Hu3DModelLayerSet(lbl_1_bss_748[0], 3);
    Hu3DModelAttrSet(lbl_1_bss_748[0], 0x40000001);
    Hu3DModelShadowMapSet(lbl_1_bss_748[0]);
    lbl_1_bss_6FC = Hu3DModelCreate(HuDataSelHeapReadNum(0x6F0022, HU_MEMNUM_OVL, 2));
    Hu3DModelLayerSet(lbl_1_bss_6FC, 3);
    Hu3DModelTPLvlSet(lbl_1_bss_6FC, 0.0f);
    lbl_1_bss_6E0 = Hu3DModelCreate(HuDataSelHeapReadNum(0x6F0004, HU_MEMNUM_OVL, 2));
    Hu3DModelLayerSet(lbl_1_bss_6E0, 3);
    Hu3DModelAttrSet(lbl_1_bss_6E0, 0x40000002);
    lbl_1_bss_6E2 = Hu3DModelCreate(HuDataSelHeapReadNum(0x6F0006, HU_MEMNUM_OVL, 2));
    Hu3DModelLayerSet(lbl_1_bss_6E2, 3);
    Hu3DModelAttrSet(lbl_1_bss_6E2, 0x40000002);
    Hu3DModelShadowMapSet(lbl_1_bss_6E2);
    lbl_1_bss_746 = Hu3DModelCreate(HuDataSelHeapReadNum(0x6F0003, HU_MEMNUM_OVL, 2));
    Hu3DModelLayerSet(lbl_1_bss_746, 3);
    Hu3DModelAttrSet(lbl_1_bss_746, 0x40000001);
    lbl_1_bss_6FE = Hu3DModelCreate(HuDataSelHeapReadNum(0x6F0005, HU_MEMNUM_OVL, 2));
    Hu3DModelLayerSet(lbl_1_bss_6FE, 3);
    Hu3DModelAttrSet(lbl_1_bss_6FE, 0x40000001);
    lbl_1_bss_744 = Hu3DModelCreate(HuDataSelHeapReadNum(0x6F0007, HU_MEMNUM_OVL, 2));
    Hu3DModelLayerSet(lbl_1_bss_744, 2);
    Hu3DModelAttrSet(lbl_1_bss_744, 0x40000001);
    lbl_1_bss_742 = Hu3DModelCreate(HuDataSelHeapReadNum(0x6F0009, HU_MEMNUM_OVL, 2));
    Hu3DModelLayerSet(lbl_1_bss_742, 2);
    Hu3DModelAttrSet(lbl_1_bss_742, 0x40000001);
    lbl_1_bss_738 = Hu3DModelCreate(HuDataSelHeapReadNum(0x6F0008, HU_MEMNUM_OVL, 2));
    Hu3DModelLayerSet(lbl_1_bss_738, 2);
    Hu3DModelAttrSet(lbl_1_bss_738, 0x40000001);
    lbl_1_bss_762[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x6F0018, HU_MEMNUM_OVL, 2));
    Hu3DModelLayerSet(lbl_1_bss_762[0], 2);
    Hu3DModelAttrSet(lbl_1_bss_762[0], 0x40000001);
    lbl_1_bss_762[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0x6F0019, HU_MEMNUM_OVL, 2));
    Hu3DModelLayerSet(lbl_1_bss_762[1], 2);
    Hu3DModelAttrSet(lbl_1_bss_762[1], 0x40000001);
    lbl_1_bss_762[2] = Hu3DModelCreate(HuDataSelHeapReadNum(0x6F001A, HU_MEMNUM_OVL, 2));
    Hu3DModelLayerSet(lbl_1_bss_762[2], 2);
    Hu3DModelAttrSet(lbl_1_bss_762[2], 0x40000001);
    lbl_1_bss_762[3] = Hu3DModelCreate(HuDataSelHeapReadNum(0x6F001B, HU_MEMNUM_OVL, 2));
    Hu3DModelLayerSet(lbl_1_bss_762[3], 2);
    Hu3DModelAttrSet(lbl_1_bss_762[3], 0x40000001);
    lbl_1_bss_6DE = Hu3DModelCreate(HuDataSelHeapReadNum(0x6F001C, HU_MEMNUM_OVL, 2));
    Hu3DModelLayerSet(lbl_1_bss_6DE, 2);
    Hu3DModelAttrSet(lbl_1_bss_6DE, 1);
    lbl_1_bss_84 = Hu3DModelCreate(HuDataSelHeapReadNum(0x6F000F, HU_MEMNUM_OVL, 2));
    Hu3DModelAttrSet(lbl_1_bss_84, 1);
    Hu3DModelLightInfoSet(lbl_1_bss_744, 1);
    for (i = 0; i < 4; i++) {
        lbl_1_bss_73A[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0x6F000B, HU_MEMNUM_OVL, 2));
        lbl_1_bss_76A[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0x6F000A, HU_MEMNUM_OVL, 2));
        Hu3DModelAttrSet(lbl_1_bss_76A[i], 0x40000001);
    }
    {
        s32 modelIds[6] = { 0x6F0011, 0x6F0012, 0x6F0013, 0x6F0014, 0x6F0014, 0x6F0014 };

        for (i = 0; i < 6; i++) {
            lbl_1_bss_6F0[i] = Hu3DModelCreate(HuDataSelHeapReadNum(modelIds[i], HU_MEMNUM_OVL, 2));
            Hu3DModelAttrSet(lbl_1_bss_6F0[i], 1);
            Hu3DModelAttrSet(lbl_1_bss_6F0[i], 0x40000002);
        }
    }
    lbl_1_bss_3E2[0] = lbl_1_bss_748[0];
    lbl_1_bss_3E2[1] = lbl_1_bss_6FC;
    MgActorColMapInit(lbl_1_bss_3E2, 2, 0x28);
    lbl_1_bss_3D8 = ColMapMaskGet(1);
    ColMapMaskSet(1, 0);
    lbl_1_bss_788[0] = MgActorCreate(&pHoping, lbl_1_bss_702[0]);
    pHoping.param++;
    pHoping.type++;
    lbl_1_bss_788[1] = MgActorCreate(&pHoping, lbl_1_bss_702[1]);
    pHoping.param++;
    pHoping.type++;
    lbl_1_bss_788[2] = MgActorCreate(&pHoping, lbl_1_bss_702[2]);
    pHoping.param++;
    pHoping.type++;
    for (i = 0; i < 3; i++) {
        MgPlayerDespawnSet(lbl_1_bss_788[i]);
    }
    lbl_1_bss_478 = frandmod(6);
    for (n = 0; n < 3; n++) {
        for (i = 0; i < 3; i++) {
            if (i == 1) {
                lbl_1_bss_424[lbl_1_data_198[lbl_1_bss_478][n]].y = start[n][i];
            } else if (i == 2) {
                lbl_1_bss_424[lbl_1_data_198[lbl_1_bss_478][n]].z = start[n][i];
            } else {
                lbl_1_bss_424[lbl_1_data_198[lbl_1_bss_478][n]].x = start[n][i];
            }
        }
    }
    for (i = 0; i < 3; i++) {
        if (chars[i] == 7 || chars[i] == 11 || chars[i] == 9) {
            Hu3DModelHookSet((s16)lbl_1_bss_788[i]->mdlId, hooks[1], lbl_1_bss_776[i]);
        } else {
            Hu3DModelHookSet((s16)lbl_1_bss_788[i]->mdlId, hooks[0], lbl_1_bss_776[i]);
        }
        MgActorPosSet(lbl_1_bss_788[0], &lbl_1_bss_424[0]);
        MgActorPosSet(lbl_1_bss_788[1], &lbl_1_bss_424[1]);
        MgActorPosSet(lbl_1_bss_788[2], &lbl_1_bss_424[2]);
        if (lbl_1_data_198[lbl_1_bss_478][i] == 0) {
            MgActorRotYSet(lbl_1_bss_788[i], -135.0f);
        } else if (lbl_1_data_198[lbl_1_bss_478][i] == 1) {
            MgActorRotYSet(lbl_1_bss_788[i], 135.0f);
        }
        Hu3DModelLayerSet((s16)lbl_1_bss_788[i]->mdlId, 5);
        Hu3DModelAttrSet((s16)lbl_1_bss_788[i]->mdlId, 0x40000002);
        Hu3DModelShadowSet((s16)lbl_1_bss_788[i]->mdlId);
    }
    CharEffectLayerSet(5);
    for (i = 0; i < 4; i++) {
        Hu3DModelHookSet(lbl_1_bss_73A[i], efHook, lbl_1_bss_76A[i]);
        Hu3DModelLayerSet(lbl_1_bss_73A[i], 6);
        Hu3DModelAttrSet(lbl_1_bss_73A[i], 0x40000002);
        Hu3DModelRotSet(lbl_1_bss_73A[i], lbl_1_data_14C[i], lbl_1_data_15C[i], lbl_1_data_16C[i]);
        PSMTXIdentity(lbl_1_bss_318[i]);
        Hu3DModelMtxSet(lbl_1_bss_73A[i], &lbl_1_bss_318[i]);
    }
    for (i = 0; i < 3; i++) {
        if (chars[i] == 7 || chars[i] == 11 || chars[i] == 9) {
            Hu3DModelHookSet(lbl_1_bss_75C[lbl_1_data_198[lbl_1_bss_478][i]], lbl_1_data_250[1],
                (s16)lbl_1_bss_788[i]->mdlId);
        } else {
            Hu3DModelHookSet(lbl_1_bss_75C[lbl_1_data_198[lbl_1_bss_478][i]], lbl_1_data_250[0],
                (s16)lbl_1_bss_788[i]->mdlId);
        }
        Hu3DModelAttrSet(lbl_1_bss_75C[i], 0x40000001);
        Hu3DModelHookSet(lbl_1_bss_6F0[i], lbl_1_data_21C[i], lbl_1_bss_75C[i]);
        Hu3DModelLayerSet(lbl_1_bss_6F0[i], 5);
        Hu3DModelAttrReset(lbl_1_bss_6F0[i], 1);
        Hu3DModelAttrReset(lbl_1_bss_6F0[i], 0x40000002);
        Hu3DModelShadowSet(lbl_1_bss_6F0[i]);
    }
    lbl_1_bss_34[0] = 1;
    k = 0;
    for (j = 0; j < 3; j++, k++) {
        ids[k] = lbl_1_bss_75C[k];
    }
    for (j = 0; j < 3; j++, k++) {
        ids[k] = lbl_1_bss_6F0[lbl_1_data_198[lbl_1_bss_478][j]];
    }
    for (j = 0; j < 3; j++, k++) {
        ids[k] = lbl_1_bss_6F0[j + 3];
    }
    for (j = 0; j < 4; j++, k++) {
        ids[k] = lbl_1_bss_73A[j];
    }
    fn_1_CA64(lbl_1_bss_7A4, ids, k, chars);
}

s32 lbl_1_data_70[3] = { 0, 0, 0 };
s32 lbl_1_data_8C[3];
s32 lbl_1_bss_61C;
s32 lbl_1_bss_5AC[3][8];

/* Respawn state machine of the three hoping objects, run in the START mode. State 0: once the object has landed
 * (y <= 40) reset it and all its hit/push state. State 1: when its motion ended, give it a jump velocity derived
 * from its gravity. State 2: wait until it is above 40 again, then go back to 0. */
void fn_1_84E4(void)
{
    s32 i;
    f32 vel;
    f32 t;

    for (i = 0; i < 3; i++) {
        switch (lbl_1_bss_88.slot[i].state) {
            case 0:
                if ((lbl_1_bss_788[i]->colMesh == 0 || lbl_1_bss_788[i]->colMesh == 1)
                    && lbl_1_bss_788[i]->pos.y <= 40.002) {
                    Hu3DMotionTimeSet(lbl_1_bss_788[i]->mdlId, 30.0f);
                    Hu3DModelAttrReset(lbl_1_bss_788[i]->mdlId, 0x40000002);
                    Hu3DModelAttrReset(lbl_1_bss_788[i]->mdlId, 0x40000001);
                    lbl_1_data_14[i] = 0;
                    fn_1_C0B8(lbl_1_bss_788[i]);
                    lbl_1_bss_88.slot[i].launched = 0;
                    lbl_1_bss_88.slot[i].active = 0;
                    lbl_1_bss_88.slot[i].state++;
                    lbl_1_bss_88.slot[i].clear[0] = lbl_1_bss_88.slot[i].clear[1] = lbl_1_bss_88.slot[i].clear[2] = 0.0f;
                    lbl_1_data_8[i] = 0;
                    lbl_1_data_20[i] = 0;
                    lbl_1_data_38[i] = -1;
                    lbl_1_data_50[i] = -1;
                    lbl_1_data_64[i] = 0;
                    lbl_1_bss_4C8[i] = 0.0f;
                    lbl_1_bss_4BC[i] = 0.0f;
                    lbl_1_data_70[i] = -1;
                    lbl_1_data_8C[i] = 0;
                    lbl_1_bss_5AC[i][lbl_1_bss_61C] = -1;
                }
                break;
            case 1:
                if (Hu3DMotionEndCheck(lbl_1_bss_788[i]->mdlId)) {
                    if (lbl_1_bss_788[i]->colMesh == 0 || lbl_1_bss_788[i]->colMesh == 1) {
                        if (lbl_1_bss_788[i]->gravity) {
                            t = 1.0f + 8.0f * (17000.0f / lbl_1_bss_788[i]->gravity);
                            vel = lbl_1_bss_788[i]->gravity
                                + lbl_1_bss_788[i]->gravity * ((-1.0f + sqrtf(t)) / 2.0f);
                        } else {
                            vel = 0.0f;
                        }
                        MgActorVelYSet(lbl_1_bss_788[i], vel);
                        lbl_1_bss_88.slot[i].launched = 1;
                        lbl_1_data_14[i] = 1;
                    }
                    lbl_1_bss_88.slot[i].state++;
                } else {
                    lbl_1_data_14[i] = 0;
                }
                break;
            case 2:
                if (lbl_1_bss_788[i]->pos.y > 40.002) {
                    lbl_1_bss_88.slot[i].state = 0;
                }
                break;
        }
    }
}

Vec lbl_1_bss_144[3];
s32 lbl_1_bss_54C[3][8];
s32 lbl_1_bss_50;

/* Mode FADEIN: starts the intro camera and sounds, puts the three hoping objects on their start points at
 * frame 350 (also resets the roll of their rotation), then runs the respawn logic until MgSeqModeNext at frame 540. */
void fn_1_1C34(s16 mode, s16 frame)
{
    s32 i;
    s32 j;
    s32 k;

    MgSeqModeChangeOff();
    if (frame == 0) {
        Hu3DCameraMotionStart(lbl_1_bss_6E4[0], 1);
        for (i = 0; i < 3; i++) {
            for (k = 0; k < 8; k++) {
                lbl_1_bss_5AC[i][k] = -1;
                lbl_1_bss_54C[i][k] = -1;
            }
            Hu3DModelAttrReset(lbl_1_bss_6F0[i], 0x40000002);
        }
        if (lbl_1_bss_50 == 0) {
            HuAudFXPlay(0x5FA);
            HuAudFXPlay(0x601);
            lbl_1_bss_50 = 1;
            HuAudFXPlay(0x5FC);
            HuAudFXPlay(0x5FD);
            HuAudFXPlay(0x5FE);
        }
    } else if (frame == 215) {
        Hu3DModelAttrSet(lbl_1_bss_762[3], 1);
    } else if (frame == 350) {
        f32 rot[3] = { -135.0f, 135.0f, 0.0f };
        Vec start[3];

        for (i = 0; i < 3; i++) {
            if (lbl_1_bss_88.slot[i].charNo == 7 || lbl_1_bss_88.slot[i].charNo == 11
                || lbl_1_bss_88.slot[i].charNo == 9) {
                Hu3DModelObjPosGet(lbl_1_bss_6F0[lbl_1_data_198[lbl_1_bss_478][i]], lbl_1_data_250[1],
                    &lbl_1_bss_144[i]);
            } else {
                Hu3DModelObjPosGet(lbl_1_bss_6F0[lbl_1_data_198[lbl_1_bss_478][i]], lbl_1_data_250[0],
                    &lbl_1_bss_144[i]);
            }
            start[i].x = lbl_1_bss_144[i].x;
            start[i].y = lbl_1_bss_144[i].y;
            start[i].z = lbl_1_bss_144[i].z;
        }
        for (j = 0; j < 3; j++) {
            MgPlayerSpawnSet(lbl_1_bss_788[j], &lbl_1_bss_144[j]);
            Hu3DModelHookReset(lbl_1_bss_75C[j]);
            Hu3DModelPosSetV(lbl_1_bss_788[j]->mdlId, &lbl_1_bss_144[j]);
            if (lbl_1_data_198[lbl_1_bss_478][j] == 0) {
                Hu3DModelRotSet(lbl_1_bss_788[j]->mdlId, 0.0f, rot[0], 0.0f);
                MgActorRotYSet(lbl_1_bss_788[j], rot[0]);
            } else if (lbl_1_data_198[lbl_1_bss_478][j] == 1) {
                Hu3DModelRotSet(lbl_1_bss_788[j]->mdlId, 0.0f, rot[1], 0.0f);
                MgActorRotYSet(lbl_1_bss_788[j], rot[1]);
            }
        }
        HuAudFXStop(0x5FC);
        HuAudFXStop(0x5FD);
        HuAudFXStop(0x5FE);
    } else if (frame > 350) {
        fn_1_84E4();
        for (i = 0; i < 3; i++) {
            if (lbl_1_bss_788[i]->colMesh == 0 || lbl_1_bss_788[i]->colMesh == 1) {
                if (lbl_1_data_1E0[i] == 0) {
                    fn_1_C138(0x600, lbl_1_bss_788[i]->pos);
                    lbl_1_data_1E0[i] = 1;
                }
            } else {
                lbl_1_data_1E0[i] = 0;
            }
        }
    }
    if (frame == 400) {
    } else if (frame == 480) {
        HuAudFXPlay(0x5FF);
        Hu3DModelAttrReset(lbl_1_bss_6E2, 0x40000002);
        HuAudFXStop(0x601);
    } else if (frame == 540) {
        MgSeqModeNext();
    }
}

s32 lbl_1_bss_650;
s32 lbl_1_bss_2C;
s32 lbl_1_bss_28;
s32 lbl_1_bss_24;
s32 lbl_1_bss_30;
Vec lbl_1_bss_3E8;
s32 lbl_1_bss_18;
s32 lbl_1_bss_14;
s32 lbl_1_bss_10;
s32 lbl_1_bss_4;
s32 lbl_1_data_17C[3];
s32 lbl_1_data_18C[3];

/* Main object function (prio 0x7FDA). Runs the scene setup once, scrolls the banner models, then while the game
 * runs (bss_4 == 1) drives the camera-null motion time from the soloist's buttons, calls the per-object move
 * functions for pad controlled slots, pushes objects back into the arena (outside radius 630 of the centre model)
 * or away from the centre (inside 160), spins the 4 fire/effect models and plays the fall SE with a vibration. */
void fn_1_7458(OMOBJ *obj)
{
    s32 i;
    s32 j;
    s32 k;
    s32 l;
    f32 t;

    if (lbl_1_bss_34[0] == 0) {
        fn_1_3E4();
        Hu3DModelPosGet(lbl_1_bss_77C, &lbl_1_bss_3E8);
    }
    for (l = 0; l < 3; l++) {
        Hu3DModelPosSet(lbl_1_bss_762[l], (f32)lbl_1_bss_30, 0.0f, 0.0f);
        lbl_1_bss_30++;
    }
    MgActorExec();
    if (lbl_1_bss_4 == 1) {
        if (lbl_1_bss_8 == 0) {
            t = Hu3DMotionTimeGet(lbl_1_bss_77C);
            if (lbl_1_bss_668[0] == 1 && lbl_1_bss_10 >= lbl_1_bss_650) {
                if (t < 10.0f) {
                    t += 1.0f;
                } else if (t > 10.0f) {
                    t -= 1.0f;
                }
            } else if ((HuPadBtn[lbl_1_bss_6CC[lbl_1_bss_47C[0]]] & 0x4000) || lbl_1_bss_14 == 1) {
                t += 1.0f;
                if (t > 20.0f) {
                    t = 20.0f;
                }
            } else if ((HuPadBtn[lbl_1_bss_6CC[lbl_1_bss_47C[0]]] & 0x2000) || lbl_1_bss_18 == 1) {
                t -= 1.0f;
                if (t < 0.0f) {
                    t = 0.0f;
                }
            } else if (t < 10.0f) {
                t += 1.0f;
            } else if (t > 10.0f) {
                t -= 1.0f;
            }
            Hu3DMotionTimeSet(lbl_1_bss_77C, t);
            Hu3DMotionTimeSet(lbl_1_bss_6DC, t);
            for (k = 0; k < 4; k++) {
                if (lbl_1_bss_668[k] == 0) {
                    if (k == 1) {
                        fn_1_8F18();
                    } else if (k == 2) {
                        fn_1_9974();
                    } else if (k == 3) {
                        fn_1_A3B8();
                    }
                }
            }
            if (lbl_1_bss_788[0]->colMesh != 0) {
                MgPlayerAttrSet((MGPLAYER *)lbl_1_bss_788[0], 1);
            }
            if (lbl_1_bss_788[0]->colMesh == 0) {
                MgPlayerAttrReset((MGPLAYER *)lbl_1_bss_788[0], 1);
            }
            if (lbl_1_bss_788[1]->colMesh != 0) {
                MgPlayerAttrSet((MGPLAYER *)lbl_1_bss_788[1], 1);
            }
            if (lbl_1_bss_788[1]->colMesh == 0) {
                MgPlayerAttrReset((MGPLAYER *)lbl_1_bss_788[1], 1);
            }
            if (lbl_1_bss_788[2]->colMesh != 0) {
                MgPlayerAttrSet((MGPLAYER *)lbl_1_bss_788[2], 1);
            }
            if (lbl_1_bss_788[2]->colMesh == 0) {
                MgPlayerAttrReset((MGPLAYER *)lbl_1_bss_788[2], 1);
            }
        }
        if (lbl_1_bss_8 != 2) {
            fn_1_84E4();
        }
        for (i = 0; i < 3; i++) {
            lbl_1_data_20[i] = 0;
            if (630.0 <= sqrtf((lbl_1_bss_3E8.x - lbl_1_bss_788[i]->pos.x) * (lbl_1_bss_3E8.x - lbl_1_bss_788[i]->pos.x)
                + (lbl_1_bss_3E8.z - lbl_1_bss_788[i]->pos.z) * (lbl_1_bss_3E8.z - lbl_1_bss_788[i]->pos.z))) {
                lbl_1_bss_540[i] = lbl_1_bss_788[i]->rotY - 180.0f;
                if (0.0f < lbl_1_bss_788[i]->pos.x) {
                    lbl_1_bss_534[i] = lbl_1_bss_788[i]->pos.x - 20.0;
                } else {
                    lbl_1_bss_534[i] = lbl_1_bss_788[i]->pos.x + 20.0;
                }
                if (0.0f < lbl_1_bss_788[i]->pos.z) {
                    lbl_1_bss_528[i] = lbl_1_bss_788[i]->pos.z - 20.0;
                } else {
                    lbl_1_bss_528[i] = lbl_1_bss_788[i]->pos.z + 20.0;
                }
                lbl_1_bss_51C[i] = lbl_1_bss_788[i]->pos.x;
                lbl_1_bss_510[i] = lbl_1_bss_788[i]->pos.z;
                lbl_1_data_2C[i] = lbl_1_data_8[i];
                if (lbl_1_data_8[i] != 0) {
                    lbl_1_data_20[i] = 1;
                }
            }
            if (160.0 >= sqrtf((lbl_1_bss_3E8.x - lbl_1_bss_788[i]->pos.x) * (lbl_1_bss_3E8.x - lbl_1_bss_788[i]->pos.x)
                + (lbl_1_bss_3E8.z - lbl_1_bss_788[i]->pos.z) * (lbl_1_bss_3E8.z - lbl_1_bss_788[i]->pos.z))) {
                lbl_1_bss_540[i] = lbl_1_bss_788[i]->rotY - 180.0f;
                if (0.0f < lbl_1_bss_788[i]->pos.x) {
                    lbl_1_bss_534[i] = lbl_1_bss_788[i]->pos.x + 20.0;
                } else {
                    lbl_1_bss_534[i] = lbl_1_bss_788[i]->pos.x - 20.0;
                }
                if (0.0f < lbl_1_bss_788[i]->pos.z) {
                    lbl_1_bss_528[i] = lbl_1_bss_788[i]->pos.z + 20.0;
                } else {
                    lbl_1_bss_528[i] = lbl_1_bss_788[i]->pos.z - 20.0;
                }
                lbl_1_bss_51C[i] = lbl_1_bss_788[i]->pos.x;
                lbl_1_bss_510[i] = lbl_1_bss_788[i]->pos.z;
                lbl_1_data_2C[i] = lbl_1_data_8[i];
                if (lbl_1_data_8[i] != 0) {
                    lbl_1_data_20[i] = 1;
                }
            }
        }
        if (lbl_1_bss_8 == 1) {
            if (lbl_1_bss_2C == 1 && lbl_1_bss_24 > 0) {
                for (i = 0; i < 4; i++) {
                    lbl_1_data_16C[i] += 3.0;
                    if (lbl_1_data_16C[i] != 0.0f) {
                        PSMTXRotRad(lbl_1_bss_318[i], 'Z', 0.017453292f * lbl_1_data_16C[i]);
                    } else {
                        PSMTXIdentity(lbl_1_bss_318[i]);
                    }
                    Hu3DModelMtxSet(lbl_1_bss_73A[i], &lbl_1_bss_318[i]);
                }
                lbl_1_bss_24--;
            }
            if (lbl_1_bss_28 == 1 && lbl_1_bss_24 > 0) {
                for (i = 0; i < 4; i++) {
                    lbl_1_data_16C[i] -= 3.0;
                    if (lbl_1_data_16C[i] != 0.0f) {
                        PSMTXRotRad(lbl_1_bss_318[i], 'Z', 0.017453292f * lbl_1_data_16C[i]);
                    } else {
                        PSMTXIdentity(lbl_1_bss_318[i]);
                    }
                    Hu3DModelMtxSet(lbl_1_bss_73A[i], &lbl_1_bss_318[i]);
                }
                lbl_1_bss_24--;
            }
        }
        for (j = 0; j < 3; j++) {
            if (lbl_1_bss_788[j]->pos.y <= -40.0) {
                if (lbl_1_data_17C[j] == 0) {
                    Hu3DModelShadowReset(lbl_1_bss_788[j]->mdlId);
                    CharFXPlay(lbl_1_bss_6D4[j + 1], 0x1FE);
                    lbl_1_data_17C[j] = 1;
                }
                if (lbl_1_data_18C[j] < 60 && lbl_1_bss_668[j + 1] == 0) {
                    omVibrate(lbl_1_bss_47C[j + 1], 20, 7, 3);
                    lbl_1_data_18C[j]++;
                }
            }
        }
    }
}

/* fn_1_228C state. The soloist (slot 0) spins the centre model with buttons or COM; bss_24 counts spin-up frames. */
s32 lbl_1_bss_664;      /* scratch: CPU difficulty of the slot being set up */
s32 lbl_1_bss_654[4];   /* COM: frames of coast after a spin */
s32 lbl_1_bss_640[4];
s32 lbl_1_bss_624[4];   /* COM: random spin length scale */
s32 lbl_1_bss_620;
s32 lbl_1_bss_60C[4];
s32 lbl_1_bss_4A8[4];   /* COM: decision period in frames */
s32 lbl_1_bss_498[4];
s32 lbl_1_bss_634[3];
s32 lbl_1_bss_74[4];    /* compass sector chosen by fn_1_C524 */
f32 lbl_1_bss_64[4];
s32 lbl_1_bss_58;
s32 lbl_1_bss_54;
f32 lbl_1_bss_44;       /* spin speed, backward (<= 0) */
f32 lbl_1_bss_40;       /* spin speed, forward (>= 0) */
s32 lbl_1_bss_1C[2];
s32 lbl_1_bss_4C;       /* index of the object currently highest, used by the soloist COM */
Vec lbl_1_bss_46C;
s32 lbl_1_data_60 = -1;
s32 lbl_1_data_540[4] = { -1, -1, -1, -1 };
s32 lbl_1_data_98[3];
s32 lbl_1_data_A4[3];
s32 lbl_1_data_B0[3];
s32 lbl_1_data_BC[3];
s32 lbl_1_data_C8[3];
s32 lbl_1_data_D4[3];
s32 lbl_1_data_E0[3];
s32 lbl_1_data_EC[3];
s32 lbl_1_data_F8[3] = { -1, -1, -1 };

#define M733_ROT_ALL() \
    Hu3DModelRotSet(lbl_1_bss_748[0], lbl_1_bss_46C.x, lbl_1_bss_46C.y, lbl_1_bss_46C.z); \
    Hu3DModelRotSet(lbl_1_bss_746, lbl_1_bss_46C.x, lbl_1_bss_46C.y, lbl_1_bss_46C.z); \
    Hu3DModelRotSet(lbl_1_bss_6E0, lbl_1_bss_46C.x, lbl_1_bss_46C.y, lbl_1_bss_46C.z); \
    Hu3DModelRotSet(lbl_1_bss_6E2, lbl_1_bss_46C.x, lbl_1_bss_46C.y, lbl_1_bss_46C.z); \
    Hu3DModelRotSet(lbl_1_bss_6FE, lbl_1_bss_46C.x, lbl_1_bss_46C.y, lbl_1_bss_46C.z); \
    Hu3DModelRotSet(lbl_1_bss_84, lbl_1_bss_46C.x, lbl_1_bss_46C.y, lbl_1_bss_46C.z)

/* Tilt the 4 disc models: data_16C is the tilt in degrees, applied as a Z rotation matrix. */
#define M733_TILT(op) \
    for (i = 0; i < 4; i++) { \
        lbl_1_data_16C[i] op 3.0; \
        if (0.0f != lbl_1_data_16C[i]) { \
            PSMTXRotRad(lbl_1_bss_318[i], 'Z', 0.017453292f * lbl_1_data_16C[i]); \
        } else { \
            PSMTXIdentity(lbl_1_bss_318[i]); \
        } \
        Hu3DModelMtxSet(lbl_1_bss_73A[i], &lbl_1_bss_318[i]); \
    }

#define M733_SPIN_DISCS() \
    for (i = 0; i < 4; i++) { \
        Hu3DModelRotSet(lbl_1_bss_73A[i], 0.0f, lbl_1_data_15C[i], 0.0f); \
    }

#define M733_DIFF_SETUP(i) \
    lbl_1_bss_664 = GwPlayerConf[i].dif; \
    if (lbl_1_bss_664 == 0) { \
        lbl_1_bss_654[i] = 120; \
        lbl_1_bss_640[i] = 10; \
        lbl_1_bss_624[i] = 4; \
        lbl_1_bss_60C[i] = 75; \
        lbl_1_bss_4A8[i] = 30; \
        lbl_1_bss_498[i] = 40; \
    } else if (lbl_1_bss_664 == 1) { \
        lbl_1_bss_654[i] = 90; \
        lbl_1_bss_640[i] = 10; \
        lbl_1_bss_624[i] = 4; \
        lbl_1_bss_60C[i] = 75; \
        lbl_1_bss_4A8[i] = 25; \
        lbl_1_bss_498[i] = 50; \
    } else if (lbl_1_bss_664 == 2) { \
        lbl_1_bss_654[i] = 45; \
        lbl_1_bss_640[i] = 7; \
        lbl_1_bss_624[i] = 5; \
        lbl_1_bss_60C[i] = 60; \
        lbl_1_bss_4A8[i] = 20; \
        lbl_1_bss_498[i] = 60; \
    } else if (lbl_1_bss_664 == 3) { \
        lbl_1_bss_654[i] = 30; \
        lbl_1_bss_640[i] = 3; \
        lbl_1_bss_624[i] = 6; \
        lbl_1_bss_60C[i] = 30; \
        lbl_1_bss_4A8[i] = 14; \
        lbl_1_bss_498[i] = 70; \
    }

/* Coast/boost bookkeeping shared by the two COM spin branches. */
#define M733_COM_FINISH(dir, flag) \
    if (lbl_1_bss_10 >= 180) { \
        for (k = 0; k < 4; k++) { \
            lbl_1_bss_498[k] += 20; \
        } \
    } else if (frame < 180 && lbl_1_bss_10 >= 120) { \
        for (k = 0; k < 4; k++) { \
            lbl_1_bss_498[k] += 10; \
        } \
    } \
    flag = 0; \
    lbl_1_bss_10 = 0; \
    lbl_1_data_60 = -1; \
    lbl_1_bss_650 = 0;

#define M733_COM_PENALTY() \
    if (lbl_1_bss_10 == 120) { \
        for (k = 0; k < 4; k++) { \
            lbl_1_bss_498[k] -= 10; \
        } \
    } else if (lbl_1_bss_10 == 180) { \
        for (k = 0; k < 4; k++) { \
            lbl_1_bss_498[k] -= 10; \
        } \
    }

#define M733_COM_NODE_CHECK(nodeA, nodeB) \
    if (lbl_1_bss_48C[lbl_1_bss_4C] == nodeA || lbl_1_bss_48C[lbl_1_bss_4C] == nodeB) { \
        Hu3DModelObjPosGet(lbl_1_bss_84, lbl_1_data_4B8[lbl_1_bss_48C[lbl_1_bss_4C]], &nodePos); \
        if (lbl_1_bss_10 > 30) { \
            if (100.0 >= fabs(nodePos.x - M733_OBJ_POS(lbl_1_bss_788[lbl_1_bss_4C])->x)) { \
                if (100.0 >= fabs(nodePos.z - M733_OBJ_POS(lbl_1_bss_788[lbl_1_bss_4C])->z)) { \
                    lbl_1_bss_10 += lbl_1_bss_650; \
                    lbl_1_data_60 = 0; \
                } \
            } \
        } \
    }

#define M733_COM_PICK_LENGTH() \
    if (lbl_1_bss_10 == 0) { \
        while (lbl_1_bss_650 == 0) { \
            lbl_1_bss_650 = frandmod(lbl_1_bss_624[lbl_1_bss_68C[0]]) * 60; \
            lbl_1_bss_620 = frandmod(10); \
        } \
        lbl_1_bss_10++; \
    }

#define M733_COM_STICK(slot, row, sx, sy, dir) \
    case slot: \
        row[n - 1] = 0; \
        lbl_1_bss_4C8[n - 1] = sx; \
        lbl_1_bss_4BC[n - 1] = sy; \
        lbl_1_data_70[n - 1] = 1; \
        lbl_1_data_F8[n - 1] = dir; \
        zero[n - 1] = 0; \
        break;

/* MAIN mode: spin control of the centre model (soloist) and COM control of team members. */
void fn_1_228C(s16 mode, s16 frame)
{
    s32 zero[3] = { 0, 0, 0 };
    char *nullNames[14] = { "mg733-null1", "mg733-null2", "mg733-null3", "mg733-null4", "mg733-null5",
        "mg733-null6", "mg733-null7", "mg733-null8", "mg733-null9", "mg733-null10", "mg733-null11",
        "mg733-null12", "mg733-null13", "mg733-null14" };
    Vec nodePos;
    Vec targetPos;
    Vec objPos;
    s16 trig;
    s32 i;
    s32 n;
    s32 k;
    s32 r;

    lbl_1_bss_4 = 1;
    if (frame == 0) {
        MgTimerModeOnSet(lbl_1_bss_7A8, 0);
        Hu3DModelAttrSet(lbl_1_bss_6E2, 1);
        for (i = 0; i < 3; i++) {
            Hu3DModelAttrSet(lbl_1_bss_75C[i], 1);
            Hu3DModelAttrSet(lbl_1_bss_6F0[i], 1);
            Hu3DModelHookReset(lbl_1_bss_6F0[i]);
        }
        for (i = 0; i < 4; i++) {
            if (GwPlayerConf[lbl_1_bss_47C[i]].iscom != 0) {
                lbl_1_bss_668[i] = 1;
                M733_DIFF_SETUP(i)
            } else {
                lbl_1_bss_668[i] = 0;
                M733_DIFF_SETUP(i)
            }
        }
        for (i = 1; i < 4; i++) {
            lbl_1_data_540[i] = fn_1_C3EC(i);
        }
    }
    Hu3DModelRotGet(lbl_1_bss_748[0], &lbl_1_bss_46C);

    /* Soloist on a pad: button 0x4000 spins forward. */
    if (lbl_1_bss_668[0] == 0 && lbl_1_bss_28 == 0 && (HuPadBtn[lbl_1_bss_6CC[lbl_1_bss_47C[0]]] & 0x4000)) {
        if (lbl_1_bss_24 < 30) {
            if (lbl_1_bss_54 == 0 && lbl_1_bss_8 == 0) {
                HuAudFXPlay(0x5FB);
                lbl_1_bss_54 = 1;
            }
            M733_TILT(-=)
            lbl_1_bss_24++;
            lbl_1_bss_2C = 1;
        }
    } else if (lbl_1_bss_668[0] == 0) {
        if (lbl_1_bss_54 == 1) {
            HuAudFXStop(0x5FB);
            lbl_1_bss_54 = 0;
        }
        lbl_1_bss_46C.y += lbl_1_bss_40;
        for (i = 0; i < 4; i++) {
            lbl_1_data_15C[i] += lbl_1_bss_40;
        }
        if (lbl_1_bss_40 > 0.0) {
            lbl_1_bss_40 -= 0.02;
        }
        M733_ROT_ALL();
        M733_SPIN_DISCS()
        if (lbl_1_bss_2C == 1 && lbl_1_bss_24 > 0) {
            M733_TILT(+=)
            lbl_1_bss_24--;
        } else {
            lbl_1_bss_2C = 0;
        }
    }

    /* Soloist on a pad: button 0x4000 with the left trigger sets the forward spin speed. */
    if (lbl_1_bss_668[0] == 0 && lbl_1_bss_28 == 0 && 0.0 == lbl_1_bss_44
        && (HuPadBtn[lbl_1_bss_6CC[lbl_1_bss_47C[0]]] & 0x4000)) {
        trig = HuPadTrigR[lbl_1_bss_6CC[lbl_1_bss_47C[0]]];
        lbl_1_bss_46C.y += lbl_1_bss_40;
        for (i = 0; i < 4; i++) {
            lbl_1_data_15C[i] += lbl_1_bss_40;
        }
        if (lbl_1_bss_24 >= 10) {
            if (HuPadTrigL[lbl_1_bss_6CC[lbl_1_bss_47C[0]]] > 100
                && HuPadTrigL[lbl_1_bss_6CC[lbl_1_bss_47C[0]]] <= 0x95) {
                if (lbl_1_bss_40 <= 0.6f) {
                    lbl_1_bss_40 += 0.02;
                } else if (lbl_1_bss_40 >= 0.6f) {
                    lbl_1_bss_40 -= 0.02;
                }
            } else if (HuPadTrigL[lbl_1_bss_6CC[lbl_1_bss_47C[0]]] > 0x95) {
                if (lbl_1_bss_40 <= 0.6750000268220901) {
                    lbl_1_bss_40 += 0.02;
                }
            }
            if (lbl_1_bss_46C.y < 90.0f) {
                lbl_1_bss_1C[0]++;
            }
            M733_ROT_ALL();
            for (i = 0; i < 4; i++) {
                Hu3DModelAttrSet(lbl_1_bss_76A[i], 0x40000001);
                Hu3DModelRotSet(lbl_1_bss_73A[i], 0.0f, lbl_1_data_15C[i], 0.0f);
            }
        }
    }

    /* Soloist on a pad: button 0x2000 spins backward. */
    if (lbl_1_bss_668[0] == 0 && lbl_1_bss_2C == 0 && (HuPadBtn[lbl_1_bss_6CC[lbl_1_bss_47C[0]]] & 0x2000)) {
        if (lbl_1_bss_24 < 30) {
            if (lbl_1_bss_58 == 0 && lbl_1_bss_8 == 0) {
                HuAudFXPlay(0x5FB);
                lbl_1_bss_58 = 1;
            }
            M733_TILT(+=)
            lbl_1_bss_24++;
            lbl_1_bss_28 = 1;
        }
    } else if (lbl_1_bss_668[0] == 0) {
        lbl_1_bss_46C.y += lbl_1_bss_44;
        if (lbl_1_bss_58 == 1) {
            HuAudFXStop(0x5FB);
            lbl_1_bss_58 = 0;
        }
        for (i = 0; i < 4; i++) {
            lbl_1_data_15C[i] += lbl_1_bss_44;
        }
        if (lbl_1_bss_44 < 0.0) {
            lbl_1_bss_44 += 0.02;
        }
        M733_ROT_ALL();
        M733_SPIN_DISCS()
        if (lbl_1_bss_28 == 1 && lbl_1_bss_24 > 0) {
            M733_TILT(-=)
            lbl_1_bss_24--;
        } else {
            lbl_1_bss_28 = 0;
        }
    }

    /* Soloist on a pad: button 0x2000 with the right trigger sets the backward spin speed. */
    if (lbl_1_bss_668[0] == 0 && lbl_1_bss_2C == 0 && 0.0 == lbl_1_bss_40
        && (HuPadBtn[lbl_1_bss_6CC[lbl_1_bss_47C[0]]] & 0x2000)) {
        lbl_1_bss_46C.y += lbl_1_bss_44;
        for (i = 0; i < 4; i++) {
            lbl_1_data_15C[i] += lbl_1_bss_44;
        }
        if (lbl_1_bss_24 >= 10) {
            if (HuPadTrigR[lbl_1_bss_6CC[lbl_1_bss_47C[0]]] > 100
                && HuPadTrigR[lbl_1_bss_6CC[lbl_1_bss_47C[0]]] <= 0x95) {
                if (lbl_1_bss_44 >= -0.6f) {
                    lbl_1_bss_44 -= 0.02;
                } else if (lbl_1_bss_44 <= -0.6f) {
                    lbl_1_bss_44 += 0.02;
                }
            } else if (HuPadTrigR[lbl_1_bss_6CC[lbl_1_bss_47C[0]]] > 0x95) {
                if (lbl_1_bss_44 >= -0.6750000268220901) {
                    lbl_1_bss_44 -= 0.02;
                }
            }
            M733_ROT_ALL();
            M733_SPIN_DISCS()
        }
    }

    /* Soloist COM: pick a spin direction. */
    if (lbl_1_bss_668[0] == 1 && lbl_1_bss_14 == 0 && lbl_1_bss_18 == 0) {
        r = frandmod(10);
        if (lbl_1_bss_14 == 0 && lbl_1_bss_18 == 0) {
            if (r >= 7) {
                lbl_1_bss_14 = 1;
            } else if (r < 7) {
                lbl_1_bss_18 = 1;
            }
        }
    }

    if (lbl_1_bss_668[0] == 1 && lbl_1_bss_28 == 0 && 0.0 == lbl_1_bss_44 && lbl_1_bss_14 == 1) {
        /* Soloist COM: spin forward. */
        M733_COM_PICK_LENGTH()
        if (lbl_1_bss_10 < lbl_1_bss_650) {
            lbl_1_bss_46C.y += lbl_1_bss_40;
            for (i = 0; i < 4; i++) {
                lbl_1_data_15C[i] += lbl_1_bss_40;
            }
            if (lbl_1_bss_24 < 30) {
                if (lbl_1_bss_54 == 0 && lbl_1_bss_8 == 0) {
                    HuAudFXPlay(0x5FB);
                    lbl_1_bss_54 = 1;
                }
                M733_TILT(-=)
                lbl_1_bss_24++;
                lbl_1_bss_2C = 1;
            }
            if (lbl_1_bss_24 >= 10) {
                if (lbl_1_bss_40 <= 0.6750000268220901) {
                    lbl_1_bss_40 += 0.02;
                    lbl_1_data_60 = 0;
                }
                M733_ROT_ALL();
                M733_SPIN_DISCS()
                lbl_1_bss_10++;
            }
            M733_COM_PENALTY()
            M733_COM_NODE_CHECK(0x20, 0x21)
        } else {
            if (lbl_1_bss_54 == 1) {
                HuAudFXStop(0x5FB);
                lbl_1_bss_54 = 0;
            }
            lbl_1_bss_46C.y += lbl_1_bss_40;
            for (i = 0; i < 4; i++) {
                lbl_1_data_15C[i] += lbl_1_bss_40;
            }
            if (lbl_1_bss_40 > 0.0) {
                lbl_1_bss_40 -= 0.02;
            }
            M733_ROT_ALL();
            M733_SPIN_DISCS()
            if (lbl_1_data_60 >= 0 && lbl_1_data_60 < lbl_1_bss_654[lbl_1_bss_68C[0]]) {
                lbl_1_data_60++;
            } else if (0.0f == lbl_1_bss_40 && lbl_1_data_60 >= lbl_1_bss_654[lbl_1_bss_68C[0]]) {
                M733_COM_FINISH(fwd, lbl_1_bss_14)
            }
            if (lbl_1_bss_24 > 0 && lbl_1_bss_2C == 1) {
                M733_TILT(+=)
                lbl_1_bss_24--;
            } else {
                lbl_1_bss_2C = 0;
            }
        }
    } else if (lbl_1_bss_668[0] == 1 && 0.0 == lbl_1_bss_40 && lbl_1_bss_2C == 0 && lbl_1_bss_18 == 1) {
        /* Soloist COM: spin backward. */
        M733_COM_PICK_LENGTH()
        if (lbl_1_bss_10 < lbl_1_bss_650) {
            lbl_1_bss_46C.y += lbl_1_bss_44;
            for (i = 0; i < 4; i++) {
                lbl_1_data_15C[i] += lbl_1_bss_44;
            }
            if (lbl_1_bss_24 < 30) {
                if (lbl_1_bss_58 == 0 && lbl_1_bss_8 == 0) {
                    HuAudFXPlay(0x5FB);
                    lbl_1_bss_58 = 1;
                }
                M733_TILT(+=)
                lbl_1_bss_24++;
                lbl_1_bss_28 = 1;
            }
            if (lbl_1_bss_24 >= 10) {
                if (lbl_1_bss_44 >= -0.6750000268220901) {
                    lbl_1_bss_44 -= 0.02;
                    lbl_1_data_60 = 0;
                }
                M733_ROT_ALL();
                M733_SPIN_DISCS()
                lbl_1_bss_10++;
            }
            M733_COM_PENALTY()
            M733_COM_NODE_CHECK(0xF, 0x10)
        } else {
            if (lbl_1_bss_58 == 1) {
                HuAudFXStop(0x5FB);
                lbl_1_bss_58 = 0;
            }
            lbl_1_bss_46C.y += lbl_1_bss_44;
            for (i = 0; i < 4; i++) {
                lbl_1_data_15C[i] += lbl_1_bss_44;
            }
            if (lbl_1_bss_44 < 0.0) {
                lbl_1_bss_44 += 0.02;
            }
            M733_ROT_ALL();
            M733_SPIN_DISCS()
            if (lbl_1_data_60 >= 0 && lbl_1_data_60 < lbl_1_bss_654[lbl_1_bss_68C[0]]) {
                lbl_1_data_60++;
            } else if (0.0f == lbl_1_bss_44 && lbl_1_data_60 >= lbl_1_bss_654[lbl_1_bss_68C[0]]) {
                M733_COM_FINISH(back, lbl_1_bss_18)
            }
            if (lbl_1_bss_24 > 0 && lbl_1_bss_28 == 1) {
                M733_TILT(-=)
                lbl_1_bss_24--;
            } else {
                lbl_1_bss_28 = 0;
            }
        }
    }
    if (lbl_1_bss_40 < 0.0) {
        lbl_1_bss_40 = 0.0f;
    }
    if (lbl_1_bss_44 > 0.0) {
        lbl_1_bss_44 = 0.0f;
    }

    /* Team members: COM input, then run the per-object move function. */
    for (n = 1; n < 4; n++) {
        if (lbl_1_bss_668[n] == 1) {
            if (frame % lbl_1_bss_4A8[n] == 0) {
                lbl_1_bss_74[n] = lbl_1_bss_634[n - 1] = fn_1_C524(n, &lbl_1_data_540[n], &lbl_1_bss_64[n]);
            }
            lbl_1_data_8C[n - 1] = 0;
            lbl_1_bss_5AC[n - 1][lbl_1_bss_634[n - 1]] = 0;
            if (frandmod(100) < lbl_1_bss_4A8[n]) {
                lbl_1_bss_61C = frandmod(7);
            } else {
                lbl_1_bss_61C = lbl_1_bss_74[n];
            }
            if (lbl_1_bss_64[n] > 20.0f) {
                f32 big = 10.0f;
                f32 small = 6.0f;

                switch (lbl_1_bss_74[n]) {
                    M733_COM_STICK(0, lbl_1_data_98, -big, 0.0f, 0)
                    M733_COM_STICK(1, lbl_1_data_A4, big, 0.0f, 1)
                    M733_COM_STICK(2, lbl_1_data_B0, 0.0f, big, 2)
                    M733_COM_STICK(3, lbl_1_data_BC, 0.0f, -big, 3)
                    M733_COM_STICK(4, lbl_1_data_EC, small, -small, 4)
                    M733_COM_STICK(5, lbl_1_data_D4, small, small, 5)
                    M733_COM_STICK(6, lbl_1_data_E0, -small, -small, 6)
                    M733_COM_STICK(7, lbl_1_data_C8, -small, small, 7)
                }
            }
            if (n - 1 == 0) {
                fn_1_8F18();
            }
            if (n - 1 == 1) {
                fn_1_9974();
            }
            if (n - 1 == 2) {
                fn_1_A3B8();
            }
            objPos = *M733_OBJ_POS(lbl_1_bss_788[n - 1]);
            if (lbl_1_data_540[n] != -1) {
                Hu3DModelObjPosGet(lbl_1_bss_84, lbl_1_data_4B8[lbl_1_data_540[n]], &targetPos);
            }
        }
    }

    if (lbl_1_bss_788[0]->pos.y < -40.0 && lbl_1_bss_788[1]->pos.y < -40.0 && lbl_1_bss_788[2]->pos.y < -40.0) {
        lbl_1_bss_6BC[0] = 1;
        lbl_1_bss_44 = 0.0f;
        lbl_1_bss_40 = 0.0f;
        MgSeqModeNext();
        lbl_1_bss_8 = 1;
        Hu3DModelAttrReset(lbl_1_bss_77C, 0x40000001);
        Hu3DModelAttrSet(lbl_1_bss_77C, 0x40000002);
    }
    if (lbl_1_bss_788[0]->pos.y > 0.0) {
        lbl_1_bss_4C = 0;
    } else if (lbl_1_bss_788[1]->pos.y > 0.0) {
        lbl_1_bss_4C = 1;
    } else if (lbl_1_bss_788[2]->pos.y > 0.0) {
        lbl_1_bss_4C = 2;
    }
    if (MgTimerDoneCheck(lbl_1_bss_7A8) == 1) {
        MgSeqModeNext();
    }
}

/* Mode PREWIN: frame 0 wipe out, frame 60 set up the result scene (camera, banner, arrangement of the three hoping
 * objects with their hook models) depending on who won (bss_6BC[0]: 0 team of 3 wins, else the soloist wins),
 * frame 100 wipe in (plus the three cheer SEs if the soloist won), frame 180 next mode. */
void fn_1_63E4(s16 mode, s16 frame)
{
    Vec camPos;
    Vec camTarget;
    Vec d;
    Vec soloPos[3];
    Vec teamPos[3];
    s16 chars[3];
    s32 i;

    if (frame == 0) {
        WipeCreate(2, 0, 60);
    } else if (frame == 60) {
        lbl_1_bss_8 = 2;
        CharMotionSet(lbl_1_bss_6D4[0], lbl_1_bss_708[0][5]);
        Hu3DModelAttrReset(lbl_1_bss_6DE, 1);
        Hu3DCameraMotionOff(lbl_1_bss_6E4[0]);
        if (lbl_1_bss_6BC[0] == 0) {
            camPos.x = 0.0f;
            camPos.y = 669.0f;
            camPos.z = 1156.0f;
            camTarget.x = 0.0f;
            camTarget.y = -118.0f;
            camTarget.z = 102.0f;
            Center.x = 0.0f;
            Center.y = -118.0f;
            Center.z = 102.0f;
            PSVECSubtract(&camPos, &camTarget, &d);
            CZoom = sqrtf(d.z * d.z + (d.x * d.x + d.y * d.y));
            CRot.x = 180.0 * (atan2(-d.y, sqrtf(d.x * d.x + d.z * d.z)) / 3.141592653589793);
            CRot.y = 180.0 * (atan2(d.x, d.z) / 3.141592653589793);
            teamPos[0].x = -200.0f;
            teamPos[0].y = 0.0f;
            teamPos[0].z = 350.0f;
            teamPos[1].x = 0.0f;
            teamPos[1].y = 0.0f;
            teamPos[1].z = 400.0f;
            teamPos[2].x = 200.0f;
            teamPos[2].y = 0.0f;
            teamPos[2].z = 350.0f;
            Hu3DModelPosSet(lbl_1_bss_77C, 0.0f, 50.0f, -40.0f);
            for (i = 0; i < 3; i++) {
                Hu3DModelHookReset(lbl_1_bss_788[i]->mdlId);
                Hu3DModelAttrSet(lbl_1_bss_788[i]->mdlId, 1);
                Hu3DModelPosSetV(lbl_1_bss_776[i], &teamPos[i]);
                CharMotionSet(lbl_1_bss_6D4[i + 1], lbl_1_bss_708[i + 1][5]);
            }
            for (i = 0; i < 4; i++) {
                PSMTXRotRad(lbl_1_bss_318[i], 'Z', 0.0f);
                Hu3DModelMtxSet(lbl_1_bss_73A[i], &lbl_1_bss_318[i]);
            }
            Hu3DCameraMotionStart(lbl_1_bss_6E4[2], 1);
        } else {
            camPos.x = 0.0f;
            camPos.y = 412.0f;
            camPos.z = 849.0f;
            camTarget.x = 0.0f;
            camTarget.y = 281.0f;
            camTarget.z = 102.0f;
            Center.x = 0.0f;
            Center.y = 281.0f;
            Center.z = 102.0f;
            PSVECSubtract(&camPos, &camTarget, &d);
            CZoom = sqrtf(d.z * d.z + (d.x * d.x + d.y * d.y));
            CRot.x = 180.0 * (atan2(-d.y, sqrtf(d.x * d.x + d.z * d.z)) / 3.141592653589793);
            CRot.y = 180.0 * (atan2(d.x, d.z) / 3.141592653589793);
            soloPos[0].x = -350.0f;
            soloPos[0].y = 0.0f;
            soloPos[0].z = -500.0f;
            soloPos[1].x = 0.0f;
            soloPos[1].y = 0.0f;
            soloPos[1].z = -500.0f;
            soloPos[2].x = 350.0f;
            soloPos[2].y = 0.0f;
            soloPos[2].z = -500.0f;
            Hu3DModelPosSet(lbl_1_bss_77C, 0.0f, 50.0f, -40.0f);
            for (i = 0; i < 3; i++) {
                Hu3DModelHookReset(lbl_1_bss_788[i]->mdlId);
                chars[i] = GwPlayerConf[lbl_1_bss_6AC[i + 1]].charNo;
                Hu3DModelHookSet(lbl_1_bss_75C[i], lbl_1_data_250[1], lbl_1_bss_776[i]);
                Hu3DModelAttrReset(lbl_1_bss_75C[i], 1);
                Hu3DModelPosSetV(lbl_1_bss_75C[i], &soloPos[i]);
                CharMotionShiftSet(lbl_1_bss_6D4[i + 1], lbl_1_bss_708[i + 1][2], 0.0f, 8.0f, 0x40000001);
                Hu3DModelHookSet(lbl_1_bss_6F0[i + 3], lbl_1_data_21C[3], lbl_1_bss_75C[i]);
                Hu3DModelLayerSet(lbl_1_bss_6F0[i + 3], 5);
                Hu3DMotionTimeSet(lbl_1_bss_6F0[i + 3], 10.0f * (3 - i));
                Hu3DModelAttrReset(lbl_1_bss_6F0[i + 3], 1);
                Hu3DModelAttrReset(lbl_1_bss_6F0[i + 3], 0x40000002);
                Hu3DModelShadowSet(lbl_1_bss_6F0[i + 3]);
            }
            for (i = 0; i < 4; i++) {
                PSMTXRotRad(lbl_1_bss_318[i], 'Z', 0.0f);
                Hu3DModelMtxSet(lbl_1_bss_73A[i], &lbl_1_bss_318[i]);
            }
            Hu3DCameraMotionStart(lbl_1_bss_6E4[1], 1);
        }
    } else if (frame == 100) {
        WipeCreate(1, 5, 60);
        if (lbl_1_bss_6BC[0] == 1) {
            HuAudFXPlay(0x5FC);
            HuAudFXPlay(0x5FD);
            HuAudFXPlay(0x5FE);
        }
    } else if (frame == 180) {
        MgSeqModeNext();
    }
    MgSeqModeChangeOff();
}

#define M733_D2R(a) (3.141592653589793 * (a) / 180.0)

/* Debug/orbit camera object: place camera 1 from the orbit globals (Center/CRot/CZoom), rolling the up vector
 * around the view axis by CRot.z. A zero view direction is replaced by +z. */
void fn_1_B900(OMOBJ *obj)
{
    f32 rz;
    f32 rx;
    f32 ry;
    Vec pos;
    Vec target;
    Vec up;
    Vec up0;
    Vec dir;

    rx = CRot.x;
    ry = CRot.y;
    rz = CRot.z;

    pos.x = Center.x + CZoom * (sin(M733_D2R(ry)) * cos(M733_D2R(rx)));
    pos.y = Center.y + CZoom * -sin(M733_D2R(rx));
    pos.z = Center.z + CZoom * (cos(M733_D2R(ry)) * cos(M733_D2R(rx)));
    target.x = Center.x;
    target.y = Center.y;
    target.z = Center.z;
    up0.x = sin(M733_D2R(ry)) * sin(M733_D2R(rx));
    up0.y = cos(M733_D2R(rx));
    up0.z = cos(M733_D2R(ry)) * sin(M733_D2R(rx));
    PSVECSubtract(&pos, &target, &dir);
    if (0.0 == dir.x && 0.0 == dir.y && 0.0 == dir.z) {
        dir.z = 1.0f;
    }
    PSVECNormalize(&dir, &dir);
    up.x = up0.x * (dir.x * dir.x + (1.0f - dir.x * dir.x) * cos(M733_D2R(rz)))
        + up0.y * ((dir.x * dir.y) * (1.0 - cos(M733_D2R(rz))) - dir.z * sin(M733_D2R(rz)))
        + up0.z * ((dir.x * dir.z) * (1.0 - cos(M733_D2R(rz))) + dir.y * sin(M733_D2R(rz)));
    up.y = up0.y * (dir.y * dir.y + (1.0f - dir.y * dir.y) * cos(M733_D2R(rz)))
        + up0.x * ((dir.x * dir.y) * (1.0 - cos(M733_D2R(rz))) + dir.z * sin(M733_D2R(rz)))
        + up0.z * ((dir.y * dir.z) * (1.0 - cos(M733_D2R(rz))) - dir.x * sin(M733_D2R(rz)));
    up.z = up0.z * (dir.z * dir.z + (1.0f - dir.z * dir.z) * cos(M733_D2R(rz)))
        + (up0.x * ((dir.x * dir.z) * (1.0 - cos(M733_D2R(rz))) - dir.y * sin(M733_D2R(rz)))
            + up0.y * ((dir.y * dir.z) * (1.0 - cos(M733_D2R(rz))) + dir.x * sin(M733_D2R(rz))));
    PSVECNormalize(&up, &up);
    Hu3DCameraPosSet(1, pos.x, pos.y, pos.z, up.x, up.y, up.z, target.x, target.y, target.z);
}
