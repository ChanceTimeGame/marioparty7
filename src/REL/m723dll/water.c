/* m723: the water surface. */
#define MATH_CPLUSPLUS_INLINE /* sqrtf as the C++ files of the original have it */
#include "REL/m723dll.h"

extern M723VFUNC lbl_1_data_124[7];

void *fn_1_7B58(void *self)
{
    fn_1_3A0(&((M723OBJ3C *)self)->base, 0x6C, 0, 0);
    fn_1_54C(&((M723OBJ3C *)self)->hook, 2);
    ((M723OBJ3C *)self)->base.vtbl = lbl_1_data_124;
    ((M723OBJ3C *)self)->hook.vtbl = lbl_1_data_124 + 3;
    memset(&((M723OBJ3C *)self)->capture, 0, 0x138); /* through the end of the object */
    fn_1_7CB0(self);
    return self;
}

void *fn_1_7BD8(void *self, s16 del)
{
    s32 i;

    if (self) {
        ((M723OBJ3C *)self)->base.vtbl = lbl_1_data_124;
        ((M723OBJ3C *)self)->hook.vtbl = lbl_1_data_124 + 3;
        HuMemDirectFree(((M723OBJ3C *)self)->buf);
        for (i = 0; i < 5; i++) {
            if (((M723OBJ3C *)self)->anim[i]) {
                HuSprAnimKill(((M723OBJ3C *)self)->anim[i]);
            }
        }
        HuMemDirectFree(((M723OBJ3C *)self)->buf2);
        HuSprAnimKill(((M723OBJ3C *)self)->anim2);
        fn_1_5E4(&((M723OBJ3C *)self)->hook, 0);
        fn_1_458(&((M723OBJ3C *)self)->base, 0);
        if (del > 0) {
            fn_1_3AE4(self);
        }
    }
    return self;
}

M723DELEGATE lbl_1_data_100 = { 0, -1, fn_1_82CC };

static const u16 lbl_1_rodata_DA0[2] ATTRIBUTE_ALIGN(32) = { 0xACE7, 0x24E2 };

static const GXColor lbl_1_rodata_DA4 = { 8, 8, 8, 24 };

/* Effect object setup: texture matrices, the frame capture buffer and the water textures. */
void fn_1_7CB0(M723OBJ3C *self)
{
    PSMTXIdentity(self->mtx[0]);
    PSMTXIdentity(self->mtx[1]);
    PSMTXIdentity(self->mtx[2]);
    PSMTXIdentity(self->mtx[3]);
    self->buf = HuMemDirectMallocNum(HEAP_SYSTEM, GXGetTexBufferSize(320, 240, GX_TF_RGB565, GX_FALSE, 0), HU_MEMNUM_OVL);
    GXInitTexObj(&self->capture, self->buf, 320, 240, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE);
    fn_1_7DC4(self);
    self->anim2 = HuSprAnimRead(HuDataSelHeapReadNum(0x650032, HU_MEMNUM_OVL, HEAP_DATA));
    self->speedX = 420.0f;
    self->speedY = 420.0f;
    M723_SETSTATE(self, lbl_1_data_100);
}

