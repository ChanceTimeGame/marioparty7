/* m723: the ship of the single player. */
#define MATH_CPLUSPLUS_INLINE /* sqrtf as the C++ files of the original have it */
#include "REL/m723dll.h"

extern M723VFUNC lbl_1_data_23C[3];
extern f32 lbl_1_bss_E0;
extern f32 lbl_1_bss_E4;
extern f32 lbl_1_bss_E8;

M723SHIP *fn_1_9420(M723SHIP *self, s16 no, s16 grp)
{
    fn_1_3A0(&self->p.base, 0x68, 0, 0);
    self->p.base.vtbl = lbl_1_data_23C;
    memset(&self->p.no, 0, 0x3C);
    memset(&self->isCom, 0, 0x54);
    self->p.no = (s16)no;
    self->p.slot = (s16)grp;
    self->p.padNo = GwPlayerConf[no].padNo;
    self->p.curMot = 5;
    fn_1_9554(self);
    return self;
}

void *fn_1_94DC(void *self, s16 del)
{
    if (self) {
        ((M723SHIP *)self)->p.base.vtbl = lbl_1_data_23C;
        Hu3DLLightKill(((M723SHIP *)self)->p.mdl, ((M723SHIP *)self)->p.light);
        Hu3DModelKill(((M723SHIP *)self)->p.mdl);
        fn_1_458(&((M723SHIP *)self)->p.base, 0);
        if (del > 0) {
            fn_1_3AE4(self);
        }
    }
    return self;
}

u32 lbl_1_data_140[6] = { 0x00B00000, 0x00B00018, 0x00AA009B, 0x00B0001B, 0x00B00006, 0 };

f32 lbl_1_data_158 = 980.665f;

#pragma cplusplus on
f32 lbl_1_bss_E0 = (1.0f / 60.0f) * ((1.0f / 60.0f) * lbl_1_data_158);

f32 lbl_1_bss_E4 = lbl_1_rodata_12C8[1] - lbl_1_rodata_12C8[0];

f32 lbl_1_bss_E8 = lbl_1_rodata_12D0[1] - lbl_1_rodata_12D0[0];

Vec lbl_1_data_15C[4] = {
    { 0.0f, lbl_1_rodata_12C8[1] - 100.0f, 100.0f + lbl_1_rodata_12D0[0] },
    { 0.0f, 100.0f + lbl_1_rodata_12C8[0], (lbl_1_rodata_12D0[0] + lbl_1_rodata_12D0[1]) / 2.0f },
    { 0.0f, lbl_1_rodata_12C8[1] - 100.0f, lbl_1_rodata_12D0[1] - 100.0f },
    { 0.0f, 100.0f + lbl_1_rodata_12C8[0], (lbl_1_rodata_12D0[0] + lbl_1_rodata_12D0[1]) / 2.0f },
};

Vec lbl_1_data_18C[4] = {
    { 0.0f, 100.0f + lbl_1_rodata_12C8[0], 100.0f + lbl_1_rodata_12D0[0] },
    { 0.0f, lbl_1_rodata_12C8[1] - 100.0f, (lbl_1_rodata_12D0[0] + lbl_1_rodata_12D0[1]) / 2.0f },
    { 0.0f, 100.0f + lbl_1_rodata_12C8[0], lbl_1_rodata_12D0[1] - 100.0f },
    { 0.0f, lbl_1_rodata_12C8[1] - 100.0f, (lbl_1_rodata_12D0[0] + lbl_1_rodata_12D0[1]) / 2.0f },
};

Vec lbl_1_data_1BC[4] = {
    { 0.0f, lbl_1_rodata_12C8[1] - 100.0f, 100.0f + lbl_1_rodata_12D0[0] },
    { 0.0f, 100.0f + lbl_1_rodata_12C8[0], lbl_1_rodata_12D0[1] - 100.0f },
    { 0.0f, lbl_1_rodata_12C8[1] - 100.0f, lbl_1_rodata_12D0[1] - 100.0f },
    { 0.0f, 100.0f + lbl_1_rodata_12C8[0], 100.0f + lbl_1_rodata_12D0[0] },
};
#pragma cplusplus reset

