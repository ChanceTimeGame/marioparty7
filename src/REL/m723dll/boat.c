/* m723: the three rival boats. */
#define MATH_CPLUSPLUS_INLINE /* sqrtf as the C++ files of the original have it */
#include "REL/m723dll.h"

extern M723VFUNC lbl_1_data_2B4[3];
extern f32 lbl_1_bss_F0;
extern f32 lbl_1_bss_F4;

M723BOAT *fn_1_B224(M723BOAT *self, s16 no, s16 grp)
{
    fn_1_3A0(&self->p.base, 0x68, 0, 0);
    self->p.base.vtbl = lbl_1_data_2B4;
    memset(&self->p.no, 0, 0x70);
    memset(&self->isCom, 0, 0x58);
    self->p.no = (s16)no;
    self->p.slot = (s16)grp;
    self->p.padNo = GwPlayerConf[no].padNo;
    self->p.curMot = 5;
    fn_1_B358(self);
    return self;
}

void *fn_1_B2E0(void *self, s16 del)
{
    if (self) {
        ((M723BOAT *)self)->p.base.vtbl = lbl_1_data_2B4;
        Hu3DLLightKill(((M723BOAT *)self)->p.mdl, ((M723BOAT *)self)->p.light);
        Hu3DModelKill(((M723BOAT *)self)->p.mdl);
        fn_1_458(&((M723BOAT *)self)->p.base, 0);
        if (del > 0) {
            fn_1_3AE4(self);
        }
    }
    return self;
}

u32 lbl_1_data_248[6] = { 0x00B00000, 0x00AA009B, 0x00AA00B0, 0x00B00007, 0x00B00006, 0 };

f32 lbl_1_data_260 = 980.665f;

#pragma cplusplus on
f32 lbl_1_bss_F0 = (1.0f / 60.0f) * ((1.0f / 60.0f) * lbl_1_data_260);

f32 lbl_1_bss_F4 = sqrtf(512.0f);
#pragma cplusplus reset

M723DELEGATE lbl_1_data_264 = { 0, -1, fn_1_BE80 };

char lbl_1_data_270[16] = "mg723-null_in";

/* Water area the boats and COM aims stay in (y, z ranges). */
static const f32 lbl_1_rodata_1128[2] = { 580.0f, 1737.0f };

static const f32 lbl_1_rodata_1130[2] = { -180.0f, 1730.0f };

/* COM reach distance per difficulty for fn_1_CCB4. */
static const f32 lbl_1_rodata_1138[4] = { 150.0f, 200.0f, 450.0f, 650.0f };

/* COM wait scale per difficulty for fn_1_CAF0. */
static const f32 lbl_1_rodata_1148[4] = { 1.0f, 1.5000001f, 3.0000002f, 4.0f };

/* COM button timing per difficulty (fn_1_D190). */
static const f32 lbl_1_rodata_1158[4] = { 1.0f, 1.5000001f, 2.0f, 30.000002f };

static const f32 lbl_1_rodata_1168[4] = { 60.0f, 40.0f, 20.0f, 0.0f };

static const f32 lbl_1_rodata_1178[4] = { 90.0f, 80.0f, 50.0f, 20.0f };

static const f32 lbl_1_rodata_1188[4] = { 140.0f, 120.00001f, 90.0f, 90.0f };

static const f32 lbl_1_rodata_1198[4] = { 21.0f, 20.0f, 19.0f, 25.0f };

/* Levels on which the COM leads a drifting target. */
static const u8 lbl_1_rodata_11A8[4] = { 0, 0, 1, 1 };

static inline Vec *M723BoatBoardPosGet(M723BOAT *boat)
{
    return (Vec *)M723VecPtr(&boat->boardPos); // MATCH HACK
}

static inline void M723BoatStart(M723BOAT *boat)
{
    M723_SETSTATE(&boat->p, lbl_1_data_264);
}