/* Load the five water texture frames and pack them into one mipmapped texture. */
void fn_1_7DC4(M723OBJ3C *self)
{
    s32 sizes[6] = { 128, 64, 32, 16, 8, -1 };
    s32 files[5] = { 0x65002D, 0x65002E, 0x65002F, 0x650030, 0x650031 };
    s32 i;
    s32 j;
    u8 *dst;
    ANIMBMP *bmp;
    u32 size;
    s32 num = 5;

    for (i = 0; i < 5; i++) {
        self->anim[i] = HuSprAnimRead(HuDataSelHeapReadNum(files[i], HU_MEMNUM_OVL, HEAP_DATA));
    }
    size = GXGetTexBufferSize(128, 128, GX_TF_IA8, GX_TRUE, 5);
    self->buf2 = HuMemDirectMallocNum(HEAP_DATA, size, HU_MEMNUM_OVL);
    dst = self->buf2;
    for (j = 0; j < num; j++) {
        bmp = self->anim[j]->bmp;
        memcpy(dst, bmp->data, bmp->dataSize);
        dst += bmp->dataSize;
    }
    DCFlushRangeNoSync(self->buf2, size);
    GXInitTexObj(&self->blur, self->buf2, 128, 128, GX_TF_IA8, GX_REPEAT, GX_REPEAT, GX_TRUE);
    GXInitTexObjLOD(&self->blur, GX_LIN_MIP_LIN, GX_LINEAR, 0.0f, 7.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
}

/* Read the camera position and the scaled far plane. */
void fn_1_7F7C(Vec *volatile pos, f32 *far)
{
    Vec up;
    f32 fov;

    if (fn_1_44B8(0) == 1) {
        fn_1_445C(0);
    }
    Hu3DCameraPosGet(1, pos, &up, &up);
    Hu3DCameraPerspectiveGet(1, &fov, &fov, far);
    *far *= 1.8;
}

/* Follow the camera and scroll the water texture layers. */
void fn_1_8008(M723OBJ3C *self)
{
    Vec pos;
    f32 far;
    f32 scale;

    fn_1_7F7C(&pos, &far);
    PSMTXScale(self->mtx[0], far, 1.0f, far);
    PSMTXTransApply(self->mtx[0], self->mtx[0], pos.x, 0.0f, pos.z);
    self->scrollX += 1500.0f / self->speedX;
    self->scrollY += 1500.0f / self->speedY;
    scale = far / 1500.0f;
    PSMTXScale(self->mtx[1], scale, scale, 1.0f);
    PSMTXTransApply(self->mtx[1], self->mtx[1], (pos.x - 0.5f * self->scrollX) / 1500.0f,
                    (pos.z + 0.8f * self->scrollY) / 1500.0f, 0.0f);
    PSMTXScale(self->mtx[2], scale, scale, 1.0f);
    PSMTXTransApply(self->mtx[2], self->mtx[2], (pos.x + self->scrollX) / 1500.0f,
                    (pos.z + self->scrollY) / 1500.0f, 0.0f);
    PSMTXScale(self->mtx[3], scale, scale, 1.0f);
    PSMTXTransApply(self->mtx[3], self->mtx[3], pos.x / 1500.0f, pos.z / 1500.0f, 0.0f);
}

#pragma cplusplus on
/* Update: runs the per-frame delegate. */
extern "C" void fn_1_8284(M723OBJ3C *self)
{
    M723_RUNSTATE(self);
}
#pragma cplusplus reset

M723DELEGATE lbl_1_data_10C = { 0, -1, fn_1_8640 };

/* Default state: scroll the water; slow the second layer after the fade-in, switch state at the main phase. */
void fn_1_82CC(M723OBJ3C *self)
{
    s32 frame;

    fn_1_8008(self);
    switch (MgSeqModeGet()) {
        case 2:
            frame = MgSeqFrameNoGet();
            switch (self->step) {
                case 0:
                    if (frame >= 230) {
                        self->time = 0;
                        self->step++;
                    }
                    break;
                case 1:
                    self->time++;
                    self->speedY = fn_1_1D90(420.0f, 60.0f, self->time, 60);
                    if (self->time >= 60) {
                        self->step++;
                    }
                    break;
            }
            break;
        case 5:
            self->step = 0;
            M723_SETSTATE(self, lbl_1_data_10C);
            break;
    }
}

M723DELEGATE lbl_1_data_118 = { 0, -1, fn_1_8900 };

/* Main phase: keep scrolling until the phase ends. */
void fn_1_8640(M723OBJ3C *self)
{
    fn_1_8008(self);
    if (MgSeqModeGet() != 5) {
        M723_SETSTATE(self, lbl_1_data_118);
    }
}

/* After the main phase: restore the second layer speed once the game reports its result. */
void fn_1_8900(M723OBJ3C *self)
{
    switch (self->step) {
        case 0:
            if (M723GameFlag1E() == 1) {
                if (M723GameFlag1D() == 0) {
                    self->speedY = 420.0f;
                }
                self->step++;
            }
            break;
    }
    fn_1_8008(self);
}

/* Capture the frame into the capture texture and load it with the camera projection. */
void fn_1_8BF0(M723FX *fx, s32 volatile map, s32 volatile id, f32 (*volatile mtx)[4])
{
    Mtx proj;
    f32 fov;
    f32 nearFar;

    GXSetTexCopySrc(0, 0, 640, 480);
    GXSetTexCopyDst(320, 240, GX_TF_RGB565, GX_TRUE);
    GXCopyTex(fx->captureBuf, GX_FALSE);
    GXPixModeSync();
    GXLoadTexObj(&fx->capture, map);
    Hu3DCameraPerspectiveGet(1, &fov, &nearFar, &nearFar);
    C_MTXLightPerspective(proj, fov, 1.2f, 0.5f, -0.5f, 0.5f, 0.5f);
    PSMTXConcat(proj, mtx, proj);
    GXLoadTexMtxImm(proj, id, GX_MTX3x4);
}

void fn_1_8CE4(M723FX *fx, s32 volatile map, s32 volatile id)
{
    GXLoadTexObj(&fx->blur, map);
    GXLoadTexMtxImm(fx->mtx[2], id, GX_MTX2x4);
}

void fn_1_8D30(M723FX *fx, s32 volatile texMap, s32 volatile id)
{
    HuSprTexLoad(fx->anim, 0, (s16)texMap, 1, 1, 1);
    GXLoadTexMtxImm(fx->mtx[3], id, GX_MTX2x4);
}

void fn_1_8D90(s32 unused, GXIndTexStageID stage, GXTexMapID map, GXTexCoordID coord)
{
    GXSetIndTexOrder(stage, coord, map);
    GXSetIndTexCoordScale(stage, GX_ITS_1, GX_ITS_1);
}

static const f32 lbl_1_rodata_E04[3][2][3] = {
    { { 0.03f, 0.0f, 0.0f }, { 0.0f, 0.03f, 0.0f } },
    { { 0.04f, 0.0f, 0.0f }, { 0.0f, 0.04f, 0.0f } },
    { { 0.05f, 0.0f, 0.0f }, { 0.0f, 0.05f, 0.0f } },
};

/* Water draw hook: set up the TEV stages and draw the animated surface. */
void fn_1_8DE0(M723FX *fx, f32 (*volatile view)[4])
{
    Mtx mtx;

    PSMTXConcat(view, fx->mtx[0], mtx);
    GXLoadPosMtxImm(mtx, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
    fn_1_8BF0(fx, GX_TEXMAP0, 30, mtx);
    GXLoadTexObj(&fx->blur, GX_TEXMAP1);
    GXLoadTexMtxImm(fx->mtx[2], 33, GX_MTX2x4);
    HuSprTexLoad(fx->anim, 0, 2, 1, 1, 1);
    GXLoadTexMtxImm(fx->mtx[3], 36, GX_MTX2x4);
    GXLoadTexMtxImm(fx->mtx[1], 39, GX_MTX2x4);
    GXSetNumTexGens(4);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_POS, 30, GX_FALSE, 125);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, 39, GX_FALSE, 125);
    GXSetTexCoordGen2(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_TEX0, 33, GX_FALSE, 125);
    GXSetTexCoordGen2(GX_TEXCOORD3, GX_TG_MTX2x4, GX_TG_TEX0, 36, GX_FALSE, 125);
    GXSetIndTexMtx(GX_ITM_0, (f32 (*)[3])lbl_1_rodata_E04[0], 0);
    GXSetIndTexMtx(GX_ITM_1, (f32 (*)[3])lbl_1_rodata_E04[1], 0);
    GXSetIndTexMtx(GX_ITM_2, (f32 (*)[3])lbl_1_rodata_E04[2], 0);
    GXSetNumIndStages(2);
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD2, GX_TEXMAP1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetIndTexOrder(GX_INDTEXSTAGE1, GX_TEXCOORD3, GX_TEXMAP2);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE1, GX_ITS_1, GX_ITS_1);
    GXSetTevKColor(GX_KCOLOR0, lbl_1_rodata_DA4);
    GXSetNumTevStages(4);
    GXSetTevIndWarp(GX_TEVSTAGE0, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_0);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevIndWarp(GX_TEVSTAGE1, GX_INDTEXSTAGE1, GX_TRUE, GX_FALSE, GX_ITM_1);
    GXSetTevKColorSel(GX_TEVSTAGE1, GX_TEV_KCSEL_K0);
    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_KONST, GX_CC_TEXA, GX_CC_CPREV);
    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevOrder(GX_TEVSTAGE2, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE2, GX_CC_CPREV, GX_CC_RASC, GX_CC_RASA, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevIndWarp(GX_TEVSTAGE3, GX_INDTEXSTAGE1, GX_TRUE, GX_FALSE, GX_ITM_2);
    GXSetTevKColorSel(GX_TEVSTAGE3, GX_TEV_KCSEL_K0_A);
    GXSetTevOrder(GX_TEVSTAGE3, GX_TEXCOORD2, GX_TEXMAP1, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE3, GX_CC_ZERO, GX_CC_KONST, GX_CC_TEXC, GX_CC_CPREV);
    GXSetTevColorOp(GX_TEVSTAGE3, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp(GX_TEVSTAGE3, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetCullMode(GX_CULL_BACK);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetZCompLoc(GX_TRUE);
    GXSetZMode(GX_TRUE, GX_LESS, GX_TRUE);
    GXSetAlphaCompare(GX_ALWAYS, 255, GX_AOP_OR, GX_ALWAYS, 255);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_NOOP);
    fn_1_9390((M711FX *)fx);
    GXSetTevDirect(GX_TEVSTAGE0);
    GXSetTevDirect(GX_TEVSTAGE1);
    GXSetTevDirect(GX_TEVSTAGE2);
    GXSetTevDirect(GX_TEVSTAGE3);
    GXSetNumIndStages(0);
}

static const GXVtxDescList lbl_1_rodata_E4C[4] = {
    { GX_VA_POS, GX_INDEX8 },
    { GX_VA_CLR0, GX_INDEX8 },
    { GX_VA_TEX0, GX_INDEX8 },
    { GX_VA_NULL, GX_NONE },
};

static const GXVtxAttrFmtList lbl_1_rodata_E6C[5] = {
    { GX_VA_POS, GX_POS_XYZ, GX_S16, 14 },
    { GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA4, 0 },
    { GX_VA_TEX0, GX_TEX_ST, GX_S16, 14 },
    { GX_VA_NULL },
};

/* Water disc: positions, texture coordinates and display list. */
static const s16 lbl_1_rodata_EC0[31][3] ATTRIBUTE_ALIGN(32) = {
    { 0, 0, 0 }, { 0, 0, 8192 }, { -1761, 0, 8000 }, { -3439, 0, 7434 }, { -4957, 0, 6521 },
    { -6243, 0, 5303 }, { -7237, 0, 3837 }, { -7893, 0, 2191 }, { -8179, 0, 443 }, { -8084, 0, -1325 },
    { -7610, 0, -3032 }, { -6780, 0, -4597 }, { -5633, 0, -5947 }, { -4223, 0, -7019 }, { -2615, 0, -7763 },
    { -885, 0, -8143 }, { 885, 0, -8143 }, { 2615, 0, -7763 }, { 4223, 0, -7019 }, { 5633, 0, -5947 },
    { 6780, 0, -4597 }, { 7610, 0, -3032 }, { 8084, 0, -1325 }, { 8179, 0, 443 }, { 7893, 0, 2191 },
    { 7237, 0, 3837 }, { 6243, 0, 5303 }, { 4957, 0, 6521 }, { 3439, 0, 7434 }, { 1761, 0, 8000 },
    { 0, 0, 0 },
};

static const s16 lbl_1_rodata_F80[31][2] ATTRIBUTE_ALIGN(32) = {
    { 8192, 8192 }, { 8192, 16384 }, { 6430, 16192 }, { 4752, 15626 }, { 3234, 14713 }, { 1948, 13495 }, { 954, 12029 }, { 298, 10383 },
    { 12, 8635 }, { 107, 6866 }, { 581, 5159 }, { 1411, 3594 }, { 2558, 2244 }, { 3968, 1172 }, { 5576, 428 }, { 7306, 48 },
    { 9077, 48 }, { 10807, 428 }, { 12415, 1172 }, { 13825, 2244 }, { 14972, 3594 }, { 15802, 5159 }, { 16276, 6866 }, { 16371, 8635 },
    { 16085, 10383 }, { 15429, 12029 }, { 14435, 13495 }, { 13149, 14713 }, { 11631, 15626 }, { 9953, 16192 }, { 0, 0 },
};

static const u8 lbl_1_rodata_1000[0x60] ATTRIBUTE_ALIGN(32) = {
    0xA0, 0x00, 0x1F, /* triangle fan, 31 vertices: position, color, texture coordinate */
    0, 1, 0, 1, 0, 1, 2, 0, 2, 3, 0, 3, 4, 0, 4, 5, 0, 5, 6, 0, 6, 7, 0, 7,
    8, 0, 8, 9, 0, 9, 10, 0, 10, 11, 0, 11, 12, 0, 12, 13, 0, 13, 14, 0, 14, 15, 0, 15,
    16, 0, 16, 17, 0, 17, 18, 0, 18, 19, 0, 19, 20, 0, 20, 21, 0, 21, 22, 0, 22, 23, 0, 23,
    24, 0, 24, 25, 0, 25, 26, 0, 26, 27, 0, 27, 28, 0, 28, 29, 0, 29, 1, 0, 1,
};

void fn_1_9390(M711FX *fx)
{
    GXClearVtxDesc();
    GXSetVtxDescv((GXVtxDescList *)lbl_1_rodata_E4C);
    GXSetVtxAttrFmtv(GX_VTXFMT0, (GXVtxAttrFmtList *)lbl_1_rodata_E6C);
    GXSetArray(GX_VA_POS, (void *)lbl_1_rodata_EC0, 6);
    GXSetArray(GX_VA_CLR0, (void *)lbl_1_rodata_DA0, 2);
    GXSetArray(GX_VA_TEX0, (void *)lbl_1_rodata_F80, 4);
    GXCallDisplayList((void *)lbl_1_rodata_1000, 0x60);
}

/* Thunk for the second base class at +0x10 of the effect object. */
asm void fn_1_9418(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_8DE0
}

M723VFUNC lbl_1_data_124[7] = { NULL, NULL, (M723VFUNC)fn_1_8284, NULL, NULL, (M723VFUNC)fn_1_9418, (M723VFUNC)fn_1_8DE0 };
