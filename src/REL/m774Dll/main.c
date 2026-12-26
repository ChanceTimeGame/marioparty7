#include "REL/m774dll.h"

HUPROCESS *lbl_1_bss_210;
s32 lbl_1_bss_20C;
s32 lbl_1_bss_208;
s32 lbl_1_bss_204;
s32 lbl_1_bss_200;
s32 lbl_1_bss_1FC;
s32 lbl_1_bss_1F8;
s32 lbl_1_bss_1E8[4];
s32 lbl_1_bss_1D8[4];
s32 lbl_1_bss_1C8[4];
s32 lbl_1_bss_1B4[5];
void *lbl_1_bss_1B0;
f32 lbl_1_bss_1AC;
Vec lbl_1_bss_194[2];
s32 lbl_1_bss_190;
M774VP lbl_1_bss_0[20];

OMCAMERAVIEW lbl_1_data_0 = { { 0.0f, 0.0f, 0.0f }, { -10.0f, 0.0f, 0.0f }, 1200.0f };
Vec lbl_1_data_1C = { 0.0f, 800.0f, 0.0f };
Vec lbl_1_data_28 = { 0.0f, 0.0f, 0.0f };
M774SETUP lbl_1_data_34 = { { 0xFF, 0xFF, 0xFF, 0xFF }, { 0, 1, 0, 20.0f, 5000.0f, { 0xC0, 0xC0, 0xC0, 0x00 } }, -1, { 0 } };
s32 lbl_1_data_68[18] = { 0xFFFF, 0x30, 0x50, 0x68, 0x73, 0x7F, 0x456D8000, 0x45160000, 0x44E10000 };
MGSEQPARAM lbl_1_data_B0
    = { 300, 0, fn_1_390, fn_1_3CC, fn_1_6EC, fn_1_798, fn_1_934, fn_1_9EC, fn_1_BDC, fn_1_CC8, fn_1_D38 };

#pragma auto_inline off


void ObjectSetup(void)
{
    s32 i;
    void *data;

    lbl_1_bss_204 = -1;
    lbl_1_bss_200 = -1;
    lbl_1_bss_1FC = -1;
    lbl_1_bss_1F8 = -1;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_1E8[i] = -1;
        lbl_1_bss_1D8[i] = 0;
        lbl_1_bss_1C8[i] = 0;
    }
    for (i = 0; i < 5; i++) {
        lbl_1_bss_1B4[i] = 0;
    }
    lbl_1_bss_1AC = 641.0f;
    fn_1_E6C();
    lbl_1_bss_210 = omInitObjMan(0x32, 0x2000);
    omGameSysInit(lbl_1_bss_210);
    MgSeqCreate(&lbl_1_data_B0);
    MgSeqModeHookAdd(4, (MGSEQFUNC)fn_1_74C);
    fn_1_1C98(lbl_1_bss_210);
    fn_1_1D60(lbl_1_bss_210, &lbl_1_data_1C, &lbl_1_data_28, &lbl_1_data_34.color);
    fn_1_2448(lbl_1_bss_210, 3, 45.0f, 20.0f, 20000.0f, 0.0f, &lbl_1_data_0);
    lbl_1_bss_1B0 = HuDataSelHeapReadNum(0x980008, 0x10000000, 2);
    data = HuDataSelHeapReadNum(0x980007, 0x10000000, 2);
    fn_1_39EC(fn_1_3094(), data);
    fn_1_314C(fn_1_1004);
    fn_1_31E8(1, 0.0f, 0.0f, 320.0f, 480.0f);
    fn_1_31E8(2, 320.0f, 0.0f, 320.0f, 480.0f);
    fn_1_4574(lbl_1_bss_210, lbl_1_data_68);
    fn_1_F268(lbl_1_bss_210);
    fn_1_79E4(lbl_1_bss_210);
    fn_1_9A1C(lbl_1_bss_210);
    fn_1_D100(lbl_1_bss_210);
}

/* Mode 0: nothing to set up, advance at once. */
void fn_1_390(s16 mode, s16 frame)
{
    if (fn_1_D60(mode, frame) == 0) {
        MgSeqModeNext();
    }
}

