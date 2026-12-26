/* m723: splash particles. */
#define MATH_CPLUSPLUS_INLINE /* sqrtf as the C++ files of the original have it */
#include "REL/m723dll.h"

extern M723VFUNC lbl_1_data_768[3];
extern f32 lbl_1_bss_108;
extern Vec lbl_1_bss_10C[18];
extern Vec lbl_1_bss_1E4[18];

M723OBJ30 *fn_1_145F8(M723OBJ30 *self)
{
    fn_1_3A0(&self->base, 0x69, 0, 0);
    self->base.vtbl = lbl_1_data_768;
    memset(&self->anim, 0, 0x10);
    fn_1_146C8(self);
    return self;
}

void *fn_1_1465C(void *self, s16 del)
{
    if (self) {
        ((M723OBJ30 *)self)->base.vtbl = lbl_1_data_768;
        Hu3DModelKill(((M723OBJ30 *)self)->mdl);
        fn_1_458(&((M723OBJ30 *)self)->base, 0);
        if (del > 0) {
            fn_1_3AE4(self);
        }
    }
    return self;
}

f32 lbl_1_data_458 = 980.665f;

#pragma cplusplus on
f32 lbl_1_bss_108 = (1.0f / 60.0f) * ((1.0f / 60.0f) * lbl_1_data_458);
#pragma cplusplus reset

char lbl_1_data_45C[13] = "Splash-null1";

char lbl_1_data_469[13] = "Splash-null2";

char lbl_1_data_476[13] = "Splash-null3";

char lbl_1_data_483[13] = "Splash-null4";

char lbl_1_data_490[13] = "Splash-null5";

char lbl_1_data_49D[13] = "Splash-null6";

char lbl_1_data_4AA[13] = "Splash-null7";

char lbl_1_data_4B7[13] = "Splash-null8";

char lbl_1_data_4C4[13] = "Splash-null9";

char lbl_1_data_4D1[14] = "Splash-null10";

char lbl_1_data_4DF[14] = "Splash-null11";

char lbl_1_data_4ED[14] = "Splash-null12";

char lbl_1_data_4FB[14] = "Splash-null13";

char lbl_1_data_509[14] = "Splash-null14";

char lbl_1_data_517[14] = "Splash-null15";

char lbl_1_data_525[14] = "Splash-null16";

char lbl_1_data_533[14] = "Splash-null17";

char lbl_1_data_541[15] = "Splash-null18";

char *lbl_1_data_550[18] = { lbl_1_data_45C, lbl_1_data_469, lbl_1_data_476, lbl_1_data_483, lbl_1_data_490,
    lbl_1_data_49D, lbl_1_data_4AA, lbl_1_data_4B7, lbl_1_data_4C4, lbl_1_data_4D1, lbl_1_data_4DF,
    lbl_1_data_4ED, lbl_1_data_4FB, lbl_1_data_509, lbl_1_data_517, lbl_1_data_525, lbl_1_data_533,
    lbl_1_data_541 };

char lbl_1_data_598[18] = "Splash-goal-null1";

char lbl_1_data_5AA[18] = "Splash-goal-null2";

char lbl_1_data_5BC[18] = "Splash-goal-null3";

char lbl_1_data_5CE[18] = "Splash-goal-null4";

char lbl_1_data_5E0[18] = "Splash-goal-null5";

char lbl_1_data_5F2[18] = "Splash-goal-null6";

char lbl_1_data_604[18] = "Splash-goal-null7";

char lbl_1_data_616[18] = "Splash-goal-null8";

char lbl_1_data_628[18] = "Splash-goal-null9";

char lbl_1_data_63A[19] = "Splash-goal-null10";

char lbl_1_data_64D[19] = "Splash-goal-null11";

char lbl_1_data_660[19] = "Splash-goal-null12";

char lbl_1_data_673[19] = "Splash-goal-null13";

char lbl_1_data_686[19] = "Splash-goal-null14";

char lbl_1_data_699[19] = "Splash-goal-null15";

char lbl_1_data_6AC[19] = "Splash-goal-null16";

