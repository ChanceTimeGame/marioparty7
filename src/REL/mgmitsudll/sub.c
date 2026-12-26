/* mgmitsudll: easing, model movement, message windows, minigame picker pictures and movie preview. */
#include "REL/mgmitsudll.h"

/* .bss, declared last address first. */
MITSU_WIN lbl_1_bss_5E4;
MITSU_ROULETTE lbl_1_bss_558;

/* Quadratic bezier through three control values. */
f32 fn_1_F138(f32 start, f32 control, f32 end, f32 t)
{
    f32 inv = 1.0f - t;

    return end * (t * t) + (start * (inv * inv) + 2.0f * (control * (inv * t)));
}

/* One easing step of cur to target: 1/frames of the way. */
f32 fn_1_F194(f32 cur, f32 target, s16 frames)
{
    if (cur == target || frames <= 1) {
        return target;
    }
    return (target + cur * (frames - 1)) / frames;
}

/* Linear from start to end. */
f32 fn_1_F21C(f32 start, f32 end, f32 time, f32 maxTime)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= maxTime) {
        return end;
    }
    return start + (time / maxTime) * (end - start);
}

/* Sine ease out from start to end. */
f32 fn_1_F260(f32 start, f32 end, f32 time, f32 maxTime)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= maxTime) {
        return end;
    }
    return start + (end - start) * sin(M_PI * (90.0f / maxTime * time) / 180.0);
}

/* Half sine: from start to peak and back. */
f32 fn_1_F348(f32 start, f32 peak, f32 time, f32 maxTime)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= maxTime) {
        return start;
    }
    return start + (peak - start) * sin(M_PI * (180.0f / maxTime * time) / 180.0);
}

/* Full sine around start. */
f32 fn_1_F424(f32 start, f32 peak, f32 time, f32 maxTime)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= maxTime) {
        return start;
    }
    return start + (peak - start) * sin(M_PI * (360.0f / maxTime * time) / 180.0);
}

/* Cosine ease in from start to end. */
f32 fn_1_F500(f32 start, f32 end, f32 time, f32 maxTime)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= maxTime) {
        return end;
    }
    return start + (end - start) * (1.0 - cos(M_PI * (90.0f / maxTime * time) / 180.0));
}

/* Shuffles a list of up to 132 entries. */
void fn_1_F5F8(s16 *list, s16 num)
{
    s16 copy[132];
    s16 i;
    s16 j;

    for (i = 0; i < num; i++) {
        copy[i] = list[i];
    }
    for (i = 0; i < num; i++) {
        j = rand8() % (num - i);
        list[i] = copy[j];
        copy[j] = copy[num - 1 - i];
    }
}

