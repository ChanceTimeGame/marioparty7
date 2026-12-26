#define MATH_CPLUSPLUS_INLINE
#include "REL/m774dll.h"

OMOBJ *lbl_1_bss_4A8;
OMOBJ *lbl_1_bss_4A4;
OMOBJ *lbl_1_bss_4A0;
OMOBJ *lbl_1_bss_49C;
OMOBJ *lbl_1_bss_498;
s32 lbl_1_bss_358[0x50];
s32 lbl_1_bss_218[0x50];

Vec lbl_1_data_120 = { 0.0f, -1.0f, 0.0f };
u8 lbl_1_data_12C[1] = { 0 };

#pragma auto_inline off


/* Object manager root: the first object just holds a hook slot. */
void fn_1_1C98(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    obj = omAddObjEx(objman, 0x16, 0, 0, -1, fn_1_1D5C);
    lbl_1_bss_4A8 = obj;
    lbl_1_bss_4A4 = lbl_1_bss_4A0 = lbl_1_bss_49C = lbl_1_bss_498 = NULL;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 4);
    fn_1_5B24();
}

void fn_1_1D58(OMOBJ *obj)
{
}

void fn_1_1D5C(OMOBJ *obj)
{
}

/* Light manager. */
void fn_1_1D60(HUPROCESS *objman, Vec *pos, Vec *target, GXColor *color)
{
    OMOBJ *obj;
    M774LIGHT *work;

    obj = omAddObjEx(objman, 0x18, 0, 0, -1, fn_1_1E68);
    lbl_1_bss_4A4 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M774LIGHT), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M774LIGHT));
    work->pos = *pos;
    work->target = *target;
    work->color = *color;
    work->light = -1;
    PSVECSubtract(&work->target, &work->pos, &work->dir);
    PSVECNormalize(&work->dir, &work->dir);
}

void fn_1_1E68(OMOBJ *obj)
{
    M774LIGHT *work = lbl_1_bss_4A4->data;

    if (work->update != NULL) {
        work->update(obj);
    }
}

void fn_1_1EC0(void)
{
    M774LIGHT *work = lbl_1_bss_4A4->data;

    work->light = Hu3DGLightCreateV(&work->pos, &work->dir, &work->color);
    Hu3DGLightInfinitytSet(work->light);
    Hu3DGLightStaticSet(work->light, 1);
    fn_1_34E0(&work->dir);
}
void fn_1_1F24(s32 model, void *lightInfo, s32 arg2)
{
    M774LIGHT *work = lbl_1_bss_4A4->data;
    void *unused = Hu3DGlobalLight;

    Hu3DModelLightInfoSet(model, 1);
    if (lightInfo != NULL) {
        work->light = Hu3DModelLightIdGet(model, lightInfo);
    } else {
        work->light = 0;
    }
    if (work->light >= 0) {
        Hu3DGLightParamGet(work->light, &work->pos, &work->dir, &work->color);
        fn_1_34E0(&work->dir);
    }
}

void fn_1_1FD8(void (*func)(OMOBJ *obj))
{
    M774LIGHT *work = lbl_1_bss_4A4->data;

    work->update = func;
}

void fn_1_2000(Vec *pos)
{
    M774LIGHT *work = lbl_1_bss_4A4->data;

    work->pos = *pos;
    Hu3DGLightPosSetV(work->light, &work->pos, &work->dir);
}

void fn_1_2068(Vec *dir)
{
    M774LIGHT *work = lbl_1_bss_4A4->data;

    work->dir = *dir;
    Hu3DGLightPosSetV(work->light, &work->pos, &work->dir);
}

#pragma auto_inline on
Vec *fn_1_20D0(void)
{
    M774LIGHT *work = lbl_1_bss_4A4->data;

    return &work->dir;
}
#pragma auto_inline off

void fn_1_20F8(s32 r, s32 g, s32 b, s32 a)
{
    M774LIGHT *work = lbl_1_bss_4A4->data;

    work->color.r = r;
    work->color.g = g;
    work->color.b = b;
    work->color.a = a;
    Hu3DGLightColorSet(work->light, r, g, b, a);
}

/* Fog manager. */
void fn_1_217C(HUPROCESS *objman, M774FOG *table)
{
    s32 i;
    OMOBJ *obj;
    M774FOGWORK *work;

    obj = omAddObjEx(objman, 0x1A, 0, 0, -1, fn_1_227C);
    lbl_1_bss_4A0 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M774FOGWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M774FOGWORK));
    work->table = table;
    work->scale = 1.0f;
    for (i = 0; table->layer != -1; i++, table++) {
        if (i == 0) {
            Hu3DFogSet(table->start, table->end, table->color.r, table->color.g, table->color.b);
        }
        Hu3DLayerHookSet(table->layer, fn_1_22D4);
    }
}

void fn_1_227C(OMOBJ *obj)
{
    M774FOGWORK *work = lbl_1_bss_4A0->data;

    if (work->update != NULL) {
        work->update(obj);
    }
}

void fn_1_22D4(s16 layer)
{
    M774FOGWORK *work = lbl_1_bss_4A0->data;
    M774FOG *entry = work->table;
    f32 fov;
    f32 near;
    f32 far;
    f32 end;

    for (; entry->layer != -1; entry++) {
        if (entry->layer == layer) {
            Hu3DCameraPerspectiveGet(entry->cam, &fov, &near, &far);
            end = entry->start + work->scale * (entry->end - entry->start);
            GXSetFog(entry->type, entry->start, end, near, far, entry->color);
            break;
        }
    }
}

