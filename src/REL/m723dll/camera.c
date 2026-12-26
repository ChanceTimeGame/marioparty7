/* m723: camera motion, shake and pose. */
#define MATH_CPLUSPLUS_INLINE /* sqrtf as the C++ files of the original have it */
#include "REL/m723dll.h"

extern M723CAMWORK lbl_1_bss_48;

/* Viewport rectangles (x, y, w, h) per camera. */
const f32 lbl_1_rodata_C58[16] = { 0.0f, 0.0f, 640.0f, 480.0f, 322.0f, 2.0f, 0.0f, 0.0f, 636.0f, 476.0f, 0.0f, 0.0f,
    636.0f, 476.0f, 0.0f, 0.0f };

/* Initial eye and target per camera. */
const f32 lbl_1_rodata_C98[24] = { -1782.0f, 1025.0f, 690.0f, 100.0f, 900.0f, 690.0f, -1859.0f, 714.0f, 571.0f, 100.0f,
    850.0f, 575.0f, -1859.0f, 714.0f, 571.0f, 100.0f, 850.0f, 575.0f, -1859.0f, 714.0f, 571.0f, 100.0f, 850.0f, 575.0f };

/* Camera setup: clear the camera work, create the camera and its viewport, add the update object. */
void fn_1_3B70(void)
{
    s32 i;
    s32 j;
    s32 k;
    s32 l;
    s32 mask;

    memset(&lbl_1_bss_48, 0, 0x94);
    for (i = 0; i < 16; i++) {
        lbl_1_bss_48.mot[i] = -1;
    }
    lbl_1_bss_48.motCnt = 0;
    for (j = 0; j < 1; j++) {
        fn_1_3ED0(j);
    }
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 45.0f, 20.0f, 200000.0f, 1.2f);
    for (k = 0, mask = 1; k < 1; k++, mask <<= 1) {
        Hu3DCameraViewportSet(mask, lbl_1_rodata_C58[k * 4], lbl_1_rodata_C58[k * 4 + 1], lbl_1_rodata_C58[k * 4 + 2],
            lbl_1_rodata_C58[k * 4 + 3], 0.0f, 1.0f);
        Hu3DCameraScissorSet(mask, (u32)lbl_1_rodata_C58[k * 4], (u32)lbl_1_rodata_C58[k * 4 + 1],
            (u32)lbl_1_rodata_C58[k * 4 + 2], (u32)lbl_1_rodata_C58[k * 4 + 3]);
    }
    omAddObjEx(lbl_1_bss_0.objMan, 0x7FDA, 0, 0, -1, fn_1_56D8);
    for (l = 0; l < 1; l++) {
        Vec eye;
        Vec target;

        eye.x = lbl_1_rodata_C98[l * 6];
        eye.y = lbl_1_rodata_C98[l * 6 + 1];
        eye.z = lbl_1_rodata_C98[l * 6 + 2];
        target.x = lbl_1_rodata_C98[l * 6 + 3];
        target.y = lbl_1_rodata_C98[l * 6 + 4];
        target.z = lbl_1_rodata_C98[l * 6 + 5];
        fn_1_5150(eye, target, l);
    }
}

void fn_1_3ED0(s32 cam)
{
    M723CAM *c = M723_CAM(cam);
    s32 i;

    for (i = 0; i < 16; i++) {
        c->mdl[i] = -1;
    }
    c->cur = -1;
    c->mode = 0;
    c->amp = 0.0f;
    c->pos.x = c->pos.y = c->pos.z = 0.0f;
    c->target.x = c->target.y = c->target.z = 0.0f;
    c->angle = 0.0f;
    c->stopAtZero = 0;
    CRotM[cam].x = -20.0f;
    CRotM[cam].y = 0.0f;
    CRotM[cam].z = 0.0f;
    CenterM[cam].x = 0.0f;
    CenterM[cam].y = 150.0f;
    CenterM[cam].z = 0.0f;
    CZoomM[cam] = 8000.0f;
}

/* Kill all camera motions. */
void fn_1_4068(void)
{
    s32 i;
    s32 j;

    for (i = 0; i < 1; i++) {
        fn_1_4110(i);
    }
    for (j = 0; j < lbl_1_bss_48.motCnt; j++) {
        Hu3DMotionKill(lbl_1_bss_48.mot[j]);
        lbl_1_bss_48.mot[j] = -1;
    }
    lbl_1_bss_48.motCnt = 0;
}

