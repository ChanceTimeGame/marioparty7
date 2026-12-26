/* mgkachidll: picker pictures and movie preview, easing, message windows. */
#include "REL/mgkachidll.h"

/* Declared last address first. */
MGKACHI_ROULETTE lbl_1_bss_2C8;
MGKACHI_WIN lbl_1_bss_2A0;

char lbl_1_data_2D8[] = "# %d -> %d\n";

#define MGKACHI_PIC_MAX 5
#define MGKACHI_PIC_SCALE_X 0.91f
#define MGKACHI_PIC_SCALE_Y 0.63f

/* Picker process: shuffles the pictures, then opens the movie of the chosen minigame. */
void fn_1_FA2C(void)
{
    MGKACHI_ROULETTE *work = &lbl_1_bss_2C8;
    HUSPRID sprId;

    do {
        HuPrcVSleep();
        switch (work->mode) {
            case 0:
                break;
            case 1:
                if (++work->time > 3) {
                    work->time = 0;
                    HuSprGrpMemberKill(work->grpId, 0);
                    sprId = HuSprCreate(work->anim[rand8() % MGKACHI_PIC_MAX], 200, 0);
                    HuSprGrpMemberSet(work->grpId, 0, sprId);
                    HuSprScaleSet(work->grpId, 0, MGKACHI_PIC_SCALE_X, MGKACHI_PIC_SCALE_Y);
                }
                break;
            case 2:
                HuTHPClose();
                if (!HuTHPProcCheck()) {
                    HuSprGrpMemberKill(work->grpId, 0);
                    /* anim[0] is the picture of mgList[mgIdx], see fn_1_FC3C */
                    sprId = HuSprCreate(work->anim[0], 200, 0);
                    HuSprGrpMemberSet(work->grpId, 0, sprId);
                    sprId = HuTHPSprCreateVol(MgDataTbl[work->mgList[work->mgIdx]].movie[0][0], 1, 300, 0.0f);
                    HuSprGrpMemberSet(work->grpId, 1, sprId);
                    work->mode = 3;
                    HuSprScaleSet(work->grpId, 0, MGKACHI_PIC_SCALE_X, MGKACHI_PIC_SCALE_Y);
                    HuSprScaleSet(work->grpId, 1, MGKACHI_PIC_SCALE_X, MGKACHI_PIC_SCALE_Y);
                }
                break;
            case 3:
                if (HuTHPStartCheck()) {
                    HuSprAttrSet(work->grpId, 0, HUSPR_ATTR_DISPOFF);
                    work->mode = 4;
                }
                break;
        }
    } while (work->mode != 4);
    HuPrcEnd();
    while (TRUE) {
        HuPrcVSleep();
    }
}

/* Loads the picker pictures (the chosen minigame first), starts fn_1_FA2C and returns the sprite group. */
s16 fn_1_FC3C(HUPROCESS *parent, u8 mgNum, u8 *mgList, u8 mgIdx)
{
    MGKACHI_ROULETTE *work = &lbl_1_bss_2C8;
    s16 picNo[MGKACHI_PIC_MAX];
    s16 i;
    s16 no;
    void *dir;
    HUSPRID sprId;

    work->mgNum = mgNum;
    work->mgIdx = mgIdx;
    work->anim = HuMemDirectMallocNum(HEAP_SYSTEM, mgNum * sizeof(ANIMDATA *), HU_MEMNUM_OVL);
    no = mgIdx;
    for (i = 0; i < MGKACHI_PIC_MAX; i++) {
        picNo[i] = no;
        OSReport(lbl_1_data_2D8, i, picNo[i]);
        no++;
        if (no >= mgNum) {
            no = 0;
        }
    }
    for (i = 0; i < mgNum; i++) {
        work->mgList[i] = mgList[i];
    }
    dir = HuDataDVDDirOpen(0x320001, HU_MEMNUM_OVL);
    for (i = 0; i < MGKACHI_PIC_MAX; i++) {
        work->anim[i]
            = HuSprAnimRead(HuDataDVDDirFileRead(MgDataTbl[mgList[picNo[i]]].instPic[0][0], dir, HU_MEMNUM_OVL, HEAP_DATA));
        HuSprAnimLock(work->anim[i]);
    }
    HuDataDVDDirClose(dir);
    work->grpId = HuSprGrpCreate(10);
    sprId = HuSprCreate(work->anim[rand8() % MGKACHI_PIC_MAX], 200, 0);
    HuSprGrpMemberSet(work->grpId, 0, sprId);
    HuPrcChildCreate(fn_1_FA2C, 0x3000, 0x3000, 0, parent);
    work->time = 0;
    work->mode = 0;
    HuSprScaleSet(work->grpId, 0, MGKACHI_PIC_SCALE_X, MGKACHI_PIC_SCALE_Y);
    return work->grpId;
}

/* Stops the picker process and waits until the preview movie is closed. */
void fn_1_FE7C(void)
{
    fn_1_FEBC(4);
    HuTHPClose();
    while (HuTHPProcCheck()) {
        HuPrcVSleep();
        HuTHPClose();
    }
}

