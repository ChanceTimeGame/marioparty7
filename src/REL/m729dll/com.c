#include "REL/m729dll.h"

#define M_PI 3.141592653589793

extern double sin(double x);
extern double cos(double x);
extern double atan2(double y, double x);

/* MSL fabs intrinsic. This file does not include math.h: the original .rodata has no sqrtf _half/_three statics here. */
extern inline double fabs(double x)
{
    return __fabs(x);
}

/* m729 COM brain library: its own file. */

/* COM brain of the solo player: first delay by difficulty. */
void fn_1_9328(M729GAME *game, M729COM *com)
{
    s32 tbl[4] = { 180, 120, 60, 30 };

    com->wait = tbl[com->dif];
}

/* COM brain of the solo player: picks the next voice command. */
void fn_1_9370(M729GAME *game)
{
    M729COM *com = game->solo->com;
    s32 tblWait[4][2] = { { 180, 120 }, { 90, 120 }, { 60, 60 }, { 60, 30 } };
    s32 tblCmd[3] = { 3, 1, 2 };
    s32 tblPick[4] = { 3, 3, 4, 5 };
    s32 pick;
    s32 ok;
    s32 delay;

    com->wait--;
    if (com->wait == 0) {
        pick = frandmod(tblPick[com->dif]);
        if (pick > 2) {
            pick = 2;
        }
        ok = fn_1_6FE8(game, tblCmd[pick]);
        if (ok == 1) {
            delay = frandmod(tblWait[com->dif][0]) + tblWait[com->dif][1];
        } else {
            delay = 1;
        }
        com->wait = delay;
    }
}

/* COM: sets the stick values. */
void fn_1_94CC(M729COM *com, s32 x, s32 y)
{
    com->stkX = x;
    com->stkY = y;
}

/* COM: turns the stick towards angle ang (degrees). */
void fn_1_94D8(M729COM *com, f32 ang)
{
    fn_1_94CC(com, 56.0 * sin(M_PI * ang / 180.0), -56.0 * cos(M_PI * ang / 180.0));
}

void fn_1_95A4(M729COM *com, f32 ang)
{
    com->moving = 1;
    com->ang = ang;
}

/* COM: aims at a point on the ground (moving unless closer than 25). */
void fn_1_95B4(M729COM *com, Vec target)
{
    Vec diff;
    f32 ang;
    f32 dist;

    PSVECSubtract(&target, &com->player->mg->actor->pos, &diff);
    diff.y = 0.0f;
    dist = PSVECMag(&diff);
    ang = fn_1_98C0(180.0 * (atan2(diff.x, diff.z) / M_PI));
    if (dist < 25.0f) {
        com->moving = 0;
    } else {
        com->moving = 1;
        com->ang = ang;
    }
}

void fn_1_969C(M729COM *com)
{
    com->moving = 0;
}

void fn_1_96A8(M729COM *com, s32 arg)
{
    if (com->req == 0) {
        com->req = arg;
    }
}

/* COM: turns the aim into stick values and runs the button sequence. */
void fn_1_96BC(M729COM *com)
{
    if (com->moving == 1) {
        fn_1_94D8(com, com->ang);
    } else {
        fn_1_94CC(com, 0, 0);
    }
    switch (com->phase) {
        case 0:
            if (com->req != 0) {
                if (com->player->mg->motNo != 3) {
                    com->btnDown = 0x100;
                    if (com->req == 2) {
                        fn_1_94CC(com, 0, 0);
                    }
                } else {
                    com->btnDown = 0;
                    com->req = 0;
                    com->timer = 15;
                    com->phase = 0;
                }
                com->btn = 0x100;
            }
            break;
        case 1:
            com->timer--;
            if (com->timer == 0) {
                com->btn = 0;
                com->phase++;
            }
            break;
        case 2:
            if (com->unk16C == 1) {
                com->phase = 0;
            }
            break;
    }
}

s32 fn_1_9890(M729COM *com)
{
    s32 ret;

    if (com->phase == 2) {
        ret = 1;
    } else {
        ret = 0;
    }
    return ret;
}