void *lbl_1_data_1EC[3] = { lbl_1_data_15C, lbl_1_data_18C, lbl_1_data_1BC };

M723DELEGATE lbl_1_data_1F8 = { 0, -1, fn_1_9AD8 };

char lbl_1_data_204[16] = "mg723-null_IN2";

/* COM dodge chance per difficulty (fn_1_A258). */
static const f32 lbl_1_rodata_1060[4] = { 30.0f, 60.0f, 90.0f, 100.0f };

/* COM ship timing per difficulty: {min wait, max wait, active time} (fn_1_A838). */
static const f32 lbl_1_rodata_1070[12] = {
    0.0f, 0.5f, 0.5f,
    0.5f, 1.0f, 0.5f,
    1.0f, 1.5000001f, 0.5f,
    30.000002f, 30.000002f, 0.0f,
};

/* Ship init: character model on the stage start marker, light, first route point, then the first state. */
void fn_1_9554(M723SHIP *self)
{
    Mtx mtx;
    Vec pos;
    Vec *start;
    s16 mdl;

    self->p.chr = GwPlayerConf[self->p.no].charNo;
    self->p.mdl = CharModelMotListCreate(self->p.chr, 8, lbl_1_data_140, self->p.mot);
    mdl = M723GameMdlGet(26);
    Hu3DModelObjMtxGet(mdl, lbl_1_data_204, mtx);
    Hu3DMtxTransGet(mtx, &pos);
    Hu3DModelPosSetV(self->p.mdl, &pos);
    Hu3DModelRotSet(self->p.mdl, 0.0f, 0.0f, 0.0f);
    self->p.mdlRef = mdl;
    self->p.pos.x = pos.x;
    self->p.pos.y = pos.y;
    self->p.pos.z = pos.z;
    fn_1_97A8(self, self->p.mot[2], 1, 0, 4.0f);
    Hu3DModelAttrSet(self->p.mdl, 0x40000001);
    Hu3DModelLayerSet(self->p.mdl, 3);
    Hu3DModelShadowSet(self->p.mdl);
    Hu3DModelAmbSet(self->p.mdl, 1.0f, 1.0f, 1.0f);
    self->p.light = Hu3DLLightCreate(self->p.mdl, 0.0f, 1000.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0xC0, 0xC0, 0xC0);
    Hu3DLLightInfinitytSet(self->p.mdl, self->p.light);
    Hu3DLLightStaticSet(self->p.mdl, self->p.light, 1);
    CharEffectLayerSet(6);
    start = lbl_1_data_1EC[0];
    self->target.x = start->x;
    self->target.y = start->y;
    self->target.z = start->z;
    self->comActive = 0;
    M723_SETSTATE(&self->p, lbl_1_data_1F8);
}

/* Switch to motion `mot` (unless already playing and not forced). */
void fn_1_97A8(M723SHIP *self, u32 mot, u8 force, u8 loop, f32 speed)
{
    if (self->p.curMot != mot || force) {
        CharModelAttrSet(self->p.chr, 0x40000002);
        CharMotionShiftSet(self->p.chr, mot, 0.0f, speed, !loop ? 0x40000001 : 0);
        self->p.curMot = mot;
    }
}

/* Read the pad into the ship's input state. */
void fn_1_985C(M723SHIP *self)
{
    memset(&self->p.stk, 0, 0xC);
    self->p.btnDown = HuPadBtnDown[self->p.padNo];
    self->p.btn = HuPadBtn[self->p.padNo];
    self->p.stk[0] = HuPadStkX[self->p.padNo];
    self->p.stk[1] = HuPadStkY[self->p.padNo];
}

