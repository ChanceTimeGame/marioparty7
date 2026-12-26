#define MATH_CPLUSPLUS_INLINE
#include "REL/m774dll.h"

OMOBJ *lbl_1_bss_1600;

s32 lbl_1_data_10E0[3] = { 1, 0, 0 };
s32 lbl_1_data_10EC[3] = { 2, 2, 1 };

#pragma auto_inline off


/* Collision world. */
void fn_1_F268(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    obj = omAddObjEx(objman, 0x12, 0, 0, -1, fn_1_F2F4);
    lbl_1_bss_1600 = obj;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 0x190, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 0x190);
}

void fn_1_F2F0(void)
{
}

void fn_1_F2F4(OMOBJ *obj)
{
    fn_1_F330(obj);
    obj->objFunc = fn_1_F4E8;
}

/* Builds the collision map from the registered bodies and installs fn_1_10E78 as every dynamic body's hit callback. */
void fn_1_F330(OMOBJ *obj)
{
    M774COLWORK *work = obj->data;
    s16 models[0x50];
    s32 nStatic = 0;
    s32 nDyn = 0;
    s32 i;
    M774COLACTOR *actor;
    M774COLPARAM *param;
    M774COLBODY *b;

    for (i = 0; i < 0x14; i++) {
        b = work->dyn[i];
        if (b != NULL && b->kind == 0 && b->colEnable != 0) {
            b->colId = nDyn++;
        }
    }
    for (i = 0; i < 0x50; i++) {
        b = work->stat[i];
        if (b != NULL && b->kind == 0xC) {
            models[nStatic] = b->model;
            b->meshId = nStatic++;
        }
    }
    ColMapInit(models, nStatic, nDyn);
    for (i = 0; i < 0x14; i++) {
        b = work->dyn[i];
        if (b != NULL && b->kind == 0 && b->colEnable != 0) {
            actor = ColMapActorGetSafe(b->colId);
            param = &b->param;
            param->unkC = actor->param.unkC;
            param->unk1C = actor->param.unk1C;
            param->unk20 = actor->param.unk20;
            param->hit = fn_1_10E78;
            param->body = b;
            ColMapActorParamSet(param, b->colId);
        }
    }
    for (i = 0; i < 0x50; i++) {
        b = work->stat[i];
        if (b != NULL && b->kind == 0xC) {
            ColMapMaskSet(b->meshId, b->mask);
        }
    }
}

/* Collision world update, run every frame: dynamic bodies are lifted 5 units and resolved against the ColMap
 * meshes, then pushed apart against each other, against ring boundaries (kind 0xA) and walls (kind 0xB). */
