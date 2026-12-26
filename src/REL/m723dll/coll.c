/* m723: collision list and course segments. */
#define MATH_CPLUSPLUS_INLINE /* sqrtf as the C++ files of the original have it */
#include "REL/m723dll.h"

M723LIST *fn_1_6700(M723LIST *self)
{
    memset(self, 0, sizeof(M723LIST));
    return self;
}

void *fn_1_673C(void *self, s16 del)
{
    if (self) {
        if (del > 0) {
            fn_1_3AE4(self);
        }
    }
    return self;
}

/* Circle overlap test on the XZ plane between two bodies. */
s32 fn_1_6788(M723BODY *a, M723BODY *b)
{
    Vec pa = a->pos;
    Vec pb = b->pos;
    Vec d;
    f32 ra;
    f32 rb;

    pa.y = 0.0f;
    pb.y = 0.0f;
    ra = a->end.x;
    rb = b->end.x;
    PSVECSubtract(&pa, &pb, &d);
    if (PSVECMag(&d) > ra + rb) {
        return 0;
    }
    return 1;
}

/* Sphere overlap test between two bodies. */
s32 fn_1_6864(M723BODY *a, M723BODY *b)
{
    Vec pa = a->pos;
    Vec pb = b->pos;
    Vec d;
    f32 ra = a->end.x;
    f32 rb = b->end.x;

    PSVECSubtract(&pa, &pb, &d);
    if (PSVECMag(&d) > ra + rb) {
        return 0;
    }
    return 1;
}

/* Circle test plus a height test: TRUE when `a` is not above `b`. */
s32 fn_1_6920(M723BODY *a, M723BODY *b)
{
    f32 top;
    f32 diff;

    if (!fn_1_6A44(a, b)) {
        return 0;
    }
    top = a->pos.y - a->end.x;
    diff = top - b->pos.y;
    if (0.0f < diff) {
        return 0;
    }
    return 1;
}

/* TRUE when the XZ point is inside the body's circle. */
s32 fn_1_69C8(Vec *pos, M723BODY *obj)
{
    f32 dx = pos->x - obj->pos.x;
    f32 dz = pos->z - obj->pos.z;
    f32 r = obj->end.x;

    if (dx * dx + dz * dz > r * r) {
        return 0;
    }
    return 1;
}

/* Circle `a` (position + radius end.x) against the XZ segment of `b` (pos to end). */
u8 fn_1_6A44(M723BODY *a, M723BODY *b)
{
    f32 r;
    f32 dz0;
    f32 dx0;
    f32 r2;
    f32 dz1;
    f32 dx1;
    f32 cross;
    Vec seg;
    Vec ap;
    Vec n;
    Vec nn;
    Vec d;
    Vec hit;
    f32 dist;
    u8 inside;
    u8 inside2;

    dx0 = b->pos.x - a->pos.x;
    dz0 = b->pos.z - a->pos.z;
    r = a->end.x;
    if (dx0 * dx0 + dz0 * dz0 > r * r) {
        inside = 0;
    } else {
        inside = 1;
    }
    if (inside) {
        return 1;
    }
    dx1 = b->end.x - a->pos.x;
    dz1 = b->end.z - a->pos.z;
    r2 = a->end.x;
    if (dx1 * dx1 + dz1 * dz1 > r2 * r2) {
        inside2 = 0;
    } else {
        inside2 = 1;
    }
    if (inside2) {
        return 1;
    }
    cross = 0.0f;
    seg.x = seg.y = seg.z = 0.0f;
    ap.x = ap.y = ap.z = 0.0f;
    n.x = n.y = n.z = 0.0f;
    nn.x = nn.y = nn.z = 0.0f;
    d.x = d.y = d.z = 0.0f;
    hit.x = hit.y = hit.z = 0.0f;
    seg.x = b->end.x - b->pos.x;
    seg.z = b->end.z - b->pos.z;
    ap.x = a->pos.x - b->pos.x;
    ap.z = a->pos.z - b->pos.z;
    cross = seg.x * ap.z + seg.z * ap.x;
    if (cross == 0.0f) {
        hit.x = a->pos.x;
        hit.z = a->pos.z;
    } else {
        n.x = seg.z * cross;
        n.z = -(seg.x * cross);
        fn_1_291C(&n, &nn);
        d.x = b->pos.x - a->pos.x;
        d.z = b->pos.z - a->pos.z;
        dist = M723Abs(nn.x * d.x + nn.z * d.z);
        if (dist > a->end.x) {
            return 0;
        }
        hit.x = a->pos.x + nn.x * dist;
        hit.z = a->pos.z + nn.z * dist;
    }
    if (b->pos.x < hit.x && hit.x < b->end.x) {
        return 1;
    }
    if (b->end.x < hit.x && hit.x < b->pos.x) {
        return 1;
    }
    if (b->pos.z < hit.z && hit.z < b->end.z) {
        return 1;
    }
    if (b->end.z < hit.z && hit.z < b->pos.z) {
        return 1;
    }
    return 0;
}

