#define MATH_CPLUSPLUS_INLINE
/* Board-side math helpers for transforms, camera projection, and motion curves. */
#include "game/board/math.h"
#include "math.h"

#include "game/board/camera.h"
#include "game/disp.h"
#include "game/frand.h"
#include "game/hu3d.h"
#include "game/memory.h"

#include "humath.h"

#pragma unsigned_char off

#pragma optimization_level 4

#define MB_TRIG_TABLE_COUNT 2048
#define MB_TRIG_TABLE_BYTES (MB_TRIG_TABLE_COUNT * sizeof(float))
#define MB_TRIG_BYTE_MASK (MB_TRIG_TABLE_BYTES - sizeof(float))
#define MB_TRIG_DEG_SCALE (MB_TRIG_TABLE_BYTES / 360.0f)
#define MB_TRIG_RAD_SCALE 1303.7972f
#define MB_TRIG_COS_OFFSET(angle, scale) \
    (((s32)((angle) * (scale)) + 2) & MB_TRIG_BYTE_MASK)
#define MB_TRIG_SIN_OFFSET(angle, scale) \
    (((s32)((angle) * (scale)) - 2046) & MB_TRIG_BYTE_MASK)

static float *CosTab;
typedef s16 MBMODELID;
extern HU3D_MODELID MBModelIDGet(MBMODELID id);
static HuVecF objectBBox[8];
static HuVecF objectBBoxView[8];

/* Board setup calls this before angle helpers use the shared cosine lookup table. */
void MBCosTabInit(void)
{
    s32 i;

    CosTab = HuMemDirectMallocNum(HEAP_HEAP, MB_TRIG_TABLE_BYTES, 0x10000000);
    for (i = 0; i < MB_TRIG_TABLE_COUNT;) {
        CosTab[i] = cos(M_PI*((360.0f / MB_TRIG_TABLE_COUNT) * i)/180.0);
        i++;
    }
}

/* Board teardown calls this to release the angle lookup table created during setup. */
void MBCosTabClose(void)
{
    if (CosTab != NULL) {
        HuMemDirectFree(CosTab);
        CosTab = NULL;
    }
}

float MBCosDeg(float deg)
{
    return *(float *)((u8 *)CosTab + MB_TRIG_COS_OFFSET(deg, MB_TRIG_DEG_SCALE));
}

float MBCosRad(float rad)
{
    return *(float *)((u8 *)CosTab + MB_TRIG_COS_OFFSET(rad, MB_TRIG_RAD_SCALE));
}

float MBSinDeg(float deg)
{
    return *(float *)((u8 *)CosTab + MB_TRIG_SIN_OFFSET(deg, MB_TRIG_DEG_SCALE));
}

float MBSinRad(float rad)
{
    return *(float *)((u8 *)CosTab + MB_TRIG_SIN_OFFSET(rad, MB_TRIG_RAD_SCALE));
}

#ifdef __MWERKS__

/* Rotates the Y/Z rows of an existing matrix by an X-axis sine/cosine pair. */
void MBMtxRotTrigX(register Mtx mtx, register float sin, register float cos)
{
    asm {
        frsp sin, sin
        frsp cos, cos
        psq_l fp6, 32(mtx), 0, 0
        ps_merge00 sin, sin, sin
        psq_l fp7, 40(mtx), 0, 0
        ps_merge00 cos, cos, cos
        psq_l fp4, 16(mtx), 0, 0
        ps_mul fp8, sin, fp6
        psq_l fp5, 24(mtx), 0, 0
        ps_mul fp9, sin, fp7
        ps_msub fp8, cos, fp4, fp8
        ps_msub fp9, cos, fp5, fp9
        ps_mul fp4, sin, fp4
        psq_st fp8, 16(mtx), 0, 0
        ps_mul fp5, sin, fp5
        psq_st fp9, 24(mtx), 0, 0
        ps_madd fp4, cos, fp6, fp4
        ps_madd fp5, cos, fp7, fp5
        psq_st fp4, 32(mtx), 0, 0
        psq_st fp5, 40(mtx), 0, 0
    }
}

/* Rotates the X/Z rows of an existing matrix by a Y-axis sine/cosine pair. */
void MBMtxRotTrigY(register Mtx mtx, register float sin, register float cos)
{
    asm {
        frsp cos, cos
        frsp sin, sin
        psq_l fp4, 0(mtx), 0, 0
        ps_merge00 cos, cos, cos
        psq_l fp5, 8(mtx), 0, 0
        ps_merge00 sin, sin, sin
        psq_l fp6, 32(mtx), 0, 0
        ps_mul fp8, cos, fp4
        psq_l fp7, 40(mtx), 0, 0
        ps_mul fp9, cos, fp5
        ps_madd fp8, sin, fp6, fp8
        ps_madd fp9, sin, fp7, fp9
        ps_mul fp4, sin, fp4
        ps_mul fp5, sin, fp5
        psq_st fp8, 0(mtx), 0, 0
        ps_msub fp4, cos, fp6, fp4
        psq_st fp9, 8(mtx), 0, 0
        ps_msub fp5, cos, fp7, fp5
        psq_st fp4, 32(mtx), 0, 0
        psq_st fp5, 40(mtx), 0, 0
    }
}

/* Rotates the X/Y rows of an existing matrix by a Z-axis sine/cosine pair. */
void MBMtxRotTrigZ(register Mtx mtx, register float sin, register float cos)
{
    asm {
        frsp sin, sin
        frsp cos, cos
        psq_l fp6, 16(mtx), 0, 0
        ps_merge00 sin, sin, sin
        psq_l fp7, 24(mtx), 0, 0
        ps_merge00 cos, cos, cos
        psq_l fp4, 0(mtx), 0, 0
        ps_mul fp8, sin, fp6
        psq_l fp5, 8(mtx), 0, 0
        ps_mul fp9, sin, fp7
        ps_msub fp8, cos, fp4, fp8
        ps_mul fp4, sin, fp4
        ps_msub fp9, cos, fp5, fp9
        psq_st fp8, 0(mtx), 0, 0
        ps_mul fp5, sin, fp5
        ps_madd fp4, cos, fp6, fp4
        psq_st fp9, 8(mtx), 0, 0
        ps_madd fp5, cos, fp7, fp5
        psq_st fp4, 16(mtx), 0, 0
        psq_st fp5, 24(mtx), 0, 0
    }
}

#else
/* Applies an X-axis rotation to each column of the existing matrix. */
void MBMtxRotTrigX(Mtx mtx, float sin, float cos)
{
    float y;
    float z;
    s32 i;

    for (i = 0; i < 4; i++) {
        y = mtx[1][i];
        z = mtx[2][i];
        mtx[1][i] = (cos * y) - (sin * z);
        mtx[2][i] = (sin * y) + (cos * z);
    }
}

/* Applies a Y-axis rotation to each column of the existing matrix. */
void MBMtxRotTrigY(Mtx mtx, float sin, float cos)
{
    float x;
    float z;
    s32 i;

    for (i = 0; i < 4; i++) {
        x = mtx[0][i];
        z = mtx[2][i];
        mtx[0][i] = (cos * x) + (sin * z);
        mtx[2][i] = (-sin * x) + (cos * z);
    }
}

/* Applies a Z-axis rotation to each column of the existing matrix. */
void MBMtxRotTrigZ(Mtx mtx, float sin, float cos)
{
    float x;
    float y;
    s32 i;

    for (i = 0; i < 4; i++) {
        x = mtx[0][i];
        y = mtx[1][i];
        mtx[0][i] = (cos * x) - (sin * y);
        mtx[1][i] = (sin * x) + (cos * y);
    }
}

#endif

#ifdef __MWERKS__
/* Builds an X-rotated matrix whose three basis rows carry the supplied scale. */
void MBMtxRotTrigScaleX(register Mtx mtx, register float sin, register float cos,
    register HuVecF *scale)
{
    asm {
        frsp sin, sin
        frsp cos, cos
        lfs fp4, 0(scale)
        psq_l fp5, 4(scale), 0, 0
        fneg fp6, sin
        stfs fp4, 0(mtx)
        ps_sub fp7, fp5, fp5
        ps_merge00 fp8, cos, fp6
        ps_merge00 fp9, sin, cos
        psq_st fp7, 4(mtx), 0, 0
        psq_st fp7, 12(mtx), 0, 0
        ps_mul fp8, fp8, fp5
        ps_mul fp9, fp9, fp5
        psq_st fp7, 28(mtx), 0, 0
        stfs fp7, 44(mtx)
        psq_st fp8, 20(mtx), 0, 0
        psq_st fp9, 36(mtx), 0, 0
    }
}
#else
/* Builds an X-rotated matrix whose three basis rows carry the supplied scale. */
void MBMtxRotTrigScaleX(Mtx mtx, float sin, float cos, HuVecF *scale)
{
    mtx[0][0] = scale->x;
    mtx[0][1] = 0.0f;
    mtx[0][2] = 0.0f;
    mtx[0][3] = 0.0f;
    mtx[1][0] = 0.0f;
    mtx[1][1] = cos * scale->y;
    mtx[1][2] = -sin * scale->z;
    mtx[1][3] = 0.0f;
    mtx[2][0] = 0.0f;
    mtx[2][1] = sin * scale->y;
    mtx[2][2] = cos * scale->z;
    mtx[2][3] = 0.0f;
}

#endif

