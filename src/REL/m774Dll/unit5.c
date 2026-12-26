#define MATH_CPLUSPLUS_INLINE
#include "REL/m774dll.h"

HUPROCESS *lbl_1_bss_15FC;
OMOBJ *lbl_1_bss_15F8;

u8 lbl_1_data_10D8[8] = {
    0xC0, 0xC0, 0xC0, 0x60, 0x00, 0x00, 0x00, 0x00,
};

#pragma auto_inline off

/* Effect manager: creates the particle models, hooks and work. */
void fn_1_D100(HUPROCESS *objman)
{
    OMOBJ *obj;
    M774FXWORK *work;

    lbl_1_bss_15FC = objman;
    obj = omAddObjEx(lbl_1_bss_15FC, 0x10, 7, 0, -1, fn_1_D1C4);
    lbl_1_bss_15F8 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M774FXWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M774FXWORK));
    fn_1_D1FC(obj);
    fn_1_D4B0(obj);
    fn_1_D720(obj);
    fn_1_DBBC(obj);
}

void fn_1_D1C0(OMOBJ *obj)
{
}

void fn_1_D1C4(OMOBJ *obj)
{
    fn_1_D79C(obj);
    fn_1_DC80(obj);
}

/* Creates one particle model per camera (dust trail). */
void fn_1_D1FC(OMOBJ *obj)
{
    s32 i;
    s32 model;
    ANIMDATA *anim;
    M774PTCLSET *set;
    M774PTCL *p;
    s32 j;
    u32 camMask;

    for (i = 0; i < 2; i++) {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(0x98001D, 0x10000000, 2));
        model = Hu3DParticleCreate(anim, 0x50);
        obj->mdlId[i] = model;
        set = Hu3DData[model].hookData;
        Hu3DParticleBlendModeSet(model, 0);
        Hu3DParticleHookSet(model, (HU3D_PARTICLE_HOOK)fn_1_D334);
        camMask = fn_1_1774(i);
        Hu3DModelCameraSet(model, camMask);
        Hu3DModelLayerSet(model, 6);
        Hu3DModelPosSet(model, 0.0f, 0.0f, 0.0f);
        p = set->data;
        for (j = 0; j < set->count; j++, p++) {
            p->state = -1;
            p->scale = 0.0f;
        }
    }
}

/* Dust particle update hook. */
void fn_1_D334(void *model, M774PTCLSET *set)
{
    M774PTCL *p = set->data;
    s32 alpha;
    s32 i;

    for (i = 0; i < set->count; i++, p++) {
        switch (p->state) {
            case 0:
                p->state++;
                p->color.r = 0xFF;
                p->color.g = 0xFF;
                p->color.b = 0xFF;
                p->color.a = 0x80;
                p->scale = 30.0 + 10.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
            case 1:
                PSVECAdd(&p->pos, &p->vel, &p->pos);
                PSVECScale(&p->vel, &p->vel, 0.99f);
                alpha = p->color.a;
                alpha -= 8;
                if (alpha < 0) {
                    alpha = 0;
                    p->scale = 0.0f;
                    p->state = -1;
                }
                p->color.a = alpha;
                break;
        }
    }
    DCStoreRangeNoSync(set->data, set->count * sizeof(M774PTCL));
    PPCSync();
}

/* Creates the smoke particle model. */
void fn_1_D4B0(OMOBJ *obj)
{
    ANIMDATA *anim;
    M774PTCLSET *set;
    M774PTCL *p;
    s32 model;
    s32 j;
    M774FXWORK *work = obj->data;

    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x98001F, 0x10000000, 2));
    model = Hu3DParticleCreate(anim, 0x50);
    obj->mdlId[2] = model;
    set = Hu3DData[model].hookData;
    Hu3DParticleBlendModeSet(model, 0);
    Hu3DParticleHookSet(model, (HU3D_PARTICLE_HOOK)fn_1_D5C0);
    Hu3DModelLayerSet(model, 6);
    Hu3DModelPosSet(model, 0.0f, 0.0f, 0.0f);
    p = set->data;
    for (j = 0; j < set->count; j++, p++) {
        p->state = -1;
        p->scale = 0.0f;
    }
}