/* Moves a model on a line from start to end at its own height and turns it towards where it goes. */
void fn_1_F6F4(HU3D_MODELID modelId, HuVecF *start, HuVecF *end, f32 time, f32 maxTime)
{
    HuVecF pos;
    HuVecF newPos;
    HuVecF rot;
    HuVecF newRot;

    Hu3DModelPosGet(modelId, &pos);
    Hu3DModelRotGet(modelId, &rot);
    newPos.x = fn_1_F21C(start->x, end->x, time, maxTime);
    newPos.y = pos.y;
    newPos.z = fn_1_F21C(start->z, end->z, time, maxTime);
    pos.x -= newPos.x;
    pos.z -= newPos.z;
    newRot.y = -(180.0 * (atan2(pos.x, -pos.z) / M_PI));
    if (rot.y - newRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - newRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    newRot.x = rot.x;
    newRot.y = fn_1_F194(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelPosSetV(modelId, &newPos);
    Hu3DModelRotSetV(modelId, &newRot);
}

/* Bezier twin of fn_1_F6F4. */
void fn_1_F9E8(HU3D_MODELID modelId, HuVecF *start, HuVecF *control, HuVecF *end, f32 time, f32 maxTime)
{
    f32 t;
    HuVecF pos;
    HuVecF newPos;
    HuVecF rot;
    HuVecF newRot;

    Hu3DModelPosGet(modelId, &pos);
    Hu3DModelRotGet(modelId, &rot);
    t = fn_1_F21C(0.0f, 1.0f, time, maxTime);
    newPos.x = fn_1_F138(start->x, control->x, end->x, t);
    newPos.y = pos.y;
    newPos.z = fn_1_F138(start->z, control->z, end->z, t);
    pos.x -= newPos.x;
    pos.z -= newPos.z;
    newRot.y = -(180.0 * (atan2(pos.x, -pos.z) / M_PI));
    if (rot.y - newRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - newRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    newRot.x = rot.x;
    newRot.y = fn_1_F194(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelPosSetV(modelId, &newPos);
    Hu3DModelRotSetV(modelId, &newRot);
}

/* Turns a model towards rotY the shorter way, a tenth of the rest each frame. */
void fn_1_FDB4(HU3D_MODELID modelId, f32 rotY)
{
    HuVecF rot;
    HuVecF newRot;

    Hu3DModelRotGet(modelId, &rot);
    newRot.y = rotY;
    if (rot.y - newRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - newRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    newRot.x = rot.x;
    newRot.y = fn_1_F194(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelRotSetV(modelId, &newRot);
}

/* Walks a model from start to end (fn_1_F6F4), then turns it to rotY (fn_1_FDB4). */
void fn_1_FEF8(HU3D_MODELID modelId, HuVecF *start, HuVecF *end, f32 time, f32 maxTime, f32 rotY)
{
    if (time <= maxTime) {
        fn_1_F6F4(modelId, start, end, time, maxTime);
    } else {
        fn_1_FDB4(modelId, rotY);
    }
}

/* Bezier twin of fn_1_FEF8: fn_1_F9E8 until maxTime, then turns the model to rotY (fn_1_FDB4). */
void fn_1_10318(HU3D_MODELID modelId, HuVecF *start, HuVecF *control, HuVecF *end, f32 time, f32 maxTime, f32 rotY)
{
    if (time <= maxTime) {
        fn_1_F9E8(modelId, start, control, end, time, maxTime);
    } else {
        fn_1_FDB4(modelId, rotY);
    }
}

/* Opens a window. */
void fn_1_10820(s16 win)
{
    MITSU_WIN *work = &lbl_1_bss_5E4;

    if (win == 0) {
        HuWinDispOn(work->winId[win]);
    } else {
        HuWinExOpen(work->winId[win]);
    }
}

/* Closes a window. */
void fn_1_10888(s16 win)
{
    MITSU_WIN *work = &lbl_1_bss_5E4;

    if (win == 0) {
        HuWinDispOff(work->winId[win]);
    } else {
        HuWinExClose(work->winId[win]);
    }
}

/* Waits for the message of a window. */
void fn_1_108F0(s16 win)
{
    MITSU_WIN *work = &lbl_1_bss_5E4;
    s16 i;

    if (work->comF == 1) {
        for (i = 0; i < 8; i++) {
            HuWinComKeyWait(PAD_BUTTON_A, PAD_BUTTON_A, PAD_BUTTON_A, PAD_BUTTON_A, 30);
        }
    }
    HuWinMesWait(work->winId[win]);
    HuWinComKeyReset();
}

/* Gets a choice in a window; cancelF allows the cancel, which gives cancelChoice. */
s16 fn_1_10978(s16 win, s16 cancelF, s16 cancelChoice)
{
    MITSU_WIN *work = &lbl_1_bss_5E4;
    s16 choice;
    s16 i;

    if (cancelF != 0) {
        HuWinAttrReset(work->winId[win], HUWIN_ATTR_NOCANCEL);
    } else {
        HuWinAttrSet(work->winId[win], HUWIN_ATTR_NOCANCEL);
    }
    if (work->comF == 1) {
        for (i = 0; i < 8; i++) {
            _HuWinComKeySet(PAD_BUTTON_A, PAD_BUTTON_A, PAD_BUTTON_A, PAD_BUTTON_A, 30);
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
void fn_1_10A70(s16 win, u32 mess, s16 speed, s16 align)
{
    MITSU_WIN *work = &lbl_1_bss_5E4;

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
void fn_1_10B3C(s16 win, u32 mess, s16 insertNo)
{
    MITSU_WIN *work = &lbl_1_bss_5E4;

    HuWinHomeClear(work->winId[win]);
    HuWinInsertMesSet(work->winId[win], mess, insertNo);
}

/* Chooses the pads that drive the windows: mode 0 all pads, 1 those of all humans, 2 none, 3 the one of playerNo. comF is set
 * when no human can answer. */
void fn_1_10BA4(s16 mode, s16 playerNo)
{
    s16 mask = 0;
    MITSU_WIN *work = &lbl_1_bss_5E4;
    s16 i;

    work->comF = 0;
    switch (mode) {
        case 0:
            mask = 0xF;
            for (i = 0; i < MITSU_PLAYER_MAX; i++) {
                if (GwPlayerConf[i].iscom == 0) {
                    break;
                }
            }
            if (i == MITSU_PLAYER_MAX) {
                work->comF = 1;
            }
            break;
        case 1:
            for (i = 0; i < MITSU_PLAYER_MAX; i++) {
                if (GwPlayerConf[i].iscom == 0) {
                    mask |= 1 << GwPlayerConf[i].padNo;
                }
            }
            if (mask == 0) {
                work->comF = 1;
            }
            break;
        case 2:
            work->comF = 1;
            break;
        case 3:
            mask = 1 << GwPlayerConf[playerNo].padNo;
            if (GwPlayerConf[playerNo].iscom == 1) {
                work->comF = 1;
            }
            break;
    }
    for (i = 0; i < 3; i++) {
        HuWinActivePadSet(work->winId[i], mask);
    }
}

/* Sets the draw priority of the windows. */
void fn_1_10D78(s16 prio)
{
    MITSU_WIN *work = &lbl_1_bss_5E4;
    s16 i;

    for (i = 0; i < 3; i++) {
        HuWinPriSet(work->winId[i], prio);
    }
}

/* Changes the text area of a window; values of 0 or less keep the old one. */
void fn_1_10DDC(s16 win, s16 x, s16 y, s16 w, s16 h)
{
    HUWIN *winP = &winData[lbl_1_bss_5E4.winId[win]];

    if (x > 0) {
        winP->mesRectX = x;
    }
    if (y > 0) {
        winP->mesRectY = y;
    }
    if (w > 0) {
        winP->mesRectW = w;
    }
    if (h > 0) {
        winP->mesRectH = h;
    }
}

/* Creates the windows, all hidden; prio below 0 keeps the default draw priority. */
void fn_1_10E58(s16 prio)
{
    MITSU_WIN *work = &lbl_1_bss_5E4;
    s16 i;

    HuWinInit(0);
    work->winId[0] = HuWinExCreateFrame(16.0f, 346.0f, 544, 32, -1, 0);
    work->winId[1] = HuWinExCreateFrame(16.0f, 380.0f, 160, 64, -1, 7);
    work->winId[2] = HuWinExCreateFrame(103.0f, 380.0f, 160, 64, -1, 7);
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
    fn_1_10BA4(3, 0);
    if (prio >= 0) {
        fn_1_10D78(prio);
    }
}

/* Opens the help line and shows mess in it (align: 0 center, 1 right, else left). */
void fn_1_11010(s32 mess, s16 align)
{
    MITSU_WIN *work = &lbl_1_bss_5E4;

    if (work->helpWin == -1) {
        fn_1_10820(0);
        work->helpWin = 0;
        work->helpMess = -1;
    }
    if (work->helpMess != mess) {
        fn_1_10A70(0, mess, 0, align);
        work->helpMess = mess;
    }
}

/* Closes the help line. */
void fn_1_110E8(void)
{
    MITSU_WIN *work = &lbl_1_bss_5E4;

    if (work->helpWin != -1) {
        fn_1_10888(work->helpWin);
    }
    work->helpWin = -1;
    work->helpMess = -1;
}

/* Makes talk window win (1 or 2) the current one: closes the previous one and opens this one. */
void fn_1_1117C(s16 win)
{
    MITSU_WIN *work = &lbl_1_bss_5E4;
    s16 i;

    if (win <= 0 || win >= 3) {
        return;
    }
    if (work->curWin != -1 && work->curWin != win) {
        fn_1_10888(work->curWin);
    }
    if (work->curWin == -1 || work->curWin != win) {
        fn_1_10820(win);
        work->curWin = win;
        work->curMess = -1;
        for (i = 0; i < 4; i++) {
            work->insertMess[i] = -1;
        }
    }
}

/* Closes the current talk window. */
void fn_1_112BC(void)
{
    MITSU_WIN *work = &lbl_1_bss_5E4;
    s16 i;

    if (work->curWin != -1) {
        fn_1_10888(work->curWin);
    }
    work->curWin = -1;
    work->curMess = -1;
    for (i = 0; i < 4; i++) {
        work->insertMess[i] = -1;
    }
}

/* Waits for the message of the current talk window. */
void fn_1_11384(void)
{
    MITSU_WIN *work = &lbl_1_bss_5E4;

    if (work->curWin != -1) {
        fn_1_108F0(work->curWin);
    }
}

/* Gets a choice in the current talk window; cancelChoice is returned on cancel, which cancelF allows. */
s16 fn_1_11430(s16 cancelF, s16 cancelChoice)
{
    MITSU_WIN *work = &lbl_1_bss_5E4;

    if (work->curWin != -1) {
        return fn_1_10978(work->curWin, cancelF, cancelChoice);
    }
    return 0;
}

/* Shows a message in talk window 1 or 2, which it opens first when it is not the current one. */
void fn_1_11538(s16 win, s32 mess, s16 speed, s16 align)
{
    MITSU_WIN *work = &lbl_1_bss_5E4;

    if (win <= 0 || win >= 3) {
        return;
    }
    fn_1_1117C(win);
    if (work->curMess != mess) {
        fn_1_10A70(win, mess, speed, align);
        work->curMess = mess;
    }
}

/* Sets inserted message insertNo of talk window 1 or 2, which it opens first when it is not the current one. */
void fn_1_1173C(s16 win, s32 mess, s16 insertNo)
{
    MITSU_WIN *work = &lbl_1_bss_5E4;

    if (win <= 0 || win >= 3) {
        return;
    }
    fn_1_1117C(win);
    if (work->insertMess[insertNo] != mess) {
        fn_1_10B3C(win, mess, insertNo);
        work->curMess = -1;
        work->insertMess[insertNo] = mess;
    }
}

/* Picker process: shuffles the pictures, then opens the movie of the chosen minigame. */
void fn_1_11904(void)
{
    MITSU_ROULETTE *work = &lbl_1_bss_558;
    HUSPRID sprId;

    do {
        HuPrcVSleep();
        switch (work->mode) {
            case MITSU_ROULETTE_WAIT:
                break;
            case MITSU_ROULETTE_SHUFFLE:
                if (++work->time > 3) {
                    work->time = 0;
                    HuSprGrpMemberKill(work->grpId, 0);
                    sprId = HuSprCreate(work->anim[rand8() % MITSU_PIC_MAX], 200, 0);
                    HuSprGrpMemberSet(work->grpId, 0, sprId);
                    HuSprScaleSet(work->grpId, 0, MITSU_PIC_SCALE_X, MITSU_PIC_SCALE_Y);
                }
                break;
            case MITSU_ROULETTE_OPEN:
                HuTHPClose();
                if (!HuTHPProcCheck()) {
                    HuSprGrpMemberKill(work->grpId, 0);
                    /* anim[0] is the picture of mgList[mgIdx], see fn_1_11B14 */
                    sprId = HuSprCreate(work->anim[0], 200, 0);
                    HuSprGrpMemberSet(work->grpId, 0, sprId);
                    sprId = HuTHPSprCreateVol(MgDataTbl[work->mgList[work->mgIdx]].movie[0][0], 1, 300, 0.0f);
                    HuSprGrpMemberSet(work->grpId, 1, sprId);
                    work->mode = MITSU_ROULETTE_LOAD;
                    HuSprScaleSet(work->grpId, 0, MITSU_PIC_SCALE_X, MITSU_PIC_SCALE_Y);
                    HuSprScaleSet(work->grpId, 1, MITSU_PIC_SCALE_X, MITSU_PIC_SCALE_Y);
                }
                break;
            case MITSU_ROULETTE_LOAD:
                if (HuTHPStartCheck()) {
                    HuSprAttrSet(work->grpId, 0, HUSPR_ATTR_DISPOFF);
                    work->mode = MITSU_ROULETTE_END;
                }
                break;
        }
    } while (work->mode != MITSU_ROULETTE_END);
    HuPrcEnd();
    while (TRUE) {
        HuPrcVSleep();
    }
}

/* Loads the picker pictures (the chosen minigame first), starts fn_1_11904 and returns the sprite group. */
s16 fn_1_11B14(HUPROCESS *parent, u8 mgNum, u8 *mgList, u8 mgIdx)
{
    MITSU_ROULETTE *work = &lbl_1_bss_558;
    s16 picNo[MITSU_PIC_MAX];
    s16 i;
    s16 no;
    void *dir;
    HUSPRID sprId;

    work->mgNum = mgNum;
    work->mgIdx = mgIdx;
    work->anim = HuMemDirectMallocNum(HEAP_SYSTEM, mgNum * sizeof(ANIMDATA *), HU_MEMNUM_OVL);
    no = mgIdx;
    for (i = 0; i < MITSU_PIC_MAX; i++) {
        picNo[i] = no;
        OSReport("# %d -> %d\n", i, picNo[i]);
        no++;
        if (no >= mgNum) {
            no = 0;
        }
    }
    for (i = 0; i < mgNum; i++) {
        work->mgList[i] = mgList[i];
    }
    dir = HuDataDVDDirOpen(0x320001, HU_MEMNUM_OVL);
    for (i = 0; i < MITSU_PIC_MAX; i++) {
        work->anim[i]
            = HuSprAnimRead(HuDataDVDDirFileRead(MgDataTbl[mgList[picNo[i]]].instPic[0][0], dir, HU_MEMNUM_OVL, HEAP_DATA));
        HuSprAnimLock(work->anim[i]);
    }
    HuDataDVDDirClose(dir);
    work->grpId = HuSprGrpCreate(10);
    sprId = HuSprCreate(work->anim[rand8() % MITSU_PIC_MAX], 200, 0);
    HuSprGrpMemberSet(work->grpId, 0, sprId);
    HuPrcChildCreate(fn_1_11904, 0x3000, 0x3000, 0, parent);
    work->time = 0;
    work->mode = MITSU_ROULETTE_WAIT;
    HuSprScaleSet(work->grpId, 0, MITSU_PIC_SCALE_X, MITSU_PIC_SCALE_Y);
    return work->grpId;
}

/* Stops the picker process and waits until the preview movie is closed. */
void fn_1_11D54(void)
{
    fn_1_11D94(MITSU_ROULETTE_END);
    HuTHPClose();
    while (HuTHPProcCheck()) {
        HuPrcVSleep();
        HuTHPClose();
    }
}

/* Sets the picker mode. */
void fn_1_11D94(s16 mode)
{
    MITSU_ROULETTE *work = &lbl_1_bss_558;

    work->mode = mode;
}

/* Single preview process: once the wait set by fn_1_11F98 is over, opens the movie of the minigame and hides the picture when
 * it starts. Unused. */
void fn_1_11DB4(void)
{
    MITSU_ROULETTE *work = &lbl_1_bss_558;
    HUSPRID sprId;

    while (TRUE) {
        HuPrcVSleep();
        switch (work->mode) {
            case MITSU_ROULETTE_WAIT:
                break;
            case MITSU_ROULETTE_OPEN:
                if (work->time-- > 0) {
                    continue;
                }
                work->time = -1;
                HuTHPClose();
                if (!HuTHPProcCheck()) {
                    sprId = HuTHPSprCreateVol(MgDataTbl[work->mgIdx].movie[0][0], 1, 81, 0.0f);
                    HuSprGrpMemberSet(work->grpId, 1, sprId);
                    work->mode = MITSU_ROULETTE_LOAD;
                    HuSprScaleSet(work->grpId, 0, MITSU_PIC_SCALE_X, MITSU_PREVIEW_SCALE_Y);
                    HuSprScaleSet(work->grpId, 1, MITSU_PIC_SCALE_X, MITSU_PREVIEW_SCALE_Y);
                }
                break;
            case MITSU_ROULETTE_LOAD:
                if (HuTHPStartCheck()) {
                    HuSprAttrSet(work->grpId, 0, HUSPR_ATTR_DISPOFF);
                    work->mode = MITSU_ROULETTE_WAIT;
                }
                break;
        }
        if (work->mode == MITSU_ROULETTE_END) {
            break;
        }
    }
    HuPrcEnd();
    while (TRUE) {
        HuPrcVSleep();
    }
}

/* Starts the single preview process with no picture and returns its sprite group. Unused. */
s16 fn_1_11F00(HUPROCESS *parent)
{
    MITSU_ROULETTE *work = &lbl_1_bss_558;

    work->grpId = HuSprGrpCreate(10);
    work->mgIdx = 0;
    work->anim = HuMemDirectMallocNum(HEAP_SYSTEM, 2 * sizeof(ANIMDATA *), HU_MEMNUM_OVL);
    work->anim[0] = NULL;
    work->anim[1] = NULL;
    work->mode = MITSU_ROULETTE_WAIT;
    HuPrcChildCreate(fn_1_11DB4, 0x3000, 0x3000, 0, parent);
    return work->grpId;
}

/* Changes the minigame of the single preview (row of MgDataTbl): its picture now, its movie after 60 frames. Unused. */
void fn_1_11F98(s16 mgNo)
{
    MITSU_ROULETTE *work = &lbl_1_bss_558;
    HUSPRID sprId;

    if (mgNo != work->mgIdx) {
        work->mgIdx = mgNo;
        if (work->anim[0]) {
            HuSprGrpMemberKill(work->grpId, 0);
            HuSprAnimKill(work->anim[0]);
            work->anim[0] = NULL;
        }
        work->anim[0] = HuSprAnimRead(HuDataSelHeapReadNum(MgDataTbl[work->mgIdx].instPic[0][0], HU_MEMNUM_OVL, HEAP_DATA));
        HuSprAnimLock(work->anim[0]);
        sprId = HuSprCreate(work->anim[0], 80, 0);
        HuSprGrpMemberSet(work->grpId, 0, sprId);
        HuSprScaleSet(work->grpId, 0, MITSU_PIC_SCALE_X, MITSU_PREVIEW_SCALE_Y);
        work->time = 60;
        work->mode = MITSU_ROULETTE_OPEN;
    }
}

/* Stops the single preview process (fn_1_11DB4) and waits until its movie is closed. Unused. */
void fn_1_120BC(void)
{
    MITSU_ROULETTE *work = &lbl_1_bss_558;

    work->mode = MITSU_ROULETTE_END;
    HuTHPClose();
    while (HuTHPProcCheck()) {
        HuPrcVSleep();
        HuTHPClose();
    }
}