#ifdef __MWERKS__
/* Builds a Y-rotated matrix whose three basis rows carry the supplied scale. */
void MBMtxRotTrigScaleY(register Mtx mtx, register float sin, register float cos,
    register HuVecF *scale)
{
    asm {
        frsp sin, sin
        frsp cos, cos
        psq_l fp4, 0(scale), 0, 0
        lfs fp6, 8(scale)
        ps_sub fp7, fp4, fp4
        fmuls fp8, cos, fp4
        fmuls fp9, sin, fp6
        ps_merge11 fp5, fp7, fp4
        ps_merge00 fp8, fp8, fp7
        ps_merge00 fp9, fp9, fp7
        psq_st fp5, 16(mtx), 0, 0
        psq_st fp7, 24(mtx), 0, 0
        fneg fp5, sin
        psq_st fp8, 0(mtx), 0, 0
        psq_st fp9, 8(mtx), 0, 0
        fmuls fp8, fp5, fp4
        fmuls fp9, cos, fp6
        ps_merge00 fp8, fp8, fp7
        ps_merge00 fp9, fp9, fp7
        psq_st fp8, 32(mtx), 0, 0
        psq_st fp9, 40(mtx), 0, 0
    }
}
#else
/* Builds a Y-rotated matrix whose three basis rows carry the supplied scale. */
void MBMtxRotTrigScaleY(Mtx mtx, float sin, float cos, HuVecF *scale)
{
    mtx[0][0] = cos * scale->x;
    mtx[0][1] = 0.0f;
    mtx[0][2] = sin * scale->z;
    mtx[0][3] = 0.0f;
    mtx[1][0] = 0.0f;
    mtx[1][1] = scale->y;
    mtx[1][2] = 0.0f;
    mtx[1][3] = 0.0f;
    mtx[2][0] = -sin * scale->x;
    mtx[2][1] = 0.0f;
    mtx[2][2] = cos * scale->z;
    mtx[2][3] = 0.0f;
}
#endif

#ifdef __MWERKS__
/* Builds a Z-rotated matrix whose three basis rows carry the supplied scale. */
void MBMtxRotTrigScaleZ(register Mtx mtx, register float sin, register float cos,
    register HuVecF *scale)
{
    asm {
        frsp sin, sin
        frsp cos, cos
        psq_l fp4, 0(scale), 0, 0
        lfs fp5, 8(scale)
        fneg fp6, sin
        ps_sub fp7, fp4, fp4
        ps_merge00 fp9, sin, cos
        ps_merge00 fp8, cos, fp6
        psq_st fp7, 8(mtx), 0, 0
        ps_merge00 fp5, fp5, fp7
        psq_st fp7, 24(mtx), 0, 0
        ps_mul fp8, fp8, fp4
        psq_st fp7, 32(mtx), 0, 0
        psq_st fp5, 40(mtx), 0, 0
        ps_mul fp9, fp9, fp4
        psq_st fp8, 0(mtx), 0, 0
        psq_st fp9, 16(mtx), 0, 0
    }
}
#else
/* Builds a Z-rotated matrix whose three basis rows carry the supplied scale. */
void MBMtxRotTrigScaleZ(Mtx mtx, float sin, float cos, HuVecF *scale)
{
    mtx[0][0] = cos * scale->x;
    mtx[0][1] = -sin * scale->y;
    mtx[0][2] = 0.0f;
    mtx[0][3] = 0.0f;
    mtx[1][0] = sin * scale->x;
    mtx[1][1] = cos * scale->y;
    mtx[1][2] = 0.0f;
    mtx[1][3] = 0.0f;
    mtx[2][0] = 0.0f;
    mtx[2][1] = 0.0f;
    mtx[2][2] = scale->z;
    mtx[2][3] = 0.0f;
}

#endif

/* Looks up sine and cosine in the shared table, then rotates about the selected axis in degrees. */
void MBMtxRotAxisDeg(Mtx mtx, s8 axis, float angle)
{
    float *table;
    s32 offset;

    offset = (s32)(angle * MB_TRIG_DEG_SCALE);
    table = CosTab;
    MTXRotTrig(mtx, axis,
        *(float *)((u8 *)table + ((offset - 2046) & MB_TRIG_BYTE_MASK)),
        *(float *)((u8 *)table + ((offset + 2) & MB_TRIG_BYTE_MASK)));
}

/* Looks up sine and cosine in the shared table, then rotates about the selected axis in radians. */
void MBMtxRotAxisRad(Mtx mtx, s8 axis, float angle)
{
    float *table;
    s32 offset;

    offset = (s32)(angle * MB_TRIG_RAD_SCALE);
    table = CosTab;
    MTXRotTrig(mtx, axis,
        *(float *)((u8 *)table + ((offset - 2046) & MB_TRIG_BYTE_MASK)),
        *(float *)((u8 *)table + ((offset + 2) & MB_TRIG_BYTE_MASK)));
}

/* Applies an X-axis matrix rotation using an angle measured in degrees. */
void MBMtxRotXDeg(Mtx mtx, float angle)
{
    s32 offset = (s32)(angle * MB_TRIG_DEG_SCALE);
    float *table = CosTab;

    MBMtxRotTrigX(mtx,
        *(float *)((u8 *)table + ((offset - 2046) & MB_TRIG_BYTE_MASK)),
        *(float *)((u8 *)table + ((offset + 2) & MB_TRIG_BYTE_MASK)));
}

/* Applies an X-axis matrix rotation using an angle measured in radians. */
void MBMtxRotXRad(Mtx mtx, float angle)
{
    s32 offset = (s32)(angle * MB_TRIG_RAD_SCALE);
    float *table = CosTab;

    MBMtxRotTrigX(mtx,
        *(float *)((u8 *)table + ((offset - 2046) & MB_TRIG_BYTE_MASK)),
        *(float *)((u8 *)table + ((offset + 2) & MB_TRIG_BYTE_MASK)));
}

/* Applies a Y-axis matrix rotation using an angle measured in degrees. */
void MBMtxRotYDeg(Mtx mtx, float angle)
{
    s32 offset = (s32)(angle * MB_TRIG_DEG_SCALE);
    float *table = CosTab;

    MBMtxRotTrigY(mtx,
        *(float *)((u8 *)table + ((offset - 2046) & MB_TRIG_BYTE_MASK)),
        *(float *)((u8 *)table + ((offset + 2) & MB_TRIG_BYTE_MASK)));
}

/* Applies a Y-axis matrix rotation using an angle measured in radians. */
void MBMtxRotYRad(Mtx mtx, float angle)
{
    s32 offset = (s32)(angle * MB_TRIG_RAD_SCALE);
    float *table = CosTab;

    MBMtxRotTrigY(mtx,
        *(float *)((u8 *)table + ((offset - 2046) & MB_TRIG_BYTE_MASK)),
        *(float *)((u8 *)table + ((offset + 2) & MB_TRIG_BYTE_MASK)));
}

/* Applies a Z-axis matrix rotation using an angle measured in degrees. */
void MBMtxRotZDeg(Mtx mtx, float angle)
{
    s32 offset = (s32)(angle * MB_TRIG_DEG_SCALE);
    float *table = CosTab;

    MBMtxRotTrigZ(mtx,
        *(float *)((u8 *)table + ((offset - 2046) & MB_TRIG_BYTE_MASK)),
        *(float *)((u8 *)table + ((offset + 2) & MB_TRIG_BYTE_MASK)));
}

/* Applies a Z-axis matrix rotation using an angle measured in radians. */
void MBMtxRotZRad(Mtx mtx, float angle)
{
    s32 offset = (s32)(angle * MB_TRIG_RAD_SCALE);
    float *table = CosTab;

    MBMtxRotTrigZ(mtx,
        *(float *)((u8 *)table + ((offset - 2046) & MB_TRIG_BYTE_MASK)),
        *(float *)((u8 *)table + ((offset + 2) & MB_TRIG_BYTE_MASK)));
}

/* Builds a scaled X-axis rotation matrix from a degree angle and scale vector. */
void MBMtxScaleRotXDeg(Mtx mtx, HuVecF *scale, float angle)
{
    s32 offset = (s32)(angle * MB_TRIG_DEG_SCALE);
    float *table = CosTab;

    MBMtxRotTrigScaleX(mtx,
        *(float *)((u8 *)table + ((offset - 2046) & MB_TRIG_BYTE_MASK)),
        *(float *)((u8 *)table + ((offset + 2) & MB_TRIG_BYTE_MASK)), scale);
}

/* Builds a scaled Y-axis rotation matrix from a degree angle and scale vector. */
void MBMtxScaleRotYDeg(Mtx mtx, float angle, HuVecF *scale)
{
    s32 offset = (s32)(angle * MB_TRIG_DEG_SCALE);
    float *table = CosTab;

    MBMtxRotTrigScaleY(mtx,
        *(float *)((u8 *)table + ((offset - 2046) & MB_TRIG_BYTE_MASK)),
        *(float *)((u8 *)table + ((offset + 2) & MB_TRIG_BYTE_MASK)), scale);
}

/* Builds a scaled Z-axis rotation matrix from a degree angle and scale vector. */
void MBMtxScaleRotZDeg(Mtx mtx, float angle, HuVecF *scale)
{
    s32 offset = (s32)(angle * MB_TRIG_DEG_SCALE);
    float *table = CosTab;

    MBMtxRotTrigScaleZ(mtx,
        *(float *)((u8 *)table + ((offset - 2046) & MB_TRIG_BYTE_MASK)),
        *(float *)((u8 *)table + ((offset + 2) & MB_TRIG_BYTE_MASK)), scale);
}

/* Starts with an X rotation (or identity) and appends the nonzero Y and Z rotations. */
void MBMtxRot(Mtx mtx, float x, float y, float z)
{
    if (x != 0.0f) {
        MBMtxRotAxisDeg(mtx, 'x', x);
    } else {
        MTXIdentity(mtx);
    }
    if (y != 0.0f) {
        MBMtxRotYDeg(mtx, y);
    }
    if (z != 0.0f) {
        MBMtxRotZDeg(mtx, z);
    }
}