/* Wraps an angle in degrees into [-180, 180). */
f32 fn_1_98C0(f32 ang)
{
    while (ang >= 180.0f) {
        ang -= 360.0f;
    }
    while (ang < -180.0f) {
        ang += 360.0f;
    }
    return ang;
}

/* COM: keeps the stick from flipping around by more than 90 degrees within 8 frames. */
void fn_1_9918(M729COM *com)
{
    f32 cur;
    f32 prev;
    f32 diff;

    cur = fn_1_98C0(180.0 * (atan2(com->stkX, com->stkY) / M_PI));
    prev = fn_1_98C0(180.0 * (atan2(com->unk14, com->unk18) / M_PI));
    diff = fn_1_98C0(prev - cur);
    if (fabs(diff) > 90.0) {
        if (com->unk24 < 8) {
            com->stkX = com->unk14;
            com->stkY = com->unk18;
        } else {
            com->unk24 = 0;
            com->unk14 = com->stkX;
            com->unk18 = com->stkY;
        }
    } else {
        com->unk14 = com->stkX;
        com->unk18 = com->stkY;
    }
    com->unk24++;
}

/* COM: collects the arcs to avoid, one pass per danger kind. */
void fn_1_9C58(M729GAME *game, M729COM *com)
{
    com->count = 0;
    fn_1_9E34(game, com);
    fn_1_A5DC(game, com);
    fn_1_A900(game, com);
    fn_1_B468(game, com);
}

/* COM: remembers an arc of angles to avoid (center and half width in degrees, kind). */
void fn_1_9CC4(M729COM *com, f32 center, f32 half, s16 kind)
{
    com->entry[com->count].from = center;
    com->entry[com->count].to = half;
    com->entry[com->count].unk0C = fn_1_98C0(center - half);
    com->entry[com->count].unk10 = fn_1_98C0(center + half);
    com->entry[com->count].type = 1 << kind;
    com->count++;
}

/* COM: avoids the spinner corners that are close, and the arena edge (arcs of kind 1 and 0). */
void fn_1_9E34(M729GAME *game, M729COM *com)
{
    Mtx m;
    Vec diff;
    f32 bestAng;
    f32 ang;
    f32 best;
    f32 dist;
    f32 edge;
    s32 i;

    ang = 45.0f + game->spin.angle;
    while (ang >= 90.0f) {
        ang -= 90.0f;
    }
    while (ang < 0.0f) {
        ang += 90.0f;
    }
    best = 10000.0f;
    for (i = 0; i < 4; i++) {
        Vec v = { 0.0f, 0.0f, 297.0f };

        PSMTXRotRad(m, 'Y', 0.017453292f * ang);
        PSMTXMultVec(m, &v, &v);
        PSVECSubtract(&v, &com->player->mg->actor->pos, &diff);
        diff.y = 0.0f;
        dist = PSVECMag(&diff);
        if (dist < best) {
            bestAng = fn_1_98C0(180.0 * (atan2(diff.x, diff.z) / M_PI));
            best = dist;
        }
        ang += 90.0f;
    }
    if (best < 100.0f) {
        fn_1_9CC4(com, bestAng, 80.0f, 1);
    }
    diff = com->player->mg->actor->pos;
    diff.y = 0.0f;
    edge = PSVECMag(&diff);
    if (edge > 429.0f) {
        f32 edgeAng = fn_1_98C0(180.0 * (atan2(diff.x, diff.z) / M_PI));

        if (edge > 444.0f) {
            fn_1_9CC4(com, edgeAng, 150.0f, 0);
        } else {
            fn_1_9CC4(com, edgeAng, 91.0f, 0);
        }
    }
}

/* COM: avoids the other team players that are too close. */
void fn_1_A5DC(M729GAME *game, M729COM *com)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        M729PLAYER *other = game->team[i];
        Vec diff;
        f32 dist;
        f32 ang;

        if (other->no != com->player->no && other->caught != 1) {
            PSVECSubtract(&other->mg->actor->pos, &com->player->mg->actor->pos, &diff);
            diff.y = 0.0f;
            dist = PSVECMag(&diff);
            if (dist < 125.0f) {
                ang = fn_1_98C0(180.0 * (atan2(diff.x, diff.z) / M_PI));
                fn_1_9CC4(com, ang, 75.0f, 2);
            }
        }
    }
}

