#define MATH_CPLUSPLUS_INLINE
#include "REL/m774dll.h"

OMOBJ *lbl_1_bss_15F0;
OMOBJ *lbl_1_bss_13F0[0x80];
M774WALLSLOT lbl_1_bss_4F0[16];
s32 lbl_1_bss_4E8[2];

s32 lbl_1_data_260[3] = {
    0x00000000, 0x00000000, 0x00000000,
};

#pragma auto_inline off


/* Scene objects described by lbl_1_data_304. */
void fn_1_9A1C(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;
    M774DESC *desc;
    OMOBJ **p;
    s32 i;

    p = lbl_1_bss_13F0;
    for (i = 0; i < 0x80; i++, p++) {
        *p = NULL;
    }
    obj = omAddObjEx(objman, 0xC, 0, 0, -1, fn_1_9B08);
    lbl_1_bss_15F0 = obj;
    obj->stat |= 0x100;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 4);
    for (desc = lbl_1_data_304; desc->count != -1; desc++) {
        fn_1_9B48(objman, desc);
    }
}

void fn_1_9B04(void)
{
}

void fn_1_9B08(OMOBJ *obj)
{
    s32 *data = obj->data;

    data[0] = 0;
    obj->objFunc = fn_1_9B34;
}

void fn_1_9B34(OMOBJ *obj)
{
    void *data = obj->data;
}
void fn_1_9B48(HUPROCESS *objman, M774DESC *desc)
{
    OMOBJ *obj;
    s32 model;
    M774SCENE *work;
    M774SCENE *work2;
    M774MOT *mot;
    s32 i;
    s32 j;
    s32 dataNum;

    for (i = 0; i < desc->count; i++) {
        obj = omAddObjEx(objman, 0xC, 1, 7, 0, desc->func);
        fn_1_9DA0(obj);
        work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M774SCENE), HU_MEMNUM_OVL);
        obj->data = work;
        memset(work, 0, sizeof(M774SCENE));
        obj->stat |= 0x100;
        work2 = work;
        work->desc = desc;
        work->index = desc->id + i;
        work2->motion = -1;
        for (j = 0; j < 1; j++) {
            obj->mdlId[j] = -1;
        }
        for (j = 0; j < 7; j++) {
            obj->mtnId[j] = -1;
        }
        if (desc->dataNum >= 0) {
            if (desc->type != 0) {
                model = fn_1_5C00(desc->dataNum);
            } else {
                model = (s16)Hu3DModelCreate(HuDataSelHeapReadNum(desc->dataNum, HU_MEMNUM_OVL, HEAP_DATA));
            }
        } else {
            model = -1;
        }
        obj->mdlId[0] = model;
        mot = desc->motions;
        if (mot != NULL) {
            for (j = 0; j < 7;) {
                dataNum = mot->dataNum;
                if (dataNum == -2) {
                    break;
                }
                if (dataNum != -1) {
                    obj->mtnId[j] = fn_1_5D08(model, dataNum);
                }
                j++;
                mot++;
            }
        }
        if (desc->pos != NULL) {
            work2->pos = *desc->pos;
        }
        work->startPos = work2->pos;
        work2->rot.y = desc->rotY;
        if (model >= 0) {
            Hu3DModelLayerSet(model, desc->layer);
            Hu3DModelAttrSet(model, desc->attr);
            switch (desc->shadow) {
                case 1:
                    Hu3DModelShadowSet(model);
                    break;
                case 2:
                    Hu3DModelShadowMapSet(model);
                    break;
            }
        }
    }
}

/* Add obj to the scene object list. */
void fn_1_9DA0(OMOBJ *obj)
{
    s32 i;
    OMOBJ **p;

    p = lbl_1_bss_13F0;
    for (i = 0; i < 0x80; i++, p++) {
        if (*p == NULL) {
            *p = obj;
            break;
        }
    }
}

/* Find the scene object with the given kind and index. */
#pragma auto_inline on
OMOBJ *fn_1_9DF4(s32 kind, s32 index)
{
    OMOBJ *obj;
    OMOBJ **p;
    M774SCENE *work;
    s32 i;

    p = lbl_1_bss_13F0;
    for (i = 0; i < 0x80; i++, p++) {
        obj = *p;
        if (obj != NULL) {
            work = obj->data;
            if (work->desc->kind == kind && work->index == index) {
                return obj;
            }
        }
    }
    return NULL;
}
#pragma auto_inline off

/* Starts scene object motion number `motion` (from its description), -1 clears it. */
void fn_1_9E7C(OMOBJ *obj, s32 motion)
{
    M774SCENE *scene = obj->data;
    M774SCENE *scene2 = scene;
    s32 model;
    s32 mot;
    M774MOT *m;
    u32 attr;

    if (motion == -1) {
        scene2->motion = -1;
    } else if (scene2->motion != motion && motion < 7) {
        mot = obj->mtnId[motion];
        scene->unk1E4 = 0;
        scene2->unk13C = 0;
        if (mot == -1) {
            scene2->motion = -1;
        } else {
            model = *obj->mdlId;
            m = &scene->desc->motions[motion];
            attr = m->attr;
            scene2->attr = attr;
            if (scene2->motion < 0 || 0.0 == m->speed || fn_1_1724(4) != 0) {
                Hu3DMotionSet(model, mot);
                Hu3DModelAttrSet(model, attr);
            } else {
                attr &= ~0x40000001;
                Hu3DMotionShiftSet(model, mot, 0.0f, 60.0f * m->speed, attr);
            }
            if (attr & 0x40000004) {
                Hu3DMotionTimeSet(model, Hu3DMotionMotionMaxTimeGet(mot));
            }
            scene2->motion = motion;
        }
    }
}

#pragma auto_inline on
s32 fn_1_9FE4(OMOBJ *obj)
{
    M774RACER *racer = obj->data;
    M774RACER *racer2 = racer;
    s32 model = *obj->mdlId;

    if (racer2->motion == -1) {
        return 1;
    }
    if (Hu3DMotionEndCheck(model)) {
        if ((s16)Hu3DMotionShiftIDGet(model) < 0) {
            return 1;
        }
    }
    return 0;
}
#pragma auto_inline off

/* Scene object motion state update. */
#pragma auto_inline on
void fn_1_A078(OMOBJ *obj)
{
    M774SCENE *scene = obj->data;
    M774SCENE *scene2 = scene;
    s32 model = *obj->mdlId;

    if (scene2->attr & 0x40000001) {
        if ((s16)Hu3DMotionShiftIDGet(model) < 0) {
            Hu3DModelAttrSet(model, 0x40000001);
            scene2->attr &= ~0x40000001;
        }
    }
    if (scene2->unk180 != 0) {
        if (fn_1_9FE4(obj) != 0) {
            scene2->unk180 = 0;
        }
    }
}
#pragma auto_inline off

