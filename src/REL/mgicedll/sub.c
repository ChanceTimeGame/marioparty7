/* mgicedll: easing, model movement, message windows and the movie pop-up. */
#include "REL/mgicedll.h"

/* .bss, declared last address first. */
ICEWINCTRL lbl_1_bss_140C;
ICEMOVIECTRL lbl_1_bss_1380;

f32 fn_1_10F70(f32 f1, f32 f2, f32 f3, f32 f4)
{
    f32 u = 1.0f - f4;

    return f3 * (f4 * f4) + (f1 * (u * u) + 2.0f * (f2 * (u * f4)));
}

/* One step of a weighted average. */
f32 fn_1_10FB4(s16 a0, f32 f1, f32 f2)
{
    if (f1 == f2 || a0 <= 1) {
        return f2;
    }
    return (f2 + f1 * (a0 - 1)) / a0;
}

f32 fn_1_11024(f32 f1, f32 f2, f32 f3, f32 f4)
{
    if (f3 <= 0.0f) {
        return f1;
    }
    if (f3 >= f4) {
        return f2;
    }
    return f1 + (f3 / f4) * (f2 - f1);
}

f32 fn_1_11064(f32 f1, f32 f2, f32 f3, f32 f4)
{
    if (f3 <= 0.0f) {
        return f1;
    }
    if (f3 >= f4) {
        return f2;
    }
    return f1 + (f2 - f1) * sin(M_PI * (90.0f / f4 * f3) / 180.0);
}

f32 fn_1_11120(f32 f1, f32 f2, f32 f3, f32 f4)
{
    if (f3 <= 0.0f) {
        return f1;
    }
    if (f3 >= f4) {
        return f1;
    }
    return f1 + (f2 - f1) * sin(M_PI * (180.0f / f4 * f3) / 180.0);
}

f32 fn_1_111D8(f32 f1, f32 f2, f32 f3, f32 f4)
{
    if (f3 <= 0.0f) {
        return f1;
    }
    if (f3 >= f4) {
        return f2;
    }
    return f1 + (f2 - f1) * (1.0 - cos(M_PI * (90.0f / f4 * f3) / 180.0));
}

/* Shuffle: copies the first n s16 values into a scratch buffer, then fills p0 in order by drawing from the shrinking pool (swap-with-last). */
void fn_1_112A4(s16 *p0, s16 a1)
{
    s16 buf[128];
    s16 i;
    s16 j;

    for (i = 0; i < a1; i++) {
        buf[i] = p0[i];
    }
    for (i = 0; i < a1; i++) {
        j = rand8() % (a1 - i);
        p0[i] = buf[j];
        buf[j] = buf[a1 - 1 - i];
    }
}