char lbl_1_data_6BF[19] = "Splash-goal-null17";

char lbl_1_data_6D2[22] = "Splash-goal-null18";

char *lbl_1_data_6E8[18] = { lbl_1_data_598, lbl_1_data_5AA, lbl_1_data_5BC, lbl_1_data_5CE, lbl_1_data_5E0,
    lbl_1_data_5F2, lbl_1_data_604, lbl_1_data_616, lbl_1_data_628, lbl_1_data_63A, lbl_1_data_64D,
    lbl_1_data_660, lbl_1_data_673, lbl_1_data_686, lbl_1_data_699, lbl_1_data_6AC, lbl_1_data_6BF,
    lbl_1_data_6D2 };

static const M723RAMP lbl_1_rodata_1550[1] = { { { 0xFF, 0xFF, 0xFF, 0xFF }, { 0xFF, 0xFF, 0xFF, 0x00 }, 0.001f } };

static const s32 lbl_1_rodata_155C[9] = { 0, 1, 2, 3, 4, 10, 11, 12, 13 };

static const s32 lbl_1_rodata_1580[9] = { 5, 6, 7, 8, 9, 14, 15, 16, 17 };

const s32 *lbl_1_data_730[2] = { lbl_1_rodata_155C, lbl_1_rodata_1580 };

M723DELEGATE lbl_1_data_738 = { 0, -1, fn_1_155C0 };

static inline ANIMDATA *M723GameAnimGet(void)
{
    M723GAME *game = lbl_1_bss_0.game;

    return game->anim[0];
}

/* Splash particles: one particle model with hook fn_1_157A4, and the 18 spray nozzles (start points and directions) read from the stage model. */
void fn_1_146C8(M723OBJ30 *self)
{
    Vec from;
    Vec to;
    Vec dir;
    s16 id;
    HU3D_PARTICLE *part;
    s32 i;

    self->anim = M723GameAnimGet();
    id = Hu3DParticleCreate(self->anim, 0x800);
    part = Hu3DData[id].hookData;
    part->work = self;
    Hu3DModelPosSet(id, 0.0f, 0.0f, 0.0f);
    Hu3DModelLayerSet(id, 4);
    Hu3DModelCameraSet(id, 1);
    Hu3DParticleScaleSet(id, 0.0f);
    Hu3DParticleTPLvlSet(id, 0.0f);
    Hu3DParticleBlendModeSet(id, 0);
    Hu3DParticleHookSet(id, fn_1_157A4);
    self->mdl = id;
    self->part = part;
    id = M723GameMdlGet(5);
    for (i = 0; i < 18; i++) {
        Hu3DModelObjPosGet(id, lbl_1_data_550[i], &from);
        Hu3DModelObjPosGet(id, lbl_1_data_6E8[i], &to);
        PSVECSubtract(&to, &from, &dir);
        PSVECNormalize(&dir, &dir);
        PSVECScale(&dir, &dir, 20.0f);
        lbl_1_bss_10C[i].x = from.x;
        lbl_1_bss_10C[i].y = from.y;
        lbl_1_bss_10C[i].z = from.z;
        lbl_1_bss_1E4[i].x = dir.x;
        lbl_1_bss_1E4[i].y = dir.y;
        lbl_1_bss_1E4[i].z = dir.z;
    }
    M723_SETSTATE(self, lbl_1_data_738);
}