/* Applies the scene object transform to its model. */
void fn_1_A178(OMOBJ *obj)
{
    M774SCENE *scene = obj->data;
    M774SCENE *scene2 = scene;
    s32 model = *obj->mdlId;
    f32 rx = scene2->rot.x;
    f32 ry;
    f32 rz;
    f32 rxMod;
    f32 rxMod2;
    f32 ryMod;
    f32 ryMod2;
    f32 rzMod;
    f32 rzMod2;

    rxMod = fmod(rx, 360.0);
    rxMod2 = rxMod;
    scene2->rot.x = rxMod2;
    ry = scene2->rot.y;
    ryMod = fmod(ry, 360.0);
    ryMod2 = ryMod;
    scene2->rot.y = ryMod2;
    rz = scene2->rot.z;
    rzMod = fmod(rz, 360.0);
    rzMod2 = rzMod;
    scene2->rot.z = rzMod2;
    Hu3DModelPosSetV(model, &scene2->pos);
    Hu3DModelRotSetV(model, &scene2->rot);
    scene->unk1E4++;
}

/* Reads the position and rotation of a named object in a model (either output may be NULL). */
void fn_1_A2E8(s32 model, char *name, Vec *pos, Vec *rot)
{
    M774HSFOBJ *hobj = (M774HSFOBJ *)Hu3DModelObjPtrGet(model, name);

    if (hobj != NULL) {
        if (pos != NULL) {
            pos->x = hobj->pos.x;
            pos->y = hobj->pos.y;
            pos->z = hobj->pos.z;
        }
        if (rot != NULL) {
            rot->x = hobj->rot.x;
            rot->y = hobj->rot.y;
            rot->z = hobj->rot.z;
        }
    }
}

void fn_1_A394(OMOBJ *obj)
{
}

/* Returns 1 if the world position projects inside the vertical screen range. */
#pragma auto_inline on
s32 fn_1_A398(s32 cam, Vec *pos)
{
    Vec screen;

    Hu3D3Dto2D(pos, cam, &screen);
    if (screen.y < 0.0) {
        return 0;
    }
    if (screen.y > 480.0f) {
        return 0;
    }
    return 1;
}
#pragma auto_inline off

/* Returns 1 if any of the 8 sample points around pos projects inside the vertical screen range. */
#pragma auto_inline on
s32 fn_1_A414(s32 cam, Vec *pos, f32 sy, f32 sz)
{
    static const Vec offsets[8] = {
        { 0.0f, 0.0f, -1.0f }, { 0.0f, 0.0f, -0.4f }, { 0.0f, 0.0f, 0.4f }, { 0.0f, 0.0f, 1.0f },
        { 0.0f, 1.0f, -1.0f }, { 0.0f, -1.0f, -1.0f }, { 0.0f, 1.0f, 1.0f }, { 0.0f, -1.0f, 1.0f },
    };
    const Vec *off = offsets;
    Vec p;
    s32 n = 8;
    s32 i;

    for (i = 0; i < n; i++, off++) {
        p.x = pos->x;
        p.y = pos->y + off->y * sy;
        p.z = pos->z + off->z * sz;
        if (fn_1_A398(cam, &p) != 0) {
            return 1;
        }
    }
    return 0;
}
#pragma auto_inline off

/* Removes cameras from the mask that cannot see the point (checked per camera bit). */
#pragma auto_inline on
u32 fn_1_A518(u32 mask, Vec *pos, f32 sy, f32 sz)
{
    u32 bit = 1;
    s32 i;

    mask &= fn_1_3094();
    for (i = 0; i < 16; i++, bit <<= 1) {
        if (bit & mask) {
            if (fn_1_A414(bit, pos, sy, sz) == 0) {
                mask &= ~bit;
            }
        }
    }
    return mask;
}
#pragma auto_inline off

/* Scene object init: shows the model on the right camera and sets the update function. */
void fn_1_A658(OMOBJ *obj)
{
    M774SCENE *scene = obj->data;
    M774SCENE *scene2 = scene;
    s32 model = *obj->mdlId;

    Hu3DModelAttrSet(model, 0x4000);
    if (scene->desc->kind == 0) {
        scene2->camMask = fn_1_1774(scene->index % 2);
        Hu3DModelCameraSet(model, scene2->camMask);
    } else {
        scene2->camMask = 0xFFFF;
    }
    if (scene->index == 0) {
        fn_1_1F24(model, NULL, 1);
    }
    obj->objFunc = fn_1_A728;
}

/*
 * Scene object update: toggles the shadow map of the kind 0 objects by the racer's Z zone, and
 * limits which cameras see the object (a box centered on its zone, checked with fn_1_A518).
 */
void fn_1_A728(OMOBJ *obj)
{
    M774SCENE *scene = obj->data;
    M774SCENE *scene2 = scene;
    s32 model = *obj->mdlId;
    s32 index = scene->index;
    M774ZONE *zone;
    Vec pos;
    s32 racer;
    s32 visible;
    f32 halfX;
    f32 halfZ;
    u32 mask;

    if (scene->desc->kind == 0) {
        index = scene->index / 2;
    }
    if (scene->desc->kind == 0) {
        racer = scene->index % 2;
        fn_1_1C04(racer, &pos);
        for (zone = lbl_1_data_5C4; zone->kind >= 0; zone++) {
            if (scene->desc->kind == zone->kind && index == zone->index) {
                visible = 1;
                if (pos.z < zone->zMin - 200.0) {
                    visible = 0;
                }
                if (pos.z > 200.0 + zone->zMax) {
                    visible = 0;
                }
                if (visible != scene->shadowOn) {
                    if (visible != 0) {
                        Hu3DModelShadowMapSet(model);
                    } else {
                        Hu3DModelShadowMapReset(model);
                    }
                    scene->shadowOn = visible;
                }
                break;
            }
        }
    }
    if (fn_1_1724(3) != 0) {
        Hu3DModelCameraSet(model, scene2->camMask & 1);
        return;
    }
    for (zone = lbl_1_data_5C4; zone->kind >= 0; zone++) {
        if (scene->desc->kind == zone->kind && index == zone->index) {
            pos.x = 0.0f;
            pos.y = (zone->xMax + zone->xMin) / 2.0f;
            pos.z = (zone->zMin + zone->zMax) / 2.0f;
            halfX = 0.5 * (zone->xMax - zone->xMin);
            halfZ = 0.6 * (zone->zMax - zone->zMin);
            mask = fn_1_A518(scene2->camMask, &pos, halfX, halfZ);
            Hu3DModelCameraSet(model, mask);
            return;
        }
    }
}

