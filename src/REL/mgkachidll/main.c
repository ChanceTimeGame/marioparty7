/* mgkachidll: Minigame Cruise mode "Volcano Peril" (first player to a chosen number of minigame
 * wins). */
#define MGKACHIDLL_IMPL /* s32 HuAudAUXSet in game/audio.h */
#include "REL/mgkachidll.h"

typedef void (*VoidFunc)(void);
extern const VoidFunc _ctors[];
extern const VoidFunc _dtors[];

/* .rodata: float constants are plain literals in the code. */

u32 lbl_1_data_0[12] = { 0x10000, 0x10001, 0x10002, 0x10003, 0x10004, 0x10005, 0x10006, 0x10007, 0x10008, 0x10009, 0x1000A, 0x1000B }; /* name message per charNo */
MGKACHI_STAGEMDL lbl_1_data_30[14] = {
    { 0xBF0000, { 0.0f, 0.0f, 0.0f }, 0x40000001 }, /* entry 0 is replaced by 0xBF0000, 1 or 3 per winGoal */
    { 0xBF0005, { 0.0f, 0.0f, 0.0f }, 0x40000001 },
    { 0xBF0006, { 0.0f, 0.0f, 0.0f }, 0x40000001 },
    { 0xBF000B, { 0.0f, -1000.0f, 1000.0f }, 0x00000001 },
    { 0xBF000A, { 0.0f, -1000.0f, 1000.0f }, 0x00000001 },
    { 0xBF000D, { 0.0f, 0.0f, 0.0f }, 0 },
    { 0xBF000E, { 0.0f, 0.0f, 0.0f }, 0 },
    { 0xBF000F, { 0.0f, 0.0f, 0.0f }, 0 },
    { 0xBF0010, { 0.0f, 0.0f, 0.0f }, 0 },
    { 0xBF0011, { 0.0f, 0.0f, 0.0f }, 0 },
    { 0xBF0012, { 0.0f, 0.0f, 0.0f }, 0 },
    { 0xBF0013, { 0.0f, 0.0f, 0.0f }, 0 },
    { 0xBF0008, { 0.0f, 0.0f, 0.0f }, 0x40000040 },
    { 0xBF0009, { 0.0f, 0.0f, 0.0f }, 0x40000001 },
};
u32 lbl_1_data_148[5] = { 0xBF0026, 0xBF0027, 0xBF0029, 0xBF0028, 0xBF002A }; /* guide motions */
u32 lbl_1_data_15C[24] = { 0xBF0030, 0xBF0031, 0xBF0032, 0xBF0033, 0xBF0034, 0xBF0035, 0xBF0036, 0xBF0037, 0xBF0038, 0xBF0050, 0xBF005D, 0xBF0051,
    0xBF0052, 0xBF0053, 0xBF0054, 0xBF0055, 0xBF0056, 0xBF0057, 0xBF0058, 0xBF0059, 0xBF005A, 0xBF005B, 0xBF005C, 0xBF005E }; /* setup menu sprites */
u32 lbl_1_data_1BC[9] = { 0xB00000, 0xB00003, 0xB00004, 0xB0001D, 0xB0001E, 0xB0000B, 0xB00002, 0xB00006, 0xB00007 }; /* player motions */
f32 lbl_1_data_1E0[3] = { 600.0f, 1100.0f, 1600.0f }; /* highest camera top per winGoal */
HuVecF lbl_1_data_1EC = { -20.0f, 0.0f, -40.0f }; /* both global lights: position */
HuVecF lbl_1_data_1F8 = { -1.0f, 1.0f, -0.5f }; /* light 0 direction */
HuVecF lbl_1_data_204 = { 1.0f, 1.0f, -0.5f }; /* light 1 direction */
GXColor lbl_1_data_210 = { 0xCC, 0x4C, 0x4C, 0xC8 };
s16 lbl_1_data_214[3][4] = { { 0, 1, 2, 3 }, { 0, 2, 1, 3 }, { 0, 3, 1, 2 } }; /* 2 vs 2 team orders */
s16 lbl_1_data_22C[4][4] = { { 0, 1, 2, 3 }, { 1, 0, 2, 3 }, { 2, 0, 1, 3 }, { 3, 0, 1, 2 } }; /* 1 vs 3 team orders */
s32 lbl_1_data_24C[3] = { 3, 5, 7 }; /* wins needed per winGoal */
s8 lbl_1_data_258[4] = { 0, 1, 2, 3 }; /* player numbers sorted by result, best first (fn_1_75B8) */
s8 lbl_1_data_25C[4] = { 0, 1, 2, 3 }; /* rank per sorted place, ties share one */
f32 lbl_1_data_260[3] = { 200.0f, 745.0f, 1245.0f }; /* carrier heights */
char lbl_1_data_26C[] = "guide";
char lbl_1_data_272[] = "%d\n";
s16 lbl_1_data_276[7] = { 0, 0, 0, 0, 0, 0, 0 }; /* banner sound played, per bannerMdl */
s32 lbl_1_data_284 = -1; /* flyer sound handle */
char lbl_1_data_288[] = "npc";
u32 lbl_1_data_28C[10] = { 0xBF0019, 0xBF001A, 0xBF001B, 0xBF001C, 0xBF001D, 0xBF001E, 0xBF001F, 0xBF0020, 0xBF0021, 0xBF0022 }; /* dice numbers */
/* .bss, declared last address first. */
s32 lbl_1_bss_250[2]; /* [0] = omovlevtno: 0 new game, else back from a minigame */
MGKACHI_GAME lbl_1_bss_244;
MGKACHI_WORK lbl_1_bss_114;
s16 lbl_1_bss_10C[4]; /* only [0] is used: frames until the next eruption check */
HU3D_MODELID lbl_1_bss_104[4]; /* eruption models */
OMCAMERAVIEW lbl_1_bss_E8;
s8 lbl_1_bss_E4[4]; /* result score per player: wins * 10, plus the tie-break die */
HU3D_MODELID lbl_1_bss_E2; /* flyer */
HU3D_MODELID lbl_1_bss_E0; /* rider of the flyer (hook "npc") */
s16 lbl_1_bss_DE; /* 1 while the losers walk in (fn_1_3320) */
s16 lbl_1_bss_DC; /* 1 while the flyer rolls over */
OMOBJ *lbl_1_bss_CC[4]; /* tie-break dice, per player */
MGKACHI_DICENUM lbl_1_bss_2C[10];
s16 lbl_1_bss_2A; /* 1 when START may open the quit window */
s16 lbl_1_bss_28; /* 1 while paused */
s32 lbl_1_bss_24; /* 1 once the flyer sound of this pass started */
s32 lbl_1_bss_20; /* flyer frame counter */
u8 lbl_1_bss_1C; /* next eruption model, 0 to 3 */
OMOBJ *lbl_1_bss_18; /* minigame picker (fn_1_F698) */
OMOBJ *lbl_1_bss_14; /* final flyer (fn_1_D07C, then fn_1_BFB4) */
OMOBJ *lbl_1_bss_10; /* omOutView; objFunc cleared while a camera motion runs */
OMOBJ *lbl_1_bss_C;
OMOBJ *lbl_1_bss_8;
OMOBJ *lbl_1_bss_4; /* fn_1_3320; work[0..] = loser walk: work[0] winners, work[1..3] step per sorted place */
OMOBJMAN *lbl_1_bss_0;

/* Functions. Keep address order. */

/* Plays the voice of a character. Unused. */
void fn_1_0(s16 charNo)
{
    s32 seId[12] = { 0x20F, 0x1F7, 0x257, 0x2B7, 0x287, 0x1AF, 0x29F, 0x1C7, 0x26F, 0x1DF, 0x227, 0x23F };

    if (charNo < 0 || charNo > 11) {
        return;
    }
    HuAudFXPlay(seId[charNo]);
}

/* Host voice: 1 cheerful, 2 question, 3 trouble. */
void fn_1_C0(s16 voice)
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

/* Plays a sound panned to a model's screen position; returns its handle. */
s32 fn_1_124(HU3D_MODELID modelId, s32 seId)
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

/* Pans a running sound (handle, -1 = none) to a model's screen position. */
void fn_1_208(HU3D_MODELID modelId, s32 seNo)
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

/* REL entry point (same code as REL/executor.c, which cannot be split out here: it sits between module functions). */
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

/* Restores or resets the mode state, builds the scene and starts the main process. */
void ObjectSetup(void)
{
    lbl_1_bss_250[0] = omovlevtno;
    fn_1_4340();
    lbl_1_bss_0 = omInitObjMan(200, 0x2000);
    memset(&lbl_1_bss_114, 0, sizeof(lbl_1_bss_114));
    lbl_1_bss_114.teamScale = 1.0f;
    lbl_1_bss_114.grpId = -1;
    lbl_1_bss_114.bgmId = -1;
    lbl_1_bss_114.envSe = -1;
    lbl_1_bss_114.winner[0] = lbl_1_bss_114.winner[1] = lbl_1_bss_114.winner[2] = lbl_1_bss_114.winner[3] = -1;
    lbl_1_bss_DE = 0;
    fn_1_F09C();
    fn_1_794();
    fn_1_DC4();
    fn_1_2FC4();
    fn_1_10694();
    lbl_1_bss_4 = omAddObjEx(lbl_1_bss_0, 0x1000, 0, 0, -1, fn_1_3320);
    lbl_1_bss_8 = omAddObjEx(lbl_1_bss_0, 0x1000, 0, 0, -1, fn_1_3C7C);
    lbl_1_bss_C = omAddObjEx(lbl_1_bss_0, 0x1000, 0, 0, -1, fn_1_3F70);
    HuPrcChildCreate(fn_1_4244, 0x3000, 0x5000, 0, lbl_1_bss_0);
}

/* Creates the setup menu sprite group, hidden and off screen (once). Members 0 to 0x16 are the sprites of
 * lbl_1_data_15C, 0x17 to 0x1A the player names (player number, or COM level). */
void fn_1_55C(void)
{
    ANIMDATA *anim[24];
    s32 i;
    HUSPR_GROUPID grpId;

    if (lbl_1_bss_114.grpId == -1) {
        grpId = HuSprGrpCreate(27);
        lbl_1_bss_114.grpId = grpId;
        HuSprGrpPosSet(grpId, -288.0f, 240.0f);
        lbl_1_bss_114.menuGrpF = 1;
        for (i = 0; i < 24; i++) {
            anim[i] = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_data_15C[i], HU_MEMNUM_OVL, HEAP_DATA));
            if (i <= 22) {
                HuSprGrpMemberSet(grpId, i, HuSprCreate(anim[i], 0x802, 0));
                HuSprDispOff(grpId, i);
            }
        }
        for (i = 0; i < 4; i++) {
            lbl_1_bss_114.nameScale[i] = 1.0f;
            if (lbl_1_bss_114.player[i].iscom != 0) {
                HuSprGrpMemberSet(grpId, i + 0x17, HuSprCreate(anim[23], 0x802, 0));
                HuSprBankSet(grpId, i + 0x17, lbl_1_bss_114.player[i].dif + 13);
            } else {
                HuSprGrpMemberSet(grpId, i + 0x17, HuSprCreate(anim[23], 0x802, 0));
                HuSprBankSet(grpId, i + 0x17, i);
            }
            HuSprDispOff(grpId, i + 0x17);
        }
        for (i = 0; i < 2; i++) {
            lbl_1_bss_114.arrowScale[i] = 1.0f;
        }
    }
}