/* Same as MBMtxRot, but applies the rotations in Z, Y, X order. */
void MBMtxRotZYX(Mtx mtx, float x, float y, float z)
{
    if (z != 0.0f) {
        MBMtxRotAxisDeg(mtx, 'z', z);
    } else {
        MTXIdentity(mtx);
    }
    if (y != 0.0f) {
        MBMtxRotYDeg(mtx, y);
    }
    if (x != 0.0f) {
        MBMtxRotXDeg(mtx, x);
    }
}

#ifdef __MWERKS__
/* Adds a position offset to the translation column of an existing matrix. */
void MBMtxTransCat(register Mtx mtx, register float x, register float y, register float z)
{
    asm {
        lfs fp4, 12(mtx)
        lfs fp5, 28(mtx)
        fadd fp4, fp4, x
        lfs fp6, 44(mtx)
        fadd fp5, fp5, y
        stfs fp4, 12(mtx)
        fadd fp6, fp6, z
        stfs fp5, 28(mtx)
        stfs fp6, 44(mtx)
    }
}
#else
/* Adds a position offset to the translation column of an existing matrix. */
void MBMtxTransCat(Mtx mtx, float x, float y, float z)
{
    double tx = mtx[0][3];
    double ty = mtx[1][3];
    double tz = mtx[2][3];

    tx += x;
    ty += y;
    tz += z;
    mtx[0][3] = (float)tx;
    mtx[1][3] = (float)ty;
    mtx[2][3] = (float)tz;
}
#endif

#define MB_RAND_HIGH_BIT (1U << 31)
#define MB_RAND_VALUE_MASK (MB_RAND_HIGH_BIT - 1U)

/* Maps a frand() value into the half-open integer range [0, mod). */
u32 MBRandMod(u32 mod)
{
    u32 value = frand();

    value &= MB_RAND_VALUE_MASK;
    if (value % 2 != 0) {
        value |= MB_RAND_HIGH_BIT;
    }
    return ((u64)value * mod) >> 32;
}

/* Board movement uses this to measure horizontal separation, ignoring height. */
float MBVecDistXZ(HuVecF *positionA, HuVecF *positionB)
{
    float dx = positionA->x - positionB->x;
    float dz = positionA->z - positionB->z;

    return sqrtf((dx*dx)+(dz*dz));
}

/* Board checks use this for an inclusive horizontal-distance threshold. */
BOOL MBVecDistXZCheck(HuVecF *positionA, HuVecF *positionB, float maxDist)
{
    float distance = MBVecDistXZ(positionA, positionB);

    if (distance <= maxDist) {
        return TRUE;
    } else {
        return FALSE;
    }
}

/* Keeps a board rotation angle in the signed range [-180, 180] degrees. */
float MBAngleWrap(float angle)
{
    angle = fmod(angle, 360);
    if (angle < -180.0f) {
        angle += 360.0f;
    } else if (angle > 180.0f) {
        angle -= 360.0f;
    }
    return angle;
}

/* Normalizes all three rotation components before board objects use them. */
void MBAngleWrapV(HuVecF *rotation)
{
    int i;
    float *component = &rotation->x;

    for (i = 0; i < 3; i++) {
        *component = MBAngleWrap(*component);
        component++;
    }
}

/* Advances a board rotation by a fixed degree step toward its target each update. */
BOOL MBAngleAdd(float *rotation, float targetAngle, float speed)
{
    float wrappedDelta = fmod(targetAngle - *rotation, 360);
    float step;

    if (fabs(wrappedDelta) < speed) {
        *rotation = targetAngle;
        return TRUE;
    }
    if (wrappedDelta < 0.0f) {
        wrappedDelta += 360.0f;
    }
    if (wrappedDelta > 180.0f) {
        step = -speed;
    } else {
        step = speed;
    }
    *rotation += step;
    *rotation = MBAngleWrap(*rotation);
    return FALSE;
}

/* Gate and board motion use this to approach a target by a fraction per update. */
BOOL MBAngleMoveTo(float *rotation, float targetAngle, float speed)
{
    float wrappedDelta = fmod(targetAngle - *rotation, 360);
    float threshold = 1.0f;

    if (fabs(wrappedDelta) < threshold) {
        *rotation = targetAngle;
        return TRUE;
    }
    if (wrappedDelta < 0.0f) {
        wrappedDelta += 360.0f;
    }
    if (wrappedDelta > 180.0f) {
        wrappedDelta -= 360.0f;
    }
    *rotation = fmod(*rotation + (speed * wrappedDelta), 360.0);
    if (*rotation < 0.0f) {
        *rotation += 360.0f;
    }
    return FALSE;
}

/* Returns the signed shortest angular difference from startAngle to angle. */
float MBAngleWrap2(float angle, float startAngle)
{
    float wrappedDelta = fmod(angle - startAngle, 360);

    if (wrappedDelta < 0.0f) {
        wrappedDelta += 360.0f;
    }
    if (wrappedDelta >= 180.0f) {
        wrappedDelta -= 360.0f;
    }
    return wrappedDelta;
}

/* Board collision checks use a strict 3D radius test (the boundary is outside). */
BOOL MBVecMagCheck(HuVecF *positionA, HuVecF *positionB, float radius)
{
    HuVecF diff;

    VECSubtract(positionA, positionB, &diff);
    if (VECSquareMag(&diff) >= radius * radius) {
        return FALSE;
    } else {
        return TRUE;
    }
}

/* Builds the orientation rows used by board camera-facing transforms. */
void MBMtxLookAtCalc(Mtx dest, HuVecF *eye, HuVecF *up, HuVecF *target)
{
    HuVecF f;
    HuVecF u;
    HuVecF s;

    f.x = eye->x - target->x;
    f.y = eye->y - target->y;
    f.z = eye->z - target->z;
    VECNormalize(&f, &f);
    VECCrossProduct(up, &f, &u);
    VECNormalize(&u, &u);
    VECCrossProduct(&f, &u, &s);
    dest[0][0] = u.x;
    dest[0][1] = u.y;
    dest[0][2] = u.z;
    dest[0][3] = 0.0f;
    dest[1][0] = s.x;
    dest[1][1] = s.y;
    dest[1][2] = s.z;
    dest[1][3] = 0.0f;
    dest[2][0] = f.x;
    dest[2][1] = f.y;
    dest[2][2] = f.z;
    dest[2][3] = 0.0f;
}

/* Board sprites use this to project a world position into display pixels. */
void MB3Dto2D(HuVecF *worldPos, HuVecF *screenPos)
{
    MBCAMERA *cameraP = MBCameraGet();
    float tanFov;
    float width;
    float height;
    Mtx lookAt;
    HuVecF pos;

    MTXLookAt(lookAt, &cameraP->eye, &cameraP->up, &cameraP->center);
    MTXMultVec(lookAt, worldPos, &pos);
    tanFov = MBSinDeg(cameraP->fov * 0.5f) / MBCosDeg(cameraP->fov * 0.5f);
    width = HU_DISP_ASPECT * (tanFov * pos.z);
    height = tanFov * pos.z;
    screenPos->x = HU_DISP_CENTERX + (pos.x * (HU_DISP_CENTERX / -width));
    screenPos->y = HU_DISP_CENTERY + (pos.y * (HU_DISP_CENTERY / height));
    screenPos->z = -pos.z;
}

/* Board effects use this to project world positions into a selected camera's normalized view. */
void MB3DtoPosNorm(HuVecF *worldPos, s16 cameraMask, HuVecF *normPos)
{
    HU3D_CAMERA *cameraP;
    float tanFov;
    float height;
    float width;
    Mtx lookAt;
    HuVecF pos;
    s32 cameraNo;

    for (cameraNo = 0; cameraNo < 16; cameraNo++) {
        if (cameraMask & (1 << cameraNo)) {
            break;
        }
    }
    cameraP = &Hu3DCamera[cameraNo];
    MTXLookAt(lookAt, &cameraP->pos, &cameraP->up, &cameraP->target);
    MTXMultVec(lookAt, worldPos, &pos);
    tanFov = MBSinDeg(cameraP->fov * 0.5f) / MBCosDeg(cameraP->fov * 0.5f);
    height = tanFov * -pos.z;
    width = HU_DISP_ASPECT * height;
    normPos->x = pos.x / width;
    normPos->y = pos.y / height;
    normPos->z = pos.z;
}

/* Converts display-pixel coordinates and camera depth back to a world position. */
void MB2Dto3D(HuVecF *screenPos, HuVecF *worldPos)
{
    MBCAMERA *cameraP = MBCameraGet();
    float tanFov = MBSinDeg(cameraP->fov * 0.5f) / MBCosDeg(cameraP->fov * 0.5f);
    float height = 2.0f * (tanFov * screenPos->z);
    float width = HU_DISP_ASPECT * height;
    float normX = screenPos->x / HU_DISP_WIDTH;
    float normY = screenPos->y / HU_DISP_HEIGHT;
    Mtx lookAt;

    worldPos->x = (normX - 0.5) * width;
    worldPos->y = -(normY - 0.5) * height;
    worldPos->z = -screenPos->z;
    MBCameraLookAtInvGet(lookAt);
    MTXMultVec(lookAt, worldPos, worldPos);
}