const M774WALLTPL lbl_1_rodata_380 = {
    0x00000001, 0x0000002F, 0x00000001, 0x00000000, 0x0000000B, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x3F, 0x00, 0x00, 0x00, NULL, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
static const s32 lbl_1_rodata_3E0[4] = { 0x00980012, 0x00980014, 0x00980016, 0x00980018 };
static const s32 lbl_1_rodata_3F0[4] = { 0x00980013, 0x00980015, 0x00980017, 0x00980019 };
const f32 lbl_1_rodata_400[] = {
    0.0f, 1285.0f, 949.0f, 622.0f,
};
static const Vec lbl_1_rodata_410[2] = {
    -250.0f, 0.0f, 250.0f, 250.0f, 0.0f, 250.0f,
};
static const Vec lbl_1_rodata_428[2] = {
    -250.0f, 0.0f, 2750.0f, 250.0f, 0.0f, 2750.0f,
};
static const Vec lbl_1_rodata_440[2] = {
    -250.0f, 0.0f, 5250.0f, 250.0f, 0.0f, 5250.0f,
};
static const Vec lbl_1_rodata_458[2] = {
    -250.0f, 0.0f, 7750.0f, 250.0f, 0.0f, 7750.0f,
};
static const s32 lbl_1_rodata_470[4] = { 2, 2, 2, 2 };
static const M774PATHSEG lbl_1_rodata_480[2] = {
    -100.0f, 0.0f, 1950.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, -100.0f, 0.0f, 0.0f, 0x00000000,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};
static const M774PATHSEG lbl_1_rodata_4E0[2] = {
    100.0f, 0.0f, 0.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 100.0f, 0.0f, 1950.0f, 0x00000000,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};
static const M774PATHSEG lbl_1_rodata_540[4] = {
    100.0f, 0.0f, 0.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 100.0f, 0.0f, 1180.0f, 0x00000001,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    -100.0f, 0.0f, 1180.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, -100.0f, 0.0f, 0.0f, 0x00000000,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};
static const M774PATHSEG lbl_1_rodata_600[4] = {
    -100.0f, 0.0f, 1950.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, -100.0f, 0.0f, 1390.0f, 0x00000001,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    100.0f, 0.0f, 1390.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 100.0f, 0.0f, 1950.0f, 0x00000000,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};
static const M774PATHSEG lbl_1_rodata_6C0[4] = {
    100.0f, 0.0f, 0.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 100.0f, 0.0f, 844.0f, 0x00000001,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    -100.0f, 0.0f, 844.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, -100.0f, 0.0f, 0.0f, 0x00000000,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};
static const M774PATHSEG lbl_1_rodata_780[4] = {
    -100.0f, 0.0f, 1950.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, -100.0f, 0.0f, 1054.0f, 0x00000001,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    100.0f, 0.0f, 1054.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 100.0f, 0.0f, 1950.0f, 0x00000000,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};
static const M774PATHSEG lbl_1_rodata_840[4] = {
    100.0f, 0.0f, 0.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 100.0f, 0.0f, 517.0f, 0x00000001,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    -100.0f, 0.0f, 517.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, -100.0f, 0.0f, 0.0f, 0x00000000,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};
static const M774PATHSEG lbl_1_rodata_900[4] = {
    -100.0f, 0.0f, 1950.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, -100.0f, 0.0f, 727.0f, 0x00000001,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    100.0f, 0.0f, 727.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 100.0f, 0.0f, 1950.0f, 0x00000000,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};
static const s32 lbl_1_rodata_9C0[2] = {
    0x00000002, 0x00000002,
};
static const s32 lbl_1_rodata_9C8[2] = {
    0x00000004, 0x00000004,
};
static const s32 lbl_1_rodata_9D0[2] = {
    0x00000004, 0x00000004,
};
static const s32 lbl_1_rodata_9D8[2] = {
    0x00000004, 0x00000004,
};
static const s32 lbl_1_rodata_9E0[4] = { 2, 2, 2, 2 };
const M774WALLTPL lbl_1_rodata_9F0 = {
    0x00000001, 0x0000004F, 0x00000002, 0x00000000, 0x0000000B, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x3F, 0x00, 0x00, 0x00, NULL, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
M774PARAMS lbl_1_data_26C = {
    70.0f, 200.0f, 10.0f, 20.0f, -1.5f, 0x00000000, 0x00000003, 1.8f,
    0x00000004, 1.2f, 0x00000001, 0x00000005, 0x00000006, 0.0f,
};
M774MOT lbl_1_data_2A4[8] = {
    { 0x980001, 0.2f, 0x40000001 },
    { 0x980004, 0.2f, 0 },
    { -1, 0.0f, 0 },
    { 0x980002, 0.2f, 0x40000001 },
    { 0x980003, 0.2f, 0x40000001 },
    { 0x980005, 0.2f, 0 },
    { 0x980006, 0.2f, 0 },
    { -2, 0.0f, 0 },
};
M774DESC lbl_1_data_304[16] = {
    { 2, 1, 0, 0, 3, 0x40000001, 0, 0x980009, NULL, NULL, 0.0f, fn_1_A658 },
    { 2, 1, 0, 2, 3, 0x40000001, 0, 0x98000A, NULL, NULL, 0.0f, fn_1_A658 },
    { 2, 1, 0, 4, 3, 0x40000001, 0, 0x98000B, NULL, NULL, 0.0f, fn_1_A658 },
    { 2, 1, 0, 6, 3, 0x40000001, 0, 0x98000C, NULL, NULL, 0.0f, fn_1_A658 },
    { 2, 0, 0, 8, 3, 0x40000001, 0, 0x98000D, NULL, NULL, 0.0f, fn_1_A658 },
    { 1, 0, 3, 0, 3, 0x40000040, 0, 0x98000E, NULL, NULL, 0.0f, fn_1_A658 },
    { 1, 0, 1, 0, 0, 0x40000001, 0, 0x98000F, NULL, NULL, 0.0f, fn_1_A658 },
    { 1, 0, 2, 0, 7, 0x40000001, 0, 0x980010, NULL, NULL, 0.0f, fn_1_A658 },
    { 1, 0, 2, 4, 7, 0x40000001, 0, 0x980011, NULL, NULL, 0.0f, fn_1_A658 },
    { 1, 0, 7, 0, 3, 0x00000000, 0, 0xFFFFFFFF, NULL, NULL, 0.0f, fn_1_AAB4 },
    { 1, 0, 8, 0, 3, 0x00000000, 0, 0xFFFFFFFF, NULL, NULL, 0.0f, fn_1_ABD8 },
    { 4, 1, 4, 0, 3, 0x00000000, 0, 0x98001A, NULL, NULL, 0.0f, fn_1_B9D0 },
    { 2, 1, 5, 0, 0, 0x00000000, 0, 0x98001B, NULL, NULL, 0.0f, fn_1_BB24 },
    { 2, 1, 6, 0, 0, 0x00000000, 0, 0x98001C, NULL, NULL, 0.0f, fn_1_C030 },
    { 1, 0, 9, 0, 4, 0x00000000, 1, 0x980000, lbl_1_data_2A4, NULL, 0.0f, fn_1_C520 },
    { -1 },
};
M774ZONE lbl_1_data_5C4[] = {
    0x00000000, 0x00000000, 500.0f, -700.0f, -500.0f, 250.0f, 0x00000000, 0x00000001,
    500.0f, -700.0f, 2200.0f, 2750.0f, 0x00000000, 0x00000002, 500.0f, -700.0f,
    4700.0f, 5250.0f, 0x00000000, 0x00000003, 500.0f, -700.0f, 7200.0f, 7750.0f,
    0x00000000, 0x00000004, 500.0f, -700.0f, 9700.0f, 11500.0f, 0x00000003, 0x00000000,
    500.0f, -700.0f, 9700.0f, 11500.0f, 0x00000002, 0x00000000, 500.0f, -700.0f,
    -500.0f, 250.0f, 0x00000002, 0x00000004, 500.0f, -700.0f, 9700.0f, 11500.0f,
    0xFFFFFFFF, 0x00000000, 0.0f, 0.0f, 0.0f, 0.0f,
};
static M774PATHSEG lbl_1_data_69C[6] = {
    -350.0f, 0.0f, 250.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, -420.0f, 0.0f, 250.0f, 0x00000001,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    -420.0f, 0.0f, -400.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 420.0f, 0.0f, -400.0f, 0x00000001,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    420.0f, 0.0f, 250.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 350.0f, 0.0f, 250.0f, 0x00000000,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};
static M774PATHSEG lbl_1_data_7BC[2] = {
    150.0f, 0.0f, 250.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, -150.0f, 0.0f, 250.0f, 0x00000000,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};
static M774PATHSEG lbl_1_data_81C[4] = {
    -350.0f, 0.0f, 2750.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, -420.0f, 0.0f, 2750.0f, 0x00000001,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    -420.0f, 0.0f, 2200.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, -350.0f, 0.0f, 2200.0f, 0x00000000,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};
static M774PATHSEG lbl_1_data_8DC[2] = {
    -150.0f, 0.0f, 2200.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 150.0f, 0.0f, 2200.0f, 0x00000000,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};
static M774PATHSEG lbl_1_data_93C[4] = {
    350.0f, 0.0f, 2200.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 420.0f, 0.0f, 2200.0f, 0x00000001,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    420.0f, 0.0f, 2750.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 350.0f, 0.0f, 2750.0f, 0x00000000,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};
static M774PATHSEG lbl_1_data_9FC[2] = {
    150.0f, 0.0f, 2750.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, -150.0f, 0.0f, 2750.0f, 0x00000000,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};
static M774PATHSEG lbl_1_data_A5C[4] = {
    -350.0f, 0.0f, 5250.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, -420.0f, 0.0f, 5250.0f, 0x00000001,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    -420.0f, 0.0f, 4700.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, -350.0f, 0.0f, 4700.0f, 0x00000000,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};
static M774PATHSEG lbl_1_data_B1C[2] = {
    -150.0f, 0.0f, 4700.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 150.0f, 0.0f, 4700.0f, 0x00000000,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};
static M774PATHSEG lbl_1_data_B7C[4] = {
    350.0f, 0.0f, 4700.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 420.0f, 0.0f, 4700.0f, 0x00000001,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    420.0f, 0.0f, 5250.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 350.0f, 0.0f, 5250.0f, 0x00000000,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};
static M774PATHSEG lbl_1_data_C3C[2] = {
    150.0f, 0.0f, 5250.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, -150.0f, 0.0f, 5250.0f, 0x00000000,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};
static M774PATHSEG lbl_1_data_C9C[4] = {
    -350.0f, 0.0f, 7750.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, -420.0f, 0.0f, 7750.0f, 0x00000001,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    -420.0f, 0.0f, 7200.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, -350.0f, 0.0f, 7200.0f, 0x00000000,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};
static M774PATHSEG lbl_1_data_D5C[2] = {
    -150.0f, 0.0f, 7200.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 150.0f, 0.0f, 7200.0f, 0x00000000,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};
static M774PATHSEG lbl_1_data_DBC[4] = {
    350.0f, 0.0f, 7200.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 420.0f, 0.0f, 7200.0f, 0x00000001,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    420.0f, 0.0f, 7750.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 350.0f, 0.0f, 7750.0f, 0x00000000,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};
static M774PATHSEG lbl_1_data_E7C[2] = {
    150.0f, 0.0f, 7750.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, -150.0f, 0.0f, 7750.0f, 0x00000000,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};
static M774PATHSEG lbl_1_data_EDC[4] = {
    350.0f, 0.0f, 9700.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 350.0f, 0.0f, 11500.0f, 0x00000001,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    -350.0f, 0.0f, 11500.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, -350.0f, 0.0f, 9700.0f, 0x00000000,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};
static M774PATHSEG lbl_1_data_F9C[2] = {
    -150.0f, 0.0f, 9700.0f, 0x00000001, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 150.0f, 0.0f, 9700.0f, 0x00000000,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};
void *lbl_1_data_FFC[16] = {
    (void *)lbl_1_data_69C, (void *)lbl_1_data_7BC, (void *)lbl_1_data_81C, (void *)lbl_1_data_8DC, (void *)lbl_1_data_93C, (void *)lbl_1_data_9FC, (void *)lbl_1_data_A5C, (void *)lbl_1_data_B1C,
    (void *)lbl_1_data_B7C, (void *)lbl_1_data_C3C, (void *)lbl_1_data_C9C, (void *)lbl_1_data_D5C, (void *)lbl_1_data_DBC, (void *)lbl_1_data_E7C, (void *)lbl_1_data_EDC, (void *)lbl_1_data_F9C,
};
static s32 lbl_1_data_103C[2] = {
    0x00000000, 0x00000001,
};
static s32 lbl_1_data_1044[2] = {
    0x00000000, 0x00000001,
};
static s32 lbl_1_data_104C[2] = {
    0x00000000, 0x00000001,
};
static s32 lbl_1_data_1054[2] = {
    0x00000000, 0x00000001,
};
s32 *lbl_1_data_105C[4] = {
    (void *)lbl_1_data_103C, (void *)lbl_1_data_1044, (void *)lbl_1_data_104C, (void *)lbl_1_data_1054,
};
Vec *lbl_1_data_106C[4] = {
    (void *)lbl_1_rodata_410, (void *)lbl_1_rodata_428, (void *)lbl_1_rodata_440, (void *)lbl_1_rodata_458,
};
static M774PATHSEG *lbl_1_data_107C[2] = {
    (void *)lbl_1_rodata_480, (void *)lbl_1_rodata_4E0,
};
static M774PATHSEG *lbl_1_data_1084[2] = {
    (void *)lbl_1_rodata_540, (void *)lbl_1_rodata_600,
};
static M774PATHSEG *lbl_1_data_108C[2] = {
    (void *)lbl_1_rodata_6C0, (void *)lbl_1_rodata_780,
};
static M774PATHSEG *lbl_1_data_1094[2] = {
    (void *)lbl_1_rodata_840, (void *)lbl_1_rodata_900,
};
M774PATHSEG **lbl_1_data_109C[4] = {
    (void *)lbl_1_data_107C, (void *)lbl_1_data_1084, (void *)lbl_1_data_108C, (void *)lbl_1_data_1094,
};
s32 *lbl_1_data_10AC[4] = {
    (void *)lbl_1_rodata_9C0, (void *)lbl_1_rodata_9C8, (void *)lbl_1_rodata_9D0, (void *)lbl_1_rodata_9D8,
};
s32 lbl_1_data_10BC[2] = {
    0x00000750, 0x00000751,
};
f32 lbl_1_data_10C4[5] = {
    -100.0f, 2475.0f, 4975.0f, 7475.0f, 11000.0f,
};

/* Scene object init (kind 7): registers the 16 wall bodies, one per path in lbl_1_data_FFC. */
void fn_1_AAB4(OMOBJ *obj)
{
    M774WALLSLOT *slot = lbl_1_bss_4F0;
    s32 i;

    memset(slot, 0, sizeof(lbl_1_bss_4F0));
    for (i = 0; i < 16; i++) {
        slot->tpl = lbl_1_rodata_380;
        slot->tpl.id += i;
        slot->tpl.path = lbl_1_data_FFC[i];
        fn_1_10FFC((M774BODY *)slot++);
    }
    obj->objFunc = fn_1_AB80;
}

void fn_1_AB80(OMOBJ *obj)
{
}

/* Number of lane obstacles: sum of the per zone counts. */
#pragma auto_inline on
s32 fn_1_AB84(void)
{
    const s32 *p = lbl_1_rodata_470;
    s32 i;
    s32 sum = 0;

    for (i = 0; i < 4; i++) {
        sum += *p++;
    }
    return sum;
}
#pragma auto_inline off

/* Scene object init (type 8): creates the lanes. One zone gets a random obstacle kind (shuffled), each lane gets two
   camera models (the obstacle and its shadow part) and its wall bodies, copied from the path tables and moved to the lane. */
void fn_1_ABD8(OMOBJ *obj)
{
    s32 order[4] = { 0, 1, 2, 3 };
    M774SCENE *scene = obj->data;
    M774LANE *lane;
    s32 j;
    M774LANEVIEW *view;
    s32 *ids;
    s32 i;
    s32 model;
    s32 zone;
    s32 c;
    M774WALLSLOT *wall;
    M774PATHSEG *seg;
    s32 slot;
    s32 k;
    Vec *pos;
    s32 laneNo;
    s32 swap;
    M774PATHSEG *src;
    M774PATHSEG **paths;
    s32 count;
    s32 size;
    s32 n;
    s32 camMask;

    count = fn_1_AB84();
    laneNo = 0;
    size = count * sizeof(M774LANE);
    lane = HuMemDirectMallocNum(HEAP_SYSTEM, size, HU_MEMNUM_OVL);
    scene->lanes = lane;
    memset(lane, 0, size);
    for (c = 0; c < 2; c++) {
        lbl_1_bss_4E8[c] = 0;
    }
    order[0] = 1 + (s32)(3.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF)));
    for (i = 0; i < 10; i++) {
        for (j = 0; j < 4; j++) {
            k = (s32)(4.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF)));
            swap = order[j];
            order[j] = order[k];
            order[k] = swap;
        }
    }
    for (zone = 0; zone < 4; zone++) {
        ids = lbl_1_data_105C[zone];
        for (j = 0; j < lbl_1_rodata_470[zone]; j++) {
            ids[j] = 0;
        }
        ids[0] = order[zone];
        for (i = 0; i < 5; i++) {
            for (j = 0; j < lbl_1_rodata_470[zone]; j++) {
                k = (s32)(lbl_1_rodata_470[zone] * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF)));
                swap = ids[j];
                ids[j] = ids[k];
                ids[k] = swap;
            }
        }
        for (slot = 0; slot < lbl_1_rodata_470[zone]; laneNo++, lane++, slot++) {
            lane->kind = ids[slot];
            lane->pos = lbl_1_data_106C[zone][slot];
            pos = &lane->pos;
            for (c = 0; c < 2; c++) {
                camMask = fn_1_1774(c);
                view = &lane->views[c];

                view->done = 0;
                view->playing = 0;
                view->shadow = 0;
                view->modelA = model = fn_1_5C00(lbl_1_rodata_3E0[lane->kind]);
                Hu3DModelCameraSet(model, camMask);
                Hu3DModelLayerSet(model, 3);
                Hu3DModelPosSetV(model, pos);
                Hu3DModelAttrSet(model, 0x4000);
                Hu3DModelAttrSet(model, 0x40000002);
                view->modelB = model = fn_1_5C00(lbl_1_rodata_3F0[lane->kind]);
                Hu3DModelCameraSet(model, camMask);
                Hu3DModelLayerSet(model, 0);
                Hu3DModelPosSetV(model, pos);
                Hu3DModelAttrSet(model, 0x4000);
                Hu3DModelAttrSet(model, 0x40000002);
                if (lane->kind != 0) {
                    Hu3DMotionStartEndSet(view->modelA, 0.0f, 31.0f);
                    Hu3DMotionStartEndSet(view->modelB, 0.0f, 31.0f);
                }
            }
            wall = lane->walls;
            seg = lane->segs;
            paths = lbl_1_data_109C[lane->kind];
            for (j = 0; j < lbl_1_rodata_9E0[lane->kind]; j++) {
                src = *paths++;
                n = lbl_1_data_10AC[lane->kind][j];

                wall->tpl = lbl_1_rodata_9F0;
                wall->tpl.id += laneNo;
                wall->tpl.path = seg;
                memcpy(seg, src, n * sizeof(M774PATHSEG));
                for (i = 0; i < n; i++, seg++) {
                    PSVECAdd(&seg->pos, pos, &seg->pos);
                }
                fn_1_10FFC((M774BODY *)wall);
                wall++;
            }
        }
    }
    obj->objFunc = fn_1_B260;
}

