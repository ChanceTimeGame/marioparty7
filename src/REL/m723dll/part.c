/* m723: the barrel parts of a house. */
#define MATH_CPLUSPLUS_INLINE /* sqrtf as the C++ files of the original have it */
#include "REL/m723dll.h"

extern M723VFUNC lbl_1_data_3F4[3];
extern u8 lbl_1_bss_100;
extern u8 lbl_1_bss_101;

/* House part constructor. */
void *fn_1_11DCC(void *self, s16 a, s16 b)
{
    u8 *sub;

    fn_1_3A0((M723BASE *)self, 0x67, 0, 0);
    ((M723BASE *)self)->vtbl = lbl_1_data_3F4;
    sub = (u8 *)self + 0x1C;
    memset(sub + 0x44, 0, 4);
    memset((u8 *)self + 0x1C, 0, 0x94);
    *(s16 *)((u8 *)self + 0x22) = (s16)a;
    *(s16 *)((u8 *)self + 0x24) = (s16)b;
    fn_1_11F58(self);
    return self;
}

void *fn_1_11E6C(void *self, s16 del)
{
    if (self) {
        M723DtorNop((char *)self + 0x44, 0);
        if (del > 0) {
            fn_1_3AE4(self);
        }
    }
    return self;
}

/* House part destructor: kills its three models. */
void *fn_1_11EC4(void *self, s16 del)
{
    if (self) {
        ((M723BASE *)self)->vtbl = lbl_1_data_3F4;
        Hu3DModelKill(*(s16 *)((u8 *)self + 0x1C));
        Hu3DModelKill(*(s16 *)((u8 *)self + 0x1E));
        Hu3DModelKill(*(s16 *)((u8 *)self + 0x20));
        /* MATCH HACK */
        if ((u8 *)self + 0x1C && (u8 *)self + 0x60) {
            (void)self;
        }
        fn_1_458((M723BASE *)self, 0);
        if (del > 0) {
            fn_1_3AE4(self);
        }
    }
    return self;
}

M723DELEGATE lbl_1_data_3D0 = { 0, -1, fn_1_12AAC };

