#include "dolphin.h"
/* sqrtf here keeps _half/_three as literals in the constant pool (no static consts, unlike main.c). */
#define MATH_CPLUSPLUS_INLINE
#include "math.h"
#include "game/armem.h"
#include "game/audio.h"
#include "game/card.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/init.h"
#include "game/memory.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/saveload.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/wipe.h"
#include "REL/bootmp7dll.h"

s16 OpeningMdl[OPENING_MODEL_NUM]; /* 0xF0 model ids of the opening scene and its cameras */
s16 OpeningWinId[OPENING_WIN_NUM]; /* 0xEE message windows; MessStart indexes it */
s16 OpeningCharMdl[12]; /* 0xD6 */
s16 OpeningMdlCC[5]; /* 0xCC */
s16 OpeningMdlBC[8]; /* 0xBC */
s16 OpeningMdlB0[6]; /* 0xB0 */
s16 OpeningBss9C[10]; /* 0x9C joint motion ids of the title character models (OpeningMdl[19..28]) */
s32 OpeningSeId[OPENING_SE_NUM]; /* 0x8C sound effect handles */
s32 OpeningEventProc; /* 0x88 set when the opening event script finishes */

/* Cubic hermite curve: p0 start, p1 end, p2 start tangent, p3 end tangent. */
void CubicBezierVec(HuVecF *p0, HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *out, f32 t)
{
    f32 t2 = t * t;
    f32 h = t2 * (3.0f - 2.0f * t);
    f32 d = t2 - t;
    f32 a0 = 1.0f - h;
    f32 a2 = t - 1.0f;

    out->x = p3->x * (t * d) + (p2->x * (a2 * d) + (a0 * p0->x + h * p1->x));
    out->y = p3->y * (t * d) + (p2->y * (a2 * d) + (a0 * p0->y + h * p1->y));
    out->z = p3->z * (t * d) + (p2->z * (a2 * d) + (a0 * p0->z + h * p1->z));
}

/* Quadratic bezier through three control values. Same as mdsel7dll fn_1_798C. */
f32 QuadBezier(f32 p0, f32 p1, f32 p2, f32 t)
{
    f32 inv = 1.0f - t;

    return p2 * (t * t) + (p0 * (inv * inv) + 2.0f * (p1 * (inv * t)));
}

/* Moves cur toward target: (target + cur * (frames - 1)) / frames. Same as mdsel7dll fn_1_79E8. */
f32 Smooth(f32 cur, f32 target, s16 frames)
{
    if (cur == target || frames <= 1) {
        return target;
    }
    return (target + cur * (frames - 1)) / frames;
}

/* Linear interpolation clamped to [start, end]. */
f32 LerpClamp(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (time / duration) * (end - start);
}

/* Moves a model along a line (clamped to the end) while turning it to face its travel direction. */
void ModelMoveLine(HU3D_MODELID model, HuVecF *start, HuVecF *end, f32 time, f32 duration)
{
    HuVecF pos;
    HuVecF newPos;
    HuVecF rot;
    HuVecF newRot;

    Hu3DModelPosGet(model, &pos);
    Hu3DModelRotGet(model, &rot);
    newPos.x = LerpClamp(start->x, end->x, time, duration);
    newPos.y = pos.y;
    newPos.z = LerpClamp(start->z, end->z, time, duration);
    pos.x -= newPos.x;
    pos.z -= newPos.z;
    newRot.y = -(180.0 * (atan2(pos.x, -pos.z) / 3.141592653589793));
    if (rot.y - newRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - newRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    newRot.x = rot.x;
    newRot.y = Smooth(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelPosSetV(model, &newPos);
    Hu3DModelRotSetV(model, &newRot);
}

/* Moves a model along a quadratic bezier while turning it to face its travel direction. */
void ModelMoveBezier(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, f32 time, f32 duration)
{
    f32 t;
    HuVecF pos;
    HuVecF newPos;
    HuVecF rot;
    HuVecF newRot;

    Hu3DModelPosGet(model, &pos);
    Hu3DModelRotGet(model, &rot);
    t = LerpClamp(0.0f, 1.0f, time, duration);
    newPos.x = QuadBezier(start->x, control->x, end->x, t);
    newPos.y = QuadBezier(start->y, control->y, end->y, t);
    newPos.z = QuadBezier(start->z, control->z, end->z, t);
    pos.x -= newPos.x;
    pos.y -= newPos.y;
    pos.z -= newPos.z;
    newRot.y = -(180.0 * (atan2(pos.x, -pos.z) / 3.141592653589793));
    if (rot.y - newRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - newRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    newRot.x = rot.x;
    newRot.y = Smooth(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelPosSetV(model, &newPos);
    Hu3DModelRotSetV(model, &newRot);
}

/* Turns the model's yaw toward rotY, taking the short way round (+-180) and smoothing over 10 frames. */
void ModelFaceRotY(HU3D_MODELID model, f32 rotY)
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
    newRot.y = Smooth(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelRotSetV(model, &newRot);
}

/* Moves a model along a line while turning it to face its travel direction; after duration it just faces rotY. */
void ModelMoveLineFace(HU3D_MODELID model, HuVecF *start, HuVecF *end, f32 time, f32 duration, f32 rotY)
{
    if (time <= duration) {
        ModelMoveLine(model, start, end, time, duration);
    } else {
        ModelFaceRotY(model, rotY);
    }
}

/* Moves a model along a quadratic bezier while turning it to face its travel direction. */
void ModelMoveBezierFace(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, f32 time, f32 duration, f32 rotY)
{
    if (time <= duration) {
        ModelMoveBezier(model, start, control, end, time, duration);
    } else {
        ModelFaceRotY(model, rotY);
    }
}

/* Shadow camera pan: moves the camera and the shadow camera from a far shot to a close one over frames. */
/* The title character walks in along a line while turning to face the way it goes; the final facing
 * is the direction of the line against +Z. */
void OpeningEvt_5E98(s32 arg)
{
    s16 frames = arg;
    HuVecF from = { 500.0f, 0.0f, -200.0f };
    HuVecF to = { 100.0f, 0.0f, 0.0f };
    HuVecF dir;
    HuVecF forward = { 0.0f, 0.0f, 1.0f };
    f32 rotY;
    f32 dot;
    f32 angle;
    f32 rad;
    s16 i;

    PSVECSubtract(&to, &from, &dir);
    PSVECNormalize(&dir, &dir);
    dot = PSVECDotProduct(&forward, &dir);
    angle = acos(dot);
    rad = angle;
    rotY = 180.0 * (rad / 3.141592653589793);
    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
        if (i == 0) {
            CharMotionSpeedSet(0, 0.8f);
            CharMotionTimeSet(0, 19.0f);
            CharModelAttrSet(0, 0x40000001);
            Hu3DModelShadowSet(OpeningMdl[0]);
        }
        ModelMoveLineFace(OpeningMdl[0], &from, &to, i, frames, rotY);
    }
    CharMotionSpeedSet(0, 1.0f);
}

void OpeningEvt_65E8(s32 arg)
{
    s16 frames = arg;
    HuVecF camPos = { 100.0f, 130.0f, 600.0f };
    HuVecF camTarget = { 100.0f, 100.0f, 0.0f };
    HuVecF shadowPos;
    HuVecF shadowUp;
    HuVecF shadowTarget;
    f32 t;
    f32 fov;
    s16 i;

    fov = 40.0f;
    OpeningCameraSet(&camPos, &camTarget, fov);
    shadowPos.x = -1900.0f;
    shadowPos.y = 4000.0f;
    shadowPos.z = 1000.0f;
    shadowUp.x = 0.0f;
    shadowUp.y = 1.0f;
    shadowUp.z = 0.0f;
    shadowTarget.x = 100.0f;
    shadowTarget.y = 0.0f;
    shadowTarget.z = 5.0f;
    Hu3DShadowPosSet(&shadowPos, &shadowUp, &shadowTarget);
    Hu3DMotionSpeedSet(OpeningMdl[2], 0.33f);
    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
        t = (f32)i / (f32)frames;
        camPos.x = camTarget.x = 100.0 * (1.0 - t);
        OpeningCameraSet(&camPos, &camTarget, fov);
        shadowPos.x = -2000.0 + 100.0 * (1.0 - t);
        shadowTarget.x = 100.0 * (1.0 - t);
        Hu3DShadowPosSet(&shadowPos, &shadowUp, &shadowTarget);
    }
    camPos.x = camTarget.x = 0.0f;
    OpeningCameraSet(&camPos, &camTarget, fov);
    shadowPos.x = -2000.0f;
    shadowTarget.x = 0.0f;
    Hu3DShadowPosSet(&shadowPos, &shadowUp, &shadowTarget);
}

/* Plays the title character 0 motion and waits for its end, then shifts to other motions. */
void OpeningEvt_68CC(s32 arg)
{
    s16 frames = arg;
    s16 i;

    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
        if (i == 0) {
            CharMotionSet(0, OpeningCharMdl[2]);
            CharModelAttrReset(0, 0x40000001);
        } else if (i < 0x5A) {
            if (Hu3DMotionEndCheck(OpeningMdl[0]) && OpeningCharMdl[2] == Hu3DMotionIDGet(OpeningMdl[0])
                && CharMotionTimeGet(0) == 50.0f) {
                CharMotionSet(0, OpeningCharMdl[11]);
                CharModelAttrSet(0, 0x40000001);
            }
        } else if (i == 0x5A) {
            CharMotionShiftSet(0, OpeningCharMdl[4], 0.0f, 12.0f, 0x40000001);
        } else if (i == 0xD2) {
            CharMotionShiftSet(0, OpeningCharMdl[0], 0.0f, 12.0f, 0x40000001);
        }
    }
}

/* Title character walks in from the back (OpeningMdl[1]) along a line, turning toward its heading. */
void OpeningEvt_6A6C(s32 arg)
{
    s16 frames = arg;
    HuVecF from = { -410.0f, 0.0f, -260.0f };
    HuVecF to = { -100.0f, 0.0f, 0.0f };
    HuVecF dir;
    HuVecF forward = { 0.0f, 0.0f, 1.0f };
    f32 u6;
    f32 u5;
    f32 u4;
    f32 u3;
    f32 u2;
    f32 u1;
    f32 rotY;
    f32 dot;
    f32 angle;
    f32 rad;
    s16 i;

    PSVECSubtract(&to, &from, &dir);
    PSVECNormalize(&dir, &dir);
    dot = PSVECDotProduct(&forward, &dir);
    angle = acos(dot);
    rad = angle;
    rotY = 180.0 * (rad / 3.141592653589793);
    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
        if (i == 0) {
            Hu3DModelAttrReset(OpeningMdl[1], 1);
            Hu3DModelPosSetV(OpeningMdl[1], &from);
            Hu3DMotionSet(OpeningMdl[1], OpeningMdlCC[3]);
            Hu3DModelAttrSet(OpeningMdl[1], 0x40000001);
            Hu3DModelShadowSet(OpeningMdl[1]);
            u6 = u5 = 0.0f;
            u4 = 60.0f;
            u3 = 0.0f;
            u2 = frames;
            u1 = 0.5f;
        }
        ModelMoveLineFace(OpeningMdl[1], &from, &to, i, frames, rotY);
    }
    Hu3DMotionShiftSet(OpeningMdl[1], OpeningMdlCC[0], 0.0f, 8.0f, 0x40000001);
}

