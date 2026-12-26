/* mdsing7dll: easing and model movement, message windows and the particle model. */
#include "dolphin.h"
#include "dolphin/math.h" /* no _half/_three of sqrtf: main.c has them */
#include "REL/mdsing7dll.h"

WinSlotWork SingMesWin;
Mtx SingScreenMtx;
f32 lbl_1_bss_F78;
f32 lbl_1_bss_F74;
void *lbl_1_bss_F70;

f32 fn_1_2CCE4(f32 p0, f32 p1, f32 p2, f32 t)
{
    f32 u = 1.0f - t;

    return p2 * (t * t) + (p0 * (u * u) + 2.0f * (p1 * (u * t)));
}

f32 SingAverage(f32 a, f32 b, s16 n) {
    if (a == b || n <= 1) {
        return b;
    }
    return (b + a * (f32)(n - 1)) / (f32)n;
}

f32 SingLerp(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (time / duration) * (end - start);
}

f32 SingEaseOut(f32 start, f32 end, f32 t, f32 dur) {
    if (t <= 0.0f) {
        return start;
    }
    if (t >= dur) {
        return end;
    }
    return start + (end - start) * sin(M_PI * (90.0f / dur * t) / 180.0);
}

float fn_1_2CEF4(float start, float end, float time, float maxTime)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= maxTime) {
        return start;
    }
    return start + (end - start) * sin(M_PI * (180.0f / maxTime * time) / 180.0);
}

float fn_1_2CFD0(float start, float end, float time, float maxTime)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= maxTime) {
        return start;
    }
    return start + (end - start) * sin(M_PI * (360.0f / maxTime * time) / 180.0);
}

float SingEaseIn(float start, float end, float time, float duration) {
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (end - start) * (1.0 - cos(M_PI * (90.0f / duration * time) / 180.0));
}

void fn_1_2D1A4(s16 *list, s16 num)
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