/* Converts normalized camera-view coordinates and depth to a world position. */
void MBPosNormto3D(HuVecF *normPos, s16 cameraMask, HuVecF *worldPos)
{
    HU3D_CAMERA *cameraP;
    float depth;
    float halfFov;
    float cosine;
    float absoluteDepth;
    float fovTan;
    Mtx lookAt;
    Mtx lookAtInv;
    s32 cameraNo;

    for (cameraNo = 0; cameraNo < 16; cameraNo++) {
        if (cameraMask & (1 << cameraNo)) {
            break;
        }
    }
    cameraP = &Hu3DCamera[cameraNo];
    halfFov = cameraP->fov * 0.5f;
    cosine = MBCosDeg(halfFov);
    absoluteDepth = FloatAbs(normPos->z);
    fovTan = MBSinDeg(halfFov) / cosine;
    depth = fovTan * absoluteDepth;
    worldPos->x = normPos->x * (HU_DISP_ASPECT * depth);
    worldPos->y = normPos->y * depth;
    worldPos->z = normPos->z;
    MTXLookAt(lookAt, &cameraP->pos, &cameraP->up, &cameraP->target);
    MTXInverse(lookAt, lookAtInv);
    MTXMultVec(lookAtInv, worldPos, worldPos);
}

/* Converts normalized screen coordinates to pixels while preserving depth. */
void MBPosNormto2D(HuVecF *normPos, HuVecF *screenPos)
{
    screenPos->x = HU_DISP_CENTERX * (1.0f + normPos->x);
    screenPos->y = -HU_DISP_CENTERY * (normPos->y - 1.0f);
    screenPos->z = normPos->z;
}

/* Board path animation uses a quadratic Bezier value for normalized progress t. */
float MBBezierCalc(float start, float control, float end, float t)
{
    float invTime = 1.0f - t;

    return (t * t * end) + ((invTime * invTime * start) + (control * ((2.0f * invTime) * t)));
}

/* Evaluates the same quadratic Bezier independently for each vector component. */
void MBBezierCalcV(HuVecF *start, HuVecF *control, HuVecF *end, HuVecF *dst, float t)
{
    dst->x = MBBezierCalc(start->x, control->x, end->x, t);
    dst->y = MBBezierCalc(start->y, control->y, end->y, t);
    dst->z = MBBezierCalc(start->z, control->z, end->z, t);
}

/* Evaluates a quadratic Bezier from three consecutive points in a vector list. */
void MBBezierCalcVList(HuVecF *controlPoints, HuVecF *dst, float t)
{
    dst->x = MBBezierCalc(controlPoints[0].x, controlPoints[1].x, controlPoints[2].x, t);
    dst->y = MBBezierCalc(controlPoints[0].y, controlPoints[1].y, controlPoints[2].y, t);
    dst->z = MBBezierCalc(controlPoints[0].z, controlPoints[1].z, controlPoints[2].z, t);
}

/* Returns the derivative of a quadratic Bezier curve at normalized progress t. */
float MBBezierCalcSlope(float start, float control, float end, float t)
{
    return 2.0f * ((-start + control) + (t * (end + (start - (2.0f * control)))));
}

/* Evaluates the quadratic Bezier derivative for each vector component. */
void MBBezierCalcSlopeV(HuVecF *start, HuVecF *control, HuVecF *end, HuVecF *dst, float t)
{
    dst->x = MBBezierCalcSlope(start->x, control->x, end->x, t);
    dst->y = MBBezierCalcSlope(start->y, control->y, end->y, t);
    dst->z = MBBezierCalcSlope(start->z, control->z, end->z, t);
}

/* Board animation uses cubic Hermite interpolation between endpoint values and tangents. */
float MBHermiteCalc(float start, float end, float startTangent, float endTangent, float t)
{
    float tt = t * t;
    float ttt = t * t * t;
    float aCoef = 1.0f + ((2.0f * ttt) - (3.0f * tt));
    float bCoef = (-2.0f * ttt) + (3.0f * tt);
    float cCoef = t + (ttt - (2.0f * tt));
    float dCoef = ttt - tt;

    return (aCoef * start) + (bCoef * end) + (cCoef * startTangent) + (dCoef * endTangent);
}

/* Evaluates cubic Hermite interpolation for each vector component. */
void MBHermiteCalcV(HuVecF *start, HuVecF *end, HuVecF *startTangent, HuVecF *endTangent,
    HuVecF *dst, float t)
{
    dst->x = MBHermiteCalc(start->x, end->x, startTangent->x, endTangent->x, t);
    dst->y = MBHermiteCalc(start->y, end->y, startTangent->y, endTangent->y, t);
    dst->z = MBHermiteCalc(start->z, end->z, startTangent->z, endTangent->z, t);
}

/* Returns the derivative of the cubic Hermite curve at normalized progress t. */
float MBHermiteCalcSlope(float start, float end, float startTangent, float endTangent,
    float t)
{
    float tt = t * t;
    float aCoef = (6.0f * tt) - (6.0f * t);
    float bCoef = (-6.0f * tt) + (6.0f * t);
    float cCoef = 1.0f + ((3.0f * tt) - (4.0f * t));
    float dCoef = (3.0f * tt) - (2.0f * t);

    return (aCoef * start) + (bCoef * end) + (cCoef * startTangent) + (dCoef * endTangent);
}

/* Board camera and character motion interpolate along the shortest degree arc. */
float MBAngleLerp(float startAngle, float endAngle, float t)
{
    float angleDelta = fmod(endAngle - startAngle, 360);
    float result;

    if (angleDelta < 0.0f) {
        angleDelta += 360.0f;
    }
    if (angleDelta > 180.0f) {
        angleDelta -= 360.0f;
    }
    result = fmod(startAngle + (t * angleDelta), 360);
    if (result < 0.0f) {
        result += 360.0f;
    }
    return result;
}

/* Starts angle interpolation quickly, then eases toward the end angle. */
float MBAngleEaseOut(float startAngle, float endAngle, float t)
{
    return MBAngleLerp(startAngle, endAngle, sin(M_PI*(t * 90.0f)/180.0));
}

/* Starts angle interpolation slowly, then eases toward the end angle. */
float MBAngleEaseIn(float startAngle, float endAngle, float t)
{
    return MBAngleLerp(startAngle, endAngle, 1.0f - cos(M_PI*(t * 90.0f)/180.0));
}

/* Board models report how many objects were tested and how many survived culling. The counters
 * live in pausewatch.c's .sbss, which resets them. */
extern s32 MBObjCullNum;
extern s32 MBObjCullDispNum;

/* Called by the object's transform hook to set its renderer-visible cull flag. */
static void ModelObjCullUpdate(HSF_OBJECT *object, Mtx mtx)
{
    HU3D_CAMERA *cameraP;
    HuVecF center;
    HuVecF centerView;
    ROMtx cullMtx;
    float fov;
    float negativeFovTan;
    float nearPlaneDistance;
    float aspect;
    float frustumHalfHeight;
    float reciprocalAspect;
    s32 i;
    BOOL horizontalCullF;
    BOOL verticalCullF;

    MBObjCullNum++;
    object->flags &= ~(1 << 10);
    if (shadowModelDrawF == FALSE) {
        cameraP = &Hu3DCamera[Hu3DCameraNo];
        fov = cameraP->fov;
        nearPlaneDistance = cameraP->near;
        aspect = cameraP->aspect;
    } else {
        fov = Hu3DShadow->fov;
        nearPlaneDistance = Hu3DShadow->near;
        aspect = 1.0f;
    }
    negativeFovTan = -1.0f * (MBSinDeg(fov * 0.5f) / MBCosDeg(fov * 0.5f));
    PSVECAdd(&object->mesh.mesh.min, &object->mesh.mesh.max, &center);
    PSVECScale(&center, &center, 0.5f);
    PSMTXMultVec(mtx, &center, &centerView);
    frustumHalfHeight = FloatAbs(centerView.z * negativeFovTan);
    if (FloatAbs(centerView.x) <= frustumHalfHeight * aspect
        && FloatAbs(centerView.y) <= frustumHalfHeight
        && centerView.y < -nearPlaneDistance) {
        /* A center inside the view bounds is sufficient to keep this object enabled. */
        MBObjCullDispNum++;
        return;
    }

    /* Transform all eight local bounding-box corners into the camera's cull coordinates. */
    PSMTXReorder(mtx, cullMtx);
    reciprocalAspect = 1.0f / aspect;
    cullMtx[0][0] *= reciprocalAspect;
    cullMtx[1][0] *= reciprocalAspect;
    cullMtx[2][0] *= reciprocalAspect;
    cullMtx[3][0] *= reciprocalAspect;
    cullMtx[0][2] *= negativeFovTan;
    cullMtx[1][2] *= negativeFovTan;
    cullMtx[2][2] *= negativeFovTan;
    cullMtx[3][2] *= negativeFovTan;

    objectBBox[0].x = object->mesh.mesh.max.x;
    objectBBox[0].y = object->mesh.mesh.max.y;
    objectBBox[0].z = object->mesh.mesh.max.z;
    objectBBox[1].x = object->mesh.mesh.max.x;
    objectBBox[1].y = object->mesh.mesh.max.y;
    objectBBox[1].z = object->mesh.mesh.min.z;
    objectBBox[2].x = object->mesh.mesh.max.x;
    objectBBox[2].y = object->mesh.mesh.min.y;
    objectBBox[2].z = object->mesh.mesh.max.z;
    objectBBox[3].x = object->mesh.mesh.max.x;
    objectBBox[3].y = object->mesh.mesh.min.y;
    objectBBox[3].z = object->mesh.mesh.min.z;
    objectBBox[4].x = object->mesh.mesh.min.x;
    objectBBox[4].y = object->mesh.mesh.max.y;
    objectBBox[4].z = object->mesh.mesh.max.z;
    objectBBox[5].x = object->mesh.mesh.min.x;
    objectBBox[5].y = object->mesh.mesh.max.y;
    objectBBox[5].z = object->mesh.mesh.min.z;
    objectBBox[6].x = object->mesh.mesh.min.x;
    objectBBox[6].y = object->mesh.mesh.min.y;
    objectBBox[6].z = object->mesh.mesh.max.z;
    objectBBox[7].x = object->mesh.mesh.min.x;
    objectBBox[7].y = object->mesh.mesh.min.y;
    objectBBox[7].z = object->mesh.mesh.min.z;
    PSMTXROMultVecArray(cullMtx, objectBBox, objectBBoxView, 8);

    for (i = 0; i < 8; i++) {
        if (objectBBoxView[i].z > nearPlaneDistance) {
            break;
        }
    }
    if (i >= 8) {
        /* No corner lies beyond the near plane, so the box is wholly behind it. */
        object->flags |= (1 << 10);
        return;
    }

    horizontalCullF = FALSE;
    if (centerView.x >= 0.0f) {
        for (i = 0; i < 8; i++) {
            if (objectBBoxView[i].x < objectBBoxView[i].z) {
                break;
            }
        }
        if (i >= 8) {
            horizontalCullF = TRUE;
        }
    } else {
        for (i = 0; i < 8; i++) {
            if (objectBBoxView[i].x > -objectBBoxView[i].z) {
                break;
            }
        }
        if (i >= 8) {
            horizontalCullF = TRUE;
        }
    }
    if (horizontalCullF) {
        /* All corners fall outside the same horizontal side of the view. */
        object->flags |= (1 << 10);
        return;
    }

    verticalCullF = FALSE;
    if (centerView.y >= 0.0f) {
        for (i = 0; i < 8; i++) {
            if (objectBBoxView[i].y < objectBBoxView[i].z) {
                break;
            }
        }
        if (i >= 8) {
            verticalCullF = TRUE;
        }
    } else {
        for (i = 0; i < 8; i++) {
            if (objectBBoxView[i].y > -objectBBoxView[i].z) {
                break;
            }
        }
        if (i >= 8) {
            verticalCullF = TRUE;
        }
    }
    if (verticalCullF) {
        /* All corners fall outside the same vertical side of the view. */
        object->flags |= (1 << 10);
    } else {
        MBObjCullDispNum++;
    }
}

