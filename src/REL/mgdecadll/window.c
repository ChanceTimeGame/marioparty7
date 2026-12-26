/* mgdecadll: message windows, model helpers and the pause. */
#include "REL/mgdecadll.h"

/* .bss, declared last address first. */
HUWINID lbl_1_bss_12A; /* message window */
HUWINID lbl_1_bss_128; /* second message window, only used by dead code */
HUWINID lbl_1_bss_126; /* help window */
HUWINID lbl_1_bss_124; /* window opened with HuWinExOpen, or -1 */
s16 lbl_1_bss_122; /* 1 while START may pause */
s16 lbl_1_bss_120; /* 1 while paused */

/* Creates the two message windows and the help window. */
void fn_1_5260(void)
{
    HuWinInit(1);
    lbl_1_bss_12A = HuWinExCreateFrame(16.0f, 380.0f, 480, 64, -1, 7);
    HuWinAttrSet(lbl_1_bss_12A, 0x800);
    HuWinMesSpeedSet(lbl_1_bss_12A, 1);
    fn_1_5954();
    HuWinAttrSet(lbl_1_bss_12A, 0x4000);
    HuWinPriSet(lbl_1_bss_12A, 0x2000);
    lbl_1_bss_128 = HuWinExCreateFrame(16.0f, 880.0f, 480, 64, -1, 7);
    HuWinAttrSet(lbl_1_bss_128, 0x800);
    HuWinMesSpeedSet(lbl_1_bss_128, 0);
    fn_1_5954();
    HuWinAttrSet(lbl_1_bss_128, 0x4000);
    HuWinPriSet(lbl_1_bss_128, 0x1FF6);
    HuWinDispOn(lbl_1_bss_128);
    lbl_1_bss_124 = -1;
    lbl_1_bss_126 = HuWinExCreateFrame(16.0f, 343.0f, 480, 64, -1, 6);
    HuWinBGTPLvlSet(lbl_1_bss_126, 0.0f);
    HuWinMesSpeedSet(lbl_1_bss_126, 0);
    HuWinAttrSet(lbl_1_bss_126, 0x800);
    HuWinPriSet(lbl_1_bss_126, 0x2000);
    HuWinDispOff(lbl_1_bss_126);
}

void fn_1_545C(void)
{
    HuWinKeyWaitEntry(lbl_1_bss_12A);
}

void fn_1_5488(void)
{
    HuWinMesSpeedSet(lbl_1_bss_12A, 0);
}

void fn_1_54B8(void)
{
    HuWinMesSpeedSet(lbl_1_bss_12A, 1);
}

void fn_1_54E8(u32 attr)
{
    HuWinAttrSet(lbl_1_bss_12A, attr);
}

void fn_1_551C(u32 attr)
{
    HuWinAttrReset(lbl_1_bss_12A, attr);
}

void fn_1_5550(u32 mess)
{
    HuWinMesSet(lbl_1_bss_12A, mess);
}

void fn_1_5584(u32 mess)
{
    HuWinMesSet(lbl_1_bss_128, mess);
}

void fn_1_55B8(void)
{
    HuWinDispOn(lbl_1_bss_12A);
}

void fn_1_55E4(void)
{
    HuWinDispOff(lbl_1_bss_12A);
}

/* Moves the second window onto the screen. */
void fn_1_5610(void)
{
    HuWinPosSet(lbl_1_bss_128, 16.0f, 380.0f);
}

/* Moves the second window below the screen and hides it. */
void fn_1_5654(void)
{
    HuWinPosSet(lbl_1_bss_128, 16.0f, 880.0f);
    HuWinDispOff(lbl_1_bss_128);
}

/* Shows the help window: 0 "press A", 1 mode menu. */
void fn_1_56A8(s32 helpNo)
{
    if (helpNo == 0) {
        HuWinMesSet(lbl_1_bss_126, 0x20002);
    } else if (helpNo == 1) {
        HuWinMesSet(lbl_1_bss_126, 0x20001);
    }
    HuWinDispOn(lbl_1_bss_126);
}