/* COM: avoids the swinging objects (hanging, state 4, and flying, state 5). Arcs of kind 3, 4 and 5. */
void fn_1_A900(M729GAME *game, M729COM *com)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        M729OBJ *obj = &game->obj[i];

        if (obj->state == 4 || obj->state == 5) {
            Vec diff;
            f32 dist;
            f32 ang;

            PSVECSubtract(&obj->fallPos, &com->player->mg->actor->pos, &diff);
            diff.y = 0.0f;
            dist = PSVECMag(&diff);
            ang = fn_1_98C0(180.0 * (atan2(diff.x, diff.z) / M_PI));
            if (obj->state == 4) {
                f32 swingAng;
                f32 rel;
                f32 side;
                f32 along;

                swingAng = fn_1_98C0(obj->baseRot + obj->swing);
                rel = fabs(fn_1_98C0(180.0f + ang - swingAng));
                side = dist * sin(M_PI * rel / 180.0);
                along = dist * cos(M_PI * rel / 180.0);
                if (side < 145.0f && fabs(rel) < 90.0 && along < 320.0f) {
                    f32 left = fn_1_98C0(swingAng - 45.0f);
                    f32 right = fn_1_98C0(45.0f + swingAng);

                    if (fabs(fn_1_98C0(ang - left)) < fabs(fn_1_98C0(ang - right))) {
                        fn_1_9CC4(com, left, 90.0f, 3);
                    } else {
                        fn_1_9CC4(com, right, 90.0f, 3);
                    }
                }
                if (dist < 170.0f) {
                    fn_1_9CC4(com, ang, 90.0f, 4);
                }
            } else {
                if (dist < 300.0f) {
                    fn_1_9CC4(com, ang, 90.0f, 5);
                }
            }
        }
    }
}

/* COM: avoids the chasers that are running (state 3). Arcs of kind 6 (the sides of its path) and 7 (the chaser itself). */
void fn_1_B468(M729GAME *game, M729COM *com)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        M729MOB *mob = &game->mob[i];

        if (mob->state == 3) {
            Vec diff;
            f32 dist;
            f32 ang;

            PSVECSubtract(&mob->pos, &com->player->mg->actor->pos, &diff);
            diff.y = 0.0f;
            dist = PSVECMag(&diff);
            ang = fn_1_98C0(180.0 * (atan2(diff.x, diff.z) / M_PI));
            {
                f32 rot = mob->rotY;
                f32 rel;
                f32 side;
                f32 along;

                rel = fabs(fn_1_98C0(180.0f + ang - rot));
                side = dist * sin(M_PI * rel / 180.0);
                along = dist * cos(M_PI * rel / 180.0);
                if (side < 200.0f && fabs(rel) < 90.0 && along < 425.0f) {
                    f32 left = fn_1_98C0(rot - 67.5);
                    f32 right = fn_1_98C0(67.5 + rot);

                    if (fabs(fn_1_98C0(ang - left)) < fabs(fn_1_98C0(ang - right))) {
                        fn_1_9CC4(com, left, 142.5f, 6);
                    } else {
                        fn_1_9CC4(com, right, 142.5f, 6);
                    }
                }
            }
            if (dist < 250.0f) {
                fn_1_9CC4(com, ang, 90.0f, 7);
            }
        }
    }
}

/* COM: any queued entry matches mask? Entries are 0x14 bytes from +0x3C, count at +0x2BC. */
s32 fn_1_BDA8(M729COM *com, u16 mask)
{
    M729COMENTRY *entry;
    s32 i;
    s32 found;

    found = 0;
    entry = com->entry;
    for (i = 0; i < com->count; i++) {
        if ((entry->type & mask) != 0) {
            found = 1;
            break;
        }
        entry++;
    }
    return found;
}

