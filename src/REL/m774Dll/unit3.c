#define MATH_CPLUSPLUS_INLINE
#include "REL/m774dll.h"

OMOBJ *lbl_1_bss_4E0;
OMOBJ *lbl_1_bss_4DC[1];
M774RACER *lbl_1_bss_4B4[10];
s32 lbl_1_bss_4B0;

s32 lbl_1_data_130[6] = { 0xB00000, 0xB00001, 0xB00002, 0xAA008F, 0xB00006, 0xB00007 };
M774MOTENT lbl_1_data_148[6] = {
    { 0, 0.2f, 0x40000001 },
    { 1, 0.2f, 0x40000001 },
    { 2, 0.2f, 0x40000001 },
    { 3, 0.2f, 0 },
    { 4, 0.2f, 0 },
    { 5, 0.2f, 0 },
};
Vec lbl_1_data_190[2] = { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };
f32 lbl_1_data_1A8[2] = { 0.0f, 0.0f };
Vec lbl_1_data_1B0[2] = { { 150.0f, 0.0f, 10000.0f }, { -150.0f, 0.0f, 10000.0f } };
f32 lbl_1_data_1C8[5] = { 180.0f, 180.0f, 0.0f, 0.0f, 0.0f };
M774PARAMS lbl_1_data_1DC = { 50.0f, 200.0f, 10.0f, 20.0f, -1.5f, 0, 1, 1.8f, 2, 1.2f, 3, 4, 5, 0 };
s32 lbl_1_data_214[2] = { -1, 0 };
M774COMTUNE lbl_1_data_21C[5] = {
    { 0.1f, 0.2f }, { 0.12f, 0.4f }, { 0.14f, 0.6f }, { 0.16f, 0.8f }, { 0.15f, 0.5f },
};

#pragma auto_inline off


/* Scene objects and racers. */
void fn_1_79E4(HUPROCESS *objman)
{
    OMOBJ *obj;
    s32 i;

    lbl_1_bss_4E0 = omAddObjEx(objman, 0xE, 0, 0, -1, fn_1_7B54);
    fn_1_7B04(lbl_1_bss_4E0);
    omMakeGroupEx(objman, 0, 1);
    for (i = 0; i < 1; i++) {
        obj = lbl_1_bss_4DC[i] = omAddObjEx(objman, 0xA, 1, 6, 0, fn_1_7CE4);
        obj->work[0] = i;
        obj->work[1] = i;
        obj->work[2] = i;
        fn_1_1C68(i, i, GwPlayerConf[i].charNo);
    }
}

void fn_1_7AE0(void)
{
    CharModelKill(-1);
}

void fn_1_7B04(OMOBJ *obj)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        lbl_1_bss_4B4[i] = NULL;
    }
    lbl_1_bss_4B0 = 0;
}

/* Racer manager: ticks the racer hit timers. */
void fn_1_7B54(OMOBJ *obj)
{
    M774RACER *racer;
    s32 i;

    if (lbl_1_bss_4B0 == 0) {
        lbl_1_bss_4B0 = 1;
    }
    for (i = 0; i < 2; i++) {
        racer = lbl_1_bss_4B4[i];
        if (racer != NULL) {
            if (racer->timerA > 0) {
                racer->timerA--;
            }
            fn_1_91FC(racer);
        }
    }
}

/* Put a racer in the first free slot of the racer table and place it on its start position. */
void fn_1_7BF8(M774RACER *racer)
{
    s32 i;
    s32 slot;

    for (i = 0; i < 2; i++) {
        if (lbl_1_bss_4B4[i] == NULL) {
            lbl_1_bss_4B4[i] = racer;
            slot = racer->slot;
            racer->pos = lbl_1_data_190[slot];
            racer->pos.y += racer->body.radius;
            racer->body.lastPos = racer->pos;
            racer->vel.x = racer->vel.y = racer->vel.z = 0.0f;
            racer->rot.y = lbl_1_data_1A8[slot];
            return;
        }
    }
}