/* Smoke particle update hook. */
void fn_1_D5C0(void *model, M774PTCLSET *set)
{
    OMOBJ *obj = lbl_1_bss_15F8;
    M774FXWORK *work = obj->data;
    M774PTCL *p = set->data;
    s32 i;

    for (i = 0; i < set->count; i++, p++) {
        if (p->state == 0) {
            p->scale += 4.0f;
            p->color.a -= 2;
            if (p->color.a < 5) {
                p->state = -1;
                p->scale = 0.0f;
            } else {
                p->pos.x += p->vel.x;
                p->pos.y += p->vel.y;
                p->pos.z += p->vel.z;
                p->vel.x *= 0.9;
                p->vel.y -= 0.2;
                p->vel.z *= 0.9;
            }
        }
    }
    DCStoreRangeNoSync(set->data, set->count * sizeof(M774PTCL));
}

/* Creates the haze hook model and loads its sprite. */
void fn_1_D720(OMOBJ *obj)
{
    M774FXWORK *work = obj->data;
    s32 model;

    model = Hu3DHookFuncCreate((HU3D_MODEL_HOOK)fn_1_D82C);
    obj->mdlId[3] = model;
    Hu3DModelLayerSet(model, 1);
    work->anim = HuSprAnimRead(HuDataSelHeapReadNum(0x98001E, 0x10000000, 2));
}

/* Fades and rises the fx particles. */
void fn_1_D79C(OMOBJ *obj)
{
    M774FXWORK *work = obj->data;
    M774FXPTCL *p;
    GXColor *c;
    s32 i;
    s32 alpha;

    for (i = 0; i < 0x50; i++) {
        p = &work->ptcl[i];
        if (p->active != 0) {
            p->scale += p->growth;
            c = &p->color;
            alpha = c->a - 2;
            c->a = alpha;
            if (alpha <= 0) {
                p->active = 0;
            }
        }
    }
}

/* Model hook: draws every active ground quad (textured, alpha blended, no culling). */
void fn_1_D82C(void *model, s32 arg)
{
    OMOBJ *obj = lbl_1_bss_15F8;
    M774FXWORK *work = obj->data;
    M774FXPTCL *p;
    s32 i;
    u32 color;
    f32 half;
    f32 x;
    f32 y;
    f32 z;

    GXLoadPosMtxImm((f32 (*)[4])arg, 0);
    HuSprTexLoad(work->anim, 0, 0, 0, 0, 1);
    GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(1, GX_LESS, 0);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_LEQUAL, 255);
    GXSetNumChans(1);
    GXSetNumTexGens(1);
    GXSetNumTevStages(1);
    GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetChanCtrl(GX_COLOR0A0, 0, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_TEX_ST, GX_RGBA6, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_TEX_ST, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_RGBA6, 0);
    for (i = 0; i < 0x50; i++) {
        p = &work->ptcl[i];
        if (p->active != 0) {
            color = *(u32 *)&p->color;
            half = p->size * p->scale;
            x = p->pos.x;
            y = p->pos.y;
            z = p->pos.z;
            GXBegin(GX_QUADS, GX_VTXFMT0, 4);
            GXWGFifo.f32 = x - half;
            GXWGFifo.f32 = y;
            GXWGFifo.f32 = z - half;
            GXWGFifo.u32 = color;
            GXWGFifo.f32 = 0.0f;
            GXWGFifo.f32 = 0.0f;
            GXWGFifo.f32 = x + half;
            GXWGFifo.f32 = y;
            GXWGFifo.f32 = z - half;
            GXWGFifo.u32 = color;
            GXWGFifo.f32 = 1.0f;
            GXWGFifo.f32 = 0.0f;
            GXWGFifo.f32 = x + half;
            GXWGFifo.f32 = y;
            GXWGFifo.f32 = z + half;
            GXWGFifo.u32 = color;
            GXWGFifo.f32 = 1.0f;
            GXWGFifo.f32 = 1.0f;
            GXWGFifo.f32 = x - half;
            GXWGFifo.f32 = y;
            GXWGFifo.f32 = z + half;
            GXWGFifo.u32 = color;
            GXWGFifo.f32 = 0.0f;
            GXWGFifo.f32 = 1.0f;
        }
    }
}