/* Ship input: push the stage current with the stick (z) and the A button (y). */
void fn_1_994C(M723SHIP *self)
{
    f32 z;
    f32 y;
    f32 x;
    Vec push;

    z = 0.7f * self->p.stk[0] / 56.0f;
    y = 0.5f * (u8)((self->p.btn & PAD_BUTTON_A) != 0);
    x = 0.0f;
    push.x = x;
    push.y = y;
    push.z = z;
    fn_1_F654(lbl_1_bss_0.unk20, push);
}

#pragma cplusplus on
/* Ship per-frame update: run the state function, then place the model. */
extern "C" void fn_1_9A60(M723SHIP *self)
{
    M723_RUNSTATE(&self->p);
    Hu3DModelRotSet(self->p.mdl, 0.0f, self->rotY, 0.0f);
    Hu3DModelPosSetV(self->p.mdl, &self->p.pos);
}
#pragma cplusplus reset

M723DELEGATE lbl_1_data_214 = { 0, -1, fn_1_9B94 };

static inline void M723StageCenterOut(M723STAGE *stage, Vec *out)
{
    Vec center = stage->center;

    out->x = center.x;
    out->y = center.y;
    out->z = center.z;
}

/* Ship intro state: stay on the stage centre; when play starts switch to the play state. */
void fn_1_9AD8(M723SHIP *self)
{
    switch (MgSeqModeGet()) {
        case 5:
            self->unk56 = 0;
            M723_SETSTATE(&self->p, lbl_1_data_214);
            break;
    }
    M723StageCenterOut(lbl_1_bss_0.unk20, &self->p.pos);
}

M723DELEGATE lbl_1_data_220 = { 0, -1, fn_1_9E1C };

/* Ship play state: COM or pad input, push the stage, ride its centre; leave when play mode ends. */
void fn_1_9B94(M723SHIP *self)
{
    if (self->isCom == 1) {
        fn_1_A1F4(self);
    } else {
        fn_1_985C(self);
    }
    fn_1_994C(self);
    {
        M723STAGE *stage = lbl_1_bss_0.unk20;
        Vec center = stage->center;

        self->p.pos.x = center.x;
        self->p.pos.y = center.y;
        self->p.pos.z = center.z;
    }
    if (MgSeqModeGet() != 5) {
        self->unk54 = 0;
        M723_SETSTATE(&self->p, lbl_1_data_220);
    }
}

void fn_1_9E18(void) { }

char lbl_1_data_22C[16] = "mg723-null-1p";

/* Move the ship to the stage centre point. */
static inline void M723ShipStageCenterSet(M723SHIP *ship)
{
    M723StageCenterOut(lbl_1_bss_0.unk20, &ship->p.pos);
}

/* Ship end state: on the result, walk to the goal marker (or play the lose motion), then ride the stage; spin and sink when it sinks. */
void fn_1_9E1C(M723SHIP *self)
{
    Vec pos;
    s16 mdl;

    switch (MgSeqModeGet()) {
        case 6:
            break;
        case 7:
            switch (self->unk54) {
                case 0:
                    if (M723GameFlag1D() == 0) {
                        self->unk54++;
                    } else {
                        self->unk54 = 0x100;
                    }
                    break;
                case 1:
                    if (M723GameFlag1E() == 1) {
                        mdl = M723GameMdlGet(51);
                        Hu3DModelObjPosGet(mdl, lbl_1_data_22C, &pos);
                        fn_1_97A8(self, self->p.mot[0], 1, 0, 4.0f);
                        self->p.pos.x = pos.x;
                        self->p.pos.y = pos.y;
                        self->p.pos.z = pos.z;
                        self->rotY = -90.0f;
                        self->unk54++;
                    }
                    break;
                case 0x100:
                    if (M723GameFlag1E() == 1) {
                        fn_1_97A8(self, self->p.mot[3], 1, 0, 4.0f);
                        self->unk54++;
                    }
                    break;
            }
            break;
        case 8:
            if (MgSeqFrameNoGet() == 0 && M723GameFlag1D() == 0) {
                fn_1_97A8(self, self->p.mot[4], 1, 1, 4.0f);
            }
            break;
    }
    if (M723GameFlag1E() == 0) {
        M723ShipStageCenterSet(self);
    } else if (M723GameFlag1D() == 1) {
        M723ShipStageCenterSet(self);
        self->rotY += 6.0000005f;
        self->p.pos.x -= 200.0f;
        self->p.pos.y -= 80.0f;
        Hu3DModelLayerSet(self->p.mdl, 1);
    }
}