void fn_1_23C8(void (*func)(OMOBJ *obj))
{
    M774FOGWORK *work;

    if (lbl_1_bss_4A0 != NULL) {
        work = lbl_1_bss_4A0->data;
        work->update = func;
    }
}

void fn_1_2408(f32 scale)
{
    M774FOGWORK *work;

    if (lbl_1_bss_4A0 != NULL) {
        work = lbl_1_bss_4A0->data;
        work->scale = scale;
    }
}

/* Camera manager. */
void fn_1_2448(HUPROCESS *objman, u32 mask, f32 fov, f32 nearZ, f32 farZ, f32 shadowScale, OMCAMERAVIEW *view)
{
    OMOBJ *obj;
    M774CAMWORK *work;
    M774CAM *cam;
    s32 i;
    u32 bit;
    s32 last = 0;

    obj = omAddObjEx(objman, 0x1C, 0, 0, -1, fn_1_27B4);
    lbl_1_bss_49C = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M774CAMWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M774CAMWORK));
    work->mask = mask;
    work->shadowScale = shadowScale;
    work->unk8 = 20.0f;
    work->shadowColor = *(GXColor *)lbl_1_data_12C;
    if (lbl_1_bss_4A4 == NULL) {
        work->lightDir = lbl_1_data_120;
    } else {
        work->lightDir = *fn_1_20D0();
    }
    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            last = i + 1;
            cam = &work->cam[i];
            cam->view = *view;
            cam->viewEnd = *view;
            cam->eye = view->center;
            cam->eye.z = cam->eye.z - 1000.0;
            cam->up.x = cam->up.z = 0.0f;
            cam->up.y = 1.0f;
            cam->target = view->center;
            cam->fov = fov;
            cam->near = nearZ;
            cam->far = farZ;
            cam->aspect = 1.2f;
            cam->viewport[0] = cam->scissor[0] = 0.0f;
            cam->viewport[1] = cam->scissor[1] = 0.0f;
            cam->viewport[2] = cam->scissor[2] = 640.0f;
            cam->viewport[3] = cam->scissor[3] = 480.0f;
        }
    }
    Hu3DCameraCreate(mask);
    Hu3DCameraPerspectiveSet(mask, fov, nearZ, farZ, 1.2f);
    omCameraViewSetMulti(mask, view);
    obj = omAddObjEx(objman, 0x1D, 0, 0, -1, omOutViewMulti);
    obj->work[0] = last;
    omOutViewMulti(obj);
}

void fn_1_27B4(OMOBJ *obj)
{
    M774CAMWORK *work = obj->data;
    M774CAM *cam;
    s32 i;
    s32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (work->mask & bit) {
            cam = &work->cam[i];
            Hu3DCameraPosGet(bit, &cam->eye, &cam->up, &cam->target);
            Hu3DCameraPerspectiveGet(bit, &cam->fov, &cam->near, &cam->far);
            if (work->shadowScale > 0.0) {
                fn_1_2EA4(work->mask, &work->lightDir, &cam->target, work->unk8, work->shadowScale);
                Hu3DShadowColSet(work->shadowColor.r, work->shadowColor.g, work->shadowColor.b);
            }
            if (work->cam[i].active != 0) {
                fn_1_29C8(obj, bit, i);
            }
            if (work->update != NULL) {
                work->update(obj, bit, i);
            }
            CenterM[i] = cam->view.center;
            CRotM[i] = cam->view.rot;
            CZoomM[i] = cam->view.zoom;
            Hu3DCameraPerspectiveSet(bit, cam->fov, cam->near, cam->far, cam->aspect);
            Hu3DCameraViewportSet(bit, cam->viewport[0], cam->viewport[1], cam->viewport[2], cam->viewport[3], 0.0f, 1.0f);
            Hu3DCameraScissorSet(bit, (u32)cam->scissor[0], (u32)cam->scissor[1], (u32)cam->scissor[2],
                (u32)cam->scissor[3]);
        }
    }
}

/* Camera motion in progress: derive the view from the motion's eye/target, drop it when done. */
void fn_1_29C8(OMOBJ *obj, s32 mask, s32 idx)
{
    M774CAMWORK *work = obj->data;
    M774CAM *cam = &work->cam[idx];

    fn_1_2AC0(obj, mask, idx);
    if (Hu3DMotionEndCheck(cam->model)) {
        Hu3DModelKill(cam->model);
        cam->viewEnd.center = CenterM[idx];
        cam->viewEnd.rot = CRotM[idx];
        cam->viewEnd.zoom = CZoomM[idx];
        cam->active = 0;
    }
}

/* Convert eye/target into the center/rot/zoom view (CenterM, CRotM, CZoomM). */
void fn_1_2AC0(OMOBJ *obj, s32 mask, s32 idx)
{
    M774CAMWORK *work = obj->data;
    M774CAM *cam = &work->cam[idx];
    Vec d;
    f32 distXZ;
    f32 dist;

    CenterM[idx] = cam->target;
    d.x = cam->eye.x - cam->target.x;
    d.y = cam->eye.y - cam->target.y;
    d.z = cam->eye.z - cam->target.z;
    distXZ = d.x * d.x + d.z * d.z;
    CRotM[idx].x = 180.0 * (atan2(-d.y, sqrtf(distXZ)) / M_PI);
    CRotM[idx].y = 180.0 * (atan2(d.x, d.z) / M_PI);
    CRotM[idx].z = 0.0f;
    dist = d.z * d.z + (d.x * d.x + d.y * d.y);
    CZoomM[idx] = sqrtf(dist);
    cam->view.center = CenterM[idx];
    cam->view.rot = CRotM[idx];
    cam->view.zoom = CZoomM[idx];
}

