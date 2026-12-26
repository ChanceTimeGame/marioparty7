/* mdoption7dll: easing and model movement, message windows (sub.c of mdmini7dll without its particles). */
#include "dolphin.h"
#include "dolphin/math.h" /* no _half/_three of sqrtf: main.c has them */
#include "REL/mdoption7dll.h"

OPTION_WINWORK OptionMesWin;

/* Quadratic Bezier blend of p0, p1, p2 at t. */
f32 OptionBezier(f32 p0, f32 p1, f32 p2, f32 t)
{
    f32 u;

    u = 1.0f - t;
    return (p2 * (t * t)) + ((p0 * (u * u)) + (2.0f * (p1 * (u * t))));
}

/* One step of an ease from value to target over num frames. */
f32 OptionAverage(f32 value, f32 target, s16 num)
{
    if (value == target || num <= 1) {
        return target;
    }
    return (target + (value * (f32)(num - 1))) / (f32)num;
}

/* Linear from start to end over duration, clamped. */
f32 OptionLerp(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (time / duration) * (end - start);
}

/* Quarter sine: fast start, slow end. */
f32 OptionEaseOut(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (end - start) * sin(M_PI * (90.0f / duration * time) / 180.0);
}

/* From start to end and back (half a sine wave). */
f32 OptionEaseWave(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return start;
    }
    return start + (end - start) * sin(M_PI * (180.0f / duration * time) / 180.0);
}

/* One full sine wave around start. */
f32 OptionEaseTurn(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return start;
    }
    return start + (end - start) * sin(M_PI * (360.0f / duration * time) / 180.0);
}

/* Quarter cosine: slow start, fast end. */
f32 OptionEaseIn(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (end - start) * (1.0 - cos(M_PI * (90.0f / duration * time) / 180.0));
}

/* Shuffles num values. */
void OptionShuffle(s16 *list, s16 num)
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

