/* m723: the target houses and the stage they drift on. */
#define MATH_CPLUSPLUS_INLINE /* sqrtf as the C++ files of the original have it */
#include "REL/m723dll.h"

extern M723VFUNC lbl_1_data_3B8[3];
extern M723VFUNC lbl_1_data_3C4[3];
extern u8 lbl_1_bss_F8;

void *fn_1_DA54(void *self, s16 volatile idx, s16 *mdls, Vec pos)
{
    s32 i;

    fn_1_3A0(&((M723HOUSE *)self)->base, 0x66, 0, 0);
    ((M723HOUSE *)self)->base.vtbl = lbl_1_data_3C4;
    memset(((M723HOUSE *)self)->mdls, 0, 0x6C);
    ((M723HOUSE *)self)->idx = idx;
    for (i = 0; i < 3; i++) {
        ((M723HOUSE *)self)->mdls[i] = (s16)mdls[i]; // MATCH HACK
    }
    ((M723HOUSE *)self)->pos.x = pos.x;
    ((M723HOUSE *)self)->pos.y = pos.y;
    ((M723HOUSE *)self)->pos.z = pos.z;
    fn_1_DBC8(self);
    return self;
}

void *fn_1_DB2C(void *self, s16 del)
{
    s32 i;

    if (self) {
        ((M723HOUSE *)self)->base.vtbl = lbl_1_data_3C4;
        for (i = 0; i < 16; i++) {
            fn_1_11EC4(((M723HOUSE *)self)->parts[i], 1);
        }
        Hu3DModelKill(((M723HOUSE *)self)->mdl);
        fn_1_458(&((M723HOUSE *)self)->base, 0);
        if (del > 0) {
            fn_1_3AE4(self);
        }
    }
    return self;
}

char lbl_1_data_2C0[17] = "mg723-null-BAL-A";

char lbl_1_data_2D1[17] = "mg723-null-BAL-B";

char lbl_1_data_2E2[18] = "mg723-null-BAL-C";

char *lbl_1_data_2F4[3] = { lbl_1_data_2C0, lbl_1_data_2D1, lbl_1_data_2E2 };

M723DELEGATE lbl_1_data_300 = { 0, -1, fn_1_E45C };

static const s32 lbl_1_rodata_12B0[3] = { 0x5A2, 0x5A1, 0x5A0 };

static const f32 lbl_1_rodata_12BC[3] = { 0.6f, 0.2f, -0.6f };

/* Stage y and z limits. */
const f32 lbl_1_rodata_12C8[2] = { 800.0f, 1650.0f };

const f32 lbl_1_rodata_12D0[2] = { -165.0f, 1750.0f };

