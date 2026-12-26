#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/gamework.h"
#include "game/wipe.h"
#include "game/hu3d.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/object.h"

/* Per-player work, attached to each of the 8 player objects. */
typedef struct M778Player_s {
    /* 0x00 */ s32 no;
    /* 0x04 */ s32 partner;
    /* 0x08 */ s32 charNo;
    /* 0x0C */ s32 grp;
    /* 0x10 */ s32 padNo;
    /* 0x14 */ s32 btnMask;
    /* 0x18 */ s16 model;
    /* 0x1A */ s16 mot[9];
    /* 0x2C */ s16 curMot;
    /* 0x2E */ s16 slot;
    /* 0x30 */ s32 ready;
    /* 0x34 */ Vec pos;
    /* 0x40 */ Vec vel;
    /* 0x4C */ Vec headPos;
    /* 0x58 */ Vec unk58;
    /* 0x64 */ Vec unk64;
    /* 0x70 */ Vec unk70;
    /* 0x7C */ f32 unk7C;
    /* 0x80 */ Vec unk80;
    /* 0x8C */ Vec rot;
    /* 0x98 */ f32 spinSpeed;
    /* 0x9C */ Vec flyCtrl[3];
    /* 0xC0 */ f32 flyTime;
    /* 0xC4 */ f32 flyMaxTime;
    /* 0xC8 */ s32 iscom;
    /* 0xCC */ s32 dif;
    /* 0xD0 */ f32 com[8];
    /* 0xF0 */ s32 out;
    /* 0xF4 */ s32 hit;
    /* 0xF8 */ s32 jumpState;
} M778PLAYER; /* size 0xFC */

/* Shared state, attached to the manager object: the rotating bar and its 8 hit points. */
typedef struct M778Work_s {
    /* 0x000 */ s16 model;
    /* 0x002 */ s16 barModel;
    /* 0x004 */ s32 unk4;
    /* 0x008 */ s16 unk8;
    /* 0x00C */ Vec point[8];
    /* 0x06C */ Vec unk6C[8];
    /* 0x0CC */ Vec unkCC[8];
    /* 0x12C */ Vec prevVel[8];
    /* 0x18C */ Vec center;
    /* 0x198 */ Vec axis;
    /* 0x1A4 */ f32 unk1A4[8];
    /* 0x1C4 */ s32 unk1C4;
} M778WORK; /* size 0x1C8 */

/* Side arm work (2 instances). */
typedef struct M778Arm_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ s16 mot[3];
    /* 0x08 */ u8 unk8[4];
    /* 0x0C */ s32 active;
    /* 0x10 */ s16 speed;
    /* 0x12 */ u8 unk12[6];
} M778ARM; /* size 0x18 */

/* Queued sound with a short history of x/z positions used for panning. */
typedef struct M778Sound_s {
    /* 0x00 */ s32 count;
    /* 0x04 */ f32 posX[8];
    /* 0x24 */ f32 posZ[8];
    /* 0x44 */ s32 seNo;
    /* 0x48 */ s16 pitch;
} M778SOUND; /* size 0x4C */

#define M778_PAN(x) (0.5 + (64.0f + 63.0f * (0.25f * ((x) / 525.0f))))

void fn_1_36C(OMOBJ *object);
void fn_1_954(OMOBJ *object);
void fn_1_1134(OMOBJ *object);
void fn_1_1584(OMOBJ *object);
void fn_1_226C(OMOBJ *object, Vec *pos, Vec *vel);
void fn_1_26C4(OMOBJ *object);
void fn_1_2BEC(OMOBJ *object);
void fn_1_2CA8(OMOBJ *object);
void fn_1_3398(OMOBJ *object);
void fn_1_1B28(OMOBJ *object);
void fn_1_206C(OMOBJ *object);
void fn_1_21EC(OMOBJ *object);
void fn_1_2E38(OMOBJ *object);
void fn_1_3750(OMOBJ *object);
void fn_1_3BD0(OMOBJ *object);
void fn_1_4590(OMOBJ *object);
void fn_1_43D4(OMOBJ *object);
void fn_1_E4(OMOBJ *object);
void fn_1_35C(OMOBJ *object);
void fn_1_4C88(s16 mode, s16 frame);
void fn_1_4D70(s16 mode, s16 frame);
void fn_1_4D74(s16 mode, s16 frame);
void fn_1_4DB4(s16 mode, s16 frame);
void fn_1_4DB8(s16 mode, s16 frame);
void fn_1_4DF8(s16 mode, s16 frame);
void fn_1_4DFC(s16 mode, s16 frame);
void fn_1_4E00(s16 mode, s16 frame);
void fn_1_4E30(s16 mode, s16 frame);

