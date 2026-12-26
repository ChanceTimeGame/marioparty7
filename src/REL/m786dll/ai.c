#include "REL/m786dll.h"

/* This half of the original does not include math.h (no sqrtf statics at the start of its .rodata). */
#define M_PI 3.141592653589793
double sin(double x);
double cos(double x);
double atan2(double y, double x);
extern inline double fabs(double x)
{
    return __fabs(x);
}

extern M786GAME lbl_1_bss_20;

/* Prototypes: the original defines these in text order. */
void fn_1_12900(M786COM *com, f32 ang);
void fn_1_129CC(M786COM *com, f32 ang);
void fn_1_129DC(M786COM *com, Vec target);
void fn_1_12AC4(M786COM *com);
void fn_1_12AD0(M786COM *com, s32 arg);
void fn_1_12AE4(M786COM *com);
s32 fn_1_12CB8(M786COM *com);
f32 fn_1_12CE8(f32 ang);
void fn_1_12D40(M786COM *com);
void fn_1_13080(M786GAME *game, M786COM *com);
M786QENT *fn_1_130F8(M786COM *com, f32 ang, f32 half, s16 kind);
M786QENT *fn_1_132B8(M786COM *com, f32 ang, f32 half, s16 kind);
M786QENT *fn_1_134A4(M786COM *com, f32 ang, f32 half, s16 kind);
void fn_1_13698(M786GAME *game, M786COM *com);
void fn_1_14518(M786GAME *game, M786COM *com);
void fn_1_15700(M786GAME *game, M786COM *com);
void fn_1_169F8(M786GAME *game, M786COM *com);
void fn_1_17104(M786GAME *game, M786COM *com);
s32 fn_1_1748C(M786COM *com, u16 mask);
void *fn_1_174F4(M786COM *com, u16 mask);
s32 fn_1_1755C(M786COM *com, f32 ang, f32 *out, u16 mask);
s32 fn_1_1796C(f32 a, f32 b, f32 c);
s32 fn_1_179D8(M786GAME *game);
s32 fn_1_17A28(M786GAME *game, M786COM *com, f32 r);
void fn_1_17C2C(M786GAME *game, M786COM *com);
void fn_1_17D18(M786GAME *game, M786COM *com);
void fn_1_18314(M786GAME *game, M786COM *com);
void fn_1_186D0(M786GAME *game, M786COM *com);
void fn_1_18EAC(M786GAME *game, M786COM *com);

/* COM: turns the stick towards angle ang (degrees). */
void fn_1_12900(M786COM *com, f32 ang)
{
    s32 x;
    s32 y;

    y = -56.0 * cos(M_PI * ang / 180.0);
    x = 56.0 * sin(M_PI * ang / 180.0);
    com->stkX = x;
    com->stkY = y;
}

void fn_1_129CC(M786COM *com, f32 ang)
{
    com->moving = 1;
    com->ang = ang;
}

/* COM: aims at a point on the ground (moving unless closer than 25). */
void fn_1_129DC(M786COM *com, Vec target)
{
    Vec diff;
    f32 ang;
    f32 dist;

    PSVECSubtract(&target, &com->player->mg->actor->pos, &diff);
    diff.y = 0.0f;
    dist = PSVECMag(&diff);
    ang = fn_1_12CE8(180.0 * (atan2(diff.x, diff.z) / M_PI));
    if (dist < 25.0f) {
        com->moving = 0;
    } else {
        com->moving = 1;
        com->ang = ang;
    }
}

void fn_1_12AC4(M786COM *com)
{
    com->moving = 0;
}

void fn_1_12AD0(M786COM *com, s32 arg)
{
    if (com->unk28 == 0) {
        com->unk28 = arg;
    }
}