/* Emit one particle: type 2 drifts (accel), the others start at `a`; scale is randomised, alpha scaled by `alpha`. */
void fn_1_14940(M723OBJ30 *self, Vec *a, Vec *vel, s32 type, f32 scale, f32 alpha)
{
    HU3D_PARTICLE_DATA *d;
    s32 idx;
    s32 n;

    d = self->part->data;
    idx = self->idx;
    n = idx;
    while (n > 0) {
        d++;
        n--;
    }
    if (type == 2) {
        d->accel.x = a->x;
        d->accel.y = a->y;
        d->accel.z = a->z;
        d->pos.x = d->pos.y = d->pos.z = 0.0f;
    } else {
        d->pos.x = a->x;
        d->pos.y = a->y;
        d->pos.z = a->z;
    }
    d->vel.x = vel->x;
    d->vel.y = vel->y;
    d->vel.z = vel->z;
    d->scale = (1.2f * scale - 0.8f * scale) * frandf() + 0.8f * scale;
    d->time = type;
    d->parManId = 0;
    d->color.r = lbl_1_rodata_1550[0].from[0];
    d->color.g = lbl_1_rodata_1550[0].from[1];
    d->color.b = lbl_1_rodata_1550[0].from[2];
    d->color.a = lbl_1_rodata_1550[0].from[3];
    alpha = d->color.a * alpha;
    d->color.a = d->color.a * (s32)alpha;
    d->speedDecay = alpha;
    d->scaleBase = d->scale;
    idx++;
    idx &= 0x7FF;
    self->idx = idx;
}

/* Emit one particle like fn_1_14940, with the vectors passed by value. */
static inline void M723SplashEmitV(M723OBJ30 *self, Vec a, Vec vel, s32 type, f32 scale, f32 alpha)
{
    HU3D_PARTICLE_DATA *d;
    s32 idx;
    s32 n;

    d = self->part->data;
    idx = self->idx;
    n = idx;
    while (n > 0) {
        d++;
        n--;
    }
    if (type == 2) {
        M723VecCopy(&d->accel, &a);
        d->pos.x = d->pos.y = d->pos.z = 0.0f;
    } else {
        M723VecCopy(&d->pos, &a);
    }
    M723VecCopy(&d->vel, &vel);
    d->scale = (1.2f * scale - 0.8f * scale) * frandf() + 0.8f * scale;
    d->time = type;
    d->parManId = 0;
    d->color.r = lbl_1_rodata_1550[0].from[0];
    d->color.g = lbl_1_rodata_1550[0].from[1];
    d->color.b = lbl_1_rodata_1550[0].from[2];
    d->color.a = lbl_1_rodata_1550[0].from[3];
    alpha = d->color.a * alpha;
    d->color.a = d->color.a * (s32)alpha;
    d->speedDecay = alpha;
    d->scaleBase = d->scale;
    idx++;
    idx &= 0x7FF;
    self->idx = idx;
}

/* Spray burst: for each enabled nozzle row of `set`, emit 7 particles between each pair of neighbouring nozzles. */
void fn_1_14B38(M723OBJ30 *self, s32 set, s32 type)
{
    u8 rows[3][2] = { { 1, 1 }, { 1, 0 }, { 0, 1 } };
    s32 i;
    s32 j;
    s32 k;
    Vec pos;
    Vec from0;
    Vec from1;
    Vec vel;
    Vec dir0;
    Vec dir1;
    f32 scale;
    f32 alpha;

    for (i = 0; i < 2; i++) {
        if (rows[set][i]) {
            for (j = 0; j < 8; j++) {
                M723VecCopy(&from0, &lbl_1_bss_10C[lbl_1_data_730[i][j]]);
                M723VecCopy(&from1, &lbl_1_bss_10C[lbl_1_data_730[i][j + 1]]);
                M723VecCopy(&dir0, &lbl_1_bss_1E4[lbl_1_data_730[i][j]]);
                M723VecCopy(&dir1, &lbl_1_bss_1E4[lbl_1_data_730[i][j + 1]]);
                scale = fn_1_1E70(200.0f, 20.0f, j, 8);
                alpha = fn_1_1D90(1.0f, 0.5f, j, 8);
                for (k = 0; k < 7; k++) {
                    {
                        Vec out;
                        Vec a;
                        Vec b;
                        Vec *pb;
                        Vec *pa;

                        b = from1;
                        pb = &b;
                        a = from0;
                        pa = &a;
                        fn_1_1FAC(&out, pa, pb, k, 7);
                        M723VecCopy(&pos, &out);
                    }
                    {
                        Vec out;
                        Vec a;
                        Vec b;
                        Vec *pb;
                        Vec *pa;

                        b = dir1;
                        pb = &b;
                        a = dir0;
                        pa = &a;
                        fn_1_1FAC(&out, pa, pb, k, 7);
                        M723VecCopy(&vel, &out);
                    }
                    pos.x += -50.0f + 100.0f * frandf();
                    pos.y += 50.0f * frandf();
                    pos.z += -50.0f + 100.0f * frandf();
                    vel.x += -1.0f + 2.0f * frandf();
                    vel.y += -1.0f + 2.0f * frandf();
                    vel.z += -1.0f + 2.0f * frandf();
                    M723SplashEmitV(self, pos, vel, type, scale, alpha);
                }
            }
        }
    }
}

