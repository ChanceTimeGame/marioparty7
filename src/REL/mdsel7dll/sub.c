#include "dolphin.h"
#include "dolphin/math.h"
#include "game/armem.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/mgdata.h"
#include "game/mic.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/saveload.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/wipe.h"

/*
 * mdsel7dll sub unit: the model-motion math library (ease, bezier, move-and-face, list shuffle) and
 * the dialog window helpers (HuWin), shared in shape with the other mdsel/mdsing menus. A separate
 * translation unit in the original: its constants form their own .rodata pool after main.c's, and
 * its only state is the window work at the end of .bss.
 */

/* Dialog window state (bss_6C0), built by fn_1_9620. Windows 1 and 2 are the extended frames of
 * fn_1_9CC0; msgWin is the message window of fn_1_97D8. */
typedef struct MdselWinWork_s {
    /* 0x00 */ HUWINID ids[3];
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s16 msgWin; /* window opened by fn_1_97D8, -1 when none */
    /* 0x0A */ s16 curWin; /* window opened by fn_1_9CC0, -1 when none */
    /* 0x0C */ u32 msgMess; /* message last set by fn_1_97D8 */
    /* 0x10 */ u32 curMess; /* message last set by fn_1_9CC0 */
    /* 0x14 */ s32 unk14[4];
    /* 0x24 */ u8 unk24[0x54 - 0x24];
    /* 0x54 */ s16 padFlag; /* 1 when no human player takes part (windows get COM keys) */
    /* 0x56 */ s16 unk56;
} MDSEL_WINWORK; /* size 0x58 */

MDSEL_WINWORK lbl_1_bss_6C0;

float fn_1_798C(float a, float b, float c, float t);
float fn_1_79E8(float cur, float target, s16 frames);
float fn_1_7A70(float start, float end, float time, float duration);
float fn_1_7AB4(float start, float end, float time, float duration);
float fn_1_7B9C(float start, float end, float time, float duration);
float fn_1_7C78(float start, float end, float time, float duration);
float fn_1_7D54(float start, float end, float time, float duration);
void fn_1_7E4C(s16 *list, s16 num);
void fn_1_7F48(HU3D_MODELID model, HuVecF *start, HuVecF *end, float time, float duration);
void fn_1_823C(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, float time, float duration);
void fn_1_8608(HU3D_MODELID model, float rotY);
void fn_1_874C(HU3D_MODELID model, HuVecF *start, HuVecF *end, float time, float duration, float rotY);
void fn_1_8B6C(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, float time, float duration, float rotY);
void fn_1_9074(s16 win);
void fn_1_90DC(s16 win);
void fn_1_9144(s16 win);
s16 fn_1_91CC(s16 win, s16 attr, s16 choices);
void fn_1_927C(s16 win, u32 mess, s16 speed, s16 flag);
void fn_1_9348(s16 win, u32 mess, s16 insert);
void fn_1_93B0(s16 mode, s16 pad);
void fn_1_9540(s16 prio);
void fn_1_95A4(s16 win, s16 x, s16 y, s16 w, s16 h);
void fn_1_9620(s16 prio);
void fn_1_97D8(u32 mess, s16 align);
void fn_1_98B0(void);
void fn_1_9944(s16 win);
void fn_1_9A84(void);
void fn_1_9B4C(void);
s16 fn_1_9BF8(s16 noCancel, s16 dflt);
void fn_1_9CC0(s16 win, u32 mess, s16 speed, s16 flag);
void fn_1_9EC4(s16 win, u32 mess, s16 insert);

/* Quadratic bezier through three control values. */
float fn_1_798C(float a, float b, float c, float t)
{
    float inv = 1.0f - t;

    return c * (t * t) + (a * (inv * inv) + 2.0f * (b * (inv * t)));
}

float fn_1_79E8(float cur, float target, s16 frames)
{
    if (cur == target || frames <= 1) {
        return target;
    }
    return (target + cur * (frames - 1)) / frames;
}

/* Linear interpolation clamped to [start, end]. */
float fn_1_7A70(float start, float end, float time, float duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (time / duration) * (end - start);
}

/* Sine ease-out from start to end. Same as bootDll EaseSinOut. */
float fn_1_7AB4(float start, float end, float time, float duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (end - start) * sin(M_PI * (90.0f / duration * time) / 180.0);
}

/* Sine hump over 180 degrees: start, up to end and back to start. */
float fn_1_7B9C(float start, float end, float time, float duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return start;
    }
    return start + (end - start) * sin(M_PI * (180.0f / duration * time) / 180.0);
}

/* One full sine period from start, returning to start. Same as bootDll EaseSin360. */
float fn_1_7C78(float start, float end, float time, float duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return start;
    }
    return start + (end - start) * sin(M_PI * (360.0f / duration * time) / 180.0);
}