/* Add an item to the first free slot; returns the slot or -1. */
s16 fn_1_6E64(M723LIST *self, void *item)
{
    s32 i;

    for (i = 0; i < 64; i++) {
        if (!self->list[i]) {
            break;
        }
    }
    if (i >= 64) {
        return -1;
    }
    self->list[i] = item;
    return i;
}

void fn_1_6EB8(M723LIST *self, s16 idx)
{
    if (idx < 0 || idx >= 64) {
        return;
    }
    self->list[idx] = NULL;
}

/* Pairwise collision pass: clears hit/block, then tests each masked pair once. */
void fn_1_6EE8(M723LIST *self)
{
    s32 i;
    s32 j;
    M723BODY *a;
    M723BODY *b;

    for (i = 0; i < 64; i++) {
        if (self->list[i]) {
            ((M723BODY *)self->list[i])->block = 0;
            ((M723BODY *)self->list[i])->hit = 0;
        }
    }
    for (i = 0; i < 64; i++) {
        a = self->list[i];
        if (a && a->kind && a->mask) {
            for (j = 0; j < 64; j++) {
                b = self->list[j];
                if (b && !(a->block & b->id) && b->kind && i != j && (a->mask & b->id)) {
                    switch (a->shape) {
                        case 0:
                            switch (b->shape) {
                                case 0: {
                                    f32 rb;
                                    f32 ra;
                                    Vec d;
                                    Vec pb;
                                    Vec pa;
                                    u8 hit;

                                    pa = a->pos;
                                    pb = b->pos;
                                    ra = a->end.x;
                                    rb = b->end.x;
                                    PSVECSubtract(&pa, &pb, &d);
                                    if (PSVECMag(&d) > ra + rb) {
                                        hit = 0;
                                    } else {
                                        hit = 1;
                                    }
                                    if (hit == 1) {
                                        a->hit |= b->id;
                                        b->hit |= a->id;
                                    }
                                    break;
                                }
                                case 1: {
                                    f32 diff;
                                    f32 top;
                                    u8 hit;

                                    if (!fn_1_6A44(a, b)) {
                                        hit = 0;
                                    } else {
                                        top = a->pos.y - a->end.x;
                                        diff = top - b->pos.y;
                                        if (0.0f < diff) {
                                            hit = 0;
                                        } else {
                                            hit = 1;
                                        }
                                    }
                                    if (hit == 1) {
                                        a->hit |= b->id;
                                        b->hit |= a->id;
                                    }
                                    break;
                                }
                                case 2: {
                                    f32 rb;
                                    f32 ra;
                                    Vec d;
                                    Vec pb;
                                    Vec pa;
                                    u8 hit;

                                    pa = a->pos;
                                    pb = b->pos;
                                    pa.y = 0.0f;
                                    pb.y = 0.0f;
                                    ra = a->end.x;
                                    rb = b->end.x;
                                    PSVECSubtract(&pa, &pb, &d);
                                    if (PSVECMag(&d) > ra + rb) {
                                        hit = 0;
                                    } else {
                                        hit = 1;
                                    }
                                    if (hit == 1) {
                                        a->hit |= b->id;
                                        b->hit |= a->id;
                                    }
                                    break;
                                }
                            }
                            break;
                        case 1:
                            break;
                        case 2:
                            switch (b->shape) {
                                case 2: {
                                    f32 rb;
                                    f32 ra;
                                    Vec d;
                                    Vec pb;
                                    Vec pa;
                                    u8 hit;

                                    pa = a->pos;
                                    pb = b->pos;
                                    pa.y = 0.0f;
                                    pb.y = 0.0f;
                                    ra = a->end.x;
                                    rb = b->end.x;
                                    PSVECSubtract(&pa, &pb, &d);
                                    if (PSVECMag(&d) > ra + rb) {
                                        hit = 0;
                                    } else {
                                        hit = 1;
                                    }
                                    if (hit == 1) {
                                        a->hit |= b->id;
                                        b->hit |= a->id;
                                    }
                                    break;
                                }
                            }
                            break;
                    }
                    a->block |= b->id;
                    b->block |= a->id;
                }
            }
        }
    }
}

M723COURSE *fn_1_7380(M723COURSE *self)
{
    memset(self, 0, sizeof(M723COURSE));
    return self;
}

void *fn_1_73BC(void *self, s16 del)
{
    if (self) {
        if (del > 0) {
            fn_1_3AE4(self);
        }
    }
    return self;
}