/* House setup: place the three house models, create the 16 parts and link the shared model. */
void fn_1_DBC8(M723HOUSE *self)
{
    s32 i;
    s32 j;
    void *part;
    s16 src;
    s16 mdl;

    for (i = 0; i < 3; i++) {
        Hu3DModelAttrReset(self->mdls[i], 1);
        Hu3DModelAttrReset(self->mdls[i], HU3D_MOTATTR_LOOP);
        Hu3DModelLayerSet(self->mdls[i], 3);
        switch (i) {
            case 0:
                Hu3DModelPosSetV(self->mdls[i], &self->pos);
                Hu3DModelShadowMapSet(self->mdls[i]);
                break;
            case 1:
                Hu3DModelPosSetV(self->mdls[i], &self->pos);
            case 2:
                Hu3DModelShadowSet(self->mdls[i]);
                break;
        }
    }
    for (j = 0; j < 16; j++) {
        part = fn_1_3A84(0xB0);
        if (part) {
            part = fn_1_11DCC(part, (s16)self->idx, j); // MATCH HACK
        }
        self->parts[j] = part;
    }
    src = M723GameMdlGet(40);
    mdl = Hu3DModelLink(src);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrReset(mdl, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrReset(mdl, HU3D_MOTATTR_PAUSE);
    Hu3DMotionTimeSet(mdl, 0.0f);
    Hu3DModelLayerSet(mdl, 3);
    self->mdl = mdl;
    self->active = 1;
    M723_SETSTATE(self, lbl_1_data_300);
}

static inline Vec M723BoatAimGet(M723BOAT *boat)
{
    return boat->aim;
}

static inline f32 M723Atan2(f32 y, f32 x)
{
    return atan2(y, x);
}

/* Turn the house toward the aim point of the boat with the same index. */
void fn_1_DDC4(M723HOUSE *self)
{
    Vec pos = self->pos;
    Vec aim = M723BoatAimGet(lbl_1_bss_0.unk14[self->idx]);
    Vec d;
    Vec rot;
    f32 rotY;
    f32 rotZ;

    PSVECSubtract(&aim, &pos, &d);
    rotY = -(57.29578f * M723Atan2(d.z, d.x));
    rotZ = 57.29578f * M723Atan2(d.y, d.x);
    rot.x = 0.0f;
    rot.y = rotY;
    rot.z = rotZ + 10.0f * (rotZ - 15.0f) / 30.0f;
    self->rot.x = rot.x;
    self->rot.y = rot.y;
    self->rot.z = rot.z;
}

char lbl_1_data_30C[14] = "mg723-null_EF";

static inline s32 M723BoatNoGet(M723BOAT *boat)
{
    return boat->p.no;
}

static inline void M723HouseSePlay(M723HOUSE *self, Vec pos)
{
    fn_1_36E4(lbl_1_rodata_12B0[self->idx], M723SePosGet(&pos), 127, 48.0f, 80.0f, 1);
}

/* Launch the next idle part of the house toward `dir`; FALSE when the house is not ready or no part is free. */
u8 fn_1_DFD0(M723HOUSE *self, Vec *dir)
{
    M723PART *part;
    M723PART *p;
    s32 cur;
    s32 i;
    Vec pos;

    if (!self->active) {
        return 0;
    }
    part = NULL;
    cur = self->cur;
    for (i = 0; i < 16; i++) {
        p = self->parts[cur];
        if (!p->show) {
            part = self->parts[cur];
            break;
        }
        cur++;
        cur %= 16;
    }
    cur++;
    cur %= 16;
    self->cur = cur;
    if (!part) {
        return 0;
    }
    Hu3DModelObjPosGet(self->mdls[2], lbl_1_data_30C, &pos);
    fn_1_12180(part, pos, *dir);
    Hu3DMotionTimeSet(self->mdls[2], 0.0f);
    Hu3DModelAttrReset(self->mdls[2], HU3D_MOTATTR_PAUSE);
    Hu3DMotionSpeedSet(self->mdls[2], 1.3333334f);
    Hu3DMotionTimeSet(self->mdl, 0.0f);
    Hu3DModelAttrReset(self->mdl, HU3D_MOTATTR_PAUSE);
    Hu3DModelPosSetV(self->mdl, &pos);
    Hu3DMotionSpeedSet(self->mdl, 1.3333334f);
    self->active = 0;
    omVibrate(M723BoatNoGet(lbl_1_bss_0.unk14[self->idx]), 30, 20, 0);
    if (!lbl_1_bss_F8) {
        M723HouseSePlay(self, pos);
        lbl_1_bss_F8 = 1;
    }
    return 1;
}

u8 fn_1_E23C(u8 *obj)
{
    return obj[0x82];
}

static inline u8 M723PartShown(M723PART *part)
{
    return part->show;
}

static inline void M723PartPosGet(M723PART *part, Vec *out)
{
    Vec pos = part->pos;

    out->x = pos.x;
    out->y = pos.y;
    out->z = pos.z;
}

static inline void M723PartStartGet(M723PART *part, Vec *out)
{
    Vec start = part->start;

    out->x = start.x;
    out->y = start.y;
    out->z = start.z;
}

/* Start position of the first shown part still short of x 2100; FALSE when there is none. */
u8 fn_1_E244(M723HOUSE *self, Vec *out)
{
    s32 i;

    for (i = 0; i < 16; i++) {
        if (M723PartShown(self->parts[i])) {
            Vec pos;

            M723PartPosGet(self->parts[i], &pos);
            if (!(pos.x > 2100.0f)) {
                M723PartStartGet(self->parts[i], out);
                return 1;
            }
        }
    }
    return 0;
}

char lbl_1_data_31A[10] = "null_hou3";

#pragma cplusplus on
/* House per-frame update: run the state, turn the models and mark the house ready when both motions end. */
extern "C" void fn_1_E338(M723HOUSE *self)
{
    Mtx mtx;
    Mtx rot;

    if (self->idx == 0) {
        lbl_1_bss_F8 = 0;
    }
    M723_RUNSTATE(self);
    Hu3DModelRotSet(self->mdls[0], 0.0f, self->rot.y, 0.0f);
    Hu3DModelRotSet(self->mdls[1], 0.0f, self->rot.y, 0.0f);
    Hu3DModelObjMtxGet(self->mdls[1], lbl_1_data_31A, mtx);
    PSMTXRotRad(rot, 'Z', 0.017453292f * self->rot.z);
    PSMTXConcat(mtx, rot, mtx);
    Hu3DModelMtxSet(self->mdls[2], &mtx);
    if (Hu3DMotionEndCheck(self->mdl) && Hu3DMotionEndCheck(self->mdls[2])) {
        self->active = 1;
    }
}
#pragma cplusplus reset

M723DELEGATE lbl_1_data_324 = { 0, -1, fn_1_E7A0 };

/* House start state: tint the house in its player's color at the fade-in, aim at the boat, wait for the main phase. */
void fn_1_E45C(M723HOUSE *self)
{
    switch (MgSeqModeGet()) {
        case 2:
            if (MgSeqFrameNoGet() == 0) {
                Vec colors[4] = {
                    { 1.0f, 0.4f, 0.5f },
                    { 0.5f, 0.75f, 1.0f },
                    { 0.5f, 1.0f, 0.4f },
                    { 1.0f, 0.9f, 0.15f },
                };
                s32 no = M723BoatNoGet(lbl_1_bss_0.unk14[self->idx]);
                s32 i;

                for (i = 1; i < 3; i++) {
                    fn_1_39B8(self->mdls[i], colors[no].x, colors[no].y, colors[no].z);
                }
            }
            break;
        case 5:
            M723_SETSTATE(self, lbl_1_data_324);
            break;
    }
    fn_1_DDC4(self);
}

M723DELEGATE lbl_1_data_330 = { 0, -1, fn_1_E9F8 };

/* House main state: keep aiming at the boat until the finish phase. */
void fn_1_E7A0(M723HOUSE *self)
{
    fn_1_DDC4(self);
    if (MgSeqModeGet() == 6) {
        self->step = 0;
        M723_SETSTATE(self, lbl_1_data_330);
    }
}

/* House finish state: tilt the house when its boat won, hide it otherwise. */
void fn_1_E9F8(M723HOUSE *self)
{
    s32 i;

    switch (self->step) {
        case 0:
            if (M723GameFlag1E() == 1) {
                if (M723GameFlag1D() == 1) {
                    self->rot.x = self->rot.y = self->rot.z = 0.0f;
                    self->rot.z = -15.0f;
                    self->rot.y = -30.0f;
                } else {
                    for (i = 0; i < 3; i++) {
                        Hu3DModelAttrSet(self->mdls[i], 1);
                    }
                }
                self->step++;
            } else {
                fn_1_DDC4(self);
            }
            break;
    }
}

void *fn_1_ECC0(void *self, s16 *mdls)
{
    u8 *data;
    u8 *sub;
    u8 *ents;
    s32 i;

    fn_1_3A0((M723BASE *)self, 0x65, 0, 0);
    ((M723BASE *)self)->vtbl = lbl_1_data_3B8;
    data = (u8 *)self + 0x1C;
    sub = data + 0x58;
    memset(sub + 0xC, 0, 4);
    ents = data + 0x108;
    __construct_array(ents, fn_1_EEDC, fn_1_EE84, 0x70, 3);
    memset((u8 *)self + 0x1C, 0, 0x264);
    for (i = 0; i < 10; i++) {
        ((M723STAGE *)self)->mdls[i] = (s16)mdls[i]; // MATCH HACK
    }
    fn_1_F048(self);
    return self;
}

static inline void *M723ArrDtor(void *self, s16 del)
{
    if (self) {
        __destroy_arr(self, fn_1_EE84, 0x70, 3);
        if (del > 0) {
            fn_1_3AE4(self);
        }
    }
    return self;
}

static inline void *M723Sub0CDtor(void *self, s16 del)
{
    if (self) {
        M723DtorNop((char *)self + 0xC, 0);
        if (del > 0) {
            fn_1_3AE4(self);
        }
    }
    return self;
}

void *fn_1_ED98(void *self, s16 del)
{
    if (self) {
        M723ArrDtor((u8 *)self + 0x108, 0);
        M723Sub0CDtor((u8 *)self + 0x58, 0);
        if (del > 0) {
            fn_1_3AE4(self);
        }
    }
    return self;
}

/* Destructor of an array of three 0x70-byte entries. */
void *fn_1_EE20(void *self, s16 del)
{
    if (self) {
        __destroy_arr(self, fn_1_EE84, 0x70, 3);
        if (del > 0) {
            fn_1_3AE4(self);
        }
    }
    return self;
}

void *fn_1_EE84(void *self, s16 del)
{
    if (self) {
        M723DtorNop((char *)self + 0x20, 0);
        if (del > 0) {
            fn_1_3AE4(self);
        }
    }
    return self;
}

/* Constructor of a 0x70-byte entry: clears the member at 0x20. */
void *fn_1_EEDC(void *self)
{
    memset((char *)self + 0x20, 0, 4);
    return self;
}

void *fn_1_EF18(void *self, s16 del)
{
    if (self) {
        M723DtorNop((char *)self + 0xC, 0);
        if (del > 0) {
            fn_1_3AE4(self);
        }
    }
    return self;
}

void *fn_1_EF70(void *self, s16 volatile del)
{
    s32 i;

    if (self) {
        ((M723STAGE *)self)->base.vtbl = lbl_1_data_3B8;
        for (i = 0; i < 5; i++) {
            Hu3DModelKill(((M723STAGE *)self)->objs[i].mdl);
        }
        if ((u8 *)self + 0x1C) {
            if (((M723STAGE *)self)->ents) {
                __destroy_arr(((M723STAGE *)self)->ents, fn_1_EE84, 0x70, 3);
            }
            /* MATCH HACK */
            if (&((M723STAGE *)self)->sub && &((M723STAGE *)self)->sub.coll) {
                (void)self;
            }
        }
        fn_1_458((M723BASE *)self, 0);
        if (del > 0) {
            fn_1_3AE4(self);
        }
    }
    return self;
}

M723DELEGATE lbl_1_data_33C = { 0, -1, fn_1_10890 };

/* Stage setup: model attributes, the five drifting objects, the collision items and the three entries. */
void fn_1_F048(M723STAGE *self)
{
    s32 i;
    s32 j;
    s32 k;
    s16 mdl;
    Vec v;
    f32 max;
    f32 t;

    for (i = 0; i < 10; i++) {
        switch (i) {
            case 0:
                Hu3DModelAttrReset(self->mdls[i], 1);
                Hu3DModelAttrSet(self->mdls[i], HU3D_MOTATTR_LOOP);
                Hu3DModelShadowSet(self->mdls[i]);
                Hu3DModelLayerSet(self->mdls[i], 1);
                break;
            case 4:
                Hu3DModelLayerSet(self->mdls[i], 1);
                break;
            case 5:
            case 6:
            case 7:
                Hu3DModelAttrSet(self->mdls[i], 1);
                Hu3DModelAttrReset(self->mdls[i], HU3D_MOTATTR_LOOP);
                Hu3DMotionTimeSet(self->mdls[i], 0.0f);
                Hu3DModelLayerSet(self->mdls[i], 3);
                break;
            case 8:
                Hu3DModelAttrSet(self->mdls[i], 1);
                Hu3DModelAttrSet(self->mdls[i], HU3D_MOTATTR_LOOP);
                Hu3DModelLayerSet(self->mdls[i], 1);
                break;
            case 9:
                Hu3DModelAttrSet(self->mdls[i], 1);
                Hu3DModelAttrReset(self->mdls[i], HU3D_MOTATTR_LOOP);
                Hu3DMotionTimeSet(self->mdls[i], 0.0f);
                Hu3DModelTPLvlSet(self->mdls[i], 0.0f);
                break;
            default:
                Hu3DModelAttrReset(self->mdls[i], 1);
                Hu3DModelAttrSet(self->mdls[i], HU3D_MOTATTR_LOOP);
                Hu3DModelShadowSet(self->mdls[i]);
                Hu3DModelLayerSet(self->mdls[i], 3);
                break;
        }
    }
    for (j = 0; j < 5; j++) {
        mdl = Hu3DModelLink(self->mdls[8]);
        Hu3DModelAttrSet(mdl, 1);
        Hu3DModelAttrSet(mdl, HU3D_MOTATTR_LOOP);
        Hu3DModelLayerSet(mdl, 1);
        max = Hu3DMotionMaxTimeGet(mdl);
        Hu3DMotionTimeSet(mdl, max * frandf());
        self->objs[j].mdl = mdl;
        v.x = -100.0f + 200.0f * frandf();
        v.y = 0.0f;
        v.z = -100.0f + 200.0f * frandf();
        M723VecCopy(&self->objs[j].pos, &v);
    }
    Hu3DModelPosGet(self->mdls[0], &self->pos);
    self->sub.a = 1.0f;
    self->sub.b = 0.1f;
    self->sub.coll.active = 0;
    self->sub.coll.mask = 0x40;
    self->sub.coll.unk4 = 0;
    self->sub.coll.unk6 = 0;
    self->sub.coll.hit = 0;
    self->sub.coll.radius = 100.0f;
    self->sub.coll.pos.x = self->pos.x;
    self->sub.coll.pos.y = self->pos.y;
    self->sub.coll.pos.z = self->pos.z;
    fn_1_6E64(lbl_1_bss_0.list, &self->sub.coll);
    {
    s32 masks[3] = { 1, 2, 4 };
    Vec pos;

    t = 60.0f;
    for (k = 0; k < 3; k++, t -= 60.0f) {
        self->ents[k].active = 1;
        self->ents[k].t = t;
        self->ents[k].v = lbl_1_rodata_12BC[k];
        M723VecCopy(&self->ents[k].coll.pos, &pos);
        M723VecCopy(&self->ents[k].start, &pos);
        self->ents[k].coll.active = 0;
        self->ents[k].coll.mask = masks[k];
        self->ents[k].coll.unk4 = 0;
        self->ents[k].coll.unk6 = 0;
        self->ents[k].coll.hit = 0;
        self->ents[k].coll.radius = 80.0f;
        Hu3DModelObjPosGet(self->mdls[k + 1], lbl_1_data_2F4[k], &pos);
        fn_1_6E64(lbl_1_bss_0.list, &self->ents[k].coll);
    }
    }
    self->unk27C = 80.0f;
    self->unk278 = -15.0f;
    self->unk50 = 3;
    M723_SETSTATE(self, lbl_1_data_33C);
}

/* Add a push to the stage current, each axis clamped to 16. */
void fn_1_F654(M723STAGE *self, Vec push)
{
    f32 x;
    f32 z;
    f32 a;

    x = self->flowX + push.y;
    z = self->flowZ + push.z;
    a = M723Abs(x);
    if (a > 16.0f) {
        x /= a;
        x *= 16.0f;
    }
    a = M723Abs(z);
    if (a > 16.0f) {
        z /= a;
        z *= 16.0f;
    }
    self->flowX = x;
    self->flowZ = z;
    self->sub.push = push.y;
}

/* Let the stage current decay; with `drift` set it pulls toward -x once the stage rises above 800. */
void fn_1_F760(M723STAGE *self, u8 drift, f32 rate)
{
    f32 x;
    f32 z;
    f32 a;

    if (drift && self->sub.push > 0.0f) {
        return;
    }
    x = self->flowX;
    z = self->flowZ;
    if (drift) {
        if (self->pos.y > lbl_1_rodata_12C8[0]) {
            x -= 0.5f;
        }
    } else {
        x -= 0.5f * rate;
    }
    if (drift) {
        a = M723Abs(x);
        x /= a;
        a -= 0.1f;
        if (a <= 0.0f) {
            x = 0.0f;
        } else {
            x *= a;
        }
    }
    a = M723Abs(z);
    z /= a;
    a -= 0.1f * rate;
    if (a <= 0.0f) {
        z = 0.0f;
    } else {
        z *= a;
    }
    self->flowX = x;
    self->flowZ = z;
    self->sub.push = 0.0f;
}

/* Move the stage by its current, clamping y and z to their ranges (the current stops at the y limits). */
void fn_1_F914(M723STAGE *self)
{
    self->pos.y += self->flowX;
    if (self->pos.y < lbl_1_rodata_12C8[0]) {
        self->pos.y = lbl_1_rodata_12C8[0];
        self->flowX = 0.0f;
    } else if (self->pos.y > lbl_1_rodata_12C8[1]) {
        self->pos.y = lbl_1_rodata_12C8[1];
        self->flowX = 0.0f;
    }
    self->pos.z += self->flowZ;
    if (self->pos.z < lbl_1_rodata_12D0[0]) {
        self->pos.z = lbl_1_rodata_12D0[0];
    } else if (self->pos.z > lbl_1_rodata_12D0[1]) {
        self->pos.z = lbl_1_rodata_12D0[1];
    }
}

/* Let the speed of each active entry decay toward zero. */
void fn_1_FA00(M723STAGE *self)
{
    s32 i;
    f32 v;
    f32 a;

    for (i = 0; i < 3; i++) {
        if (self->ents[i].active) {
            v = self->ents[i].v;
            a = M723Abs(v);
            v /= a;
            a -= 0.00001f;
            if (a < 0.0f) {
                v = 0.0f;
            } else {
                v *= a;
            }
            self->ents[i].v = v;
        }
    }
}

/* Swing the stage angle back toward zero like a pendulum; reset it once the game has ended. */
void fn_1_FADC(M723STAGE *self)
{
    f32 v;

    if (M723GameFlag1E() == 1) {
        self->sub.a = 0.0f;
    } else {
        v = self->sub.a;
        if (v < -90.0f) {
            v = -90.0f;
        } else if (v > 90.0f) {
            v = 90.0f;
        }
        v = 0.05f * -v / 90.0f;
        v += self->sub.b;
        self->sub.a += v;
        self->sub.b = v;
    }
}

/* Bounce entries that come within 60 of each other: each swaps to the other's speed (signed by the side) and returns to its start t. */
void fn_1_FBC8(M723STAGE *self)
{
    s32 checked[3] = { 0, 0, 0 };
    s32 hit;
    s32 i;
    s32 j;
    s32 k;
    s32 n;
    f32 d;
    f32 a;
    f32 s;

    hit = 0;
    for (i = 0; i < 3; i++) {
        if (self->ents[i].active) {
            k = j = i;
            for (n = 0; n < 2 && !(hit & (1 << k)); n++) {
                j++;
                j %= 3;
                if (self->ents[j].active && !((1 << j) & checked[k])) {
                    d = self->ents[k].t - self->ents[j].t;
                    a = M723Abs(d);
                    if (a < 60.0f) {
                        d /= a;
                        if (!(hit & (1 << k))) {
                            s = M723Abs(self->ents[j].speed);
                            s *= d;
                            self->ents[k].v = s;
                            self->ents[k].t = self->ents[k].t0;
                        }
                        if (!(hit & (1 << j))) {
                            s = M723Abs(self->ents[k].speed);
                            s *= -d;
                            self->ents[j].v = s;
                            self->ents[j].t = self->ents[j].t0;
                        }
                        hit |= 1 << k;
                        hit |= 1 << j;
                    }
                    checked[j] |= 1 << k;
                }
            }
        }
    }
}

#pragma auto_inline off
/* Swing each active entry like a pendulum driven by the stage current, limited to +-unk27C, then resolve entry contacts. */
void fn_1_FEBC(M723STAGE *self)
{
    s32 i;
    s32 count;
    f32 t;
    f32 v;
    f32 max;
    f32 push;

    self->unk274 = 20.0f * -self->flowZ / 16.0f;
    push = 0.0015f * (-self->flowZ / 16.0f);
    max = self->unk27C;
    count = 0;
    for (i = 0; i < 3; i++) {
        if (self->ents[i].active) {
            self->ents[i].t0 = self->ents[i].t;
            t = self->ents[i].t;
            if (t < -90.0f) {
                t = -90.0f;
            } else if (t > 90.0f) {
                t = 90.0f;
            }
            v = 0.005f * -t / 90.0f + push;
            v += self->ents[i].v;
            t += v;
            if (t < -max) {
                t = -max;
            } else if (t > max) {
                t = max;
            }
            self->ents[i].t = t;
            self->ents[i].v = self->ents[i].speed = v;
            count++;
        }
    }
    self->unk50 = count;
    fn_1_FBC8(self);
}

#pragma auto_inline reset

static inline s32 M723ShipNoGet(M723SHIP *ship)
{
    return ship->p.no;
}

/* Knock off every entry the ship hit (vibration and sound once per frame); a hit on the stage itself only vibrates. */
void fn_1_100B0(M723STAGE *self)
{
    s32 i;
    u8 hit;
    f32 rot;
    Vec pos;

    hit = 0;
    for (i = 0; i < 3; i++) {
        if (self->ents[i].coll.hit & 0x38) {
            self->ents[i].active = 0;
            self->ents[i].coll.active = 0;
            Hu3DModelObjPosGet(self->mdls[i + 1], lbl_1_data_2F4[i], &pos);
            Hu3DModelAttrSet(self->mdls[i + 1], 1);
            Hu3DModelAttrReset(self->mdls[i + 5], 1);
            Hu3DModelAttrReset(self->mdls[i + 5], HU3D_MOTATTR_PAUSE);
            Hu3DModelPosSetV(self->mdls[i + 5], &pos);
            rot = self->ents[i].t + (self->unk274 + self->unk278);
            Hu3DModelRotSet(self->mdls[i + 5], rot, 0.0f, 0.0f);
            if (!hit) {
                omVibrate(M723ShipNoGet(lbl_1_bss_0.unk10), 15, 20, 0);
                M723StageSePlay(0x5A5, pos);
                hit = 1;
            }
        }
    }
    if ((self->sub.coll.hit & 0x38) && !hit) {
        omVibrate(M723ShipNoGet(lbl_1_bss_0.unk10), 15, 7, 3);
    }
}

char lbl_1_data_348[16] = "mg723-null_IN2";

static inline Vec *M723CollPosGet(Vec *pos)
{
    return (Vec *)M723VecPtr(pos); // MATCH HACK
}

/* Stage per-frame update: state, pendulum, entries, models (the boat model slides in during the intro), contacts and entry speed decay. */
#pragma cplusplus on
extern "C" void fn_1_102E0(M723STAGE *self)
{
    s32 i;
    s32 j;
    s32 frame;
    f32 x;
    f32 base;
    f32 rot;
    Vec pos;
    Vec v;

    M723_RUNSTATE(self);
    fn_1_FADC(self);
    fn_1_FEBC(self);
    for (i = 0; i < 10; i++) {
        switch (i) {
            case 4:
                if (MgSeqModeGet() == 2) {
                    frame = MgSeqFrameNoGet();
                    if (frame < 0x112) {
                        Hu3DModelPosSet(self->mdls[i], 200.0f + self->pos.x, -30.0f, self->pos.z);
                    } else if (frame < 0x19E) {
                        frame -= 0x112;
                        x = fn_1_1D90(200.0f, 2000.0f * self->pos.y / 2000.0f, frame, 140);
                        Hu3DModelPosSet(self->mdls[i], self->pos.x + x, -30.0f, self->pos.z);
                    } else {
                        Hu3DModelPosSet(self->mdls[i], self->pos.x + 2000.0f * self->pos.y / 2000.0f, -30.0f, self->pos.z);
                    }
                } else {
                    Hu3DModelPosSet(self->mdls[i], self->pos.x + 2000.0f * self->pos.y / 2000.0f, -30.0f, self->pos.z);
                }
                break;
            case 5:
            case 6:
            case 7:
            case 9:
                break;
            default:
                Hu3DModelPosSetV(self->mdls[i], &self->pos);
                break;
        }
    }
    if (MgSeqModeGet() != 8) {
        Hu3DModelObjPosGet(self->mdls[0], lbl_1_data_348, &pos);
        self->sub.coll.pos.x = pos.x;
        self->sub.coll.pos.y = pos.y;
        self->sub.coll.pos.z = pos.z;
        self->center.x = pos.x;
        self->center.y = pos.y;
        self->center.z = pos.z;
    } else {
        self->center.x = self->pos.x;
        self->center.y = self->pos.y;
        self->center.z = self->pos.z;
    }
    Hu3DModelRotSet(self->mdls[0], self->sub.a, 0.0f, 0.0f);
    base = self->unk274 + self->unk278;
    for (j = 0; j < 3; j++) {
        if (self->ents[j].active) {
            rot = base + self->ents[j].t;
            Hu3DModelRotSet(self->mdls[j + 1], rot, 0.0f, 0.0f);
            Hu3DModelObjPosGet(self->mdls[j + 1], lbl_1_data_2F4[j], &v);
            M723VecCopy(&self->ents[j].coll.pos, &v);
            M723VecCopy(&self->ents[j].start, M723CollPosGet(&self->ents[j].coll.pos));
        }
    }
    fn_1_FA00(self);
}
#pragma cplusplus reset

M723DELEGATE lbl_1_data_358 = { 0, -1, fn_1_10B74 };

char lbl_1_data_364[16] = "mg723-null_taru";

/* Stage intro state: the barrel model rises, then the stage eases to the middle of its range; at the start of play the collision items turn on. */
void fn_1_10890(M723STAGE *self)
{
    s32 i;

    switch (MgSeqModeGet()) {
        case 2:
            switch (self->step) {
                case 0: {
                    s16 mdl = self->mdls[9];

                    Hu3DModelAttrReset(mdl, 1);
                    Hu3DModelAttrReset(mdl, HU3D_MOTATTR_LOOP);
                    Hu3DMotionTimeSet(mdl, 0.0f);
                    Hu3DModelAttrReset(mdl, HU3D_MOTATTR_PAUSE);
                    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
                    self->step++;
                    break;
                }
                case 1: {
                    s16 mdl = self->mdls[9];
                    Vec pos;

                    Hu3DModelObjPosGet(mdl, lbl_1_data_364, &pos);
                    self->pos.x = pos.x;
                    self->pos.y = pos.y;
                    self->pos.z = pos.z;
                    if (Hu3DMotionEndCheck(mdl) == 1) {
                        self->start.x = pos.x;
                        self->start.y = pos.y;
                        self->start.z = pos.z;
                        pos.x = 2000.0f;
                        pos.y = (lbl_1_rodata_12C8[0] + lbl_1_rodata_12C8[1]) / 2.0f;
                        pos.z = (lbl_1_rodata_12D0[0] + lbl_1_rodata_12D0[1]) / 2.0f;
                        self->target.x = pos.x;
                        self->target.y = pos.y;
                        self->target.z = pos.z;
                        Hu3DModelLayerSet(self->mdls[0], 3);
                        self->step++;
                    }
                    break;
                }
                case 2: {
                    Vec pos;

                    self->time++;
                    {
                        Vec a;
                        Vec b;
                        Vec *pb;
                        Vec *pa;

                        b = self->target;
                        pb = &b;
                        a = self->start;
                        pa = &a;

                        fn_1_242C(&pos, pa, pb, self->time, 60);
                    }
                    self->pos.x = pos.x;
                    self->pos.y = pos.y;
                    self->pos.z = pos.z;
                    if (self->time >= 60) {
                        self->step++;
                    }
                    break;
                }
            }
            break;
        case 5:
            self->sub.coll.active = 1;
            for (i = 0; i < 3; i++) {
                self->ents[i].coll.active = 1;
            }
            M723_SETSTATE(self, lbl_1_data_358);
            break;
    }
}

M723DELEGATE lbl_1_data_374 = { 0, -1, fn_1_11100 };

M723DELEGATE lbl_1_data_380 = { 0, -1, fn_1_117A0 };

/* MATCH HACK */
static inline void M723StageFlowDecay(M723STAGE *self, u8 drift, f32 rate)
{
    f32 z;
    f32 a;
    f32 x;

    if (drift && self->sub.push > 0.0f) {
        return;
    }
    x = self->flowX;
    z = self->flowZ;
    if (drift) {
        if (self->pos.y > lbl_1_rodata_12C8[0]) {
            x -= 0.5f;
        }
    } else {
        x -= 0.5f * rate;
    }
    if (drift) {
        a = M723Abs(x);
        x /= a;
        a -= 0.1f;
        if (a <= 0.0f) {
            x = 0.0f;
        } else {
            x *= a;
        }
    }
    a = M723Abs(z);
    z /= a;
    a -= 0.1f * rate;
    if (a <= 0.0f) {
        z = 0.0f;
    } else {
        z *= a;
    }
    self->flowX = x;
    self->flowZ = z;
    self->sub.push = 0.0f;
}

/* Stage play state: move with the current, let it decay, handle hits; when play ends pick the end state (no entries left or not). */
void fn_1_10B74(M723STAGE *self)
{
    fn_1_F914(self);
    M723StageFlowDecay(self, 1, 1.0f);
    fn_1_100B0(self);
    if (MgSeqModeGet() != 5) {
        self->step = 0;
        if (self->unk50 == 0) {
            if (self->flowX > 0.0f) {
                self->flowX = 0.0f;
            }
            M723_SETSTATE(self, lbl_1_data_374);
        } else {
            M723_SETSTATE(self, lbl_1_data_380);
        }
    }
}

M723DELEGATE lbl_1_data_38C = { 0, -1, fn_1_11404 };

static inline void M723StageSunkSet(M723STAGE *stage)
{
    M723_SETSTATE(stage, lbl_1_data_38C);
}

/* Stage sinking state (no entries left): drift down with the current; below 300 show the splash and switch to the sunk state. */
void fn_1_11100(M723STAGE *self)
{
    self->pos.y += self->flowX;
    self->pos.z += self->flowZ;
    M723StageFlowDecay(self, 0, 2.0f);
    if (self->pos.y < 300.0f) {
        s16 mdl = M723GameMdlGet(39);
        Vec pos = self->pos;

        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrReset(mdl, HU3D_MOTATTR_LOOP);
        Hu3DMotionTimeSet(mdl, 0.0f);
        Hu3DModelAttrReset(mdl, HU3D_MOTATTR_PAUSE);
        Hu3DModelPosSet(mdl, self->pos.x - 200.0f, 0.0f, self->pos.z);
        self->sub.mdl = mdl;
        omVibrate(M723ShipNoGet(lbl_1_bss_0.unk10), 30, 20, 0);
        pos.y -= 300.0f;
        M723StageSePlay(0x5A7, pos);
        M723StageSunkSet(self);
    }
}

M723DELEGATE lbl_1_data_398 = { 0, -1, fn_1_116A8 };

/* Stage sunk state: bob around y 300 while sliding back, keep the splash on the stage; in the result phase move it to the floating spot. */
void fn_1_11404(M723STAGE *self)
{
    if (self->pos.y < 300.0f) {
        self->flowX += 0.5f;
    } else {
        self->flowX -= 0.5f;
    }
    self->pos.y += self->flowX;
    self->pos.z -= 20.0f;
    M723StageFlowDecay(self, 0, 10.0f);
    Hu3DModelPosSet(self->sub.mdl, self->pos.x - 200.0f, 0.0f, self->pos.z);
    if (MgSeqModeGet() == 8) {
        self->pos.x = 1000.0f;
        self->pos.y = 40.0f;
        self->pos.z = 2000.0f;
        self->flowX = -2.5f;
        Hu3DModelAttrSet(self->mdls[0], 1);
        Hu3DModelAttrSet(self->mdls[4], 1);
        Hu3DModelAttrReset(self->mdls[8], 1);
        M723_SETSTATE(self, lbl_1_data_398);
    }
}

/* Stage floating state: bob around y 40 while sliding back, the drifting objects follow it. */
void fn_1_116A8(M723STAGE *self)
{
    s32 i;
    Vec pos;

    if (self->pos.y < 40.0f) {
        self->flowX += 0.5f;
    } else {
        self->flowX -= 0.5f;
    }
    self->pos.y += self->flowX;
    self->pos.z -= 20.0f;
    for (i = 0; i < 5; i++) {
        PSVECAdd(&self->pos, &self->objs[i].pos, &pos);
        Hu3DModelPosSetV(self->objs[i].mdl, &pos);
        Hu3DModelAttrReset(self->objs[i].mdl, 1);
    }
}

char lbl_1_data_3A4[20] = "mg723-null-taru2";

/* Stage end state with entries left: at the game end reset the remaining entries (spaced by how many fell) and park the stage; until then slow down. */
void fn_1_117A0(M723STAGE *self)
{
    s32 i;
    s32 k;
    f32 t;
    f32 d;

    switch (self->step) {
        case 0:
            if (M723GameFlag1E() == 1) {
                s16 mdl = M723GameMdlGet(51);
                Vec pos;

                Hu3DModelObjPosGet(mdl, lbl_1_data_3A4, &pos);
                Hu3DModelAttrSet(self->mdls[0], HU3D_MOTATTR_PAUSE);
                Hu3DModelShadowSet(self->mdls[0]);
                self->unk274 = 0.0f;
                self->unk278 = 0.0f;
                d = 30.0f * (3 - self->unk50);
                t = 60.0f - d;
                for (i = 0, k = 0; i < 3; i++) {
                    if (self->ents[i].active) {
                        self->ents[i].t = t;
                        self->ents[i].v = self->unk50 * (0.2f * lbl_1_rodata_12BC[k]);
                        Hu3DModelShadowSet(self->mdls[i + 1]);
                        t -= 60.0f;
                        k++;
                    }
                }
                self->pos.x = pos.x;
                self->pos.y = pos.y;
                self->pos.z = pos.z;
                self->step++;
            } else {
                self->flowX *= 0.95f;
                self->flowZ *= 0.95f;
                fn_1_F914(self);
            }
            break;
    }
}

/* Stage drift step: move with the current and let it decay strongly. */
void fn_1_11AD4(M723STAGE *self)
{
    fn_1_F914(self);
    M723StageFlowDecay(self, 1, 20.0f);
}

void *fn_1_11D80(void *self, s16 del)
{
    if (self) {
        if (del > 0) {
            fn_1_3AE4(self);
        }
    }
    return self;
}

M723VFUNC lbl_1_data_3B8[3] = { NULL, NULL, (M723VFUNC)fn_1_102E0 };

M723VFUNC lbl_1_data_3C4[3] = { NULL, NULL, (M723VFUNC)fn_1_E338 };


/* .bss: the last one declared comes first. */
u8 lbl_1_bss_F8;