/* Boat init: character on its start marker, a board model in front of the stage, light, random lean, first state. */
void fn_1_B358(M723BOAT *self)
{
    Mtx mtx;

    self->p.chr = GwPlayerConf[self->p.no].charNo;
    self->p.mdl = CharModelMotListCreate(self->p.chr, 8, lbl_1_data_248, self->p.mot);
    {
        s32 nulls[3] = { 9, 10, 11 };
        s16 mdl = M723GameMdlGet(nulls[self->p.slot]);
        Vec pos;

        Hu3DModelObjMtxGet(mdl, lbl_1_data_270, mtx);
        Hu3DMtxTransGet(mtx, &pos);
        Hu3DModelPosSetV(self->p.mdl, &pos);
        Hu3DModelRotSet(self->p.mdl, 0.0f, 90.0f, 0.0f);
        self->p.mdlRef = mdl;
        self->p.pos.x = pos.x;
        self->p.pos.y = pos.y;
        self->p.pos.z = pos.z;
    }
    {
        s32 boards[4] = { 16, 17, 18, 19 };
        s16 mdl = M723GameMdlGet(boards[self->p.no]);
        Vec ofs[3] = { { 3000.0f, 580.0f, -200.0f }, { 3001.0f, 580.0f, -400.0f }, { 3002.0f, 580.0f, -1200.0f } };
        Vec *p;
        Vec v;
        Vec stagePos;

        v = self->p.pos;
        stagePos = M723StagePosGet(lbl_1_bss_0.unk20);
        v.x = stagePos.x - 200.0f;
        v.y += 1000.0f;
        self->viewPos.x = v.x;
        self->viewPos.y = v.y;
        self->viewPos.z = v.z;
        p = &ofs[self->p.slot];
        v.x = p->x;
        v.y = p->y;
        v.z = p->z;
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrSet(mdl, 0x40000002);
        Hu3DModelPosSetV(mdl, &v);
        Hu3DModelScaleSet(mdl, 10.0f, 10.0f, 10.0f);
        Hu3DModelTPLvlSet(mdl, 0.0f);
        self->boardMdl = mdl;
        self->boardPos.x = v.x;
        self->boardPos.y = v.y;
        self->boardPos.z = v.z;
    }
    M723VecCopy(&self->aim, M723BoatBoardPosGet(self));
    fn_1_B86C(self, self->p.mot[1], 1, 0, 4.0f);
    Hu3DModelAttrSet(self->p.mdl, 0x40000001);
    Hu3DModelLayerSet(self->p.mdl, 3);
    Hu3DModelShadowSet(self->p.mdl);
    Hu3DModelAmbSet(self->p.mdl, 1.0f, 1.0f, 1.0f);
    self->p.light = Hu3DLLightCreate(self->p.mdl, -100.0f, 1000.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0xC0, 0xC0, 0xC0);
    Hu3DLLightInfinitytSet(self->p.mdl, self->p.light);
    Hu3DLLightStaticSet(self->p.mdl, self->p.light, 1);
    CharEffectLayerSet(6);
    self->unk6C = 1;
    {
        f32 lean[6] = { -0.7f, -0.5f, -0.3f, 0.3f, 0.5f, 0.7f };

        self->target = -1;
        self->unkE0 = 400.0f + 100.0f * lean[frand() % 6];
    }
    M723BoatStart(self);
}

/* Switch to motion `mot` (unless already playing and not forced). */
void fn_1_B86C(M723BOAT *self, u32 mot, u8 force, u8 loop, f32 speed)
{
    if (self->p.curMot != mot || force) {
        CharModelAttrSet(self->p.chr, 0x40000002);
        CharMotionShiftSet(self->p.chr, mot, 0.0f, speed, !loop ? 0x40000001 : 0);
        self->p.curMot = mot;
    }
}

/* Read the pad into the boat's input state. */
void fn_1_B920(M723BOAT *self)
{
    memset(&self->p.stk, 0, 0xC);
    self->p.btnDown = HuPadBtnDown[self->p.padNo];
    self->p.btn = HuPadBtn[self->p.padNo];
    self->p.stk[0] = HuPadStkX[self->p.padNo];
    self->p.stk[1] = HuPadStkY[self->p.padNo];
}