void fn_1_4110(s32 cam)
{
    M723CAM *c = M723_CAM(cam);
    s32 i;

    for (i = 0; i < lbl_1_bss_48.motCnt; i++) {
        Hu3DModelKill(c->mdl[i]);
        c->mdl[i] = -1;
    }
}

/* Load a camera motion from data number `dataNum` and create its model for each camera. */
void fn_1_4190(s32 dataNum)
{
    M723CAM *c;
    s32 i;

    if (lbl_1_bss_48.motCnt < 16) {
        lbl_1_bss_48.mot[lbl_1_bss_48.motCnt] = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
        for (i = 0; i < 1; i++) {
            c = M723_CAM(i);
            c->mdl[lbl_1_bss_48.motCnt] = Hu3DModelCameraCreate(lbl_1_bss_48.mot[lbl_1_bss_48.motCnt], 1 << i);
            Hu3DCameraMotionOff(c->mdl[lbl_1_bss_48.motCnt]);
        }
        lbl_1_bss_48.motCnt++;
    }
}

/* Start camera motion `idx` on camera `cam`, stopping the current one. */
void fn_1_42A0(s16 idx, s32 cam)
{
    M723CAM *c = M723_CAM(cam);

    if (c->mdl[idx] != -1) {
        if (c->cur != -1) {
            Hu3DCameraMotionOff(c->mdl[c->cur]);
        }
        Hu3DCameraMotionStart(c->mdl[idx], 1 << cam);
        c->cur = idx;
        c->playing = 1;
    }
}

void fn_1_4348(s16 idx, s32 cam)
{
    M723CAM *c = M723_CAM(cam);

    if (c->mdl[idx] != -1) {
        if (c->cur != -1) {
            Hu3DCameraMotionOff(c->mdl[c->cur]);
        }
        Hu3DCameraMotionOn(c->mdl[idx], 1 << cam);
        c->cur = idx;
        c->playing = 1;
    }
}

/* Stop the current camera motion. */
void fn_1_43F0(s32 cam)
{
    M723CAM *c = M723_CAM(cam);

    if (c->cur != -1) {
        Hu3DCameraMotionOff(c->mdl[c->cur]);
        c->cur = -1;
        c->playing = 1;
    }
}

void fn_1_445C(s32 cam)
{
    M723CAM *c = M723_CAM(cam);

    if (c->cur != -1) {
        Hu3DCameraMotionExec(c->mdl[c->cur]);
    }
}

/* TRUE once a started camera motion has ended. */
u8 fn_1_44B8(s32 cam)
{
    u8 ret = 0;
    u8 ended;
    M723CAM *c = M723_CAM(cam);

    if (c->playing == 0) {
        return ret;
    }
    if (c->playing == 1) {
        ret = 1;
    }
    if (Hu3DMotionEndCheck(c->mdl[c->cur]) == 1) {
        ended = 0;
    } else {
        ended = 1;
    }
    c->playing = ended;
    return ret;
}

/* Start a camera shake of `frames` frames with amplitude `amp`. */
void fn_1_455C(s32 frames, f32 amp, s32 cam)
{
    Vec pos;
    Vec target;
    Vec up;
    M723CAM *c = M723_CAM(cam);

    if (c->cur == -1) {
        if (c->mode == 0) {
            Hu3DCameraPosGet(1 << cam, &pos, &up, &target);
            c->savedPos.x = pos.x;
            c->savedPos.y = pos.y;
            c->savedPos.z = pos.z;
            c->savedTarget.x = target.x;
            c->savedTarget.y = target.y;
            c->savedTarget.z = target.z;
            c->t = 0.0f;
        }
        c->mode = 1;
        c->frames = frames;
        c->amp = amp;
        c->step = 1.0f / frames;
    }
}

/* Per-frame camera shake update. */
#pragma cplusplus on
extern "C" void fn_1_466C(s32 cam)
{
    Vec pos;
    Vec target;
    M723Vec up;
    Vec shake;
    Vec dPos;
    Vec dTarget;
    M723CAM *c = M723_CAM(cam);
    s32 bit = 1 << cam;

    Hu3DCameraPosGet(bit, &pos, (Vec *)&up, &target);
    if (--c->frames < 0) {
        c->mode = 0;
        up = fn_1_5094(c->savedPos, c->savedTarget);
        Hu3DCameraPosSetV(bit, &c->savedPos, (Vec *)&up, &c->savedTarget);
    } else {
        c->t += c->step;
        if (c->t > 1.0f) {
            c->t = 1.0f;
        }
        shake.x = -c->amp + (c->amp - -c->amp) * frandf();
        shake.y = -c->amp + (c->amp - -c->amp) * frandf();
        shake.z = 0.0f;
        PSVECScale(&shake, &shake, c->t);
        PSVECAdd(&c->savedPos, &shake, &c->pos);
        PSVECAdd(&c->savedTarget, &shake, &c->target);
        PSVECSubtract(&c->pos, &pos, &dPos);
        PSVECSubtract(&c->target, &target, &dTarget);
        PSVECScale(&dPos, &dPos, 0.5f);
        PSVECScale(&dTarget, &dTarget, 0.5f);
        PSVECAdd(&dPos, &pos, &pos);
        PSVECAdd(&dTarget, &target, &target);
        up = fn_1_5094(pos, target);
        Hu3DCameraPosSetV(bit, &pos, (Vec *)&up, &target);
    }
}
#pragma cplusplus reset

