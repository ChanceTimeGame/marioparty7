/*
 * bdresultdll unit 3 (.text 0x17BC8..0x1DC48): fireworks/particle effects.
 */

#include "dolphin/math.h" /* no _half/_three sqrtf statics: main.c owns them */
#include "REL/bdresultdll.h"

/* Data (.data) */
u32 lbl_1_data_C50[8] = { 0x30059, 0x3005A, 0x3005B, 0x3005C, 0x3005D, 0x3005E, 0x3005F, 0x0 };

/* Work memory (.bss, reverse address order) */
ANIMDATA *lbl_1_bss_FB0[7];
s16 lbl_1_bss_FAE;
s16 lbl_1_bss_FAC;
s16 lbl_1_bss_FAA;
s16 lbl_1_bss_F98[9];
HU3D_MODELID lbl_1_bss_F78[4][4];
HU3D_MODELID lbl_1_bss_F68[8];
BDR_TRAIL lbl_1_bss_E08[8];
ANIMDATA *lbl_1_bss_E04;
s16 lbl_1_bss_E02;
s16 lbl_1_bss_E00;

/* Returns target when current == target, else a weighted step towards target (current weight divisor - 1). */
f32 fn_1_17BC8(f32 current, f32 target, f32 divisor)
{
    if (current == target) {
        return target;
    }
    return (target + current * (divisor - 1.0f)) / divisor;
}

/* Eases a vector toward a target: each component moves by 1/steps of the remaining distance. */
void fn_1_17BF8(Vec *cur, Vec *target, f32 steps)
{
    f32 tx = target->x;
    f32 nx;
    f32 cx = cur->x;
    f32 ty;
    f32 ny;
    f32 cy;
    f32 tz;
    f32 nz;
    f32 cz;

    if (cx == tx) {
        nx = tx;
    } else {
        nx = (tx + cx * (steps - 1.0f)) / steps;
    }
    cur->x = nx;
    ty = target->y;
    cy = cur->y;
    if (cy == ty) {
        ny = ty;
    } else {
        ny = (ty + cy * (steps - 1.0f)) / steps;
    }
    cur->y = ny;
    tz = target->z;
    cz = cur->z;
    if (cz == tz) {
        nz = tz;
    } else {
        nz = (tz + cz * (steps - 1.0f)) / steps;
    }
    cur->z = nz;
}


void fn_1_17D3C(f32 colorIndex)
{
    HU3D_PARTICLE *particle;
    HU3D_PARTICLE_DATA *data;
    s16 i;
    HU3D_MODEL *model = &Hu3DData[lbl_1_bss_FAE];

    particle = model->hookData;

    Hu3DModelLayerSet(lbl_1_bss_FAE, 1);
    i = 0;
    data = particle->data;
    for (; i < particle->maxCnt; i++, data++) {
        data->colorIdx = colorIndex;
    }
}