/* Haze defaults (unused by the code, which writes the values as literals): water plane height,
 * screen copy texture format and size, texture scroll scale. */
typedef struct M774HazeDef_s {
    /* 0x00 */ f64 planeY;
    /* 0x08 */ s32 texFmt;
    /* 0x0C */ u16 texW;
    /* 0x0E */ u16 texH;
    /* 0x10 */ f32 scale;
    /* 0x14 */ u32 reserved[7];
} M774HAZEDEF; /* size 0x30 */

const M774HAZEDEF lbl_1_rodata_BF0 = { -420.0, GX_TF_RGB565, 320, 240, 600.0f };

const u8 lbl_1_rodata_C20[] = {
    0x00, 0x00, 0x00, 0x00,
};
const GXColor lbl_1_rodata_C24 = {
    0x02, 0x02, 0x02, 0x0E,
};

/* Lowest set bit index of a camera mask. */
#pragma auto_inline on
s32 fn_1_DB78(u32 mask)
{
    s32 i;

    for (i = 0; i < 16; i++, mask >>= 1) {
        if (mask & 1) {
            return i;
        }
    }
    return 0;
}
#pragma auto_inline off

/* Creates the screen copy and per camera hook models. */
void fn_1_DBBC(OMOBJ *obj)
{
    M774FXWORK *work = obj->data;
    M774FXTEX *tex = &work->tex;
    s32 model;
    s32 i;

    model = Hu3DHookFuncCreate((HU3D_MODEL_HOOK)fn_1_DCF8);
    obj->mdlId[4] = model;
    Hu3DModelLayerSet(model, 2);
    for (i = 0; i < 2; i++) {
        model = Hu3DHookFuncCreate((HU3D_MODEL_HOOK)fn_1_DD28);
        obj->mdlId[i + 5] = model;
        Hu3DModelLayerSet(model, 5);
        Hu3DModelCameraSet(model, fn_1_1774(i));
    }
    fn_1_DD58(obj, tex);
    work->enable = 1;
}

/* Draws the haze for each camera when enabled. */
void fn_1_DC80(OMOBJ *obj)
{
    M774FXWORK *work = obj->data;
    M774FXTEX *tex = &work->tex;
    s32 i;

    if (work->enable != 0) {
        for (i = 0; i < 2; i++) {
            fn_1_DF10(fn_1_1774(i), tex);
        }
    }
}

void fn_1_DCF8(void *model, s32 arg)
{
    fn_1_E55C(model, arg);
}

void fn_1_DD28(void *model, s32 arg)
{
    fn_1_E5DC(model, arg);
}

/* Creates the water texture buffer and its two sprite textures, and resets the per camera matrices. */
void fn_1_DD58(OMOBJ *obj, M774FXTEX *tex)
{
    u32 size;
    s32 i;
    M774GXCAM *cam;

    if (tex->img != NULL) {
        return;
    }
    size = GXGetTexBufferSize(320, 240, 4, 0, 0);
    tex->img = HuMemDirectMallocNum(HEAP_SYSTEM, size, HU_MEMNUM_OVL);
    tex->texA = HuSprAnimRead(HuDataSelHeapReadNum(0x980020, HU_MEMNUM_OVL, HEAP_DATA));
    tex->texB = HuSprAnimRead(HuDataSelHeapReadNum(0x980021, HU_MEMNUM_OVL, HEAP_DATA));
    for (i = 0; i < 2; i++) {
        cam = &tex->cam[i];
        cam->scrollX = 0.0f;
        cam->scrollZ = 0.0f;
        PSMTXIdentity(cam->mtxScale);
        PSMTXIdentity(cam->mtxNoise);
        PSMTXIdentity(cam->mtxA);
        PSMTXIdentity(cam->mtxB);
    }
    GXInitTexObj(&tex->obj, tex->img, 320, 240, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, 0);
}