/* Character 0 motion shifts at fixed frames. */
void OpeningEvt_7278(s32 arg)
{
    s16 frames = arg;
    s16 i;

    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
        if (i == 0x1E) {
            CharMotionShiftSet(0, OpeningCharMdl[5], 0.0f, 8.0f, 0x40000001);
        } else if (i == 0x50) {
            CharMotionShiftSet(0, OpeningCharMdl[7], 0.0f, 8.0f, 0x40000001);
        } else if (i == 0x82) {
            CharMotionShiftSet(0, OpeningCharMdl[6], 0.0f, 8.0f, 0x40000001);
        }
    }
}

/* Shifts model 1 to its motion 2 at frame 10. */
void OpeningEvt_7398(s32 arg)
{
    s16 frames = arg;
    s16 i;

    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
        if (i == 10) {
            Hu3DMotionShiftSet(OpeningMdl[1], OpeningMdlCC[2], 0.0f, 8.0f, 0x40000001);
        }
    }
}

void OpeningEvt_7438(s32 arg)
{
    s16 frames = arg;
    s16 i;
    f32 t;

    Hu3DModelLayerSet(OpeningMdl[4], 2);
    Hu3DModelLayerSet(OpeningMdl[6], 2);
    Hu3DModelLayerSet(OpeningMdl[5], 3);
    Hu3DModelAttrSet(OpeningMdl[5], 0x400000);
    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
        if (i == 30) {
            Hu3DModelAttrReset(OpeningMdl[4], 0x40000080);
            Hu3DModelAttrReset(OpeningMdl[4], 1);
            Hu3DModelTPLvlSet(OpeningMdl[4], 1.0f);
            Hu3DMotionShapeTimeSet(OpeningMdl[4], 0.0f);
        } else if (i == 80) {
            Hu3DModelAttrReset(OpeningMdl[5], 0x40000080);
            Hu3DModelAttrReset(OpeningMdl[5], 1);
            Hu3DModelTPLvlSet(OpeningMdl[5], 1.0f);
            Hu3DMotionShapeTimeSet(OpeningMdl[5], 0.0f);
        } else if (i == 130) {
            Hu3DModelAttrReset(OpeningMdl[6], 0x40000080);
            Hu3DModelAttrReset(OpeningMdl[6], 1);
            Hu3DModelTPLvlSet(OpeningMdl[6], 1.0f);
            Hu3DMotionShapeTimeSet(OpeningMdl[6], 0.0f);
        }
        if (Hu3DMotionShapeTimeGet(OpeningMdl[4]) == Hu3DMotionShapeMaxTimeGet(OpeningMdl[4]) - 1.0f) {
            Hu3DMotionShapeTimeSet(OpeningMdl[4], 15.0f);
        }
        if (Hu3DMotionShapeTimeGet(OpeningMdl[5]) == Hu3DMotionShapeMaxTimeGet(OpeningMdl[5]) - 1.0f) {
            Hu3DMotionShapeTimeSet(OpeningMdl[5], 15.0f);
        }
        if (Hu3DMotionShapeTimeGet(OpeningMdl[6]) == Hu3DMotionShapeMaxTimeGet(OpeningMdl[6]) - 1.0f) {
            Hu3DMotionShapeTimeSet(OpeningMdl[6], 15.0f);
        }
        if (i >= frames - 10) {
            t = (i - frames + 10) / 10.0f;
            Hu3DModelTPLvlSet(OpeningMdl[4], 1.0 - t);
            Hu3DModelTPLvlSet(OpeningMdl[5], 1.0 - t);
            Hu3DModelTPLvlSet(OpeningMdl[6], 1.0 - t);
        }
    }
    Hu3DModelAttrSet(OpeningMdl[4], 1);
    Hu3DModelAttrSet(OpeningMdl[5], 1);
    Hu3DModelAttrSet(OpeningMdl[6], 1);
}

void OpeningEvt_7854(s32 arg)
{
    s16 frames = arg;
    s16 i;

    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
        if (i == 20) {
            CharMotionShiftSet(0, OpeningCharMdl[8], 0.0f, 8.0f, 0x40000001);
        } else if (i == 68) {
            CharMotionShiftSet(0, OpeningCharMdl[8], 4.0f, 7.0f, 0);
        } else if (i > 68 && i < frames - 30) {
            if (Hu3DMotionEndCheck(OpeningMdl[0]) && Hu3DMotionIDGet(OpeningMdl[0]) == OpeningCharMdl[8]) {
                CharMotionSpeedSet(0, 1.25f);
                CharMotionSet(0, OpeningCharMdl[9]);
            }
            if (Hu3DMotionIDGet(OpeningMdl[0]) == OpeningCharMdl[9]) {
                if (CharMotionTimeGet(0) == 100.0f) {
                    CharMotionSpeedSet(0, 0.9f);
                }
            }
        } else if (i == frames - 30) {
            CharMotionSpeedSet(0, 1.0f);
            CharMotionShiftSet(0, OpeningCharMdl[0], 0.0f, 8.0f, 0x40000001);
        }
    }
}

