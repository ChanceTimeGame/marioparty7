#include "dolphin.h"
#include "game/data.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/misc.h"
#include "game/sprite.h"
#include "REL/m780dll.h"

/* m780 rain effect: GX line-drawn raindrops with splashes, plus the lane particle emitters. */

extern void OSReport(const char *fmt, ...);

/* Bss, declared in reverse so it is emitted in address order. */
M780RAIN lbl_1_bss_37C[5];
s32 lbl_1_bss_378;

/* Draw a translucent debug box around the rain volume. */
void fn_1_60D4(M780RAIN *rain)
{
    f32 minX = rain->min.x;
    f32 maxX = rain->max.x;
    f32 minY = rain->min.y;
    f32 maxY = rain->max.y;
    f32 minZ = rain->min.z;
    f32 maxZ = rain->max.z;
    s32 idx[6][4] = {
        { 3, 2, 1, 0 }, { 0, 1, 5, 4 }, { 1, 2, 6, 5 }, { 2, 3, 7, 6 }, { 3, 0, 4, 7 }, { 4, 5, 6, 7 },
    };
    Vec corner[8];
    s32 i;
    s32 j;

    corner[0].x = minX;
    corner[0].y = minY;
    corner[0].z = minZ;
    corner[1].x = maxX;
    corner[1].y = minY;
    corner[1].z = minZ;
    corner[2].x = maxX;
    corner[2].y = minY;
    corner[2].z = maxZ;
    corner[3].x = minX;
    corner[3].y = minY;
    corner[3].z = maxZ;
    corner[4].x = minX;
    corner[4].y = maxY;
    corner[4].z = minZ;
    corner[5].x = maxX;
    corner[5].y = maxY;
    corner[5].z = minZ;
    corner[6].x = maxX;
    corner[6].y = maxY;
    corner[6].z = maxZ;
    corner[7].x = minX;
    corner[7].y = maxY;
    corner[7].z = maxZ;
    for (i = 0; i < 6; i++) {
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        for (j = 0; j < 4; j++) {
            f32 x;
            f32 y;
            f32 z;

            z = corner[idx[i][j]].z;
            y = corner[idx[i][j]].y;
            x = corner[idx[i][j]].x;
            GXPosition3f32(x, y, z);
            GXColor4u8(0, 0, 255, 32);
        }
    }
}

/* Respawn one raindrop at a random place inside the rain volume. */
void fn_1_6328(s16 id, M780PARTICLE *particle)
{
    f32 speed;
    Vec size;
    Vec center;
    f32 sy;
    f32 sz;
    f32 rx;
    f32 ry;
    f32 ry2;
    f32 rz;
    f32 rz2;

    speed = (1.0f / 60.0f) * lbl_1_bss_37C[id].fallSpeed;
    size.x = lbl_1_bss_37C[id].max.x - lbl_1_bss_37C[id].min.x;
    size.y = lbl_1_bss_37C[id].max.y - lbl_1_bss_37C[id].min.y;
    size.z = lbl_1_bss_37C[id].max.z - lbl_1_bss_37C[id].min.z;
    center.x = (lbl_1_bss_37C[id].max.x + lbl_1_bss_37C[id].min.x) / 2.0;
    center.y = (lbl_1_bss_37C[id].max.y + lbl_1_bss_37C[id].min.y) / 2.0;
    center.z = (lbl_1_bss_37C[id].max.z + lbl_1_bss_37C[id].min.z) / 2.0;
    rx = size.x * (frandf() - 0.5);
    particle->pos.x = center.x + rx;
    sy = size.y;
    ry = sy * (frandf() - 0.5);
    ry2 = ry;
    particle->pos.y = center.y + ry2;
    sz = size.z;
    rz = sz * (frandf() - 0.5);
    rz2 = rz;
    particle->pos.z = center.z + rz2;
    particle->vel.x = speed * lbl_1_bss_37C[id].driftX * frandf();
    particle->vel.y = -speed;
    particle->vel.z = speed * lbl_1_bss_37C[id].driftZ * frandf();
}

/* Is pos inside the rain volume. */
s32 fn_1_6674(s16 id, Vec *pos)
{
    s32 inside = 0;
    s32 inXY = 0;
    s32 inX = 0;

    if (lbl_1_bss_37C[id].min.x <= pos->x && pos->x <= lbl_1_bss_37C[id].max.x) {
        inX = 1;
    }
    if (inX) {
        s32 inY = 0;
        if (lbl_1_bss_37C[id].min.y <= pos->y && pos->y <= lbl_1_bss_37C[id].max.y) {
            inY = 1;
        }
        if (inY) {
            inXY = 1;
        }
    }
    if (inXY) {
        s32 inZ = 0;
        if (lbl_1_bss_37C[id].min.z <= pos->z && pos->z <= lbl_1_bss_37C[id].max.z) {
            inZ = 1;
        }
        if (inZ) {
            inside = 1;
        }
    }
    return inside;
}