/* Computes the local-space maximum and minimum of a vertex array. */
void MBModelObjBBoxGet(register HuVecF *vertex, register HuVecF *max, register HuVecF *min,
    register s32 count)
{
    asm {
        psq_l fp0, 0(vertex), 0, 0
        lfs fp1, 8(vertex)
        ps_mr fp6, fp0
        ps_mr fp8, fp0
        fmr fp7, fp1
        fmr fp9, fp1
    loop:
        subic. count, count, 1
        ps_sub fp2, fp0, fp6
        fsubs fp3, fp1, fp7
        ps_sub fp4, fp0, fp8
        fsubs fp5, fp1, fp9
        ps_sel fp6, fp2, fp0, fp6
        fsel fp7, fp3, fp1, fp7
        ps_sel fp8, fp4, fp8, fp0
        psq_lu fp0, 12(vertex), 0, 0
        fsel fp9, fp5, fp9, fp1
        lfs fp1, 8(vertex)
        bgt loop
        psq_st fp6, 0(max), 0, 0
        stfs fp7, 8(max)
        psq_st fp8, 0(min), 0, 0
        stfs fp9, 8(min)
    }
}

/* Writes the object's position into the translation column after scale and rotation. */
static inline void MathMtxTranslationSet(register Mtx mtx, register const HuVecF *pos)
{
    asm {
        lfs fp4, 0(pos)
        lfs fp5, 4(pos)
        lfs fp6, 8(pos)
        stfs fp4, 12(mtx)
        stfs fp5, 28(mtx)
        stfs fp6, 44(mtx)
    }
}

/* Composes the object's scale/rotation/translation with its parent before culling. */
static void ModelObjCullHook(HSF_OBJECT *object, HSF_TRANSFORM *transform,
    Mtx *prevMtx, Mtx *currMtx)
{
    Mtx objectMtx;
    BOOL rotF = FALSE;

    if (transform->rot.x != 0.0f) {
        rotF = TRUE;
        MBMtxScaleRotXDeg(objectMtx, &transform->scale, transform->rot.x);
    }
    if (transform->rot.y != 0.0f) {
        s32 offset = (s32)(transform->rot.y * MB_TRIG_DEG_SCALE);
        float *table = CosTab;
        float sine = *(float *)((u8 *)table + ((offset - 2046) & MB_TRIG_BYTE_MASK));
        float cosine = *(float *)((u8 *)table + ((offset + 2) & MB_TRIG_BYTE_MASK));

        if (rotF == FALSE) {
            rotF = TRUE;
            MBMtxRotTrigScaleY(objectMtx, sine, cosine, &transform->scale);
        } else {
            MBMtxRotTrigY(objectMtx, sine, cosine);
        }
    }
    if (transform->rot.z != 0.0f) {
        s32 offset = (s32)(transform->rot.z * MB_TRIG_DEG_SCALE);
        float *table = CosTab;
        float sine = *(float *)((u8 *)table + ((offset - 2046) & MB_TRIG_BYTE_MASK));
        float cosine = *(float *)((u8 *)table + ((offset + 2) & MB_TRIG_BYTE_MASK));

        if (rotF == FALSE) {
            rotF = TRUE;
            MBMtxRotTrigScaleZ(objectMtx, sine, cosine, &transform->scale);
        } else {
            MBMtxRotTrigZ(objectMtx, sine, cosine);
        }
    }
    if (rotF == FALSE) {
        PSMTXScale(objectMtx, transform->scale.x, transform->scale.y,
            transform->scale.z);
    }
    MathMtxTranslationSet(objectMtx, &transform->pos);
    PSMTXConcat(*prevMtx, objectMtx, *currMtx);
    ModelObjCullUpdate(object, *currMtx);
}

/* Offsets of the bounds that the vertex scan below writes back into the HSF object. */
enum {
    BBOX_MAX = (u32)&((HSF_OBJECT *)0)->mesh.mesh.max,
    BBOX_MIN = (u32)&((HSF_OBJECT *)0)->mesh.mesh.min
};

/* Same scan as MBModelObjBBoxGet, written straight into the object's bounds. */
static inline void ModelObjBBoxSet(register HSF_OBJECT *object)
{
    register HuVecF *vertex = object->mesh.vertex->data;
    register s32 count = object->mesh.vertex->count;

    asm {
        psq_l fp9, 0(vertex), 0, 0
        lfs fp8, 8(vertex)
        ps_mr fp3, fp9
        ps_mr fp1, fp9
        fmr fp2, fp8
        fmr fp0, fp8
    loop:
        subic. count, count, 1
        ps_sub fp7, fp9, fp3
        fsubs fp6, fp8, fp2
        ps_sub fp5, fp9, fp1
        fsubs fp4, fp8, fp0
        ps_sel fp3, fp7, fp9, fp3
        fsel fp2, fp6, fp8, fp2
        ps_sel fp1, fp5, fp1, fp9
        psq_lu fp9, 12(vertex), 0, 0
        fsel fp0, fp4, fp0, fp8
        lfs fp8, 8(vertex)
        bgt loop
        psq_st fp3, BBOX_MAX(object), 0, 0
        stfs fp2, BBOX_MAX+8(object)
        psq_st fp1, BBOX_MIN(object), 0, 0
        stfs fp0, BBOX_MIN+8(object)
    }
}

/* Called during board-model creation to cache bounds and install per-object cull hooks. */
void MBModelCullInit(MBMODELID modelId)
{
    HSF_DATA *hsf;
    s16 i;
    HSF_OBJECT *object;
    BOOL cullF = FALSE;

    hsf = Hu3DData[MBModelIDGet(modelId)].hsf;
    MBModelIDGet(modelId);
    object = hsf->object;
    for (i = 0; i < hsf->objectNum; i++, object++) {
        if (object->mesh.cenvNum == 0 && object->constData != NULL) {
            HSF_CONSTDATA *constData;

            cullF = TRUE;
            ModelObjBBoxSet(object);
            constData = object->constData;
            constData->hook = ModelObjCullHook;
        }
    }
    if (cullF == FALSE) {
        Hu3DModelAttrSet(MBModelIDGet(modelId), 0x4000);
    }
}

/* Pending [lo, hi] ranges for the pair sorts below. Sorting always pushes the larger half. */
typedef struct sortRange_s {
    /* 0x0 */ void *lo;
    /* 0x4 */ void *hi;
} SORT_RANGE;

/* Sorting passes share one range stack. */
static SORT_RANGE sortStack[32];

/* Sort records are a key followed by one payload of the same size as the key. `all` moves a whole
 * record in one load/store. */
typedef union sortS32_u {
    struct {
        /* 0x0 */ s32 key;
        /* 0x4 */ u32 val;
    };
    f64 all;
} SORT_S32;

typedef union sortU32_u {
    struct {
        /* 0x0 */ u32 key;
        /* 0x4 */ u32 val;
    };
    f64 all;
} SORT_U32;

typedef union sortS16_u {
    struct {
        /* 0x0 */ s16 key;
        /* 0x2 */ u16 val;
    };
    u32 all;
} SORT_S16;

typedef union sortU16_u {
    struct {
        /* 0x0 */ u16 key;
        /* 0x2 */ u16 val;
    };
    u32 all;
} SORT_U16;

typedef union sortU8_u {
    struct {
        /* 0x0 */ u8 key;
        /* 0x1 */ u8 val;
    };
    u16 all;
} SORT_U8;

#define SORT_INSERT_MAX 15

/* The sort family is hand-tuned assembly: the partition scans compare a cached key and load the
 * next one into the same register, fn_801560DC saves CR to use cr1/cr2, and fn_80156198 keeps its
 * constants in registers. */

#ifdef __MWERKS__
/* Float keys sort as signed ints once negative values have their magnitude bits inverted. This
 * flips (or restores) that encoding for count records spaced stride bytes apart. Unrolled 4x
 * after a count & 3 prologue. */
