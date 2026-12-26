/* mdmini7dll: easing and model movement, message windows and the particle model. */
#include "dolphin.h"
#include "dolphin/math.h" /* no _half/_three of sqrtf: main.c has them */
#include "REL/mdmini7dll.h"

MDMINI_WINWORK MiniMesWin;
Mtx MiniScreenMtx;
f32 MiniScaleX;
f32 MiniScaleY;
void *MiniFbCopyBuf;

/* Quadratic Bezier blend of p0, p1, p2 at t (0x1B384). */
f32 MiniBezier(f32 farg1, f32 farg2, f32 farg3, f32 farg4)
{
    f32 u;

    u = 1.0f - farg4;
    return (farg3 * (farg4 * farg4)) + ((farg1 * (u * u)) + (2.0f * (farg2 * (u * farg4))));
}

/* Scale helper (0x1B3E0): returns farg2 when farg1 equals farg2 or arg1 <= 1, else (farg2 + farg1 * (arg1 - 1)) / arg1. */
f32 MiniAverage(f32 farg1, f32 farg2, s16 arg1)
{
    if (farg1 == farg2 || arg1 <= 1) {
        return farg2;
    }
    return (farg2 + (farg1 * (f32) (arg1 - 1))) / (f32) arg1;
}

/* Lerp of farg1 and farg2 by farg3 / farg4 with clamps: farg1 when farg3 > 0, farg2 when farg3 < farg4 (0x1B468). */
f32 MiniLerp(f32 farg1, f32 farg2, f32 farg3, f32 farg4)
{
    if (farg3 <= 0.0f) {
        return farg1;
    }
    if (farg3 >= farg4) {
        return farg2;
    }
    return farg1 + (farg3 / farg4) * (farg2 - farg1);
}

f32 MiniEaseOut(f32 farg1, f32 farg2, f32 farg3, f32 farg4)
{
    if (farg3 <= 0.0f) {
        return farg1;
    }
    if (farg3 >= farg4) {
        return farg2;
    }
    return farg1 + (farg2 - farg1) * sin(M_PI * (90.0f / farg4 * farg3) / 180.0);
}

/* Sine-eased blend from farg1 to farg2 over farg3 / farg4 of a full turn (0x1B594); farg1 when farg3 is not inside (0, farg4). */
f32 fn_1_1B594(f32 farg1, f32 farg2, f32 farg3, f32 farg4)
{
    if (farg3 <= 0.0f) {
        return farg1;
    }
    if (farg3 >= farg4) {
        return farg1;
    }
    return farg1 + (farg2 - farg1) * sin(M_PI * (180.0f / farg4 * farg3) / 180.0);
}

f32 fn_1_1B670(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return start;
    }
    return start + (end - start) * sin(M_PI * (360.0f / duration * time) / 180.0);
}

f32 MiniEaseIn(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (end - start) * (1.0 - cos(M_PI * (90.0f / duration * time) / 180.0));
}

void fn_1_1B844(s16 *list, s16 num)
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