void fn_1_5724(void)
{
    HuWinDispOff(lbl_1_bss_126);
    HuWinHomeClear(lbl_1_bss_126);
}

/* Opens the message window unless it is open. */
void fn_1_5760(void)
{
    if (lbl_1_bss_124 != lbl_1_bss_12A) {
        HuWinExOpen(lbl_1_bss_12A);
        lbl_1_bss_124 = lbl_1_bss_12A;
    }
}

void fn_1_57C8(void)
{
    if (lbl_1_bss_124 != -1) {
        HuWinExClose(lbl_1_bss_124);
        lbl_1_bss_124 = -1;
    }
}

void fn_1_5818(void)
{
    if (lbl_1_bss_124 != -1) {
        HuWinMesWait(lbl_1_bss_124);
    }
}

void fn_1_5858(void)
{
    HuWinMesWait(lbl_1_bss_128);
}

s16 fn_1_5884(s16 choiceNo)
{
    return HuWinChoiceGet(lbl_1_bss_124, choiceNo);
}

void fn_1_58B8(u32 mess, s16 insertNo)
{
    HuWinInsertMesSet(lbl_1_bss_12A, mess, insertNo);
}

void fn_1_58F4(u32 mess, s16 insertNo)
{
    HuWinInsertMesSet(lbl_1_bss_128, mess, insertNo);
}

void fn_1_5930(void)
{
    HuPrcSleep(120);
}

/* Bars the pads of the COM players from both message windows. */
void fn_1_5954(void)
{
    s32 i;
    u8 mask = 0;

    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        if (!fn_1_5AE8(i)) {
            mask |= 1 << i;
        }
    }
    HuWinDisablePlayerReset(lbl_1_bss_12A, 0xFF);
    HuWinDisablePlayerSet(lbl_1_bss_12A, mask);
    HuWinDisablePlayerReset(lbl_1_bss_128, 0xFF);
    HuWinDisablePlayerSet(lbl_1_bss_128, mask);
}

/* Fades in; pausing is off meanwhile. */
void fn_1_5A08(s32 type, s32 time)
{
    fn_1_661C(0);
    WipeCreate(1, type, time);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    HuPrcSleep(5);
    fn_1_661C(1);
    HuPrcSleep(5);
}

/* Fades out and leaves pausing off. */
void fn_1_5A7C(s32 type, s32 time)
{
    HuPrcSleep(5);
    fn_1_661C(0);
    HuPrcSleep(5);
    WipeCreate(2, type, time);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
}

/* 1 when the player is not a COM. */
s32 fn_1_5AE8(s32 playerNo)
{
    DECA_WORK *work = (DECA_WORK *)MgModeWork;

    return work->humanF[playerNo];
}

/* The next three are unused and broken in the original: they write the vector over their own pointer
 * argument (and the matrix behind it) instead of through it. */
void fn_1_5B10(HU3D_MODELID mdlId, char *objName, HuVecF *pos)
{
    Mtx mtx;

    Hu3DModelObjMtxGet(mdlId, objName, mtx);
    Hu3DMtxTransGet(mtx, (HuVecF *)&pos);
}

void fn_1_5B54(HU3D_MODELID mdlId, char *objName, HuVecF *rot)
{
    Mtx mtx;

    Hu3DModelObjMtxGet(mdlId, objName, mtx);
    Hu3DMtxRotGet(mtx, (HuVecF *)&rot);
}

void fn_1_5B98(HU3D_MODELID mdlId, char *objName, HuVecF *scale)
{
    Mtx mtx;

    Hu3DModelObjMtxGet(mdlId, objName, mtx);
    Hu3DMtxScaleGet(mtx, (HuVecF *)&scale);
}