asm void fn_801560DC(void *base, s32 stride, s32 count)
{
    nofralloc
    stwu r1, -0x10(r1)
    mfcr r0
    stw r0, 0xc(r1)
    lis r6, 0x8000
    subi r11, r6, 0x1
    andi. r0, r5, 0x3
    beq L_8015611C
    mtctr r0
    subf r3, r4, r3
L_80156100:
    lwzux r7, r3, r4
    cmpwi r7, 0x0
    bge L_80156114
    xor r7, r7, r11
    stw r7, 0x0(r3)
L_80156114:
    bdnz L_80156100
    add r3, r3, r4
L_8015611C:
    srawi. r0, r5, 2
    ble L_80156188
    mtctr r0
    add r5, r4, r4
    add r6, r5, r4
    add r0, r6, r4
    subf r3, r0, r3
    lwzux r7, r3, r0
L_8015613C:
    lwzx r8, r3, r4
    xor. r7, r7, r11
    lwzx r9, r3, r5
    cmpwi cr1, r8, 0x0
    lwzx r10, r3, r6
    cmpwi cr2, r9, 0x0
    bge L_8015615C
    stw r7, 0x0(r3)
L_8015615C:
    xor. r10, r10, r11
    bge cr1, L_8015616C
    xor r8, r8, r11
    stwx r8, r3, r4
L_8015616C:
    bge cr2, L_80156178
    xor r9, r9, r11
    stwx r9, r3, r5
L_80156178:
    bge L_80156180
    stwx r10, r3, r6
L_80156180:
    lwzux r7, r3, r0
    bdnz L_8015613C
L_80156188:
    lwz r12, 0xc(r1)
    mtcrf 255, r12
    addi r1, r1, 0x10
    blr
}

/* Flips the sign bit of each record's leading u8 key, converting signed key order to unsigned.
 * Works a word (two records) at a time after a halfword alignment step. The tail loop for the
 * last count % 4 records never advances its pointer: it rewrites the record before the current
 * one from the current one, count times (original bug, kept). */
asm void fn_80156198(void *data, s32 count)
{
    nofralloc
    li r7, 0x4
    lis r5, 0x8001
    addi r6, r5, -0x8000
    andi. r0, r3, 0x3
    beq L_801561C0
    lhz r0, 0x0(r3)
    subi r4, r4, 0x1
    xor r0, r0, r6
    sth r0, 0x0(r3)
    addi r3, r3, 0x2
L_801561C0:
    subf. r4, r7, r4
    blt L_801561F0
    subi r3, r3, 0x8
L_801561CC:
    subf. r4, r7, r4
    lwzu r0, 0x8(r3)
    lwz r5, 0x4(r3)
    xor r0, r0, r6
    xor r5, r5, r6
    stw r0, 0x0(r3)
    stw r5, 0x4(r3)
    bge L_801561CC
    addi r3, r3, 0x8
L_801561F0:
    add. r4, r4, r7
    blelr
    mtctr r4
L_801561FC:
    lhz r0, 0x0(r3)
    xor r0, r0, r6
    sth r0, -0x2(r3)
    bdnz L_801561FC
    blr
}
#else
void fn_801560DC(void *base, s32 stride, s32 count)
{
    s32 *p = base;

    while (count-- > 0) {
        if (*p < 0) {
            *p ^= 0x7FFFFFFF;
        }
        p = (s32 *)((u8 *)p + stride);
    }
}

void fn_80156198(void *data, s32 count)
{
    u16 *p = data;
    u32 *w;
    u32 mask = 0x80008000;

    if ((u32)p & 3) {
        *p ^= mask;
        count--;
        p++;
    }
    w = (u32 *)p;
    while ((count -= 4) >= 0) {
        w[0] ^= mask;
        w[1] ^= mask;
        w += 2;
    }
    p = (u16 *)w;
    for (count += 4; count > 0; count--) {
        p[-1] = *p ^ mask; /* original bug: p never advances */
    }
}
#endif

void fn_80156274(SORT_S32 *base, s32 count);
void fn_80156A14(SORT_U8 *base, s32 count);

/* Sorts (float key, payload) pairs ascending. */
void fn_80156210(void *base, s32 count)
{
    if (count >= 2) {
        fn_801560DC(base, 8, count);
        fn_80156274(base, count);
        fn_801560DC(base, 8, count);
    }
}

#ifndef __MWERKS__
/* Ascending quicksort of key/payload records: an explicit range stack, middle-element pivot, a
 * Hoare partition that caches the next key of each scan, and a sentinel insertion sort once a
 * range spans SORT_INSERT_MAX records or fewer. The first record is set aside as the minimum
 * sentinel and sifted back in at the end. When a swap leaves the two scans adjacent, the cached
 * keys are reloaded from the swapped records themselves (one record behind each scan), as the
 * original does. */
#define SORT_DEFINE(name, REC, KEYT, KEYMIN) \
void name(REC *base, s32 count) \
{ \
    SORT_RANGE *stack = sortStack; \
    SORT_RANGE *sp = stack; \
    REC *lo; \
    REC *hi; \
    REC *last; \
    REC *end; \
    REC *i; \
    REC *j; \
    REC a; \
    REC b; \
    KEYT pivot; \
    KEYT ki; \
    KEYT kj; \
    KEYT t; \
    KEYT firstKey; \
    s32 d; \
 \
    if (count < 2) { \
        return; \
    } \
    lo = base; \
    last = base + (count - 1); \
    hi = last; \
    while (1) { \
        if ((u8 *)hi - (u8 *)lo <= SORT_INSERT_MAX * (s32)sizeof(REC)) { \
            if (sp <= stack) { \
                break; \
            } \
            sp--; \
            lo = sp->lo; \
            hi = sp->hi; \
        } \
        pivot = lo[(hi - lo) >> 1].key; \
        i = lo; \
        j = hi; \
        ki = i->key; \
        kj = j->key; \
        goto scan; \
        do { \
            i[-1] = b; \
            j[1] = a; \
            if (d == 1) { \
                ki = i[-1].key; \
                kj = j[1].key; \
            } \
        scan: \
            do { \
                t = ki; \
                ki = (++i)->key; \
            } while (t < pivot); \
            do { \
                t = kj; \
                kj = (--j)->key; \
            } while (pivot < t); \
            d = i - j; \
            b = j[1]; \
            a = i[-1]; \
        } while (d < 2); \
        i--; \
        j++; \
        if (i - lo > hi - j) { \
            if (i - lo > SORT_INSERT_MAX) { \
                sp->lo = lo; \
                sp->hi = i - 1; \
                sp++; \
            } \
            lo = j + 1; \
        } else { \
            if (hi - j > SORT_INSERT_MAX) { \
                sp->lo = j + 1; \
                sp->hi = hi; \
                sp++; \
            } \
            hi = i - 1; \
        } \
    } \
    end = base + count; \
    firstKey = base->key; \
    base->key = KEYMIN; \
    for (i = base + 1; i < end; i++) { \
        a = *i; \
        for (j = i - 1; a.key < j->key; j--) { \
            j[1] = j[0]; \
        } \
        j[1] = a; \
    } \
    a.val = base->val; \
    for (i = base; i < last && i[1].key < firstKey; i++) { \
        i[0] = i[1]; \
    } \
    i->key = firstKey; \
    i->val = a.val; \
}

SORT_DEFINE(fn_80156274, SORT_S32, s32, (s32)0x80000000)
SORT_DEFINE(fn_8015643C, SORT_U32, u32, 0)
SORT_DEFINE(fn_80156604, SORT_S16, s16, -0x8000)
SORT_DEFINE(fn_801567E0, SORT_U16, u16, 0)
#endif

#ifdef __MWERKS__
/* Ascending quicksort of key/payload records (see SORT_DEFINE in the portable build): an explicit
 * range stack, middle-element pivot, a Hoare partition with cached keys, and a sentinel insertion
 * sort for ranges of SORT_INSERT_MAX records or fewer. Signed 32-bit keys. */