/* The human racer (racer 0). */
void fn_1_7CE4(OMOBJ *obj)
{
    M774RACER *racer;
    M774BODY *body;
    M774RACER *data;
    M774PARAMS *params;
    s32 *tab;
    s32 i;
    s32 charNo;
    s32 j;
    s32 playerNo;
    s32 model;
    s32 racerNo;
    s32 slot2;
    s32 slot;
    s32 mot;

    data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M774RACER), HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, sizeof(M774RACER));
    obj->stat |= 0x100;
    racer = data;
    playerNo = obj->work[0];
    data->playerNo = playerNo;
    data->charNo = charNo = GwPlayerConf[playerNo].charNo;
    racerNo = obj->work[1];
    racer->racerNo = racerNo;
    slot = obj->work[2];
    racer->slot = slot;
    racer->side = slot & 1;
    racer->active = 1;
    racer->camMask = fn_1_1774(racerNo);
    racer->iscom = GwPlayerConf[playerNo].iscom;
    racer->dif = GwPlayerConf[playerNo].dif & 3;
    racer->unk164 = 0;
    model = CharModelCreate(charNo, 8);
    *obj->mdlId = model;
    Hu3DModelCameraSet(model, racer->camMask);
    Hu3DModelLayerSet(model, 4);
    Hu3DModelShadowSet(model);
    CharEffectLayerSet(6);
    for (i = 0; i < 6; i++) {
        mot = CharMotionCreate(charNo, lbl_1_data_130[i]);
        obj->mtnId[i] = mot;
    }
    CharMotionDataClose(charNo);
    racer->motion = -1;
    fn_1_8C80(obj, 0);
    params = &racer->params;
    *params = lbl_1_data_1DC;
    tab = lbl_1_data_214;
    params->height = CharModelHeightGet(charNo);
    for (; *tab >= 0; tab += 2) {
        if ((u32)*tab == (u32)charNo) {
            params->unk34 = tab[1];
            break;
        }
    }
    body = &racer->body;
    body->active = 1;
    body->mask = fn_1_1790(racerNo) | 0x10 | 0x60;
    body->type = 0;
    body->id = playerNo;
    body->kind = 0;
    body->obj = obj;
    body->update = fn_1_8B24;
    body->hit = fn_1_91D0;
    body->pos = &racer->pos;
    body->vel = &racer->vel;
    body->lastPos = *body->pos;
    body->radius = 60.0f;
    body->unk4C = 0.0f;
    body->height = params->height;
    body->unk54 = 0.0f;
    fn_1_10F84(body);
    for (j = 0; j < 2; j++) {
        if (lbl_1_bss_4B4[j] == NULL) {
            lbl_1_bss_4B4[j] = racer;
            slot2 = racer->slot;
            racer->pos = lbl_1_data_190[slot2];
            racer->pos.y += racer->body.radius;
            racer->body.lastPos = racer->pos;
            racer->vel.x = racer->vel.y = racer->vel.z = 0.0f;
            racer->rot.y = lbl_1_data_1A8[slot2];
            break;
        }
    }
    racer->body.lastPos = racer->pos;
    data->state = 0;
    data->flag1F0 = 1;
    obj->objFunc = fn_1_80F4;
}

/* Per frame update of a racer: runs the state handler, applies the velocity. */
void fn_1_80F4(OMOBJ *obj)
{
    M774RACER *racer;
    M774RACER *racer2;
    M774PARAMS *params;

    racer = obj->data;
    racer2 = racer;
    params = &racer2->params;
    fn_1_9820(racer2);
    fn_1_8BA4(racer2);
    racer2->motionEnd = fn_1_8E0C(obj);
    switch (racer->state) {
        case 0:
            if (fn_1_8240(racer2) != 0) {
                racer->state++;
                racer2->step = 0;
            }
            break;
        case 1:
            if (fn_1_8360(racer2) != 0) {
                racer->state++;
                racer2->step = 0;
            }
            break;
        case 2:
            if (fn_1_8714(racer2) != 0) {
                racer->state++;
                racer2->step = 0;
            }
            break;
        case 3:
            if (fn_1_88AC(racer2) != 0) {
                racer->state++;
                racer2->step = 0;
            }
            break;
    }
    fn_1_8C18(obj);
    PSVECAdd(&racer2->pos, &racer2->vel, &racer2->pos);
    fn_1_89C4(obj);
}