void SingModelMoveLine(HU3D_MODELID model, HuVecF *start, HuVecF *end, f32 time, f32 duration)
{
    HuVecF pos;
    HuVecF newPos;
    HuVecF rot;
    HuVecF newRot;

    Hu3DModelPosGet(model, &pos);
    Hu3DModelRotGet(model, &rot);
    newPos.x = SingLerp(start->x, end->x, time, duration);
    newPos.y = pos.y;
    newPos.z = SingLerp(start->z, end->z, time, duration);
    pos.x -= newPos.x;
    pos.z -= newPos.z;
    newRot.y = -(180.0 * (atan2(pos.x, -pos.z) / 3.141592653589793));
    if (rot.y - newRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - newRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    newRot.x = rot.x;
    newRot.y = SingAverage(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelPosSetV(model, &newPos);
    Hu3DModelRotSetV(model, &newRot);
}

void SingModelMoveCurve(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, f32 time, f32 duration)
{
    f32 t;
    HuVecF pos;
    HuVecF newPos;
    HuVecF rot;
    HuVecF newRot;

    Hu3DModelPosGet(model, &pos);
    Hu3DModelRotGet(model, &rot);
    t = SingLerp(0.0f, 1.0f, time, duration);
    newPos.x = fn_1_2CCE4(start->x, control->x, end->x, t);
    newPos.y = pos.y;
    newPos.z = fn_1_2CCE4(start->z, control->z, end->z, t);
    pos.x -= newPos.x;
    pos.z -= newPos.z;
    newRot.y = -(180.0 * (atan2(pos.x, -pos.z) / M_PI));
    if (rot.y - newRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - newRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    newRot.x = rot.x;
    newRot.y = SingAverage(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelPosSetV(model, &newPos);
    Hu3DModelRotSetV(model, &newRot);
}

void SingModelTurn(HU3D_MODELID model, f32 rotY)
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
    newRot.y = SingAverage(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelRotSetV(model, &newRot);
}

void SingModelMoveLineTurn(HU3D_MODELID model, HuVecF *start, HuVecF *end, f32 time, f32 duration, f32 rotY)
{
    if (time <= duration) {
        SingModelMoveLine(model, start, end, time, duration);
    } else {
        SingModelTurn(model, rotY);
    }
}

void SingModelMoveCurveTurn(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, f32 time, f32 duration, f32 rotY)
{
    if (time <= duration) {
        SingModelMoveCurve(model, start, control, end, time, duration);
    } else {
        SingModelTurn(model, rotY);
    }
}

void fn_1_2E3CC(s16 win)
{
    HUWINID *ids = SingMesWin.winId;

    if (win == 0) {
        HuWinDispOn(ids[win]);
    } else {
        HuWinExOpen(ids[win]);
    }
}

void fn_1_2E434(s16 win)
{
    HUWINID *ids = SingMesWin.winId;

    if (win == 0) {
        HuWinDispOff(ids[win]);
    } else {
        HuWinExClose(ids[win]);
    }
}

void fn_1_2E49C(s16 win)
{
    WinSlotWork *work = &SingMesWin;
    s16 i;

    if (work->padFlag == 1) {
        for (i = 0; i < 8; i++) {
            HuWinComKeyWait(0x100, 0x100, 0x100, 0x100, 30);
        }
    }
    HuWinMesWait(work->winId[win]);
    HuWinComKeyReset();
}

s16 fn_1_2E524(s16 win, s16 attr, s16 choices)
{
    WinSlotWork *work = &SingMesWin;
    s16 choice;

    if (attr != 0) {
        HuWinAttrReset(work->winId[win], HUWIN_ATTR_NOCANCEL);
    } else {
        HuWinAttrSet(work->winId[win], HUWIN_ATTR_NOCANCEL);
    }
    choice = HuWinChoiceGet(work->winId[win], -1);
    if (choice == -1) {
        return choices;
    }
    return choice;
}

void fn_1_2E5D4(s16 win, u32 mess, s16 speed, s16 flag)
{
    WinSlotWork *work = &SingMesWin;

    HuWinAttrReset(work->winId[win], HUWIN_ATTR_ALIGN_CENTER | HUWIN_ATTR_ALIGN_RIGHT);
    if (flag == 0) {
        HuWinAttrSet(work->winId[win], HUWIN_ATTR_ALIGN_CENTER);
    } else if (flag == 1) {
        HuWinAttrSet(work->winId[win], HUWIN_ATTR_ALIGN_RIGHT);
    }
    HuWinMesSet(work->winId[win], mess);
    HuWinMesSpeedSet(work->winId[win], speed);
}

void fn_1_2E6A0(s16 win, u32 mess, s16 insert)
{
    HUWINID *ids = SingMesWin.winId;

    HuWinHomeClear(ids[win]);
    HuWinInsertMesSet(ids[win], mess, insert);
}

void fn_1_2E708(s16 mode, s16 pad)
{
    s16 mask = 0;
    WinSlotWork *work = &SingMesWin;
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
        HuWinActivePadSet(work->winId[i], mask);
    }
}

void fn_1_2E898(s16 prio)
{
    HUWINID *ids = SingMesWin.winId;
    s16 i;

    for (i = 0; i < 3; i++) {
        HuWinPriSet(ids[i], prio);
    }
}

void fn_1_2E8FC(s16 win, s16 x, s16 y, s16 w, s16 h)
{
    HUWIN *winP = &winData[SingMesWin.winId[win]];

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

void SingMesWinInit(s16 prio)
{
    WinSlotWork *work = &SingMesWin;
    s16 i;

    HuWinInit(0);
    work->winId[0] = HuWinExCreateFrame(16.0f, 346.0f, 0x220, 0x20, -1, 0);
    work->winId[1] = HuWinExCreateFrame(16.0f, 380.0f, 0xA0, 0x40, -1, 7);
    work->winId[2] = HuWinExCreateFrame(103.0f, 380.0f, 0xA0, 0x40, -1, 7);
    HuWinDispOff(work->winId[0]);
    HuWinDispOff(work->winId[1]);
    HuWinDispOff(work->winId[2]);
    HuWinAttrSet(work->winId[0], HUWIN_ATTR_UPAUSE);
    HuWinAttrSet(work->winId[1], HUWIN_ATTR_UPAUSE);
    HuWinAttrSet(work->winId[2], HUWIN_ATTR_UPAUSE);
    HuWinBGTPLvlSet(work->winId[0], 0.0f);
    work->cur = -1;
    work->unk08 = -1;
    work->unk10 = -1;
    work->unk0C = -1;
    for (i = 0; i < 4; i++) {
        work->unk14[i] = -1;
    }
    fn_1_2E708(3, 0);
    if (prio >= 0) {
        HUWINID *ids = SingMesWin.winId;
        s16 j;

        for (j = 0; j < 3; j++) {
            HuWinPriSet(ids[j], prio);
        }
    }
}

void SingHelpWinSet(u32 mess, s16 align)
{
    WinSlotWork *work = &SingMesWin;

    if (work->unk08 == -1) {
        fn_1_2E3CC(0);
        work->unk08 = 0;
        work->unk0C = -1;
    }
    if (work->unk0C != mess) {
        HUWINID *ids = SingMesWin.winId;

        HuWinAttrReset(ids[0], HUWIN_ATTR_ALIGN_CENTER | HUWIN_ATTR_ALIGN_RIGHT);
        if (align == 0) {
            HuWinAttrSet(ids[0], HUWIN_ATTR_ALIGN_CENTER);
        } else if (align == 1) {
            HuWinAttrSet(ids[0], HUWIN_ATTR_ALIGN_RIGHT);
        }
        HuWinMesSet(ids[0], mess);
        HuWinMesSpeedSet(ids[0], 0);
        work->unk0C = mess;
    }
}

void SingHelpWinClose(void) {
    WinSlotWork *work = &SingMesWin;
    HUWINID *tbl;
    s16 cur;

    if (work->unk08 != -1) {
        cur = work->unk08;
        tbl = (HUWINID *)&SingMesWin;
        if (cur == 0) {
            HuWinDispOff(tbl[cur]);
        } else {
            HuWinExClose(tbl[cur]);
        }
    }
    work->unk08 = -1;
    work->unk0C = -1;
}

void fn_1_2EC9C(s16 win)
{
    WinSlotWork *work = &SingMesWin;
    s16 i;

    if (win <= 0 || win >= 3) {
        return;
    }
    if (work->cur != -1 && work->cur != win) {
        fn_1_2E434(work->cur);
    }
    if (work->cur == -1 || work->cur != win) {
        fn_1_2E3CC(win);
        work->cur = win;
        work->unk10 = -1;
        for (i = 0; i < 4; i++) {
            work->unk14[i] = -1;
        }
    }
}

void SingMesWinClose(void) {
    WinSlotWork *work = &SingMesWin;
    s16 i;

    if (work->cur != -1) {
        fn_1_2E434(work->cur);
    }
    work->cur = -1;
    work->unk10 = -1;
    for (i = 0; i < 4; i++) {
        work->unk14[i] = -1;
    }
}

void SingMesKeyWait(void)
{
    WinSlotWork *work = &SingMesWin;

    if (work->cur != -1) {
        s16 win = work->cur;
        WinSlotWork *w = &SingMesWin;
        s16 i;

        if (w->padFlag == 1) {
            for (i = 0; i < 8; i++) {
                HuWinComKeyWait(0x100, 0x100, 0x100, 0x100, 30);
            }
        }
        HuWinMesWait(w->winId[win]);
        HuWinComKeyReset();
    }
}

s16 SingMesChoiceGet(s16 noCancel, s16 dflt)
{
    WinSlotWork *work = &SingMesWin;

    if (work->cur != -1) {
        s16 win = work->cur;
        HUWINID *ids = SingMesWin.winId;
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

void SingMesShow(s16 win, u32 mess, s16 speed, s16 align)
{
    WinSlotWork *work = &SingMesWin;
    s16 i;

    if (win <= 0 || win >= 3) {
        return;
    }
    {
        WinSlotWork *w = &SingMesWin;

        if (win > 0 && win < 3) {
            if (w->cur != -1 && w->cur != win) {
                fn_1_2E434(w->cur);
            }
            if (w->cur == -1 || w->cur != win) {
                fn_1_2E3CC(win);
                w->cur = win;
                w->unk10 = -1;
                for (i = 0; i < 4; i++) {
                    w->unk14[i] = -1;
                }
            }
        }
    }
    if (work->unk10 != mess) {
        HUWINID *ids = SingMesWin.winId;

        HuWinAttrReset(ids[win], HUWIN_ATTR_ALIGN_CENTER | HUWIN_ATTR_ALIGN_RIGHT);
        if (align == 0) {
            HuWinAttrSet(ids[win], HUWIN_ATTR_ALIGN_CENTER);
        } else if (align == 1) {
            HuWinAttrSet(ids[win], HUWIN_ATTR_ALIGN_RIGHT);
        }
        HuWinMesSet(ids[win], mess);
        HuWinMesSpeedSet(ids[win], speed);
        work->unk10 = mess;
    }
}

void SingMesInsert(s16 win, u32 mess, s16 insert)
{
    WinSlotWork *work = &SingMesWin;
    s16 i;

    if (win <= 0 || win >= 3) {
        return;
    }
    {
        WinSlotWork *w = &SingMesWin;

        if (win > 0 && win < 3) {
            if (w->cur != -1 && w->cur != win) {
                fn_1_2E434(w->cur);
            }
            if (w->cur == -1 || w->cur != win) {
                fn_1_2E3CC(win);
                w->cur = win;
                w->unk10 = -1;
                for (i = 0; i < 4; i++) {
                    w->unk14[i] = -1;
                }
            }
        }
    }
    if (work->unk14[insert] != mess) {
        HUWINID *ids = SingMesWin.winId;

        HuWinHomeClear(ids[win]);
        HuWinInsertMesSet(ids[win], mess, insert);
        work->unk10 = -1;
        work->unk14[insert] = mess;
    }
}

void SingScreenMtxSet(void)
{
    HU3D_CAMERA *cam = &Hu3DCamera[Hu3DCameraNo];

    C_MTXLookAt(SingScreenMtx, &cam->pos, &cam->up, &cam->target);
    lbl_1_bss_F78 = 1.2f * (sin(M_PI * (cam->fov / 2.0f) / 180.0) / cos(M_PI * (cam->fov / 2.0f) / 180.0));
    lbl_1_bss_F74 = sin(M_PI * (cam->fov / 2.0f) / 180.0) / cos(M_PI * (cam->fov / 2.0f) / 180.0);
}

void SingScreenPosGet(Vec *in, Vec *out)
{
    Vec view;
    float scaleX;
    float scaleY;

    PSMTXMultVec(SingScreenMtx, in, &view);
    scaleX = lbl_1_bss_F78 * view.z;
    scaleY = lbl_1_bss_F74 * view.z;
    out->x = (320.0f + view.x * (320.0f / -scaleX)) / 640.0f;
    out->y = (240.0f + view.y * (240.0f / scaleY)) / 480.0f;
    out->z = 0.0f;
}

void SingParticleDraw(HU3D_MODEL *model, Mtx *mtx)
{
    FxWork *p;
    FxEnt *ent;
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
        C_MTXLookAt(SingScreenMtx, &cam->pos, &cam->up, &cam->target);
        lbl_1_bss_F78 = 1.2f * (sin(M_PI * (cam->fov / 2.0f) / 180.0) / cos(M_PI * (cam->fov / 2.0f) / 180.0));
        lbl_1_bss_F74 = sin(M_PI * (cam->fov / 2.0f) / 180.0) / cos(M_PI * (cam->fov / 2.0f) / 180.0);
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
                PSMTXMultVec(SingScreenMtx, (Vec *)((u8 *)pos + j * 12), &view);
                sx = lbl_1_bss_F78 * view.z;
                sy = lbl_1_bss_F74 * view.z;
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
    DCFlushRangeNoSync(p->ent, p->cnt * sizeof(FxEnt));
    DCFlushRangeNoSync(p->buf14, p->cnt * 12 * 4);
    DCFlushRangeNoSync(p->buf18, p->cnt * 8 * 4);
    DCFlushRangeNoSync(p->buf1C, p->cnt * 8 * 4);
    if (p->type != 0) {
        HuSprTexLoad(p->anim, 0, 0, GX_CLAMP, GX_CLAMP, GX_LINEAR);
        Hu3DTexLoad(lbl_1_bss_F70, 320, 240, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE, GX_TEXMAP1);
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
        GXSetArray(GX_VA_CLR0, (u8 *)p->ent + 0x28, sizeof(FxEnt));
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
        GXSetArray(GX_VA_CLR0, (u8 *)p->ent + 0x28, sizeof(FxEnt));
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

float lbl_1_data_890[12] = {
    -0.5f, 0.5f, 0.0f,
    0.5f, 0.5f, 0.0f,
    0.5f, -0.5f, 0.0f,
    -0.5f, -0.5f, 0.0f,
};

s16 SingParticleCreate(ANIMDATA *anim, s16 maxCnt, HU3D_PARTICLE_HOOK hook, u8 type)
{
    HU3D_MODELID modelId = -1;
    HU3D_MODEL *model = NULL;
    FxWork *p = NULL;
    FxEnt *ent = NULL;
    float *buf1 = NULL;
    float *buf2 = NULL;
    s16 i;
    s16 idx;

    if (!lbl_1_bss_F70) {
        type = 0;
    }
    modelId = Hu3DHookFuncCreate(SingParticleDraw);
    model = &Hu3DData[modelId];
    p = HuMemDirectMallocNum(HEAP_DATA, 0xA0, model->mallocNo);
    model->hookData = p;
    memset(p, 0, 0xA0);
    ent = HuMemDirectMallocNum(HEAP_DATA, maxCnt * sizeof(FxEnt), model->mallocNo);
    p->ent = ent;
    memset(ent, 0, maxCnt * sizeof(FxEnt));
    p->cnt = maxCnt;
    p->anim = anim;
    p->attr = 0;
    p->hook = hook;
    p->type = type;
    memcpy(p->corners, lbl_1_data_890, sizeof(p->corners));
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

void fn_1_3073C(void)
{
    if (lbl_1_bss_F70) {
        Hu3DFbCopyExec(0, 0, 0x280, 0x1E0, 4, 1, lbl_1_bss_F70);
    }
}

void fn_1_30794(s16 arg)
{
    lbl_1_bss_F70 = NULL;
    if (arg != -1) {
        lbl_1_bss_F70 = HuMemDirectMallocNum(0, GXGetTexBufferSize(320, 240, 4, 0, 0), HU_MEMNUM_OVL);
        Hu3DLayerHookSet(arg, (HU3D_LAYER_HOOK)fn_1_3073C);
    }
}