/* Builds the scene: camera, lights, shadow, stage models, eruption models and the goal's extra model. */
void fn_1_794(void)
{
    HuVecF shadowPos = { 0.0f, 3000.0f, 500.0f };
    HuVecF shadowUp = { 0.0f, 1.0f, 0.1f };
    HuVecF shadowTarget = { 0.0f, 0.0f, -10.0f };
    u32 stageMdl[3] = { 0xBF0000, 0xBF0001, 0xBF0003 }; /* per winGoal */
    s32 i;
    HU3D_MODELID mdlId;
    HU3D_LIGHTID lightId;

    Hu3DCameraCreate(1);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraPerspectiveSet(1, 18.0f, 60.0f, 25000.0f, 1.2f);
    Hu3DCameraPosSet(1, 0.0f, 2000.0f, 5000.0f, 0.0f, 1.0f, 0.0f, 0.0f, 100.0f, -500.0f);
    lbl_1_bss_E8.center.x = Center.x = 0.0f;
    lbl_1_bss_E8.center.y = Center.y = 200.0f;
    lbl_1_bss_E8.center.z = Center.z = 0.0f;
    lbl_1_bss_E8.rot.x = CRot.x = -4.0f;
    lbl_1_bss_E8.rot.y = CRot.y = 0.0f;
    lbl_1_bss_E8.rot.z = CRot.z = 0.0f;
    lbl_1_bss_E8.zoom = CZoom = 3000.0f;
    lbl_1_bss_10 = omAddObjEx(lbl_1_bss_0, 0x7FDA, 0, 0, -1, omOutView);
    lightId = lbl_1_bss_114.gLightId[0] = Hu3DGLightCreateV(&lbl_1_data_1EC, &lbl_1_data_1F8, &lbl_1_data_210);
    Hu3DGLightStaticSet(lightId, TRUE);
    Hu3DGLightInfinitytSet(lightId);
    lightId = lbl_1_bss_114.gLightId[1] = Hu3DGLightCreateV(&lbl_1_data_1EC, &lbl_1_data_204, &lbl_1_data_210);
    Hu3DGLightStaticSet(lightId, TRUE);
    Hu3DGLightInfinitytSet(lightId);
    Hu3DShadowCreate(30.0f, 20.0f, 5000.0f);
    Hu3DShadowPosSet(&shadowPos, &shadowUp, &shadowTarget);
    Hu3DShadowTPLvlSet(0.6f);
    for (i = 0; i < 14; i++) {
        if (i == 0) {
            lbl_1_bss_114.mdlId[i] = mdlId = Hu3DModelCreate(HuDataSelHeapReadNum(stageMdl[lbl_1_bss_244.winGoal], HU_MEMNUM_OVL, HEAP_DATA));
        } else {
            lbl_1_bss_114.mdlId[i] = mdlId = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_30[i].dataNum, HU_MEMNUM_OVL, HEAP_DATA));
        }
        Hu3DModelPosSetV(mdlId, &lbl_1_data_30[i].pos);
        Hu3DModelAttrSet(mdlId, lbl_1_data_30[i].attr);
        if (i >= 5 && i <= 11) {
            Hu3DMotionSpeedSet(mdlId, 0.0f);
        }
        if (i == 12) {
            Hu3DModelShadowMapSet(mdlId);
            Hu3DModelShadowMapColorSet(mdlId, 0.5f);
        }
        if (i == 13) {
            Hu3DMotionSpeedSet(mdlId, 0.1f);
        }
        Hu3DModelCameraSet(mdlId, 1);
    }
    for (i = 0; i < 4; i++) {
        if (i == 0) {
            lbl_1_bss_104[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0xBF0015, HU_MEMNUM_OVL, HEAP_DATA));
        } else {
            lbl_1_bss_104[i] = Hu3DModelLink(lbl_1_bss_104[0]);
        }
        Hu3DModelAttrSet(lbl_1_bss_104[i], 1);
    }
    lbl_1_bss_114.goalMdl = -1;
    if (lbl_1_bss_244.winGoal == 1) {
        lbl_1_bss_114.goalMdl = mdlId = Hu3DModelCreate(HuDataSelHeapReadNum(0xBF0002, HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelAttrSet(mdlId, HU3D_MOTATTR_LOOP);
    } else if (lbl_1_bss_244.winGoal == 2) {
        lbl_1_bss_114.goalMdl = mdlId = Hu3DModelCreate(HuDataSelHeapReadNum(0xBF0004, HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelAttrSet(mdlId, HU3D_MOTATTR_LOOP);
    }
}

/* Loads the four player characters and their motions from GwPlayerConf. */
void fn_1_DC4(void)
{
    s32 i;
    s32 j;
    s16 charNo;
    HU3D_MODELID mdlId;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_114.player[i].charNo = charNo = GwPlayerConf[i].charNo;
        lbl_1_bss_114.player[i].padNo = GwPlayerConf[i].padNo;
        lbl_1_bss_114.player[i].dif = GwPlayerConf[i].dif;
        lbl_1_bss_114.player[i].iscom = GwPlayerConf[i].iscom;
        lbl_1_bss_114.player[i].mdlId = mdlId = CharModelCreate(charNo, 0x10);
        Hu3DModelPosSet(mdlId, 0.0f, 650.0f, 0.0f);
        for (j = 0; j < 9; j++) {
            lbl_1_bss_114.player[i].mtnId[j] = CharMotionCreate(charNo, lbl_1_data_1BC[j]);
        }
        CharMotionSet(charNo, lbl_1_bss_114.player[i].mtnId[0]);
        Hu3DModelAttrSet(lbl_1_bss_114.player[i].mdlId, HU3D_MOTATTR_LOOP);
    }
}

/* Members of the result board group: 0 board, 1 title, then per row (sorted place) rank, face and 7 win marks. */
#define RESULT_SPR_BOARD 0
#define RESULT_SPR_TITLE 1
#define RESULT_SPR_RANK 2
#define RESULT_SPR_FACE 6
#define RESULT_SPR_WIN 10
#define RESULT_WIN_MAX 7

/* anim[] of fn_1_F8C */
#define RESULT_ANIM_BOARD 0
#define RESULT_ANIM_RANK 1 /* 1st to 4th */
#define RESULT_ANIM_TITLE 5
#define RESULT_ANIM_WIN 6
#define RESULT_ANIM_FACE 7 /* per player */

#define RESULT_ANIM_READ(dataNum) HuSprAnimRead(HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_DATA))
#define RESULT_SPR_ADD(no, animNo, x, y) \
    HuSprGrpMemberSet(grpId, no, HuSprCreate(anim[animNo], 0x802, 0)); \
    HuSprPosSet(grpId, no, x, y)

/* Final result board: slides in, waits for A on pad 0, slides out. The board picture and the rows depend on the team type,
 * the goal (how many win marks must fit) and which team won. */
void fn_1_F8C(void)
{
    ANIMDATA *anim[11];
    u32 dataNum[7] = { 0xBF0039, 0xBF003A, 0xBF003B, 0xBF003C, 0xBF003D, 0xBF0040, 0xBF005F }; /* [0] is not used */
    s32 i;
    s32 j;
    HUSPR_GROUPID grpId;

    grpId = HuSprGrpCreate(38);
    HuSprGrpPosSet(grpId, -288.0f, 220.0f);
    for (i = 0; i < 4; i++) {
        anim[i + RESULT_ANIM_FACE] = RESULT_ANIM_READ(lbl_1_bss_114.player[i].charNo + 0xBF0051);
    }
    for (i = 1; i < 7; i++) {
        anim[i] = RESULT_ANIM_READ(dataNum[i]);
    }
    switch (lbl_1_bss_244.teamType) {
        case 0: /* 4 player */
            switch (lbl_1_bss_244.winGoal) {
                case 0:
                    anim[RESULT_ANIM_BOARD] = RESULT_ANIM_READ(0xBF0041);
                    for (i = 0; i < 4; i++) {
                        RESULT_SPR_ADD(i + RESULT_SPR_RANK, lbl_1_data_25C[i] + RESULT_ANIM_RANK, -84.0f, i * 48 - 72);
                        RESULT_SPR_ADD(i + RESULT_SPR_FACE, lbl_1_data_258[i] + RESULT_ANIM_FACE, -44.0f, i * 48 - 72);
                        for (j = 0; j < RESULT_WIN_MAX; j++) {
                            if (j < lbl_1_bss_E4[i] / 10) {
                                RESULT_SPR_ADD(RESULT_SPR_WIN + i * RESULT_WIN_MAX + j, RESULT_ANIM_WIN, j * 36 + 4, i * 48 - 72);
                            }
                        }
                    }
                    break;
                case 1:
                    anim[RESULT_ANIM_BOARD] = RESULT_ANIM_READ(0xBF0046);
                    for (i = 0; i < 4; i++) {
                        RESULT_SPR_ADD(i + RESULT_SPR_RANK, lbl_1_data_25C[i] + RESULT_ANIM_RANK, -100.0f, i * 48 - 72);
                        RESULT_SPR_ADD(i + RESULT_SPR_FACE, lbl_1_data_258[i] + RESULT_ANIM_FACE, -56.0f, i * 48 - 72);
                        for (j = 0; j < RESULT_WIN_MAX; j++) {
                            if (j < lbl_1_bss_E4[i] / 10) {
                                RESULT_SPR_ADD(RESULT_SPR_WIN + i * RESULT_WIN_MAX + j, RESULT_ANIM_WIN, j * 32 - 20, i * 48 - 72);
                            }
                        }
                    }
                    break;
                case 2:
                    anim[RESULT_ANIM_BOARD] = RESULT_ANIM_READ(0xBF004B);
                    for (i = 0; i < 4; i++) {
                        RESULT_SPR_ADD(i + RESULT_SPR_RANK, lbl_1_data_25C[i] + RESULT_ANIM_RANK, -132.0f, i * 48 - 72);
                        RESULT_SPR_ADD(i + RESULT_SPR_FACE, lbl_1_data_258[i] + RESULT_ANIM_FACE, -88.0f, i * 48 - 72);
                        for (j = 0; j < RESULT_WIN_MAX; j++) {
                            if (j < lbl_1_bss_E4[i] / 10) {
                                RESULT_SPR_ADD(RESULT_SPR_WIN + i * RESULT_WIN_MAX + j, RESULT_ANIM_WIN, j * 32 - 48, i * 48 - 72);
                            }
                        }
                    }
                    break;
            }
            break;
        case 1: /* 2 vs 2 */
            switch (lbl_1_bss_244.winGoal) {
                case 0:
                    if (lbl_1_bss_244.order[0] == lbl_1_data_258[0]) {
                        anim[RESULT_ANIM_BOARD] = RESULT_ANIM_READ(0xBF0042);
                    } else {
                        anim[RESULT_ANIM_BOARD] = RESULT_ANIM_READ(0xBF0043);
                    }
                    for (i = 0; i < 4; i++) {
                        RESULT_SPR_ADD(i + RESULT_SPR_FACE, lbl_1_data_258[i] + RESULT_ANIM_FACE, -44.0f, i * 48 - 72);
                        if ((i & 1) == 0) {
                            for (j = 0; j < RESULT_WIN_MAX; j++) {
                                if (j < lbl_1_bss_E4[i] / 10) {
                                    RESULT_SPR_ADD(RESULT_SPR_WIN + i * RESULT_WIN_MAX + j, RESULT_ANIM_WIN, j * 36 + 4, i * 48 - 48);
                                }
                            }
                            RESULT_SPR_ADD(i + RESULT_SPR_RANK, i / 2 + RESULT_ANIM_RANK, -80.0f, i * 48 - 48);
                        }
                    }
                    break;
                case 1:
                    if (lbl_1_bss_244.order[0] == lbl_1_data_258[0]) {
                        anim[RESULT_ANIM_BOARD] = RESULT_ANIM_READ(0xBF0047);
                    } else {
                        anim[RESULT_ANIM_BOARD] = RESULT_ANIM_READ(0xBF0048);
                    }
                    for (i = 0; i < 4; i++) {
                        RESULT_SPR_ADD(i + RESULT_SPR_FACE, lbl_1_data_258[i] + RESULT_ANIM_FACE, -64.0f, i * 48 - 72);
                        if ((i & 1) == 0) {
                            for (j = 0; j < RESULT_WIN_MAX; j++) {
                                if (j < lbl_1_bss_E4[i] / 10) {
                                    RESULT_SPR_ADD(RESULT_SPR_WIN + i * RESULT_WIN_MAX + j, RESULT_ANIM_WIN, j * 32 - 20, i * 48 - 48);
                                }
                            }
                            RESULT_SPR_ADD(i + RESULT_SPR_RANK, i / 2 + RESULT_ANIM_RANK, -100.0f, i * 48 - 48);
                        }
                    }
                    break;
                case 2:
                    if (lbl_1_bss_244.order[0] == lbl_1_data_258[0]) {
                        anim[RESULT_ANIM_BOARD] = RESULT_ANIM_READ(0xBF004C);
                    } else {
                        anim[RESULT_ANIM_BOARD] = RESULT_ANIM_READ(0xBF004D);
                    }
                    for (i = 0; i < 4; i++) {
                        RESULT_SPR_ADD(i + RESULT_SPR_FACE, lbl_1_data_258[i] + RESULT_ANIM_FACE, -96.0f, i * 48 - 72);
                        if ((i & 1) == 0) {
                            for (j = 0; j < RESULT_WIN_MAX; j++) {
                                if (j < lbl_1_bss_E4[i] / 10) {
                                    RESULT_SPR_ADD(RESULT_SPR_WIN + i * RESULT_WIN_MAX + j, RESULT_ANIM_WIN, j * 32 - 52, i * 48 - 48);
                                }
                            }
                            RESULT_SPR_ADD(i + RESULT_SPR_RANK, i / 2 + RESULT_ANIM_RANK, -132.0f, i * 48 - 48);
                        }
                    }
                    break;
            }
            break;
        case 2: /* 1 vs 3 */
            switch (lbl_1_bss_244.winGoal) {
                case 0:
                    if (lbl_1_bss_244.order[0] == lbl_1_data_258[0]) {
                        anim[RESULT_ANIM_BOARD] = RESULT_ANIM_READ(0xBF0044);
                        for (i = 0; i < 4; i++) {
                            RESULT_SPR_ADD(i + RESULT_SPR_FACE, lbl_1_data_258[i] + RESULT_ANIM_FACE, -44.0f, i * 48 - 70);
                            if (i < 2) {
                                RESULT_SPR_ADD(i + RESULT_SPR_RANK, lbl_1_data_25C[i] + RESULT_ANIM_RANK, -84.0f, i * 96 - 70);
                                for (j = 0; j < RESULT_WIN_MAX; j++) {
                                    if (j < lbl_1_bss_E4[i] / 10) {
                                        RESULT_SPR_ADD(RESULT_SPR_WIN + i * RESULT_WIN_MAX + j, RESULT_ANIM_WIN, j * 36 + 4, i * 96 - 70);
                                    }
                                }
                            }
                        }
                    } else {
                        anim[RESULT_ANIM_BOARD] = RESULT_ANIM_READ(0xBF0045);
                        for (i = 0; i < 4; i++) {
                            RESULT_SPR_ADD(i + RESULT_SPR_FACE, lbl_1_data_258[i] + RESULT_ANIM_FACE, -44.0f, i * 48 - 74);
                            if (i != 0 && i != 2) {
                                RESULT_SPR_ADD(i + RESULT_SPR_RANK, i / 2 + RESULT_ANIM_RANK, -84.0f, i * 48 - 74);
                                for (j = 0; j < RESULT_WIN_MAX; j++) {
                                    if (j < lbl_1_bss_E4[i] / 10) {
                                        RESULT_SPR_ADD(RESULT_SPR_WIN + i * RESULT_WIN_MAX + j, RESULT_ANIM_WIN, j * 32, i * 48 - 74);
                                    }
                                }
                            }
                        }
                    }
                    break;
                case 1:
                    if (lbl_1_bss_244.order[0] == lbl_1_data_258[0]) {
                        anim[RESULT_ANIM_BOARD] = RESULT_ANIM_READ(0xBF0049);
                        for (i = 0; i < 4; i++) {
                            RESULT_SPR_ADD(i + RESULT_SPR_FACE, lbl_1_data_258[i] + RESULT_ANIM_FACE, -64.0f, i * 48 - 70);
                            if (i < 2) {
                                RESULT_SPR_ADD(i + RESULT_SPR_RANK, lbl_1_data_25C[i] + RESULT_ANIM_RANK, -104.0f, i * 96 - 70);
                                for (j = 0; j < RESULT_WIN_MAX; j++) {
                                    if (j < lbl_1_bss_E4[i] / 10) {
                                        RESULT_SPR_ADD(RESULT_SPR_WIN + i * RESULT_WIN_MAX + j, RESULT_ANIM_WIN, j * 32 - 20, i * 96 - 70);
                                    }
                                }
                            }
                        }
                    } else {
                        anim[RESULT_ANIM_BOARD] = RESULT_ANIM_READ(0xBF004A);
                        for (i = 0; i < 4; i++) {
                            RESULT_SPR_ADD(i + RESULT_SPR_FACE, lbl_1_data_258[i] + RESULT_ANIM_FACE, -64.0f, i * 48 - 74);
                            if (i != 0 && i != 2) {
                                RESULT_SPR_ADD(i + RESULT_SPR_RANK, i / 2 + RESULT_ANIM_RANK, -104.0f, i * 48 - 74);
                                for (j = 0; j < RESULT_WIN_MAX; j++) {
                                    if (j < lbl_1_bss_E4[i] / 10) {
                                        RESULT_SPR_ADD(RESULT_SPR_WIN + i * RESULT_WIN_MAX + j, RESULT_ANIM_WIN, j * 32 - 20, i * 48 - 74);
                                    }
                                }
                            }
                        }
                    }
                    break;
                case 2:
                    if (lbl_1_bss_244.order[0] == lbl_1_data_258[0]) {
                        anim[RESULT_ANIM_BOARD] = RESULT_ANIM_READ(0xBF004E);
                        for (i = 0; i < 4; i++) {
                            RESULT_SPR_ADD(i + RESULT_SPR_FACE, lbl_1_data_258[i] + RESULT_ANIM_FACE, -96.0f, i * 48 - 70);
                            if (i < 2) {
                                RESULT_SPR_ADD(i + RESULT_SPR_RANK, lbl_1_data_25C[i] + RESULT_ANIM_RANK, -136.0f, i * 96 - 70);
                                for (j = 0; j < RESULT_WIN_MAX; j++) {
                                    if (j < lbl_1_bss_E4[i] / 10) {
                                        RESULT_SPR_ADD(RESULT_SPR_WIN + i * RESULT_WIN_MAX + j, RESULT_ANIM_WIN, j * 32 - 52, i * 96 - 70);
                                    }
                                }
                            }
                        }
                    } else {
                        anim[RESULT_ANIM_BOARD] = RESULT_ANIM_READ(0xBF004F);
                        for (i = 0; i < 4; i++) {
                            RESULT_SPR_ADD(i + RESULT_SPR_FACE, lbl_1_data_258[i] + RESULT_ANIM_FACE, -96.0f, i * 48 - 74);
                            if (i != 0 && i != 2) {
                                RESULT_SPR_ADD(i + RESULT_SPR_RANK, i / 2 + RESULT_ANIM_RANK, -136.0f, i * 48 - 74);
                                for (j = 0; j < RESULT_WIN_MAX; j++) {
                                    if (j < lbl_1_bss_E4[i] / 10) {
                                        RESULT_SPR_ADD(RESULT_SPR_WIN + i * RESULT_WIN_MAX + j, RESULT_ANIM_WIN, j * 32 - 52, i * 48 - 74);
                                    }
                                }
                            }
                        }
                    }
                    break;
            }
            break;
    }
    HuSprGrpMemberSet(grpId, RESULT_SPR_BOARD, HuSprCreate(anim[RESULT_ANIM_BOARD], 0x810, 0));
    RESULT_SPR_ADD(RESULT_SPR_TITLE, RESULT_ANIM_TITLE, 0.0f, -152.0f);
    for (i = 0; i < 30; i++) {
        HuSprGrpPosSet(grpId, -288.0f + 576.0f * i / 30.0f, 220.0f);
        HuPrcVSleep();
    }
    HuSprGrpPosSet(grpId, 288.0f, 220.0f);
    fn_1_11068(0x20002, 0);
    while (1) {
        if (HuPadBtnDown[0] & PAD_BUTTON_A) {
            HuAudFXPlay(0x26);
            break;
        }
        HuPrcVSleep();
    }
    fn_1_11140();
    for (i = 0; i < 30; i++) {
        HuSprGrpPosSet(grpId, 288.0f + 576.0f * i / 30.0f, 220.0f);
        HuPrcVSleep();
    }
    HuSprGrpKill(grpId);
}

/* Loads the host and its motions, and hooks it onto its carrier. */
void fn_1_2FC4(void)
{
    s32 i;
    HU3D_MODELID modelId;
    HU3D_MOTIONID mtnId;

    lbl_1_bss_114.guideMdl = modelId = Hu3DModelCreate(HuDataSelHeapReadNum(0xBF0025, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelShadowSet(modelId);
    for (i = 0; i < 5; i++) {
        lbl_1_bss_114.guideMtn[i] = mtnId = Hu3DJointMotion(modelId, HuDataSelHeapReadNum(lbl_1_data_148[i], HU_MEMNUM_OVL, HEAP_DATA));
    }
    Hu3DMotionSet(lbl_1_bss_114.guideMdl, lbl_1_bss_114.guideMtn[0]);
    Hu3DModelAttrSet(lbl_1_bss_114.guideMdl, HU3D_MOTATTR_LOOP);
    lbl_1_bss_114.carrierMdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xBF000C, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DMotionStartEndSet(lbl_1_bss_114.carrierMdl, 0.0f, 359.0f);
    Hu3DModelAttrSet(lbl_1_bss_114.carrierMdl, HU3D_MOTATTR_LOOP);
    Hu3DModelHookSet(lbl_1_bss_114.carrierMdl, lbl_1_data_26C, modelId);
    Hu3DModelPosSet(lbl_1_bss_114.carrierMdl, 0.0f, 700.0f, 500.0f);
}

/* Sends the carrier up to the highest height of lbl_1_data_260 that is at most 200 above y; it never goes down. */
void fn_1_3160(f32 y)
{
    s32 i;

    for (i = 2; i >= 0; i--) {
        if (200.0f + y >= lbl_1_data_260[i]) {
            if (lbl_1_bss_114.carrierY < lbl_1_data_260[i]) {
                lbl_1_bss_114.carrierUpF = 1;
                lbl_1_bss_114.carrierY = lbl_1_data_260[i];
                lbl_1_bss_114.carrierSe = fn_1_124(lbl_1_bss_114.carrierMdl, 0x3B4);
            }
            break;
        }
    }
}

/* obj->work[] of fn_1_3320: number of winners, then the walk step of sorted places 1 to 3. */
#define LOSER_WORK_WINNERNUM 0

enum {
    LOSER_STEP_NONE = 0,
    LOSER_STEP_SHOW = 1,
    LOSER_STEP_CLIMB = 2, /* up the side to the stage; its end starts the next loser */
    LOSER_STEP_FRONT = 3, /* towards the camera */
    LOSER_STEP_LEFT = 4,
    LOSER_STEP_RIGHT = 5,
    LOSER_STEP_DONE = 10
};

/* Object: raises the carrier, returns the host from talk to idle, and walks the losers in during the final ceremony. */
void fn_1_3320(OMOBJ *obj)
{
    HuVecF pos;
    f32 stopX[3] = { 100.0f, 280.0f, 470.0f };
    s32 i;
    s32 no;
    f32 maxTime;

    if (lbl_1_bss_114.carrierUpF) {
        Hu3DModelPosGet(lbl_1_bss_114.carrierMdl, &pos);
        if (pos.y <= lbl_1_bss_114.carrierY) {
            pos.y += 2.0f;
            fn_1_208(lbl_1_bss_114.carrierMdl, lbl_1_bss_114.carrierSe);
            if (pos.y > lbl_1_bss_114.carrierY) {
                pos.y = lbl_1_bss_114.carrierY;
                lbl_1_bss_114.carrierUpF = 0;
                HuAudFXStop(lbl_1_bss_114.carrierSe);
                fn_1_A924();
            }
            Hu3DModelPosSetV(lbl_1_bss_114.carrierMdl, &pos);
        }
    }
    if (lbl_1_bss_114.guideTalkF) {
        maxTime = Hu3DMotionMaxTimeGet(lbl_1_bss_114.guideMdl);
        if (Hu3DMotionTimeGet(lbl_1_bss_114.guideMdl) >= maxTime) {
            Hu3DMotionShiftSet(lbl_1_bss_114.guideMdl, lbl_1_bss_114.guideMtn[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            lbl_1_bss_114.guideTalkF = 0;
        }
    }
    if (Hu3DMotionTimeGet(lbl_1_bss_114.carrierMdl) >= 419.0f) {
        Hu3DMotionStartEndSet(lbl_1_bss_114.carrierMdl, 0.0f, 359.0f);
        Hu3DMotionTimeSet(lbl_1_bss_114.carrierMdl, 0.0f);
        Hu3DModelAttrSet(lbl_1_bss_114.carrierMdl, HU3D_MOTATTR_LOOP);
    }
    if (lbl_1_bss_DE != 0) {
        for (i = 3, no = 0; i >= obj->work[LOSER_WORK_WINNERNUM]; i--, no++) {
            Hu3DModelPosGet(lbl_1_bss_114.player[lbl_1_data_258[i]].mdlId, &pos);
            switch (obj->work[i]) {
                case LOSER_STEP_NONE:
                    break;
                case LOSER_STEP_SHOW:
                    CharModelVoiceVolSet(lbl_1_bss_114.player[lbl_1_data_258[i]].charNo, 127);
                    Hu3DModelAttrReset(lbl_1_bss_114.player[lbl_1_data_258[i]].mdlId, 1);
                    obj->work[i]++;
                    break;
                case LOSER_STEP_CLIMB:
                    pos.x += 460.0f / 60.0f;
                    pos.y += 500.0f / 60.0f;
                    if (pos.x >= 410.0f) {
                        Hu3DModelRotSet(lbl_1_bss_114.player[lbl_1_data_258[i]].mdlId, 0.0f, 0.0f, 0.0f);
                        pos.x = 410.0f;
                        pos.y = 0.0f;
                        pos.z = -580.0f;
                        obj->work[i]++;
                        if (i - 1 >= obj->work[LOSER_WORK_WINNERNUM]) {
                            obj->work[i - 1] = LOSER_STEP_SHOW;
                        }
                    }
                    Hu3DModelPosSetV(lbl_1_bss_114.player[lbl_1_data_258[i]].mdlId, &pos);
                    break;
                case LOSER_STEP_FRONT:
                    pos.z += 6.0f;
                    if (pos.z >= -450.0f) {
                        if (pos.x < stopX[no]) {
                            obj->work[i] += 2;
                            Hu3DModelRotSet(lbl_1_bss_114.player[lbl_1_data_258[i]].mdlId, 0.0f, 90.0f, 0.0f);
                        } else {
                            Hu3DModelRotSet(lbl_1_bss_114.player[lbl_1_data_258[i]].mdlId, 0.0f, 270.0f, 0.0f);
                            obj->work[i]++;
                        }
                        pos.z = -450.0f;
                    }
                    Hu3DModelPosSetV(lbl_1_bss_114.player[lbl_1_data_258[i]].mdlId, &pos);
                    break;
                case LOSER_STEP_LEFT:
                    pos.x -= 8.0f;
                    if (pos.x <= stopX[no]) {
                        Hu3DModelRotSet(lbl_1_bss_114.player[lbl_1_data_258[i]].mdlId, 0.0f, 0.0f, 0.0f);
                        CharMotionShiftSet(lbl_1_bss_114.player[lbl_1_data_258[i]].charNo, lbl_1_bss_114.player[lbl_1_data_258[i]].mtnId[8], 0.0f, 8.0f, 0);
                        pos.x = stopX[no];
                        obj->work[i] = LOSER_STEP_DONE;
                    }
                    Hu3DModelPosSetV(lbl_1_bss_114.player[lbl_1_data_258[i]].mdlId, &pos);
                    break;
                case LOSER_STEP_RIGHT:
                    pos.x += 8.0f;
                    if (pos.x >= stopX[no]) {
                        Hu3DModelRotSet(lbl_1_bss_114.player[lbl_1_data_258[i]].mdlId, 0.0f, 0.0f, 0.0f);
                        CharMotionShiftSet(lbl_1_bss_114.player[lbl_1_data_258[i]].charNo, lbl_1_bss_114.player[lbl_1_data_258[i]].mtnId[8], 0.0f, 8.0f, 0);
                        pos.x = stopX[no];
                        obj->work[i] = LOSER_STEP_DONE;
                    }
                    Hu3DModelPosSetV(lbl_1_bss_114.player[lbl_1_data_258[i]].mdlId, &pos);
                    break;
            }
        }
    }
}

/* Object: pulses the team sprite and eases the arrow and name sprites of the setup menu back to scale 1. */
void fn_1_3C7C(OMOBJ *obj)
{
    s32 i;

    if (lbl_1_bss_114.grpId != -1) {
        if (lbl_1_bss_114.teamScaleDownF) {
            lbl_1_bss_114.teamScale -= 0.01;
            if (lbl_1_bss_114.teamScale < 1.0f) {
                lbl_1_bss_114.teamScaleDownF = 0;
            }
        } else {
            lbl_1_bss_114.teamScale += 0.01;
            if (lbl_1_bss_114.teamScale >= 1.2) {
                lbl_1_bss_114.teamScaleDownF = 1;
            }
        }
        for (i = 0; i < 2; i++) {
            if (lbl_1_bss_114.arrowScale[i] > 1.0f) {
                lbl_1_bss_114.arrowScale[i] -= 0.05f;
            }
            HuSprScaleSet(lbl_1_bss_114.grpId, i + 7, lbl_1_bss_114.arrowScale[i], lbl_1_bss_114.arrowScale[i]);
        }
        HuSprScaleSet(lbl_1_bss_114.grpId, 10, 0.5f * lbl_1_bss_114.teamScale, 0.5f * lbl_1_bss_114.teamScale);
        for (i = 0; i < 4; i++) {
            if (lbl_1_bss_114.nameScale[i] > 1.0f) {
                lbl_1_bss_114.nameScale[i] -= 0.05;
                if (lbl_1_bss_114.nameScale[i] < 1.0f) {
                    lbl_1_bss_114.nameScale[i] = 1.0f;
                }
                HuSprScaleSet(lbl_1_bss_114.grpId, i + 0x17, lbl_1_bss_114.nameScale[i], lbl_1_bss_114.nameScale[i]);
            }
        }
    }
}

/* Object: every 30 frames, one time in six, starts an eruption at a random place around the volcano, until the final ceremony. */
void fn_1_3F70(OMOBJ *obj)
{
    HuVecF pos;
    f32 scale;

    if (!lbl_1_bss_114.finalF) {
        lbl_1_bss_10C[0]++;
        if (lbl_1_bss_10C[0] >= 30) {
            lbl_1_bss_10C[0] = 0;
            if ((u32)frandmod(6) == 0) {
                if ((u32)frandmod(2) != 0) {
                    pos.x = 1200.0f * frandf() - 600.0f;
                    pos.y = 0.0f;
                    pos.z = 300.0f * frandf() - 500.0f;
                } else {
                    pos.x = 800.0f * frandf() - 400.0f;
                    pos.y = 0.0f;
                    pos.z = 200.0f + 300.0f * frandf();
                }
                scale = 0.7 + 0.6 * frandf();
                Hu3DModelScaleSet(lbl_1_bss_104[lbl_1_bss_1C], scale, scale, scale);
                Hu3DModelRotSet(lbl_1_bss_104[lbl_1_bss_1C], 0.0f, 360.0f * frandf(), 0.0f);
                Hu3DModelPosSetV(lbl_1_bss_104[lbl_1_bss_1C], &pos);
                Hu3DModelAttrReset(lbl_1_bss_104[lbl_1_bss_1C], 1);
                Hu3DMotionTimeSet(lbl_1_bss_104[lbl_1_bss_1C], 0.0f);
                lbl_1_bss_1C++;
                if (lbl_1_bss_1C >= 4) {
                    lbl_1_bss_1C = 0;
                }
            }
        }
    }
}

/* Main process: one-time scene start, then the mode's flow. Neither fn_1_858C nor fn_1_87A8 comes back in practice. */
void fn_1_4244(void)
{
    if (lbl_1_bss_250[0] == 0) {
        fn_1_45D4();
    } else {
        fn_1_4B04();
    }
    while (1) {
        if (lbl_1_bss_250[0] == 0) {
            fn_1_858C();
        } else {
            fn_1_87A8();
        }
        HuPrcVSleep();
    }
}

/* Clears the saved mode state and the game state for a new game. */
void fn_1_4298(void)
{
    s32 i;

    for (i = 0; i < 256; i++) {
        MgModeWork[i] = 0;
    }
    lbl_1_bss_244.winGoal = 0;
    lbl_1_bss_244.teamType = 0;
    lbl_1_bss_244.reachMesF = 0;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_244.order[i] = i;
        lbl_1_bss_244.win[i] = 0;
    }
}

/* Resets the state for a new game, or restores it and steps to the next listed minigame after one was played. */
void fn_1_4340(void)
{
    s32 i;
    s32 ofs;

    if (lbl_1_bss_250[0] == 0) {
        fn_1_4298();
        lbl_1_bss_258 = 0;
    } else {
        memcpy(&lbl_1_bss_244, MgModeWork, sizeof(lbl_1_bss_244));
        lbl_1_bss_259 = MgModeWork[0x64];
        lbl_1_bss_258 = MgModeWork[0x65];
        lbl_1_bss_259++;
        if (lbl_1_bss_259 >= lbl_1_bss_258) {
            fn_1_F114(lbl_1_bss_244.teamType);
        }
        for (i = 0, ofs = 0x66; i < lbl_1_bss_258; i++) {
            lbl_1_bss_260[i] = MgModeWork[ofs++];
        }
    }
}

/* Saves the game state and the minigame list to MgModeWork before a minigame starts. */
void fn_1_4514(void)
{
    s32 i;
    s32 ofs;

    memcpy(MgModeWork, &lbl_1_bss_244, sizeof(lbl_1_bss_244));
    MgModeWork[0x64] = lbl_1_bss_259;
    MgModeWork[0x65] = lbl_1_bss_258;
    for (i = 0, ofs = 0x66; i < lbl_1_bss_258; i++) {
        MgModeWork[ofs++] = lbl_1_bss_260[i];
    }
}

/* Scene start of a new game: empty volcano, players above the screen, carrier in the sky. */
void fn_1_45D4(void)
{
    s32 i;

    HuAudAUXSet(1, -1);
    HuPrcVSleep();
    lbl_1_bss_244.reachMesF = 0;
    if (lbl_1_bss_10) {
        lbl_1_bss_10->objFunc = omOutView;
    }
    for (i = 0; i < 4; i++) {
        CharModelVoiceVolSet(lbl_1_bss_114.player[i].charNo, 127);
    }
    Hu3DGLightColorSet(lbl_1_bss_114.gLightId[0], 0xCC, 0x4C, 0x4C, 0xC8);
    Hu3DGLightPosSetV(lbl_1_bss_114.gLightId[0], &lbl_1_data_1EC, &lbl_1_data_1F8);
    Hu3DGLightColorSet(lbl_1_bss_114.gLightId[1], 0xCC, 0x4C, 0x4C, 0xC8);
    Hu3DGLightPosSetV(lbl_1_bss_114.gLightId[1], &lbl_1_data_1EC, &lbl_1_data_204);
    fn_1_4298();
    lbl_1_bss_114.finalF = 0;
    if (lbl_1_bss_114.goalMdl != -1) {
        Hu3DModelAttrReset(lbl_1_bss_114.goalMdl, 1);
    }
    for (i = 0; i < 4; i++) {
        Hu3DModelShadowReset(lbl_1_bss_114.player[i].mdlId);
    }
    for (i = 0; i <= 11; i++) {
        Hu3DModelAttrReset(lbl_1_bss_114.mdlId[i], 1);
    }
    Hu3DModelAttrSet(lbl_1_bss_114.mdlId[12], 1);
    for (i = 0; i < 4; i++) {
        Hu3DModelPosSet(lbl_1_bss_114.player[i].mdlId, 0.0f, 900.0f, 0.0f);
        lbl_1_bss_114.player[i].dropF = lbl_1_bss_114.player[i].landF = 0;
        lbl_1_bss_114.player[i].fallSpeed = 0.0f;
    }
    Hu3DMotionSet(lbl_1_bss_114.guideMdl, lbl_1_bss_114.guideMtn[0]);
    Hu3DModelAttrSet(lbl_1_bss_114.carrierMdl, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrReset(lbl_1_bss_114.carrierMdl, 1);
    Hu3DModelHookSet(lbl_1_bss_114.carrierMdl, lbl_1_data_26C, lbl_1_bss_114.guideMdl);
    Hu3DModelPosSet(lbl_1_bss_114.carrierMdl, 0.0f, 700.0f, 500.0f);
    Hu3DModelPosSet(lbl_1_bss_114.guideMdl, 0.0f, 0.0f, 0.0f);
    lbl_1_bss_114.carrierY = 200.0f;
    lbl_1_bss_114.guideTalkF = 0;
    lbl_1_bss_E8.center.x = Center.x = 0.0f;
    lbl_1_bss_E8.center.y = Center.y = 200.0f;
    lbl_1_bss_E8.center.z = Center.z = 0.0f;
    lbl_1_bss_E8.rot.x = CRot.x = -4.0f;
    lbl_1_bss_E8.rot.y = CRot.y = 0.0f;
    lbl_1_bss_E8.rot.z = CRot.z = 0.0f;
    lbl_1_bss_E8.zoom = CZoom = 3000.0f;
    lbl_1_bss_114.envSe = HuAudFXPlay(0x3B9);
}

/* Scene start after a minigame: pillars and players at their win height, the camera framing all of them. */
void fn_1_4B04(void)
{
    s32 i;
    s32 start;
    f32 maxY;
    f32 minY;
    f32 y;

    HuAudAUXSet(1, -1);
    HuPrcVSleep();
    lbl_1_bss_114.bgmId = HuAudBGMPlay(38);
    Hu3DModelAttrSet(lbl_1_bss_114.mdlId[12], 1);
    Hu3DModelAttrSet(lbl_1_bss_114.mdlId[13], 1);
    switch (lbl_1_bss_244.winGoal) {
        case 0:
            start = 8;
            break;
        case 1:
            start = 10;
            break;
        case 2:
            start = 12;
            break;
    }
    for (i = start; i <= 11; i++) {
        Hu3DModelAttrSet(lbl_1_bss_114.mdlId[i], 1);
    }
    switch (lbl_1_bss_244.teamType) {
        case 0:
            for (i = 0; i < 4; i++) {
                lbl_1_bss_114.baseMdl[i] = Hu3DModelLink(lbl_1_bss_114.mdlId[4]);
            }
            break;
        case 1:
            for (i = 0; i < 2; i++) {
                lbl_1_bss_114.baseMdl[i] = Hu3DModelLink(lbl_1_bss_114.mdlId[4]);
                lbl_1_bss_114.baseMdl[i + 2] = Hu3DModelLink(lbl_1_bss_114.mdlId[3]);
            }
            break;
        case 2:
            lbl_1_bss_114.baseMdl[0] = Hu3DModelLink(lbl_1_bss_114.mdlId[4]);
            for (i = 0; i < 3; i++) {
                lbl_1_bss_114.baseMdl[i + 1] = Hu3DModelLink(lbl_1_bss_114.mdlId[3]);
            }
            break;
    }
    for (i = 0; i < 4; i++) {
        Hu3DModelAttrReset(lbl_1_bss_114.baseMdl[i], 1);
        Hu3DMotionSpeedSet(lbl_1_bss_114.baseMdl[i], 0.0f);
    }
    maxY = 200.0f;
    minY = 2000.0f;
    for (i = 0; i < 4; i++) {
        y = 250.0f * lbl_1_bss_244.win[lbl_1_bss_244.order[i]];
        Hu3DModelPosSet(lbl_1_bss_114.baseMdl[i], i * 200 - 300, y, 0.0f);
        Hu3DModelPosSet(lbl_1_bss_114.player[lbl_1_bss_244.order[i]].mdlId, i * 200 - 300, y, 0.0f);
        if (maxY < 100.0f + y) {
            maxY = 100.0f + y;
        }
        if (minY > y) {
            minY = y;
        }
    }
    Hu3DModelAttrSet(lbl_1_bss_114.carrierMdl, HU3D_MOTATTR_LOOP);
    Hu3DModelHookSet(lbl_1_bss_114.carrierMdl, lbl_1_data_26C, lbl_1_bss_114.guideMdl);
    for (i = 2; i >= 0; i--) {
        if (maxY >= lbl_1_data_260[i]) {
            lbl_1_bss_114.carrierY = lbl_1_data_260[i];
            break;
        }
    }
    if (i < 0) {
        lbl_1_bss_114.carrierY = 200.0f;
    }
    Hu3DModelPosSet(lbl_1_bss_114.carrierMdl, -400.0f, lbl_1_bss_114.carrierY, 500.0f);
    lbl_1_bss_E8.rot.x = -4.0f;
    if (maxY > lbl_1_data_1E0[lbl_1_bss_244.winGoal]) {
        maxY = lbl_1_data_1E0[lbl_1_bss_244.winGoal];
    }
    if (maxY < 200.0f + minY) {
        maxY = 200.0f + minY;
    }
    lbl_1_bss_E8.center.y = 30.0f + (minY + (maxY - minY) / 2.0f);
    if (lbl_1_bss_E8.center.y < 200.0f) {
        lbl_1_bss_E8.center.y = 200.0f;
    }
    if (lbl_1_bss_E8.center.y > 200.0f && lbl_1_bss_E8.center.y < 200.0f + minY) {
        lbl_1_bss_E8.center.y = 200.0f + minY;
    }
    lbl_1_bss_E8.zoom = 2200.0f + 4.0f * (maxY - minY);
    omCameraViewSet(&lbl_1_bss_E8);
    lbl_1_bss_114.envSe = HuAudFXPlay(0x3B9);
}

/* Returns 1 when a player has reached the win goal. */
s32 fn_1_5190(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_244.win[i] >= lbl_1_data_24C[lbl_1_bss_244.winGoal]) {
            return 1;
        }
    }
    return 0;
}

/* Sets the result scores; in 4 player mode marks the players with equal wins. Returns 1 on a tie. */
s32 fn_1_51FC(void)
{
    s32 i;
    s32 j;
    s32 tieF = 0;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_E4[i] = lbl_1_bss_244.win[i] * 10;
    }
    if (lbl_1_bss_244.teamType == 0) {
        for (i = 0; i < 4; i++) {
            for (j = 1; j < 4; j++) {
                if (i != j && lbl_1_bss_244.win[i] == lbl_1_bss_244.win[j]) {
                    lbl_1_bss_114.tieF[i] = lbl_1_bss_114.tieF[j] = 1;
                    tieF = 1;
                }
            }
        }
    }
    if (tieF) {
        return 1;
    }
    return 0;
}

/* TRUE if the player won coins in the last minigame, so is one of its winners. */
static inline BOOL MgWinCheck(s32 playerNo)
{
    return GwPlayer[playerNo].mgCoinBonus != 0;
}

/* Reads who won the last minigame. Returns 1 when the winner count does not fit the team type (a draw). */
s32 fn_1_530C(void)
{
    s32 i;
    s32 num;

    for (i = 0, num = 0; i < 4; i++) {
        if (MgWinCheck(i)) {
            lbl_1_bss_114.winF[i] = 1;
            num++;
        }
    }
    switch (lbl_1_bss_244.teamType) {
        case 0:
            if (num != 1) {
                return 1;
            }
            break;
        case 1:
            if (num != 2) {
                return 1;
            }
            break;
        case 2:
            if (num != 1 && num != 3) {
                return 1;
            }
            break;
    }
    return 0;
}

/* Tie-break: every tied player hits a die (A, or at random for COM); the number is added to the score. */
void fn_1_53E4(void)
{
    s32 i;
    s32 busy;
    f32 maxTime;
    OMCAMERAVIEW view;
    HuVecF pos;
    s32 se[4];

    fn_1_DF3C();
    HuPrcVSleep();
    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_114.tieF[i] != 0) {
            Hu3DModelPosGet(lbl_1_bss_114.player[i].mdlId, &pos);
            pos.y += 270.0f;
            fn_1_E43C(i, pos);
            se[i] = HuAudFXPlay(0x1A);
        }
    }
    HuAudFXPlay(0x20);
    view.center.x = lbl_1_bss_E8.center.x;
    view.center.y = pos.y;
    view.center.z = lbl_1_bss_E8.center.z;
    view.rot.x = lbl_1_bss_E8.rot.x;
    view.rot.y = lbl_1_bss_E8.rot.y;
    view.rot.z = lbl_1_bss_E8.rot.z;
    view.zoom = 3000.0f;
    omCameraViewMoveSimple(&view, 90);
    HuPrcSleep(90);
    fn_1_11068(0xB0002, 0);
    while (1) {
        for (i = 0, busy = 0; i < 4; i++) {
            if (lbl_1_bss_114.tieF[i] != 0) {
                switch (lbl_1_bss_114.tieF[i]) {
                    case 1: /* wait for the jump */
                        if (lbl_1_bss_114.player[i].iscom) {
                            if (frandf() < 0.05) {
                                CharMotionShiftSet(lbl_1_bss_114.player[i].charNo, lbl_1_bss_114.player[i].mtnId[5], 0.0f, 8.0f, 0);
                                lbl_1_bss_114.tieF[i]++;
                            }
                        } else if (HuPadBtnDown[lbl_1_bss_114.player[i].padNo] & PAD_BUTTON_A) {
                            CharMotionShiftSet(lbl_1_bss_114.player[i].charNo, lbl_1_bss_114.player[i].mtnId[5], 0.0f, 8.0f, 0);
                            lbl_1_bss_114.tieF[i]++;
                        }
                        busy++;
                        break;
                    case 2: /* wait for the hit */
                        if ((s16)CharModelTimingHookNoGet(lbl_1_bss_114.player[i].charNo) != 0) {
                            HuAudFXStop(se[i]);
                            HuAudFXPlay(0x1B);
                            fn_1_E518(i);
                            lbl_1_bss_114.tieF[i]++;
                        }
                        maxTime = CharMotionMaxTimeGet(lbl_1_bss_114.player[i].charNo);
                        if (CharMotionTimeGet(lbl_1_bss_114.player[i].charNo) >= maxTime) {
                            fn_1_E518(i);
                            lbl_1_bss_114.tieF[i]++;
                        }
                        busy++;
                        break;
                    case 3: /* back to idle */
                        maxTime = CharMotionMaxTimeGet(lbl_1_bss_114.player[i].charNo);
                        if (CharMotionTimeGet(lbl_1_bss_114.player[i].charNo) >= maxTime) {
                            CharMotionShiftSet(lbl_1_bss_114.player[i].charNo, lbl_1_bss_114.player[i].mtnId[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                            lbl_1_bss_114.tieF[i]++;
                        }
                        busy++;
                        break;
                }
            }
        }
        if (busy == 0) {
            break;
        }
        HuPrcVSleep();
    }
    fn_1_11140();
    HuPrcSleep(60);
    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_114.tieF[i] != 0) {
            lbl_1_bss_E4[i] += fn_1_E560(i);
            fn_1_E53C(i);
        }
    }
    omCameraViewMoveSimple(&lbl_1_bss_E8, 90);
    HuPrcSleep(90);
}

/* Picks the next minigame, shows the picker, then asks play / play with rules / quit. Never returns. */
void fn_1_58F0(void)
{
    s32 choice;
    s32 i;
    s32 ofs;

    if (lbl_1_bss_114.menuGrpF) {
        HuSprGrpKill(lbl_1_bss_114.grpId);
        lbl_1_bss_114.grpId = -1;
        lbl_1_bss_114.menuGrpF = 0;
    }
    if (lbl_1_bss_258 == 0) {
        fn_1_F114(lbl_1_bss_244.teamType);
    } else {
        lbl_1_bss_259 = MgModeWork[0x64];
        lbl_1_bss_258 = MgModeWork[0x65];
        lbl_1_bss_259++;
        if (lbl_1_bss_259 >= lbl_1_bss_258) {
            fn_1_F114(lbl_1_bss_244.teamType);
        }
        for (i = 0, ofs = 0x66; i < lbl_1_bss_258; i++) {
            lbl_1_bss_260[i] = MgModeWork[ofs++];
        }
    }
    lbl_1_bss_18 = omAddObjEx(lbl_1_bss_0, 0x1000, 4, 0, -1, fn_1_F698);
    HuPrcSleep(5);
    fn_1_F794(0);
    HuPrcSleep(120);
    fn_1_F794(2);
    HuPrcSleep(60);
    fn_1_10ED4(1, MgDataTbl[lbl_1_bss_260[lbl_1_bss_259]].nameMes, 0);
    fn_1_10C4C(1, 0x200011, 1, 0, 1);
    fn_1_10A9C();
    do {
        HuAudFXPlay(0x348);
        fn_1_10C4C(1, 0x200012, 1, 0, 1);
        choice = fn_1_10B48(1, -1);
        switch (choice) {
            case 0:
                fn_1_109D4();
                fn_1_907C(0);
                break;
            case 1:
            case -1:
                HuAudFXPlay(0x349);
                fn_1_10C4C(1, 0x200002, 1, 0, 1);
                choice = fn_1_10B48(1, -1);
                if (choice == 0) {
                    fn_1_B198(1);
                }
                break;
            case 2:
                fn_1_109D4();
                fn_1_907C(1);
                break;
        }
    } while (choice == 1 || choice == -1);
    while (1) {
        HuPrcVSleep();
    }
}

/* Ceremony part 1: each winner turns, jumps to the volcano top and runs off; ends with a wipe out. */
void fn_1_5BE0(void)
{
    s32 i;
    s32 j;
    MGKACHI_PLAYER *playerP;
    f32 rotY;
    HuVecF pos;
    HuVecF vel;
    f32 topY[3] = { 700.0f, 1200.0f, 1700.0f };

    for (i = 0; i < lbl_1_bss_114.winnerNum; i++) {
        playerP = &lbl_1_bss_114.player[lbl_1_bss_114.winner[i]];
        CharMotionShiftSet(playerP->charNo, playerP->mtnId[1], 0.0f, 8.0f, 0);
        HuPrcSleep(5);
        Hu3DModelPosGet(playerP->mdlId, &pos);
        vel.x = -pos.x / 30.0f;
        vel.y = (topY[lbl_1_bss_244.winGoal] - pos.y) / 30.0f;
        vel.z = (-700.0f - pos.z) / 30.0f;
        rotY = 180.0 * (atan2(vel.x, vel.z) / 3.141592653589793);
        Hu3DModelRotSet(playerP->mdlId, 0.0f, rotY, 0.0f);
        for (j = 0; j < 30; j++) {
            Hu3DModelPosSet(playerP->mdlId, pos.x + vel.x * j, 300.0f + (pos.y + vel.y * j - 225.0f * ((j - 15) * (j - 15)) / 300.0f), pos.z + vel.z * j);
            HuPrcVSleep();
        }
        CharMotionShiftSet(playerP->charNo, playerP->mtnId[2], 0.0f, 8.0f, 0);
        if (i == lbl_1_bss_114.winnerNum - 1) {
            WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_WHITE, 60);
            lbl_1_bss_E8.center.x = 0.0f;
            lbl_1_bss_E8.center.y = topY[lbl_1_bss_244.winGoal];
            lbl_1_bss_E8.center.z = -860.0f;
            lbl_1_bss_E8.zoom = 4000.0f;
            omCameraViewMoveSimple(&lbl_1_bss_E8, 60);
        }
        HuPrcSleep(10);
        Hu3DModelRotSet(playerP->mdlId, 0.0f, 180.0f, 0.0f);
        Hu3DModelPosGet(playerP->mdlId, &pos);
        CharMotionShiftSet(playerP->charNo, playerP->mtnId[6], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        for (j = 0; j < 40; j++) {
            Hu3DModelPosSet(playerP->mdlId, 0.0f, pos.y + 250.0f * j / 40.0f, pos.z - 490.0f * j / 40.0f);
            HuPrcVSleep();
        }
        if (i != lbl_1_bss_114.winnerNum - 1) {
            Hu3DModelPosSet(playerP->mdlId, 0.0f, 0.0f, -1000.0f);
        }
    }
}

/* Final ceremony, part 2: the winners walk to the front of the final stage one after another (all but the first jump down
 * from the volcano first), turn to the camera and stand still. */
void fn_1_60F4(void)
{
    s32 time;
    MGKACHI_PLAYER *player;
    s32 i;
    f32 rotY;
    HuVecF pos;
    HuVecF vel;

    for (i = 0; i < lbl_1_bss_114.winnerNum; i++) {
        player = &lbl_1_bss_114.player[lbl_1_bss_114.winner[i]];
        Hu3DModelPosGet(player->mdlId, &pos);
        if (i != 0) {
            for (time = 0; time < 40; time++) {
                vel.x = 0.0f;
                vel.y = 13.75f;
                vel.z = -13.75f;
                Hu3DModelPosSet(player->mdlId, 0.0f, pos.y + vel.y * time, pos.z + vel.z * time);
                HuPrcVSleep();
            }
        }
        Hu3DModelPosSet(player->mdlId, 0.0f, 0.0f, 350.0f);
        pos.x = pos.y = 0.0f;
        pos.z = 350.0f;
        vel.x = (i * 160 - 80.0f * (lbl_1_bss_114.winnerNum - 1)) / 30.0f;
        vel.y = 0.0f;
        vel.z = -11.666667f;
        rotY = 180.0 * (atan2(vel.x, vel.z) / 3.141592653589793);
        Hu3DModelRotSet(player->mdlId, 0.0f, rotY, 0.0f);
        for (time = 0; time < 30; time++) {
            Hu3DModelPosSet(player->mdlId, pos.x + vel.x * time, 0.0f, pos.z + vel.z * time);
            HuPrcVSleep();
        }
        for (time = 1; time <= 10; time++) {
            Hu3DModelRotSet(player->mdlId, 0.0f, 180 - time * 18, 0.0f);
            HuPrcVSleep();
        }
        CharMotionShiftSet(player->charNo, player->mtnId[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    }
}

/* The whole final ceremony: the winners leave the volcano, come to the front of the final stage and are announced, the
 * losers walk past, then the result board and "play again?" (yes = start the mode again, no = back to the menu). */
void fn_1_64C4(void)
{
    HuVecF lightPos = { 5.0f, 0.0f, 100.0f };
    HuVecF lightDir = { 0.1f, -0.8f, 0.1f };
    HuVecF flyerPos;
    s16 winner[4] = { -1, -1, -1, -1 };
    s32 i;
    s32 winnerNum;
    GMESID mesId;
    HU3D_MODELID cameraMdl;
    s32 choice;

    winnerNum = 0;
    fn_1_10C4C(1, 0x200019, 1, 0, 1);
    fn_1_10A9C();
    fn_1_109D4();
    fn_1_5BE0();
    if (lbl_1_bss_114.bgmId != -1) {
        HuAudSStreamFadeOut(lbl_1_bss_114.bgmId, 500);
        lbl_1_bss_114.bgmId = -1;
    }
    if (lbl_1_bss_114.envSe != -1) {
        HuAudFXFadeOut(lbl_1_bss_114.envSe, 500);
        lbl_1_bss_114.envSe = -1;
    }
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    lbl_1_bss_E8.center.x = Center.x = 0.0f;
    lbl_1_bss_E8.center.y = Center.y = 100.0f;
    lbl_1_bss_E8.center.z = Center.z = 0.0f;
    lbl_1_bss_E8.rot.x = CRot.x = -4.0f;
    lbl_1_bss_E8.rot.y = CRot.y = 0.0f;
    lbl_1_bss_E8.rot.z = CRot.z = 0.0f;
    lbl_1_bss_E8.zoom = CZoom = 3500.0f;
    lbl_1_bss_10->objFunc = NULL;
    cameraMdl = Hu3DModelCameraCreate(Hu3DMotionCreate(HuDataSelHeapReadNum(0xBF0024, HU_MEMNUM_OVL, HEAP_DATA)), 1);
    Hu3DCameraMotionStart(cameraMdl, 1);
    Hu3DMotionSpeedSet(cameraMdl, 0.0f);
    lbl_1_bss_114.finalF = 1;
    Hu3DGLightColorSet(lbl_1_bss_114.gLightId[0], 0xFF, 0xFF, 0xFF, 0x80);
    Hu3DGLightPosSetV(lbl_1_bss_114.gLightId[0], &lightPos, &lightDir);
    Hu3DGLightColorSet(lbl_1_bss_114.gLightId[1], 0, 0, 0, 0);
    Hu3DGLightPosSetV(lbl_1_bss_114.gLightId[1], &lightPos, &lightDir);
    /* From the volcano to the final stage. */
    for (i = 0; i <= 11; i++) {
        Hu3DModelAttrSet(lbl_1_bss_114.mdlId[i], 1);
    }
    if (lbl_1_bss_114.goalMdl != -1) {
        Hu3DModelAttrSet(lbl_1_bss_114.goalMdl, 1);
    }
    for (i = 0; i < 4; i++) {
        Hu3DModelAttrSet(lbl_1_bss_114.baseMdl[i], 1);
    }
    Hu3DModelAttrReset(lbl_1_bss_114.mdlId[12], 1);
    Hu3DModelAttrReset(lbl_1_bss_114.mdlId[13], 1);
    Hu3DModelHookReset(lbl_1_bss_114.carrierMdl);
    Hu3DModelPosSet(lbl_1_bss_114.guideMdl, -350.0f, 0.0f, 0.0f);
    Hu3DModelAttrSet(lbl_1_bss_114.carrierMdl, 1);
    for (i = 0; i < 4; i++) {
        winner[i] = -1;
    }
    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_244.win[i] >= lbl_1_data_24C[lbl_1_bss_244.winGoal]) {
            winner[winnerNum] = i;
            winnerNum++;
        }
    }
    for (i = 0; i < winnerNum; i++) {
        Hu3DModelShadowSet(lbl_1_bss_114.player[winner[i]].mdlId);
        if (i == 0) {
            Hu3DModelPosSet(lbl_1_bss_114.player[winner[i]].mdlId, 0.0f, 0.0f, 350.0f);
        } else {
            Hu3DModelPosSet(lbl_1_bss_114.player[winner[i]].mdlId, 0.0f, -550.0f, 900.0f);
        }
    }
    for (i = 3; i >= winnerNum; i--) {
        Hu3DModelPosSet(lbl_1_bss_114.player[lbl_1_data_258[i]].mdlId, 180.0f, -250.0f, -580.0f);
        Hu3DModelRotSet(lbl_1_bss_114.player[lbl_1_data_258[i]].mdlId, 0.0f, 90.0f, 0.0f);
        CharModelVoiceVolSet(lbl_1_bss_114.player[lbl_1_data_258[i]].charNo, 0);
        CharMotionSet(lbl_1_bss_114.player[lbl_1_data_258[i]].charNo, lbl_1_bss_114.player[lbl_1_data_258[i]].mtnId[6]);
        Hu3DModelAttrSet(lbl_1_bss_114.player[lbl_1_data_258[i]].mdlId, 1);
    }
    for (i = 0; i < 4; i++) {
        Hu3DModelAttrSet(lbl_1_bss_104[i], 1);
    }
    HuAudAUXSet(0, -1);
    HuPrcVSleep();
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_WHITE, 60);
    HuPrcVSleep(60 * 0.8); /* the argument is ignored: one frame */
    fn_1_60F4();
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    Hu3DMotionSpeedSet(cameraMdl, 1.0f);
    if (lbl_1_bss_14 == NULL) {
        lbl_1_bss_14 = omAddObjEx(lbl_1_bss_0, 0x1000, 0, 0, -1, fn_1_D07C);
    }
    lbl_1_bss_114.bgmId = HuAudBGMPlay(0x30);
    switch (lbl_1_bss_244.teamType) {
        case 0:
            omVibrate(lbl_1_bss_114.player[winner[0]].padNo, 20, 20, 0);
            CharMotionShiftSet(lbl_1_bss_114.player[winner[0]].charNo, lbl_1_bss_114.player[winner[0]].mtnId[7], 0.0f, 8.0f, 0);
            mesId = GMesCreate(GMES_MES_MG_WINNER, 3, lbl_1_bss_114.player[winner[0]].charNo, -1, -1, -1, -1, -1, -1, -1);
            fn_1_10ED4(1, lbl_1_data_0[lbl_1_bss_114.player[winner[0]].charNo], 0);
            fn_1_C0(1);
            fn_1_10C4C(1, 0x20001A, 1, 0, 1);
            break;
        case 1:
            omVibrate(lbl_1_bss_114.player[winner[0]].padNo, 20, 20, 0);
            omVibrate(lbl_1_bss_114.player[winner[1]].padNo, 20, 20, 0);
            CharMotionShiftSet(lbl_1_bss_114.player[winner[0]].charNo, lbl_1_bss_114.player[winner[0]].mtnId[7], 0.0f, 8.0f, 0);
            CharMotionShiftSet(lbl_1_bss_114.player[winner[1]].charNo, lbl_1_bss_114.player[winner[1]].mtnId[7], 0.0f, 8.0f, 0);
            mesId = GMesCreate(GMES_MES_MG_WINNER, 3, lbl_1_bss_114.player[winner[0]].charNo, lbl_1_bss_114.player[winner[1]].charNo, -1, -1, -1, -1, -1, -1);
            fn_1_10ED4(1, lbl_1_data_0[lbl_1_bss_114.player[winner[0]].charNo], 0);
            fn_1_10ED4(1, lbl_1_data_0[lbl_1_bss_114.player[winner[1]].charNo], 1);
            fn_1_C0(1);
            fn_1_10C4C(1, 0x20001B, 1, 0, 1);
            break;
        case 2:
            if (winnerNum == 1) {
                omVibrate(lbl_1_bss_114.player[winner[0]].padNo, 20, 20, 0);
                CharMotionShiftSet(lbl_1_bss_114.player[winner[0]].charNo, lbl_1_bss_114.player[winner[0]].mtnId[7], 0.0f, 8.0f, 0);
                mesId = GMesCreate(GMES_MES_MG_WINNER, 3, lbl_1_bss_114.player[winner[0]].charNo, -1, -1, -1, -1, -1, -1, -1);
                fn_1_10ED4(1, lbl_1_data_0[lbl_1_bss_114.player[winner[0]].charNo], 0);
                fn_1_C0(1);
                fn_1_10C4C(1, 0x20001A, 1, 0, 1);
            } else {
                omVibrate(lbl_1_bss_114.player[winner[0]].padNo, 20, 20, 0);
                omVibrate(lbl_1_bss_114.player[winner[1]].padNo, 20, 20, 0);
                omVibrate(lbl_1_bss_114.player[winner[2]].padNo, 20, 20, 0);
                CharMotionShiftSet(lbl_1_bss_114.player[winner[0]].charNo, lbl_1_bss_114.player[winner[0]].mtnId[7], 0.0f, 8.0f, 0);
                CharMotionShiftSet(lbl_1_bss_114.player[winner[1]].charNo, lbl_1_bss_114.player[winner[1]].mtnId[7], 0.0f, 8.0f, 0);
                CharMotionShiftSet(lbl_1_bss_114.player[winner[2]].charNo, lbl_1_bss_114.player[winner[2]].mtnId[7], 0.0f, 8.0f, 0);
                mesId = GMesCreate(GMES_MES_MG_WINNER, 3, lbl_1_bss_114.player[winner[0]].charNo, lbl_1_bss_114.player[winner[1]].charNo,
                    lbl_1_bss_114.player[winner[2]].charNo, -1, -1, -1, -1, -1);
                fn_1_10ED4(1, lbl_1_data_0[lbl_1_bss_114.player[winner[0]].charNo], 0);
                fn_1_10ED4(1, lbl_1_data_0[lbl_1_bss_114.player[winner[1]].charNo], 1);
                fn_1_10ED4(1, lbl_1_data_0[lbl_1_bss_114.player[winner[2]].charNo], 2);
                fn_1_C0(1);
                fn_1_10C4C(1, 0x20001C, 1, 0, 1);
            }
            break;
    }
    Hu3DMotionSet(lbl_1_bss_114.guideMdl, lbl_1_bss_114.guideMtn[3]);
    Hu3DModelAttrSet(lbl_1_bss_114.guideMdl, HU3D_MOTATTR_LOOP);
    HuPrcSleep(90);
    /* The losers walk in (fn_1_3320). */
    lbl_1_bss_DE = 1;
    if (lbl_1_bss_4) {
        lbl_1_bss_4->work[1] = lbl_1_bss_4->work[2] = 0;
        lbl_1_bss_4->work[0] = winnerNum;
        lbl_1_bss_4->work[3] = 1;
    }
    fn_1_10A9C();
    if (GMesStatGet(mesId)) {
        fn_1_109D4();
    }
    while (GMesStatGet(mesId)) {
        HuPrcVSleep();
    }
    /* Wait until the flyer is behind the stage. */
    while (1) {
        Hu3DModelPosGet(lbl_1_bss_E2, &flyerPos);
        if (flyerPos.z < -1000.0f) {
            break;
        }
        HuPrcVSleep();
    }
    fn_1_F8C();
    lbl_1_bss_DE = 0;
    Hu3DMotionSet(lbl_1_bss_114.guideMdl, lbl_1_bss_114.guideMtn[0]);
    fn_1_10C4C(1, 0x20001D, 1, 0, 1);
    choice = fn_1_10B48(1, -1);
    fn_1_109D4();
    HuAudSStreamFadeOut(lbl_1_bss_114.bgmId, 500);
    if (choice == 0) {
        fn_1_B198(0);
    } else {
        Hu3DMotionSet(lbl_1_bss_114.guideMdl, lbl_1_bss_114.guideMtn[4]);
        Hu3DModelAttrSet(lbl_1_bss_114.guideMdl, HU3D_MOTATTR_LOOP);
        fn_1_B198(1);
    }
}