void fn_1_17DE0(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx matrix)
{
    HU3D_PARTICLE_DATA *data;
    HU3D_PARTICLE_DATA *paired;
    s16 i;
    s32 alpha;

    if (particle->count == 0) {
        i = 0;
        data = particle->data;
        for (; i < particle->maxCnt; i++, data++) {
            data->time = 0;
        }
    }
    i = 0;
    data = particle->data;
    for (; i < particle->maxCnt / 2; i++, data++) {
        if (data->time == 0) {
            paired = &particle->data[(particle->maxCnt / 2) + i];
            paired->vel.x = 0.0f;
            paired->vel.y = (u32)frandmod(10) + 5;
            data->time = 1;
            data->scale = (u32)frandmod(5) + 5;
            data->pos.x = (u32)frandmod(2000) - 1000;
            data->pos.y = (u32)frandmod(1000);
            data->pos.z = -(u32)frandmod(2000) + 1000;
            data->color.r = 136;
            data->color.g = 136;
            data->color.b = 255;
            data->color.a = 0;
            data->vel.x = 0.0f;
            data->vel.y = (u32)frandmod(120) + 120;
            data->vel.z = (u32)frandmod(80) + 80;
            data->accel.x = 1.0f;
            data->colorIdx = 0.0f;
        } else if (data->time == 1) {
            paired = &particle->data[(particle->maxCnt / 2) + i];
            if (i % 2 == 0) {
                data->pos.x += 0.01f * (u32)frandmod(10);
            } else {
                data->pos.x -= 0.01f * (u32)frandmod(10);
            }
            data->pos.y += 0.25f + (0.01f * (u32)frandmod(10));
            data->pos.y += data->colorIdx;
            if (data->pos.y < -400.0f) {
                data->pos.y = 1000.0f;
            }
            data->accel.x = fn_1_173FC(0.0f, 1.0f, data->vel.x, data->vel.y);
            data->scale = 3.0f;
            paired->scale = fn_1_17BC8(paired->scale, 20.0f + data->scale, 10.0f);
            paired->pos.x = data->pos.x;
            paired->pos.y = data->pos.y;
            paired->pos.z = data->pos.z;
            paired->color.r = 136;
            paired->color.g = 136;
            paired->color.b = 255;
            paired->color.a = 64;
            data->color.r = 136;
            data->color.g = 136;
            data->color.b = 255;
            data->color.a = 255;
            alpha = (data->vel.z * data->accel.x);
            data->color.a = alpha;
            alpha = (0.8f * (data->color.a * data->accel.x));
            paired->color.a = alpha;
            data->vel.x += 1.0f;
            if (data->vel.x > data->vel.y) {
                data->time = 0;
            }
        }
    }
    DCFlushRangeNoSync(particle->data, particle->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

void fn_1_18388(void)
{
    lbl_1_bss_FAE = Hu3DParticleCreate(lbl_1_bss_FB0[0], 600);
    Hu3DModelPosSet(lbl_1_bss_FAE, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(lbl_1_bss_FAE, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(lbl_1_bss_FAE, 1.0f, 1.0f, 1.0f);
    Hu3DModelLayerSet(lbl_1_bss_FAE, 2);
    Hu3DParticleHookSet(lbl_1_bss_FAE, fn_1_17DE0);
    Hu3DParticleBlendModeSet(lbl_1_bss_FAE, 1);
}

void fn_1_184A0(void)
{
    Hu3DModelKill(lbl_1_bss_FAE);
}

void fn_1_184CC(s16 index, Vec *position, f32 alpha)
{
    HU3D_MODEL *model = &Hu3DData[lbl_1_bss_FAC];
    HU3D_PARTICLE *particle = model->hookData;
    HU3D_PARTICLE_DATA *data = &particle->data[index];
    f32 opacity;

    data->vel.x = position->x;
    data->vel.y = position->y;
    data->vel.z = position->z;
    opacity = 64.0f * alpha;
    data->color.a = opacity;
}

void fn_1_1856C(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx matrix)
{
    s16 state = 0;
    f32 preset[12] = {
        -270.0f, 140.0f, 0.0f, -90.0f, 140.0f, 0.0f,
        90.0f, 140.0f, 0.0f, 270.0f, 140.0f, 0.0f
    };
    s16 i;
    HU3D_PARTICLE_DATA *data;

    i = 0;
    data = particle->data;
    for (; i < particle->maxCnt; i++, data++) {
        data->scale = 400.0f;
        data->color.r = 255;
        data->color.g = 255;
        data->color.b = 255;
        data->pos.x = data->vel.x;
        data->pos.y = data->vel.y;
        data->pos.z = data->vel.z;
    }
}

void fn_1_1865C(void)
{
    lbl_1_bss_FAC = Hu3DParticleCreate(lbl_1_bss_FB0[0], 4);
    Hu3DModelPosSet(lbl_1_bss_FAC, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(lbl_1_bss_FAC, 1.0f, 1.0f, 1.0f);
    Hu3DModelLayerSet(lbl_1_bss_FAC, 2);
    Hu3DParticleHookSet(lbl_1_bss_FAC, fn_1_1856C);
    Hu3DParticleBlendModeSet(lbl_1_bss_FAC, 1);
}

void fn_1_18740(void)
{
    Hu3DModelKill(lbl_1_bss_FAC);
}

void fn_1_1876C(void)
{
    HU3D_PARTICLE *particle;
    HU3D_PARTICLE_DATA *data;
    s16 i;
    HU3D_MODEL *model = &Hu3DData[lbl_1_bss_FAA];

    particle = model->hookData;

    Hu3DModelAttrReset(lbl_1_bss_FAA, 1);
    i = 0;
    data = particle->data;
    for (; i < particle->maxCnt; i++, data++) {
        data->time = 0;
    }
}

void fn_1_1880C(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx matrix)
{
    GXColor colors[7] = {
        { 255, 90, 90, 0 },
        { 255, 90, 255, 0 },
        { 100, 90, 255, 0 },
        { 90, 255, 255, 0 },
        { 90, 255, 90, 0 },
        { 255, 255, 90, 0 },
        { 255, 180, 90, 0 }
    };
    HU3D_PARTICLE_DATA *data;
    f32 alpha;
    s16 colorNo;
    s16 i;

    if (particle->count == 0) {
        i = 0;
        data = particle->data;
        for (; i < particle->maxCnt; i++, data++) {
            data->time = 0;
        }
    }

    i = 0;
    data = particle->data;
    for (; i < particle->maxCnt; i++, data++) {
        if (data->time == 0) {
            data->time = 1;
            if (i % 2 == 0) {
                data->speedDecay = (u32)frandmod(50);
            } else {
                data->speedDecay = -(u32)frandmod(50);
            }
            data->colorIdx = (u32)frandmod(100) - 50;
            data->scaleBase = 0.0f;
            PSVECNormalize((Vec *)&data->speedDecay, (Vec *)&data->speedDecay);
            data->scale = (u32)frandmod(50) + 50;
            colorNo = rand8() % 7;
            data->color.r = colors[colorNo].r;
            data->color.g = colors[colorNo].g;
            data->color.b = colors[colorNo].b;
            data->color.a = 255;
            data->vel.x = 0.0f;
            data->vel.y = (u32)frandmod(90) + 60;
            data->vel.z = 0.005f * ((u32)frandmod(100) - 50);
            data->accel.y = (u32)frandmod(10) + 10;
            data->pos.x = 0.0f;
            data->pos.y = 0.0f;
            data->pos.z = 0.0f;
        } else if (data->time == 1) {
            alpha = fn_1_1721C(1.0f, 0.0f, data->vel.x, data->vel.y);
            data->zRot += data->vel.z;
            data->color.a = 255.0f * alpha;
            data->pos.x += data->speedDecay * data->accel.y;
            data->pos.y += data->colorIdx * data->accel.y;
            data->pos.z += data->scaleBase * data->accel.y;
            if (++data->vel.x > data->vel.y) {
                data->time = 0;
                data->color.a = 0;
                data->scale = 0.0f;
            }
        }
    }
}

void fn_1_18CF4(void)
{
    lbl_1_bss_FAA = Hu3DParticleCreate(lbl_1_bss_FB0[5], 128);
    Hu3DModelPosSet(lbl_1_bss_FAA, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(lbl_1_bss_FAA, 1.0f, 1.0f, 1.0f);
    Hu3DModelLayerSet(lbl_1_bss_FAA, 1);
    Hu3DModelAttrSet(lbl_1_bss_FAA, 1);
    Hu3DParticleHookSet(lbl_1_bss_FAA, fn_1_1880C);
}

void fn_1_18DD8(void)
{
    Hu3DModelKill(lbl_1_bss_FAA);
}

void fn_1_18E04(s16 index, s16 parManId, Vec *velocity, f32 accelX, GXColor *color)
{
    HU3D_MODEL *model = &Hu3DData[lbl_1_bss_F98[index]];
    HU3D_PARTICLE *particle = model->hookData;
    HU3D_PARTICLE_DATA *data = particle->data;

    if (parManId > 0) {
        data->parManId = parManId;
    }
    if (velocity) {
        data->vel.x = velocity->x;
        data->vel.y = velocity->y;
        data->vel.z = velocity->z;
    }
    if (accelX > 0.0f) {
        data->accel.x = accelX;
    }
    if (color) {
        data->color.r = color->r;
        data->color.g = color->g;
        data->color.b = color->b;
        data->color.a = 0;
    }
    data->accel.y = 0.0f;
}

void fn_1_18EDC(s16 index, s16 parManId, Vec *velocity, f32 accelX, GXColor *color, f32 accelY)
{
    HU3D_MODEL *model = &Hu3DData[lbl_1_bss_F98[index]];
    HU3D_PARTICLE *particle = model->hookData;
    HU3D_PARTICLE_DATA *data = particle->data;

    fn_1_18E04(index, parManId, velocity, accelX, color);
    data->accel.y = accelY;
}

void fn_1_18FF4(s16 index, s16 parManId, Vec *velocity, f32 accelX, GXColor *color)
{
    HU3D_MODEL *model = &Hu3DData[lbl_1_bss_F98[index]];
    HU3D_PARTICLE *particle = model->hookData;
    HU3D_PARTICLE_DATA *data;
    s16 i;

    i = 0;
    data = particle->data;
    for (; i < particle->maxCnt; i++, data++) {
        data->time = 0;
        data->parManId = 0;
        data->scale = 0.0f;
    }
    data = particle->data;
    data->time = 1;
    fn_1_18E04(index, parManId, velocity, accelX, color);
    model->attr &= ~1;
}

void fn_1_19160(s16 index)
{
    HU3D_MODEL *model = &Hu3DData[lbl_1_bss_F98[index]];
    HU3D_PARTICLE *particle = model->hookData;
    HU3D_PARTICLE_DATA *data = particle->data;

    data->time = 0;
}

/* Particle hook: spark burst emitter. Particle 0 is the emitter, the others are sparks. */
void fn_1_191C0(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx matrix)
{
    HU3D_PARTICLE_DATA *first, *data;
    s16 spawnCount, i;
    u16 random, color;

    spawnCount = 0;
    first = particle->data;
    i = 1;
    data = &particle->data[1];
    while (i < particle->maxCnt) {
        if (first->time == 1) {
            if (data->time == 0) {
                if (spawnCount < first->parManId) {
                    spawnCount++;
                    data->time = 1;
                    data->parManId = (rand8() % 30) + 30;
                    data->vel.x = first->vel.x + (u32)frandmod((u32)first->accel.x) - (first->accel.x / 2.0f);
                    data->vel.y = first->vel.y + (u32)frandmod((u32)first->accel.x) - (first->accel.x / 2.0f);
                    data->vel.z = first->vel.z + (u32)frandmod((u32)first->accel.x) - (first->accel.x / 2.0f);
                    data->accel.x = 0.0f;
                    data->accel.z = 0.1f * ((u32)frandmod(10) - 5);
                    data->speedDecay = 0.1f * ((u32)frandmod(10) - 5);
                    data->colorIdx = -1.0f * ((u32)frandmod(5) + 1);
                    data->scaleBase = 0.1f * ((u32)frandmod(10) - 5);
                    random = rand8() % 128;
                    color = first->color.r + random;
                    if (color > 255) {
                        color = 255;
                    }
                    data->color.r = color;
                    color = first->color.g + random;
                    if (color > 255) {
                        color = 255;
                    }
                    data->color.g = color;
                    color = first->color.b + random;
                    if (color > 255) {
                        color = 255;
                    }
                    data->color.b = color;
                    data->color.a = 0;
                    data->zRot += data->accel.z;
                    data->scale = 0.0f;
                    data->pos.x = data->vel.x;
                    data->pos.y = data->vel.y;
                    data->pos.z = data->vel.z;
                }
            }
        }
        if (data->time >= 1) {
            data->pos.x += data->speedDecay;
            data->pos.y += data->colorIdx + first->accel.y;
            data->pos.z += data->scaleBase;
            data->scale = (u32)frandmod(26);
            data->color.a = fn_1_17A60(255.0f, 0.0f, data->time, data->parManId);
            if (++data->time > data->parManId) {
                data->time = 0;
                data->scale = 0.0f;
            }
        }
        i++;
        data++;
    }

    if (first->time == 0) {
        i = 1;
        data = &particle->data[1];
        while (i < particle->maxCnt) {
            if (data->time != 0) {
                break;
            }
            i++;
            data++;
        }
        if (i == particle->maxCnt) {
            model->attr |= 1;
        }
    }
    DCFlushRangeNoSync(particle->data, particle->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

void fn_1_196D4(void)
{
    s16 i;

    for (i = 0; i < 9; i++) {
        lbl_1_bss_F98[i] = Hu3DParticleCreate(lbl_1_bss_FB0[0], 64);
        Hu3DModelPosSet(lbl_1_bss_F98[i], 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(lbl_1_bss_F98[i], 1.0f, 1.0f, 1.0f);
        Hu3DModelLayerSet(lbl_1_bss_F98[i], 2);
        Hu3DModelAttrSet(lbl_1_bss_F98[i], 1);
        Hu3DParticleHookSet(lbl_1_bss_F98[i], fn_1_191C0);
        Hu3DParticleBlendModeSet(lbl_1_bss_F98[i], 1);
    }
}

void fn_1_19840(void)
{
    s16 i;

    for (i = 0; i < 9; i++) {
        Hu3DModelKill(lbl_1_bss_F98[i]);
    }
}

void fn_1_19898(s16 index, Vec *position)
{
    HU3D_MODEL *model;
    HU3D_PARTICLE *particle;
    HU3D_PARTICLE_DATA *data;
    s16 i;
    s16 j;

    for (i = 0; i < 4; i++) {
        model = &Hu3DData[lbl_1_bss_F78[index][i]];
        particle = model->hookData;
        j = 0;
        data = particle->data;
        for (; j < particle->maxCnt; j++, data++) {
            data->time = 0;
            data->parManId = 0;
            data->scale = 0.0f;
        }
        model->attr &= ~1;
        Hu3DModelPosSetV(lbl_1_bss_F78[index][i], position);
    }
}

/* Particle hook for the result burst effect: spawns and moves sparks. */
void fn_1_1999C(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx matrix)
{
    HU3D_PARTICLE_DATA *data;
    u16 color;
    u16 i;

    i = 0;
    data = particle->data;
    while (i < particle->maxCnt) {
        if (data->time == 0) {
            data->time = 1;
            data->parManId = (u32)frandmod(30) + 20;
            color = rand8() + 128;
            color &= 255;
            data->color.r = color;
            color = rand8() + 128;
            color &= 255;
            data->color.g = color;
            color = rand8() % 204;
            color &= 255;
            data->color.b = color;
            data->color.a = 0;
            data->scale = (float)(u32)frandmod(20) + 25.0f;
            data->vel.x = (u32)frandmod(100) - 50;
            data->vel.y = (u32)frandmod(100) - 50;
            data->vel.z = (u32)frandmod(100) - 50;
            PSVECNormalize(&data->vel, &data->vel);
            data->accel.x = 0.0f;
            data->accel.y = (u32)frandmod(50) + 150;
            data->zRot = 0.1f * ((u32)frandmod(10) - 5);
            data->speedDecay = 0.1f * ((u32)frandmod(10) - 5);
            data->colorIdx = -1.0f * ((u32)frandmod(5) + 1);
            data->scaleBase = 0.1f * ((u32)frandmod(10) - 5);
            data->pos.x = 0.0f;
            data->pos.y = 0.0f;
            data->pos.z = 0.0f;
        } else if (data->time < 100) {
            data->accel.x = fn_1_1721C(0.0f, data->accel.y, data->time, data->parManId);
            data->pos.x = data->speedDecay + (data->vel.x * data->accel.x);
            data->pos.y = data->colorIdx + (data->vel.y * data->accel.x);
            data->pos.z = data->scaleBase + (data->vel.z * data->accel.x);
            data->speedDecay += data->speedDecay / 20.0f;
            data->colorIdx += data->colorIdx / 20.0f;
            data->scaleBase += data->scaleBase / 20.0f;
            data->color.a = fn_1_1721C(255.0f, 0.0f, data->time, data->parManId);
            if (++data->time > data->parManId) {
                data->time = 100;
            }
        }
        i++;
        data++;
    }

    i = 0;
    data = particle->data;
    while (i < particle->maxCnt) {
        if (data->time != 100) {
            break;
        }
        i++;
        data++;
    }
    if (i == particle->maxCnt) {
        model->attr |= 1;
    }
    DCFlushRangeNoSync(particle->data, particle->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

void fn_1_19EFC(void)
{
    s16 i;
    s16 j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            lbl_1_bss_F78[i][j] = Hu3DParticleCreate(lbl_1_bss_FB0[j], 16);
            Hu3DModelPosSet(lbl_1_bss_F78[i][j], 0.0f, 0.0f, 0.0f);
            Hu3DModelScaleSet(lbl_1_bss_F78[i][j], 1.0f, 1.0f, 1.0f);
            Hu3DModelLayerSet(lbl_1_bss_F78[i][j], 2);
            Hu3DModelAttrSet(lbl_1_bss_F78[i][j], 1);
            Hu3DParticleHookSet(lbl_1_bss_F78[i][j], fn_1_1999C);
            Hu3DParticleBlendModeSet(lbl_1_bss_F78[i][j], 1);
        }
    }
}

void fn_1_1A0E8(void)
{
    s16 i;
    s16 j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            Hu3DModelKill(lbl_1_bss_F78[i][j]);
        }
    }
}

void fn_1_1A16C(BDR_TRAIL *work)
{
    s16 i;

    for (i = work->pointCount - 1; i >= 1; i--) {
        work->points[i - 1].y -= 0.001f;
        work->points[i].x = work->base.x + work->points[i - 1].x;
        work->points[i].y = work->base.y + work->points[i - 1].y;
        work->points[i].z = work->base.z + work->points[i - 1].z;
    }
    if (work->moving == 0) {
        if (work->state == 1) {
            work->color.a += 5;
            if (work->color.a >= 255) {
                work->color.a = 255;
            }
        } else {
            work->color.a -= 5;
            if (work->color.a == 0) {
                work->color.a = 0;
                Hu3DModelAttrSet(lbl_1_bss_F68[work->modelIndex], 1);
            }
        }
    }
}

void fn_1_1A2F8(BDR_TRAIL *work)
{
    work->points->x += 25.0f * work->velocity.x;
    work->points->y += 25.0f * work->velocity.y;
    work->points->z += 25.0f * work->velocity.z;
    if (work->points->y < -2000.0f) {
        Hu3DModelAttrSet(lbl_1_bss_F68[work->modelIndex], 1);
    }
    work->velocity.x += 0.001f * ((u32)frandmod(100) - 50);
    work->velocity.y -= 0.025f;
}

/* Draw hook of a firework trail (BDR_TRAIL in hookData): builds a ribbon of up to 100 points as a triangle strip,
 * fading along its length, then advances the points and fades or moves the trail. */
void fn_1_1A42C(HU3D_MODEL *model, Mtx *matrix)
{
    BDR_TRAIL *work = model->hookData;
    Vec direction;
    u8 alpha[100];
    Vec ribbon[100][2];
    f32 fade;
    s16 i;
    s16 j;

    GXLoadPosMtxImm(*matrix, GX_PNMTX0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_CLAMP, GX_AF_NONE);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    if (work->moving == 0) {
        HuSprTexLoad(lbl_1_bss_E04, 0, GX_TEXMAP0, GX_CLAMP, GX_CLAMP, GX_LINEAR);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
    } else {
        HuSprTexLoad(lbl_1_bss_FB0[6], 0, GX_TEXMAP0, GX_CLAMP, GX_CLAMP, GX_LINEAR);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    }
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetZMode(GX_TRUE, GX_ALWAYS, GX_FALSE);
    GXSetCullMode(GX_CULL_NONE);
    for (i = 0; i < work->pointCount; i++) {
        if (i < work->pointCount - 1) {
            direction.x = work->points[i + 1].x - work->points[i].x - 0.001f;
            direction.y = work->points[i + 1].y - work->points[i].y;
            direction.z = 0.0f;
            PSVECNormalize(&direction, &direction);
        }
        ribbon[i][0].x = work->points[i].x + -direction.y * work->delay;
        ribbon[i][0].y = work->points[i].y + direction.x * work->delay;
        ribbon[i][0].z = work->points[i].z;
        ribbon[i][1].x = work->points[i].x + direction.y * work->delay;
        ribbon[i][1].y = work->points[i].y + -direction.x * work->delay;
        ribbon[i][1].z = work->points[i].z;
        if (work->moving == 0) {
            fade = 255.0f - 255.0f / (work->pointCount - 2) * i;
            if (fade < 0.0f) {
                fade = 0.0f;
            }
            if (fade > 255.0f) {
                fade = 255.0f;
            }
            alpha[i] = fade;
        } else {
            alpha[i] = 255;
        }
    }
    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, (work->pointCount - 2) * 2);
    for (i = 0; i < work->pointCount - 2; i++) {
        GXPosition3f32(ribbon[i][0].x, ribbon[i][0].y, ribbon[i][0].z);
        GXColor4u8(work->color.r, work->color.g, work->color.b, alpha[i]);
        GXTexCoord2f32(1.0f / work->pointCount * i, 1.0f);
        GXPosition3f32(ribbon[i][1].x, ribbon[i][1].y, ribbon[i][1].z);
        GXColor4u8(work->color.r, work->color.g, work->color.b, alpha[i]);
        GXTexCoord2f32(1.0f / work->pointCount * i, 0.0f);
    }
    for (j = work->pointCount - 1; j >= 1; j--) {
        work->points[j - 1].y -= 0.001f;
        work->points[j].x = work->base.x + work->points[j - 1].x;
        work->points[j].y = work->base.y + work->points[j - 1].y;
        work->points[j].z = work->base.z + work->points[j - 1].z;
    }
    if (work->moving == 0) {
        if (work->state == 1) {
            work->color.a += 5;
            if (work->color.a >= 255) {
                work->color.a = 255;
            }
        } else {
            work->color.a -= 5;
            if (work->color.a == 0) {
                work->color.a = 0;
                Hu3DModelAttrSet(lbl_1_bss_F68[work->modelIndex], 1);
            }
        }
    }
    if (work->moving == 1) {
        work->points[0].x = work->points[0].x + 25.0f * work->velocity.x;
        work->points[0].y += 25.0f * work->velocity.y;
        work->points[0].z += 25.0f * work->velocity.z;
        if (work->points[0].y < -2000.0f) {
            Hu3DModelAttrSet(lbl_1_bss_F68[work->modelIndex], 1);
        }
        work->velocity.x = work->velocity.x + 0.001f * ((u32)frandmod(100) - 50);
        work->velocity.y = work->velocity.y - 0.025f;
    }
}

void fn_1_1AF50(void)
{
    s16 i;

    lbl_1_bss_E04 = HuSprAnimRead(HuDataSelHeapReadNum(0x30059, BDR_HEAP_NUM, HEAP_DATA));
    for (i = 0; i < 8; i++) {
        BDR_TRAIL *work = &lbl_1_bss_E08[i];
        HU3D_MODEL *model;
        s16 j;

        lbl_1_bss_F68[i] = Hu3DHookFuncCreate(fn_1_1A42C);
        Hu3DModelLayerSet(lbl_1_bss_F68[i], 1);
        Hu3DModelAttrSet(lbl_1_bss_F68[i], 1);
        work->modelIndex = i;
        work->state = 0;
        work->delay = 30;
        work->pointCount = 50;
        work->points = HuMemDirectMallocNum(HEAP_DATA, work->pointCount * sizeof(Vec), BDR_HEAP_NUM);
        work->base.x = work->base.y = work->base.z = 0.0f;
        work->color.r = work->color.g = work->color.b = work->color.a = 0;
        for (j = 0; j < work->pointCount; j++) {
            work->points[j].x = work->points[j].y = work->points[j].z = 0.0f;
        }
        model = &Hu3DData[lbl_1_bss_F68[i]];
        model->hookData = work;
    }
}

void fn_1_1B130(void)
{
    HU3D_MODEL *model;
    s16 i;

    for (i = 0; i < 8; i++) {
        HuMemDirectFree(lbl_1_bss_E08[i].points);
        model = &Hu3DData[lbl_1_bss_F68[i]];
        model->hookData = NULL;
        Hu3DModelKill(lbl_1_bss_F68[i]);
    }
}

void fn_1_1B1E0(s16 index, Vec *position, f32 verticalOffset)
{
    BDR_TRAIL *work = &lbl_1_bss_E08[index];

    work->points[0].x = position->x;
    work->points[0].y = position->y;
    work->points[0].z = position->z;
    work->base.x = work->base.y = work->base.z = 0.0f;
    work->base.y = verticalOffset;
}

void fn_1_1B248(s16 index, GXColor *color, Vec *position)
{
    BDR_TRAIL *work = &lbl_1_bss_E08[index];
    s16 i;

    work->state = 1;
    work->color.r = color->r;
    work->color.g = color->g;
    work->color.b = color->b;
    work->color.a = 0;
    work->moving = 0;
    for (i = 0; i < work->pointCount; i++) {
        work->points[i].x = position->x;
        work->points[i].y = position->y;
        work->points[i].z = position->z;
        work->points[i].y -= 0.001f * i;
    }
    Hu3DModelAttrReset(lbl_1_bss_F68[index], 1);
}

/* Starts eight colored trails at position with alternating horizontal directions. */
void fn_1_1B398(Vec *position)
{
    GXColor colors[8] = {
        { 255, 0, 0, 0 },
        { 255, 0, 255, 0 },
        { 50, 0, 255, 0 },
        { 0, 255, 255, 0 },
        { 0, 255, 0, 0 },
        { 255, 255, 0, 0 },
        { 255, 150, 0, 0 },
        { 255, 255, 255, 0 },
    };
    BDR_TRAIL *work;
    s16 i;
    s16 j;

    for (i = 0; i < 8; i++) {
        work = &lbl_1_bss_E08[i];
        work->state = 1;
        work->color.r = colors[i].r;
        work->color.g = colors[i].g;
        work->color.b = colors[i].b;
        work->color.a = 0;
        work->moving = 1;
        work->base.x = work->base.y = work->base.z = 0.0f;
        work->base.y -= 5.0f;
        work->delay = 10;
        if (i % 2 == 0) {
            work->velocity.x = (u32)frandmod(50);
        } else {
            work->velocity.x = -(u32)frandmod(50);
        }
        work->velocity.y = (u32)frandmod(100);
        work->velocity.z = 0.0f;
        PSVECNormalize(&work->velocity, &work->velocity);
        for (j = 0; j < work->pointCount; j++) {
            work->points[j].x = position->x;
            work->points[j].y = position->y;
            work->points[j].z = position->z;
            work->points[j].y -= 0.001f * j;
        }
        Hu3DModelAttrReset(lbl_1_bss_F68[i], 1);
    }
}

void fn_1_1B738(s16 index)
{
    BDR_TRAIL *work = &lbl_1_bss_E08[index];

    work->state = 0;
    Hu3DModelAttrSet(lbl_1_bss_F68[index], 1);
}

void fn_1_1B7A4(s16 index, f32 velocityZ)
{
    HU3D_MODEL *model = &Hu3DData[lbl_1_bss_E02];
    HU3D_PARTICLE *particle = model->hookData;
    HU3D_PARTICLE_DATA *data = &particle->data[index];

    data->time = 2;
    data->vel.z = velocityZ;
}

void fn_1_1B808(s16 index, Vec *position)
{
    HU3D_MODEL *model = &Hu3DData[lbl_1_bss_E02];
    HU3D_PARTICLE *particle = model->hookData;
    HU3D_PARTICLE_DATA *data = &particle->data[index];

    data->pos.x = position->x;
    data->pos.y = position->y;
    data->pos.z = position->z;
}

/* Particle hook for the result glow effect: state machine of fade in, fade out and flicker. */
void fn_1_1B878(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx matrix)
{
    HU3D_PARTICLE_DATA *data;
    s16 i;
    u16 v;
    u16 c;

    i = 0;
    data = particle->data;
    while (i < particle->maxCnt) {
        if (data->time == 1) {
            if (data->vel.y > 0.0f) {
                data->scale = fn_1_1721C(0.0f, data->accel.x, data->vel.x, data->vel.y);
                data->color.a = fn_1_1721C(0.0f, data->accel.y, data->vel.x, data->vel.y);
                if ((data->vel.x += 1.0f) > data->vel.y) {
                    data->time = 2;
                    data->vel.x = 0.0f;
                }
            }
        } else if (data->time == 2) {
            if (data->vel.z > 0.0f) {
                data->color.a = fn_1_1721C(data->accel.y, 0.0f, data->vel.x, data->vel.y);
                if ((data->vel.x += 1.0f) > data->vel.z) {
                    data->time = 0;
                    data->scale = 0.0f;
                }
            }
        } else if (data->time == 3) {
            data->scale = data->accel.x + (rand8() % 20);
            v = rand8() % 128;
            c = data->speedDecay + v;
            if (c > 255) {
                c = 255;
            }
            data->color.r = c;
            c = data->colorIdx + v;
            if (c > 255) {
                c = 255;
            }
            data->color.g = c;
            c = data->scaleBase + v;
            if (c > 255) {
                c = 255;
            }
            data->color.b = c;
            data->color.a = data->accel.y;
        }
        i++;
        data++;
    }
    DCFlushRangeNoSync(particle->data, particle->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

void fn_1_1BB9C(void)
{
    lbl_1_bss_E02 = Hu3DParticleCreate(lbl_1_bss_FB0[0], 100);
    Hu3DModelPosSet(lbl_1_bss_E02, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(lbl_1_bss_E02, 1.0f, 1.0f, 1.0f);
    Hu3DModelLayerSet(lbl_1_bss_E02, 2);
    Hu3DParticleHookSet(lbl_1_bss_E02, fn_1_1B878);
    Hu3DParticleBlendModeSet(lbl_1_bss_E02, 1);
}

void fn_1_1BC80(void)
{
    Hu3DModelKill(lbl_1_bss_E02);
}

void fn_1_1BCAC(Vec *pos)
{
    Hu3DModelPosSetV(lbl_1_bss_E00, pos);
    Hu3DModelAttrReset(lbl_1_bss_E00, 1);
}

void fn_1_1BCF4(void)
{
    Hu3DModelAttrSet(lbl_1_bss_E00, 1);
}

void fn_1_1BD24(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx matrix)
{
    HU3D_PARTICLE_DATA *data;
    f32 alpha;
    s16 i;

    if (particle->count == 0) {
        i = 0;
        data = particle->data;
        for (; i < particle->maxCnt; i++, data++) {
            data->time = 0;
        }
    }
    i = 0;
    data = particle->data;
    for (; i < particle->maxCnt; i++, data++) {
        if (data->time == 0) {
            data->attr |= 4;
            data->accel.x = 0.0f;
            data->accel.y = (u32)frandmod(60) + 60;
            data->accel.z = (u32)frandmod(360);
            data->scaleBase = -((u32)frandmod(2) + 1);
            data->zRot = MTXDegToRad(data->accel.z);
            if (i < 16) {
                data->vel.z = (u32)frandmod(25) + 350;
            } else {
                data->vel.z = (u32)frandmod(25) + 150;
            }
            data->vel.x = (f32)((-sin((M_PI * (57.29578f * data->zRot)) / 180.0) * data->vel.z));
            data->vel.y = (f32)(cos((M_PI * (57.29578f * data->zRot)) / 180.0) * data->vel.z);
            data->scale = 0.4f * data->vel.z;
            data->scaleY = 3.0f * data->vel.z;
            data->color.r = 255;
            data->color.g = 255;
            data->color.b = 255;
            data->color.a = 204;
            data->pos.x = data->vel.x;
            data->pos.y = data->vel.y;
            data->pos.z = 0.0f;
            data->time = 1;
        } else {
            alpha = fn_1_173FC(0.0f, 1.0f, data->accel.x, data->accel.y);
            data->color.a = 255.0f * alpha;
            data->accel.z += data->scaleBase;
            data->zRot = MTXDegToRad(data->accel.z);
            data->vel.x = (f32)((-sin((M_PI * (57.29578f * data->zRot)) / 180.0) * data->vel.z));
            data->vel.y = (f32)(cos((M_PI * (57.29578f * data->zRot)) / 180.0) * data->vel.z);
            data->pos.x = data->vel.x;
            data->pos.y = data->vel.y;
            data->pos.z = 0.0f;
            if ((data->accel.x += 1.0f) > data->accel.y) {
                data->accel.x = 0.0f;
                data->accel.y = (u32)frandmod(60) + 60;
                data->accel.z = (u32)frandmod(360);
            }
        }
    }
    DCFlushRangeNoSync(particle->data, particle->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

void fn_1_1C1E0(void)
{
    lbl_1_bss_E00 = Hu3DParticleCreate(lbl_1_bss_FB0[6], 32);
    Hu3DModelPosSet(lbl_1_bss_E00, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(lbl_1_bss_E00, 1.0f, 1.0f, 1.0f);
    Hu3DModelLayerSet(lbl_1_bss_E00, 2);
    Hu3DModelAttrSet(lbl_1_bss_E00, 1);
    Hu3DParticleHookSet(lbl_1_bss_E00, fn_1_1BD24);
    Hu3DParticleBlendModeSet(lbl_1_bss_E00, 1);
}

void fn_1_1C2D8(void)
{
    Hu3DModelKill(lbl_1_bss_E00);
}

/* Loads the particle sprites and creates the glow, burst and sparkle particle models. */
void fn_1_1C304(void)
{
    s16 i;
    s16 k;
    s16 m;
    s16 j;

    for (i = 0; i < 7; i++) {
        lbl_1_bss_FB0[i] = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_data_C50[i], BDR_HEAP_NUM, HEAP_DATA));
    }
    for (k = 0; k < 9; k++) {
        lbl_1_bss_F98[k] = Hu3DParticleCreate(lbl_1_bss_FB0[0], 64);
        Hu3DModelPosSet(lbl_1_bss_F98[k], 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(lbl_1_bss_F98[k], 1.0f, 1.0f, 1.0f);
        Hu3DModelLayerSet(lbl_1_bss_F98[k], 2);
        Hu3DModelAttrSet(lbl_1_bss_F98[k], 1);
        Hu3DParticleHookSet(lbl_1_bss_F98[k], fn_1_191C0);
        Hu3DParticleBlendModeSet(lbl_1_bss_F98[k], 1);
    }
    for (m = 0; m < 4; m++) {
        for (j = 0; j < 4; j++) {
            lbl_1_bss_F78[m][j] = Hu3DParticleCreate(lbl_1_bss_FB0[j], 16);
            Hu3DModelPosSet(lbl_1_bss_F78[m][j], 0.0f, 0.0f, 0.0f);
            Hu3DModelScaleSet(lbl_1_bss_F78[m][j], 1.0f, 1.0f, 1.0f);
            Hu3DModelLayerSet(lbl_1_bss_F78[m][j], 2);
            Hu3DModelAttrSet(lbl_1_bss_F78[m][j], 1);
            Hu3DParticleHookSet(lbl_1_bss_F78[m][j], fn_1_1999C);
            Hu3DParticleBlendModeSet(lbl_1_bss_F78[m][j], 1);
        }
    }
    lbl_1_bss_E02 = Hu3DParticleCreate(lbl_1_bss_FB0[0], 100);
    Hu3DModelPosSet(lbl_1_bss_E02, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(lbl_1_bss_E02, 1.0f, 1.0f, 1.0f);
    Hu3DModelLayerSet(lbl_1_bss_E02, 2);
    Hu3DParticleHookSet(lbl_1_bss_E02, fn_1_1B878);
    Hu3DParticleBlendModeSet(lbl_1_bss_E02, 1);
}

void fn_1_1C768(void)
{
    s16 i;
    s16 k;
    s16 j;

    for (i = 0; i < 9; i++) {
        Hu3DModelKill(lbl_1_bss_F98[i]);
    }
    for (j = 0; j < 4; j++) {
        for (k = 0; k < 4; k++) {
            Hu3DModelKill(lbl_1_bss_F78[j][k]);
        }
    }
    Hu3DModelKill(lbl_1_bss_E02);
}

void fn_1_1C838(f32 colorIndex)
{
    HU3D_PARTICLE_DATA *data;
    HU3D_PARTICLE *particle;
    s16 i;
    HU3D_MODEL *model = &Hu3DData[lbl_1_bss_FAE];

    particle = model->hookData;

    Hu3DModelLayerSet(lbl_1_bss_FAE, 1);
    i = 0;
    data = particle->data;
    for (; i < particle->maxCnt; i++, data++) {
        data->colorIdx = colorIndex;
    }
}

void fn_1_1C8DC(s16 index, Vec *position, f32 alpha)
{
    HU3D_PARTICLE *particle;
    HU3D_MODEL *model;
    HU3D_PARTICLE_DATA *data;
    f32 opacity;

    if (index < 0 || index > 3) {
        return;
    }
    model = &Hu3DData[lbl_1_bss_FAC];
    particle = model->hookData;
    data = &particle->data[index];
    data->vel.x = position->x;
    data->vel.y = position->y;
    data->vel.z = position->z;
    opacity = 64.0f * alpha;
    data->color.a = opacity;
}

/* Starts emitter `idx`: clears all particles, then seeds the first one. */
void fn_1_1C998(s16 idx, s16 parManId, Vec *vel, f32 accel, u8 *color)
{
    HU3D_MODEL *model;
    HU3D_PARTICLE *particle;
    HU3D_PARTICLE_DATA *data;
    s16 i;
    HU3D_PARTICLE *particle2;
    HU3D_MODEL *model2;
    HU3D_PARTICLE_DATA *data2;

    if (idx < 0 || idx > 8) {
        return;
    }
    model = &Hu3DData[lbl_1_bss_F98[idx]];
    particle = model->hookData;
    i = 0;
    data = particle->data;
    while (i < particle->maxCnt) {
        data->time = 0;
        data->parManId = 0;
        data->scale = 0.0f;
        i++;
        data++;
    }
    data = particle->data;
    data->time = 1;
    model2 = &Hu3DData[lbl_1_bss_F98[idx]];
    particle2 = model2->hookData;
    data2 = particle2->data;
    if (parManId > 0) {
        data2->parManId = parManId;
    }
    if (vel) {
        data2->vel.x = vel->x;
        data2->vel.y = vel->y;
        data2->vel.z = vel->z;
    }
    if (accel > 0.0f) {
        data2->accel.x = accel;
    }
    if (color) {
        data2->color.r = color[0];
        data2->color.g = color[1];
        data2->color.b = color[2];
        data2->color.a = 0;
    }
    data2->accel.y = 0.0f;
    model->attr &= ~1;
}

/* Stops emitter `idx` by retiring its first particle. */
void fn_1_1CB20(s16 idx)
{
    HU3D_PARTICLE_DATA *data;
    HU3D_PARTICLE *particle;
    HU3D_MODEL *model;

    if (idx < 0 || idx > 8) {
        return;
    }
    model = &Hu3DData[lbl_1_bss_F98[idx]];
    particle = model->hookData;
    data = particle->data;
    data->time = 0;
}

/* Retunes emitter `idx` without restarting it (same parameters as fn_1_1C998). */
void fn_1_1CB9C(s16 idx, s16 parManId, Vec *vel, f32 accel, u8 *color)
{
    HU3D_PARTICLE_DATA *data;
    HU3D_PARTICLE *particle;
    HU3D_MODEL *model;

    if (idx < 0 || idx > 8) {
        return;
    }
    model = &Hu3DData[lbl_1_bss_F98[idx]];
    particle = model->hookData;
    data = particle->data;
    if (parManId > 0) {
        data->parManId = parManId;
    }
    if (vel) {
        data->vel.x = vel->x;
        data->vel.y = vel->y;
        data->vel.z = vel->z;
    }
    if (accel > 0.0f) {
        data->accel.x = accel;
    }
    if (color) {
        data->color.r = color[0];
        data->color.g = color[1];
        data->color.b = color[2];
        data->color.a = 0;
    }
    data->accel.y = 0.0f;
}

void fn_1_1CC90(s16 index, Vec *position, GXColor *color, f32 velocityY, f32 velocityZ, f32 accelX, s16 mode)
{
    HU3D_MODEL *model = &Hu3DData[lbl_1_bss_E02];
    HU3D_PARTICLE *particle = model->hookData;
    HU3D_PARTICLE_DATA *data = &particle->data[index];

    data->time = 1;
    if (mode == 1) {
        data->time = 3;
    }
    data->pos.x = position->x;
    data->pos.y = position->y;
    data->pos.z = position->z;
    data->scale = 0.0f;
    data->color.r = color->r;
    data->color.g = color->g;
    data->color.b = color->b;
    data->color.a = color->a;
    data->vel.x = 0.0f;
    data->vel.y = velocityY;
    data->vel.z = velocityZ;
    data->speedDecay = color->r;
    data->colorIdx = color->g;
    data->scaleBase = color->b;
    data->accel.x = accelX;
    data->accel.y = color->a;
}

/* Fires the burst effect for group `group` at `pos`: clears the group's emitters, then seeds three particles. */
void fn_1_1CE08(s16 group, Vec *pos)
{
    GXColor color = { 0xFF, 0xFF, 0xFF, 0x40 };
    s16 k;
    HU3D_PARTICLE *particle;
    HU3D_MODEL *model;
    HU3D_PARTICLE_DATA *data;
    s16 i;
    s16 j;
    HU3D_PARTICLE *particle2;
    HU3D_MODEL *model2;
    HU3D_PARTICLE_DATA *data2;
    f32 accel;

    if (group < 0 || group > 3) {
        return;
    }
    for (i = 0; i < 4; i++) {
        model = &Hu3DData[lbl_1_bss_F78[group][i]];
        particle = model->hookData;
        j = 0;
        data = particle->data;
        while (j < particle->maxCnt) {
            data->time = 0;
            data->parManId = 0;
            data->scale = 0.0f;
            j++;
            data++;
        }
        model->attr &= ~1;
        Hu3DModelPosSetV(lbl_1_bss_F78[group][i], pos);
    }
    pos->z += 100.0f;
    for (k = 0; k < 3; k++) {
        accel = 200 + rand8();
        model2 = &Hu3DData[lbl_1_bss_E02];
        particle2 = model2->hookData;
        data2 = &particle2->data[(s16)(k + group * 3)];
        data2->time = 1;
        data2->pos.x = pos->x;
        data2->pos.y = pos->y;
        data2->pos.z = pos->z;
        data2->scale = 0.0f;
        data2->color.r = color.r;
        data2->color.g = color.g;
        data2->color.b = color.b;
        data2->color.a = color.a;
        data2->vel.x = 0.0f;
        data2->vel.y = 4.0f;
        data2->vel.z = 4.0f;
        data2->speedDecay = color.r;
        data2->colorIdx = color.g;
        data2->scaleBase = color.b;
        data2->accel.x = accel;
        data2->accel.y = color.a;
    }
}

/* Unchecked copies of fn_1_1C998 and fn_1_1CB9C. */
static inline void bdr_retune_m(HU3D_MODEL *model, s16 parManId, Vec *vel, f32 accel, u8 *color)
{
    HU3D_PARTICLE_DATA *data;
    HU3D_PARTICLE *particle;

    particle = model->hookData;
    data = particle->data;
    if (parManId > 0) {
        data->parManId = parManId;
    }
    if (vel) {
        data->vel.x = vel->x;
        data->vel.y = vel->y;
        data->vel.z = vel->z;
    }
    if (accel > 0.0f) {
        data->accel.x = accel;
    }
    if (color) {
        data->color.r = color[0];
        data->color.g = color[1];
        data->color.b = color[2];
        data->color.a = 0;
    }
    data->accel.y = 0.0f;
}

static inline void bdr_emitter_start(s16 idx, s16 parManId, Vec *vel, f32 accel, u8 *color)
{
    HU3D_MODEL *model;
    HU3D_PARTICLE *particle;
    HU3D_PARTICLE_DATA *data;
    s16 i;

    model = &Hu3DData[lbl_1_bss_F98[idx]];
    particle = model->hookData;
    i = 0;
    data = particle->data;
    while (i < particle->maxCnt) {
        data->time = 0;
        data->parManId = 0;
        data->scale = 0.0f;
        i++;
        data++;
    }
    data = particle->data;
    data->time = 1;
    bdr_retune_m(&Hu3DData[lbl_1_bss_F98[idx]], parManId, vel, accel, color);
    model->attr &= ~1;
}

/* Emits three colored particles of the shared burst model at position (raises position->z by 100). */
void fn_1_1D11C(s16 index, Vec *position, const GXColor *color)
{
    HU3D_PARTICLE *particle;
    HU3D_MODEL *model;
    HU3D_PARTICLE_DATA *data;
    f32 accelX;
    s16 i;

    position->z += 100.0f;
    for (i = 0; i < 3; i++) {
        accelX = (f32)(rand8() + ((i + 1) * 200));
        model = &Hu3DData[lbl_1_bss_E02];
        particle = model->hookData;
        data = &particle->data[(s16)(i + (index * 3))];
        data->time = 1;
        data->pos.x = position->x;
        data->pos.y = position->y;
        data->pos.z = position->z;
        data->scale = 0.0f;
        data->color = *color;
        data->vel.x = 0.0f;
        data->vel.y = 4.0f;
        data->vel.z = 4.0f;
        data->speedDecay = (f32)color->r;
        data->colorIdx = (f32)color->g;
        data->scaleBase = (f32)color->b;
        data->accel.x = accelX;
        data->accel.y = (f32)color->a;
    }
}

/* Starts burst emitter index with a trail and five secondary particles with falling alpha. */
void fn_1_1D330(s16 index, s16 parManId, Vec *velocity, f32 accelX, GXColor *color)
{
    u8 attrs[5][3] = { { 10, 255, 1 }, { 10, 255, 1 }, { 40, 128, 0 }, { 100, 64, 0 }, { 200, 32, 0 } };
    GXColor defaultColor = { 255, 255, 255, 32 };
    s16 j;

    bdr_emitter_start(index, parManId, velocity, accelX, (u8 *)color);
    fn_1_1B248(index, color, velocity);
    for (j = 0; j < 5; j++) {
        color->a = attrs[j][1];
        fn_1_1CC90(j + index * 5, velocity, color, 1.0f, -1.0f, attrs[j][0], attrs[j][2]);
    }
}

/* Stops burst emitter index, hides its trail and retires its five secondary particles. */
void fn_1_1D888(s16 index)
{
    HU3D_PARTICLE_DATA *burstData;
    HU3D_PARTICLE *burstParticle;
    HU3D_MODEL *burstModel;
    BDR_TRAIL *work;
    s16 i;
    HU3D_PARTICLE_DATA *trailData;
    HU3D_PARTICLE *trailParticle;
    HU3D_MODEL *trailModel;

    burstModel = &Hu3DData[lbl_1_bss_F98[index]];
    burstParticle = burstModel->hookData;
    burstData = burstParticle->data;
    burstData->time = 0;
    work = &lbl_1_bss_E08[index];
    work->state = 0;
    Hu3DModelAttrSet(lbl_1_bss_F68[index], 1);
    for (i = 0; i < 5; i++) {
        trailModel = &Hu3DData[lbl_1_bss_E02];
        trailParticle = trailModel->hookData;
        trailData = &trailParticle->data[(s16)(i + (index * 5))];
        trailData->time = 2;
        trailData->vel.z = 1.0f;
    }
}

/* Moves burst emitter index to position and seeds its trail and five secondary particles there. */
void fn_1_1D99C(s16 index, Vec *position, f32 verticalAccel)
{
    HU3D_PARTICLE_DATA *burstData;
    HU3D_PARTICLE *burstParticle;
    HU3D_MODEL *burstModel;
    BDR_TRAIL *work;
    s16 i;

    burstModel = &Hu3DData[lbl_1_bss_F98[index]];
    burstParticle = burstModel->hookData;
    burstData = burstParticle->data;
    fn_1_18E04(index, -1, position, -1.0f, NULL);
    burstData->accel.y = verticalAccel;
    work = &lbl_1_bss_E08[index];
    work->points[0].x = position->x;
    work->points[0].y = position->y;
    work->points[0].z = position->z;
    work->base.x = work->base.y = work->base.z = 0.0f;
    work->base.y = verticalAccel;
    for (i = 0; i < 5; i++) {
        HU3D_PARTICLE_DATA *data;
        HU3D_PARTICLE *loopParticle;
        HU3D_MODEL *loopModel;

        loopModel = &Hu3DData[lbl_1_bss_E02];
        loopParticle = loopModel->hookData;
        data = &loopParticle->data[(s16)((index * 5) + i)];

        data->pos.x = position->x;
        data->pos.y = position->y;
        data->pos.z = position->z;
    }
}

void fn_1_1DB50(void) {}

/* Starts the trails at position and resets the sparkle model's particles. */
void fn_1_1DB54(Vec *position)
{
    HU3D_MODEL *model;
    HU3D_PARTICLE_DATA *data;
    HU3D_PARTICLE *particle;
    s16 i;

    fn_1_1B398(position);
    model = &Hu3DData[lbl_1_bss_FAA];
    particle = model->hookData;
    Hu3DModelAttrReset(lbl_1_bss_FAA, 1);
    i = 0;
    data = particle->data;
    for (; i < particle->maxCnt; i++, data++) {
        data->time = 0;
    }
    Hu3DModelPosSetV(lbl_1_bss_FAA, position);
    Hu3DModelAttrReset(lbl_1_bss_FAA, 1);
}

void fn_1_1DC18(void)
{
    Hu3DModelAttrSet(lbl_1_bss_FAA, 1);
}