/* Mode 1: intro. Fades the circle mask (lbl_1_bss_1AC) in, waits for the object ready flags. */
void fn_1_3CC(s16 mode, s16 frame)
{
    f32 t;
    s32 total = 90;

    if (fn_1_D60(mode, frame) != 0) {
        return;
    }
    if (frame == 0) {
        lbl_1_bss_20C = 0;
    }
    switch (lbl_1_bss_20C) {
        case 0:
            lbl_1_bss_20C++;
            lbl_1_bss_208 = 0;
            lbl_1_bss_200 = HuAudFXPlay(0x74E);
            lbl_1_bss_1FC = HuAudFXPlay(0x74F);
            MgSeqModeChangeOff();
            break;
        case 1:
            lbl_1_bss_20C++;
            lbl_1_bss_208 = 0;
        case 2:
            if (fn_1_1724(0) == 0) {
                break;
            }
            lbl_1_bss_20C++;
            lbl_1_bss_208 = 0;
            if (lbl_1_bss_1FC != -1) {
                HuAudFXFadeOut(lbl_1_bss_1FC, 1000);
                lbl_1_bss_1FC = -1;
            }
        case 3:
            t = (f32)lbl_1_bss_208 * (1.0 / (f32)total);
            t = sin(M_PI * (90.0 * t) / 180.0);
            lbl_1_bss_1AC = 641.0 - 321.0 * t;
            if (++lbl_1_bss_208 <= total) {
                break;
            }
            lbl_1_bss_20C++;
            lbl_1_bss_208 = 0;
            lbl_1_bss_1AC = 320.0f;
        case 4:
            if (fn_1_1724(1) != 0) {
                if (++lbl_1_bss_208 >= 30) {
                    MgSeqModeNext();
                }
            }
            break;
    }
}

/* Mode 2: start the BGM once. */
void fn_1_6EC(s16 mode, s16 frame)
{
    if (fn_1_D60(mode, frame) == 0 && lbl_1_bss_204 == -1) {
        lbl_1_bss_204 = HuAudBGMPlay(0x44);
    }
}

/* Mode change hook for mode 4. */
s32 fn_1_74C(s16 mode, s16 frame)
{
    if (fn_1_D60(mode, frame) == 0) {
        frame == 0;
    }
}

/*
 * Mode 3: the race. Every frame the two racers are visited in random order; the first one
 * whose Z (lbl_1_bss_194[i].z) has reached 10450 wins: lbl_1_bss_1E8[i] = lbl_1_bss_1C8[i].
 */
void fn_1_798(s16 mode, s16 frame)
{
    s32 order[2] = { 0, 1 };
    s32 i;
    s32 j;
    s32 idx;
    s32 found = 0;
    s32 swap;
    s32 tmp;

    if (fn_1_D60(mode, frame) == 0) {
        for (i = 0; i < 10; i++) {
            for (j = 0; j < 2; j++) {
                swap = (s32)(2 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF)));
                tmp = order[j];
                order[j] = order[swap];
                order[swap] = tmp;
            }
        }
        for (i = 0; i < 2; i++) {
            idx = order[i];
            if (lbl_1_bss_194[idx].z >= 10450.0) {
                lbl_1_bss_1E8[idx] = lbl_1_bss_1C8[idx];
                found = 1;
                break;
            }
        }
        if (found) {
            MgSeqModeNext();
        }
    }
}

/* Mode 4: stop the BGM and the intro sound. */
void fn_1_934(s16 mode, s16 frame)
{
    if (fn_1_D60(mode, frame) == 0 && frame == 0) {
        if (lbl_1_bss_204 != -1) {
            HuAudSStreamFadeOut(lbl_1_bss_204, 1000);
            lbl_1_bss_204 = -1;
        }
        if (lbl_1_bss_200 != -1) {
            HuAudFXStop(lbl_1_bss_200);
            lbl_1_bss_200 = -1;
        }
    }
}

