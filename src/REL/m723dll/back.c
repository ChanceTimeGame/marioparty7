/* m723: the scrolling background models. */
#define MATH_CPLUSPLUS_INLINE /* sqrtf as the C++ files of the original have it */
#include "REL/m723dll.h"

extern M723VFUNC lbl_1_data_43C[3];
extern M723VFUNC lbl_1_data_448[4];

M723OBJ34 *fn_1_12AB0(M723OBJ34 *self, s16 *mdls)
{
    s32 i;

    fn_1_3A0(&self->base, 0x6B, 0, 0);
    self->base.vtbl = lbl_1_data_448;
    memset(&self->mdl, 0, 0x74);
    for (i = 0; i < 2; i++) {
        self->mdl[i] = (s16)mdls[i];
    }
    fn_1_12BF4(self);
    return self;
}

void *fn_1_12B54(void *self, s16 del)
{
    s32 i;

    if (self) {
        ((M723OBJ34 *)self)->base.vtbl = lbl_1_data_448;
        for (i = 0; i < 8; i++) {
            Hu3DModelKill(((M723OBJ34 *)self)->mdlA[i]);
            Hu3DModelKill(((M723OBJ34 *)self)->mdlB[i]);
        }
        fn_1_458(&((M723OBJ34 *)self)->base, 0);
        if (del > 0) {
            fn_1_3AE4(self);
        }
    }
    return self;
}

M723DELEGATE lbl_1_data_400 = { 0, -1, fn_1_1348C };

/* Object 34 setup: link the two model sets eight times, place the first three items. */
void fn_1_12BF4(M723OBJ34 *self)
{
    s32 i;
    s16 mdl;
    s32 j;
    M723OBJ34ITEM *item; /* walks the items in step with j but is never read */

    for (i = 0; i < 8; i++) {
        mdl = Hu3DModelLink(self->mdl[0]);
        Hu3DModelAttrSet(mdl, 1);
        Hu3DModelAttrSet(mdl, HU3D_MOTATTR_LOOP);
        Hu3DModelLayerSet(mdl, 3);
        self->mdlA[i] = mdl;
        mdl = Hu3DModelLink(self->mdl[1]);
        Hu3DModelAttrSet(mdl, 1);
        Hu3DModelAttrSet(mdl, HU3D_MOTATTR_LOOP);
        Hu3DModelLayerSet(mdl, 0);
        self->mdlB[i] = mdl;
    }
    item = self->items;
    j = 0;
    while (j < 3) {
        fn_1_12D74(self, j, -60059.996f + 60059.996f * j);
        j++;
        item++;
    }
    self->num = j;
    self->unk88 = -10.0f;
    M723_SETSTATE(self, lbl_1_data_400);
}

/* Place item `idx` at depth `z` with its four models. */
void fn_1_12D74(M723OBJ34 *self, s32 idx, f32 z)
{
    M723OBJ34ITEM *item; /* walks the items in step with j but is never read */
    s16 mdl;

    if (idx < 0 || idx >= 4) {
        return;
    }
    item = &self->items[idx];
    item->active = 1;
    item->z = z;
    mdl = self->mdlA[idx * 2];
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, item->z);
    item->mdl[0] = mdl;
    mdl = self->mdlA[idx * 2 + 1];
    if (!self->unk40) {
        Hu3DModelAttrReset(mdl, 1);
    }
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, item->z);
    Hu3DModelRotSet(mdl, 0.0f, 180.0f, 0.0f);
    item->mdl[1] = mdl;
    mdl = self->mdlB[idx * 2];
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, item->z);
    item->mdl[2] = mdl;
    mdl = self->mdlB[idx * 2 + 1];
    if (!self->unk40) {
        Hu3DModelAttrReset(mdl, 1);
    }
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, item->z);
    Hu3DModelRotSet(mdl, 0.0f, 180.0f, 0.0f);
    item->mdl[3] = mdl;
}