void OpeningEvt_7A70(s32 arg)
{
    s16 frames = arg;
    s16 i;

    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
        if (i == 0) {
            Hu3DMotionShiftSet(OpeningMdl[1], OpeningMdlCC[0], 0.0f, 8.0f, 0x40000001);
        } else if (i == 80) {
            Hu3DMotionShiftSet(OpeningMdl[1], OpeningMdlCC[4], 0.0f, 8.0f, 0x40000001);
            Hu3DMotionShiftSpeedSet(OpeningMdl[1], 0.5f);
        } else if (i == 240) {
            Hu3DMotionShiftSet(OpeningMdl[1], OpeningMdlCC[0], 0.0f, 8.0f, 0x40000001);
        }
    }
    Hu3DMotionSpeedSet(OpeningMdl[1], 1.0f);
}

/* Character 0 shifts to its motion 10, then slides along +x (100 -> 1000) after OpeningWaitTbl[0] frames. */
void OpeningEvt_7BE0(s32 arg)
{
    s16 frames = arg;
    s16 shift = 15;
    HuVecF from = { 100.0f, 0.0f, 0.0f };
    HuVecF to = { 1000.0f, 0.0f, 0.0f };
    s16 i;

    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
        if (i == 0) {
            CharMotionShiftSet(0, OpeningCharMdl[10], 0.0f, shift, 0);
        } else if (i < OpeningWaitTbl[0]) {
            if (Hu3DMotionEndCheck(OpeningMdl[0]) && OpeningCharMdl[10] == Hu3DMotionIDGet(OpeningMdl[0])) {
                CharMotionShiftSet(0, OpeningCharMdl[0], 0.0f, 8.0f, 0x40000001);
            }
        } else if (i == OpeningWaitTbl[0]) {
            CharMotionShiftSet(0, OpeningCharMdl[3], 0.0f, shift, 0x40000001);
        } else if (i > OpeningWaitTbl[0]) {
            CharMotionSpeedSet(0, 0.9f);
            ModelMoveLineFace(OpeningMdl[0], &from, &to, i - OpeningWaitTbl[0], frames - OpeningWaitTbl[0], 90.0f);
        }
    }
    CharMotionSpeedSet(0, 1.0f);
}

void OpeningEvt_827C(s32 arg)
{
    s16 frames = arg;
    HuVecF from = { -100.0f, 0.0f, 0.0f };
    HuVecF to = { 500.0f, 0.0f, 0.0f };
    s16 i;

    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
        if (i == 0) {
            Hu3DMotionShiftSet(OpeningMdl[1], OpeningMdlCC[4], 0.0f, 8.0f, 0x40000001);
        } else if (i == OpeningWaitTbl[0]) {
            Hu3DMotionShiftSet(OpeningMdl[1], OpeningMdlCC[1], 0.0f, 8.0f, 0x40000001);
        } else if (i > OpeningWaitTbl[0]) {
            ModelMoveLineFace(OpeningMdl[1], &from, &to, i - OpeningWaitTbl[0], frames - OpeningWaitTbl[0], 90.0f);
        }
    }
}

void OpeningEvt_8830(s32 arg)
{
    s16 frames = arg;
    HuVecF posA = { 0.0f, 0.0f, 0.0f };
    HuVecF posB = { 0.0f, 0.0f, 0.0f };
    HuVecF camPos = { 0.0f, 0.0f, 120.0f };
    HuVecF camTarget = { 0.0f, 0.0f, 0.0f };
    f32 fov = 20.0f;
    s32 j;
    s16 i;

    OpeningCameraSet(&camPos, &camTarget, fov);
    for (j = 1; j <= 5; j++) {
        if (j == 2) {
            Hu3DModelLightBitSet(OpeningMdl[7], BootLightId[j]);
        } else {
            Hu3DModelLightBitReset(OpeningMdl[7], BootLightId[j]);
        }
    }
    Hu3DModelLightBitReset(OpeningMdl[7], BootLightId[0]);
    Hu3DGLightPosSet(BootLightId[2], 100.0f, 1000.0f, 1000.0f, -0.0f, -1.0f, -1.0f);
    Hu3DGLightColorSet(BootLightId[2], 80, 80, 80, 255);
    Hu3DAmbColorSet(0.5f, 0.5f, 0.5f);
    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
        if (i == 0) {
            Hu3DModelAttrReset(OpeningMdl[7], 1);
            Hu3DModelPosSetV(OpeningMdl[7], &posA);
            Hu3DMotionTimeSet(OpeningMdl[7], 0.0f);
            Hu3DModelScaleSet(OpeningMdl[7], 1.0f, 1.0f, 1.0f);
            Hu3DModelAttrSet(OpeningMdl[7], 0x10000000);
            Hu3DModelAttrReset(OpeningMdl[8], 1);
            Hu3DModelPosSetV(OpeningMdl[8], &posB);
            Hu3DMotionTimeSet(OpeningMdl[8], 0.0f);
            Hu3DModelScaleSet(OpeningMdl[8], 1.0f, 1.0f, 1.0f);
            Hu3DModelAttrSet(OpeningMdl[8], 0x40000002);
        } else if (i == frames / 2) {
            Hu3DModelAttrReset(OpeningMdl[8], 0x40000002);
            Hu3DMotionSpeedSet(OpeningMdl[8], 2.0f);
        }
        if (16.0f == Hu3DMotionTimeGet(OpeningMdl[7]) || 66.0f == Hu3DMotionTimeGet(OpeningMdl[7])
            || 81.0f == Hu3DMotionTimeGet(OpeningMdl[7])) {
            OpeningSeId[1] = HuAudFXPlay(0x39C);
        }
    }
}

void OpeningEvt_8C5C(s32 arg)
{
    s16 frames = arg;
    s16 i;
    f32 t;

    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
        t = (f32)(i + 1) / (f32)(frames + 1);
        Hu3DModelScaleSet(OpeningMdl[8], 1.0 - t, 1.0 - t, 1.0 - t);
        Hu3DModelScaleSet(OpeningMdl[7], 1.0 - t, 1.0 - t, 1.0 - t);
    }
}

void OpeningEvt_8DB8(s32 arg)
{
    s16 frames = arg;
    HuVecF pos = { 142.0f, 0.0f, 2.0f };
    HuVecF rot = { 0.0f, 180.0f, 0.0f };
    s16 i;

    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
        if (i == 0) {
            Hu3DModelAttrReset(OpeningMdl[9], 1);
            Hu3DModelPosSetV(OpeningMdl[9], &pos);
            Hu3DModelRotSetV(OpeningMdl[9], &rot);
            Hu3DMotionSet(OpeningMdl[9], OpeningMdlBC[0]);
            Hu3DMotionSpeedSet(OpeningMdl[9], 2.0f);
            Hu3DModelAttrSet(OpeningMdl[9], 0x40000001);
            Hu3DModelShadowSet(OpeningMdl[9]);
            Hu3DModelAttrSet(OpeningMdl[9], 0x10000000);
        }
    }
    Hu3DMotionSpeedSet(OpeningMdl[9], 1.0f);
}

void OpeningEvt_8F28(s32 arg)
{
    s16 frames = arg;
    HuVecF pos = { -142.0f, 0.0f, 2.0f };
    s16 i;

    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
        if (i == 0) {
            Hu3DModelAttrReset(OpeningMdl[10], 1);
            Hu3DModelPosSetV(OpeningMdl[10], &pos);
            Hu3DModelRotSet(OpeningMdl[10], 0.0f, 135.0f, 0.0f);
            Hu3DMotionSet(OpeningMdl[10], OpeningMdlB0[0]);
            Hu3DModelAttrSet(OpeningMdl[10], 0x40000001);
            Hu3DModelShadowSet(OpeningMdl[10]);
            Hu3DModelAttrSet(OpeningMdl[10], 0x10000000);
        } else if (i == 60) {
            Hu3DMotionAttrSet(OpeningMdlB0[2], 1);
            Hu3DMotionShiftSet(OpeningMdl[10], OpeningMdlB0[2], 0.0f, 8.0f, 0x40000001);
        }
    }
}