/* Mode 5: wipe out, reload the camera motion, wipe in. */
void fn_1_9EC(s16 mode, s16 frame)
{
    s32 done = 0;

    if (fn_1_D60(mode, frame) != 0) {
        return;
    }
    if (frame == 0) {
        lbl_1_bss_20C = 0;
    }
    switch (lbl_1_bss_20C) {
        case 0:
            lbl_1_bss_20C++;
            lbl_1_bss_208 = 0;
        case 1:
            fn_1_D84();
            fn_1_173C(2);
            lbl_1_bss_20C++;
        case 2:
            if (fn_1_DC0() != 0) {
                break;
            }
            lbl_1_bss_20C++;
            lbl_1_bss_208 = 0;
            lbl_1_bss_1AC = 641.0f;
            fn_1_39EC(1, lbl_1_bss_1B0);
            fn_1_173C(3);
            break;
        case 3:
            fn_1_E00();
            lbl_1_bss_1F8 = HuAudFXPlay(0x74F);
            lbl_1_bss_20C++;
        case 4:
            if (fn_1_E34() != 0) {
                break;
            }
            lbl_1_bss_20C++;
            lbl_1_bss_208 = 0;
        case 5:
            lbl_1_bss_20C++;
        case 6:
            done = 1;
            break;
    }
    if (done) {
        MgSeqModeNext();
    }
}

const f32 lbl_1_rodata_88[11] = {
    0.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f, 45.0f, 4.48e-43f,
    6.73e-43f, 0.0f, 0.0f,
};
Vec lbl_1_data_F4 = {
    0.5f, -1.0f, -0.5f,
};
s32 lbl_1_data_100[4] = { 1, 2, 4, 8 };
s32 lbl_1_data_110[4] = { 1, 2, 4, 8 };

/* Mode 6: result. Racer 0 (the player) winning gives +10 to GwPlayer[0].unk32. */
void fn_1_BDC(s16 mode, s16 frame)
{
    s32 won;
    s32 i;
    s16 newCoin;
    s16 coin;

    if (fn_1_D60(mode, frame) == 0 && frame == 0) {
        won = 0;
        for (i = 0; i < 1; i++) {
            if (lbl_1_bss_1E8[i] >= 0) {
                coin = GwPlayer[i].mgCoinBonus;
                newCoin = coin + 10;
                if (!_CheckFlag(0x10010)) {
                    GwPlayer[i].mgCoinBonus = newCoin;
                }
                won = 1;
            }
        }
        if (won) {
            HuAudJinglePlay(0x68);
        } else {
            HuAudJinglePlay(0x69);
        }
    }
}

/* Mode 7: fade the wipe sound. */
void fn_1_CC8(s16 mode, s16 frame)
{
    if (fn_1_D60(mode, frame) == 0 && lbl_1_bss_1F8 != -1) {
        HuAudFXFadeOut(lbl_1_bss_1F8, 1000);
        lbl_1_bss_1F8 = -1;
    }
}

/* Mode 8: cleanup. */
void fn_1_D38(s16 mode, s16 frame)
{
    fn_1_9B04();
    fn_1_7AE0();
    fn_1_F2F0();
}

s32 fn_1_D60(s16, s16)
{
    fn_1_E6C();
    return 0;
}

void fn_1_D84(void)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
}

s32 fn_1_DC0(void)
{
    if (WipeCheckEnd()) {
        return 1;
    }
    fn_1_173C(4);
    return 0;
}

void fn_1_E00(void)
{
    WipeCreate(1, 5, 60);
    fn_1_1758(4);
}

s32 fn_1_E34(void)
{
    if (WipeCheckEnd()) {
        return 1;
    }
    return 0;
}

void fn_1_E6C(void)
{
    lbl_1_bss_190 = 0;
}
/* Queues a bounding sphere for camera mask (visibility test by the camera update hook). */
void fn_1_E80(u32 mask, f32 x, f32 y, f32 z, f32 radius)
{
    M774CAM *cam;
    M774VP *vp;

    if (lbl_1_bss_190 < 20) {
        cam = fn_1_30BC(mask);
        if (cam != NULL) {
            vp = &lbl_1_bss_0[lbl_1_bss_190++];
            vp->mask = mask;
            vp->x = x;
            vp->y = y;
            vp->z = z;
            vp->radius = radius;
        }
    }
}

/* Interpolates two camera states (position, rotation, zoom). */
void fn_1_F44(M774CAMSTATE *a, M774CAMSTATE *b, M774CAMSTATE *out, f32 t)
{
    fn_1_62EC(&a->pos, &b->pos, t, &out->pos);
    out->rot.x = fn_1_5E18(a->rot.x, b->rot.x, t);
    out->rot.y = fn_1_5E18(a->rot.y, b->rot.y, t);
    out->rot.z = fn_1_5E18(a->rot.z, b->rot.z, t);
    out->zoom = a->zoom + t * (b->zoom - a->zoom);
}