static const Vec lbl_1_rodata_178[2] = { { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };

/* Creates the shadow camera for a camera mask: looks along dir at target from a distance at which a view of `size` fits. */
void fn_1_2EA4(s32 mask, Vec *dir, Vec *target, f32 fov, f32 size)
{
    Vec pos;
    Vec norm;
    Vec *up = (Vec *)lbl_1_rodata_178;
    f32 half;
    f32 dist;

    half = M_PI * (fov / 2.0f) / 180.0;
    dist = size / m774Tanf(half);
    PSVECNormalize(dir, &norm);
    PSVECScale(&norm, &pos, dist);
    PSVECSubtract(target, &pos, &pos);
    if (fabs(norm.y) > 0.5) {
        up++;
    }
    Hu3DShadowMultiCreate(fov, dist - size, dist + size, mask);
    Hu3DShadowMultiPosSet(&pos, up, target, mask);
    Hu3DShadowMultiSizeSet(0x1E0, mask);
    Hu3DShadowMultiTPLvlSet(0.4f, mask);
}

#pragma auto_inline on
s32 fn_1_3050(u32 mask)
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
u32 fn_1_3094(void)
{
    M774CAMWORK *work = lbl_1_bss_49C->data;

    return work->mask;
}

M774CAM *fn_1_30BC(u32 mask)
{
    OMOBJ *obj = lbl_1_bss_49C;
    M774CAM *ret = NULL;
    M774CAMWORK *work;

    if (obj != NULL) {
        work = obj->data;
        ret = &work->cam[fn_1_3050(mask)];
    }
    return ret;
}

void fn_1_314C(M774CAMFUNC func)
{
    M774CAMWORK *work = lbl_1_bss_49C->data;

    work->update = func;
}

void fn_1_3174(u32 mask, f32 aspect)
{
    OMOBJ *obj = lbl_1_bss_49C;
    M774CAMWORK *work = obj->data;
    M774CAM *cam;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            cam = &work->cam[i];
            cam->aspect = aspect;
        }
    }
}

void fn_1_31E8(s32 mask, f32 x, f32 y, f32 w, f32 h)
{
    f32 shrinkW;
    f32 shrinkH;
    f32 offX;
    f32 offY;

    offX = 0.0f;
    offY = 0.0f;
    shrinkW = 32.0 * (1.0 - w / 640.0f);
    shrinkH = 80.0 * (1.0 - h / 480.0f);

    if (x + 0.5 * w >= 320.0) {
        offX = -shrinkW;
    }
    if (y + 0.5 * h >= 240.0) {
        offY = -shrinkH;
    }
    fn_1_33B0(mask, x + offX, y + offY, w + shrinkW, h + shrinkH);
    fn_1_3430(mask, x, y, w, h);
}

void fn_1_33B0(u32 mask, f32 x, f32 y, f32 w, f32 h)
{
    OMOBJ *obj = lbl_1_bss_49C;
    M774CAMWORK *work = obj->data;
    M774CAM *cam;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            cam = &work->cam[i];
            cam->viewport[0] = x;
            cam->viewport[1] = y;
            cam->viewport[2] = w;
            cam->viewport[3] = h;
        }
    }
}

void fn_1_3430(u32 mask, f32 x, f32 y, f32 w, f32 h)
{
    OMOBJ *obj = lbl_1_bss_49C;
    M774CAMWORK *work = obj->data;
    M774CAM *cam;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            cam = &work->cam[i];
            cam->scissor[0] = x;
            cam->scissor[1] = y;
            cam->scissor[2] = w;
            cam->scissor[3] = h;
        }
    }
}

void fn_1_34B0(f32 v)
{
    OMOBJ *obj = lbl_1_bss_49C;
    M774CAMWORK *work = obj->data;

    work->unk8 = v;
}

void fn_1_34E0(Vec *dir)
{
    OMOBJ *obj = lbl_1_bss_49C;
    M774CAMWORK *work;

    if (obj != NULL) {
        work = obj->data;
        work->lightDir = *dir;
    }
}

Vec *fn_1_3530(void)
{
    OMOBJ *obj = lbl_1_bss_49C;
    M774CAMWORK *work = obj->data;

    return &work->lightDir;
}

void fn_1_3560(u8 r, u8 g, u8 b)
{
    OMOBJ *obj = lbl_1_bss_49C;
    M774CAMWORK *work = obj->data;

    work->shadowColor.r = r;
    work->shadowColor.g = g;
    work->shadowColor.b = b;
}