void MiniModelMoveLine(HU3D_MODELID model, HuVecF *start, HuVecF *end, float time, float duration)
{
    HuVecF pos;
    HuVecF newPos;
    HuVecF rot;
    HuVecF newRot;

    Hu3DModelPosGet(model, &pos);
    Hu3DModelRotGet(model, &rot);
    newPos.x = MiniLerp(start->x, end->x, time, duration);
    newPos.y = pos.y;
    newPos.z = MiniLerp(start->z, end->z, time, duration);
    pos.x -= newPos.x;
    pos.z -= newPos.z;
    newRot.y = -(180.0 * (atan2(pos.x, -pos.z) / M_PI));
    if (rot.y - newRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - newRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    newRot.x = rot.x;
    newRot.y = MiniAverage(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelPosSetV(model, &newPos);
    Hu3DModelRotSetV(model, &newRot);
}

void MiniModelMoveCurve(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, float time, float duration)
{
    HuVecF pos;
    HuVecF newPos;
    HuVecF rot;
    HuVecF newRot;
    float t;

    Hu3DModelPosGet(model, &pos);
    Hu3DModelRotGet(model, &rot);
    t = MiniLerp(0.0f, 1.0f, time, duration);
    newPos.x = MiniBezier(start->x, control->x, end->x, t);
    newPos.y = pos.y;
    newPos.z = MiniBezier(start->z, control->z, end->z, t);
    pos.x -= newPos.x;
    pos.z -= newPos.z;
    newRot.y = -(180.0 * (atan2(pos.x, -pos.z) / M_PI));
    if (rot.y - newRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - newRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    newRot.x = rot.x;
    newRot.y = MiniAverage(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelPosSetV(model, &newPos);
    Hu3DModelRotSetV(model, &newRot);
}

void MiniModelTurn(HU3D_MODELID model, float rotY)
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
    newRot.y = MiniAverage(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelRotSetV(model, &newRot);
}

/* Walks a model from start to end over duration, turning it to face its heading; afterwards settles it to rotY. */
void MiniModelMoveLineTurn(HU3D_MODELID model, HuVecF *start, HuVecF *end, float time, float duration, float rotY)
{
    if (time <= duration) {
        MiniModelMoveLine(model, start, end, time, duration);
    } else {
        MiniModelTurn(model, rotY);
    }
}

/* Bezier twin of MiniModelMoveLineTurn: moves along the bezier while time <= duration, then settles at rotY. */
void MiniModelMoveCurveTurn(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, float time, float duration, float rotY)
{
    if (time <= duration) {
        MiniModelMoveCurve(model, start, control, end, time, duration);
    } else {
        MiniModelTurn(model, rotY);
    }
}

/* Shows window idx with HuWinDispOn when idx is 0, otherwise opens it with HuWinExOpen (0x1CA6C). */
void fn_1_1CA6C(s16 arg1)
{
    s16 *ids;

    ids = MiniMesWin.ids;
    if (arg1 == 0) {
        HuWinDispOn(ids[arg1]);
    } else {
        HuWinExOpen(ids[arg1]);
    }
}

/* Hides window idx with HuWinDispOff when idx is 0, otherwise closes it with HuWinExClose (0x1CAD4). */
void fn_1_1CAD4(s16 arg1)
{
    s16 *ids;

    ids = MiniMesWin.ids;
    if (arg1 == 0) {
        HuWinDispOff(ids[arg1]);
    } else {
        HuWinExClose(ids[arg1]);
    }
}

/* Waits for the window message to end (with no human player it feeds eight COM keys first). */
void fn_1_1CB3C(s16 win)
{
    MDMINI_WINWORK *work = &MiniMesWin;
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
s16 fn_1_1CBC4(s16 win, s16 attr, s16 choices)
{
    MDMINI_WINWORK *work = &MiniMesWin;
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
void fn_1_1CC74(s16 win, u32 mess, s16 speed, s16 flag)
{
    MDMINI_WINWORK *work = &MiniMesWin;

    HuWinAttrReset(work->ids[win], HUWIN_ATTR_ALIGN_CENTER | HUWIN_ATTR_ALIGN_RIGHT);
    if (flag == 0) {
        HuWinAttrSet(work->ids[win], HUWIN_ATTR_ALIGN_CENTER);
    } else if (flag == 1) {
        HuWinAttrSet(work->ids[win], HUWIN_ATTR_ALIGN_RIGHT);
    }
    HuWinMesSet(work->ids[win], mess);
    HuWinMesSpeedSet(work->ids[win], speed);
}

/* Clears the home of window idx, then inserts message messNum at insertNo (0x1CD40). */
void fn_1_1CD40(s16 arg1, u32 arg2, s16 arg3)
{
    s16 *ids;

    ids = MiniMesWin.ids;
    HuWinHomeClear(ids[arg1]);
    HuWinInsertMesSet(ids[arg1], arg2, arg3);
}

void fn_1_1CDA8(s16 mode, s16 pad)
{
    HUWINID *ids;
    s16 mask;
    s16 i;

    mask = 0;
    ids = MiniMesWin.ids;
    ids[0x2A] = 0;
    switch (mode) {
    case 0:
        mask = 0xF;
        for (i = 0; i < 4; i++) {
            if (GwPlayerConf[i].iscom == 0) {
                break;
            }
        }
        if (i == 4) {
            ids[0x2A] = 1;
        }
        break;
    case 1:
        for (i = 0; i < 4; i++) {
            if (GwPlayerConf[i].iscom == 0) {
                mask |= 1 << GwPlayerConf[i].padNo;
            }
        }
        if (mask == 0) {
            ids[0x2A] = 1;
        }
        break;
    case 2:
        ids[0x2A] = 1;
        break;
    case 3:
        mask = 1 << pad;
        break;
    }
    for (i = 0; i < 3; i++) {
        HuWinActivePadSet(ids[i], mask);
    }
}

/* Sets the priority of the three windows in MiniMesWin to arg1 (0x1CF38). */
void fn_1_1CF38(s16 arg1)
{
    s16 *ids;
    s16 i;

    ids = MiniMesWin.ids;
    for (i = 0; i < 3; i++) {
        HuWinPriSet(ids[i], arg1);
    }
}

/* Sets the positive mesRect fields of window MiniMesWin[arg1] (0x1CF9C). */
void fn_1_1CF9C(s16 arg1, s16 arg2, s16 arg3, s16 arg4, s16 arg5)
{
    HUWIN *win;

    win = &winData[MiniMesWin.ids[arg1]];
    if (arg2 > 0) {
        win->mesRectX = arg2;
    }
    if (arg3 > 0) {
        win->mesRectY = arg3;
    }
    if (arg4 > 0) {
        win->mesRectW = arg4;
    }
    if (arg5 > 0) {
        win->mesRectH = arg5;
    }
}

void MiniMesWinInit(s16 prio)
{
    MDMINI_WINWORK *work = &MiniMesWin;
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
    fn_1_1CDA8(3, 0);
    if (prio >= 0) {
        fn_1_1CF38(prio);
    }
}

/* Opens the message window (window 0) once and sets its text; align 0 centers, 1 right-aligns. */
void MiniHelpWinSet(u32 mess, s16 align)
{
    MDMINI_WINWORK *work = &MiniMesWin;

    if (work->msgWin == -1) {
        fn_1_1CA6C(0);
        work->msgWin = 0;
        work->msgMess = -1;
    }
    if (work->msgMess != mess) {
        fn_1_1CC74(0, mess, 0, align);
        work->msgMess = mess;
    }
}

/* Closes the message window opened by MiniHelpWinSet. */
void MiniHelpWinClose(void)
{
    MDMINI_WINWORK *work = &MiniMesWin;

    if (work->msgWin != -1) {
        fn_1_1CAD4(work->msgWin);
    }
    work->msgWin = -1;
    work->msgMess = -1;
}

/* Makes window `win` (1 or 2) the current one: closes the previous one, opens this one. */
void fn_1_1D33C(s16 win)
{
    MDMINI_WINWORK *work = &MiniMesWin;
    s16 i;

    if (win <= 0 || win >= 3) {
        return;
    }
    if (work->curWin != -1 && work->curWin != win) {
        fn_1_1CAD4(work->curWin);
    }
    if (work->curWin == -1 || work->curWin != win) {
        fn_1_1CA6C(win);
        work->curWin = win;
        work->curMess = -1;
        for (i = 0; i < 4; i++) {
            work->unk14[i] = -1;
        }
    }
}

/* Closes the window opened by MiniMesShow and resets its state. */
void MiniMesWinClose(void)
{
    MDMINI_WINWORK *work = &MiniMesWin;
    s16 i;

    if (work->curWin != -1) {
        fn_1_1CAD4(work->curWin);
    }
    work->curWin = -1;
    work->curMess = -1;
    for (i = 0; i < 4; i++) {
        work->unk14[i] = -1;
    }
}

/* Waits for the current window's message; with no human player it also feeds eight COM keys. */
void MiniMesKeyWait(void)
{
    MDMINI_WINWORK *work = &MiniMesWin;

    if (work->curWin != -1) {
        fn_1_1CB3C(work->curWin);
    }
}

/* Runs a choice on the current window; noCancel == 0 forbids cancelling. Returns dflt on cancel. */
s16 MiniMesChoiceGet(s16 noCancel, s16 dflt)
{
    MDMINI_WINWORK *work = &MiniMesWin;

    if (work->curWin != -1) {
        return fn_1_1CBC4(work->curWin, noCancel, dflt);
    }
    return 0;
}

/* Opens window `win` (1 or 2) if it is not the current one, then sets message `mess` once. */
void MiniMesShow(s16 win, u32 mess, s16 speed, s16 align)
{
    MDMINI_WINWORK *work = &MiniMesWin;

    if (win <= 0 || win >= 3) {
        return;
    }
    fn_1_1D33C(win);
    if (work->curMess != mess) {
        fn_1_1CC74(win, mess, speed, align);
        work->curMess = mess;
    }
}

/* Opens window `win` (1 or 2) as in MiniMesShow, then sets insert message `mess` in slot `insert`. */
void MiniMesInsert(s16 win, u32 mess, s16 insert)
{
    MDMINI_WINWORK *work = &MiniMesWin;

    if (win <= 0 || win >= 3) {
        return;
    }
    fn_1_1D33C(win);
    if (work->unk14[insert] != mess) {
        fn_1_1CD40(win, mess, insert);
        work->curMess = -1;
        work->unk14[insert] = mess;
    }
}

/* Builds the camera view matrix of the hook model and the screen scale factors from the fov. */
void MiniScreenMtxSet(void)
{
    HU3D_CAMERA *cam = &Hu3DCamera[Hu3DCameraNo];

    C_MTXLookAt(MiniScreenMtx, &cam->pos, &cam->up, &cam->target);
    MiniScaleX = 1.2f * (sin(M_PI * (cam->fov / 2.0f) / 180.0) / cos(M_PI * (cam->fov / 2.0f) / 180.0));
    MiniScaleY = sin(M_PI * (cam->fov / 2.0f) / 180.0) / cos(M_PI * (cam->fov / 2.0f) / 180.0);
}

/* Projects a world position to screen space (0..1 in x and y) with the matrix of MiniScreenMtxSet. */
void MiniScreenPosGet(Vec *in, Vec *out)
{
    Vec view;
    float scaleX;
    float scaleY;

    PSMTXMultVec(MiniScreenMtx, in, &view);
    scaleX = MiniScaleX * view.z;
    scaleY = MiniScaleY * view.z;
    out->x = (320.0f + view.x * (320.0f / -scaleX)) / 640.0f;
    out->y = (240.0f + view.y * (240.0f / scaleY)) / 480.0f;
    out->z = 0.0f;
}

/* Draw hook of the setup-scene particle model: rebuilds the quad corner table (and in type mode the screen space
 * texture coordinates of the framebuffer copy) of every live particle, then draws the display list. */
void MiniParticleDraw(HU3D_MODEL *model, Mtx *mtx)
{
    MDMINI_FXP *p;
    MDMINI_FXENT *ent;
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
    float tex[4][2];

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
        MiniScreenMtxSet();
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
                MiniScreenPosGet((Vec *)((u8 *)pos + j * 12), &scr);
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
    DCFlushRangeNoSync(p->ent, p->cnt * sizeof(MDMINI_FXENT));
    DCFlushRangeNoSync(p->buf14, p->cnt * 12 * 4);
    DCFlushRangeNoSync(p->buf18, p->cnt * 8 * 4);
    DCFlushRangeNoSync(p->buf1C, p->cnt * 8 * 4);
    if (p->type != 0) {
        HuSprTexLoad(p->anim, 0, 0, GX_CLAMP, GX_CLAMP, GX_LINEAR);
        Hu3DTexLoad(MiniFbCopyBuf, 320, 240, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE, GX_TEXMAP1);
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
        GXSetArray(GX_VA_CLR0, (u8 *)p->ent + 0x28, sizeof(MDMINI_FXENT));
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
        GXSetArray(GX_VA_CLR0, (u8 *)p->ent + 0x28, sizeof(MDMINI_FXENT));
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

/* Corners of a particle. */
HuVecF MiniQuadPos[4] = {
    { -0.5f, 0.5f, 0.0f },
    { 0.5f, 0.5f, 0.0f },
    { 0.5f, -0.5f, 0.0f },
    { -0.5f, -0.5f, 0.0f },
};

/* Creates the hook model that draws the setup-scene particles: maxCnt quads with per particle state (MDMINI_FXENT)
 * and a display list of four index tuples per quad. type selects the larger display list (and is forced to 0 until
 * the screen copy texture MiniFbCopyBuf exists). Returns the model id. */
s16 MiniParticleCreate(ANIMDATA *anim, s16 maxCnt, HU3D_PARTICLE_HOOK hook, u8 type)
{
    HU3D_MODELID modelId = -1;
    HU3D_MODEL *model = NULL;
    MDMINI_FXP *p = NULL;
    MDMINI_FXENT *ent = NULL;
    float *buf1 = NULL;
    float *buf2 = NULL;
    s16 i;
    s16 idx;

    if (!MiniFbCopyBuf) {
        type = 0;
    }
    modelId = Hu3DHookFuncCreate(MiniParticleDraw);
    model = &Hu3DData[modelId];
    p = HuMemDirectMallocNum(HEAP_DATA, 0xA0, model->mallocNo);
    model->hookData = p;
    memset(p, 0, 0xA0);
    ent = HuMemDirectMallocNum(HEAP_DATA, maxCnt * sizeof(MDMINI_FXENT), model->mallocNo);
    p->ent = ent;
    memset(ent, 0, maxCnt * sizeof(MDMINI_FXENT));
    p->cnt = maxCnt;
    p->anim = anim;
    p->attr = 0;
    p->hook = hook;
    p->type = type;
    memcpy(p->corners, MiniQuadPos, sizeof(p->corners));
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

/* Copies the 640x480 framebuffer into MiniFbCopyBuf when that buffer is set (0x1EDDC). */
void fn_1_1EDDC(void)
{
    if ((u32) MiniFbCopyBuf != 0) {
        Hu3DFbCopyExec(0, 0, 0x280, 0x1E0, 4, 1, MiniFbCopyBuf);
    }
}

void fn_1_1EE34(s16 arg)
{
    MiniFbCopyBuf = NULL;
    if (arg != -1) {
        MiniFbCopyBuf = HuMemDirectMallocNum(0, GXGetTexBufferSize(320, 240, 4, 0, 0), HU_MEMNUM_OVL);
        Hu3DLayerHookSet(arg, (HU3D_LAYER_HOOK)fn_1_1EDDC);
    }
}