/* Board (aim marker) update: steer with the stick, cap the speed, keep it in the water area, damp the speed; run the marker motion steps. */
void fn_1_BA10(M723BOAT *self)
{
    Vec pos;
    Vec vel;
    Vec dir;
    f32 speed;
    f32 sz;
    f32 sy;

    sz = 2.5f * self->p.stk[0] / 56.0f;
    sy = 2.5f * self->p.stk[1] / 56.0f;
    pos = self->aim;
    vel = self->vel;
    vel.y += sy;
    vel.z += sz;
    PSVECNormalize(&vel, &dir);
    speed = PSVECMag(&vel);
    if (speed > 24.0f) {
        speed = 24.0f;
        PSVECScale(&dir, &vel, 24.0f);
    }
    PSVECAdd(&pos, &vel, &pos);
    if (pos.y < lbl_1_rodata_1128[0]) {
        pos.y = lbl_1_rodata_1128[0];
    } else if (pos.y > lbl_1_rodata_1128[1]) {
        pos.y = lbl_1_rodata_1128[1];
    }
    if (pos.z < lbl_1_rodata_1130[0]) {
        pos.z = lbl_1_rodata_1130[0];
    } else if (pos.z > lbl_1_rodata_1130[1]) {
        pos.z = lbl_1_rodata_1130[1];
    }
    Hu3DModelPosSetV(self->boardMdl, &pos);
    speed -= 0.4f;
    if (speed <= 0.0f) {
        vel.x = vel.y = vel.z = 0.0f;
    } else {
        PSVECScale(&dir, &vel, speed);
    }
    self->aim.x = pos.x;
    self->aim.y = pos.y;
    self->aim.z = pos.z;
    self->vel.x = vel.x;
    self->vel.y = vel.y;
    self->vel.z = vel.z;
    switch (self->boardStep) {
        case 0:
            break;
        case 1:
            Hu3DModelAttrReset(self->boardMdl, 0x40000002);
            self->boardStep++;
            break;
        case 2:
            if (Hu3DMotionEndCheck(self->boardMdl)) {
                Hu3DModelAttrSet(self->boardMdl, 0x40000004);
                Hu3DModelAttrReset(self->boardMdl, 0x40000002);
                self->boardStep++;
            }
            break;
        case 3:
            if (Hu3DMotionEndCheck(self->boardMdl)) {
                Hu3DModelAttrReset(self->boardMdl, 0x40000004);
                Hu3DModelAttrSet(self->boardMdl, 0x40000002);
                self->boardStep = 0;
            }
            break;
    }
}

/* Copy the rotation of the boat's house. */
static inline void M723BoatHouseRotCopy(M723BOAT *boat, Vec *out)
{
    M723HOUSE *house = lbl_1_bss_0.unk24[boat->p.slot];

    *out = house->rot;
}

/* Boat: stand on its house's launch point, facing along the house. */
void fn_1_BD54(M723BOAT *self)
{
    Vec pos;
    Vec rot;

    Hu3DModelObjPosGet(self->p.mdlRef, lbl_1_data_270, &pos);
    Hu3DModelPosSetV(self->p.mdl, &pos);
    {
        Vec r;

        M723BoatHouseRotCopy(self, &r);
        rot.x = r.x;
        rot.y = r.y;
        rot.z = r.z;
    }
    Hu3DModelRotSet(self->p.mdl, 0.0f, 90.0f + rot.y, 0.0f);
    self->p.pos.x = pos.x;
    self->p.pos.y = pos.y;
    self->p.pos.z = pos.z;
}

#pragma cplusplus on
extern "C" void fn_1_BE38(M723PLAYER *self)
{
    M723_RUNSTATE(self);
}
#pragma cplusplus reset

M723DELEGATE lbl_1_data_280 = { 0, -1, fn_1_C268 };