/* Update the cameras in mask: read pose and projection from Hu3D, then derive the center/rot/zoom view. */
void fn_1_3598(s32 mask, s32 model)
{
    OMOBJ *obj = lbl_1_bss_49C;
    M774CAMWORK *work = obj->data;
    M774CAMWORK *w;
    M774CAM *cam;
    M774CAM *c;
    Vec d;
    f32 distXZ;
    f32 dist;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            cam = &work->cam[i];
            Hu3DModelCameraInfoSet(model, bit);
            Hu3DCameraPosGet(bit, &cam->eye, &cam->up, &cam->target);
            Hu3DCameraPerspectiveGet(bit, &cam->fov, &cam->near, &cam->far);
            w = obj->data;
            c = &w->cam[i];
            CenterM[i] = c->target;
            d.x = c->eye.x - c->target.x;
            d.y = c->eye.y - c->target.y;
            d.z = c->eye.z - c->target.z;
            distXZ = d.x * d.x + d.z * d.z;
            CRotM[i].x = 180.0 * (atan2(-d.y, sqrtf(distXZ)) / M_PI);
            CRotM[i].y = 180.0 * (atan2(d.x, d.z) / M_PI);
            CRotM[i].z = 0.0f;
            dist = d.z * d.z + (d.x * d.x + d.y * d.y);
            CZoomM[i] = sqrtf(dist);
            c->view.center = CenterM[i];
            c->view.rot = CRotM[i];
            c->view.zoom = CZoomM[i];
        }
    }
}

/* Start the camera motion for every camera in mask. */
void fn_1_39EC(s32 mask, void *data)
{
    OMOBJ *obj = lbl_1_bss_49C;
    M774CAMWORK *work = obj->data;
    M774CAM *cam;
    s32 motion;
    s32 i;
    u32 bit;

    motion = Hu3DMotionCreate(data);
    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            cam = &work->cam[i];
            cam->motion = motion;
            cam->model = Hu3DModelCameraCreate(motion, bit);
            Hu3DCameraMotionStart(cam->model, bit);
            cam->active = 1;
        }
    }
}

/* Finish the camera motion of every active camera in mask: derive the final view, kill the motion model. */
void fn_1_3AA4(s32 mask)
{
    OMOBJ *obj = lbl_1_bss_49C;
    M774CAMWORK *work = obj->data;
    M774CAM *cam;
    M774CAM *c;
    M774CAMWORK *w;
    Vec d;
    f32 distXZ;
    f32 dist;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            cam = &work->cam[i];
            if (cam->active != 0) {
                w = obj->data;
                c = &w->cam[i];
                CenterM[i] = c->target;
                d.x = c->eye.x - c->target.x;
                d.y = c->eye.y - c->target.y;
                d.z = c->eye.z - c->target.z;
                distXZ = d.x * d.x + d.z * d.z;
                CRotM[i].x = 180.0 * (atan2(-d.y, sqrtf(distXZ)) / M_PI);
                CRotM[i].y = 180.0 * (atan2(d.x, d.z) / M_PI);
                CRotM[i].z = 0.0f;
                dist = d.z * d.z + (d.x * d.x + d.y * d.y);
                CZoomM[i] = sqrtf(dist);
                c->view.center = CenterM[i];
                c->view.rot = CRotM[i];
                c->view.zoom = CZoomM[i];
                Hu3DModelKill(cam->model);
                cam->viewEnd.center = CenterM[i];
                cam->viewEnd.rot = CRotM[i];
                cam->viewEnd.zoom = CZoomM[i];
                cam->active = 0;
            }
        }
    }
}

/* Returns 1 if any camera in mask has an active motion. */
s32 fn_1_3F44(u32 mask)
{
    OMOBJ *obj = lbl_1_bss_49C;
    M774CAMWORK *work = obj->data;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if ((mask & bit) && work->cam[i].active != 0) {
            return 1;
        }
    }
    return 0;
}

/* Finds the camera position (written to out) from which all spheres selected by `mask` fit the viewport looking
 * along params->direction. Returns the camera distance. */
f64 fn_1_3FC8(u32 mask, M774FITPARAMS *params, M774FITSPHERE *spheres, s32 count, Vec *out)
{
    Mtx view;
    Mtx inverse;
    Vec lower;
    Vec upper;
    Vec origin = { 0.0f, 0.0f, 0.0f };
    f64 nearZ;
    f64 extentX;
    f64 extentY;
    f64 slopeX;
    f64 slopeY;
    f64 distanceX;
    f64 distanceY;
    f64 tangent;
    f64 distance;
    M774FITSPHERE *sphere;
    s32 i;

    C_MTXLookAt(view, &origin, &params->up, &params->direction);
    PSMTXInverse(view, inverse);
    {
        f64 aspect = (f64)params->width / params->height;
        tangent = tan(params->fov / 2.0f);
        slopeX = aspect * (tangent * ((f64)(params->width - 2 * params->marginX) / params->width));
        slopeY = tangent * ((f64)(params->height - 2 * params->marginY) / params->height);
    }
    sphere = spheres;
    for (i = 1; i < count; i++, sphere++) {
        if ((mask & sphere->mask) != 0) {
            break;
        }
    }
    if (i > count) {
        return 1000.0;
    }
    PSMTXMultVecSR(view, &sphere->center, &lower);
    upper = lower;
    nearZ = lower.z - sphere->radius;
    sphere++;
    for (i = 1; i < count; i++, sphere++) {
        Vec position;

        if ((mask & sphere->mask) != 0) {
            PSMTXMultVecSR(view, &sphere->center, &position);
            nearZ = M774_FIT_MIN(nearZ, position.z - sphere->radius);
        }
    }
    for (sphere = spheres, i = 0; i < count; i++, sphere++) {
        Vec position;

        if ((mask & sphere->mask) != 0) {
            PSMTXMultVecSR(view, &sphere->center, &position);
            extentX = sphere->radius + slopeX * (position.z - nearZ);
            extentY = sphere->radius + slopeY * (position.z - nearZ);
            lower.x = M774_FIT_MIN(lower.x, position.x - extentX);
            lower.y = M774_FIT_MIN(lower.y, position.y - extentY);
            upper.x = M774_FIT_MAX(upper.x, position.x + extentX);
            upper.y = M774_FIT_MAX(upper.y, position.y + extentY);
        }
    }
    distanceX = ((upper.x - lower.x) / 2.0f) / slopeX;
    distanceY = ((upper.y - lower.y) / 2.0f) / slopeY;
    distance = M774_FIT_MAX(distanceX, distanceY);
    if (distanceX > distanceY) {
        f64 height = (upper.x - lower.x) * (slopeY / slopeX);
        upper.y = lower.y + height;
    }
    {
        Vec center;
        Vec offset;

        center.x = (lower.x + upper.x) / 2.0f;
        center.y = (lower.y + upper.y) / 2.0f;
        center.z = nearZ;
        PSMTXMultVecSR(inverse, &center, &center);
        PSVECNormalize(&params->direction, &offset);
        PSVECScale(&offset, &offset, distance);
        PSVECSubtract(&center, &offset, out);
    }
    return distance;
}