/* Camera position and the far plane scaled for the effect texture. */
void fn_1_DE94(s32 cam, Vec *position, f32 *farPlane)
{
    Vec scratchPos;
    f32 scratchPersp;

    Hu3DCameraPosGet(cam, position, &scratchPos, &scratchPos);
    Hu3DCameraPerspectiveGet(cam, &scratchPersp, &scratchPersp, farPlane);
    *farPlane *= 0.4;
}

/* Per frame update of the water texture matrices for a camera: scale and scroll with the camera position. */
void fn_1_DF10(u32 mask, M774FXTEX *tex)
{
    M774GXCAM *cam = &tex->cam[fn_1_DB78(mask)];
    Vec eye;
    Vec up;
    f32 far;
    f32 ignored;
    f32 scale;

    Hu3DCameraPosGet(mask, &eye, &up, &up);
    Hu3DCameraPerspectiveGet(mask, &ignored, &ignored, &far);
    far *= 0.4;
    PSMTXScale(cam->mtxScale, far, 1.0f, far);
    PSMTXTransApply(cam->mtxScale, cam->mtxScale, eye.x, -420.0f, eye.z);
    cam->scrollX = cam->scrollX - 3.3333333333333335;
    cam->scrollZ = cam->scrollZ - 0.5;
    scale = far / 600.0f;
    PSMTXScale(cam->mtxNoise, scale, scale, 1.0f);
    PSMTXTransApply(cam->mtxNoise, cam->mtxNoise, (eye.x - 0.5 * cam->scrollX) / 600.0, (eye.z + 0.8 * cam->scrollZ) / 600.0, 0.0f);
    PSMTXScale(cam->mtxA, scale, scale, 1.0f);
    PSMTXTransApply(cam->mtxA, cam->mtxA, (eye.x + cam->scrollX) / 600.0f, (eye.z + cam->scrollZ) / 600.0f, 0.0f);
    PSMTXScale(cam->mtxB, scale, scale, 1.0f);
    PSMTXTransApply(cam->mtxB, cam->mtxB, eye.x / 600.0f, eye.z / 600.0f, 0.0f);
}

/* Copies the framebuffer into the screen texture. */
#pragma auto_inline on
void fn_1_E1C0(M774FXTEX *tex)
{
    GXSetTexCopySrc(0, 0, 0x280, 0x1E0);
    GXSetTexCopyDst(0x140, 0xF0, GX_TF_RGB565, GX_TRUE);
    GXCopyTex(tex->img, GX_FALSE);
    GXPixModeSync();
}
#pragma auto_inline off
/* Loads a screen copy texture and a projective texture matrix mapping the camera's viewport columns onto it. */
void fn_1_E220(u32 mask, GXTexObj *texObj, GXTexMapID texMap, u32 mtxId, Mtx base)
{
    M774CAM *cam;
    Mtx m;
    f32 left;
    f32 width;
    f32 x0;
    f32 x1;
    f32 scaleS;
    f32 transS;

    cam = fn_1_30BC(mask);
    left = cam->viewport[0];
    width = cam->viewport[2] - 2.5;
    if (mask == 2) {
        left += 2.5;
    }
    GXLoadTexObj(texObj, texMap);
    x0 = left / 640.0;
    x1 = (left + width) / 640.0;
    scaleS = (x1 - x0) / 2.0;
    transS = (x0 + x1) / 2.0;
    C_MTXLightPerspective(m, cam->fov, cam->aspect, scaleS, -0.5f, transS, 0.5f);
    PSMTXConcat(m, base, m);
    GXLoadTexMtxImm(m, mtxId, GX_MTX3x4);
}