/* Boat intro state: in turn, jump once its house is ready, then idle; slide the board in; fade the board in at mode 3; switch to play at mode 5. */
void fn_1_BE80(M723BOAT *self)
{
    Vec pos;
    Vec aim;
    Vec tmp;
    Vec a;
    Vec b;
    s32 frame;
    f32 tp;
    f32 scale;

    switch (MgSeqModeGet()) {
        case 2:
            frame = MgSeqFrameNoGet();
            if (frame < 200) {
                if (MgSeqFrameNoGet() >= 60.0f + self->p.slot * 30) {
                    if (self->unk6C) {
                        Vec *p;

                        aim = self->aim;
                        p = &aim;
                        if (fn_1_DFD0(lbl_1_bss_0.unk24[self->p.slot], p)) {
                            fn_1_B86C(self, self->p.mot[2], 1, 1, 4.0f);
                            self->unk6C = 0;
                            self->vel.x = self->vel.y = self->vel.z = 0.0f;
                        }
                    } else {
                        self->unk6C = fn_1_E23C(lbl_1_bss_0.unk24[self->p.slot]);
                    }
                    if (self->p.curMot == self->p.mot[2] && Hu3DMotionEndCheck(self->p.mdl)) {
                        fn_1_B86C(self, self->p.mot[1], 1, 0, 4.0f);
                    }
                }
            } else {
                frame -= 200;
                if (frame <= 60) {
                    Vec *pb;
                    Vec *pa;

                    b = self->viewPos;
                    pb = &b;
                    a = self->boardPos;
                    pa = &a;
                    fn_1_1FAC(&tmp, pa, pb, frame, 60);
                    pos = tmp;
                    Hu3DModelPosSetV(self->boardMdl, &pos);
                    self->aim.x = pos.x;
                    self->aim.y = pos.y;
                    self->aim.z = pos.z;
                }
            }
            break;
        case 3:
            switch (self->unk68) {
                case 0:
                    self->unk6A++;
                    tp = fn_1_1E70(1.0f, 1.0f, self->unk6A, 60);
                    scale = fn_1_1E70(3.0f, 1.0f, self->unk6A, 60);
                    Hu3DModelTPLvlSet(self->boardMdl, tp);
                    Hu3DModelScaleSet(self->boardMdl, scale, scale, 1.0f);
                    if (self->unk6A >= 60) {
                        self->unk68++;
                    }
                    break;
            }
            break;
        case 5:
            self->unk6A = 0;
            M723_SETSTATE(&self->p, lbl_1_data_280);
            break;
    }
}

M723DELEGATE lbl_1_data_28C = { 0, -1, fn_1_C5FC };

/* Boat play state: COM or pad input, follow the house, move the board; with A jump onto the house when it is ready; leave when play mode ends. */
void fn_1_C268(M723BOAT *self)
{
    Vec aim;

    if (self->isCom == 1) {
        fn_1_CA84(self);
    } else {
        fn_1_B920(self);
    }
    fn_1_BD54(self);
    fn_1_BA10(self);
    if (self->unk6C) {
        if (self->p.btnDown & PAD_BUTTON_A) {
            Vec *p;

            aim = self->aim;
            p = &aim;
            if (fn_1_DFD0(lbl_1_bss_0.unk24[self->p.slot], p)) {
                fn_1_B86C(self, self->p.mot[2], 1, 1, 4.0f);
                self->unk6C = 0;
                self->vel.x = self->vel.y = self->vel.z = 0.0f;
                self->boardStep = 1;
            }
        }
    } else {
        self->unk6C = fn_1_E23C(lbl_1_bss_0.unk24[self->p.slot]);
    }
    if (self->p.curMot == self->p.mot[2] && Hu3DMotionEndCheck(self->p.mdl)) {
        fn_1_B86C(self, self->p.mot[1], 1, 0, 4.0f);
    }
    if (MgSeqModeGet() != 5) {
        self->unk68 = 0;
        M723_SETSTATE(&self->p, lbl_1_data_28C);
    }
}

void fn_1_C5F8(void) { }

/* Boat end state: winners stand on the podium marker (light moved, board hidden), losers vanish; stay on the house until then. */
void fn_1_C5FC(M723BOAT *self)
{
    s16 mdl;

    switch (MgSeqModeGet()) {
        case 6:
            fn_1_BD54(self);
            break;
        case 7:
            switch (self->unk68) {
                case 0:
                    if (M723GameFlag1D() == 1) {
                        self->unk68++;
                    } else {
                        self->unk68 = 0x100;
                    }
                    break;
                case 1:
                    if (M723GameFlag1E() == 1) {
                        mdl = M723GameMdlGet(48);
                        {
                            char *names[3] = { "null-3p1", "null-3p2", "null-3p3" };
                            Vec pos;

                            Hu3DModelObjPosGet(mdl, names[self->p.slot], &pos);
                            Hu3DModelPosSetV(self->p.mdl, &pos);
                        }
                        Hu3DModelRotSet(self->p.mdl, 0.0f, 120.0f, 0.0f);
                        fn_1_B86C(self, self->p.mot[0], 1, 0, 4.0f);
                        Hu3DLLightPosSet(self->p.mdl, self->p.light, -100.0f, 1000.0f, 0.0f, -1.0f, 0.0f, 0.0f);
                        Hu3DModelAttrSet(self->boardMdl, 1);
                        self->unk68++;
                    }
                    break;
                case 0x100:
                    if (M723GameFlag1E() == 1) {
                        Hu3DModelAttrSet(self->p.mdl, 1);
                        Hu3DModelAttrSet(self->boardMdl, 1);
                        self->unk68++;
                    }
                    break;
            }
            if (self->unk68 != 2) {
                fn_1_BD54(self);
            }
            break;
        case 8:
            if (MgSeqFrameNoGet() == 0 && M723GameFlag1D() == 1) {
                fn_1_B86C(self, self->p.mot[4], 1, 1, 4.0f);
            }
            break;
    }
}