/* Sorts the player numbers by result score, best first (lbl_1_data_258; the scores in lbl_1_bss_E4 are sorted along), and
 * fills the rank of every sorted place (lbl_1_data_25C), shared by equal scores. */
void fn_1_75B8(void)
{
    s32 i;
    s32 j;
    s8 temp;

    for (i = 0; i < 4; i++) {
        lbl_1_data_258[i] = i;
    }
    for (i = 0; i < 4; i++) {
        for (j = i + 1; j < 4; j++) {
            if (lbl_1_bss_E4[i] < lbl_1_bss_E4[j]) {
                temp = lbl_1_data_258[i];
                lbl_1_data_258[i] = lbl_1_data_258[j];
                lbl_1_data_258[j] = temp;
                temp = lbl_1_bss_E4[i];
                lbl_1_bss_E4[i] = lbl_1_bss_E4[j];
                lbl_1_bss_E4[j] = temp;
                i = j = 0; /* start over */
            }
        }
    }
    for (i = 0; i < 4; i++) {
        lbl_1_data_25C[i] = i;
    }
    for (i = 0; i < 3; i++) {
        if (lbl_1_bss_E4[i] == lbl_1_bss_E4[i + 1]) {
            lbl_1_data_25C[i + 1] = lbl_1_data_25C[i];
        }
    }
}