/* State 0: run in from 500 units behind the start, then wait for the race (mode 5). */
s32 fn_1_8240(M774RACER *racer)
{
    M774PARAMS *params = &racer->params;
    s32 done = 0;

    switch (racer->step) {
        case 0:
            racer->step++;
            racer->timer = 0;
            racer->savePos = racer->pos;
            racer->pos.z = racer->pos.z - 500.0;
        case 1:
            racer->dir = 0.0f;
            racer->speed = 0.4f;
            if (racer->pos.z < racer->savePos.z) {
                break;
            }
            racer->step++;
            racer->timer = 0;
        case 2:
            if (MgSeqModeGet() != 5) {
                break;
            }
            racer->step++;
            racer->timer = 0;
        default:
            done = 1;
            break;
    }
    fn_1_8E98(racer);
    return done;
}

/* State 1: the race. A human reads the pad stick; COM uses fn_1_9218. Ends when mode 6 starts. */
s32 fn_1_8360(M774RACER *racer)
{
    M774PARAMS *params = &racer->params;
    s32 done = 0;
    M774RACER *p;
    s32 pad;
    f32 stickX;
    f32 stickY;
    f32 rot;
    f32 rotMod;
    f32 rotMod2;

    switch (racer->step) {
        case 0:
            racer->step++;
            racer->timer = 0;
        case 1:
            if (MgSeqModeGet() == 6) {
                racer->step++;
                racer->timer = 0;
                done = 1;
                break;
            }
            if (racer->iscom != 0) {
                fn_1_9218(racer);
                break;
            }
            if (racer->active != 0) {
                p = racer;
                pad = GwPlayerConf[p->playerNo].padNo;
                stickX = HuPadStkX[pad];
                stickY = -HuPadStkY[pad];
                racer->padBtn = HuPadBtn[pad];
                racer->padDown = HuPadBtnDown[pad];
                racer->dir = 180.0 * (atan2(stickX, stickY) / M_PI);
                racer->speed = 0.017857144f * sqrtf(stickX * stickX + stickY * stickY);
                if (racer->speed > 1.0f) {
                    racer->speed = 1.0f;
                }
                rot = racer->dir + CRotM[0].y;
                rotMod = fmod(rot, 360.0);
                rotMod2 = rotMod;
                racer->dir = rotMod2;
            }
            break;
        default:
            done = 1;
            break;
    }
    fn_1_8E98(racer);
    return done;
}

/* State 2: after the race, wait for the flag then reset to the finish positions. */
s32 fn_1_8714(M774RACER *racer)
{
    M774PARAMS *params = &racer->params;
    s32 done = 0;
    s32 slot;

    switch (racer->step) {
        case 0:
            racer->step++;
            racer->timer = 0;
        case 1:
            fn_1_8E98(racer);
            if (fn_1_1724(3) == 0) {
                break;
            }
            racer->step++;
            racer->timer = 0;
            slot = racer->slot;
            racer->pos = lbl_1_data_1B0[slot];
            racer->pos.y += racer->body.radius;
            racer->vel.x = racer->vel.y = racer->vel.z = 0.0f;
            racer->rot.y = lbl_1_data_1C8[slot];
            racer->rot.x = racer->rot.z = 0.0f;
            racer->unk180 = 0;
            racer->timerB = 0;
            racer->body.active = 0;
            fn_1_8BC0(racer, params->motIdle, 1.0f);
            if (racer->active != 0) {
                M774RACER *unused = racer;
            }
        case 2:
            if (MgSeqModeGet() != 8) {
                break;
            }
            racer->step++;
            racer->timer = 0;
        default:
            done = 1;
            break;
    }
    return done;
}

/* State 3: play the win or lose motion according to the race result, then finish. */
s32 fn_1_88AC(M774RACER *racer)
{
    M774PARAMS *params = &racer->params;
    s32 done = 0;

    switch (racer->step) {
        case 0:
            if (fn_1_1C50(racer->racerNo) >= 0) {
                fn_1_8BC0(racer, params->motWin, 1.0f);
            } else {
                fn_1_8BC0(racer, params->motLose, 1.0f);
            }
            if (racer->active != 0) {
                M774RACER *p = racer;

                p->flag1F0 = 0;
                CharModelVoiceVolSet(p->charNo, 0x7F);
            }
            racer->step++;
            racer->timer = 0;
            break;
        case 1:
            if (++racer->timer < 0x5A) {
                break;
            }
            racer->step++;
            racer->timer = 0;
        default:
            done = 1;
            break;
    }
    return done;
}