Vec lbl_1_data_0[8] = {
    { -525.0f, 0.0f, 0.0f }, { -375.0f, 0.0f, 0.0f }, { -225.0f, 0.0f, 0.0f }, { -75.0f, 0.0f, 0.0f },
    { 75.0f, 0.0f, 0.0f },   { 225.0f, 0.0f, 0.0f },  { 375.0f, 0.0f, 0.0f },  { 525.0f, 0.0f, 0.0f },
};
Vec lbl_1_data_60[8] = {
    { -525.0f, -120.0f, 240.0f }, { -375.0f, -120.0f, 240.0f }, { -225.0f, -120.0f, 240.0f }, { -75.0f, -120.0f, 240.0f },
    { 75.0f, -120.0f, 240.0f },   { 225.0f, -120.0f, 240.0f },  { 375.0f, -120.0f, 240.0f },  { 525.0f, -120.0f, 240.0f },
};
Vec lbl_1_data_C0[2] = { { -150.0f, 0.0f, 0.0f }, { 155.0f, 0.0f, 0.0f } };
s32 lbl_1_data_D8[12][9] = {
    { 0x00B00000, 0x00B00003, 0x00AA006D, 0x00B00002, 0x00AA0035, 0x00AA006E, 0x00B00015, 0x00B00006, 0x00AA0031 },
    { 0x004F0000, 0x004F0003, 0x0049006D, 0x004F0002, 0x00490035, 0x0049006E, 0x004F0015, 0x004F0006, 0x00490031 },
    { 0x00E10000, 0x00E10003, 0x00DB006D, 0x00E10002, 0x00DB0035, 0x00DB006E, 0x00E10015, 0x00E10006, 0x00DB0031 },
    { 0x010D0000, 0x010D0003, 0x0107006D, 0x010D0002, 0x01070035, 0x0107006E, 0x010D0015, 0x010D0006, 0x01070031 },
    { 0x01050000, 0x01050003, 0x00FF006D, 0x01050002, 0x00FF0035, 0x00FF006E, 0x01050015, 0x01050006, 0x00FF0031 },
    { 0x00240000, 0x00240003, 0x001E006D, 0x00240002, 0x001E0035, 0x001E006E, 0x00240015, 0x00240006, 0x001E0031 },
    { 0x00FE0000, 0x00FE0003, 0x00F8006D, 0x00FE0002, 0x00F80035, 0x00F8006E, 0x00FE0015, 0x00FE0006, 0x00F80031 },
    { 0x00480000, 0x00480003, 0x0042006D, 0x00480002, 0x00420035, 0x0042006E, 0x00480015, 0x00480006, 0x00420031 },
    { 0x00EE0000, 0x00EE0003, 0x00E8006D, 0x00EE0002, 0x00E80035, 0x00E8006E, 0x00EE0015, 0x00EE0006, 0x00E80031 },
    { 0x00410000, 0x00410003, 0x003B006D, 0x00410002, 0x003B0035, 0x003B006E, 0x00410015, 0x00410006, 0x003B0031 },
    { 0x001D0000, 0x001D0003, 0x0017006D, 0x001D0002, 0x00170035, 0x0017006E, 0x001D0015, 0x001D0006, 0x00170031 },
    { 0x003A0000, 0x003A0003, 0x0034006D, 0x003A0002, 0x00340035, 0x0034006E, 0x003A0015, 0x003A0006, 0x00340031 },
};
OMCAMERAVIEW lbl_1_data_288[4] = {
    { { 0.0f, 175.0f, 0.0f }, { -15.15f, 0.0f, 0.0f }, 3250.0f },
    { { 175.0f, 250.0f, 0.0f }, { -31.095001f, 31.78125f, 0.0f }, 3950.0f },
    { { 0.0f, 175.0f, 0.0f }, { -15.15f, 0.0f, 0.0f }, 3250.0f },
    { { 0.0f, 170.0f, 0.0f }, { -15.15f, 0.0f, 0.0f }, 3350.0f },
};
s32 lbl_1_data_2F8 = 1;
Vec lbl_1_data_2FC = { 0.0f, 5000.0f, 0.0f };
Vec lbl_1_data_308 = { -0.1f, -1.0f, -0.4f };
s32 lbl_1_data_314[2] = { -1, -1 };
MGSEQPARAM lbl_1_data_31C = {
    0, 0, fn_1_4C88, fn_1_4D70, fn_1_4D74, fn_1_4DB4, fn_1_4DB8, fn_1_4DF8, fn_1_4DFC, fn_1_4E00, fn_1_4E30
};
char *lbl_1_data_404[8] = {
    "rollbar_hitmodel-point1", "rollbar_hitmodel-point2", "rollbar_hitmodel-point3", "rollbar_hitmodel-point4",
    "rollbar_hitmodel-point5", "rollbar_hitmodel-point6", "rollbar_hitmodel-point7", "rollbar_hitmodel-point8",
};
Vec lbl_1_data_424[2] = { { 780.0f, -120.0f, -350.0f }, { -780.0f, -120.0f, -350.0f } };

s32 lbl_1_bss_140;
s32 lbl_1_bss_13C;
HUPROCESS *lbl_1_bss_138;
OMOBJ *lbl_1_bss_134;
OMOBJ *lbl_1_bss_130;
OMOBJ *lbl_1_bss_110[8];
OMOBJ *lbl_1_bss_108[2];
OMOBJ *lbl_1_bss_104;
OMOBJ *lbl_1_bss_100;
s32 lbl_1_bss_FC;
s32 lbl_1_bss_F8;
M778SOUND lbl_1_bss_14[3];
s32 lbl_1_bss_10;
s32 lbl_1_bss_C;
OMOBJ *lbl_1_bss_8;
s32 lbl_1_bss_4;
s32 lbl_1_bss_0;

void fn_1_0(s32 view)
{
    CZoom = lbl_1_data_288[view].zoom;
    Center.x = lbl_1_data_288[view].center.x;
    Center.y = lbl_1_data_288[view].center.y;
    Center.z = lbl_1_data_288[view].center.z;
    CRot.x = lbl_1_data_288[view].rot.x;
    CRot.y = lbl_1_data_288[view].rot.y;
    CRot.z = lbl_1_data_288[view].rot.z;
}

void fn_1_E4(OMOBJ *object)
{
    s32 i;
    M778PLAYER *player;
    int seNo;
    f32 x;

    for (i = 0; i < 3; i++) {
        s32 seId[3] = { 0x785, 0x786, 0x787 };
        if (lbl_1_bss_14[i].count > 8) {
            lbl_1_bss_14[i].count = 8;
        }
        if (lbl_1_bss_14[i].count > 0) {
            if (seId[i] != -1) {
                seNo = HuAudFXPlay(seId[i]);
                lbl_1_bss_14[i].seNo = seNo;
                HuAudFXPanning(seNo, M778_PAN(lbl_1_bss_14[i].posX[lbl_1_bss_14[i].count - 1]));
                HuAudFXPitchSet(lbl_1_bss_14[1].seNo, lbl_1_bss_14[1].pitch);
            }
            lbl_1_bss_14[i].count--;
        }
    }
    for (i = 0; i < 8; i++) {
        Vec pos;
        player = lbl_1_bss_110[i]->data;
        Hu3DModelPosGet(player->model, &pos);
        x = pos.x;
        CharModelVoicePanSet(player->charNo, M778_PAN(x));
    }
}

void fn_1_35C(OMOBJ *object)
{
    object->objFunc = fn_1_36C;
}

void fn_1_36C(OMOBJ *object)
{
    s32 i;
    s32 j;
    M778PLAYER *player;
    M778WORK *work;
    f32 dot;
    f32 magA;
    f32 radius;
    f32 magB;
    f32 t;
    M778PLAYER *sorted[8];
    Vec relVel[8];
    Vec relPos[8];

    work = lbl_1_bss_100->data;
    lbl_1_bss_FC = MgSeqModeGet();
    lbl_1_bss_0 = MgSeqFrameNoGet();
    for (i = 0; i < 8; i++) {
        player = lbl_1_bss_110[i]->data;
        for (j = 0; j < 8U; j++) {
            if (player->slot == j) {
                sorted[j] = lbl_1_bss_110[i]->data;
                break;
            }
        }
    }
    for (i = 0; i < 8; i++) {
        PSVECSubtract(&sorted[i]->unk70, &work->unkCC[i], &relPos[i]);
        PSVECSubtract(&sorted[i]->vel, &work->unk6C[i], &relVel[i]);
        magA = PSVECSquareMag(&relPos[i]);
        magB = PSVECSquareMag(&relVel[i]);
        dot = PSVECDotProduct(&relPos[i], &relVel[i]);
        radius = 7225.0f;
        t = (-dot - sqrt(dot * dot - magB * (magA - radius))) / magB;
        if (0.0 <= t && t < 1.0 / 60.0) {
            sorted[i]->hit = 1;
        }
        else {
            sorted[i]->hit = 0;
        }
    }
    if (lbl_1_bss_10 && lbl_1_bss_FC == 5 && lbl_1_bss_140 == 6) {
        for (i = 0; i < 7; i++) {
            if (sorted[i]->out == 0) {
                lbl_1_bss_13C = sorted[i]->grp;
                break;
            }
        }
        for (j = i + 1; j < 8; j++) {
            if (sorted[j]->out == 0) {
                if (lbl_1_bss_13C != sorted[j]->grp) {
                    lbl_1_bss_13C = -1;
                }
                break;
            }
        }
    }
    if (lbl_1_bss_FC == 5 && lbl_1_bss_140 == 7) {
        for (i = 0; i < 8; i++) {
            if (sorted[i]->out == 0) {
                lbl_1_bss_13C = sorted[i]->grp;
                break;
            }
        }
    }
    if (lbl_1_bss_FC == 5 && lbl_1_bss_140 == 8) {
        lbl_1_bss_13C = -1;
    }
    if (lbl_1_bss_FC == 5 && work->unk4 == 0) {
        MgSeqModeNext();
        object->objFunc = fn_1_954;
    }
}