/* Cosine ease from start to end. Same as bootDll EaseCosInOut. */
float fn_1_7D54(float start, float end, float time, float duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (end - start) * (1.0 - cos(M_PI * (90.0f / duration * time) / 180.0));
}

/* Shuffles list[0..num) in place (copy then random pick without replacement). */
void fn_1_7E4C(s16 *list, s16 num)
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

/* Moves the model from start to end by time/duration and turns it toward its travel direction. */
void fn_1_7F48(HU3D_MODELID model, HuVecF *start, HuVecF *end, float time, float duration)
{
    HuVecF pos;
    HuVecF newPos;
    HuVecF rot;
    HuVecF newRot;

    Hu3DModelPosGet(model, &pos);
    Hu3DModelRotGet(model, &rot);
    newPos.x = fn_1_7A70(start->x, end->x, time, duration);
    newPos.y = pos.y;
    newPos.z = fn_1_7A70(start->z, end->z, time, duration);
    pos.x -= newPos.x;
    pos.z -= newPos.z;
    newRot.y = -(180.0 * (atan2(pos.x, -pos.z) / M_PI));
    if (rot.y - newRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - newRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    newRot.x = rot.x;
    newRot.y = fn_1_79E8(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelPosSetV(model, &newPos);
    Hu3DModelRotSetV(model, &newRot);
}

/* Moves the model along a quadratic bezier and turns it toward its travel direction. */
void fn_1_823C(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, float time, float duration)
{
    float t;
    HuVecF pos;
    HuVecF newPos;
    HuVecF rot;
    HuVecF newRot;

    Hu3DModelPosGet(model, &pos);
    Hu3DModelRotGet(model, &rot);
    t = fn_1_7A70(0.0f, 1.0f, time, duration);
    newPos.x = fn_1_798C(start->x, control->x, end->x, t);
    newPos.y = pos.y;
    newPos.z = fn_1_798C(start->z, control->z, end->z, t);
    pos.x -= newPos.x;
    pos.z -= newPos.z;
    newRot.y = -(180.0 * (atan2(pos.x, -pos.z) / M_PI));
    if (rot.y - newRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - newRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    newRot.x = rot.x;
    newRot.y = fn_1_79E8(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelPosSetV(model, &newPos);
    Hu3DModelRotSetV(model, &newRot);
}

/* Smooths the model Y rotation toward rotY (wrapping the shorter way). */
void fn_1_8608(HU3D_MODELID model, float rotY)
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
    newRot.y = fn_1_79E8(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelRotSetV(model, &newRot);
}

void fn_1_874C(HU3D_MODELID model, HuVecF *start, HuVecF *end, float time, float duration, float rotY)
{
    if (time <= duration) {
        fn_1_7F48(model, start, end, time, duration);
    } else {
        fn_1_8608(model, rotY);
    }
}

/* Bezier twin of fn_1_874C: moves along the bezier while time <= duration, then settles at rotY. */
void fn_1_8B6C(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, float time, float duration, float rotY)
{
    if (time <= duration) {
        fn_1_823C(model, start, control, end, time, duration);
    } else {
        fn_1_8608(model, rotY);
    }
}

/* Opens window `win`: window 0 is a plain window, the others are extended windows. */
void fn_1_9074(s16 win)
{
    HUWINID *ids = lbl_1_bss_6C0.ids;

    if (win == 0) {
        HuWinDispOn(ids[win]);
    } else {
        HuWinExOpen(ids[win]);
    }
}

/* Closes window `win` (see fn_1_9074). */
void fn_1_90DC(s16 win)
{
    HUWINID *ids = lbl_1_bss_6C0.ids;

    if (win == 0) {
        HuWinDispOff(ids[win]);
    } else {
        HuWinExClose(ids[win]);
    }
}

/* Waits for the window message to end (with no human player it feeds eight COM keys first). */
void fn_1_9144(s16 win)
{
    MDSEL_WINWORK *work = &lbl_1_bss_6C0;
    s16 i;

    if (work->padFlag == 1) {
        for (i = 0; i < 8; i++) {
            HuWinComKeyWait(0x100, 0x100, 0x100, 0x100, 30);
        }
    }
    HuWinMesWait(work->ids[win]);
    HuWinComKeyReset();
}

/* Sets (attr == 0) or clears (attr != 0) the no-cancel attribute, runs the choice and returns it
 * (`choices` when it was cancelled). */
s16 fn_1_91CC(s16 win, s16 attr, s16 choices)
{
    MDSEL_WINWORK *work = &lbl_1_bss_6C0;
    s16 choice;

    if (attr != 0) {
        HuWinAttrReset(work->ids[win], HUWIN_ATTR_NOCANCEL);
    } else {
        HuWinAttrSet(work->ids[win], HUWIN_ATTR_NOCANCEL);
    }
    choice = HuWinChoiceGet(work->ids[win], -1);
    if (choice == -1) {
        return choices;
    }
    return choice;
}

/* Sets message `mess` on window `win` with text speed and alignment `flag` (0 center, 1 right). */
void fn_1_927C(s16 win, u32 mess, s16 speed, s16 flag)
{
    MDSEL_WINWORK *work = &lbl_1_bss_6C0;

    HuWinAttrReset(work->ids[win], HUWIN_ATTR_ALIGN_CENTER | HUWIN_ATTR_ALIGN_RIGHT);
    if (flag == 0) {
        HuWinAttrSet(work->ids[win], HUWIN_ATTR_ALIGN_CENTER);
    } else if (flag == 1) {
        HuWinAttrSet(work->ids[win], HUWIN_ATTR_ALIGN_RIGHT);
    }
    HuWinMesSet(work->ids[win], mess);
    HuWinMesSpeedSet(work->ids[win], speed);
}

/* Clears the window's home text and sets an insert message. */
void fn_1_9348(s16 win, u32 mess, s16 insert)
{
    HUWINID *ids = lbl_1_bss_6C0.ids;

    HuWinHomeClear(ids[win]);
    HuWinInsertMesSet(ids[win], mess, insert);
}

/* Sets the active pad mask of the three dialog windows. Mode 0: all pads (padFlag when every slot
 * is a COM); 1: the pads of human players; 2: none, padFlag set; 3: the single pad given. */
void fn_1_93B0(s16 mode, s16 pad)
{
    s16 mask = 0;
    MDSEL_WINWORK *work = &lbl_1_bss_6C0;
    s16 i;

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

/* Sets the priority of the three dialog windows. */
void fn_1_9540(s16 prio)
{
    HUWINID *ids = lbl_1_bss_6C0.ids;
    s16 i;

    for (i = 0; i < 3; i++) {
        HuWinPriSet(ids[i], prio);
    }
}

/* Sets the message rectangle of window `win`; non-positive values keep the current one. */
void fn_1_95A4(s16 win, s16 x, s16 y, s16 w, s16 h)
{
    HUWIN *winP = &winData[lbl_1_bss_6C0.ids[win]];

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


/* Initializes HuWin, creates the three dialog windows (hidden), resets the state and sets the pads;
 * a non-negative prio is applied to all three. */
void fn_1_9620(s16 prio)
{
    MDSEL_WINWORK *work = &lbl_1_bss_6C0;
    s16 i;

    HuWinInit(0);
    work->ids[0] = HuWinExCreateFrame(103.0f, 346.0f, 0x1B8, 0x20, -1, 0);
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
    fn_1_93B0(3, 0);
    if (prio >= 0) {
        HUWINID *ids = lbl_1_bss_6C0.ids;
        s16 j;

        for (j = 0; j < 3; j++) {
            HuWinPriSet(ids[j], prio);
        }
    }
}

/* Opens the message window (window 0) once and sets its text; align 0 centers, 1 right-aligns. */
void fn_1_97D8(u32 mess, s16 align)
{
    MDSEL_WINWORK *work = &lbl_1_bss_6C0;

    if (work->msgWin == -1) {
        fn_1_9074(0);
        work->msgWin = 0;
        work->msgMess = -1;
    }
    if (work->msgMess != mess) {
        HUWINID *ids = lbl_1_bss_6C0.ids;

        HuWinAttrReset(ids[0], HUWIN_ATTR_ALIGN_CENTER | HUWIN_ATTR_ALIGN_RIGHT);
        if (align == 0) {
            HuWinAttrSet(ids[0], HUWIN_ATTR_ALIGN_CENTER);
        } else if (align == 1) {
            HuWinAttrSet(ids[0], HUWIN_ATTR_ALIGN_RIGHT);
        }
        HuWinMesSet(ids[0], mess);
        HuWinMesSpeedSet(ids[0], 0);
        work->msgMess = mess;
    }
}

/* Closes the message window opened by fn_1_97D8. */
void fn_1_98B0(void)
{
    MDSEL_WINWORK *work = &lbl_1_bss_6C0;

    if (work->msgWin != -1) {
        fn_1_90DC(work->msgWin);
    }
    work->msgWin = -1;
    work->msgMess = -1;
}

/* Makes window `win` (1 or 2) the current one: closes the previous one, opens this one. */
void fn_1_9944(s16 win)
{
    MDSEL_WINWORK *work = &lbl_1_bss_6C0;
    s16 i;

    if (win <= 0 || win >= 3) {
        return;
    }
    if (work->curWin != -1 && work->curWin != win) {
        fn_1_90DC(work->curWin);
    }
    if (work->curWin == -1 || work->curWin != win) {
        fn_1_9074(win);
        work->curWin = win;
        work->curMess = -1;
        for (i = 0; i < 4; i++) {
            work->unk14[i] = -1;
        }
    }
}

/* Closes the window opened by fn_1_9CC0 and resets its state. */
void fn_1_9A84(void)
{
    MDSEL_WINWORK *work = &lbl_1_bss_6C0;
    s16 i;

    if (work->curWin != -1) {
        fn_1_90DC(work->curWin);
    }
    work->curWin = -1;
    work->curMess = -1;
    for (i = 0; i < 4; i++) {
        work->unk14[i] = -1;
    }
}

/* Waits for the current window's message; with no human player it also feeds eight COM keys. */
void fn_1_9B4C(void)
{
    MDSEL_WINWORK *work = &lbl_1_bss_6C0;

    if (work->curWin != -1) {
        s16 win = work->curWin;
        MDSEL_WINWORK *w = &lbl_1_bss_6C0;
        s16 i;

        if (w->padFlag == 1) {
            for (i = 0; i < 8; i++) {
                HuWinComKeyWait(0x100, 0x100, 0x100, 0x100, 30);
            }
        }
        HuWinMesWait(w->ids[win]);
        HuWinComKeyReset();
    }
}

/* Runs a choice on the current window; noCancel == 0 forbids cancelling. Returns dflt on cancel. */
s16 fn_1_9BF8(s16 noCancel, s16 dflt)
{
    MDSEL_WINWORK *work = &lbl_1_bss_6C0;

    if (work->curWin != -1) {
        s16 win = work->curWin;
        HUWINID *ids = lbl_1_bss_6C0.ids;
        s16 choice;

        if (noCancel != 0) {
            HuWinAttrReset(ids[win], HUWIN_ATTR_NOCANCEL);
        } else {
            HuWinAttrSet(ids[win], HUWIN_ATTR_NOCANCEL);
        }
        return (choice = HuWinChoiceGet(ids[win], -1)) == -1 ? dflt : choice;
    }
    return 0;
}

/* Opens window `win` (1 or 2) if it is not the current one, then sets message `mess` once. */
void fn_1_9CC0(s16 win, u32 mess, s16 speed, s16 align)
{
    MDSEL_WINWORK *work = &lbl_1_bss_6C0;
    s16 i;

    if (win <= 0 || win >= 3) {
        return;
    }
    {
        MDSEL_WINWORK *w = &lbl_1_bss_6C0;

        if (win > 0 && win < 3) {
            if (w->curWin != -1 && w->curWin != win) {
                fn_1_90DC(w->curWin);
            }
            if (w->curWin == -1 || w->curWin != win) {
                fn_1_9074(win);
                w->curWin = win;
                w->curMess = -1;
                for (i = 0; i < 4; i++) {
                    w->unk14[i] = -1;
                }
            }
        }
    }
    if (work->curMess != mess) {
        HUWINID *ids = lbl_1_bss_6C0.ids;

        HuWinAttrReset(ids[win], HUWIN_ATTR_ALIGN_CENTER | HUWIN_ATTR_ALIGN_RIGHT);
        if (align == 0) {
            HuWinAttrSet(ids[win], HUWIN_ATTR_ALIGN_CENTER);
        } else if (align == 1) {
            HuWinAttrSet(ids[win], HUWIN_ATTR_ALIGN_RIGHT);
        }
        HuWinMesSet(ids[win], mess);
        HuWinMesSpeedSet(ids[win], speed);
        work->curMess = mess;
    }
}

/* Opens window `win` (1 or 2) as in fn_1_9CC0, then sets insert message `mess` in slot `insert`. */
void fn_1_9EC4(s16 win, u32 mess, s16 insert)
{
    MDSEL_WINWORK *work = &lbl_1_bss_6C0;
    s16 i;

    if (win <= 0 || win >= 3) {
        return;
    }
    {
        MDSEL_WINWORK *w = &lbl_1_bss_6C0;

        if (win > 0 && win < 3) {
            if (w->curWin != -1 && w->curWin != win) {
                fn_1_90DC(w->curWin);
            }
            if (w->curWin == -1 || w->curWin != win) {
                fn_1_9074(win);
                w->curWin = win;
                w->curMess = -1;
                for (i = 0; i < 4; i++) {
                    w->unk14[i] = -1;
                }
            }
        }
    }
    if (work->unk14[insert] != mess) {
        HUWINID *ids = lbl_1_bss_6C0.ids;

        HuWinHomeClear(ids[win]);
        HuWinInsertMesSet(ids[win], mess, insert);
        work->curMess = -1;
        work->unk14[insert] = mess;
    }
}