/* Ship update: read input, move, then react. */
void fn_1_A1F4(M723SHIP *self)
{
    fn_1_AD40(self);
    fn_1_A838(self);
    if (!fn_1_A258(self)) {
        fn_1_A684(self);
    }
    fn_1_A728(self);
    fn_1_AD74(self);
}

/* COM ship: chance per difficulty to dodge the boats near their target houses; the new home is pushed away from them and kept inside the stage. */
u8 fn_1_A258(M723SHIP *self)
{
    Vec list[3];
    Vec aim;
    Vec pos;
    Vec d;
    Vec home;
    s32 i;
    s32 n;
    s32 j;
    M723BOAT *boat;
    f32 dist;
    f32 scale;

    if (lbl_1_rodata_1060[self->dif] < 100.0f * frandf()) {
        return 0;
    }
    aim = self->aimPos;
    n = 0;
    aim.y += 100.0f;
    aim.x = 0.0f;
    for (i = 0; i < 3; i++) {
        boat = lbl_1_bss_0.unk14[i];
        if (!boat->unk6C && fn_1_E244(lbl_1_bss_0.unk24[i], &pos)) {
            pos.x = 0.0f;
            PSVECSubtract(&aim, &pos, &d);
            dist = PSVECMag(&d);
            if (dist < 300.0f && self->unk74 >= 8.0f) {
                continue;
            }
            if (dist < 300.0f) {
                PSVECNormalize(&d, &d);
                scale = 400.0f - dist;
                PSVECScale(&d, &d, scale);
                M723VecCopy(&list[n++], &d);
            }
        }
    }
    if (n == 0) {
        self->unk94 = 0;
        return 0;
    }
    home.x = home.y = home.z = 0.0f;
    for (j = 0; j < n; j++) {
        PSVECAdd(&list[j], &home, &home);
    }
    PSVECNormalize(&home, &home);
    PSVECScale(&home, &home, 1200.0f);
    PSVECAdd(&aim, &home, &home);
    home.y -= 100.0f;
    if (home.y < 200.0f + lbl_1_rodata_12C8[0] || home.y > lbl_1_rodata_12C8[1] - 200.0f || home.z < 200.0f + lbl_1_rodata_12D0[0]
        || home.z > lbl_1_rodata_12D0[1] - 200.0f) {
        Vec center = { 0.0f, 0.0f, 0.0f };

        center.y = lbl_1_rodata_12C8[0] + lbl_1_bss_E4 / 2.0f;
        center.z = lbl_1_rodata_12D0[0] + lbl_1_bss_E8 / 2.0f;
        PSVECSubtract(&center, &aim, &d);
        PSVECNormalize(&d, &home);
        PSVECScale(&home, &home, 1600.0f);
        PSVECAdd(&aim, &home, &home);
    }
    self->home.x = home.x;
    self->home.y = home.y;
    self->home.z = home.z;
    self->hasTarget = 0;
    self->unk94 = 1;
    return 1;
}

/* COM ship: pick the next way point of its route when it has no target. */
void fn_1_A684(M723SHIP *self)
{
    s32 route;
    s32 point;

    if (!self->hasTarget) {
        Vec v;

        route = self->route;
        point = (self->point + self->step) % 4;
        v = ((Vec *)lbl_1_data_1EC[route])[point];
        self->hasTarget = 1;
        self->target.x = v.x;
        self->target.y = v.y;
        self->target.z = v.z;
        self->point = point;
    }
}