void fn_1_F4E8(OMOBJ *obj)
{
    M774BODYSLOTS *work;
    M774BODYEXT *first;
    M774BODYEXT *second;
    M774BODYEXT *hdr1;
    M774BODYEXT *ext;
    M774BODYEXT *hdr2;
    Vec *pos;
    u32 mask;
    s32 i;
    s32 j;

    work = obj->data;
    for (i = 0; i < 0x14; i++) {
        first = work->dyn[i];
        if (first != NULL) {
            hdr1 = first;
            hdr1->body.status = 0;
            if (first->body.kind == 0) {
                ext = first;
                ext->ground = first->hitObj;
                ext->hitObj = NULL;
                ext->unk58 = 0;
            }
        }
    }
    for (j = 0; j < 0x50; j++) {
        second = work->stat[j];
        if (second != NULL) {
            hdr2 = second;
            hdr2->body.status = 0;
        }
    }
    fn_800821B0();
    for (i = 0; i < 0x14; i++) {
        first = work->dyn[i];
        if (first != NULL && first->body.kind == 0) {
            ext = first;
            if (ext->colEnable != 0) {
                ext->body.pos->y -= 5.0;
                ColMapActorPosSet(ext->body.pos, ext->colId);
            }
        }
    }
    ColMapActorExec();
    for (i = 0; i < 0x14; i++) {
        first = work->dyn[i];
        if (first != NULL && first->body.kind == 0) {
            ext = first;
            if (ext->colEnable != 0) {
                ColMapActorPosGet(ext->body.pos, ext->colId);
                if (ext->hitObj == NULL) {
                    ext->body.pos->y += 5.0;
                }
            }
        }
    }
    for (i = 0; i < 0x14; i++) {
        first = work->dyn[i];
        if (first == NULL) {
            continue;
        }
        hdr1 = first;
        if ((hdr1->body.active & 1U) == 0 || hdr1->body.kind != 0) {
            continue;
        }
        for (j = i + 1; j < 0x14; j++) {
            second = work->dyn[j];
            if (second == NULL) {
                continue;
            }
            hdr2 = second;
            if ((hdr2->body.active & 1U) == 0) {
                continue;
            }
            mask = hdr1->body.mask & hdr2->body.mask;
            if ((mask & 0xF) == 0 || (mask & ~0xF) == 0) {
                continue;
            }
            if (hdr1->body.ignore != NULL && hdr1->body.ignore == hdr2->body.obj) {
                continue;
            }
            if (hdr2->body.ignore != NULL && hdr2->body.ignore == hdr1->body.obj) {
                continue;
            }
            if (hdr2->body.kind == 0 && fn_1_FD2C(&first->body, &second->body) != 0) {
                hdr1->body.status = 1;
                hdr2->body.status = 1;
            }
        }
        if ((hdr1->body.active & 2U) != 0) {
            continue;
        }
        for (j = 0; j < 0x50; j++) {
            second = work->stat[j];
            if (second == NULL) {
                continue;
            }
            hdr2 = second;
            if ((hdr2->body.active & 1U) == 0) {
                continue;
            }
            mask = hdr1->body.mask & hdr2->body.mask;
            if ((mask & 0xF) == 0 || (mask & ~0xF) == 0) {
                continue;
            }
            if (hdr1->body.ignore != NULL && hdr1->body.ignore == hdr2->body.obj) {
                continue;
            }
            if (hdr2->body.ignore != NULL && hdr2->body.ignore == hdr1->body.obj) {
                continue;
            }
            switch (hdr2->body.kind) {
            case 10:
                if (fn_1_10134(&first->body, (struct M774Ring_s *)second) != 0) {
                    hdr2->body.status = 1;
                }
                break;
            case 11:
                if (fn_1_10414(first, (struct M774Wall_s *)second) != 0) {
                    hdr2->body.status = 1;
                }
                break;
            }
        }
    }
    for (i = 0; i < 0x14; i++) {
        first = work->dyn[i];
        if (first == NULL) {
            continue;
        }
        hdr1 = first;
        if (hdr1->body.kind == 0) {
            ext = first;
            pos = ext->body.pos;
            if (M774PosInvalid(pos)) {
                *ext->body.pos = ext->body.lastPos;
            }
        }
        if (hdr1->body.update != NULL) {
            ((void (*)(OMOBJ *))hdr1->body.update)(hdr1->body.obj);
        }
        if (hdr1->body.kind == 0) {
            ext = first;
            ext->body.lastPos = *ext->body.pos;
        }
    }
}