/* Sound queue manager (bss_498). */
void fn_1_4574(HUPROCESS *objman, void *data)
{
    OMOBJ *obj;
    M774SNDWORK *work;

    obj = omAddObjEx(objman, 0x1E, 0, 0, -1, fn_1_4610);
    lbl_1_bss_498 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M774SNDWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M774SNDWORK));
    work->table = data;
    fn_1_4678(obj);
}

void fn_1_4610(OMOBJ *obj)
{
    M774SNDWORK *work = lbl_1_bss_498->data;

    fn_1_46D0(obj);
    if (work->hook != NULL) {
        work->hook(obj);
    }
}

void fn_1_4678(OMOBJ *obj)
{
    M774SNDWORK *work = lbl_1_bss_498->data;
    M774SND *snd = work->queue;
    s32 i;

    for (i = 0; i < 0x40; i++, snd++) {
        snd->active = -1;
    }
}

/* Sound queue manager: drops finished sounds, updates pan and volume of the others. */
void fn_1_46D0(OMOBJ *obj)
{
    M774SNDWORK *work = lbl_1_bss_498->data;
    M774SND *snd = work->queue;
    s32 i;

    for (i = 0; i < 0x40; i++, snd++) {
        if (snd->active != -1) {
            if (HuAudFXStatusGet(snd->active) != 2) {
                snd->active = -1;
            } else {
                if (snd->d != 0) {
                    HuAudFXPanning(snd->active, (s16)fn_1_4954(snd->c, (Vec *)snd->f));
                }
                if (snd->e != 0) {
                    HuAudFXVolSet(snd->active, (s16)fn_1_4B74(snd->c, (Vec *)snd->f));
                }
            }
        }
    }
}

void fn_1_47A0(void (*hook)(OMOBJ *obj))
{
    M774SNDWORK *work;

    if (lbl_1_bss_498 != NULL) {
        work = lbl_1_bss_498->data;
        work->hook = hook;
    }
}

void fn_1_47E0(f32 x)
{
    fn_1_480C(1, x);
}

/* Pan (0..127) for the camera mask from a screen X already scaled into the viewport. */
#pragma auto_inline on
s32 fn_1_480C(s32 mask, f32 x)
{
    M774SNDWORK *work;
    M774SNDRANGE *range;
    s32 pan = 0x40;

    if (lbl_1_bss_498 != NULL) {
        work = lbl_1_bss_498->data;
        for (range = work->table; range->mask != 0; range++) {
            if (range->mask & mask) {
                x *= (range->panMax - range->panMin) / 576.0f;
                pan = range->panMin + x;
                if (pan < range->panMin) {
                    pan = range->panMin;
                }
                if (pan > range->panMax) {
                    pan = range->panMax;
                }
                break;
            }
        }
    }
    return pan;
}
#pragma auto_inline off

s32 fn_1_4928(Vec *pos)
{
    return fn_1_4954(1, pos);
}

/* Pan (0..127) of a world position for the camera mask, from its screen X. */
#pragma auto_inline on
s32 fn_1_4954(s32 mask, Vec *pos)
{
    M774CAMWORK *camWork = lbl_1_bss_49C->data;
    M774CAM *cam;
    Vec screen;
    f32 x;

    cam = &camWork->cam[fn_1_3050(mask)];
    Hu3D3Dto2D(pos, (s16)mask, &screen);
    x = screen.x / 576.0f;
    x = 0.9f * cam->viewport[0] + x * (0.9f * cam->viewport[2]);
    return fn_1_480C(mask, x);
}
#pragma auto_inline off

void fn_1_4B48(Vec *pos)
{
    fn_1_4B74(1, pos);
}