/* After a minigame: win and lose motions, adds the wins, then raises the winners' pillars by 250 in 240 frames while the
 * camera and the host follow. */
void fn_1_7770(void)
{
    HuVecF pos;
    HuVecF center; /* only y is used */
    f32 minY;
    f32 maxY;
    s32 time;
    s32 place;
    s32 i;
    s32 moveF;
    s32 seNo;

    for (time = 0; time < 4; time++) {
        if (lbl_1_bss_114.winF[time]) {
            CharMotionShiftSet(lbl_1_bss_114.player[time].charNo, lbl_1_bss_114.player[time].mtnId[3], 0.0f, 8.0f, 0);
            lbl_1_bss_244.win[time]++;
        } else {
            CharMotionShiftSet(lbl_1_bss_114.player[time].charNo, lbl_1_bss_114.player[time].mtnId[4], 0.0f, 8.0f, 0);
        }
    }
    HuPrcSleep(150);
    moveF = 0;
    for (time = 0; time < 4; time++) {
        if (lbl_1_bss_114.winF[time]) {
            for (place = 0; place < 4; place++) {
                if (lbl_1_bss_244.order[place] == time) {
                    break;
                }
            }
            Hu3DMotionSpeedSet(lbl_1_bss_114.baseMdl[place], 2.0f);
            Hu3DMotionTimeSet(lbl_1_bss_114.baseMdl[place], 0.0f);
            Hu3DMotionSpeedSet(lbl_1_bss_114.mdlId[lbl_1_bss_244.win[time] + 4], 1.0f);
            Hu3DMotionTimeSet(lbl_1_bss_114.mdlId[lbl_1_bss_244.win[time] + 4], 0.0f);
        }
        CharMotionShiftSet(lbl_1_bss_114.player[time].charNo, lbl_1_bss_114.player[time].mtnId[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    }
    for (time = 0; time < 4; time++) {
        if (lbl_1_bss_114.winF[time]) {
            omVibrate(lbl_1_bss_114.player[time].padNo, 240, 4, 4);
        }
    }
    seNo = HuAudFXPlay(0x3B6);
    for (time = 1; time < 241; time++) {
        minY = 2000.0f;
        maxY = 0.0f;
        for (i = 0; i < 4; i++) {
            Hu3DModelPosGet(lbl_1_bss_114.player[i].mdlId, &pos);
            if (minY > pos.y) {
                minY = pos.y;
            }
            if (maxY < pos.y) {
                maxY = pos.y;
            }
            if (lbl_1_bss_114.winF[i]) {
                for (place = 0; place < 4; place++) {
                    if (lbl_1_bss_244.order[place] == i) {
                        break;
                    }
                }
                if (time == 121) {
                    Hu3DMotionTimeSet(lbl_1_bss_114.baseMdl[place], 0.0f);
                }
                Hu3DModelPosGet(lbl_1_bss_114.baseMdl[place], &pos);
                pos.y += 1.0416666f;
                Hu3DModelPosSetV(lbl_1_bss_114.baseMdl[place], &pos);
                Hu3DModelRotSet(lbl_1_bss_114.baseMdl[place], 0.0f, 6.0f * time, 0.0f);
                Hu3DModelPosGet(lbl_1_bss_114.player[i].mdlId, &pos);
                pos.y += 1.0416666f;
                Hu3DModelPosSetV(lbl_1_bss_114.player[i].mdlId, &pos);
                Hu3DModelRotSet(lbl_1_bss_114.player[i].mdlId, 0.0f, 6.0f * time, 0.0f);
                /* No effect: center.y is set again below, before any other use. */
                if (center.y < 100.0f + pos.y) {
                    moveF = 1;
                    center.y = 100.0f + pos.y;
                }
            }
        }
        fn_1_3160(maxY);
        center.y = 100.0f + maxY;
        if (center.y > lbl_1_data_1E0[lbl_1_bss_244.winGoal]) {
            center.y = lbl_1_data_1E0[lbl_1_bss_244.winGoal];
        }
        if (center.y < 200.0f + minY) {
            center.y = 200.0f + minY;
        }
        lbl_1_bss_E8.rot.x = -4.0f;
        lbl_1_bss_E8.zoom = 2200.0f + 4.0f * (center.y - minY);
        lbl_1_bss_E8.center.y = 30.0f + (minY + (center.y - minY) / 2.0f);
        if (lbl_1_bss_E8.center.y < 200.0f) {
            lbl_1_bss_E8.center.y = 200.0f;
        }
        if (lbl_1_bss_E8.center.y > 200.0f && lbl_1_bss_E8.center.y < 200.0f + minY) {
            lbl_1_bss_E8.center.y = 200.0f + minY;
        }
        omCameraViewSet(&lbl_1_bss_E8);
        HuPrcVSleep();
    }
    HuAudFXStop(seNo);
}

/* "One win left" messages: names every player who needs one more win. The longer first text is shown once per game. */
void fn_1_803C(void)
{
    s32 reach[4];
    s32 i;
    s32 num;

    for (i = 0; i < 4; i++) {
        reach[i] = -1;
    }
    num = 0;
    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_244.win[i] == lbl_1_data_24C[lbl_1_bss_244.winGoal] - 1) {
            reach[num] = i;
            num++;
        }
    }
    if (num != 0) {
        if (!lbl_1_bss_244.reachMesF) {
            fn_1_C0(2);
            fn_1_10C4C(1, 0x200021, 1, 0, 1);
            fn_1_10A9C();
            switch (num) {
                case 1:
                    fn_1_10ED4(1, lbl_1_data_0[lbl_1_bss_114.player[reach[0]].charNo], 0);
                    fn_1_C0(1);
                    fn_1_10C4C(1, 0x20001A, 1, 0, 1);
                    break;
                case 2:
                    fn_1_10ED4(1, lbl_1_data_0[lbl_1_bss_114.player[reach[0]].charNo], 0);
                    fn_1_10ED4(1, lbl_1_data_0[lbl_1_bss_114.player[reach[1]].charNo], 1);
                    fn_1_C0(1);
                    fn_1_10C4C(1, 0x20001B, 1, 0, 1);
                    break;
                case 3:
                    fn_1_10ED4(1, lbl_1_data_0[lbl_1_bss_114.player[reach[0]].charNo], 0);
                    fn_1_10ED4(1, lbl_1_data_0[lbl_1_bss_114.player[reach[1]].charNo], 1);
                    fn_1_10ED4(1, lbl_1_data_0[lbl_1_bss_114.player[reach[2]].charNo], 2);
                    fn_1_C0(1);
                    fn_1_10C4C(1, 0x20001C, 1, 0, 1);
                    break;
            }
            fn_1_10A9C();
            lbl_1_bss_244.reachMesF = 1;
        } else if (num == 4) {
            fn_1_10C4C(1, 0x200023, 1, 0, 1);
            fn_1_10A9C();
        } else {
            fn_1_10C4C(1, 0x200022, 1, 0, 1);
            fn_1_10A9C();
            switch (num) {
                case 1:
                    fn_1_10ED4(1, lbl_1_data_0[lbl_1_bss_114.player[reach[0]].charNo], 0);
                    fn_1_C0(1);
                    fn_1_10C4C(1, 0x20001A, 1, 0, 1);
                    break;
                case 2:
                    fn_1_10ED4(1, lbl_1_data_0[lbl_1_bss_114.player[reach[0]].charNo], 0);
                    fn_1_10ED4(1, lbl_1_data_0[lbl_1_bss_114.player[reach[1]].charNo], 1);
                    fn_1_C0(1);
                    fn_1_10C4C(1, 0x20001B, 1, 0, 1);
                    break;
                case 3:
                    fn_1_10ED4(1, lbl_1_data_0[lbl_1_bss_114.player[reach[0]].charNo], 0);
                    fn_1_10ED4(1, lbl_1_data_0[lbl_1_bss_114.player[reach[1]].charNo], 1);
                    fn_1_10ED4(1, lbl_1_data_0[lbl_1_bss_114.player[reach[2]].charNo], 2);
                    fn_1_C0(1);
                    fn_1_10C4C(1, 0x20001C, 1, 0, 1);
                    break;
            }
            fn_1_10A9C();
        }
        fn_1_10C4C(1, 0x200024, 1, 0, 1);
        fn_1_10A9C();
    }
}