void OpeningEvt_90C0(s32 arg)
{
    s16 frames = arg;
    HuVecF shadowPos;
    HuVecF shadowUp;
    HuVecF shadowTarget;
    s32 j;
    s16 i;

    Hu3DCameraMotionOn(OpeningMdl[11], 1);
    for (j = 1; j <= 5; j++) {
        if (j == 3) {
            Hu3DModelLightBitSet(OpeningMdl[9], BootLightId[j]);
            Hu3DModelLightBitSet(OpeningMdl[10], BootLightId[j]);
        } else {
            Hu3DModelLightBitReset(OpeningMdl[9], BootLightId[j]);
            Hu3DModelLightBitReset(OpeningMdl[10], BootLightId[j]);
            Hu3DModelLightBitReset(OpeningMdl[11], BootLightId[j]);
        }
    }
    Hu3DModelLightBitReset(OpeningMdl[9], BootLightId[0]);
    Hu3DModelLightBitReset(OpeningMdl[10], BootLightId[0]);
    Hu3DGLightPosSet(BootLightId[3], 1000.0f, 1000.0f, 1000.0f, -1.0f, -1.0f, -1.0f);
    Hu3DGLightColorSet(BootLightId[3], 127, 64, 127, 255);
    Hu3DModelLightBitReset(OpeningMdl[11], BootLightId[3]);
    Hu3DModelLightBitSet(OpeningMdl[11], BootLightId[0]);
    Hu3DAmbColorSet(0.5f, 0.5f, 0.5f);
    Hu3DModelShadowSet(OpeningMdl[9]);
    Hu3DModelShadowSet(OpeningMdl[10]);
    Hu3DModelShadowMapSet(OpeningMdl[11]);
    shadowPos.x = 1000.0f;
    shadowPos.y = 2000.0f;
    shadowPos.z = 1000.0f;
    shadowUp.x = 0.0f;
    shadowUp.y = 1.0f;
    shadowUp.z = 0.0f;
    shadowTarget.x = 0.0f;
    shadowTarget.y = 0.0f;
    shadowTarget.z = 0.0f;
    Hu3DShadowCreate(8.7f, 50.0f, 4000.0f);
    Hu3DShadowPosSet(&shadowPos, &shadowUp, &shadowTarget);
    Hu3DShadowSizeSet(0x1E0);
    Hu3DShadowTPLvlSet(0.4f);
    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
        if (i == 0) {
            Hu3DModelAttrReset(OpeningMdl[11], 1);
            Hu3DModelShadowMapSet(OpeningMdl[11]);
            Hu3DModelAttrReset(OpeningMdl[11], 0x40000003);
            Hu3DCameraMotionStart(OpeningMdl[11], 1);
        }
    }
}

void OpeningEvt_9484(s32 arg)
{
    s16 frames = arg;
    HuVecF pos = { 0.0f, 0.0f, 0.0f };
    f32 t;
    s16 i;

    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
        t = (f32)i / (f32)frames;
        if (i == 0) {
            Hu3DMotionSet(OpeningMdl[9], OpeningMdlBC[7]);
            Hu3DModelAttrReset(OpeningMdl[9], 0x40000003);
            Hu3DModelPosSetV(OpeningMdl[9], &pos);
            Hu3DModelRotSet(OpeningMdl[9], 0.0f, 180.0f, 0.0f);
        } else {
            if (Hu3DMotionEndCheck(OpeningMdl[9]) && Hu3DMotionIDGet(OpeningMdl[9]) == OpeningMdlBC[7]) {
                Hu3DMotionAttrSet(OpeningMdlBC[1], 1);
                Hu3DMotionSet(OpeningMdl[9], OpeningMdlBC[1]);
                Hu3DModelAttrSet(OpeningMdl[9], 0x40000001);
                Hu3DMotionTimeSet(OpeningMdl[9], 11.0f);
            }
            if (11.0f == Hu3DMotionTimeGet(OpeningMdl[9]) && Hu3DMotionIDGet(OpeningMdl[9]) == OpeningMdlBC[1]) {
                Hu3DModelRotSet(OpeningMdl[9], 0.0f, 0.0f, 0.0f);
            }
        }
    }
}

/* Moves title character 1 (OpeningMdl[10]) from the origin to (-800, 500, -800) along a cubic hermite curve. */
void OpeningEvt_9704(s32 arg)
{
    s16 frames = arg;
    HuVecF p0 = { 0.0f, 0.0f, 0.0f };
    HuVecF p1 = { -800.0f, 500.0f, -800.0f };
    HuVecF tan0 = { -1.0f, 1.0f, 1.0f };
    HuVecF tan1 = { 1.0f, -1.0f, -1.0f };
    HuVecF pos;
    f32 t;
    f32 tt;
    f32 h4;
    f32 h2;
    f32 h3;
    f32 h1;
    s16 i;

    Hu3DModelAttrSet(OpeningMdl[10], 1);
    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
        t = (f32)i / (f32)frames;
        if (i == 0) {
            Hu3DModelPosSetV(OpeningMdl[10], &p0);
            Hu3DMotionSet(OpeningMdl[10], OpeningMdlB0[3]);
            Hu3DModelAttrSet(OpeningMdl[10], 0x40000001);
        }
        if (i >= frames) {
            Hu3DModelPosSetV(OpeningMdl[10], &p1);
        } else {
            tt = t * t;
            h2 = tt * (3.0f - 2.0f * t);
            h3 = tt - t;
            h1 = 1.0f - h2;
            h4 = t - 1.0f;
            pos.x = h1 * p0.x + h2 * p1.x + tan0.x * (h4 * h3) + tan1.x * (t * h3);
            pos.y = h1 * p0.y + h2 * p1.y + tan0.y * (h4 * h3) + tan1.y * (t * h3);
            pos.z = h1 * p0.z + h2 * p1.z + tan0.z * (h4 * h3) + tan1.z * (t * h3);
            Hu3DModelPosSetV(OpeningMdl[10], &pos);
        }
    }
    Hu3DModelAttrSet(OpeningMdl[10], 1);
}

void OpeningEvt_9A3C(s32 arg)
{
    s16 frames = arg;
    s32 j;
    s16 i;

    Hu3DModelAttrSet(OpeningMdl[9], 0x10000000);
    Hu3DModelAttrSet(OpeningMdl[10], 0x10000000);
    for (j = 1; j <= 5; j++) {
        if (j == 4) {
            Hu3DModelLightBitSet(OpeningMdl[9], BootLightId[j]);
            Hu3DModelLightBitSet(OpeningMdl[10], BootLightId[j]);
        } else {
            Hu3DModelLightBitReset(OpeningMdl[9], BootLightId[j]);
            Hu3DModelLightBitReset(OpeningMdl[10], BootLightId[j]);
        }
    }
    Hu3DModelLightBitReset(OpeningMdl[9], BootLightId[0]);
    Hu3DModelLightBitReset(OpeningMdl[10], BootLightId[0]);
    Hu3DGLightPosSet(BootLightId[4], 1000.0f, 1000.0f, 1000.0f, -1.0f, -1.0f, -1.0f);
    Hu3DGLightColorSet(BootLightId[4], 127, 64, 64, 255);
    Hu3DAmbColorSet(0.5f, 0.5f, 0.5f);
    Hu3DMotionTimeSet(OpeningMdl[12], 0.0f);
    Hu3DModelAttrReset(OpeningMdl[12], 0x40000003);
    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
        if (i == 0) {
            Hu3DCameraMotionStart(OpeningMdl[12], 1);
        }
    }
}