/* COM: drops every queued entry that matches mask. */
void fn_1_BE10(M729COM *com, u16 mask)
{
    M729COMENTRY *entry = com->entry;
    s32 i;

    for (i = 0; i < com->count; i++) {
        if ((entry->type & mask) != 0) {
            entry->type = 0;
        }
        entry++;
    }
}

/* COM: finds the open heading closest to ang that is outside every avoided arc in mask. Returns 0 when all are blocked. */
s32 fn_1_BE68(M729COM *com, f32 ang, f32 *out, u16 mask)
{
    s32 blocked = 0;
    M729COMENTRY *entry = com->entry;
    s32 i;
    s32 j;
    s32 n;
    s32 best;
    f32 cand[32];
    f32 d;
    f32 bestDist;

    for (i = 0; i < com->count; i++) {
        if ((entry->type & mask) != 0) {
            if (fn_1_C140(ang, entry->unk0C, entry->unk10) == 1) {
                blocked = 1;
                break;
            }
        }
        entry++;
    }
    if (blocked == 0) {
        *out = ang;
        return 1;
    }
    n = 0;
    entry = com->entry;
    for (i = 0; i < com->count; i++) {
        if ((entry->type & mask) != 0) {
            s32 loOk = 1;
            s32 hiOk = 1;
            M729COMENTRY *other = com->entry;

            for (j = 0; j < com->count; j++) {
                if ((entry->type & mask) != 0) {
                    if (loOk == 1 && fn_1_C140(entry->unk0C, other->unk0C, other->unk10) == 1) {
                        loOk = 0;
                    }
                    if (hiOk == 1 && fn_1_C140(entry->unk10, other->unk0C, other->unk10) == 1) {
                        hiOk = 0;
                    }
                }
                other++;
            }
            if (loOk == 1) {
                cand[n] = entry->unk0C;
                n++;
            }
            if (hiOk == 1) {
                cand[n] = entry->unk10;
                n++;
            }
        }
        entry++;
    }
    if (n == 0) {
        *out = ang;
        return 0;
    }
    bestDist = 10000.0f;
    for (i = 0; i < n; i++) {
        d = fabs(fn_1_98C0(ang - cand[i]));
        if (d < bestDist) {
            bestDist = d;
            best = i;
        }
    }
    *out = cand[best];
    return 1;
}

/* Is angle a (degrees) inside the arc from b to c? */
s32 fn_1_C140(f32 a, f32 b, f32 c)
{
    s32 ret = 0;

    if (b > c) {
        c += 360.0f;
    }
    if (b < a && a < c) {
        ret = 1;
    }
    a += 360.0f;
    if (b < a && a < c) {
        ret = 1;
    }
    return ret;
}


/* COM: predicts where the flying objects land; picks the closer one that lands on the arena. */
s32 fn_1_C1AC(M729GAME *game, M729COM *com, Vec *out)
{
    M729OBJ *obj;
    s32 ret = 0;
    s32 n = 0;
    s32 i;
    Vec pred[2];
    Vec diff;
    f32 dist[2];

    for (i = 0; i < 2; i++) {
        obj = &game->obj[i];

        if (obj->state == 4) {
            PSVECScale(&obj->vel, &pred[n], 35.0f);
            PSVECAdd(&obj->fallPos, &pred[n], &pred[n]);
            PSVECSubtract(&pred[n], &com->player->mg->actor->pos, &diff);
            diff.y = 0.0f;
            dist[n] = PSVECMag(&diff);
            n++;
        }
    }
    switch (n) {
        case 0:
            break;
        case 1:
            *out = pred[0];
            if (PSVECMag(out) < 454.0f) {
                ret = 1;
            }
            break;
        case 2:
            if (dist[0] < dist[1]) {
                *out = pred[0];
            } else {
                *out = pred[1];
            }
            if (PSVECMag(out) < 454.0f) {
                ret = 1;
            }
            break;
    }
    return ret;
}