/* Moves a model along a lerp from *from to *to over dur at time t, and turns it to face its motion. The heading is atan2 of the offset from the lerped point to the current position; rotY moves toward it by the shortest way and blends 9:1 with the old angle. */
void fn_1_113F4(HU3D_MODELID modelId, HuVecF *from, HuVecF *to, f32 t, f32 dur)
{
    HuVecF cur;
    HuVecF pos;
    HuVecF rot;
    HuVecF outRot;

    Hu3DModelPosGet(modelId, &cur);
    Hu3DModelRotGet(modelId, &rot);
    pos.x = fn_1_11024(from->x, to->x, t, dur);
    pos.y = fn_1_11024(from->y, to->y, t, dur);
    pos.z = fn_1_11024(from->z, to->z, t, dur);
    cur.x -= pos.x;
    cur.y -= pos.y;
    cur.z -= pos.z;
    outRot.y = -(180.0 * (atan2(cur.x, -cur.z) / M_PI));
    if (rot.y - outRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - outRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    outRot.x = rot.x;
    outRot.y = fn_1_10FB4(10, rot.y, outRot.y);
    outRot.z = rot.z;
    Hu3DModelPosSetV(modelId, &pos);
    Hu3DModelRotSetV(modelId, &outRot);
}

/* Moves a model along a quadratic Bezier (p1 start, p2 control, p3 end) over dur at time t, x and z only: y keeps its current height. The parameter is t / dur clamped to 0..1. Then turns it to face its motion like 113F4. */
void fn_1_11678(HU3D_MODELID modelId, HuVecF *p1, HuVecF *p2, HuVecF *p3, f32 t, f32 dur)
{
    HuVecF cur;
    HuVecF pos;
    HuVecF rot;
    HuVecF outRot;
    f32 u;

    Hu3DModelPosGet(modelId, &cur);
    Hu3DModelRotGet(modelId, &rot);
    u = fn_1_11024(0.0f, 1.0f, t, dur);
    pos.x = fn_1_10F70(p1->x, p2->x, p3->x, u);
    pos.y = cur.y;
    pos.z = fn_1_10F70(p1->z, p2->z, p3->z, u);
    cur.x -= pos.x;
    cur.z -= pos.z;
    outRot.y = -(180.0 * (atan2(cur.x, -cur.z) / M_PI));
    if (rot.y - outRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - outRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    outRot.x = rot.x;
    outRot.y = fn_1_10FB4(10, rot.y, outRot.y);
    outRot.z = rot.z;
    Hu3DModelPosSetV(modelId, &pos);
    Hu3DModelRotSetV(modelId, &outRot);
}

/* Turns a model toward heading angle: the y rotation wraps toward it by the shortest way and blends 9:1 with the old angle (the turn tail of 113F4). */
void fn_1_118DC(HU3D_MODELID modelId, f32 angle)
{
    HuVecF rot;
    HuVecF outRot;

    Hu3DModelRotGet(modelId, &rot);
    outRot.y = angle;
    if (rot.y - outRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - outRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    outRot.x = rot.x;
    outRot.y = fn_1_10FB4(10, rot.y, outRot.y);
    outRot.z = rot.z;
    Hu3DModelRotSetV(modelId, &outRot);
}

/* Aims a model: before duration it moves along start->end and turns to face the step, past duration it only holds rotY. */
void fn_1_119DC(HU3D_MODELID modelId, HuVecF *start, HuVecF *end, f32 time, f32 duration, f32 rotY)
{
    if (time <= duration) {
        fn_1_113F4(modelId, start, end, time, duration);
    } else {
        fn_1_118DC(modelId, rotY);
    }
}

/* Aims a model along the Bezier of fn_1_11678 until dur; past dur it only turns to angle (fn_1_118DC). */
void fn_1_11D48(HU3D_MODELID modelId, HuVecF *p1, HuVecF *p2, HuVecF *p3, f32 t, f32 dur, f32 angle)
{
    if (t <= dur) {
        fn_1_11678(modelId, p1, p2, p3, t, dur);
    } else {
        fn_1_118DC(modelId, angle);
    }
}

/* Opens window a0 (display on for the top box, else the open animation). */
void fn_1_12094(s16 a0)
{
    ICEWINCTRL *ctrl = &lbl_1_bss_140C;

    if (a0 == 0) {
        HuWinDispOn(ctrl->winId[a0]);
    } else {
        HuWinExOpen(ctrl->winId[a0]);
    }
}

/* Closes window a0 (display off for the top box, else the close animation). */
void fn_1_120E0(s16 a0)
{
    ICEWINCTRL *ctrl = &lbl_1_bss_140C;

    if (a0 == 0) {
        HuWinDispOff(ctrl->winId[a0]);
    } else {
        HuWinExClose(ctrl->winId[a0]);
    }
}

/* Waits for the message of window a0. When the flag at comKeyF is set (no human choice slot), it first waits eight COM key presses. Then it resets the key state. */
void fn_1_1212C(s32 a0)
{
    ICEWINCTRL *ctrl = &lbl_1_bss_140C;
    s16 i;

    if (ctrl->comKeyF == 1) {
        for (i = 0; i < 8; i++) {
            HuWinComKeyWait(0x100, 0x100, 0x100, 0x100, 30);
        }
    }
    HuWinMesWait(ctrl->winId[(s16)a0]);
    HuWinComKeyReset();
}

/* Opens or closes the choice attribute (0x10) of window a0 by the flag a1, then returns the choice made in it, or a2 when none was made (-1). */
s16 fn_1_121BC(s16 a0, s16 a1, s16 a2)
{
    ICEWINCTRL *ctrl = &lbl_1_bss_140C;
    s16 choice;

    if (a1 != 0) {
        HuWinAttrReset(ctrl->winId[a0], 0x10);
    } else {
        HuWinAttrSet(ctrl->winId[a0], 0x10);
    }
    choice = HuWinChoiceGet(ctrl->winId[a0], -1);
    if (choice == -1) {
        choice = a2;
    }
    return choice;
}

/* Sets the message a1 and the speed a2 of window a0. The window attributes are reset to 0x1800, then set to 0x800 (mode 0) or 0x1000 (mode 1). */
void fn_1_1225C(s16 a0, s32 a1, s16 a2, s16 a3)
{
    ICEWINCTRL *ctrl = &lbl_1_bss_140C;

    HuWinAttrReset(ctrl->winId[a0], 0x1800);
    if (a3 == 0) {
        HuWinAttrSet(ctrl->winId[a0], 0x800);
    } else if (a3 == 1) {
        HuWinAttrSet(ctrl->winId[a0], 0x1000);
    }
    HuWinMesSet(ctrl->winId[a0], a1);
    HuWinMesSpeedSet(ctrl->winId[a0], a2);
}

void fn_1_122F8(s16 a0, s32 a1, s16 a2)
{
    ICEWINCTRL *ctrl = &lbl_1_bss_140C;

    HuWinHomeClear(ctrl->winId[a0]);
    HuWinInsertMesSet(ctrl->winId[a0], a1, a2);
}

/* Sets the active pad mask of the three windows in bss_140C from the player setup. Case 0 and case 1 build the mask from GwPlayerConf; comKeyF is set to 1 when no slot fits. */
void fn_1_12364(s16 a0, s16 a1)
{
    s16 mask = 0;
    ICEWINCTRL *ctrl = &lbl_1_bss_140C;
    s16 i;

    ctrl->comKeyF = 0;
    switch (a0) {
    case 0:
        mask = 0xF;
        for (i = 0; i < 8; i++) {
            if (GwPlayerConf[i].iscom == 0) {
                break;
            }
        }
        if (i == 8) {
            ctrl->comKeyF = 1;
        }
        break;
    case 1:
        for (i = 0; i < 8; i++) {
            if (GwPlayerConf[i].iscom == 0) {
                mask |= 1 << GwPlayerConf[i].padNo;
            }
        }
        if (mask == 0) {
            ctrl->comKeyF = 1;
        }
        break;
    case 2:
        ctrl->comKeyF = 1;
        break;
    case 3:
        mask = 1 << GwPlayerConf[a1].padNo;
        if (GwPlayerConf[a1].iscom == 1) {
            ctrl->comKeyF = 1;
        }
        break;
    case 4:
        mask = a1;
        break;
    }
    for (i = 0; i < 3; i++) {
        HuWinActivePadSet(ctrl->winId[i], mask);
    }
}

void fn_1_124F4(s16 a0)
{
    ICEWINCTRL *ctrl = &lbl_1_bss_140C;
    s16 i;

    for (i = 0; i < 3; i++) {
        HuWinPriSet(ctrl->winId[i], a0);
    }
}

void fn_1_1255C(s16 a0, s16 a1, s16 a2, s16 a3, s16 a4)
{
    HUWIN *win = &winData[lbl_1_bss_140C.winId[a0]];

    if (a1 > 0) {
        win->mesRectX = a1;
    }
    if (a2 > 0) {
        win->mesRectY = a2;
    }
    if (a3 > 0) {
        win->mesRectW = a3;
    }
    if (a4 > 0) {
        win->mesRectH = a4;
    }
}

/* Window system setup: creates the three windows in bss_140C, sets their attributes and pad mask, marks slots 4 to 17 as unused (-1) and sets the priority of the windows when a0 is not negative. */
void fn_1_125C4(s16 a0)
{
    ICEWINCTRL *ctrl = &lbl_1_bss_140C;
    s16 i;

    HuWinInit(0);
    lbl_1_bss_140C.winId[0] = HuWinExCreateFrame(16.0f, 346.0f, 0x220, 0x20, -1, 0);
    lbl_1_bss_140C.winId[1] = HuWinExCreateFrame(16.0f, 380.0f, 0xA0, 0x40, -1, 7);
    lbl_1_bss_140C.winId[2] = HuWinExCreateFrame(103.0f, 380.0f, 0xA0, 0x40, -1, 7);
    HuWinDispOff(lbl_1_bss_140C.winId[0]);
    HuWinDispOff(lbl_1_bss_140C.winId[1]);
    HuWinDispOff(lbl_1_bss_140C.winId[2]);
    HuWinAttrSet(lbl_1_bss_140C.winId[0], 0x4000);
    HuWinAttrSet(lbl_1_bss_140C.winId[1], 0x4000);
    HuWinAttrSet(lbl_1_bss_140C.winId[2], 0x4000);
    HuWinBGTPLvlSet(lbl_1_bss_140C.winId[0], 0.0f);
    lbl_1_bss_140C.topNo = lbl_1_bss_140C.curNo = -1;
    lbl_1_bss_140C.topMes = lbl_1_bss_140C.curMes = -1;
    for (i = 0; i < 4; i++) {
        ctrl->insertMes[i] = -1;
    }
    fn_1_12364(3, 0);
    if (a0 >= 0) {
        fn_1_124F4(a0);
    }
}

/* Window 0 variant: opens it once and sets its message when a0 changes; a1 picks the attribute (0 or 1). */
void fn_1_12790(s32 a0, s16 a1)
{
    ICEWINCTRL *ctrl = &lbl_1_bss_140C;

    if (ctrl->topNo == -1) {
        fn_1_12094(0);
        ctrl->topNo = 0;
        ctrl->topMes = -1;
    }
    if (ctrl->topMes != a0) {
        fn_1_1225C(0, a0, 0, a1);
        ctrl->topMes = a0;
    }
}

void fn_1_1286C(void)
{
    ICEWINCTRL *ctrl = &lbl_1_bss_140C;

    if (ctrl->topNo != -1) {
        fn_1_120E0(ctrl->topNo);
    }
    ctrl->topNo = -1;
    ctrl->topMes = -1;
}

/* Makes window n (1 or 2) the current choice window: closes the previous current window unless it is n, opens n, and clears the message and the four insert slots. */
void fn_1_128D4(s16 a0)
{
    ICEWINCTRL *ctrl = &lbl_1_bss_140C;
    s16 i;

    if (a0 <= 0 || a0 >= 3) {
        return;
    }
    if (ctrl->curNo != -1 && ctrl->curNo != a0) {
        fn_1_120E0(ctrl->curNo);
    }
    if (ctrl->curNo != -1 && ctrl->curNo == a0) {
        return;
    }
    fn_1_12094(a0);
    ctrl->curNo = a0;
    ctrl->curMes = -1;
    for (i = 0; i < 4; i++) {
        ctrl->insertMes[i] = -1;
    }
}

/* Closes the current window (display off for window 0, else close) and clears the current-window slot and its message words. */
void fn_1_129C0(void)
{
    ICEWINCTRL *ctrl = &lbl_1_bss_140C;
    s16 i;

    if (ctrl->curNo != -1) {
        fn_1_120E0(ctrl->curNo);
    }
    ctrl->curNo = -1;
    ctrl->curMes = -1;
    for (i = 0; i < 4; i++) {
        ctrl->insertMes[i] = -1;
    }
}

/* Waits for the current window's message to finish; when the flag at comKeyF is set, first waits eight times for a key press. */
void fn_1_12A38(void)
{
    ICEWINCTRL *ctrl = &lbl_1_bss_140C;

    if (ctrl->curNo != -1) {
        fn_1_1212C(ctrl->curNo);
    }
}

/* Sets or resets attribute 0x10 on the current window (a0 == 0 sets it) and returns the choice, or a1 when no choice is made. Returns 0 when no window is open. */
s16 fn_1_12ACC(s16 a0, s16 a1)
{
    ICEWINCTRL *ctrl = &lbl_1_bss_140C;

    if (ctrl->curNo != -1) {
        return fn_1_121BC(ctrl->curNo, a0, a1);
    }
    return 0;
}

/* Opens window a0 (when it is not the current one, closing the previous one) and sets its message, speed and attribute. */
void fn_1_12B70(s16 a0, s32 a1, s16 a2, s16 a3)
{
    ICEWINCTRL *ctrl = &lbl_1_bss_140C;

    if (a0 <= 0 || a0 >= 3) {
        return;
    }
    fn_1_128D4(a0);
    if (ctrl->curMes != a1) {
        fn_1_1225C(a0, a1, a2, a3);
        ctrl->curMes = a1;
    }
}

/* Opens window a0 (closing the previous one), then inserts message a1 into the insert slot a2 when that slot changed. */
void fn_1_12CEC(s16 a0, s32 a1, s16 a2)
{
    ICEWINCTRL *ctrl = &lbl_1_bss_140C;

    if (a0 <= 0 || a0 >= 3) {
        return;
    }
    fn_1_128D4(a0);
    if (ctrl->insertMes[a2] != a1) {
        fn_1_122F8(a0, a1, a2);
        ctrl->curMes = -1;
        ctrl->insertMes[a2] = a1;
    }
}

/* Process (lbl_1_bss_1380 movie block): thpMode 1 cycles one sprite every four frames from anims[rand % 5]; mode 2
 * ends the cycle, kills member 0, shows anims[0] and starts the movie sprite (MgDataTbl[mgIdx[cur]] movie) in
 * member 1, then moves to 3; mode 3 waits for the movie to start and sets 4. The loop ends at 4 and the process
 * sleeps until it is killed. */
void fn_1_12E40(void)
{
    ICEMOVIECTRL *ctrl = &lbl_1_bss_1380;

    while (1) {
        HuPrcVSleep();
        switch (ctrl->thpMode) {
        case 0:
            break;
        case 1:
            ctrl->cycle++;
            if (ctrl->cycle > 3) {
                ctrl->cycle = 0;
                HuSprGrpMemberKill(ctrl->sprGrp, 0);
                HuSprGrpMemberSet(ctrl->sprGrp, 0, HuSprCreate(ctrl->anims[rand8() % 5], 0xC8, 0));
                HuSprScaleSet(ctrl->sprGrp, 0, 0.91f, 0.63f);
            }
            break;
        case 2:
            HuTHPClose();
            if (HuTHPProcCheck() == 0) {
                HuSprGrpMemberKill(ctrl->sprGrp, 0);
                HuSprGrpMemberSet(ctrl->sprGrp, 0, HuSprCreate(ctrl->anims[0], 0xC8, 0));
                HuSprGrpMemberSet(ctrl->sprGrp, 1, HuTHPSprCreateVol(MgDataTbl[ctrl->mgIdx[ctrl->cur]].movie[0][0], 1, 0x12C, 0.0f));
                ctrl->thpMode = 3;
                HuSprScaleSet(ctrl->sprGrp, 0, 0.91f, 0.63f);
                HuSprScaleSet(ctrl->sprGrp, 1, 0.91f, 0.63f);
            }
            break;
        case 3:
            if (HuTHPStartCheck()) {
                HuSprAttrSet(ctrl->sprGrp, 0, 4);
                ctrl->thpMode = 4;
            }
            break;
        }
        if (ctrl->thpMode == 4) {
            break;
        }
    }
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

/* Setup of the movie pop-up (fn_1_13040): stores the entry count and the current entry in lbl_1_bss_1380, allocates
 * the anims table, copies src into mgIdx, loads five animations for the entries from cur on (wrapping at count),
 * creates the sprite group with one sprite, starts fn_1_12E40 as a child of parent, sets the first scale and
 * returns the group id. */
HUSPR_GROUPID fn_1_13040(HUPROCESS *parent, u8 count, u8 *src, u8 cur)
{
    ICEMOVIECTRL *ctrl = &lbl_1_bss_1380;
    s16 idx[5];
    s16 i;
    s16 no;
    void *dir;

    ctrl->count = count;
    ctrl->cur = cur;
    ctrl->anims = HuMemDirectMallocNum(HEAP_HEAP, count * 4, HU_MEMNUM_OVL);
    no = cur;
    for (i = 0; i < 5; i++) {
        idx[i] = no;
        OSReport("# %d -> %d\n", i, idx[i]);
        no++;
        if (no >= count) {
            no = 0;
        }
    }
    for (i = 0; i < count; i++) {
        ctrl->mgIdx[i] = src[i];
    }
    dir = HuDataDVDDirOpen(0x320001, HU_MEMNUM_OVL);
    for (i = 0; i < 5; i++) {
        ctrl->anims[i] = HuSprAnimRead(HuDataDVDDirFileRead(MgDataTbl[src[idx[i]]].instPic[0][0], dir, HU_MEMNUM_OVL, HEAP_DATA));
        HuSprAnimLock(ctrl->anims[i]);
    }
    HuDataDVDDirClose(dir);
    ctrl->sprGrp = HuSprGrpCreate(10);
    HuSprGrpMemberSet(ctrl->sprGrp, 0, HuSprCreate(ctrl->anims[rand8() % 5], 0xC8, 0));
    HuPrcChildCreate(fn_1_12E40, 0x3000, 0x3000, 0, parent);
    ctrl->cycle = 0;
    ctrl->thpMode = 0;
    HuSprScaleSet(ctrl->sprGrp, 0, 0.91f, 0.63f);
    return ctrl->sprGrp;
}

void fn_1_1331C(void)
{
    fn_1_1335C(4);
    HuTHPClose();
    while (HuTHPProcCheck()) {
        HuPrcVSleep();
        HuTHPClose();
    }
}

void fn_1_1335C(s16 a0)
{
    lbl_1_bss_1380.thpMode = a0;
}

/* Movie pop-up driver (the other THP loop on lbl_1_bss_1380). Mode 2 counts cycle down, then closes the THP player and, once no THP process runs, adds the movie sprite as member 1 of sprGrp, sets mode 3 and scales both members. Mode 3 waits for the movie to start, sets member 0 to attr 4 and returns to mode 0. The loop ends at mode 4. */
void fn_1_1336C(void)
{
    ICEMOVIECTRL *ctrl = &lbl_1_bss_1380;

    while (1) {
        HuPrcVSleep();
        switch (ctrl->thpMode) {
        case 0:
            break;
        case 2:
            if (ctrl->cycle-- > 0) {
                continue;
            }
            ctrl->cycle = -1;
            HuTHPClose();
            if (HuTHPProcCheck() == 0) {
                HuSprGrpMemberSet(ctrl->sprGrp, 1, HuTHPSprCreateVol((char *)MgDataTbl[ctrl->cur].movie[0][0], 1, 0x51, 0.0f));
                ctrl->thpMode = 3;
                HuSprScaleSet(ctrl->sprGrp, 0, 0.91f, 0.71f);
                HuSprScaleSet(ctrl->sprGrp, 1, 0.91f, 0.71f);
            }
            break;
        case 3:
            if (HuTHPStartCheck()) {
                HuSprAttrSet(ctrl->sprGrp, 0, 4);
                ctrl->thpMode = 0;
            }
            break;
        }
        if (ctrl->thpMode == 4) {
            break;
        }
    }
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

/* Starts the movie pop-up driver: creates the sprite group (10) into lbl_1_bss_1380, sets cur to 0, allocates the two-entry anims table and clears it, sets thpMode to 0, and starts fn_1_1336C as a child of parent. Returns the group id. */
HUSPR_GROUPID fn_1_134AC(HUPROCESS *parent)
{
    ICEMOVIECTRL *ctrl;
    HUSPR_GROUPID grp;

    grp = HuSprGrpCreate(10);
    ctrl = &lbl_1_bss_1380;
    ctrl->sprGrp = grp;
    ctrl->cur = 0;
    ctrl->anims = HuMemDirectMallocNum(0, 8, 0x10000000);
    ctrl->anims[0] = NULL;
    ctrl->anims[1] = NULL;
    ctrl->thpMode = 0;
    HuPrcChildCreate(fn_1_1336C, 0x3000, 0x3000, 0, parent);
    return ctrl->sprGrp;
}

/* Selects movie pop-up entry a0 as the current one (cur). A changed entry kills member 0 and its old animation, loads the entry's animation (instPic[0][0]) into anims[0], and starts it as member 0 with a scale. Sets the cycle to 60 frames and thpMode to 2. */
void fn_1_13548(s32 a0)
{
    ICEMOVIECTRL *ctrl = &lbl_1_bss_1380;

    if ((s16)a0 == ctrl->cur) {
        return;
    }
    ctrl->cur = (u8)a0;
    if (ctrl->anims[0] != NULL) {
        HuSprGrpMemberKill(ctrl->sprGrp, 0);
        HuSprAnimKill(ctrl->anims[0]);
        ctrl->anims[0] = NULL;
    }
    ctrl->anims[0] = HuSprAnimRead(HuDataSelHeapReadNum(MgDataTbl[ctrl->cur].instPic[0][0], HU_MEMNUM_OVL, HEAP_DATA));
    HuSprAnimLock(ctrl->anims[0]);
    HuSprGrpMemberSet(ctrl->sprGrp, 0, HuSprCreate(ctrl->anims[0], 0x50, 0));
    HuSprScaleSet(ctrl->sprGrp, 0, 0.91f, 0.71f);
    ctrl->cycle = 60;
    ctrl->thpMode = 2;
}

void fn_1_13654(void)
{
    lbl_1_bss_1380.thpMode = 4;
    HuTHPClose();
    while (HuTHPProcCheck()) {
        HuPrcVSleep();
        HuTHPClose();
    }
}