/* Stops all animation of a model. */
void fn_1_5BDC(HU3D_MODELID mdlId)
{
    s16 i;

    Hu3DModelAttrSet(mdlId, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrSet(mdlId, HU3D_MOTATTR_SHAPE_PAUSE);
    for (i = 0; i < 4; i++) {
        Hu3DModelClusterAttrSet(mdlId, i, 0xC0000002);
    }
}

/* Lets all animation of a model run. */
void fn_1_5C58(HU3D_MODELID mdlId)
{
    s16 i;

    Hu3DModelAttrReset(mdlId, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(mdlId, HU3D_MOTATTR_SHAPE_PAUSE);
    for (i = 0; i < 4; i++) {
        Hu3DModelClusterAttrReset(mdlId, i, 0xC0000002);
    }
}

/* Sets the time of all animation of a model. */
void fn_1_5CD4(HU3D_MODELID mdlId, f32 time)
{
    s16 i;

    Hu3DMotionTimeSet(mdlId, time);
    Hu3DMotionShapeTimeSet(mdlId, time);
    for (i = 0; i < 4; i++) {
        Hu3DMotionClusterTimeSet(mdlId, i, time);
    }
}

/* Later one of the motion and shape times. */
f32 fn_1_5D50(HU3D_MODELID mdlId)
{
    f32 motTime = Hu3DMotionTimeGet(mdlId);
    f32 shapeTime = Hu3DMotionShapeTimeGet(mdlId);

    return (motTime > shapeTime) ? motTime : shapeTime;
}

/* Longer one of the motion and shape lengths. */
f32 fn_1_5DC0(HU3D_MODELID mdlId)
{
    f32 motTime = Hu3DMotionMaxTimeGet(mdlId);
    f32 shapeTime = Hu3DMotionShapeMaxTimeGet(mdlId);

    return (motTime > shapeTime) ? motTime : shapeTime;
}

/* Pauses or resumes objects, processes, 3D, sprites, windows and sound. */
void fn_1_5E30(s32 pauseF)
{
    OMOBJWORK *objWork = lbl_1_bss_114->property;
    s16 i;

    for (i = 0; i < objWork->objMax; i++) {
        if ((objWork->objData[i].stat & (DECA_OBJ_STAT_FREE | DECA_OBJ_STAT_NOPAUSE)) == 0) {
            if (pauseF) {
                omSetStatBit(&objWork->objData[i], DECA_OBJ_STAT_PAUSE);
            } else {
                omResetStatBit(&objWork->objData[i], DECA_OBJ_STAT_PAUSE);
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
    lbl_1_bss_120 = pauseF;
}

/* Pause process: START of a human player opens the quit window; yes returns to the caller. */
void fn_1_5F38(void)
{
    ANIMDATA *anim = NULL;
    HUSPR_GROUPID grpId;
    HUSPRID sprId;
    HUWINID winId;
    s16 choice;
    s16 i;

    anim = HuSprAnimRead(HuDataSelHeapReadNum(DECA_DATA(0x36), HU_MEMNUM_OVL, HEAP_DATA));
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
            if (!lbl_1_bss_122) {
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
        fn_1_5E30(TRUE);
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
        HuWinMesSet(winId, DECA_MESS(2));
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
        fn_1_5E30(FALSE);
    }
    if (lbl_1_data_B0C[0] != -1) {
        HuAudSStreamFadeOut(lbl_1_data_B0C[0], 1000);
        lbl_1_data_B0C[0] = -1;
    }
    if (lbl_1_data_B0C[1] != -1) {
        HuAudSStreamFadeOut(lbl_1_data_B0C[1], 1000);
        lbl_1_data_B0C[1] = -1;
    }
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    fn_1_5E30(FALSE);
    omOvlReturnEx(1, 1);
    HuPrcEnd();
    while (TRUE) {
        HuPrcVSleep();
    }
}

/* Starts the pause process. */
void fn_1_65B4(void)
{
    HUPROCESS *process;

    process = HuPrcChildCreate(fn_1_5F38, 0x3000, 0x3000, 0, lbl_1_bss_114);
    HuPrcSetStat(process, 0xC);
    lbl_1_bss_122 = 0;
}

/* Allows or forbids pausing. */
void fn_1_661C(s16 enableF)
{
    lbl_1_bss_122 = enableF;
}