/* Flow of a new game: host intro, setup menu, pillars, players drop in, first minigame. */
void fn_1_858C(void)
{
    u32 goalMess[3] = { 0x20000E, 0x20000F, 0x200010 };
    s32 choice;
    s32 seNo;

    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 30);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    fn_1_F104(1);
    fn_1_AA70();
    lbl_1_bss_114.bgmId = HuAudBGMPlay(0x26);
    fn_1_C0(1);
    fn_1_10C4C(1, 0x200000, 1, 0, 1);
    fn_1_10A9C();
    while (1) {
        HuPrcVSleep();
        fn_1_C0(2);
        fn_1_10C4C(1, 0x200001, 1, 0, 1);
        choice = fn_1_10B48(1, -1);
        if (choice == 0) {
            fn_1_C0(2);
            fn_1_10C4C(1, 0x200020, 1, 0, 1);
            fn_1_10A9C();
            break;
        }
        if (choice == 1) {
            break;
        }
        if (choice == -1) {
            /* Cancel: ask whether to leave the mode. */
            fn_1_C0(3);
            fn_1_10C4C(1, 0x200002, 1, 0, 1);
            choice = fn_1_10B48(1, -1);
            if (choice == 0) {
                fn_1_B198(1);
            }
        }
    }
    fn_1_C0(2);
    fn_1_10C4C(1, 0x200003, 1, 0, 1);
    fn_1_10A9C();
    fn_1_109D4();
    fn_1_ADDC();
    fn_1_9278();
    seNo = HuAudFXPlay(0x3B6);
    fn_1_B234();
    HuAudFXStop(seNo);
    fn_1_B5E8();
    fn_1_10ED4(1, goalMess[lbl_1_bss_244.winGoal], 0);
    fn_1_C0(1);
    fn_1_10C4C(1, 0x20000D, 1, 0, 1);
    fn_1_10A9C();
    fn_1_58F0();
}