void OpeningEvt_9CA0(s32 arg)
{
    s16 frames = arg;
    s16 i;

    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
        if (i == 0) {
            Hu3DMotionShiftSet(OpeningMdl[9], OpeningMdlBC[3], 0.0f, 12.0f, 0x40000001);
        } else if (i == 300) {
            Hu3DMotionShiftSet(OpeningMdl[9], OpeningMdlBC[2], 0.0f, 12.0f, 0x40000001);
        } else if (i > 300 && i < 600) {
            Hu3DMotionSpeedSet(OpeningMdl[9], 0.8666667f);
            if (i == 450) {
                Hu3DModelAttrReset(OpeningMdl[9], 0x40000001);
            }
        } else if (i == 600) {
            Hu3DMotionSpeedSet(OpeningMdl[9], 1.0f);
            Hu3DMotionShiftSet(OpeningMdl[9], OpeningMdlBC[4], 0.0f, 0.0f, 0x40000001);
        } else if (i == 780) {
            Hu3DMotionShiftSet(OpeningMdl[9], OpeningMdlBC[1], 0.0f, 20.0f, 0x40000001);
            Hu3DMotionSpeedSet(OpeningMdl[9], 0.5f);
        }
    }
    Hu3DMotionSpeedSet(OpeningMdl[9], 1.0f);
}

/* Title character 1 (OpeningMdl[10]) hops along a sine arc up to 8 times, then stays hidden. */
void OpeningEvt_9ED4(s32 arg)
{
    s16 frames = arg;
    HuVecF pos = { 0.0f, 100.0f, -240.0f };
    s16 k = 61;
    f32 hop = 0.0f;
    f32 s;
    f32 angle;
    s16 i;
    s16 n = 0;
    s16 maxN = 7;

    Hu3DModelPosSetV(OpeningMdl[10], &pos);
    Hu3DModelAttrSet(OpeningMdl[10], 1);
    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
        if (n <= maxN) {
            if (k == 120) {
                k = 0;
                continue;
            }
            if (k >= 0 && k <= 60) {
                angle = k * 6;
                s = sin(3.141592653589793 * angle / 180.0);
                s = (s < 0.0f) ? -s : s;
                hop = s * (60.0f * sqrtf(2.0f));
                Hu3DModelAttrReset(OpeningMdl[10], 1);
                Hu3DModelPosSet(OpeningMdl[10], (pos.x + angle < 180.0f) ? hop : -hop, pos.y + hop, pos.z);
                Hu3DModelRotSet(OpeningMdl[10], 0.0f, 0.0f, (angle < 180.0f) ? -45.0 : 45.0);
                if (k == 0) {
                    Hu3DMotionSet(OpeningMdl[10], OpeningMdlB0[4]);
                    Hu3DMotionTimeSet(OpeningMdl[10], 30.0f);
                } else if (k == 30) {
                    Hu3DMotionTimeSet(OpeningMdl[10], 29.0f);
                }
            } else if (k == 61) {
                n++;
            } else {
                Hu3DModelAttrSet(OpeningMdl[10], 1);
            }
            k++;
        } else {
            Hu3DModelAttrSet(OpeningMdl[10], 1);
        }
    }
}

void OpeningEvt_A318(s32 arg)
{
    s16 frames = arg;
    HuVecF camPos0 = { 11.0f, 95.0f, 1280.0f };
    HuVecF camTarget0 = { 0.0f, 160.0f, 15.0f };
    HuVecF camPos1 = { -5.0f, 370.0f, 680.0f };
    HuVecF camTarget1 = { 0.0f, 150.0f, 13.0f };
    f32 fov = 15.0f;
    s16 i;

    Hu3DCameraMotionOff(OpeningMdl[12]);
    Hu3DMotionTimeSet(OpeningMdl[13], 0.0f);
    Hu3DCameraMotionOn(OpeningMdl[13], 1);
    Hu3DAmbColorSet(0.5f, 0.5f, 0.5f);
    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
        if (i == 0) {
            Hu3DCameraMotionStart(OpeningMdl[13], 1);
            Hu3DModelAttrReset(OpeningMdl[13], 1);
            Hu3DModelAttrReset(OpeningMdl[13], 0x40000003);
            Hu3DCameraMotionOff(OpeningMdl[12]);
            Hu3DModelAttrSet(OpeningMdl[12], 1);
        }
    }
}

void OpeningEvt_A4D8(s32 arg)
{
    s16 frames = arg;
    f32 t;
    s16 i;

    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
        t = (f32)i / (f32)frames;
        if (i == 0) {
            Hu3DMotionShiftSet(OpeningMdl[9], OpeningMdlBC[5], 0.0f, 20.0f, 0x40000001);
        } else if (i == 140) {
            Hu3DMotionShiftSet(OpeningMdl[9], OpeningMdlBC[6], 90.0f, 24.0f, 0);
        } else if (i == 200) {
            OpeningSeId[3] = HuAudFXPlay(0x39E);
        }
    }
    HuAudFXFadeOut(OpeningSeId[3], 1000);
}

void OpeningEvt_A650(s32 arg)
{
    s16 frames = arg;
    HuVecF pos = { 0.0f, 50.0f, -240.0f };
    f32 unused1;
    s16 unused2;
    s16 i;

    unused2 = 0;
    unused1 = 0.0f;
    Hu3DModelAttrSet(OpeningMdl[10], 1);
    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
    }
}

void OpeningEvt_A6F4(s32 arg)
{
    s16 frames = arg;
    s16 i;

    Hu3DAmbColorSet(0.5f, 0.5f, 0.5f);
    Hu3DMotionTimeSet(OpeningMdl[14], 0.0f);
    Hu3DModelAttrReset(OpeningMdl[14], 1);
    Hu3DModelAttrReset(OpeningMdl[14], 0x40000003);
    Hu3DModelAttrSet(OpeningMdl[13], 1);
    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
        if (i == 1) {
            Hu3DCameraMotionStart(OpeningMdl[14], 1);
        }
    }
}

/* Title character models (OpeningMdl[19..28]) are lit by light 5, shadowed, and a swinging model [27]
 * follows a rotation about the x axis while camera model [15] plays its motion. */
void OpeningEvt_A7F0(s32 arg)
{
    s16 frames = arg;
    Mtx mtx;
    HuVecF axis = { 0.0f, 0.0f, 1.0f };
    HuVecF pos;
    HuVecF shadowPos;
    HuVecF shadowUp;
    HuVecF shadowTarget;
    f32 swing;
    s32 j;
    s32 m;
    s16 i;

    for (j = 1; j <= 5; j++) {
        if (j == 5) {
            for (m = 0; m < TITLE_CHAR_NUM; m++) {
                Hu3DModelLightBitSet(OpeningMdl[19 + m], BootLightId[j]);
            }
        } else {
            for (m = 0; m < TITLE_CHAR_NUM; m++) {
                Hu3DModelLightBitReset(OpeningMdl[19 + m], BootLightId[j]);
                Hu3DModelLightBitReset(OpeningMdl[19 + m], BootLightId[0]);
            }
        }
    }
    Hu3DGLightPosSet(BootLightId[5], 0.0f, 1000.0f, 1000.0f, 0.0f, -1.0f, -1.0f);
    Hu3DGLightColorSet(BootLightId[5], 127, 127, 127, 255);
    Hu3DGLightStaticSet(BootLightId[5], 1);
    Hu3DAmbColorSet(0.5f, 0.5f, 0.5f);
    for (j = 0; j < TITLE_CHAR_NUM; j++) {
        Hu3DModelPosSetV(OpeningMdl[19 + j], &((HuVecF *)OpeningLightTbl)[j]);
        Hu3DModelRotSet(OpeningMdl[19 + j], 0.0f, 0.0f, 0.0f);
        Hu3DModelAttrReset(OpeningMdl[19 + j], 1);
        Hu3DModelAttrSet(OpeningMdl[19 + j], 0x10000000);
        Hu3DModelShadowSet(OpeningMdl[19 + j]);
        if (19 + j == 27) {
            Hu3DModelScaleSet(OpeningMdl[27], 0.8f, 0.8f, 0.8f);
        }
    }
    Hu3DModelShadowMapSet(OpeningMdl[16]);
    shadowPos.x = 0.0f;
    shadowPos.y = 4000.0f;
    shadowPos.z = 4000.0f;
    shadowUp.x = 0.0f;
    shadowUp.y = 1.0f;
    shadowUp.z = -1.0f;
    shadowTarget.x = 0.0f;
    shadowTarget.y = 0.0f;
    shadowTarget.z = -200.0f;
    Hu3DShadowCreate(5.5f, 50.0f, 6000.0f);
    Hu3DShadowPosSet(&shadowPos, &shadowUp, &shadowTarget);
    Hu3DShadowSizeSet(0x1E0);
    Hu3DShadowTPLvlSet(0.2f);
    for (j = 0, m = 0; j <= 11; j++) {
        if (j != 5 && j != 10) {
            CharMotionSet(m, OpeningBss9C[m]);
            CharModelAttrSet(m, 0x40000001);
            m++;
        }
    }
    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
        if (i == 0) {
            Hu3DModelCameraInfoSet(OpeningMdl[15], 1);
            Hu3DModelAttrSet(OpeningMdl[17], 1);
            Hu3DModelAttrSet(OpeningMdl[18], 0x40000001);
            Hu3DModelAttrReset(OpeningMdl[18], 0x40000002);
            OpeningSeId[0] = HuAudFXPlay(0x39F);
        } else if (i == 290) {
            Hu3DCameraMotionStart(OpeningMdl[15], 1);
            Hu3DModelAttrSet(OpeningMdl[18], 0x40000002);
        } else if (i == 320) {
            Hu3DModelAttrSet(OpeningMdl[18], 1);
        } else if (i == 480) {
            Hu3DModelAttrReset(OpeningMdl[17], 1);
        }
        if (Hu3DMotionTimeGet(OpeningMdl[15]) == 240.0f) {
            HuAudFXStop(OpeningSeId[0]);
        }
        swing = 20.0 * sin(3.141592653589793 * (i * 4) / 180.0);
        PSMTXRotAxisRad(mtx, &axis, 0.017453292f * swing);
        pos.x = 0.0f;
        pos.y = -100.0f;
        pos.z = 0.0f;
        PSMTXMultVec(mtx, &pos, &pos);
        PSVECAdd(&pos, (HuVecF *)&OpeningLightTbl[24], &pos);
        pos.y += 100.0;
        Hu3DModelPosSetV(OpeningMdl[27], &pos);
        Hu3DModelRotSet(OpeningMdl[27], 0.0f, 0.0f, swing);
    }
    for (j = 0; j < TITLE_CHAR_NUM; j++) {
        Hu3DModelShadowReset(OpeningMdl[19 + j]);
    }
    Hu3DModelShadowMapReset(OpeningMdl[16]);
    Hu3DModelScaleSet(OpeningMdl[27], 1.0f, 1.0f, 1.0f);
}