void fn_1_FEBC(s16 mode)
{
    MGKACHI_ROULETTE *work = &lbl_1_bss_2C8;

    work->mode = mode;
}

/* Sine ease out from start to end. */
f32 fn_1_FEDC(f32 start, f32 end, f32 time, f32 maxTime)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= maxTime) {
        return end;
    }
    return start + (end - start) * sin(M_PI * (90.0f / maxTime * time) / 180.0);
}

/* Half sine: from start to peak and back. Unused. */
f32 fn_1_FFC4(f32 start, f32 peak, f32 time, f32 maxTime)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= maxTime) {
        return start;
    }
    return start + (peak - start) * sin(M_PI * (180.0f / maxTime * time) / 180.0);
}

/* Cosine ease in from start to end. */
f32 fn_1_100A0(f32 start, f32 end, f32 time, f32 maxTime)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= maxTime) {
        return end;
    }
    return start + (end - start) * (1.0 - cos(M_PI * (90.0f / maxTime * time) / 180.0));
}

/* Opens a window. */
void fn_1_10198(s16 win)
{
    MGKACHI_WIN *work = &lbl_1_bss_2A0;

    if (win == 0) {
        HuWinDispOn(work->winId[win]);
    } else {
        HuWinExOpen(work->winId[win]);
    }
}

/* Closes a window. */
void fn_1_10200(s16 win)
{
    MGKACHI_WIN *work = &lbl_1_bss_2A0;

    if (win == 0) {
        HuWinDispOff(work->winId[win]);
    } else {
        HuWinExClose(work->winId[win]);
    }
}

/* Waits for the message of a window. */
void fn_1_10268(s16 win)
{
    MGKACHI_WIN *work = &lbl_1_bss_2A0;
    s16 i;

    if (work->comF == 1) {
        for (i = 0; i < 8; i++) {
            HuWinComKeyWait(PAD_BUTTON_A, PAD_BUTTON_A, PAD_BUTTON_A, PAD_BUTTON_A, 10);
        }
    }
    HuWinMesWait(work->winId[win]);
    HuWinComKeyReset();
}

/* Gets a choice in a window; cancel gives cancelChoice. */
s16 fn_1_102F0(s16 win, s16 cancelF, s16 cancelChoice)
{
    MGKACHI_WIN *work = &lbl_1_bss_2A0;
    s16 choice;
    s32 i;

    if (cancelF != 0) {
        HuWinAttrReset(work->winId[win], HUWIN_ATTR_NOCANCEL);
    } else {
        HuWinAttrSet(work->winId[win], HUWIN_ATTR_NOCANCEL);
    }
    if (work->comF == 1) {
        for (i = 0; i < 8; i++) {
            _HuWinComKeySet(PAD_BUTTON_A, PAD_BUTTON_A, PAD_BUTTON_A, PAD_BUTTON_A, 10);
        }
    }
    choice = HuWinChoiceGet(work->winId[win], -1);
    HuWinComKeyReset();
    if (choice == -1) {
        return cancelChoice;
    }
    return choice;
}

/* Sets the message of a window, its speed and alignment (0 center, 1 right, else left). */
void fn_1_103E4(s16 win, u32 mess, s16 speed, s16 align)
{
    MGKACHI_WIN *work = &lbl_1_bss_2A0;

    HuWinAttrReset(work->winId[win], HUWIN_ATTR_ALIGN_CENTER | HUWIN_ATTR_ALIGN_RIGHT);
    if (align == 0) {
        HuWinAttrSet(work->winId[win], HUWIN_ATTR_ALIGN_CENTER);
    } else if (align == 1) {
        HuWinAttrSet(work->winId[win], HUWIN_ATTR_ALIGN_RIGHT);
    }
    HuWinMesSet(work->winId[win], mess);
    HuWinMesSpeedSet(work->winId[win], speed);
}

/* Sets inserted message insertNo of a window. */
void fn_1_104B0(s16 win, u32 mess, s16 insertNo)
{
    MGKACHI_WIN *work = &lbl_1_bss_2A0;

    HuWinHomeClear(work->winId[win]);
    HuWinInsertMesSet(work->winId[win], mess, insertNo);
}

/* Sets which pads drive the windows: mode 0 or 1 all humans, 2 none, 3 only playerNo. */
void fn_1_10518(s16 mode, s16 playerNo)
{
    s16 i;
    s16 padMask = 0;
    MGKACHI_WIN *work = &lbl_1_bss_2A0;

    work->comF = 0;
    switch (mode) {
        case 0:
        case 1:
            for (i = 0; i < 4; i++) {
                if (GwPlayerConf[i].iscom == 0) {
                    padMask |= 1 << GwPlayerConf[i].padNo;
                }
            }
            if (padMask == 0) {
                work->comF = 1;
            }
            break;
        case 2:
            work->comF = 1;
            break;
        case 3:
            padMask = 1 << GwPlayerConf[playerNo].padNo;
            if (GwPlayerConf[playerNo].iscom == 1) {
                work->comF = 1;
            }
            break;
    }
    for (i = 0; i < 3; i++) {
        HuWinActivePadSet(work->winId[i], padMask);
    }
}