void fn_1_89C4(OMOBJ *obj)
{
    M774RACER *racer = obj->data;
    M774RACER *racer2 = racer;
    s32 model = *obj->mdlId;

    racer->unk1E8[1]++;
    if (racer2->attr & 0x40000001) {
        if ((s16)CharMotionShiftIDGet(racer->charNo) < 0) {
            CharModelAttrSet(racer->charNo, 0x40000001);
            racer2->attr &= ~0x40000001;
        }
    }
    if (racer2->unk180 != 0) {
        if (fn_1_8E0C(obj) != 0) {
            racer2->unk180 = 0;
        }
    }
    CharModelVoicePanSet(racer->charNo, fn_1_4928(&racer2->pos));
}

/* Plays a positional sound effect for a racer and queues it for tracking. */
void fn_1_8AB0(OMOBJ *obj, s32 se)
{
    M774RACER *racer = obj->data;
    M774RACER *racer2 = racer;
    s32 handle;

    handle = CharFXPlayPan(racer->charNo, se, fn_1_4928(&racer2->pos));
    fn_1_5A60(se, handle, &racer2->pos, 1, 0);
}

void fn_1_8B24(OMOBJ *obj)
{
    M774RACER *racer = obj->data;
    M774RACER *racer2 = racer;
    s32 model = *obj->mdlId;
    Vec pos;

    fn_1_9854(racer2, model);
    pos = racer2->pos;
    fn_1_1BD8(racer2->racerNo, &pos);
}

void fn_1_8BA4(M774RACER *racer)
{
    racer->reqMotion = -1;
    racer->reqSpeed = 1.0f;
}

void fn_1_8BC0(M774RACER *racer, s32 motion, f32 speed)
{
    racer->reqMotion = motion;
    racer->reqSpeed = speed;
}

void fn_1_8BCC(M774RACER *racer, s32 motion, f32 speed)
{
    if (speed < 0.8) {
        speed = 0.8f;
    }
    if (speed > 2.0) {
        speed = 2.0f;
    }
    racer->reqMotion = motion;
    racer->reqSpeed = speed;
}

void fn_1_8C18(OMOBJ *obj)
{
    M774RACER *racer = obj->data;
    M774RACER *racer2 = racer;

    if (racer2->reqMotion != -1) {
        fn_1_8C80(obj, racer2->reqMotion);
        Hu3DMotionSpeedSet(*obj->mdlId, racer2->reqSpeed);
    }
}

/* Starts racer motion number `motion` (from lbl_1_data_148), -1 clears it. */
void fn_1_8C80(OMOBJ *obj, s32 motion)
{
    M774RACER *racer = obj->data;
    M774RACER *racer2 = racer;
    s32 model = *obj->mdlId;
    s32 mot;
    u32 attr;
    f32 shift;

    if (motion == -1) {
        racer2->motion = -1;
    } else if (racer2->motion != motion && motion < 6) {
        if (racer2->motion < 0 || fn_1_1724(4) != 0) {
            shift = 0.0f;
        } else {
            shift = 60.0f * lbl_1_data_148[motion].speed;
        }
        racer2->motion = motion;
        racer2->unk13C = 0;
        mot = obj->mtnId[lbl_1_data_148[motion].index];
        if (mot == -1) {
            racer2->motion = -1;
        }
        attr = lbl_1_data_148[motion].attr;
        racer2->attr = attr;
        attr &= ~0x40000001;
        CharMotionShiftSet(racer->charNo, mot, 0.0f, shift, attr);
        CharMotionSpeedSet(racer->charNo, 1.0f);
        if (attr & 0x40000004) {
            Hu3DMotionTimeSet(model, Hu3DMotionMotionMaxTimeGet(mot));
        }
    }
}

/* TRUE when the character motion has ended (or none is playing). */
s32 fn_1_8E0C(OMOBJ *obj)
{
    M774RACER *racer = obj->data;
    M774RACER *racer2 = racer;

    if (racer2->motion == -1) {
        return 1;
    }
    if (CharMotionEndCheck(racer->charNo)) {
        if ((s16)CharMotionShiftIDGet(racer->charNo) < 0) {
            return 1;
        }
    }
    return 0;
}