/* Builds the opening scene models (OpeningMdl) and their motions; ends with OpeningDispOff. */
void OpeningCreate(void)
{
    s32 i;
    s32 j;

#define OPEN_MODEL(idx, num) OpeningMdl[idx] = Hu3DModelCreate(HuDataSelHeapReadNum(num, HU_MEMNUM_OVL, HEAP_DATA))
    OPEN_MODEL(2, 0xF00012);
    OPEN_MODEL(3, 0xF00013);
    Hu3DModelAttrSet(OpeningMdl[2], 0x40000003);
    Hu3DModelAttrSet(OpeningMdl[3], 0x40000003);
    OPEN_MODEL(4, 0xF00014);
    OPEN_MODEL(5, 0xF00015);
    OPEN_MODEL(6, 0xF00016);
    Hu3DModelAttrSet(OpeningMdl[4], 0x400000C0);
    Hu3DModelAttrSet(OpeningMdl[5], 0x400000C0);
    Hu3DModelAttrSet(OpeningMdl[6], 0x400000C0);
    OPEN_MODEL(1, 0xF00017);
    for (i = 0; i < 5; i++) {
        OpeningMdlCC[i] = Hu3DJointMotion(OpeningMdl[1], HuDataSelHeapReadNum(0xF00018 + i, HU_MEMNUM_OVL, HEAP_DATA));
    }
    Hu3DModelAttrSet(OpeningMdl[1], 0x10000000);
    OpeningMdl[0] = TitleObj->mdlId[0];
    Hu3DModelAttrSet(OpeningMdl[0], 0x10000000);
    OPEN_MODEL(7, 0xF00026);
    OPEN_MODEL(8, 0xF00027);
    OPEN_MODEL(11, 0xF00028);
    OPEN_MODEL(9, 0xF00029);
    for (i = 0; i < 8; i++) {
        OpeningMdlBC[i] = Hu3DJointMotion(OpeningMdl[9], HuDataSelHeapReadNum(0xF0002A + i, HU_MEMNUM_OVL, HEAP_DATA));
    }
    OpeningMdl[10] = TitleObj->mdlId[10];
    for (i = 0; i < 6; i++) {
        OpeningMdlB0[i] = Hu3DJointMotion(OpeningMdl[10], HuDataSelHeapReadNum(0xF00033 + i, HU_MEMNUM_OVL, HEAP_DATA));
    }
    OPEN_MODEL(12, 0xF00039);
    OPEN_MODEL(13, 0xF0003A);
    OPEN_MODEL(14, 0xF0003B);
    Hu3DModelAttrSet(OpeningMdl[12], 0x40000003);
    Hu3DModelAttrSet(OpeningMdl[13], 0x40000003);
    Hu3DModelAttrSet(OpeningMdl[14], 0x40000003);
    OPEN_MODEL(15, 0xF0003C);
    Hu3DModelAttrSet(OpeningMdl[15], 0x40000002);
    for (i = 0, j = 0; i <= 11; i++) {
        if (i == 5 || i == 10) {
            continue;
        }
        OpeningMdl[19 + j] = TitleObj->mdlId[i];
        OpeningBss9C[j] = Hu3DJointMotion(OpeningMdl[19 + j], HuDataSelHeapReadNum(0xF00040 + j, HU_MEMNUM_OVL, HEAP_DATA));
        j++;
    }
    OPEN_MODEL(17, 0xF0003E);
    Hu3DModelAttrSet(OpeningMdl[17], 0x40000002);
    OPEN_MODEL(16, 0xF0003D);
    OPEN_MODEL(18, 0xF0003F);
    Hu3DModelAttrSet(OpeningMdl[18], 0x40000002);
#undef OPEN_MODEL
    OpeningDispOff();
}

#pragma dont_inline on
/* Hides the opening scene: light bits cleared, hidden attr, shadow reset, normal motion speed. */
void OpeningDispOff(void)
{
    s16 i;
    s16 j;

    for (i = 0; i < OPENING_MODEL_NUM; i++) {
        for (j = 1; j <= 5; j++) {
            Hu3DModelLightBitReset(OpeningMdl[i], BootLightId[j]);
        }
        Hu3DModelLightBitReset(OpeningMdl[i], BootLightId[0]);
        Hu3DModelAttrSet(OpeningMdl[i], 1);
        Hu3DModelShadowReset(OpeningMdl[i]);
        Hu3DMotionSpeedSet(OpeningMdl[i], 1.0f);
    }
    Hu3DBGColorSet(0, 0, 0);
    BootFrameCount = 0;
}
#pragma dont_inline reset

/* Plays the opening: starts OpeningEventExec and waits for it to finish. With enablePrompt, A or Start
 * skips it (only in overlay 3 once the wipe is idle). Then fades out and hides every opening model. */
void OpeningExec(s32 enablePrompt)
{
    HUPROCESS *eventProc;
    u32 frame;
    s16 j;
    s16 k;
    s16 i;

    Hu3DAmbColorSet(0.5f, 0.5f, 0.5f);
    OpeningWinId[0] = HuWinExCreateFrame(-10000.0f, 364.0f, 0x220, 0x44, -1, 9);
    HuWinAttrSet(OpeningWinId[0], 0x800);
    OpeningEventProc = 0;
    eventProc = HuPrcChildCreate(OpeningEventExec, 0x100, 0x3000, 0, HuPrcCurrentGet());
    frame = 0;
    while (OpeningEventProc == 0) {
        if (enablePrompt != 0) {
            if (omcurovl == 3 && (HuPadBtnDown[0] & PAD_BUTTON_A) && (u8)WipeStatGet() == 0) {
                break;
            }
            if (omcurovl == 3 && (HuPadBtnDown[0] & PAD_BUTTON_START) && (u8)WipeStatGet() == 0) {
                break;
            }
        }
        frame++;
        HuPrcVSleep();
    }
    HuAudSeqAllFadeOut(1000);
    HuAudSStreamAllFadeOut(1000);
    for (i = 0; i < (u32)OPENING_SE_NUM; i++) {
        HuAudFXFadeOut(OpeningSeId[i], 1000);
    }
    WipeCreate(2, 0, 30);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    HuPrcKill(eventProc);
    for (i = 0; i < 1U; i++) {
        HuWinExKill(OpeningWinId[i]);
    }
    for (j = 0; j < OPENING_MODEL_NUM; j++) {
        for (k = 1; k <= 5; k++) {
            Hu3DModelLightBitReset(OpeningMdl[j], BootLightId[k]);
        }
        Hu3DModelLightBitReset(OpeningMdl[j], BootLightId[0]);
        Hu3DModelAttrSet(OpeningMdl[j], 1);
        Hu3DModelShadowReset(OpeningMdl[j]);
        Hu3DMotionSpeedSet(OpeningMdl[j], 1.0f);
    }
    Hu3DBGColorSet(0, 0, 0);
    BootFrameCount = 0;
}