/* COM ship steering: push the stick toward the target (or home) in z, press the button when it is ahead in y. */
void fn_1_A728(M723SHIP *self)
{
    if (self->comActive) {
        Vec d;
        Vec goal;
        Vec cur = self->aimPos;

        cur.x = 0.0f;
        if (self->hasTarget) {
            goal.x = self->target.x;
            goal.y = self->target.y;
            goal.z = self->target.z;
        } else {
            goal.x = self->home.x;
            goal.y = self->home.y;
            goal.z = self->home.z;
        }
        PSVECSubtract(&goal, &cur, &d);
        if (d.z > 0.0f) {
            self->inStk[0] = 56.0f;
        } else {
            self->inStk[0] = -56.0f;
        }
        if (d.y > 0.0f) {
            self->inBtn |= 0x100;
        }
    }
}

static inline void M723StagePosOut(M723STAGE *stage, Vec *out)
{
    Vec pos = stage->pos;

    out->x = pos.x;
    out->y = pos.y;
    out->z = pos.z;
}

/* Copy the stage position into the ship's aim point. */
static inline void M723ShipAimUpdate(M723SHIP *ship)
{
    M723StagePosOut(lbl_1_bss_0.unk20, &ship->aimPos);
}

/* COM ship think: track the stage drift speed, toggle active/waiting on timers, maybe switch route on reaching the target, and pick the route point opposite home. */
void fn_1_A838(M723SHIP *self)
{
    f32 fx;
    f32 fz;

    M723ShipAimUpdate(self);
    fx = M723StageFlowXGet();
    fz = M723StageFlowZGet();
    self->unk74 = sqrtf(fx * fx + fz * fz);
    if (self->comActive) {
        if ((self->comTime -= 0.016666668f) < 0.0f) {
            self->comTime = lbl_1_rodata_1070[self->dif * 3 + 2];
            self->comActive = 0;
        }
    } else {
        if ((self->comTime -= 0.016666668f) < 0.0f) {
            s32 dif = self->dif;

            self->comTime = lbl_1_rodata_1070[dif * 3] + frandf() * (lbl_1_rodata_1070[dif * 3 + 1] - lbl_1_rodata_1070[dif * 3]);
            self->comActive = 1;
        }
    }
    if (self->comActive) {
        if (self->hasTarget) {
            Vec aim;
            Vec target;
            Vec d;

            aim = self->aimPos;
            target = self->target;
            aim.x = 0.0f;
            PSVECSubtract(&target, &aim, &d);
            if (400.0f > PSVECMag(&d)) {
                s32 r = frand() % 100;

                self->hasTarget = 0;
                if (r < 10) {
                    s32 steps[2] = { 1, 3 };

                    self->route = frand() % 3;
                    self->step = steps[frand() & 1];
                }
            }
        }
        if (self->unk94) {
            Vec home;
            Vec pt;
            Vec d;
            s32 route;
            s32 i;
            s32 best;
            f32 bestDist;
            f32 dist;

            home = self->home;
            route = self->route;
            bestDist = 0.0f;
            for (i = 0; i < 4; i++) {
                M723VecCopy(&pt, &((Vec *)lbl_1_data_1EC[route])[i]);
                PSVECSubtract(&home, &pt, &d);
                dist = PSVECMag(&d);
                if (dist > bestDist) {
                    bestDist = dist;
                    best = i;
                }
            }
            self->point = (best + 3) % 4;
        }
    }
}

void fn_1_AD40(M723SHIP *self)
{
    memset(&self->inStk, 0, 0xC);
}

/* Copy the raw input into the ship's input state. */
void fn_1_AD74(M723SHIP *self)
{
    self->p.stk[0] = self->inStk[0];
    self->p.stk[1] = self->inStk[1];
    self->p.btnDown = self->inBtnDown;
    self->p.btn = self->inBtn;
}

M723VFUNC lbl_1_data_23C[3] = { NULL, NULL, (M723VFUNC)fn_1_9A60 };