/* Same respawn step. */
static inline void M780RainRespawn(s16 id, M780PARTICLE *particle)
{
    f32 speed;
    Vec size;
    Vec center;
    f32 rz2;
    f32 rz;
    f32 ry2;
    f32 ry;
    f32 rx2;
    f32 rx;
    f32 sz;
    f32 sy;
    f32 sx;

    speed = (1.0f / 60.0f) * lbl_1_bss_37C[id].fallSpeed;
    size.x = lbl_1_bss_37C[id].max.x - lbl_1_bss_37C[id].min.x;
    size.y = lbl_1_bss_37C[id].max.y - lbl_1_bss_37C[id].min.y;
    size.z = lbl_1_bss_37C[id].max.z - lbl_1_bss_37C[id].min.z;
    center.x = (lbl_1_bss_37C[id].max.x + lbl_1_bss_37C[id].min.x) / 2.0;
    center.y = (lbl_1_bss_37C[id].max.y + lbl_1_bss_37C[id].min.y) / 2.0;
    center.z = (lbl_1_bss_37C[id].max.z + lbl_1_bss_37C[id].min.z) / 2.0;
    sx = size.x;
    rx = sx * (frandf() - 0.5);
    rx2 = rx;
    particle->pos.x = center.x + rx2;
    sy = size.y;
    ry = sy * (frandf() - 0.5);
    ry2 = ry;
    particle->pos.y = center.y + ry2;
    sz = size.z;
    rz = sz * (frandf() - 0.5);
    rz2 = rz;
    particle->pos.z = center.z + rz2;
    particle->vel.x = speed * lbl_1_bss_37C[id].driftX * frandf();
    particle->vel.y = -speed;
    particle->vel.z = speed * lbl_1_bss_37C[id].driftZ * frandf();
}

static inline s32 M780RainInside(s16 id, Vec *pos)
{
    s32 inZ;
    s32 inY;
    s32 inX;
    s32 inXY;
    s32 inside;

    inside = 0;
    inXY = 0;
    inX = 0;

    if (lbl_1_bss_37C[id].min.x <= pos->x && pos->x <= lbl_1_bss_37C[id].max.x) {
        inX = 1;
    }
    if (inX) {
        inY = 0;
        if (lbl_1_bss_37C[id].min.y <= pos->y && pos->y <= lbl_1_bss_37C[id].max.y) {
            inY = 1;
        }
        if (inY) {
            inXY = 1;
        }
    }
    if (inXY) {
        inZ = 0;
        if (lbl_1_bss_37C[id].min.z <= pos->z && pos->z <= lbl_1_bss_37C[id].max.z) {
            inZ = 1;
        }
        if (inZ) {
            inside = 1;
        }
    }
    return inside;
}

/* Register a rain volume and spawn its raindrops. Returns the rain id, or -1 when full. */
s16 fn_1_67DC(M780RAIN param)
{
    s32 i;
    M780PARTICLE *particle;

    if (lbl_1_bss_378 == 5) {
        OSReport("RainEffect_Init error : raineffect_disp == M780_RAINEFFECT_DISP_MAX\n");
        return -1;
    }
    lbl_1_bss_37C[lbl_1_bss_378] = param;
    lbl_1_bss_37C[lbl_1_bss_378].particles
        = HuMemDirectMallocNum(HEAP_SYSTEM, lbl_1_bss_37C[lbl_1_bss_378].num * sizeof(M780PARTICLE), HU_MEMNUM_OVL);
    for (i = 0; i < lbl_1_bss_37C[lbl_1_bss_378].num; i++) {
        particle = &lbl_1_bss_37C[lbl_1_bss_378].particles[i];
        M780RainRespawn(lbl_1_bss_378, particle);
    }
    return lbl_1_bss_378++;
}

/* Advance every raindrop, respawning the ones that left the volume. */
void fn_1_6CF4(s16 id)
{
    s32 i;
    M780PARTICLE *particle;

    for (i = 0; i < lbl_1_bss_37C[id].num; i++) {
        PSVECAdd(&lbl_1_bss_37C[id].particles[i].pos, &lbl_1_bss_37C[id].particles[i].vel,
            &lbl_1_bss_37C[id].particles[i].pos);
        particle = &lbl_1_bss_37C[id].particles[i];
        if (!M780RainInside(id, &particle->pos)) {
            M780RainRespawn(id, &lbl_1_bss_37C[id].particles[i]);
        }
    }
}