/* Emit one particle (type 2 drifts with the ship, others start at `accel`), scale 16..24. */
static inline void M723SplashEmit(M723OBJ30 *self, Vec accel, Vec vel, s32 type, f32 alpha)
{
    HU3D_PARTICLE_DATA *d;
    s32 idx;
    s32 n;

    d = self->part->data;
    idx = self->idx;
    n = idx;
    while (n > 0) {
        d++;
        n--;
    }
    if (type == 2) {
        M723VecCopy(&d->accel, &accel);
        d->pos.x = d->pos.y = d->pos.z = 0.0f;
    } else {
        M723VecCopy(&d->pos, &accel);
    }
    M723VecCopy(&d->vel, &vel);
    d->scale = 16.0f + 8.0f * frandf();
    d->time = type;
    d->parManId = 0;
    d->color.r = lbl_1_rodata_1550[0].from[0];
    d->color.g = lbl_1_rodata_1550[0].from[1];
    d->color.b = lbl_1_rodata_1550[0].from[2];
    d->color.a = lbl_1_rodata_1550[0].from[3];
    alpha = d->color.a * alpha;
    d->color.a = d->color.a * (s32)alpha;
    d->speedDecay = alpha;
    d->scaleBase = d->scale;
    idx++;
    idx &= 0x7FF;
    self->idx = idx;
}

/* Every other frame: a ring of 24 drifting splash particles around the ship. */
void fn_1_15160(M723OBJ30 *self)
{
    Vec accel;
    Vec vel;
    s32 i;
    f32 angle;
    f32 c;
    f32 s;
    f32 step;

    self->timer++;
    self->timer %= 2;
    if (self->timer == 0) {
        angle = 0.0f;
        step = 15.0f;
        for (i = 0; i < 24; i++) {
            c = cos(3.141592653589793 * angle / 180.0);
            s = sin(3.141592653589793 * angle / 180.0);
            accel.x = 40.0f * c + (-10.0f + 20.0f * frandf());
            accel.y = 1.0f + 10.0f * frandf();
            accel.z = 40.0f * s + (-10.0f + 20.0f * frandf());
            vel.x = 3.0f * c + (-1.0f + 2.0f * frandf());
            vel.y = 3.0f + (-1.0f + 2.0f * frandf());
            vel.z = 3.0f * s + (-1.0f + 2.0f * frandf());
            M723SplashEmit(self, accel, vel, 2, 1.0f);
            angle += step;
        }
    }
}

#pragma cplusplus on
extern "C" void fn_1_15578(M723OBJ30 *self)
{
    M723_RUNSTATE(self);
}
#pragma cplusplus reset

M723DELEGATE lbl_1_data_744 = { 0, -1, fn_1_156A0 };

/* Sequence-driven setup: choose the intro pose by frame, switch state at mode 3. */
void fn_1_155C0(M723OBJ15 *self)
{
    s32 frame;

    switch (MgSeqModeGet()) {
        case 2:
            frame = MgSeqFrameNoGet();
            if (frame <= 197) {
                fn_1_14B38((struct M723Obj30_s *)self, 1, 0);
            } else if (frame <= 365) {
                fn_1_14B38((struct M723Obj30_s *)self, 0, 0);
            } else if (frame <= 392) {
                fn_1_14B38((struct M723Obj30_s *)self, 2, 0);
            }
            break;
        case 3:
            M723_SETSTATE(self, lbl_1_data_744);
            break;
    }
}