/* Pushes two overlapping dynamic bodies apart in XZ (spheres of radius body.radius) and calls their hit callbacks. */
s32 fn_1_FD2C(M774BODY *a, M774BODY *b)
{
    Vec *posA = a->pos;
    Vec *posB = b->pos;
    f32 x;
    f32 y;
    f32 z;
    f32 reach;
    f32 dist;
    f32 dirX;
    f32 dirZ;

    x = posB->x - posA->x;
    y = posB->y - posA->y;
    z = posB->z - posA->z;
    dist = sqrtf(z * z + (x * x + y * y));
    reach = a->radius + b->radius;
    if (reach > dist) {
        if (0.0 == dist) {
            dirX = 0.0f;
            dirZ = -1.0f;
        } else {
            dirX = x / dist;
            dirZ = z / dist;
        }
        if (0.0 != a->unk54 || 0.0 == b->unk54) {
            a->pos->x += x - dirX * reach;
            a->pos->z += z - dirZ * reach;
        }
        if (0.0 != b->unk54 || 0.0 == a->unk54) {
            b->pos->x += -x + dirX * reach;
            b->pos->z += -z + dirZ * reach;
        }
        if (a->vel != NULL) {
            a->unk3C = *a->vel;
        }
        if (b->vel != NULL) {
            b->unk3C = *b->vel;
        }
        if (a->hit != NULL) {
            ((M774HITFUNC)a->hit)(a, b);
        }
        if (b->hit != NULL) {
            ((M774HITFUNC)b->hit)(b, a);
        }
        return 1;
    }
    return 0;
}

/* Pushes a body back onto the ring boundary when it crosses it, and calls its hit callback. */
s32 fn_1_10134(M774BODY *body, M774RING *ring)
{
    f32 x;
    f32 z;
    f32 dist;
    f32 reach;
    f32 angle;

    x = body->pos->x - ring->center.x;
    z = body->pos->z - ring->center.z;
    dist = sqrtf(x * x + z * z);
    reach = body->radius + ring->radius;
    if ((ring->dir != 0 && dist >= reach) || (ring->dir == 0 && dist <= reach)) {
        angle = (f32)(180.0 * (atan2(x, z) / M_PI));
        body->pos->x = ring->center.x + reach * sin((M_PI * angle) / 180.0);
        body->pos->z = ring->center.z + reach * cos((M_PI * angle) / 180.0);
        if (body->hit != NULL) {
            ((M774HITFUNC)body->hit)(body, (M774BODY *)ring);
        }
        return 1;
    }
    return 0;
}

/* Tests a body against a wall; if it was resting on something, retries a step lower. On a hit records the wall
 * (or applies the conveyor velocity) and calls the body's hit callback. */
s32 fn_1_10414(M774BODYEXT *ext, M774WALL *wall)
{
    s32 hit;
    f32 vy;
    Vec save;

    hit = fn_1_105EC(&ext->body, (M774PATH *)wall);
    if (hit == 0 && ext->hitObj == NULL && wall->mode != 1) {
        vy = (ext->body.vel != NULL) ? ext->body.vel->y : 0.0;
        if (vy <= 0.0 && ext->ground != NULL) {
            save = *ext->body.pos;
            ext->body.pos->y -= 10.0;
            hit = fn_1_105EC(&ext->body, (M774PATH *)wall);
            if (hit == 0) {
                *ext->body.pos = save;
            }
        }
    }
    if (hit != 0) {
        if (wall->mode != 1) {
            ext->hitObj = (void *)wall->obj;
        } else if (0.0 != wall->scale && ext->body.vel != NULL) {
            fn_1_62EC(ext->body.vel, &wall->surfVel, wall->scale, ext->body.vel);
        }
        if (ext->body.hit != NULL) {
            ((M774HITFUNC)ext->body.hit)(&ext->body, (M774BODY *)wall);
        }
    }
    return hit;
}

/* Pushes a body out of every segment of a wall path (a thick line of the body's radius). Records the push,
 * the contact point and the reflected velocity in the path; returns 1 if any segment was hit. */