/* Boat update: read input, move, then react. */
void fn_1_CA84(M723BOAT *self)
{
    fn_1_D8B8(self);
    fn_1_D51C(self);
    if (!fn_1_CAF0(self)) {
        fn_1_CDD0(self);
    }
    fn_1_CF8C(self);
    fn_1_D190(self);
    fn_1_D8EC(self);
}

/* COM target pick: keep the current stage entry while it is in reach, else pick a random reachable one and a wait time. */
u8 fn_1_CAF0(M723BOAT *self)
{
    s32 i;
    s32 n;
    f32 scale;

    if (self->unkA8) {
        return 1;
    }
    if (self->target == -1 && self->unkA0 != -1) {
        return 0;
    }
    {
        s32 avail[3] = { 1, 1, 1 };
        s32 list[3];

        if (self->target != -1) {
            if (fn_1_CCB4(self, self->target)) {
                return 1;
            }
            avail[self->target] = 0;
            self->target = -1;
        }
        n = 0;
        for (i = 0; i < 3; i++) {
            if (avail[i] && fn_1_CCB4(self, i)) {
                list[n++] = i;
            }
        }
        if (n == 0) {
            self->target = -1;
            return 0;
        }
        self->target = list[frand() % n];
        scale = lbl_1_rodata_1148[self->dif];
        self->wait = 0.666f * scale + (scale - 0.666f * scale) * frandf();
        return 1;
    }
}

static inline Vec M723StageEntStartGet(s32 idx)
{
    M723STAGE *stage = lbl_1_bss_0.unk20;

    return M723VecGet(stage->ents[idx].start);
}

/* Is stage entry `idx` active and within the COM reach of the boat (horizontal distance)? */
u8 fn_1_CCB4(M723BOAT *self, s32 idx)
{
    M723STAGE *stage = lbl_1_bss_0.unk20;
    Vec aim;
    Vec start;
    Vec d;

    if (!stage->ents[idx].active) {
        return 0;
    }
    aim = self->aim;
    start = M723StageEntStartGet(idx);
    aim.x = start.x = 0.0f;
    PSVECSubtract(&aim, &start, &d);
    if (lbl_1_rodata_1138[self->dif] >= PSVECMag(&d)) {
        return 1;
    }
    return 0;
}

/* COM aim: pick a random point near the stage, clamped to the water area. */
void fn_1_CDD0(M723BOAT *self)
{
    M723STAGE *stage;
    Vec pos;

    if (!self->unkA8) {
        stage = lbl_1_bss_0.unk20;
        pos = M723VecGet(stage->pos);
        pos.x = 0.0f;
        pos.y += -500.0f + 1000.0f * frandf();
        pos.z += -500.0f + 1000.0f * frandf();
        if (pos.y < lbl_1_rodata_1128[0]) {
            pos.y = lbl_1_rodata_1128[0];
        } else if (pos.y > lbl_1_rodata_1128[1]) {
            pos.y = lbl_1_rodata_1128[1];
        }
        if (pos.z < lbl_1_rodata_1130[0]) {
            pos.z = lbl_1_rodata_1130[0];
        } else if (pos.z > lbl_1_rodata_1130[1]) {
            pos.z = lbl_1_rodata_1130[1];
        }
        self->unkA8 = 1;
        self->comPos.x = pos.x;
        self->comPos.y = pos.y;
        self->comPos.z = pos.z;
    }
}