/* Camera manager update hook (installed with fn_1_314C), run per camera. Mode 1 intro camera: waits 120 frames, then the
 * camera motion (flags 0 and 1), then eases the camera onto the racer position (bss_194[cam], 100 behind, not before the end
 * pose Z). It also sets the viewport (mask 1 left half, mask 2 right half behind the circle mask bss_1AC), the aspect, and
 * places the shadow camera so that the registered spheres fit. */
void fn_1_1004(OMOBJ *obj, s32 mask, s32 cam)
{
    s32 frames = 30;
    f32 off = -100.0f;
    M774CAMWORK *work = obj->data;
    M774CAM *c = &work->cam[cam];
    Vec *center = &c->view.center;
    Vec *endCenter = &c->viewEnd.center;
    f32 w;
    f32 endZ;
    f32 x = 0.0f;
    f32 y = 0.0f;
    f32 h;
    f32 t;
    f32 aw;
    f32 ah;
    f32 cw;
    Vec target;
    Vec rot;
    Vec pos;
    Vec tmp;
    M774FITPARAMS params;
    Mtx mxy;
    Mtx mx;
    Mtx my;
    Mtx mz;
    f32 dist;
    w = 640.0f;
    h = 480.0f;

    switch (work->initDone) {
    case 0:
        work->initDone++;
        work->unkBA4 = 0;
        fn_1_34E0(&lbl_1_data_F4);
        Hu3DShadowMultiCreate(work->unk8, 1.0f, 50000.0f, (s16)work->mask);
        Hu3DShadowMultiSizeSet(0xF0, (s16)work->mask);
        Hu3DShadowMultiTPLvlSet(0.6f, (s16)work->mask);
        Hu3DShadowMultiColSet(0, 0, 0, (s16)work->mask);
        break;
    }
    switch (c->state) {
    case 0:
        c->state++;
        c->timer = 0;
        c->unkA0 = 0.01f;
    case 1:
        if (++c->timer < 0x78) {
            break;
        }
        c->state++;
        c->timer = 0;
        fn_1_173C(0);
    case 2:
        if (fn_1_3F44(mask) != 0) {
            break;
        }
        c->state++;
        c->timer = 0;
        fn_1_173C(1);
    case 3:
        t = (f32)c->timer * (1.0 / (f32)frames);
        target = lbl_1_bss_194[cam];
        target.y = endCenter->y;
        target.z += off;
        endZ = endCenter->z;
        if (target.z < endZ) {
            target.z = endZ;
        }
        fn_1_62EC(endCenter, &target, t, center);
        if (++c->timer < frames) {
            break;
        }
        c->state++;
        c->timer = 0;
    case 4:
        if (fn_1_1724(3) != 0) {
            c->state++;
            c->timer = 0;
            break;
        }
        target = lbl_1_bss_194[cam];
        target.y = endCenter->y;
        target.z += off;
        endZ = endCenter->z;
        if (target.z < endZ) {
            target.z = endZ;
        }
        fn_1_62EC(center, &target, 0.1f, center);
        break;
    }
    switch (mask) {
    case 1:
        x = 0.0f;
        y = 0.0f;
        w = lbl_1_bss_1AC - 1.0;
        h = 480.0f;
        break;
    case 2:
        x = (s32)(1.0 + lbl_1_bss_1AC);
        y = 0.0f;
        w = 640.0 - x;
        h = 480.0f;
        break;
    }
    fn_1_31E8(mask, x, y, w, h);
    if (w > 0.0) {
        if ((u32)mask == 1) {
            aw = 0.9f * w;
            ah = h;
        } else {
            cw = 319.0f;
            aw = 0.9f * cw;
            ah = 480.0f;
        }
        fn_1_3174(mask, aw / ah);
        if (lbl_1_bss_190 > 0) {
            params = *(M774FITPARAMS *)lbl_1_rodata_88;
            rot.x = 90.0f;
            rot.y = 0.0f;
            rot.z = 0.0f;
            params.fov = 0.017453292f * work->unk8;
            params.width = (s32)w;
            params.height = (s32)h;
            PSMTXRotRad(mx, 'x', 0.017453292f * rot.x);
            PSMTXRotRad(my, 'y', 0.017453292f * rot.y);
            PSMTXRotRad(mz, 'z', 0.017453292f * rot.z);
            PSMTXConcat(my, mx, mx);
            PSMTXConcat(mx, mz, mxy);
            PSMTXMultVecSR(mxy, &params.direction, &params.direction);
            PSMTXMultVecSR(mxy, &params.up, &params.up);
            dist = fn_1_3FC8(mask, &params, (M774FITSPHERE *)lbl_1_bss_0, lbl_1_bss_190, &pos);
            PSVECAdd(&pos, &params.direction, &tmp);
            Hu3DShadowMultiPosSet(&pos, &params.up, &tmp, (s16)mask);
        }
    }
}