/* Creates the windows. */
void fn_1_10694(void)
{
    MGKACHI_WIN *work = &lbl_1_bss_2A0;
    s16 i;

    HuWinInit(0);
    work->winId[0] = HuWinExCreateFrame(16.0f, 345.0f, 544, 32, -1, 0);
    work->winId[1] = HuWinExCreateFrame(16.0f, 380.0f, 544, 64, -1, 7);
    work->winId[2] = HuWinExCreateFrame(80.0f, 380.0f, 544, 64, -1, 7);
    HuWinDispOff(work->winId[0]);
    HuWinDispOff(work->winId[1]);
    HuWinDispOff(work->winId[2]);
    HuWinAttrSet(work->winId[0], HUWIN_ATTR_UPAUSE);
    HuWinAttrSet(work->winId[1], HUWIN_ATTR_UPAUSE);
    HuWinAttrSet(work->winId[2], HUWIN_ATTR_UPAUSE);
    HuWinBGTPLvlSet(work->winId[0], 0.0f);
    work->curWin = -1;
    work->helpWin = -1;
    work->curMess = -1;
    work->helpMess = -1;
    for (i = 0; i < 4; i++) {
        work->insertMess[i] = -1;
    }
    fn_1_10518(0, 0);
}

/* Makes a talk window current: closes the open one and opens win. */
void fn_1_108B0(s16 win)
{
    MGKACHI_WIN *work = &lbl_1_bss_2A0;
    s16 i;

    if (work->curWin != -1 && work->curWin != win) {
        fn_1_10200(work->curWin);
    }
    if (work->curWin == -1 || work->curWin != win) {
        fn_1_10198(win);
        work->curWin = win;
        work->curMess = -1;
        for (i = 0; i < 4; i++) {
            work->insertMess[i] = -1;
        }
    }
}

/* Closes the current talk window. */
void fn_1_109D4(void)
{
    MGKACHI_WIN *work = &lbl_1_bss_2A0;
    s16 i;

    if (work->curWin != -1) {
        fn_1_10200(work->curWin);
    }
    work->curWin = -1;
    work->curMess = -1;
    for (i = 0; i < 4; i++) {
        work->insertMess[i] = -1;
    }
}

/* Waits for the message of the current talk window. */
void fn_1_10A9C(void)
{
    MGKACHI_WIN *work = &lbl_1_bss_2A0;

    if (work->curWin != -1) {
        fn_1_10268(work->curWin);
    }
}

/* Gets a choice in the current talk window. */
s16 fn_1_10B48(s16 cancelF, s16 cancelChoice)
{
    MGKACHI_WIN *work = &lbl_1_bss_2A0;

    if (work->curWin != -1) {
        return fn_1_102F0(work->curWin, cancelF, cancelChoice);
    }
    return 0;
}

/* The host says mess in talk window win, with a random talk motion. arg4 is unused; callers pass 1. */
void fn_1_10C4C(s16 win, s32 mess, s16 speed, s16 align, s16 arg4)
{
    MGKACHI_WIN *work = &lbl_1_bss_2A0;

    if (!lbl_1_bss_114.guideTalkF) {
        if ((u32)frandmod(2) != 0) {
            Hu3DMotionShiftSet(lbl_1_bss_114.guideMdl, lbl_1_bss_114.guideMtn[1], 0.0f, 8.0f, 0);
        } else {
            Hu3DMotionShiftSet(lbl_1_bss_114.guideMdl, lbl_1_bss_114.guideMtn[2], 0.0f, 8.0f, 0);
        }
        lbl_1_bss_114.guideTalkF = TRUE;
    }
    fn_1_108B0(win);
    if (work->curMess != mess) {
        fn_1_103E4(win, mess, speed, align);
        work->curMess = mess;
    }
}

/* Sets inserted message insertNo of talk window win. */
void fn_1_10ED4(s16 win, s32 mess, s16 insertNo)
{
    MGKACHI_WIN *work = &lbl_1_bss_2A0;

    fn_1_108B0(win);
    if (work->insertMess[insertNo] != mess) {
        fn_1_104B0(win, mess, insertNo);
        work->curMess = -1;
        work->insertMess[insertNo] = mess;
    }
}

/* Opens the help line and shows mess in it (align: 0 center, 1 right, else left). */
void fn_1_11068(s32 mess, s16 align)
{
    MGKACHI_WIN *work = &lbl_1_bss_2A0;

    if (work->helpWin == -1) {
        fn_1_10198(0);
        work->helpWin = 0;
        work->helpMess = -1;
    }
    if (work->helpMess != mess) {
        fn_1_103E4(0, mess, 0, align);
        work->helpMess = mess;
    }
}

/* Closes the help line. */
void fn_1_11140(void)
{
    MGKACHI_WIN *work = &lbl_1_bss_2A0;

    if (work->helpWin != -1) {
        fn_1_10200(work->helpWin);
    }
    work->helpWin = -1;
    work->helpMess = -1;
}