/* COM brain reset. */
void fn_1_C36C(M729GAME *game, M729COM *com)
{
    com->stkX = 0;
    com->stkY = 0;
    com->unk14 = 0;
    com->unk18 = 0;
    com->btnDown = 0;
    com->btn = 0;
    com->unk24 = 30;
    com->req = 0;
    com->phase = 0;
    com->timer = 0;
    com->moving = 0;
    com->ang = 0.0f;
    com->unk198 = 0.0f;
    com->wait = 0;
    com->unk188 = 0;
}

/* COM brain of a team player: plans the heading, runs the stick state machine and sends the pad values. */
void fn_1_C3F8(M729GAME *game, M729COM *com)
{
    if (com->player->caught != 1) {
        com->unk16C = ((com->player->mg->actor->colGroundAttr & 0x407F) != 0) ? 1 : 0;
        fn_1_9C58(game, com);
        fn_1_CA34(game, com);
        switch (com->unk184) {
            case 1:
                fn_1_DB1C(game, com);
                break;
            case 0:
                fn_1_DC44(game, com);
                break;
            case 2:
                fn_1_D4F4(game, com);
                break;
        }
        fn_1_96BC(com);
        fn_1_9918(com);
        MgPlayerPadSet(com->player->mg, com->stkX, com->stkY, com->btnDown, com->btn);
    }
}


/* Number of chasers running plus swinging objects that dropped. */
s32 fn_1_C9CC(M729GAME *game)
{
    s32 count = 0;
    s32 i;

    for (i = 0; i < 2; i++) {
        if (game->obj[i].state == 4) {
            count++;
        }
        if (game->mob[i].state == 3) {
            count++;
        }
    }
    return count;
}

/* COM plan: re-rolls the brain mode (unk184) when the wait ran out, then drops the arcs the difficulty level ignores. */
void fn_1_CA34(M729GAME *game, M729COM *com)
{
    s32 threats;
    s32 hasNear;
    s32 hasFar;

    if (com->wait == 0) {
        hasNear = fn_1_BDA8(com, 3);
        hasFar = fn_1_BDA8(com, 0xD8);

        switch (com->dif) {
            case 0:
            case 1:
                if (com->unk16C != 0) {
                    com->unk184 = frandmod(2);
                    com->unk188 = 0;
                    com->wait = frandmod(90) + 60;
                }
                break;
            case 2:
                if (!(com->unk184 == 2 && com->unk188 == 1)) {
                    if (com->unk16C != 0) {
                        com->unk184 = frandmod(3);
                        com->unk188 = 0;
                        com->wait = frandmod(90) + 60;
                    }
                }
                break;
            case 3:
                if (!(com->unk184 == 2 && com->unk188 == 1)) {
                    if (com->unk16C != 0) {
                        com->unk184 = frandmod(3);
                        com->unk188 = 0;
                        com->wait = frandmod(120) + 60;
                    }
                }
                break;
        }
    }
    if (com->wait != 0) {
        com->wait--;
    }
    threats = fn_1_C9CC(game);
    switch (com->dif) {
        case 0:
            fn_1_BE10(com, 8);
            fn_1_BE10(com, 0x40);
        case 1:
            if (threats >= 3) {
                fn_1_BE10(com, 8);
                if (com->unk16C == 0) {
                    fn_1_BE10(com, 1);
                }
            }
            if (threats >= 2) {
                fn_1_BE10(com, 0xC0);
                fn_1_BE10(com, 0x10);
            }
            if (com->unk16C == 0) {
                fn_1_BE10(com, 0x40);
                fn_1_BE10(com, 0x80);
                fn_1_BE10(com, 2);
            }
            break;
        case 2:
            if (threats >= 4) {
                fn_1_BE10(com, 0x40);
                fn_1_BE10(com, 8);
                fn_1_BE10(com, 1);
            }
            if (threats >= 3) {
                if (com->unk16C == 0) {
                    fn_1_BE10(com, 1);
                }
                fn_1_BE10(com, 0x80);
                fn_1_BE10(com, 0x10);
                fn_1_BE10(com, 2);
            }
            if (threats >= 2) {
                if (com->unk16C == 0) {
                    fn_1_BE10(com, 0x40);
                    fn_1_BE10(com, 8);
                }
            }
            break;
        case 3:
            if (threats >= 4) {
                fn_1_BE10(com, 8);
                if (com->unk16C == 0) {
                    fn_1_BE10(com, 0x10);
                }
            }
            if (threats >= 3) {
                fn_1_BE10(com, 0x40);
                if (com->unk16C == 0) {
                    fn_1_BE10(com, 2);
                }
            }
            if (threats >= 2) {
                if (com->unk16C == 0) {
                    fn_1_BE10(com, 0x80);
                }
            }
            break;
    }
}