/* Hold the camera at its current position (mode 2). */
void fn_1_490C(s32 cam)
{
    Vec pos;
    Vec target;
    Vec up;
    M723CAM *c = M723_CAM(cam);

    if (c->cur == -1) {
        if (c->mode == 0) {
            Hu3DCameraPosGet(1 << cam, &pos, &up, &target);
            c->savedPos.x = pos.x;
            c->savedPos.y = pos.y;
            c->savedPos.z = pos.z;
            c->savedTarget.x = target.x;
            c->savedTarget.y = target.y;
            c->savedTarget.z = target.z;
        }
        c->mode = 2;
    }
}

/* Wobble the camera around the saved position (mode 2 update). */
void fn_1_49B8(s32 cam)
{
    M723CAM *c = M723_CAM(cam);
    Vec pos = c->savedPos;
    Vec target = c->savedTarget;
    Vec up;
    M723Vec tmp;
    f32 s;

    c->angle += 0.5f;
    fn_1_2ACC(&c->angle);
    s = sin(3.141592653589793 * c->angle / 180.0);
    pos.y += 100.0f * s;
    pos.x += 50.0f * s;
    tmp = fn_1_5094(pos, target);
    up.x = tmp.x;
    up.y = tmp.y;
    up.z = tmp.z;
    Hu3DCameraPosSetV(1 << cam, &pos, &up, &target);
    fn_1_4C30(cam);
    if (c->stopAtZero == 1) {
        if (c->angle == 0.0f || c->angle == 180.0f) {
            c->stopAtZero = 0;
            c->mode = 0;
        }
    }
}

/* Remember eye/target and derive the orbit camera globals from them. */
void fn_1_4B9C(Vec *pos, Vec *target, s32 cam)
{
    M723CAM *c = M723_CAM(cam);

    c->savedPos.x = pos->x;
    c->savedPos.y = pos->y;
    c->savedPos.z = pos->z;
    c->savedTarget.x = target->x;
    c->savedTarget.y = target->y;
    c->savedTarget.z = target->z;
    fn_1_4C30(cam);
}

/* Derive the orbit camera globals (CenterM/CRotM/CZoomM) from the current camera. */
void fn_1_4C30(s32 cam)
{
    M723CAM *c = M723_CAM(cam);
    Vec pos;
    Vec target;
    Vec up;
    Vec d;
    f32 dot;
    f32 roll;

    Hu3DCameraPosGet(1 << cam, &pos, &up, &target);
    CenterM[cam].x = target.x;
    CenterM[cam].y = target.y;
    CenterM[cam].z = target.z;
    PSVECSubtract(&pos, &target, &d);
    CRotM[cam].x = 180.0 * (atan2(-d.y, sqrtf(d.x * d.x + d.z * d.z)) / 3.141592653589793);
    CRotM[cam].y = 180.0 * (atan2(d.x, d.z) / 3.141592653589793);
    if (c->cur != -1) {
        Vec worldUp = { 0.0f, 1.0f, 0.0f };
        Vec upc = up;

        dot = PSVECDotProduct(&worldUp, &upc);
        roll = 57.29578f * acosf(dot);
        if (up.y < 0.0f) {
            roll = 360.0f - roll;
        }
        CRotM[cam].z = roll;
    } else {
        CRotM[cam].z = 0.0f;
    }
    CZoomM[cam] = sqrtf(d.z * d.z + (d.x * d.x + d.y * d.y));
}

#pragma cplusplus on
/* Compute the camera up vector for eye looking at target. */
extern "C" M723Vec fn_1_5094(Vec eye, Vec target)
{
    Vec worldUp = { 0.0f, 1.0f, 0.0f };
    M723Vec up;
    Vec dir;
    Vec right;

    PSVECSubtract(&target, &eye, &dir);
    PSVECNormalize(&dir, &dir);
    PSVECCrossProduct(&worldUp, &dir, &right);
    PSVECNormalize(&right, &right);
    PSVECCrossProduct(&dir, &right, (Vec *)&up);
    PSVECNormalize((Vec *)&up, (Vec *)&up);
    return up;
}
#pragma cplusplus reset