/* Object 34 update: scroll the items by unk88; an item past the far end is hidden and the next slot is placed behind the others. */
void fn_1_12F74(M723OBJ34 *self)
{
    s32 i;
    s32 k;
    s32 m;
    s32 n;
    u8 wrapped;
    M723OBJ34ITEM *item;
    f32 speed;
    f32 z;
    f32 last;
    f32 over;

    speed = self->unk88;
    wrapped = 0;
    item = self->items;
    i = 0;
    while (i < 4) {
        if (item->active) {
            z = item->z + speed;
            if (z >= -90089.99f) {
                for (k = 0; k < 4; k++) {
                    Hu3DModelPosSet(item->mdl[k], 0.0f, 0.0f, z);
                }
                item->z = z;
            } else {
                item->active = 0;
                for (m = 0; m < 4; m++) {
                    Hu3DModelAttrSet(item->mdl[m], 1);
                }
                wrapped = 1;
                last = z;
            }
        }
        i++;
        item++;
    }
    if (wrapped) {
        n = self->num;
        over = last - -90089.99f;
        fn_1_12D74(self, n, 90089.99f + over);
        n++;
        n %= 4;
        self->num = n;
    }
}

/* Hide the rotated models of every active item (unk40 keeps new ones hidden). */
void fn_1_132AC(M723OBJ34 *self)
{
    u8 hide[4] = { 0, 1, 0, 1 };
    M723OBJ34ITEM *item = self->items;
    s32 i;
    s32 k;

    for (i = 0; i < 4; i++, item++) {
        if (item->active) {
            for (k = 0; k < 4; k++) {
                if (hide[k]) {
                    Hu3DModelAttrSet(item->mdl[k], 1);
                }
            }
        }
    }
    self->unk40 = 1;
}

/* Show the rotated models of every active item again. */
void fn_1_13378(M723OBJ34 *self)
{
    u8 show[4] = { 0, 1, 0, 1 };
    M723OBJ34ITEM *item = self->items;
    s32 i;
    s32 k;

    for (i = 0; i < 4; i++, item++) {
        if (item->active) {
            for (k = 0; k < 4; k++) {
                if (show[k]) {
                    Hu3DModelAttrReset(item->mdl[k], 1);
                }
            }
        }
    }
    self->unk40 = 0;
}

#pragma cplusplus on
extern "C" void fn_1_13444(M723OBJ34 *self)
{
    M723_RUNSTATE(self);
}
#pragma cplusplus reset

M723DELEGATE lbl_1_data_40C = { 0, -1, fn_1_135A4 };

/* Object 34 intro state: scroll; when play starts hide the rotated models and switch to the play state. */
void fn_1_1348C(M723OBJ34 *self)
{
    fn_1_12F74(self);
    if (MgSeqModeGet() == 5) {
        fn_1_132AC(self);
        M723_SETSTATE(self, lbl_1_data_40C);
    }
}

M723DELEGATE lbl_1_data_418 = { 0, -1, fn_1_13618 };

void fn_1_135A4(M723OBJ34 *self)
{
    fn_1_12F74(self);
    if (MgSeqModeGet() != 5) {
        M723_SETSTATE(self, lbl_1_data_418);
    }
}

/* Object 34 end state: at the game end slow the scroll (unless flag 1D) and show the rotated models; keep scrolling. */
void fn_1_13618(M723OBJ34 *self)
{
    switch (self->step) {
        case 0:
            if (M723GameFlag1E() == 1) {
                if (M723GameFlag1D() == 0) {
                    self->unk88 /= 10.0f;
                }
                fn_1_13378(self);
                self->step++;
            }
            break;
    }
    fn_1_12F74(self);
}

void fn_1_13750(void) { }

M723OBJ38 *fn_1_13754(M723OBJ38 *self, s16 *mdls)
{
    s32 i;

    fn_1_3A0(&self->base, 0x6A, 0, 0);
    self->base.vtbl = lbl_1_data_43C;
    memset(&self->mdl, 0, 0x418);
    for (i = 0; i < 24; i++) {
        self->mdl[i] = (s16)mdls[i];
    }
    fn_1_13934(self);
    return self;
}

