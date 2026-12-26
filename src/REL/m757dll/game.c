#include "dolphin.h"
#include "dolphin/math.h" /* non-static sqrtf consts: this TU emits no _half/_three statics, main.c owns them */
#include "game/audio.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgactor.h"
#include "game/mgseq.h"
#include "game/mgtimer.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/process.h"
#include "game/wipe.h"
#include "REL/m757dll.h"

/* Data */
M757CAMPRESET lbl_1_data_28[3] = {
    { { 0.0f, 1215.0f, 1583.0f }, { 0.0f, 86.0f, -59.0f } },
    { { 0.0f, 762.0f, 2264.0f }, { 0.0f, 109.0f, -58.0f } },
    { { 0.0f, 489.0f, 1295.0f }, { 0.0f, 109.0f, -58.0f } },
};
s32 lbl_1_data_70[6] = { 0xB00000, 0xB00028, 0xB0001B, 0xB00022, 0xB00006, 0xB00007 };
Vec lbl_1_data_88[9] = {
    { -300.0f, 0.0f, -300.0f },
    { 0.0f, 0.0f, -300.0f },
    { 300.0f, 0.0f, -300.0f },
    { -300.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
    { 300.0f, 0.0f, 0.0f },
    { -300.0f, 0.0f, 300.0f },
    { 0.0f, 0.0f, 300.0f },
    { 300.0f, 0.0f, 300.0f },
};

/* Bss, declared in reverse so it is emitted in address order. */
HUPROCESS *lbl_1_bss_474;
MGTIMER *lbl_1_bss_470;
static s16 gap_05_0000046E_bss;
s16 lbl_1_bss_46C;
Vec lbl_1_bss_460;
Vec lbl_1_bss_454;
GXColor lbl_1_bss_450;
s32 lbl_1_bss_444[3];
OMCAMERAVIEW lbl_1_bss_428;
static s16 gap_05_00000426_bss;
s16 lbl_1_bss_424;
s16 lbl_1_bss_422;
s16 lbl_1_bss_420;
s16 lbl_1_bss_41E;
s16 lbl_1_bss_41C;
s16 lbl_1_bss_41A;
s16 lbl_1_bss_416[2];
s16 lbl_1_bss_414;
M757PLAYER lbl_1_bss_204[4];
M757COM lbl_1_bss_144[4];
M757TILE lbl_1_bss_24[9];
s32 lbl_1_bss_20;
s32 lbl_1_bss_1C;
s32 lbl_1_bss_18;
s32 lbl_1_bss_14;
s32 lbl_1_bss_10;
s32 lbl_1_bss_C;
s32 lbl_1_bss_8;

const GXColor lbl_1_rodata_60 = { 0xFF, 0xFF, 0xFF, 0x00 };
const Vec lbl_1_rodata_64 = { 0.8f, 0.8f, 0.8f };

/* Mode 1: players walk and jump to their start tiles. */
void fn_1_5AC(void)
{
    Vec pos2;
    Vec pos;
    Vec target;
    Vec diff;
    Vec *src;
    s32 i;

    if (lbl_1_bss_1C == 0) {
        lbl_1_bss_8 = HuAudFXPlay(0x6A9);
    }
    lbl_1_bss_1C = lbl_1_bss_1C + 1;
    if (lbl_1_bss_20 == 0) {
        fn_1_4C54();
    }
    if (lbl_1_bss_1C > 0x5A) {
        for (i = 0; i < 4; i++) {
            if (lbl_1_bss_10 == 0) {
                MgPlayerComStkOn(lbl_1_bss_204[i].mg);
                if (i == 0) {
                    src = &lbl_1_data_88[0];
                } else {
                    src = (i == 1) ? &lbl_1_data_88[2] : (i == 2) ? &lbl_1_data_88[6] : &lbl_1_data_88[8];
                }
                target = *src;
                target.x = target.x + ((i % 2 != 0) ? 300.0f : -300.0f);
                target.y += 300.0f;
                if (MgActorVecChase(lbl_1_bss_204[i].mg, &target, 10.0f, 30.0f)) {
                    if (i == 3) {
                        lbl_1_bss_10++;
                    }
                }
            } else {
                MgPlayerAttrSet(lbl_1_bss_204[i].mg, 1);
                if (lbl_1_bss_10 == 1) {
                    MgPlayerAttrReset(lbl_1_bss_204[i].mg, 1);
                    MgPlayerPadSet(lbl_1_bss_204[i].mg, 0, 0, 0x100, 0x100);
                    if (i == 3) {
                        if ((lbl_1_bss_204[i].mg->actor->colGroundAttr & 0x407F) == 0) {
                            lbl_1_bss_10++;
                        }
                    }
                } else if (lbl_1_bss_10 == 2) {
                    if ((lbl_1_bss_204[i].mg->actor->colGroundAttr & 0x407F) == 0) {
                        s32 sx;
                        s32 sy;

                        MgPlayerAttrReset(lbl_1_bss_204[i].mg, 1);
                        sx = (i % 2 != 0) ? -0x28 : 0x28;
                        sy = (i / 2 != 0) ? 3 : -3;
                        MgPlayerPadSet(lbl_1_bss_204[i].mg, sx, sy, 0, 0x100);
                    } else {
                        pos = lbl_1_bss_204[i].mg->actor->pos;
                        pos2 = lbl_1_bss_204[3 - i].mg->actor->pos;
                        PSVECSubtract(&pos2, &pos, &diff);
                        lbl_1_bss_204[i].mg->actor->rotY = 180.0 * (atan2(diff.x, diff.z) / M_PI);
                        if (i == 3) {
                            Hu3DModelPosSet(lbl_1_bss_41A, 0.0f, 0.0f, 0.0f);
                            lbl_1_bss_10 = -1;
                            Hu3DModelShadowMapReset(lbl_1_bss_41C);
                            HuAudFXPlay(0x6A8);
                        }
                    }
                }
            }
        }
    }
    if (lbl_1_bss_10 == -1) {
        lbl_1_bss_1C = 0;
        Hu3DMotionSpeedSet(lbl_1_bss_41E, 1.0f);
        Hu3DModelObjPosGet(lbl_1_bss_41E, "hook", &target);
        for (i = 0; i < 9; i++) {
            Hu3DModelPosSet(lbl_1_bss_24[i].mdl, lbl_1_data_88[i].x, target.y, lbl_1_data_88[i].z);
            Hu3DModelPosSet(lbl_1_bss_24[i].mdlB, lbl_1_data_88[i].x, target.y, lbl_1_data_88[i].z);
        }
    }
    MgActorExec();
}

/* Mode 2: camera pan, then players take their pose. */
void fn_1_B78(void)
{
    Vec pos;
    s32 i;

    Hu3DModelObjPosGet(lbl_1_bss_41E, "hook", &pos);
    for (i = 0; i < 9; i++) {
        Hu3DModelPosSet(lbl_1_bss_24[i].mdl, lbl_1_data_88[i].x, pos.y, lbl_1_data_88[i].z);
        Hu3DModelPosSet(lbl_1_bss_24[i].mdlB, lbl_1_data_88[i].x, pos.y, lbl_1_data_88[i].z);
    }
    if (lbl_1_bss_1C == 0) {
        fn_1_23CC(0);
        omCameraViewMove(&lbl_1_bss_428, 100, 0);
        for (i = 0; i < 4; i++) {
            CharMotionShiftSet(lbl_1_bss_204[i].charNo, lbl_1_bss_204[i].mot[1], 0.0f, 8.0f, 0);
        }
    }
    if (lbl_1_bss_1C == 0x5A) {
        for (i = 0; i < 4; i++) {
            CharMotionShiftSet(lbl_1_bss_204[i].charNo, lbl_1_bss_204[i].mot[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        }
    }
    if ((lbl_1_bss_1C = lbl_1_bss_1C + 1) >= 0x77) {
        for (i = 0; i < 4; i++) {
            MgPlayerAttrReset(lbl_1_bss_204[i].mg, 1);
        }
    }
    MgActorExec();
    if (lbl_1_bss_C == -1) {
        lbl_1_bss_C = HuAudBGMPlay(0x3B);
    }
}

/* Mode 4: freeze everyone and stop the music. */
void fn_1_DD4(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        MgPlayerAttrSet(lbl_1_bss_204[i].mg, 1);
        lbl_1_bss_144[i].iscom = 0;
    }
    fn_1_2FC8();
    fn_1_5BFC();
    MgActorExec();
    lbl_1_bss_20 = 0;
    lbl_1_bss_1C = 0;
    if (lbl_1_bss_C != -1) {
        HuAudSStreamFadeOut(lbl_1_bss_C, 1000);
        lbl_1_bss_C = -1;
    }
}

/* Mode 5: fall-off animation, wipe, rank reveal, write results. Returns nonzero when finished. */
s32 fn_1_EA4(void)
{
    s32 ret = 0;
    Vec pos;
    s32 list[4];
    s32 n;
    s32 i;
    s32 cnt;
    s32 reveal;
    s32 r;
    s32 coin;
    s32 jingle;

    if (lbl_1_bss_20 == 0) {
        n = 0;
        for (i = 0; i < 4; i++) {
            lbl_1_bss_204[i].fellNow = 0;
            if (lbl_1_bss_204[i].rank < 2 && lbl_1_bss_204[i].mg->actor->pos.y <= -100.0f) {
                list[n] = i;
                n++;
                lbl_1_bss_204[i].rankPos.y = -3000.0f;
                lbl_1_bss_204[i].rankPos.z = -700.0f;
                pos = lbl_1_bss_204[i].rankPos;
                pos.y -= 80.0f;
                pos.z += 80.0f;
                Hu3DModelPosSetV(lbl_1_bss_204[i].mdl, &pos);
                Hu3DModelRotSet(lbl_1_bss_204[i].mdl, 0.0f, 0.0f, 0.0f);
                CharMotionSet(lbl_1_bss_204[i].charNo, lbl_1_bss_204[i].mot[3]);
                Hu3DModelAttrSet(lbl_1_bss_204[i].mdl, HU3D_MOTATTR_LOOP);
                Hu3DModelAttrReset(lbl_1_bss_204[i].mdl, 1);
                Hu3DModelScaleSet(lbl_1_bss_204[i].mdl, 1.0f, 1.0f, 1.0f);
                MgPlayerDespawn(lbl_1_bss_204[i].mg);
                Hu3DModelAttrReset(lbl_1_bss_204[i].mdlRank, 1);
                lbl_1_bss_204[i].fellNow = 1;
            }
        }
        if (n != 0) {
            for (i = 0; i < n; i++) {
                lbl_1_bss_204[list[i]].timer = 0;
            }
            while (1) {
                for (i = 0; i < n; i++) {
                    lbl_1_bss_204[list[i]].rankPos.y = -2800.0 + 3000.0 * sin(M_PI * ((f32)lbl_1_bss_204[list[i]].timer / 2.0f) / 180.0);
                    Hu3DModelPosSetV(lbl_1_bss_204[list[i]].mdlRank, &lbl_1_bss_204[list[i]].rankPos);
                    pos = lbl_1_bss_204[list[i]].rankPos;
                    pos.y -= 80.0f;
                    pos.z += 80.0f;
                    Hu3DModelPosSetV(lbl_1_bss_204[list[i]].mdl, &pos);
                    lbl_1_bss_204[list[i]].timer++;
                }
                cnt = 0;
                for (i = 0; i < n; i++) {
                    if (lbl_1_bss_204[list[i]].timer == 0xB4) {
                        cnt++;
                    }
                }
                if (cnt == n) {
                    for (i = 0; i < 4; i++) {
                        lbl_1_bss_204[i].timer = 0;
                    }
                    break;
                }
                for (i = 0; i < 4; i++) {
                    MgPlayerAttrSet(lbl_1_bss_204[i].mg, 1);
                }
                fn_1_2FC8();
                fn_1_5BFC();
                MgActorExec();
                HuPrcVSleep();
            }
        }
    }
    if (lbl_1_bss_20 == 0) {
        WipeColorSet(0xFF, 0xFF, 0xFF);
        WipeCreate(2, 0, 0x3C);
        lbl_1_bss_20 = 1;
    }
    if (WipeCheckEnd() == 0) {
        if (lbl_1_bss_20 == 1) {
            while (1) {
                fn_1_4C54();
                for (i = 0; i < 9; i++) {
                    if (lbl_1_bss_24[i].gone != 0) {
                        break;
                    }
                }
                if (i == 9) {
                    break;
                }
                HuPrcVSleep();
            }
            WipeColorSet(0xFF, 0xFF, 0xFF);
            WipeCreate(1, 0, 0x3C);
            lbl_1_bss_20 = 2;
            for (i = 0; i < 4; i++) {
                Hu3DModelShadowSet(lbl_1_bss_204[i].mdl);
                Hu3DModelRotSet(lbl_1_bss_204[i].mdl, 0.0f, 0.0f, 0.0f);
                if (lbl_1_bss_204[i].rank < 2) {
                    Hu3DModelPosSet(lbl_1_bss_204[i].mdl, -300.0f + 200.0f * i, 0.0f, 0.0f);
                    CharMotionSet(lbl_1_bss_204[i].charNo, lbl_1_bss_204[i].mot[0]);
                    Hu3DModelAttrSet(lbl_1_bss_204[i].mdlRank, 1);
                } else {
                    pos = lbl_1_bss_204[i].rankPos;
                    pos.y -= 80.0f;
                    pos.z += 80.0f;
                    Hu3DModelPosSetV(lbl_1_bss_204[i].mdl, &pos);
                    CharMotionSet(lbl_1_bss_204[i].charNo, lbl_1_bss_204[i].mot[3]);
                    Hu3DModelAttrReset(lbl_1_bss_204[i].mdlRank, 1);
                    Hu3DModelShadowSet(lbl_1_bss_204[i].mdlRank);
                }
                Hu3DModelAttrSet(lbl_1_bss_204[i].mdl, HU3D_MOTATTR_LOOP);
                Hu3DModelAttrReset(lbl_1_bss_204[i].mdl, 1);
                Hu3DModelScaleSet(lbl_1_bss_204[i].mdl, 1.0f, 1.0f, 1.0f);
                Hu3DModelAttrSet(lbl_1_bss_204[i].mdlTail, 1);
            }
            fn_1_23CC(2);
            omCameraViewSet(&lbl_1_bss_428);
            HuPrcKill(lbl_1_bss_474);
        } else if (lbl_1_bss_20 == 2) {
            reveal = 2;
            for (i = 0; i < 4; i++) {
                lbl_1_bss_204[i].timer = 0;
            }
            while (1) {
                for (r = 2; r <= reveal; r++) {
                    for (i = 0; i < 4; i++) {
                        if (lbl_1_bss_204[i].rank < 2) {
                            lbl_1_bss_204[i].timer = 0xB4;
                        } else if (r == lbl_1_bss_204[i].rank) {
                            lbl_1_bss_204[i].rankPos.y = 800.0 - 600.0 * sin(M_PI * (f32)lbl_1_bss_204[i].timer / 180.0);
                            lbl_1_bss_204[i].rankPos.z = -680.0 + 600.0 * sin(M_PI * (f32)lbl_1_bss_204[i].timer / 180.0);
                            Hu3DModelPosSetV(lbl_1_bss_204[i].mdlRank, &lbl_1_bss_204[i].rankPos);
                            if (lbl_1_bss_204[i].timer <= 0xB4) {
                                if (lbl_1_bss_204[i].timer <= 0x5A) {
                                    pos = lbl_1_bss_204[i].rankPos;
                                    pos.y -= 80.0f;
                                    if (pos.y < 0.0f) {
                                        pos.y = 0.0f;
                                    }
                                    pos.z += 80.0f;
                                    Hu3DModelPosSetV(lbl_1_bss_204[i].mdl, &pos);
                                    lbl_1_bss_204[i].fallPos = pos;
                                } else if (lbl_1_bss_204[i].timer <= 0x69) {
                                    pos = lbl_1_bss_204[i].fallPos;
                                    pos.y = pos.y - (120.0 - 120.0 * cos(M_PI * (6.0f * (lbl_1_bss_204[i].timer - 90.0f)) / 180.0));
                                    Hu3DModelPosSetV(lbl_1_bss_204[i].mdl, &pos);
                                    if (lbl_1_bss_204[i].timer == 0x69) {
                                        s32 se[12] = { 0xB3, 0x95, 0x10D, 0x185, 0x149, 0x3B, 0x167, 0x59, 0x12B,
                                            0x77, 0xD1, 0xEF };

                                        fn_1_49CC(se[lbl_1_bss_204[i].charNo], lbl_1_bss_204[i].mdl, 1, -1);
                                    }
                                }
                                lbl_1_bss_204[i].timer++;
                                if (lbl_1_bss_204[i].timer == 0x55) {
                                    CharMotionShiftSet(lbl_1_bss_204[i].charNo, lbl_1_bss_204[i].mot[0], 0.0f, 16.0f, 0);
                                }
                                if (lbl_1_bss_204[i].timer == 0x5A) {
                                    Hu3DMotionShiftSet(lbl_1_bss_204[i].mdlRank, lbl_1_bss_204[i].motRankB, 0.0f, 8.0f, 0);
                                }
                            }
                        }
                    }
                }
                lbl_1_bss_1C = lbl_1_bss_1C + 1;
                if (lbl_1_bss_1C % 30 == 0) {
                    reveal++;
                    if (reveal > 4) {
                        reveal = 4;
                    }
                }
                cnt = 0;
                for (i = 0; i < 4; i++) {
                    if (lbl_1_bss_204[i].timer >= 0xB4) {
                        cnt++;
                    }
                }
                if (cnt == 4) {
                    break;
                }
                HuPrcVSleep();
            }
            reveal = 0;
            for (i = 0; i < 4; i++) {
                if (lbl_1_bss_204[i].rank < 2) {
                    CharMotionShiftSet(lbl_1_bss_204[i].charNo, lbl_1_bss_204[i].mot[4], 0.0f, 8.0f, 0);
                    coin = 0;
                } else {
                    CharMotionShiftSet(lbl_1_bss_204[i].charNo, lbl_1_bss_204[i].mot[5], 0.0f, 8.0f, 0);
                    coin = lbl_1_bss_204[i].rank - 1;
                    reveal++;
                }
                if (!_CheckFlag(0x10010)) {
                    GwPlayer[i].mgCoinBonus = coin;
                }
            }
            if (lbl_1_bss_C == -1) {
                jingle = (reveal < 4) ? 0x68 : 0x69;
                lbl_1_bss_C = HuAudJinglePlay(jingle);
            }
            ret = 1;
        }
    } else if (lbl_1_bss_20 == 1) {
        for (i = 0; i < 4; i++) {
            MgPlayerAttrSet(lbl_1_bss_204[i].mg, 1);
            if (lbl_1_bss_204[i].fellNow != 0) {
                lbl_1_bss_204[i].rankPos.y = 200.0 - 100.0 * sin(M_PI * ((f32)lbl_1_bss_204[i].timer / 2.0f) / 180.0);
                Hu3DModelPosSetV(lbl_1_bss_204[i].mdlRank, &lbl_1_bss_204[i].rankPos);
                pos = lbl_1_bss_204[i].rankPos;
                pos.y -= 80.0f;
                pos.z += 80.0f;
                Hu3DModelPosSetV(lbl_1_bss_204[i].mdl, &pos);
                lbl_1_bss_204[i].timer++;
            }
        }
        fn_1_2FC8();
        fn_1_5BFC();
        MgActorExec();
    }
    if (lbl_1_bss_20 < 2) {
        return 0;
    }
    return ret;
}

void fn_1_218C(void)
{
}

void fn_1_2190(void)
{
    HuAudFXFadeOut(lbl_1_bss_8, 300);
}

/* Ambient color and the one directional light. */
void fn_1_21C0(void)
{
    Hu3DAmbColorSet(lbl_1_rodata_64.x, lbl_1_rodata_64.y, lbl_1_rodata_64.z);
    lbl_1_bss_460 = (Vec) { 0.0f, 1000.0f, 1000.0f };
    lbl_1_bss_454 = (Vec) { 0.0f, -1.0f, -1.0f };
    lbl_1_bss_450.r = lbl_1_rodata_60.r;
    lbl_1_bss_450.g = lbl_1_rodata_60.g;
    lbl_1_bss_450.b = lbl_1_rodata_60.b;
    lbl_1_bss_450.a = 0xFF;
    lbl_1_bss_46C = Hu3DGLightCreateV(&lbl_1_bss_460, &lbl_1_bss_454, &lbl_1_bss_450);
    lbl_1_bss_444[0] = lbl_1_bss_450.r;
    lbl_1_bss_444[1] = lbl_1_bss_450.g;
    lbl_1_bss_444[2] = lbl_1_bss_450.b;
    Hu3DGLightStaticSet(lbl_1_bss_46C, 1);
    Hu3DGLightInfinitytSet(lbl_1_bss_46C);
}

void fn_1_2394(void)
{
}

void fn_1_2398(void)
{
    fn_1_23CC(1);
    omCameraViewSet(&lbl_1_bss_428);
}

void fn_1_23C8(void)
{
}

/* Fills the camera view from camera preset `idx` (eye/target pair). */
void fn_1_23CC(s32 idx)
{
    Vec eye;
    Vec target;
    Vec d;
    Vec rot;
    f32 dist;

    eye = lbl_1_data_28[idx].eye;
    target = lbl_1_data_28[idx].target;
    d.x = eye.x - target.x;
    d.y = eye.y - target.y;
    d.z = eye.z - target.z;
    rot.x = 180.0 * (atan2(-d.y, sqrtf(d.x * d.x + d.z * d.z)) / M_PI);
    rot.y = 180.0 * (atan2(d.x, d.z) / M_PI);
    rot.z = 0.0f;
    dist = sqrtf(d.z * d.z + (d.x * d.x + d.y * d.y));
    lbl_1_bss_428.center = target;
    lbl_1_bss_428.rot = rot;
    lbl_1_bss_428.zoom = dist;
}

/* Creates the four players and their rank podium models. */
void fn_1_2760(void)
{
    MGPLAYERPARAM param;
    s32 i;
    s32 j;
    Vec *src;

    param.height = 150.0f;
    param.radius = 40.0f;
    param.param = 0;
    param.type = 0;
    param.attr = 0;
    param.narrowHook = 0;
    param.correctHookParam = 0;
    param.correctHook = 0;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_204[i].charNo = GwPlayerConf[i].charNo;
        lbl_1_bss_204[i].padNo = GwPlayerConf[i].padNo;
        lbl_1_bss_144[i].dif = GwPlayerConf[i].dif;
        lbl_1_bss_144[i].iscom = GwPlayerConf[i].iscom;
        lbl_1_bss_144[i].timer = 0;
        lbl_1_bss_144[i].wait = 0;
        lbl_1_bss_144[i].target = -1;
        lbl_1_bss_144[i].detour = 0;
        lbl_1_bss_204[i].mg = MgPlayerCreate(i, &param, 2, 1, 0x2F, 0);
        MgPlayerAttrSet(lbl_1_bss_204[i].mg, 1);
        if (i == 0) {
            src = &lbl_1_data_88[0];
        } else {
            src = (i == 1) ? &lbl_1_data_88[2] : (i == 2) ? &lbl_1_data_88[6] : &lbl_1_data_88[8];
        }
        lbl_1_bss_204[i].mg->actor->pos = *src;
        lbl_1_bss_204[i].mg->actor->pos.x += ((i % 2 != 0) ? 1150.0f : -1150.0f);
        lbl_1_bss_204[i].mg->actor->pos.y += 300.0f;
        lbl_1_bss_204[i].mg->actor->rotY = 0.0f;
        lbl_1_bss_204[i].mdl = lbl_1_bss_204[i].mg->actor->mdlId;
        Hu3DModelCameraSet(lbl_1_bss_204[i].mdl, 1);
        Hu3DModelShadowSet(lbl_1_bss_204[i].mdl);
        Hu3DModelLayerSet(lbl_1_bss_204[i].mdl, 1);
        CharEffectLayerSet(5);
        for (j = 0; j < 6; j++) {
            lbl_1_bss_204[i].mot[j] = CharMotionCreate(lbl_1_bss_204[i].charNo, lbl_1_data_70[j]);
        }
        CharMotionDataClose(lbl_1_bss_204[i].charNo);
        lbl_1_bss_204[i].mdlRank = Hu3DModelCreate(HuDataSelHeapReadNum(0x870018, HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelCameraSet(lbl_1_bss_204[i].mdlRank, 1);
        lbl_1_bss_204[i].rankPos.x = -300.0f + 200.0f * i;
        lbl_1_bss_204[i].rankPos.y = 800.0f;
        lbl_1_bss_204[i].rankPos.z = -680.0f;
        Hu3DModelPosSetV(lbl_1_bss_204[i].mdlRank, &lbl_1_bss_204[i].rankPos);
        Hu3DModelRotSet(lbl_1_bss_204[i].mdlRank, 0.0f, 0.0f, 0.0f);
        Hu3DModelAttrSet(lbl_1_bss_204[i].mdlRank, HU3D_MOTATTR_LOOP);
        Hu3DModelLayerSet(lbl_1_bss_204[i].mdlRank, 2);
        Hu3DModelAttrSet(lbl_1_bss_204[i].mdlRank, 1);
        lbl_1_bss_204[i].motRankA = Hu3DJointMotion(lbl_1_bss_204[i].mdlRank, HuDataSelHeapReadNum(0x870019, HU_MEMNUM_OVL, HEAP_DATA));
        lbl_1_bss_204[i].motRankB = Hu3DJointMotion(lbl_1_bss_204[i].mdlRank, HuDataSelHeapReadNum(0x87001A, HU_MEMNUM_OVL, HEAP_DATA));
        lbl_1_bss_204[i].motRankC = Hu3DJointMotion(lbl_1_bss_204[i].mdlRank, HuDataSelHeapReadNum(0x87001B, HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DMotionSet(lbl_1_bss_204[i].mdlRank, lbl_1_bss_204[i].motRankC);
        lbl_1_bss_204[i].mdlTail = Hu3DModelCreate(HuDataSelHeapReadNum(0x870004, HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelCameraSet(lbl_1_bss_204[i].mdlTail, 1);
        lbl_1_bss_204[i].tailPos.x = 0.0f;
        lbl_1_bss_204[i].tailPos.y = -3170.0f;
        lbl_1_bss_204[i].tailPos.z = 0.0f;
        Hu3DModelPosSetV(lbl_1_bss_204[i].mdlTail, &lbl_1_bss_204[i].tailPos);
        Hu3DModelAttrSet(lbl_1_bss_204[i].mdlTail, HU3D_MOTATTR_LOOP);
        Hu3DModelLayerSet(lbl_1_bss_204[i].mdlTail, 5);
        Hu3DModelAttrSet(lbl_1_bss_204[i].mdlTail, 1);
        lbl_1_bss_204[i].state = 0;
        lbl_1_bss_204[i].rank = 0;
        lbl_1_bss_204[i].gone = 0;
        lbl_1_bss_204[i].unk58 = 0;
        MgPlayerVibrateCreate(lbl_1_bss_204[i].mg);
    }
    MgActorExec();
}

/* Runs the COM AI of every COM player. */
void fn_1_2FC8(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_144[i].iscom != 0) {
            fn_1_3A60(i);
        }
    }
}

/* Registers the collision models with the actor collision map. */
void fn_1_3024(void)
{
    s16 models[13];
    s32 n = 0;

    n += fn_1_3090(&models[n]);
    MgActorColMapInit(models, n, 0x13);
}

void fn_1_3070(void)
{
    fn_1_3A58();
}

/* Creates the stage models. Writes the collision model ids to `list` and returns how many. */
s32 fn_1_3090(s16 *list)
{
    s32 n = 0;
    s32 i;
    s16 mot;
    Vec pos;

    lbl_1_bss_424 = Hu3DModelCreate(HuDataSelHeapReadNum(0x870000, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelCameraSet(lbl_1_bss_424, 1);
    Hu3DModelPosSet(lbl_1_bss_424, 0.0f, 0.0f, 0.0f);
    Hu3DModelLayerSet(lbl_1_bss_424, 4);
    lbl_1_bss_422 = Hu3DModelCreate(HuDataSelHeapReadNum(0x870001, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelCameraSet(lbl_1_bss_422, 1);
    Hu3DModelPosSet(lbl_1_bss_422, 0.0f, 0.0f, 0.0f);
    Hu3DModelLayerSet(lbl_1_bss_422, 4);
    Hu3DModelAttrSet(lbl_1_bss_422, HU3D_MOTATTR_LOOP);
    lbl_1_bss_420 = Hu3DModelCreate(HuDataSelHeapReadNum(0x870002, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelCameraSet(lbl_1_bss_420, 1);
    Hu3DModelPosSet(lbl_1_bss_420, 0.0f, 0.0f, 0.0f);
    Hu3DModelLayerSet(lbl_1_bss_420, 4);
    Hu3DModelAttrSet(lbl_1_bss_420, HU3D_MOTATTR_LOOP);
    lbl_1_bss_41C = Hu3DModelCreate(HuDataSelHeapReadNum(0x870003, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelCameraSet(lbl_1_bss_41C, 1);
    Hu3DModelPosSet(lbl_1_bss_41C, 0.0f, 0.0f, 0.0f);
    Hu3DModelLayerSet(lbl_1_bss_41C, 4);
    Hu3DModelShadowMapSet(lbl_1_bss_41C);
    for (i = 0; i < 9; i++) {
        lbl_1_bss_24[i].mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x870005, HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelCameraSet(lbl_1_bss_24[i].mdl, 1);
        Hu3DModelPosSetV(lbl_1_bss_24[i].mdl, &lbl_1_data_88[i]);
        Hu3DModelLayerSet(lbl_1_bss_24[i].mdl, 4);
        lbl_1_bss_24[i].motIdle = Hu3DJointMotion(lbl_1_bss_24[i].mdl, HuDataSelHeapReadNum(0x870006, HU_MEMNUM_OVL, HEAP_DATA));
        lbl_1_bss_24[i].motShake = Hu3DJointMotion(lbl_1_bss_24[i].mdl, HuDataSelHeapReadNum(0x870007, HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DMotionSet(lbl_1_bss_24[i].mdl, lbl_1_bss_24[i].motIdle);
        lbl_1_bss_24[i].period = 0x3C;
        lbl_1_bss_24[i].shaking = 0;
        lbl_1_bss_24[i].flip = 0;
        lbl_1_bss_24[i].timer = lbl_1_bss_24[i].period * 2;
        Hu3DMotionSpeedSet(lbl_1_bss_24[i].mdl, 0.0f);
        lbl_1_bss_24[i].gone = 0;
        lbl_1_bss_24[i].anim = Hu3DAnimCreate(HuDataReadNum(lbl_1_bss_24[i].timer / lbl_1_bss_24[i].period + 0x87000D, HU_MEMNUM_OVL), lbl_1_bss_24[i].mdl, "p0");
        lbl_1_bss_24[i].mdlB = Hu3DModelCreate(HuDataSelHeapReadNum(0x87000A, HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelCameraSet(lbl_1_bss_24[i].mdlB, 1);
        Hu3DModelPosSetV(lbl_1_bss_24[i].mdlB, &lbl_1_data_88[i]);
        Hu3DModelLayerSet(lbl_1_bss_24[i].mdlB, 4);
        Hu3DModelAttrSet(lbl_1_bss_24[i].mdlB, 1);
        *list = lbl_1_bss_24[i].mdlB;
        list++;
        n++;
        Hu3DModelShadowMapSet(lbl_1_bss_24[i].mdl);
    }
    for (i = 0; i < 2; i++) {
        lbl_1_bss_416[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0x87000A, HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelCameraSet(lbl_1_bss_416[i], 1);
        if (i == 0) {
            pos = lbl_1_data_88[3];
            pos.x += -750.0f;
        } else {
            pos = lbl_1_data_88[5];
            pos.x += 750.0f;
        }
        pos.y += 305.0f;
        Hu3DModelPosSetV(lbl_1_bss_416[i], &pos);
        Hu3DModelLayerSet(lbl_1_bss_416[i], 4);
        Hu3DModelScaleSet(lbl_1_bss_416[i], 3.0f, 1.0f, 3.0f);
        Hu3DModelAttrSet(lbl_1_bss_416[i], 1);
        *list = lbl_1_bss_416[i];
        list++;
        n++;
    }
    lbl_1_bss_41E = Hu3DModelCreate(HuDataSelHeapReadNum(0x870008, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelCameraSet(lbl_1_bss_41E, 1);
    Hu3DModelPosSet(lbl_1_bss_41E, 0.0f, 0.0f, 0.0f);
    Hu3DModelLayerSet(lbl_1_bss_41E, 4);
    Hu3DMotionSpeedSet(lbl_1_bss_41E, 0.0f);
    mot = Hu3DJointMotion(lbl_1_bss_41E, HuDataSelHeapReadNum(0x870009, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DMotionSet(lbl_1_bss_41E, mot);
    lbl_1_bss_41A = Hu3DModelCreate(HuDataSelHeapReadNum(0x87000B, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelCameraSet(lbl_1_bss_41A, 1);
    Hu3DModelPosSet(lbl_1_bss_41A, 0.0f, 10000.0f, 0.0f);
    Hu3DModelLayerSet(lbl_1_bss_41A, 4);
    Hu3DModelAttrSet(lbl_1_bss_41A, 1);
    *list = lbl_1_bss_41A;
    list++;
    n++;
    lbl_1_bss_414 = Hu3DModelCreate(HuDataSelHeapReadNum(0x87000C, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelCameraSet(lbl_1_bss_414, 1);
    Hu3DModelPosSet(lbl_1_bss_414, 0.0f, 0.0f, 0.0f);
    Hu3DModelLayerSet(lbl_1_bss_414, 4);
    Hu3DModelAttrSet(lbl_1_bss_414, 1);
    *list = lbl_1_bss_414;
    list++;
    n++;
    return n;
}

void fn_1_3A58(void)
{
}

void fn_1_3A5C(void)
{
}

/* COM AI for player `no`: choose a victim, chase them, bump them off, steer around tiles that are about to drop. */
void fn_1_3A60(s32 no)
{
    Vec me;
    Vec tgt;
    Vec diff;
    s32 j;
    s32 hit;
    s32 chasing;
    s32 moved;
    s32 t;
    s32 act;
    f32 dist;
    f32 spd;

    if (lbl_1_bss_204[no].gone != 0) {
        MgPlayerPadSet(lbl_1_bss_204[no].mg, 0, 0, 0, 0);
        return;
    }
    fn_1_4904(&lbl_1_bss_144[no], 0, 0, 0, 0);
    me = lbl_1_bss_204[no].mg->actor->pos;
    me.y = 0.0f;
    moved = chasing = 0;
    hit = 0;
    if ((lbl_1_bss_204[no].mg->actor->colGroundAttr & 0x407F) != 0) {
        if (lbl_1_bss_144[no].wait != 0) {
            lbl_1_bss_144[no].wait--;
            MgPlayerPadSet(lbl_1_bss_204[no].mg, 0, 0, 0, 0);
            return;
        }
        if (lbl_1_bss_204[no].mg->stunType != 0 && lbl_1_bss_144[no].dif <= 1) {
            MgPlayerPadSet(lbl_1_bss_204[no].mg, 0, 0, 0, 0);
            return;
        }
        if (lbl_1_bss_144[no].timer == 0) {
            if (lbl_1_bss_144[no].target == -1) {
                for (j = 0; j < 4; j++) {
                    if (j != no && lbl_1_bss_204[j].gone == 0) {
                        if ((u32)frandmod(2) != 0) {
                            lbl_1_bss_144[no].target = j;
                            break;
                        }
                        if (lbl_1_bss_144[no].target <= -3) {
                            lbl_1_bss_144[no].target = j;
                            continue;
                        }
                        if (j == 3) {
                            j = 0;
                            lbl_1_bss_144[no].target--;
                        }
                    }
                }
            }
        } else if (lbl_1_bss_144[no].target != -1) {
            for (j = 0; j < 4; j++) {
                if (j != no && lbl_1_bss_204[j].gone == 0) {
                    tgt = lbl_1_bss_204[j].mg->actor->pos;
                    tgt.y = 0.0f;
                    PSVECSubtract(&tgt, &me, &diff);
                    dist = PSVECMag(&diff);
                    if (dist < 100.0f) {
                        hit = -1;
                        break;
                    }
                }
            }
            if (hit == 0) {
                for (j = 0; j < 9; j++) {
                    if (lbl_1_bss_24[j].timer < 0x3C) {
                        tgt = lbl_1_data_88[j];
                        tgt.y = 0.0f;
                        PSVECSubtract(&tgt, &me, &diff);
                        dist = PSVECMag(&diff);
                        if (dist < 200.0f) {
                            hit = -2;
                            break;
                        }
                    }
                }
            }
            if (hit == 0) {
                tgt = lbl_1_bss_204[lbl_1_bss_144[no].target].mg->actor->pos;
                tgt.y = 0.0f;
                chasing = 1;
                MgPlayerComStkOn(lbl_1_bss_204[no].mg);
                spd = (lbl_1_bss_144[no].dif == 3) ? 10.0f : (lbl_1_bss_144[no].dif == 2) ? 8.0f : (lbl_1_bss_144[no].dif == 1) ? 6.0f : 5.0f;
                hit = MgActorVecChase(lbl_1_bss_204[no].mg, &tgt, spd, 100.0f);
            }
            if (hit == -1) {
                MgPlayerComStkOff(lbl_1_bss_204[no].mg);
                chasing = 0;
                if (lbl_1_bss_144[no].dif == 3) {
                    act = ((u32)frandmod(2) != 0) ? 1 : 2;
                } else if (lbl_1_bss_144[no].dif == 2) {
                    act = ((u32)frandmod(3) != 0) ? 2 : 1;
                } else if (lbl_1_bss_144[no].dif == 1) {
                    t = frandmod(10);
                    act = (t > 4) ? 1 : (t > 1) ? 2 : 0;
                } else {
                    t = frandmod(10);
                    act = (t > 5) ? 1 : (t > 1) ? 2 : 0;
                }
                tgt = lbl_1_bss_204[lbl_1_bss_144[no].target].mg->actor->pos;
                tgt.y = 0.0f;
                PSVECSubtract(&tgt, &me, &diff);
                if (act == 1) {
                    fn_1_4904(&lbl_1_bss_144[no], (s32)diff.x, (s32)-diff.z, 0x100, 0);
                    lbl_1_bss_144[no].wait = 0;
                } else if (act == 2) {
                    fn_1_4904(&lbl_1_bss_144[no], (s32)diff.x, (s32)-diff.z, 0x200, 0);
                    moved = 1;
                } else {
                    lbl_1_bss_144[no].target = -1;
                    lbl_1_bss_144[no].timer = 0;
                }
            } else if (hit == -2) {
                MgPlayerComStkOff(lbl_1_bss_204[no].mg);
                chasing = 0;
                tgt = lbl_1_bss_204[lbl_1_bss_144[no].target].mg->actor->pos;
                tgt.y = 0.0f;
                PSVECSubtract(&tgt, &me, &diff);
                fn_1_4904(&lbl_1_bss_144[no], (s32)diff.x, (s32)-diff.z, 0x100, 0);
                lbl_1_bss_204[no].detourPos = tgt;
                lbl_1_bss_144[no].detour = 1;
            }
        } else {
            lbl_1_bss_144[no].timer = 0;
        }
    } else if (lbl_1_bss_144[no].detour != 0) {
        tgt = lbl_1_bss_204[no].detourPos;
        tgt.y = 0.0f;
        PSVECSubtract(&tgt, &me, &diff);
        PSVECNormalize(&diff, &diff);
        PSVECScale(&diff, &diff, 56.0f);
        fn_1_4904(&lbl_1_bss_144[no], (s32)diff.x, (s32)-diff.z, 0, 0x100);
        PSVECSubtract(&tgt, &me, &diff);
        dist = PSVECMag(&diff);
        if (dist < 100.0f) {
            lbl_1_bss_144[no].detour = 0;
        }
    } else if (lbl_1_bss_144[no].target != -1) {
        tgt = lbl_1_bss_204[lbl_1_bss_144[no].target].mg->actor->pos;
        tgt.y = 0.0f;
        PSVECSubtract(&tgt, &me, &diff);
        PSVECNormalize(&diff, &diff);
        PSVECScale(&diff, &diff, 10.0f);
        if (++lbl_1_bss_144[no].wait < 5) {
            fn_1_4904(&lbl_1_bss_144[no], (s32)diff.x, (s32)-diff.z, 0, 0x100);
        } else {
            if (lbl_1_bss_144[no].dif >= 2) {
                fn_1_4904(&lbl_1_bss_144[no], 0, 0, 0x200, 0x100);
            } else if (lbl_1_bss_144[no].dif == 1) {
                if ((u32)frandmod(3) == 0) {
                    fn_1_4904(&lbl_1_bss_144[no], 0, 0, 0x200, 0x100);
                }
            } else if ((u32)frandmod(5) == 0) {
                fn_1_4904(&lbl_1_bss_144[no], 0, 0, 0x200, 0x100);
            }
            moved = 1;
        }
    } else {
        lbl_1_bss_144[no].timer = 0;
    }
    if (moved) {
        lbl_1_bss_144[no].wait = (lbl_1_bss_144[no].dif == 3) ? 0 : (lbl_1_bss_144[no].dif == 2) ? 0x1E : (lbl_1_bss_144[no].dif == 1) ? 0x3C : 0x5A;
    }
    if (lbl_1_bss_204[lbl_1_bss_144[no].target].gone != 0) {
        lbl_1_bss_144[no].target = -1;
        lbl_1_bss_144[no].timer = 0;
    }
    if (lbl_1_bss_144[no].target > -1) {
        lbl_1_bss_144[no].timer++;
        lbl_1_bss_144[no].timer %= 300;
        if (lbl_1_bss_144[no].timer == 0) {
            lbl_1_bss_144[no].target = -1;
        }
    }
    if (chasing == 0) {
        MgPlayerPadSet(lbl_1_bss_204[no].mg, lbl_1_bss_144[no].stickX, lbl_1_bss_144[no].stickY, lbl_1_bss_144[no].btn, lbl_1_bss_144[no].btnDown);
    }
}

void fn_1_4904(M757COM *com, s32 x, s32 y, s32 btn, s32 btnDown)
{
    com->stickX = x;
    com->stickY = y;
    com->btn = btn;
    com->btnDown = btnDown;
}

/* Picks a random tile other than `excl` whose timer is above 40, or -1. Unused. */
s32 fn_1_4918(s32 excl)
{
    s32 list[9];
    s32 pick = -1;
    s32 n = 0;
    s32 i;

    for (i = 0; i < 9; i++) {
        if (i != excl && lbl_1_bss_24[i].timer > 0x28) {
            list[n] = i;
            n++;
        }
    }
    if (n > 0) {
        pick = list[frandmod(n)];
    } else {
        pick = -1;
    }
    return pick;
}

/* Plays a sound (or reuses `seNo` when `se` is -1) panned by the on-screen x of the model. */
s32 fn_1_49CC(s32 se, s16 model, s16 cam, s32 seNo)
{
    s16 pan;
    s32 lo = 0x30;
    s32 id;
    s32 hi = 0x50;
    f32 scale = 576.0f / (hi - lo);
    Vec pos;
    Vec out;
    f32 ox;

    pos = *(Vec *)&Hu3DData[model].pos;
    Hu3D3Dto2D(&pos, cam, &out);
    ox = out.x;
    pan = lo + (s32)(ox / scale);
    if (pan < lo) {
        pan = lo;
    }
    if (pan > hi) {
        pan = hi;
    }
    if (se == -1) {
        id = seNo;
    } else {
        id = HuAudFXPlay(se);
    }
    HuAudFXPanning(id, pan);
    return id;
}

/* Same as fn_1_49CC but sets the volume from the on-screen y. */
s32 fn_1_4B10(s32 se, s16 model, s16 cam, s32 seNo)
{
    s16 vol;
    s32 lo = 0x68;
    s32 id;
    s32 hi = 0x7F;
    f32 scale = 480.0f / (hi - lo);
    Vec pos;
    Vec out;
    f32 oy;

    pos = *(Vec *)&Hu3DData[model].pos;
    Hu3D3Dto2D(&pos, cam, &out);
    oy = out.y;
    vol = lo + (s32)(oy / scale);
    if (vol < lo) {
        vol = lo;
    }
    if (vol > hi) {
        vol = hi;
    }
    if (se == -1) {
        id = seNo;
    } else {
        id = HuAudFXPlay(se);
    }
    HuAudFXVolSet(id, vol);
    return id;
}

/* Floor tile update: warning shake, drop, respawn. */
void fn_1_4C54(void)
{
    s32 i;

    for (i = 0; i < 9; i++) {
        if (lbl_1_bss_24[i].shaking == 0) {
            if (lbl_1_bss_24[i].timer > -15) {
                if (lbl_1_bss_24[i].timer % lbl_1_bss_24[i].period == 0) {
                    Hu3DAnimKill(lbl_1_bss_24[i].anim);
                    lbl_1_bss_24[i].anim = Hu3DAnimCreate(HuDataReadNum(lbl_1_bss_24[i].timer / lbl_1_bss_24[i].period + 0x87000D, HU_MEMNUM_OVL), lbl_1_bss_24[i].mdl, "p0");
                    if (lbl_1_bss_18 == 0x280) {
                        lbl_1_bss_24[i].period = 0x3C;
                        lbl_1_bss_24[i].timer = lbl_1_bss_24[i].timer / 0x50 * 0x3C;
                    }
                    if (lbl_1_bss_18 == 0x4D8) {
                        lbl_1_bss_24[i].period = 0x28;
                        lbl_1_bss_24[i].timer = lbl_1_bss_24[i].timer / 0x3C * 0x28;
                    }
                }
                lbl_1_bss_24[i].timer--;
                if (lbl_1_bss_24[i].timer % lbl_1_bss_24[i].period == 0 && lbl_1_bss_20 != 1) {
                    HuAudFXPlay(0x6A5);
                }
                continue;
            }
            if (lbl_1_bss_24[i].timer == -15) {
                lbl_1_bss_24[i].timer = -100;
                Hu3DMotionSpeedSet(lbl_1_bss_24[i].mdl, 1.0f);
                Hu3DModelPosSet(lbl_1_bss_24[i].mdlB, lbl_1_data_88[i].x, lbl_1_data_88[i].y - 10000.0f, lbl_1_data_88[i].z);
                lbl_1_bss_24[i].gone = 1;
                if (lbl_1_bss_20 != 1) {
                    HuAudFXPlay(0x6A6);
                }
            }
        } else {
            if (lbl_1_bss_24[i].timer > 0) {
                lbl_1_bss_24[i].timer--;
                continue;
            }
            if (lbl_1_bss_24[i].timer == 0) {
                lbl_1_bss_24[i].timer = -100;
                Hu3DMotionSpeedSet(lbl_1_bss_24[i].mdl, 1.0f);
                Hu3DModelPosSetV(lbl_1_bss_24[i].mdlB, &lbl_1_data_88[i]);
            }
        }
        if (Hu3DMotionEndCheck(lbl_1_bss_24[i].mdl)) {
            if (lbl_1_bss_24[i].flip == 0) {
                Hu3DMotionSet(lbl_1_bss_24[i].mdl, lbl_1_bss_24[i].motShake);
                lbl_1_bss_24[i].timer = lbl_1_bss_24[i].period - 0x21;
                Hu3DMotionSpeedSet(lbl_1_bss_24[i].mdl, 0.0f);
                lbl_1_bss_24[i].shaking = 1;
            } else {
                Hu3DMotionSet(lbl_1_bss_24[i].mdl, lbl_1_bss_24[i].motIdle);
                if (lbl_1_bss_20 == 0) {
                    lbl_1_bss_24[i].period = 0x50;
                }
                lbl_1_bss_24[i].timer = lbl_1_bss_24[i].period * 2 + lbl_1_bss_24[i].period * (frandmod(7) + 1);
                Hu3DMotionSpeedSet(lbl_1_bss_24[i].mdl, 0.0f);
                Hu3DAnimKill(lbl_1_bss_24[i].anim);
                lbl_1_bss_24[i].anim = Hu3DAnimCreate(HuDataReadNum(lbl_1_bss_24[i].timer / lbl_1_bss_24[i].period + 0x87000D, HU_MEMNUM_OVL), lbl_1_bss_24[i].mdl, "p0");
                lbl_1_bss_24[i].shaking = 0;
                if (i == 8 && lbl_1_bss_20 == 0) {
                    lbl_1_bss_20 = -1;
                }
                lbl_1_bss_24[i].gone = 0;
            }
            lbl_1_bss_24[i].flip ^= 1;
        }
    }
}

/* Per frame during play: clamp, collision side bits, detect players falling off and assign their rank. */
void fn_1_5338(void)
{
    s32 order[4];
    s32 n = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_204[i].mg->actor->pos.x < -530.0f) {
            lbl_1_bss_204[i].mg->actor->pos.x = -530.0f;
        }
        if (lbl_1_bss_204[i].mg->actor->pos.x > 530.0f) {
            lbl_1_bss_204[i].mg->actor->pos.x = 530.0f;
        }
        if (lbl_1_bss_204[i].mg->actor->pos.x < -150.0f) {
            lbl_1_bss_204[i].fellNow = 0;
        } else if (lbl_1_bss_204[i].mg->actor->pos.x > 150.0f) {
            lbl_1_bss_204[i].fellNow = 2;
        } else {
            lbl_1_bss_204[i].fellNow = 1;
        }
        if (lbl_1_bss_204[i].mg->actor->pos.z < -150.0f) {
            lbl_1_bss_204[i].fellNow;
        } else if (lbl_1_bss_204[i].mg->actor->pos.z > 150.0f) {
            lbl_1_bss_204[i].fellNow += 6;
        } else {
            lbl_1_bss_204[i].fellNow += 3;
        }
        if (lbl_1_bss_204[i].gone == 0 && lbl_1_bss_204[i].mg->actor->pos.y <= -100.0f) {
            lbl_1_bss_204[i].gone = 1;
            MgPlayerAttrSet(lbl_1_bss_204[i].mg, 1);
            Hu3DModelShadowReset(lbl_1_bss_204[i].mdl);
            lbl_1_bss_204[i].mg->omObj->mtnId[3] = lbl_1_bss_204[i].mot[2];
            CharMotionShiftSet(lbl_1_bss_204[i].charNo, lbl_1_bss_204[i].mot[2], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            lbl_1_bss_204[i].state = 2;
            CharMotionVoiceOnSet(lbl_1_bss_204[i].charNo, lbl_1_data_70[2], 0);
            {
                s32 se[12] = { 0x1FE, 0x1E6, 0x246, 0x2A6, 0x276, 0x19E, 0x28E, 0x1B6, 0x25E, 0x1CE, 0x216, 0x22E };
                s32 id;

                id = fn_1_49CC(se[lbl_1_bss_204[i].charNo], lbl_1_bss_204[i].mdl, 1, -1);
                fn_1_4B10(-1, lbl_1_bss_204[i].mdl, 1, id);
            }
            MgActorColAttrSet(lbl_1_bss_204[i].mg->actor, 0x10);
            order[n] = i;
            n++;
            omVibrate(i, 0x14, 0x14, 0);
        }
        if (lbl_1_bss_204[i].gone == 1 && lbl_1_bss_204[i].mg->actor->pos.y <= -2090.0f) {
            lbl_1_bss_204[i].gone = -1;
            lbl_1_bss_204[i].fallPos = lbl_1_bss_204[i].mg->actor->pos;
            lbl_1_bss_204[i].fallPos.x = 0.0f;
            lbl_1_bss_204[i].fallPos.y = -3170.0f;
            MgPlayerDespawn(lbl_1_bss_204[i].mg);
            Hu3DModelAttrSet(lbl_1_bss_204[i].mdl, HU3D_MOTATTR_LOOP);
            CharMotionSet(lbl_1_bss_204[i].charNo, lbl_1_bss_204[i].mot[2]);
            Hu3DModelAttrReset(lbl_1_bss_204[i].mdl, 1);
            Hu3DModelScaleSet(lbl_1_bss_204[i].mdl, 1.0f, 1.0f, 1.0f);
        }
    }
    if (n != 0) {
        for (i = 0; i < n; i++) {
            lbl_1_bss_204[order[i]].rank = (n < 4) ? lbl_1_bss_14 - (n - 1) : 4;
        }
        lbl_1_bss_14 = lbl_1_bss_14 - n;
    }
}

void fn_1_5BFC(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_204[i].rank >= 2 && lbl_1_bss_204[i].gone != -1 && lbl_1_bss_204[i].mg->actor->pos.y <= -2090.0f) {
            lbl_1_bss_204[i].gone = -1;
            lbl_1_bss_204[i].fallPos = lbl_1_bss_204[i].mg->actor->pos;
            lbl_1_bss_204[i].fallPos.x = 0.0f;
            lbl_1_bss_204[i].fallPos.y = -3170.0f;
            MgPlayerDespawn(lbl_1_bss_204[i].mg);
            Hu3DModelAttrSet(lbl_1_bss_204[i].mdl, HU3D_MOTATTR_LOOP);
            CharMotionSet(lbl_1_bss_204[i].charNo, lbl_1_bss_204[i].mot[2]);
            Hu3DModelAttrReset(lbl_1_bss_204[i].mdl, 1);
            Hu3DModelScaleSet(lbl_1_bss_204[i].mdl, 1.0f, 1.0f, 1.0f);
        }
    }
}

/* Process: fallen players tumble away. */
void fn_1_5DF4(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_204[i].mg->actor->pos.y <= -100.0f) {
            MgPlayerAttrSet(lbl_1_bss_204[i].mg, 1);
            Hu3DModelShadowReset(lbl_1_bss_204[i].mdl);
        }
        if (lbl_1_bss_204[i].gone == -1 && lbl_1_bss_204[i].fallPos.z >= -20000.0f) {
            if (lbl_1_bss_204[i].fallPos.z < -10000.0f) {
                lbl_1_bss_204[i].fallPos.y -= 2.0f;
            }
            lbl_1_bss_204[i].fallPos.z -= 10.0f + (f32)(u32)frandmod(5);
            Hu3DModelPosSetV(lbl_1_bss_204[i].mdl, &lbl_1_bss_204[i].fallPos);
            lbl_1_bss_204[i].tailPos = lbl_1_bss_204[i].fallPos;
            lbl_1_bss_204[i].tailPos.y += 40.0f;
            Hu3DModelPosSetV(lbl_1_bss_204[i].mdlTail, &lbl_1_bss_204[i].tailPos);
            Hu3DModelAttrReset(lbl_1_bss_204[i].mdlTail, 1);
        }
    }
    HuPrcVSleep();
}