/* Lane update (type 8): per camera visibility, shadow, and the trigger/hit animation of each obstacle. */
void fn_1_B260(OMOBJ *obj)
{
    M774SCENE *scene = obj->data;
    M774LANE *lane = scene->lanes;
    s32 count = fn_1_AB84();
    s32 i;
    s32 j;
    Vec pos;
    M774LANEVIEW *view;
    s32 modelA;
    s32 modelB;
    u32 mask;
    s32 show;
    s32 shadow;
    f32 fz;

    for (j = 0; j < 2; j++) {
        lbl_1_bss_4E8[j] = 0;
    }
    if (fn_1_1724(3) != 0) {
        for (i = 0; i < count; i++, lane++) {
            for (j = 0; j < 2; j++) {
                view = &lane->views[j];
                Hu3DModelAttrSet(view->modelA, 1);
                Hu3DModelAttrSet(view->modelB, 1);
            }
        }
        return;
    }
    for (i = 0; i < count; i++, lane++) {
        for (j = 0; j < 2; j++) {
            view = &lane->views[j];
            modelA = view->modelA;
            modelB = view->modelB;
            pos = lane->pos;
            pos.y -= 300.0;
            pos.z += 975.0;
            mask = fn_1_A518(fn_1_1774(j), &pos, 400.0f, 1170.0f);
            Hu3DModelCameraSet(modelA, mask);
            Hu3DModelCameraSet(modelB, mask);
            fn_1_1C04(j, &pos);
            show = 1;
            shadow = 1;
            if (fabs(pos.x - lane->pos.x) > 250.0) {
                show = 0;
                shadow = 0;
            }
            fz = fabs(pos.z - (975.0 + lane->pos.z - 30.0));
            if (fz > 905.0) {
                show = 0;
            }
            if (fz > 1175.0) {
                shadow = 0;
            }
            if (fn_1_9978(j) < 0.5) {
                show = 0;
            }
            if (shadow != view->shadow) {
                if (shadow != 0) {
                    Hu3DModelShadowMapSet(modelA);
                } else {
                    Hu3DModelShadowMapReset(modelA);
                }
                view->shadow = shadow;
            }
            if (lane->kind != 0 && view->done == 0 && view->playing == 0) {
                fz = lane->pos.z + lbl_1_rodata_400[lane->kind];
                if (fabs(pos.x - lane->pos.x) < 250.0) {
                    if (fabs(pos.z - fz) < 210.0) {
                        lbl_1_bss_4E8[j] = 1;
                        Hu3DMotionStartEndSet(modelA, 32.0f, 81.0f);
                        Hu3DMotionStartEndSet(modelB, 32.0f, 81.0f);
                        Hu3DMotionTimeSet(modelA, 32.0f);
                        Hu3DMotionTimeSet(modelB, 32.0f);
                        Hu3DModelAttrReset(modelA, 0x40000003);
                        Hu3DModelAttrReset(modelB, 0x40000003);
                        view->playing = 1;
                        HuAudFXPlay(lbl_1_data_10BC[j]);
                    }
                }
            }
            if (view->playing != 0 && Hu3DMotionEndCheck(modelA)) {
                Hu3DMotionStartEndSet(modelA, 82.0f, 114.0f);
                Hu3DMotionStartEndSet(modelB, 82.0f, 114.0f);
                Hu3DMotionTimeSet(modelA, 82.0f);
                Hu3DMotionTimeSet(modelB, 82.0f);
                Hu3DModelAttrSet(modelA, 0x40000002);
                Hu3DModelAttrSet(modelB, 0x40000002);
                view->playing = 0;
                view->done = 1;
            }
            if (view->playing == 0) {
                if (show != 0) {
                    Hu3DModelAttrReset(modelA, 0x40000002);
                    Hu3DModelAttrReset(modelB, 0x40000002);
                    Hu3DModelAttrSet(modelA, 0x40000001);
                    Hu3DModelAttrSet(modelB, 0x40000001);
                } else {
                    Hu3DModelAttrReset(modelA, 0x40000001);
                    Hu3DModelAttrReset(modelB, 0x40000001);
                }
            }
        }
    }
}

