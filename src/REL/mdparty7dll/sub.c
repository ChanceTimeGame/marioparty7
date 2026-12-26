#include "dolphin.h"
#include "dolphin/math.h"
#include "game/armem.h"
#include "game/audio.h"
#include "game/board/main.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/saveload.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/wipe.h"

/*
 * mdparty7dll sub unit: the model-motion math library (ease, bezier, move-and-face, list shuffle), the dialog
 * window helpers and the setup-scene particle hook model. A separate translation unit in the original: its
 * constants form their own .rodata pool after main.c's.
 */

/* Particle entry used by the setup-scene effect (stride 0x94). */
typedef struct {
    /* 0x00 */ u8 on;
    /* 0x01 */ u8 unk1[3];
    /* 0x04 */ float pos[3];
    /* 0x10 */ float vel[3];
    /* 0x1C */ float scale[3];
    /* 0x28 */ u8 color[4];
    /* 0x2C */ float unk2C[4][2];
    /* 0x4C */ s16 time;
    /* 0x4E */ s16 dur;
    /* 0x50 */ u8 unk50[0x44];
} MDPARTY_FXENT; /* size 0x94 */

/* Particle header of the setup-scene effect (the HU3D_PARTICLE layout differs here). */
typedef struct {
    /* 0x00 */ s16 cnt;
    /* 0x02 */ u16 attr; /* 0x10 refresh camera, 0x20 no dst alpha, 8 z write off, 4 unused, 1/2 blend mode */
    /* 0x04 */ u16 type; /* 1 = larger display list (needs the screen copy texture) */
    /* 0x06 */ u8 pad6[2];
    /* 0x08 */ ANIMDATA *anim;
    /* 0x0C */ HU3D_PARTICLE_HOOK hook;
    /* 0x10 */ MDPARTY_FXENT *ent;
    /* 0x14 */ float *buf14; /* work buffer, maxCnt * 0x30 bytes */
    /* 0x18 */ float *buf18; /* quad corner table, 8 floats per particle */
    /* 0x1C */ float *buf1C; /* second corner table */
    /* 0x20 */ void *dl; /* display list */
    /* 0x24 */ u32 dlSize;
    /* 0x28 */ float corners[12]; /* copy of data_B60 */
    /* 0x58 */ s16 state;
    /* 0x5A */ s16 variant;
    /* 0x5C */ s16 time;
    /* 0x5E */ s16 dur;
} MDPARTY_FXP;

/* Dialog window state (bss_9BC), built by fn_1_2580C. Window 0 is the message window of fn_1_259C4,
 * windows 1 and 2 are the extended frames of fn_1_25EAC (same block as mdsel7dll bss_6C0). */
typedef struct MdpartyWinWork_s {
    /* 0x00 */ HUWINID ids[3];
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s16 msgWin; /* window opened by fn_1_259C4, -1 when none */
    /* 0x0A */ s16 curWin; /* window opened by fn_1_25EAC, -1 when none */
    /* 0x0C */ u32 msgMess; /* message last set by fn_1_259C4 */
    /* 0x10 */ u32 curMess; /* message last set by fn_1_25EAC */
    /* 0x14 */ s32 unk14[4];
    /* 0x24 */ u8 unk24[0x54 - 0x24];
    /* 0x54 */ s16 padFlag; /* 1 when no human player takes part (windows get COM keys) */
    /* 0x56 */ s16 unk56;
} MDPARTY_WINWORK; /* size 0x58 */

/* Four Vec offsets (+-0.5). */
float lbl_1_data_B60[12] = {
    -0.5f, 0.5f, 0.0f,
    0.5f, 0.5f, 0.0f,
    0.5f, -0.5f, 0.0f,
    -0.5f, -0.5f, 0.0f,
};