s32 fn_1_105EC(M774BODY *body, M774PATH *path)
{
    s32 ax1 = lbl_1_data_10E0[path->axis];
    s32 ax2 = lbl_1_data_10EC[path->axis];
    s32 i;
    s32 hit;
    f32 *pos;
    f32 *oldPos;
    f32 *vel;
    f32 *surf;
    f32 *contact;
    M774PATHSEG *seg;
    f32 *mid;
    f32 u;
    f32 q;
    f32 v;
    f32 dz;
    f32 dx;
    f32 angc;
    f32 edge;
    f32 len;
    f64 vAbs;
    f64 vAbs2;
    f32 ang;
    Vec prev;
    Vec delta;
    Vec *push;
    hit = 0;

    if (path->ready == 0) {
        fn_1_10CA0(path);
        path->ready = 1;
    }
    pos = &body->pos->x;
    oldPos = &body->lastPos.x;
    prev = *body->pos;
    path->push.x = 0.0f;
    path->push.y = 0.0f;
    path->push.z = 0.0f;
    push = &path->push;
    vel = &body->vel->x;
    path->surfVel.x = 0.0f;
    path->surfVel.y = 0.0f;
    path->surfVel.z = 0.0f;
    surf = &path->surfVel.x;
    path->contact.x = 0.0f;
    path->contact.y = 0.0f;
    path->contact.z = 0.0f;
    contact = &path->contact.x;
    seg = path->seg;
    if (seg->next == 0) {
        return hit;
    }
    for (i = 0; i < path->count; i++, seg++) {
        mid = &seg->mid.x;
        dx = oldPos[ax1] - mid[ax1];
        dz = oldPos[ax2] - mid[ax2];
        u = dx * seg->cosA - dz * seg->sinA;
        v = dx * seg->sinA + dz * seg->cosA;
        if (u < 0.0) {
            continue;
        }
        dx = pos[ax1] - mid[ax1];
        dz = pos[ax2] - mid[ax2];
        v = dx * seg->sinA + dz * seg->cosA;
        vAbs = __fabs(v);
        if (vAbs > seg->dist + body->radius) {
            continue;
        }
        u = dx * seg->cosA - dz * seg->sinA;
        vAbs2 = __fabs(v);
        if (vAbs2 - seg->dist <= 0.0) {
            if (u > body->radius) {
                continue;
            }
            u = body->radius;
        } else {
            if (v >= 0.0) {
                edge = seg->dist;
            } else {
                edge = -seg->dist;
            }
            dz = edge;
            q = v - dz;
            len = sqrt(u * u + q * q);
            if (len > body->radius) {
                continue;
            }
            ang = atan2(u, q);
            angc = ang;
            u = body->radius * sin(angc);
            v = dz + body->radius * cos(angc);
        }
        pos[ax1] = mid[ax1] + u * seg->cosB - v * seg->sinB;
        pos[ax2] = v * seg->cosB + (mid[ax2] + u * seg->sinB);
        contact[ax1] = mid[ax1] - v * seg->sinB;
        contact[ax2] = mid[ax2] + v * seg->cosB;
        PSVECSubtract(body->pos, &prev, &delta);
        PSVECAdd(&path->push, &delta, &path->push);
        prev = *body->pos;
        if (vel != NULL) {
            dx = vel[ax1];
            dz = vel[ax2];
            u = dx * seg->cosA - dz * seg->sinA;
            v = dx * seg->sinA + dz * seg->cosA;
            u = -u;
            surf[ax1] = u * seg->cosB - v * seg->sinB;
            surf[ax2] = u * seg->sinB + v * seg->cosB;
        }
        hit = 1;
    }
    return hit;
}

/* Precomputes the midpoint, heading and normal offset of every segment of a path (closing the loop if path->loop). */
void fn_1_10CA0(M774PATH *path)
{
    s32 ax1 = lbl_1_data_10E0[path->axis];
    s32 ax2 = lbl_1_data_10EC[path->axis];
    s32 done = 0;
    s32 wrapped = 0;
    M774PATHSEG *seg;
    M774PATHSEG *next;
    f32 *a;
    f32 *b;
    f32 d1;
    f32 d2;
    f32 ang;
    f32 angc;

    path->count = 0;
    seg = path->seg;
    if (seg->next != 0) {
        next = seg + 1;
        while (done == 0) {
            done = wrapped;
            PSVECAdd(&seg->pos, &next->pos, &seg->mid);
            PSVECScale(&seg->mid, &seg->mid, 0.5f);
            a = &seg->pos.x;
            b = &seg->mid.x;
            d1 = a[ax1] - b[ax1];
            d2 = a[ax2] - b[ax2];
            ang = atan2(d1, d2);
            angc = ang;
            seg->sinA = sin(angc);
            seg->cosA = cos(angc);
            seg->sinB = sin(-angc);
            seg->cosB = cos(-angc);
            seg->dist = d1 * seg->sinA + d2 * seg->cosA;
            if (next->next != 0) {
                next++;
            } else if (path->loop != 0) {
                next = path->seg;
                wrapped = 1;
            } else {
                done = 1;
            }
            seg++;
            path->count++;
        }
    }
}