/* Scene object init (type 4): places the object at the x = 0 course point. */
void fn_1_B9D0(OMOBJ *obj)
{
    M774SCENE *scene = obj->data;
    M774SCENE *scene2 = scene;
    s32 model = *obj->mdlId;
    Vec *p = lbl_1_data_106C[scene->index];

    scene2->pos.x = 0.0f;
    scene2->pos.y = p->y;
    scene2->pos.z = p->z;
    Hu3DModelPosSetV(model, &scene2->pos);
    obj->objFunc = fn_1_BA60;
}
/* Scene object update (type 4): camera visibility. */
void fn_1_BA60(OMOBJ *obj)
{
    M774SCENE *scene = obj->data;
    M774SCENE *scene2 = scene;
    s32 model = *obj->mdlId;
    Vec v;
    u32 mask;

    v.x = scene2->pos.x;
    v.y = scene2->pos.y - 150.0;
    v.z = scene2->pos.x - 300.0;
    mask = fn_1_19D4(fn_1_3094(), &scene2->pos, NULL, 500.0f, 200.0f, 350.0f);
    Hu3DModelCameraSet(model, mask);
}

/* Scene object init (type 5): random x along the course edge. */
void fn_1_BB24(OMOBJ *obj)
{
    M774SCENE *scene = obj->data;
    M774SCENE *scene2 = scene;
    s32 side;

    s32 model = *obj->mdlId;
    side = scene->index * 2;
    scene2->pos.x = 750.0 * (0.000030517578125 * (f32)(s32)((frand() & 0xFFFF) - 0x8000));
    scene2->pos.y = -420.0f;
    scene2->pos.z = 1150.0 + lbl_1_data_106C[side]->z;
    scene2->rot.z = 90.0f;
    obj->objFunc = fn_1_BC34;
}