/* Volume (0..127) of a world position for the camera mask, from its distance to the camera. */
#pragma auto_inline on
s32 fn_1_4B74(s32 mask, Vec *pos)
{
    M774SNDWORK *work;
    M774CAMWORK *camWork;
    M774CAM *cam;
    M774SNDRANGE *range;
    Mtx mtx;
    Vec local;
    f32 dist;
    f32 factor;
    s32 vol = 127;

    if (lbl_1_bss_498 != NULL) {
        work = lbl_1_bss_498->data;
        camWork = lbl_1_bss_49C->data;
        cam = &camWork->cam[fn_1_3050(mask)];
        for (range = work->table; range->mask != 0; range++) {
            if (range->mask & mask) {
                C_MTXLookAt(mtx, &cam->eye, &cam->up, &cam->target);
                PSMTXMultVec(mtx, pos, &local);
                dist = -local.z;
                if (dist < range->distMid) {
                    factor = (range->distMid - dist) / (range->distMid - range->distNear);
                    factor *= range->volMax - range->volMid;
                    vol = range->volMid + factor;
                } else {
                    factor = (dist - range->distMid) / (range->distFar - range->distMid);
                    factor *= range->volMid - range->volMin;
                    vol = range->volMid - factor;
                }
                if (vol < range->volMin) {
                    vol = range->volMin;
                }
                if (vol > range->volMax) {
                    vol = range->volMax;
                }
                break;
            }
        }
    }
    return vol;
}
#pragma auto_inline off

void fn_1_4DD8(s32 effect, Vec *pos)
{
    fn_1_4E0C(1, effect, pos);
}

/* Play an effect per camera in mask with both pan and volume from the position; returns the last handle. */
s32 fn_1_4E0C(s32 mask, s32 effect, Vec *pos)
{
    s32 i;
    u32 bit;
    s32 handle = -1;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            handle = HuAudFXPlayVolPan(effect, fn_1_4B74(bit, pos), fn_1_4954(bit, pos));
        }
    }
    return handle;
}

void fn_1_52AC(s32 effect, Vec *pos)
{
    fn_1_52E0(1, effect, pos);
}

/* Plays a sound effect once per camera in the mask, panned by the position's screen X. Returns the last handle. */
s32 fn_1_52E0(s32 mask, s32 effect, Vec *pos)
{
    s32 i;
    u32 bit;
    s32 handle = -1;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            handle = HuAudFXPlayPan(effect, fn_1_4954(bit, pos));
        }
    }
    return handle;
}

void fn_1_5520(s32 effect, Vec *pos, s32 panOn, s32 volOn)
{
    fn_1_5564(1, effect, pos, panOn, volOn);
}

/* Play an effect per camera in mask and queue it so fn_1_46D0 keeps updating its pan and volume. */
s32 fn_1_5564(s32 mask, s32 effect, Vec *pos, s32 panOn, s32 volOn)
{
    s32 i;
    u32 bit;
    s32 pan;
    s32 vol;
    s32 handle = -1;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            if (panOn) {
                pan = fn_1_4954(bit, pos);
            } else {
                pan = 0x40;
            }
            if (volOn) {
                vol = fn_1_4B74(bit, pos);
            } else {
                vol = 0x7F;
            }
            handle = HuAudFXPlayVolPan(effect, vol, pan);
            fn_1_5AAC(bit, effect, handle, pos, panOn, volOn);
        }
    }
    return handle;
}

void fn_1_5A60(s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn)
{
    fn_1_5AAC(1, effect, handle, pos, panOn, volOn);
}

void fn_1_5AAC(s32 mask, s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn)
{
    M774SNDWORK *work = lbl_1_bss_498->data;
    M774SND *snd = work->queue;
    s32 i;

    for (i = 0; i < 0x40; i++, snd++) {
        if (snd->active == -1) {
            snd->active = handle;
            snd->b = effect;
            snd->c = mask;
            snd->d = panOn;
            snd->e = volOn;
            snd->f = (s32)pos;
            return;
        }
    }
}

/* Model/motion data cache: lbl_1_bss_358 holds the data numbers, lbl_1_bss_218 the created models. */
void fn_1_5B24(void)
{
    s32 i;

    for (i = 0; i < 0x50; i++) {
        lbl_1_bss_358[i] = -1;
        lbl_1_bss_218[i] = -1;
    }
}

#pragma auto_inline on
s32 fn_1_5B7C(s32 key)
{
    s32 i;
    s32 cur;

    if (key != -1) {
        for (i = 0; i < 0x50; i++) {
            cur = lbl_1_bss_358[i];
            if (key == cur) {
                return i;
            }
            if (cur == -1) {
                lbl_1_bss_358[i] = key;
                return i;
            }
        }
    }
    return -1;
}
#pragma auto_inline off

s32 fn_1_5C00(s32 dataNum)
{
    s32 slot;
    s32 model;

    slot = fn_1_5B7C(dataNum);
    if (slot >= 0) {
        model = lbl_1_bss_218[slot];
        if (model == -1) {
            model = (s16)Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_DATA));
            lbl_1_bss_218[slot] = model;
            return model;
        }
        return Hu3DModelLink(model);
    }
    return -1;
}

s32 fn_1_5D08(s32 model, s32 dataNum)
{
    s32 slot;
    s32 motion;

    slot = fn_1_5B7C(dataNum);
    if (slot >= 0) {
        motion = lbl_1_bss_218[slot];
        if (motion == -1) {
            motion = (s16)Hu3DJointMotion((s16)model,HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_DATA));
            lbl_1_bss_218[slot] = motion;
            return motion;
        }
        return motion;
    }
    return -1;
}

/* Queue a sound request in the first free slot. */
/* Interpolates angle a toward b by t along the shortest way, result in [0, 360). */
f32 fn_1_5E18(f32 a, f32 b, f32 t)
{
    f32 diff;
    f32 diff2;
    f32 res;

    diff = fmod(b - a, 360.0);
    diff2 = diff;
    if (diff2 < 0.0f) {
        diff2 += 360.0f;
    }
    if (diff2 > 180.0f) {
        diff2 -= 360.0f;
    }
    res = fmod(a + t * diff2, 360.0);
    diff2 = res;
    if (diff2 < 0.0f) {
        diff2 += 360.0f;
    }
    return diff2;
}