/* House part setup: the part, its shadow and splash models, and its collision item (mask by the part's house). */
void fn_1_11F58(M723PART *self)
{
    s16 m2;
    s16 m0;
    s16 m1;
    s16 src0;
    s16 src1;
    s16 src2;

    src0 = M723GameMdlGet(28);
    m0 = Hu3DModelLink(src0);
    Hu3DModelAttrSet(m0, 1);
    Hu3DModelAttrSet(m0, HU3D_MOTATTR_LOOP);
    Hu3DModelLayerSet(m0, 5);
    self->mdl[0] = m0;
    src1 = M723GameMdlGet(29);
    m1 = Hu3DModelLink(src1);
    Hu3DModelAttrSet(m1, 1);
    Hu3DModelAttrSet(m1, HU3D_MOTATTR_LOOP);
    Hu3DModelLayerSet(m1, 1);
    self->mdl[1] = m1;
    src2 = M723GameMdlGet(38);
    m2 = Hu3DModelLink(src2);
    Hu3DModelAttrSet(m2, 1);
    Hu3DModelAttrReset(m2, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrSet(m2, HU3D_MOTATTR_PAUSE);
    Hu3DMotionTimeSet(m2, 0.0f);
    Hu3DModelLayerSet(m2, 3);
    self->mdl[2] = m2;
    {
        s32 masks[3] = { 8, 16, 32 };

        self->coll.active = 0;
        self->coll.mask = masks[self->a];
        self->coll.unk4 = 0;
        self->coll.unk6 = 0x47;
        self->coll.hit = 0;
        self->coll.radius = 40.0f;
        self->coll.pos.x = self->pos.x;
        self->coll.pos.y = self->pos.y;
        self->coll.pos.z = self->pos.z;
        fn_1_6E64(lbl_1_bss_0.list, &self->coll);
    }
    M723_SETSTATE(self, lbl_1_data_3D0);
}

M723DELEGATE lbl_1_data_3DC = { 0, -1, fn_1_127BC };

/* Launch the part from `pos` toward `dir` on an arc. */
void fn_1_12180(M723PART *self, Vec pos, Vec dir)
{
    Vec vel;
    Vec d;
    f32 vy;

    Hu3DModelAttrReset(self->mdl[0], 1);
    Hu3DModelPosSetV(self->mdl[0], &pos);
    Hu3DModelAttrReset(self->mdl[1], 1);
    Hu3DModelPosSet(self->mdl[1], pos.x, -1.0f, pos.z);
    vel.x = vel.y = vel.z = 0.0f;
    PSVECSubtract(&dir, &pos, &d);
    vy = 2.0f * d.y / 870.0f;
    vel.x = d.x / 30.0f;
    vel.z = d.z / 30.0f;
    vel.y = 30.0f * vy;
    self->vel.x = vel.x;
    self->vel.y = vel.y;
    self->vel.z = vel.z;
    self->velY0 = vy;
    self->start.x = dir.x;
    self->start.y = dir.y;
    self->start.z = dir.z;
    self->pos.x = pos.x;
    self->pos.y = pos.y;
    self->pos.z = pos.z;
    self->coll.pos.x = pos.x;
    self->coll.pos.y = pos.y;
    self->coll.pos.z = pos.z;
    self->show = 1;
    self->unk5C = 0;
    self->coll.active = 1;
    M723_SETSTATE(self, lbl_1_data_3DC);
}

static inline void M723PartSePlay(M723PART *part, s32 se)
{
    M723StageSePlay(se, part->pos);
}

static inline Vec M723StageCenterGet(M723STAGE *stage)
{
    return M723VecGet(stage->center);
}

/* Bounce the part off the stage when it hit it: reflect away from the stage centre, keeping the horizontal speed. */
void fn_1_12354(M723PART *self)
{
    if (self->coll.hit & 0x40) {
        Vec last = self->last;
        Vec n;
        Vec dir;
        Vec vel = { 0.0f, 0.0f, 0.0f };
        f32 speed;
        Vec center;
        Vec d;
        f32 ax;
        f32 az;

        vel.x = self->vel.x;
        vel.z = self->vel.z;
        speed = PSVECMag(&vel);
        center = M723StageCenterGet(lbl_1_bss_0.unk20);
        PSVECSubtract(&last, &center, &d);
        PSVECNormalize(&d, &n);
        d.y = 0.0f;
        PSVECNormalize(&d, &dir);
        if (dir.z > -0.8f && dir.z < 0.8f) {
            ax = M723Abs(dir.x);
            az = M723Abs(dir.z);
            ax = dir.x / ax;
            az = dir.z / az;
            dir.x = 0.36f * ax;
            dir.z = 0.8f * az;
        }
        n.y = n.y / M723Abs(n.y);
        if (self->velY0 < 2.0f) {
            self->velY0 = 2.0f;
        }
        self->pos.x = self->last.x;
        self->pos.y = self->last.y;
        self->pos.z = self->last.z;
        vel.x = dir.x * speed;
        vel.y = self->vel.y + 20.0f * (n.y * self->velY0);
        vel.z = dir.z * speed;
        self->vel.x = vel.x;
        self->vel.y = vel.y;
        self->vel.z = vel.z;
        self->coll.active = 0;
        if (!lbl_1_bss_101) {
            M723PartSePlay(self, 0x5A3);
            lbl_1_bss_101 = 1;
        }
    }
}

#pragma cplusplus on
/* House part per-frame update. */
extern "C" void fn_1_1270C(M723PART *self)
{
    if (self->a == 0 && self->b == 0) {
        lbl_1_bss_100 = lbl_1_bss_101 = 0;
    }
    M723_RUNSTATE(self);
    if (self->show) {
        Hu3DModelPosSetV(self->mdl[0], &self->pos);
        Hu3DModelPosSet(self->mdl[1], self->pos.x, -15.0f, self->pos.z);
    }
}
#pragma cplusplus reset

M723DELEGATE lbl_1_data_3E8 = { 0, -1, fn_1_12AAC };

/* Switch the part to its finished state (lbl_1_data_3E8). */
static inline void M723PartFinish(M723PART *part)
{
    M723_SETSTATE(part, lbl_1_data_3E8);
}

/* Part flight: move and fall, drop the collision once past the stage, splash on the water, bounce, and finish when the splash ends. */
void fn_1_127BC(M723PART *self)
{
    Vec pos = self->pos;
    Vec vel = self->vel;

    PSVECAdd(&pos, &vel, &pos);
    vel.y -= self->velY0;
    self->last.x = self->pos.x;
    self->last.y = self->pos.y;
    self->last.z = self->pos.z;
    self->pos.x = pos.x;
    self->pos.y = pos.y;
    self->pos.z = pos.z;
    self->vel.x = vel.x;
    self->vel.y = vel.y;
    self->vel.z = vel.z;
    if (self->coll.active) {
        Vec stagePos;

        stagePos = M723StagePosGet(lbl_1_bss_0.unk20);
        if (pos.x > 500.0f + stagePos.x) {
            self->coll.active = 0;
        } else {
            self->coll.pos.x = pos.x;
            self->coll.pos.y = pos.y;
            self->coll.pos.z = pos.z;
        }
    }
    if (pos.y < -0.0f && !self->unk5C) {
        Hu3DModelAttrSet(self->mdl[1], 1);
        Hu3DModelAttrReset(self->mdl[2], 1);
        Hu3DModelAttrReset(self->mdl[2], HU3D_MOTATTR_PAUSE);
        Hu3DMotionTimeSet(self->mdl[2], 0.0f);
        Hu3DModelPosSet(self->mdl[2], self->pos.x, 0.0f, self->pos.z);
        Hu3DModelAttrSet(self->mdl[0], 1);
        M723PartSePlay(self, 0x5A4);
        self->unk5C = 1;
    } else if (self->unk5C) {
        Vec splash;

        Hu3DModelPosGet(self->mdl[2], &splash);
        splash.z -= 20.0f;
        Hu3DModelPosSetV(self->mdl[2], &splash);
    }
    fn_1_12354(self);
    if (self->unk5C && Hu3DMotionEndCheck(self->mdl[2])) {
        Hu3DModelAttrSet(self->mdl[2], 1);
        self->show = 0;
        M723PartFinish(self);
    }
}

void fn_1_12AAC(void) { }

M723VFUNC lbl_1_data_3F4[3] = { NULL, NULL, (M723VFUNC)fn_1_1270C };


/* .bss: the last one declared comes first. */
u8 lbl_1_bss_101;
u8 lbl_1_bss_100;