MDPARTY_WINWORK lbl_1_bss_9BC; /* dialog window state, built by fn_1_2580C */
Mtx lbl_1_bss_98C; /* camera/projection matrix of the hook model (fn_1_26514) */
float lbl_1_bss_988;
float lbl_1_bss_984;
void *lbl_1_bss_980; /* framebuffer copy texture of the hook layer (fn_1_27628, fn_1_275D0) */

/* Quadratic bezier of three floats. */
float fn_1_23B78(float a, float b, float c, float t)
{
    float inv = 1.0f - t;

    return c * (t * t) + (a * (inv * inv) + 2.0f * (b * (inv * t)));
}

#pragma dont_inline on
/* Running average toward target over frames steps: (target + cur * (frames - 1)) / frames. */
float fn_1_23BD4(float cur, float target, s16 frames)
{
    if (cur == target || frames <= 1) {
        return target;
    }
    return (target + cur * (frames - 1)) / frames;
}

/* Clamped lerp from start to end over duration. */
float fn_1_23C5C(float start, float end, float time, float duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (time / duration) * (end - start);
}

/* Sine ease-out from start to end. */
float fn_1_23CA0(float start, float end, float time, float duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (end - start) * sin(M_PI * (90.0f / duration * time) / 180.0);
}

/* One full sine period from start, returning to start. */
float fn_1_23D88(float start, float end, float time, float duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return start;
    }
    return start + (end - start) * sin(M_PI * (180.0f / duration * time) / 180.0);
}

/* One full sine period from start, returning to start (EaseSin360). */
float fn_1_23E64(float start, float end, float time, float duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return start;
    }
    return start + (end - start) * sin(M_PI * (360.0f / duration * time) / 180.0);
}

/* Cosine ease from start to end (EaseCosInOut). */
float fn_1_23F40(float start, float end, float time, float duration)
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
void fn_1_24038(s16 *list, s16 num)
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

#pragma dont_inline reset
static inline float mdparty_lerp(float start, float end, float time, float duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (time / duration) * (end - start);
}

static inline float mdparty_smooth(float cur, float target, s16 frames)
{
    if (cur == target || frames <= 1) {
        return target;
    }
    return (target + cur * (frames - 1)) / frames;
}