void fn_1_954(OMOBJ *object)
{
    s32 i;
    s32 j;
    s32 k;
    s32 no;
    s32 no2;
    M778WORK *work;
    M778PLAYER *sorted[8];

    work = lbl_1_bss_100->data;
    lbl_1_bss_FC = MgSeqModeGet();
    lbl_1_bss_0 = MgSeqFrameNoGet();
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 8U; j++) {
            if (j == ((M778PLAYER *)lbl_1_bss_110[i]->data)->slot) {
                sorted[j] = lbl_1_bss_110[i]->data;
            }
        }
    }
    if (lbl_1_bss_FC == 7) {
        if (lbl_1_bss_0 == 0) {
            WipeCreate(2, 0, 60);
        }
        else if (lbl_1_bss_0 == 60) {
            for (i = 0; i < 8; i++) {
                Hu3DMotionSet(sorted[i]->model, sorted[i]->mot[0]);
                sorted[i]->rot.y = 0.0f;
                Hu3DModelRotSetV(sorted[i]->model, &sorted[i]->rot);
                lbl_1_bss_110[i]->objFunc = fn_1_2BEC;
            }
            if (lbl_1_bss_140 < 8) {
                if (lbl_1_bss_10) {
                    for (i = 0, j = 0, k = 0; i < 8; i++) {
                        if (lbl_1_bss_13C == sorted[i]->grp) {
                            lbl_1_data_314[j] = sorted[i]->charNo;
                            Hu3DModelPosSetV(sorted[i]->model, &lbl_1_data_C0[j]);
                            no = sorted[i]->no;
                            if (!_CheckFlag(0x10010)) {
                                GwPlayer[no].mgCoinBonus = 10;
                            }
                            j++;
                        }
                        else {
                            Hu3DModelPosSetV(sorted[i]->model, &lbl_1_data_60[k + 1]);
                            k++;
                        }
                    }
                }
                else {
                    for (i = 0, j = 0; i < 8; i++) {
                        if (sorted[i]->out == 0) {
                            lbl_1_data_314[0] = sorted[i]->charNo;
                            lbl_1_data_314[1] = -1;
                            Hu3DModelPosSet(sorted[i]->model, 0.0f, 0.0f, 0.0f);
                            no2 = sorted[i]->no;
                            if (!_CheckFlag(0x10010)) {
                                GwPlayer[no2].mgCoinBonus = 10;
                            }
                        }
                        else {
                            lbl_1_data_60[j].x += 75.0;
                            Hu3DModelPosSetV(sorted[i]->model, &lbl_1_data_60[j]);
                            j++;
                        }
                    }
                }
            }
            else {
                lbl_1_data_314[0] = lbl_1_data_314[1] = -1;
                for (i = 0; i < 8; i++) {
                    Hu3DModelPosSetV(sorted[i]->model, &lbl_1_data_60[i]);
                }
            }
            CZoom = lbl_1_data_288[2].zoom;
            Center.x = lbl_1_data_288[2].center.x;
            Center.y = lbl_1_data_288[2].center.y;
            Center.z = lbl_1_data_288[2].center.z;
            CRot.x = lbl_1_data_288[2].rot.x;
            CRot.y = lbl_1_data_288[2].rot.y;
            CRot.z = lbl_1_data_288[2].rot.z;
        }
        else if (lbl_1_bss_0 == 120) {
            WipeCreate(1, 5, 60);
        }
        else if (lbl_1_bss_0 == 180) {
            if (lbl_1_bss_140 == 8) {
                MgSeqWinSet(-1, -1, -1, -1);
            }
            else {
                MgSeqWinSet(lbl_1_data_314[0], lbl_1_data_314[1], -1, -1);
            }
            MgSeqModeNext();
        }
    }
    if (lbl_1_bss_FC == 8 && lbl_1_bss_0 == 0) {
        if (lbl_1_bss_140 == 8) {
            for (i = 0; i < 8; i++) {
                CharMotionShiftSet(sorted[i]->charNo, sorted[i]->mot[8], 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
            }
        }
        else if (lbl_1_bss_10) {
            for (i = 0; i < 8; i++) {
                if (lbl_1_bss_13C == sorted[i]->grp) {
                    CharMotionShiftSet(sorted[i]->charNo, sorted[i]->mot[7], 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
                }
                else {
                    CharMotionShiftSet(sorted[i]->charNo, sorted[i]->mot[8], 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
                }
            }
        }
        else {
            for (i = 0; i < 8; i++) {
                if (sorted[i]->out == 0) {
                    CharMotionShiftSet(sorted[i]->charNo, sorted[i]->mot[7], 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
                }
                else {
                    CharMotionShiftSet(sorted[i]->charNo, sorted[i]->mot[8], 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
                }
            }
        }
    }
}

void fn_1_1134(OMOBJ *object)
{
    M778PLAYER *player;
    s32 i;
    M778PLAYER *other;

    player = object->data;
    player->out = 0;
    player->hit = 0;
    player->ready = 0;
    player->model = CharModelCreate(player->charNo, 8);
    CharEffectLayerSet(7);
    for (i = 0; i < 9; i++) {
        player->mot[i] = CharMotionCreate(player->charNo, lbl_1_data_D8[player->charNo][i]);
    }
    CharMotionSet(player->charNo, player->mot[0]);
    player->curMot = player->mot[0];
    for (i = 0; i < 8; i++) {
        other = lbl_1_bss_110[i]->data;
        if (player->no != other->no && player->padNo == other->padNo) {
            player->partner = other->no;
            other->partner = player->no;
            if (player->no < other->no) {
                player->btnMask = 0x4000;
                other->btnMask = 0x2000;
            }
            else {
                player->btnMask = 0x2000;
                other->btnMask = 0x4000;
            }
        }
    }
    for (i = 0; i < 4; i++) {
        if (player->grp == i) {
            if (player->no < player->partner) {
                player->slot = player->grp * 2;
            }
            else {
                player->slot = player->grp * 2 + 1;
            }
            Hu3DModelPosSetV(player->model, &lbl_1_data_0[player->slot]);
            break;
        }
    }
    Hu3DModelPosGet(player->model, &player->pos);
    player->headPos = player->pos;
    player->headPos.y += 75.0;
    Hu3DModelLayerSet(player->model, 0);
    Hu3DModelAttrSet(player->model, HU3D_MOTATTR_LOOP);
    Hu3DModelShadowSet(player->model);
    player->unk80.x = player->unk80.y = player->unk80.z = 0.0f;
    player->rot.x = player->rot.y = player->rot.z = 0.0f;
    player->jumpState = 0;
    if (player->iscom) {
        switch (player->dif) {
            case 0:
                player->com[0] = 148.0f;
                player->com[1] = 10.0f;
                player->com[2] = 0.0f;
                player->com[3] = -1.0f;
                player->com[4] = 6.0f;
                player->com[5] = 1.0f;
                break;
            case 1:
                player->com[0] = 142.5f;
                player->com[1] = 20.0f;
                player->com[2] = 0.0f;
                player->com[3] = -1.0f;
                player->com[4] = 5.0f;
                player->com[5] = 1.0f;
                break;
            case 2:
                player->com[0] = 135.0f;
                player->com[1] = 15.0f;
                player->com[2] = 0.0f;
                player->com[3] = -1.0f;
                player->com[4] = 4.0f;
                player->com[5] = 1.0f;
                break;
            case 3:
                player->com[0] = 107.0f;
                player->com[1] = 16.0f;
                player->com[2] = 0.0f;
                player->com[3] = -1.0f;
                player->com[4] = 6.0f;
                player->com[5] = 0.0f;
                break;
        }
    }
    object->objFunc = fn_1_1584;
}

void fn_1_1584(OMOBJ *object)
{
    M778PLAYER *player;
    M778WORK *work;
    s16 *unused;
    s16 startFrame;
    f32 speed;
    Vec pos;
    Vec vel;

    player = object->data;
    work = lbl_1_bss_100->data;
    unused = lbl_1_bss_104->data;
    startFrame = 60;
    speed = 10.0f;
    lbl_1_bss_FC = MgSeqModeGet();
    lbl_1_bss_0 = MgSeqFrameNoGet();
    HuPadBtnDown[player->padNo] &= ~player->btnMask;
    HuPadBtn[player->padNo] &= ~player->btnMask;
    if (lbl_1_bss_FC == 2) {
        if (lbl_1_bss_0 == 0) {
            player->pos.z -= 800.0;
            Hu3DModelPosSetV(player->model, &player->pos);
            Hu3DModelRotSetV(player->model, &player->rot);
            if (player->curMot != player->mot[0]) {
                CharMotionSet(player->charNo, player->mot[0]);
                player->curMot = player->mot[0];
            }
        }
        else if (startFrame == lbl_1_bss_0) {
            if (player->curMot != player->mot[3]) {
                CharMotionShiftSet(player->charNo, player->mot[3], 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
                player->curMot = player->mot[3];
            }
            omCameraViewMove(&lbl_1_data_288[1], 82, 2);
        }
        else if (startFrame < lbl_1_bss_0 && player->ready == 0) {
            if (player->pos.z > lbl_1_data_0[player->slot].z) {
                player->pos.z = lbl_1_data_0[player->slot].z;
                if (player->curMot != player->mot[0]) {
                    CharMotionShiftSet(player->charNo, player->mot[0], 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
                    player->curMot = player->mot[0];
                }
                player->ready = 1;
                if (player->slot == 7) {
                    lbl_1_bss_4 = 1;
                }
            }
            player->pos.z += speed;
            Hu3DModelPosSetV(player->model, &player->pos);
        }
        if (player->ready) {
            player->unk58 = player->pos;
            pos = player->unk58;
            player->unk64 = player->vel;
            vel = player->unk64;
            player->unk70 = player->unk58;
            player->unk70.y += 75.0;
            if (90.0 <= work->unk1A4[player->slot] && work->unk1A4[player->slot] < 170.0) {
                HuPadBtnDown[player->padNo] |= player->btnMask;
            }
            if (player->unk7C < 10.0) {
                HuPadBtn[player->padNo] |= player->btnMask;
            }
            fn_1_226C(object, &pos, &vel);
            pos.y += vel.y;
            if (pos.y < 0.0) {
                pos.y = 0.0f;
            }
            Hu3DModelPosSetV(player->model, &pos);
            player->pos = pos;
            player->vel = vel;
            player->headPos = player->pos;
            player->headPos.y += 75.0;
        }
    }
    if (player->curMot == player->mot[1] || player->curMot == player->mot[2]) {
        if (Hu3DData[player->model].motWork.speed + Hu3DMotionTimeGet(player->model) >= Hu3DMotionMaxTimeGet(player->model)) {
            Hu3DModelAttrSet(player->model, HU3D_MOTATTR_PAUSE);
        }
    }
    if (lbl_1_bss_FC == 3) {
        object->objFunc = fn_1_26C4;
    }
}

static inline f32 M778BezierCalc(f32 p0, f32 p1, f32 p2, f32 t)
{
    return p2 * (t * t) + (p0 * ((1.0f - t) * (1.0f - t)) + p1 * (2.0f * t * (1.0f - t)));
}

void fn_1_1B28(OMOBJ *object)
{
    M778PLAYER *player;
    M778WORK *work;
    f32 t;

    work = lbl_1_bss_100->data;
    player = object->data;
    lbl_1_bss_FC = MgSeqModeGet();
    lbl_1_bss_0 = MgSeqFrameNoGet();
    if (0.0 == player->flyTime) {
        player->flyCtrl[0].x = player->flyCtrl[1].x = player->flyCtrl[2].x = lbl_1_data_60[player->slot].x;
        player->flyCtrl[0].y = player->pos.y;
        player->flyCtrl[1].y = 850.0f;
        player->flyCtrl[2].y = 0.0f;
        player->flyCtrl[0].z = player->pos.z;
        player->flyCtrl[1].z = 600.0f;
        player->flyCtrl[2].z = 1200.0f;
        player->spinSpeed = 2.0 + 6.0 * (1.0 - (work->unk8 - 20.0) / 100.0);
    }
    t = player->flyTime / player->flyMaxTime;
    player->pos.x = M778BezierCalc(player->flyCtrl[0].x, player->flyCtrl[1].x, player->flyCtrl[2].x, t);
    player->pos.y = M778BezierCalc(player->flyCtrl[0].y, player->flyCtrl[1].y, player->flyCtrl[2].y, t);
    player->pos.z = M778BezierCalc(player->flyCtrl[0].z, player->flyCtrl[1].z, player->flyCtrl[2].z, t);
    player->flyTime += 1.0f;
    player->rot.x += 2.0;
    player->rot.y += player->spinSpeed;
    player->rot.z -= 2.0;
    Hu3DModelPosSetV(player->model, &player->pos);
    Hu3DModelRotSetV(player->model, &player->rot);
    CharModelCryCreate(player->charNo, 1.0f, 1.0f);
    if (player->flyTime >= player->flyMaxTime) {
        player->pos.x = lbl_1_data_60[player->slot].x;
        player->pos.y = lbl_1_data_60[player->slot].y;
        player->pos.z = 1200.0 + lbl_1_data_60[player->slot].z;
        player->rot.x = player->rot.z = 0.0f;
        player->rot.y = 180.0f;
        Hu3DModelPosSetV(player->model, &player->pos);
        Hu3DModelRotSetV(player->model, &player->rot);
        object->objFunc = fn_1_206C;
    }
}

void fn_1_206C(OMOBJ *object)
{
    M778PLAYER *player;
    Vec target;

    player = object->data;
    lbl_1_bss_FC = MgSeqModeGet();
    lbl_1_bss_0 = MgSeqFrameNoGet();
    if (player->curMot != player->mot[5]) {
        CharMotionSet(player->charNo, player->mot[5]);
        player->curMot = player->mot[5];
    }
    target = lbl_1_data_60[player->slot];
    PSVECSubtract(&target, &player->pos, &player->unk80);
    PSVECNormalize(&player->unk80, &player->unk80);
    player->pos.x += 4.0 * player->unk80.x;
    player->pos.y += 4.0 * player->unk80.y;
    player->pos.z += 4.0 * player->unk80.z;
    Hu3DModelPosSetV(player->model, &player->pos);
    if (player->pos.z - lbl_1_data_60[player->slot].z < 10.0) {
        object->objFunc = fn_1_21EC;
    }
}

void fn_1_21EC(OMOBJ *object)
{
    M778PLAYER *player;

    player = object->data;
    if (player->curMot != player->mot[6]) {
        CharMotionShiftSet(player->charNo, player->mot[6], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        player->curMot = player->mot[6];
    }
}

void fn_1_226C(OMOBJ *object, Vec *pos, Vec *vel)
{
    M778PLAYER *player;

    player = object->data;
    if (player->jumpState == 0) {
        if (player->curMot != player->mot[0]) {
            CharMotionShiftSet(player->charNo, player->mot[0], 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
            player->curMot = player->mot[0];
        }
        if (player->btnMask & HuPadBtnDown[player->padNo]) {
            player->jumpState = 2;
            player->unk7C = 1.0f;
        }
        else {
            vel->x = 0.0f;
            vel->y = 0.0f;
            vel->z = 0.0f;
            player->unk7C = 0.0f;
        }
    }
    else if (player->jumpState == 2) {
        if (player->curMot != player->mot[1]) {
            CharMotionShiftSet(player->charNo, player->mot[1], 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
            player->curMot = player->mot[1];
        }
        if (!(player->btnMask & HuPadBtn[player->padNo]) || player->unk7C >= 10.0) {
            player->jumpState = 3;
        }
        else {
            vel->x = 0.0f;
            vel->y = 20.0f;
            vel->z = 0.0f;
            player->unk7C += 1.0f;
        }
    }
    else if (player->jumpState == 3) {
        if (player->curMot != player->mot[1]) {
            CharMotionShiftSet(player->charNo, player->mot[1], 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
            player->curMot = player->mot[1];
        }
        if (pos->y + 3.0f * vel->y < 0.0f) {
            player->unk7C = 0.0f;
            player->jumpState = 4;
        }
        else {
            vel->x = 0.0f;
            vel->y -= 3.0f;
            vel->z = 0.0f;
            player->unk7C += 1.0f;
        }
    }
    else if (player->jumpState == 4) {
        if (player->curMot != player->mot[2]) {
            CharMotionShiftSet(player->charNo, player->mot[2], 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
            player->curMot = player->mot[2];
        }
        if (player->unk7C >= 1.0 && (player->btnMask & HuPadBtnDown[player->padNo])) {
            player->jumpState = 2;
            player->unk7C = 1.0f;
        }
        else if (player->unk7C >= 8.0) {
            player->jumpState = 0;
            player->unk7C = 0.0f;
        }
        else {
            vel->x = 0.0f;
            vel->y -= 3.0f;
            vel->z = 0.0f;
            player->unk7C += 1.0f;
        }
    }
}

void fn_1_26C4(OMOBJ *object)
{
    M778PLAYER *player;
    M778WORK *work;
    Vec pos;
    Vec vel;

    player = object->data;
    work = lbl_1_bss_100->data;
    lbl_1_bss_FC = MgSeqModeGet();
    player->unk58 = player->pos;
    pos = player->unk58;
    player->unk64 = player->vel;
    vel = player->unk64;
    player->unk70 = player->unk58;
    player->unk70.y += 75.0;
    if (player->iscom) {
        if (player->com[6] <= work->unk1A4[player->slot] && work->unk1A4[player->slot] < 170.0) {
            HuPadBtnDown[player->padNo] |= player->btnMask;
        }
        else {
            HuPadBtnDown[player->padNo] &= ~player->btnMask;
        }
        if (player->unk7C < player->com[7]) {
            HuPadBtn[player->padNo] |= player->btnMask;
        }
        else {
            HuPadBtn[player->padNo] &= ~player->btnMask;
        }
    }
    if (lbl_1_bss_FC != 5) {
        HuPadBtnDown[player->padNo] &= ~player->btnMask;
        HuPadBtn[player->padNo] &= ~player->btnMask;
    }
    fn_1_226C(object, &pos, &vel);
    pos.y += vel.y;
    if (pos.y < 0.0) {
        pos.y = 0.0f;
    }
    Hu3DModelPosSetV(player->model, &pos);
    player->pos = pos;
    player->vel = vel;
    player->headPos = player->pos;
    player->headPos.y += 75.0;
    if (player->hit) {
        player->jumpState = 10;
    }
    if (player->jumpState == 10) {
        if (lbl_1_bss_14[2].count < 8) {
            lbl_1_bss_14[2].posX[lbl_1_bss_14[2].count] = player->pos.x;
            lbl_1_bss_14[2].posZ[lbl_1_bss_14[2].count] = player->pos.z;
            lbl_1_bss_14[2].count++;
        }
        lbl_1_bss_140++;
        player->out = 1;
        player->flyTime = 0.0f;
        player->flyMaxTime = 50.0 + 10.0 * (work->unk8 - 20.0) / 100.0;
        if (player->curMot != player->mot[4]) {
            CharMotionShiftSet(player->charNo, player->mot[4], 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
            player->curMot = player->mot[4];
        }
        object->objFunc = fn_1_1B28;
    }
    if (player->curMot == player->mot[1] || player->curMot == player->mot[2]) {
        if (Hu3DData[player->model].motWork.speed + Hu3DMotionTimeGet(player->model) >= Hu3DMotionMaxTimeGet(player->model)) {
            Hu3DModelAttrSet(player->model, HU3D_MOTATTR_PAUSE);
        }
    }
}

void fn_1_2BEC(OMOBJ *object)
{
    M778PLAYER *player;

    player = object->data;
    if (player->curMot == player->mot[7] || player->curMot != player->mot[8]) {
        if (Hu3DData[player->model].motWork.speed + Hu3DMotionTimeGet(player->model) >= Hu3DMotionMaxTimeGet(player->model)) {
            Hu3DModelAttrSet(player->model, HU3D_MOTATTR_PAUSE);
        }
    }
}

void fn_1_2CA8(OMOBJ *object)
{
    M778ARM *arm;

    arm = object->data;
    arm->model = Hu3DModelCreate(HuDataSelHeapReadNum(0x9C0005, HU_MEMNUM_OVL, 2));
    arm->mot[0] = Hu3DJointMotion(arm->model, HuDataSelHeapReadNum(0x9C0006, HU_MEMNUM_OVL, 2));
    arm->mot[1] = Hu3DJointMotion(arm->model, HuDataSelHeapReadNum(0x9C0007, HU_MEMNUM_OVL, 2));
    arm->mot[2] = Hu3DJointMotion(arm->model, HuDataSelHeapReadNum(0x9C0008, HU_MEMNUM_OVL, 2));
    if (object->work[0] == 0) {
        Hu3DModelPosSetV(arm->model, &lbl_1_data_424[0]);
    }
    else {
        Hu3DModelPosSetV(arm->model, &lbl_1_data_424[1]);
    }
    Hu3DModelLayerSet(arm->model, 4);
    Hu3DModelShadowSet(arm->model);
    Hu3DMotionSet(arm->model, arm->mot[2]);
    if (Hu3DData[arm->model].pos.x < 0.0f) {
        Hu3DMotionTimeSet(arm->model, 30.0f);
    }
    Hu3DModelAttrSet(arm->model, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrSet(arm->model, HU3D_MOTATTR_PAUSE);
    arm->active = 0;
    arm->speed = 120;
    object->objFunc = fn_1_2E38;
}

void fn_1_2E38(OMOBJ *object)
{
    M778ARM *arm;
    M778ARM *other;
    s32 side;
    s32 motNo;
    f64 step;

    arm = object->data;
    lbl_1_bss_FC = MgSeqModeGet();
    lbl_1_bss_0 = MgSeqFrameNoGet();
    if (lbl_1_bss_FC == 3) {
        arm->speed = 120;
    }
    if (lbl_1_bss_FC == 2 || lbl_1_bss_FC == 5) {
        if (((M778WORK *)lbl_1_bss_100->data)->unk4) {
            Hu3DModelAttrReset(arm->model, HU3D_MOTATTR_PAUSE);
            arm->active = 1;
        }
        else {
            Hu3DModelAttrSet(arm->model, HU3D_MOTATTR_PAUSE);
            arm->active = 0;
            arm->speed = 120;
            Hu3DMotionSpeedSet(arm->model, 120.0 / arm->speed);
        }
        if (Hu3DData[arm->model].pos.x > 0.0f) {
            if (Hu3DData[arm->model].motWork.speed + Hu3DMotionTimeGet(arm->model) >= Hu3DMotionMaxTimeGet(arm->model)) {
                other = lbl_1_bss_108[1]->data;
                if (arm->speed <= 20.0) {
                    step = 0.0;
                }
                else {
                    step = 4.0;
                }
                arm->speed = arm->speed - step;
                Hu3DMotionSpeedSet(arm->model, 120.0 / arm->speed);
                Hu3DMotionSpeedSet(other->model, 120.0 / arm->speed);
            }
        }
    }
    else if (lbl_1_bss_FC == 7) {
        if (lbl_1_bss_0 == 60) {
            Hu3DMotionSet(arm->model, arm->mot[0]);
            if (lbl_1_bss_140 == 8) {
                if (Hu3DData[arm->model].pos.x > 0.0f) {
                    side = 0;
                }
                else {
                    side = 1;
                }
                Hu3DModelPosSetV(arm->model, &lbl_1_data_C0[side]);
            }
            else if (Hu3DData[arm->model].pos.x > 0.0f) {
                Hu3DModelPosSet(arm->model, (lbl_1_data_0[0].x + lbl_1_data_0[1].x) / 2.0, lbl_1_data_0[1].y, lbl_1_data_0[1].z);
            }
            else {
                Hu3DModelPosSet(arm->model, (lbl_1_data_0[6].x + lbl_1_data_0[7].x) / 2.0, lbl_1_data_0[6].y, lbl_1_data_0[6].z);
            }
        }
    }
    else if (lbl_1_bss_FC == 8) {
        if (lbl_1_bss_0 == 0) {
            Hu3DMotionShiftSet(arm->model, arm->mot[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        }
        if (Hu3DData[arm->model].motWork.speed + Hu3DMotionTimeGet(arm->model) >= Hu3DMotionMaxTimeGet(arm->model)) {
            if (rand8() > 127) {
                motNo = 1;
            }
            else {
                motNo = 0;
            }
            Hu3DMotionShiftSet(arm->model, arm->mot[motNo], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        }
        Hu3DModelAttrReset(arm->model, HU3D_MOTATTR_PAUSE);
    }
}

void fn_1_3398(OMOBJ *object)
{
    M778WORK *work;
    s32 i;
    f32 angle;
    f32 dot;
    Vec dir;

    work = object->data;
    work->model = Hu3DModelCreate(HuDataSelHeapReadNum(0x9C0000, HU_MEMNUM_OVL, 2));
    work->barModel = Hu3DModelCreate(HuDataSelHeapReadNum(0x9C0004, HU_MEMNUM_OVL, 2));
    work->unk4 = 0;
    work->unk8 = 120;
    work->unk1C4 = 1;
    Hu3DMotionCalc(work->model);
    Hu3DMotionCalc(work->barModel);
    for (i = 0; i < 8; i++) {
        Hu3DModelObjPosGet(work->barModel, lbl_1_data_404[i], &work->point[i]);
        work->point[i].y += 10.0;
        work->unkCC[i] = work->point[i];
        work->unk6C[i].x = work->prevVel[i].x = 0.0f;
        work->unk6C[i].y = work->prevVel[i].y = 0.0f;
        work->unk6C[i].z = work->prevVel[i].z = 0.0f;
    }
    work->center.y = 300.0f;
    work->center.z = 0.0f;
    work->axis.y = 1.0f;
    work->axis.z = 0.0f;
    for (i = 0; i < 8; i++) {
        work->center.x = lbl_1_data_0[i].x;
        work->axis.x = lbl_1_data_0[i].x;
        PSVECSubtract(&work->point[i], &work->center, &dir);
        PSVECNormalize(&dir, &dir);
        dot = PSVECDotProduct(&work->axis, &dir);
        angle = 180.0 * (acos(dot) / M_PI);
        if (dir.z < 0.0f) {
            angle = 360.0 - angle;
        }
        work->unk1A4[i] = angle;
    }
    Hu3DMotionSpeedSet(work->model, 120.0 / work->unk8);
    Hu3DMotionSpeedSet(work->barModel, 120.0 / work->unk8);
    Hu3DModelAttrSet(work->model, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrSet(work->model, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrSet(work->barModel, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrSet(work->barModel, HU3D_MOTATTR_PAUSE);
    Hu3DModelLayerSet(work->model, 4);
    Hu3DModelShadowSet(work->model);
    object->objFunc = fn_1_3750;
}

void fn_1_3750(OMOBJ *object)
{
    M778WORK *work;
    s32 i;
    f32 angle;
    f32 dot;
    Vec dir;

    work = object->data;
    lbl_1_bss_FC = MgSeqModeGet();
    if (lbl_1_bss_FC == 2) {
        if (lbl_1_bss_4 && work->unk4 == 0) {
            work->unk4 = 1;
            MgSeqModeChangeOff();
            Hu3DModelAttrReset(work->model, HU3D_MOTATTR_PAUSE);
            Hu3DModelAttrReset(work->barModel, HU3D_MOTATTR_PAUSE);
            if (lbl_1_bss_14[1].count < 8) {
                lbl_1_bss_14[1].posX[lbl_1_bss_14[1].count] = 0.0f;
                lbl_1_bss_14[1].posZ[lbl_1_bss_14[1].count] = 0.0f;
                lbl_1_bss_14[1].count++;
            }
        }
        if (work->unk4) {
            if (Hu3DData[work->model].motWork.speed + Hu3DMotionTimeGet(work->model) >= Hu3DMotionMaxTimeGet(work->model)) {
                Hu3DModelAttrSet(work->model, HU3D_MOTATTR_PAUSE);
                Hu3DModelAttrSet(work->barModel, HU3D_MOTATTR_PAUSE);
                work->unk4 = 0;
                work->unk8 = 120;
                Hu3DMotionSpeedSet(work->model, 120.0 / work->unk8);
                Hu3DMotionSpeedSet(work->barModel, 120.0 / work->unk8);
                lbl_1_bss_4 = 0;
                MgSeqModeChangeOn();
            }
        }
        for (i = 0; i < 8; i++) {
            work->prevVel[i] = work->unk6C[i];
            work->unkCC[i] = work->point[i];
            Hu3DModelObjPosGet(work->barModel, lbl_1_data_404[i], &work->point[i]);
            work->point[i].y += 10.0;
            PSVECSubtract(&work->point[i], &work->unkCC[i], &work->unk6C[i]);
            PSVECScale(&work->unk6C[i], &work->unk6C[i], 60.0f);
        }
        for (i = 0; i < 8; i++) {
            work->center.x = lbl_1_data_0[i].x;
            work->axis.x = lbl_1_data_0[i].x;
            PSVECSubtract(&work->point[i], &work->center, &dir);
            PSVECNormalize(&dir, &dir);
            dot = PSVECDotProduct(&work->axis, &dir);
            angle = 180.0 * (acos(dot) / M_PI);
            if (dir.z < 0.0f) {
                angle = 360.0 - angle;
            }
            work->unk1A4[i] = angle;
        }
    }
    if (lbl_1_bss_FC == 3) {
        object->objFunc = fn_1_3BD0;
    }
}

static inline f32 M778RandRange(f32 range)
{
    return range * frandf() - range / 2.0f;
}

void fn_1_3BD0(OMOBJ *object)
{
    M778WORK *work;
    s32 i;
    M778PLAYER *player;
    f32 angle;
    f32 pitchScale;
    f32 speedRatio;
    f32 dot;
    Vec dir;

    work = object->data;
    lbl_1_bss_FC = MgSeqModeGet();
    lbl_1_bss_0 = MgSeqFrameNoGet();
    if (lbl_1_bss_FC == 5) {
        if (lbl_1_bss_0 == 0) {
            Hu3DModelAttrReset(work->model, HU3D_MOTATTR_PAUSE);
            Hu3DModelAttrReset(work->barModel, HU3D_MOTATTR_PAUSE);
            work->unk4 = 1;
        }
        if (((lbl_1_bss_140 == 6 && lbl_1_bss_13C != -1) || lbl_1_bss_140 == 7 || lbl_1_bss_140 == 8) && work->unk4) {
            if (Hu3DData[work->model].motWork.speed + Hu3DMotionTimeGet(work->model) >= Hu3DMotionMaxTimeGet(work->model)) {
                Hu3DModelAttrSet(work->model, HU3D_MOTATTR_PAUSE);
                Hu3DModelAttrSet(work->barModel, HU3D_MOTATTR_PAUSE);
                work->unk4 = 0;
                work->unk8 = 120;
                Hu3DMotionSpeedSet(work->model, 120.0 / work->unk8);
                Hu3DMotionSpeedSet(work->barModel, 120.0 / work->unk8);
            }
        }
    }
    if (work->unk4) {
        if (Hu3DData[work->model].motWork.speed + Hu3DMotionTimeGet(work->model) >= Hu3DMotionMaxTimeGet(work->model)) {
            if (lbl_1_bss_14[1].count < 8) {
                lbl_1_bss_14[1].posX[lbl_1_bss_14[1].count] = 0.0f;
                lbl_1_bss_14[1].posZ[lbl_1_bss_14[1].count] = 0.0f;
                lbl_1_bss_14[1].count++;
            }
            pitchScale = 682.0f;
            speedRatio = 120.0 / work->unk8;
            lbl_1_bss_14[1].pitch = pitchScale * (speedRatio - 1.0);
            work->unk8 = work->unk8 - (work->unk8 <= 20.0 ? 0.0 : 4.0);
            Hu3DMotionSpeedSet(work->model, 120.0 / work->unk8);
            Hu3DMotionSpeedSet(work->barModel, 120.0 / work->unk8);
            work->unk1C4++;
            for (i = 0; i < 8; i++) {
                player = lbl_1_bss_110[i]->data;
                player->com[6] = player->com[2] + (player->com[0] + M778RandRange(player->com[1]));
                player->com[7] = player->com[5] + (10.0 * (work->unk8 / 120.0) + M778RandRange(player->com[4]));
            }
        }
    }
    for (i = 0; i < 8; i++) {
        work->prevVel[i] = work->unk6C[i];
        work->unkCC[i] = work->point[i];
        Hu3DModelObjPosGet(work->barModel, lbl_1_data_404[i], &work->point[i]);
        work->point[i].y += 10.0;
        PSVECSubtract(&work->point[i], &work->unkCC[i], &work->unk6C[i]);
        PSVECScale(&work->unk6C[i], &work->unk6C[i], 60.0f);
    }
    for (i = 0; i < 8; i++) {
        work->center.x = lbl_1_data_0[i].x;
        work->axis.x = lbl_1_data_0[i].x;
        PSVECSubtract(&work->point[i], &work->center, &dir);
        PSVECNormalize(&dir, &dir);
        dot = PSVECDotProduct(&work->axis, &dir);
        angle = 180.0 * (acos(dot) / M_PI);
        if (dir.z < 0.0f) {
            angle = 360.0 - angle;
        }
        work->unk1A4[i] = angle;
    }
}

void fn_1_43D4(OMOBJ *object)
{
    s16 *models;

    models = object->data;
    models[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x9C0001, HU_MEMNUM_OVL, 2));
    Hu3DModelLayerSet(models[0], 4);
    Hu3DModelShadowMapSet(models[0]);
    Hu3DModelShadowMapObjSet(models[0], "bg_root");
    Hu3DModelShadowMapObjReset(models[0], "arm");
    Hu3DModelShadowMapObjReset(models[0], "m778_02-wall");
    Hu3DModelShadowMapObjReset(models[0], "m778_02-piller");
    Hu3DModelShadowMapObjReset(models[0], "m778_02-kazari");
    Hu3DModelShadowMapObjReset(models[0], "m778_02-maku");
    models[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0x9C0002, HU_MEMNUM_OVL, 2));
    Hu3DModelLayerSet(models[1], 4);
    Hu3DModelAttrSet(models[1], 8);
    Hu3DModelShadowSet(models[1]);
    models[2] = Hu3DModelCreate(HuDataSelHeapReadNum(0x9C0003, HU_MEMNUM_OVL, 2));
    Hu3DModelLayerSet(models[2], 4);
    if (lbl_1_bss_14[0].count < 8) {
        lbl_1_bss_14[0].posX[lbl_1_bss_14[0].count] = 0.0f;
        lbl_1_bss_14[0].posZ[lbl_1_bss_14[0].count] = 0.0f;
        lbl_1_bss_14[0].count++;
    }
    object->objFunc = fn_1_4590;
}

void fn_1_4590(OMOBJ *object)
{
    s16 *models;

    models = object->data;
    if (Hu3DData[models[2]].motWork.speed + Hu3DMotionTimeGet(models[2]) >= Hu3DMotionMaxTimeGet(models[2])) {
        Hu3DMotionTimeSet(models[2], 0.0f);
        Hu3DModelAttrSet(models[2], HU3D_MOTATTR_PAUSE);
        object->objFunc = NULL;
    }
}

void ObjectSetup(void)
{
    s32 i;
    s16 light;
    OMOBJ *obj;
    M778PLAYER *player;
    void *unused;
    Vec shadowPos;
    Vec shadowUp;
    Vec shadowTarget;
    s32 single;

    lbl_1_bss_138 = omInitObjMan(200, 0x2000);
    omGameSysInit(lbl_1_bss_138);
    if (!_CheckFlag(0x30005)) {
        single = 1;
    }
    else {
        single = 0;
    }
    lbl_1_bss_10 = single;
    lbl_1_bss_134 = omAddObjEx(lbl_1_bss_138, 104, 0, 0, -1, fn_1_35C);
    lbl_1_bss_100 = omAddObjEx(lbl_1_bss_138, 102, 0, 0, -1, fn_1_3398);
    lbl_1_bss_100->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M778WORK), HU_MEMNUM_OVL);
    lbl_1_bss_104 = omAddObjEx(lbl_1_bss_138, 100, 0, 0, -1, fn_1_43D4);
    lbl_1_bss_104->data = HuMemDirectMallocNum(HEAP_SYSTEM, 6, HU_MEMNUM_OVL);
    for (i = 0; i < 8; i++) {
        obj = lbl_1_bss_110[i] = omAddObjEx(lbl_1_bss_138, 101, 0, 0, -1, fn_1_1134);
        obj->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M778PLAYER), HU_MEMNUM_OVL);
        player = obj->data;
        player->no = i;
        obj->work[0] = i;
        player->charNo = GwPlayerConf[player->no].charNo;
        player->grp = GwPlayerConf[player->no].grp;
        player->padNo = GwPlayerConf[player->no].padNo;
        player->iscom = GwPlayerConf[player->no].iscom;
        player->dif = GwPlayerConf[player->no].dif;
    }
    for (i = 0; i < 2; i++) {
        obj = lbl_1_bss_108[i] = omAddObjEx(lbl_1_bss_138, 103, 0, 0, -1, fn_1_2CA8);
        lbl_1_bss_108[i]->work[0] = i;
        obj->data = HuMemDirectMallocNum(HEAP_SYSTEM, 0x18, HU_MEMNUM_OVL);
        unused = obj->data;
    }
    lbl_1_bss_130 = omAddObjEx(lbl_1_bss_138, 32730, 0, 0, -1, omOutView);
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 20.0f, 20.0f, 25000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 640, 480);
    CZoom = lbl_1_data_288[1].zoom;
    Center.x = lbl_1_data_288[1].center.x;
    Center.y = lbl_1_data_288[1].center.y;
    Center.z = lbl_1_data_288[1].center.z;
    CRot.x = lbl_1_data_288[1].rot.x;
    CRot.y = lbl_1_data_288[1].rot.y;
    CRot.z = lbl_1_data_288[1].rot.z;
    omOutView(NULL);
    Hu3DLighInit();
    light = Hu3DGLightCreate(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    Hu3DGLightPosAimSetV(light, &lbl_1_data_2FC, &lbl_1_data_308);
    Hu3DGLightStaticSet(light, 1);
    Hu3DGLightInfinitytSet(light);
    Hu3DGLightColorSet(light, 255, 255, 255, 255);
    shadowPos.x = 0.0f;
    shadowPos.y = 10000.0f;
    shadowPos.z = 0.0f;
    shadowUp.x = 0.0f;
    shadowUp.y = 1.0f;
    shadowUp.z = 0.0f;
    shadowTarget.x = 0.0f;
    shadowTarget.y = 0.0f;
    shadowTarget.z = 5.0f;
    Hu3DShadowCreate(10.0f, 5000.0f, 13000.0f);
    Hu3DShadowTPLvlSet(0.4f);
    Hu3DShadowPosSet(&shadowPos, &shadowUp, &shadowTarget);
    frandom(OSGetTime() & 0xFFFFFFFF);
    lbl_1_bss_8 = omAddObjEx(lbl_1_bss_138, 105, 0, 0, -1, fn_1_E4);
    MgSeqCreate(&lbl_1_data_31C);
}

void fn_1_4C88(s16 mode, s16 frame)
{
    lbl_1_bss_140 = 0;
    lbl_1_bss_13C = -1;
    CZoom = lbl_1_data_288[0].zoom;
    Center.x = lbl_1_data_288[0].center.x;
    Center.y = lbl_1_data_288[0].center.y;
    Center.z = lbl_1_data_288[0].center.z;
    CRot.x = lbl_1_data_288[0].rot.x;
    CRot.y = lbl_1_data_288[0].rot.y;
    CRot.z = lbl_1_data_288[0].rot.z;
    MgSeqModeNext();
}

void fn_1_4D70(s16 mode, s16 frame) { }

void fn_1_4D74(s16 mode, s16 frame)
{
    if (frame == 0) {
        lbl_1_bss_C = HuAudBGMPlay(53);
    }
}

void fn_1_4DB4(s16 mode, s16 frame) { }

void fn_1_4DB8(s16 mode, s16 frame)
{
    if (frame == 0) {
        HuAudSStreamFadeOut(lbl_1_bss_C, 1000);
    }
}

void fn_1_4DF8(s16 mode, s16 frame) { }

void fn_1_4DFC(s16 mode, s16 frame) { }

void fn_1_4E00(s16 mode, s16 frame)
{
    if (frame >= 60) {
        MgSeqModeNext();
    }
}

void fn_1_4E30(s16 mode, s16 frame)
{
    MgSeqModeNext();
    HuAudAllStop();
    Hu3DModelAllKill();
    Hu3DLightAllKill();
    omOvlReturnEx(1, 1);
}