/* Per frame movement of a racer: velocity from dir/speed, facing, and the requested motion
 * (hit reaction, idle, walk, run) plus footstep sounds. */
void fn_1_8E98(M774RACER *racer)
{
    M774PARAMS *params = &racer->params;
    f32 speed = racer->speed;
    f32 walkSpeed;
    f32 runSpeed;
    s32 motIdle;
    s32 motWalk;
    s32 motRun;
    s32 wasHit;
    s32 fast;
    f64 thr;
    f32 vel;
    s32 se;
    s32 motHit;
    s32 motStop;

    if (fn_1_D0E8(racer->racerNo) != 0) {
        racer->timerB = 60;
        racer->unk180 = 1;
        motHit = params->motHit;
        racer->reqMotion = motHit;
        racer->reqSpeed = 1.0f;
        if (racer->active != 0) {
            M774RACER *p = racer;
            omVibrate(p->playerNo, 12, 4, 4);
        }
    }
    if (racer->timerB != 0) {
        if (racer->unk180 == 0) {
            motStop = params->motIdle;
            racer->reqMotion = motStop;
            racer->reqSpeed = 1.0f;
        }
        racer->vel.x = racer->vel.z = 0.0f;
        return;
    }
    walkSpeed = params->walkSpeed;
    runSpeed = params->runSpeed;
    motIdle = params->motIdle;
    motWalk = params->motWalk;
    motRun = params->motRun;
    if (motWalk == -1) {
        if (motRun == -1) {
            motRun = motIdle;
            motWalk = motRun;
        } else {
            motWalk = motRun;
        }
    } else if (motRun == -1) {
        motRun = motWalk;
    }
    wasHit = racer->unk180;
    if (speed >= 0.15f && racer->timerA == 0) {
        racer->unk180 = 0;
        vel = speed * params->unk8;
        racer->vel.x = vel * sin((M_PI * racer->dir) / 180.0);
        racer->vel.z = vel * cos((M_PI * racer->dir) / 180.0);
        racer->rot.y = fn_1_5E18(racer->rot.y, racer->dir, 0.5f);
        fast = 0;
        if (wasHit == 0) {
            if (racer->motion == motRun) {
                thr = 0.45;
            } else {
                thr = 0.5;
            }
            if (speed < thr) {
                racer->reqMotion = motWalk;
                racer->reqSpeed = speed * walkSpeed;
            } else {
                racer->reqMotion = motRun;
                racer->reqSpeed = speed * runSpeed;
                fast = 1;
            }
        }
        if (racer->active == 0) {
            racer->stepDist += PSVECMag(&racer->vel);
            vel = 180.0f;
            if (racer->stepDist > vel) {
                racer->stepDist -= vel;
                if (racer->stepDist > vel) {
                    racer->stepDist = vel;
                }
                se = (fast == 0) ? 0x32B : 0x32C;
                fn_1_52AC(se, &racer->pos);
            }
        }
    } else {
        if (wasHit == 0) {
            racer->reqMotion = motIdle;
            racer->reqSpeed = 1.0f;
        }
        racer->vel.x = racer->vel.z = 0.0f;
    }
}

s32 fn_1_91D0(M774BODY *body)
{
    OMOBJ *obj = body->obj;
    M774RACER *racer = obj->data;
    void *unused = racer;

    return 1;
}

void fn_1_91FC(M774RACER *racer)
{
    if (racer->timerB > 0) {
        racer->timerB--;
    }
}

/* COM driver (replaces the pad for iscom racers): picks a lane target, steers to it, waits, and changes lane.
 * State unk164: 0 init, 1 pick target, 2 steer, 3 wait then repick, 4 wait then other side, 5 steer, 6 wait then repick. */
