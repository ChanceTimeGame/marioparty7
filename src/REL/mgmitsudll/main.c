/* mgmitsudll: panel search cruise mode ("MGM-403 MITSUKETA KAI"): the winner of each minigame
 * turns panels over; the first player to find the own face three times wins. Structs and
 * prototypes are in REL/mgmitsudll.h. */
#include "REL/mgmitsudll.h"

typedef void (*VoidFunc)(void);
extern const VoidFunc _ctors[];
extern const VoidFunc _dtors[];

/* .rodata: float constants are plain literals in the code. */

/* .data (strings and jump tables follow from the functions) */
OMOBJ *lbl_1_data_0[MITSU_PLAYER_MAX] = { NULL, NULL, NULL, NULL }; /* players, fn_1_41C8 */
HuVecF lbl_1_data_10[5] = { { -300.0f, 0.0f, -310.0f }, { -300.0f, 0.0f, 235.0f }, { 300.0f, 0.0f, -310.0f }, { 300.0f, 0.0f, 235.0f }, { 0.0f, 40.0f, -520.0f } }; /* start position: players 0 to 3, host */
HuVecF lbl_1_data_4C[5] = { { 0.0f, 45.0f, 0.0f }, { 0.0f, 135.0f, 0.0f }, { 0.0f, -45.0f, 0.0f }, { 0.0f, -135.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } }; /* start rotation: players 0 to 3, host */
/* Panel positions per layout (lbl_1_bss_38). */
HuVecF lbl_1_data_88[MITSU_LAYOUT_MAX][MITSU_PANEL_MAX] = {
    {
        { -130.0f, 0.0f, -220.0f }, { 0.0f, 0.0f, -220.0f }, { 130.0f, 0.0f, -220.0f }, { -195.0f, 0.0f, -110.0f },
        { -65.0f, 0.0f, -110.0f }, { 65.0f, 0.0f, -110.0f }, { 195.0f, 0.0f, -110.0f }, { -130.0f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 0.0f }, { 130.0f, 0.0f, 0.0f }, { -195.0f, 0.0f, 110.0f }, { -65.0f, 0.0f, 110.0f },
        { 65.0f, 0.0f, 110.0f }, { 195.0f, 0.0f, 110.0f }, { -130.0f, 0.0f, 220.0f }, { 0.0f, 0.0f, 220.0f },
        { 130.0f, 0.0f, 220.0f },
    },
    {
        { -130.0f, 0.0f, -220.0f }, { 130.0f, 0.0f, -220.0f }, { -195.0f, 0.0f, -110.0f }, { -65.0f, 0.0f, -110.0f },
        { 65.0f, 0.0f, -110.0f }, { 195.0f, 0.0f, -110.0f }, { -260.0f, 0.0f, 0.0f }, { -130.0f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 0.0f }, { 130.0f, 0.0f, 0.0f }, { 260.0f, 0.0f, 0.0f }, { -195.0f, 0.0f, 110.0f },
        { -65.0f, 0.0f, 110.0f }, { 65.0f, 0.0f, 110.0f }, { 195.0f, 0.0f, 110.0f }, { -130.0f, 0.0f, 220.0f },
        { 130.0f, 0.0f, 220.0f },
    },
    {
        { 0.0f, 0.0f, -220.0f }, { -195.0f, 0.0f, -110.0f }, { -65.0f, 0.0f, -110.0f }, { 65.0f, 0.0f, -110.0f },
        { 195.0f, 0.0f, -110.0f }, { -260.0f, 0.0f, 0.0f }, { -130.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
        { 130.0f, 0.0f, 0.0f }, { 260.0f, 0.0f, 0.0f }, { -195.0f, 0.0f, 110.0f }, { -65.0f, 0.0f, 110.0f },
        { 65.0f, 0.0f, 110.0f }, { 195.0f, 0.0f, 110.0f }, { -130.0f, 0.0f, 220.0f }, { 0.0f, 0.0f, 220.0f },
        { 130.0f, 0.0f, 220.0f },
    },
};
/* Neighbours of each panel per layout, else -1: the panels the bomb opens. */
s8 lbl_1_data_2EC[MITSU_LAYOUT_MAX][MITSU_PANEL_MAX][MITSU_NEAR_MAX] = {
    {
        { 1, 3, 4, -1, -1, -1 },
        { 0, 2, 4, 5, -1, -1 },
        { 1, 5, 6, -1, -1, -1 },
        { 0, 4, 7, -1, -1, -1 },
        { 0, 1, 3, 5, 7, 8 },
        { 1, 2, 4, 6, 8, 9 },
        { 2, 5, 9, -1, -1, -1 },
        { 3, 4, 8, 10, 11, -1 },
        { 4, 5, 7, 9, 11, 12 },
        { 5, 6, 8, 12, 13, -1 },
        { 7, 11, 14, -1, -1, -1 },
        { 7, 8, 10, 12, 14, 15 },
        { 8, 9, 11, 13, 15, 16 },
        { 9, 12, 16, -1, -1, -1 },
        { 10, 11, 15, -1, -1, -1 },
        { 11, 12, 14, 16, -1, -1 },
        { 12, 13, 15, -1, -1, -1 },
    },
    {
        { 2, 3, -1, -1, -1, -1 },
        { 4, 5, -1, -1, -1, -1 },
        { 0, 3, 6, 7, -1, -1 },
        { 0, 2, 4, 7, 8, -1 },
        { 1, 3, 5, 8, 9, -1 },
        { 1, 4, 9, 10, -1, -1 },
        { 2, 7, 11, -1, -1, -1 },
        { 2, 3, 6, 8, 11, 12 },
        { 3, 4, 7, 9, 12, 13 },
        { 4, 5, 8, 10, 13, 14 },
        { 5, 9, 14, -1, -1, -1 },
        { 6, 7, 12, 15, -1, -1 },
        { 7, 8, 11, 13, 15, -1 },
        { 8, 9, 12, 14, 16, -1 },
        { 9, 10, 13, 16, -1, -1 },
        { 11, 12, -1, -1, -1, -1 },
        { 13, 14, -1, -1, -1, -1 },
    },
    {
        { 2, 3, -1, -1, -1, -1 },
        { 2, 5, 6, -1, -1, -1 },
        { 0, 1, 3, 6, 7, -1 },
        { 0, 2, 4, 7, 8, -1 },
        { 3, 8, 9, -1, -1, -1 },
        { 1, 6, 10, -1, -1, -1 },
        { 1, 2, 5, 7, 10, 11 },
        { 2, 3, 6, 8, 11, 12 },
        { 3, 4, 7, 9, 12, 13 },
        { 4, 8, 13, -1, -1, -1 },
        { 5, 6, 11, 14, -1, -1 },
        { 6, 7, 10, 12, 14, 15 },
        { 7, 8, 11, 13, 15, 16 },
        { 8, 9, 12, 16, -1, -1 },
        { 10, 11, 15, -1, -1, -1 },
        { 11, 12, 14, 16, -1, -1 },
        { 12, 13, 15, -1, -1, -1 },
    },
};
s32 lbl_1_data_420[5] = { -1, -1, -1, -1, -1 }; /* stream handles, MITSU_BGM_* */
s32 lbl_1_data_434[5] = { -1, -1, -1, -1, -1 }; /* sound handles, MITSU_SE_* */

/* .bss, declared last address first. */
MITSU_PLAYER lbl_1_bss_53C[MITSU_PLAYER_MAX];
MITSU_COM lbl_1_bss_518;
MITSU_PANEL lbl_1_bss_11C[MITSU_PANEL_MAX];
MITSU_SHAKE lbl_1_bss_F0;
u8 lbl_1_bss_AF[0x40]; /* shuffled minigame list, rows of MgDataTbl; saved in MgModeWork[0x66..] */
u8 lbl_1_bss_9E[MITSU_PANEL_MAX]; /* kind of every panel seen so far, else 0xFF: the COM memory; saved in MgModeWork[0xC8..] */
MITSU_BUBBLE lbl_1_bss_8A[5];
s16 lbl_1_bss_88; /* an effect of lbl_1_bss_2C started this frame: skip its end check once */
f32 lbl_1_bss_78[4]; /* flight time per FLY_WORK_NO; starts negative as a delay */
HuVecF lbl_1_bss_48[4]; /* bezier control point of the flight per FLY_WORK_NO */
s16 lbl_1_bss_46; /* 1 when START may open the quit window */
s16 lbl_1_bss_44; /* 1 while paused */
f32 lbl_1_bss_40; /* shake strength of the chest (fn_1_2800) */
s16 lbl_1_bss_3E; /* a model of lbl_1_bss_28 started this frame: skip its end check once */
u8 lbl_1_bss_3C; /* entries of lbl_1_bss_AF; saved in MgModeWork[0x65] */
u8 lbl_1_bss_3B; /* current entry of lbl_1_bss_AF; saved in MgModeWork[0x64] */
u8 lbl_1_bss_3A;
s8 lbl_1_bss_39; /* winner of the last minigame, else -1 */
s8 lbl_1_bss_38; /* panel layout, 0 to 2; saved in MgModeWork[0] */
s32 lbl_1_bss_34; /* omovlstat; never read */
s32 lbl_1_bss_30; /* omovlevtno: 0 new game, 1 back from a minigame */
OMOBJ *lbl_1_bss_2C; /* effects, fn_1_2118 */
OMOBJ *lbl_1_bss_28; /* background models, fn_1_258C */
OMOBJ *lbl_1_bss_24; /* glitter trail, fn_1_1CC4 */
OMOBJ *lbl_1_bss_20; /* camera, fn_1_1890 */
OMOBJ *lbl_1_bss_1C; /* items under the panels, fn_1_62CC */
OMOBJ *lbl_1_bss_18; /* panels, fn_1_5E4C */
OMOBJ *lbl_1_bss_14; /* cursor and marks, fn_1_4F9C */
OMOBJ *lbl_1_bss_10; /* minigame picker, fn_1_46E8 */
OMOBJ *lbl_1_bss_C; /* flyer of the ceremony, fn_1_4358 */
OMOBJ *lbl_1_bss_8; /* host, fn_1_311C */
OMOBJ *lbl_1_bss_4; /* stage and chest, fn_1_2A74 */
OMOBJMAN *lbl_1_bss_0;

/* Functions. Keep address order. */

/* Starts a sound panned to the screen position of a model; returns its handle. */
s32 fn_1_0(HU3D_MODELID modelId, s32 seId)
{
    HuVecF pos3D;
    HuVecF pos2D;
    s16 pan = 0;

    Hu3DModelPosGet(modelId, &pos3D);
    Hu3D3Dto2D(&pos3D, 1, &pos2D);
    pos2D.x -= 288.0f;
    pos2D.x /= 288.0f;
    pos2D.x = 24.0f * pos2D.x;
    pan = 64.0f + pos2D.x;
    if (pan <= 40) {
        pan = 40;
    }
    if (pan >= 88) {
        pan = 88;
    }
    return HuAudFXPlayVolPan(seId, 127, pan);
}

/* Pans a running sound to the screen position of a model; -1 = no sound. */
void fn_1_E4(HU3D_MODELID modelId, s32 seNo)
{
    HuVecF pos3D;
    HuVecF pos2D;
    s16 pan = 0;

    if (seNo != -1) {
        Hu3DModelPosGet(modelId, &pos3D);
        Hu3D3Dto2D(&pos3D, 1, &pos2D);
        pos2D.x -= 288.0f;
        pos2D.x /= 288.0f;
        pos2D.x = 24.0f * pos2D.x;
        pan = 64.0f + pos2D.x;
        if (pan <= 40) {
            pan = 40;
        }
        if (pan >= 88) {
            pan = 88;
        }
        HuAudFXPanning(seNo, pan);
    }
}

/* Plays the voice of a character. The callers check that charNo is below 12. */
void fn_1_1D4(s16 charNo)
{
    s32 se[12] = { 0x20F, 0x1F7, 0x257, 0x2B7, 0x287, 0x1AF, 0x29F, 0x1C7, 0x26F, 0x1DF, 0x227, 0x23F };

    HuAudFXPlay(se[charNo]);
}

/* Host voice: 1 cheerful, 2 question, 3 trouble. */
void fn_1_270(s16 voice)
{
    if (voice == 1) {
        HuAudFXPlay(0x347);
    }
    if (voice == 2) {
        HuAudFXPlay(0x348);
    }
    if (voice == 3) {
        HuAudFXPlay(0x349);
    }
}

/* Builds and shuffles the list of unlocked 4 player minigames; a fixed list of 12 when none is unlocked. */
void fn_1_2D4(void)
{
    s16 list[0x40];
    s16 i;

    lbl_1_bss_3B = 0;
    lbl_1_bss_3C = 0;
    for (i = 0; i < 100; i++) {
        if (MgDataTbl[i].ovl == 0xFFFF) {
            break;
        }
        if (!(MgDataTbl[i].flag & 0x200) && !(MgDataTbl[i].flag & 0x40) && MgDataTbl[i].type == MG_TYPE_4P
            && GWMgUnlockGet(i + 0x2BD)) {
            list[lbl_1_bss_3C++] = i;
        }
    }
    if (lbl_1_bss_3C == 0) {
        OSReport("# --------------------------------------------------\n");
        OSReport("# MINIGAME SELECT :: ERROR!!\n");
        OSReport("# --------------------------------------------------\n");
        list[0] = 0;
        list[1] = 1;
        list[2] = 2;
        list[3] = 3;
        list[4] = 5;
        list[5] = 7;
        list[6] = 8;
        list[7] = 9;
        list[8] = 10;
        list[9] = 11;
        list[10] = 12;
        list[11] = 13;
        lbl_1_bss_3B = 0;
        lbl_1_bss_3C = 12;
    }
    for (i = 0; i < 16; i++) {
        fn_1_F5F8(list, lbl_1_bss_3C);
    }
    for (i = 0; i < lbl_1_bss_3C; i++) {
        lbl_1_bss_AF[i] = list[i];
    }
}

/* Copies the player settings, prints them and finds the winner of the last minigame: the one player with the highest bonus of
 * at least MITSU_WIN_COIN coins. */
void fn_1_534(void)
{
    MITSU_PLAYER *playerP;
    s16 i;
    s16 max;
    s16 num;

    for (i = 0; i < MITSU_PLAYER_MAX; i++) {
        playerP = &lbl_1_bss_53C[i];
        playerP->no = i;
        playerP->grp = GwPlayerConf[playerP->no].grp;
        playerP->iscom = GwPlayerConf[playerP->no].iscom;
        playerP->dif = GwPlayerConf[playerP->no].dif;
        playerP->charNo = GwPlayerConf[playerP->no].charNo;
        playerP->padNo = GwPlayerConf[playerP->no].padNo;
    }
    OSReport("# --------------------------------------------------\n");
    OSReport("# IDX GRP COM DIF CHR PAD - CNT WIN\n");
    for (i = 0; i < MITSU_PLAYER_MAX; i++) {
        playerP = &lbl_1_bss_53C[i];
        OSReport("# %3d %3d %3d %3d %3d %3d - %3d %3d\n", playerP->no, playerP->grp, playerP->iscom, playerP->dif, playerP->charNo,
            playerP->padNo, playerP->faceNum, PlayerMgCoinBonusGet(i));
    }
    OSReport("# --------------------------------------------------\n");
    if (lbl_1_bss_30 == 1) {
        lbl_1_bss_39 = -1;
        for (i = 0, max = 0; i < MITSU_PLAYER_MAX; i++) {
            if (max <= PlayerMgCoinBonusGet(i)) {
                max = PlayerMgCoinBonusGet(i);
            }
        }
        if (max >= MITSU_WIN_COIN) {
            for (i = 0, num = 0; i < MITSU_PLAYER_MAX; i++) {
                if (max == PlayerMgCoinBonusGet(i)) {
                    lbl_1_bss_39 = i;
                    num++;
                }
            }
            if (num != 1) {
                lbl_1_bss_39 = -1;
            }
        }
    }
}

/* Closes all panels and hides the items under them at random. */
void fn_1_810(void)
{
    s16 kind[MITSU_PANEL_MAX];
    s16 i;

    kind[0] = kind[1] = kind[2] = MITSU_KIND_PLAYER0;
    kind[3] = kind[4] = kind[5] = MITSU_KIND_PLAYER0 + 1;
    kind[6] = kind[7] = kind[8] = MITSU_KIND_PLAYER0 + 2;
    kind[9] = kind[10] = kind[11] = MITSU_KIND_PLAYER3;
    kind[12] = kind[13] = MITSU_KIND_PICK1;
    kind[14] = MITSU_KIND_PICK2;
    kind[15] = MITSU_KIND_BOMB;
    kind[16] = MITSU_KIND_WIND;
    for (i = 0; i < 16; i++) {
        fn_1_F5F8(kind, MITSU_PANEL_MAX);
    }
    for (i = 0; i < MITSU_PANEL_MAX; i++) {
        lbl_1_bss_11C[i].openF = FALSE;
        lbl_1_bss_11C[i].kind = kind[i];
    }
}

/* Wind: picks a new layout and shuffles the panels, each with its state, item and item model. */
void fn_1_918(void)
{
    s16 order[MITSU_PANEL_MAX];
    s16 openF[MITSU_PANEL_MAX];
    s16 kind[MITSU_PANEL_MAX];
    HU3D_MODELID mdlId[MITSU_PANEL_MAX];
    s16 i;
    s16 no;

    lbl_1_bss_38 = rand8() % MITSU_LAYOUT_MAX;
    for (i = 0; i < MITSU_PANEL_MAX; i++) {
        order[i] = i;
    }
    for (i = 0; i < 16; i++) {
        fn_1_F5F8(order, MITSU_PANEL_MAX);
    }
    for (i = 0; i < MITSU_PANEL_MAX; i++) {
        openF[i] = lbl_1_bss_11C[i].openF;
        kind[i] = lbl_1_bss_11C[i].kind;
        mdlId[i] = lbl_1_bss_1C->mdlId[i];
    }
    for (i = 0; i < MITSU_PANEL_MAX; i++) {
        no = order[i];
        lbl_1_bss_11C[i].openF = openF[no];
        lbl_1_bss_11C[i].kind = kind[no];
        lbl_1_bss_1C->mdlId[i] = mdlId[no];
    }
}

/* Clears MgModeWork and sets up a new game: layout, faces found, COM memory, items and minigame list. */
void fn_1_AF8(void)
{
    s16 i;

    for (i = 0; i < 256; i++) {
        MgModeWork[i] = 0;
    }
    lbl_1_bss_38 = rand8() % MITSU_LAYOUT_MAX;
    lbl_1_bss_53C[0].faceNum = 0;
    lbl_1_bss_53C[1].faceNum = 0;
    lbl_1_bss_53C[2].faceNum = 0;
    lbl_1_bss_53C[3].faceNum = 0;
    for (i = 0; i < MITSU_PANEL_MAX; i++) {
        lbl_1_bss_9E[i] = 0xFF;
    }
    fn_1_810();
    fn_1_2D4();
}

/* Sets up a new game or restores the one saved by fn_1_11C4, then moves on to the next minigame of the list. When the list is
 * used up, fn_1_2D4 builds a new one, but the loop below copies the saved entries over it again. */
void fn_1_CDC(void)
{
    s16 i;
    s16 ofs;

    if (lbl_1_bss_30 == 0) {
        fn_1_AF8();
    } else {
        lbl_1_bss_38 = MgModeWork[0];
        lbl_1_bss_53C[0].faceNum = MgModeWork[1];
        lbl_1_bss_53C[1].faceNum = MgModeWork[2];
        lbl_1_bss_53C[2].faceNum = MgModeWork[3];
        lbl_1_bss_53C[3].faceNum = MgModeWork[4];
        for (i = 0, ofs = 5; i < MITSU_PANEL_MAX; i++) {
            lbl_1_bss_11C[i].openF = MgModeWork[ofs++];
            lbl_1_bss_11C[i].kind = MgModeWork[ofs++];
        }
        lbl_1_bss_3B = MgModeWork[0x64];
        lbl_1_bss_3C = MgModeWork[0x65];
        lbl_1_bss_3B++;
        if (lbl_1_bss_3B >= lbl_1_bss_3C) {
            fn_1_2D4();
        }
        for (i = 0, ofs = 0x66; i < lbl_1_bss_3C; i++) {
            lbl_1_bss_AF[i] = MgModeWork[ofs++];
        }
        for (i = 0, ofs = 0xC8; i < MITSU_PANEL_MAX; i++) {
            lbl_1_bss_9E[i] = MgModeWork[ofs++];
        }
    }
    fn_1_534();
    OSReport("# --------------------------------------------------\n");
    for (i = 0; i < lbl_1_bss_3C; i++) {
        if (i == lbl_1_bss_3B) {
            OSReport("# %3d \x81\xA9\n", lbl_1_bss_AF[i] + 0x2BD); /* with a left arrow (SJIS) */
        } else {
            OSReport("# %3d\n", lbl_1_bss_AF[i] + 0x2BD);
        }
    }
    OSReport("# --------------------------------------------------\n");
}

/* Saves the game state to MgModeWork before a minigame starts. */
void fn_1_11C4(void)
{
    s16 i;
    s16 ofs;

    MgModeWork[0] = (u8)lbl_1_bss_38;
    MgModeWork[1] = (u8)lbl_1_bss_53C[0].faceNum;
    MgModeWork[2] = (u8)lbl_1_bss_53C[1].faceNum;
    MgModeWork[3] = (u8)lbl_1_bss_53C[2].faceNum;
    MgModeWork[4] = (u8)lbl_1_bss_53C[3].faceNum;
    for (i = 0, ofs = 5; i < MITSU_PANEL_MAX; i++) {
        MgModeWork[ofs++] = lbl_1_bss_11C[i].openF;
        MgModeWork[ofs++] = lbl_1_bss_11C[i].kind;
    }
    MgModeWork[0x64] = lbl_1_bss_3B;
    MgModeWork[0x65] = lbl_1_bss_3C;
    for (i = 0, ofs = 0x66; i < lbl_1_bss_3C; i++) {
        MgModeWork[ofs++] = lbl_1_bss_AF[i];
    }
    for (i = 0, ofs = 0xC8; i < MITSU_PANEL_MAX; i++) {
        MgModeWork[ofs++] = lbl_1_bss_9E[i];
    }
}

/* Creates the light. */
void fn_1_13CC(void)
{
    HU3D_LIGHTID lightId = Hu3DGLightCreate(0.0f, 100.0f, 100.0f, 0.0f, -1.0f, -1.0f, 255, 255, 255);

    Hu3DGLightInfinitytSet(lightId);
    Hu3DGLightStaticSet(lightId, TRUE);
}

/* Creates the shadow. */
void fn_1_1460(void)
{
    HuVecF shadow[3] = { { 0.0f, 5000.0f, 100.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } }; /* position, up, target */

    Hu3DShadowCreate(30.0f, 10.0f, 10000.0f);
    Hu3DShadowPosSet(&shadow[0], &shadow[1], &shadow[2]);
}

/* Camera callback: shakes position and target at random; the strength rises and falls over maxTime. */
void fn_1_1504(OMOBJ *obj)
{
    HuVecF pos;
    HuVecF up;
    HuVecF target;
    MITSU_SHAKE *work = &lbl_1_bss_F0;
    f32 power;

    memcpy(&pos, &work->pos, sizeof(HuVecF));
    memcpy(&up, &work->up, sizeof(HuVecF));
    memcpy(&target, &work->target, sizeof(HuVecF));
    power = fn_1_F348(0.0f, work->power, work->time, work->maxTime);
    pos.x += power * frandf();
    pos.y += power * frandf();
    pos.z += power * frandf();
    target.x += power * frandf();
    target.y += power * frandf();
    target.z += power * frandf();
    Hu3DCameraPosSetV(1, &pos, &up, &target);
    if (++work->time > work->maxTime) {
        Hu3DCameraPosSetV(1, &work->pos, &work->up, &work->target);
        obj->objFunc = NULL;
    }
}

/* Starts a camera shake. */
void fn_1_16A8(f32 power, s16 maxTime)
{
    OMOBJ *obj = lbl_1_bss_20;
    MITSU_SHAKE *work = &lbl_1_bss_F0;

    Hu3DCameraPosGet(1, &work->pos, &work->up, &work->target);
    work->power = power;
    work->time = 0;
    work->maxTime = maxTime;
    obj->objFunc = fn_1_1504;
}

/* Starts a camera motion: 0 the intro flight, 1 only its last frame, 2 the flight to the chest. */
void fn_1_1728(s16 mode)
{
    OMOBJ *obj = lbl_1_bss_20;

    switch (mode) {
        case 0:
            obj->mdlId[0] = Hu3DModelCameraCreate(obj->mtnId[0], 1);
            Hu3DCameraMotionStart(obj->mdlId[0], 1);
            break;
        case 1:
            obj->mdlId[0] = Hu3DModelCameraCreate(obj->mtnId[0], 1);
            Hu3DCameraMotionStart(obj->mdlId[0], 1);
            Hu3DMotionTimeSet(obj->mdlId[0], Hu3DMotionMotionMaxTimeGet(obj->mtnId[0]));
            break;
        case 2:
            Hu3DCameraMotionOff(obj->mdlId[0]);
            obj->mdlId[1] = Hu3DModelCameraCreate(obj->mtnId[1], 1);
            Hu3DCameraMotionStart(obj->mdlId[1], 1);
            break;
    }
    if (mode == 0 && lbl_1_bss_30 == 0) {
        Hu3DModelAttrReset(obj->mdlId[2], MITSU_ATTR_DISPOFF);
        Hu3DMotionShiftSet(obj->mdlId[2], obj->mtnId[2], 0.0f, 0.0f, 0);
    }
}

/* Camera setup: mtnId 0 the intro flight, 1 the flight to the chest; mdlId[2] is the opening model, new game only. */
void fn_1_1890(OMOBJ *obj)
{
    Hu3DCameraCreate(1);
    obj->mtnId[0] = Hu3DMotionCreate(HuDataSelHeapReadNum(0xC0001F, HU_MEMNUM_OVL, HEAP_DATA));
    obj->mtnId[1] = Hu3DMotionCreate(HuDataSelHeapReadNum(0xC00020, HU_MEMNUM_OVL, HEAP_DATA));
    if (lbl_1_bss_30 == 0) {
        obj->mdlId[2] = MITSU_MODEL_CREATE(0xC0001C);
        obj->mtnId[2] = Hu3DMotionIDGet(obj->mdlId[2]);
        Hu3DModelAttrSet(obj->mdlId[2], MITSU_ATTR_DISPOFF);
    }
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Particle hook of the glitter trail: starts up to 2 particles a frame around particleP->pos while dataCnt is 0. The vel of a
 * particle is not a vector here: x = age, y = life time in frames, z = fall speed. */
void fn_1_196C(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx)
{
    HU3D_PARTICLE_DATA *data;
    s16 i;
    s16 num = 0;

    if (particleP->count == 0) {
        for (i = 0, data = particleP->data; i < particleP->maxCnt; i++, data++) {
            data->time = 0;
        }
    }
    for (i = 0, data = particleP->data; i < particleP->maxCnt; i++, data++) {
        if (data->time == 0 && num <= 1 && particleP->dataCnt == 0) {
            num++;
            data->time = 1;
            data->vel.x = 0.0f;
            data->vel.y = (u32)frandmod(30) + 60;
            data->vel.z = (u32)frandmod(2) + 2;
            data->pos.x = particleP->pos.x + (u32)frandmod(100) - 50.0f;
            data->pos.y = particleP->pos.y + (u32)frandmod(100) - 50.0f;
            data->pos.z = particleP->pos.z + (u32)frandmod(100) - 50.0f;
        } else {
            data->pos.y -= data->vel.z;
            data->scale = (u32)frandmod(30);
            if ((data->vel.x += 1.0f) > data->vel.y) {
                data->time = 0;
                data->scale = 0.0f;
            }
        }
    }
    DCFlushRangeNoSync(particleP->data, particleP->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* Turns the glitter trail on or off and moves it; pos may be NULL. */
void fn_1_1C04(s16 onF, HuVecF *pos)
{
    OMOBJ *obj = lbl_1_bss_24;
    HU3D_MODEL *modelP = &Hu3DData[obj->mdlId[0]];
    HU3D_PARTICLE *particleP = modelP->hookData;

    if (onF) {
        particleP->dataCnt = 0;
        Hu3DModelAttrReset(obj->mdlId[0], MITSU_ATTR_DISPOFF);
    } else {
        particleP->dataCnt = 1;
    }
    if (pos) {
        particleP->pos.x = pos->x;
        particleP->pos.y = pos->y;
        particleP->pos.z = pos->z;
    }
}

/* Glitter trail setup. */
void fn_1_1CC4(OMOBJ *obj)
{
    ANIMDATA *anim;

    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->work[2] = 0;
    obj->work[3] = 0;
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xC00036, HU_MEMNUM_OVL, HEAP_DATA));
    obj->mdlId[0] = Hu3DParticleCreate(anim, 128);
    Hu3DModelPosSet(obj->mdlId[0], 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(obj->mdlId[0], 1.0f, 1.0f, 1.0f);
    Hu3DModelAttrSet(obj->mdlId[0], MITSU_ATTR_DISPOFF);
    Hu3DParticleHookSet(obj->mdlId[0], fn_1_196C);
    Hu3DParticleBlendModeSet(obj->mdlId[0], 1);
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Plays the next of the 5 effect models 0xC0001D at a model. Unused. */
void fn_1_1DEC(HU3D_MODELID modelId, f32 ofsY)
{
    HuVecF pos;
    OMOBJ *obj = lbl_1_bss_2C;
    s16 no = obj->work[EFFECT_WORK_NEXT0];

    Hu3DModelPosGet(modelId, &pos);
    Hu3DModelPosSet(obj->mdlId[no], pos.x, pos.y + ofsY, pos.z);
    Hu3DModelAttrReset(obj->mdlId[no], MITSU_ATTR_DISPOFF);
    Hu3DMotionShiftSet(obj->mdlId[no], obj->mtnId[no], 0.0f, 0.0f, 0);
    obj->work[EFFECT_WORK_NEXT0]++;
    obj->work[EFFECT_WORK_NEXT0] %= 5;
    lbl_1_bss_88 = 1;
}

/* Plays the next of the 17 effect models 0xC0001E at a model: a panel opens. */
void fn_1_1EFC(HU3D_MODELID modelId, f32 ofsY)
{
    HuVecF pos;
    OMOBJ *obj = lbl_1_bss_2C;
    s16 no = obj->work[EFFECT_WORK_NEXT1] + 5;

    Hu3DModelPosGet(modelId, &pos);
    Hu3DModelPosSet(obj->mdlId[no], pos.x, pos.y + ofsY, pos.z);
    Hu3DModelAttrReset(obj->mdlId[no], MITSU_ATTR_DISPOFF);
    Hu3DMotionShiftSet(obj->mdlId[no], obj->mtnId[no], 0.0f, 0.0f, 0);
    obj->work[EFFECT_WORK_NEXT1]++;
    obj->work[EFFECT_WORK_NEXT1] %= 17;
    lbl_1_bss_88 = 1;
}

/* Effect callback: hides the effects whose motion has ended. */
void fn_1_2010(OMOBJ *obj)
{
    s16 unused[12] = { 100, 120, 140, 100, 100, 140, 150, 50, 70, 50, 100, 50 }; /* never read, kept from the original */
    s16 i;

    if (lbl_1_bss_88 == 0) {
        for (i = 0; i < 22; i++) {
            if (Hu3DMotionEndCheck(obj->mdlId[i])) {
                Hu3DModelAttrSet(obj->mdlId[i], MITSU_ATTR_DISPOFF);
            }
        }
    }
    lbl_1_bss_88 = 0;
}

/* Effect setup: models 0 to 4 for fn_1_1DEC, 5 to 21 for fn_1_1EFC. */
void fn_1_2118(OMOBJ *obj)
{
    s16 i;

    for (i = 0; i < 5; i++) {
        obj->mdlId[i] = MITSU_MODEL_CREATE(0xC0001D);
        obj->mtnId[i] = Hu3DMotionIDGet(obj->mdlId[i]);
        Hu3DModelAttrSet(obj->mdlId[i], 0x400000 | MITSU_ATTR_DISPOFF);
        lbl_1_bss_8A[i].time = 0;
        lbl_1_bss_8A[i].maxTime = rand8() % 180 + 300;
    }
    for (i = 5; i < 22; i++) {
        obj->mdlId[i] = MITSU_MODEL_CREATE(0xC0001E);
        obj->mtnId[i] = Hu3DMotionIDGet(obj->mdlId[i]);
        Hu3DModelAttrSet(obj->mdlId[i], MITSU_ATTR_DISPOFF);
    }
    obj->objFunc = fn_1_2010;
    omSetStatBit(obj, 0x100);
}

/* Turns the background models of lbl_1_bss_28 on or off. */
void fn_1_22C0(s16 onF)
{
    lbl_1_bss_28->work[FISH_WORK_ON] = onF;
}

/* Background callback: hides models whose motion has ended; while turned on, starts each of the 5 models of the next row (of
 * rows 0 to 2) with a chance of 1 in 5 every 120 frames. */
void fn_1_22D8(OMOBJ *obj)
{
    s16 i;
    s16 no;

    if (lbl_1_bss_3E == 0) {
        for (i = 0; i < 20; i++) {
            if (Hu3DMotionEndCheck(obj->mdlId[i])) {
                Hu3DModelAttrSet(obj->mdlId[i], MITSU_ATTR_DISPOFF);
            }
        }
    }
    if (obj->work[FISH_WORK_ON] != 0) {
        if (++obj->work[FISH_WORK_TIME] >= 120) {
            obj->work[FISH_WORK_TIME] = 0;
            for (i = 0; i < 5; i++) {
                no = i + obj->work[FISH_WORK_ROW] * 5;
                if (rand8() % 5 == 0) {
                    Hu3DModelAttrReset(obj->mdlId[no], MITSU_ATTR_DISPOFF);
                    Hu3DMotionShiftSet(obj->mdlId[no], obj->mtnId[no], 0.0f, 0.0f, 0);
                }
            }
            obj->work[FISH_WORK_ROW]++;
            obj->work[FISH_WORK_ROW] %= 3;
        }
        obj->work[FISH_WORK_WAIT]++;
        if (obj->work[FISH_WORK_WAIT] > 400) {
            obj->work[FISH_WORK_WAIT] = 400;
        }
    }
    lbl_1_bss_3E = 0;
}

/* Shows the whole last row of background models at once, at most every 360 frames. Unused. */
void fn_1_24A4(void)
{
    OMOBJ *obj = lbl_1_bss_28;
    s16 i;
    s16 no;

    if (obj->work[FISH_WORK_ON] != 0 && obj->work[FISH_WORK_WAIT] > 360) {
        obj->work[FISH_WORK_WAIT] = 0;
        for (i = 0; i < 5; i++) {
            no = i + 15;
            Hu3DModelAttrReset(obj->mdlId[no], MITSU_ATTR_DISPOFF);
            Hu3DMotionShiftSet(obj->mdlId[no], obj->mtnId[no], 0.0f, 0.0f, 0);
        }
    }
    lbl_1_bss_3E = 1;
}

/* Background setup: 4 rows of the 5 models 0xC00015 to 0xC00019, all hidden; on at once when back from a minigame. */
void fn_1_258C(OMOBJ *obj)
{
    s16 i;

    for (i = 0; i < 20; i++) {
        obj->mdlId[i] = MITSU_MODEL_CREATE(0xC00015 + i % 5);
        obj->mtnId[i] = Hu3DMotionIDGet(obj->mdlId[i]);
        Hu3DModelAttrSet(obj->mdlId[i], MITSU_ATTR_DISPOFF);
    }
    fn_1_22C0(lbl_1_bss_30);
    obj->work[FISH_WORK_WAIT] = 400;
    obj->objFunc = fn_1_22D8;
    omSetStatBit(obj, 0x100);
}

/* Stage callback: runs the intro motion of mdlId[1] until frame 91, then loops frames 91 to 270. */
void fn_1_26A4(OMOBJ *obj)
{
    if (++obj->work[STAGE_WORK_TIME] >= 5) {
        Hu3DModelAttrReset(obj->mdlId[2], MITSU_ATTR_DISPOFF);
        if (Hu3DMotionTimeGet(obj->mdlId[1]) >= 91.0f) {
            Hu3DMotionTimeSet(obj->mdlId[1], 91.0f);
            Hu3DMotionStartEndSet(obj->mdlId[1], 91.0f, 270.0f);
            obj->work[STAGE_WORK_TIME] = 0;
            obj->objFunc = NULL;
        }
    }
}

/* Starts the intro motion of the stage; new game only. */
void fn_1_2760(void)
{
    OMOBJ *obj = lbl_1_bss_4;

    if (lbl_1_bss_30 == 0) {
        Hu3DModelAttrReset(obj->mdlId[1], HU3D_MOTATTR_PAUSE);
        Hu3DMotionShiftSet(obj->mdlId[1], obj->mtnId[1], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
        obj->work[STAGE_WORK_TIME] = 0;
        obj->objFunc = fn_1_26A4;
    }
}

/* Stage callback: wobbles the chest for 90 frames. */
void fn_1_2800(OMOBJ *obj)
{
    f32 value = 0.0f;

    if (++obj->work[STAGE_WORK_TIME] >= 10) {
        obj->work[STAGE_WORK_TIME] = 0;
    }
    value = fn_1_F424(0.0f, lbl_1_bss_40, obj->work[STAGE_WORK_TIME], 10.0f);
    Hu3DMotionForceSet(obj->mdlId[3], "cube90", 0x200, value);
    if (++obj->work[STAGE_WORK_SHAKETIME] >= 90) {
        obj->work[STAGE_WORK_SHAKETIME] = 0;
        Hu3DMotionNoMotReset(obj->mdlId[3], "cube90", 0x200);
        obj->objFunc = NULL;
    }
}

/* Starts (with sound) or stops the wobble of the chest. */
void fn_1_2908(s16 onF)
{
    OMOBJ *obj = lbl_1_bss_4;

    if (onF == 0) {
        Hu3DMotionNoMotReset(obj->mdlId[3], "cube90", 0x200);
        obj->objFunc = NULL;
    } else {
        HuAudFXPlay(0x3C6);
        lbl_1_bss_40 = 1.0f;
        obj->work[STAGE_WORK_TIME] = 0;
        obj->work[STAGE_WORK_SHAKETIME] = 0;
        obj->work[2] = 0;
        obj->objFunc = fn_1_2800;
    }
}

/* Opens the chest. */
void fn_1_29B0(void)
{
    OMOBJ *obj = lbl_1_bss_4;

    HuAudFXPlay(0x3C5);
    Hu3DMotionShapeSet(obj->mdlId[3], obj->mtnId[3]);
    Hu3DModelAttrReset(obj->mdlId[3], HU3D_MOTATTR_SHAPE_REV);
}

/* Shows or hides the chest. */
void fn_1_2A10(s16 dispF)
{
    OMOBJ *obj = lbl_1_bss_4;

    if (dispF == 0) {
        Hu3DModelAttrSet(obj->mdlId[3], MITSU_ATTR_DISPOFF);
    } else {
        Hu3DModelAttrReset(obj->mdlId[3], MITSU_ATTR_DISPOFF);
    }
}

/* Stage setup: mdlId 0 stage, 1 Cheep Cheep path with 2 hooked to it, 3 chest, 4 more of the stage. */
void fn_1_2A74(OMOBJ *obj)
{
    obj->mdlId[0] = MITSU_MODEL_CREATE(0xC00001);
    obj->mtnId[0] = Hu3DMotionShapeIDGet(obj->mdlId[0]);
    Hu3DMotionShapeSet(obj->mdlId[0], obj->mtnId[0]);
    Hu3DModelAttrSet(obj->mdlId[0], HU3D_MOTATTR_SHAPE_LOOP);
    Hu3DModelShadowMapSet(obj->mdlId[0]);
    obj->mdlId[1] = MITSU_MODEL_CREATE(0xC00002);
    obj->mtnId[1] = Hu3DMotionIDGet(obj->mdlId[1]);
    obj->mdlId[2] = MITSU_MODEL_CREATE(0xC00030);
    obj->mtnId[2] = MITSU_MOTION_CREATE(obj->mdlId[2], 0xC00031);
    obj->mtnId[4] = MITSU_MOTION_CREATE(obj->mdlId[2], 0xC00033);
    Hu3DModelScaleSet(obj->mdlId[2], 3.0f, 3.0f, 3.0f);
    Hu3DMotionShiftSet(obj->mdlId[2], obj->mtnId[2], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    Hu3DModelHookSet(obj->mdlId[1], "pukupuku", obj->mdlId[2]);
    if (lbl_1_bss_30 == 0) {
        Hu3DModelAttrSet(obj->mdlId[1], HU3D_MOTATTR_PAUSE);
        Hu3DModelAttrSet(obj->mdlId[2], MITSU_ATTR_DISPOFF);
    } else {
        Hu3DMotionShiftSet(obj->mdlId[1], obj->mtnId[1], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
        Hu3DMotionShiftStartEndSet(obj->mdlId[1], 91.0f, 270.0f);
    }
    obj->mdlId[3] = MITSU_MODEL_CREATE(0xC00013);
    obj->mtnId[3] = Hu3DMotionShapeIDGet(obj->mdlId[3]);
    Hu3DMotionShapeTimeSet(obj->mdlId[3], 0.0f);
    Hu3DModelAttrSet(obj->mdlId[3], HU3D_MOTATTR_SHAPE_REV);
    obj->mdlId[4] = MITSU_MODEL_CREATE(0xC00003);
    if (lbl_1_bss_30 == 1) {
        fn_1_2A10(FALSE);
    }
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Host callback: walks to the chest in 180 frames, shrinks a little, turns to the front and idles after 240. */
void fn_1_2D90(OMOBJ *obj)
{
    HuVecF path[2] = { { 0.0f, 0.0f, -520.0f }, { -200.0f, 0.0f, -1150.0f } }; /* start, end */
    HuVecF pos;
    f32 scale;

    fn_1_FEF8(obj->mdlId[0], &path[0], &path[1], obj->work[CHAR_WORK_TIME], 180.0f, 10.0f);
    scale = fn_1_F21C(0.8f, 0.9f, obj->work[CHAR_WORK_TIME], 180.0f);
    Hu3DModelScaleSet(obj->mdlId[0], scale, scale, scale);
    Hu3DModelPosGet(obj->mdlId[0], &pos);
    if (pos.z <= -620.0f) {
        pos.y -= 3.0f;
        if (pos.y < 0.0f) {
            pos.y = 0.0f;
        }
    }
    Hu3DModelPosSetV(obj->mdlId[0], &pos);
    if (++obj->work[CHAR_WORK_TIME] > 240) {
        Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[MITSU_HOSTMTN_IDLE], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
        obj->objFunc = NULL;
    }
}

/* The host walks to the chest. */
void fn_1_2F84(void)
{
    OMOBJ *obj = lbl_1_bss_8;

    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[MITSU_HOSTMTN_WALK], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
    obj->work[CHAR_WORK_TIME] = 0;
    obj->objFunc = fn_1_2D90;
}

/* Host callback: starts the next motion when the current one ends. */
void fn_1_2FFC(OMOBJ *obj)
{
    if (Hu3DMotionEndCheck(obj->mdlId[0])) {
        Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[obj->work[CHAR_WORK_NEXTMTN]], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
        obj->work[CHAR_WORK_NEXTMTN] = 0;
        obj->objFunc = NULL;
    }
}

/* Starts a host motion; nextMtnNo follows when it ends, -1 = none. */
void fn_1_3084(s16 mtnNo, f32 shiftTime, u32 attr, s16 nextMtnNo)
{
    OMOBJ *obj = lbl_1_bss_8;

    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[mtnNo], 0.0f, shiftTime, attr);
    if (nextMtnNo != -1) {
        obj->work[CHAR_WORK_NEXTMTN] = nextMtnNo;
        obj->objFunc = fn_1_2FFC;
    }
}

/* Host setup. */
void fn_1_311C(OMOBJ *obj)
{
    obj->mdlId[0] = MITSU_MODEL_CREATE(0xC00025);
    obj->mtnId[MITSU_HOSTMTN_IDLE] = MITSU_MOTION_CREATE(obj->mdlId[0], 0xC00026);
    obj->mtnId[MITSU_HOSTMTN_WALK] = MITSU_MOTION_CREATE(obj->mdlId[0], 0xC00027);
    obj->mtnId[MITSU_HOSTMTN_TALK] = MITSU_MOTION_CREATE(obj->mdlId[0], 0xC00028);
    obj->mtnId[MITSU_HOSTMTN_CHEER] = MITSU_MOTION_CREATE(obj->mdlId[0], 0xC00029);
    obj->mtnId[MITSU_HOSTMTN_BYE] = MITSU_MOTION_CREATE(obj->mdlId[0], 0xC0002A);
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[MITSU_HOSTMTN_IDLE], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    Hu3DModelPosSetV(obj->mdlId[0], &lbl_1_data_10[4]);
    Hu3DModelRotSetV(obj->mdlId[0], &lbl_1_data_4C[4]);
    Hu3DModelScaleSet(obj->mdlId[0], 0.7f, 0.7f, 0.7f);
    Hu3DModelShadowSet(obj->mdlId[0]);
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Player callback: starts the next motion when the current one ends. */
void fn_1_32F4(OMOBJ *obj)
{
    if (Hu3DMotionEndCheck(obj->mdlId[0])) {
        CharMotionShiftSet(obj->work[CHAR_WORK_CHARNO], obj->mtnId[obj->work[CHAR_WORK_NEXTMTN]], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
        obj->work[CHAR_WORK_NEXTMTN] = 0;
        obj->objFunc = NULL;
    }
}

/* Starts a player motion; nextMtnNo follows when it ends, -1 = none. MITSU_MTN_START comes with the voice. */
void fn_1_337C(s16 playerNo, s16 mtnNo, f32 shiftTime, u32 attr, s16 nextMtnNo)
{
    OMOBJ *obj = lbl_1_data_0[playerNo];

    if (mtnNo == MITSU_MTN_START && obj->work[CHAR_WORK_CHARNO] <= 11) {
        fn_1_1D4(obj->work[CHAR_WORK_CHARNO]);
    }
    CharMotionShiftSet(obj->work[CHAR_WORK_CHARNO], obj->mtnId[mtnNo], 0.0f, shiftTime, attr);
    if (nextMtnNo != -1) {
        obj->work[CHAR_WORK_NEXTMTN] = nextMtnNo;
        obj->objFunc = fn_1_32F4;
    }
}

/* Puts the winner on the chest with a jump and a rumble. */
void fn_1_34D0(s16 winnerNo)
{
    OMOBJ *obj;
    s16 i;
    s16 unused;

    for (i = 0, unused = 0; i < MITSU_PLAYER_MAX; i++) {
        obj = lbl_1_data_0[i];
        if (i == winnerNo) {
            Hu3DModelPosSet(obj->mdlId[0], 0.0f, 65.0f, -1320.0f);
            Hu3DModelRotSet(obj->mdlId[0], 0.0f, 0.0f, 0.0f);
            fn_1_337C(obj->work[CHAR_WORK_NO], MITSU_MTN_JUMP, 10.0f, 0, -1);
            omVibrate(i, 20, 20, 0);
            obj->objFunc = NULL;
        }
    }
}

/* Ceremony flight callback: a bezier from right to left and back in 150 of 210 frames each; every pass gets a new random
 * control point behind or in front of the chest. The flyer (row 3) has a sound that follows it. */
void fn_1_3610(OMOBJ *obj)
{
    f32 unused = 250.0f;
    HuVecF path[2] = { { 1000.0f, 0.0f, -1700.0f }, { -1000.0f, 0.0f, -1700.0f } }; /* right, left */
    HuVecF pos;

    if (obj->work[FLY_WORK_DIR] == 0) {
        fn_1_10318(obj->mdlId[0], &path[0], &lbl_1_bss_48[obj->work[FLY_WORK_NO]], &path[1], lbl_1_bss_78[obj->work[FLY_WORK_NO]], 150.0f, 0.0f);
    } else {
        fn_1_10318(obj->mdlId[0], &path[1], &lbl_1_bss_48[obj->work[FLY_WORK_NO]], &path[0], lbl_1_bss_78[obj->work[FLY_WORK_NO]], 150.0f, 0.0f);
    }
    if (++lbl_1_bss_78[obj->work[FLY_WORK_NO]] > 210.0f) {
        if (obj->work[FLY_WORK_NO] == 3) {
            lbl_1_data_434[MITSU_SE_FLYER] = fn_1_0(obj->mdlId[0], 0x3C3);
        }
        obj->work[FLY_WORK_DIR]++;
        obj->work[FLY_WORK_DIR] %= 2;
        obj->work[2] = 0;
        lbl_1_bss_78[obj->work[FLY_WORK_NO]] = 0.0f;
        lbl_1_bss_48[obj->work[FLY_WORK_NO]].x = 500 - rand8();
        lbl_1_bss_48[obj->work[FLY_WORK_NO]].y = rand8() % 20 + 190;
        if (rand8() % 2 == 0) {
            lbl_1_bss_48[obj->work[FLY_WORK_NO]].z = rand8() - 600;
        } else {
            lbl_1_bss_48[obj->work[FLY_WORK_NO]].z = -1750 - rand8();
        }
        Hu3DModelPosGet(obj->mdlId[0], &pos);
        pos.y = lbl_1_bss_48[obj->work[FLY_WORK_NO]].y;
        Hu3DModelPosSetV(obj->mdlId[0], &pos);
    }
    if (obj->work[FLY_WORK_NO] == 3) {
        fn_1_E4(obj->mdlId[0], lbl_1_data_434[MITSU_SE_FLYER]);
    }
}

/* Starts the ceremony flight (fn_1_3610) of the three losers, 20 frames apart, and of the flyer with its sound, 100 frames
 * late. FLY_WORK_DIR overwrites the character number of the losers. */
void fn_1_3B10(s16 winnerNo)
{
    OMOBJ *obj;
    HuVecF pos;
    s16 i;
    s16 flyNo;

    for (i = 0, flyNo = 0; i < MITSU_PLAYER_MAX; i++) {
        obj = lbl_1_data_0[i];
        if (i != winnerNo) {
            Hu3DModelPosSet(obj->mdlId[0], 0.0f, 200.0f, 0.0f);
            Hu3DModelRotSet(obj->mdlId[0], 0.0f, 0.0f, 0.0f);
            fn_1_337C(i, MITSU_MTN_FLY, 0.0f, HU3D_MOTATTR_LOOP, -1);
            obj->work[FLY_WORK_DIR] = 0;
            obj->work[2] = 0;
            obj->work[FLY_WORK_NO] = flyNo++;
            obj->objFunc = fn_1_3610;
            lbl_1_bss_78[obj->work[FLY_WORK_NO]] = flyNo * -20;
            lbl_1_bss_48[obj->work[FLY_WORK_NO]].x = 500 - rand8();
            lbl_1_bss_48[obj->work[FLY_WORK_NO]].y = rand8() % 20 + 190;
            if (rand8() % 2 == 0) {
                lbl_1_bss_48[obj->work[FLY_WORK_NO]].z = rand8() - 500;
            } else {
                lbl_1_bss_48[obj->work[FLY_WORK_NO]].z = -1750 - rand8();
            }
            Hu3DModelPosGet(obj->mdlId[0], &pos);
            pos.y = lbl_1_bss_48[obj->work[FLY_WORK_NO]].y;
            Hu3DModelPosSetV(obj->mdlId[0], &pos);
        }
    }
    Hu3DModelPosSet(lbl_1_bss_C->mdlId[0], 0.0f, 200.0f, 0.0f);
    Hu3DModelAttrReset(lbl_1_bss_C->mdlId[0], MITSU_ATTR_DISPOFF);
    lbl_1_bss_C->work[FLY_WORK_DIR] = 0;
    lbl_1_bss_C->work[2] = 0;
    lbl_1_bss_C->work[FLY_WORK_NO] = 3;
    lbl_1_bss_78[lbl_1_bss_C->work[FLY_WORK_NO]] = -100.0f;
    lbl_1_bss_48[lbl_1_bss_C->work[FLY_WORK_NO]].x = 500 - rand8();
    lbl_1_bss_48[lbl_1_bss_C->work[FLY_WORK_NO]].y = rand8() % 20 + 190;
    if (rand8() % 2 == 0) {
        lbl_1_bss_48[lbl_1_bss_C->work[FLY_WORK_NO]].z = rand8() - 600;
    } else {
        lbl_1_bss_48[lbl_1_bss_C->work[FLY_WORK_NO]].z = -1750 - rand8();
    }
    Hu3DModelPosGet(lbl_1_bss_C->mdlId[0], &pos);
    pos.y = lbl_1_bss_48[lbl_1_bss_C->work[FLY_WORK_NO]].y;
    Hu3DModelPosSetV(lbl_1_bss_C->mdlId[0], &pos);
    lbl_1_data_434[MITSU_SE_FLYER] = fn_1_0(lbl_1_bss_C->mdlId[0], 0x3C3);
    lbl_1_bss_C->objFunc = fn_1_3610;
}

/* Player setup: model, the motions MITSU_MTN_* and the start position. */
void fn_1_41C8(OMOBJ *obj)
{
    s16 playerNo = obj->work[CHAR_WORK_NO];
    s16 charNo = obj->work[CHAR_WORK_CHARNO];
    u32 motion[10] = { 0xB00000, 0xB00006, 0xB00018, 0xAA0021, 0xB0001D, 0xB0001E, 0xB00028, 0xB0001B, 0xAA008E, 0 };

    obj->mdlId[0] = CharModelMotListCreate(charNo, 16, motion, obj->mtnId);
    fn_1_337C(playerNo, MITSU_MTN_IDLE, 0.0f, HU3D_MOTATTR_LOOP, -1);
    Hu3DModelPosSetV(obj->mdlId[0], &lbl_1_data_10[playerNo]);
    Hu3DModelRotSetV(obj->mdlId[0], &lbl_1_data_4C[playerNo]);
    Hu3DModelScaleSet(obj->mdlId[0], 0.6f, 0.6f, 0.6f);
    Hu3DModelShadowSet(obj->mdlId[0]);
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Flyer setup; hidden until the ceremony (fn_1_3B10). */
void fn_1_4358(OMOBJ *obj)
{
    obj->mdlId[0] = MITSU_MODEL_CREATE(0xC00034);
    obj->mtnId[0] = MITSU_MOTION_CREATE(obj->mdlId[0], 0xC00035);
    Hu3DModelPosSet(obj->mdlId[0], 0.0f, 100.0f, 0.0f);
    Hu3DModelAttrSet(obj->mdlId[0], MITSU_ATTR_DISPOFF);
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[0], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Picker callback: slides in from above or out to the left. */
void fn_1_4454(OMOBJ *obj)
{
    f32 pos;

    switch ((s32)obj->work[PICKER_WORK_MODE]) {
        case 0:
            pos = fn_1_F260(-380.0f, 220.0f, obj->work[PICKER_WORK_TIME], obj->work[PICKER_WORK_MAXTIME]);
            HuSprGrpPosSet(obj->work[PICKER_WORK_GRP], 288.0f, pos);
            break;
        case 1:
            pos = fn_1_F500(288.0f, -312.0f, obj->work[PICKER_WORK_TIME], obj->work[PICKER_WORK_MAXTIME]);
            HuSprGrpPosSet(obj->work[PICKER_WORK_GRP], pos, 220.0f);
            break;
    }
    if (++obj->work[PICKER_WORK_TIME] > obj->work[PICKER_WORK_MAXTIME]) {
        obj->objFunc = NULL;
    }
}

/* Picker command: 0 slide in and shuffle, 1 slide out, 2 stop on the chosen game and play its movie. */
void fn_1_45D4(s16 mode)
{
    OMOBJ *obj = lbl_1_bss_10;

    if (mode == 0) {
        if (lbl_1_data_434[MITSU_SE_ROULETTE] == -1) {
            lbl_1_data_434[MITSU_SE_ROULETTE] = HuAudFXPlay(0x3AE);
        }
        fn_1_11D94(MITSU_ROULETTE_SHUFFLE);
    }
    if (mode == 2) {
        if (lbl_1_data_434[MITSU_SE_ROULETTE] != -1) {
            HuAudFXStop(lbl_1_data_434[MITSU_SE_ROULETTE]);
        }
        lbl_1_data_434[MITSU_SE_ROULETTE] = -1;
        HuAudFXPlay(0x3AF);
        fn_1_11D94(MITSU_ROULETTE_OPEN);
    } else {
        HuAudFXPlay(0x3B0);
        obj->work[PICKER_WORK_MODE] = mode;
        obj->work[PICKER_WORK_TIME] = 0;
        obj->work[PICKER_WORK_MAXTIME] = 30;
        obj->objFunc = fn_1_4454;
        if (mode == 0) {
            HuSprGrpAttrReset(obj->work[PICKER_WORK_GRP], HUSPR_ATTR_DISPOFF);
        }
    }
}

/* Picker setup: the pictures of fn_1_11B14 plus the frame, hidden until fn_1_45D4. */
void fn_1_46E8(OMOBJ *obj)
{
    HUSPR_GROUPID grpId;
    HUSPRID sprId;
    ANIMDATA *anim;

    grpId = fn_1_11B14(lbl_1_bss_0, lbl_1_bss_3C, lbl_1_bss_AF, lbl_1_bss_3B);
    obj->work[PICKER_WORK_GRP] = grpId;
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xC00024, HU_MEMNUM_OVL, HEAP_DATA));
    sprId = HuSprCreate(anim, 100, 0);
    HuSprGrpMemberSet(grpId, 2, sprId);
    HuSprGrpAttrSet(grpId, HUSPR_ATTR_DISPOFF);
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Closes the picker movie. */
void fn_1_47C4(void)
{
    fn_1_11D54();
}

/* Cursor callback: eases the cursor to obj->trans and puts the frame (mdlId[1]) on the closed panel within 50 of it. */
void fn_1_47E4(OMOBJ *obj)
{
    HuVecF pos;
    HuVecF ofs;
    s16 i;

    Hu3DModelPosGet(obj->mdlId[0], &pos);
    pos.x = fn_1_F194(pos.x, obj->trans.x, 5);
    pos.y = fn_1_F194(pos.y, obj->trans.y, 5);
    pos.z = fn_1_F194(pos.z, obj->trans.z, 5);
    Hu3DModelPosSetV(obj->mdlId[0], &pos);
    Hu3DModelRotGet(obj->mdlId[0], &pos);
    pos.z = fn_1_F194(pos.z, 0.0f, 5);
    Hu3DModelRotSetV(obj->mdlId[0], &pos);
    Hu3DModelScaleGet(obj->mdlId[0], &pos);
    pos.x = fn_1_F194(pos.x, 0.5f, 5);
    pos.y = fn_1_F194(pos.y, 0.5f, 5);
    pos.z = fn_1_F194(pos.z, 0.5f, 5);
    Hu3DModelScaleSetV(obj->mdlId[0], &pos);
    Hu3DModelPosGet(lbl_1_bss_14->mdlId[0], &pos);
    for (i = 0; i < MITSU_PANEL_MAX; i++) {
        Hu3DModelPosGet(lbl_1_bss_18->mdlId[i], &ofs);
        ofs.x -= pos.x;
        ofs.z -= pos.z;
        ofs.y = sqrtf(ofs.x * ofs.x + ofs.z * ofs.z); /* distance on the floor */
        if (ofs.y <= 50.0f && lbl_1_bss_11C[i].openF == FALSE) {
            if (Hu3DModelAttrGet(lbl_1_bss_14->mdlId[1]) & MITSU_ATTR_DISPOFF) {
                fn_1_0(lbl_1_bss_14->mdlId[1], 0x3BB);
                Hu3DMotionShiftSet(lbl_1_bss_14->mdlId[1], lbl_1_bss_14->mtnId[1], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
            }
            Hu3DModelPosGet(lbl_1_bss_18->mdlId[i], &pos);
            Hu3DModelPosSetV(lbl_1_bss_14->mdlId[1], &pos);
            Hu3DModelAttrReset(lbl_1_bss_14->mdlId[1], MITSU_ATTR_DISPOFF);
            break;
        }
    }
    if (i == MITSU_PANEL_MAX) {
        Hu3DModelAttrSet(lbl_1_bss_14->mdlId[1], MITSU_ATTR_DISPOFF);
    }
}

/* Shows the cursor at pos, marks the open faces of the winner and clears the COM state. */
void fn_1_4CAC(HuVecF *pos)
{
    OMOBJ *obj = lbl_1_bss_14;
    s16 i;
    s16 no;

    Hu3DModelPosSetV(obj->mdlId[0], pos);
    Hu3DModelRotSet(obj->mdlId[0], 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(obj->mdlId[0], 1.0f, 1.0f, 1.0f);
    Hu3DModelAttrReset(obj->mdlId[0], MITSU_ATTR_DISPOFF);
    obj->trans.x = pos->x;
    obj->trans.y = pos->y;
    obj->trans.z = pos->z;
    for (i = 0, no = 2; i < MITSU_PANEL_MAX; i++) {
        if (lbl_1_bss_39 == lbl_1_bss_11C[i].kind && lbl_1_bss_11C[i].openF == TRUE) {
            /* BUG in the original: &pos is the 4 byte parameter itself, so the 12 byte vector also overwrites the 8 bytes of
             * stack after it. Harmless there (unused stack), but a port needs a local HuVecF here. */
            Hu3DModelPosGet(lbl_1_bss_18->mdlId[i], (HuVecF *)&pos);
            Hu3DModelPosSetV(lbl_1_bss_14->mdlId[no], (HuVecF *)&pos);
            Hu3DModelAttrReset(lbl_1_bss_14->mdlId[no], MITSU_ATTR_DISPOFF);
            Hu3DMotionShiftSet(lbl_1_bss_14->mdlId[no], lbl_1_bss_14->mtnId[no], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
            no++;
        }
    }
    obj->objFunc = fn_1_47E4;
    memset(&lbl_1_bss_518, 0, sizeof(MITSU_COM));
}

/* Hides the cursor, the frame and the marks; stores the cursor position in pos unless it is NULL. */
void fn_1_4EEC(HuVecF *pos)
{
    OMOBJ *obj = lbl_1_bss_14;

    if (pos != NULL) {
        Hu3DModelPosGet(obj->mdlId[0], pos);
    }
    Hu3DModelAttrSet(obj->mdlId[0], MITSU_ATTR_DISPOFF);
    Hu3DModelAttrSet(obj->mdlId[1], MITSU_ATTR_DISPOFF);
    Hu3DModelAttrSet(obj->mdlId[2], MITSU_ATTR_DISPOFF);
    Hu3DModelAttrSet(obj->mdlId[3], MITSU_ATTR_DISPOFF);
    Hu3DModelAttrSet(obj->mdlId[4], MITSU_ATTR_DISPOFF);
    obj->objFunc = NULL;
}

/* Cursor setup: mdlId 0 cursor, 1 frame of the panel under it, 2 to 4 marks of the open faces; all hidden. */
void fn_1_4F9C(OMOBJ *obj)
{
    s16 i;

    obj->mdlId[0] = MITSU_MODEL_CREATE(0xC00021);
    obj->mtnId[0] = Hu3DMotionIDGet(obj->mdlId[0]);
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[0], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    obj->mdlId[1] = MITSU_MODEL_CREATE(0xC0001A);
    obj->mtnId[1] = Hu3DMotionIDGet(obj->mdlId[1]);
    Hu3DMotionShiftSet(obj->mdlId[1], obj->mtnId[1], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    for (i = 2; i < 5; i++) {
        obj->mdlId[i] = MITSU_MODEL_CREATE(0xC0001B);
        obj->mtnId[i] = Hu3DMotionIDGet(obj->mdlId[i]);
        Hu3DMotionShiftSet(obj->mdlId[i], obj->mtnId[i], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    }
    fn_1_4EEC(NULL);
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* COM: chooses a closed panel. By difficulty: 0 at random; 1 a seen own face half of the time; 2 always when one was seen; 3
 * like 2, and when none was seen it looks at the real items with a chance of 1 in 5. */
s16 fn_1_51E4(s16 playerNo)
{
    s16 i;
    s16 panelNo;
    s16 knownNo;

    do {
        for (i = 0; i < MITSU_PANEL_MAX; i++) {
            if (lbl_1_bss_9E[i] != 0xFF && lbl_1_bss_9E[i] == playerNo && lbl_1_bss_11C[i].openF == FALSE) {
                knownNo = i;
                break;
            }
        }
        if (i == MITSU_PANEL_MAX) {
            knownNo = -1;
        }
        do {
            panelNo = rand8() % MITSU_PANEL_MAX;
        } while (lbl_1_bss_11C[panelNo].openF != FALSE);
        switch (lbl_1_bss_53C[playerNo].dif) {
            case 0:
                break;
            case 1:
                if (knownNo != -1 && rand8() % 2 == 0) {
                    panelNo = knownNo;
                }
                break;
            case 2:
                if (knownNo != -1) {
                    panelNo = knownNo;
                }
                break;
            case 3:
                if (knownNo != -1) {
                    panelNo = knownNo;
                } else if (rand8() % 5 == 0) {
                    for (i = 0; i < MITSU_PANEL_MAX; i++) {
                        if (lbl_1_bss_11C[i].openF == FALSE && playerNo == lbl_1_bss_11C[i].kind) {
                            panelNo = i;
                            break;
                        }
                    }
                }
                break;
        }
    } while (lbl_1_bss_11C[panelNo].openF != FALSE);
    return panelNo;
}

/* Moves the cursor for one frame, by stick or by the COM steps in lbl_1_bss_518. Returns the picked panel, or -1. */
s16 fn_1_5444(s16 playerNo)
{
    HuVecF pos;
    HuVecF ofs;
    MITSU_COM *com;
    s16 i;
    s16 panelNo;
    s16 padNo;

    if (lbl_1_bss_53C[playerNo].iscom == FALSE) {
        padNo = lbl_1_bss_53C[playerNo].padNo;
        lbl_1_bss_14->trans.x += 0.25f * HuPadStkX[padNo];
        if (lbl_1_bss_14->trans.x < -260.0f) {
            lbl_1_bss_14->trans.x = -260.0f;
        }
        if (lbl_1_bss_14->trans.x > 260.0f) {
            lbl_1_bss_14->trans.x = 260.0f;
        }
        lbl_1_bss_14->trans.z += 0.25f * -HuPadStkY[padNo];
        if (lbl_1_bss_14->trans.z < -220.0f) {
            lbl_1_bss_14->trans.z = -220.0f;
        }
        if (lbl_1_bss_14->trans.z > 220.0f) {
            lbl_1_bss_14->trans.z = 220.0f;
        }
        /* keep the target inside a circle around the middle of the deck */
        pos.x = lbl_1_bss_14->trans.x;
        pos.z = lbl_1_bss_14->trans.z;
        pos.y = sqrtf(pos.x * pos.x + pos.z * pos.z);
        pos.x /= pos.y;
        pos.z /= pos.y;
        if (pos.y >= 260.0f) {
            lbl_1_bss_14->trans.x = 260.0f * pos.x;
            lbl_1_bss_14->trans.z = 260.0f * pos.z;
        }
        Hu3DModelPosGet(lbl_1_bss_14->mdlId[0], &pos);
        for (i = 0; i < MITSU_PANEL_MAX; i++) {
            Hu3DModelPosGet(lbl_1_bss_18->mdlId[i], &ofs);
            ofs.x -= pos.x;
            ofs.z -= pos.z;
            ofs.y = sqrtf(ofs.x * ofs.x + ofs.z * ofs.z); /* distance on the floor */
            if (ofs.y <= 50.0f) {
                panelNo = i;
                break;
            }
        }
        if (i == MITSU_PANEL_MAX) {
            panelNo = -1;
        }
        if ((HuPadBtnDown[padNo] & PAD_BUTTON_A) && panelNo != -1 && lbl_1_bss_11C[panelNo].openF == FALSE) {
            HuAudFXPlay(0x27);
            omVibrate(padNo, 40, 20, 0);
            return panelNo;
        }
    } else {
        com = &lbl_1_bss_518;
        switch (com->mode) {
            case 0:
                i = fn_1_51E4(playerNo);
                com->panelNo = i;
                Hu3DModelPosGet(lbl_1_bss_14->mdlId[0], &com->start);
                Hu3DModelPosGet(lbl_1_bss_18->mdlId[i], &com->end);
                com->end.x += 20.0f;
                pos.x = com->start.x - com->end.x;
                pos.z = com->start.z - com->end.z;
                com->moveTime = sqrtf(pos.x * pos.x + pos.z * pos.z) / 10.0f;
                com->mode = 1;
                com->time = 0;
                com->maxTime = rand8() % 60 + 30;
                break;
            case 1:
                if (++com->time > com->maxTime) {
                    com->mode = 2;
                    com->time = 0;
                    com->maxTime = com->moveTime + rand8() % 60;
                }
                break;
            case 2:
                lbl_1_bss_14->trans.x = fn_1_F21C(com->start.x, com->end.x, com->time, com->maxTime);
                lbl_1_bss_14->trans.z = fn_1_F21C(com->start.z, com->end.z, com->time, com->maxTime);
                if (++com->time > com->maxTime) {
                    com->mode = 3;
                    com->time = 0;
                    com->maxTime = rand8() % 60 + 30;
                }
                break;
            case 3:
                if (++com->time > com->maxTime) {
                    HuAudFXPlay(0x27);
                    return com->panelNo;
                }
                break;
        }
    }
    return -1;
}

/* Panel setup: lid, shadow and frame of each panel; the lids of open panels are hidden with their motion at the end. */
void fn_1_5E4C(OMOBJ *obj)
{
    s16 i;
    s16 shadowNo;
    s16 frameNo;

    for (i = 0, shadowNo = PANELMDL_SHADOW, frameNo = PANELMDL_FRAME; i < MITSU_PANEL_MAX; i++, shadowNo++, frameNo++) {
        obj->mdlId[i] = MITSU_MODEL_CREATE(0xC00010);
        obj->mdlId[shadowNo] = MITSU_MODEL_CREATE(0xC00012);
        obj->mdlId[frameNo] = MITSU_MODEL_CREATE(0xC00011);
    }
    obj->mtnId[0] = Hu3DMotionIDGet(obj->mdlId[0]);
    for (i = 0, shadowNo = PANELMDL_SHADOW, frameNo = PANELMDL_FRAME; i < MITSU_PANEL_MAX; i++, shadowNo++, frameNo++) {
        Hu3DMotionTimeSet(obj->mdlId[i], 0.0f);
        Hu3DModelAttrSet(obj->mdlId[i], HU3D_MOTATTR_REV);
        if (lbl_1_bss_11C[i].openF == TRUE) {
            Hu3DMotionTimeSet(obj->mdlId[i], Hu3DMotionMaxTimeGet(obj->mdlId[i]));
            Hu3DModelAttrReset(obj->mdlId[i], HU3D_MOTATTR_REV);
            Hu3DModelTPLvlSet(obj->mdlId[i], 0.0f);
            Hu3DModelAttrSet(obj->mdlId[i], MITSU_ATTR_DISPOFF);
        }
        Hu3DModelPosSetV(obj->mdlId[i], &lbl_1_data_88[lbl_1_bss_38][i]);
        Hu3DModelPosSetV(obj->mdlId[shadowNo], &lbl_1_data_88[lbl_1_bss_38][i]);
        Hu3DModelPosSetV(obj->mdlId[frameNo], &lbl_1_data_88[lbl_1_bss_38][i]);
    }
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Item setup, second part: motions of the bomb and the wind, blast and fuse models. */
void fn_1_6114(OMOBJ *obj)
{
    obj->mtnId[0] = MITSU_MOTION_CREATE(obj->work[ITEM_WORK_BOMBMDL], 0xC0002C);
    obj->mtnId[1] = MITSU_MOTION_CREATE(obj->work[ITEM_WORK_BOMBMDL], 0xC0002D);
    Hu3DMotionShiftSet(obj->work[ITEM_WORK_BOMBMDL], obj->mtnId[0], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    obj->mdlId[ITEMMDL_BLAST] = MITSU_MODEL_CREATE(0xC0002E);
    obj->mdlId[ITEMMDL_FUSE] = MITSU_MODEL_CREATE(0xC0002F);
    obj->mtnId[2] = Hu3DMotionIDGet(obj->mdlId[ITEMMDL_BLAST]);
    obj->mtnId[3] = Hu3DMotionIDGet(obj->mdlId[ITEMMDL_FUSE]);
    Hu3DModelAttrSet(obj->mdlId[ITEMMDL_BLAST], MITSU_ATTR_DISPOFF);
    Hu3DModelAttrSet(obj->mdlId[ITEMMDL_FUSE], MITSU_ATTR_DISPOFF);
    Hu3DModelHookSet(obj->work[ITEM_WORK_BOMBMDL], "itemhook_C", obj->mdlId[ITEMMDL_FUSE]);
    obj->mtnId[4] = Hu3DMotionIDGet(obj->work[ITEM_WORK_WINDMDL]);
    Hu3DModelTPLvlSet(obj->work[ITEM_WORK_WINDMDL], 0.8f);
    Hu3DMotionShiftSet(obj->work[ITEM_WORK_WINDMDL], obj->mtnId[4], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
}

/* Item setup: one model per panel by its kind. Only the faces under open panels are visible; items that are no face lie 10
 * higher. */
void fn_1_62CC(OMOBJ *obj)
{
    s16 i;
    HuVecF pos;

    for (i = 0; i < MITSU_PANEL_MAX; i++) {
        switch (lbl_1_bss_11C[i].kind) {
            case MITSU_KIND_PLAYER0:
                obj->mdlId[i] = MITSU_MODEL_CREATE(0xC00004 + lbl_1_bss_53C[0].charNo);
                break;
            case MITSU_KIND_PLAYER0 + 1:
                obj->mdlId[i] = MITSU_MODEL_CREATE(0xC00004 + lbl_1_bss_53C[1].charNo);
                break;
            case MITSU_KIND_PLAYER0 + 2:
                obj->mdlId[i] = MITSU_MODEL_CREATE(0xC00004 + lbl_1_bss_53C[2].charNo);
                break;
            case MITSU_KIND_PLAYER3:
                obj->mdlId[i] = MITSU_MODEL_CREATE(0xC00004 + lbl_1_bss_53C[3].charNo);
                break;
            case MITSU_KIND_PICK1:
                obj->mdlId[i] = MITSU_MODEL_CREATE(0xC00022);
                break;
            case MITSU_KIND_PICK2:
                obj->mdlId[i] = MITSU_MODEL_CREATE(0xC00023);
                break;
            case MITSU_KIND_BOMB:
                obj->mdlId[i] = obj->work[ITEM_WORK_BOMBMDL] = MITSU_MODEL_CREATE(0xC0002B);
                break;
            case MITSU_KIND_WIND:
                obj->mdlId[i] = obj->work[ITEM_WORK_WINDMDL] = MITSU_MODEL_CREATE(0xC00014);
                break;
        }
        Hu3DModelPosSetV(obj->mdlId[i], &lbl_1_data_88[lbl_1_bss_38][i]);
        if (lbl_1_bss_11C[i].kind >= MITSU_KIND_PICK1) {
            Hu3DModelPosGet(obj->mdlId[i], &pos);
            pos.y += 10.0f;
            Hu3DModelPosSetV(obj->mdlId[i], &pos);
        }
        if (lbl_1_bss_11C[i].kind >= MITSU_KIND_PICK1 || lbl_1_bss_11C[i].openF == FALSE) {
            Hu3DModelAttrSet(obj->mdlId[i], MITSU_ATTR_DISPOFF);
            Hu3DModelScaleSet(obj->mdlId[i], 0.0f, 0.0f, 0.0f);
        }
    }
    fn_1_6114(obj);
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Fades the lid of a panel out (inF 0) or in (1), one frame step; panelNo -1 = none. */
void fn_1_67DC(s16 panelNo, s16 time, s16 maxTime, s16 inF)
{
    f32 tpLvl;

    if (panelNo != -1) {
        if (inF == 0) {
            if (time == maxTime) {
                Hu3DModelAttrSet(lbl_1_bss_18->mdlId[panelNo], MITSU_ATTR_DISPOFF);
            }
            tpLvl = fn_1_F260(1.0f, 0.0f, time, maxTime);
            Hu3DModelTPLvlSet(lbl_1_bss_18->mdlId[panelNo], tpLvl);
        } else {
            if (time == 0) {
                Hu3DModelAttrReset(lbl_1_bss_18->mdlId[panelNo], MITSU_ATTR_DISPOFF);
            }
            tpLvl = fn_1_F500(0.0f, 1.0f, time, maxTime);
            Hu3DModelTPLvlSet(lbl_1_bss_18->mdlId[panelNo], tpLvl);
        }
    }
}

/* Starts the opening motion of a lid with its effect; panelNo -1 = none. */
void fn_1_69D8(s16 panelNo)
{
    OMOBJ *obj = lbl_1_bss_18;

    if (panelNo != -1) {
        Hu3DMotionSet(obj->mdlId[panelNo], obj->mtnId[0]);
        Hu3DModelAttrReset(obj->mdlId[panelNo], HU3D_MOTATTR_REV);
        fn_1_1EFC(obj->mdlId[panelNo], 0.0f);
    }
}

/* Puts the motion of a lid on its last frame, to play backwards; panelNo -1 = none. */
void fn_1_6B50(s16 panelNo)
{
    OMOBJ *obj = lbl_1_bss_18;

    if (panelNo != -1) {
        Hu3DMotionTimeSet(obj->mdlId[panelNo], Hu3DMotionMaxTimeGet(obj->mdlId[panelNo]));
        Hu3DModelAttrSet(obj->mdlId[panelNo], HU3D_MOTATTR_REV);
    }
}

/* Grows the item under a panel, one frame step: faces from half size, the others from 0; panelNo -1 = none. */
void fn_1_6BDC(s16 panelNo, s16 time, s16 maxTime)
{
    OMOBJ *obj = lbl_1_bss_1C;
    f32 min;
    f32 scale;

    if (panelNo != -1) {
        if (lbl_1_bss_11C[panelNo].kind >= MITSU_KIND_PICK1) {
            min = 0.0f;
        } else {
            min = 0.5f;
        }
        if (time <= 0) {
            Hu3DModelScaleSet(obj->mdlId[panelNo], min, min, min);
            Hu3DModelAttrReset(obj->mdlId[panelNo], MITSU_ATTR_DISPOFF);
        }
        scale = fn_1_F260(min, 1.0f, time, maxTime);
        Hu3DModelScaleSet(obj->mdlId[panelNo], scale, scale, scale);
    }
}

/* Shrinks the item under a panel, one frame step, and hides it at the end; panelNo -1 = none. */
void fn_1_6D5C(s16 panelNo, s16 time, s16 maxTime)
{
    OMOBJ *obj = lbl_1_bss_1C;
    f32 scale;
    f32 min;

    if (panelNo != -1) {
        if (lbl_1_bss_11C[panelNo].kind >= MITSU_KIND_PICK1) {
            min = 0.0f;
        } else {
            min = 0.5f;
        }
        if (time >= maxTime) {
            Hu3DModelAttrSet(lbl_1_bss_1C->mdlId[panelNo], MITSU_ATTR_DISPOFF);
        }
        scale = fn_1_F500(1.0f, min, time, maxTime);
        Hu3DModelScaleSet(obj->mdlId[panelNo], scale, scale, scale);
    }
}

/* Bomb: the fuse burns for 120 frames, then blast and camera shake. Sleeps, so only for the main process. */
void fn_1_6ED4(s16 panelNo)
{
    HuVecF pos;
    OMOBJ *obj = lbl_1_bss_1C;

    Hu3DMotionShiftSet(obj->mdlId[panelNo], obj->mtnId[1], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrReset(lbl_1_bss_1C->mdlId[ITEMMDL_FUSE], MITSU_ATTR_DISPOFF);
    Hu3DMotionShiftSet(lbl_1_bss_1C->mdlId[ITEMMDL_FUSE], lbl_1_bss_1C->mtnId[3], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
    HuPrcSleep(120);
    fn_1_0(obj->mdlId[panelNo], 0x323);
    Hu3DModelPosGet(obj->mdlId[panelNo], &pos);
    Hu3DModelPosSetV(obj->mdlId[ITEMMDL_BLAST], &pos);
    Hu3DModelAttrReset(lbl_1_bss_1C->mdlId[ITEMMDL_BLAST], MITSU_ATTR_DISPOFF);
    Hu3DMotionShiftSet(lbl_1_bss_1C->mdlId[ITEMMDL_BLAST], lbl_1_bss_1C->mtnId[2], 0.0f, 10.0f, 0);
    HuPrcSleep(5);
    fn_1_16A8(50.0f, 10);
    Hu3DModelAttrSet(lbl_1_bss_1C->mdlId[panelNo], MITSU_ATTR_DISPOFF);
    Hu3DModelAttrSet(lbl_1_bss_1C->mdlId[ITEMMDL_FUSE], MITSU_ATTR_DISPOFF);
}

/* Item callback for the wind: moves to the front of the middle and grows to size 8 in 180 frames, stays there trembling, and
 * after fn_1_766C(.., 1) fades out in 180 frames. */
void fn_1_71AC(OMOBJ *obj)
{
    HuVecF pos;
    f32 tpLvl;

    switch ((s32)obj->work[WIND_WORK_MODE]) {
        case 0:
            HuAudFXPlay(0x3C0);
            Hu3DModelPosGet(obj->work[WIND_WORK_MDL], &pos);
            obj->trans.x = pos.x;
            obj->trans.y = pos.y;
            obj->trans.z = pos.z;
            obj->work[WIND_WORK_MODE] = 1;
            obj->work[WIND_WORK_TIME] = 0;
            obj->work[WIND_WORK_MAXTIME] = 180;
            break;
        case 1:
            pos.x = fn_1_F260(obj->trans.x, 0.0f, obj->work[WIND_WORK_TIME], obj->work[WIND_WORK_MAXTIME]);
            pos.y = fn_1_F260(obj->trans.y, 0.0f, obj->work[WIND_WORK_TIME], obj->work[WIND_WORK_MAXTIME]);
            pos.z = fn_1_F260(obj->trans.z, 100.0f, obj->work[WIND_WORK_TIME], obj->work[WIND_WORK_MAXTIME]);
            Hu3DModelPosSetV(obj->work[WIND_WORK_MDL], &pos);
            Hu3DModelScaleGet(obj->work[WIND_WORK_MDL], &pos);
            pos.x = pos.y = pos.z = fn_1_F260(1.0f, 8.0f, obj->work[WIND_WORK_TIME], obj->work[WIND_WORK_MAXTIME]) + 0.1f * frandf();
            Hu3DModelScaleSetV(obj->work[WIND_WORK_MDL], &pos);
            if (++obj->work[WIND_WORK_TIME] > obj->work[WIND_WORK_MAXTIME]) {
                obj->work[WIND_WORK_MODE] = 2;
            }
            break;
        case 2:
            Hu3DModelScaleGet(obj->work[WIND_WORK_MDL], &pos);
            pos.x = 8.0f + 0.1f * frandf();
            pos.y = 8.0f + 0.1f * frandf();
            pos.z = 8.0f + 0.1f * frandf();
            Hu3DModelScaleSetV(obj->work[WIND_WORK_MDL], &pos);
            break;
        case 10:
            obj->work[WIND_WORK_MODE] = 11;
            obj->work[WIND_WORK_TIME] = 0;
            obj->work[WIND_WORK_MAXTIME] = 180;
            break;
        case 11:
            Hu3DModelScaleGet(obj->work[WIND_WORK_MDL], &pos);
            pos.x = 8.0f + 0.1f * frandf();
            pos.y = 8.0f + 0.1f * frandf();
            pos.z = 8.0f + 0.1f * frandf();
            Hu3DModelScaleSetV(obj->work[WIND_WORK_MDL], &pos);
            tpLvl = fn_1_F21C(0.8f, 0.0f, obj->work[WIND_WORK_TIME], obj->work[WIND_WORK_MAXTIME]);
            Hu3DModelTPLvlSet(obj->work[WIND_WORK_MDL], tpLvl);
            if (++obj->work[WIND_WORK_TIME] > obj->work[WIND_WORK_MAXTIME]) {
                Hu3DModelAttrSet(obj->work[WIND_WORK_MDL], MITSU_ATTR_DISPOFF);
                obj->objFunc = NULL;
            }
            break;
    }
}

/* Starts the wind of a panel with a camera shake (endF 0) or lets it fade out (1). */
void fn_1_766C(s16 panelNo, s16 endF)
{
    OMOBJ *obj = lbl_1_bss_1C;

    if (endF == 0) {
        obj->work[WIND_WORK_MODE] = 0;
        obj->work[WIND_WORK_MDL] = obj->mdlId[panelNo];
        fn_1_16A8(20.0f, 500);
    } else {
        obj->work[WIND_WORK_MODE] = 10;
    }
    obj->objFunc = fn_1_71AC;
}

/* Panel callback for the wind: every lid with its frame waits a random time, rises to 1000 while tumbling, and later comes
 * down at constant speed without turning. The items follow to the new layout before the way down (except the wind itself).
 * The shadows stay on the floor and shrink and fade up to a height of 500. */
void fn_1_7748(OMOBJ *obj)
{
    MITSU_PANEL *panel;
    s16 i;
    s16 frame;
    s16 shadow;
    HuVecF pos;
    f32 scale;

    for (i = 0, shadow = PANELMDL_SHADOW, frame = PANELMDL_FRAME; i < MITSU_PANEL_MAX; i++, shadow++, frame++) {
        panel = &lbl_1_bss_11C[i];
        switch (panel->moveMode) {
            case MITSU_MOVE_UP_INIT:
                panel->moveMode = MITSU_MOVE_UP_WAIT;
                panel->time = 0;
                panel->maxTime = rand8() % 60;
                panel->rotSpeed.x = (rand8() % 10) - 5;
                panel->rotSpeed.y = (rand8() % 10) - 5;
                panel->rotSpeed.z = (rand8() % 10) - 5;
                break;
            case MITSU_MOVE_UP_WAIT:
                if (++panel->time > panel->maxTime) {
                    panel->moveMode = MITSU_MOVE_UP;
                    panel->time = 0;
                    panel->maxTime = (rand8() % 60) + 120;
                }
                break;
            case MITSU_MOVE_UP:
                Hu3DModelPosGet(obj->mdlId[i], &pos);
                pos.y = fn_1_F500(0.0f, 1000.0f, panel->time, panel->maxTime);
                Hu3DModelPosSetV(obj->mdlId[i], &pos);
                Hu3DModelPosSetV(obj->mdlId[frame], &pos);
                Hu3DModelRotGet(obj->mdlId[i], &pos);
                pos.x += panel->rotSpeed.x;
                pos.y += panel->rotSpeed.y;
                pos.z += panel->rotSpeed.z;
                Hu3DModelRotSetV(obj->mdlId[i], &pos);
                Hu3DModelRotSetV(obj->mdlId[frame], &pos);
                if (++panel->time > panel->maxTime) {
                    panel->moveMode = MITSU_MOVE_UP_END;
                }
                break;
            case MITSU_MOVE_DOWN_INIT:
                Hu3DModelPosSet(obj->mdlId[i], lbl_1_data_88[lbl_1_bss_38][i].x, 1000.0f, lbl_1_data_88[lbl_1_bss_38][i].z);
                Hu3DModelPosSet(obj->mdlId[frame], lbl_1_data_88[lbl_1_bss_38][i].x, 1000.0f, lbl_1_data_88[lbl_1_bss_38][i].z);
                Hu3DModelRotSet(obj->mdlId[i], 0.0f, 0.0f, 0.0f);
                Hu3DModelRotSet(obj->mdlId[frame], 0.0f, 0.0f, 0.0f);
                if (panel->kind != MITSU_KIND_WIND) {
                    Hu3DModelPosSetV(lbl_1_bss_1C->mdlId[i], &lbl_1_data_88[lbl_1_bss_38][i]);
                    if (lbl_1_bss_11C[i].kind >= MITSU_KIND_PICK1) {
                        Hu3DModelPosGet(lbl_1_bss_1C->mdlId[i], &pos);
                        pos.y += 10.0f;
                        Hu3DModelPosSetV(lbl_1_bss_1C->mdlId[i], &pos);
                    }
                }
                panel->moveMode = MITSU_MOVE_DOWN_WAIT;
                panel->time = 0;
                panel->maxTime = rand8() % 60;
                break;
            case MITSU_MOVE_DOWN_WAIT:
                if (++panel->time > panel->maxTime) {
                    panel->moveMode = MITSU_MOVE_DOWN;
                    panel->time = 0;
                    panel->maxTime = (rand8() % 60) + 120;
                }
                break;
            case MITSU_MOVE_DOWN:
                Hu3DModelPosGet(obj->mdlId[i], &pos);
                pos.y = fn_1_F21C(1000.0f, 0.0f, panel->time, panel->maxTime);
                Hu3DModelPosSetV(obj->mdlId[i], &pos);
                Hu3DModelPosSetV(obj->mdlId[frame], &pos);
                if (++panel->time > panel->maxTime) {
                    panel->moveMode = MITSU_MOVE_DOWN_END;
                }
                break;
        }
        Hu3DModelPosGet(obj->mdlId[i], &pos);
        scale = fn_1_F21C(1.0f, 0.0f, pos.y, 500.0f);
        Hu3DModelPosSet(obj->mdlId[shadow], pos.x, 0.0f, pos.z);
        Hu3DModelTPLvlSet(obj->mdlId[shadow], scale);
        Hu3DModelScaleSet(obj->mdlId[shadow], scale, scale, scale);
    }
}

/* Starts the rise (downF 0) or the way down (1) of all panels. */
void fn_1_7F50(s16 downF)
{
    s16 i;
    OMOBJ *obj = lbl_1_bss_18;

    if (downF == 0) {
        for (i = 0; i < MITSU_PANEL_MAX; i++) {
            lbl_1_bss_11C[i].moveMode = MITSU_MOVE_UP_INIT;
        }
    } else {
        for (i = 0; i < MITSU_PANEL_MAX; i++) {
            lbl_1_bss_11C[i].moveMode = MITSU_MOVE_DOWN_INIT;
        }
    }
    obj->objFunc = fn_1_7748;
}

/* Opens a closed panel: the lid turns with its effect and fades out while the item grows. Sleeps 45 frames, so only for the
 * main process. */
void fn_1_7FFC(s16 panelNo)
{
    s16 i;

    if (lbl_1_bss_11C[panelNo].openF == FALSE) {
        fn_1_69D8(panelNo);
        fn_1_6BDC(panelNo, 0, 10);
        HuPrcSleep(15);
        for (i = 0; i <= 30; i++) {
            HuPrcVSleep();
            fn_1_6BDC(panelNo, i, 30);
            fn_1_67DC(panelNo, i, 30, 0);
        }
        lbl_1_bss_11C[panelNo].openF = TRUE;
    }
}

/* Closes an open panel in 60 frames: the item shrinks while the lid fades in. Sleeps, so only for the main process. */
void fn_1_84B8(s16 panelNo)
{
    s16 i;

    if (lbl_1_bss_11C[panelNo].openF == TRUE) {
        fn_1_6B50(panelNo);
        for (i = 0; i <= 60; i++) {
            HuPrcVSleep();
            fn_1_6D5C(panelNo, i, 60);
            fn_1_67DC(panelNo, i, 60, 1);
        }
        lbl_1_bss_11C[panelNo].openF = FALSE;
    }
}

/* Gets what lies under a panel. */
s16 fn_1_8780(s16 panelNo)
{
    return lbl_1_bss_11C[panelNo].kind;
}

/* Extra pick: the item of the panel flies to the winner on a bezier in 60 frames, then circles in around the player (two
 * turns, sinking and shrinking) and vanishes; the glitter trail follows it. Sleeps, so only for the main process. */
void fn_1_879C(s16 panelNo)
{
    HuVecF pos;
    HuVecF start; /* while circling: x = radius, y = angle, z = scale */
    HuVecF control;
    HuVecF end;
    f32 t;
    s16 i;
    s16 maxTime;

    Hu3DModelPosGet(lbl_1_data_0[lbl_1_bss_39]->mdlId[0], &end);
    end.y = 225.0f;
    Hu3DModelPosGet(lbl_1_bss_1C->mdlId[panelNo], &start);
    control.x = (end.x + start.x) / 2.0f;
    control.y = 450.0f;
    control.z = (end.z + start.z) / 2.0f;
    for (i = 0, maxTime = 60; i <= maxTime; i++) {
        HuPrcVSleep();
        t = fn_1_F260(0.0f, 1.0f, i, maxTime);
        pos.x = fn_1_F138(start.x, control.x, end.x, t);
        pos.y = fn_1_F138(start.y, control.y, end.y, t);
        pos.z = fn_1_F138(start.z, control.z, end.z, t);
        Hu3DModelPosSetV(lbl_1_bss_1C->mdlId[panelNo], &pos);
        fn_1_1C04(TRUE, &pos);
    }
    fn_1_0(lbl_1_bss_1C->mdlId[panelNo], 0x3C1);
    for (i = 0, maxTime = 60; i < maxTime; i++) {
        HuPrcVSleep();
        start.x = fn_1_F348(0.0f, 100.0f, i, maxTime);
        start.y = fn_1_F21C(0.0f, 750.0f, i, maxTime);
        start.z = fn_1_F500(1.0f, 0.0f, i, maxTime);
        pos.x = end.x + start.x * sin(M_PI * start.y / 180.0);
        pos.y = fn_1_F260(end.y, 50.0f, i, maxTime);
        pos.z = end.z + start.x * cos(M_PI * start.y / 180.0);
        Hu3DModelPosSetV(lbl_1_bss_1C->mdlId[panelNo], &pos);
        Hu3DModelScaleSet(lbl_1_bss_1C->mdlId[panelNo], start.z, start.z, start.z);
        fn_1_1C04(TRUE, &pos);
    }
    Hu3DModelAttrSet(lbl_1_bss_1C->mdlId[panelNo], MITSU_ATTR_DISPOFF);
    fn_1_1C04(FALSE, NULL);
}

/* Bomb: the blast hurts all players and opens the closed neighbours of the panel for a moment. All neighbours are then known
 * to the COM players. Sleeps, so only for the main process. */
void fn_1_8E48(s16 panelNo)
{
    s16 nearNo[MITSU_NEAR_MAX];
    s16 i;
    s16 time;

    for (i = 0; i < MITSU_NEAR_MAX; i++) {
        nearNo[i] = lbl_1_data_2EC[lbl_1_bss_38][panelNo][i];
        if (nearNo[i] != -1 && lbl_1_bss_11C[nearNo[i]].openF == TRUE) {
            nearNo[i] = -1;
        }
    }
    HuPrcSleep(60);
    fn_1_6ED4(panelNo);
    for (i = 0; i < MITSU_PLAYER_MAX; i++) {
        fn_1_337C(i, MITSU_MTN_DAMAGE, 10.0f, 0, MITSU_MTN_IDLE);
        omVibrate(i, 20, 4, 4);
    }
    for (i = 0; i < MITSU_NEAR_MAX; i++) {
        fn_1_69D8(nearNo[i]);
        fn_1_6BDC(nearNo[i], 0, 10);
    }
    HuPrcSleep(15);
    for (time = 0; time <= 30; time++) {
        HuPrcVSleep();
        for (i = 0; i < MITSU_NEAR_MAX; i++) {
            fn_1_6BDC(nearNo[i], time, 30);
            fn_1_67DC(nearNo[i], time, 30, 0);
        }
    }
    HuPrcSleep(10);
    for (i = 0; i < MITSU_NEAR_MAX; i++) {
        fn_1_6B50(nearNo[i]);
    }
    for (time = 0; time <= 45; time++) {
        HuPrcVSleep();
        for (i = 0; i < MITSU_NEAR_MAX; i++) {
            fn_1_6D5C(nearNo[i], time, 45);
            fn_1_67DC(nearNo[i], time, 45, 1);
        }
    }
    for (i = 0; i < MITSU_NEAR_MAX; i++) {
        nearNo[i] = lbl_1_data_2EC[lbl_1_bss_38][panelNo][i];
        if (nearNo[i] != -1) {
            lbl_1_bss_9E[nearNo[i]] = lbl_1_bss_11C[nearNo[i]].kind;
        }
    }
    Hu3DModelAttrSet(lbl_1_bss_1C->mdlId[panelNo], MITSU_ATTR_DISPOFF);
    Hu3DModelAttrSet(lbl_1_bss_1C->mdlId[ITEMMDL_BLAST], MITSU_ATTR_DISPOFF);
    Hu3DModelAttrSet(lbl_1_bss_1C->mdlId[ITEMMDL_FUSE], MITSU_ATTR_DISPOFF);
}

/* Wind: closes the open lids while the faces shrink, lifts all panels, shuffles them, brings them down and opens the panels
 * that were open again. The COM players forget everything. Sleeps, so only for the main process. */
void fn_1_9B2C(s16 panelNo)
{
    s16 i;
    s16 time;

    fn_1_766C(panelNo, 0);
    for (i = 0; i < MITSU_PANEL_MAX; i++) {
        if (lbl_1_bss_11C[i].openF == TRUE) {
            fn_1_6B50(i);
        }
    }
    for (time = 0; time <= 45; time++) {
        HuPrcVSleep();
        for (i = 0; i < MITSU_PANEL_MAX; i++) {
            if (lbl_1_bss_11C[i].kind <= MITSU_KIND_PLAYER3) {
                fn_1_6D5C(i, time, 45);
            }
            if (lbl_1_bss_11C[i].openF == TRUE) {
                fn_1_67DC(i, time, 45, 1);
            }
        }
    }
    fn_1_7F50(0);
    HuPrcSleep(30);
    for (i = 0; i < MITSU_PLAYER_MAX; i++) {
        fn_1_337C(i, MITSU_MTN_WIND, 10.0f, HU3D_MOTATTR_LOOP, -1);
        omVibrate(i, 270, 20, 0);
    }
    HuPrcSleep(270);
    fn_1_918();
    for (i = 0; i < MITSU_PLAYER_MAX; i++) {
        fn_1_337C(i, MITSU_MTN_IDLE, 30.0f, HU3D_MOTATTR_LOOP, -1);
    }
    fn_1_766C(panelNo, 1);
    fn_1_7F50(1);
    HuPrcSleep(300);
    for (i = 0; i < MITSU_PANEL_MAX; i++) {
        if (lbl_1_bss_11C[i].openF == TRUE) {
            fn_1_69D8(i);
            if (lbl_1_bss_11C[i].kind <= MITSU_KIND_PLAYER3) {
                fn_1_6BDC(i, 0, 10);
            }
        }
    }
    HuPrcSleep(15);
    for (time = 0; time <= 30; time++) {
        HuPrcVSleep();
        for (i = 0; i < MITSU_PANEL_MAX; i++) {
            if (lbl_1_bss_11C[i].openF == TRUE && lbl_1_bss_11C[i].kind <= MITSU_KIND_PLAYER3) {
                fn_1_6BDC(i, time, 30);
            }
            if (lbl_1_bss_11C[i].openF == TRUE) {
                fn_1_67DC(i, time, 30, 0);
            }
        }
    }
    for (i = 0; i < MITSU_PANEL_MAX; i++) {
        lbl_1_bss_9E[i] = 0xFF;
    }
}

/* Pauses or resumes everything but the objects marked MITSU_OBJ_STAT_NOPAUSE. */
void fn_1_A7B4(BOOL pauseF)
{
    OMOBJWORK *objWork = lbl_1_bss_0->property;
    s16 i;

    for (i = 0; i < objWork->objMax; i++) {
        if ((objWork->objData[i].stat & (MITSU_OBJ_STAT_FREE | MITSU_OBJ_STAT_NOPAUSE)) == 0) {
            if (pauseF) {
                omSetStatBit(&objWork->objData[i], MITSU_OBJ_STAT_PAUSE);
            } else {
                omResetStatBit(&objWork->objData[i], MITSU_OBJ_STAT_PAUSE);
            }
        }
    }
    HuPrcAllPause(pauseF);
    Hu3DPauseSet(pauseF);
    HuSprPauseSet(pauseF);
    HuWinPauseSet(pauseF);
    HuAudFXPauseAll(pauseF);
    HuAudSeqPauseAll(pauseF);
    HuAudSStreamPauseAll(pauseF);
    HuPadRumbleAllStop();
    lbl_1_bss_44 = pauseF;
}

/* Pause process: START of a human player opens the quit window; yes returns to the caller. */
void fn_1_A8BC(void)
{
    ANIMDATA *anim = NULL;
    HUSPR_GROUPID grpId;
    HUSPRID sprId;
    HUWINID winId;
    s16 choice;
    s16 i;

    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xC00000, HU_MEMNUM_OVL, HEAP_DATA));
    grpId = HuSprGrpCreate(1);
    sprId = HuSprCreate(anim, 5, 0);
    HuSprGrpMemberSet(grpId, 0, sprId);
    HuSprPosSet(grpId, 0, 288.0f, 240.0f);
    HuSprScaleSet(grpId, 0, 1.0f, 1.0f);
    HuSprZRotSet(grpId, 0, 0.0f);
    HuSprTPLvlSet(grpId, 0, 0.0f);
    HuSprGrpAttrSet(grpId, HUSPR_ATTR_DISPOFF);
    winId = HuWinExCreateFrame(16.0f, 380.0f, 160, 64, -1, 7);
    HuWinDispOff(winId);
    HuWinPriSet(winId, 0);
    while (TRUE) {
        HuPrcVSleep();
        while (TRUE) {
            HuPrcVSleep();
            if (!lbl_1_bss_46) {
                continue;
            }
            if ((HuPadBtnDown[0] & PAD_BUTTON_START) && GwPlayerConf[0].iscom == 0) {
                HuWinActivePadSet(winId, 1 << 0);
                break;
            }
            if ((HuPadBtnDown[1] & PAD_BUTTON_START) && GwPlayerConf[1].iscom == 0) {
                HuWinActivePadSet(winId, 1 << 1);
                break;
            }
            if ((HuPadBtnDown[2] & PAD_BUTTON_START) && GwPlayerConf[2].iscom == 0) {
                HuWinActivePadSet(winId, 1 << 2);
                break;
            }
            if ((HuPadBtnDown[3] & PAD_BUTTON_START) && GwPlayerConf[3].iscom == 0) {
                HuWinActivePadSet(winId, 1 << 3);
                break;
            }
        }
        fn_1_A7B4(TRUE);
        HuPrcSleep(5);
        HuAudFXPlay(0x2A);
        HuSprTPLvlSet(grpId, 0, 0.0f);
        HuSprGrpAttrReset(grpId, HUSPR_ATTR_DISPOFF);
        for (i = 0; i <= 30; i++) {
            HuPrcVSleep();
            HuSprTPLvlSet(grpId, 0, (1.0f / 30.0f) * i);
        }
        HuSprTPLvlSet(grpId, 0, 1.0f);
        HuPrcSleep(30);
        HuWinExOpen(winId);
        HuWinAttrSet(winId, HUWIN_ATTR_ALIGN_CENTER);
        HuWinMesSet(winId, 0x210002);
        choice = HuWinChoiceGet(winId, -1);
        HuWinExClose(winId);
        HuPrcSleep(30);
        if (choice == 0) {
            break;
        }
        for (i = 30; i >= 0; i--) {
            HuPrcVSleep();
            HuSprTPLvlSet(grpId, 0, (1.0f / 30.0f) * i);
        }
        HuSprGrpAttrSet(grpId, HUSPR_ATTR_DISPOFF);
        HuSprTPLvlSet(grpId, 0, 0.0f);
        HuPrcSleep(5);
        fn_1_A7B4(FALSE);
    }
    if (lbl_1_data_434[MITSU_SE_ENV] != -1) {
        HuAudFXStop(lbl_1_data_434[MITSU_SE_ENV]);
    }
    lbl_1_data_434[MITSU_SE_ENV] = -1;
    HuAudSStreamAllFadeOut(1000);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    fn_1_A7B4(FALSE);
    fn_1_11D54();
    omOvlReturnEx(1, 1);
    HuPrcEnd();
    while (TRUE) {
        HuPrcVSleep();
    }
}

/* Starts the pause process; START stays off until fn_1_AF6C. */
void fn_1_AF04(void)
{
    HUPROCESS *process = HuPrcChildCreate(fn_1_A8BC, 0x3000, 0x3000, 0, lbl_1_bss_0);

    HuPrcSetStat(process, 0xC);
    lbl_1_bss_46 = 0;
}

/* Allows or forbids the quit window. */
void fn_1_AF6C(s16 enableF)
{
    lbl_1_bss_46 = enableF;
}

/* Closes the picker movie. */
void fn_1_AF7C(void)
{
    fn_1_11D54();
}

/* Unlocks a minigame and selects it; mgNo is the 701 based number (the original has no function of its own for it). */
static inline void MgNoSet(s32 mgNo)
{
    GWMgUnlockSet(mgNo);
    GwSystem.mgNo = mgNo - 0x2BD;
}

/* Main process: runs the main flow (fn_1_EACC), fades out and leaves the overlay: back to the caller, to the chosen minigame
 * through instdll (overlay 6; the return arrives here with event 1), or to a new game. */
void fn_1_AF9C(void)
{
    s16 exitMode;
    OMOVLHIS *playHis;
    OMOVLHIS *againHis;
    s16 unused[1];

    unused[0] = 0;
    exitMode = fn_1_EACC();
    HuPrcSleep(5);
    fn_1_AF6C(FALSE);
    HuPrcSleep(5);
    if (lbl_1_data_434[MITSU_SE_ENV] != -1) {
        HuAudFXStop(lbl_1_data_434[MITSU_SE_ENV]);
    }
    lbl_1_data_434[MITSU_SE_ENV] = -1;
    HuAudSStreamAllFadeOut(1000);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    fn_1_AF7C();
    switch (exitMode) {
        case MITSU_EXIT_QUIT:
            omOvlReturnEx(1, 1);
            break;
        case MITSU_EXIT_PLAYMG:
            playHis = omOvlHisGet(0);
            omOvlHisChg(0, playHis->ovl, 1, 0);
            fn_1_11C4();
            MgInstExitF = FALSE;
            MgPauseExitF = FALSE;
            MgExitReq = FALSE;
            _SetFlag(0x30001);
            _ClearFlag(0x30002);
            _ClearFlag(0x30003);
            _ClearFlag(0x30004);
            GWMgInstDispSet(lbl_1_bss_3A);
            MgNoSet(lbl_1_bss_AF[lbl_1_bss_3B] + 0x2BD);
            omOvlCallEx(6, 1, 0, 0);
            break;
        case MITSU_EXIT_AGAIN:
            againHis = omOvlHisGet(0);
            omOvlHisChg(0, againHis->ovl, 0, 0);
            omOvlReturnEx(0, 1);
            break;
    }
    HuPrcEnd();
    while (TRUE) {
        HuPrcVSleep();
    }
}

/* Creates everything: state, objects and the main process. */
void fn_1_B39C(void)
{
    s16 i;

    lbl_1_bss_0 = omInitObjMan(32, 0x2000);
    fn_1_13CC();
    fn_1_10E58(10);
    fn_1_1460();
    fn_1_AF04();
    fn_1_CDC();
    lbl_1_bss_4 = omAddObjEx(lbl_1_bss_0, 0x1000, 8, 8, -1, fn_1_2A74);
    lbl_1_bss_8 = omAddObjEx(lbl_1_bss_0, 0x1000, 8, 8, -1, fn_1_311C);
    lbl_1_bss_C = omAddObjEx(lbl_1_bss_0, 0x1000, 8, 8, -1, fn_1_4358);
    lbl_1_bss_10 = omAddObjEx(lbl_1_bss_0, 0x1000, 8, 8, -1, fn_1_46E8);
    lbl_1_bss_14 = omAddObjEx(lbl_1_bss_0, 0x1000, 8, 8, -1, fn_1_4F9C);
    lbl_1_bss_18 = omAddObjEx(lbl_1_bss_0, 0x1000, 64, 8, -1, fn_1_5E4C);
    lbl_1_bss_1C = omAddObjEx(lbl_1_bss_0, 0x1000, 32, 16, -1, fn_1_62CC);
    lbl_1_bss_20 = omAddObjEx(lbl_1_bss_0, 0x1000, 8, 8, -1, fn_1_1890);
    lbl_1_bss_24 = omAddObjEx(lbl_1_bss_0, 0x1000, 8, 8, -1, fn_1_1CC4);
    lbl_1_bss_28 = omAddObjEx(lbl_1_bss_0, 0x1000, 24, 24, -1, fn_1_258C);
    lbl_1_bss_2C = omAddObjEx(lbl_1_bss_0, 0x1000, 32, 32, -1, fn_1_2118);
    for (i = 0; i < MITSU_PLAYER_MAX; i++) {
        lbl_1_data_0[i] = omAddObjEx(lbl_1_bss_0, 0x1000, 8, 16, -1, fn_1_41C8);
        lbl_1_data_0[i]->work[CHAR_WORK_NO] = i;
        lbl_1_data_0[i]->work[CHAR_WORK_CHARNO] = lbl_1_bss_53C[i].charNo;
    }
    HuPrcChildCreate(fn_1_AF9C, 0x3000, 0x3000, 0, lbl_1_bss_0);
}

void ObjectSetup(void)
{
    OSReport("# --------------------------------------------------\n");
    OSReport("# MARIO PARTY 7 :: MGM-403 MITSUKETA KAI\n");
    OSReport("# --------------------------------------------------\n");
    lbl_1_bss_30 = omovlevtno;
    lbl_1_bss_34 = omovlstat;
    fn_1_B39C();
}

int _prolog(void)
{
    const VoidFunc *ctors = _ctors;
    while (*ctors != 0) {
        (**ctors)();
        ctors++;
    }
    ObjectSetup();
    return 0;
}

void _epilog(void)
{
    const VoidFunc *dtors = _dtors;
    while (*dtors != 0) {
        (**dtors)();
        dtors++;
    }
}

/* First step of fn_1_EACC: fades in with the camera flight (new game) or its last frame, hides the chest and allows START.
 * Always returns 0. */
s16 fn_1_C2C8(void)
{
    HuPrcSleep(5);
    if (lbl_1_bss_30 == 1) {
        lbl_1_data_420[MITSU_BGM_MAIN] = HuAudBGMPlay(0x27);
    }
    lbl_1_data_434[MITSU_SE_ENV] = HuAudFXPlay(0x3C4);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 60);
    if (lbl_1_bss_30 == 0) {
        HuAudFXPlay(0x3BA);
        fn_1_1728(0);
        HuPrcSleep(180);
    } else {
        fn_1_1728(1);
    }
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    fn_1_2A10(FALSE);
    HuPrcSleep(5);
    fn_1_AF6C(TRUE);
    HuPrcSleep(5);
    return 0;
}

/* Step MITSU_STEP_INTRO: greeting, rules when wanted, start. Returns 1 to quit the mode, else 0. */
s16 fn_1_C4A4(void)
{
    s16 choice;

    fn_1_2760();
    fn_1_22C0(TRUE);
    lbl_1_data_420[MITSU_BGM_MAIN] = HuAudBGMPlay(0x27);
    fn_1_3084(MITSU_HOSTMTN_TALK, 10.0f, 0, MITSU_HOSTMTN_IDLE);
    fn_1_270(1);
    fn_1_11538(1, 0x210000, 1, 0);
    fn_1_11384();
    while (TRUE) {
        HuPrcVSleep();
        fn_1_3084(MITSU_HOSTMTN_TALK, 10.0f, 0, MITSU_HOSTMTN_IDLE);
        fn_1_270(2);
        fn_1_11538(1, 0x210001, 1, 0); /* need the rules? 0 yes */
        choice = fn_1_11430(TRUE, -1);
        if (choice == -1) {
            fn_1_3084(MITSU_HOSTMTN_TALK, 10.0f, 0, MITSU_HOSTMTN_IDLE);
            fn_1_270(3);
            fn_1_11538(1, 0x210002, 1, 0); /* quit? 0 yes */
            choice = fn_1_11430(TRUE, 1);
            if (choice == 0) {
                return 1;
            }
        } else {
            break;
        }
    }
    if (choice == 0) {
        fn_1_3084(MITSU_HOSTMTN_TALK, 10.0f, 0, MITSU_HOSTMTN_IDLE);
        fn_1_270(2);
        fn_1_11538(1, 0x210018, 1, 0);
        fn_1_11384();
    }
    fn_1_112BC();
    HuPrcSleep(30);
    fn_1_3084(MITSU_HOSTMTN_TALK, 10.0f, 0, MITSU_HOSTMTN_IDLE);
    fn_1_270(2);
    fn_1_11538(1, 0x210003, 1, 0);
    fn_1_11384();
    return 0;
}

/* Step MITSU_STEP_NEXTMG. Returns 1 to quit the mode, 0 to play. */
s16 fn_1_C80C(void)
{
    s16 choice;
    s16 i;

    fn_1_45D4(0);
    HuPrcSleep(120);
    fn_1_45D4(2);
    HuPrcSleep(60);
    fn_1_3084(MITSU_HOSTMTN_TALK, 10.0f, 0, MITSU_HOSTMTN_IDLE);
    fn_1_1173C(1, MgDataTbl[lbl_1_bss_AF[lbl_1_bss_3B]].nameMes, 0);
    fn_1_11538(1, 0x210004, 1, 0);
    fn_1_11384();
    while (TRUE) {
        HuPrcVSleep();
        fn_1_3084(MITSU_HOSTMTN_TALK, 10.0f, 0, MITSU_HOSTMTN_IDLE);
        fn_1_270(1);
        fn_1_11538(1, 0x210005, 1, 0);
        choice = fn_1_11430(TRUE, -1);
        if (choice == -1 || choice == 1) {
            fn_1_3084(MITSU_HOSTMTN_TALK, 10.0f, 0, MITSU_HOSTMTN_IDLE);
            fn_1_270(3);
            fn_1_11538(1, 0x210002, 1, 0); /* quit? 0 yes */
            choice = fn_1_11430(TRUE, 1);
            if (choice == 0) {
                return 1;
            }
        } else {
            break;
        }
    }
    if (choice == 0) {
        lbl_1_bss_3A = 0;
    } else {
        lbl_1_bss_3A = 1;
    }
    fn_1_112BC();
    for (i = 0; i < MITSU_PLAYER_MAX; i++) {
        fn_1_337C(i, MITSU_MTN_START, 10.0f, 0, -1);
    }
    fn_1_45D4(1);
    HuPrcSleep(60);
    return 0;
}

/* Step MITSU_STEP_NOWINNER: nobody won the minigame alone, all players are sad, on to the next one. Always returns 0. */
s16 fn_1_CC50(void)
{
    s16 i;

    fn_1_3084(MITSU_HOSTMTN_TALK, 10.0f, 0, MITSU_HOSTMTN_IDLE);
    fn_1_270(3);
    fn_1_11538(1, 0x210008, 1, 0);
    fn_1_11384();
    fn_1_112BC();
    HuAudFXPlay(0x3B2);
    for (i = 0; i < MITSU_PLAYER_MAX; i++) {
        fn_1_337C(i, MITSU_MTN_LOSE, 10.0f, 0, MITSU_MTN_IDLE);
    }
    HuPrcSleep(60);
    fn_1_3084(MITSU_HOSTMTN_TALK, 10.0f, 0, MITSU_HOSTMTN_IDLE);
    fn_1_270(2);
    fn_1_11538(1, 0x210013, 1, 0);
    fn_1_11384();
    return 0;
}

/* Step MITSU_STEP_WINNER: gives the windows to the winner of the minigame and names him; he cheers, the others are sad.
 * Always returns 0. */
s16 fn_1_CDF0(void)
{
    s16 i;

    fn_1_10BA4(3, lbl_1_bss_39);
    fn_1_3084(MITSU_HOSTMTN_TALK, 10.0f, 0, MITSU_HOSTMTN_IDLE);
    fn_1_1173C(1, lbl_1_bss_53C[lbl_1_bss_39].charNo + 0x10000, 0);
    fn_1_270(1);
    fn_1_11538(1, 0x210006, 1, 0);
    fn_1_11384();
    fn_1_112BC();
    HuAudFXPlay(0x3B3);
    for (i = 0; i < MITSU_PLAYER_MAX; i++) {
        if (i == lbl_1_bss_39) {
            fn_1_337C(i, MITSU_MTN_WIN, 10.0f, 0, MITSU_MTN_IDLE);
        } else {
            fn_1_337C(i, MITSU_MTN_LOSE, 10.0f, 0, MITSU_MTN_IDLE);
        }
    }
    HuPrcSleep(60);
    return 0;
}

/* Step MITSU_STEP_PICK: the winner turns panels over, one pick to start with. Returns 0 when no pick is left, 1 to quit the
 * mode, 2 when the winner has found all own faces. */
s16 fn_1_CFE8(void)
{
    HuVecF cursorPos = { 0.0f, 50.0f, 0.0f }; /* kept between picks */
    s16 panelNo;
    s16 i;
    s16 pickNum = 1;
    s16 againF = FALSE; /* never set, so its message is never shown */
    s16 extraF = FALSE; /* an extra pick was found: the message names the picks left */

    while (TRUE) {
        HuPrcVSleep();
        fn_1_10BA4(3, lbl_1_bss_39);
        if (extraF == TRUE) {
            fn_1_1173C(1, lbl_1_bss_53C[lbl_1_bss_39].charNo + 0x10000, 0);
            if (pickNum == 1) {
                fn_1_1173C(1, 0x21000F, 1);
            } else {
                fn_1_1173C(1, 0x210010, 1);
            }
            fn_1_270(2);
            fn_1_11538(1, 0x210011, 1, 0);
            fn_1_11384();
        } else if (againF == TRUE) {
            fn_1_270(1);
            fn_1_11538(1, 0x210009, 1, 0);
            fn_1_11384();
        } else {
            fn_1_1173C(1, lbl_1_bss_53C[lbl_1_bss_39].charNo + 0x10000, 0);
            fn_1_11538(1, 0x210007, 1, 0);
            fn_1_11384();
        }
        fn_1_4CAC(&cursorPos);
        HuPrcSleep(60);
        fn_1_11010(0x20001, 0);
        for (i = 0; i < MITSU_PLAYER_MAX; i++) {
            fn_1_337C(i, MITSU_MTN_WATCH, 30.0f, HU3D_MOTATTR_LOOP, -1);
        }
        while (TRUE) {
            HuPrcVSleep();
            panelNo = fn_1_5444(lbl_1_bss_39);
            if (panelNo != -1) {
                break;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_START) {
                panelNo = -1;
                break;
            }
        }
        for (i = 0; i < MITSU_PLAYER_MAX; i++) {
            fn_1_337C(i, MITSU_MTN_IDLE, 10.0f, HU3D_MOTATTR_LOOP, -1);
        }
        fn_1_110E8();
        fn_1_4EEC(&cursorPos);
        if (panelNo == -1) {
            fn_1_10BA4(1, 0);
            fn_1_3084(MITSU_HOSTMTN_TALK, 10.0f, 0, MITSU_HOSTMTN_IDLE);
            fn_1_270(3);
            fn_1_11538(1, 0x210002, 1, 0); /* quit? 0 yes */
            panelNo = fn_1_11430(TRUE, 1);
            if (panelNo == 0) {
                return 1;
            }
            continue;
        }
        againF = FALSE;
        fn_1_7FFC(panelNo);
        lbl_1_bss_9E[panelNo] = fn_1_8780(panelNo);
        switch (fn_1_8780(panelNo)) {
            case MITSU_KIND_PLAYER0:
            case MITSU_KIND_PLAYER0 + 1:
            case MITSU_KIND_PLAYER0 + 2:
            case MITSU_KIND_PLAYER3:
                if (lbl_1_bss_39 == fn_1_8780(panelNo)) {
                    fn_1_0(lbl_1_bss_18->mdlId[panelNo], 0x3BD);
                    fn_1_270(1);
                    fn_1_11538(1, 0x21000E, 1, 0);
                    fn_1_11384();
                    fn_1_112BC();
                    fn_1_337C(lbl_1_bss_39, MITSU_MTN_WIN, 10.0f, 0, MITSU_MTN_IDLE);
                    HuPrcSleep(60);
                    lbl_1_bss_53C[lbl_1_bss_39].faceNum++;
                    if (lbl_1_bss_53C[lbl_1_bss_39].faceNum == MITSU_GOAL - 1) {
                        fn_1_1173C(1, lbl_1_bss_53C[lbl_1_bss_39].charNo + 0x10000, 0);
                        fn_1_270(1);
                        fn_1_11538(1, 0x210012, 1, 0);
                        fn_1_11384();
                    } else if (lbl_1_bss_53C[lbl_1_bss_39].faceNum == MITSU_GOAL) {
                        lbl_1_bss_46 = 0;
                        fn_1_10BA4(1, 0);
                        fn_1_270(2);
                        fn_1_11538(1, 0x210014, 1, 0);
                        fn_1_11384();
                        fn_1_112BC();
                        return 2;
                    }
                } else {
                    fn_1_337C(fn_1_8780(panelNo), MITSU_MTN_DAMAGE, 10.0f, 0, MITSU_MTN_IDLE);
                    fn_1_0(lbl_1_bss_18->mdlId[panelNo], 0x3BE);
                    fn_1_270(3);
                    fn_1_11538(1, 0x21000D, 1, 0);
                    fn_1_11384();
                    fn_1_112BC();
                    fn_1_337C(lbl_1_bss_39, MITSU_MTN_LOSE, 10.0f, 0, MITSU_MTN_IDLE);
                    HuPrcSleep(60);
                    fn_1_84B8(panelNo);
                }
                break;
            case MITSU_KIND_PICK1:
                extraF = TRUE;
                fn_1_0(lbl_1_bss_18->mdlId[panelNo], 0x3BF);
                fn_1_270(1);
                fn_1_11538(1, 0x210009, 1, 0);
                fn_1_11384();
                fn_1_112BC();
                pickNum++;
                fn_1_879C(panelNo);
                fn_1_337C(lbl_1_bss_39, MITSU_MTN_WIN, 10.0f, 0, MITSU_MTN_IDLE);
                break;
            case MITSU_KIND_PICK2:
                extraF = TRUE;
                fn_1_0(lbl_1_bss_18->mdlId[panelNo], 0x3BF);
                fn_1_1173C(1, 0x210010, 0);
                fn_1_270(1);
                fn_1_11538(1, 0x21000A, 1, 0);
                fn_1_11384();
                fn_1_112BC();
                pickNum += 2;
                fn_1_879C(panelNo);
                fn_1_337C(lbl_1_bss_39, MITSU_MTN_WIN, 10.0f, 0, MITSU_MTN_IDLE);
                break;
            case MITSU_KIND_BOMB:
                fn_1_0(lbl_1_bss_18->mdlId[panelNo], 0x3BF);
                fn_1_270(1);
                fn_1_11538(1, 0x21000B, 1, 0);
                fn_1_11384();
                fn_1_112BC();
                fn_1_8E48(panelNo);
                break;
            case MITSU_KIND_WIND:
                fn_1_0(lbl_1_bss_18->mdlId[panelNo], 0x3BF);
                fn_1_11538(1, 0x21000C, 1, 0);
                fn_1_11384();
                fn_1_112BC();
                fn_1_9B2C(panelNo);
                break;
        }
        if (--pickNum <= 0) {
            break;
        }
    }
    fn_1_112BC();
    HuPrcSleep(60);
    fn_1_10BA4(1, 0);
    fn_1_270(2);
    fn_1_11538(1, 0x210013, 1, 0);
    fn_1_11384();
    return 0;
}

/* Step 40: ceremony. The host walks to the chest, it shakes and opens, the winner jumps out of it and the losers fly
   away. Then "again?": returns 0 for yes, 1 for no or cancel. */
s16 fn_1_E430(void)
{
    s16 i;
    s16 choice;

    HuPrcSleep(5);
    fn_1_AF6C(FALSE);
    HuPrcSleep(5);
    fn_1_2A10(TRUE);
    fn_1_2F84();
    fn_1_1728(2);
    HuPrcSleep(300);
    if (lbl_1_data_420[MITSU_BGM_MAIN] != -1) {
        HuAudSStreamFadeOut(lbl_1_data_420[MITSU_BGM_MAIN], 1000);
    }
    lbl_1_data_420[MITSU_BGM_MAIN] = -1;
    fn_1_3084(MITSU_HOSTMTN_TALK, 10.0f, 0, MITSU_HOSTMTN_IDLE);
    fn_1_270(2);
    fn_1_11538(1, 0x210015, 1, 0);
    for (i = 0; i < MITSU_PLAYER_MAX; i++) {
        Hu3DModelScaleSet(lbl_1_data_0[i]->mdlId[0], 0.9f, 0.9f, 0.9f);
    }
    HuPrcSleep(60);
    fn_1_2908(TRUE);
    HuPrcSleep(120);
    fn_1_2908(TRUE);
    HuPrcSleep(120);
    fn_1_2908(FALSE);
    HuAudFXPlay(0x3BA);
    fn_1_29B0();
    HuPrcSleep(10);
    fn_1_34D0(lbl_1_bss_39);
    HuPrcSleep(60);
    GMesCreate(GMES_MES_MG_WINNER, 3, lbl_1_bss_53C[lbl_1_bss_39].charNo, -1, -1, -1, -1, -1, -1, -1);
    lbl_1_data_420[MITSU_BGM_GOAL] = HuAudBGMPlay(0x30);
    fn_1_3084(MITSU_HOSTMTN_CHEER, 10.0f, HU3D_MOTATTR_LOOP, MITSU_HOSTMTN_IDLE);
    fn_1_1173C(1, lbl_1_bss_53C[lbl_1_bss_39].charNo + 0x10000, 0);
    fn_1_270(1);
    fn_1_11538(1, 0x210016, 1, 0);
    HuPrcSleep(60);
    fn_1_3B10(lbl_1_bss_39);
    fn_1_11384();
    fn_1_112BC();
    HuPrcSleep(60);
    fn_1_3084(MITSU_HOSTMTN_TALK, 10.0f, 0, MITSU_HOSTMTN_IDLE);
    fn_1_11538(1, 0x210017, 1, 0); /* again? 0 yes */
    choice = fn_1_11430(TRUE, 1);
    if (choice == 0) {
        return 0;
    }
    fn_1_3084(MITSU_HOSTMTN_BYE, 10.0f, HU3D_MOTATTR_LOOP, MITSU_HOSTMTN_IDLE);
    return 1;
}

/* Main flow: runs the MITSU_STEP_* steps until the mode is left. Returns MITSU_EXIT_*. */
s16 fn_1_EACC(void)
{
    s16 result;
    s16 step = MITSU_STEP_INTRO;

    fn_1_10BA4(1, 0);
    if (lbl_1_bss_30 == 1) {
        if (lbl_1_bss_39 == -1) {
            step = MITSU_STEP_NOWINNER;
        } else {
            step = MITSU_STEP_WINNER;
        }
    }
    fn_1_C2C8();
    while (TRUE) {
        HuPrcVSleep();
        switch (step) {
            case MITSU_STEP_INTRO:
                result = fn_1_C4A4();
                if (result == 1) {
                    return MITSU_EXIT_QUIT;
                }
                step = MITSU_STEP_NEXTMG;
                break;
            case MITSU_STEP_NEXTMG:
                result = fn_1_C80C();
                if (result == 1) {
                    return MITSU_EXIT_QUIT;
                }
                return MITSU_EXIT_PLAYMG;
            case MITSU_STEP_NOWINNER:
                result = fn_1_CC50();
                step = MITSU_STEP_NEXTMG;
                break;
            case MITSU_STEP_WINNER:
                result = fn_1_CDF0();
                step = MITSU_STEP_PICK;
                break;
            case MITSU_STEP_PICK:
                result = fn_1_CFE8();
                if (result == 1) {
                    return MITSU_EXIT_QUIT;
                }
                if (result == 2) {
                    step = MITSU_STEP_GOAL;
                } else {
                    step = MITSU_STEP_NEXTMG;
                }
                break;
            case MITSU_STEP_GOAL:
                result = fn_1_E430();
                if (result == 1) {
                    return MITSU_EXIT_QUIT;
                }
                return MITSU_EXIT_AGAIN;
        }
    }
}