/* Flags: lbl_1_bss_1B4[idx], set by the objects and polled by the modes. */
s32 fn_1_1724(s32 idx)
{
    return lbl_1_bss_1B4[idx];
}

void fn_1_173C(s32 idx)
{
    lbl_1_bss_1B4[idx] = 1;
}

void fn_1_1758(s32 idx)
{
    lbl_1_bss_1B4[idx] = 0;
}

s32 fn_1_1774(s32 idx)
{
    return lbl_1_data_100[idx & 3];
}

s32 fn_1_1790(s32 idx)
{
    return lbl_1_data_110[idx & 3];
}

/* Returns 1 if the world position projects inside the 576x480 screen. */
#pragma auto_inline on
s32 fn_1_17AC(s32 cam, Vec *pos)
{
    Vec screen;

    Hu3D3Dto2D(pos, cam, &screen);
    if (screen.x < 0.0) {
        return 0;
    }
    if (screen.x > 576.0f) {
        return 0;
    }
    if (screen.y < 0.0) {
        return 0;
    }
    if (screen.y > 480.0f) {
        return 0;
    }
    return 1;
}
#pragma auto_inline off

/* Returns 1 if any of 5 sample points of a box around pos is on screen for the camera. */
#pragma auto_inline on
s32 fn_1_1868(s32 cam, Vec *pos, f32 sx, f32 sy, f32 sz)
{
    static const Vec offsets[5] = {
        { 0.0f, 0.0f, 0.0f }, { -1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f }, { -1.0f, -1.0f, -1.0f }, { 1.0f, -1.0f, -1.0f },
    };
    M774CAM *c = fn_1_30BC(cam);
    const Vec *off = offsets;
    Vec p;
    s32 n = 5;
    s32 i;

    if (c != NULL) {
        for (i = 0; i < n; i++, off++) {
            p.x = pos->x + off->x * sx;
            p.y = pos->y + off->y * sy;
            p.z = pos->z + off->z * sz;
            if (fn_1_17AC(cam, &p) != 0) {
                return 1;
            }
        }
    }
    return 0;
}
#pragma auto_inline off

/* Removes cameras from the mask for which the box around pos (+ offset) is off screen. */
u32 fn_1_19D4(u32 mask, Vec *pos, Vec *offset, f32 sx, f32 sy, f32 sz)
{
    u32 bit = 1;
    Vec p;
    s32 i;

    if (lbl_1_bss_1B4[3] == 0) {
        mask &= fn_1_3094();
    } else {
        mask &= 1;
    }
    if (offset == NULL) {
        p = *pos;
    } else {
        PSVECAdd(pos, offset, &p);
    }
    for (i = 0; i < 16; i++, bit <<= 1) {
        if (bit & mask) {
            if (fn_1_1868(bit, &p, sx, sy, sz) == 0) {
                mask &= ~bit;
            }
        }
    }
    return mask;
}
void fn_1_1BD8(s32 idx, Vec *pos)
{
    lbl_1_bss_194[idx] = *pos;
}

void fn_1_1C04(s32 idx, Vec *pos)
{
    *pos = lbl_1_bss_194[idx];
}

s32 fn_1_1C30(void)
{
    return MgSeqTimerValueGet();
}

s32 fn_1_1C50(s32 idx)
{
    return lbl_1_bss_1E8[idx];
}

void fn_1_1C68(s32 idx, s32 arg1, s32 arg2)
{
    idx &= 3;
    lbl_1_bss_1D8[idx] = arg1;
    lbl_1_bss_1C8[idx] = arg2;
}