/* COM mode 2: heads for where a dropped object will land, otherwise steers away from arcs. */
void fn_1_D4F4(M729GAME *game, M729COM *com)
{
    s32 res;
    s32 res2;
    Vec land;

    switch (com->unk188) {
        case 0:
            res = fn_1_BDA8(com, 0x8);
            res2 = fn_1_BDA8(com, 0xD0);
            if (res == 1 && res2 == 0) {
                res = fn_1_C1AC(game, com, &land);
                if (res == 1) {
                    fn_1_96A8(com, 2);
                    com->target = land;
                    com->unk188++;
                } else {
                    fn_1_BE68(com, com->unk198, &com->unk198, 0xFF);
                    fn_1_95A4(com, com->unk198);
                }
            } else {
                res = fn_1_BDA8(com, 0xD8);
                res2 = fn_1_BDA8(com, 3);
                if (res == 1) {
                    fn_1_BE68(com, com->unk198, &com->unk198, 0xFF);
                    fn_1_96A8(com, 1);
                    fn_1_95A4(com, com->unk198);
                } else if (res2 == 1 && com->unk16C == 0) {
                    fn_1_BE68(com, com->unk198, &com->unk198, 0xFF);
                    fn_1_95A4(com, com->unk198);
                } else {
                    fn_1_969C(com);
                }
            }
            break;
        case 1:
            res = fn_1_BDA8(com, 0x8);
            if (res == 1) {
                fn_1_95B4(com, com->target);
            } else {
                fn_1_969C(com);
                com->unk188 = 0;
            }
            break;
    }
}
/* COM: runs away from a danger arc; keeps the heading otherwise. */
void fn_1_DB1C(M729GAME *game, M729COM *com)
{
    s32 danger;
    f32 tmp;

    danger = fn_1_BDA8(com, 0xD8);

    if (danger == 0) {
        if (com->unk16C == 0) {
            fn_1_BE68(com, com->unk198, &com->unk198, 0xFF);
            {
                f32 ang = com->unk198;

                com->moving = 1;
                com->ang = ang;
            }
        } else {
            com->moving = 0;
        }
    } else {
        danger = fn_1_BE68(com, com->unk198, &tmp, 0xFF);
        if (danger == 1) {
            com->unk198 = tmp;
        }
        if (com->req == 0) {
            com->req = 1;
        }
        {
            f32 ang = com->unk198;

            com->moving = 1;
            com->ang = ang;
        }
    }
}

/* COM: wanders on a random heading for a while, steering around arcs. */
void fn_1_DC44(M729GAME *game, M729COM *com)
{
    f32 tmp;
    s32 ret = 0;
    s32 res;
    s32 a;

    switch (com->unk188) {
        case 0:
            a = frandmod(360) - 180;
            com->unk198 = a;
            com->unk190 = frandmod(60) + 60;
            com->unk188 = 1;
        case 1:
            res = fn_1_BE68(com, com->unk198, &tmp, 0xFF);
            com->unk198 = tmp;
            if (com->unk190 != 0) {
                com->unk190--;
                if (com->unk190 == 0) {
                    com->unk188 = 0;
                }
            }
            break;
    }
    res = fn_1_BDA8(com, 0xD8);
    if (res == 1) {
        fn_1_96A8(com, 1);
    }
    fn_1_95A4(com, com->unk198);
}