/* Scene object update (type 5): drifts along the course, sways and sheds smoke. */
void fn_1_BC34(OMOBJ *obj)
{
    M774SCENE *scene = obj->data;
    M774SCENE *scene2 = scene;
    s32 model = *obj->mdlId;
    f32 angA;
    f32 angB;
    f32 rx;
    f32 ry;
    f32 rz;
    f32 a1;
    f32 a2;
    f32 b1;
    f32 b2;
    f32 rxMod;
    f32 rxMod2;
    f32 ryMod;
    f32 ryMod2;
    f32 rzMod;
    volatile f32 rzMod2; // MATCH HACK
    u32 mask;
    M774SCENE *scene3;
    M774SCENE *scene4;
    s32 model2;

    scene2->pos.x += 2.0;
    if (scene2->pos.x > 1200.0) {
        scene2->pos.x = -1200.0f;
    }
    scene2->rot.x = 8.0 * sin(M_PI * scene->angA / 180.0);
    scene2->rot.z = 90.0 + 8.0 * sin(M_PI * scene->angB / 180.0);
    angA = 2.5 + scene->angA;
    a1 = fmod(angA, 360.0);
    a2 = a1;
    scene->angA = a2;
    angB = 2.0 + scene->angB;
    b1 = fmod(angB, 360.0);
    b2 = b1;
    scene->angB = b2;
    mask = fn_1_19D4(fn_1_3094(), &scene2->pos, NULL, 200.0f, 200.0f, 200.0f);
    Hu3DModelCameraSet(model, mask);
    if (--scene->timer <= 0) {
        scene->timer = (s32)(45.0 + 6.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF)));
        fn_1_F1C4(&scene2->pos, 70.0f, 1.0f, 0.03f, 0x80);
    }
    scene3 = obj->data;
    scene4 = scene3;
    model2 = *obj->mdlId;
    rx = scene4->rot.x;
    rxMod = fmod(rx, 360.0);
    rxMod2 = rxMod;
    scene4->rot.x = rxMod2;
    ry = scene4->rot.y;
    ryMod = fmod(ry, 360.0);
    ryMod2 = ryMod;
    scene4->rot.y = ryMod2;
    rz = scene4->rot.z;
    rzMod = fmod(rz, 360.0);
    rzMod2 = rzMod;
    scene4->rot.z = rzMod2;
    Hu3DModelPosSetV(model2, &scene4->pos);
    Hu3DModelRotSetV(model2, &scene4->rot);
    scene3->unk1E4++;
}