void *fn_1_137F8(void *self, s16 del)
{
    s32 i;
    s32 j;

    if (self) {
        ((M723OBJ38 *)self)->base.vtbl = lbl_1_data_43C;
        for (i = 0; i < 8; i++) {
            for (j = 0; j < 3; j++) {
                Hu3DModelKill(((M723OBJ38 *)self)->mdlA[i][j]);
                if (((M723OBJ38 *)self)->mdlB[i][j] != -1) {
                    Hu3DModelKill(((M723OBJ38 *)self)->mdlB[i][j]);
                }
                if (((M723OBJ38 *)self)->mdlC[i][j] != -1) {
                    Hu3DModelKill(((M723OBJ38 *)self)->mdlC[i][j]);
                }
            }
            Hu3DModelKill(((M723OBJ38 *)self)->mdlD[i]);
            Hu3DModelKill(((M723OBJ38 *)self)->mdlE[i]);
        }
        fn_1_458(&((M723OBJ38 *)self)->base, 0);
        if (del > 0) {
            fn_1_3AE4(self);
        }
    }
    return self;
}

M723DELEGATE lbl_1_data_424 = { 0, -1, fn_1_14458 };

static const M723SPAWN lbl_1_rodata_144C[12] = {
    { 1, -10000.0f, 0.0f, 0 },
    { 1, 0.0f, 10000.0f, 1 },
    { 1, 10000.0f, 20000.0f, 2 },
    { 1, 20000.0f, 30000.0f, 3 },
    { 1, 30000.0f, 40000.0f, 0 },
    { 1, 40000.0f, 50000.0f, 1 },
    { 1, 50000.0f, 60000.0f, 2 },
    { 0, 60000.0f, 70000.0f, 0 },
    { 0, 70000.0f, 80000.0f, 1 },
    { 0, 80000.0f, 90000.0f, 4 },
    { 0, 90000.0f, 100000.0f, 0 },
    { 0, 0.0f, 0.0f, 6 },
};

/* Object 38 update: scroll the entries (hide those past the far end), then spawn new ones from the schedule, which loops. */
/* Links the per-lane models (8 lanes x 3), shows the shared ones and queues the first spawns. */
void fn_1_13934(M723OBJ38 *self)
{
    s32 layer[3] = { 3, 1, 3 };
    s16 idx[3][3] = { { 0, 1, 8 }, { 2, -1, 9 }, { 4, -1, 10 } };
    s32 j;
    s32 i;
    s16 mdl;
    s16 shared;
    s32 k;
    const M723SPAWN *spawn;
    s32 n;
    f32 unused;
    M723DELEGATE state;

    for (j = 0; j < 8; j++) {
        for (i = 0; i < 3; i++) {
            mdl = Hu3DModelLink(self->mdl[idx[0][i]]);
            Hu3DModelAttrSet(mdl, 1);
            Hu3DModelAttrSet(mdl, HU3D_MOTATTR_LOOP);
            Hu3DModelLayerSet(mdl, layer[i]);
            self->mdlA[j][i] = mdl;
            if (idx[1][i] != -1) {
                mdl = Hu3DModelLink(self->mdl[idx[1][i]]);
                Hu3DModelAttrSet(mdl, 1);
                Hu3DModelAttrSet(mdl, HU3D_MOTATTR_LOOP);
                Hu3DModelLayerSet(mdl, layer[i]);
                self->mdlB[j][i] = mdl;
            } else {
                self->mdlB[j][i] = -1;
            }
            if (idx[2][i] != -1) {
                mdl = Hu3DModelLink(self->mdl[idx[2][i]]);
                Hu3DModelAttrSet(mdl, 1);
                Hu3DModelAttrSet(mdl, HU3D_MOTATTR_LOOP);
                Hu3DModelLayerSet(mdl, layer[i]);
                self->mdlC[j][i] = mdl;
            } else {
                self->mdlC[j][i] = -1;
            }
        }
        mdl = Hu3DModelLink(self->mdl[6]);
        Hu3DModelAttrSet(mdl, 1);
        Hu3DModelAttrSet(mdl, HU3D_MOTATTR_LOOP);
        Hu3DModelLayerSet(mdl, 3);
        self->mdlD[j] = mdl;
        mdl = Hu3DModelLink(self->mdl[7]);
        Hu3DModelAttrSet(mdl, 1);
        Hu3DModelAttrSet(mdl, HU3D_MOTATTR_LOOP);
        Hu3DModelLayerSet(mdl, 3);
        self->mdlE[j] = mdl;
    }
    for (k = 0; k < 13; k++) {
        shared = self->mdl[k + 11];
        Hu3DModelAttrSet(shared, 1);
        Hu3DModelAttrSet(shared, HU3D_MOTATTR_LOOP);
        Hu3DModelLayerSet(shared, 3);
        self->mdlF[k] = shared;
    }
    spawn = lbl_1_rodata_144C;
    unused = 0.0f;
    for (n = 0; n < 32; n++, spawn++) {
        if (spawn->type == 6 || !spawn->flag) {
            break;
        }
        fn_1_13EF8(self, spawn->type, spawn->start);
    }
    self->spawnIdx = n;
    self->time = 90089.99f - lbl_1_rodata_144C[0].start;
    self->unk128 = -20.0f;
    state = lbl_1_data_424;
    self->state = state;
}