asm void fn_80156274(SORT_S32 *base, s32 count)
{
    nofralloc
    stwu r1, -0x10(r1)
    stw r31, 0xc(r1)
    stw r30, 0x8(r1)
    lis r5, sortStack@ha
    addi r5, r5, sortStack@l
    mr r30, r5
    cmpwi r4, 0x2
    blt L_8015642C
    mr r12, r3
    subi r0, r4, 0x1
    slwi r0, r0, 3
    add r6, r3, r0
    mr r31, r6
L_801562A8:
    subf r0, r12, r31
    cmpwi r0, 0x78
    bgt L_801562C8
    cmplw r30, r5
    ble L_80156390
    subi r30, r30, 0x8
    lwz r12, 0x0(r30)
    lwz r31, 0x4(r30)
L_801562C8:
    subf r0, r12, r31
    srawi r0, r0, 3
    addze r0, r0
    srawi r0, r0, 1
    slwi r0, r0, 3
    lwzx r8, r12, r0
    mr r10, r12
    mr r11, r31
    lwz r7, 0x0(r12)
    lwz r0, 0x0(r31)
    b L_8015630C
L_801562F4:
    cmpwi r9, 0x8
    stfd fp1, -0x8(r10)
    stfd fp0, 0x8(r11)
    bne L_8015630C
    lwz r7, -0x8(r10)
    lwz r0, 0x8(r11)
L_8015630C:
    cmpw r7, r8
    lwzu r7, 0x8(r10)
    blt L_8015630C
L_80156318:
    cmpw r8, r0
    lwzu r0, -0x8(r11)
    blt L_80156318
    subf r9, r11, r10
    lfd fp1, 0x8(r11)
    cmpwi r9, 0x10
    lfd fp0, -0x8(r10)
    blt L_801562F4
    subi r10, r10, 0x8
    addi r11, r11, 0x8
    subf r0, r12, r10
    subf r7, r11, r31
    cmpw r0, r7
    ble L_80156370
    cmpwi r0, 0x78
    ble L_80156368
    stw r12, 0x0(r30)
    subi r0, r10, 0x8
    stw r0, 0x4(r30)
    addi r30, r30, 0x8
L_80156368:
    addi r12, r11, 0x8
    b L_801562A8
L_80156370:
    cmpwi r7, 0x78
    ble L_80156388
    addi r0, r11, 0x8
    stw r0, 0x0(r30)
    stw r31, 0x4(r30)
    addi r30, r30, 0x8
L_80156388:
    subi r31, r10, 0x8
    b L_801562A8
L_80156390:
    slwi r0, r4, 3
    add r31, r3, r0
    lwz r7, 0x0(r3)
    lis r0, 0x8000
    stw r0, 0x0(r3)
    mr r10, r3
    b L_801563C8
    b L_801563B8
L_801563B0:
    lfd fp0, 0x8(r11)
    stfd fp0, 0x10(r11)
L_801563B8:
    cmpw r8, r0
    lwzu r0, -0x8(r11)
    blt L_801563B0
    stfd fp1, 0x10(r11)
L_801563C8:
    lwzu r8, 0x8(r10)
    mr r11, r10
    cmplw r10, r31
    lwzu r0, -0x8(r11)
    lfd fp1, 0x0(r10)
    blt L_801563B8
    mr r10, r3
    mr r8, r7
    lwz r9, 0x4(r3)
    addi r0, r6, 0x7
    subf r0, r3, r0
    srwi r0, r0, 3
    mtctr r0
    cmplw r3, r6
    bge L_80156424
L_80156404:
    lwz r0, 0x8(r10)
    lwz r7, 0xc(r10)
    cmpw r0, r8
    bge L_80156424
    stw r0, 0x0(r10)
    stw r7, 0x4(r10)
    addi r10, r10, 0x8
    bdnz L_80156404
L_80156424:
    stw r8, 0x0(r10)
    stw r9, 0x4(r10)
L_8015642C:
    lwz r31, 0xc(r1)
    lwz r30, 0x8(r1)
    addi r1, r1, 0x10
    blr
}

/* Same sort, unsigned 32-bit keys. */
asm void fn_8015643C(SORT_U32 *base, s32 count)
{
    nofralloc
    stwu r1, -0x10(r1)
    stw r31, 0xc(r1)
    stw r30, 0x8(r1)
    lis r5, sortStack@ha
    addi r5, r5, sortStack@l
    mr r30, r5
    cmpwi r4, 0x2
    blt L_801565F4
    mr r12, r3
    subi r0, r4, 0x1
    slwi r0, r0, 3
    add r6, r3, r0
    mr r31, r6
L_80156470:
    subf r0, r12, r31
    cmpwi r0, 0x78
    bgt L_80156490
    cmplw r30, r5
    ble L_80156558
    subi r30, r30, 0x8
    lwz r12, 0x0(r30)
    lwz r31, 0x4(r30)
L_80156490:
    subf r0, r12, r31
    srawi r0, r0, 3
    addze r0, r0
    srawi r0, r0, 1
    slwi r0, r0, 3
    lwzx r8, r12, r0
    mr r10, r12
    mr r11, r31
    lwz r7, 0x0(r12)
    lwz r0, 0x0(r31)
    b L_801564D4
L_801564BC:
    cmpwi r9, 0x8
    stfd fp1, -0x8(r10)
    stfd fp0, 0x8(r11)
    bne L_801564D4
    lwz r7, -0x8(r10)
    lwz r0, 0x8(r11)
L_801564D4:
    cmplw r7, r8
    lwzu r7, 0x8(r10)
    blt L_801564D4
L_801564E0:
    cmplw r8, r0
    lwzu r0, -0x8(r11)
    blt L_801564E0
    subf r9, r11, r10
    lfd fp1, 0x8(r11)
    cmpwi r9, 0x10
    lfd fp0, -0x8(r10)
    blt L_801564BC
    subi r10, r10, 0x8
    addi r11, r11, 0x8
    subf r0, r12, r10
    subf r7, r11, r31
    cmpw r0, r7
    ble L_80156538
    cmpwi r0, 0x78
    ble L_80156530
    stw r12, 0x0(r30)
    subi r0, r10, 0x8
    stw r0, 0x4(r30)
    addi r30, r30, 0x8
L_80156530:
    addi r12, r11, 0x8
    b L_80156470
L_80156538:
    cmpwi r7, 0x78
    ble L_80156550
    addi r0, r11, 0x8
    stw r0, 0x0(r30)
    stw r31, 0x4(r30)
    addi r30, r30, 0x8
L_80156550:
    subi r31, r10, 0x8
    b L_80156470
L_80156558:
    slwi r0, r4, 3
    add r31, r3, r0
    lwz r7, 0x0(r3)
    li r0, 0x0
    stw r0, 0x0(r3)
    mr r10, r3
    b L_80156590
    b L_80156580
L_80156578:
    lfd fp0, 0x8(r11)
    stfd fp0, 0x10(r11)
L_80156580:
    cmplw r8, r0
    lwzu r0, -0x8(r11)
    blt L_80156578
    stfd fp1, 0x10(r11)
L_80156590:
    lwzu r8, 0x8(r10)
    mr r11, r10
    cmplw r10, r31
    lwzu r0, -0x8(r11)
    lfd fp1, 0x0(r10)
    blt L_80156580
    mr r10, r3
    mr r8, r7
    lwz r9, 0x4(r3)
    addi r0, r6, 0x7
    subf r0, r3, r0
    srwi r0, r0, 3
    mtctr r0
    cmplw r3, r6
    bge L_801565EC
L_801565CC:
    lwz r0, 0x8(r10)
    lwz r7, 0xc(r10)
    cmplw r0, r8
    bge L_801565EC
    stw r0, 0x0(r10)
    stw r7, 0x4(r10)
    addi r10, r10, 0x8
    bdnz L_801565CC
L_801565EC:
    stw r8, 0x0(r10)
    stw r9, 0x4(r10)
L_801565F4:
    lwz r31, 0xc(r1)
    lwz r30, 0x8(r1)
    addi r1, r1, 0x10
    blr
}

/* Same sort, signed 16-bit keys. */
asm void fn_80156604(SORT_S16 *base, s32 count)
{
    nofralloc
    stwu r1, -0x20(r1)
    stw r31, 0x1c(r1)
    stw r30, 0x18(r1)
    stw r29, 0x14(r1)
    stw r28, 0x10(r1)
    lis r5, sortStack@ha
    addi r5, r5, sortStack@l
    mr r28, r5
    cmpwi r4, 0x2
    blt L_801567C8
    mr r30, r3
    subi r0, r4, 0x1
    slwi r0, r0, 2
    add r6, r3, r0
    mr r29, r6
L_80156640:
    subf r0, r30, r29
    cmpwi r0, 0x3c
    bgt L_80156660
    cmplw r28, r5
    ble L_80156728
    subi r28, r28, 0x8
    lwz r30, 0x0(r28)
    lwz r29, 0x4(r28)
L_80156660:
    subf r0, r30, r29
    srawi r0, r0, 2
    addze r0, r0
    srawi r0, r0, 1
    slwi r0, r0, 2
    lhax r8, r30, r0
    mr r12, r30
    mr r31, r29
    lha r7, 0x0(r30)
    lha r0, 0x0(r29)
    b L_801566A4
L_8015668C:
    cmpwi r9, 0x4
    stw r11, -0x4(r12)
    stw r10, 0x4(r31)
    bne L_801566A4
    lha r7, -0x4(r12)
    lha r0, 0x4(r31)
L_801566A4:
    cmpw r7, r8
    lhau r7, 0x4(r12)
    blt L_801566A4
L_801566B0:
    cmpw r8, r0
    lhau r0, -0x4(r31)
    blt L_801566B0
    subf r9, r31, r12
    lwz r11, 0x4(r31)
    cmpwi r9, 0x8
    lwz r10, -0x4(r12)
    blt L_8015668C
    subi r12, r12, 0x4
    addi r31, r31, 0x4
    subf r0, r30, r12
    subf r7, r31, r29
    cmpw r0, r7
    ble L_80156708
    cmpwi r0, 0x3c
    ble L_80156700
    stw r30, 0x0(r28)
    subi r0, r12, 0x4
    stw r0, 0x4(r28)
    addi r28, r28, 0x8
L_80156700:
    addi r30, r31, 0x4
    b L_80156640
L_80156708:
    cmpwi r7, 0x3c
    ble L_80156720
    addi r0, r31, 0x4
    stw r0, 0x0(r28)
    stw r29, 0x4(r28)
    addi r28, r28, 0x8
L_80156720:
    subi r29, r12, 0x4
    b L_80156640
L_80156728:
    slwi r0, r4, 2
    add r29, r3, r0
    lha r7, 0x0(r3)
    li r0, -0x8000
    sth r0, 0x0(r3)
    mr r12, r3
    b L_80156760
    b L_80156750
L_80156748:
    lwz r10, 0x4(r31)
    stw r10, 0x8(r31)
L_80156750:
    cmpw r8, r0
    lhau r0, -0x4(r31)
    blt L_80156748
    stw r11, 0x8(r31)
L_80156760:
    lhau r8, 0x4(r12)
    mr r31, r12
    cmplw r12, r29
    lhau r0, -0x4(r31)
    lwz r11, 0x0(r12)
    blt L_80156750
    mr r12, r3
    mr r8, r7
    lhz r9, 0x2(r3)
    addi r0, r6, 0x3
    subf r0, r3, r0
    srwi r0, r0, 2
    mtctr r0
    cmplw r3, r6
    bge L_801567BC
L_8015679C:
    lha r0, 0x4(r12)
    lhz r7, 0x6(r12)
    cmpw r0, r8
    bge L_801567BC
    sth r0, 0x0(r12)
    sth r7, 0x2(r12)
    addi r12, r12, 0x4
    bdnz L_8015679C
L_801567BC:
    extsh r0, r8
    sth r0, 0x0(r12)
    sth r9, 0x2(r12)
L_801567C8:
    lwz r31, 0x1c(r1)
    lwz r30, 0x18(r1)
    lwz r29, 0x14(r1)
    lwz r28, 0x10(r1)
    addi r1, r1, 0x20
    blr
}