/* Shortest signed angle from a to b, in [-180, 180]. */
f32 fn_1_5F34(f32 a, f32 b)
{
    f32 diff;
    f32 diff2;

    diff = fmod(b - a, 360.0);
    diff2 = diff;
    if (diff2 < 0.0f) {
        diff2 += 360.0f;
    }
    if (diff2 > 180.0f) {
        diff2 -= 360.0f;
    }
    return diff2;
}

/* Heading (degrees) from a toward b in the XZ plane. */
f32 fn_1_5FE8(Vec *a, Vec *b)
{
    f32 dx = b->x - a->x;
    f32 dz = b->z - a->z;

    return 180.0 * (atan2(dx, dz) / M_PI);
}

/* Heading (degrees) from a toward b in the XZ plane, in [0, 360). */
f32 fn_1_6084(Vec *a, Vec *b)
{
    f32 ang3;
    f32 dz;
    f32 dx;
    f32 ang;
    f32 ang2;

    dx = b->x - a->x;
    dz = b->z - a->z;
    ang = 180.0 * (atan2(dx, dz) / M_PI);
    ang2 = ang;
    ang3 = ang2;
    if (ang3 < 0.0f) {
        ang3 += 360.0f;
    }
    return ang3;
}

/* Distance between a and b in the XZ plane. */
f32 fn_1_6180(Vec *a, Vec *b)
{
    f32 dx = b->x - a->x;
    f32 dz = b->z - a->z;

    return sqrtf(dx * dx + dz * dz);
}

/* Linear interpolation of two vectors. */
void fn_1_62EC(Vec *a, Vec *b, f32 t, Vec *out)
{
    out->x = a->x + t * (b->x - a->x);
    out->y = a->y + t * (b->y - a->y);
    out->z = a->z + t * (b->z - a->z);
}

/*
 * Launch velocity for a jump from start to end under gravity. The vertical speed is at least
 * initialVerticalSpeed (raised when end is above start). Returns the flight time in frames.
 */
s32 fn_1_6344(Vec *start, Vec *end, f32 gravity, f32 initialVerticalSpeed, Vec *velocity)
{
    f32 verticalDelta;
    f32 distance;
    f32 flightValue;
    f32 verticalSpeed;

    verticalDelta = end->y - start->y;
    if (verticalDelta > 0.0) {
        flightValue = (f32)((2.0 * (f64)gravity) * (f64)verticalDelta);
        if (initialVerticalSpeed < flightValue) {
            initialVerticalSpeed = flightValue;
        }
    }

    velocity->x = end->x - start->x;
    velocity->y = initialVerticalSpeed;
    velocity->z = end->z - start->z;
    distance = PSVECMag(velocity);
    if (0.0 == distance) {
        if (0.0 == verticalDelta) {
            velocity->y = 0.0f;
        }
        return 1;
    }

    flightValue = 2.0 * (distance - verticalDelta);
    if (flightValue <= 0.0) {
        return 1;
    }

    verticalSpeed = (f32)sqrt((f64)((gravity * (distance * distance)) / flightValue));
    PSVECScale(velocity, velocity, verticalSpeed / distance);
    velocity->y = verticalSpeed;
    return (s32)(distance / verticalSpeed);
}

/* Closest points between two segments (first and second), returns nonzero when they touch. */
s32 fn_1_66B0(Vec *firstStart, Vec *firstEnd, Vec *secondStart, Vec *secondEnd, Vec *firstClosest, Vec *secondClosest)
{
    Vec firstDirection;
    Vec secondDirection;
    Vec offset;
    f32 ratio = 0.0f;
    f32 firstLengthSquared;
    f32 secondLengthSquared;
    f32 directionDot;
    f32 denominator;
    f32 offsetDot;
    f32 reverseOffsetDot;
    f32 firstRatio;
    f32 secondRatio;

    PSVECSubtract(firstEnd, firstStart, &firstDirection);
    PSVECSubtract(secondEnd, secondStart, &secondDirection);
    firstLengthSquared = PSVECSquareMag(&firstDirection);
    secondLengthSquared = PSVECSquareMag(&secondDirection);
    if (firstLengthSquared < 0.010000001f) {
        *firstClosest = *firstStart;
        fn_1_69E4(secondStart, &secondDirection, firstStart, 0, secondClosest, &ratio);
    } else if (secondLengthSquared < 0.010000001f) {
        *secondClosest = *secondStart;
        fn_1_69E4(firstStart, &firstDirection, secondStart, 0, firstClosest, &ratio);
    } else {
        PSVECSubtract(secondStart, firstStart, &offset);
        directionDot = -PSVECDotProduct(&firstDirection, &secondDirection);
        denominator = (firstLengthSquared * secondLengthSquared) - (directionDot * directionDot);
        if (fabs(denominator) < 0.10000000149011612) {
            fn_1_6B88(firstStart, firstEnd, &firstDirection, secondStart, secondEnd, &secondDirection, firstClosest,
                secondClosest);
        } else {
            offsetDot = PSVECDotProduct(&firstDirection, &offset);
            reverseOffsetDot = -PSVECDotProduct(&secondDirection, &offset);
            secondRatio = ((firstLengthSquared * reverseOffsetDot) - (offsetDot * directionDot)) / denominator;
            firstRatio = (offsetDot - (directionDot * secondRatio)) / firstLengthSquared;
            PSVECScale(&firstDirection, firstClosest, firstRatio);
            PSVECAdd(firstClosest, firstStart, firstClosest);
            PSVECScale(&secondDirection, secondClosest, secondRatio);
            PSVECAdd(secondClosest, secondStart, secondClosest);
            if (firstRatio < 0.0f || firstRatio > 1.0f || secondRatio < 0.0f || secondRatio > 1.0f) {
                fn_1_7098(firstStart, &firstDirection, secondStart, &secondDirection, firstRatio, secondRatio,
                    firstClosest, secondClosest);
            }
        }
    }
    return PSVECSquareDistance(firstClosest, secondClosest) < 0.010000001f;
}