/* Model hook: draw each raindrop as a line, with a ring splash where it reaches the floor. */
void fn_1_7274(HU3D_MODEL *model, Mtx *mtx)
{
    s32 i;
    s32 j;
    Vec prev;
    Vec pos;
    f32 x;
    f32 y;
    f32 z;
    f32 s1;
    f32 s2;

    for (i = 0; i < 5; i++) {
        GXLoadPosMtxImm(*mtx, GX_PNMTX0);
        GXSetNumTevStages(1);
        GXSetNumTexGens(0);
        GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
        GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSetLineWidth((1.0 / 6.0) * lbl_1_bss_37C[i].lineWidth, GX_TO_ZERO);
        for (j = 0; j < lbl_1_bss_37C[i].num; j++) {
            pos = lbl_1_bss_37C[i].particles[j].pos;
            prev = pos;
            PSVECAdd(&pos, &lbl_1_bss_37C[i].particles[j].vel, &pos);
            GXBegin(GX_LINES, GX_VTXFMT0, 2);
            GXPosition3f32(prev.x, prev.y, prev.z);
            GXColor4u8(255, 255, 255, 0);
            GXPosition3f32(pos.x, pos.y, pos.z);
            GXColor4u8(255, 255, 255, 127);
            if (lbl_1_bss_37C[i].splash != 0 && pos.y <= lbl_1_bss_37C[i].min.y) {
                x = (prev.x + pos.x) / 2.0f;
                y = 1.0 + lbl_1_bss_37C[i].min.y;
                z = (prev.z + pos.z) / 2.0f;
                s1 = 20.0f;
                s2 = 14.142136f;
                GXBegin(GX_LINESTRIP, GX_VTXFMT0, 8);
                /* 8-point ring; the zero offsets are written as double 0.0 (target frsp's the plain x/z) */
                GXPosition3f32(x + s1, y, z + 0.0);
                GXColor4u8(255, 255, 255, 128);
                GXPosition3f32(x + s2, y, z - s2);
                GXColor4u8(255, 255, 255, 128);
                GXPosition3f32(x + 0.0, y, z - s1);
                GXColor4u8(255, 255, 255, 128);
                GXPosition3f32(x - s2, y, z - s2);
                GXColor4u8(255, 255, 255, 128);
                GXPosition3f32(x - s1, y, z + 0.0);
                GXColor4u8(255, 255, 255, 128);
                GXPosition3f32(x - s2, y, z + s2);
                GXColor4u8(255, 255, 255, 128);
                GXPosition3f32(x + 0.0, y, z + s1);
                GXColor4u8(255, 255, 255, 128);
                GXPosition3f32(x + s2, y, z + s2);
                GXColor4u8(255, 255, 255, 128);
            }
        }
    }
}

s32 lbl_1_data_7CC[1] = { 0 };

HU3D_PARMAN_PARAM lbl_1_data_7D0[3] = {
    { 60, { 0, 0 }, 0.5f, 0.0f, 15.0f, { 0.0f, -0.05f, 0.0f }, 10.0f, 1.0f, 200.0f, 1.02f, 1,
        { { 64, 64, 64, 192 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
        { { 64, 64, 64, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } } },
    { 60, { 0, 0 }, 5.0f, 0.0f, 20.0f, { 0.0f, -0.5f, 0.0f }, 50.0f, 0.8f, 20.0f, 0.95f, 1,
        { { 128, 128, 128, 128 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
        { { 128, 128, 128, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } } },
    { 30, { 0, 0 }, 5.0f, 10.0f, 30.0f, { 0.0f, -0.3f, 0.0f }, 10.0f, 1.0f, 75.0f, 1.0f, 4,
        { { 255, 255, 255, 128 }, { 192, 192, 192, 128 }, { 128, 128, 128, 128 }, { 64, 64, 64, 128 } },
        { { 255, 255, 255, 0 }, { 192, 192, 192, 0 }, { 128, 128, 128, 0 }, { 64, 64, 64, 0 } } },
};

s16 fn_1_7910(s32 type)
{
    s16 id = 0;

    switch (type) {
        case 0:
            id = Hu3DParManCreate(
                HuSprAnimRead(HuDataSelHeapReadNum(0x9E002D, HU_MEMNUM_OVL, HEAP_DATA)), 300, &lbl_1_data_7D0[0]);
            break;
        case 1:
            id = Hu3DParManCreate(
                HuSprAnimRead(HuDataSelHeapReadNum(0x9E002F, HU_MEMNUM_OVL, HEAP_DATA)), 300, &lbl_1_data_7D0[1]);
            break;
        case 2:
            id = Hu3DParManCreate(
                HuSprAnimRead(HuDataSelHeapReadNum(0x9E002E, HU_MEMNUM_OVL, HEAP_DATA)), 300, &lbl_1_data_7D0[2]);
            break;
    }
    Hu3DParManAttrSet(id, 0x109);
    if (type == 2) {
        Hu3DParManAttrSet(id, 0x60);
    }
    Hu3DParticleBlendModeSet(Hu3DParManModelIDGet(id), 1);
    Hu3DParManRotSet(id, 90.0f, 0.0f, 0.0f);
    Hu3DParManLayerSet(id, 4);
    switch (type) {
        case 0:
            Hu3DParManVecSet(id, 0.0f, 1.0f, -6.0f);
            break;
        case 1:
            Hu3DParManVecSet(id, 0.0f, 1.0f, -1.0f);
            break;
        case 2:
            Hu3DParManVecSet(id, 0.0f, 1.0f, -6.0f);
            break;
    }
    return id;
}

void fn_1_7B18(s16 id, f32 x, f32 y, f32 z)
{
    Hu3DParManPosSet(id, x, y, z);
    Hu3DParManAttrReset(id, 1);
}

void fn_1_7B6C(s16 id)
{
    Hu3DParManAttrSet(id, 1);
}