/* COM: turns the aim into stick values and runs the button sequence. */
void fn_1_12AE4(M786COM *com)
{
    f32 ang;
    s32 x;
    s32 y;

    if (com->moving == 1) {
        ang = com->ang;
        y = -56.0 * cos(M_PI * ang / 180.0);
        x = 56.0 * sin(M_PI * ang / 180.0);
        com->stkX = x;
        com->stkY = y;
    } else {
        com->stkX = 0;
        com->stkY = 0;
    }
    switch (com->phase) {
        case 0:
            if (com->unk28 != 0) {
                if (com->player->mg->motNo != 3) {
                    com->btnDown = 0x100;
                    if (com->unk28 == 2) {
                        com->stkX = 0;
                        com->stkY = 0;
                    }
                } else {
                    com->btnDown = 0;
                    com->unk28 = 0;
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
            if (com->unk24 == 1) {
                com->phase = 0;
            }
            break;
    }
}

s32 fn_1_12CB8(M786COM *com)
{
    s32 ret;

    if (com->phase == 2) {
        ret = 1;
    } else {
        ret = 0;
    }
    return ret;
}

/* Wraps an angle in degrees into [-180, 180) (copy of fn_1_10DD4). */
f32 fn_1_12CE8(f32 ang)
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
void fn_1_12D40(M786COM *com)
{
    f32 cur;
    f32 prev;
    f32 diff;

    cur = fn_1_12CE8(180.0 * (atan2(com->stkX, com->stkY) / M_PI));
    prev = fn_1_12CE8(180.0 * (atan2(com->unk10, com->unk14) / M_PI));
    diff = fn_1_12CE8(prev - cur);
    if (fabs(diff) > 90.0) {
        if (com->unk20 < 8) {
            com->stkX = com->unk10;
            com->stkY = com->unk14;
        } else {
            com->unk20 = 0;
            com->unk10 = com->stkX;
            com->unk14 = com->stkY;
        }
    } else {
        com->unk10 = com->stkX;
        com->unk14 = com->stkY;
    }
    com->unk20++;
}

#pragma dont_inline on
/* COM brain per frame: clears the aim queue, then lets each rule add entries. */
void fn_1_13080(M786GAME *game, M786COM *com)
{
    com->queueNum = 0;
    fn_1_13698(game, com);
    fn_1_14518(game, com);
    fn_1_15700(game, com);
    fn_1_169F8(game, com);
    fn_1_17104(game, com);
}
#pragma dont_inline reset

/* COM: queues an arc around ang (half width half, degrees) for the button kind; returns the entry or NULL when full. */
M786QENT *fn_1_130F8(M786COM *com, f32 ang, f32 half, s16 kind)
{
    if (com->queueNum < 32) {
        com->queue[com->queueNum].ang = ang;
        com->queue[com->queueNum].dist = half;
        com->queue[com->queueNum].lo = fn_1_12CE8(ang - half);
        com->queue[com->queueNum].hi = fn_1_12CE8(ang + half);
        com->queue[com->queueNum].mask = 1 << kind;
        com->queue[com->queueNum].b2 = 0;
        com->queue[com->queueNum].b3 = 0;
        com->queueNum++;
        return &com->queue[com->queueNum - 1];
    }
    return NULL;
}

/* COM: queues an arc like fn_1_130F8 and marks it as a wanted direction (b3 = 1). */
M786QENT *fn_1_132B8(M786COM *com, f32 ang, f32 half, s16 kind)
{
    M786QENT *ent = fn_1_130F8(com, ang, half, kind);

    if (ent != NULL) {
        ent->b3 = 1;
    }
    return ent;
}

/* COM: queues an arc like fn_1_130F8 and sets both flags (b2 = 1, b3 = 1). */
M786QENT *fn_1_134A4(M786COM *com, f32 ang, f32 half, s16 kind)
{
    M786QENT *ent = fn_1_130F8(com, ang, half, kind);

    if (ent != NULL) {
        ent->b3 = 1;
        ent->b2 = 1;
    }
    return ent;
}

/* COM: when the player is near the edge of the arena (|x| or |z| > 429), queues the two arcs pointing along that edge (kinds 0 and 7, the second one as a wanted direction). */
void fn_1_13698(M786GAME *game, M786COM *com)
{
    Vec pos = com->player->mg->actor->pos;

    if (pos.x > 429.0f) {
        fn_1_130F8(com, 90.0f, 90.0f, 0);
        fn_1_132B8(com, -90.0f, 90.0f, 7);
    }
    if (pos.x < -429.0f) {
        fn_1_130F8(com, -90.0f, 90.0f, 0);
        fn_1_132B8(com, 90.0f, 90.0f, 7);
    }
    if (pos.z > 429.0f) {
        fn_1_130F8(com, 0.0f, 90.0f, 0);
        fn_1_132B8(com, -180.0f, 90.0f, 7);
    }
    if (pos.z < -429.0f) {
        fn_1_130F8(com, -180.0f, 90.0f, 0);
        fn_1_132B8(com, 0.0f, 90.0f, 7);
    }
}

/* COM: dodges the live shells (state 1, sub 1) of the twelve actors: arcs to avoid the shell's path (kinds 1 and 8) and one around the shell itself when it is near. */
void fn_1_14518(M786GAME *game, M786COM *com)
{
    M786ACTOR *actor;
    Vec diff;
    f32 dist;
    f32 angTo;
    f32 actAng;
    f32 rel;
    f32 dx;
    f32 dz;
    f32 left;
    f32 right;
    f32 opp;
    M786QENT *ent;
    s32 i;

    for (i = 0; i < 12; i++) {
        actor = &game->actors[i];
        if (actor->state != 1 || actor->sub != 1) {
            continue;
        }
        PSVECSubtract(&actor->pos, &com->player->mg->actor->pos, &diff);
        diff.y = 0.0f;
        dist = PSVECMag(&diff);
        angTo = fn_1_12CE8(180.0 * (atan2(diff.x, diff.z) / M_PI));
        actAng = fn_1_12CE8(actor->rot.y);
        rel = fabs(fn_1_12CE8(180.0f + angTo - actAng));
        dx = dist * sin(M_PI * rel / 180.0);
        dz = dist * cos(M_PI * rel / 180.0);
        if (dx < 170.0f && fabs(rel) < 90.0 && dz < 230.0f) {
            left = fn_1_12CE8(actAng - 67.5f);
            right = fn_1_12CE8(67.5f + actAng);
            if (fabs(fn_1_12CE8(angTo - left)) < fabs(fn_1_12CE8(angTo - right))) {
                fn_1_130F8(com, left, 142.5f, 1);
            } else {
                fn_1_130F8(com, right, 142.5f, 1);
            }
            fn_1_132B8(com, fn_1_12CE8(actAng - 90.0f), 30.0f, 8);
            fn_1_132B8(com, fn_1_12CE8(90.0f + actAng), 30.0f, 8);
        }
        if (dist < 170.0f) {
            fn_1_130F8(com, angTo, 90.0f, 2);
            fn_1_132B8(com, fn_1_12CE8(180.0f + angTo), 30.0f, 8);
        }
    }
}

/* COM: dodges the beams (state 3) of the twelve actors. sub 0 and 1 are the aimed beam (arcs along it and across it, kinds 3, 9, 4),
   sub 2 is the one that sweeps around the player (kind 5). */
void fn_1_15700(M786GAME *game, M786COM *com)
{
    M786ACTOR *actor;
    Vec diff;
    f32 dist;
    f32 angTo;
    f32 actAng;
    f32 rel;
    f32 dx;
    f32 dz;
    s32 i;

    for (i = 0; i < 12; i++) {
        actor = &game->actors[i];
        if (actor->state == 3 && actor->sub < 2) {
            PSVECSubtract(&actor->pos, &com->player->mg->actor->pos, &diff);
            diff.y = 0.0f;
            dist = PSVECMag(&diff);
            angTo = fn_1_12CE8(180.0 * (atan2(diff.x, diff.z) / M_PI));
            actAng = fn_1_12CE8(actor->rot.y);
            rel = fabs(fn_1_12CE8(180.0f + angTo - actAng));
            dx = dist * sin(M_PI * rel / 180.0);
            dz = dist * cos(M_PI * rel / 180.0);
            if (dx < 110.0f && fabs(rel) < 90.0 && dz < 320.0f) {
                fn_1_130F8(com, actAng, 75.0f, 3);
                fn_1_130F8(com, fn_1_12CE8(180.0f + actAng), 75.0f, 3);
                fn_1_132B8(com, fn_1_12CE8(90.0f + actAng), 10.0f, 9);
                fn_1_132B8(com, fn_1_12CE8(actAng - 90.0f), 10.0f, 9);
            }
            if (dist < 170.0f) {
                fn_1_130F8(com, angTo, 60.0f, 4);
                if (com->unk24 == 1) {
                    fn_1_134A4(com, fn_1_12CE8(180.0f + angTo), 15.0f, 9);
                }
            }
        }
        if (actor->state == 3 && actor->sub == 2) {
            PSVECSubtract(&actor->pos, &com->player->mg->actor->pos, &diff);
            diff.y = 0.0f;
            dist = PSVECMag(&diff);
            angTo = fn_1_12CE8(180.0 * (atan2(diff.x, diff.z) / M_PI));
            if (dist < 180.0f) {
                fn_1_130F8(com, angTo, 90.0f, 5);
            }
        }
    }
}

/* COM: avoids the twelve actors in state 2 (sub 0 and 1) that fly along the x axis, when the player is within 190 of their x:
   one arc towards the side away from them (kind 6), and two wanted-direction arcs (kind 11), the last one marked b2 = 2. */
void fn_1_169F8(M786GAME *game, M786COM *com)
{
    M786ACTOR *actor;
    Vec pos = com->player->mg->actor->pos;
    M786QENT *ent;
    s32 i;

    for (i = 0; i < 12; i++) {
        actor = &game->actors[i];
        if (actor->state != 2 || actor->sub >= 2) {
            continue;
        }
        if (fabs(pos.x - actor->pos.x) < 190.0) {
            fn_1_130F8(com, (pos.x < actor->pos.x ? 90.0f : -90.0f), 90.0f, 6);
            fn_1_132B8(com, (pos.x < actor->pos.x ? -90.0f : 90.0f), 0.0f, 11);
            ent = fn_1_132B8(com, (pos.x < actor->pos.x ? 90.0f : -90.0f), 0.0f, 11);
            if (ent != NULL) {
                ent->b2 = 2;
            }
        }
    }
}

/* COM brain: aim at the nearest spinning block (one queue entry with its angle and distance). */
void fn_1_17104(M786GAME *game, M786COM *com)
{
    Vec diff;
    f32 ang;
    f32 bestDist;
    f32 bestAng;
    f32 dist;
    s32 best;
    s32 i;
    M786BOX *box;
    M786QENT *ent;

    best = -1;
    bestDist = 10000.0f;
    for (i = 0; i < 4; i++) {
        box = &game->box[i];
        if (box->state == 2) {
            PSVECSubtract(&box->pos, &com->player->mg->actor->pos, &diff);
            diff.y = 0.0f;
            ang = fn_1_12CE8(180.0 * (atan2(diff.x, diff.z) / M_PI));
            dist = PSVECMag(&diff);
            if (dist < bestDist) {
                bestDist = dist;
                bestAng = ang;
                best = i;
            }
        }
    }
    if (best != -1) {
        ent = fn_1_130F8(com, bestAng, 0.0f, 12);
        ent->dist = bestDist;
    }
}

/* COM: any queued entry matches mask? Entries are 0x14 bytes from +0x3C, count at +0x2BC. */
s32 fn_1_1748C(M786COM *com, u16 mask)
{
    s32 found = 0;
    s32 i;
    u16 *entry = (u16 *)((u8 *)com + 0x3C);

    for (i = 0; i < *(s32 *)((u8 *)com + 0x2BC); i++) {
        if ((*entry & mask) != 0) {
            found = 1;
            break;
        }
        entry = (u16 *)((u8 *)entry + 0x14);
    }
    return found;
}

/* COM: first queued entry that matches mask, or NULL. */
void *fn_1_174F4(M786COM *com, u16 mask)
{
    void *found = 0;
    s32 i;

    for (i = 0; i < com->queueNum; i++) {
        if ((com->queue[i].mask & mask) != 0) {
            found = &com->queue[i];
            break;
        }
    }
    return found;
}

/*
 * COM: finds a free direction near ang. Entries of type 0 are blocked arcs, entries of type 1 are wanted
 * directions. Returns 1 if ang is free, 0 if nothing is free, else 1 + the b2 weight of the nearest free direction.
 */
s32 fn_1_1755C(M786COM *com, f32 ang, f32 *out, u16 mask)
{
    f32 cand[32][2];
    s32 best;
    s32 found = 0;
    s32 n;
    s32 i;
    s32 j;
    s32 free0;
    s32 free1;
    s32 free2;
    f32 dist;
    f32 bestDiff;
    M786QENT *ent;
    M786QENT *ent2;

    ent = &com->queue[0];
    for (i = 0; i < com->queueNum; i++) {
        if ((ent->mask & mask) != 0 && ent->b3 == 0 && fn_1_1796C(ang, ent->lo, ent->hi) == 1) {
            found = 1;
            break;
        }
        ent++;
    }
    if (found == 0) {
        *out = ang;
        return 1;
    }
    n = 0;
    ent = &com->queue[0];
    for (i = 0; i < com->queueNum; i++) {
        if ((ent->mask & mask) != 0 && ent->b3 == 1) {
            free0 = 1;
            free1 = 1;
            free2 = 1;
            ent2 = &com->queue[0];
            if (ent->b2 == 0) {
                for (j = 0; j < com->queueNum; j++) {
                    if ((ent2->mask & mask) != 0 && ent2->b3 == 0) {
                        if (free0 == 1 && fn_1_1796C(ent->lo, ent2->lo, ent2->hi) == 1) {
                            free0 = 0;
                        }
                        if (free1 == 1 && fn_1_1796C(ent->hi, ent2->lo, ent2->hi) == 1) {
                            free1 = 0;
                        }
                        if (free2 == 1 && fn_1_1796C(ent->ang, ent2->lo, ent2->hi) == 1) {
                            free2 = 0;
                        }
                    }
                    ent2++;
                }
            }
            if (free0 == 1) {
                cand[n][0] = ent->lo;
                cand[n][1] = ent->b2;
                n++;
            }
            if (free1 == 1) {
                cand[n][0] = ent->hi;
                cand[n][1] = ent->b2;
                n++;
            }
            if (free2 == 1) {
                cand[n][0] = ent->ang;
                cand[n][1] = ent->b2;
                n++;
            }
        }
        ent++;
    }
    if (n == 0) {
        *out = ang;
        return 0;
    }
    bestDiff = 10000.0f;
    for (i = 0; i < n; i++) {
        dist = fabs(fn_1_12CE8(ang - cand[i][0]));
        if (dist < bestDiff) {
            bestDiff = dist;
            best = i;
        }
    }
    *out = cand[best][0];
    return 1.0f + cand[best][1];
}

#pragma dont_inline on
/* Is angle a (degrees) inside the arc from b to c? */
s32 fn_1_1796C(f32 a, f32 b, f32 c)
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
#pragma dont_inline reset

/* First chaser is in state 3, 4 or 5? */
s32 fn_1_179D8(M786GAME *game)
{
    s32 ret = 0;
    M786ENEMY *enemy = &game->enemies[0];

    if (enemy->state == 3 || enemy->state == 5 || enemy->state == 4) {
        ret = 1;
    }
    return ret;
}

/* COM: is a hit (beam, shot or homing beam inside the field) closer to the player than r? */
s32 fn_1_17A28(M786GAME *game, M786COM *com, f32 r)
{
    Vec diff;
    s32 hit = 0;
    s32 i;
    M786ACTOR *actor;

    for (i = 0; i < 12; i++) {
        actor = &game->actors[i];
        if (actor->state == 2) {
            hit = 1;
            break;
        }
        if (actor->state == 1 && actor->sub == 1 && actor->pos.x < 550.0f && actor->pos.x > -550.0f
            && actor->pos.z < 550.0f && actor->pos.z > -550.0f) {
            PSVECSubtract(&actor->pos, &com->player->mg->actor->pos, &diff);
            diff.y = 0.0f;
            if (PSVECMag(&diff) < r) {
                hit = 1;
                break;
            }
        }
        if (actor->state == 3 && actor->pos.x < 550.0f && actor->pos.x > -550.0f && actor->pos.z < 550.0f
            && actor->pos.z > -550.0f) {
            PSVECSubtract(&actor->pos, &com->player->mg->actor->pos, &diff);
            diff.y = 0.0f;
            if (PSVECMag(&diff) < r) {
                hit = 1;
                break;
            }
        }
    }
    return hit;
}

/* COM init: clears the stick and button state; the mode is random on the first round, else 2. */
void fn_1_17C2C(M786GAME *game, M786COM *com)
{
    com->stkX = 0;
    com->stkY = 0;
    com->unk10 = 0;
    com->unk14 = 0;
    com->btnDown = 0;
    com->btn = 0;
    com->unk20 = 30;
    com->unk28 = 0;
    com->phase = 0;
    com->timer = 0;
    com->moving = 0;
    com->ang = 0.0f;
    if (game->firstRound == 1) {
        com->mode = (u32)frandmod(10) < 5 ? 2 : 0;
    } else {
        com->mode = 2;
    }
    com->wait = 0;
    com->step = 0;
}

/* COM per frame (mode 5 only): picks the aim with the brain, smooths the stick and presses it on the pad. */
void fn_1_17D18(M786GAME *game, M786COM *com)
{
    f32 ang;
    s32 x;
    s32 y;
    s32 onBlock;

    if (com->player->fail != 1) {
        if ((com->player->mg->actor->colGroundAttr & 0x407F) != 0) {
            onBlock = 1;
        } else {
            onBlock = 0;
        }
        com->unk24 = onBlock;
        fn_1_13080(game, com);
        com->unk2E4 = 0;
        if (game->firstRound == 1 || game->round == 0) {
            if (game->stage.progress >= 60) {
                com->unk2E4 = 1;
            }
        }
        switch (com->mode) {
            case 0:
                fn_1_18314(game, com);
                break;
            case 1:
                fn_1_186D0(game, com);
                break;
            case 2:
                fn_1_18EAC(game, com);
                break;
        }
        if (com->moving == 1) {
            ang = com->ang;
            y = -56.0 * cos(M_PI * ang / 180.0);
            x = 56.0 * sin(M_PI * ang / 180.0);
            com->stkX = x;
            com->stkY = y;
        } else {
            com->stkX = 0;
            com->stkY = 0;
        }
        switch (com->phase) {
            case 0:
                if (com->unk28 != 0) {
                    if (com->player->mg->motNo != 3) {
                        com->btnDown = 0x100;
                        if (com->unk28 == 2) {
                            com->stkX = 0;
                            com->stkY = 0;
                        }
                    } else {
                        com->btnDown = 0;
                        com->unk28 = 0;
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
                if (com->unk24 == 1) {
                    com->phase = 0;
                }
                break;
        }
        fn_1_12D40(com);
        MgPlayerPadSet(com->player->mg, com->stkX, com->stkY, com->btnDown, com->btn);
    }
}

/* COM mode 1 (a chaser attacks or a hit is queued): runs to a random point around the player. */
void fn_1_18314(M786GAME *game, M786COM *com)
{
    f32 radius;
    f32 ang;
    s32 chaser;
    s32 queued;

    chaser = fn_1_179D8(game);
    queued = fn_1_1748C(com, 0x7E);
    if ((queued == 1 || chaser == 1) && com->unk2E4 == 0) {
        com->mode = 1;
        com->step = 0;
        return;
    }
    switch (com->step) {
        case 0:
            radius = (u32)(frandmod(10) * 30 + 100);
            ang = (u32)frandmod(360);
            com->wander.x = radius * sin(M_PI * ang / 180.0);
            com->wander.z = radius * cos(M_PI * ang / 180.0);
            com->wander.y = 0.0f;
            com->step = 1;
            /* fall through */
        case 1:
            fn_1_129DC(com, com->wander);
            if (com->moving == 0) {
                if (com->unk2E4 == 0) {
                    com->wait = (u32)frandmod(60) + 30;
                } else {
                    com->wait = 1;
                }
            }
            break;
        case 2:
            if (com->wait != 0) {
                com->wait--;
                if (com->wait == 0) {
                    if (com->unk2E4 == 0) {
                        com->mode = 2;
                    }
                    com->step = 0;
                }
            }
            break;
    }
}

/* COM mode 1 (dodge): steps 0, 2, 4 pick a stick direction away from the queued dangers (or go back to wander / block mode when nothing threatens),
   steps 1, 3 walk to the wander point. Afterwards it keeps the stick pulsing: held for 5 frames, 15 frames pause, and so on. */
void fn_1_186D0(M786GAME *game, M786COM *com)
{
    s32 chaser;
    s32 queued = 0;
    s32 beam;
    M786QENT *ent;
    f32 out;
    f32 ang;
    chaser = 0;
    beam = 0;

    chaser = fn_1_179D8(game);
    beam = fn_1_17A28(game, com, 500.0f);
    queued = fn_1_1748C(com, 0x7E);
    ent = fn_1_174F4(com, 0x1000);
    com->prevMoving = com->moving;
    switch (com->step) {
        case 0:
        case 2:
        case 4:
            if (ent != NULL && queued == 0 && chaser == 0 && beam == 0) {
                if ((u32)frandmod(4) != 0 && com->unk2E4 == 0) {
                    com->mode = 2;
                    com->step = 0;
                } else {
                    com->mode = 0;
                    com->step = 0;
                }
                break;
            }
            com->moving = 0;
            if (queued == 1) {
                queued = fn_1_1755C(com, com->ang, &out, 0xFFF);
                if (queued != 0) {
                    if (queued >= 2 && com->unk28 == 0) {
                        com->unk28 = queued - 1;
                    }
                    com->ang = out;
                } else {
                    queued = fn_1_1755C(com, com->ang, &out, 0x81);
                    if (queued != 0) {
                        com->ang = out;
                    }
                }
                fn_1_129CC(com, com->ang);
                com->step = 0;
                com->wait++;
            } else if (com->step != 4 && beam == 0) {
                {
                    Vec zv = { 0.0f, 0.0f, 0.0f };
                    VecCopyTo(&com->wander, &zv);
                }
                com->wander.x = (u32)(frandmod(10) * 10) - 50.0f;
                com->wander.z = (u32)(frandmod(20) * 10) - 100.0f;
                if (game->enemies[0].state != 4) {
                    if (com->step == 0) {
                        com->wander.x = com->wander.x + 0.8 * game->enemies[0].pos.x;
                    } else {
                        com->wander.x = com->wander.x - 0.8 * game->enemies[0].pos.x;
                    }
                }
                com->step++;
                com->wait = 0;
            } else {
                if (com->player->mg->actor->pos.x < -293.4) {
                    if (com->ang > -135.0f && com->ang < -45.0f) {
                        com->ang = fn_1_12CE8(180.0f + com->ang);
                    }
                } else if (com->player->mg->actor->pos.x > 293.4) {
                    if (com->ang > 45.0f && com->ang < 135.0f) {
                        com->ang = fn_1_12CE8(180.0f + com->ang);
                    }
                }
            }
            break;
        case 1:
        case 3:
            if (queued == 1) {
                com->step++;
            } else {
                fn_1_129DC(com, com->wander);
                if (com->moving == 0) {
                    com->step++;
                }
            }
            break;
    }
    if (com->moving == 1) {
        if (com->prevMoving == 0) {
            com->moveFrames = 0;
            com->restart = 0;
        } else {
            com->moveFrames++;
        }
    }
    if (com->moving == 0) {
        if (com->restart != 0) {
            com->restart--;
            com->moveFrames++;
            fn_1_129CC(com, com->ang);
        } else if (com->moveFrames < 5) {
            com->restart = 15;
            com->moveFrames++;
            fn_1_129CC(com, com->ang);
        }
    }
}

/* COM mode 2: walk to the nearest block (queue entry with mask 0x1000), dodging chasers and beams. */
void fn_1_18EAC(M786GAME *game, M786COM *com)
{
    s32 chaser = 0;
    s32 beam = 0;
    s32 queued = 0;
    M786QENT *ent;
    f32 ang;

    ent = fn_1_174F4(com, 0x1000);
    queued = fn_1_1748C(com, 0x7E);
    chaser = fn_1_179D8(game);
    beam = fn_1_17A28(game, com, 300.0f);
    if (ent == NULL || queued == 1 || chaser == 1) {
        if (ent == NULL) {
            if (com->unk2E4 == 0) {
                com->mode = 1;
                com->step = 0;
            } else {
                com->mode = 0;
                com->step = 0;
            }
            return;
        } else if (ent->dist > 360.0f) {
            com->mode = 1;
            com->step = 0;
            return;
        }
    }
    if (beam == 1) {
        com->moving = 0;
        return;
    }
    switch (com->step) {
        case 0:
            ang = ent->ang;
            com->moving = 1;
            com->ang = ang;
            if (ent->dist < 105.0f && com->unk28 == 0) {
                com->unk28 = 1;
            }
            if (ent->dist < 37.5f) {
                com->moving = 0;
                com->step = 1;
            }
            break;
        case 1:
            if (com->unk24 == 1) {
                if ((u32)frandmod(10) < 5) {
                    com->mode = 0;
                    com->step = 0;
                } else {
                    com->step = 0;
                }
            }
            break;
    }
}