/* Loads texture A and its matrix for the camera in mask. */
#pragma auto_inline on
const f32 lbl_1_rodata_C78[3][2][3] = {
    0.01f, 0.0f, 0.0f, 0.0f, 0.01f, 0.0f, 0.02f, 0.0f,
    0.0f, 0.0f, 0.02f, 0.0f, 0.03f, 0.0f, 0.0f, 0.0f,
    0.03f, 0.0f,
};
const GXVtxDescList lbl_1_rodata_CC0[] = {
    0x00000009, 0x00000002, 0x0000000B, 0x00000002, 0x0000000D, 0x00000002, 0x000000FF, 0x00000000,
};
const GXVtxAttrFmtList lbl_1_rodata_CE0[] = {
    0x00000009, 0x00000001, 0x00000003, 0x0E, 0x0000000B, 0x00000001, 0x00000003, 0x00,
    0x0000000D, 0x00000001, 0x00000003, 0x0E, 0x000000FF, 0x00000000, 0x00000000, 0x00,
};
const u8 lbl_1_rodata_D20[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x20, 0x00, 0xF9, 0x1F, 0x00, 0x00,
    0x1F, 0x40, 0xF2, 0x91, 0x00, 0x00, 0x1D, 0x0A,
    0xEC, 0xA3, 0x00, 0x00, 0x19, 0x79, 0xE7, 0x9D,
    0x00, 0x00, 0x14, 0xB7, 0xE3, 0xBB, 0x00, 0x00,
    0x0E, 0xFD, 0xE1, 0x2B, 0x00, 0x00, 0x08, 0x8F,
    0xE0, 0x0D, 0x00, 0x00, 0x01, 0xBB, 0xE0, 0x6C,
    0x00, 0x00, 0xFA, 0xD3, 0xE2, 0x46, 0x00, 0x00,
    0xF4, 0x28, 0xE5, 0x84, 0x00, 0x00, 0xEE, 0x0B,
    0xE9, 0xFF, 0x00, 0x00, 0xE8, 0xC5, 0xEF, 0x81,
    0x00, 0x00, 0xE4, 0x95, 0xF5, 0xC9, 0x00, 0x00,
    0xE1, 0xAD, 0xFC, 0x8B, 0x00, 0x00, 0xE0, 0x31,
    0x03, 0x75, 0x00, 0x00, 0xE0, 0x31, 0x0A, 0x37,
    0x00, 0x00, 0xE1, 0xAD, 0x10, 0x7F, 0x00, 0x00,
    0xE4, 0x95, 0x16, 0x01, 0x00, 0x00, 0xE8, 0xC5,
    0x1A, 0x7C, 0x00, 0x00, 0xEE, 0x0B, 0x1D, 0xBA,
    0x00, 0x00, 0xF4, 0x28, 0x1F, 0x94, 0x00, 0x00,
    0xFA, 0xD3, 0x1F, 0xF3, 0x00, 0x00, 0x01, 0xBB,
    0x1E, 0xD5, 0x00, 0x00, 0x08, 0x8F, 0x1C, 0x45,
    0x00, 0x00, 0x0E, 0xFD, 0x18, 0x63, 0x00, 0x00,
    0x14, 0xB7, 0x13, 0x5D, 0x00, 0x00, 0x19, 0x79,
    0x0D, 0x6F, 0x00, 0x00, 0x1D, 0x0A, 0x06, 0xE1,
    0x00, 0x00, 0x1F, 0x40, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
const u8 lbl_1_rodata_DE0[] = {
    0x20, 0x00, 0x20, 0x00, 0x20, 0x00, 0x40, 0x00,
    0x19, 0x1E, 0x3F, 0x40, 0x12, 0x90, 0x3D, 0x0A,
    0x0C, 0xA2, 0x39, 0x79, 0x07, 0x9C, 0x34, 0xB7,
    0x03, 0xBA, 0x2E, 0xFD, 0x01, 0x2A, 0x28, 0x8F,
    0x00, 0x0C, 0x21, 0xBB, 0x00, 0x6B, 0x1A, 0xD2,
    0x02, 0x45, 0x14, 0x27, 0x05, 0x83, 0x0E, 0x0A,
    0x09, 0xFE, 0x08, 0xC4, 0x0F, 0x80, 0x04, 0x94,
    0x15, 0xC8, 0x01, 0xAC, 0x1C, 0x8A, 0x00, 0x30,
    0x23, 0x75, 0x00, 0x30, 0x2A, 0x37, 0x01, 0xAC,
    0x30, 0x7F, 0x04, 0x94, 0x36, 0x01, 0x08, 0xC4,
    0x3A, 0x7C, 0x0E, 0x0A, 0x3D, 0xBA, 0x14, 0x27,
    0x3F, 0x94, 0x1A, 0xD2, 0x3F, 0xF3, 0x21, 0xBB,
    0x3E, 0xD5, 0x28, 0x8F, 0x3C, 0x45, 0x2E, 0xFD,
    0x38, 0x63, 0x34, 0xB7, 0x33, 0x5D, 0x39, 0x79,
    0x2D, 0x6F, 0x3D, 0x0A, 0x26, 0xE1, 0x3F, 0x40,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
const u8 lbl_1_rodata_E60[] = {
    0xA0, 0x00, 0x1F, 0x00, 0x01, 0x00, 0x01, 0x00,
    0x01, 0x02, 0x00, 0x02, 0x03, 0x00, 0x03, 0x04,
    0x00, 0x04, 0x05, 0x00, 0x05, 0x06, 0x00, 0x06,
    0x07, 0x00, 0x07, 0x08, 0x00, 0x08, 0x09, 0x00,
    0x09, 0x0A, 0x00, 0x0A, 0x0B, 0x00, 0x0B, 0x0C,
    0x00, 0x0C, 0x0D, 0x00, 0x0D, 0x0E, 0x00, 0x0E,
    0x0F, 0x00, 0x0F, 0x10, 0x00, 0x10, 0x11, 0x00,
    0x11, 0x12, 0x00, 0x12, 0x13, 0x00, 0x13, 0x14,
    0x00, 0x14, 0x15, 0x00, 0x15, 0x16, 0x00, 0x16,
    0x17, 0x00, 0x17, 0x18, 0x00, 0x18, 0x19, 0x00,
    0x19, 0x1A, 0x00, 0x1A, 0x1B, 0x00, 0x1B, 0x1C,
    0x00, 0x1C, 0x1D, 0x00, 0x1D, 0x01, 0x00, 0x01,
};

void fn_1_E3BC(u32 mask, M774FXTEX *tex, s32 texMap, u32 mtxId)
{
    M774GXCAM *cam;

    cam = &tex->cam[fn_1_DB78(mask)];
    HuSprTexLoad(tex->texA, 0, texMap, 1, 1, 1);
    GXLoadTexMtxImm(cam->mtxA, mtxId, GX_MTX2x4);
}
#pragma auto_inline off

/* Loads texture B and its matrix for the camera in mask. */
#pragma auto_inline on
void fn_1_E464(u32 mask, M774FXTEX *tex, s32 texMap, u32 mtxId)
{
    M774GXCAM *cam;

    cam = &tex->cam[fn_1_DB78(mask)];
    HuSprTexLoad(tex->texB, 0, texMap, 1, 1, 1);
    GXLoadTexMtxImm(cam->mtxB, mtxId, GX_MTX2x4);
}
#pragma auto_inline off

/* Sets up an indirect texture stage. */
void fn_1_E50C(GXIndTexStageID stage, GXTexMapID map, GXTexCoordID coord)
{
    GXSetIndTexOrder(stage, coord, map);
    GXSetIndTexCoordScale(stage, GX_ITS_1, GX_ITS_1);
}

/* Copies the framebuffer into the haze texture. */
void fn_1_E55C(void *model, s32 arg)
{
    OMOBJ *obj = lbl_1_bss_15F8;
    M774FXWORK *work = obj->data;
    M774FXTEX *tex = &work->tex;

    fn_1_E1C0(tex);
}
/* Model hook of the water haze: draws the disc mesh with two indirect texture warps over the screen copy.
 * The camera is chosen by the model's camera mask (u16 at 0x22), arg is the model matrix. */
void fn_1_E5DC(void *model, s32 arg)
{
    void fn_1_ED28();
    OMOBJ *obj = lbl_1_bss_15F8;
    M774FXWORK *work = obj->data;
    M774FXTEX *tex = &work->tex;
    u32 mask = *(u16 *)((u8 *)model + 0x22);
    M774GXCAM *cam;
    M774CAM *view;
    Mtx posMtx;
    Mtx projMtx;
    f32 left;
    f32 x1;
    f32 x0;
    f32 transS;
    f32 scaleS;
    f32 width;

    cam = &tex->cam[fn_1_DB78(mask)];
    PSMTXConcat((f32 (*)[4])arg, cam->mtxScale, posMtx);
    GXLoadPosMtxImm(posMtx, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, 0, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
    view = fn_1_30BC(mask);
    left = view->viewport[0];
    width = view->viewport[2] - 2.5;
    if (mask == 2) {
        left += 2.5;
    }
    GXLoadTexObj(&tex->obj, GX_TEXMAP0);
    x0 = left / 640.0;
    x1 = (left + width) / 640.0;
    scaleS = (x1 - x0) / 2.0;
    transS = (x0 + x1) / 2.0;
    C_MTXLightPerspective(projMtx, view->fov, view->aspect, scaleS, -0.5f, transS, 0.5f);
    PSMTXConcat(projMtx, posMtx, projMtx);
    GXLoadTexMtxImm(projMtx, GX_TEXMTX0, GX_MTX3x4);

    fn_1_E3BC(mask, tex, GX_TEXMAP1, GX_TEXMTX1);

    fn_1_E464(mask, tex, GX_TEXMAP2, GX_TEXMTX2);

    GXLoadTexMtxImm(cam->mtxNoise, GX_TEXMTX3, GX_MTX2x4);
    GXSetNumTexGens(4);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_POS, GX_TEXMTX0, 0, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX3, 0, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX1, 0, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD3, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX2, 0, GX_PTIDENTITY);
    GXSetIndTexMtx(GX_ITM_0, (f32 (*)[3])lbl_1_rodata_C78[0], 0);
    GXSetIndTexMtx(GX_ITM_1, (f32 (*)[3])lbl_1_rodata_C78[1], 0);
    GXSetIndTexMtx(GX_ITM_2, (f32 (*)[3])lbl_1_rodata_C78[2], 0);
    GXSetNumIndStages(2);
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD2, GX_TEXMAP1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetIndTexOrder(GX_INDTEXSTAGE1, GX_TEXCOORD3, GX_TEXMAP2);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE1, GX_ITS_1, GX_ITS_1);
    GXSetTevKColor(GX_KCOLOR0, lbl_1_rodata_C24);
    GXSetNumTevStages(4);
    GXSetTevIndWarp(GX_TEVSTAGE0, GX_INDTEXSTAGE0, 1, 0, GX_ITM_0);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    GXSetTevIndWarp(GX_TEVSTAGE1, GX_INDTEXSTAGE1, 1, 0, GX_ITM_1);
    GXSetTevKColorSel(GX_TEVSTAGE1, GX_TEV_KCSEL_K0);
    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_KONST, GX_CC_TEXA, GX_CC_CPREV);
    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    GXSetTevOrder(GX_TEVSTAGE2, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE2, GX_CC_CPREV, GX_CC_RASC, GX_CC_RASA, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    GXSetTevIndWarp(GX_TEVSTAGE3, GX_INDTEXSTAGE1, 1, 0, GX_ITM_2);
    GXSetTevKColorSel(GX_TEVSTAGE3, GX_TEV_KCSEL_K0_A);
    GXSetTevOrder(GX_TEVSTAGE3, GX_TEXCOORD2, GX_TEXMAP1, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE3, GX_CC_ZERO, GX_CC_KONST, GX_CC_TEXC, GX_CC_CPREV);
    GXSetTevColorOp(GX_TEVSTAGE3, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp(GX_TEVSTAGE3, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    GXSetCullMode(GX_CULL_BACK);
    GXSetColorUpdate(1);
    GXSetAlphaUpdate(0);
    GXSetZCompLoc(1);
    GXSetZMode(1, GX_LESS, 1);
    GXSetAlphaCompare(GX_ALWAYS, 255, GX_AOP_OR, GX_ALWAYS, 255);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_NOOP);
    fn_1_ED28(tex);
    GXSetTevDirect(GX_TEVSTAGE0);
    GXSetTevDirect(GX_TEVSTAGE1);
    GXSetTevDirect(GX_TEVSTAGE2);
    GXSetTevDirect(GX_TEVSTAGE3);
    GXSetNumIndStages(0);
}

/* Draws the unit disc mesh: 3 vertex arrays (position, color, texcoord) and a 0x60 byte display list. */
void fn_1_ED28(void)
{
    GXClearVtxDesc();
    GXSetVtxDescv((GXVtxDescList *)lbl_1_rodata_CC0);
    GXSetVtxAttrFmtv(GX_VTXFMT0, (GXVtxAttrFmtList *)lbl_1_rodata_CE0);
    GXSetArray(GX_VA_POS, (void *)lbl_1_rodata_D20, 6);
    GXSetArray(GX_VA_CLR0, (void *)lbl_1_rodata_C20, 2);
    GXSetArray(GX_VA_TEX0, (void *)lbl_1_rodata_DE0, 4);
    GXCallDisplayList((void *)lbl_1_rodata_E60, 0x60);
}

/* Spawns a dust particle in the particle model of a racer. */
void fn_1_EDB0(s32 racerNo, Vec *pos, Vec *vel)
{
    OMOBJ *obj = lbl_1_bss_15F8;
    s32 model = obj->mdlId[racerNo];
    M774PTCLSET *set = Hu3DData[model].hookData;
    M774PTCL *p = set->data;
    s32 i;

    for (i = 0; i < set->count; i++, p++) {
        if (p->state < 0) {
            p->state = 0;
            p->pos = *pos;
            p->vel = *vel;
            break;
        }
    }
}

/* Spawns a smoke puff of the particle model 2 around origin, with random offset, rise speed, size and spin. */
void fn_1_EE74(Vec *origin)
{
    OMOBJ *obj = lbl_1_bss_15F8;
    void *work = obj->data;
    s16 model = obj->mdlId[2];
    M774PTCLSET *set = Hu3DData[model].hookData;
    M774PTCL *p = set->data;
    s32 i;
    f32 randX;
    f32 randZ;

    for (i = 0; i < set->count; i++, p++) {
        if (p->state < 0) {
            p->state = 0;
            randX = 50.0 * (0.000030517578125 * (f32)(s32)((frand() & 0xFFFF) - 0x8000));
            randZ = 50.0 * (0.000030517578125 * (f32)(s32)((frand() & 0xFFFF) - 0x8000));
            p->pos.x = origin->x + randX;
            p->pos.y = origin->y + 30.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
            p->pos.z = origin->z + randZ;
            p->vel.x = 0.05 * randX;
            p->vel.y = 5.0 + 0.3 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
            p->vel.z = 0.05 * randZ;
            p->scale = 40.0 + 20.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
            p->zRot = 360.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
            p->color = *(GXColor *)lbl_1_data_10D8;
            break;
        }
    }
}

/* Spawns an fx particle in the first free slot. */
void fn_1_F1C4(Vec *pos, f32 a, f32 b, f32 c, s32 d)
{
    OMOBJ *obj = lbl_1_bss_15F8;
    M774FXWORK *work = obj->data;
    M774FXPTCL *p;
    s32 i;

    for (i = 0; i < 0x50; i++) {
        p = &work->ptcl[i];
        if (p->active == 0) {
            p->active = 1;
            *(u32 *)&p->color = (u8)d - 0x100;
            p->size = a;
            p->growth = c;
            p->scale = b;
            p->pos = *pos;
            break;
        }
    }
}