/* Moves a model along the line start to end; it turns to face its way. */
void OptionModelMoveLine(HU3D_MODELID model, HuVecF *start, HuVecF *end, float time, float duration)
{
    HuVecF pos;
    HuVecF newPos;
    HuVecF rot;
    HuVecF newRot;

    Hu3DModelPosGet(model, &pos);
    Hu3DModelRotGet(model, &rot);
    newPos.x = OptionLerp(start->x, end->x, time, duration);
    newPos.y = pos.y;
    newPos.z = OptionLerp(start->z, end->z, time, duration);
    pos.x -= newPos.x;
    pos.z -= newPos.z;
    newRot.y = -(180.0 * (atan2(pos.x, -pos.z) / M_PI));
    if (rot.y - newRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - newRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    newRot.x = rot.x;
    newRot.y = OptionAverage(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelPosSetV(model, &newPos);
    Hu3DModelRotSetV(model, &newRot);
}

/* The same along a Bezier curve. */
void OptionModelMoveCurve(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, float time, float duration)
{
    HuVecF pos;
    HuVecF newPos;
    HuVecF rot;
    HuVecF newRot;
    float t;

    Hu3DModelPosGet(model, &pos);
    Hu3DModelRotGet(model, &rot);
    t = OptionLerp(0.0f, 1.0f, time, duration);
    newPos.x = OptionBezier(start->x, control->x, end->x, t);
    newPos.y = pos.y;
    newPos.z = OptionBezier(start->z, control->z, end->z, t);
    pos.x -= newPos.x;
    pos.z -= newPos.z;
    newRot.y = -(180.0 * (atan2(pos.x, -pos.z) / M_PI));
    if (rot.y - newRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - newRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    newRot.x = rot.x;
    newRot.y = OptionAverage(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelPosSetV(model, &newPos);
    Hu3DModelRotSetV(model, &newRot);
}

/* Turns a model towards rotY, the short way round. */
void OptionModelTurn(HU3D_MODELID model, float rotY)
{
    HuVecF rot;
    HuVecF newRot;

    Hu3DModelRotGet(model, &rot);
    newRot.y = rotY;
    if (rot.y - newRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - newRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    newRot.x = rot.x;
    newRot.y = OptionAverage(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelRotSetV(model, &newRot);
}

/* Walks a model from start to end over duration, turning it to face its heading; afterwards settles it to rotY. */
void OptionModelMoveLineTurn(HU3D_MODELID model, HuVecF *start, HuVecF *end, float time, float duration, float rotY)
{
    if (time <= duration) {
        OptionModelMoveLine(model, start, end, time, duration);
    } else {
        OptionModelTurn(model, rotY);
    }
}

/* Bezier twin of OptionModelMoveLineTurn: moves along the bezier while time <= duration, then settles at rotY. */
void OptionModelMoveCurveTurn(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, float time, float duration, float rotY)
{
    if (time <= duration) {
        OptionModelMoveCurve(model, start, control, end, time, duration);
    } else {
        OptionModelTurn(model, rotY);
    }
}

/* Window 0 is shown at once, 1 and 2 open with their animation. */
void OptionWinOpen(s16 win)
{
    HUWINID *ids = OptionMesWin.ids;

    if (win == 0) {
        HuWinDispOn(ids[win]);
    } else {
        HuWinExOpen(ids[win]);
    }
}

void OptionWinClose(s16 win)
{
    HUWINID *ids = OptionMesWin.ids;

    if (win == 0) {
        HuWinDispOff(ids[win]);
    } else {
        HuWinExClose(ids[win]);
    }
}

/* Waits for the window message to end (with no human player it feeds eight COM keys first). */
void OptionWinMesWait(s16 win)
{
    OPTION_WINWORK *work = &OptionMesWin;
    s16 i;

    if (work->padFlag == 1) {
        for (i = 0; i < 8; i++) {
            HuWinComKeyWait(0x100, 0x100, 0x100, 0x100, 30);
        }
    }
    HuWinMesWait(work->ids[win]);
    HuWinComKeyReset();
}

/* Lets the player choose in window win; cancelF 0 forbids B. Returns dflt after a cancel. */
s16 OptionWinChoiceGet(s16 win, s16 cancelF, s16 dflt)
{
    OPTION_WINWORK *work = &OptionMesWin;
    s16 choice;

    if (cancelF != 0) {
        HuWinAttrReset(work->ids[win], HUWIN_ATTR_NOCANCEL);
    } else {
        HuWinAttrSet(work->ids[win], HUWIN_ATTR_NOCANCEL);
    }
    choice = HuWinChoiceGet(work->ids[win], -1);
    if (choice == -1) {
        return dflt;
    }
    return choice;
}

/* Sets a message; align 0 centers, 1 right-aligns, -1 neither. */
void OptionWinMesSet(s16 win, u32 mess, s16 speed, s16 align)
{
    OPTION_WINWORK *work = &OptionMesWin;

    HuWinAttrReset(work->ids[win], HUWIN_ATTR_ALIGN_CENTER | HUWIN_ATTR_ALIGN_RIGHT);
    if (align == 0) {
        HuWinAttrSet(work->ids[win], HUWIN_ATTR_ALIGN_CENTER);
    } else if (align == 1) {
        HuWinAttrSet(work->ids[win], HUWIN_ATTR_ALIGN_RIGHT);
    }
    HuWinMesSet(work->ids[win], mess);
    HuWinMesSpeedSet(work->ids[win], speed);
}

/* Sets the text that message mess puts in place insert. */
void OptionWinInsertMesSet(s16 win, u32 mess, s16 insert)
{
    HUWINID *ids = OptionMesWin.ids;

    HuWinHomeClear(ids[win]);
    HuWinInsertMesSet(ids[win], mess, insert);
}

/* Pads that move the windows on. Mode 0: all; 1: the human players; 2: none; 3: pad only. */
void OptionWinPadSet(s16 mode, s16 pad)
{
    OPTION_WINWORK *work;
    s16 mask;
    s16 i;

    mask = 0;
    work = &OptionMesWin;
    work->padFlag = 0;
    switch (mode) {
        case 0:
            mask = 0xF;
            for (i = 0; i < 4; i++) {
                if (GwPlayerConf[i].iscom == 0) {
                    break;
                }
            }
            if (i == 4) {
                work->padFlag = 1;
            }
            break;
        case 1:
            for (i = 0; i < 4; i++) {
                if (GwPlayerConf[i].iscom == 0) {
                    mask |= 1 << GwPlayerConf[i].padNo;
                }
            }
            if (mask == 0) {
                work->padFlag = 1;
            }
            break;
        case 2:
            work->padFlag = 1;
            break;
        case 3:
            mask = 1 << pad;
            break;
    }
    for (i = 0; i < 3; i++) {
        HuWinActivePadSet(work->ids[i], mask);
    }
}

void OptionWinPriSet(s16 prio)
{
    HUWINID *ids = OptionMesWin.ids;
    s16 i;

    for (i = 0; i < 3; i++) {
        HuWinPriSet(ids[i], prio);
    }
}

/* Text area of window win; 0 keeps a value. */
void OptionWinMesRectSet(s16 win, s16 x, s16 y, s16 w, s16 h)
{
    HUWIN *winP;

    winP = &winData[OptionMesWin.ids[win]];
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

/* Creates the three windows, hidden, for pad 0. */
void OptionMesWinInit(s16 prio)
{
    OPTION_WINWORK *work = &OptionMesWin;
    s16 i;

    HuWinInit(0);
    work->ids[0] = HuWinExCreateFrame(16.0f, 346.0f, 0x220, 0x20, -1, 0);
    work->ids[1] = HuWinExCreateFrame(16.0f, 380.0f, 0xA0, 0x40, -1, 7);
    work->ids[2] = HuWinExCreateFrame(103.0f, 380.0f, 0xA0, 0x40, -1, 7);
    HuWinDispOff(work->ids[0]);
    HuWinDispOff(work->ids[1]);
    HuWinDispOff(work->ids[2]);
    HuWinAttrSet(work->ids[0], HUWIN_ATTR_UPAUSE);
    HuWinAttrSet(work->ids[1], HUWIN_ATTR_UPAUSE);
    HuWinAttrSet(work->ids[2], HUWIN_ATTR_UPAUSE);
    HuWinBGTPLvlSet(work->ids[0], 0.0f);
    work->curWin = -1;
    work->msgWin = -1;
    work->curMess = -1;
    work->msgMess = -1;
    for (i = 0; i < 4; i++) {
        work->unk14[i] = -1;
    }
    OptionWinPadSet(3, 0);
    if (prio >= 0) {
        OptionWinPriSet(prio);
    }
}

/* Opens the message window (window 0) once and sets its text; align 0 centers, 1 right-aligns. */
void OptionHelpWinSet(u32 mess, s16 align)
{
    OPTION_WINWORK *work = &OptionMesWin;

    if (work->msgWin == -1) {
        OptionWinOpen(0);
        work->msgWin = 0;
        work->msgMess = -1;
    }
    if (work->msgMess != mess) {
        OptionWinMesSet(0, mess, 0, align);
        work->msgMess = mess;
    }
}

/* Closes the message window opened by OptionHelpWinSet. */
void OptionHelpWinClose(void)
{
    OPTION_WINWORK *work = &OptionMesWin;

    if (work->msgWin != -1) {
        OptionWinClose(work->msgWin);
    }
    work->msgWin = -1;
    work->msgMess = -1;
}

/* Makes window `win` (1 or 2) the current one: closes the previous one, opens this one. */
void OptionMesWinChange(s16 win)
{
    OPTION_WINWORK *work = &OptionMesWin;
    s16 i;

    if (win <= 0 || win >= 3) {
        return;
    }
    if (work->curWin != -1 && work->curWin != win) {
        OptionWinClose(work->curWin);
    }
    if (work->curWin == -1 || work->curWin != win) {
        OptionWinOpen(win);
        work->curWin = win;
        work->curMess = -1;
        for (i = 0; i < 4; i++) {
            work->unk14[i] = -1;
        }
    }
}

/* Closes the window opened by OptionMesShow and resets its state. */
void OptionMesWinClose(void)
{
    OPTION_WINWORK *work = &OptionMesWin;
    s16 i;

    if (work->curWin != -1) {
        OptionWinClose(work->curWin);
    }
    work->curWin = -1;
    work->curMess = -1;
    for (i = 0; i < 4; i++) {
        work->unk14[i] = -1;
    }
}

/* Waits for the current window's message; with no human player it also feeds eight COM keys. */
void OptionMesKeyWait(void)
{
    OPTION_WINWORK *work = &OptionMesWin;

    if (work->curWin != -1) {
        OptionWinMesWait(work->curWin);
    }
}

/* Choice in the current window; cancelF 0 forbids B. Returns dflt after a cancel, 0 when no window is open. */
s16 OptionMesChoiceGet(s16 cancelF, s16 dflt)
{
    OPTION_WINWORK *work = &OptionMesWin;

    if (work->curWin != -1) {
        return OptionWinChoiceGet(work->curWin, cancelF, dflt);
    }
    return 0;
}

/* Opens window `win` (1 or 2) if it is not the current one, then sets message `mess` once. */
void OptionMesShow(s16 win, u32 mess, s16 speed, s16 align)
{
    OPTION_WINWORK *work = &OptionMesWin;

    if (win <= 0 || win >= 3) {
        return;
    }
    OptionMesWinChange(win);
    if (work->curMess != mess) {
        OptionWinMesSet(win, mess, speed, align);
        work->curMess = mess;
    }
}

/* Opens window `win` (1 or 2) as in OptionMesShow, then sets insert message `mess` in slot `insert`. */
void OptionMesInsert(s16 win, u32 mess, s16 insert)
{
    OPTION_WINWORK *work = &OptionMesWin;

    if (win <= 0 || win >= 3) {
        return;
    }
    OptionMesWinChange(win);
    if (work->unk14[insert] != mess) {
        OptionWinInsertMesSet(win, mess, insert);
        work->curMess = -1;
        work->unk14[insert] = mess;
    }
}