/* Moves the model from start to end by time/duration and turns it toward its travel direction. */
void fn_1_24134(HU3D_MODELID model, HuVecF *start, HuVecF *end, float time, float duration)
{
    HuVecF pos;
    HuVecF newPos;
    HuVecF rot;
    HuVecF newRot;

    Hu3DModelPosGet(model, &pos);
    Hu3DModelRotGet(model, &rot);
    newPos.x = mdparty_lerp(start->x, end->x, time, duration);
    newPos.y = pos.y;
    newPos.z = mdparty_lerp(start->z, end->z, time, duration);
    pos.x -= newPos.x;
    pos.z -= newPos.z;
    newRot.y = -(180.0 * (atan2(pos.x, -pos.z) / M_PI));
    if (rot.y - newRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - newRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    newRot.x = rot.x;
    newRot.y = mdparty_smooth(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelPosSetV(model, &newPos);
    Hu3DModelRotSetV(model, &newRot);
}

static inline float mdparty_bezier(float a, float b, float c, float t)
{
    float inv = 1.0f - t;

    return c * (t * t) + (a * (inv * inv) + 2.0f * (b * (inv * t)));
}

/* Moves the model along a quadratic bezier and turns it toward its travel direction. */
void fn_1_24428(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, float time, float duration)
{
    HuVecF pos;
    HuVecF newPos;
    HuVecF rot;
    HuVecF newRot;
    float t;

    Hu3DModelPosGet(model, &pos);
    Hu3DModelRotGet(model, &rot);
    t = mdparty_lerp(0.0f, 1.0f, time, duration);
    newPos.x = mdparty_bezier(start->x, control->x, end->x, t);
    newPos.y = pos.y;
    newPos.z = mdparty_bezier(start->z, control->z, end->z, t);
    pos.x -= newPos.x;
    pos.z -= newPos.z;
    newRot.y = -(180.0 * (atan2(pos.x, -pos.z) / M_PI));
    if (rot.y - newRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - newRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    newRot.x = rot.x;
    newRot.y = mdparty_smooth(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelPosSetV(model, &newPos);
    Hu3DModelRotSetV(model, &newRot);
}

/* Smooths the model Y rotation toward rotY (wrapping the shorter way). */
void fn_1_247F4(HU3D_MODELID model, float rotY)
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
    newRot.y = mdparty_smooth(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelRotSetV(model, &newRot);
}

/* Walks a model from start to end over duration, turning it to face its heading; afterwards settles it to rotY. */
void fn_1_24938(HU3D_MODELID model, HuVecF *start, HuVecF *end, float time, float duration, float rotY)
{
    if (time <= duration) {
        fn_1_24134(model, start, end, time, duration);
    } else {
        fn_1_247F4(model, rotY);
    }
}

/* Bezier twin of fn_1_24938: moves along the bezier while time <= duration, then settles at rotY. */
void fn_1_24D58(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, float time, float duration, float rotY)
{
    if (time <= duration) {
        fn_1_24428(model, start, control, end, time, duration);
    } else {
        fn_1_247F4(model, rotY);
    }
}

/* Opens window slot win (0 = plain DispOn, else ExOpen). */
void fn_1_25260(s16 win)
{
    HUWINID *ids = lbl_1_bss_9BC.ids;

    if (win == 0) {
        HuWinDispOn(ids[win]);
    } else {
        HuWinExOpen(ids[win]);
    }
}

/* Closes window slot win (0 = DispOff, else ExClose). */
void fn_1_252C8(s16 win)
{
    HUWINID *ids = lbl_1_bss_9BC.ids;

    if (win == 0) {
        HuWinDispOff(ids[win]);
    } else {
        HuWinExClose(ids[win]);
    }
}

/* Waits for the window message to end (with no human player it feeds eight COM keys first). */
void fn_1_25330(s16 win)
{
    MDPARTY_WINWORK *work = &lbl_1_bss_9BC;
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
s16 fn_1_253B8(s16 win, s16 attr, s16 choices)
{
    MDPARTY_WINWORK *work = &lbl_1_bss_9BC;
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
void fn_1_25468(s16 win, u32 mess, s16 speed, s16 flag)
{
    MDPARTY_WINWORK *work = &lbl_1_bss_9BC;

    HuWinAttrReset(work->ids[win], HUWIN_ATTR_ALIGN_CENTER | HUWIN_ATTR_ALIGN_RIGHT);
    if (flag == 0) {
        HuWinAttrSet(work->ids[win], HUWIN_ATTR_ALIGN_CENTER);
    } else if (flag == 1) {
        HuWinAttrSet(work->ids[win], HUWIN_ATTR_ALIGN_RIGHT);
    }
    HuWinMesSet(work->ids[win], mess);
    HuWinMesSpeedSet(work->ids[win], speed);
}

/* Clears the home of a window and sets an insert message. */
void fn_1_25534(s16 win, u32 mess, s16 insert)
{
    HUWINID *ids = lbl_1_bss_9BC.ids;

    HuWinHomeClear(ids[win]);
    HuWinInsertMesSet(ids[win], mess, insert);
}

/* Sets the active pad mask of the three dialog windows. Mode 0: all pads (padFlag when every slot
 * is a COM); 1: the pads of human players; 2: none, padFlag set; 3: the single pad given. */
void fn_1_2559C(s16 mode, s16 pad)
{
    s16 mask = 0;
    MDPARTY_WINWORK *work = &lbl_1_bss_9BC;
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
void fn_1_2572C(s16 prio)
{
    HUWINID *ids = lbl_1_bss_9BC.ids;
    s16 i;

    for (i = 0; i < 3; i++) {
        HuWinPriSet(ids[i], prio);
    }
}

/* Sets the message rectangle of a window (non-positive args are skipped). */
void fn_1_25790(s16 win, s16 x, s16 y, s16 w, s16 h)
{
    HUWIN *winP = &winData[lbl_1_bss_9BC.ids[win]];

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

#pragma dont_inline on
void fn_1_2580C(s16 prio)
{
    MDPARTY_WINWORK *work = &lbl_1_bss_9BC;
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
    fn_1_2559C(3, 0);
    if (prio >= 0) {
        HUWINID *ids = lbl_1_bss_9BC.ids;
        s16 j;

        for (j = 0; j < 3; j++) {
            HuWinPriSet(ids[j], prio);
        }
    }
}

/* Initializes HuWin, creates the three dialog windows (hidden), resets the state and sets the pads;
 * a non-negative prio is applied to all three. */
#pragma dont_inline reset
/* Opens the message window (window 0) once and sets its text; align 0 centers, 1 right-aligns. */
void fn_1_259C4(u32 mess, s16 align)
{
    MDPARTY_WINWORK *work = &lbl_1_bss_9BC;

    if (work->msgWin == -1) {
        fn_1_25260(0);
        work->msgWin = 0;
        work->msgMess = -1;
    }
    if (work->msgMess != mess) {
        HUWINID *ids = lbl_1_bss_9BC.ids;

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

/* Closes the message window opened by fn_1_259C4. */
void fn_1_25A9C(void)
{
    MDPARTY_WINWORK *work = &lbl_1_bss_9BC;

    if (work->msgWin != -1) {
        fn_1_252C8(work->msgWin);
    }
    work->msgWin = -1;
    work->msgMess = -1;
}

/* Makes window `win` (1 or 2) the current one: closes the previous one, opens this one. */
void fn_1_25B30(s16 win)
{
    MDPARTY_WINWORK *work = &lbl_1_bss_9BC;
    s16 i;

    if (win <= 0 || win >= 3) {
        return;
    }
    if (work->curWin != -1 && work->curWin != win) {
        fn_1_252C8(work->curWin);
    }
    if (work->curWin == -1 || work->curWin != win) {
        fn_1_25260(win);
        work->curWin = win;
        work->curMess = -1;
        for (i = 0; i < 4; i++) {
            work->unk14[i] = -1;
        }
    }
}

/* Closes the window opened by fn_1_25EAC and resets its state. */
void fn_1_25C70(void)
{
    MDPARTY_WINWORK *work = &lbl_1_bss_9BC;
    s16 i;

    if (work->curWin != -1) {
        fn_1_252C8(work->curWin);
    }
    work->curWin = -1;
    work->curMess = -1;
    for (i = 0; i < 4; i++) {
        work->unk14[i] = -1;
    }
}

/* Waits for the current window's message; with no human player it also feeds eight COM keys. */
void fn_1_25D38(void)
{
    MDPARTY_WINWORK *work = &lbl_1_bss_9BC;

    if (work->curWin != -1) {
        s16 win = work->curWin;
        MDPARTY_WINWORK *w = &lbl_1_bss_9BC;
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
s16 fn_1_25DE4(s16 noCancel, s16 dflt)
{
    MDPARTY_WINWORK *work = &lbl_1_bss_9BC;

    if (work->curWin != -1) {
        return fn_1_253B8(work->curWin, noCancel, dflt);
    }
    return 0;
}

/* Opens window `win` (1 or 2) if it is not the current one, then sets message `mess` once. */
void fn_1_25EAC(s16 win, u32 mess, s16 speed, s16 align)
{
    MDPARTY_WINWORK *work = &lbl_1_bss_9BC;
    s16 i;

    if (win <= 0 || win >= 3) {
        return;
    }
    {
        MDPARTY_WINWORK *w = &lbl_1_bss_9BC;

        if (win > 0 && win < 3) {
            if (w->curWin != -1 && w->curWin != win) {
                fn_1_252C8(w->curWin);
            }
            if (w->curWin == -1 || w->curWin != win) {
                fn_1_25260(win);
                w->curWin = win;
                w->curMess = -1;
                for (i = 0; i < 4; i++) {
                    w->unk14[i] = -1;
                }
            }
        }
    }
    if (work->curMess != mess) {
        HUWINID *ids = lbl_1_bss_9BC.ids;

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

/* Opens window `win` (1 or 2) as in fn_1_25EAC, then sets insert message `mess` in slot `insert`. */
void fn_1_260B0(s16 win, u32 mess, s16 insert)
{
    MDPARTY_WINWORK *work = &lbl_1_bss_9BC;

    if (win <= 0 || win >= 3) {
        return;
    }
    fn_1_25B30(win);
    if (work->unk14[insert] != mess) {
        fn_1_25534(win, mess, insert);
        work->curMess = -1;
        work->unk14[insert] = mess;
    }
}

/* Builds the camera view matrix of the hook model and the screen scale factors from the fov. */
void fn_1_26278(void)
{
    HU3D_CAMERA *cam = &Hu3DCamera[Hu3DCameraNo];

    C_MTXLookAt(lbl_1_bss_98C, &cam->pos, &cam->up, &cam->target);
    lbl_1_bss_988 = 1.2f * (sin(M_PI * (cam->fov / 2.0f) / 180.0) / cos(M_PI * (cam->fov / 2.0f) / 180.0));
    lbl_1_bss_984 = sin(M_PI * (cam->fov / 2.0f) / 180.0) / cos(M_PI * (cam->fov / 2.0f) / 180.0);
}

/* Projects a world position to screen space (0..1 in x and y) with the matrix of fn_1_26278. */
void fn_1_26400(Vec *in, Vec *out)
{
    Vec view;
    float scaleX;
    float scaleY;

    PSMTXMultVec(lbl_1_bss_98C, in, &view);
    scaleX = lbl_1_bss_988 * view.z;
    scaleY = lbl_1_bss_984 * view.z;
    out->x = (320.0f + view.x * (320.0f / -scaleX)) / 640.0f;
    out->y = (240.0f + view.y * (240.0f / scaleY)) / 480.0f;
    out->z = 0.0f;
}

/* Draw hook of the setup-scene particle model: rebuilds the quad corner table (and in type mode the screen space
 * texture coordinates of the framebuffer copy) of every live particle, then draws the display list. */
void fn_1_26514(HU3D_MODEL *model, Mtx *mtx)
{
    MDPARTY_FXP *p;
    MDPARTY_FXENT *ent;
    HU3D_CAMERA *cam;
    float *pos;
    float *st;
    s16 j;
    s16 i;
    u8 zWrite;
    HU3D_PARTICLE_HOOK hook;
    Mtx objMtx;
    Mtx camMtx;
    Mtx rotMtx;
    Vec scr;
    Vec view;
    float tex[4][2];
    float sy;
    float sx;

    zWrite = 1;
    p = NULL; // MATCH HACK
    ent = NULL;
    pos = NULL;
    st = NULL;
    p = model->hookData;
    if (p->attr & 0x10) {
        Hu3DCameraSet(Hu3DCameraNo, camMtx);
        PSMTXInverse(camMtx, camMtx);
        camMtx[0][3] = 0.0f;
        camMtx[1][3] = 0.0f;
        camMtx[2][3] = 0.0f;
    } else {
        PSMTXIdentity(camMtx);
    }
    if (Hu3DPauseF == 0 && p->hook) {
        hook = p->hook;
        hook(model, (HU3D_PARTICLE *)p, *mtx);
    }
    pos = p->buf14;
    st = p->buf18;
    if (p->type != 0) {
        st = p->buf1C;
        cam = &Hu3DCamera[Hu3DCameraNo];
        C_MTXLookAt(lbl_1_bss_98C, &cam->pos, &cam->up, &cam->target);
        lbl_1_bss_988 = 1.2f * (sin(M_PI * (cam->fov / 2.0f) / 180.0) / cos(M_PI * (cam->fov / 2.0f) / 180.0));
        lbl_1_bss_984 = sin(M_PI * (cam->fov / 2.0f) / 180.0) / cos(M_PI * (cam->fov / 2.0f) / 180.0);
    }
    for (i = 0, ent = p->ent; i < p->cnt; i++, ent++) {
        if (ent->on == 0) {
            memset(pos, 0, 0x30);
            pos += 12;
            st += 8;
            continue;
        }
        PSMTXIdentity(rotMtx);
        PSMTXIdentity(objMtx);
        mtxRot(rotMtx, ent->vel[0], ent->vel[1], ent->vel[2]);
        PSMTXConcat(camMtx, rotMtx, objMtx);
        mtxScaleCat(objMtx, ent->scale[0], ent->scale[1], ent->scale[2]);
        mtxTransCat(objMtx, ent->pos[0], ent->pos[1], ent->pos[2]);
        PSMTXMultVecArray(objMtx, (Vec *)p->corners, (Vec *)pos, 4);
        if (p->type != 0) {
            for (j = 0; j < 4; j++) {
                PSMTXMultVec(lbl_1_bss_98C, (Vec *)((u8 *)pos + j * 12), &view);
                sx = lbl_1_bss_988 * view.z;
                sy = lbl_1_bss_984 * view.z;
                scr.x = (320.0f + view.x * (320.0f / -sx)) / 640.0f;
                scr.y = (240.0f + view.y * (240.0f / sy)) / 480.0f;
                scr.z = 0.0f;
                tex[j][0] = scr.x + ent->unk2C[j][0];
                tex[j][1] = scr.y + ent->unk2C[j][1];
            }
            pos += 12;
            memcpy(st, tex, 0x20);
            st += 8;
        } else {
            pos += 12;
            memcpy(st, ent->unk2C, 0x20);
            st += 8;
        }
    }
    DCFlushRangeNoSync(p->ent, p->cnt * sizeof(MDPARTY_FXENT));
    DCFlushRangeNoSync(p->buf14, p->cnt * 12 * 4);
    DCFlushRangeNoSync(p->buf18, p->cnt * 8 * 4);
    DCFlushRangeNoSync(p->buf1C, p->cnt * 8 * 4);
    if (p->type != 0) {
        HuSprTexLoad(p->anim, 0, 0, GX_CLAMP, GX_CLAMP, GX_LINEAR);
        Hu3DTexLoad(lbl_1_bss_980, 320, 240, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE, GX_TEXMAP1);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        GXSetNumTexGens(2);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
        GXSetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, GX_IDENTITY);
        GXSetNumTevStages(2);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
        GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
        GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetArray(GX_VA_POS, p->buf14, 12);
        GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSetArray(GX_VA_CLR0, (u8 *)p->ent + 0x28, sizeof(MDPARTY_FXENT));
        GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetArray(GX_VA_TEX0, p->buf18, 8);
        GXSetVtxDesc(GX_VA_TEX1, GX_INDEX16);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);
        GXSetArray(GX_VA_TEX1, p->buf1C, 8);
    } else {
        HuSprTexLoad(p->anim, 0, 0, GX_CLAMP, GX_CLAMP, GX_LINEAR);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        GXSetNumTexGens(1);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetArray(GX_VA_POS, p->buf14, 12);
        GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSetArray(GX_VA_CLR0, (u8 *)p->ent + 0x28, sizeof(MDPARTY_FXENT));
        GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetArray(GX_VA_TEX0, p->buf18, 8);
    }
    GXLoadPosMtxImm(*mtx, GX_PNMTX0);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetZCompLoc(GX_FALSE);
    GXSetCullMode(GX_CULL_NONE);
    if (Hu3DBloomOnF) {
        GXSetAlphaUpdate(GX_TRUE);
        if (p->attr & 0x20) {
            GXSetDstAlpha(GX_FALSE, 0);
        } else {
            GXSetDstAlpha(GX_TRUE, 0);
        }
    }
    if (p->attr & 8) {
        zWrite = 0;
    }
    if (p->attr & 4) {
        GXSetZMode(GX_TRUE, GX_ALWAYS, zWrite);
    } else {
        GXSetZMode(GX_TRUE, GX_ALWAYS, zWrite);
    }
    if (p->attr & 1) {
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
    } else if (p->attr & 2) {
        GXSetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_INVSRCCLR, GX_LO_NOOP);
    } else {
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    }
    GXCallDisplayList(p->dl, p->dlSize);
}

/* Creates the hook model that draws the setup-scene particles: maxCnt quads with per particle state (MDPARTY_FXENT)
 * and a display list of four index tuples per quad. type selects the larger display list (and is forced to 0 until
 * the screen copy texture bss_980 exists). Returns the model id. */
s16 fn_1_26F84(ANIMDATA *anim, s16 maxCnt, HU3D_PARTICLE_HOOK hook, u8 type)
{
    HU3D_MODELID modelId = -1;
    HU3D_MODEL *model = NULL;
    MDPARTY_FXP *p = NULL;
    MDPARTY_FXENT *ent = NULL;
    float *buf1 = NULL;
    float *buf2 = NULL;
    s16 i;
    s16 idx;

    if (!lbl_1_bss_980) {
        type = 0;
    }
    modelId = Hu3DHookFuncCreate(fn_1_26514);
    model = &Hu3DData[modelId];
    p = HuMemDirectMallocNum(HEAP_DATA, 0xA0, model->mallocNo);
    model->hookData = p;
    memset(p, 0, 0xA0);
    ent = HuMemDirectMallocNum(HEAP_DATA, maxCnt * sizeof(MDPARTY_FXENT), model->mallocNo);
    p->ent = ent;
    memset(ent, 0, maxCnt * sizeof(MDPARTY_FXENT));
    p->cnt = maxCnt;
    p->anim = anim;
    p->attr = 0;
    p->hook = hook;
    p->type = type;
    memcpy(p->corners, lbl_1_data_B60, sizeof(p->corners));
    p->buf14 = buf1 = HuMemDirectMallocNum(HEAP_DATA, maxCnt * 12 * 4, model->mallocNo);
    memset(buf1, 0, maxCnt * 12 * 4);
    buf2 = HuMemDirectMallocNum(HEAP_DATA, maxCnt * 8 * 4, model->mallocNo);
    p->buf18 = buf2;
    memset(buf1, 0, maxCnt * 8 * 4);
    for (i = 0; i < maxCnt; i++) {
        buf2 = (float *)((u8 *)p->buf18 + i * 4 * 8);
        buf2[0] = buf2[6] = 0.0f;
        buf2[2] = buf2[4] = 1.0f;
        buf2[1] = buf2[3] = 0.0f;
        buf2[5] = buf2[7] = 1.0f;
    }
    buf2 = HuMemDirectMallocNum(HEAP_DATA, maxCnt * 8 * 4, model->mallocNo);
    p->buf1C = buf2;
    memset(buf2, 0, maxCnt * 8 * 4);
    for (i = 0; i < maxCnt; i++) {
        buf2 = (float *)((u8 *)p->buf1C + i * 4 * 8);
        buf2[0] = buf2[6] = 0.0f;
        buf2[2] = buf2[4] = 1.0f;
        buf2[1] = buf2[3] = 0.0f;
        buf2[5] = buf2[7] = 1.0f;
    }
    if (type != 0) {
        p->dl = HuMemDirectMallocNum(HEAP_DATA, maxCnt * 0x20 + 0x80, model->mallocNo);
        DCInvalidateRange(p->dl, maxCnt * 0x20 + 0x80);
        GXBeginDisplayList(p->dl, 0x20000);
        GXBegin(GX_QUADS, GX_VTXFMT0, maxCnt * 4);
        for (i = 0; i < maxCnt; i++) {
            idx = i * 4;
            GXPosition1x16(idx);
            GXColor1x16(i);
            GXTexCoord1x16(idx + 0);
            GXTexCoord1x16(idx + 0);
            GXPosition1x16(idx + 1);
            GXColor1x16(i);
            GXTexCoord1x16(idx + 1);
            GXTexCoord1x16(idx + 1);
            GXPosition1x16(idx + 2);
            GXColor1x16(i);
            GXTexCoord1x16(idx + 2);
            GXTexCoord1x16(idx + 2);
            GXPosition1x16(idx + 3);
            GXColor1x16(i);
            GXTexCoord1x16(idx + 3);
            GXTexCoord1x16(idx + 3);
        }
        p->dlSize = GXEndDisplayList();
    } else {
        p->dl = HuMemDirectMallocNum(HEAP_DATA, maxCnt * 0x18 + 0x80, model->mallocNo);
        DCInvalidateRange(p->dl, maxCnt * 0x18 + 0x80);
        GXBeginDisplayList(p->dl, 0x20000);
        GXBegin(GX_QUADS, GX_VTXFMT0, maxCnt * 4);
        for (i = 0; i < maxCnt; i++) {
            idx = i * 4;
            GXPosition1x16(idx);
            GXColor1x16(i);
            GXTexCoord1x16(idx + 0);
            GXPosition1x16(idx + 1);
            GXColor1x16(i);
            GXTexCoord1x16(idx + 1);
            GXPosition1x16(idx + 2);
            GXColor1x16(i);
            GXTexCoord1x16(idx + 2);
            GXPosition1x16(idx + 3);
            GXColor1x16(i);
            GXTexCoord1x16(idx + 3);
        }
        p->dlSize = GXEndDisplayList();
    }
    for (i = 0, ent = p->ent; i < maxCnt; i++, ent++) {
        ent->pos[0] = ent->pos[1] = ent->pos[2] = 0.0f;
        ent->vel[0] = ent->vel[1] = ent->vel[2] = 0.0f;
        ent->scale[0] = ent->scale[1] = ent->scale[2] = 1.0f;
        ent->color[0] = 0xFF;
        ent->color[1] = 0xFF;
        ent->color[2] = 0xFF;
        ent->color[3] = 0xFF;
        ent->unk2C[0][0] = ent->unk2C[3][0] = 0.0f;
        ent->unk2C[1][0] = ent->unk2C[2][0] = 1.0f;
        ent->unk2C[0][1] = ent->unk2C[1][1] = 0.0f;
        ent->unk2C[2][1] = ent->unk2C[3][1] = 1.0f;
    }
    return modelId;
}

/* Copies the screen into the hook texture bss_980 (same as fn_1_71C8 without the bss_9A test). */
void fn_1_275D0(void)
{
    if (lbl_1_bss_980) {
        Hu3DFbCopyExec(0, 0, 640, 480, GX_TF_RGB565, 1, lbl_1_bss_980);
    }
}

/* Allocates the hook layer copy buffer bss_980 and installs fn_1_275D0 on layer arg (unless -1). */
void fn_1_27628(s16 arg)
{
    lbl_1_bss_980 = NULL;
    if (arg != -1) {
        lbl_1_bss_980 = HuMemDirectMallocNum(0, GXGetTexBufferSize(320, 240, 4, 0, 0), HU_MEMNUM_OVL);
        Hu3DLayerHookSet(arg, (HU3D_LAYER_HOOK)fn_1_275D0);
    }
}