M723DELEGATE lbl_1_data_750 = { 0, -1, fn_1_15760 };

M723DELEGATE lbl_1_data_75C = { 0, -1, fn_1_157A0 };

/* Pick the next state from the game flags once the game reports unk1E. */
void fn_1_156A0(M723OBJ15 *self)
{
    M723GAME *game = lbl_1_bss_0.game;

    if (game->unk1E) {
        M723GAME *game2 = lbl_1_bss_0.game;

        if (game2->unk1D) {
            M723_SETSTATE(self, lbl_1_data_750);
        } else {
            M723_SETSTATE(self, lbl_1_data_75C);
        }
    }
}

void fn_1_15760(void *self)
{
    fn_1_14B38((struct M723Obj30_s *)self, 1, 1);
    fn_1_15160(self);
}

void fn_1_157A0(void) { }

static inline Vec M723ShipPosGet(M723SHIP *ship)
{
    return M723VecGet(ship->p.pos);
}

/* Splash particle hook: fall, drift (type 2 follows the ship), fade the colour along the ramp and the alpha over 60 frames; drops die or stop at the water line. */
void fn_1_157A4(HU3D_MODEL *model, HU3D_PARTICLE *p, Mtx mtx)
{
    HU3D_PARTICLE_DATA *d;
    s16 c;
    HU3D_PARTICLE_DATA *q;
    HU3D_PARTICLE_DATA *end = p->data + p->maxCnt;

    if (p->count == 0) {
        for (q = p->data; q != end; q++) {
            q->scale = 0.0f;
        }
    }
    for (d = p->data; d != end; d++) {
        if (d->scale <= 0.0f) {
            continue;
        }
        d->vel.y -= lbl_1_bss_108;
        if (d->time == 2) {
            Vec pos;

            pos = M723ShipPosGet(lbl_1_bss_0.unk10);
            pos.y = 0.0f;
            PSVECAdd(&d->vel, &d->accel, &d->accel);
            PSVECAdd(&pos, &d->accel, &d->pos);
        } else {
            PSVECAdd(&d->vel, &d->pos, &d->pos);
        }
        c = d->color.r + lbl_1_rodata_1550[d->time].rate * (lbl_1_rodata_1550[d->time].to[0] - lbl_1_rodata_1550[d->time].from[0]);
        if (c < 0) {
            c = 0;
        } else if (c > 255) {
            c = 255;
        }
        d->color.r = c;
        c = d->color.g + lbl_1_rodata_1550[d->time].rate * (lbl_1_rodata_1550[d->time].to[1] - lbl_1_rodata_1550[d->time].from[1]);
        if (c < 0) {
            c = 0;
        } else if (c > 255) {
            c = 255;
        }
        d->color.g = c;
        c = d->color.b + lbl_1_rodata_1550[d->time].rate * (lbl_1_rodata_1550[d->time].to[2] - lbl_1_rodata_1550[d->time].from[2]);
        if (c < 0) {
            c = 0;
        } else if (c > 255) {
            c = 255;
        }
        d->color.b = c;
        c = fn_1_1DF4(d->speedDecay, 0.0f, ++d->parManId, 60);
        if (c < 1) {
            d->scale = 0.0f;
        }
        d->color.a = c;
        if (d->pos.y < 0.0f) {
            switch (d->time) {
                case 0:
                case 2:
                    d->scale = 0.0f;
                    break;
                case 1:
                    d->pos.y = 0.0f;
                    break;
            }
        }
        if (d->scale) {
            d->scale = d->scaleBase;
            d->scaleBase += 0.01f;
            if (d->scaleBase <= 0.01f) {
                d->scale = 0.0f;
            }
        }
    }
    DCStoreRangeNoSync(p->data, p->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

M723VFUNC lbl_1_data_768[3] = { NULL, NULL, (M723VFUNC)fn_1_15578 };


/* .bss: the last one declared comes first. */
Vec lbl_1_bss_1E4[18];
Vec lbl_1_bss_10C[18];