/* COM steering: stick toward the aim point (or the target entry, led by its drift on the higher levels). */
void fn_1_CF8C(M723BOAT *self)
{
    Vec d;
    Vec goal;
    Vec aim;
    Vec dir;
    f32 t;

    aim = self->aim;
    aim.x = 0.0f;
    if (self->unkA8) {
        goal.x = self->comPos.x;
        goal.y = self->comPos.y;
        goal.z = self->comPos.z;
    } else {
        s32 idx = self->target;
        M723STAGE *stage = lbl_1_bss_0.unk20;
        Vec start = stage->ents[idx].start;

        goal.x = start.x;
        goal.y = start.y;
        goal.z = start.z;
        goal.x = 0.0f;
        if (lbl_1_rodata_11A8[self->dif]) {
            t = self->unkE0 * self->unkC4 / lbl_1_bss_F4;
            dir = self->unkC8;
            dir.x *= 0.66f;
            dir.y = 0.0f;
            fn_1_291C(&dir, &dir);
            goal.y += dir.x * t;
            goal.z += dir.z * t;
        }
    }
    PSVECSubtract(&goal, &aim, &d);
    self->inStk[0] = 2.5f * d.z;
    self->inStk[1] = 2.5f * d.y;
    fn_1_2E78(&self->inStk[0], &self->inStk[1], 56.0f);
    self->unkBC = PSVECMag(&d);
}

/* COM buttons: random presses on a timer; press A at the target when it is close and in range, then maybe drop it and pick a new aim. */
void fn_1_D190(M723BOAT *self)
{
    f32 rise;

    if (!self->unk6C) {
        self->pressTime = 0.0f;
        return;
    }
    if ((self->pressTime += 0.016666668f) >= lbl_1_rodata_1158[self->dif]) {
        self->pressTime = 0.0f;
        if (100.0f * frandf() < lbl_1_rodata_1168[self->dif]) {
            self->inBtnDown |= PAD_BUTTON_A;
            return;
        }
    }
    if (self->target == -1) {
        return;
    }
    if (self->unkBC > lbl_1_rodata_1188[self->dif]) {
        return;
    }
    rise = self->unkC4 - self->unkC0;
    if (lbl_1_rodata_11A8[self->dif] && self->unkC4 < 10.0f && rise < 0.0f) {
        return;
    }
    if (self->unkC4 > lbl_1_rodata_1198[self->dif]) {
        return;
    }
    self->inBtnDown |= PAD_BUTTON_A;
    if (100.0f * frandf() <= lbl_1_rodata_1178[self->dif]) {
        self->target = self->unkA0 = -1;
        self->wait = 0.0f;
        fn_1_CDD0(self);
    }
}

/* COM bookkeeping: drop the aim point once reached, count down the wait, and track the stage drift (speed and direction). */
void fn_1_D51C(M723BOAT *self)
{
    f32 fx;
    f32 fz;
    f32 mag;

    self->unkA0 = self->target;
    if (self->target != -1) {
        self->unkA8 = 0;
    }
    if (self->unkA8) {
        Vec aim;
        Vec goal;
        Vec d;

        aim = self->aim;
        goal = self->comPos;
        aim.x = 0.0f;
        PSVECSubtract(&goal, &aim, &d);
        if (10.0f > PSVECMag(&d)) {
            self->unkA8 = 0;
        }
    }
    if (self->wait > 0.0f) {
        if ((self->wait -= 0.016666668f) < 0.0f) {
            self->target = -1;
            self->wait = 0.0f;
            if (100.0f * frandf() >= lbl_1_rodata_1168[self->dif]) {
                self->unkA0 = -1;
            }
        }
    }
    fx = M723StageFlowXGet();
    fz = M723StageFlowZGet();
    mag = sqrtf(fx * fx + fz * fz);
    {
        Vec dir = { 0.0f, 0.0f, 0.0f };

        dir.x = fx;
        dir.z = fz;
        self->unkC4 = self->unkC0;
        self->unkC0 = mag;
        self->unkD4.x = self->unkC8.x;
        self->unkD4.y = self->unkC8.y;
        self->unkD4.z = self->unkC8.z;
        self->unkC8.x = dir.x;
        self->unkC8.y = dir.y;
        self->unkC8.z = dir.z;
    }
}

void fn_1_D8B8(M723BOAT *self)
{
    memset(&self->inStk, 0, 0xC);
}

/* Copy the raw input into the boat's input state. */
void fn_1_D8EC(M723BOAT *self)
{
    self->p.stk[0] = self->inStk[0];
    self->p.stk[1] = self->inStk[1];
    self->p.btnDown = self->inBtnDown;
    self->p.btn = self->inBtn;
}

M723VFUNC lbl_1_data_2B4[3] = { NULL, NULL, (M723VFUNC)fn_1_BE38 };