/* Scene object init (type 6): random x along the course edge. */
void fn_1_C030(OMOBJ *obj)
{
    M774SCENE *scene = obj->data;
    M774SCENE *scene2 = scene;
    s32 side;

    s32 model = *obj->mdlId;
    side = scene->index * 2 + 1;
    scene2->pos.x = 750.0 * (0.000030517578125 * (f32)(s32)((frand() & 0xFFFF) - 0x8000));
    scene2->pos.y = -420.0f;
    scene2->pos.z = 1150.0 + lbl_1_data_106C[side]->z;
    obj->objFunc = fn_1_C134;
}

/* Scene object update (type 6): drifts along the course, sways and sheds smoke. */
void fn_1_C134(OMOBJ *obj)
{
    M774SCENE *scene = obj->data;
    M774SCENE *scene2 = scene;
    s32 model = *obj->mdlId;
    f32 angA;
    f32 angB;
    f32 rx;
    f32 ry;
    f32 rz;
    f32 a1;
    f32 a2;
    f32 b1;
    f32 b2;
    f32 rxMod;
    f32 rxMod2;
    f32 ryMod;
    f32 ryMod2;
    f32 rzMod;
    volatile f32 rzMod2; // MATCH HACK
    u32 mask;
    M774SCENE *scene3;
    M774SCENE *scene4;
    s32 model2;

    scene2->pos.x += 2.0;
    if (scene2->pos.x > 1200.0) {
        scene2->pos.x = -1200.0f;
    }
    scene2->rot.x = 8.0 * sin(M_PI * scene->angA / 180.0);
    scene2->rot.z = 4.0 * sin(M_PI * scene->angB / 180.0);
    angA = 2.5 + scene->angA;
    a1 = fmod(angA, 360.0);
    a2 = a1;
    scene->angA = a2;
    angB = 2.0 + scene->angB;
    b1 = fmod(angB, 360.0);
    b2 = b1;
    scene->angB = b2;
    mask = fn_1_19D4(fn_1_3094(), &scene2->pos, NULL, 200.0f, 200.0f, 200.0f);
    Hu3DModelCameraSet(model, mask);
    if (--scene->timer <= 0) {
        scene->timer = (s32)(45.0 + 6.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF)));
        fn_1_F1C4(&scene2->pos, 70.0f, 1.0f, 0.03f, 0x80);
    }
    scene3 = obj->data;
    scene4 = scene3;
    model2 = *obj->mdlId;
    rx = scene4->rot.x;
    rxMod = fmod(rx, 360.0);
    rxMod2 = rxMod;
    scene4->rot.x = rxMod2;
    ry = scene4->rot.y;
    ryMod = fmod(ry, 360.0);
    ryMod2 = ryMod;
    scene4->rot.y = ryMod2;
    rz = scene4->rot.z;
    rzMod = fmod(rz, 360.0);
    rzMod2 = rzMod;
    scene4->rot.z = rzMod2;
    Hu3DModelPosSetV(model2, &scene4->pos);
    Hu3DModelRotSetV(model2, &scene4->rot);
    scene3->unk1E4++;
}

/* CPU racer init: racer 1, a COM controlled racer with scene object storage. */
void fn_1_C520(OMOBJ *obj)
{
    M774SCENE *scene = obj->data;
    M774RACER *racer = (M774RACER *)scene;
    M774PARAMS *params = &racer->params;
    s32 model = *obj->mdlId;
    M774BODY *body;

    obj->work[0] = 1;
    racer->racerNo = 1;
    racer->side = 0;
    racer->slot = 1;
    racer->iscom = 1;
    racer->dif = 4;
    racer->camMask = fn_1_1774(racer->racerNo);
    Hu3DModelCameraSet(model, racer->camMask);
    racer->params = lbl_1_data_26C;
    body = &racer->body;
    body->active = 1;
    body->mask = fn_1_1790(racer->racerNo) | 0x80 | 0x60;
    body->type = 3;
    body->id = 0;
    body->kind = 0;
    body->obj = obj;
    body->update = fn_1_CD34;
    body->hit = fn_1_91D0;
    body->pos = &racer->pos;
    body->vel = &racer->vel;
    body->radius = params->unk0;
    body->unk4C = 0.0f;
    body->height = racer->params.height;
    body->unk54 = 0.0f;
    fn_1_10F84(body);
    fn_1_7BF8(racer);
    scene->startPos = racer->pos;
    fn_1_1C68(obj->work[0], racer->racerNo, 0xF);
    fn_1_9E7C(obj, 0);
    obj->objFunc = fn_1_C70C;
}