void fn_1_9218(M774RACER *racer)
{
    M774COMTUNE *tune = &lbl_1_data_21C[racer->dif];
    f32 wait = 1.0 - tune->wait;
    f32 dirTarget = 0.0f;
    f32 speedTarget = 1.0f;

    switch (racer->unk164) {
        case 0:
            racer->unk164++;
            racer->comDir = 0.0f;
            racer->comSpeed = 0.0f;
            racer->aim = racer->pos;
        case 1:
            fn_1_CDDC(&racer->pos, 0.000030517578125 * (f32)((s32)(frand() & 0xFFFF) - 0x8000), 1, &racer->aim);
            racer->unk164++;
        case 2:
            dirTarget = fn_1_9678(racer);
            if (fn_1_6180(&racer->pos, &racer->aim) < 50.0) {
                racer->unk164++;
                racer->comTimer = 48.0 * wait + 48.0 * (wait * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF)));
            } else if (fn_1_D0E8(racer->racerNo) != 0 || fn_1_CF10(&racer->pos, 205.0f) != 0) {
                racer->unk164 = 4;
                racer->comTimer = 48.0 * wait + 48.0 * (wait * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF)));
            }
            break;
        case 3:
            speedTarget = 0.0f;
            if (--racer->comTimer <= 0) {
                racer->unk164 = 1;
            }
            break;
        case 4:
            speedTarget = 0.0f;
            if (--racer->comTimer > 0) {
                break;
            }
            racer->unk164++;
            fn_1_CDDC(&racer->pos, racer->pos.x, 0, &racer->aim);
        case 5:
            dirTarget = fn_1_9678(racer);
            if (fn_1_6180(&racer->pos, &racer->aim) > 50.0) {
                break;
            }
            racer->unk164++;
            racer->comTimer = 48.0 * wait + 48.0 * (wait * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF)));
        case 6:
            speedTarget = 0.0f;
            if (--racer->comTimer > 0) {
                break;
            }
            racer->unk164 = 2;
            fn_1_CDDC(&racer->pos, -racer->pos.x, 1, &racer->aim);
            break;
    }
    racer->comDir = fn_1_5E18(racer->comDir, dirTarget, tune->rate);
    racer->dir = racer->comDir;
    racer->comSpeed = racer->comSpeed + tune->rate * (speedTarget - racer->comSpeed);
    racer->speed = racer->comSpeed;
}


/* COM steering: heading to blend toward the aim point, damped by the distance to it. */
f32 fn_1_9678(M774RACER *racer)
{
    Vec target;
    f32 zFac;
    f32 xFac;
    f32 headA;
    f32 headB;

    target = racer->aim;
    headA = fn_1_5FE8(&racer->pos, &target);
    target.z = racer->pos.z;
    headB = fn_1_5FE8(&racer->pos, &target);
    zFac = fabs(racer->pos.z - racer->aim.z) / 300.0;
    if (zFac > 1.0) {
        zFac = 1.0f;
    }
    xFac = fabs(racer->pos.x - racer->aim.x) / 150.0;
    if (xFac > 1.0) {
        xFac = 1.0f;
    }
    return fn_1_5E18(headA, headB, zFac * xFac);
}

void fn_1_9820(M774RACER *racer)
{
    racer->padDown = 0;
    racer->padBtn = 0;
    racer->dir = 0.0f;
    racer->speed = 0.0f;
}

/* Applies the racer transform to its model and queues it for culling. */
void fn_1_9854(M774RACER *racer, s32 model)
{
    f32 y;
    f32 rot = racer->rot.y;
    f32 rotMod;
    f32 rotMod2;

    rotMod = fmod(rot, 360.0);
    rotMod2 = rotMod;
    racer->rot.y = rotMod2;
    if (racer->rot.y < 0.0) {
        racer->rot.y += 360.0;
    }
    y = racer->pos.y - racer->body.radius;
    Hu3DModelPosSet(model, racer->pos.x, y, racer->pos.z);
    Hu3DModelRotSetV(model, &racer->rot);
    fn_1_E80(racer->camMask, racer->pos.x, racer->pos.y, racer->pos.z, 300.0f);
    racer->unk13C++;
}

/* Speed of the racer with the given racer number, 0 if none. */
f32 fn_1_9978(u32 racerNo)
{
    f32 speed = 0.0f;
    M774RACER *racer;
    s32 i;

    for (i = 0; i < 2; i++) {
        racer = lbl_1_bss_4B4[i];
        if (racer != NULL && racer->racerNo == racerNo) {
            speed = PSVECMag(&racer->vel);
            break;
        }
    }
    return speed;
}