/* Build the per-segment table and the course center. */
void fn_1_7408(M723COURSE *self, M723SEG *seg, s32 count)
{
    M723SEGENT *ent = self->ent;
    Vec sum;
    Vec mid;
    s32 i;

    sum.x = sum.y = sum.z = 0.0f;
    self->segs = seg;
    self->count = count;
    for (i = 0; i < count && i < 20; i++, ent++, seg++) {
        ent->seg = seg;
        ent->d.x = seg->a.x - seg->b.x;
        ent->d.z = seg->a.z - seg->b.z;
        ent->lenSq = ent->d.x * ent->d.x + ent->d.z * ent->d.z;
        mid.x = (seg->a.x + seg->b.x) / 2.0f;
        mid.y = 0.0f;
        mid.z = (seg->a.z + seg->b.z) / 2.0f;
        sum.x += mid.x;
        sum.z += mid.z;
    }
    self->center.x = sum.x / self->count;
    self->center.y = 0.0f;
    self->center.z = sum.z / self->count;
}

/* Add a tracked object to the first free slot; returns the slot or -1. */
s16 fn_1_7598(M723COURSE *self, void *obj)
{
    s32 i;

    for (i = 0; i < 10; i++) {
        if (!self->objs[i]) {
            break;
        }
    }
    if (i < 10) {
        self->objs[i] = obj;
    } else {
        return -1;
    }
    return i;
}

void fn_1_75F8(M723COURSE *self, s16 idx)
{
    if (idx < 0 || idx >= 10) {
        return;
    }
    self->objs[idx] = NULL;
}

/* Per-frame course update: for every registered solid body, test it against every wall segment. */
void fn_1_762C(M723COURSE *self)
{
    s32 i;
    s32 j;

    for (i = 0; i < 10; i++) {
        if (self->objs[i]) {
            ((M723CBODY *)self->objs[i])->prev = ((M723CBODY *)self->objs[i])->id;
            ((M723CBODY *)self->objs[i])->id = -1;
            if (((M723CBODY *)self->objs[i])->kind == 1) {
                for (j = 0; j < self->count; j++) {
                    fn_1_7700(self, i, j);
                }
            }
        }
    }
}

/* Push body `obj` out of wall segment `seg`: find the closest point of the wall, and if the body overlaps it,
 * move the body to the side of the wall that faces the course center and record the push direction. */
void fn_1_7700(M723COURSE *self, s32 obj, s32 seg)
{
    M723CBODY *body = self->objs[obj];
    M723SEGENT *ent = &self->ent[seg];
    M723SEG *wall = ent->seg;
    Vec d = ent->d;
    Vec foot;
    Vec toBody;
    Vec toFoot;
    Vec nrm;
    Vec center;
    f32 lenSq;
    f32 t;
    f32 distBody;
    f32 distFoot;
    f32 q;
    f32 numer;
    f32 dist;

    foot.x = foot.y = foot.z = 0.0f;
    lenSq = ent->lenSq;
    numer = -1.0f * (d.x * (wall->a.x - body->pos->x) + d.z * (wall->a.z - body->pos->z));
    if (lenSq) {
        q = numer / lenSq;
    } else {
        q = 0.0f;
    }
    t = q;
    foot.x = wall->a.x + d.x * t;
    foot.z = wall->a.z + d.z * t;
    d.x = body->pos->x - foot.x;
    d.z = body->pos->z - foot.z;
    dist = fn_1_2D44(d.x, d.z);
    if (dist < body->radius) {
        center = self->center;
        toBody.x = center.x - body->pos->x;
        toBody.y = 0.0f;
        toBody.z = center.z - body->pos->z;
        distBody = fn_1_2D44(toBody.x, toBody.z);
        toFoot.x = center.x - foot.x;
        toFoot.y = 0.0f;
        toFoot.z = center.z - foot.z;
        distFoot = fn_1_2D44(toFoot.x, toFoot.z);
        if (distBody < distFoot) {
            body->push.x = d.x;
            body->push.z = d.z;
        } else if (distBody > distFoot) {
            body->push.x = d.x = -d.x;
            body->push.z = d.z = -d.z;
        } else {
            if (toFoot.x < 0.0f) {
                body->push.x = d.x = -fabsf(ent->d.z);
            } else {
                body->push.x = d.x = fabsf(ent->d.z);
            }
            if (toFoot.z < 0.0f) {
                body->push.z = d.z = -fabsf(ent->d.x);
            } else {
                body->push.z = d.z = fabsf(ent->d.x);
            }
        }
        fn_1_291C(&d, &nrm);
        body->pos->x = foot.x + nrm.x * body->radius;
        body->pos->z = foot.z + nrm.z * body->radius;
        body->id = seg;
    }
}