/* Collision hit callback: finds the static body whose mesh was hit and records the contact in the dynamic body. */
void fn_1_10E78(M774COLACTOR *actor, M774COLBODY *arg)
{
    M774COLBODY *body = arg;
    OMOBJ *obj;
    M774COLWORK *work;
    M774HIT *hit;
    M774COLBODY *st;
    s32 i;

    if (body != NULL && body->kind == 0 && (actor->flags & 0x407F) != 0) {
        obj = lbl_1_bss_1600;
        work = obj->data;
        hit = &actor->hit[actor->hitIdx];
        for (i = 0; i < 0x50; i++) {
            st = work->stat[i];
            if (st != NULL && st->kind == 0xC && st->meshId == hit->mesh) {
                body->hitObj = st->obj;
                body->hitFlags = actor->flags;
                body->hitB = hit->b;
                body->hitMesh = hit->mesh;
                body->hitA = hit->a;
                break;
            }
        }
    }
}

/* Body table: 0x14 dynamic slots followed by 0x50 static slots. */
s32 fn_1_10F84(M774BODY *body)
{
    OMOBJ *obj = lbl_1_bss_1600;
    M774BODY **list = obj->data;
    M774BODY **p = list;
    s32 i;

    for (i = 0; i < 0x14; i++, p++) {
        if (*p == NULL) {
            *p = body;
            return i;
        }
    }
    return -1;
}

s32 fn_1_10FFC(M774BODY *body)
{
    OMOBJ *obj = lbl_1_bss_1600;
    M774BODY **list = obj->data;
    M774BODY **p = list + 0x14;
    s32 i;

    for (i = 0; i < 0x50; i++, p++) {
        if (*p == NULL) {
            *p = body;
            return i + 0x14;
        }
    }
    return -1;
}

void fn_1_11074(s32 idx)
{
    OMOBJ *obj = lbl_1_bss_1600;
    M774BODY **list = obj->data;

    if (idx >= 0) {
        if (idx < 0x14) {
            list[idx] = NULL;
        }
        idx -= 0x14;
        if (idx < 0x50) {
            *(M774BODY **)((u8 *)list + idx * 4 + 0x50) = NULL;
        }
    }
}

M774BODY *fn_1_110D8(s32 idx)
{
    OMOBJ *obj = lbl_1_bss_1600;
    M774BODY **list = obj->data;

    if (idx < 0) {
        return NULL;
    }
    if (idx < 0x14) {
        return list[idx];
    }
    idx -= 0x14;
    if (idx < 0x50) {
        return *(M774BODY **)((u8 *)list + idx * 4 + 0x50);
    }
    return NULL;
}

/* Finds the static body with the given type and id. */
M774BODY *fn_1_11148(u32 type, s32 id)
{
    OMOBJ *obj;
    M774BODY **list;
    M774BODY *slot;
    M774BODY *body;
    s32 i;

    if (lbl_1_bss_1600 != NULL) {
        obj = lbl_1_bss_1600;
        list = obj->data;
        for (i = 0; i < 0x50; i++) {
            slot = *(M774BODY **)((u8 *)list + i * 4 + 0x50);
            if (slot != NULL) {
                body = slot;
                if (body->type == type && body->id == id) {
                    return slot;
                }
            }
        }
    }
    return NULL;
}