/* CPU racer update: runs the state handler, applies velocity, then motion and camera. */
void fn_1_C70C(OMOBJ *obj)
{
    M774SCENE *scene = obj->data;
    M774RACER *racer = (M774RACER *)scene;
    s32 side = scene->index & 1;
    s32 model = *obj->mdlId;

    fn_1_9820(racer);
    fn_1_8BA4(racer);
    racer->motionEnd = fn_1_9FE4(obj);
    switch (scene->cpuState) {
        case 0:
            if (fn_1_8240(racer) != 0) {
                scene->cpuState++;
                racer->step = 0;
            }
            break;
        case 1:
            if (fn_1_8360(racer) != 0) {
                scene->cpuState++;
                racer->step = 0;
            }
            break;
        case 2:
            if (fn_1_8714(racer) != 0) {
                scene->cpuState++;
                racer->step = 0;
            }
            break;
        case 3:
            if (fn_1_C97C(racer) != 0) {
                scene->cpuState++;
                racer->step = 0;
            }
            break;
    }
    fn_1_CCCC(obj);
    PSVECAdd(&racer->pos, &racer->vel, &racer->pos);
    fn_1_A078(obj);
    fn_1_CA88(obj);
}

/* CPU racer finish state: plays the win or lose motion, then waits 120 frames. */
s32 fn_1_C97C(M774RACER *racer)
{
    M774PARAMS *params = &racer->params;
    s32 done = 0;

    switch (racer->step) {
        case 0:
            if (fn_1_1C50(racer->racerNo) >= 0) {
                fn_1_8BC0(racer, params->motWin, 1.0f);
            } else {
                fn_1_8BC0(racer, params->motLose, 1.0f);
            }
            racer->step++;
            racer->timer = 0;
        case 1:
            if (fn_1_1C50(racer->racerNo) >= 0 && racer->timer == 0x4E) {
                fn_1_52AC(0x32D, &racer->pos);
            }
            if (++racer->timer < 0x78) {
                break;
            }
            racer->step++;
            racer->timer = 0;
        default:
            done = 1;
            break;
    }
    return done;
}

/* Spawns dust puffs behind a racer every 40 units travelled. */
void fn_1_CA88(OMOBJ *obj)
{
    M774RACER *racer = obj->data;
    M774RACER *racer2 = racer;
    f32 dist = 40.0f;
    f32 ang;
    Vec pos;
    Vec vel;

    racer2->dust += PSVECMag(&racer2->vel);
    if (racer2->dust > dist) {
        racer2->dust -= dist;
        if (racer2->dust > dist) {
            racer2->dust = dist;
        }
        dist = 120.0 + 20.0 * (0.000030517578125 * (f32)(s32)((frand() & 0xFFFF) - 0x8000));
        ang = 180.0 + racer2->rot.y + 30.0 * (0.000030517578125 * (f32)(s32)((frand() & 0xFFFF) - 0x8000));
        pos.x = racer2->pos.x + dist * sin(M_PI * ang / 180.0);
        pos.y = 8.0 + racer2->pos.y;
        pos.z = racer2->pos.z + dist * cos(M_PI * ang / 180.0);
        vel.x = 0.0f;
        vel.y = 1.0f;
        vel.z = 0.0f;
        fn_1_EDB0(racer2->racerNo, &pos, &vel);
    }
}

void fn_1_CCCC(OMOBJ *obj)
{
    M774RACER *racer = obj->data;
    M774RACER *racer2 = racer;

    if (racer2->reqMotion != -1) {
        fn_1_9E7C(obj, racer2->reqMotion);
        Hu3DMotionSpeedSet(*obj->mdlId, racer2->reqSpeed);
    }
}

void fn_1_CD34(OMOBJ *obj)
{
    M774RACER *racer = obj->data;
    M774RACER *racer2 = racer;
    s32 model = *obj->mdlId;
    Vec pos;

    if (fn_1_1724(3) != 0) {
        racer2->camMask = 1;
        Hu3DModelCameraSet(model, racer2->camMask);
    }
    fn_1_9854(racer2, model);
    pos = racer2->pos;
    fn_1_1BD8(racer2->racerNo, &pos);
}

/* Picks the next lane target ahead of (right != 0) or behind pos, left or right by sign of x. */
void fn_1_CDDC(Vec *pos, f32 x, s32 right, Vec *out)
{
    s32 n = 4;
    f32 *p;
    f32 lim;
    f64 xv;
    s32 i;

    if (right != 0) {
        p = lbl_1_data_10C4;
        lim = pos->z + 100.0;
        for (i = 0; i < n; i++, p++) {
            if (lim < *p) {
                break;
            }
        }
    } else {
        p = &lbl_1_data_10C4[n];
        lim = pos->z - 100.0;
        for (i = 0; i < n; i++, p--) {
            if (lim > *p) {
                break;
            }
        }
    }
    if (x < 0.0f) {
        xv = -250.0;
    } else {
        xv = 250.0;
    }
    out->x = xv;
    out->y = 0.0f;
    out->z = *p;
}

/* Unused: the original has these 8 zero bytes after fn_1_CDDC's constants. */
const f64 lbl_1_rodata_B98 = 0.0;
/* Returns 1 if pos is close (x within 250, z within radius) to any obstacle of the lane object. */
s32 fn_1_CF10(Vec *pos, f32 radius)
{
    s32 hit;
    M774SCENE *scene;
    OMOBJ *found;
    M774LANE *lane;
    s32 count;
    s32 i;
    f32 zc;

    hit = 0;
    found = fn_1_9DF4(8, 0);
    if (found != NULL) {
        scene = found->data;
        lane = scene->lanes;
        count = fn_1_AB84();
        for (i = 0; i < count; i++, lane++) {
            if (lane->kind != 0) {
                if (!(fabs(pos->x - lane->pos.x) > 250.0)) {
                    zc = lane->pos.z + lbl_1_rodata_400[lane->kind];
                    if (!(fabs(pos->z - zc) > radius)) {
                        hit = 1;
                        break;
                    }
                }
            }
        }
    }
    return hit;
}

s32 fn_1_D0E8(s32 idx)
{
    return lbl_1_bss_4E8[idx];
}