void fn_1_13D44(M723OBJ38 *self)
{
    M723OBJ38ENT *ent;
    const M723SPAWN *spawn;
    s32 k;
    s32 m;
    s16 idx;
    s32 i;
    f32 t;
    f32 speed;

    speed = self->unk128;
    ent = self->ents;
    i = 0;
    while (i < 32) {
        if (ent->active) {
            if ((ent->z += speed) < -15014.999f) {
                for (k = 0; k < 3; k++) {
                    if (ent->mdl[k] != -1) {
                        Hu3DModelAttrSet(ent->mdl[k], 1);
                    }
                }
                ent->active = 0;
            } else {
                ent->pos.z = ent->z;
                for (m = 0; m < 3; m++) {
                    if (ent->mdl[m] != -1) {
                        Hu3DModelPosSetV(ent->mdl[m], &ent->pos);
                    }
                }
            }
        }
        i++;
        ent++;
    }
    idx = self->spawnIdx;
    spawn = &lbl_1_rodata_144C[idx];
    t = self->time - speed;
    while (TRUE) {
        if (spawn->type == 6 || t < spawn->t) {
            break;
        }
        fn_1_13EF8(self, spawn->type, 60059.996f + spawn->t - t);
        spawn++;
        idx++;
    }
    if (t >= 120119.99f) {
        t = -120119.99f + t;
        idx = 0;
    }
    self->spawnIdx = idx;
    self->time = t;
}