/* 0x5150: aim camera `cam` from eye toward target. Builds the up vector (world up crossed with the
 * view direction), sets the camera pose, then reads it back into CenterM/CRotM/CZoomM. Roll is
 * taken only when the slot's unk20 (cur) is not -1. */
void fn_1_5150(Vec eye, Vec target, s32 cam)
{
    M723Vec up = fn_1_5094(eye, target);

    Hu3DCameraPosSetV(1 << cam, &eye, (Vec *)&up, &target);
    fn_1_4C30(cam);
}

/* Run fn_1_5718 for camera 0. */
void fn_1_56D8(OMOBJ *obj)
{
    s32 i;

    for (i = 0; i < 1; i++) {
        fn_1_5718(i);
    }
}

/* Camera per-frame update: rebuild the orbit camera (mode 0), shake (mode 1) or wobble (mode 2). */
void fn_1_5718(s32 cam)
{
    M723CAM *c = M723_CAM(cam);

    if (c->cur != -1) {
        fn_1_4C30(cam);
    }
    if (c->mode == 0) {
        f32 rx = CRotM[cam].x;
        f32 ry = CRotM[cam].y;
        f32 rz = CRotM[cam].z;
        Vec eye;
        Vec center;
        Vec up;
        Vec u;
        Vec axis;

        eye.x = CenterM[cam].x + CZoomM[cam] * (sin(3.141592653589793 * ry / 180.0) * cos(3.141592653589793 * rx / 180.0));
        eye.y = CenterM[cam].y + CZoomM[cam] * -sin(3.141592653589793 * rx / 180.0);
        eye.z = CenterM[cam].z + CZoomM[cam] * (cos(3.141592653589793 * ry / 180.0) * cos(3.141592653589793 * rx / 180.0));
        center.x = CenterM[cam].x;
        center.y = CenterM[cam].y;
        center.z = CenterM[cam].z;
        u.x = sin(3.141592653589793 * ry / 180.0) * sin(3.141592653589793 * rx / 180.0);
        u.y = cos(3.141592653589793 * rx / 180.0);
        u.z = cos(3.141592653589793 * ry / 180.0) * sin(3.141592653589793 * rx / 180.0);
        PSVECSubtract(&eye, &center, &axis);
        PSVECNormalize(&axis, &axis);
        up.x = u.x * (axis.x * axis.x + (1.0f - axis.x * axis.x) * cos(3.141592653589793 * rz / 180.0))
            + u.y * (axis.x * axis.y * (1.0 - cos(3.141592653589793 * rz / 180.0)) - axis.z * sin(3.141592653589793 * rz / 180.0))
            + u.z * (axis.x * axis.z * (1.0 - cos(3.141592653589793 * rz / 180.0)) + axis.y * sin(3.141592653589793 * rz / 180.0));
        up.y = u.y * (axis.y * axis.y + (1.0f - axis.y * axis.y) * cos(3.141592653589793 * rz / 180.0))
            + u.x * (axis.x * axis.y * (1.0 - cos(3.141592653589793 * rz / 180.0)) + axis.z * sin(3.141592653589793 * rz / 180.0))
            + u.z * (axis.y * axis.z * (1.0 - cos(3.141592653589793 * rz / 180.0)) - axis.x * sin(3.141592653589793 * rz / 180.0));
        up.z = u.z * (axis.z * axis.z + (1.0f - axis.z * axis.z) * cos(3.141592653589793 * rz / 180.0))
            + (u.x * (axis.x * axis.z * (1.0 - cos(3.141592653589793 * rz / 180.0)) - axis.y * sin(3.141592653589793 * rz / 180.0))
                + u.y * (axis.y * axis.z * (1.0 - cos(3.141592653589793 * rz / 180.0)) + axis.x * sin(3.141592653589793 * rz / 180.0)));
        PSVECNormalize(&up, &up);
        Hu3DCameraPosSetV(1 << cam, &eye, &up, &center);
    } else if (c->mode != 0) {
        if (c->cur == -1) {
            switch (c->mode) {
                case 1:
                    fn_1_466C(cam);
                    break;
                case 2:
                    fn_1_49B8(cam);
                    break;
            }
        }
    }
}


/* .bss: the last one declared comes first. */
M723CAMWORK lbl_1_bss_48;