/* Same sort, unsigned 16-bit keys. */
asm void fn_801567E0(SORT_U16 *base, s32 count)
{
    nofralloc
    stwu r1, -0x20(r1)
    stw r31, 0x1c(r1)
    stw r30, 0x18(r1)
    stw r29, 0x14(r1)
    stw r28, 0x10(r1)
    lis r5, sortStack@ha
    addi r5, r5, sortStack@l
    mr r28, r5
    cmpwi r4, 0x2
    blt L_801569A4
    mr r30, r3
    subi r0, r4, 0x1
    slwi r0, r0, 2
    add r6, r3, r0
    mr r29, r6
L_8015681C:
    subf r0, r30, r29
    cmpwi r0, 0x3c
    bgt L_8015683C
    cmplw r28, r5
    ble L_80156904
    subi r28, r28, 0x8
    lwz r30, 0x0(r28)
    lwz r29, 0x4(r28)
L_8015683C:
    subf r0, r30, r29
    srawi r0, r0, 2
    addze r0, r0
    srawi r0, r0, 1
    slwi r0, r0, 2
    lhzx r8, r30, r0
    mr r12, r30
    mr r31, r29
    lhz r7, 0x0(r30)
    lhz r0, 0x0(r29)
    b L_80156880
L_80156868:
    cmpwi r9, 0x4
    stw r11, -0x4(r12)
    stw r10, 0x4(r31)
    bne L_80156880
    lhz r7, -0x4(r12)
    lhz r0, 0x4(r31)
L_80156880:
    cmplw r7, r8
    lhzu r7, 0x4(r12)
    blt L_80156880
L_8015688C:
    cmplw r8, r0
    lhzu r0, -0x4(r31)
    blt L_8015688C
    subf r9, r31, r12
    lwz r11, 0x4(r31)
    cmpwi r9, 0x8
    lwz r10, -0x4(r12)
    blt L_80156868
    subi r12, r12, 0x4
    addi r31, r31, 0x4
    subf r0, r30, r12
    subf r7, r31, r29
    cmpw r0, r7
    ble L_801568E4
    cmpwi r0, 0x3c
    ble L_801568DC
    stw r30, 0x0(r28)
    subi r0, r12, 0x4
    stw r0, 0x4(r28)
    addi r28, r28, 0x8
L_801568DC:
    addi r30, r31, 0x4
    b L_8015681C
L_801568E4:
    cmpwi r7, 0x3c
    ble L_801568FC
    addi r0, r31, 0x4
    stw r0, 0x0(r28)
    stw r29, 0x4(r28)
    addi r28, r28, 0x8
L_801568FC:
    subi r29, r12, 0x4
    b L_8015681C
L_80156904:
    slwi r0, r4, 2
    add r29, r3, r0
    lhz r7, 0x0(r3)
    li r0, 0x0
    sth r0, 0x0(r3)
    mr r12, r3
    b L_8015693C
    b L_8015692C
L_80156924:
    lwz r10, 0x4(r31)
    stw r10, 0x8(r31)
L_8015692C:
    cmplw r8, r0
    lhzu r0, -0x4(r31)
    blt L_80156924
    stw r11, 0x8(r31)
L_8015693C:
    lhzu r8, 0x4(r12)
    mr r31, r12
    cmplw r12, r29
    lhzu r0, -0x4(r31)
    lwz r11, 0x0(r12)
    blt L_8015692C
    mr r12, r3
    mr r8, r7
    lhz r9, 0x2(r3)
    addi r0, r6, 0x3
    subf r0, r3, r0
    srwi r0, r0, 2
    mtctr r0
    cmplw r3, r6
    bge L_80156998
L_80156978:
    lhz r0, 0x4(r12)
    lhz r7, 0x6(r12)
    cmplw r0, r8
    bge L_80156998
    sth r0, 0x0(r12)
    sth r7, 0x2(r12)
    addi r12, r12, 0x4
    bdnz L_80156978
L_80156998:
    clrlwi r0, r8, 16
    sth r0, 0x0(r12)
    sth r9, 0x2(r12)
L_801569A4:
    lwz r31, 0x1c(r1)
    lwz r30, 0x18(r1)
    lwz r29, 0x14(r1)
    lwz r28, 0x10(r1)
    addi r1, r1, 0x20
    blr
}
#endif

/* Sorts signed 8-bit keys by flipping them to unsigned order around the unsigned sort. */
void fn_801569BC(void *data, s32 count)
{
    if (count >= 2) {
        fn_80156198(data, count);
        fn_80156A14(data, count);
        fn_80156198(data, count);
    }
}

#ifdef __MWERKS__
/* Same sort, unsigned 8-bit keys. */
asm void fn_80156A14(SORT_U8 *base, s32 count)
{
    nofralloc
    stwu r1, -0x20(r1)
    stw r31, 0x1c(r1)
    stw r30, 0x18(r1)
    stw r29, 0x14(r1)
    stw r28, 0x10(r1)
    lis r5, sortStack@ha
    addi r7, r5, sortStack@l
    mr r5, r7
    cmpwi r4, 0x2
    blt L_80156BDC
    mr r29, r3
    subi r0, r4, 0x1
    slwi r0, r0, 1
    add r8, r3, r0
    mr r28, r8
L_80156A50:
    subf r0, r29, r28
    cmpwi r0, 0x1e
    bgt L_80156A70
    cmplw r5, r7
    ble L_80156B3C
    subi r5, r5, 0x8
    lwz r29, 0x0(r5)
    lwz r28, 0x4(r5)
L_80156A70:
    subf r6, r29, r28
    srwi r0, r6, 31
    add r0, r0, r6
    srawi r0, r0, 1
    srawi r0, r0, 1
    slwi r0, r0, 1
    lbzx r9, r29, r0
    mr r31, r29
    mr r30, r28
    lbz r6, 0x0(r29)
    lbz r0, 0x0(r28)
    b L_80156AB8
L_80156AA0:
    cmpwi r10, 0x2
    sth r12, -0x2(r31)
    sth r11, 0x2(r30)
    bne L_80156AB8
    lbz r6, -0x2(r31)
    lbz r0, 0x2(r30)
L_80156AB8:
    cmplw r6, r9
    lbzu r6, 0x2(r31)
    blt L_80156AB8
L_80156AC4:
    cmplw r9, r0
    lbzu r0, -0x2(r30)
    blt L_80156AC4
    subf r10, r30, r31
    lhz r12, 0x2(r30)
    cmpwi r10, 0x4
    lhz r11, -0x2(r31)
    blt L_80156AA0
    subi r31, r31, 0x2
    addi r30, r30, 0x2
    subf r0, r29, r31
    subf r6, r30, r28
    cmpw r0, r6
    ble L_80156B1C
    cmpwi r0, 0x1e
    ble L_80156B14
    stw r29, 0x0(r5)
    subi r0, r31, 0x2
    stw r0, 0x4(r5)
    addi r5, r5, 0x8
L_80156B14:
    addi r29, r30, 0x2
    b L_80156A50
L_80156B1C:
    cmpwi r6, 0x1e
    ble L_80156B34
    addi r0, r30, 0x2
    stw r0, 0x0(r5)
    stw r28, 0x4(r5)
    addi r5, r5, 0x8
L_80156B34:
    subi r28, r31, 0x2
    b L_80156A50
L_80156B3C:
    slwi r0, r4, 1
    add r28, r3, r0
    lbz r6, 0x0(r3)
    li r0, 0x0
    stb r0, 0x0(r3)
    mr r31, r3
    b L_80156B74
    b L_80156B64
L_80156B5C:
    lhz r11, 0x2(r30)
    sth r11, 0x4(r30)
L_80156B64:
    cmplw r9, r0
    lbzu r0, -0x2(r30)
    blt L_80156B5C
    sth r12, 0x4(r30)
L_80156B74:
    lbzu r9, 0x2(r31)
    mr r30, r31
    cmplw r31, r28
    lbzu r0, -0x2(r30)
    lhz r12, 0x0(r31)
    blt L_80156B64
    mr r31, r3
    mr r9, r6
    lbz r10, 0x1(r3)
    addi r0, r8, 0x1
    subf r0, r3, r0
    srwi r0, r0, 1
    mtctr r0
    cmplw r3, r8
    bge L_80156BD0
L_80156BB0:
    lbz r0, 0x2(r31)
    lbz r6, 0x3(r31)
    cmplw r0, r9
    bge L_80156BD0
    stb r0, 0x0(r31)
    stb r6, 0x1(r31)
    addi r31, r31, 0x2
    bdnz L_80156BB0
L_80156BD0:
    clrlwi r0, r9, 24
    stb r0, 0x0(r31)
    stb r10, 0x1(r31)
L_80156BDC:
    lwz r31, 0x1c(r1)
    lwz r30, 0x18(r1)
    lwz r29, 0x14(r1)
    lwz r28, 0x10(r1)
    addi r1, r1, 0x20
    blr
}
#else
SORT_DEFINE(fn_80156A14, SORT_U8, u8, 0)
#endif