/* Flow after a minigame: names the winners or calls a draw, then the final ceremony or the next minigame. */
void fn_1_87A8(void)
{
    s32 i;

    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 30);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    fn_1_F104(1);
    if (!fn_1_530C()) {
        for (i = 0; i < 4; i++) {
            if (lbl_1_bss_114.winF[i]) {
                lbl_1_bss_114.winner[lbl_1_bss_114.winnerNum] = i;
                lbl_1_bss_114.winnerNum++;
            }
        }
        for (i = 0; i < 4; i++) {
            OSReport(lbl_1_data_272, lbl_1_bss_114.winner[i]);
        }
        switch (lbl_1_bss_244.teamType) {
            case 0:
                fn_1_10ED4(1, lbl_1_data_0[lbl_1_bss_114.player[lbl_1_bss_114.winner[0]].charNo], 0);
                fn_1_C0(1);
                fn_1_10C4C(1, 0x200013, 1, 0, 1);
                break;
            case 1:
                fn_1_10ED4(1, lbl_1_data_0[lbl_1_bss_114.player[lbl_1_bss_114.winner[0]].charNo], 0);
                fn_1_10ED4(1, lbl_1_data_0[lbl_1_bss_114.player[lbl_1_bss_114.winner[1]].charNo], 1);
                fn_1_C0(1);
                fn_1_10C4C(1, 0x200014, 1, 0, 1);
                break;
            case 2:
                if (lbl_1_bss_114.winnerNum == 1) {
                    fn_1_10ED4(1, lbl_1_data_0[lbl_1_bss_114.player[lbl_1_bss_114.winner[0]].charNo], 0);
                    fn_1_C0(1);
                    fn_1_10C4C(1, 0x200013, 1, 0, 1);
                } else {
                    fn_1_10ED4(1, lbl_1_data_0[lbl_1_bss_114.player[lbl_1_bss_114.winner[0]].charNo], 0);
                    fn_1_10ED4(1, lbl_1_data_0[lbl_1_bss_114.player[lbl_1_bss_114.winner[1]].charNo], 1);
                    fn_1_10ED4(1, lbl_1_data_0[lbl_1_bss_114.player[lbl_1_bss_114.winner[2]].charNo], 2);
                    fn_1_C0(1);
                    fn_1_10C4C(1, 0x200015, 1, 0, 1);
                }
                break;
        }
        fn_1_10A9C();
        fn_1_109D4();
        fn_1_7770();
        if (!fn_1_5190()) {
            fn_1_803C();
        }
    } else {
        /* A draw: nobody gets a win. */
        fn_1_C0(3);
        fn_1_10C4C(1, 0x200016, 1, 0, 1);
        fn_1_10A9C();
        fn_1_109D4();
        for (i = 0; i < 4; i++) {
            CharMotionShiftSet(lbl_1_bss_114.player[i].charNo, lbl_1_bss_114.player[i].mtnId[4], 0.0f, 8.0f, 0);
        }
        HuPrcSleep(60);
        for (i = 0; i < 4; i++) {
            CharMotionShiftSet(lbl_1_bss_114.player[i].charNo, lbl_1_bss_114.player[i].mtnId[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        }
    }
    if (fn_1_5190() == 1) {
        if (!fn_1_51FC()) {
            fn_1_F104(0);
        }
        fn_1_C0(2);
        fn_1_10C4C(1, 0x200018, 1, 0, 1);
        fn_1_10A9C();
        if (fn_1_51FC() == 1) {
            fn_1_10C4C(1, 0x20001E, 1, 0, 1);
            fn_1_10A9C();
            fn_1_53E4();
            fn_1_F104(0);
            fn_1_10C4C(1, 0x20001F, 1, 0, 1);
            fn_1_10A9C();
        }
        fn_1_75B8();
        fn_1_64C4();
    } else {
        fn_1_C0(2);
        fn_1_10C4C(1, 0x200017, 1, 0, 1);
        fn_1_10A9C();
        fn_1_58F0();
    }
}

/* Unlocks a minigame and selects it; mgNo is the 701 based number (the original has no function of its own for it). */
static inline void MgNoSet(s32 mgNo)
{
    GWMgUnlockSet(mgNo);
    GwSystem.mgNo = mgNo - 0x2BD;
}

/* Saves the mode state and starts the chosen minigame through instdll (overlay 6). Never returns.
 * The return arrives here with event 1. */
void fn_1_907C(s32 instDispF)
{
    OMOVLHIS *his;

    fn_1_F794(1);
    his = omOvlHisGet(0);
    omOvlHisChg(0, his->ovl, 1, 0);
    fn_1_4514();
    GWMgInstDispSet(instDispF);
    MgInstExitF = FALSE;
    MgPauseExitF = FALSE;
    MgExitReq = FALSE;
    _SetFlag(0x30001);
    _ClearFlag(0x30002);
    _ClearFlag(0x30003);
    _ClearFlag(0x30004);
    MgNoSet(lbl_1_bss_260[lbl_1_bss_259] + 0x2BD);
    HuPrcSleep(10);
    fn_1_F104(0);
    HuPrcSleep(30);
    HuAudFadeOut(1000);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    fn_1_F774();
    omOvlCallEx(6, 1, 0, 0);
    while (1) {
        HuPrcVSleep();
    }
}

/* Setup menu: goal page (fn_1_A2E4), then team type and team order. Cancel on the team type goes back to the goal page. */
void fn_1_9278(void)
{
    s32 i;
    s32 doneF;
    s32 type;
    f32 x;

    fn_1_55C();
    doneF = 0;
    do {
        fn_1_A2E4();
        HuSprAttrSet(lbl_1_bss_114.grpId, lbl_1_bss_244.winGoal + 0, HUSPR_ATTR_DISPOFF);
        HuSprAttrReset(lbl_1_bss_114.grpId, lbl_1_bss_244.teamType + 3, HUSPR_ATTR_DISPOFF);
        HuSprPosSet(lbl_1_bss_114.grpId, 7, -100.0f, 0.0f);
        HuSprPosSet(lbl_1_bss_114.grpId, 8, 100.0f, 0.0f);
        fn_1_C0(2);
        fn_1_10C4C(1, 0x200008, 1, 0, 1);
        fn_1_10A9C();
        for (i = 0; i < 30; i++) {
            x = -288.0f + 576.0f * i / 30.0f;
            HuSprGrpPosSet(lbl_1_bss_114.grpId, x, 240.0f);
            HuPrcVSleep();
        }
        HuSprGrpPosSet(lbl_1_bss_114.grpId, 288.0f, 240.0f);
        while (1) {
            type = fn_1_963C();
            if (type == -1) {
                break;
            }
            if (fn_1_9A40() == 0) {
                fn_1_10A9C();
                fn_1_109D4();
                doneF = 1;
                break;
            }
            for (i = 0; i < 20; i++) {
                HuSprPosSet(lbl_1_bss_114.grpId, lbl_1_bss_244.teamType + 3, 0.0f, -5.0f * (20 - i));
                HuSprPosSet(lbl_1_bss_114.grpId, 6, 0.0f, -5.0f * (20 - i));
                HuPrcVSleep();
            }
            HuSprPosSet(lbl_1_bss_114.grpId, lbl_1_bss_244.teamType + 3, 0.0f, 0.0f);
            HuSprPosSet(lbl_1_bss_114.grpId, 6, 0.0f, 0.0f);
        }
    } while (!doneF);
    for (i = 0; i < 30; i++) {
        HuSprGrpPosSet(lbl_1_bss_114.grpId, 288.0f, 240.0f - 15.0f * i);
        HuPrcVSleep();
    }
}

/* Team type page. Returns -1 for back, 1 when 4 player was chosen, else 2. */
s32 fn_1_963C(void)
{
    u32 typeMess[3] = { 0x200009, 0x20000B, 0x20000A };
    s16 type = lbl_1_bss_244.teamType;
    s32 i;
    f32 x;

    HuSprAttrReset(lbl_1_bss_114.grpId, 7, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(lbl_1_bss_114.grpId, 8, HUSPR_ATTR_DISPOFF);
    fn_1_10C4C(1, typeMess[type], 1, 0, 1);
    fn_1_11068(0x20003, 0);
    while (1) {
        if (HuPadBtnDown[0] & PAD_BUTTON_A) {
            HuAudFXPlay(0x26);
            HuSprAttrSet(lbl_1_bss_114.grpId, 7, HUSPR_ATTR_DISPOFF);
            HuSprAttrSet(lbl_1_bss_114.grpId, 8, HUSPR_ATTR_DISPOFF);
            lbl_1_bss_244.teamType = type;
            if (lbl_1_bss_244.teamType == 0) {
                fn_1_10A9C();
                fn_1_109D4();
            }
            fn_1_11140();
            if (lbl_1_bss_244.teamType != 0) {
                return 2;
            }
            return 1;
        }
        if (HuPadBtnDown[0] & PAD_BUTTON_B) {
            HuAudFXPlay(0x28);
            HuSprAttrSet(lbl_1_bss_114.grpId, 7, HUSPR_ATTR_DISPOFF);
            HuSprAttrSet(lbl_1_bss_114.grpId, 8, HUSPR_ATTR_DISPOFF);
            for (i = 0; i < 30; i++) {
                x = 288.0f - 576.0f * i / 30.0f;
                HuSprGrpPosSet(lbl_1_bss_114.grpId, x, 240.0f);
                HuPrcVSleep();
            }
            HuSprAttrSet(lbl_1_bss_114.grpId, type + 3, HUSPR_ATTR_DISPOFF);
            HuSprAttrSet(lbl_1_bss_114.grpId, 6, HUSPR_ATTR_DISPOFF);
            fn_1_11140();
            return -1;
        }
        if ((HuPadBtnDown[0] | HuPadDStkRep[0]) & PAD_BUTTON_LEFT) {
            HuAudFXPlay(0x25);
            lbl_1_bss_114.arrowScale[0] = 1.5f;
            HuSprAttrSet(lbl_1_bss_114.grpId, type + 3, HUSPR_ATTR_DISPOFF);
            type--;
            if (type < 0) {
                type = 2;
            }
            fn_1_10C4C(1, typeMess[type], 1, 0, 1);
            HuSprAttrReset(lbl_1_bss_114.grpId, type + 3, HUSPR_ATTR_DISPOFF);
        }
        if ((HuPadBtnDown[0] | HuPadDStkRep[0]) & PAD_BUTTON_RIGHT) {
            HuAudFXPlay(0x25);
            lbl_1_bss_114.arrowScale[1] = 1.5f;
            HuSprAttrSet(lbl_1_bss_114.grpId, type + 3, HUSPR_ATTR_DISPOFF);
            type++;
            if (type > 2) {
                type = 0;
            }
            fn_1_10C4C(1, typeMess[type], 1, 0, 1);
            HuSprAttrReset(lbl_1_bss_114.grpId, type + 3, HUSPR_ATTR_DISPOFF);
        }
        HuPrcVSleep();
    }
}

/* Team order page: 0 done (GwPlayerConf[].grp written), -1 back to the team type. Skipped for 4 player. */
s16 fn_1_9A40(void)
{
    s32 i;
    s16 orderNo;
    s32 result;

    if (lbl_1_bss_244.teamType == 0) {
        return 0;
    }
    for (i = 0; i < 20; i++) {
        HuSprPosSet(lbl_1_bss_114.grpId, lbl_1_bss_244.teamType + 3, 0.0f, -5.0f * i);
        HuSprPosSet(lbl_1_bss_114.grpId, 6, 0.0f, -5.0f * i);
        HuPrcVSleep();
    }
    fn_1_C0(2);
    fn_1_10C4C(1, 0x20000C, 1, 0, 1);
    orderNo = lbl_1_bss_244.teamOrder;
    HuSprAttrReset(lbl_1_bss_114.grpId, 9, HUSPR_ATTR_DISPOFF);
    HuSprPosSet(lbl_1_bss_114.grpId, 9, 0.0f, 50.0f);
    HuSprAttrReset(lbl_1_bss_114.grpId, 10, HUSPR_ATTR_DISPOFF);
    HuSprScaleSet(lbl_1_bss_114.grpId, 10, 0.12f, 0.12f);
    for (i = 0; i < 4; i++) {
        HuSprAttrReset(lbl_1_bss_114.grpId, lbl_1_bss_114.player[i].charNo + 11, HUSPR_ATTR_DISPOFF);
        HuSprAttrReset(lbl_1_bss_114.grpId, i + 0x17, HUSPR_ATTR_DISPOFF);
    }
    for (i = 0; i < 30; i++) {
        HuSprPosSet(lbl_1_bss_114.grpId, 9, -576.0f + 576.0f * i / 30.0f, 50.0f);
        fn_1_BB7C(orderNo, -576.0f + 576.0f * i / 30.0f);
        HuPrcVSleep();
    }
    HuSprPosSet(lbl_1_bss_114.grpId, 9, 0.0f, 50.0f);
    HuSprAttrReset(lbl_1_bss_114.grpId, 7, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(lbl_1_bss_114.grpId, 8, HUSPR_ATTR_DISPOFF);
    HuSprPosSet(lbl_1_bss_114.grpId, 7, -154.0f, 50.0f);
    HuSprPosSet(lbl_1_bss_114.grpId, 8, 154.0f, 50.0f);
    fn_1_11068(0x20003, 0);
    result = 0;
    while (1) {
        if (HuPadBtnDown[0] & PAD_BUTTON_A) {
            HuAudFXPlay(0x26);
            break;
        }
        if (HuPadBtnDown[0] & PAD_BUTTON_B) {
            HuAudFXPlay(0x28);
            result = -1;
            break;
        }
        if ((HuPadBtnDown[0] | HuPadDStkRep[0]) & PAD_BUTTON_LEFT) {
            HuAudFXPlay(0x25);
            lbl_1_bss_114.arrowScale[0] = 1.5f;
            orderNo--;
            if (orderNo < 0) {
                if (lbl_1_bss_244.teamType == 1) {
                    orderNo = 2;
                } else {
                    orderNo = 3;
                }
            }
        }
        if ((HuPadBtnDown[0] | HuPadDStkRep[0]) & PAD_BUTTON_RIGHT) {
            HuAudFXPlay(0x25);
            lbl_1_bss_114.arrowScale[1] = 1.5f;
            orderNo++;
            if ((lbl_1_bss_244.teamType == 1 && orderNo > 2) || (lbl_1_bss_244.teamType == 2 && orderNo > 3)) {
                orderNo = 0;
            }
        }
        fn_1_BB7C(orderNo, 0.0f);
        HuPrcVSleep();
    }
    fn_1_11140();
    HuSprAttrSet(lbl_1_bss_114.grpId, 7, HUSPR_ATTR_DISPOFF);
    HuSprAttrSet(lbl_1_bss_114.grpId, 8, HUSPR_ATTR_DISPOFF);
    if (result == 0) {
        switch (lbl_1_bss_244.teamType) {
            case 0:
                for (i = 0; i < 4; i++) {
                    GwPlayerConf[i].grp = i;
                }
                break;
            case 1:
                GwPlayerConf[lbl_1_bss_244.order[0]].grp = GwPlayerConf[lbl_1_bss_244.order[1]].grp = 0;
                GwPlayerConf[lbl_1_bss_244.order[2]].grp = GwPlayerConf[lbl_1_bss_244.order[3]].grp = 1;
                break;
            case 2:
                GwPlayerConf[lbl_1_bss_244.order[0]].grp = 0;
                GwPlayerConf[lbl_1_bss_244.order[1]].grp = GwPlayerConf[lbl_1_bss_244.order[2]].grp
                    = GwPlayerConf[lbl_1_bss_244.order[3]].grp = 1;
                break;
        }
    } else {
        for (i = 0; i < 30; i++) {
            fn_1_BB7C(orderNo, -19.2f * i);
            HuSprPosSet(lbl_1_bss_114.grpId, 9, -19.2f * i, 50.0f);
            HuPrcVSleep();
        }
        HuSprPosSet(lbl_1_bss_114.grpId, 7, -100.0f, 0.0f);
        HuSprPosSet(lbl_1_bss_114.grpId, 8, 100.0f, 0.0f);
        HuSprAttrSet(lbl_1_bss_114.grpId, 9, HUSPR_ATTR_DISPOFF);
        for (i = 0; i < 4; i++) {
            HuSprAttrSet(lbl_1_bss_114.grpId, lbl_1_bss_114.player[i].charNo + 11, HUSPR_ATTR_DISPOFF);
            HuSprAttrSet(lbl_1_bss_114.grpId, i + 0x17, HUSPR_ATTR_DISPOFF);
        }
        HuSprAttrSet(lbl_1_bss_114.grpId, 10, HUSPR_ATTR_DISPOFF);
    }
    return result;
}

#define MENU_SPR_GOAL 0 /* first of the three win goal sprites */

/* Win goal page of the setup menu: slides in, asks for the goal, slides out. Back asks to quit the mode. */
void fn_1_A2E4(void)
{
    s32 i;
    s32 choice;
    HuVec2f pos;

    while (1) {
        HuAudFXPlay(0x348);
        fn_1_10C4C(1, 0x200004, 1, 0, 1);
        fn_1_10A9C();
        HuSprDispOn(lbl_1_bss_114.grpId, MENU_SPR_GOAL + lbl_1_bss_244.winGoal);
        HuSprDispOn(lbl_1_bss_114.grpId, 6);
        HuSprPosSet(lbl_1_bss_114.grpId, 7, -100.0f, 0.0f);
        HuSprPosSet(lbl_1_bss_114.grpId, 8, 100.0f, 0.0f);
        for (i = 0; i < 30; i++) {
            pos.x = -288.0f + 576.0f * i / 30.0f;
            HuSprGrpPosSet(lbl_1_bss_114.grpId, pos.x, 240.0f);
            HuPrcVSleep();
        }
        HuSprGrpPosSet(lbl_1_bss_114.grpId, 288.0f, 240.0f);
        if (fn_1_A56C() != -1) {
            break;
        }
        HuAudFXPlay(0x349);
        fn_1_10C4C(1, 0x200002, 1, 0, 1);
        choice = fn_1_10B48(1, -1);
        if (choice == 0) {
            fn_1_B198(1);
        }
    }
    for (i = 0; i < 30; i++) {
        pos.x = 288.0f + 576.0f * i / 30.0f;
        HuSprGrpPosSet(lbl_1_bss_114.grpId, pos.x, 240.0f);
        HuPrcVSleep();
    }
}

/* Win goal choice: left and right change the goal, A takes it (returns 1), B slides the page out to the left (returns -1).
 * Reads pad 0 only. */
s16 fn_1_A56C(void)
{
    u32 goalMess[3] = { 0x200005, 0x200006, 0x200007 };
    s16 goal = lbl_1_bss_244.winGoal;
    s32 i;
    f32 x;

    fn_1_10C4C(1, goalMess[goal], 1, 0, 1);
    HuSprDispOn(lbl_1_bss_114.grpId, 7);
    HuSprDispOn(lbl_1_bss_114.grpId, 8);
    fn_1_11068(0x20003, 0);
    while (1) {
        if (HuPadBtnDown[0] & PAD_BUTTON_A) {
            HuAudFXPlay(0x26);
            HuSprDispOff(lbl_1_bss_114.grpId, 7);
            HuSprDispOff(lbl_1_bss_114.grpId, 8);
            lbl_1_bss_244.winGoal = goal;
            fn_1_11140();
            return 1;
        }
        if (HuPadBtnDown[0] & PAD_BUTTON_B) {
            HuAudFXPlay(0x28);
            HuSprDispOff(lbl_1_bss_114.grpId, 7);
            HuSprDispOff(lbl_1_bss_114.grpId, 8);
            for (i = 0; i < 30; i++) {
                x = 288.0f - 576.0f * i / 30.0f;
                HuSprGrpPosSet(lbl_1_bss_114.grpId, x, 240.0f);
                HuPrcVSleep();
            }
            HuSprDispOff(lbl_1_bss_114.grpId, 6);
            HuSprDispOff(lbl_1_bss_114.grpId, goal);
            fn_1_11140();
            return -1;
        }
        if ((HuPadBtnDown[0] | HuPadDStkRep[0]) & PAD_BUTTON_LEFT) {
            HuAudFXPlay(0x25);
            lbl_1_bss_114.arrowScale[0] = 1.5f;
            HuSprDispOff(lbl_1_bss_114.grpId, goal);
            goal--;
            if (goal < 0) {
                goal = 2;
            }
            fn_1_10C4C(1, goalMess[goal], 1, 0, 1);
            HuSprDispOn(lbl_1_bss_114.grpId, goal);
        }
        if ((HuPadBtnDown[0] | HuPadDStkRep[0]) & PAD_BUTTON_RIGHT) {
            HuAudFXPlay(0x25);
            lbl_1_bss_114.arrowScale[1] = 1.5f;
            HuSprDispOff(lbl_1_bss_114.grpId, goal);
            goal++;
            if (goal > 2) {
                goal = 0;
            }
            fn_1_10C4C(1, goalMess[goal], 1, 0, 1);
            HuSprDispOn(lbl_1_bss_114.grpId, goal);
        }
        HuPrcVSleep();
    }
}

/* The carrier stops: brake sound, and its motion plays frames 360 to 419 once. */
void fn_1_A924(void)
{
    fn_1_124(lbl_1_bss_114.carrierMdl, 0x3B5);
    Hu3DMotionStartEndSet(lbl_1_bss_114.carrierMdl, 360.0f, 419.0f);
    Hu3DMotionTimeSet(lbl_1_bss_114.carrierMdl, 360.0f);
    Hu3DModelAttrReset(lbl_1_bss_114.carrierMdl, HU3D_MOTATTR_LOOP);
}

/* Intro: the carrier comes down to y 200. */
void fn_1_AA70(void)
{
    HuVecF pos;

    lbl_1_bss_114.carrierSe = fn_1_124(lbl_1_bss_114.carrierMdl, 0x3B4);
    while (1) {
        Hu3DModelPosGet(lbl_1_bss_114.carrierMdl, &pos);
        pos.y -= 5.0f;
        fn_1_208(lbl_1_bss_114.carrierMdl, lbl_1_bss_114.carrierSe);
        if (pos.y <= 200.0f) {
            HuAudFXStop(lbl_1_bss_114.carrierSe);
            fn_1_A924();
            break;
        }
        Hu3DModelPosSetV(lbl_1_bss_114.carrierMdl, &pos);
        HuPrcVSleep();
    }
}

/* The carrier moves 400 to the left to make room for the setup menu. */
void fn_1_ADDC(void)
{
    s32 i;
    HuVecF pos;

    lbl_1_bss_114.carrierSe = fn_1_124(lbl_1_bss_114.carrierMdl, 0x3B4);
    for (i = 0; i < 80; i++) {
        fn_1_208(lbl_1_bss_114.carrierMdl, lbl_1_bss_114.carrierSe);
        Hu3DModelPosGet(lbl_1_bss_114.carrierMdl, &pos);
        pos.x -= 5.0f;
        Hu3DModelPosSetV(lbl_1_bss_114.carrierMdl, &pos);
        Hu3DModelRotSet(lbl_1_bss_114.carrierMdl, 0.0f, 0.15 * i, 0.0f);
        HuPrcVSleep();
    }
    HuAudFXStop(lbl_1_bss_114.carrierSe);
    fn_1_A924();
}

/* Leaves the mode and never returns: level 0 starts it again, 1 goes back to the caller. */
void fn_1_B198(s16 level)
{
    OMOVLHIS *his;

    fn_1_10A9C();
    fn_1_109D4();
    his = omOvlHisGet(0);
    omOvlHisChg(0, his->ovl, 0, 0);
    HuPrcSleep(10);
    fn_1_F104(FALSE);
    HuPrcSleep(30);
    HuAudFadeOut(1000);
    WipeCreate(WIPE_MODE_OUT, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    fn_1_F774();
    omOvlReturnEx(level, 1);
    while (TRUE) {
        HuPrcVSleep();
    }
}

/* Links a pillar for each place (one shape for the first team, another for the second) and lets them rise out of the crater. */
void fn_1_B234(void)
{
    s32 i;
    s32 j;

    switch (lbl_1_bss_244.teamType) {
        case 0:
            for (i = 0; i < 4; i++) {
                lbl_1_bss_114.baseMdl[i] = Hu3DModelLink(lbl_1_bss_114.mdlId[4]);
                Hu3DMotionSpeedSet(lbl_1_bss_114.baseMdl[i], 2.0f);
            }
            break;
        case 1:
            for (i = 0; i < 2; i++) {
                lbl_1_bss_114.baseMdl[i] = Hu3DModelLink(lbl_1_bss_114.mdlId[4]);
                lbl_1_bss_114.baseMdl[i + 2] = Hu3DModelLink(lbl_1_bss_114.mdlId[3]);
                Hu3DMotionSpeedSet(lbl_1_bss_114.baseMdl[i], 2.0f);
                Hu3DMotionSpeedSet(lbl_1_bss_114.baseMdl[i + 1], 2.0f);
            }
            break;
        case 2:
            lbl_1_bss_114.baseMdl[0] = Hu3DModelLink(lbl_1_bss_114.mdlId[4]);
            Hu3DMotionSpeedSet(lbl_1_bss_114.baseMdl[0], 2.0f);
            for (i = 0; i < 3; i++) {
                lbl_1_bss_114.baseMdl[i + 1] = Hu3DModelLink(lbl_1_bss_114.mdlId[3]);
                Hu3DMotionSpeedSet(lbl_1_bss_114.baseMdl[i + 1], 2.0f);
            }
            break;
    }
    for (i = 0; i < 60; i++) {
        for (j = 0; j < 4; j++) {
            if (Hu3DMotionTimeGet(lbl_1_bss_114.baseMdl[j]) >= Hu3DMotionMaxTimeGet(lbl_1_bss_114.baseMdl[j])) {
                Hu3DMotionTimeSet(lbl_1_bss_114.baseMdl[j], 0.0f);
            }
            Hu3DModelPosSet(lbl_1_bss_114.baseMdl[j], j * 200 - 300, i * 5 - 295, 0.0f);
            Hu3DModelRotSet(lbl_1_bss_114.baseMdl[j], 0.0f, i * 6, 0.0f);
        }
        HuPrcVSleep();
    }
    for (i = 0; i < 4; i++) {
        Hu3DMotionSpeedSet(lbl_1_bss_114.baseMdl[i], 0.0f);
    }
}

/* The players fall onto the pillars: one every 15 frames, or team after team. Returns when all four have landed. */
void fn_1_B5E8(void)
{
    MGKACHI_PLAYER *player;
    s32 i;
    s32 time;
    s32 landNum;
    HuVecF pos;

    for (i = 0; i < 4; i++) {
        Hu3DModelAttrReset(lbl_1_bss_114.player[i].mdlId, 1);
        Hu3DModelPosSet(lbl_1_bss_114.player[lbl_1_bss_244.order[i]].mdlId, -300.0f + i * 200, 700.0f, 0.0f);
    }
    time = 0;
    for (i = 0; i < 4; i++) {
        CharMotionSet(lbl_1_bss_114.player[i].charNo, lbl_1_bss_114.player[i].mtnId[1]);
        Hu3DModelAttrReset(lbl_1_bss_114.player[i].mdlId, HU3D_MOTATTR_LOOP);
    }
    while (1) {
        switch (lbl_1_bss_244.teamType) {
            case 0:
                if (time < 60 && time % 15 == 0) {
                    player = &lbl_1_bss_114.player[lbl_1_bss_244.order[time / 15]];
                    player->dropF = 1;
                }
                break;
            case 1:
                if (time == 0) {
                    player = &lbl_1_bss_114.player[lbl_1_bss_244.order[0]];
                    player->dropF = 1;
                    player = &lbl_1_bss_114.player[lbl_1_bss_244.order[1]];
                    player->dropF = 1;
                } else if (time == 15) {
                    player = &lbl_1_bss_114.player[lbl_1_bss_244.order[2]];
                    player->dropF = 1;
                    player = &lbl_1_bss_114.player[lbl_1_bss_244.order[3]];
                    player->dropF = 1;
                }
                break;
            case 2:
                if (time == 0) {
                    player = &lbl_1_bss_114.player[lbl_1_bss_244.order[0]];
                    player->dropF = 1;
                } else if (time == 15) {
                    player = &lbl_1_bss_114.player[lbl_1_bss_244.order[1]];
                    player->dropF = 1;
                    player = &lbl_1_bss_114.player[lbl_1_bss_244.order[2]];
                    player->dropF = 1;
                    player = &lbl_1_bss_114.player[lbl_1_bss_244.order[3]];
                    player->dropF = 1;
                }
                break;
        }
        for (i = 0; i < 4; i++) {
            player = &lbl_1_bss_114.player[i];
            if (player->dropF && !player->landF) {
                Hu3DModelPosGet(player->mdlId, &pos);
                if (pos.y <= 0.0f) {
                    if (!player->landF && Hu3DMotionTimeGet(player->mdlId) >= Hu3DMotionMaxTimeGet(player->mdlId)) {
                        CharMotionShiftSet(player->charNo, player->mtnId[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                        player->landF = 1;
                    }
                } else {
                    pos.y -= player->fallSpeed;
                    if (pos.y <= 0.0f) {
                        CharMotionShiftSet(player->charNo, player->mtnId[2], 0.0f, 8.0f, 0);
                        pos.y = 0.0f;
                    }
                    Hu3DModelPosSetV(player->mdlId, &pos);
                    player->fallSpeed += 2.0f;
                }
            }
        }
        landNum = 0;
        for (i = 0; i < 4; i++) {
            if (lbl_1_bss_114.player[lbl_1_bss_244.order[i]].landF) {
                landNum++;
            }
        }
        if (landNum >= 4) {
            break;
        }
        time++;
        HuPrcVSleep();
    }
}

/* Team order page: places the face and name sprites for order orderNo, moved by x, and stores the order in the game state.
 * The name of a place whose player changes pops up. */
void fn_1_BB7C(s16 orderNo, f32 x)
{
    HuVec2f posTeam[4] = { { -105.0f, 0.0f }, { -50.0f, 0.0f }, { 50.0f, 0.0f }, { 105.0f, 0.0f } };
    HuVec2f posSolo[4] = { { -105.0f, 0.0f }, { -5.0f, 0.0f }, { 50.0f, 0.0f }, { 105.0f, 0.0f } };
    s32 i;

    if (lbl_1_bss_244.teamType == 1) {
        for (i = 0; i < 4; i++) {
            HuSprPosSet(lbl_1_bss_114.grpId, lbl_1_bss_114.player[lbl_1_data_214[orderNo][i]].charNo + 11, x + posTeam[i].x, 45.0f);
            HuSprPosSet(lbl_1_bss_114.grpId, lbl_1_data_214[orderNo][i] + 0x17, x + posTeam[i].x, 70.0f);
            if (lbl_1_bss_244.order[i] != lbl_1_data_214[orderNo][i]) {
                lbl_1_bss_114.nameScale[lbl_1_data_214[orderNo][i]] = 1.5f;
            }
            lbl_1_bss_244.order[i] = lbl_1_data_214[orderNo][i];
        }
        HuSprPosSet(lbl_1_bss_114.grpId, 10, x, 50.0f);
    } else {
        for (i = 0; i < 4; i++) {
            HuSprPosSet(lbl_1_bss_114.grpId, lbl_1_bss_114.player[lbl_1_data_22C[orderNo][i]].charNo + 11, x + posSolo[i].x, 45.0f);
            HuSprPosSet(lbl_1_bss_114.grpId, lbl_1_data_22C[orderNo][i] + 0x17, x + posSolo[i].x, 70.0f);
            if (lbl_1_bss_244.order[i] != lbl_1_data_22C[orderNo][i]) {
                lbl_1_bss_114.nameScale[lbl_1_data_22C[orderNo][i]] = 1.5f;
            }
            lbl_1_bss_244.order[i] = lbl_1_data_22C[orderNo][i];
        }
        HuSprPosSet(lbl_1_bss_114.grpId, 10, -55.0f + x, 50.0f);
    }
}

/* Moves the flyer. First pass: weaves leftwards close to the camera, dropping confetti, until x = -2000; then it is put far back
 * (z = -3000, half size) and flies back and forth for good, rolling over at random. The win banners grow in as it passes them,
 * then all swell and fade out at the end of a crossing. */
void fn_1_BFB4(OMOBJ *obj)
{
    HuVecF pos;
    HuVecF workPos;
    HuVecF scale;
    HuVecF rot;
    s32 i;
    s32 rollRnd;

    Hu3DModelPosGet(lbl_1_bss_E2, &pos);
    lbl_1_bss_20++;
    if (pos.z > -1000.0f) {
        pos.x -= 15.0f;
        Hu3DModelPosSet(lbl_1_bss_E2, pos.x, 700.0 - 200.0 * sin(M_PI * lbl_1_bss_20 / 180.0), 300.0 * cos(M_PI * lbl_1_bss_20 / 180.0));
        workPos.x = 400.0f + pos.x;
        workPos.y = pos.y;
        workPos.z = pos.z;
        fn_1_115B0(&workPos, 16);
        if (pos.x <= -2000.0f) {
            Hu3DModelRotSet(lbl_1_bss_E2, 0.0f, 180.0f, 0.0f);
            Hu3DModelPosSet(lbl_1_bss_E2, pos.x, 500.0f, -3000.0f);
            Hu3DModelScaleSet(lbl_1_bss_E2, 0.5f, 0.5f, 0.5f);
            lbl_1_bss_DC = 0;
        }
    } else {
        if (lbl_1_bss_DC == 0) {
            rollRnd = frandmod(200);
            if (rollRnd == 0) {
                lbl_1_bss_DC = 1;
            }
        } else {
            Hu3DModelRotGet(lbl_1_bss_E2, &rot);
            rot.x += 3.0f;
            if (rot.x >= 360.0f) {
                rot.x = 0.0f;
                lbl_1_bss_DC = 0;
            }
            Hu3DModelRotSetV(lbl_1_bss_E2, &rot);
        }
        if (lbl_1_bss_114.flyerLeftF == 0) {
            pos.x += 12.0f;
            if (pos.x <= 1800.0f) {
                for (i = 0; i < 7; i++) {
                    if (lbl_1_bss_114.bannerMdl[i] == -1) {
                        break;
                    }
                    Hu3DModelPosGet(lbl_1_bss_114.bannerMdl[i], &workPos);
                    if (pos.x > 100.0f + workPos.x) {
                        if (lbl_1_data_276[i] == 0) {
                            fn_1_124(lbl_1_bss_114.bannerMdl[i], 0x3B8);
                            lbl_1_data_276[i] = 1;
                        }
                        Hu3DModelScaleGet(lbl_1_bss_114.bannerMdl[i], &scale);
                        if (scale.x < 1.5f) {
                            scale.x += 0.02f;
                        }
                        if (scale.x >= 1.5f) {
                            scale.x = 1.5f;
                        }
                        /* never true: 0.02 is a double here */
                        if (scale.x == 0.02) {
                            HuAudFXPlay(0x3B8);
                        }
                        Hu3DModelScaleSet(lbl_1_bss_114.bannerMdl[i], scale.x, scale.x, scale.x);
                        Hu3DModelTPLvlSet(lbl_1_bss_114.bannerMdl[i], (3.0f - scale.x) / 3.0f);
                    }
                }
            } else {
                Hu3DModelScaleGet(lbl_1_bss_114.bannerMdl[0], &scale);
                if (scale.x < 3.0f) {
                    scale.x += 0.02;
                    if (scale.x == 0.02) {
                        HuAudFXPlay(0x3B8);
                    }
                    if (scale.x > 3.0f) {
                        scale.x = 3.0f;
                    }
                    for (i = 0; i < 7; i++) {
                        if (lbl_1_bss_114.bannerMdl[i] != -1) {
                            Hu3DModelScaleSet(lbl_1_bss_114.bannerMdl[i], scale.x, scale.x, scale.x);
                            Hu3DModelTPLvlSet(lbl_1_bss_114.bannerMdl[i], (3.0f - scale.x) / 3.0f);
                        }
                    }
                } else {
                    lbl_1_bss_114.flyerLeftF = 1;
                    lbl_1_bss_24 = 0;
                    Hu3DModelRotSet(lbl_1_bss_E2, 0.0f, 0.0f, 0.0f);
                    for (i = 0; i < 7; i++) {
                        if (lbl_1_bss_114.bannerMdl[i] == -1) {
                            break;
                        }
                        Hu3DModelScaleSet(lbl_1_bss_114.bannerMdl[i], 0.0f, 0.0f, 0.0f);
                        Hu3DModelTPLvlSet(lbl_1_bss_114.bannerMdl[i], 1.0f);
                        lbl_1_data_276[i] = 0;
                    }
                }
            }
        } else {
            pos.x -= 12.0f;
            if (pos.x >= -1800.0f) {
                for (i = 0; i < 7; i++) {
                    if (lbl_1_bss_114.bannerMdl[i] == -1) {
                        break;
                    }
                    Hu3DModelPosGet(lbl_1_bss_114.bannerMdl[i], &workPos);
                    if (pos.x < 100.0f + workPos.x) {
                        if (lbl_1_data_276[i] == 0) {
                            fn_1_124(lbl_1_bss_114.bannerMdl[i], 0x3B8);
                            lbl_1_data_276[i] = 1;
                        }
                        Hu3DModelScaleGet(lbl_1_bss_114.bannerMdl[i], &scale);
                        if (scale.x < 1.5f) {
                            scale.x += 0.02f;
                        }
                        if (scale.x >= 1.5f) {
                            scale.x = 1.5f;
                        }
                        if (scale.x == 0.02) {
                            HuAudFXPlay(0x3B8);
                        }
                        Hu3DModelScaleSet(lbl_1_bss_114.bannerMdl[i], scale.x, scale.x, scale.x);
                        Hu3DModelTPLvlSet(lbl_1_bss_114.bannerMdl[i], (3.0f - scale.x) / 3.0f);
                    }
                }
            } else {
                Hu3DModelScaleGet(lbl_1_bss_114.bannerMdl[0], &scale);
                if (scale.x < 3.0f) {
                    scale.x += 0.02;
                    if (scale.x == 0.02) {
                        HuAudFXPlay(0x3B8);
                    }
                    if (scale.x > 3.0f) {
                        scale.x = 3.0f;
                    }
                    for (i = 0; i < 7; i++) {
                        if (lbl_1_bss_114.bannerMdl[i] != -1) {
                            Hu3DModelScaleSet(lbl_1_bss_114.bannerMdl[i], scale.x, scale.x, scale.x);
                            Hu3DModelTPLvlSet(lbl_1_bss_114.bannerMdl[i], (3.0f - scale.x) / 3.0f);
                        }
                    }
                } else {
                    lbl_1_bss_114.flyerLeftF = 0;
                    lbl_1_bss_24 = 0;
                    Hu3DModelRotSet(lbl_1_bss_E2, 0.0f, 180.0f, 0.0f);
                    for (i = 0; i < 7; i++) {
                        if (lbl_1_bss_114.bannerMdl[i] == -1) {
                            break;
                        }
                        Hu3DModelScaleSet(lbl_1_bss_114.bannerMdl[i], 0.0f, 0.0f, 0.0f);
                        Hu3DModelTPLvlSet(lbl_1_bss_114.bannerMdl[i], 1.0f);
                        lbl_1_data_276[i] = 0;
                    }
                }
            }
        }
        pos.y += 0.1 * sin(M_PI * lbl_1_bss_20 / 180.0);
        Hu3DModelPosSetV(lbl_1_bss_E2, &pos);
        Hu3DModelPosGet(lbl_1_bss_E2, &pos);
        if (lbl_1_bss_114.flyerLeftF == 0 && pos.x >= -1700.0f && lbl_1_bss_24 == 0) {
            lbl_1_data_284 = fn_1_124(lbl_1_bss_E2, 0x3B7);
            lbl_1_bss_24 = 1;
        }
        if (lbl_1_bss_114.flyerLeftF == 1 && pos.x <= 1700.0f && lbl_1_bss_24 == 0) {
            lbl_1_data_284 = fn_1_124(lbl_1_bss_E2, 0x3B7);
            lbl_1_bss_24 = 1;
        }
    }
    fn_1_208(lbl_1_bss_E2, lbl_1_data_284);
    fn_1_1132C();
}

/* Creates the flyer, its rider and one banner per win of the goal, starts the flyer sound and hands over to fn_1_BFB4. */
void fn_1_D07C(OMOBJ *obj)
{
    s32 i;
    HU3D_MODELID riderMdl;
    s16 riderMtn;

    fn_1_11458();
    lbl_1_bss_E2 = Hu3DModelCreate(HuDataSelHeapReadNum(0xBF0014, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelAttrSet(lbl_1_bss_E2, 0x40000001);
    Hu3DModelShadowSet(lbl_1_bss_E2);
    Hu3DModelPosSet(lbl_1_bss_E2, 1500.0f, 700.0f, 0.0f);
    Hu3DModelRotSet(lbl_1_bss_E2, 20.0f, 0.0f, 0.0f);
    riderMdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xBF002B, HU_MEMNUM_OVL, HEAP_DATA));
    riderMtn = Hu3DJointMotion(riderMdl, HuDataSelHeapReadNum(0xBF002C, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DMotionSet(riderMdl, riderMtn);
    Hu3DModelAttrSet(riderMdl, 0x40000001);
    Hu3DModelRotSet(riderMdl, 0.0f, 270.0f, 0.0f);
    Hu3DModelHookSet(lbl_1_bss_E2, lbl_1_data_288, riderMdl);
    lbl_1_bss_E0 = riderMdl;
    for (i = 0; i < 7; i++) {
        lbl_1_bss_114.bannerMdl[i] = -1;
    }
    for (i = 0; i < lbl_1_data_24C[lbl_1_bss_244.winGoal]; i++) {
        if (i == 0) {
            lbl_1_bss_114.bannerMdl[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0xBF0016, HU_MEMNUM_OVL, HEAP_DATA));
        } else {
            lbl_1_bss_114.bannerMdl[i] = Hu3DModelLink(lbl_1_bss_114.bannerMdl[0]);
        }
        switch (lbl_1_bss_244.winGoal) {
            case 0:
                Hu3DModelPosSet(lbl_1_bss_114.bannerMdl[i], -300.0f + i * 300, 500.0f, -3000.0f);
                break;
            case 1:
                Hu3DModelPosSet(lbl_1_bss_114.bannerMdl[i], -600.0f + i * 300, 500.0f, -3000.0f);
                break;
            case 2:
                Hu3DModelPosSet(lbl_1_bss_114.bannerMdl[i], -900.0f + i * 300, 500.0f, -3000.0f);
                break;
        }
        Hu3DModelScaleSet(lbl_1_bss_114.bannerMdl[i], 0.0f, 0.0f, 0.0f);
    }
    lbl_1_data_284 = fn_1_124(lbl_1_bss_E2, 0x3B7);
    obj->objFunc = fn_1_BFB4;
}

/* Hides the flyer and stops its object. */
void fn_1_D55C(void)
{
    Hu3DModelAttrSet(lbl_1_bss_E2, 1);
    lbl_1_bss_14->objFunc = NULL;
}

/* Quarter sine ease from start to end over maxTime frames. */
f32 fn_1_D5A0(f32 start, f32 end, f32 time, f32 maxTime)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= maxTime) {
        return end;
    }
    return start + (end - start) * sin(M_PI * (90.0f / maxTime * time) / 180.0);
}

/* Half sine from start to peak and back over maxTime frames. */
f32 fn_1_D688(f32 start, f32 peak, f32 time, f32 maxTime)
{
    if (time <= 0.0f || time >= maxTime) {
        return start;
    }
    return start + (peak - start) * sin(M_PI * (180.0f / maxTime * time) / 180.0);
}

/* Copies the vertices of the ten dice number models with their relative height; only the first object of a model is looked at. */
void fn_1_D75C(OMOBJ *obj)
{
    HU3D_MODEL *modelP = NULL;
    HSF_DATA *hsf = NULL;
    HSF_OBJECT *objPtr = NULL;
    s16 i;
    s16 j;
    s16 k;
    s16 size;
    f32 minY;
    f32 maxY;
    f32 height;
    HuVecF *src;
    MGKACHI_DICEVTX *vtx;
    MGKACHI_DICEVTX *dst;

    for (i = 0; i < 10; i++) {
        modelP = &Hu3DData[obj->mdlId[i]];
        hsf = modelP->hsf;
        objPtr = hsf->object;
        minY = 9999.0f;
        maxY = 0.0f;
        /* objPtr is never advanced: the mesh has to be object 0 */
        for (j = 0; j < hsf->objectNum; j++) {
            if (objPtr->type == 2) { /* mesh */
                size = objPtr->mesh.vertex->count * sizeof(MGKACHI_DICEVTX);
                src = objPtr->mesh.vertex->data;
                for (k = 0; k < objPtr->mesh.vertex->count; k++, src++) {
                    if (src->y > maxY) {
                        maxY = src->y;
                    }
                    if (src->y < minY) {
                        minY = src->y;
                    }
                }
                height = maxY - minY;
                vtx = HuMemDirectMallocNum(HEAP_DATA, size, HU_MEMNUM_OVL);
                dst = vtx;
                src = objPtr->mesh.vertex->data;
                for (k = 0; k < objPtr->mesh.vertex->count; k++, src++, dst++) {
                    dst->pos = *src;
                    dst->ratio = (src->y - minY) / height;
                }
                lbl_1_bss_2C[i].vtx = vtx;
                break;
            }
        }
    }
}

/* Unrolls the die's number out of the block: turns it 450 degrees with the lower vertices 90 degrees behind the upper ones,
 * and lifts it in an arc above the block (mdlId[10]). */
void fn_1_D938(OMOBJ *obj)
{
    HU3D_MODEL *modelP = NULL;
    HSF_DATA *hsf = NULL;
    HSF_OBJECT *objPtr = NULL;
    s16 i;
    s16 j;
    s16 k;
    f32 rot;
    f32 value;
    MGKACHI_DICEVTX *src;
    HuVecF *dst;
    Mtx lowMtx;
    Mtx highMtx;
    HuVecF lowPos;
    HuVecF highPos;
    HuVecF pos;
    HuVecF blockPos;

    Hu3DModelPosGet(obj->mdlId[10], &blockPos);
    for (i = 0; i < 10; i++) {
        if (lbl_1_bss_2C[i].on == 1 && i == obj->work[DICE_WORK_NUM]) {
            modelP = &Hu3DData[obj->mdlId[i]];
            hsf = modelP->hsf;
            objPtr = hsf->object;
            Hu3DModelAttrReset(obj->mdlId[i], 1);
            value = fn_1_D5A0(0.0f, 1.0f, lbl_1_bss_2C[i].time, lbl_1_bss_2C[i].maxTime);
            if (++lbl_1_bss_2C[i].time > lbl_1_bss_2C[i].maxTime) {
                lbl_1_bss_2C[i].on = 0;
            }
            rot = 450.0f * value;
            if (rot > 360.0f) {
                rot = 360.0f;
            }
            MTXRotDeg(highMtx, 'y', rot);
            rot = 450.0f * value - 90.0f;
            if (rot < 0.0f) {
                rot = 0.0f;
            }
            MTXRotDeg(lowMtx, 'y', rot);
            value = fn_1_D688(70.0f + blockPos.y, 220.0f + blockPos.y, lbl_1_bss_2C[i].time, lbl_1_bss_2C[i].maxTime);
            Hu3DModelPosGet(obj->mdlId[i], &pos);
            pos.y = value;
            Hu3DModelPosSetV(obj->mdlId[i], &pos);
            for (j = 0; j < hsf->objectNum; j++) {
                if (objPtr->type == 2) { /* mesh */
                    src = lbl_1_bss_2C[i].vtx;
                    dst = objPtr->mesh.vertex->data;
                    for (k = 0; k < objPtr->mesh.vertex->count; k++, dst++, src++) {
                        MTXMultVec(lowMtx, &src->pos, &lowPos);
                        MTXMultVec(highMtx, &src->pos, &highPos);
                        dst->x = lowPos.x + src->ratio * (highPos.x - lowPos.x);
                        dst->y = lowPos.y + src->ratio * (highPos.y - lowPos.y);
                        dst->z = lowPos.z + src->ratio * (highPos.z - lowPos.z);
                    }
                    DCStoreRangeNoSync(objPtr->mesh.vertex->data, objPtr->mesh.vertex->count * sizeof(HuVecF));
                    break;
                }
            }
        }
    }
}

/* Kills the tie-break models. Unused. */
void fn_1_DEA4(void)
{
    s32 i;
    s32 j;

    for (i = 0; i < 4; i++) {
        for (j = 0; i < 10; j++) {
            Hu3DModelKill(lbl_1_bss_CC[i]->mdlId[j]);
        }
        Hu3DModelKill(lbl_1_bss_CC[i]->mdlId[10]);
    }
}

/* Creates the four tie-break dice, each with a different number from 1 to 9. */
void fn_1_DF3C(void)
{
    s32 i;
    s32 j;
    s32 dupF;

    for (j = 0; j < 10; j++) {
        lbl_1_bss_2C[j].on = 0;
        lbl_1_bss_2C[j].time = 0.0f;
        lbl_1_bss_2C[j].maxTime = 30.0f;
        lbl_1_bss_2C[j].vtx = NULL;
    }
    for (i = 0; i < 4; i++) {
        lbl_1_bss_CC[i] = omAddObjEx(lbl_1_bss_0, 0x1000, 11, 0, -1, fn_1_E584);
        lbl_1_bss_CC[i]->work[DICE_WORK_NO] = i;
        lbl_1_bss_CC[i]->work[DICE_WORK_MODE] = DICE_MODE_NONE;
        lbl_1_bss_CC[i]->work[DICE_WORK_NUM] = frandmod(9) + 1;
        if (lbl_1_bss_CC[i]->work[DICE_WORK_NUM] >= 10) {
            lbl_1_bss_CC[i]->work[DICE_WORK_NUM] = 1;
        }
        lbl_1_bss_CC[i]->data = NULL;
        lbl_1_bss_CC[i]->stat |= 0x100;
        for (j = 0; j < 10; j++) {
            lbl_1_bss_CC[i]->mdlId[j] = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_28C[j], HU_MEMNUM_OVL, HEAP_DATA));
            Hu3DModelCameraSet(lbl_1_bss_CC[i]->mdlId[j], 1);
            Hu3DModelAttrSet(lbl_1_bss_CC[i]->mdlId[j], HU3D_MOTATTR_LOOP);
            Hu3DModelAttrSet(lbl_1_bss_CC[i]->mdlId[j], 1);
        }
        lbl_1_bss_CC[i]->mdlId[10] = Hu3DModelCreate(HuDataSelHeapReadNum(0xBF0018, HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelCameraSet(lbl_1_bss_CC[i]->mdlId[10], 1);
        Hu3DModelAttrSet(lbl_1_bss_CC[i]->mdlId[10], HU3D_MOTATTR_LOOP);
        Hu3DModelAttrSet(lbl_1_bss_CC[i]->mdlId[10], 1);
        Hu3DLLightCreate(lbl_1_bss_CC[i]->mdlId[10], 0.0f, 10.0f, 5000.0f, 0.0f, 0.0f, -1.0f, 255, 255, 255);
    }
#ifdef TARGET_PC
    dupF = 1;
#endif
    /* Count equal numbers up until all four differ. */
    while (dupF != 0) {
        dupF = 0;
        for (i = 0; i < 4; i++) {
            for (j = i + 1; j < 4; j++) {
                if (lbl_1_bss_CC[i]->work[DICE_WORK_NUM] == lbl_1_bss_CC[j]->work[DICE_WORK_NUM]) {
                    lbl_1_bss_CC[j]->work[DICE_WORK_NUM]++;
                    if (lbl_1_bss_CC[j]->work[DICE_WORK_NUM] >= 10) {
                        lbl_1_bss_CC[j]->work[DICE_WORK_NUM] = lbl_1_bss_CC[j]->work[DICE_WORK_NUM] - 10;
                    }
                    if (lbl_1_bss_CC[j]->work[DICE_WORK_NUM] == 0) {
                        lbl_1_bss_CC[j]->work[DICE_WORK_NUM] = 1;
                    }
                    dupF = 1;
                }
            }
        }
    }
    fn_1_D75C(lbl_1_bss_CC[0]);
}

/* Shows a player's tie-break die at pos. */
void fn_1_E43C(s16 playerNo, HuVecF pos)
{
    lbl_1_bss_CC[playerNo]->work[DICE_WORK_MODE] = DICE_MODE_SHOW;
    Hu3DModelPosSetV(lbl_1_bss_CC[playerNo]->mdlId[10], &pos);
}

/* Position and hit radius of a player's tie-break die. */
void fn_1_E4B0(s16 playerNo, HuVecF *pos, f32 *radius)
{
    Hu3DModelPosGet(lbl_1_bss_CC[playerNo]->mdlId[10], pos);
    *radius = 40.0f;
}

/* Hits a player's tie-break die. */
void fn_1_E518(s16 playerNo)
{
    lbl_1_bss_CC[playerNo]->work[DICE_WORK_MODE] = DICE_MODE_HIT;
}

/* Makes a player's tie-break number vanish. */
void fn_1_E53C(s16 playerNo)
{
    lbl_1_bss_CC[playerNo]->work[DICE_WORK_MODE] = DICE_MODE_CLOSE;
}

/* The number a player's tie-break die shows. */
s16 fn_1_E560(s16 playerNo)
{
    return lbl_1_bss_CC[playerNo]->work[DICE_WORK_NUM];
}

/* Object of one tie-break die: shown, waits for the hit, squashes, then the number unrolls out of it. */
void fn_1_E584(OMOBJ *obj)
{
    f32 scale;
    f32 scaleXZ;
    HuVecF pos;

    switch (obj->work[DICE_WORK_MODE]) {
        case DICE_MODE_SHOW:
            Hu3DModelAttrReset(obj->mdlId[10], 1);
            Hu3DModelScaleSet(obj->mdlId[10], 1.0f, 1.0f, 1.0f);
            obj->work[DICE_WORK_MODE] = DICE_MODE_WAIT;
            break;
        case DICE_MODE_WAIT:
            obj->work[DICE_WORK_TIME] = 0;
            break;
        case DICE_MODE_HIT:
            obj->work[DICE_WORK_TIME]++;
            scale = 1.0f - 0.12f * obj->work[DICE_WORK_TIME];
            scaleXZ = 1.0f + 0.1f * obj->work[DICE_WORK_TIME];
            Hu3DModelScaleSet(obj->mdlId[10], scaleXZ, scale, scaleXZ);
            if (obj->work[DICE_WORK_TIME] > 5) {
                obj->work[DICE_WORK_TIME] = 0;
                obj->work[DICE_WORK_MODE] = DICE_MODE_OPEN;
            }
            break;
        case DICE_MODE_OPEN:
            Hu3DModelAttrSet(obj->mdlId[10], 1);
            obj->work[DICE_WORK_TIME] = 0;
            obj->work[DICE_WORK_MODE] = DICE_MODE_NUM;
            Hu3DModelPosGet(obj->mdlId[10], &pos);
            Hu3DModelPosSetV(obj->mdlId[obj->work[DICE_WORK_NUM]], &pos);
            break;
        case DICE_MODE_NUM:
            obj->work[DICE_WORK_TIME]++;
            Hu3DModelAttrReset(obj->mdlId[obj->work[DICE_WORK_NUM]], 1);
            lbl_1_bss_2C[obj->work[DICE_WORK_NUM]].on = 1;
            scale = 0.2f * obj->work[DICE_WORK_TIME];
            if (scale > 1.0f) {
                scale = 1.0f;
            }
            Hu3DModelScaleSet(obj->mdlId[obj->work[DICE_WORK_NUM]], scale, scale, scale);
            fn_1_D938(obj);
            if (obj->work[DICE_WORK_TIME] > 30) {
                obj->work[DICE_WORK_TIME] = 0;
                obj->work[DICE_WORK_MODE] = DICE_MODE_STOP;
                Hu3DModelScaleSet(obj->mdlId[obj->work[DICE_WORK_NUM]], 1.0f, 1.0f, 1.0f);
                obj->work[DICE_WORK_TIME] = 0;
            }
            break;
        case DICE_MODE_STOP:
            Hu3DModelPosGet(obj->mdlId[10], &pos);
            scale = pos.y;
            obj->work[DICE_WORK_TIME] = 0;
            break;
        case DICE_MODE_CLOSE:
            obj->work[DICE_WORK_TIME]++;
            scale = 1.0f - 0.1f * obj->work[DICE_WORK_TIME];
            Hu3DModelScaleSet(obj->mdlId[obj->work[DICE_WORK_NUM]], scale, scale, scale);
            if (obj->work[DICE_WORK_TIME] > 10) {
                obj->work[DICE_WORK_TIME] = 0;
                obj->work[DICE_WORK_MODE] = DICE_MODE_NONE;
                Hu3DModelAttrSet(obj->mdlId[10], 1);
                Hu3DModelAttrSet(obj->mdlId[obj->work[DICE_WORK_NUM]], 1);
            }
            break;
    }
    Hu3DMotionTimeSet(obj->mdlId[obj->work[DICE_WORK_NUM]], 1.0f);
}

#define MGKACHI_OBJ_STAT_FREE 0x1
#define MGKACHI_OBJ_STAT_PAUSE 0x10
#define MGKACHI_OBJ_STAT_NOPAUSE 0x20

/* Pauses or resumes objects, processes, 3D, sprites, windows and sound. */
void fn_1_E970(BOOL pauseF)
{
    OMOBJWORK *objWork = lbl_1_bss_0->property;
    s16 i;

    for (i = 0; i < objWork->objMax; i++) {
        if ((objWork->objData[i].stat & (MGKACHI_OBJ_STAT_FREE | MGKACHI_OBJ_STAT_NOPAUSE)) == 0) {
            if (pauseF) {
                omSetStatBit(&objWork->objData[i], MGKACHI_OBJ_STAT_PAUSE);
            } else {
                omResetStatBit(&objWork->objData[i], MGKACHI_OBJ_STAT_PAUSE);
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
    lbl_1_bss_28 = pauseF;
}

/* Pause process: START of a human player opens the quit window; yes returns to the caller. */
void fn_1_EA78(void)
{
    ANIMDATA *anim = NULL;
    HUSPR_GROUPID grpId;
    HUSPRID sprId;
    HUWINID winId;
    s16 choice;
    s16 i;

    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xBF002F, HU_MEMNUM_OVL, HEAP_DATA));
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
    HuWinActivePadSet(winId, 1);
    while (TRUE) {
        HuPrcVSleep();
        while (TRUE) {
            HuPrcVSleep();
            if (!lbl_1_bss_2A) {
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
        fn_1_E970(TRUE);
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
        HuWinMesSet(winId, 0x200002);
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
        fn_1_E970(FALSE);
    }
    HuAudFadeOut(1000);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    fn_1_E970(FALSE);
    fn_1_F774();
    omOvlReturnEx(1, 1);
    HuPrcEnd();
    while (TRUE) {
        HuPrcVSleep();
    }
}

/* Creates the pause process; it keeps running while everything else is paused. */
void fn_1_F09C(void)
{
    HUPROCESS *process = HuPrcChildCreate(fn_1_EA78, 0x3000, 0x3000, 0, lbl_1_bss_0);

    HuPrcSetStat(process, 0xC);
    lbl_1_bss_2A = 0;
}

/* Allows or forbids the pause window. */
void fn_1_F104(s16 enableF)
{
    lbl_1_bss_2A = enableF;
}