#define FRAMES_F(f) ((s32)(f64)(f))

/* The opening movie script: sets up the shot lights, shadow and models, then runs the scenes in order
 * (each one spawns OpeningEvt_* callbacks and captions) and finally raises OpeningEventProc. */
void OpeningEventExec(void)
{
    s16 frames;
    s16 i;
    s16 j;
    s16 k;

    BootFrameCount = 0;
    {
        HuVecF camPos = { 100.0f, 130.0f, 600.0f };
        HuVecF camTarget = { 100.0f, 100.0f, 0.0f };
        f32 fov = 40.0f;

        OpeningCameraSet(&camPos, &camTarget, fov);
    }
    Hu3DMotionTimeSet(OpeningMdl[2], 0.0f);
    Hu3DGLightPosSet(BootLightId[1], -300.0f, 1000.0f, 1000.0f, 0.3f, -1.0f, -1.0f);
    Hu3DGLightColorSet(BootLightId[1], 127, 127, 127, 255);
    {
        HuVecF shadowPos;
        HuVecF shadowUp;
        HuVecF shadowTarget;

        shadowPos.x = -2000.0f;
        shadowPos.y = 4000.0f;
        shadowPos.z = 1000.0f;
        shadowUp.x = 0.0f;
        shadowUp.y = 1.0f;
        shadowUp.z = 0.0f;
        shadowTarget.x = 0.0f;
        shadowTarget.y = 0.0f;
        shadowTarget.z = 5.0f;
        Hu3DShadowCreate(8.5f, 50.0f, 6000.0f);
        Hu3DShadowSizeSet(192);
        Hu3DShadowPosSet(&shadowPos, &shadowUp, &shadowTarget);
    }
    Hu3DShadowTPLvlSet(0.4f);
    for (i = 1; i <= 5; i++) {
        if (i == 1) {
            Hu3DModelLightBitSet(OpeningMdl[0], BootLightId[i]);
            Hu3DModelLightBitSet(OpeningMdl[1], BootLightId[i]);
        } else {
            Hu3DModelLightBitReset(OpeningMdl[0], BootLightId[i]);
            Hu3DModelLightBitReset(OpeningMdl[1], BootLightId[i]);
        }
    }
    Hu3DModelLightBitReset(OpeningMdl[0], BootLightId[0]);
    Hu3DModelLightBitReset(OpeningMdl[1], BootLightId[0]);
    Hu3DModelAttrReset(OpeningMdl[3], 1);
    Hu3DModelAttrReset(OpeningMdl[2], 1);
    Hu3DModelAttrReset(OpeningMdl[2], 0x40000002);
    Hu3DModelAttrReset(OpeningMdl[3], 0x40000002);
    Hu3DModelShadowMapSet(OpeningMdl[2]);
    Hu3DModelLayerSet(OpeningMdl[2], 0);
    Hu3DModelLayerSet(OpeningMdl[3], 1);
    {
        HuVecF charPos = { 500.0f, 0.0f, -200.0f };

        Hu3DModelAttrReset(OpeningMdl[0], 1);
        Hu3DModelPosSetV(OpeningMdl[0], &charPos);
    }
    CharMotionSet(0, OpeningCharMdl[1]);
    HuAudSStreamPlay(0);
    WipeCreate(1, 0, 30);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    HuWinExOpen(OpeningWinId[0]);

    frames = 300;
    EventCreate(OpeningEvt_5E98, FRAMES_F(frames), 0);
    EventCreate(OpeningEvt_65E8, FRAMES_F(frames), 0);
    MessStart(0, 0x60000, FRAMES_F(frames));
    frames = 300;
    EventCreate(OpeningEvt_68CC, FRAMES_F(frames), 0);
    EventCreate(OpeningEvt_6A6C, FRAMES_F(frames), 0);
    MessStart(0, 0x60001, FRAMES_F(frames));
    frames = 300;
    EventCreate(OpeningEvt_7278, FRAMES_F(frames), 0);
    EventCreate(OpeningEvt_7398, FRAMES_F(frames), 0);
    EventCreate(OpeningEvt_7438, FRAMES_F(frames), 0);
    MessStart(0, 0x60002, FRAMES_F(frames));
    frames = 300;
    EventCreate(OpeningEvt_7854, FRAMES_F(frames), 0);
    EventCreate(OpeningEvt_7A70, FRAMES_F(frames), 0);
    MessStart(0, 0x60003, FRAMES_F(frames));
    frames = 300;
    EventCreate(OpeningEvt_7BE0, FRAMES_F(frames), 0);
    EventCreate(OpeningEvt_827C, FRAMES_F(frames), 0);
    MessStart(0, 0x60004, FRAMES_F(frames));
    HuWinExClose(OpeningWinId[0]);
    WipeCreate(2, 0, 30);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    HuPrcSleep(30);
    CharModelAttrSet(0, 1);
    Hu3DModelAttrSet(OpeningMdl[1], 1);
    Hu3DModelAttrSet(OpeningMdl[2], 1);
    Hu3DModelAttrSet(OpeningMdl[3], 1);
    Hu3DModelAttrSet(OpeningMdl[2], 0x40000002);
    Hu3DModelAttrSet(OpeningMdl[3], 0x40000002);
    Hu3DMotionTimeSet(OpeningMdl[2], 0.0f);
    Hu3DMotionTimeSet(OpeningMdl[3], 0.0f);
    for (i = 0; i < OPENING_MODEL_NUM; i++) {
        Hu3DModelAttrSet(OpeningMdl[i], 1);
    }
    Hu3DModelAttrReset(OpeningMdl[15], 1);
    Hu3DModelAttrReset(OpeningMdl[16], 1);
    Hu3DModelAttrReset(OpeningMdl[17], 1);
    Hu3DModelAttrReset(OpeningMdl[18], 1);
    Hu3DMotionTimeSet(OpeningMdl[15], 0.0f);
    Hu3DMotionTimeSet(OpeningMdl[17], 0.0f);
    Hu3DMotionTimeSet(OpeningMdl[18], 0.0f);
    EventCreate(OpeningEvt_A7F0, 830, 0);
    WipeCreate(1, 0, 30);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    HuWinExOpen(OpeningWinId[0]);
    HuPrcSleep(10);
    MessStart(0, 0x6000D, 240);
    Hu3DModelAttrReset(OpeningMdl[17], 0x40000002);
    MessStart(0, 0x6000E, 360);
    HuWinExClose(OpeningWinId[0]);
    HuPrcSleep(180);
    WipeCreate(2, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    Hu3DMotionTimeSet(OpeningMdl[15], 0.0f);
    Hu3DMotionTimeSet(OpeningMdl[17], 0.0f);
    Hu3DCameraMotionOff(OpeningMdl[15]);
    Hu3DModelAttrSet(OpeningMdl[15], 0x40000002);
    Hu3DModelAttrSet(OpeningMdl[17], 0x40000002);
    for (i = 0; i < OPENING_MODEL_NUM; i++) {
        Hu3DModelAttrSet(OpeningMdl[i], 1);
    }
    WipeCreate(1, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    WipeCreate(1, 0, 10);
    frames = 120;
    EventCreate(OpeningEvt_8830, FRAMES_F(frames), 0);
    HuPrcSleep(FRAMES_F(frames));
    WipeCreate(2, 0, 10);
    EventCreate(OpeningEvt_8C5C, 10, 0);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    Hu3DModelAttrSet(OpeningMdl[7], 1);
    Hu3DModelAttrSet(OpeningMdl[8], 1);
    for (i = 0; i < OPENING_MODEL_NUM; i++) {
        Hu3DModelAttrSet(OpeningMdl[i], 1);
    }
    HuPrcSleep(30);
    WipeCreate(1, 0, 20);
    frames = 150;
    EventCreate(OpeningEvt_8DB8, FRAMES_F(frames), 0);
    EventCreate(OpeningEvt_8F28, FRAMES_F(frames), 0);
    EventCreate(OpeningEvt_90C0, FRAMES_F(frames), 0);
    HuPrcSleep(30);
    HuWinExOpen(OpeningWinId[0]);
    MessStart(0, 0x60006, FRAMES_F(frames - 30));
    WipeCreate(2, 0, 30);
    HuWinExClose(OpeningWinId[0]);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    Hu3DCameraMotionOff(OpeningMdl[11]);
    for (i = 0; i < OPENING_MODEL_NUM; i++) {
        Hu3DModelAttrSet(OpeningMdl[i], 1);
    }
    Hu3DModelPosSet(OpeningMdl[9], 0.0f, 0.0f, 0.0f);
    Hu3DModelAttrReset(OpeningMdl[9], 1);
    Hu3DModelAttrReset(OpeningMdl[12], 1);
    frames = 300;
    Hu3DCameraMotionOn(OpeningMdl[12], 1);
    EventCreate(OpeningEvt_9484, FRAMES_F(frames), 0);
    EventCreate(OpeningEvt_9704, FRAMES_F(frames), 0);
    EventCreate(OpeningEvt_9A3C, FRAMES_F(frames), 0);
    WipeCreate(1, 0, 30);
    HuPrcSleep(110);
    OpeningSeId[2] = HuAudFXPlay(0x39D);
    HuWinExOpen(OpeningWinId[0]);
    HuPrcSleep(10);
    MessStart(0, 0x60007, FRAMES_F(frames - 120));
    frames = 900;
    EventCreate(OpeningEvt_A318, FRAMES_F(frames), 0);
    EventCreate(OpeningEvt_9CA0, FRAMES_F(frames), 0);
    EventCreate(OpeningEvt_9ED4, FRAMES_F(frames), 0);
    HuPrcVSleep();
    {
        s16 msgFrames[3] = { 299, 299, 299 };

        MessStart(0, 0x60008, FRAMES_F(msgFrames[0]));
        MessStart(0, 0x60009, FRAMES_F(msgFrames[1]));
        MessStart(0, 0x6000A, FRAMES_F(msgFrames[2]));
    }
    Hu3DCameraMotionOff(OpeningMdl[13]);
    frames = 300;
    Hu3DCameraMotionOn(OpeningMdl[14], 1);
    EventCreate(OpeningEvt_A6F4, FRAMES_F(frames), 0);
    EventCreate(OpeningEvt_A4D8, FRAMES_F(frames), 0);
    EventCreate(OpeningEvt_A650, FRAMES_F(frames), 0);
    MessStart(0, 0x6000B, FRAMES_F(frames));
    HuWinExClose(OpeningWinId[0]);
    WipeCreate(2, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    Hu3DCameraMotionOff(OpeningMdl[14]);
    for (j = 0; j < OPENING_MODEL_NUM; j++) {
        for (k = 1; k <= 5; k++) {
            Hu3DModelLightBitReset(OpeningMdl[j], BootLightId[k]);
        }
        Hu3DModelLightBitReset(OpeningMdl[j], BootLightId[0]);
        Hu3DModelAttrSet(OpeningMdl[j], 1);
        Hu3DModelShadowReset(OpeningMdl[j]);
        Hu3DMotionSpeedSet(OpeningMdl[j], 1.0f);
    }
    Hu3DBGColorSet(0, 0, 0);
    BootFrameCount = 0;
    OpeningEventProc = 1;
    while (TRUE) {
        HuPrcVSleep();
    }
}

/* MP6 OpeningKill did work; MP7 left an empty stub. */
void OpeningKill(void)
{
}

#pragma dont_inline on
/* Shows window windowIndex (all others off) with message, or clears it when message is 0. */
void MessStart(s16 windowIndex, u32 message, s16 frameCount)
{
    u32 i;

    for (i = 0; i < 1; i++) {
        HuWinDispOff(OpeningWinId[i]);
    }
    HuWinDispOn(OpeningWinId[windowIndex]);
    if (message != 0) {
        HuWinMesSet(OpeningWinId[windowIndex], message);
    } else {
        HuWinHomeClear(OpeningWinId[windowIndex]);
    }
    if (frameCount >= 0 && frameCount != 0) {
        HuPrcSleep(frameCount);
    }
}
#pragma dont_inline reset

/* Event process: calls the callback stored by EventCreate with its two values, then ends. */
void EventExec(void)
{
    HUPROCESS *process = HuPrcCurrentGet();
    s32 *work = process->property;

    ((void (*)(s32, s32))work[0])(work[1], work[2]);
    HuPrcEnd();
}

void EventDestroy(void)
{
    HUPROCESS *process = HuPrcCurrentGet();

    HuMemDirectFree(process->property);
}

#pragma dont_inline on
/* Starts a child process that calls callback(arg0, arg1); the destructor frees its work. */
void EventCreate(EVENTFUNC callback, s32 arg0, s32 arg1)
{
    HUPROCESS *process;
    s32 *work;

    process = HuPrcChildCreate(EventExec, 0x100, 0x2800, 0, HuPrcCurrentGet());
    work = HuMemDirectMalloc(0, sizeof(*work) * 3);
    process->property = work;
    HuPrcDestructorSet2(process, EventDestroy);
    work[0] = (s32)callback;
    work[1] = arg0;
    work[2] = arg1;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Camera 1 at pos looking at target: derives pitch/yaw from the direction and builds the up vector. */
void OpeningCameraSet(HuVecF *pos, HuVecF *target, f32 fov)
{
    HuVecF up;
    HuVecF dir;
    HuVecF ref = { 0.0f, 0.0f, -1.0f };
    HuVecF dirYZ;
    HuVecF flat;
    f32 pitch;
    f32 yaw;
    f32 near;
    f32 far;
    f32 dotP;
    f32 dotY;
    f32 pitchTmp;
    f32 pitchTmp2;
    f32 yawTmp;
    f32 yawTmp2;

    PSVECSubtract(target, pos, &dir);
    if (dir.z > 0.0) {
        ref.z = 1.0f;
    }
    dirYZ = dir;
    dirYZ.x = 0.0f;
    PSVECNormalize(&dirYZ, &dirYZ);
    dotP = PSVECDotProduct(&ref, &dirYZ);
    pitchTmp = acos(dotP);
    pitchTmp2 = pitchTmp;
    pitch = pitchTmp2;
    flat = dir;
    flat.y = 0.0f;
    PSVECNormalize(&flat, &flat);
    dotY = PSVECDotProduct(&ref, &flat);
    yawTmp = acos(dotY);
    yawTmp2 = yawTmp;
    yaw = yawTmp2;
    up.x = sin(yaw) * sin(pitch);
    up.y = cos(pitch);
    up.z = cos(yaw) * sin(pitch);
    Hu3DCameraPosSet(1, pos->x, pos->y, pos->z, up.x, up.y, up.z, target->x, target->y, target->z);
    near = 20.0f;
    far = 30000.0f;
    Hu3DCameraPerspectiveSet(1, fov, near, far, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 640, 480);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Turns off the camera motion of the six opening camera models. */
void OpeningCamMotionOff(void)
{
    Hu3DCameraMotionOff(OpeningMdl[2]);
    Hu3DCameraMotionOff(OpeningMdl[11]);
    Hu3DCameraMotionOff(OpeningMdl[12]);
    Hu3DCameraMotionOff(OpeningMdl[13]);
    Hu3DCameraMotionOff(OpeningMdl[14]);
    Hu3DCameraMotionOff(OpeningMdl[15]);
}
#pragma dont_inline reset