/* Starts a free entry of the given type at z (type 5 places the shared set instead). */
void fn_1_13EF8(M723OBJ38 *self, s32 type, f32 z)
{
    s32 idx;
    s32 i;
    M723OBJ38ENT *ent;
    s16 *cnt;
    s32 k;
    s32 m;
    s16 mdl;
    Vec pos;

    idx = self->entCnt;
    for (i = 0; i < 32; i++) {
        if (!self->ents[idx].active) {
            break;
        }
        idx++;
        idx %= 32;
    }
    if (i >= 32) {
        return;
    }
    ent = &self->ents[idx];
    cnt = self->cnt;
    ent->active = 1;
    ent->z = z;
    switch (type) {
        case 0:
            ent->mdl[0] = self->mdlA[cnt[0]][0];
            ent->mdl[1] = self->mdlA[cnt[0]][1];
            ent->mdl[2] = self->mdlA[cnt[0]][2];
            cnt[0]++;
            cnt[0] = cnt[0] % 8;
            ent->pos.x = 13000.0f;
            ent->pos.y = 0.0f;
            ent->pos.z = ent->z;
            break;
        case 1:
            ent->mdl[0] = self->mdlB[cnt[1]][0];
            ent->mdl[1] = -1;
            ent->mdl[2] = self->mdlB[cnt[0]][2];
            cnt[1]++;
            cnt[1] = cnt[1] % 8;
            ent->pos.x = 20000.0f;
            ent->pos.y = 0.0f;
            ent->pos.z = ent->z;
            break;
        case 2:
            ent->mdl[0] = self->mdlC[cnt[2]][0];
            ent->mdl[1] = -1;
            ent->mdl[2] = self->mdlC[cnt[0]][2];
            cnt[2]++;
            cnt[2] = cnt[2] % 8;
            ent->pos.x = 30000.0f;
            ent->pos.y = 0.0f;
            ent->pos.z = ent->z;
            break;
        case 3:
            ent->mdl[0] = self->mdlD[cnt[3]];
            ent->mdl[1] = -1;
            ent->mdl[2] = -1;
            cnt[3]++;
            cnt[3] = cnt[3] % 8;
            ent->pos.x = 40000.0f;
            ent->pos.y = 0.0f;
            ent->pos.z = ent->z;
            break;
        case 4:
            ent->mdl[0] = self->mdlE[cnt[4]];
            ent->mdl[1] = -1;
            ent->mdl[2] = -1;
            cnt[4]++;
            cnt[4] = cnt[4] % 8;
            ent->pos.x = 35000.0f;
            ent->pos.y = 0.0f;
            ent->pos.z = ent->z;
            break;
        case 5:
            ent->active = 0;
            pos.x = 0.0f;
            pos.y = 0.0f;
            pos.z = ent->z;
            for (m = 0; m < 13; m++) {
                mdl = self->mdlF[m];
                Hu3DModelAttrReset(mdl, 1);
                Hu3DModelAttrSet(mdl, HU3D_MOTATTR_LOOP);
                if (m == 12) {
                    Hu3DModelAttrSet(mdl, 8);
                }
                Hu3DModelPosSetV(mdl, &pos);
            }
            return;
    }
    for (k = 0; k < 3; k++) {
        if (ent->mdl[k] != -1) {
            Hu3DModelAttrReset(ent->mdl[k], 1);
            Hu3DModelPosSetV(ent->mdl[k], &ent->pos);
        }
    }
    idx++;
    idx %= 32;
    self->entCnt = idx;
}

/* Hide every active entry and clear the count. */
void fn_1_14364(M723OBJ38 *self)
{
    M723OBJ38ENT *ent = self->ents;
    s32 i;
    s32 j;

    for (i = 0; i < 32; i++, ent++) {
        if (ent->active) {
            for (j = 0; j < 3; j++) {
                if (ent->mdl[j] != -1) {
                    Hu3DModelAttrSet(ent->mdl[j], 1);
                }
            }
            ent->active = 0;
        }
    }
    self->entCnt = 0;
}

#pragma cplusplus on
extern "C" void fn_1_14410(M723OBJ38 *self)
{
    M723_RUNSTATE(self);
}
#pragma cplusplus reset

M723DELEGATE lbl_1_data_430 = { 0, -1, fn_1_144CC };

void fn_1_14458(M723OBJ38 *self)
{
    fn_1_13D44(self);
    if (MgSeqModeGet() != 5) {
        M723_SETSTATE(self, lbl_1_data_430);
    }
}

/* Object 38 end state: at the game end clear the entries (unless flag 1D) and restart with 5; keep updating. */
void fn_1_144CC(M723OBJ38 *self)
{
    switch (self->step) {
        case 0:
            if (M723GameFlag1E() == 1) {
                if (M723GameFlag1D() == 0) {
                    self->unk128 = 0.0f;
                    fn_1_14364(self);
                    fn_1_13EF8(self, 5, 0.0f);
                }
                self->step++;
            }
            break;
    }
    fn_1_13D44(self);
}

void fn_1_145F4(void) { }

M723VFUNC lbl_1_data_43C[3] = { NULL, NULL, (M723VFUNC)fn_1_14410 };

M723VFUNC lbl_1_data_448[4] = { NULL, NULL, (M723VFUNC)fn_1_13444, NULL };