/* Projects a point onto a segment (origin, direction), optionally clamping the fraction to 0..1. */
#pragma auto_inline on
void fn_1_69E4(Vec *origin, Vec *direction, Vec *point, s32 clampResult, Vec *result, f32 *ratio)
{
    Vec offset;
    f32 squaredLength;

    squaredLength = PSVECSquareMag(direction);
    if (squaredLength < 0.010000001f) {
        *result = *origin;
        return;
    }

    PSVECSubtract(point, origin, &offset);
    *ratio = PSVECDotProduct(direction, &offset) / squaredLength;
    if (clampResult == 0) {
        *ratio = 0.0f > (1.0f < *ratio ? 1.0f : *ratio) ? 0.0f : (1.0f < *ratio ? 1.0f : *ratio);
    }
    PSVECScale(direction, result, *ratio);
    PSVECAdd(result, origin, result);
}
#pragma auto_inline off

/* Closest points of two nearly parallel segments, from the projections of the second segment's endpoints. */
void fn_1_6B88(Vec *firstStart, Vec *firstEnd, Vec *firstDirection, Vec *secondStart, Vec *secondEnd,
    Vec *secondDirection, Vec *firstClosest, Vec *secondClosest)
{
    Vec secondEndProjection;
    M774PROJRATIOS ratios;
    f32 middleRatio;

    fn_1_69E4(firstStart, firstDirection, secondStart, 1, firstClosest, &ratios.start);
    fn_1_69E4(firstStart, firstDirection, secondEnd, 1, &secondEndProjection, &ratios.end);

    if (ratios.start < 0.0f && ratios.end < 0.0f) {
        *firstClosest = *firstStart;
        if (ratios.start < ratios.end) {
            *secondClosest = *secondEnd;
        } else {
            *secondClosest = *secondStart;
        }
    } else if (ratios.start > 1.0f && ratios.end > 1.0f) {
        *firstClosest = *firstEnd;
        if (ratios.start < ratios.end) {
            *secondClosest = *secondStart;
        } else {
            *secondClosest = *secondEnd;
        }
    } else {
        middleRatio = 0.5f
            * ((0.0f > (1.0f < ratios.start ? 1.0f : ratios.start) ? 0.0f : (1.0f < ratios.start ? 1.0f : ratios.start))
                + (0.0f > (1.0f < ratios.end ? 1.0f : ratios.end) ? 0.0f : (1.0f < ratios.end ? 1.0f : ratios.end)));
        PSVECScale(firstDirection, firstClosest, middleRatio);
        PSVECAdd(firstClosest, firstStart, firstClosest);

        fn_1_69E4(secondStart, secondDirection, firstClosest, 1, secondClosest, &middleRatio);
    }
}

/* Closest points of two segments when the unclamped solution leaves a segment: clamps the ratios one segment at a time. */
void fn_1_7098(Vec *firstStart, Vec *firstDirection, Vec *secondStart, Vec *secondDirection, f32 firstRatio,
    f32 secondRatio, Vec *firstClosest, Vec *secondClosest)
{
    if ((firstRatio < 0.0f || firstRatio > 1.0f) && (secondRatio < 0.0f || secondRatio > 1.0f)) {
        firstRatio = M774_CLAMP01(firstRatio);
        PSVECScale(firstDirection, firstClosest, firstRatio);
        PSVECAdd(firstClosest, firstStart, firstClosest);
        fn_1_69E4(secondStart, secondDirection, firstClosest, 1, secondClosest, &secondRatio);
        if (secondRatio < 0.0f || secondRatio > 1.0f) {
            secondRatio = M774_CLAMP01(secondRatio);
            PSVECScale(secondDirection, secondClosest, secondRatio);
            PSVECAdd(secondClosest, secondStart, secondClosest);
            fn_1_69E4(firstStart, firstDirection, secondClosest, 0, firstClosest, &firstRatio);
            fn_1_69E4(secondStart, secondDirection, firstClosest, 0, secondClosest, &secondRatio);
        }
    } else if (firstRatio < 0.0f || firstRatio > 1.0f) {
        firstRatio = M774_CLAMP01(firstRatio);
        PSVECScale(firstDirection, firstClosest, firstRatio);
        PSVECAdd(firstClosest, firstStart, firstClosest);
        fn_1_69E4(secondStart, secondDirection, firstClosest, 0, secondClosest, &secondRatio);
    } else if (secondRatio < 0.0f || secondRatio > 1.0f) {
        secondRatio = M774_CLAMP01(secondRatio);
        PSVECScale(secondDirection, secondClosest, secondRatio);
        PSVECAdd(secondClosest, secondStart, secondClosest);
        fn_1_69E4(firstStart, firstDirection, secondClosest, 0, firstClosest, &firstRatio);
    }
}
