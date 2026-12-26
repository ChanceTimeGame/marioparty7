#define M708DLL_IMPL
#include "REL/m708dll.h"
#pragma dont_inline on
void fn_1_128(M708MOTMODEL *thisP, u8 flag)
{
    s32 key;

    if (flag) {
        key = 0x57000A;
    } else {
        key = 0x57000C;
    }
    fn_1_1BE6C(thisP, key, 0);
    fn_1_1A244((M708MODELREC *)thisP, 0x40000080);
    fn_1_1A244((M708MODELREC *)thisP, 1);
    thisP->flag14 = 0;
    fn_1_7070(thisP->chr + 0x52A);
    if (!flag) {
        s32 frames = (s32)SecToFramesF(lbl_1_rodata_30);

        thisP->timer = frames;
    }
}
#pragma dont_inline reset
#pragma dont_inline on
f64 SecToFramesF(f64 sec)
{
    return 60.0 * sec;
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_37C(void)
{
    lbl_1_bss_0 = SecToFrames(20);
    lbl_1_data_0.x = lbl_1_rodata_40;
    lbl_1_data_0.y = lbl_1_rodata_44;
    lbl_1_data_0.z = lbl_1_rodata_48;
    lbl_1_data_C.x = lbl_1_rodata_4C;
    lbl_1_data_C.y = lbl_1_rodata_44;
    lbl_1_data_C.z = lbl_1_rodata_48;
}
#pragma dont_inline reset
#pragma dont_inline on
s32 SecToFrames(s32 sec)
{
    return sec * 60;
}
#pragma dont_inline reset
#pragma dont_inline on
void *fn_1_61C(void *obj, s16 del)
{
#define thisP ((M708CAMOBJ *)obj)
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_18;
        thisP->vtbl2C = lbl_1_data_18 + 8;
        thisP->hubVtbl = lbl_1_data_18 + 0x18;
        fn_1_F560(&thisP->motion, -1);
        fn_1_118FC(&thisP->hubVtbl, 0);
        fn_1_16278(thisP->sub24, 0);
        if (thisP != 0) {
            lbl_1_bss_C = 0;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return obj;
#undef thisP
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_6D0(M708CAMOBJ *thisP)
{
    if ((u8)fn_1_F72C(&thisP->motion)) {
        fn_1_91C(thisP);
    } else {
        fn_1_B0C(thisP);
    }
    fn_1_10AC4(thisP->subA8, 0, 0xF);
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_730(M708CAMOBJ *thisP, M708MSG *msg)
{
    switch (msg->type) {
        case 0:
            fn_1_F5F0(&thisP->motion, 0xF);
            break;
        case 5:
            thisP->flagA4 = 1;
            break;
        case 7:
            fn_1_BD4(thisP);
            break;
    }
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_7B0(M708CAMOBJ *thisP, M708POSE *pose, f32 sec)
{
    if (sec > 0.0f) {
        fn_1_ECC0(&thisP->look, &thisP->poseA);
        thisP->poseB.pos = pose->pos;
        thisP->poseB.q = pose->q;
        fn_1_D88(&thisP->tween, 0.0f, 1.0f, (s32)SecToFramesF32(sec));
    } else {
        thisP->poseA.pos = pose->pos;
        thisP->poseA.q = pose->q;
        thisP->poseB.pos = pose->pos;
        thisP->poseB.q = pose->q;
        fn_1_D44(&thisP->tween, 1.0f, 0);
        fn_1_EC20(&thisP->look, pose);
    }
}
#pragma dont_inline reset
#pragma dont_inline on
/* Half of the 640x480 screen, as named double constants of the original (the multiply keeps `u` first). */
extern f64 lbl_1_rodata_D0; /* 320.0 */
extern f64 lbl_1_rodata_D8; /* 240.0 */
void fn_1_91C(M708CAMOBJ *thisP)
{
    f32 t = fn_1_F760(&thisP->motion);

    if (t >= 1.0) {
        fn_1_CFE4(&thisP->look, 0xF);
        fn_1_ECC0(&thisP->look, &thisP->poseA);
        thisP->poseB.pos = thisP->poseA.pos;
        thisP->poseB.q = thisP->poseA.q;
        SeqLog(0, 9, 0.0f);
    }
    if (!(t < 0.5)) {
        s32 half = fn_1_A744() / 2;
        f32 u = (t - 0.5) / 0.5;
        s32 w;
        s32 h;
        s32 w0;
        s32 h0;

        w0 = (1.0 - u) * (f64)(half + 640) + u * lbl_1_rodata_D0;
        w = w0;
        h0 = (1.0 - u) * (f64)(half + 480) + u * lbl_1_rodata_D8;
        h = h0;
        fn_1_A7DC(w, h);
    }
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_B0C(M708CAMOBJ *thisP)
{
    f64 volatile c = 1.0 - cos(3.141592653589793 * fn_1_DBC(&thisP->tween));
    f64 k;
    f64 sq = c * c;
    f64 t = sq;

    k = t / 4.0;
    fn_1_ED24(&thisP->look, &thisP->poseA, &thisP->poseB, k);
    fn_1_CFA4(&thisP->look, 0xF);
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_BD4(M708CAMOBJ *thisP)
{
    thisP->poseA.pos = lbl_1_rodata_50[2].pos;
    thisP->poseA.q = lbl_1_rodata_50[2].q;
    thisP->poseB.pos = lbl_1_rodata_50[2].pos;
    thisP->poseB.q = lbl_1_rodata_50[2].q;
    fn_1_D44(&thisP->tween, 1.0f, 0);
    fn_1_EC20(&thisP->look, &lbl_1_rodata_50[2]);
    if (thisP->flagA4) {
        s32 half = fn_1_A744() / 2;

        fn_1_A7DC(half + 640, half + 480);
    }
}
#pragma dont_inline reset
#pragma dont_inline on
void *fn_1_CE8(void *obj, s16 del)
{
    if (obj != 0) {
        lbl_1_bss_C = 0;
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_D44(M708TWEEN *t, f32 end, s32 total)
{
    fn_1_D88(t, t->cur, end, total);
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_D88(M708TWEEN *t, f32 start, f32 end, s32 total)
{
    t->total = total;
    t->frame = 0;
    if (total == 0) {
        t->cur = end;
        t->a = end;
        t->b = end;
    } else {
        t->cur = start;
        t->a = start;
        t->b = end;
    }
}
#pragma dont_inline reset
#pragma dont_inline on
f32 fn_1_DBC(M708TWEEN *t)
{
    f32 v = t->cur;

    if (t->frame <= t->total) {
        f64 num;
        f64 r;

        num = (f64)++t->frame;
        r = num / (f64)(t->total + 1);
        v = t->a * (1.0 - r) + t->b * r;
        t->cur = v;
    }
    return v;
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_E9C(void)
{
    lbl_1_bss_8 = SecToFrames(20);
}
#pragma dont_inline reset
#pragma dont_inline on
f32 SecToFramesF32(f32 sec)
{
    return 60.0f * sec;
}
#pragma dont_inline reset
#pragma dont_inline on
asm void fn_1_EE0(void)
{
    nofralloc
    subi r3, r3, 0x24
    b fn_1_6D0
}
#pragma dont_inline reset
#pragma dont_inline on
asm void fn_1_EE8(void)
{
    nofralloc
    subi r3, r3, 0x24
    b fn_1_61C
}
#pragma dont_inline reset
#pragma dont_inline on
asm void fn_1_EF0(void)
{
    nofralloc
    subi r3, r3, 0x34
    b fn_1_730
}
#pragma dont_inline reset
#pragma dont_inline on
asm void fn_1_EF8(void)
{
    nofralloc
    subi r3, r3, 0x34
    b fn_1_61C
}
M708HOOK *fn_1_F00(M708HOOK *thisP, void *chr)
{
    thisP->vtbl = (void **)lbl_1_data_78;
    thisP->chr = chr;
    thisP->vtbl = (void **)lbl_1_data_64;
    thisP->dif = 0;
    thisP->f0C = 0;
    return thisP;
}
#pragma dont_inline on
void *fn_1_F30(void *obj, s16 del)
{
    if (obj != 0) {
        *(void **)obj = lbl_1_data_64;
        if (obj != 0) {
            *(void **)obj = lbl_1_data_78;
        }
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_F9C(M708REPEAT *thisP)
{
    s32 d;
    s32 sd;
    s32 sl;
    s32 up;
    s32 down;
    s32 t;
    s32 t2;
    u8 fire;
    s32 up2;
    s32 down2;
    s32 frames;

    if (fn_1_1DDC4(thisP->act) & 0x4000) {
        up = 1;
    } else {
        up = 0;
    }
    up2 = up;
    if (fn_1_1DDC4(thisP->act) & 0x2000) {
        down = 1;
    } else {
        down = 0;
    }
    down2 = down;
    d = down2 - up2;
    if (d == 0) {
        thisP->cnt = 0;
        goto btn;
    }
    if (d == 0) {
        sd = 0;
    } else {
        if (d < 0) {
            t = -1;
        } else {
            t = 1;
        }
        sd = t;
    }
    if (thisP->lastDir == 0) {
        sl = 0;
    } else {
        if (thisP->lastDir < 0) {
            t2 = -1;
        } else {
            t2 = 1;
        }
        sl = t2;
    }
    if (sd != sl) {
        thisP->cnt = 1;
    }
    frames = (s32)SecToFramesF(lbl_1_rodata_100);
    fire = 0;
    if (thisP->cnt > 0 && --thisP->cnt == 0) {
        fire = 1;
    }
    if (fire) {
        thisP->cnt = frames;
        fn_1_3698(thisP->act, d);
    }
btn:
    if (fn_1_1DE74(thisP->act) & 0x100) {
        fn_1_36DC(thisP->act);
    }
    thisP->lastDir = d;
}
M708HOOK *fn_1_1114(M708HOOK *thisP, void *chr)
{
    thisP->vtbl = (void **)lbl_1_data_78;
    thisP->chr = chr;
    thisP->vtbl = (void **)lbl_1_data_50;
    thisP->dif = fn_1_1DA00(chr);
    thisP->f0C = 0;
    return thisP;
}
#pragma dont_inline on
void *fn_1_117C(void *obj, s16 del)
{
    if (obj != 0) {
        *(void **)obj = lbl_1_data_50;
        if (obj != 0) {
            *(void **)obj = lbl_1_data_78;
        }
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}
#pragma dont_inline on
void fn_1_11E8(M708SEL *thisP)
{
    M708SELENT *e = &lbl_1_rodata_108[thisP->idx];

    s32 f = (s32)SecToFramesF32(fn_1_1EE84(e->a, e->b));

    thisP->cnt = f;
    thisP->base = (s32)(e->c * fn_1_1EE84(lbl_1_rodata_138, lbl_1_rodata_13C));
}
#pragma dont_inline on
#pragma cplusplus on
extern "C" void fn_1_12AC(M708SEL *self)
{
    s32 diff;
    M708PROPOBJ **ps;
    u8 fire = 0;
    s32 dir;
    s32 cur;
    s32 want;
    M708PROPOBJ *s;
    M708PROPOBJ *s2;
    M708SHUFOBJ *g;
    M708SHUFOBJ *g2;

    if (self->cnt > 0) {
        if ((self->cnt = self->cnt - 1) == 0) {
            fire = 1;
        }
    }
    if (fire) {
        ps = &self->act->seq;
        s = *ps;
        s2 = s;
        cur = fn_1_5C90(s2);
        g = lbl_1_bss_18;
        g2 = g;
        want = self->base + fn_1_6658(g2);
        diff = want - cur;
        if (diff == 0) {
            fn_1_36DC(self->act);
        } else {
            if (diff < 0) {
                dir = -1;
            } else {
                dir = 1;
            }
            fn_1_3698(self->act, dir);
        }
        ((M708VObj *)self)->v0C();
    }
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline reset
void *fn_1_1398(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = (void *)lbl_1_data_78;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline on
void fn_1_13F0(void)
{
}
#pragma dont_inline reset
#pragma dont_inline on
/* Stores the holder's flags object (bss_28). */
void fn_1_13F4(void *v)
{
    lbl_1_bss_28 = v;
}
#pragma dont_inline on
void *fn_1_1404(void *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            lbl_1_bss_28 = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline on
/* Loads the game objects: the four player objects, then the prop loader. */
void fn_1_14F0(void *holder)
{
    fn_1_2600();
    fn_1_5800();
}
#pragma dont_inline on
void *fn_1_1514(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_28 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
void fn_1_1570(void)
{
    lbl_1_bss_20 = SecToFrames(20);
}
/* Derived game object constructor: shell, thread (0x8000 byte stack), broadcaster and the data holder. */
#pragma dont_inline on
M708GAME *fn_1_15A0(M708GAME *thisP)
{
    u8 *holder;
    u8 *holder2;
    u8 *holder4;
    u8 *holder3;

    GameShell_ctor(&thisP->shell);
    fn_1_23AF0((THREADOBJ *)thisP->thread, 0x8000);
    fn_1_118E0(&thisP->broadcasterVtbl);
    thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_90;
    *(void **)thisP->thread = lbl_1_data_90 + 0x18;
    thisP->broadcasterVtbl = lbl_1_data_90 + 0x28;
    holder = OpNew(0x3C);
    if (holder != 0) {
        holder2 = holder;
        fn_1_111B4(holder2);
        fn_1_162E4((M708REG *)(holder2 + 4));
        fn_1_25EAC((M708TIMER *)(holder2 + 0x34), 0);
        fn_1_13F4(holder2 + 0x38);
        holder2[0x39] = 0;
        holder2[0x3A] = 0;
        holder3 = holder2;
        holder = holder3;
    }
    holder4 = holder;
    thisP->holder = holder4;
    fn_1_119E8(&thisP->broadcasterVtbl, 0);
    return thisP;
}
#pragma dont_inline reset
#pragma dont_inline on
M708GAME *fn_1_1688(M708GAME *thisP, s16 del)
{
    u8 *holder;

    if (thisP != 0) {
        thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_90;
        *(void **)thisP->thread = lbl_1_data_90 + 0x18;
        thisP->broadcasterVtbl = lbl_1_data_90 + 0x28;
        if (&thisP->holder != 0) {
            holder = thisP->holder;
            if (holder != 0) {
                fn_1_1404(holder + 0x38, -1);
                fn_1_25F44((MGTIMER **)(holder + 0x34), -1);
                fn_1_163F4((M708REG *)(holder + 4), -1);
                fn_1_11288(holder, -1);
                OpDelete(holder);
            }
        }
        fn_1_118FC(&thisP->broadcasterVtbl, 0);
        fn_1_23B6C((THREADOBJ *)thisP->thread, 0);
        GameShell_dtor(&thisP->shell, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
/* Setup hook: seeds the RNG, builds the camera, clock and objects, then the 3-split view layout. */
void fn_1_177C(M708GAME *g)
{
    u8 *holder;
    u8 *sub;

    RandSeed(OSGetTick());
    holder = g->holder;
    sub = holder + 0x38;
    fn_1_1468(sub);
    fn_1_14AC(sub);
    fn_1_14F0(sub);
    fn_1_7150(3);
}
void Game_Update(M708GAME *game)
{
    ThreadResume((THREADOBJ *)game->thread, 0);
    EngineUpdateA();
    EngineUpdateB();
}
/* 0x370 bytes: the shell (0x30), the game thread at +0x30 (ctor fn_1_23AF0), a broadcaster at +0x368, and a holder at +0x36C. */
void ObjectSetup(void)
{
    void *game = OpNew(0x370);
    GAMESHELL *shell;

    if (game != 0) {
        game = fn_1_15A0(game);
    }
    shell = game;
    GameShell_Start(shell, 1, 0x2000);
}
M708MODELREC *fn_1_2048(M708MODELREC *r, s16 del)
{
    if (r != 0) {
        if (r != 0) {
            fn_1_1A1C4((M708MODELREC *)r, -1);
        }
        if (del > 0) {
            OpDelete(r);
        }
    }
    return r;
}
/* Spawns the four player objects into bss_7C and the controller object. */
void fn_1_2600(void)
{
    s32 i;
    M708PLAYEROBJ *obj;
    M708PLAYEROBJ *volatile elem;
    M708CTLOBJ *ctl;
    M708CTLOBJ *c2;
    M708CTLOBJ *c3;
    M708PLAYEROBJ **at;

    lbl_1_bss_7C.count = 0;
    for (i = 0; i < 4; i++) {
        obj = OpNew(sizeof(M708PLAYEROBJ));
        if (obj != 0) {
            obj = fn_1_28CC(obj, i);
        }
        elem = obj;
        at = (M708PLAYEROBJ **)lbl_1_bss_7C.data + lbl_1_bss_7C.count;
        VecInsert(&lbl_1_bss_7C, (s32 *)at, 1, (s32 *)&elem);
    }
    CharEffectLayerSet(2);
    ctl = OpNew(sizeof(M708CTLOBJ));
    if (ctl != 0) {
        c2 = ctl;
        fn_1_118E0(c2);
        fn_1_1619C(&c2->obj, 1);
        c2->hubVtbl = lbl_1_data_250;
        c2->obj.vtbl = (void **)(lbl_1_data_250 + 0x10);
        fn_1_119E8(c2, 0);
        c3 = c2;
        ctl = c3;
    }
    lbl_1_bss_88 = 0;
}
/* Player object constructor for slot `slot`: char wrapper, props, mot model, score row, input hook (human or COM). */
M708PLAYEROBJ *fn_1_28CC(M708PLAYEROBJ *thisP, s32 slot)
{
    Vec v;
    M708PROPOBJ *prop;
    M708MOTMODEL *model;
    M708SBROW *row;
    M708HOOK *com;
    M708HOOK *man;
    M708HOOK *p4;
    M708PROPOBJ *p1;
    M708MOTMODEL *p2;
    M708SBROW *p3;
    M708HOOK *p5;
    M708SBROW *r2;
    M708SBROW *r3;
    M708SBROW *r4;
    f32 x;
    f32 y;
    f32 fx;
    f32 fy;

    fn_1_1D86C(thisP, slot, 1);
    fn_1_1619C(&thisP->node, 0);
    thisP->vtbl = lbl_1_data_230;
    thisP->node.vtbl = (void **)(lbl_1_data_230 + 8);
    thisP->state = *(M708PTMF *)lbl_1_data_178;
    thisP->f3C = 0;
    prop = OpNew(sizeof(M708PROPOBJ));
    if (prop != 0) {
        prop = fn_1_56A4(prop, slot);
    }
    p1 = prop;
    thisP->prop = p1;
    model = OpNew(sizeof(M708MOTMODEL));
    if (model != 0) {
        model = fn_1_0(model, slot);
    }
    p2 = model;
    thisP->model = p2;
    row = OpNew(sizeof(M708SBROW));
    if (row != 0) {
        row = fn_1_222DC(row, 3, fn_1_1D99C(thisP), 0);
    }
    p3 = row;
    thisP->row = p3;
    /* the controller: a COM hook or a pad hook */
    if ((u8)fn_1_1D9D4(thisP) != 0) {
        com = OpNew(0x14);
        if (com != 0) {
            com = fn_1_1114(com, thisP);
        }
        p4 = com;
    } else {
        man = OpNew(sizeof(M708HOOK));
        if (man != 0) {
            man = fn_1_F00(man, thisP);
        }
        p4 = man;
    }
    p5 = p4;
    thisP->hook = p5;
    thisP->f50 = 0;
    fn_1_1A5D8((M708MODELREC *)&thisP->chr.ch, (u16)(1 << slot));
    fn_1_1A5A0((M708MODELREC *)&thisP->chr.ch, 2);
    fn_1_FC24(&thisP->chr.ch, lbl_1_rodata_218, 3);
    v = lbl_1_rodata_224;
    v.y = (f32)((lbl_1_rodata_230 - fn_1_1E7E0(&thisP->chr)) / 2.0);
    fn_1_1A32C((M708MODELREC *)&thisP->chr.ch, &v);
    fn_1_FCDC(&thisP->chr.ch, 0xB00000, 0x40000001);
    if (slot >= 2) {
        r2 = thisP->row;
        fn_1_22038(&r2->box, 0xF2);
    }
    if (slot & 1) {
        x = lbl_1_rodata_240;
    } else {
        x = lbl_1_rodata_244;
    }
    fx = x;
    if (slot / 2 != 0) {
        y = lbl_1_rodata_248;
    } else {
        y = lbl_1_rodata_244;
    }
    fy = y;
    r3 = thisP->row;
    fn_1_22A30(r3, fx, fy);
    r4 = thisP->row;
    fn_1_220B8(&r4->box, slot);
    return thisP;
}
#pragma dont_inline on
void fn_1_3698(M708ACT *act, s32 d)
{
    M708PROPOBJ *o = act->seq;

    fn_1_5B60(o, d);
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_36DC(M708ACT *act)
{
    M708SHUFOBJ *g = lbl_1_bss_18;
    M708SHUFOBJ *g2 = g;
    M708PROPOBJ *cur = act->seq;
    M708PROPOBJ *s;
    M708MOTMODEL *m;

    if (fn_1_5C90(cur) == fn_1_6658(g2)) {
        act->done = 1;
    } else {
        s = act->seq;

        fn_1_5C54(s);
        m = act->mdl;
        fn_1_128(m, 0);
        {
            M708PTMF tmp = lbl_1_data_1DC;

            act->state = tmp;
        }
    }
}
#pragma dont_inline reset
#pragma cplusplus on
extern "C" M708CTRLHOLDER *fn_1_4884(M708CTRLHOLDER *self, s16 del)
{
    if (self != 0) {
        M708CTRL *c = self->ctrl;

        if (c != 0) {
            c = (M708CTRL *)((M708VObj *)c)->vdtor(1);
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset
#pragma dont_inline on
void **fn_1_4BCC(M708VEC *v, void **it)
{
    void **end;
    void **dst;
    void **src;
    void ***pd;
    u32 n;
    void **e0;

    pd = (void ***)&v->data;
    e0 = *pd + v->count;
    end = e0;
    n = (end - it) - 1;
    if (n != 0) {
        dst = it;
        for (src = it + 1; src < end;) {
            *dst = *src;
            src++;
            dst++;
        }
    }
    v->count = v->count - 1;
    return it;
}
#pragma dont_inline on
/* Loads the animation set for a random variant onto every prop object, then creates the shuffled-sprite object. */
void fn_1_5800(void)
{
    /* stack objects, highest slot first */
    M708INTVEC vec;
    s32 *volatile dl;
    s32 volatile vr;
    s32 volatile nv;
    s32 *volatile pe;
    s32 volatile cnt;
    struct {
        s16 v;
    } id1; /* model ids pass through one-member stack objects (no register is left) */
    struct {
        s16 v;
    } id2;
    struct {
        s16 v;
    } id3;
    struct {
        s16 v;
    } id4;
    M708PROPOBJ *o;
    M708INTVEC *pv;
    s32 i;
    M708MODEL2 *ma;
    M708MODEL2 *mb;
    M708SHUFOBJ *obj;
    s32 variant;
    void *file;
    M708SHUFOBJ *obj2;
    M708MODEL2 *m1;
    M708MODEL2 *m2;
    s32 *pr;
    s32 fid;
    s32 n;
    M708INTVEC *pv0;

    pv0 = &vec;
    pv = pv0;
    pv->unk0 = 0;
    pv->count = 0;
    pv->data = NULL;
    fn_1_16DE8(4, &vec);
    vr = RandMod(3);
    variant = vr;
    fid = lbl_1_rodata_270[variant];
    file = HuDataSelHeapReadNum(fid, 0x10000000, 2);
    nv = vec.count;
    n = nv;
    for (i = 0; i < n; i++) {
        pe = vec.data + i;
        pr = pe;
        o = (M708PROPOBJ *)*pr;
        ma = (M708MODEL2 *)o;
        if (ma != 0) {
            ma = (M708MODEL2 *)((u8 *)ma + 0x10);
        }
        m1 = ma;
        id1.v = (s16)(s32)m1->model;
        id2.v = id1.v;
        o->s24 = Hu3DAnimCreate(file, id2.v, lbl_1_data_2E8);
        mb = (M708MODEL2 *)o;
        if (mb != 0) {
            mb = (M708MODEL2 *)((u8 *)mb + 0x10);
        }
        m2 = mb;
        id3.v = (s16)(s32)m2->model;
        id4.v = id3.v;
        o->s26 = Hu3DAnimCreate(file, id4.v, lbl_1_data_2F5);
        Hu3DAnimAttrSet(o->s24, 1);
        Hu3DAnimAttrSet(o->s26, 1);
        o->s28 = 0;
        Hu3DAnmNoSet(o->s24, 0);
        Hu3DAnmNoSet(o->s26, 1);
    }
    obj = OpNew(sizeof(M708SHUFOBJ));
    if (obj != 0) {
        obj = fn_1_5E38(obj, variant);
    }
    obj2 = obj;
    cnt = obj2->order.count;
    lbl_1_bss_9C = cnt;
    if (vec.data != 0) {
        dl = vec.data;
        OpDelete(dl);
    }
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_5B60(M708PROPOBJ *o, s32 delta)
{
    s32 c;
    s32 v;
    s32 diff;
    s32 a;
    s32 max;
    s32 t;
    s32 sp;
    s32 t2;
    s32 m;
    s32 m2;

    max = lbl_1_bss_9C - 1;
    v = o->s2C + delta;
    if (v < 0) {
        c = 0;
    } else if (v > max) {
        c = max;
    } else {
        c = v;
    }
    o->s2C = c;
    diff = o->s2C - o->s28;
    if (diff < 0) {
        t = -diff;
    } else {
        t = diff;
    }
    a = t;
    sp = o->s30;
    if (sp > a) {
        t2 = sp;
    } else {
        t2 = a;
    }
    m = t2;
    m2 = m;
    o->s30 = m2;
    fn_1_1B470((M708MODELREC *)&o->mdl, (f32)o->s30, 1);
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_5C54(M708PROPOBJ *p)
{
    p->s2C = p->s28;
}
#pragma dont_inline reset
#pragma dont_inline on
s32 fn_1_5C90(M708PROPOBJ *p)
{
    return p->s28;
}
#pragma dont_inline on
/* Builds the shuffled-sprite object for variant `variant`: sprite, backdrop sized to it, then a random index order. */
M708SHUFOBJ *fn_1_5E38(M708SHUFOBJ *thisP, s32 volatile variant)
{
    /* stack objects, highest slot first */
    GXColor col;
    s32 i;
    s32 *volatile pp;
    GXColor col2;
    M708INTVEC *volatile ovv;
    s32 *volatile valp;
    s32 *volatile frontp;
    s32 volatile leftv;
    s32 volatile tmp;
    M708SPRQ *volatile ra1;
    M708SPRQ *volatile ra2;
    M708SPRQ *volatile ra3;
    M708SPRQ *volatile ra4;
    M708SPRQ *volatile ra;
    M708SPRQ *volatile rb;
    GXColor *volatile pcol;
    M708SPRQ *volatile rb1;
    M708SPRQ *volatile rb2;
    M708SPRQ *volatile ra5;
    s32 *volatile e90;
    s32 **volatile pd8c;
    s32 *volatile e88;
    s32 *volatile e84;
    s32 **volatile pd80;
    s32 *volatile b7c;
    s32 *volatile b78;
    s32 volatile j74;
    s32 volatile j70;
    s32 **volatile pd6c;
    s32 *volatile f68;
    s32 *volatile f64;
    s32 **volatile pd60;
    s32 *volatile e5c;
    s32 **volatile pd58;
    s32 *volatile f54;
    s32 *volatile f50;
    u32 volatile c4c;
    u32 volatile lim48;
    u32 volatile lim44;
    u32 volatile lim40;
    s32 **volatile pd3c;
    s32 *volatile d38;
    s32 *volatile d34;
    s32 **volatile pd30;
    s32 *volatile g2c;
    s32 *volatile g28;
    M708SPRQ *volatile ra6;
    s32 **volatile pd20;
    s32 *volatile h1c;
    s32 *volatile h18;
    s32 **volatile pd14;
    s32 *volatile k10;
    s32 *volatile kc;
    s32 *first;
    M708INTVEC *ov;
    s32 n;
    s32 left;
    s32 *last;
    s32 *pick;
    M708SPRQ *a;
    M708SPRQ *b;
    s32 *p;
    s32 count;
    M708SPRQ *a2;
    M708SPRQ *b2;
    u32 cnt;
    s32 **pdl;
    f32 h;

    lbl_1_bss_18 = thisP;
    fn_1_1619C(&thisP->base, 5);
    fn_1_118E0(&thisP->hubVtbl);
    thisP->base.vtbl = (void **)lbl_1_data_304;
    thisP->hubVtbl = lbl_1_data_304 + 0x10;
    thisP->recA = NULL;
    thisP->recB = NULL;
    ovv = &thisP->order;
    ov = ovv;
    ov->unk0 = 0;
    ov->count = 0;
    ov->data = NULL;
    thisP->s28 = -1;
    thisP->s2C = 0;
    thisP->s30 = -1;
    n = 0;
    a = OpNew(sizeof(M708SPRQ));
    if (a != 0) {
        a = fn_1_24168(a, lbl_1_rodata_270[variant], n++);
    }
    a2 = a;
    if (thisP->recA != a2) {
        fn_1_24544(thisP->recA, 1);
        thisP->recA = a2;
    }
    ra1 = thisP->recA;
    fn_1_247C0(ra1, lbl_1_rodata_294, lbl_1_rodata_298, lbl_1_rodata_29C, lbl_1_rodata_2A0);
    ra2 = thisP->recA;
    fn_1_2480C(ra2, lbl_1_rodata_2A4, lbl_1_rodata_2A8);
    ra3 = thisP->recA;
    fn_1_24818(ra3, lbl_1_rodata_2AC, lbl_1_rodata_2AC);
    ra4 = thisP->recA;
    fn_1_2483C(ra4, lbl_1_rodata_29C, lbl_1_rodata_29C);
    col = lbl_1_rodata_290;
    b = OpNew(sizeof(M708SPRQ));
    if (b != 0) {
        ra = thisP->recA;
        rb = thisP->recA;
        col2 = col;
        pcol = &col2;
        h = lbl_1_rodata_2B0 + fn_1_24688(ra);
        b = fn_1_2421C(b, pcol, lbl_1_rodata_2B0 + fn_1_24678(rb), h, n++);
    }
    b2 = b;
    if (thisP->recB != b2) {
        fn_1_24544(thisP->recB, 1);
        thisP->recB = b2;
    }
    rb1 = thisP->recB;
    fn_1_2480C(rb1, lbl_1_rodata_2A4, lbl_1_rodata_2A8);
    rb2 = thisP->recB;
    fn_1_2483C(rb2, lbl_1_rodata_29C, lbl_1_rodata_29C);
    ra5 = thisP->recA;
    count = fn_1_246A0(ra5);
    fn_1_6A48((M708VEC *)&thisP->order, count);
    thisP->order.count = 0;
    for (i = 0; i < count; i++) {
        pdl = &thisP->order.data;
        e90 = *pdl + thisP->order.count;
        VecInsert(&thisP->order, e90, 1, &i);
    }
    /* random_shuffle(begin, end) */
    pd8c = &thisP->order.data;
    e88 = *pd8c + thisP->order.count;
    e84 = e88;
    last = e84;
    pd80 = &thisP->order.data;
    b7c = *pd80;
    b78 = b7c;
    first = b78;
    left = last - first;
    if (left > 1) {
        last--;
        while (first < last) {
            leftv = left;
            j74 = RandMod(leftv);
            j70 = j74;
            pick = first + j70;
            tmp = *first;
            *first = *pick;
            *pick = tmp;
            first++;
            left--;
        }
    }
    /* rotate until the first entry is not one of the first five (or count) ids */
    goto test;
    do {
        pd6c = &thisP->order.data;
        f68 = *pd6c;
        f64 = f68;
        valp = f64;
        pd60 = &thisP->order.data;
        e5c = *pd60 + thisP->order.count;
        VecInsert(&thisP->order, e5c, 1, valp);
        pd58 = &thisP->order.data;
        f54 = *pd58;
        f50 = f54;
        frontp = f50;
        fn_1_4BCC((M708VEC *)&thisP->order, (void **)frontp);
    test:
        c4c = thisP->order.count;
        cnt = c4c;
        if (cnt > 5) {
            lim48 = 5;
        } else {
            lim48 = cnt;
        }
        lim44 = lim48;
        lim40 = lim44;
        pd3c = &thisP->order.data;
        d38 = *pd3c;
        d34 = d38;
    } while ((u32)*d34 < lim40);
    pd30 = &thisP->order.data;
    g2c = *pd30;
    g28 = g2c;
    ra6 = thisP->recA;
    fn_1_247B8(ra6, *g28);
    pd20 = &thisP->order.data;
    h1c = *pd20;
    h18 = h1c;
    p = h18;
    pd14 = &thisP->order.data;
    k10 = *pd14 + thisP->order.count;
    kc = k10;
    pp = kc;
    while (p != pp) {
        p++;
    }
    fn_1_119E8(&thisP->hubVtbl, 0);
    return thisP;
}
#pragma dont_inline reset
#pragma dont_inline on
s32 fn_1_6658(M708SHUFOBJ *o)
{
    u8 ok = 0;
    s32 **pd;
    s32 *e3;
    s32 r;
    s32 i;
    s32 *e;
    s32 *e2;

    if (o->s2C <= 0 && o->s28 >= 0) {
        ok = 1;
    }
    if (ok) {
        i = o->s28;
        pd = &o->order.data;
        e = *pd + i;
        e2 = e;
        e3 = e2;
        r = *e3;
    } else {
        r = -1;
    }
    return r;
}
#pragma dont_inline on
/* vector<float>::reserve(n); the elements are moved as plain words. */
void fn_1_6A48(M708VEC *v, u32 n)
{
    /* stack objects, highest slot first */
    M708VEC *volatile vv2;
    u32 volatile a14;
    u32 volatile a10;
    u32 volatile a0c;
    M708VEC *volatile vv1;
    s32 *src;
    s32 *old;
    s32 *dst;
    void **pd2;
    s32 *nbuf;
    M708VEC *vc;
    void **pd1;
    void **pd3;
    M708VEC *vc2;
    s32 *nb2;
    s32 *end;
    s32 *nb;
    M708VEC *v2;

    vc = v;
    if (n > (u32)vc->unk0) {
        v2 = v;
        (void)v2; // MATCH HACK
        a14 = 0x3FFFFFFF;
        a10 = a14;
        a0c = a10;
        if (n > a0c) {
            fprintf(&__files[2], lbl_1_data_36F);
            fn_800F6464();
        }
        pd1 = &v->data;
        old = *pd1;
        pd2 = &v->data;
        vv1 = v;
        vv2 = vv1;
        nbuf = OpNew(n * 4);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_355);
            fn_800F6464();
        }
        nb2 = nbuf;
        *pd2 = nb2;
        if (old != 0) {
            pd3 = &v->data;
            nb = *pd3;
            end = old + v->count;
            dst = nb;
            for (src = old; src < end;) {
                *dst = *src;
                src++;
                dst++;
            }
            OpDelete(old);
        }
        vc2 = v;
        vc2->unk0 = n;
    }
}
#pragma dont_inline reset
#pragma dont_inline off
HU3D_CAMERA *fn_1_6C70(u16 mask)
{
    s32 i;
    HU3D_CAMERA *c;

    c = Hu3DCamera;
    for (i = 0; i < 16; i++, c++) {
        if (mask & (1u << i)) {
            return c;
        }
    }
    return Hu3DCamera;
}
M708SNDVIEW *fn_1_6CD4(u16 mask)
{
    s32 i;
    M708SNDVIEW *v;

    v = lbl_1_data_390;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_390;
}
#pragma dont_inline on
s32 fn_1_7070(s32 se)
{
    return HuAudFXPlay(se);
}
#pragma dont_inline reset
void fn_1_70C0(s32 lo, s32 hi, f32 far, f32 near)
{
    M708RANGE *r = &lbl_1_data_450;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}
void fn_1_70F0(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M708SNDVIEW *v;
    s32 i;

    v = lbl_1_data_390;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}
#pragma dont_inline off
#define VIEW_SET(v, i, mask, lo_, hi_, asp) \
    v = lbl_1_data_390; \
    for (i = 0; i < 16; i++, v++) { \
        if ((mask) & (1u << i)) { \
            v->lo = (lo_); \
            v->hi = (hi_); \
            v->aspect = (asp); \
        } \
    }
#pragma dont_inline off
#define VIEW_SET(v, i, mask, lo_, hi_, asp) \
    v = lbl_1_data_390; \
    for (i = 0; i < 16; i++, v++) { \
        if ((mask) & (1u << i)) { \
            v->lo = (lo_); \
            v->hi = (hi_); \
            v->aspect = (asp); \
        } \
    }
#pragma dont_inline off
#define VIEW_SET(v, i, mask, lo_, hi_, asp) \
    v = lbl_1_data_390; \
    for (i = 0; i < 16; i++, v++) { \
        if ((mask) & (1u << i)) { \
            v->lo = (lo_); \
            v->hi = (hi_); \
            v->aspect = (asp); \
        } \
    }
/* View layouts by player count / split mode. */
void fn_1_7150(s32 layout)
{
    M708SNDVIEW *v0, *v1, *v2, *v3, *v4, *v5, *v6, *v7, *v8, *v9, *v10;
    s32 i0, i1, i2, i3, i4, i5, i6, i7, i8, i9, i10;

    switch (layout) {
        case 0:
            VIEW_SET(v0, i0, 1, 0x30, 0x50, lbl_1_rodata_2F0)
            break;
        case 1:
            VIEW_SET(v1, i1, 3, 0x30, 0x50, lbl_1_rodata_2F4)
            break;
        case 2:
            VIEW_SET(v2, i2, 1, 0x30, 0x40, lbl_1_rodata_2F8)
            VIEW_SET(v3, i3, 2, 0x40, 0x50, lbl_1_rodata_2F8)
            break;
        case 3:
            VIEW_SET(v4, i4, 5, 0x30, 0x40, lbl_1_rodata_2F0)
            VIEW_SET(v5, i5, 0xA, 0x40, 0x50, lbl_1_rodata_2F0)
            break;
        case 4:
            VIEW_SET(v6, i6, 1, 0x30, 0x38, lbl_1_rodata_2FC)
            VIEW_SET(v7, i7, 2, 0x38, 0x40, lbl_1_rodata_2FC)
            VIEW_SET(v8, i8, 4, 0x40, 0x48, lbl_1_rodata_2FC)
            VIEW_SET(v9, i9, 8, 0x48, 0x50, lbl_1_rodata_2FC)
            break;
    }
}
#pragma dont_inline reset
s32 fn_1_9808(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}
/* Remembers each camera's fov, then blanks and kills the cameras of mask. */
void fn_1_9840(u16 mask)
{
    u16 bit = 1;
    s32 i;
    f32 fov;
    f32 near;
    f32 far;

    for (i = 0; i < 16;) {
        if ((mask & bit) != 0) {
            Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
            if (fov > 0.0f) {
                lbl_1_data_46C[i] = fov;
            }
        }
        i++;
        bit <<= 1;
    }
    Hu3DCameraViewportSet(mask, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(mask, 0, 0, 0, 0);
    Hu3DCameraKill(mask);
}

/* Restores the saved fov of the cameras of mask (when they have none) and sets their aspect. */
void fn_1_9964(u16 mask, f32 aspect)
{
    u16 bit = 1;
    s32 i;
    f32 fov;
    f32 near;
    f32 far;

    for (i = 0; i < 16;) {
        if ((mask & bit) != 0) {
            Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
            if (fov <= 0.0f) {
                fov = lbl_1_data_46C[i];
            }
            Hu3DCameraPerspectiveSet(bit, fov, near, far, aspect);
        }
        i++;
        bit <<= 1;
    }
}

/* Fits a 4:3 box: if the span a..b is too narrow for the height, widens it (returns the stored aspect). */
f32 fn_1_9A30(f32 y0, f32 y1, f32 *a, f32 *b)
{
    f32 h = y1 - y0;
    f32 w = *b - *a;

    if (480.0f * h > 640.0f * w) {
        w = (480.0f * h) / 640.0f - w;
        *a = *a - w / 2;
        *b = *b + w / 2;
        return lbl_1_data_468;
    }
    return fn_1_A630(h, w);
}

/* Moves the span a..b inside m..(total - m): pushes it back by the largest overshoot at either end. */
void fn_1_9B44(f32 *a, f32 *b, f32 total, f32 m)
{
    f32 lo = *a;
    f32 hi = *b;
    f32 margin = m;
    f32 limit = total - m;
    f32 under = (lo < margin) ? (margin - lo) : 0.0f;
    f32 over = (hi > limit) ? (hi - limit) : 0.0f;
    f32 shift = (under > over) ? under : over;
    lo = ((lo < margin) ? margin : ((lo > limit) ? limit : lo)) - shift;
    hi = shift + ((hi < margin) ? margin : ((hi > limit) ? limit : hi));
    *a = lo;
    *b = hi;
}

/* Sets viewport and scissor of the cameras in mask to the box x0..x1, y0..y1 (640x480 screen).
 * An empty or off-screen box hides the cameras instead. Flags data_460 / bss_A0 select the margin fit
 * and the 4:3 aspect fit. */
void fn_1_9CE0(u16 mask, s32 x0, s32 x1, s32 y0, s32 y1)
{
    f32 wf;
    f32 hf;
    f32 aspect;
    f32 x0f;
    f32 x1f;
    f32 y0f;
    f32 y1f;

    if (x1 <= x0 || y1 <= y0 || x1 <= 0 || y1 <= 0 || x0 >= 640 || y0 >= 480) {
        fn_1_9840(mask);
        return;
    }
    if (x0 < 0) {
        x0 = 0;
    }
    if (y0 < 0) {
        y0 = 0;
    }
    if (x1 > 640) {
        x1 = 640;
    }
    if (y1 > 480) {
        y1 = 480;
    }
    wf = x1 - x0;
    hf = y1 - y0;
    x0f = x0;
    x1f = x1;
    y0f = y0;
    y1f = y1;
    aspect = lbl_1_data_468;
    if ((lbl_1_data_460 & mask) != 0) {
        fn_1_9B44(&x0f, &x1f, 640.0f, 17.777779f);
        fn_1_9B44(&y0f, &y1f, 480.0f, 40.0f);
    }
    if ((lbl_1_bss_A0 & mask) != 0) {
        aspect = fn_1_9A30(x0f, x1f, &y0f, &y1f);
    }
    Hu3DCameraViewportSet(mask, x0f, y0f, x1f - x0f, y1f - y0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(mask, x0, y0, (u32)wf, (u32)hf);
    fn_1_9964(mask, aspect);
}
#pragma dont_inline on
void fn_1_A464(s32 mode)
{
    fn_1_A734(2);
    switch (mode) {
    case 0:
        fn_1_A564(1);
        fn_1_A620(2.057143f);
        fn_1_A5DC(1);
        fn_1_A5FC(2);
        break;
    case 1:
        fn_1_A564(1);
        fn_1_A620(0.6333333f);
        fn_1_A5DC(1);
        fn_1_A5FC(2);
        break;
    case 2:
        fn_1_A564(1);
        fn_1_A620(1.0857143f);
        fn_1_A5DC(1);
        fn_1_A5FC(14);
        break;
    case 3:
        fn_1_A564(0);
        fn_1_A620(0.3f);
        fn_1_A5DC(1);
        fn_1_A5FC(14);
        break;
    }
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_A564(s32 on)
{
    s32 v;

    if (on != 0) {
        v = 0xFFFF;
    } else {
        v = 0;
    }
    lbl_1_data_460 = v;
}
#pragma dont_inline reset
void fn_1_A5A0(s32 on)
{
    s32 v;

    if (on != 0) {
        v = 0xFFFF;
    } else {
        v = 0;
    }
    lbl_1_bss_A0 = v;
}
#pragma dont_inline on
void fn_1_A5DC(u16 mask)
{
    lbl_1_bss_A0 |= mask;
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_A5FC(u16 mask)
{
    lbl_1_bss_A0 &= ~mask;
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_A620(f32 v)
{
    lbl_1_data_468 = v;
}
#pragma dont_inline reset
#pragma dont_inline on
f32 fn_1_A630(f32 h, f32 w)
{
    return (276480.0f * h) / (307200.0f * w);
}
#pragma dont_inline reset
/* Calls fn_1_9CE0 for every cell of the (nx+1) x (ny+1) grid cut by the xs / ys split lines. */
void fn_1_A658(s32 *xs, s32 *ys, s32 nx, s32 ny)
{
    u16 mask = 1;
    s32 n = 0;
    s32 i;
    s32 j;

    for (j = 0; j < ny; j++) {
        for (i = 0; i < nx; i++) {
            s32 x0 = xs[i * 2];
            s32 x1 = xs[i * 2 + 1];
            s32 y0 = ys[j * 2];
            s32 y1 = ys[j * 2 + 1];

            fn_1_9CE0(mask, x0, x1, y0, y1);
            if (++n >= 16) {
                return;
            }
            mask <<= 1;
        }
    }
}
#pragma dont_inline on
void fn_1_A734(s32 v)
{
    lbl_1_data_464 = v;
}
#pragma dont_inline reset
#pragma dont_inline on
s32 fn_1_A744(void)
{
    return lbl_1_data_464;
}
#pragma dont_inline reset
void fn_1_A754(s32 x)
{
    ZEROV zero = { 0 };

    fn_1_A8A4(&x, &zero.v, 1, 0);
}
void fn_1_A798(s32 y)
{
    ZEROV zero = { 0 };

    fn_1_A8A4(&zero.v, &y, 0, 1);
}
#pragma dont_inline on
void fn_1_A7DC(s32 w, s32 h)
{
    fn_1_A8A4(&w, &h, 1, 1);
}
#pragma dont_inline reset
void fn_1_A814(s32 *xs, s32 nx)
{
    ZEROV zero = { 0 };

    fn_1_A8A4(xs, &zero.v, nx, 0);
}
void fn_1_A85C(s32 *ys, s32 ny)
{
    ZEROV zero = { 0 };

    fn_1_A8A4(&zero.v, ys, 0, ny);
}
#pragma dont_inline on
#pragma dont_inline on
void fn_1_A8A4(s32 *xs, s32 *ys, s32 nx, s32 ny)
{
    s32 xe[32];
    s32 ye[32];
    s32 i;
    s32 *px;
    s32 *py;
    s32 j;
    s32 k;
    s32 half;
    u16 bit;
    s32 rest;
    s32 cnt;

    half = lbl_1_data_464 / 2;
    rest = lbl_1_data_464 - half;
    px = xe;
    py = ye;

    *px++ = 0;
    for (i = 0; i < nx; i++) {
        *px++ = xs[i] - half;
        *px++ = rest + xs[i];
    }
    *px = 640;

    *py++ = 0;
    for (i = 0; i < ny; i++) {
        *py++ = ys[i] - half;
        *py++ = rest + ys[i];
    }
    *py = 480;

    bit = 1;
    cnt = 0;
    for (j = 0; j < ny + 1; j++) {
        for (k = 0; k < nx + 1; k++) {
            s32 y1, y0, x1, x0;
            x0 = xe[k * 2];
            x1 = xe[k * 2 + 1];
            y0 = ye[j * 2];
            y1 = ye[j * 2 + 1];

            fn_1_9CE0(bit, x0, x1, y0, y1);
            if (++cnt >= 16) {
                return;
            }
            bit <<= 1;
        }
    }
}
#pragma dont_inline off
static SPRNODE *SprParentOf(SPRNODE *n)
{
    return (SPRNODE *)(n->parent & ~1);
}
#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))
static u8 SprIsRed(SPRNODE *n)
{
    return (n->parent & 1) != 0;
}

/* Red-black insert fixup. */
void fn_1_B9C4(SPRNODE *x, SPRNODE *root)
{
    /* stack objects, highest slot first */
    u32 *volatile qB8;
    u32 *volatile qB4;
    SPRNODE *volatile pB0;
    u32 *volatile qAC;
    u32 *volatile qA8;
    SPRNODE *volatile vA4;
    SPRNODE *volatile vA0;
    SPRNODE *volatile v9C;
    SPRNODE *volatile v98;
    SPRNODE *volatile v94;
    SPRNODE *volatile v90;
    SPRNODE *volatile v8C;
    SPRNODE *volatile v88;
    SPRNODE *volatile v84;
    SPRNODE *volatile v80;
    SPRNODE *volatile v7C;
    SPRNODE *volatile v78;
    SPRNODE *volatile v74;
    SPRNODE *volatile v70;
    SPRNODE *volatile v6C;
    SPRNODE *volatile v68;
    SPRNODE *volatile v64;
    SPRNODE *volatile v60;
    SPRNODE *volatile v5C;
    SPRNODE *volatile v58;
    SPRNODE *volatile v54;
    SPRNODE *volatile v50;
    SPRNODE *volatile v4C;
    SPRNODE *volatile v48;
    SPRNODE *volatile v44;
    SPRNODE *volatile v40;
    SPRNODE *volatile v3C;
    SPRNODE *volatile v38;
    SPRNODE *volatile v34;
    SPRNODE *volatile v30;
    SPRNODE *volatile v2C;
    SPRNODE *volatile v28;
    SPRNODE *volatile v24;
    SPRNODE *volatile v20;
    SPRNODE *volatile v1C;
    SPRNODE *volatile v18;
    SPRNODE *volatile v14;
    u8 volatile b12;
    u8 volatile b11;
    u8 volatile b10;
    u8 volatile bF;
    u8 volatile bE;
    u8 volatile bD;
    u8 volatile bC;
    SPRNODE *u;
    SPRNODE *u2;
    SPRNODE *t1;
    SPRNODE *t2;
    SPRNODE *t3;
    SPRNODE *t4;
    SPRNODE *t5;
    SPRNODE *t6;
    SPRNODE *r;
    u32 *q1;
    u32 *q2;
    u32 *q3;
    u32 *q4;
    u32 *q5;

    x->parent |= 1;
    goto test;
body:
    vA4 = SPR_PARR(x);
    q1 = &vA4->parent;
    vA0 = (SPRNODE *)(*q1 & ~1);
    v9C = vA0;
    v98 = SPR_PARR(x);
    if (v98 == v9C->left) {
        v94 = SPR_PARR(x);
        q2 = &v94->parent;
        v90 = (SPRNODE *)(*q2 & ~1);
        v8C = v90;
        u = v8C->right;
        if (u != 0) {
            b12 = (u8)((u->parent & 1) != 0);
            b11 = (u8)(b12 & 0xFF);
            if (b11 == 1) {
                v88 = SPR_PARR(x);
                t1 = v88;
                t1->parent &= ~1;
                u->parent &= ~1;
                v84 = SPR_PARR(x);
                q3 = &v84->parent;
                v80 = (SPRNODE *)(*q3 & ~1);
                v7C = v80;
                x = v7C;
                x->parent |= 1;
                goto test;
            }
        }
        v78 = SPR_PARR(x);
        if (x == v78->right) {
            v74 = SPR_PARR(x);
            x = v74;
            fn_1_BECC(x, &root);
        }
        v70 = SPR_PARR(x);
        t2 = v70;
        t2->parent &= ~1;
        v6C = SPR_PARR(x);
        qAC = &v6C->parent;
        v68 = (SPRNODE *)(*qAC & ~1);
        v64 = v68;
        t3 = v64;
        t3->parent |= 1;
        v60 = SPR_PARR(x);
        q4 = &v60->parent;
        v5C = (SPRNODE *)(*q4 & ~1);
        v58 = v5C;
        fn_1_BE04(v58, &root);
    } else {
        v54 = SPR_PARR(x);
        q5 = &v54->parent;
        v50 = (SPRNODE *)(*q5 & ~1);
        v4C = v50;
        u2 = v4C->left;
        if (u2 != 0) {
            b10 = (u8)((u2->parent & 1) != 0);
            bF = (u8)(b10 & 0xFF);
            if (bF == 1) {
                v48 = SPR_PARR(x);
                t4 = v48;
                t4->parent &= ~1;
                u2->parent &= ~1;
                v44 = SPR_PARR(x);
                qB8 = &v44->parent;
                v40 = (SPRNODE *)(*qB8 & ~1);
                v3C = v40;
                x = v3C;
                x->parent |= 1;
                goto test;
            }
        }
        v38 = SPR_PARR(x);
        if (x == v38->left) {
            v34 = SPR_PARR(x);
            x = v34;
            fn_1_BE04(x, &root);
        }
        v30 = SPR_PARR(x);
        t5 = v30;
        t5->parent &= ~1;
        v2C = SPR_PARR(x);
        qA8 = &v2C->parent;
        v28 = (SPRNODE *)(*qA8 & ~1);
        v24 = v28;
        t6 = v24;
        t6->parent |= 1;
        v20 = SPR_PARR(x);
        qB4 = &v20->parent;
        v1C = (SPRNODE *)(*qB4 & ~1);
        v18 = v1C;
        fn_1_BECC(v18, &root);
    }
test:
    if (x != root) {
        v14 = SPR_PARR(x);
        pB0 = v14;
        bE = (u8)((pB0->parent & 1) != 0);
        bD = (u8)(bE & 0xFF);
        bC = bD;
        if (bC == 1) {
            goto body;
        }
    }
    r = root;
    r->parent &= ~1;
}

#pragma dont_inline off
/* Right rotation: the left child moves up. */
void fn_1_BE04(SPRNODE *x, SPRNODE **root)
{
    SPRNODE *y = x->left;

    if (*root == x) {
        *root = y;
    }
    x->left = y->right;
    if (y->right != 0) {
        u32 *pf = &y->right->parent;

        *pf = (u32)x | (*pf & 1);
    }
    y->parent = (x->parent & ~1) | (y->parent & 1);
    {
        SPRNODE *p1 = SPR_PARR(x);

        if (x == p1->left) {
            SPRNODE *p2 = SPR_PARR(x);

            p2->left = y;
        } else {
            SPRNODE *p3 = SPR_PARR(x);

            p3->right = y;
        }
    }
    y->right = x;
    x->parent = (u32)y | (x->parent & 1);
}
/* Left rotation: the right child moves up. */
void fn_1_BECC(SPRNODE *x, SPRNODE **root)
{
    SPRNODE *y = x->right;

    if (*root == x) {
        *root = y;
    }
    x->right = y->left;
    if (y->left != 0) {
        u32 *pf = &y->left->parent;

        *pf = (u32)x | (*pf & 1);
    }
    y->parent = (x->parent & ~1) | (y->parent & 1);
    {
        SPRNODE *p1 = SPR_PARR(x);

        if (x == p1->left) {
            SPRNODE *p2 = SPR_PARR(x);

            p2->left = y;
        } else {
            SPRNODE *p3 = SPR_PARR(x);

            p3->right = y;
        }
    }
    y->left = x;
    x->parent = (u32)y | (x->parent & 1);
}
#pragma dont_inline on
#pragma dont_inline on
#pragma dont_inline reset
SPRCACHE *fn_1_BF94(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        lbl_1_bss_A8 = NULL;
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on
void fn_1_C0A8(void)
{
    if (lbl_1_bss_B0 == 0) {
        s32 size = lbl_1_rodata_190;
        void *mem;

        switch (lbl_1_rodata_3A0) {
            case 0:
                mem = HuMemDirectMallocNum(HEAP_SYSTEM, size, 0x10000000);
                break;
            case 1:
            default:
                mem = HuMemDirectMallocNum(HEAP_DATA, size, 0x10000000);
                break;
        }
        {
            void *m2;
            void *m1 = mem;

            m2 = m1;

            lbl_1_bss_B0 = fn_1_C5A0(m2, size);
        }
    }
}
#pragma dont_inline reset
typedef struct M708CleanNode_s {
    /* 0x0 */ struct M708CleanNode_s *next;
    /* 0x4 */ void (*dtor)(void *obj, s32 del);
    /* 0x8 */ void *obj;
} M708CLEANNODE;
/* .dtors entry: runs the registered destructors, newest first. */
void fn_1_C19C(void)
{
    M708CLEANNODE *n;

    while ((n = (M708CLEANNODE *)lbl_1_bss_B8) != 0) {
        lbl_1_bss_B8 = (void **)n->next;
        n->dtor(n->obj, -1);
    }
}
#pragma dont_inline on
/* __ptmf_test from the MW C++ runtime: nonzero when the delegate is set. */
asm u8 fn_1_C1FC(M708DELEGATE *m)
{
    nofralloc
    lwz r5, 0x0(r3)
    lwz r6, 0x4(r3)
    lwz r7, 0x8(r3)
    li r3, 1
    cmpwi r5, 0
    cmpwi cr6, r6, 0
    cmpwi cr7, r7, 0
    bnelr
    bnelr cr6
    bnelr cr7
    li r3, 0
    blr
}
#pragma dont_inline reset
#pragma dont_inline on
/* __ptmf_cmpr from the MW C++ runtime: 0 when both delegates are equal. */
asm s32 fn_1_C22C(M708DELEGATE *a, M708DELEGATE *b)
{
    nofralloc
    lwz r5, 0x0(r3)
    lwz r6, 0x0(r4)
    lwz r7, 0x4(r3)
    lwz r8, 0x4(r4)
    lwz r9, 0x8(r3)
    lwz r10, 0x8(r4)
    li r3, 1
    cmpw r5, r6
    cmpw cr6, r7, r8
    cmpw cr7, r9, r10
    bnelr
    bnelr cr6
    bnelr cr7
    li r3, 0
    blr
}
#pragma dont_inline reset
asm void fn_1_C268(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r3, r3, r0
    blt lbl_F060
    lwzx r12, r3, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r3, r3, r0
lbl_F060:
    mtctr r12
    bctr
}
asm void fn_1_C29C(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r4, r4, r0
    blt lbl_F094
    lwzx r12, r4, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r4, r4, r0
lbl_F094:
    mtctr r12
    bctr
}
#pragma dont_inline on
asm void __ptmf_scall(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r3, r3, r0
    cmpwi r11, 0
    blt lbl_F0BC
    lwzx r12, r3, r12
    lwzx r12, r12, r11
lbl_F0BC:
    mtctr r12
    bctr
}
#pragma dont_inline reset
asm void fn_1_C2F8(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r4, r4, r0
    cmpwi r11, 0
    blt lbl_F0E4
    lwzx r12, r4, r12
    lwzx r12, r12, r11
lbl_F0E4:
    mtctr r12
    bctr
}
#pragma dont_inline on
M708DELEGATE *fn_1_C320(s32 adj, M708DELEGATE *src, M708DELEGATE *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}
#pragma dont_inline reset
void *OpNew(u32 size)
{
    void *p;

    if (lbl_1_bss_B0 == 0) {
        fn_1_C0A8();
    }
    p = fn_1_C790(lbl_1_bss_B0, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_4E8, lbl_1_data_4F4, 0x20);
    return p;
}
void *fn_1_C3C4(u32 size)
{
    void *p;

    if (lbl_1_bss_B0 == 0) {
        fn_1_C0A8();
    }
    p = fn_1_C790(lbl_1_bss_B0, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_4E8, lbl_1_data_4F4, 0x20);
    return p;
}
#pragma dont_inline on
void OpDelete(void *ptr)
{
    lbl_1_bss_B0 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_4FC, lbl_1_data_4F4, 0x26);
    fn_1_C5F0(lbl_1_bss_B0, ptr);
}
#pragma dont_inline on
void fn_1_C4A8(void *ptr)
{
    lbl_1_bss_B0 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_4FC, lbl_1_data_4F4, 0x26);
    fn_1_C5F0(lbl_1_bss_B0, ptr);
}
#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline on
void *fn_1_C50C(OPHEAP *h, HEAPBLK *blk, s32 size)
{
    s32 rem;
    HEAPBLK *nb;

    if (blk == 0) {
        return NULL;
    }
    rem = blk->size - size;
    if (rem < 0x20) {
        blk->size = -blk->size;
        return (u8 *)blk + 0x20;
    }
    nb = (HEAPBLK *)((u8 *)blk + size);
    nb->prev = blk->prev;
    nb->next = blk;
    blk->prev->next = nb;
    blk->prev = nb;
    blk->size = -size;
    nb->size = rem;
    nb->nextFree = h->freeHead;
    h->freeHead = nb;
    h->count++;
    return (u8 *)blk + 0x20;
}
#pragma dont_inline reset
#pragma dont_inline on
OPHEAP *fn_1_C5A0(void *mem, s32 size)
{
    OPHEAP *h = mem;

    size -= 0xC;
    fn_1_C718(h, (u8 *)h + 0xC, size);
    return h;
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_C5F0(OPHEAP *h, void *p)
{
    HEAPBLK *b0;
    HEAPBLK *blk;
    HEAPBLK *prev;
    HEAPBLK *next;

    if (p == 0) {
        return;
    }
    b0 = (HEAPBLK *)((u8 *)p - 0x20);
    blk = b0;
    blk->size = -blk->size;
    blk->nextFree = h->freeHead;
    h->freeHead = blk;
    prev = blk->prev;
    if (prev->size > 0 && prev > blk) {
        blk->size += prev->size;
        blk->prev = prev->prev;
        prev->prev->next = blk;
        fn_1_C6D4(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_C6D4(h, blk);
    }
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_C6D4(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_C718(OPHEAP *h, void *base0, s32 size)
{
    void *volatile base = base0;
    HEAPBLK *volatile blk = (HEAPBLK *)(((u32)base + 0x1F) & ~0x1F);

    size -= (u32)blk - (u32)base;
    size &= ~0x1F;
    h->freeHead = blk;
    h->count = 1;
    h->last = blk;
    blk->prev = blk;
    blk->next = blk;
    blk->size = size;
    blk->nextFree = NULL;
}
#pragma dont_inline reset
#pragma dont_inline on
void *fn_1_C790(OPHEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_C50C(h, fn_1_C7F8(h, n), n);
}
#pragma dont_inline reset
#pragma dont_inline on
HEAPBLK *fn_1_C7F8(OPHEAP *h, s32 size)
{
    HEAPBLK **link = &h->freeHead;

    while (*link != 0) {
        HEAPBLK *b = *link;

        if ((u32)b->size >= (u32)size) {
            *link = b->nextFree;
            return b;
        }
        link = &b->nextFree;
    }
    return NULL;
}
#pragma dont_inline reset
void fn_1_C850(M708LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_CC34(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}
#pragma dont_inline off
void fn_1_C914(M708LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_CC34(look, &x, &y, &z);
    pitch = 0.017453292f * pitch;
    xx = z.x * z.x;
    zz = z.z * z.z;
    pitch = pitch - atan2(-z.y, sqrt(xx + zz));
    PSMTXRotAxisRad(m, &x, pitch);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}
#pragma dont_inline reset
void fn_1_CB6C(M708LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}
void fn_1_CBD8(M708LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_CC34(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}
#pragma dont_inline on
void fn_1_CC34(M708LOOK *look, Vec *x, Vec *y, Vec *z)
{
    Mtx m;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    x->x = m[0][0];
    x->y = m[0][1];
    x->z = m[0][2];
    y->x = m[1][0];
    y->y = m[1][1];
    y->z = m[1][2];
    z->x = m[2][0];
    z->y = m[2][1];
    z->z = m[2][2];
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_CCDC(M708LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}
#pragma dont_inline reset
void fn_1_CD30(M708LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_CD98(look, &d);
}
#pragma dont_inline on
void fn_1_CD98(M708LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}
#pragma dont_inline on
void fn_1_CDEC(void *p)
{
#define LK ((M708LOOK *)p)
    LK->up.x = lbl_1_rodata_438;
    LK->up.y = lbl_1_rodata_43C;
    LK->up.z = lbl_1_rodata_438;
    LK->pos.x = lbl_1_rodata_438;
    LK->pos.y = lbl_1_rodata_438;
    LK->pos.z = lbl_1_rodata_440;
    LK->target.x = lbl_1_rodata_438;
    LK->target.y = lbl_1_rodata_438;
    LK->target.z = lbl_1_rodata_438;
#undef LK
}
#pragma dont_inline reset
#pragma dont_inline reset
void fn_1_CE80(M708LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}
void fn_1_CEEC(M708LOOK *look, Vec *a, Vec *b, f32 t)
{
    Vec q;
    Vec p;
    Vec d;

    PSVECScale(a, &q, 1.0f - t);
    PSVECScale(b, &p, t);
    PSVECAdd(&q, &p, &p);
    PSVECSubtract(&p, &look->pos, &d);
    look->pos.x = p.x;
    look->pos.y = p.y;
    look->pos.z = p.z;
    PSVECAdd(&look->target, &d, &look->target);
}
#pragma dont_inline on
void fn_1_CFA4(M708LOOK *e, u16 bit)
{
    Hu3DCameraPosSetV(bit, &e->pos, &e->up, &e->target);
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_CFE4(M708LOOK *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->pos, &e->up, &e->target);
}
#pragma dont_inline reset
void fn_1_D024(M708LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}
/* Runs the camera solver over a list of targets; returns its result. */
f32 fn_1_D05C(M708LOOK *look, void *b, M708VEC *list)
{
    M708SOLVE s;
    M708SOLVE *sp = &s;
    M708VEC *va = &sp->a;
    M708VEC *va2 = va;
    M708VEC *vb;
    M708VEC *vb2;
    f32 res;

    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_D570(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        OpDelete(d);
    }
    fn_1_EB7C(&s.a, 0);
    return res;
}
#pragma dont_inline on
M708SOLVE *fn_1_D128(M708SOLVE *s, s16 del)
{
    if (s != 0) {
        if (&s->b != 0) {
            if (&s->b != 0) {
                if (&s->b != 0) {
                    void *const *p = &s->b.data;

                    if (*p != 0) {
                        void **q = &s->b.data;
                        void *d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        if (&s->a != 0) {
            if (&s->a != 0) {
                fn_1_EB7C(&s->a, 0);
            }
        }
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}
M708INTVEC *fn_1_D1F4(M708INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    OpDelete(d);
                }
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
M708INTVEC *fn_1_D288(M708INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                OpDelete(d);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
f32 fn_1_D314(M708LOOK *look, void *b, void *target)
{
    M708SOLVE s;
    M708VEC list;
    M708VEC *lp = &list;
    M708VEC *lp2;
    M708SOLVE *sp;
    M708VEC *va;
    M708VEC *va2;
    M708VEC *vb;
    M708VEC *vb2;
    void *d2;
    void *d;
    f32 ret;
    f32 res2;
    f32 res;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_4AD4(lp2, 1, (s32 *)&target);
    sp = &s;
    va = &sp->a;
    va2 = va;
    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_D570(&s, look, b, &list);
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;
        OpDelete(d);
    }
    fn_1_EB7C(&s.a, 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;
        OpDelete(d2);
    }
    return ret;
}
M708INTVEC *fn_1_D4E4(M708INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                OpDelete(d);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
void fn_1_D570(M708SOLVE *s, M708LOOK *look, void *b, M708VEC *arr)
{
    if (fn_1_D600(s, look, arr) > 0) {
        fn_1_D7C8(s, b);
        fn_1_D968(s);
        fn_1_DC40(s);
        fn_1_DD14(s, b);
        fn_1_E024(s, look);
    }
}
s32 fn_1_D600(M708SOLVE *s, M708LOOK *look, M708VEC *arr)
{
    f32 r;
    M708SPHERE **volatile ptmp;
    Vec *volatile dstA;
    f32 *volatile dstB;
    s32 volatile ccount;
    void *volatile dstv;
    void *volatile srcv;
    void *volatile dstw;
    void *volatile srcw;
    s32 n;
    s32 cnt;
    s32 i;
    M708SPHERE *sp;
    M708SPHERE ***pd;
    M708SPHERE **pp;
    Vec **pa;
    f32 **pb;
    Vec **pa1;
    Vec **pa2;
    Vec **pa3;
    Vec **pa4;
    f32 rr;

    n = arr->count;
    cnt = n;
    if (cnt <= 0) {
        return 0;
    }
    C_MTXLookAt(s->mtx, &look->pos, &look->up, &look->target);
    fn_1_EB20(&s->a);
    s->b.count = 0;
    fn_1_E8FC(&s->a, cnt);
    fn_1_6A48(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M708SPHERE ***)&arr->data;
        ptmp = (M708SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_484) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_E308(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        VecInsert((M708INTVEC *)&s->b, (s32 *)dstB, 1, (s32 *)&r);
    }
    ccount = s->a.count;
    cnt = ccount;
    if (cnt <= 0) {
        return 0;
    }
    if (cnt > 1) {
        pa1 = (Vec **)&s->a.data;
        dstv = *pa1;
        pa2 = (Vec **)&s->a.data;
        srcv = *pa2;
        PSMTXMultVecArraySR(s->mtx, srcv, dstv, cnt);
    } else {
        pa3 = (Vec **)&s->a.data;
        dstw = *pa3;
        pa4 = (Vec **)&s->a.data;
        srcw = *pa4;
        PSMTXMultVecSR(s->mtx, srcw, dstw);
    }
    return cnt;
}
#pragma dont_inline off
static f32 M708_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}
static f32 M708_Min2(f32 a, f32 b)
{
    return M708_Min1(a, b);
}
static f32 M708_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}
static f32 M708_Max2(f32 a, f32 b)
{
    return M708_Max1(a, b);
}
void fn_1_D7C8(M708SOLVE *s, M708VPORT *vp)
{
    s32 cnt;
    s32 n;
    f32 *t1;
    f32 *t2;
    f32 **pb;
    f32 *radii;
    Vec **pa;
    Vec *pts;
    s32 i;
    f32 **pb2;
    f32 *rp;
    Vec **pa2;
    Vec *vq;

    n = s->a.count;
    cnt = n;
    pb = (f32 **)&s->b.data;
    t1 = *pb;
    radii = t1;
    pa = (Vec **)&s->a.data;
    pts = *pa;
    s->zmin = pts[0].z - radii[0];
    for (i = 1; i < cnt; i++) {
        pb2 = (f32 **)&s->b.data;
        t2 = *pb2 + i;
        rp = t2;
        pa2 = (Vec **)&s->a.data;
        vq = *pa2 + i;
        s->zmin = M708_Min1(s->zmin, vq->z - *rp);
    }
    s->aspect = vp->w / vp->h;
    s->tanHalf = (f32)tan(vp->fov * lbl_1_rodata_488);
    s->halfW = s->aspect * (s->tanHalf * ((vp->w - (vp->mLeft + vp->mRight)) / vp->w));
    s->halfH = s->tanHalf * ((vp->h - (vp->mTop + vp->mBottom)) / vp->h);
}
/* vector::begin(). */
static void **M708_VecBegin(M708VEC *v)
{
    return (void **)&v->data;
}
/* The reference returned by vector<f32>::operator[] when it is used inside an expression. */
static f32 *M708_F32Ref(f32 *p)
{
    return p;
}
void fn_1_D968(M708SOLVE *s)
{
    volatile s32 cnt;
    volatile s32 cnt0;
    Vec *volatile pv;
    f32 *volatile qv;
    f32 *volatile qv2;
    Vec *p;
    s32 i;
    void **pd0;
    Vec *d0;
    void **pd1;
    Vec *d1;
    void **pd2;
    Vec *d2;
    void **pd3;
    Vec *d3;
    void **pd;
    void **pr;
    f32 dz;
    f32 ex;
    f32 ey;

    cnt0 = s->a.count;
    cnt = cnt0;
    pd0 = (void **)&s->a.data;
    d0 = *pd0;
    s->xmin = d0->x;
    pd1 = (void **)&s->a.data;
    d1 = *pd1;
    s->xmax = d1->x;
    pd2 = (void **)&s->a.data;
    d2 = *pd2;
    s->ymax = d2->y;
    pd3 = (void **)&s->a.data;
    d3 = *pd3;
    s->ymin = d3->y;
    for (i = 0; i < cnt; i++) {
        pd = (void **)&s->a.data;
        pv = (Vec *)*pd + i;
        p = pv;
        dz = p->z - s->zmin;
        if (dz < lbl_1_rodata_484) {
            continue;
        }
        pr = (void **)&s->b.data;
        qv = (f32 *)*pr + i;
        ex = s->halfW * dz + *M708_F32Ref(qv);
        qv2 = (f32 *)*M708_VecBegin(&s->b) + i;
        ey = s->halfH * dz + *M708_F32Ref(qv2);
        s->xmin = M708_Min2(s->xmin, p->x - ex);
        s->xmax = M708_Max2(s->xmax, p->x + ex);
        s->ymax = M708_Max2(s->ymax, p->y + ey);
        s->ymin = M708_Min2(s->ymin, p->y - ey);
    }
}
void fn_1_DC40(M708SOLVE *s)
{

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M708_Max2(s->sx, s->sy);
}
#pragma dont_inline on
#pragma dont_inline off
static f32 M708_Clamp01(f32 x)
{
    if (x < 0.0f) {
        return 0.0f;
    }
    if (x > 1.0f) {
        return 1.0f;
    }
    return x;
}
void fn_1_DD14(M708SOLVE *s, void *b)
{
#define vp ((M708VPORT *)b)
    f32 *ml = &vp->mLeft;
    f32 *mr = &vp->mRight;
    f32 *mt = &vp->mTop;
    f32 *mb = &vp->mBottom;
    f32 mx = vp->w - (*ml + *mr);
    f32 my = vp->h - (*mt + *mb);

    if (s->sx > s->sy) {
        f32 extra;
        f32 k;

        s->sx = s->xmax - s->xmin;
        s->sy = s->sx * (my / mx);
        extra = s->sy - (s->ymax - s->ymin);
        k = M708_Clamp01(vp->biasY);
        s->ymax = s->ymax + (1.0 - k) * extra;
        s->ymin = s->ymin - k * extra;
    } else if (s->sy > s->sx) {
        f32 extra;
        f32 k;

        s->sy = s->ymax - s->ymin;
        s->sx = s->sy * (mx / my);
        extra = s->sx - (s->xmax - s->xmin);
        k = M708_Clamp01(vp->biasX);
        s->xmin = s->xmin - k * extra;
        s->xmax = s->xmax + (1.0 - k) * extra;
    }
    s->xmin = s->xmin - s->sx * (*ml / mx);
    s->xmax = s->xmax + s->sx * (*mr / mx);
    s->ymax = s->ymax + s->sy * (*mt / my);
    s->ymin = s->ymin - s->sy * (*mb / my);
#undef vp
}
#pragma dont_inline on
void fn_1_E024(M708SOLVE *s, M708LOOK *look)
{
    look->target.x = (s->xmin + s->xmax) / 2;
    look->target.y = (s->ymax + s->ymin) / 2;
    look->target.z = s->zmin;
    look->pos.x = look->target.x;
    look->pos.y = look->target.y;
    look->pos.z = look->target.z + s->result;
    PSMTXTranspose(s->mtx, s->mtx);
    PSMTXMultVecSR(s->mtx, &look->target, &look->target);
    PSMTXMultVecSR(s->mtx, &look->pos, &look->pos);
}
#pragma dont_inline reset
void fn_1_E180(M708VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_4AC * v->fov, near, far, v->w / v->h);
}
void fn_1_E1F8(M708VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_4B0 * v->fov;
}
void *fn_1_E250(M708VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_EB7C(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
void *fn_1_E2B0(M708VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_EB7C(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline off
static Vec *M708_VecDtor(Vec *x)
{
    return x;
}
#pragma dont_inline on
void fn_1_E308(M708VEC *v, Vec *pos, u32 n, Vec *volatile val)
{
    struct {
        s32 unk0;
        s32 count;
        void *data;
    } tmp;
    s32 volatile after;
    Vec *volatile pp;
    u32 volatile newCount;
    Vec *volatile eb8;
    Vec *volatile b1;
    Vec *volatile b2;
    Vec *volatile b3;
    u32 volatile k;
    M708VEC *volatile owner;
    void *volatile thisp;
    void *volatile n9c;
    void *volatile n98;
    Vec *volatile b4;
    Vec *volatile b5;
    Vec *volatile b6;
    Vec *volatile it88;
    Vec *volatile it84;
    Vec *volatile it80;
    Vec *volatile b7c;
    void *volatile d78;
    void *volatile s74;
    s32 volatile s70;
    Vec *volatile dd6c;
    s32 volatile s68;
    M708VEC *volatile v64;
    u32 volatile m60;
    u32 volatile m5c;
    u32 volatile m58;
    M708VEC *volatile v54;
    u32 volatile cap50;
    Vec **volatile p4c;
    Vec *volatile p48;
    Vec *volatile a44;
    Vec *volatile a40;
    Vec *volatile a3c;
    M708VEC *volatile o38;
    M708VEC *volatile v34;
    M708VEC *volatile v30;
    u32 volatile c2c;
    s32 *volatile p28;
    Vec **volatile pd24;
    Vec *volatile t20;
    Vec **volatile pd1c;
    Vec *volatile t18;
    Vec *volatile a14;
    Vec *volatile a10;
    Vec *volatile a0c;
    Vec *vl;
    Vec *src;
    Vec *end;
    Vec *dst;
    Vec *pf;
    u32 cap;
    Vec *p;
    Vec *d;
    Vec *s;
    Vec *q;
    Vec *q2;
    u32 maxn;

    if (n == 0) {
        return;
    }
    v64 = v;
    m60 = 0x15555555;
    m5c = m60;
    m58 = m5c;
    maxn = m58;
    if (n > maxn || (u32)v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_53F);
        fn_800F6464();
    }
    v54 = v;
    cap50 = v54->unk0;
    if ((u32)v->count + n <= cap50) {
        p4c = (Vec **)&v->data;
        p48 = *p4c + v->count;
        end = p48;
        after = end - pos;
        vl = val;
        if (n > (u32)after) {
            p = end;
            while (n > (u32)after) {
                (void)p; // MATCH HACK
                a44 = p;
                if ((b1 = a44) != 0) {
                    *b1 = *val;
                } else {
                    (void)0; // MATCH HACK
                }
                p++;
                n--;
                v->count++;
            }
            q = pos;
            while (q < end) {
                a40 = p;
                if ((b2 = a40) != 0) {
                    *b2 = *q;
                } else {
                    (void)0; // MATCH HACK
                }
                q++;
                p++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pp = end;
            while (q2 < end) {
                a3c = pp;
                if ((b3 = a3c) != 0) {
                    *b3 = *q2;
                } else {
                    (void)0; // MATCH HACK
                }
                q2++;
                pp++;
                v->count++;
            }
            if (end - (after - n) <= vl && vl < end) {
                vl += n;
            }
            it84 = end;
            it88 = pos + (after - n);
            while (it88 > pos) {
                s = it88 - 1;
                it88 = s;
                d = it84 - 1;
                it84 = d;
                d->x = s->x;
                d->y = s->y;
                d->z = s->z;
            }
        }
        k = n;
        pf = pos;
        while (k != 0) {
            pf->x = vl->x;
            pf->y = vl->y;
            pf->z = vl->z;
            pf++;
            k--;
        }
    } else {
        o38 = v;
        owner = o38;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = NULL;
        newCount = v->count + n;
        v34 = v;
        if ((u32)v34->unk0 != 0) {
            v30 = v;
            c2c = v30->unk0;
        } else {
            c2c = 1;
        }
        cap = c2c;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        thisp = &tmp;
        n98 = OpNew(cap * 12);
        if (n98 == 0) {
            fprintf(&__files[2], lbl_1_data_525);
            fn_800F6464();
        }
        n9c = n98;
        tmp.data = n9c;
        p28 = &tmp.unk0;
        *p28 = cap;
        dst = tmp.data;
        pd24 = (Vec **)&v->data;
        t20 = *pd24;
        src = t20;
        pd1c = (Vec **)&v->data;
        t18 = *pd1c + v->count;
        eb8 = t18;
        while (src < pos) {
            a14 = dst;
            if ((b4 = a14) != 0) {
                *b4 = *src;
            } else {
                (void)0; // MATCH HACK
            }
            src++;
            dst++;
            tmp.count++;
        }
        while (n != 0) {
            a10 = dst;
            if ((b5 = a10) != 0) {
                *b5 = *val;
            } else {
                (void)0; // MATCH HACK
            }
            dst++;
            n--;
            tmp.count++;
        }
        while (src < eb8) {
            a0c = dst;
            if ((b6 = a0c) != 0) {
                *b6 = *src;
            } else {
                (void)0; // MATCH HACK
            }
            src++;
            dst++;
            tmp.count++;
        }
        if ((M708VEC *)&tmp != v) {
            s68 = tmp.unk0;
            tmp.unk0 = v->unk0;
            v->unk0 = s68;
            s74 = tmp.data;
            tmp.data = v->data;
            v->data = s74;
            s70 = tmp.count;
            tmp.count = v->count;
            v->count = s70;
        }
        b7c = tmp.data;
        it80 = b7c + tmp.count;
        while (it80 > b7c) {
            dd6c = it80 = it80 - 1;
            dd6c; /* the destroyed element pointer is read back (trivial destructor) */
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            d78 = tmp.data;
            OpDelete(d78);
        }
    }
}
void fn_1_E8FC(M708VEC *v, u32 n)
{
    struct {
        M708VEC *owner;
        M708VEC vec;
    } tmp;
    M708VEC *volatile thisp;
    Vec *volatile p38;
    volatile s32 s34;
    volatile s32 s30;
    volatile s32 s2c;
    volatile s32 cap;
    M708VEC *volatile v24;
    volatile u32 m20;
    volatile u32 m1c;
    volatile u32 m18;
    M708VEC *volatile o14;
    Vec *volatile t10;
    Vec *volatile t0c;
    Vec *volatile t08;
    Vec *src;
    Vec *dst;
    Vec *it;
    Vec *nbuf;
    Vec *b;
    Vec *dd;
    M708VEC *vp;
    s32 *pt;
    Vec **pd1;
    Vec **pd2;
    Vec *end;
    Vec *nb2;
    Vec *del;

    vp = v;
    cap = vp->unk0;
    if (n > (u32)cap) {
        v24 = v;
        m20 = 0x15555555;
        m1c = m20;
        m18 = m1c;
        if (n > m18) {
            fprintf(&__files[2], lbl_1_data_55C);
            fn_800F6464();
        }
        o14 = v;
        tmp.owner = o14;
        tmp.vec.unk0 = 0;
        tmp.vec.count = 0;
        tmp.vec.data = NULL;
        thisp = &tmp.vec;
        nbuf = OpNew(n * 12);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_525);
            fn_800F6464();
        }
        nb2 = nbuf;
        tmp.vec.data = nb2;
        pt = &tmp.vec.unk0;
        *pt = n;
        dst = tmp.vec.data;
        pd1 = (Vec **)&v->data;
        t10 = *pd1;
        src = t10;
        pd2 = (Vec **)&v->data;
        t0c = *pd2 + v->count;
        end = t0c;
        while (src < end) {
            t08 = dst;
            if ((p38 = t08) != 0) {
                *p38 = *src;
            } else {
                (void)0; // MATCH HACK
            }
            src++;
            dst++;
            tmp.vec.count++;
        }
        if (&tmp.vec != v) {
            s2c = tmp.vec.unk0;
            tmp.vec.unk0 = v->unk0;
            v->unk0 = s2c;
            s34 = (s32)tmp.vec.data;
            tmp.vec.data = v->data;
            v->data = (void *)s34;
            s30 = tmp.vec.count;
            tmp.vec.count = v->count;
            v->count = s30;
        }
        b = tmp.vec.data;
        it = b + tmp.vec.count;
        while (it > b) {
            dd = --it;
            M708_DESTROY(dd);
        }
        tmp.vec.count = 0;
        if (tmp.vec.data != 0) {
            del = tmp.vec.data;
            OpDelete(del);
        }
    }
}
#pragma dont_inline off
void fn_1_EB20(M708VEC *v)
{
    Vec *it;
    Vec *begin;
    Vec *dd;
    Vec **pd;

    pd = (Vec **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        dd = --it;
        M708_DESTROY(dd);
    }
    v->count = 0;
}
M708VEC *fn_1_EB7C(M708VEC *v, s16 del)
{
    if (v != 0) {
        Vec *it;
        Vec *begin;
        Vec *dd;
        Vec **pd;

        pd = (Vec **)&v->data;
        begin = *pd;
        it = begin + v->count;
        while (it > begin) {
            dd = --it;
            M708_DESTROY(dd);
        }
        v->count = 0;
        {
            void **p2 = &v->data;

            if (*p2 != 0) {
                void **p3 = &v->data;
                void *d = *p3;

                OpDelete(d);
            }
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline reset
#pragma dont_inline on
#pragma dont_inline on
void fn_1_EC20(M708LOOK *look, M708POSE *pose)
{
    Mtx m;

    PSMTXQuat(m, &pose->q);
    look->up.x = m[0][1];
    look->up.y = m[1][1];
    look->up.z = m[2][1];
    look->pos.x = pose->pos.x;
    look->pos.y = pose->pos.y;
    look->pos.z = pose->pos.z;
    look->target.x = pose->pos.x - m[0][2];
    look->target.y = pose->pos.y - m[1][2];
    look->target.z = pose->pos.z - m[2][2];
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_ECC0(M708LOOK *look, M708POSE *pose)
{
    Mtx m;

    fn_1_CCDC(look, m);
    pose->pos.x = look->pos.x;
    pose->pos.y = look->pos.y;
    pose->pos.z = look->pos.z;
    C_QUATMtx(&pose->q, m);
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_ED24(M708LOOK *out, M708POSE *a, M708POSE *b, f32 t)
{
    Mtx m;
    Quaternion q;
    Vec p;
    Vec s1;
    Vec s2;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_4F4 - t);
    PSVECScale(&b->pos, &s2, t);
    PSVECAdd(&s1, &s2, &p);
    PSMTXQuat(m, &q);
    out->up.x = m[0][1];
    out->up.y = m[1][1];
    out->up.z = m[2][1];
    out->pos.x = p.x;
    out->pos.y = p.y;
    out->pos.z = p.z;
    out->target.x = p.x - m[0][2];
    out->target.y = p.y - m[1][2];
    out->target.z = p.z - m[2][2];
}
#pragma dont_inline off
static void M708_PoseOfLook(M708LOOK *look, M708POSE *pose)
{
    Mtx m;

    fn_1_CCDC(look, m);
    pose->pos.x = look->pos.x;
    pose->pos.y = look->pos.y;
    pose->pos.z = look->pos.z;
    C_QUATMtx(&pose->q, m);
}
static void M708_BlendLook(M708LOOK *out, M708POSE *a, M708POSE *b, f32 t)
{
    Vec s1;
    Vec s2;
    Vec p;
    Quaternion q;
    Mtx m;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_4F4 - t);
    PSVECScale(&b->pos, &s2, t);
    PSVECAdd(&s1, &s2, &p);
    PSMTXQuat(m, &q);
    out->up.x = m[0][1];
    out->up.y = m[1][1];
    out->up.z = m[2][1];
    out->pos.x = p.x;
    out->pos.y = p.y;
    out->pos.z = p.z;
    out->target.x = p.x - m[0][2];
    out->target.y = p.y - m[1][2];
    out->target.z = p.z - m[2][2];
}
void fn_1_EE34(M708LOOK *out, M708LOOK *a, M708LOOK *b, f32 t)
{
    M708POSE pa;
    M708POSE pb;

    M708_PoseOfLook(a, &pa);
    M708_PoseOfLook(b, &pb);
    M708_BlendLook(out, &pa, &pb, t);
}
#pragma dont_inline reset
M708SPHNODE *fn_1_EFA4(M708SPHNODE *n, s32 v)
{
    n->value = v;
    n->flagA = 1;
    n->flagB = 1;
    fn_1_F40C(n);
    n->radius = lbl_1_rodata_4F8;
    return n;
}
M708SPHNODE *fn_1_F01C(M708SPHNODE *n, M708SPHNODE *o)
{
    fn_1_F190(n, o);
    fn_1_F40C(n);
    return n;
}
M708SPHNODE *fn_1_F060(M708SPHNODE *n, M708SPHNODE *p, s32 v)
{
    n->value = v;
    n->flagA = 1;
    n->flagB = 1;
    n->pos.x = p->pos.x;
    n->pos.y = p->pos.y;
    n->pos.z = p->pos.z;
    n->radius = p->radius;
    fn_1_F40C(n);
    return n;
}
M708SPHNODE *fn_1_F0F4(M708SPHNODE *n, Vec *p, s32 v)
{
    n->value = v;
    n->flagA = 1;
    n->flagB = 1;
    n->pos.x = p->x;
    n->pos.y = p->y;
    n->pos.z = p->z;
    fn_1_F40C(n);
    n->radius = lbl_1_rodata_4F8;
    return n;
}
void fn_1_F190(M708SPHNODE *n, M708SPHNODE *o)
{
    n->pos.x = o->pos.x;
    n->pos.y = o->pos.y;
    n->pos.z = o->pos.z;
    n->radius = o->radius;
    n->value = o->value;
    n->flagA = (u8)o->flagA;
    n->flagB = (u8)o->flagB;
}
void fn_1_F1F8(M708SPHNODE *n, M708SPHNODE *o)
{
    n->pos.x = o->pos.x;
    n->pos.y = o->pos.y;
    n->pos.z = o->pos.z;
    n->radius = o->radius;
}
void fn_1_F21C(M708SPHNODE *n, M708SPHNODE *o)
{
    n->pos.x = o->pos.x;
    n->pos.y = o->pos.y;
    n->pos.z = o->pos.z;
}
void *fn_1_F238(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_F42C(thisP);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
void fn_1_F28C(M708INTVEC *vec, s32 id)
{
    M708SPHNODE *n;
    s32 **pd;
    s32 *end;

    n = lbl_1_bss_C0;
    while (n != 0) {
        if (n->flagA && n->value == id) {
            pd = &vec->data;
            end = *pd + vec->count;
            VecInsert(vec, end, 1, (s32 *)&n);
        }
        n = n->next;
    }
}
/* Same as fn_1_F28C for the nodes with flagB set. */
void fn_1_F34C(M708INTVEC *vec, s32 id)
{
    M708SPHNODE *n;
    s32 **pd;
    s32 *end;

    n = lbl_1_bss_C0;
    while (n != 0) {
        if (n->flagB && n->value == id) {
            pd = &vec->data;
            end = *pd + vec->count;
            VecInsert(vec, end, 1, (s32 *)&n);
        }
        n = n->next;
    }
}
void fn_1_F40C(M708SPHNODE *n)
{
    n->next = lbl_1_bss_C0;
    lbl_1_bss_C0 = n;
}
void fn_1_F42C(M708SPHNODE *p)
{
    M708SPHNODE **link = &lbl_1_bss_C0;

    while (*link != p) {
        link = &(*link)->next;
    }
    *link = p->next;
}
void fn_1_F468(M708SPHNODE *n, s32 v)
{
    n->value = v;
}
void fn_1_F478(M708SPHNODE *n)
{
    n->flagA = 0;
}
void fn_1_F48C(M708SPHNODE *n)
{
    n->flagA = 1;
}
void fn_1_F4A0(M708SPHNODE *n)
{
    n->flagB = 0;
}
void fn_1_F4B4(M708SPHNODE *n)
{
    n->flagB = 1;
}
#pragma dont_inline on
M708CAMMOTION *fn_1_F4C8(M708CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_1619C((M708OBJ *)thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_5B8;
    thisP->vtbl = lbl_1_data_5B8 + 8;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_F5F0(thisP, bit);
    fn_1_1A20C((M708MODELREC *)thisP, 0x40000002);
    return thisP;
}
#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline on
M708CAMMOTION *fn_1_F560(M708CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_5B8;
        thisP->vtbl = lbl_1_data_5B8 + 8;
        Hu3DMotionKill(thisP->motion);
        fn_1_16278(thisP->base, 0);
        if (thisP != 0) {
            fn_1_1A1C4((M708MODELREC *)thisP, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_F5F0(M708CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_1A1C4((M708MODELREC *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_1A5A0((M708MODELREC *)thisP, 0);
    fn_1_1B368((M708MODELREC *)thisP, lbl_1_rodata_500, 1);
}
#pragma dont_inline reset
void fn_1_F67C(M708CAMMOTION *thisP, u16 bit)
{
    s16 m;

    if ((u8)fn_1_F72C(thisP)) {
        m = (s16)(s32)((M708MODELREC *)thisP)->model;
        Hu3DCameraMotionOn(m, bit);
    }
}
void fn_1_F6D8(M708CAMMOTION *thisP)
{
    s16 m;

    if ((u8)fn_1_F72C(thisP)) {
        m = (s16)(s32)((M708MODELREC *)thisP)->model;
        Hu3DCameraMotionOff(m);
    }
}
#pragma dont_inline on
s32 fn_1_F72C(M708CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}
#pragma dont_inline reset
#pragma dont_inline on
f32 fn_1_F760(M708CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return lbl_1_rodata_504;
    }
    return fn_1_1B1E0((M708MODELREC *)thisP) / fn_1_1B2CC((M708MODELREC *)thisP);
}
#pragma dont_inline reset
void fn_1_F7D8(M708CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_1B510((M708MODELREC *)thisP)) {
        fn_1_1A1C4((M708MODELREC *)thisP, -1);
    }
}
asm void fn_1_F838(void)
{
    nofralloc
    subi r3, r3, 4
    b fn_1_F7D8
}
asm void fn_1_F840(void)
{
    nofralloc
    subi r3, r3, 4
    b fn_1_F560
}
M708MODELREC *fn_1_F848(M708MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1A1C4((M708MODELREC *)thisP, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
void *fn_1_F92C(M708VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_10970(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
void *fn_1_F98C(M708VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_10970(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
M708CHAR *fn_1_F9E4(M708CHAR *c)
{
    M708CHAR *p = c;

    p->model = -1;
    c->id = -1;
    {
        M708VEC *m1 = &c->motions;
        M708VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return c;
}
void fn_1_FB50(M708CHAR *c, s16 del, s32 id)
{
    fn_1_1A1C4((M708MODELREC *)c, del);
    c->id = id;
}
void fn_1_FB94(M708CHAR *c, u32 key)
{
    void **pd;
    s16 mot;
    u32 k2;
    s16 m2;
    M708MOTENT *pos;
    M708MOTENT ent;

    mot = CharMotionCreate((s16)c->id, key);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M708MOTENT *)*pd + c->motions.count;
    fn_1_10338(&c->motions, pos, 1, &ent);
    CharMotionDataClose((s16)c->id);
}
/* Creates the char motions for a list of keys and caches them. */
void fn_1_FC24(M708CHAR *c, u32 *keys, s32 n)
{
    u32 *end = keys + n;
    u32 *p;
    u32 key;
    s16 mot;
    u32 k2;
    s16 m2;
    M708MOTENT *pos;
    M708MOTENT ent;

    for (p = keys; p != end; p++) {
        void **pd;
        key = *p;

        mot = CharMotionCreate((s16)c->id, key);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M708MOTENT *)*pd + c->motions.count;
        fn_1_10338(&c->motions, pos, 1, &ent);
        CharMotionDataClose((s16)c->id);
    }
}
/* Switches to a motion by key; attr bits 0x40000007 go to the model, the rest (with 0x40000000) to the other. */
void fn_1_FCDC(M708CHAR *c, u32 key, u32 attr)
{
    s16 mot;
    s16 t;
    s16 cur;
    u32 setBits;
    u32 resetBits;

    if (CharMotionEndCheck((s16)c->id)) {
        t = -1;
    } else {
        s16 mdl = (s16)(s32)c->model;

        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    mot = fn_1_1012C(c, key);
    if (mot != cur) {
        CharMotionSet((s16)c->id, (s16)mot);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_1A244((M708MODELREC *)c, resetBits);
        fn_1_1A20C((M708MODELREC *)c, setBits);
    }
}
void fn_1_FE9C(M708CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_1012C(c, key), attr);
}
void fn_1_FED8(M708CHAR *c, f32 time)
{
    CharMotionTimeSet((s16)c->id, time);
}
f32 fn_1_FF14(M708CHAR *c)
{
    if (CharMotionShiftIDGet((s16)c->id) >= 0) {
        return CharMotionShiftTimeGet((s16)c->id) - lbl_1_rodata_548;
    }
    return CharMotionTimeGet((s16)c->id);
}
f32 fn_1_FF80(M708CHAR *c)
{
    return CharMotionMaxTimeGet((s16)c->id);
}
u8 fn_1_FFB4(M708CHAR *c)
{
    return CharMotionEndCheck((s16)c->id) != 0;
}
s32 fn_1_FFF8(M708CHAR *c)
{
    return CharMotionShiftIDGet((s16)c->id) < 0;
}
void fn_1_10034(M708CHAR *c, u32 key)
{
    s16 model = (s16)(s32)((M708MODELREC *)c)->model;

    Hu3DMotionOverlaySet(model, fn_1_1012C(c, key));
}
#pragma dont_inline on
void fn_1_10088(M708CHAR *c)
{
    CharModelAttrReset((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 1);
}
#pragma dont_inline reset
void fn_1_100D0(M708CHAR *c)
{
    CharModelAttrSet((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 0);
}
u32 fn_1_10118(M708MOTENT *e, u32 key)
{
    return e->key == key;
}
/* Motion id for a key; creates and caches the char motion on first use. */
s16 fn_1_1012C(M708CHAR *c, u32 key)
{
    /* stack objects, highest slot first */
    M708BIND b2;
    M708BIND b1;
    M708MOTENT ent;
    u8 (*volatile fnslot)(M708MOTENT *, u32);
    u32 volatile kslot;
    M708MOTENT *volatile first0;
    M708MOTENT *volatile last0;
    M708MOTENT *volatile pos0;
    s16 volatile motslot;
    M708MOTENT *first;
    M708MOTENT *it;
    M708MOTENT *last;
    u32 k2;
    M708MOTENT **pd1;
    M708MOTENT **pd2;
    M708MOTENT **pd3;
    M708MOTENT **pd4;
    M708MOTENT *back;
    u32 k1;
    M708MOTENT *found;
    s16 mot;
    u32 arg;

    pd1 = (M708MOTENT **)&c->motions.data;
    first0 = *pd1;
    first = first0;
    pd2 = (M708MOTENT **)&c->motions.data;
    last0 = *pd2 + c->motions.count;
    last = last0;
    fnslot = (u8 (*)(M708MOTENT *, u32))fn_1_10118;
    k1 = key;
    b1.fn = fnslot;
    b1.arg = k1;
    b2 = b1;
    /* find_if: stops at the first entry the bound predicate accepts */
    it = first;
    goto test;
next:
    it++;
test:
    if (it != last) {
        arg = b2.arg;
        if (b2.fn(it, arg) == 0) {
            goto next;
        }
    }
    found = it;
    first = found;
    if (first == last) {
        printf(lbl_1_data_1154, lbl_1_data_E44[(u16)key]);
        k2 = key;
        mot = CharMotionCreate((s16)c->id, k2);
        motslot = (s16)mot;
        kslot = k2;
        ent.key = kslot;
        ent.mot = (s16)motslot;
        pd3 = (M708MOTENT **)&c->motions.data;
        pos0 = *pd3 + c->motions.count;
        fn_1_10338(&c->motions, pos0, 1, &ent);
        CharMotionDataClose((s16)c->id);
        pd4 = (M708MOTENT **)&c->motions.data;
        back = *pd4 + c->motions.count - 1;
        return back->mot;
    }
    return (s16)(s32)first->mot;
}
#pragma dont_inline on
void fn_1_102C0(M708MOTENT *it, M708MOTENT *last, M708KILLFN *f)
{
    volatile s32 mot;
    s16 id;

    for (; it != last; it++) {
        mot = it->mot;
        id = (s16)(s32)f->id;
        f->fn(id, mot);
    }
}
#pragma dont_inline off
#define M708_MOTENT_CONSTRUCT(P, S, ta, tb, tc, td, R) \
    do {                                               \
        ta = (P);                                      \
        tb = ta;                                       \
        if (tb != 0) {                                 \
            R = tb;                                    \
            R->key = (S)->key;                         \
            R->mot = (S)->mot;                         \
            tc = R;                                    \
            td = tc;                                   \
            tb = td;                                   \
        }                                              \
    } while (0)

/* vector<M708MOTENT>::insert(pos, n, value) from the MSL headers. */
/* vector<M708MOTENT>::insert(pos, n, value) from the MSL headers. */
void fn_1_10338(M708VEC *v, M708MOTENT *volatile pos, u32 n, M708MOTENT *val)
{
    M708MOTENT *val2;
    M708MOTENT *end;
    M708MOTENT *p;
    M708MOTENT *p1;
    M708MOTENT *q1;
    M708MOTENT *q2;
    M708MOTENT *pf;
    M708MOTENT *r19;
    M708MOTENT *r18;
    M708MOTENT *r17;
    M708MOTENT *q;
    M708VEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M708MOTENT *volatile pe;
    volatile u32 newCount;
    M708MOTENT *volatile oldEnd;
    volatile u32 kk;
    M708VEC *volatile vp;
    M708VEC *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M708MOTENT *volatile bs;
    M708MOTENT *volatile bd;


    M708MOTENT *volatile rl1;
    M708MOTENT *volatile rl2;
    M708MOTENT *volatile rl3;
    void *volatile dl;
    M708MOTENT *volatile t_c0;
    M708MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M708VEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M708VEC *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M708MOTENT *volatile t_90;
    M708MOTENT *volatile t_8c;
    M708MOTENT *volatile t_88;
    M708MOTENT *volatile t_84;
    M708MOTENT *volatile t_80;
    M708MOTENT *volatile t_7c;
    M708MOTENT *volatile t_78;
    M708MOTENT *volatile t_74;
    M708MOTENT *volatile t_70;
    M708MOTENT *volatile t_6c;
    M708MOTENT *volatile t_68;
    M708MOTENT *volatile t_64;
    M708MOTENT *volatile t_60;
    M708VEC *volatile t_5c;
    M708VEC *volatile t_58;
    M708VEC *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M708MOTENT *volatile t_44;
    void **volatile t_40;
    M708MOTENT *volatile t_3c;
    M708MOTENT *volatile t_38;
    M708MOTENT *volatile t_34;
    M708MOTENT *volatile t_30;
    M708MOTENT *volatile t_2c;
    M708MOTENT *volatile t_28;
    M708MOTENT *volatile t_24;
    M708MOTENT *volatile t_20;
    M708MOTENT *volatile t_1c;
    M708MOTENT *volatile t_18;
    M708MOTENT *volatile t_14;
    M708MOTENT *volatile t_10;
    M708MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_117C);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = &v->data;
        t_90 = (M708MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                M708_MOTENT_CONSTRUCT(p1, val, t_8c, t_88, t_84, t_80, r19);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                M708_MOTENT_CONSTRUCT(p1, q1, t_7c, t_78, t_74, t_70, r18);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                M708_MOTENT_CONSTRUCT(pe, q2, t_6c, t_68, t_64, t_60, r17);
                q2++;
                pe++;
                v->count++;
            }
            if (end - (after - n) <= val2 && val2 < end) {
                val2 += n;
            }
            bd = end;
            bs = pos + (after - n);
            while (bs > pos) {
                t_bc = bs = bs - 1;
                t_c0 = bd = bd - 1;
                t_c0->key = t_bc->key;
                t_c0->mot = t_bc->mot;
            }
        }
        kk = n;
        pf = pos;
        while (kk != 0) {
            pf->key = val2->key;
            pf->mot = val2->mot;
            pf++;
            kk--;
        }
    } else {
        t_5c = v;
        vp = t_5c;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = 0;
        newCount = v->count + n;
        t_58 = v;
        if ((u32)t_58->unk0 != 0) {
            t_54 = v;
            t_50 = t_54->unk0;
        } else {
            t_50 = 1;
        }
        cap = t_50;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        tp = &tmp;
        nb1 = OpNew(cap * 8);
        if (nb1 == 0) {
            fprintf(&__files[2], lbl_1_data_1199);
            fn_800F6464();
        }
        nb2 = nb1;
        tmp.data = nb2;
        t_4c = &tmp.unk0;
        *t_4c = cap;
        p = tmp.data;
        t_48 = &v->data;
        t_44 = *t_48;
        q = t_44;
        t_40 = &v->data;
        t_3c = (M708MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            M708_MOTENT_CONSTRUCT(p, q, t_38, t_34, t_30, t_2c, rl1);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            M708_MOTENT_CONSTRUCT(p, val, t_28, t_24, t_20, t_1c, rl2);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            M708_MOTENT_CONSTRUCT(p, q, t_18, t_14, t_10, t_0c, rl3);
            q++;
            p++;
            tmp.count++;
        }
        if (&tmp != v) {
            sw_b0 = tmp.unk0;
            tmp.unk0 = v->unk0;
            v->unk0 = sw_b0;
            sw_b8 = tmp.data;
            tmp.data = v->data;
            v->data = sw_b8;
            sw_b4 = tmp.count;
            tmp.count = v->count;
            v->count = sw_b4;
        }
        fn_1_109FC(&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            OpDelete(dl);
        }
    }
}
/* vector<motion entry>::clear: destroys the entries back to front. */
void fn_1_109FC(M708VEC *v)
{
    M708MOTENT *it;
    M708MOTENT *begin;
    M708MOTENT *dd;
    M708MOTENT **pd;

    pd = (M708MOTENT **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        dd = --it;
        M708_DESTROY(dd);
    }
    v->count = 0;
}
#pragma dont_inline reset
void fn_1_10A58(void) {}
void fn_1_10A5C(void) {}
#pragma dont_inline on
void *fn_1_10A60(void *p)
{
#define P ((M708LOOKEX *)p)
    P->f0 = 0;
    P->f1 = 0;
    P->f2 = 1;
    fn_1_CDEC(p);
    return p;
#undef P
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_10AC4(void *obj, s32 a, s32 b)
{
}
#pragma dont_inline reset
void fn_1_10AC8(M708LOOK *dst, M708LOOK *src)
{
    M708LOOK *self = dst;

    self->pos = src->pos;
    self->up = src->up;
    self->target = src->target;
}
void *fn_1_10B28(M708EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M708VEC vec;
    M708EVHUB *self = p;
    M708VEC *v1;
    M708VEC *v2;

    fn_1_12C44((SPRCACHE *)&self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_15BB4((M708PQ *)&p->queue, &t2, (M708PQ *)&vec);
    fn_1_15130(&vec, 0);
    lbl_1_bss_C8 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_5C0;
    return p;
}
void *fn_1_10BE0(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_15130(p, 0);
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}
void *fn_1_10C48(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_15130(p, 0);
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}
void *fn_1_10CA8(void *p, s16 del)
{
    if (p != 0) {
        fn_1_15130(p, 0);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}
#pragma dont_inline on
EVPAIR *fn_1_10FFC(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_12C84(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}
EVPAIR *fn_1_11090(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_12C84(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}
void fn_1_11124(EVMAP *m, M708FUNCTOR *f)
{
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    EVNODE *e0;
    EVNODE *it;
    EVNODE *volatile end;
    EVNODE *volatile b;
    EVNODE *volatile e1;

    bp = &m->begin;
    b0 = *bp;
    b = b0;
    it = b;
    e0 = (EVNODE *)&m->root;
    e2 = e0;
    e1 = e2;
    end = e1;
    while (it != end) {
        EVPAIR *pr = &it->pair;

        s = &pr->set;
        fn_1_120B0(s, &f);
        fn_1_12258(&it);
    }
}
/* Hub holder ctor: registers itself in bss_10 and news the event hub (bss_C8). */
void *fn_1_111B4(void *self)
{
    M708EVHUB *hub;

    lbl_1_bss_10 = self;
    hub = OpNew(sizeof(M708EVHUB));
    if (hub != 0) {
        M708EVHUB *h = hub;
        M708VEC vec;
        u8 t2;
        u8 t1;
        u8 t0;
        M708EVHUB *h3;
        M708EVHUB *h2;
        M708VEC *v;
        M708VEC *v2;

        h2 = h;
        fn_1_12C44((SPRCACHE *)h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_15BB4((M708PQ *)&h->queue, &t2, (M708PQ *)&vec);
        fn_1_15130(&vec, 0);
        lbl_1_bss_C8 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_5C0;
        h3 = h;
        hub = h3;
    }
    return self;
}
#pragma dont_inline on
void *fn_1_11288(void *self, s16 del)
{
    if (self != 0) {
        M708EVHUB *tmp = lbl_1_bss_C8;
        M708EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_C8 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_15130(&hub->queue, 0);
                    }
                }
            }
            if (hub != 0) {
                if (hub != 0) {
                    EVNODE **r = &hub->map.root;
                    EVNODE **r1 = r;

                    if (*r1 != 0) {
                        EVNODE **q = &hub->map.root;
                        EVNODE **q1 = q;

                        fn_1_12310(&hub->map, *q1);
                    }
                }
            }
            OpDelete(hub);
        }
        if (self != 0) {
            lbl_1_bss_10 = NULL;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma dont_inline on
/* Per-frame: advance the hub clock and fire every queued event that is due. */
void EngineUpdateA(void)
{
    M708EVHUB *tmp = lbl_1_bss_C8;
    M708EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M708VEC *q;

        t = fn_1_14F10((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M708QENT *e1 = (M708QENT *)*dp;
            M708QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_1145C(hub, (M708EVMSG *)e);
            fn_1_15A9C(q);
        }
    }
}
#pragma dont_inline reset
#pragma dont_inline on
static void *PId(void *x);
/* Fire an event now: call every functor registered for its key. */
void fn_1_1145C(M708EVHUB *volatile hub, M708EVMSG *msg)
{
    /* stack objects, highest slot first */
    M708BOUNDCALL ret;
    M708BOUNDCALL g;
    M708BOUNDCALL f;
    EVNODE *volatile it;
    EVNODE *tmp;
    EVNODE *volatile end;
    FNNODE *i;
    FNNODE *bvar;
    FNNODE *volatile last2;
    FNNODE *last;
    void *volatile fp;
    FNNODE *volatile c;
    FNNODE *volatile b2;
    M708FUNCTOR *volatile tk;
    void *volatile ta;
    EVNODE *volatile e2;
    FNNODE *volatile l2;
    FNNODE *volatile b1;
    EVNODE *volatile e1;
    EVPAIR *volatile pr;
    M708BOUNDCALL *volatile pv;
    FNNODE *volatile l1;
    FNNODE **volatile pl1;
    FNNODE **volatile bp1;
    M708FUNCTOR **volatile kp;
    FNSET *set;
    M708FUNCTOR **kr;
    FNSET *s2;
    M708BOUNDCALL *pf1;
    M708BOUNDCALL *pf2;
    FNNODE *volatile *pc;
    FNNODE **pa;
    FNNODE **pb;
    FNNODE **pc2;
    FNNODE **pd;
    FNNODE *volatile *pe;
    FNNODE **pf;
    FNNODE **pg;
    FNNODE **ph;

    fn_1_1214C(&tmp, &hub->map, &msg->key);
    it = tmp;
    e1 = (EVNODE *)&hub->map.root;
    e2 = e1;
    end = e2;
    if (it != end) {
        pr = &it->pair;
        set = &pr->set;
        s2 = set;
        if (s2->size != 0) {
            fp = (void *)fn_1_11624;
            f.fn = fp;
            pf1 = &f;
            f.arg = msg;
            pv = &f;
            pf2 = &f;
            g = *pf2;
            l1 = (FNNODE *)&set->root;
            l2 = l1;
            c = l2;
            pc = &c;
            last = c;
            pl1 = &last;
            pa = pl1;
            pb = &last;
            pc2 = &last;
            last2 = *pc2;
            pd = &set->begin;
            b1 = *pd;
            b2 = b1;
            pe = &b2;
            bvar = b2;
            bp1 = &bvar;
            pf = bp1;
            pg = &bvar;
            ph = &bvar;
            i = *ph;
            /* MATCH HACK */
            (void)pf1, (void)pf1;
            (void)pc, (void)pc;
            (void)pa, (void)pa;
            (void)pb, (void)pb;
            (void)pe, (void)pe;
            (void)pf, (void)pf;
            (void)pg, (void)pg;
            while (i != last2) {
                kp = &i->key;
                kr = kp;
                ta = g.arg;
                tk = *kr;
                g.fn(tk, ta);
                fn_1_12258(&i);
            }
            ret.fn = g.fn;
            ret.arg = g.arg;
            goto done;
        }
    }
    printf(lbl_1_data_11B8, msg->key);
done:;
}
#pragma dont_inline reset
/* MATCH HACK */
asm s32 fn_1_11624(M708FUNCTOR *volatile f, void *volatile arg)
{
    nofralloc
    stwu r1, -0x10(r1)
    mflr r0
    stw r0, 0x14(r1)
    stw r3, 0x8(r1)
    stw r4, 0xc(r1)
    lwz r3, 0x8(r1)
    lwz r4, 0xc(r1)
    lwz r12, 0x0(r3)
    lwz r12, 0xc(r12)
    mtctr r12
    bctrl
    li r3, 0
    lwz r0, 0x14(r1)
    mtlr r0
    addi r1, r1, 0x10
    blr
}
#pragma dont_inline off
static void *PId(void *x)
{
    return x;
}
#pragma dont_inline reset
/* Post an event message: queued with a delay when delay > 0, else fired now. */
#pragma dont_inline off
void fn_1_11664(M708EVMSG *msg, f32 delay)
{
    /* stack objects, highest slot first */
    M708QENT ent;
    M708BOUNDCALL f;
    M708BOUNDCALL g;
    M708BOUNDCALL ret;
    void *volatile fp;
    FNNODE *last;
    FNNODE *volatile last2;
    FNNODE *bvar;
    FNNODE *i;
    EVNODE *volatile end;
    EVNODE *tmp;
    EVNODE *volatile it;
    FNSET *volatile s2v;
    FNNODE *volatile c;
    FNSET *volatile sv1;
    FNNODE *volatile b2;
    FNSET *volatile sv2;
    M708FUNCTOR *volatile tk;
    void *volatile ta;
    EVNODE *volatile e2;
    FNNODE *volatile l2;
    FNNODE *volatile b1;
    M708EVHUB *volatile hubt;
    M708QENT *volatile qp;
    EVNODE *volatile e1;
    EVPAIR *volatile pr;
    M708BOUNDCALL *volatile pv;
    FNNODE *volatile l1;
    FNNODE **volatile pl1;
    FNNODE **volatile pl2;
    FNNODE **volatile bp1;
    FNNODE **volatile bp2;
    FNNODE **volatile bp3;
    M708FUNCTOR **volatile kp;
    M708EVHUB *hub;
    FNSET *set;
    M708FUNCTOR **kr;
    FNSET *s2;
    M708BOUNDCALL *pf1;
    M708BOUNDCALL *pf2;
    FNNODE *volatile *pc;
    FNNODE **pa;
    FNNODE **pb;
    FNNODE **pc2;
    FNNODE **pd;
    FNNODE *volatile *pe;
    FNNODE **pf;
    FNNODE **pg;
    f32 t;

    hubt = lbl_1_bss_C8;
    hub = hubt;
    if (hub != 0) {
        if (delay > lbl_1_rodata_5C0) {
            t = hub->time + delay;
            ent.msg = *msg;
            ent.time = t;
            qp = &ent;
            fn_1_15B20(&hub->queue, qp);
        } else {
            fn_1_1214C(&tmp, &hub->map, &msg->key);
            it = tmp;
            e1 = (EVNODE *)&hub->map.root;
            e2 = e1;
            end = e2;
            if (it != end) {
                pr = &it->pair;
                set = &pr->set;
                s2v = set;
                s2 = s2v;
                if (s2->size != 0) {
                    fp = (void *)fn_1_11624;
                    f.fn = fp;
                    pf1 = &f;
                    f.arg = msg;
                    pv = &f;
                    pf2 = &f;
                    g = *pf2;
                    sv1 = set;
                    l1 = (FNNODE *)&sv1->root;
                    l2 = l1;
                    c = l2;
                    pc = &c;
                    last = c;
                    pl1 = &last;
                    pa = pl1;
                    pl2 = &last;
                    pb = pl2;
                    pc2 = &last;
                    last2 = *pc2;
                    sv2 = set;
                    pd = &sv2->begin;
                    b1 = *pd;
                    b2 = b1;
                    pe = &b2;
                    bvar = b2;
                    bp1 = &bvar;
                    pf = bp1;
                    bp2 = &bvar;
                    pg = bp2;
                    bp3 = &bvar;
                    i = *bp3;
                    /* MATCH HACK */
                    (void)pf1, (void)pf1;
                    (void)pc, (void)pc;
                    (void)pa, (void)pa;
                    (void)pb, (void)pb;
                    (void)pe, (void)pe;
                    (void)pf, (void)pf;
                    (void)pg, (void)pg;
                    while (i != last2) {
                        kp = &i->key;
                        kr = kp;
                        ta = g.arg;
                        tk = *kr;
                        g.fn(tk, ta);
                        fn_1_12258(&i);
                    }
                    ret.fn = g.fn;
                    ret.arg = g.arg;
                    goto done;
                }
            }
            printf(lbl_1_data_11B8, msg->key);
        }
    }
done:;
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_118E0(void *p)
{
    *(void **)p = (void *)lbl_1_data_1200;
    *(void **)p = &lbl_1_data_11F0;
}
#pragma dont_inline reset
#pragma dont_inline on
#undef IT
void *fn_1_118FC(void *p, s16 del)
{
    M708EVHUB *hub;
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    M708EVHUB *tmp;
    EVNODE *e0;
    EVPAIR *pr;
#define self ((M708FUNCTOR *)p)
    if (self != 0) {
        self->vtbl = &lbl_1_data_11F0;
        tmp = lbl_1_bss_C8;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile e1;
            EVNODE *volatile b;
            EVNODE *volatile end;
            EVNODE *it;
            M708FUNCTOR *fp;

            fp = self;
            bp = &hub->map.begin;
            b0 = *bp;
            b = b0;
            it = b;
            e0 = (EVNODE *)&hub->map.root;
            e2 = e0;
            e1 = e2;
            end = e1;
            while (it != end) {
                pr = &it->pair;
                s = &pr->set;

                fn_1_120B0(s, &fp);
                fn_1_12258(&it);
            }
        }
        if (self != 0) {
            self->vtbl = lbl_1_data_1200;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return p;
#undef self
}
#pragma dont_inline reset
#pragma dont_inline on
void (*M720AnimVec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}
void fn_1_119E8(void *f, s32 key)
{
    M708EVHUB *hub;
    M708EVHUB *tmp = lbl_1_bss_C8;

    hub = tmp;
    fn_1_10E50(&hub->map, key, (M708FUNCTOR *)f);
}
#pragma dont_inline reset
#pragma dont_inline off
void fn_1_11A3C(s32 volatile a, s32 volatile b, s32 *volatile c3, f32 delay)
{
    /* stack objects, highest slot first */
    M708EVMSG msg = lbl_1_rodata_5D0;
    M708QENT ent;
    M708BOUNDCALL f;
    M708BOUNDCALL g;
    M708BOUNDCALL ret;
    void *volatile fp;
    FNNODE *last;
    FNNODE *volatile last2;
    FNNODE *bvar;
    FNNODE *i;
    EVNODE *volatile end;
    EVNODE *tmp;
    EVNODE *volatile it;
    FNSET *volatile s2v;
    FNNODE *volatile c;
    FNSET *volatile sv1;
    FNNODE *volatile b2;
    FNSET *volatile sv2;
    M708FUNCTOR *volatile tk;
    void *volatile ta;
    EVNODE *volatile e2;
    FNNODE *volatile l2;
    FNNODE *volatile b1;
    M708EVHUB *volatile hubt;
    M708QENT *volatile qp;
    EVNODE *volatile e1;
    EVPAIR *volatile pr;
    M708BOUNDCALL *volatile pv;
    FNNODE *volatile l1;
    FNNODE **volatile pl1;
    FNNODE **volatile pl2;
    FNNODE **volatile bp1;
    FNNODE **volatile bp2;
    FNNODE **volatile bp3;
    M708FUNCTOR **volatile kp;
    M708EVHUB *hub;
    FNSET *set;
    M708EVHUB *hub2;
    M708FUNCTOR **kr;
    FNSET *s2;
    M708BOUNDCALL *pf1;
    M708BOUNDCALL *pf2;
    FNNODE *volatile *pc;
    FNNODE **pa;
    FNNODE **pb;
    FNNODE **pc2;
    FNNODE **pd;
    FNNODE *volatile *pe;
    FNNODE **pf;
    FNNODE **pg;
    f32 t;

    msg.key = a;
    msg.b = b;
    msg.c = c3;
    hubt = lbl_1_bss_C8;
    hub = hubt;
    if (hub != 0) {
        if (delay > lbl_1_rodata_5C0) {
            t = hub->time + delay;
            ent.msg = msg;
            ent.time = t;
            qp = &ent;
            fn_1_15B20(&hub->queue, qp);
        } else {
            hub2 = hub;
            fn_1_1214C(&tmp, &hub2->map, &msg.key);
            it = tmp;
            e1 = (EVNODE *)&hub2->map.root;
            e2 = e1;
            end = e2;
            if (it != end) {
                pr = &it->pair;
                set = &pr->set;
                s2v = set;
                s2 = s2v;
                if (s2->size != 0) {
                    fp = (void *)fn_1_11624;
                    f.fn = fp;
                    pf1 = &f;
                    f.arg = &msg;
                    pv = &f;
                    pf2 = &f;
                    g = *pf2;
                    sv1 = set;
                    l1 = (FNNODE *)&sv1->root;
                    l2 = l1;
                    c = l2;
                    pc = &c;
                    last = c;
                    pl1 = &last;
                    pa = pl1;
                    pl2 = &last;
                    pb = pl2;
                    pc2 = &last;
                    last2 = *pc2;
                    sv2 = set;
                    pd = &sv2->begin;
                    b1 = *pd;
                    b2 = b1;
                    pe = &b2;
                    bvar = b2;
                    bp1 = &bvar;
                    pf = bp1;
                    bp2 = &bvar;
                    pg = bp2;
                    bp3 = &bvar;
                    i = *bp3;
                    /* MATCH HACK */
                    (void)pf1, (void)pf1;
                    (void)pc, (void)pc;
                    (void)pa, (void)pa;
                    (void)pb, (void)pb;
                    (void)pe, (void)pe;
                    (void)pf, (void)pf;
                    (void)pg, (void)pg;
                    while (i != last2) {
                        kp = &i->key;
                        kr = kp;
                        ta = g.arg;
                        tk = *kr;
                        g.fn(tk, ta);
                        fn_1_12258(&i);
                    }
                    ret.fn = g.fn;
                    ret.arg = g.arg;
                    goto done;
                }
            }
            printf(lbl_1_data_11B8, msg.key);
        }
    }
done:;
}
#pragma dont_inline reset
#pragma dont_inline on
void SeqLog(s32 volatile a, s32 volatile b, f32 delay)
{
    /* stack objects, highest slot first */
    M708EVMSG msg = lbl_1_rodata_5DC;
    M708QENT ent;
    M708BOUNDCALL f;
    M708BOUNDCALL g;
    M708BOUNDCALL ret;
    void *volatile fp;
    FNNODE *last;
    FNNODE *volatile last2;
    FNNODE *bvar;
    FNNODE *i;
    EVNODE *volatile end;
    EVNODE *tmp;
    EVNODE *volatile it;
    FNSET *volatile s2v;
    FNNODE *volatile c;
    FNSET *volatile sv1;
    FNNODE *volatile b2;
    FNSET *volatile sv2;
    M708FUNCTOR *volatile tk;
    void *volatile ta;
    EVNODE *volatile e2;
    FNNODE *volatile l2;
    FNNODE *volatile b1;
    M708EVHUB *volatile hubt;
    M708QENT *volatile qp;
    EVNODE *volatile e1;
    EVPAIR *volatile pr;
    M708BOUNDCALL *volatile pv;
    FNNODE *volatile l1;
    FNNODE **volatile pl1;
    FNNODE **volatile pl2;
    FNNODE **volatile bp1;
    FNNODE **volatile bp2;
    FNNODE **volatile bp3;
    M708FUNCTOR **volatile kp;
    M708EVHUB *hub;
    FNSET *set;
    M708EVHUB *hub2;
    M708FUNCTOR **kr;
    FNSET *s2;
    M708BOUNDCALL *pf1;
    M708BOUNDCALL *pf2;
    FNNODE *volatile *pc;
    FNNODE **pa;
    FNNODE **pb;
    FNNODE **pc2;
    FNNODE **pd;
    FNNODE *volatile *pe;
    FNNODE **pf;
    FNNODE **pg;
    f32 t;

    msg.key = a;
    msg.b = b;
    hubt = lbl_1_bss_C8;
    hub = hubt;
    if (hub != 0) {
        if (delay > lbl_1_rodata_5C0) {
            t = hub->time + delay;
            ent.msg = msg;
            ent.time = t;
            qp = &ent;
            fn_1_15B20(&hub->queue, qp);
        } else {
            hub2 = hub;
            fn_1_1214C(&tmp, &hub2->map, &msg.key);
            it = tmp;
            e1 = (EVNODE *)&hub2->map.root;
            e2 = e1;
            end = e2;
            if (it != end) {
                pr = &it->pair;
                set = &pr->set;
                s2v = set;
                s2 = s2v;
                if (s2->size != 0) {
                    fp = (void *)fn_1_11624;
                    f.fn = fp;
                    pf1 = &f;
                    f.arg = &msg;
                    pv = &f;
                    pf2 = &f;
                    g = *pf2;
                    sv1 = set;
                    l1 = (FNNODE *)&sv1->root;
                    l2 = l1;
                    c = l2;
                    pc = &c;
                    last = c;
                    pl1 = &last;
                    pa = pl1;
                    pl2 = &last;
                    pb = pl2;
                    pc2 = &last;
                    last2 = *pc2;
                    sv2 = set;
                    pd = &sv2->begin;
                    b1 = *pd;
                    b2 = b1;
                    pe = &b2;
                    bvar = b2;
                    bp1 = &bvar;
                    pf = bp1;
                    bp2 = &bvar;
                    pg = bp2;
                    bp3 = &bvar;
                    i = *bp3;
                    /* MATCH HACK */
                    (void)pf1, (void)pf1;
                    (void)pc, (void)pc;
                    (void)pa, (void)pa;
                    (void)pb, (void)pb;
                    (void)pe, (void)pe;
                    (void)pf, (void)pf;
                    (void)pg, (void)pg;
                    while (i != last2) {
                        kp = &i->key;
                        kr = kp;
                        ta = g.arg;
                        tk = *kr;
                        g.fn(tk, ta);
                        fn_1_12258(&i);
                    }
                    ret.fn = g.fn;
                    ret.arg = g.arg;
                    goto done;
                }
            }
            printf(lbl_1_data_11B8, msg.key);
        }
    }
done:;
}
EVMAP *fn_1_11FB8(EVMAP *m, s16 del)
{
    if (m != 0) {
        EVNODE **r = &m->root;
        EVNODE **p = r;

        if (*p != 0) {
            EVNODE **r2 = &m->root;
            EVNODE **q = r2;

            fn_1_12310(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
FNSET *fn_1_12034(FNSET *m, s16 del)
{
    if (m != 0) {
        FNNODE **r = &m->root;
        FNNODE **p = r;

        if (*p != 0) {
            FNNODE **r2 = &m->root;
            FNNODE **q = r2;

            fn_1_12C84(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on
u8 fn_1_120B0(FNSET *s, M708FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_13364(&tmp, s, key);
    it = tmp;
    rp = &s->root;
    rp2 = rp;
    end = (FNNODE *)rp2;
    if (it == end) {
        return 0;
    }
    {
        FNNODE *x = it;
        FNNODE **px = &x;

        fn_1_13E64(s, px);
    }
    return 1;
}
#pragma dont_inline reset
#pragma dont_inline off
void fn_1_1214C(EVNODE **volatile out, EVMAP *m, s32 *key)
{
    u8 *volatile c;
    u8 *volatile c2;
    u8 *volatile c1;
    EVNODE *volatile e;
    EVNODE **volatile ot;
    EVNODE **volatile otb;
    EVNODE *cur;
    EVNODE *best;
    EVNODE **ob;
    EVNODE **o;
    EVNODE **rp;
    EVNODE **o2;
    EVNODE **volatile *po;
    EVNODE **o2b;
    EVNODE *e2;
    EVNODE **ra;
    EVNODE **ba;
    u8 *cp;
    EVNODE **ea;

    ra = &m->root;
    rp = ra;
    cur = *rp;
    ba = &m->root;
    best = (EVNODE *)ba;
    while (cur != 0) {
        cp = &m->cmp;
        c = cp;
        if ((u8)(cur->pair.key < *key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    ea = &m->root;
    if (best == (EVNODE *)ea || (c1 = &m->cmp, c2 = c1, (u8)(*key < best->pair.key) != 0)) {
        e = (EVNODE *)&m->root;
        e2 = e;
        o = out;
        *o = e2;
        ot = o;
        o2 = ot;
        (void)o2; /* MATCH HACK */
        (void)o2;
        po = (EVNODE ***)&out;
        /* MATCH HACK */
        (void)po;
        (void)po;
        asm { opword 0x80790000 }
    } else {
        ob = out;
        *ob = best;
        otb = ob;
        o2b = otb;
        (void)o2b; /* MATCH HACK */
    }
}
#define IT ((FNNODE **)itp)
void fn_1_12258(void *itp)
{
    if ((*IT)->right != 0) {
        FNNODE *x = (*IT)->right;
        FNNODE *y;

        while (x->left != 0) {
            x = x->left;
        }
        y = x;
        *IT = y;
    } else {
        u32 *pp;
        u32 *pq;
        u32 *pp2;
        FNNODE *h;
        FNNODE *a;
        FNNODE *b;
        FNNODE *g;
        FNNODE *e;
        FNNODE *f;

        goto test;
    body:
        pp = &(*IT)->parent;
        a = (FNNODE *)(*pp & ~1);
        b = a;
        *IT = b;
    test:
        pq = &(*IT)->parent;
        g = (FNNODE *)(*pq & ~1);
        h = g;
        if (*IT != h->left) {
            goto body;
        }
        pp2 = &(*IT)->parent;
        e = (FNNODE *)(*pp2 & ~1);
        f = e;
        *IT = f;
    }
}
/* EVMAP subtree erase (post order). */
#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_12C84(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_12C84(s, (c)->right); \
    } \
    fn_1_14F64(fn_1_12AE0(s), &(c)->key); \
    fn_1_14F3C(fn_1_12AD8(s), (c), 1);

/* MATCH HACK */
#define FN_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        FN_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        FN_ERASE3(C1) \
    } \
    fn_1_12AE0(s); \
    (void)(b); \
    fn_1_12AD8(s); \
    OpDelete(b);

#define FN_ERASE1(a, B0, B1, C0, C1, C2, C3) \
    if ((a)->left != 0) { \
        B0 = (a)->left; \
        FN_ERASE2(B0, C0, C1) \
    } \
    if ((a)->right != 0) { \
        B1 = (a)->right; \
        FN_ERASE2(B1, C2, C3) \
    } \
    fn_1_14F2C(s); \
    (void)(a); \
    fn_1_14F28(&s->root); \
    OpDelete(a);

#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_12310(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_12310(m, (c)->right); \
    } \
    fn_1_14F90(fn_1_12AEC(m), &(c)->pair); \
    fn_1_14F68(fn_1_12AE4(m), (c), 1);

#define EV_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        EV_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        EV_ERASE3(C1) \
    } \
    fn_1_12AEC(m); \
    fn_1_10FFC(&(b)->pair, -1); \
    fn_1_12AE4(m); \
    OpDelete(b);

#define EV_ERASE1(a, B0, B1, C0, C1, C2, C3) \
    if ((a)->left != 0) { \
        B0 = (a)->left; \
        EV_ERASE2(B0, C0, C1) \
    } \
    if ((a)->right != 0) { \
        B1 = (a)->right; \
        EV_ERASE2(B1, C2, C3) \
    } \
    fn_1_14F38(m); \
    if (&(a)->pair != 0) { \
        fn_1_14DD8(&(a)->pair.set, -1); \
    } \
    fn_1_14F34(&m->root); \
    OpDelete(a);

#define s (&n->pair.set)
void fn_1_12310(EVMAP *m, EVNODE *n)
{
    EVNODE *volatile rc0;
    EVNODE *volatile rc1;
    EVNODE *volatile rc2;
    EVNODE *volatile rc3;
    FNNODE *volatile fc0;
    FNNODE *volatile fc1;
    FNNODE *volatile fc2;
    FNNODE *volatile fc3;
    EVMAP *volatile t18;
    FNNODE **volatile t14;
    FNNODE **volatile t10;
    void *volatile tc;
    FNNODE **volatile t8;
    FNNODE *root;
    FNNODE *fb0;
    FNNODE *fb1;
    EVNODE *lb0;
    EVNODE *lb1;
    EVNODE *rb0;
    EVNODE *rb1;
    EVNODE *lc0;
    EVNODE *lc1;
    EVNODE *lc2;
    EVNODE *lc3;

    if (n->left != 0) {
        EVNODE *a = n->left;
        EV_ERASE1(a, lb0, lb1, lc0, lc1, lc2, lc3)
    }
    if (n->right != 0) {
        EVNODE *a = n->right;
        EV_ERASE1(a, rb0, rb1, rc0, rc1, rc2, rc3)
    }
    t18 = m;
    if (&n->pair != 0) {
        if (&n->pair.set != 0) {
            if (&n->pair.set != 0) {
                t14 = &(&n->pair.set)->root;
                t10 = t14;
                if (*t10 != 0) {
                    tc = fn_1_14F30(&(&n->pair.set)->root);
                    t8 = (FNNODE **)tc;
                    root = *t8;
                    FN_ERASE1(root, fb0, fb1, fc0, fc1, fc2, fc3)
                }
            }
        }
    }
    OpDelete(n);
}
#undef s
#undef FN_ERASE1
#undef FN_ERASE2
#undef FN_ERASE3
#undef EV_ERASE1
#undef EV_ERASE2
#undef EV_ERASE3
void *fn_1_12AD8(void *p)
{
    return (u8 *)p + 4;
}
void *fn_1_12AE0(void *p)
{
    return p;
}
void *fn_1_12AE4(void *p)
{
    return (u8 *)p + 4;
}
void *fn_1_12AEC(void *p)
{
    return p;
}
void fn_1_12C44(SPRCACHE *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        SPRNODE *r = (SPRNODE *)&m->root;
        SPRNODE **bp = &m->begin;

        *bp = r;
    }
}
#define TREE_ERASE3(c) \
    if ((c)->left != 0) { \
        TREE_SELF(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        TREE_SELF(m, (c)->right); \
    } \
    TREE_P(TREE_A(m), &(c)->PAIRF); \
    TREE_D(TREE_R(m), (c), 1);

#define TREE_ERASE2(b) \
    (b); \
    (b); \
    if ((b)->left != 0) { \
        NODE *c = (b)->left; \
        TREE_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        NODE *c = (b)->right; \
        TREE_ERASE3(c) \
    } \
    TREE_A(m); \
    TREE_R(m); \
    OpDelete(b);

#define TREE_ERASE1(a) \
    (a); \
    (a); \
    (a); \
    if ((a)->left != 0) { \
        NODE *b = (a)->left; \
        TREE_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        NODE *b = (a)->right; \
        TREE_ERASE2(b) \
    } \
    TREE_X1(m); \
    TREE_X2(&m->root); \
    OpDelete(a);

/* Frees a subtree (post order). */
#define NODE FNNODE
#define PAIRF key
#define TREE_SELF fn_1_12C84
#define TREE_A fn_1_12AE0
#define TREE_P fn_1_14F64
#define TREE_R fn_1_12AD8
#define TREE_D fn_1_14F3C
#define TREE_X1 fn_1_14F2C
#define TREE_X2 fn_1_14F28
#pragma dont_inline on
void fn_1_12C84(FNSET *m, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        TREE_ERASE1(a)
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        TREE_ERASE1(a)
    }
    (void)n;
    OpDelete(n);
}
#pragma dont_inline reset
#undef NODE
#undef PAIRF
#undef TREE_SELF
#undef TREE_A
#undef TREE_P
#undef TREE_R
#undef TREE_D
#undef TREE_X1
#undef TREE_X2
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_13324(FNSET *s, u8 *a, u8 *b)
{
    s->size = 0;
    s->root = NULL;
    *(u8 *)&s->begin = *a;
    {
        FNNODE *r = (FNNODE *)&s->root;
        FNNODE **bp = &s->begin;

        *bp = r;
    }
}
#pragma dont_inline reset
#pragma dont_inline off
void fn_1_13364(FNNODE **volatile out, FNSET *s, M708FUNCTOR **key)
{
    FNNODE **volatile ot;
    FNNODE **volatile otb;
    FNNODE *cur;
    FNNODE *best;
    FNNODE **ob;
    FNNODE **o;
    FNNODE **rp;
    FNNODE **o2;
    FNNODE **volatile *po;
    FNNODE **o2b;
    FNNODE *e2;
    FNNODE **ra;
    FNNODE **ba;
    FNNODE **ea;
    FNNODE *e;

    ra = &s->root;
    rp = ra;
    cur = *rp;
    ba = &s->root;
    best = (FNNODE *)ba;
    while (cur != 0) {
        if ((u8)((u32)cur->key < (u32)*key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    ea = &s->root;
    if (best == (FNNODE *)ea || (u8)((u32)*key < (u32)best->key) != 0) {
        e = (FNNODE *)&s->root;
        e2 = e;
        o = out;
        *o = e2;
        ot = o;
        o2 = ot;
        (void)o2; /* MATCH HACK */
        (void)o2;
        po = (FNNODE ***)&out;
        /* MATCH HACK */
        (void)po;
        (void)po;
        asm { opword 0x80790000 }
    } else {
        ob = out;
        *ob = best;
        otb = ob;
        o2b = otb;
        (void)o2b; /* MATCH HACK */
    }
}
#pragma dont_inline on
void fn_1_13DC8(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_13DF4(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}
#pragma dont_inline reset
#pragma dont_inline on
u8 fn_1_13E20(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_13E50(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}
#pragma dont_inline reset
#pragma dont_inline on
#pragma dont_inline on
void fn_1_13E64(FNSET *m, FNNODE **it)
{
    FNNODE *volatile bg;
    FNNODE *volatile a;
    FNNODE *volatile b;
    FNNODE *volatile vg;
    FNNODE *volatile e;
    FNNODE *volatile f;
    FNNODE **volatile rp;
    FNNODE *x;
    FNNODE *node;
    FNNODE **pbeg;
    FNNODE **src;
    u32 *pp;
    u32 *pq;
    u32 *pp2;
    FNNODE **pb;
    FNNODE *g;
    FNNODE **rp2;
    u32 *sp;
    FNNODE *b0;
    FNNODE *y;

    node = *it;
    pb = &m->begin;
    b0 = *pb;
    bg = b0;
    if (*it == bg) {
        pbeg = &m->begin;
        if ((*it)->right != 0) {
            x = (*it)->right;
            while (x->left != 0) {
                x = x->left;
            }
            y = x;
            *it = y;
        } else {
            goto test;
        body:
            pp = &(*it)->parent;
            a = (FNNODE *)(*pp & ~1);
            b = a;
            *it = b;
        test:
            pq = &(*it)->parent;
            vg = (FNNODE *)(*pq & ~1);
            g = vg;
            if (*it != g->left) {
                goto body;
            }
            pp2 = &(*it)->parent;
            e = (FNNODE *)(*pp2 & ~1);
            f = e;
            *it = f;
        }
        src = it;
        *pbeg = *src;
    }
    rp = &m->root;
    rp2 = rp;
    fn_1_13FA0((FNNODE *)node, (FNNODE *)*rp2);
    (void)node; // MATCH HACK
    OpDelete(node);
    sp = &m->size;
    (*sp)--;
}
#pragma dont_inline reset
#pragma dont_inline on
EVPAIR *fn_1_14D80(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_13220(dst, set);
    return self;
}
#pragma dont_inline on
FNSET *fn_1_14DD8(FNSET *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            FNNODE **p = &m->root;
            FNNODE **p1 = p;

            if (*p1 != 0) {
                FNNODE **q = &m->root;
                FNNODE **q1 = q;

                fn_1_12C84(m, *q1);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline reset
#pragma dont_inline reset
void *fn_1_14E5C(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_10 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
void *fn_1_14EB8(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = (void *)lbl_1_data_1200;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline on
f32 fn_1_14F10(f32 x)
{
    return lbl_1_rodata_5E8 * x;
}
void fn_1_14F28(void *p)
{
}
void fn_1_14F2C(void *p)
{
}
void *fn_1_14F30(void *p)
{
    return p;
}
void fn_1_14F34(void *p)
{
}
void fn_1_14F38(void *p)
{
}
#pragma dont_inline on
void fn_1_14F3C(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}
void fn_1_14F64(void *alloc, void *p)
{
}
#pragma dont_inline on
void fn_1_14F68(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}
#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_14F90(void *alloc, void *elem)
{
    fn_1_10FFC(elem, -1);
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_14FBC(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_15010(p, srcv);
    }
}
#pragma dont_inline reset
#pragma dont_inline on
EVPAIR *fn_1_15010(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_1505C(&dst->set, &src->set);
    return dst;
}
#pragma dont_inline reset
#pragma dont_inline on
FNSET *fn_1_1505C(FNSET *dst, FNSET *src)
{
    fn_1_13220(dst, src);
    return dst;
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_15098(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}
#pragma dont_inline reset
#pragma dont_inline on
void *fn_1_150CC(void *alloc, u32 n, void *hint)
{
    void *p = OpNew(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_1229);
        fn_800F6464();
    }
    return p;
}
#pragma dont_inline on
M708VEC *fn_1_15130(M708VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_151BC(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline reset
#pragma dont_inline off
void fn_1_151BC(M708VEC *vp)
{
#define v ((M708VEC *)vp)
    M708QENT *it;
    M708QENT *begin;
    M708QENT *dd;
    M708QENT **pd;

    pd = (M708QENT **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        dd = --it;
        M708_DESTROY(dd);
    }
    v->count = 0;
#undef v
}
/* pop: pop_heap then drop the last element. */
void fn_1_15218(M708PQ *q, M708QENT *first, M708QENT *volatile last, u8 *a)
{
    M708PQ *volatile qb;
    volatile s32 m0;
    volatile s32 m1;
    volatile s32 m2;
    M708PQ *volatile qa;
    M708QENT *volatile dv;
    M708QENT *volatile dst;
    M708QENT *volatile r1;
    M708QENT *volatile r2;
    u8 al;
    u8 al2;
    M708QENT *d2;
    M708QENT *p;
    u32 n;
    M708QENT *cur;
    M708QENT **pd;
    M708QENT *buf;
    M708PQ *qc;
    M708QENT **pd2;
    M708QENT *b2;
    s32 n0;
    s32 n1;
    s32 n2;
    M708PQ *qq;

    al2 = al; /* MATCH HACK */
    n0 = last - first;
    n1 = n0;
    n2 = n1;
    n = n2;
    qq = q;
    (void)qq; /* MATCH HACK */
    m0 = 0x0FFFFFFF;
    m1 = m0;
    m2 = m1;
    if ((u32)q->count > (u32)m2) {
        fprintf(&__files[2], lbl_1_data_1214);
        fn_800F6464();
    }
    if (n != 0) {
        pd = &q->data;
        qa = q;
        qb = qa;
        buf = OpNew(n << 4);
        if (buf == 0) {
            fprintf(&__files[2], lbl_1_data_1229);
            fn_800F6464();
        }
        b2 = buf;
        *pd = b2;
        qc = q;
        qc->cap = n;
        pd2 = &q->data;
        dv = *pd2;
        cur = dv;
        for (; first != last; first++) {
            dst = cur;
            p = dst;
            if (p != 0) {
                d2 = p;
                d2->msg = first->msg;
                d2->time = first->time;
                r1 = d2;
                r2 = r1;
                p = r2;
            }
            cur++;
            q->count++;
        }
    }
}
#define q ((M708PQ *)qv)
#undef q
void fn_1_15A9C(M708VEC *qv)
{
#define Q ((M708PQ *)qv)
    M708QENT *e;
    M708QENT **pd;
    M708QENT **pd2;
    M708QENT **pd3;
    u8 *pc;
    M708QENT *last;
    M708QENT *first;
    u8 c;

    c = Q->cmp;
    pc = &c;
    pd = &Q->data;
    last = *pd + Q->count;
    pd2 = &Q->data;
    first = *pd2;
    fn_1_15DC0(first, last, pc);
    pd3 = &Q->data;
    e = *pd3 + --Q->count;
    e = e; // MATCH HACK
#undef Q
}
#pragma dont_inline off
#define M708_QCOPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;

/* Construct (p) from (s): a pointer travels through a chain of temporaries before the copy (placement new + return). */
#define QCONS(a1, a2, a3, a4, d, p, s) \
    a1 = (p); \
    a2 = a1; \
    if (a2 != 0) { \
        d = a2; \
        d->msg = (s)->msg; \
        d->time = (s)->time; \
        a3 = d; \
        a4 = a3; \
        a2 = a4; \
    }

/* vector<M708QENT>::insert(pos, n, value) from the MSL headers; the original keeps every iterator temporary on the stack. */
void fn_1_15398(M708VEC *v, M708QENT *volatile pos, u32 n, M708QENT *val)
{
    M708VEC tmp;
    volatile u32 maxn;
    volatile s32 after;
    M708QENT *volatile p3;
    volatile u32 newCount;
    M708QENT *volatile oldEnd;
    volatile u32 k;
    M708VEC *volatile vv4;
    M708VEC *volatile tpx;
    M708QENT *volatile nb2;
    M708QENT *volatile nbuf;
    M708QENT *volatile dB1;
    M708QENT *volatile dB2;
    M708QENT *volatile qb;
    M708QENT *volatile pb;
    M708QENT *volatile dR1;
    M708QENT *volatile dR2;
    M708QENT *volatile dR3;
    M708QENT *volatile e;
    M708QENT *volatile b0;
    M708QENT *volatile dd;
    volatile s32 sw2;
    volatile s32 sw3;
    M708QENT *volatile itt;
    volatile s32 sw1;
    M708VEC *volatile vv;
    volatile u32 m0;
    volatile u32 m1;
    volatile u32 m2;
    M708VEC *volatile v2;
    volatile u32 cap0;
    void **volatile pd;
    M708QENT *volatile t;
    M708QENT *volatile a1;
    M708QENT *volatile a2;
    M708QENT *volatile a3;
    M708QENT *volatile a4;
    M708QENT *volatile b1;
    M708QENT *volatile b2;
    M708QENT *volatile b3;
    M708QENT *volatile b4;
    M708QENT *volatile c1;
    M708QENT *volatile c2;
    M708QENT *volatile c3;
    M708QENT *volatile c4;
    M708VEC *volatile v3;
    M708VEC *volatile vv4a;
    M708VEC *volatile v5;
    M708VEC *volatile v6;
    volatile u32 cp1;
    M708VEC *volatile tp;
    void **volatile pd2;
    M708QENT *volatile old0;
    void **volatile pd3;
    M708QENT *volatile t3;
    M708QENT *volatile r1;
    M708QENT *volatile r2;
    M708QENT *volatile r3;
    M708QENT *volatile r4;
    M708QENT *volatile s1;
    M708QENT *volatile s2;
    M708QENT *volatile s3;
    M708QENT *volatile s4;
    M708QENT *volatile u1;
    M708QENT *volatile u2;
    M708QENT *volatile u3;
    M708QENT *volatile u4;
    M708QENT *end;
    M708QENT *p;
    M708QENT *q;
    M708QENT *q2;
    M708QENT *val2;
    M708QENT *d1;
    M708QENT *pn;
    M708QENT *dst24;
    M708QENT *src23;
    M708QENT *tailp;
    M708QENT *q3;
    u32 cap;

    if (n == 0) {
        return;
    }
    vv = v;
    m0 = 0x0FFFFFFF;
    m1 = m0;
    m2 = m1;
    maxn = m2;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_125E);
        fn_800F6464();
    }
    v2 = v;
    cap0 = v2->unk0;
    if (v->count + n <= cap0) {
        pd = &v->data;
        t = (M708QENT *)*pd + v->count;
        end = t;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p = end;
            while (n > (u32)after) {
                QCONS(a1, a2, a3, a4, d1, p, val)
                p++;
                n--;
                v->count++;
            }
            q = pos;
            while (q < end) {
                QCONS(b1, b2, b3, b4, dB1, p, q)
                q++;
                p++;
                v->count++;
            }
        } else {
            q2 = end - n;
            p3 = end;
            while (q2 < end) {
                QCONS(c1, c2, c3, c4, dB2, p3, q2)
                q2++;
                p3++;
                v->count++;
            }
            if (end - (after - n) <= val2 && val2 < end) {
                val2 += n;
            }
            pb = end;
            qb = pos + (after - n);
            while (qb > pos) {
                src23 = qb - 1;
                qb = src23;
                dst24 = pb - 1;
                pb = dst24;
                M708_QCOPY(dst24, src23)
            }
        }
        k = n;
        tailp = pos;
        while (k != 0) {
            M708_QCOPY(tailp, val2)
            tailp++;
            k--;
        }
    } else {
        vv4a = v;
        vv4 = vv4a;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = 0;
        newCount = v->count + n;
        v5 = v;
        if ((u32)v5->unk0 != 0) {
            v6 = v;
            cp1 = v6->unk0;
        } else {
            cp1 = 1;
        }
        cap = cp1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        tpx = &tmp;
        nbuf = OpNew(cap << 4);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_1229);
            fn_800F6464();
        }
        nb2 = nbuf;
        tmp.data = nb2;
        tp = &tmp;
        tp->unk0 = cap;
        pn = tmp.data;
        pd2 = &v->data;
        old0 = *pd2;
        q3 = old0;
        pd3 = &v->data;
        t3 = (M708QENT *)*pd3 + v->count;
        oldEnd = t3;
        while (q3 < pos) {
            QCONS(r1, r2, r3, r4, dR1, pn, q3)
            q3++;
            pn++;
            tmp.count++;
        }
        while (n != 0) {
            QCONS(s1, s2, s3, s4, dR2, pn, val)
            pn++;
            n--;
            tmp.count++;
        }
        while (q3 < oldEnd) {
            QCONS(u1, u2, u3, u4, dR3, pn, q3)
            q3++;
            pn++;
            tmp.count++;
        }
        if (&tmp != v) {
            sw1 = tmp.unk0;
            tmp.unk0 = v->unk0;
            v->unk0 = sw1;
            sw2 = (s32)tmp.data;
            tmp.data = v->data;
            v->data = (void *)sw2;
            sw3 = tmp.count;
            tmp.count = v->count;
            v->count = sw3;
        }
        b0 = (M708QENT *)tmp.data;
        e = b0 + tmp.count;
        while (e > b0) {
            itt = e = e - 1;
            itt; // MATCH HACK
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            dd = (M708QENT *)tmp.data;
            OpDelete(dd);
        }
    }
}

#pragma dont_inline on
#pragma dont_inline on
void fn_1_15B20(M708VEC *qv, M708QENT *volatile ent)
{
#define Q ((M708PQ *)qv)
    M708QENT **pd = &Q->data;
    M708QENT *end = *pd + Q->count;
    u8 c;
    u8 *pc;
    M708QENT **pd2;
    M708QENT *last;
    M708QENT **pd3;
    M708QENT *first;

    fn_1_15398(qv, end, 1, ent);
    c = Q->cmp;
    pc = &c;
    pd2 = &Q->data;
    last = *pd2 + Q->count;
    pd3 = &Q->data;
    first = *pd3;
    fn_1_15C98(first, last, pc);
#undef Q
}
#pragma dont_inline reset
void *fn_1_15BB4(M708PQ *v, u8 *volatile cmp, M708PQ *src)
{
    M708QENT **pd1;
    M708QENT **pd2;
    M708QENT **pd3;
    M708QENT **pd4;
    M708PQ *self = v;
    M708PQ *self2 = self;
    M708PQ *srcv = src;
    M708PQ *volatile src2 = srcv;
    u8 *pc1;
    M708QENT *last;
    M708QENT *first;
    u8 *pc2;
    M708QENT *mlast;
    M708QENT *mfirst;
    u8 c2;
    u8 al1;
    u8 c1;

    self2->cap = 0;
    self2->count = 0;
    self2->data = 0;
    c1 = al1;
    pc1 = &c1;
    pd1 = &src->data;
    last = *pd1 + src->count;
    pd2 = &src->data;
    first = *pd2;
    fn_1_15218(self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = &v->data;
    mlast = *pd3 + v->count;
    pd4 = &v->data;
    mfirst = *pd4;
    fn_1_15EE4(mfirst, mlast, pc2);
    return v;
}
#pragma dont_inline off
void fn_1_15C98(M708QENT *first, M708QENT *last, u8 *cmp)
{
    s32 parent;
    s32 n = last - first;
    M708QENT *pp;
    M708QENT *cp;

    if (n >= 2) {
        parent = (--n - 1) / 2;
        pp = first + parent;
        cp = first + n;
        if (QEntGt(pp, cp)) {
            M708QENT tmp;

            QENT_TMP(tmp, cp)
            do {
                QENT_COPY(cp, pp)
                cp = pp;
                if (cp == first) {
                    break;
                }
                parent--;
                parent /= 2;
                pp = first + parent;
            } while (QEntGt(pp, &tmp));
            QENT_COPY(cp, &tmp)
        }
    }
}
/* pop_heap. */
void fn_1_15DC0(M708QENT *first, M708QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    M708QENT t2;
    M708QENT t1;
    u8 *pc;

    if (n >= 2) {
        last--;
        if (n == 2) {
            QENT_TMP(t1, first)
            QENT_COPY(first, last)
            QENT_COPY(last, &t1)
        } else {
            n--;
            QENT_TMP(t2, last)
            QENT_COPY(last, first)
            c = *cmp;
            pc = &c;
            fn_1_1606C(first, n, 0, &t2, pc);
        }
    }
}
/* adjust_heap (sift down), the comparator is unused. */
static inline void M708HeapAdjust(M708QENT *first, s32 len, s32 hole, M708QENT *val, u8 cmp)
{
    u8 *pc = &cmp;

    fn_1_1606C(first, len, hole, val, pc);
}

void fn_1_15EE4(M708QENT *first, M708QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M708QENT *pp;
    M708QENT *cr;
    M708QENT *cl;
    s32 ci;
    s32 child;
    M708QENT *cp;

    if (n >= 2) {
        parent = (n - 2) / 2;
        pp = first + parent;
        ci = (parent + 1) * 2;
        cr = first + ci;
        cl = cr - 1;
        child = ci;
        cp = cr;
        if (ci == n || QEntGt(cr, cl)) {
            child--;
            cp = cl;
        }
        for (;;) {
            if (QEntGt(pp, cp)) {
                M708QENT tmp;

                QENT_TMP(tmp, pp)
                QENT_COPY(pp, cp)
                M708HeapAdjust(first, n, child, &tmp, *cmp);
            }
            if (parent-- == 0) {
                break;
            }
            pp--;
            ci -= 2;
            cr -= 2;
            cl -= 2;
            child = ci;
            cp = cr;
            if (QEntGt(cr, cl)) {
                child--;
                cp = cl;
            }
        }
    }
}
void fn_1_1606C(M708QENT *first, s32 len, s32 hole, M708QENT *val, u8 *cmp)
{
    M708QENT *dst = first + hole;
    s32 child = (hole + 1) * 2;
    M708QENT *cp;

    while (child <= len) {
        cp = first + child;
        if (child == len || QEntGt(cp, cp - 1)) {
            child--;
            cp--;
        }
        if (QEntGt(val, cp)) {
            QENT_COPY(dst, cp)
            dst = cp;
            child++;
            child *= 2;
        } else {
            break;
        }
    }
    QENT_COPY(dst, val)
}
#pragma dont_inline on
void *fn_1_16158(s32 size, void *p)
{
    return p;
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_16160(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}
#pragma dont_inline on
void *fn_1_1619C(M708OBJ *thisP, s32 type)
{
    M708OBJ *base = thisP;
    M708REG *tmp;
    M708REG *reg;

    fn_1_18730((LNODE *)base);
    thisP->vtbl = (void **)lbl_1_data_1280;
    thisP->type = type;
    tmp = lbl_1_bss_40;
    reg = tmp;
    fn_1_16620(reg, thisP);
    return thisP;
}
#pragma dont_inline reset
void *fn_1_16220(LNODE *n, s16 del)
{
    if (n != 0) {
        fn_1_1873C(n, 0);
        if (del > 0) {
            OpDelete(n);
        }
    }
    return n;
}
#pragma dont_inline reset
#pragma dont_inline on
void *fn_1_16278(void *obj, s16 del)
{
    if (obj != 0) {
        ((M708OBJ *)obj)->vtbl = (void **)lbl_1_data_1280;
        if (obj != 0) {
            fn_1_1873C((LNODE *)((LNODE *)obj), 0);
        }
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}
/* Registry ctor: becomes the singleton, builds the three maps. */
M708REG *fn_1_162E4(M708REG *thisP)
{
    M708REG *self;
    REGMAP *pre;
    REGMAP *post;
    u8 types[2];
    u8 pre2[2];
    u8 post2[2];

    lbl_1_bss_40 = thisP;
    self = thisP;
    fn_1_17AD8(&self->types, &types[0], &types[1]);
    pre = &thisP->pre;
    fn_1_180D8(pre, &pre2[0], &pre2[1]);
    post = &thisP->post;
    fn_1_180D8(post, &post2[0], &post2[1]);
    return thisP;
}
#pragma dont_inline on
void fn_1_17AD8(REGMAP *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        REGNODE *r = (REGNODE *)&m->root;
        REGNODE **bp = &m->begin;

        *bp = r;
    }
}
void fn_1_180D8(REGMAP *m, u8 *a, u8 *b)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *a;
    {
        REGNODE *r = (REGNODE *)&m->root;
        REGNODE **bp = &m->begin;

        *bp = r;
    }
}
#pragma dont_inline reset
REGMAP *fn_1_16370(REGMAP *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            REGNODE **r = &m->root;
            REGNODE **p = r;

            if (*p != 0) {
                REGNODE **r2 = &m->root;
                REGNODE **q = r2;

                fn_1_17B18(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on
#pragma cplusplus on
extern "C" void *fn_1_163F4(M708REG *self, s16 del)
{
    /* stack objects, highest slot first */
    REGNODE *it;
    REGNODE *volatile end;
    REGNODE *volatile b1;
    REGNODE *volatile e2;
    REGNODE *volatile e1;
    REGNODE *volatile e0;
    M708OBJ *volatile v1;
    M708OBJ *volatile v2;
    REGNODE **volatile pa;
    REGNODE **volatile qa;
    REGNODE **volatile pb2;
    REGNODE **volatile qb;
    REGNODE **volatile pc;
    REGNODE **volatile qc;
    LNODE *head;
    LNODE *h2;
    M708OBJ *o;
    REGNODE **pb;
    REGPAIR *pp;
    u8 empty;
    REGPAIR *pp2;
    REGNODE **ra;
    REGNODE **sa;
    REGNODE **rb;
    REGNODE **sb;
    REGNODE **rc;
    REGNODE **sc;
    REGNODE *b0;

    if (self != 0) {
        pb = &self->types.begin;
        b0 = *pb;
        b1 = b0;
        it = b1;
        e0 = (REGNODE *)&self->types.root;
        e1 = e0;
        e2 = e1;
        end = e2;
        while (it != end) {
            pp = &it->pair;
            head = (LNODE *)pp->val;
            goto test;
            do {
                v1 = (M708OBJ *)head->prev;
                v2 = v1;
                o = v2;
                if (o != 0) {
                    o = (M708OBJ *)((M708VNode *)o)->vdtor(1);
                }
            test:
                empty = 0;
                if (head->next == head && head->next == head->prev) {
                    empty = 1;
                }
            } while (!empty);
            pp2 = &it->pair;
            h2 = (LNODE *)pp2->val;
            if (h2 != 0) {
                fn_1_1873C(h2, 0);
                OpDelete(h2);
            }
            fn_1_12258(&it);
        }
        if (&self->post != 0) {
            if (&self->post != 0) {
                pa = &self->post.root;
                ra = pa;
                if (*ra != 0) {
                    qa = &self->post.root;
                    sa = qa;
                    fn_1_17B18(&self->post, *sa);
                }
            }
        }
        if (&self->pre != 0) {
            if (&self->pre != 0) {
                pb2 = &self->pre.root;
                rb = pb2;
                if (*rb != 0) {
                    qb = &self->pre.root;
                    sb = qb;
                    fn_1_17B18(&self->pre, *sb);
                }
            }
        }
        if (self != 0) {
            if (self != 0) {
                pc = &self->types.root;
                rc = pc;
                if (*rc != 0) {
                    qc = &self->types.root;
                    sc = qc;
                    fn_1_17518(&self->types, *sc);
                }
            }
        }
        if (self != 0) {
            lbl_1_bss_40 = 0;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset
#pragma dont_inline on
void fn_1_16620(M708REG *reg, M708OBJ *obj)
{
    REGINS ins;
    REGPAIR pair;
    REGITER it;
    REGITER found;
    s32 key;
    REGNODE *volatile end;
    volatile s32 tmpk;
    LNODE *volatile hv;
    REGINS *pi;
    LNODE *head;
    LNODE *h2;
    REGPAIR *pp;
    LNODE *lst;
    s32 kt2;
    LNODE *h3;
    REGNODE *e2;
    s32 kt;
    REGNODE **e1;

    kt = obj->type;
    key = kt;
    fn_1_17094(&found.n, &reg->types, &key);
    it = found;
    e1 = &reg->types.root;
    e2 = (REGNODE *)e1;
    end = e2;
    if (it.n == end) {
        head = OpNew(8);
        if (head != 0) {
            h2 = head;
            fn_1_18730(h2);
            h3 = h2;
            head = h3;
        }
        hv = head;
        kt2 = obj->type;
        tmpk = kt2;
        pair.key = tmpk;
        pair.val = hv;
        fn_1_17984(&ins, &reg->types, &pair);
        pi = &ins;
        it.n = pi->it;
    }
    pp = &it.n->pair;
    lst = (LNODE *)pp->val;
    (void)obj; // MATCH HACK
    fn_1_187F4((LNODE *)obj, lst);
}
#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline reset
/* MATCH HACK */
asm void fn_1_16708(void *volatile obj)
{
    nofralloc
    stwu r1, -0x10(r1)
    mflr r0
    stw r0, 0x14(r1)
    stw r3, 0x8(r1)
    lwz r3, 0x8(r1)
    lwz r12, 0x8(r3)
    lwz r12, 0xc(r12)
    mtctr r12
    bctrl
    lwz r0, 0x14(r1)
    mtlr r0
    addi r1, r1, 0x10
    blr
}
#define NODE REGNODE
#define PAIRF pair
#define TREE_SELF fn_1_17518
#define TREE_A fn_1_17980
#define TREE_P fn_1_18700
#define TREE_R fn_1_17978
#define TREE_D fn_1_186D8
#define TREE_X1 fn_1_186CC
#define TREE_X2 fn_1_186C8
#pragma dont_inline off
static REGNODE **RegRoot(REGMAP *m)
{
    return &m->root;
}
/* std::less<s32>. */
static u8 RegLess(u8 *self, s32 a, s32 b)
{
    u8 *volatile sv = self;

    return a < b;
}

#pragma dont_inline on
/* Collects the objects of a type into out (a vector of pointers). */
LNODE *fn_1_16C68(s32 key)
{
    M708REG *reg;
    REGPAIR *pp;
    REGNODE *e1;
    M708REG *a;
    M708REG *b;
    REGNODE *e0;
    REGNODE *volatile it;
    REGNODE *found;
    REGNODE *volatile end;

    a = lbl_1_bss_40;
    b = a;
    reg = b;
    fn_1_17094(&found, &reg->types, &key);
    it = found;
    e0 = (REGNODE *)&reg->types.root;
    e1 = e0;
    end = e1;
    if (it == end) {
        return NULL;
    }
    pp = &it->pair;
    return (LNODE *)pp->val;
}
s32 fn_1_16CF4(s32 key)
{
    REGNODE *volatile end;
    REGNODE *found;
    REGNODE *volatile it;
    s32 keyc;
    LNODE *volatile t1;
    LNODE *volatile t2;
    struct { LNODE *n; } hd;
    LNODE *lst;
    LNODE *p;
    s32 n;
    LNODE *head;
    M708REG *tmp3;
    LNODE *q;
    REGPAIR *pp;
    M708REG *reg;
    M708REG *r23;
    REGNODE *e2;
    M708REG *tmp;
    M708REG *tmp2;
    REGNODE *e1;
    LNODE *p1;
    LNODE *p2;

    keyc = key;
    tmp = lbl_1_bss_40;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_17094(&found, &reg->types, &keyc);
    it = found;
    r23 = tmp3;
    e1 = (REGNODE *)&r23->types.root;
    e2 = e1;
    end = e2;
    if (it == end) {
        head = NULL;
    } else {
        pp = &it->pair;
        head = (LNODE *)pp->val;
    }
    lst = head;
    if (lst == 0) {
        return 0;
    }
    n = 0;
    p1 = lst->next;
    p2 = p1;
    p = p2;
    goto check;
    do {
        n++;
        q = p;
        t1 = q->next;
        t2 = t1;
        p = t2;
    check:
        hd.n = lst; /* the list's end(): the head node, built again for each compare */
    } while (p != hd.n);
    return n;
}
void fn_1_16DE8(s32 key, M708INTVEC *out)
{
    struct { LNODE *n; } cur;
    REGNODE *volatile end;
    REGNODE *found;
    REGNODE *volatile it;
    s32 keyc;
    LNODE *volatile t1;
    LNODE *volatile t2;
    LNODE *volatile hd;
    s32 *volatile pos;
    LNODE *volatile t1b;
    LNODE *volatile t2b;
    LNODE *q;
    LNODE *lst;
    LNODE *head;
    M708REG *tmp3;
    LNODE *q2;
    REGPAIR *pp;
    s32 **pd;
    LNODE *hd2;
    M708REG *reg;
    M708REG *r23;
    REGNODE *e2;
    M708REG *tmp;
    M708REG *tmp2;
    REGNODE *e1;

    out->count = 0;
    keyc = key;
    tmp = lbl_1_bss_40;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_17094(&found, &reg->types, &keyc);
    it = found;
    r23 = tmp3;
    e1 = (REGNODE *)&r23->types.root;
    e2 = e1;
    end = e2;
    if (it == end) {
        head = NULL;
    } else {
        pp = &it->pair;
        head = (LNODE *)pp->val;
    }
    lst = head;
    if (lst != 0) {
        q = lst;
        t1 = q->next;
        t2 = t1;
        cur.n = t2;
        hd = q;
        hd2 = hd;
        while (cur.n != hd2) {
            pd = &out->data;
            pos = *pd + out->count;
            VecInsert(out, pos, 1, (s32 *)&cur.n);
            q2 = cur.n;
            t1b = q2->next;
            t2b = t1b;
            cur.n = t2b;
        }
    }
}
#pragma dont_inline reset
/* Map lookup: *out = the node with the key, or end() (&m->root). The original returns the iterator slot. */
REGMAP *fn_1_16F18(REGMAP *m, s16 del)
{
    if (m != 0) {
        REGNODE **r = &m->root;
        REGNODE **p = r;

        if (*p != 0) {
            REGNODE **r2 = &m->root;
            REGNODE **q = r2;

            fn_1_17B18(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
REGMAP *fn_1_16F94(REGMAP *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            REGNODE **r = &m->root;
            REGNODE **p = r;

            if (*p != 0) {
                REGNODE **r2 = &m->root;
                REGNODE **q = r2;

                fn_1_17518(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
REGMAP *fn_1_17018(REGMAP *m, s16 del)
{
    if (m != 0) {
        REGNODE **r = &m->root;
        REGNODE **p = r;

        if (*p != 0) {
            REGNODE **r2 = &m->root;
            REGNODE **q = r2;

            fn_1_17518(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
void fn_1_17094(REGNODE **volatile out, REGMAP *m, s32 *key)
{
    u8 *volatile c;
    u8 *volatile c2;
    u8 *volatile c1;
    REGNODE *volatile e;
    REGNODE **volatile ot;
    REGNODE **volatile otb;
    REGNODE *cur;
    REGNODE *best;
    REGNODE **ob;
    REGNODE **o;
    REGNODE **rp;
    REGNODE **o2;
    REGNODE **volatile *po;
    REGNODE **o2b;
    REGNODE *e2;
    REGNODE **ra;
    REGNODE **ba;
    u8 *cp;
    REGNODE **ea;

    ra = &m->root;
    rp = ra;
    cur = *rp;
    ba = &m->root;
    best = (REGNODE *)ba;
    while (cur != 0) {
        cp = &m->cmp;
        c = cp;
        if ((u8)(cur->pair.key < *key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    ea = &m->root;
    if (best == (REGNODE *)ea || (c1 = &m->cmp, c2 = c1, (u8)(*key < best->pair.key) != 0)) {
        e = (REGNODE *)&m->root;
        e2 = e;
        o = out;
        *o = e2;
        ot = o;
        o2 = ot;
        (void)o2; /* MATCH HACK */
        (void)o2;
        po = (REGNODE ***)&out;
        /* MATCH HACK */
        (void)po;
        (void)po;
        asm { opword 0x80790000 }
    } else {
        ob = out;
        *ob = best;
        otb = ob;
        o2b = otb;
        (void)o2b; /* MATCH HACK */
    }
}
#pragma dont_inline on
#pragma dont_inline on
void fn_1_17518(REGMAP *m, REGNODE *volatile n)
{
    if (n->left != 0) {
        REGNODE *a = n->left;
        TREE_ERASE1(a)
    }
    if (n->right != 0) {
        REGNODE *a = n->right;
        TREE_ERASE1(a)
    }
    (void)n;
    OpDelete(n);
}
#pragma dont_inline reset
#undef NODE
#undef PAIRF
#undef TREE_SELF
#undef TREE_A
#undef TREE_P
#undef TREE_R
#undef TREE_D
#undef TREE_X1
#undef TREE_X2
void *fn_1_17978(void *p)
{
    return (u8 *)p + 4;
}
void *fn_1_17980(void *p)
{
    return p;
}
#define NODE REGNODE
#define PAIRF pair
#define TREE_SELF fn_1_17B18
#define TREE_A fn_1_17F80
#define TREE_P fn_1_1872C
#define TREE_R fn_1_17F78
#define TREE_D fn_1_18704
#define TREE_X1 fn_1_186D4
#define TREE_X2 fn_1_186D0
#pragma dont_inline off
/* map::insert(pair): returns the node and whether it was new. */
static u8 RegLessR(u8 *self, s32 *a, s32 *b)
{
    u8 *volatile sv = self;

    return *a < *b;
}

REGINS *fn_1_17984(REGINS *out, REGMAP *m, REGPAIR *pair)
{
    REGNODE *pred = NULL;
    REGNODE **ra = &m->root;
    REGNODE *parent = (REGNODE *)ra;
    u8 left;
    u8 upd;
    REGNODE **cr = &m->root;
    REGNODE **cr2 = cr;
    REGNODE *cur = *cr2;
    REGNODE *volatile vt;
    REGNODE *volatile vp;
    u8 *cp;
    u8 *volatile c;
    u8 *cp2;
    u8 *volatile c2;

    left = 1;
    upd = 1;
    while (cur != 0) {
        parent = cur;
        cp = &m->cmp;
        c = cp;
        if ((u8)(pair->key < cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || (cp2 = &m->cmp, c2 = cp2, (u8)(pred->pair.key < pair->key) != 0)) {
        cur = fn_1_18118(m, parent, left, upd, pair);
        vt = cur;
        out->it = vt;
        out->ok = (u8)(lbl_1_data_129E & 0xFF); /* MATCH HACK */
        return out;
    }
    vp = pred;
    out->it = vp;
    out->ok = (u8)(lbl_1_data_129F & 0xFF); /* MATCH HACK */
    return out;
}
#pragma dont_inline on
#pragma dont_inline on
void fn_1_17B18(REGMAP *m, REGNODE *volatile n)
{
    if (n->left != 0) {
        REGNODE *a = n->left;
        TREE_ERASE1(a)
    }
    if (n->right != 0) {
        REGNODE *a = n->right;
        TREE_ERASE1(a)
    }
    (void)n;
    OpDelete(n);
}
#pragma dont_inline reset
#undef NODE
#undef PAIRF
#undef TREE_SELF
#undef TREE_A
#undef TREE_P
#undef TREE_R
#undef TREE_D
#undef TREE_X1
#undef TREE_X2
void *fn_1_17F78(void *p)
{
    return (u8 *)p + 4;
}
void *fn_1_17F80(void *p)
{
    return p;
}
#pragma dont_inline on
REGNODE *fn_1_18118(REGMAP *m, REGNODE *parent, volatile u8 left, volatile u8 upd, REGPAIR *pair)
{
    REGNODE *n;
    REGNODE *n2;
    REGNODE *n3;
    REGMAP *ms;
    s32 maxn = -1;
    u32 sz;

    ms = m;
    sz = ms->size;
    if (sz > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_12D7);
        fn_800F6464();
    }
    {
        REGNODE **ra = &m->root;
        REGNODE **volatile rv = ra;
    }
    n = OpNew(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_12BD);
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        REGPAIR *volatile dst = &n3->pair;
        REGPAIR *d = dst;

        if (d != 0) {
            REGPAIR *d2 = d;
            REGPAIR *volatile r1;
            REGPAIR *volatile r2;

            d2->key = pair->key;
            d2->val = pair->val;
            r1 = d2;
            r2 = r1;
            d = r2;
        }
        (void)d; // MATCH HACK
    }
    n3->left = n3->right = NULL;
    n3->parent = (u32)parent | (n3->parent & 1);
    if (left != 0) {
        parent->left = n3;
    } else {
        parent->right = n3;
    }
    {
        s32 *sp = &m->size;

        (*sp)++;
    }
    {
        REGNODE **volatile rp = &m->root;
        REGNODE **r = rp;

        fn_1_B9C4((SPRNODE *)n3, (SPRNODE *)*r);
    }
    if (upd != 0) {
        REGNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}
#pragma dont_inline reset
void *fn_1_18524(void *obj, s16 del)
{
    if (obj != 0) {
        lbl_1_bss_40 = NULL;
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}
/* for_each over a live list: moves each node to a temp list and back, calling fn(node) in
 * between. */
void fn_1_18580(LNODE *list, void (*fn)(void *obj))
{
    u8 e1 = 0;
    u8 e2;

    if (list->next == list && list->next == list->prev) {
        e1 = 1;
    }
    if (e1 == 0) {
        LNODE tmp;
        LNODE *t = &tmp;

        fn_1_18730(t);
        fn_1_18824(list, &tmp);
        goto check;
    body: {
        LNODE *a = tmp.next;
        LNODE *b = a;
        LNODE *n = b;

        fn_1_187A0(n);
        fn_1_187F4(n, list);
        fn(n);
    }
    check:
        e2 = 0;
        if (tmp.next == &tmp && tmp.next == tmp.prev) {
            e2 = 1;
        }
        if (e2 == 0) {
            goto body;
        }
        fn_1_1873C(&tmp, 0);
    }
}
void *fn_1_18670(LNODE *n, s16 del)
{
    if (n != 0) {
        fn_1_1873C(n, 0);
        if (del > 0) {
            OpDelete(n);
        }
    }
    return n;
}
void fn_1_186C8(void *p)
{
}
void fn_1_186CC(void *p)
{
}
void fn_1_186D0(void *p)
{
}
void fn_1_186D4(void *p)
{
}
#pragma dont_inline on
void fn_1_186D8(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}
#pragma dont_inline reset
void fn_1_18700(void *alloc, void *p)
{
}
#pragma dont_inline on
void fn_1_18704(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}
#pragma dont_inline reset
void fn_1_1872C(void *alloc, void *p)
{
}
#pragma dont_inline on
void fn_1_18730(LNODE *n)
{

    n->next = n;
    n->prev = n;
}
#pragma dont_inline reset
#pragma dont_inline on
void *fn_1_1873C(LNODE *n, s16 del)
{
    if (n != 0) {
        n->next->prev = n->prev;
        n->prev->next = n->next;
        if (del > 0) {
            OpDelete(n);
        }
    }
    return n;
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_187A0(LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}
#pragma dont_inline reset
void fn_1_187C4(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}
#pragma dont_inline on
void fn_1_187F4(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}
#pragma dont_inline reset
void fn_1_18824(LNODE *thisP, LNODE *other)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LNODE *o = other;
        LNODE *first = thisP->next;
        LNODE *last = thisP->prev;

        thisP->next = thisP;
        thisP->prev = thisP;
        first->prev = o->prev;
        last->next = o;
        o->prev->next = first;
        o->prev = last;
    }
}
void fn_1_188AC(LNODE *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->prev->next = NULL;
        n = fn_1_18964(cmp, (LSN *)thisP->next);
        thisP->next = (LNODE *)n;
        p = thisP;
        while (n != 0) {
            ((LNODE *)n)->prev = p;
            p = (LNODE *)n;
            n = n->next;
        }
        thisP->prev = p;
        p->next = thisP;
    }
}
#pragma dont_inline on
LSN *fn_1_1900C(LSN *a)
{
    LSN *fast = a->next;

    if (fast != 0) {
        fast = fast->next;
    }
    while (fast != 0) {
        a = a->next;
        fast = fast->next;
        if (fast != 0) {
            fast = fast->next;
        }
    }
    fast = a->next;
    a->next = NULL;
    return fast;
}
LSN *fn_1_19060(LSNCMP cmp, LSN *a, LSN *b);
#pragma dont_inline reset
#pragma dont_inline off
LSN *fn_1_18964(LSNCMP cmp, LSN *head);
#pragma cplusplus on
/* The list node as the sort sees it (MP6 framework linknode): the links alone are the base of the node. */
struct M708SortNode;
struct M708SortLinks {
    M708SortNode *next;
};
struct M708SortNode : M708SortLinks {};

/* Merge sort of a 0-terminated chain: split, sort both halves, merge. */
extern "C" LSN *fn_1_18964(LSNCMP cmp, LSN *head)
{
    M708SortLinks *first;
    M708SortLinks *second;

    if (head == 0) {
        return 0;
    }
    if (static_cast<M708SortNode *>((M708SortLinks *)head)->next == 0) {
        return head;
    }
    first = (M708SortLinks *)head;
    second = (M708SortLinks *)fn_1_1900C((LSN *)first);
    first = (M708SortLinks *)fn_1_18964(cmp, (LSN *)first);
    second = (M708SortLinks *)fn_1_18964(cmp, (LSN *)second);
    return fn_1_19060(cmp, (LSN *)static_cast<M708SortNode *>(first), (LSN *)static_cast<M708SortNode *>(second));
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline on
LSN *fn_1_19060(LSNCMP cmp, LSN *a, LSN *b)
{
    struct {
        LSN *next;
        LSN *prev;
    } head;
    LSN **tail = &head.next;

    while (a != 0 && b != 0) {
        if (cmp(a, b) != 0) {
            *tail = a;
            tail = &a->next;
            a = a->next;
        } else {
            *tail = b;
            tail = &b->next;
            b = b->next;
        }
    }
    if (a == 0) {
        *tail = b;
    } else {
        *tail = a;
    }
    return head.next;
}
#pragma dont_inline reset
GAMESHELL *GameShell_ctor(GAMESHELL *thisP)
{
    s32 i;

    ShellInst = thisP;
    thisP->vtbl = &ShellBaseVtbl;
    thisP->mode = 0;
    thisP->retHis = 1;
    ThreadBaseNop();
    for (i = 0; i < 8; i++) {
        thisP->winner[i] = -1;
    }
    return thisP;
}
#pragma dont_inline on
GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = &ShellBaseVtbl;
        if (MgDataTbl[GwSystem.mgNo].type != MG_TYPE_BATTLE) {
            GAMESHELL *s = ShellInst;
            GAMESHELL *s2 = s;
            GAMESHELL *s3 = s2;
            s32 i;

            for (i = 0; i < 8; i++) {
                s32 player = s3->winner[i];

                if (player >= 0 && !_CheckFlag(0x10010)) {
                    GwPlayer[player].mgCoinBonus = 10;
                }
            }
        }
        if (thisP != 0) {
            ShellInst = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline on
#pragma cplusplus on
extern "C" void GameShell_Start(GAMESHELL *shell, s32 objMax, s32 prio)
{
    OMOBJMAN *objMan = omInitObjMan(objMax, prio);

    omGameSysInit(objMan);
    ((GameShellV *)shell)->setup(objMan);
    omAddObjEx(objMan, 0, 0, 0, -1, GameShell_ObjFunc);
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma cplusplus on
extern "C" void GameShell_StartActor(GAMESHELL *shell)
{
    OMOBJMAN *objMan = MgActorObjectSetup();

    ((GameShellV *)shell)->setup(objMan);
    omAddObjEx(objMan, 0, 0, 0, -1, GameShell_ObjFunc);
}
#pragma cplusplus reset
void GameShell_SetNoFade(void)
{
    ShellNoFade = 1;
}
GAMESHELL *ShellGet(void)
{
    return ShellInst;
}
void GameShell_ObjFunc(OMOBJ *obj)
{
    if (omSysExitReq != 0 && !WipeCheckEnd()) {
        WipeFadeOut();
        if (ShellNoFade == 0) {
            HuAudFadeOut(1000);
        }
        obj->objFunc = GameShell_ExitObjFunc;
    } else {
        GAMESHELL *shell = ShellGet();

        GameShell_IsFinal(shell);
    }
}
#pragma cplusplus on
extern "C" void GameShell_IsFinal(GAMESHELL *shell)
{
    s32 done;

    ((GameShellV *)shell)->update();
    done = 0;
    if (shell->mode > 0 && --shell->mode == 0) {
        done = 1;
    }
}
#pragma cplusplus reset
void GameShell_ShowRecord(s32 record)
{
    if (!_CheckFlag(0x10010)) {
        GAMESHELL *s = ShellInst;
        GAMESHELL *s2 = s;
        GAMESHELL *shell = s2;
        shell->mesId = GMesCreate(14, record);

        HuAudJinglePlay(0x67);
    }
}
#pragma dont_inline on
void WipeFadeIn(void)
{
    WipeCreate(1, 5, 60);
}
#pragma dont_inline reset
#pragma dont_inline on
void WipeFadeOut(void)
{
    WipeCreate(2, 0, 60);
}
#pragma dont_inline reset
#pragma dont_inline on
void GameShell_Finish(void)
{
    ShellExitNormal = 1;
    omSysExitReq = 1;
}
#pragma dont_inline reset
void fn_1_19AA4(void)
{
}
#pragma dont_inline on
void GameShell_FadeOutWait(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
    while (WipeCheckEnd()) {
        ThreadYield(thread, 0);
    }
}
#pragma dont_inline reset
#pragma dont_inline on
void GameShell_FadeInWait(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(1, 5, 60);
    while (WipeCheckEnd()) {
        ThreadYield(thread, 0);
    }
}
#pragma dont_inline reset
GAMESHELL *GameShell_Release(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        ShellInst = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
void GameShell_InitTimes(void)
{
    ShellTimeA = SecToFrames(2);
    ShellTimeB = (s32)SecToFramesF(3.5);
    ShellTimeC = (s32)SecToFramesF(3.5);
}
void fn_1_19C44(void)
{
}
#pragma dont_inline off
void fn_1_19C48(M708MODELREC *thisP)
{
    if (lbl_1_bss_E0 != 0) {
        fn_1_1A20C(thisP, 0x4000);
    }
    if (lbl_1_bss_E1 != 0) {
        fn_1_1A20C(thisP, 0x40000040);
        fn_1_1A20C(thisP, 0x40000001);
    }
}
#pragma dont_inline reset
#pragma dont_inline off
M708MODELREC *fn_1_19CC4(M708MODELREC *thisP, void *data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->model = id;
    fn_1_19C48(thisP);
    return thisP;
}
#pragma dont_inline reset
#pragma dont_inline on
M708MODELREC *fn_1_19D60(M708MODELREC *thisP, s32 dataNum)
{

    thisP->model = -1;
    fn_1_19DA4(thisP, dataNum);
    return thisP;
}
#pragma dont_inline reset
#pragma dont_inline off
void *fn_1_19E44(M708MODELREC *thisP, void *fn)
{
    s16 id = Hu3DHookFuncCreate(fn);

    thisP->model = id;
    fn_1_19C48(thisP);
    return thisP;
}
#pragma dont_inline reset
s32 fn_1_19EE0(s32 n)
{
    s32 flag = 0;

    switch (n) {
    case 0:
        flag = 1;
        break;
    case 1:
        flag = 2;
        break;
    case 2:
        flag = 4;
        break;
    case 3:
        flag = 8;
        break;
    case 4:
        flag = 0x10;
        break;
    }
    return flag;
}
#pragma dont_inline off
M708MODELREC *fn_1_1A060(M708MODELREC *thisP, M708MODELREC *volatile src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_19C48(thisP);
    return thisP;
}
#pragma dont_inline reset
#pragma dont_inline on
M708MODELREC *fn_1_1A110(M708MODELREC *thisP, M708MODELREC *src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    if (lbl_1_bss_E0 != 0) {
        fn_1_1A20C(thisP, 0x4000);
    }
    if (lbl_1_bss_E1 != 0) {
        fn_1_1A20C(thisP, 0x40000040);
        fn_1_1A20C(thisP, 0x40000001);
    }
    return thisP;
}
#pragma dont_inline reset
#pragma dont_inline on
s16 fn_1_1A1C4(M708MODELREC *thisP, s16 id)
{

    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    return thisP->model = id;
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_1A20C(M708MODELREC *thisP, s32 attr)
{
    Hu3DModelAttrSet(thisP->model, attr);
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_1A244(M708MODELREC *thisP, s32 attr)
{
    Hu3DModelAttrReset(thisP->model, attr);
}
#pragma dont_inline reset
u32 fn_1_1A27C(M708MODELREC *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->model);
}
void fn_1_1A2B0(M708MODELREC *thisP, f32 *src)
{
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}
#pragma dont_inline on
void fn_1_1A32C(M708MODELREC *thisP, Vec *v)
{

    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}
#pragma dont_inline reset
Vec *fn_1_1A374(M708MODELREC *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}
void fn_1_1A3BC(M708MODELREC *thisP, Vec *v)
{

    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}
Vec *fn_1_1A404(M708MODELREC *thisP, Vec *v)
{
    Hu3DModelRotGet((s16)thisP->model, v);
    return v;
}
void fn_1_1A44C(M708MODELREC *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->model, 0.0f, y, 0.0f);
}
f32 fn_1_1A49C(M708MODELREC *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}
void fn_1_1A4D8(M708MODELREC *thisP, Vec *v)
{

    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
}
void fn_1_1A520(M708MODELREC *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->model, s, s, s);
}
void fn_1_1A568(M708MODELREC *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->model, lvl);
}
#pragma dont_inline on
void fn_1_1A5A0(M708MODELREC *thisP, s16 layer)
{

    Hu3DModelLayerSet(thisP->model, layer);
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_1A5D8(M708MODELREC *thisP, u16 bit)
{

    Hu3DModelCameraSet(thisP->model, bit);
}
#pragma dont_inline reset
u8 fn_1_1A610(M708MODELREC *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}
#pragma dont_inline on
void fn_1_1A65C(M708MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)thisP->model, objName);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}
#pragma dont_inline reset
#pragma dont_inline on
s32 fn_1_1A6C4(M708MODELREC *thisP, u8 dynamicF)
{
    Hu3DModelLightInfoSet(thisP->model, (u8)!dynamicF);
}
#pragma dont_inline reset
void fn_1_1A708(M708MODELREC *thisP, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[thisP->model];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}
void fn_1_1A74C(M708MODELREC *thisP, void *p)
{

    Hu3DData[thisP->model].hookData = p;
}
Mtx *fn_1_1A76C(M708MODELREC *thisP)
{
    return &Hu3DData[thisP->model].mtx;
}
void fn_1_1A78C(M708MODELREC *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->model].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);

}
void fn_1_1A7F4(M708MODELREC *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}
#pragma dont_inline on
M708NODE *fn_1_1A838(M708MODELREC *thisP, const char *name)
{
    M708NODE *obj = (M708NODE *)Hu3DModelObjPtrGet((s16)thisP->model, (char *)name);

    return obj;
}
#pragma dont_inline reset
void fn_1_1AC94(M708MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}
void fn_1_1ACF8(M708MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}
void fn_1_1ADBC(M708MODELREC *thisP, char *objName)
{
    Hu3DModelShadowMapObjSet(thisP->model, objName);
}
void fn_1_1ADF4(M708MODELREC *thisP)
{
    Hu3DModelShadowMapReset(thisP->model);
}
void fn_1_1AE24(M708MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}
void fn_1_1AE88(M708MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}
void fn_1_1AEE8(M708MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}
void fn_1_1AF48(M708MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    HSF_TRANSFORM *t;

    obj->flags |= 0x400;
    t = &obj->mesh.base;
    t->scale.x = 0.0f;
    t->scale.y = 0.0f;
    t->scale.z = 0.0f;
}
void fn_1_1AFDC(M708MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    HSF_TRANSFORM *t;

    obj->flags &= ~0x400;
    t = &obj->mesh.base;
    t->scale.x = 1.0f;
    t->scale.y = 1.0f;
    t->scale.z = 1.0f;
}
Vec *fn_1_1B070(M708MODELREC *thisP, char *objName, Vec *out)
{

    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}
void fn_1_1B0C0(M708MODELREC *thisP, f32 time)
{
    Hu3DMotionTimeSet(thisP->model, time);
}
void fn_1_1B0F8(M708MODELREC *thisP, f32 time)
{
    Hu3DMotionOverlayTimeSet(thisP->model, time);
}
#pragma dont_inline on
void fn_1_1B130(M708MODELREC *thisP, f32 time)
{
    Hu3DMotionShapeTimeSet(thisP->model, time);
}
#pragma dont_inline reset
void fn_1_1B168(M708MODELREC *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}
#pragma dont_inline on
f32 fn_1_1B1E0(M708MODELREC *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - 1.0f;
    }
    return t;
}
#pragma dont_inline reset
f32 fn_1_1B264(M708MODELREC *thisP)
{
    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}
f32 fn_1_1B298(M708MODELREC *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}
#pragma dont_inline on
f32 fn_1_1B2CC(M708MODELREC *thisP)
{
    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}
#pragma dont_inline reset
#pragma dont_inline on
f32 fn_1_1B300(M708MODELREC *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}
#pragma dont_inline reset
#pragma dont_inline on
f32 fn_1_1B334(M708MODELREC *thisP)
{
    return Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_1B368(M708MODELREC *thisP, f32 speed, u8 inFrames)
{
    f64 s;
    f32 sf;
    s32 i;

    if (inFrames != 0) {
        s = 0.016666666666666666 * (60.0f * speed);
    } else {
        s = speed;
    }
    sf = s;
    Hu3DMotionSpeedSet(thisP->model, sf);
    Hu3DMotionShiftSpeedSet(thisP->model, sf);
    for (i = 0; i < 4; i++) {
        if (Hu3DData[thisP->model].motIdCluster[i] >= 0) {
            Hu3DMotionClusterSpeedSet(thisP->model, i, sf);
        }
    }
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_1B470(M708MODELREC *thisP, f32 speed, u8 inFrames)
{
    f64 s;

    if (inFrames != 0) {
        s = 0.016666666666666666 * (60.0f * speed);
    } else {
        s = speed;
    }
    {
        s16 id = (s16)thisP->model;

        Hu3DMotionShapeSpeedSet(id, s);
    }
}
#pragma dont_inline reset
#pragma dont_inline on
u8 fn_1_1B510(M708MODELREC *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}
#pragma dont_inline reset
u8 fn_1_1B6A0(M708MODELREC *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}
#pragma dont_inline on
void fn_1_1B6E4(M708MODELREC *thisP)
{
    Hu3DMotionCalc(thisP->model);
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_1B714(M708MODELREC *thisP)
{
    Hu3DMotionOverlayReset(thisP->model);
}
#pragma dont_inline reset
void fn_1_1B744(M708MODELREC *thisP, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(thisP->model, objName, attr);
}
void fn_1_1B784(M708MODELREC *thisP, char *objName, s16 hookModel)
{
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}
#pragma dont_inline on
void fn_1_1B7C4(M708MODELREC *thisP)
{
    Hu3DModelHookReset(thisP->model);
}
#pragma dont_inline reset
void fn_1_1B7F4(M708MODELREC *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}
void fn_1_1B848(void)
{
    lbl_1_bss_E0 = 1;
}
void fn_1_1B85C(void)
{
    lbl_1_bss_E1 = 1;
}
void *fn_1_1B8DC(M708VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_1C784(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
void *fn_1_1B93C(M708VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1C784(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
/* Loads the joint motion data for key and caches it. */
void fn_1_1BA8C(M708MOTMODEL *c, u32 key)
{
    void **pd;
    void *d;
    s16 mot;
    u32 k2;
    s16 m2;
    s16 mid;
    M708MOTENT *pos;
    M708MOTENT ent;

    d = HuDataSelHeapReadNum(key, 0x10000000, 2);
    mid = (s16)c->model;
    mot = Hu3DJointMotion(mid, d);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M708MOTENT *)*pd + c->motions.count;
    fn_1_1C14C(&c->motions, pos, 1, &ent);
}
/* Switches to the cached motion for key; attr bits 0x40000007 are set, the rest reset. */
void fn_1_1BBEC(M708MOTMODEL *c, u32 key, s32 attr)
{
    s16 mot;
    s16 t;
    s16 cur;
    u32 setBits;
    u32 resetBits;
    s16 e0;
    s16 mdl;
    s16 e1;
    s16 e2;

    e0 = (s16)(s32)c->model;
    if (Hu3DMotionEndCheck(e0)) {
        t = -1;
    } else {
        mdl = (s16)(s32)c->model;
        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    mot = fn_1_1BFD0(c, key);
    if (mot != cur) {
        e1 = (s16)(s32)c->model;
        Hu3DMotionSet(e1, (s16)mot);
        e2 = (s16)(s32)c->model;
        Hu3DMotionSpeedSet(e2, lbl_1_rodata_718);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_1A244((M708MODELREC *)c, resetBits);
        fn_1_1A20C((M708MODELREC *)c, setBits);
    }
}
/* Blends into the cached motion for key unless it is already current or being shifted to. */
void fn_1_1BCE0(M708MOTMODEL *c, u32 key, f32 a, f32 b, u32 flags)
{
    s16 shift;
    s16 mot;
    s16 t;
    s16 sel;
    s16 cur;
    s16 target;
    s16 e0;
    s16 mdl;
    s16 e2;
    s16 e3;
    s16 e4;

    e0 = (s16)(s32)c->model;
    if (Hu3DMotionEndCheck(e0)) {
        t = -1;
    } else {
        mdl = (s16)(s32)c->model;
        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    e2 = (s16)(s32)c->model;
    shift = Hu3DMotionShiftIDGet(e2);
    if (shift > 0) {
        sel = shift;
    } else {
        sel = cur;
    }
    target = sel;
    mot = fn_1_1BFD0(c, key);
    if (mot != target) {
        fn_1_1A20C((M708MODELREC *)c, 0x40000002);
        e3 = (s16)(s32)c->model;
        Hu3DMotionShiftSet(e3, (s16)mot, b, a, flags);
        e4 = (s16)(s32)c->model;
        Hu3DMotionShiftSpeedSet(e4, lbl_1_rodata_718);
    }
}
void fn_1_1BDF4(M708MOTMODEL *c, u32 key)
{
    s16 mdl = (s16)(s32)c->model;
    s16 mdl2;

    Hu3DMotionOverlaySet(mdl, fn_1_1BFD0(c, key));
    mdl2 = (s16)(s32)c->model;
    Hu3DMotionOverlaySpeedSet(mdl2, lbl_1_rodata_718);
}
#pragma dont_inline on
void fn_1_1BE6C(M708MOTMODEL *c, u32 key, u32 attr)
{
    s16 mdl = (s16)(s32)c->model;
    s16 mdl2;

    Hu3DMotionShapeSet(mdl, fn_1_1BFD0(c, key));
    mdl2 = (s16)(s32)c->model;
    Hu3DMotionShapeSpeedSet(mdl2, lbl_1_rodata_718);
    fn_1_1A244((M708MODELREC *)c, 0x400001C0);
    fn_1_1A20C((M708MODELREC *)c, attr & 0x400001C0);
    if (((attr & ~0x40000000U) & 0x40000100U) != 0) {
        fn_1_1B130((M708MODELREC *)c, fn_1_1B334((M708MODELREC *)c));
    }
}
#pragma dont_inline reset
void fn_1_1BF3C(M708CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_1BFD0((M708MOTMODEL *)c, key), attr);
}
/* True while no shift motion is playing (shift id < 0 is the sign bit test). */
s32 fn_1_1BF78(M708MOTMODEL *volatile c)
{
    s16 mdl = (s16)(s32)c->model;

    return Hu3DMotionShiftIDGet(mdl) < 0;
}
u32 fn_1_1BFBC(M708MOTENT *e, u32 key)
{
    return e->key == key;
}
#pragma dont_inline on
#pragma dont_inline on
s16 fn_1_1BFD0(M708MOTMODEL *c, u32 volatile key)
{
    /* stack objects, highest slot first */
    M708BIND b2;
    M708BIND b1;
    M708MOTENT ent;
    u8 (*volatile fnslot)(M708MOTENT *, u32);
    u32 volatile kslot;
    M708MOTENT *volatile first0;
    M708MOTENT *volatile last0;
    M708MOTENT *volatile pos0;
    s16 volatile motslot;
    struct {
        s16 v;
    } midslot; /* the model id, kept in a stack object */
    M708MOTENT *first;
    M708MOTENT *it;
    M708MOTENT *last;
    u32 k2;
    M708MOTENT **pd1;
    M708MOTENT **pd2;
    M708MOTENT **pd3;
    M708MOTENT **pd4;
    M708MOTENT *back;
    u32 k1;
    M708MOTENT *found;
    s16 mot;
    void *d;
    u32 arg;

    pd1 = (M708MOTENT **)&c->motions.data;
    first0 = *pd1;
    first = first0;
    pd2 = (M708MOTENT **)&c->motions.data;
    last0 = *pd2 + c->motions.count;
    last = last0;
    fnslot = (u8 (*)(M708MOTENT *, u32))fn_1_1BFBC;
    k1 = key;
    b1.fn = fnslot;
    b1.arg = k1;
    b2 = b1;
    /* find_if: stops at the first entry the bound predicate accepts */
    it = first;
    goto test;
next:
    it++;
test:
    if (it != last) {
        arg = b2.arg;
        if (b2.fn(it, arg) == 0) {
            goto next;
        }
    }
    found = it;
    first = found;
    if (first == last) {
        k2 = key;
        d = HuDataSelHeapReadNum(k2, 0x10000000, 2);
        midslot.v = (s16)c->model;
        mot = Hu3DJointMotion(midslot.v, d);
        motslot = (s16)mot;
        kslot = k2;
        ent.key = kslot;
        ent.mot = (s16)motslot;
        pd3 = (M708MOTENT **)&c->motions.data;
        pos0 = *pd3 + c->motions.count;
        fn_1_1C14C(&c->motions, pos0, 1, &ent);
        pd4 = (M708MOTENT **)&c->motions.data;
        back = *pd4 + c->motions.count - 1;
        return back->mot;
    }
    return (s16)(s32)first->mot;
}
#pragma dont_inline reset
#pragma dont_inline off
#define M708_MOTENT_CONSTRUCT(P, S, ta, tb, tc, td, R) \
    do {                                               \
        ta = (P);                                      \
        tb = ta;                                       \
        if (tb != 0) {                                 \
            R = tb;                                    \
            R->key = (S)->key;                         \
            R->mot = (S)->mot;                         \
            tc = R;                                    \
            td = tc;                                   \
            tb = td;                                   \
        }                                              \
    } while (0)

/* vector<M708MOTENT>::insert(pos, n, value) from the MSL headers. */
/* vector<M708MOTENT>::insert(pos, n, value) from the MSL headers. */
void fn_1_1C14C(M708VEC *v, M708MOTENT *volatile pos, u32 n, M708MOTENT *val)
{
    M708MOTENT *val2;
    M708MOTENT *end;
    M708MOTENT *p;
    M708MOTENT *p1;
    M708MOTENT *q1;
    M708MOTENT *q2;
    M708MOTENT *pf;
    M708MOTENT *r19;
    M708MOTENT *r18;
    M708MOTENT *r17;
    M708MOTENT *q;
    M708VEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M708MOTENT *volatile pe;
    volatile u32 newCount;
    M708MOTENT *volatile oldEnd;
    volatile u32 kk;
    M708VEC *volatile vp;
    M708VEC *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M708MOTENT *volatile bs;
    M708MOTENT *volatile bd;


    M708MOTENT *volatile rl1;
    M708MOTENT *volatile rl2;
    M708MOTENT *volatile rl3;
    void *volatile dl;
    M708MOTENT *volatile t_c0;
    M708MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M708VEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M708VEC *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M708MOTENT *volatile t_90;
    M708MOTENT *volatile t_8c;
    M708MOTENT *volatile t_88;
    M708MOTENT *volatile t_84;
    M708MOTENT *volatile t_80;
    M708MOTENT *volatile t_7c;
    M708MOTENT *volatile t_78;
    M708MOTENT *volatile t_74;
    M708MOTENT *volatile t_70;
    M708MOTENT *volatile t_6c;
    M708MOTENT *volatile t_68;
    M708MOTENT *volatile t_64;
    M708MOTENT *volatile t_60;
    M708VEC *volatile t_5c;
    M708VEC *volatile t_58;
    M708VEC *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M708MOTENT *volatile t_44;
    void **volatile t_40;
    M708MOTENT *volatile t_3c;
    M708MOTENT *volatile t_38;
    M708MOTENT *volatile t_34;
    M708MOTENT *volatile t_30;
    M708MOTENT *volatile t_2c;
    M708MOTENT *volatile t_28;
    M708MOTENT *volatile t_24;
    M708MOTENT *volatile t_20;
    M708MOTENT *volatile t_1c;
    M708MOTENT *volatile t_18;
    M708MOTENT *volatile t_14;
    M708MOTENT *volatile t_10;
    M708MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_1360);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = &v->data;
        t_90 = (M708MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                M708_MOTENT_CONSTRUCT(p1, val, t_8c, t_88, t_84, t_80, r19);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                M708_MOTENT_CONSTRUCT(p1, q1, t_7c, t_78, t_74, t_70, r18);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                M708_MOTENT_CONSTRUCT(pe, q2, t_6c, t_68, t_64, t_60, r17);
                q2++;
                pe++;
                v->count++;
            }
            if (end - (after - n) <= val2 && val2 < end) {
                val2 += n;
            }
            bd = end;
            bs = pos + (after - n);
            while (bs > pos) {
                t_bc = bs = bs - 1;
                t_c0 = bd = bd - 1;
                t_c0->key = t_bc->key;
                t_c0->mot = t_bc->mot;
            }
        }
        kk = n;
        pf = pos;
        while (kk != 0) {
            pf->key = val2->key;
            pf->mot = val2->mot;
            pf++;
            kk--;
        }
    } else {
        t_5c = v;
        vp = t_5c;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = 0;
        newCount = v->count + n;
        t_58 = v;
        if ((u32)t_58->unk0 != 0) {
            t_54 = v;
            t_50 = t_54->unk0;
        } else {
            t_50 = 1;
        }
        cap = t_50;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        tp = &tmp;
        nb1 = OpNew(cap * 8);
        if (nb1 == 0) {
            fprintf(&__files[2], lbl_1_data_137D);
            fn_800F6464();
        }
        nb2 = nb1;
        tmp.data = nb2;
        t_4c = &tmp.unk0;
        *t_4c = cap;
        p = tmp.data;
        t_48 = &v->data;
        t_44 = *t_48;
        q = t_44;
        t_40 = &v->data;
        t_3c = (M708MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            M708_MOTENT_CONSTRUCT(p, q, t_38, t_34, t_30, t_2c, rl1);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            M708_MOTENT_CONSTRUCT(p, val, t_28, t_24, t_20, t_1c, rl2);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            M708_MOTENT_CONSTRUCT(p, q, t_18, t_14, t_10, t_0c, rl3);
            q++;
            p++;
            tmp.count++;
        }
        if (&tmp != v) {
            sw_b0 = tmp.unk0;
            tmp.unk0 = v->unk0;
            v->unk0 = sw_b0;
            sw_b8 = tmp.data;
            tmp.data = v->data;
            v->data = sw_b8;
            sw_b4 = tmp.count;
            tmp.count = v->count;
            v->count = sw_b4;
        }
        fn_1_1C810(&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            OpDelete(dl);
        }
    }
}
#pragma dont_inline off
void fn_1_1C810(M708VEC *v)
{
    M708MOTENT *it;
    M708MOTENT *begin;
    M708MOTENT *dd;
    M708MOTENT **pd;

    pd = (M708MOTENT **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        dd = --it;
        M708_DESTROY(dd);
    }
    v->count = 0;
}
#pragma dont_inline on
void fn_1_1C86C(M708MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}
/* init_by_array. */
void fn_1_1C8E0(M708MT *r, u32 *key, u32 len)
{
    u32 i;
    u32 j;
    u32 k;

    r->mt[0] = 19650218;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
    i = 1;
    j = 0;
    k = 624 > len ? 624 : len;
    for (; k != 0; k--) {
        r->mt[i] = ((r->mt[i] ^ (1664525U * (r->mt[i - 1] ^ (r->mt[i - 1] >> 30)))) + key[j]) + j;
        i++;
        j++;
        if (i >= 624) {
            r->mt[0] = r->mt[623];
            i = 1;
        }
        if (j >= len) {
            j = 0;
        }
    }
    for (k = 623; k != 0; k--) {
        r->mt[i] = (r->mt[i] ^ (1566083941U * (r->mt[i - 1] ^ (r->mt[i - 1] >> 30)))) - i;
        i++;
        if (i >= 624) {
            r->mt[0] = r->mt[623];
            i = 1;
        }
    }
    r->mt[0] = 0x80000000;
}
/* genrand_int32. */
#pragma dont_inline off
u32 fn_1_1CAA4(M708MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_758[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_758[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_758[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}
#pragma dont_inline reset
#pragma dont_inline on
/* genrand_int31: the tempered word >> 1. */
u32 fn_1_1CC30(M708MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_758[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_758[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_758[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    {
        u32 z = y;

        return z >> 1;
    }
}
#pragma dont_inline reset
#pragma dont_inline on
f32 fn_1_1CDC8(M708MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_758[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_758[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_758[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    {
        u32 v = y;

        return v * 2.3283064e-10f;
    }
}
#pragma dont_inline reset
#pragma dont_inline reset
/* genrand_real variants (float / double results from one or two tempered words). */
f32 fn_1_1CF8C(M708MT *r)
{
    return fn_1_1CAA4(r) * 2.3283064e-10f;
}
f32 fn_1_1D150(M708MT *r)
{
    return (0.5f + fn_1_1CAA4(r)) * 2.3283064e-10f;
}
f64 fn_1_1D324(M708MT *r)
{
    u32 a = fn_1_1CAA4(r) >> 5;
    u32 b = fn_1_1CAA4(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}
f32 fn_1_1D69C(M708MT *r)
{
    u32 v = fn_1_1CAA4(r) >> 9;

    return v * 1.1920929e-7f;
}
#pragma dont_inline on
void *fn_1_1D86C(void *p, s32 slot, s32 arg)
{
    fn_1_1D92C(CHROBJ, slot);
    fn_1_F8A0(&CHROBJ->ch, GwPlayerConf[slot].charNo, arg);
    return p;
}
#pragma dont_inline reset
#pragma dont_inline on
void *fn_1_1D8D4(void *p, s16 del)
{
    if (CHROBJ != 0) {
        fn_1_FA3C(&CHROBJ->ch, 0);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_1D92C(M708CHROBJ *o, s32 slot)
{
    o->slot = slot;
}
#pragma dont_inline reset
s32 fn_1_1D934(void *p)
{
    s32 pad;

    if ((u8)fn_1_1D9D4(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}
#pragma dont_inline on
s32 fn_1_1D99C(void *p)
{
    return GwPlayerConf[CHROBJ->slot].charNo;
}
#pragma dont_inline reset
s16 fn_1_1D9B8(void *p)
{
    return GwPlayerConf[CHROBJ->slot].grp;
}
#pragma dont_inline on
s32 fn_1_1D9D4(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}
#pragma dont_inline reset
#pragma dont_inline on
s32 fn_1_1DA00(void *p)
{
    return GwPlayerConf[CHROBJ->slot].dif;
}
#pragma dont_inline reset
/* True when every human player's pad is connected and has rumble. */
s32 fn_1_1DAEC(void)
{
    M708S16VEC v;
    M708S16VEC *pv2;
    s32 i;
    s32 j;
    s32 n;
    s32 cnt;
    s32 ok;
    s32 ok2;
    M708S16VEC *pv;
    u16 *old;
    u16 *old2;
    u16 *at;
    s16 pad;
    s32 t;

    if ((s32)GwCommon.vibrateF == 0) {
        return 0;
    }
    pv = &v;
    pv2 = pv;
    pv2->unk0 = 0;
    pv2->count = 0;
    pv2->data = 0;
    fn_1_1E8C4(pv2, 4, &lbl_1_data_139A);
    v.count = 0;
    for (i = 0; i < 4; i++) {
        if (GwPlayerConf[i].iscom == 0) {
            at = v.data + v.count;
            fn_1_1E9C0(&v, at, 1, (u16 *)&GwPlayerConf[i].padNo);
        }
    }
    t = v.count;
    n = t;
    if (n <= 0) {
        ok = 1;
        if (v.data != 0) {
            old = v.data;
            OpDelete(old);
        }
        return ok;
    }
    cnt = 0;
    for (j = 0; j < n; j++) {
        s16 *pp = (s16 *)(v.data + j);
        s16 *pp2 = pp;

        pad = (s16)(s32)*pp2;
        if ((s16)HuPadStatGet(pad) != 0 || (HuPadRumbleGet() & lbl_1_rodata_790[(s16)pad]) != 0) {
            cnt++;
        }
    }
    ok2 = (n - cnt) == 0;
    if (v.data != 0) {
        old2 = v.data;
        OpDelete(old2);
    }
    return ok2;
}
/* Vector buffer owners: free the buffer, then the object itself. */
M708INTVEC *fn_1_1DCA4(M708INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    OpDelete(d);
                }
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
M708INTVEC *fn_1_1DD38(M708INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                OpDelete(d);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline off
u32 fn_1_1DDC4(void *p)
{
    s32 pad = M708_ChrPad(p);

    return pad < 0 ? 0 : HuPadBtn[pad];
}
#pragma dont_inline on
#pragma dont_inline off
u32 fn_1_1DE74(void *p)
{
    s32 pad = M708_ChrPad(p);

    return pad < 0 ? 0 : HuPadBtnDown[pad];
}
#pragma dont_inline off
s32 fn_1_1DF24(void *p)
{
    s32 pad = M708_ChrPad(p);

    return pad < 0 ? 0 : HuPadBtnRep[pad];
}

f32 fn_1_1DFD4(void *p)
{
    s32 pad = M708_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadStkXf[pad];
    }

    return v;
}

f32 fn_1_1E09C(void *p)
{
    s32 pad = M708_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadStkYf[pad];
    }

    return v;
}

f32 fn_1_1E164(void *p)
{
    s32 pad = M708_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadSubStkXf[pad];
    }

    return v;
}

f32 fn_1_1E22C(void *p)
{
    s32 pad = M708_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadSubStkYf[pad];
    }

    return v;
}

f32 fn_1_1E2F4(void *p)
{
    s32 pad = M708_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadTrigLf[pad];
    }

    return v;
}

f32 fn_1_1E3BC(void *p)
{
    s32 pad = M708_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadTrigRf[pad];
    }

    return v;
}

s32 fn_1_1E484(void *p)
{
    s32 pad = M708_ChrPad(p);

    return pad < 0 ? 0 : HuPadDStk[pad];
}

s32 fn_1_1E530(void *p)
{
    s32 pad = M708_ChrPad(p);

    return pad < 0 ? 0 : HuPadDStkRep[pad];
}

s32 fn_1_1E5DC(void *p)
{
    s32 pad = M708_ChrPad(p);

    return pad < 0 ? 0 : HuPadDStkDown[pad];
}

/* MATCH HACK */
static s32 M708_ChrPadIf(void *p)
{
    s32 pad;

    if ((u8)M708_ChrIsCom(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}

static s32 M708_ChrObjIsCom(M708CHROBJ *p)
{
    return GwPlayerConf[p->slot].iscom != 0;
}

static s32 M708_ChrObjPad(M708CHROBJ *p)
{
    return (u8)M708_ChrObjIsCom(p) ? -1 : GwPlayerConf[p->slot].padNo;
}

s32 fn_1_1E688(M708CHROBJ *p)
{
    s32 pad = M708_ChrObjPad(p);

    return pad < 0 ? 0 : (u16)(s32)HuPadStkDirGet(pad);
}

s32 fn_1_1E734(M708CHROBJ *p)
{
    s32 pad = M708_ChrObjPad(p);

    return pad < 0 ? 0 : (u16)(s32)HuPadSubStkDirGet(pad);
}
#pragma dont_inline reset
#pragma dont_inline on
f32 fn_1_1E7E0(M708CHROBJ *o)
{
    s32 ch = GwPlayerConf[o->slot].charNo;

    return CharModelHeightGet(ch);
}
#pragma dont_inline reset
void fn_1_1E830(u8 v)
{
    lbl_1_data_1398 = v;
}
M708INTVEC *fn_1_1E840(M708INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
/* vector<s16>(n, value). */
void fn_1_1E8C4(M708S16VEC *v, u32 n, u16 *valp)
{
    M708S16VEC *volatile vv;
    u16 *it;
    u32 k;
    u16 **pd;
    u16 *p;
    M708S16VEC *v3;
    u16 **pd2;
    u16 *q;
    M708S16VEC *v2;
    u32 m1;
    u32 m2;
    u32 m3;
    M708S16VEC *va;

    if (n != 0) {
        v2 = v;
        (void)v2; // MATCH HACK
        m1 = 0x7FFFFFFF;
        m2 = m1;
        m3 = m2;
        if (n > m3) {
            fprintf(&__files[2], lbl_1_data_139C);
            fn_800F6464();
        }
        pd = &v->data;
        va = v;
        vv = va;
        p = OpNew(n * 2);
        if (p == 0) {
            fprintf(&__files[2], lbl_1_data_13B1);
            fn_800F6464();
        }
        q = p;
        *pd = q;
        v3 = v;
        v->count = n;
        v3->unk0 = n;
        k = n;
        pd2 = &v->data;
        it = *pd2;
        while (k != 0) {
            (void)it; // MATCH HACK
            *it = (u16)(u32)*valp;
            it++;
            k--;
        }
    }
}
static u16 *S16V_Begin(M708S16VEC *v)
{
    u16 **p = &v->data;

    return *p;
}

/* vector<s16>::insert(pos, n, value). */
void fn_1_1E9C0(M708S16VEC *v, u16 *pos, u32 n, u16 *volatile val)
{
    u16 *old;
    u32 cap;
    u16 *vl;
    u16 *end;
    s32 idx;
    u32 max;
    u16 *dst;
    u16 *fill;
    u32 k;
    u32 kk;
    u16 *mdst;
    u32 elemsAfter;
    volatile u32 newCount;
    u16 **volatile apd;
    M708S16VEC *volatile av;
    u16 *volatile ap2;
    u16 *volatile ap;
    u16 *volatile nd;
    u16 *volatile oldEnd;
    u16 *volatile nd2;
    volatile s32 c1v;
    volatile s32 c1;
    volatile s32 c2;

    if (n == 0) {
        return;
    }
    {
        M708S16VEC *volatile vt = v;
        volatile u32 m1 = 0x7FFFFFFF;
        volatile u32 m2 = m1;
        volatile u32 m3 = m2;

        max = m3;
    }
    if (n > max || (u32)v->count > max - n) {
        fprintf(&__files[2], lbl_1_data_13CB);
        fn_800F6464();
    }
    {
        M708S16VEC *volatile cv = v;
        volatile u32 vcap = cv->unk0;

        if (v->count + n <= vcap) {
            {
                u16 **volatile epd = &v->data;
                u16 *volatile ev = *epd + v->count;

                end = ev;
            }
            elemsAfter = end - pos;
            vl = val;
            if (end - (elemsAfter - n) <= vl && vl < end) {
                vl += n;
            }
            if (elemsAfter != 0) {
                mdst = end + n;
                c1v = end - pos;
                mdst = mdst - c1v;
                memmove(mdst, pos, c1v * 2);
            }
            k = n;
            dst = pos;
            while (k != 0) {
                *dst = (u16)*vl; /* MATCH HACK */
                dst++;
                k--;
            }
            v->count += n;
            return;
        }
    }
    {
        u16 **volatile bpd = &v->data;
        u16 *volatile bv = *bpd;

        idx = pos - bv;
    }
    {
        u16 **volatile opd = &v->data;

        old = *opd;
    }
    newCount = v->count + n;
    {
        M708S16VEC *volatile ca = v;
        M708S16VEC *volatile cb;
        volatile u32 ct;

        if ((u32)ca->unk0 != 0) {
            cb = v;
            ct = cb->unk0;
        } else {
            ct = 1;
        }
        cap = ct;
    }
    while (newCount > cap) {
        if (cap < (max >> 1)) {
            cap <<= 1;
        } else {
            cap = max;
        }
    }
    apd = &v->data;
    {
        M708S16VEC *volatile av0 = v;

        av = av0;
    }
    ap = OpNew(cap * 2);
    if (ap == 0) {
        fprintf(&__files[2], lbl_1_data_13B1);
        fn_800F6464();
    }
    ap2 = ap;
    *apd = ap2;
    kk = n;
    {
        u16 **volatile fpd = &v->data;

        fill = *fpd + idx;
    }
    while (kk != 0) {
        *fill = (u16)*val; /* MATCH HACK */
        fill++;
        kk--;
    }
    if (old != 0) {
        {
            u16 **volatile pd = &v->data;

            nd = *pd;
        }
        c1 = (old + idx) - old;
        memcpy(nd, old, c1 * 2);
        {
            u16 **volatile pd2 = &v->data;

            nd2 = *pd2 + idx + n;
        }
        oldEnd = old + v->count;
        c2 = oldEnd - (old + idx);
        memcpy(nd2, old + idx, c2 * 2);
        OpDelete(old);
    }
    v->count = newCount;
    {
        M708S16VEC *volatile cp = v;

        cp->unk0 = cap;
    }
}
#pragma dont_inline on
void RandSeed(u32 seed)
{
    fn_1_1C86C(&lbl_1_bss_E8, seed);
}
#pragma dont_inline reset
s32 RandNext(void)
{
    return fn_1_1CC30(&lbl_1_bss_E8);
}
#pragma dont_inline on
s32 RandMod(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_1CC30(&lbl_1_bss_E8) % n;
    }
    return r;
}
f32 fn_1_1EE24(void)
{
    return fn_1_1D69C(&lbl_1_bss_E8);
}
#pragma dont_inline reset
f32 fn_1_1EE4C(f32 scale)
{
    return scale * fn_1_1D324(&lbl_1_bss_E8);
}
#pragma dont_inline on
f32 fn_1_1EE84(f32 a, f32 b)
{
    return a + (b - a) * fn_1_1CDC8(&lbl_1_bss_E8);
}
#pragma dont_inline reset
void fn_1_1EED4(void)
{
    fn_1_1C86C(&lbl_1_bss_E8, 5489);
}
/* ===== job r1p3: event hub containers (std::map / std::set insert and copy) ===== */
#pragma dont_inline on
FNSET *fn_1_13220(FNSET *dst, FNSET *src)
{
    FNNODE **volatile t1;
    FNNODE **volatile t2;
    FNNODE **volatile t3;
    FNNODE **volatile bpv;
    FNNODE **volatile t4;
    FNNODE *volatile rv;
    FNNODE *x;
    u32 *par;
    FNNODE **bp;
    FNNODE **t5;
    FNNODE **p1;
    FNNODE **p2;
    FNNODE **rp;
    FNNODE **pp;
    FNNODE **bp2;
    FNNODE *tv;
    FNNODE *y;
    FNNODE *v1;
    FNNODE *sroot;

    dst->size = src->size;
    dst->root = src->root;
    dst->begin = src->begin;
    p1 = &src->root;
    v1 = *p1;
    if (v1 != 0) {
        p2 = &src->root;
        sroot = *p2;
        t1 = &dst->root;
        rp = t1;
        *rp = fn_1_136D8(dst, sroot);
        t2 = &dst->root;
        tv = (FNNODE *)t2;
        t3 = &dst->root;
        pp = t3;
        par = &(*pp)->parent;
        *par = (u32)tv | (*par & 1);
        bpv = &dst->begin;
        bp = bpv;
        t4 = &dst->root;
        t5 = t4;
        x = *t5;
        while (x->left != 0) {
            x = x->left;
        }
        y = x;
        *bp = y;
    } else {
        rv = (FNNODE *)&dst->root;
        bp2 = &dst->begin;
        *bp2 = rv;
    }
    return dst;
}
#pragma dont_inline reset
#pragma dont_inline on
EVNODE *fn_1_1344C(EVMAP *m, EVNODE *parent, volatile u8 left, volatile u8 upd, EVPAIR *volatile pair)
{
    EVNODE *nn;
    EVNODE *nn2;
    EVNODE *nn3;
    s32 maxn = -1;
    EVMAP *ms = m;
    u32 sz = ms->size;

    if (sz > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_1243);
        fn_800F6464();
    }
    {
        EVNODE **ra = &m->root;
        EVNODE **volatile rp0 = ra; // MATCH HACK
    }
    nn = OpNew(0x1C);
    if (nn == 0) {
        fprintf(&__files[2], lbl_1_data_1229);
        fn_800F6464();
    }
    nn2 = nn;
    nn3 = nn2;
    {
        EVMAP *ma = m;

        fn_1_14FBC(ma, &nn3->pair, pair);
    }
    nn3->left = nn3->right = NULL;
    nn3->parent = (u32)parent | (nn3->parent & 1);
    if (left != 0) {
        parent->left = nn3;
    } else {
        parent->right = nn3;
    }
    {
        s32 *sp = &m->size;

        (*sp)++;
    }
    {
        EVNODE **ra2 = &m->root;
        EVNODE **rp = ra2;

        fn_1_B9C4((SPRNODE *)nn3, (SPRNODE *)*rp);
    }
    if (upd != 0) {
        EVNODE **bp = &m->begin;

        *bp = nn3;
    }
    return nn3;
}
#pragma dont_inline reset
#pragma dont_inline on
FNNODE *fn_1_136D8(FNSET *dst, FNNODE *src)
{
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M708FUNCTOR **volatile vb0;
    FNNODE *volatile vac;
    FNNODE *volatile va8;
    FNNODE **volatile va4;
    FNNODE *volatile va0;
    FNNODE *volatile v9c;
    FNNODE *volatile v98;
    u32 *volatile v94;
    u32 volatile v90;
    FNNODE *volatile v8c;
    u32 *volatile v88;
    u32 volatile v84;
    M708FUNCTOR **volatile v80;
    M708FUNCTOR **volatile v7c;
    FNNODE *volatile v78;
    FNNODE **volatile v74;
    FNNODE *volatile v70;
    FNNODE *volatile v6c;
    FNNODE *volatile v68;
    u32 *volatile v64;
    u32 volatile v60;
    FNNODE *volatile v5c;
    u32 *volatile v58;
    u32 volatile v54;
    M708FUNCTOR **volatile v50;
    M708FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M708FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M708FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M708FUNCTOR **volatile v10;
    u8 volatile v0c;
    u8 volatile v0b;
    u8 volatile v0a;
    u8 volatile v09;
    u8 volatile v08;
    FNNODE *top;
    FNNODE *s2a;
    FNNODE *s2b;
    FNNODE *p2a;
    FNNODE *p2b;
    FNNODE *c3a;
    FNNODE *c3b;
    FNNODE *c3c;
    FNNODE *c3d;
    FNNODE *ls1;
    FNNODE *ls2;
    FNNODE *ls3;
    FNNODE *ls4;

    v44 = &dst->root;
    vc4 = v44;
    vbc = OpNew(0x10);
    if (vbc == 0) {
        fprintf(&__files[2], lbl_1_data_1229);
fn_800F6464();
    }
    vc0 = vbc;
    top = vc0;
    top->left = top->right = 0;
    if (src->left != 0) {
        s2a = src->left;
        v40 = &dst->root;
        va4 = v40;
        v9c = OpNew(0x10);
        if (v9c == 0) {
            fn_1_16160(lbl_1_data_1229);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_150CC(fn_1_12AD8(dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_136D8(dst, ls1->left);
                fn_1_13E50(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_136D8(dst, ls1->right);
                fn_1_13E50(&c3a->right->parent, (u32)c3a);
            }
            fn_1_15098(fn_1_12AE0(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_13DF4(c3a, fn_1_13E20(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_150CC(fn_1_12AD8(dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_136D8(dst, ls2->left);
                fn_1_13E50(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_136D8(dst, ls2->right);
                fn_1_13E50(&c3b->right->parent, (u32)c3b);
            }
            fn_1_15098(fn_1_12AE0(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_13DF4(c3b, fn_1_13E20(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_12AE0(dst);
        if ((v80 = fn_1_16158(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M708FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_13E20(s2a);
        v2c = v78 = p2a;
        fn_1_13DC8(&v78->parent, v0b != 0);
        vac = p2a;
        top->left = vac;
        vb8 = &top->left->parent;
        *vb8 = (u32)top | (*vb8 & 1);
    }
    if (src->right != 0) {
        s2b = src->right;
        v28 = &dst->root;
        v74 = v28;
        v6c = OpNew(0x10);
        if (v6c == 0) {
            fn_1_16160(lbl_1_data_1229);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_150CC(fn_1_12AD8(dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_136D8(dst, ls3->left);
                fn_1_13E50(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_136D8(dst, ls3->right);
                fn_1_13E50(&c3c->right->parent, (u32)c3c);
            }
            fn_1_15098(fn_1_12AE0(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_13DF4(c3c, fn_1_13E20(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_150CC(fn_1_12AD8(dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_136D8(dst, ls4->left);
                fn_1_13E50(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_136D8(dst, ls4->right);
                fn_1_13E50(&c3d->right->parent, (u32)c3d);
            }
            fn_1_15098(fn_1_12AE0(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_13DF4(c3d, fn_1_13E20(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_12AE0(dst);
        if ((v50 = fn_1_16158(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M708FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_13E20(s2b);
        v14 = v48 = p2b;
        fn_1_13DC8(&v48->parent, v0a != 0);
        va8 = p2b;
        top->right = va8;
        vb4 = &top->right->parent;
        *vb4 = (u32)top | (*vb4 & 1);
    }
    v10 = &top->key;
    if ((vb0 = v10) != 0) {
        *vb0 = src->key;
    } else {
        (void)top;
    }
    v09 = (u8)((src->parent & 1) != 0);
    v08 = (u8)(v09 & 0xFF);
    v0c = v08;
    if (v0c != 0) {
        top->parent |= 1;
    } else {
        top->parent &= ~1;
    }
    return top;
}

#pragma dont_inline reset
#pragma dont_inline off
/* The definition above homes left/upd/pair (volatile); callers pass plain values. */
EVNODE *fn_1_1344C(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
EVINS *fn_1_12AF0(EVINS *out, EVMAP *m, EVPAIR *pair)
{
    EVNODE *pred = NULL;
    EVNODE **ra = &m->root;
    EVNODE *parent = (EVNODE *)ra;
    u8 left;
    u8 upd;
    EVNODE **cr = &m->root;
    EVNODE **cr2 = cr;
    EVNODE *cur = *cr2;
    EVNODE *volatile vt;
    EVNODE *volatile vp;
    u8 *cp;
    u8 *volatile c;
    u8 *cp2;
    u8 *volatile c2;

    left = 1;
    upd = 1;
    while (cur != 0) {
        parent = cur;
        cp = &m->cmp;
        c = cp;
        if ((u8)(pair->key < cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || (cp2 = &m->cmp, c2 = cp2, (u8)(pred->pair.key < pair->key) != 0)) {
        cur = fn_1_1344C(m, parent, left, upd, pair);
        vt = cur;
        out->it = vt;
        out->ok = (u8)(lbl_1_data_1212 & 0xFF); /* MATCH HACK */
        return out;
    }
    vp = pred;
    out->it = vp;
    out->ok = (u8)(lbl_1_data_1213 & 0xFF); /* MATCH HACK */
    return out;
}
#pragma dont_inline on
FNNODE *fn_1_1358C(FNSET *s, FNNODE *parent, u8 left, u8 upd, M708FUNCTOR **key)
{
    FNNODE **volatile rv;
    M708FUNCTOR **volatile dv;
    FNNODE *n3;
    FNNODE *n;
    FNSET *ms;
    u32 *sp;
    FNNODE **rp2;
    FNNODE **bp;
    FNNODE *n2;
    s32 maxn;
    u32 sz;
    FNNODE **ra;
    M708FUNCTOR **d;
    FNNODE **rp;

    (void)&left;
    (void)&upd;

    maxn = -1;
    ms = s;
    sz = ms->size;
    if (sz > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_1243);
        fn_800F6464();
    }
    ra = &s->root;
    rv = ra;
    n = OpNew(0x10);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_1229);
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    d = &n3->key;
    if ((dv = d) != 0) {
        *dv = *key;
    } else {
        (void)0; // MATCH HACK
    }
    n3->left = n3->right = NULL;
    n3->parent = (u32)parent | (n3->parent & 1);
    if (left != 0) {
        parent->left = n3;
    } else {
        parent->right = n3;
    }
    sp = &s->size;
    (*sp)++;
    rp = &s->root;
    rp2 = rp;
    fn_1_B9C4((SPRNODE *)n3, (SPRNODE *)*rp2);
    if (upd != 0) {
        bp = &s->begin;
        *bp = n3;
    }
    return n3;
}
#pragma dont_inline off
FNINS *fn_1_130E4(FNINS *out, FNSET *s, M708FUNCTOR **key)
{
    FNNODE *pred = NULL;
    FNNODE **ra = &s->root;
    FNNODE *parent = (FNNODE *)ra;
    u8 left;
    u8 upd;
    FNNODE **cr = &s->root;
    FNNODE **cr2 = cr;
    FNNODE *cur = *cr2;
    FNNODE *volatile vt;
    FNNODE *volatile vp;

    left = 1;
    upd = 1;
    while (cur != 0) {
        parent = cur;
        if ((u8)((u32)*key < (u32)cur->key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || (u8)((u32)pred->key < (u32)*key) != 0) {
        cur = fn_1_1358C(s, parent, left, upd, key);
        vt = cur;
        out->it = vt;
        out->ok = (u8)(lbl_1_data_1210 & 0xFF); /* MATCH HACK */
        return out;
    }
    vp = pred;
    out->it = vp;
    out->ok = (u8)(lbl_1_data_1211 & 0xFF); /* MATCH HACK */
    return out;
}
#pragma dont_inline on
/* Add functor f to the set for key, creating the set first when the key is new. */
EVMAP *fn_1_10D00(EVMAP *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            EVNODE **r = &m->root;
            EVNODE **p = r;

            if (*p != 0) {
                EVNODE **r2 = &m->root;
                EVNODE **q = r2;

                fn_1_12310(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
u8 *fn_1_10D84(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_C8 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_15130((M708VEC *)(p + 0x10), 0);
                }
            }
        }
        if (p != 0) {
            if (p != 0) {
                void **r = (void **)p + 1;
                void **r1 = r;

                if (*r1 != 0) {
                    void **q = (void **)p + 1;
                    void **q1 = q;

                    fn_1_12310((EVMAP *)p, (EVNODE *)*q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}
void fn_1_10E50(EVMAP *m, s32 key, M708FUNCTOR *f)
{
    /* stack objects, highest slot first */
    FNSET s;
    EVPAIR p;
    EVPAIR q;
    EVINS res;
    FNINS r3;
    FNINS r;
    FNINS r2;
    EVNODE *volatile it;
    EVNODE *tmp;
    EVNODE *volatile end;
    FNNODE *volatile rit;
    FNNODE **volatile rp1v;
    FNNODE **volatile rq1v;
    FNNODE **volatile rp2v;
    FNNODE **volatile rq2v;
    FNNODE **volatile rp3v;
    FNNODE **volatile rq3v;
    EVPAIR *volatile prv;
    u8 cb;
    u8 ca;
    EVPAIR *pq;
    EVINS *pres;
    FNNODE **rp1;
    FNNODE **rq1;
    FNNODE **rp2;
    FNNODE **rq2;
    FNNODE **rp3;
    FNNODE **rq3;
    FNSET *ps;
    FNSET *vs;
    FNSET *qs;
    EVNODE *e1;
    EVNODE *e0;
    EVINS *pr0;

    fn_1_1214C(&tmp, m, &key);
    it = tmp;
    e0 = (EVNODE *)&m->root;
    e1 = e0;
    end = e1;
    if (it == end) {
        ps = &s;
        fn_1_13324(ps, &ca, &cb);
        fn_1_14D80(&p, key, &s);
        pq = &q;
        pq->key = p.key;
        qs = &pq->set;
        fn_1_13220(qs, &p.set);
        fn_1_12AF0(&res, m, &q);
        pr0 = &res;
        pres = pr0;
        it = pres->it;
        rp1v = &q.set.root;
        rp1 = rp1v;
        if (*rp1 != 0) {
            rq1v = &q.set.root;
            rq1 = rq1v;
            fn_1_12C84(&q.set, *rq1);
        }
        rp2v = &p.set.root;
        rp2 = rp2v;
        if (*rp2 != 0) {
            rq2v = &p.set.root;
            rq2 = rq2v;
            fn_1_12C84(&p.set, *rq2);
        }
        rp3v = &s.root;
        rp3 = rp3v;
        if (*rp3 != 0) {
            rq3v = &s.root;
            rq3 = rq3v;
            fn_1_12C84(&s, *rq3);
        }
    }
    prv = &it->pair;
    vs = &prv->set;
    fn_1_130E4(&r, vs, &f);
    r2.it = r.it;
    r2.ok = r.ok;
    rit = r2.it;
    r3.it = rit;
    r3.ok = (u8)(r2.ok & 0xFF); /* MATCH HACK */
}
#pragma dont_inline reset
/* ===== job r1p3: camera object, clock object, model helpers ===== */
#pragma dont_inline on
M708CAMOBJ *fn_1_444(M708CAMOBJ *thisP)
{
    s32 half;

    lbl_1_bss_C = thisP;
    fn_1_1619C((M708OBJ *)thisP->sub24, 2);
    fn_1_118E0(&thisP->hubVtbl);
    thisP->vtbl = lbl_1_data_18;
    thisP->vtbl2C = lbl_1_data_18 + 8;
    thisP->hubVtbl = lbl_1_data_18 + 0x18;
    fn_1_F4C8(&thisP->motion, 0x570000, 0xF);
    thisP->poseA = lbl_1_rodata_50[0];
    thisP->poseB = lbl_1_rodata_50[1];
    fn_1_D44(&thisP->tween, lbl_1_rodata_A4, 0);
    thisP->flagA4 = 0;
    fn_1_10A60(thisP->subA8);
    Hu3DCameraCreate(0xF);
    Hu3DCameraPerspectiveSet(0xF, lbl_1_rodata_A8, lbl_1_rodata_AC, lbl_1_rodata_B0, lbl_1_rodata_B4);
    Hu3DBGColorSet(0xFF, 0x6A, 0x6A);
    fn_1_EC20(&thisP->look, &thisP->poseA);
    fn_1_A464(2);
    half = fn_1_A744() / 2;
    fn_1_A7DC(half + 640, half + 480);
    fn_1_119E8(&thisP->hubVtbl, 0);
    fn_1_EC20((M708LOOK *)thisP->subA8, &lbl_1_rodata_50[1]);
    return thisP;
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_1468(void *holder)
{
    void *obj = OpNew(0xD0);

    if (obj != 0) {
        obj = fn_1_444(obj);
    }
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_14AC(void *holder)
{
    void *obj = OpNew(0x30);

    if (obj != 0) {
        obj = fn_1_1EF4(obj);
    }
}
#pragma dont_inline reset
#pragma dont_inline on
M708CLOCK *fn_1_1EF4(M708CLOCK *thisP)
{
    M708MODELREC *p;
    M708MODELREC *q;
    s16 id;
    s16 id2;
    struct {
        s16 v;
    } mid; /* the shadow-map model id, kept in a stack object */
    volatile s32 ret;

    lbl_1_bss_24 = thisP;
    fn_1_1619C(&thisP->base, 3);
    fn_1_118E0(&thisP->hubVtbl);
    fn_1_19D60(&thisP->mdlA, 0x570001);
    thisP->base.vtbl = (void **)lbl_1_data_F4;
    thisP->hubVtbl = lbl_1_data_F4 + 0x10;
    fn_1_19D60(&thisP->mdlB, 0x570002);
    thisP->time = OSGetTime();
    thisP->hand0 = &fn_1_1A838(&thisP->mdlA, lbl_1_data_D0)->sz;
    thisP->hand1 = &fn_1_1A838(&thisP->mdlA, lbl_1_data_D8)->sz;
    thisP->hand2 = &fn_1_1A838(&thisP->mdlA, lbl_1_data_E0)->sz;
    fn_1_1A5D8(&thisP->mdlA, 0xF);
    fn_1_1A5A0(&thisP->mdlA, 1);
    fn_1_1A5D8(&thisP->mdlB, 0xF);
    fn_1_1A5A0(&thisP->mdlB, 1);
    p = (M708MODELREC *)thisP;
    if (p != 0) {
        p = &((M708CLOCK *)p)->mdlA;
    }
    q = p;
    id = (s16)(s32)q->model;
    id2 = id;
    mid.v = id2;
    ret = fn_1_1A6C4(&thisP->mdlA, 0);
    fn_1_119E8(&thisP->hubVtbl, 0);
    return thisP;
}
#pragma dont_inline reset
#pragma dont_inline off
void fn_1_19DA4(M708MODELREC *thisP, s32 dataNum)
{
    fn_1_1A1C4(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_19C48(thisP);
}
#pragma dont_inline reset
#pragma dont_inline off
s32 fn_1_2CC9C(s32 n)
{
    s32 flag = 0;

    switch (n) {
    case 0:
        flag = 1;
        break;
    case 1:
        flag = 2;
        break;
    case 2:
        flag = 4;
        break;
    case 3:
        flag = 8;
        break;
    case 4:
        flag = 0x10;
        break;
    }
    return flag;
}
void fn_1_2CA04(M708MODELREC *thisP)
{
    if (lbl_1_bss_E0 != 0) {
        fn_1_1A20C(thisP, 0x4000);
    }
    if (lbl_1_bss_E1 != 0) {
        fn_1_1A20C(thisP, 0x40000040);
        fn_1_1A20C(thisP, 0x40000001);
    }
}
M708MODELREC *fn_1_19F4C(M708MODELREC *thisP, s32 charNo, s32 kind)
{
    s16 id = CharModelCreate(charNo, fn_1_2CC9C(kind));

    thisP->model = id;
    fn_1_2CA04(thisP);
    return thisP;
}
#pragma dont_inline reset
#pragma dont_inline on
M708CHAR *fn_1_F8A0(M708CHAR *c, s32 id, s32 arg)
{
    fn_1_19F4C((M708MODELREC *)c, id, arg);
    c->id = id;
    {
        M708VEC *m1 = &c->motions;
        M708VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    CharMotionDataClose((s16)c->id);
    return c;
}
#pragma dont_inline reset
#pragma dont_inline on
M708MODEL2 *fn_1_1B870(M708MODEL2 *m, s32 key)
{
    fn_1_19D60((M708MODELREC *)m, key);
    {
        M708VEC *m1 = &m->motions;
        M708VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return m;
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_1BB28(M708MODEL2 *c, const u32 *keys, s32 n)
{
    const u32 *end = keys + n;
    const u32 *p;

    for (p = keys; p != end; p++) {
        u32 key = *p;
        s16 mot;
        M708MOTENT ent;
        void *d;
        u32 k2;
        void **pd;
        s16 m2;
        s16 mid;
        M708MOTENT *pos;

        d = HuDataSelHeapReadNum(key, 0x10000000, 2);
        mid = (s16)c->model;
        mot = Hu3DJointMotion(mid, d);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M708MOTENT *)*pd + c->motions.count;
        fn_1_1C14C(&c->motions, pos, 1, &ent);
    }
}
#pragma dont_inline reset
#pragma dont_inline on
M708PROPOBJ *fn_1_56A4(M708PROPOBJ *thisP, s32 chr)
{
    fn_1_1619C(&thisP->base, 4);
    fn_1_1B870(&thisP->mdl, 0x570003);
    thisP->base.vtbl = (void **)lbl_1_data_328;
    thisP->chr = chr;
    thisP->s24 = -1;
    thisP->s26 = -1;
    thisP->s28 = 0;
    thisP->s2C = 0;
    thisP->s30 = 1;
    thisP->s34 = 0;
    fn_1_1A5D8((M708MODELREC *)&thisP->mdl, (u16)(1 << chr));
    fn_1_1A5A0((M708MODELREC *)&thisP->mdl, 2);
    fn_1_1BB28(&thisP->mdl, lbl_1_rodata_268, 2);
    return thisP;
}
#pragma dont_inline reset
#pragma dont_inline on
M708MOTMODEL *fn_1_0(M708MOTMODEL *thisP, s32 chr)
{
    fn_1_1B870((M708MODEL2 *)thisP, lbl_1_rodata_10[chr]);
    thisP->chr = chr;
    thisP->flag14 = 1;
    thisP->flag14b = 0;
    thisP->timer = 0;
    fn_1_1A5D8((M708MODELREC *)thisP, (u16)(1 << chr));
    fn_1_1A5A0((M708MODELREC *)thisP, 3);
    fn_1_1BB28((M708MODEL2 *)thisP, lbl_1_rodata_20, 4);
    fn_1_1A20C((M708MODELREC *)thisP, 0x40000080);
    fn_1_1A20C((M708MODELREC *)thisP, 1);
    return thisP;
}
#pragma dont_inline reset
/* ===== job r1p3: sprite cache map ===== */
#pragma dont_inline on
void fn_1_B81C(SPRCACHE *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        SPRNODE *r = (SPRNODE *)&m->root;
        SPRNODE **bp = &m->begin;

        *bp = r;
    }
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_ACD0(void)
{
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m;
    u8 cmp1;
    u8 cmp0;

    m = lbl_1_bss_A8;
    if (m == 0) {
        n = OpNew(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_A8 = self;
            base = self;
            fn_1_B81C(base, &cmp0, &cmp1);
            res = self;
            n = res;
        }
    }
}
#pragma dont_inline reset
#pragma dont_inline on
SPRNODE *fn_1_B85C(SPRCACHE *m, SPRNODE *parent, volatile u8 left, volatile u8 upd, SPRPAIR *pair)
{
    SPRNODE *n;
    SPRNODE *n2;
    SPRNODE *n3;
    SPRCACHE *ms;
    s32 maxn = -1;
    u32 sz;

    ms = m;
    sz = ms->size;
    if (sz > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_4B0);
        fn_800F6464();
    }
    {
        SPRNODE **ra = &m->root;
        SPRNODE **volatile rv = ra;
    }
    n = OpNew(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_4CB);
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        SPRPAIR *volatile dst = &n3->pair;
        SPRPAIR *d = dst;

        if (d != 0) {
            SPRPAIR *d2 = d;
            SPRPAIR *volatile r1;
            SPRPAIR *volatile r2;

            d2->key = pair->key;
            d2->val = pair->val;
            r1 = d2;
            r2 = r1;
            d = r2;
        }
        (void)d; // MATCH HACK
    }
    n3->left = n3->right = NULL;
    n3->parent = (u32)parent | (n3->parent & 1);
    if (left != 0) {
        parent->left = n3;
    } else {
        parent->right = n3;
    }
    {
        s32 *sp = &m->size;

        (*sp)++;
    }
    {
        SPRNODE **volatile rp = &m->root;
        SPRNODE **r = rp;

        fn_1_B9C4(n3, *r);
    }
    if (upd != 0) {
        SPRNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}
#pragma dont_inline off
/* Destroys the global sprite cache: frees every node, clears the global pointer, frees the cache. */
void fn_1_AD50(void)
{
    SPRCACHE *t = lbl_1_bss_A8;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_B3B0(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_A8 = NULL;
        }
        OpDelete(m);
    }
}
/* Returns the cached sprite for a data number, loading and locking it on first use. */
ANIMDATA *fn_1_AEDC(s32 id)
{
    SPRITER end;
    SPRITER it;
    SPRITER cur;
    s32 k = id;
    ANIMDATA *anim;
    SPRCACHE *m;
    ANIMDATA *ret;
    SPRPAIR *pp;
    ANIMDATA **vp2;
    SPRCACHE *m3;
    SPRCACHE *m2;
    SPRCACHE *e;
    SPRNODE *en;

    {
        SPRCACHE *a = lbl_1_bss_A8;
        SPRCACHE *b = a;

        m = b;
    }
    m2 = m;
    fn_1_B2A4(&it.n, m2, &k);
    cur = it;
    e = m;
    {
        SPRNODE **er = &e->root;

        en = (SPRNODE *)er;
    }
    end.n = en;
    if (cur.n != end.n) {
        pp = &cur.n->pair;
        ret = (ANIMDATA *)pp->val;
    } else {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
        m3 = m;
        {
            ANIMDATA **vp = &fn_1_B17C(m3, &k)->val;

            vp2 = vp;
        }
        *vp2 = anim;
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}
/* Returns the cached sprite for a data number, loading and locking it on first use. */
ANIMDATA *fn_1_AC10(s32 id)
{
    SPRCACHE *m;
    ANIMDATA *anim;
    SPRPAIR *pr;
    ANIMDATA **vp;
    SPRNODE **er;
    SPRCACHE *a = lbl_1_bss_A8;
    SPRCACHE *b = a;
    SPRITER cur;
    SPRITER it;
    SPRITER end;

    m = b;
    fn_1_B2A4(&it.n, m, &id);
    cur = it;
    er = SprRoot(m);
    end.n = (SPRNODE *)er;
    if (cur.n != end.n) {
        pr = &cur.n->pair;
        return pr->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    vp = &fn_1_B17C(m, &id)->val;
    *vp = anim;
    HuSprAnimLock(anim);
    return anim;
}
void fn_1_ADEC(s32 *ids, s32 volatile count)
{
    s32 *end = ids + count;

    while (ids != end) {
        SPRITER e;
        SPRITER it;
        SPRITER cur;
        s32 k;
        SPRCACHE *m;
        SPRCACHE *m3;
        SPRCACHE *m2;
        SPRCACHE *em;
        SPRNODE **er2;
        SPRCACHE *a;
        SPRCACHE *b;
        SPRNODE **er;
        SPRPAIR *pp;

        k = *ids++;
        a = lbl_1_bss_A8;
        b = a;
        m = b;
        m2 = m;
        fn_1_B2A4(&it.n, m2, &k);
        cur = it;
        em = m;
        er = &em->root;
        er2 = er;
        e.n = (SPRNODE *)er2;
        if (cur.n != e.n) {
            pp = &cur.n->pair;

            (void)pp;
        } else {
            ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
            ANIMDATA **vp;
            ANIMDATA **vp2;

            m3 = m;
            vp = &fn_1_B17C(m3, &k)->val;
            vp2 = vp;
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}
/* Loads (through the cache) the sprite data `id` and uploads bitmap `bmp` to texture map `texMap`. */
void fn_1_AFB8(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT)
{
    /* stack objects, highest slot first */
    SPRITER end;
    SPRITER it;
    SPRITER cur;
    s32 k;
    SPRCACHE *volatile b;
    SPRNODE **volatile er;
    ANIMDATA **volatile vp;
    ANIMDATA *an;
    ANIMDATA *anim;
    SPRCACHE *m;
    ANIMDATA *ret;
    SPRPAIR *pp;
    ANIMDATA **vp2;
    s32 idx;
    s32 t;
    s32 idx2;
    SPRCACHE *m3;
    SPRCACHE *m2;
    SPRCACHE *e;
    SPRNODE **er2;
    SPRCACHE *a;

    k = id;
    a = lbl_1_bss_A8;
    b = a;
    m = b;
    m2 = m;
    fn_1_B2A4(&it.n, m2, &k);
    cur = it;
    e = m;
    er = &e->root;
    er2 = er;
    end.n = (SPRNODE *)er2;
    if (cur.n != end.n) {
        pp = &cur.n->pair;
        ret = pp->val;
    } else {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
        m3 = m;
        vp = &fn_1_B17C(m3, &k)->val;
        vp2 = vp;
        *vp2 = anim;
        HuSprAnimLock(anim);
        ret = anim;
    }
    an = ret;
    if (bmp < 0) {
        idx = 0;
    } else {
        if (bmp >= an->bmpNum) {
            t = an->bmpNum - 1;
        } else {
            t = bmp;
        }
        idx = t;
    }
    idx2 = idx;
    HuSprTexLoad(an, (s16)idx2, (s16)texMap, wrapS, wrapT, 1);
}
/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
/* The definition above homes left/upd (volatile); callers pass plain u8 values. */
SPRNODE *fn_1_B85C(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
#pragma dont_inline off
static SPRPAIR *SprPairInit(SPRPAIR *p, s32 *k, ANIMDATA **v)
{
    p->key = *k;
    p->val = *v;
    return p;
}
#pragma dont_inline reset
SPRPAIR *fn_1_B17C(SPRCACHE *m, s32 *key)
{
    SPRNODE *pred = NULL;
    SPRNODE **ra = &m->root;
    SPRNODE *parent = (SPRNODE *)ra;
    u8 left;
    u8 upd;
    SPRNODE **cr = &m->root;
    SPRNODE **cr2 = cr;
    SPRNODE *cur = *cr2;
    ANIMDATA *volatile nv; /* MATCH HACK */
    u8 *cp;
    u8 *volatile c;
    u8 *cp2;
    u8 *volatile c2;
    SPRPAIR pair;

    left = 1;
    upd = 1;
    while (cur != 0) {
        parent = cur;
        cp = &m->cmp;
        c = cp;
        if ((u8)(*key < cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || (cp2 = &m->cmp, c2 = cp2, (u8)(pred->pair.key < *key) != 0)) {
        nv = NULL;
        return &fn_1_B85C(m, parent, left, upd, SprPairInit(&pair, key, (ANIMDATA **)&nv))->pair;
    }
    return &pred->pair;
}
/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
void fn_1_B2A4(SPRNODE **volatile out, SPRCACHE *m, s32 *key)
{
    u8 *volatile c;
    u8 *volatile c2;
    u8 *volatile c1;
    SPRNODE *volatile e;
    SPRNODE **volatile ot;
    SPRNODE **volatile otb;
    SPRNODE *cur;
    SPRNODE *best;
    SPRNODE **ob;
    SPRNODE **o;
    SPRNODE **rp;
    SPRNODE **o2;
    SPRNODE **volatile *po;
    SPRNODE **o2b;
    SPRNODE *e2;
    SPRNODE **ra;
    SPRNODE **ba;
    u8 *cp;
    SPRNODE **ea;

    ra = &m->root;
    rp = ra;
    cur = *rp;
    ba = &m->root;
    best = (SPRNODE *)ba;
    while (cur != 0) {
        cp = &m->cmp;
        c = cp;
        if ((u8)(cur->pair.key < *key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    ea = &m->root;
    if (best == (SPRNODE *)ea || (c1 = &m->cmp, c2 = c1, (u8)(*key < best->pair.key) != 0)) {
        e = (SPRNODE *)&m->root;
        e2 = e;
        o = out;
        *o = e2;
        ot = o;
        o2 = ot;
        (void)o2; /* MATCH HACK */
        (void)o2;
        po = (SPRNODE ***)&out;
        /* MATCH HACK */
        (void)po;
        (void)po;
        asm { opword 0x80790000 }
    } else {
        ob = out;
        *ob = best;
        otb = ob;
        o2b = otb;
        (void)o2b; /* MATCH HACK */
    }
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_AA70(void)
{
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m;
    u8 cmp1;
    u8 cmp0;

    m = lbl_1_bss_A8;
    if (m == 0) {
        n = OpNew(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_A8 = self;
            base = self;
            fn_1_B81C(base, &cmp0, &cmp1);
            res = self;
            n = res;
        }
    }
}
#pragma dont_inline off
SPRCACHE *fn_1_AAF0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_B3B0(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

void fn_1_AB74(void)
{
    SPRCACHE *t = lbl_1_bss_A8;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_B3B0(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_A8 = NULL;
        }
        OpDelete(m);
    }
}


SPRCACHE *fn_1_B100(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_B3B0(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on
/* Child deleters of the tree erase. */
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_B3B0(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_B3B0(m, (c)->right); \
    } \
    fn_1_B818(m); \
    fn_1_C020(m, &(c)->pair); \
    fn_1_BFF8(fn_1_B810(m), (c), 1);

#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_B818(m); \
    fn_1_B810(m); \
    OpDelete(b);

#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_BFF4(m); \
    fn_1_BFF0(&m->root); \
    OpDelete(a);

/* Frees a subtree (post order). The caller checks for null. */
void fn_1_B3B0(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_B3B0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_B3B0(m, (c)->right);      }      fn_1_C020(fn_1_B818(m), &(c)->pair);      fn_1_BFF8(fn_1_B810((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_B3B0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_B3B0(m, (c)->right);      }      fn_1_C020(fn_1_B818(m), &(c)->pair);      fn_1_BFF8(fn_1_B810((SPRCACHE *)m), (c), 1);      }      fn_1_B818(m);      fn_1_B810((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_B3B0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_B3B0(m, (c)->right);      }      fn_1_C020(fn_1_B818(m), &(c)->pair);      fn_1_BFF8(fn_1_B810((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_B3B0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_B3B0(m, (c)->right);      }      fn_1_C020(fn_1_B818(m), &(c)->pair);      fn_1_BFF8(fn_1_B810((SPRCACHE *)m), (c), 1);      }      fn_1_B818(m);      fn_1_B810((SPRCACHE *)m);      OpDelete(b);      }      fn_1_BFF4(m);      fn_1_BFF0(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_B3B0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_B3B0(m, (c)->right);      }      fn_1_C020(fn_1_B818(m), &(c)->pair);      fn_1_BFF8(fn_1_B810((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_B3B0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_B3B0(m, (c)->right);      }      fn_1_C020(fn_1_B818(m), &(c)->pair);      fn_1_BFF8(fn_1_B810((SPRCACHE *)m), (c), 1);      }      fn_1_B818(m);      fn_1_B810((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_B3B0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_B3B0(m, (c)->right);      }      fn_1_C020(fn_1_B818(m), &(c)->pair);      fn_1_BFF8(fn_1_B810((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_B3B0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_B3B0(m, (c)->right);      }      fn_1_C020(fn_1_B818(m), &(c)->pair);      fn_1_BFF8(fn_1_B810((SPRCACHE *)m), (c), 1);      }      fn_1_B818(m);      fn_1_B810((SPRCACHE *)m);      OpDelete(b);      }      fn_1_BFF4(m);      fn_1_BFF0(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

void *fn_1_B810(SPRCACHE *m)
{
    return &m->root;
}

void *fn_1_B818(void *a)
{
    return a;
}

void fn_1_BFF0(void *a)
{
}

void fn_1_BFF4(void *a)
{
}

/* operator delete(allocator, ptr). */
void fn_1_BFF8(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_C020(void *alloc, void *p)
{
}

/* operator new: heap 0 for mode 0, otherwise heap 2. */
void *fn_1_C024(s32 size)
{
    void *p;

    switch (lbl_1_rodata_3A0) {
        case 0:
            p = HuMemDirectMallocNum(HEAP_SYSTEM, size, 0x10000000);
            break;
        case 1:
        default:
            p = HuMemDirectMallocNum(HEAP_DATA, size, 0x10000000);
            break;
    }
    return p;
}
#pragma dont_inline reset
/* ===== job r1p3: int vector insert ===== */
#pragma dont_inline off
#define M708_VEC_MAX 0x3FFFFFFF
static u32 VecAllocMax(void)
{
    return M708_VEC_MAX;
}

static u32 VecMaxSize2(M708INTVEC *vec)
{
    return VecAllocMax();
}

static u32 VecMaxSize(M708INTVEC *vec)
{
    return VecMaxSize2(vec);
}

static u32 VecCapacity(M708INTVEC *vec)
{
    return vec->unk0;
}

static s32 *VecEnd(M708INTVEC *vec)
{
    s32 **p = &vec->data;

    return *p + vec->count;
}

static s32 *VecCopyBackward(s32 *first, s32 *last, s32 *result)
{
    while (last > first) {
        last--;
        result--;
        *result = *last;
    }
    return result;
}

static void VecFill(s32 *dst, u32 n, s32 *val)
{
    while (n != 0) {
        *dst = *val;
        dst++;
        n--;
    }
}
#pragma dont_inline reset
#pragma dont_inline off
/* std::vector<int>::insert(pos, n, value): +0 capacity, +4 size, +8 buffer. Errors print to stderr and abort. */
void VecInsert(M708INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val)
{
    /* stack objects, highest slot first */
    volatile u32 after;
    volatile u32 newCount;
    s32 **volatile pdn;
    M708INTVEC *volatile vq;
    s32 *volatile buf2;
    s32 *volatile buf;
    volatile u32 k2;
    s32 *volatile dst0;
    s32 *volatile srcEnd2;
    s32 *volatile dst2v;
    s32 *volatile cbSrc;
    s32 *volatile cbDst;
    M708INTVEC *volatile v58;
    volatile u32 m54;
    volatile u32 m50;
    volatile u32 m4c;
    M708INTVEC *volatile v48;
    volatile u32 capv;
    s32 **volatile pd40;
    s32 *volatile endv;
    s32 **volatile pd38;
    s32 *volatile d34;
    s32 **volatile pd30;
    M708INTVEC *volatile v2c;
    M708INTVEC *volatile v28;
    volatile u32 cap24;
    M708INTVEC *volatile v20;
    s32 **volatile pd1c;
    s32 **volatile pd18;
    s32 **volatile pd14;
    M708INTVEC *volatile v10;
    u32 cap;
    s32 *val2;
    s32 *old;
    s32 *end;
    s32 *src1;
    s32 *src2;
    u32 max;
    s32 idx;
    s32 *p;
    s32 *fdst;
    s32 *dst1;
    s32 *dst2;
    u32 k;

    if (n == 0) {
        return;
    }
    v58 = vec;
    m54 = 0x3FFFFFFF;
    m50 = m54;
    m4c = m50;
    max = m4c;
    if (n > max || (u32)vec->count > max - n) {
        fprintf(&__files[2], lbl_1_data_2C7);
        fn_800F6464();
    }
    v48 = vec;
    capv = v48->unk0;
    if (vec->count + n <= capv) {
        pd40 = &vec->data;
        endv = *pd40 + vec->count;
        end = endv;
        after = end - pos;
        val2 = val;
        if (end - (after - n) <= val2 && val2 < end) {
            val2 += n;
        }
        if (after != 0) {
            cbDst = end + n;
            cbSrc = end;
            while (cbSrc > pos) {
                *--cbDst = *--cbSrc;
            }
        }
        k = n;
        p = pos;
        while (k != 0) {
            *p = *val2;
            p++;
            k--;
        }
        vec->count += n;
        return;
    }
    pd38 = &vec->data;
    d34 = *pd38;
    idx = pos - d34;
    pd30 = &vec->data;
    old = *pd30;
    newCount = vec->count + n;
    v2c = vec;
    if ((u32)v2c->unk0 != 0) {
        v28 = vec;
        cap24 = v28->unk0;
    } else {
        cap24 = 1;
    }
    cap = cap24;
    while (newCount > cap) {
        if (cap < (max >> 1)) {
            cap <<= 1;
        } else {
            cap = max;
        }
    }
    pdn = &vec->data;
    v20 = vec;
    vq = v20;
    buf = OpNew(cap * 4);
    if (buf == 0) {
        fprintf(&__files[2], lbl_1_data_2AD);
        fn_800F6464();
    }
    buf2 = buf;
    *pdn = buf2;
    k2 = n;
    pd1c = &vec->data;
    fdst = *pd1c + idx;
    while (k2 != 0) {
        *fdst = *val;
        fdst++;
        k2--;
    }
    if (old != 0) {
        pd18 = &vec->data;
        dst0 = *pd18;
        dst1 = dst0;
        src1 = old;
        while (src1 < old + idx) {
            *dst1 = *src1;
            src1++;
            dst1++;
        }
        pd14 = &vec->data;
        dst2v = *pd14 + idx + n;
        srcEnd2 = old + vec->count;
        dst2 = dst2v;
        src2 = old + idx;
        while (src2 < srcEnd2) {
            *dst2 = *src2;
            src2++;
            dst2++;
        }
        OpDelete(old);
    }
    vec->count = newCount;
    v10 = vec;
    v10->unk0 = cap;
}
#pragma dont_inline reset
/* Job r1p5: game thread, round loop and shell message helpers. */
extern f32 lbl_1_rodata_158;
extern f32 lbl_1_rodata_15C;
extern f32 lbl_1_rodata_160;
extern f32 lbl_1_rodata_164;
extern f32 lbl_1_rodata_168;
extern M708PTMF lbl_1_data_1290;
extern s32 ShellTimeB;
extern s32 lbl_1_bss_3C;
#pragma dont_inline on
/* Per-frame: call the registered per-type handler on every type of the engine registry. */
/* Dispatch a registered object: run the pre hook, call the object's vtable slot 3 on every node of its type list, run the post hook. */
#pragma cplusplus on
extern "C" void fn_1_1673C(M708REG *reg, REGPAIR *pair)
{
    s32 key;
    REGNODE *volatile end;
    REGNODE *volatile it;
    REGNODE *volatile end2;
    REGNODE *volatile it2;
    REGNODE *tmp;
    REGNODE *tmp2;
    REGNODE *volatile *pe;
    REGNODE *volatile *pi;
    void **pv;
    REGNODE *volatile *pf;
    REGNODE *volatile *pj;
    void **pw;
    REGNODE *e1;
    REGNODE *f1;
    REGNODE *e0;
    REGNODE *volatile *pi2;
    bool eq;
    bool eq2;
    u8 ne;
    REGNODE *f0;
    REGNODE *volatile *pj2;
    bool eqb;
    bool eqb2;
    u32 neb;

    key = pair->key;
    if (fn_1_16CF4(key) != 0) {
        e0 = (REGNODE *)&reg->pre.root;
        e1 = e0;
        end = e1;
        pe = &end;
        fn_1_1740C(&tmp, &reg->pre, &key);
        it = tmp;
        pi = &it;
        pi2 = &it;
        /* MATCH HACK */
        (void)pe;
        (void)pi;
        (void)pe;
        (void)pi;
        (void)pi2;
        eq = it == end;
        eq2 = eq;
        ne = !(u8)eq2;
        if (ne != 0) {
            pv = (void **)&fn_1_171A0(&reg->pre, &key)->val;
            ((void (*)(void))*pv)();
        }
        fn_1_18580((LNODE *)pair->val, fn_1_16708);
        f0 = (REGNODE *)&reg->post.root;
        f1 = f0;
        end2 = f1;
        pf = &end2;
        fn_1_1740C(&tmp2, &reg->post, &key);
        it2 = tmp2;
        pj = &it2;
        pj2 = &it2;
        (void)pf; /* MATCH HACK */
        (void)pj;
        (void)pf;
        (void)pj;
        (void)pj2;
        eqb = it2 == end2;
        eqb2 = eqb;
        neb = (u8)!eqb2;
        if (neb != 0) {
            pw = (void **)&fn_1_171A0(&reg->post, &key)->val;
            ((void (*)(void))*pw)();
        }
    }
}
#pragma cplusplus reset
#pragma cplusplus on
/* A bound member function call `(obj->*fn)(arg)`. */
class M708PtmfObj {};
typedef void (M708PtmfObj::*M708PTMFN)(void *);
typedef void (M708PtmfObj::*M708PTMFN0)();
#pragma cplusplus reset
#pragma cplusplus on
extern "C" void EngineUpdateB(void)
{
    /* stack objects, highest slot first: for_each(types.begin(), types.end(), bind(&Registry::update, reg)) with
       every functor and iterator copy in memory */
    M708BOUND ret;
    M708BOUND bc;
    M708BOUND b;
    M708PTMF m3;
    M708PTMF m1;
    M708PTMF m2;
    REGNODE *i;
    REGNODE *bvar;
    REGNODE *volatile last2;
    REGNODE *last;
    M708REG *volatile t1;
    M708REG *volatile t2;
    M708PTMF *volatile pm3;
    M708BOUND *volatile pb1;
    M708BOUND *volatile pb2;
    REGNODE *volatile e1;
    REGNODE **volatile pl;
    REGNODE **volatile pbv;
    REGPAIR *volatile kp;
    M708REG *reg;
    M708BOUND *rb1;
    M708BOUND *rb3;
    REGNODE **rl1;
    REGNODE **rl2;
    REGNODE **pd;
    REGNODE **rv1;
    REGNODE **rv2;
    M708REG *rg2;
    M708REG *rg3;
    REGPAIR *kr;
    M708REG *rg1;
    void *o;
    REGNODE *e;
    REGNODE *b0;

    t1 = lbl_1_bss_40;
    t2 = t1;
    reg = t2;
    m1 = lbl_1_data_1290;
    m2 = m1;
    m3 = m2;
    pm3 = &m3;
    rg1 = reg;
    b.mfn = m3;
    pb1 = &b;
    rb1 = pb1;
    b.obj = rg1;
    pb2 = &b;
    rb3 = &b;
    bc = *rb3;
    rg2 = reg;
    e1 = (REGNODE *)&rg2->types.root;
    e = e1;
    last = e;
    rl1 = &last;
    pl = &last;
    rl2 = &last;
    last2 = *rl2;
    rg3 = reg;
    pd = &rg3->types.begin;
    b0 = *pd;
    bvar = b0;
    rv1 = &bvar;
    pbv = &bvar;
    rv2 = &bvar;
    i = *rv2;
    /* MATCH HACK */
    (void)rb1, (void)rb1;
    (void)rl1, (void)rl1;
    (void)rv1, (void)rv1;
    while (i != last2) {
        kp = &i->pair;
        kr = kp;
        o = bc.obj;
        (((M708PtmfObj *)o)->*(*(M708PTMFN *)&bc.mfn))(kr);
        fn_1_12258(&i);
    }
    ret.mfn = bc.mfn;
    ret.obj = bc.obj;
}
#pragma cplusplus reset
#pragma dont_inline reset
void Game_OnExit(void)
{
}
/* Broadcast message handler: message 9 clears holder.playing, message 5 sets holder.done. */
void Game_BroadcastMsg(M708GAME *game, M708MSG *msg)
{
    switch (msg->type) {
        case 9: {
            M708HOLDER *h = (M708HOLDER *)game->holder;

            h->playing = 0;
            break;
        }
        case 5: {
            M708HOLDER *h = (M708HOLDER *)game->holder;

            h->done = 1;
            break;
        }
    }
}
s32 GameShell_IsWinner(s32 player)
{
    GAMESHELL *shell;
    GAMESHELL *s = ShellInst;
    GAMESHELL *s2 = s;
    s32 *winner;
    s32 i;

    shell = s2;
    winner = shell->winner;
    for (i = 0; i < 8; i++) {
        if (player == winner[i]) {
            return 1;
        }
    }
    return 0;
}
#pragma dont_inline on
void GameShell_MesStart(void)
{
    GAMESHELL *s = ShellInst;
    GAMESHELL *s2 = s;
    GAMESHELL *shell = s2;

    shell->mesId = GMesCreate(2, 0);
}
#pragma dont_inline reset
#pragma dont_inline on
s32 GameShell_MesDone(void)
{
    GAMESHELL *s = ShellInst;
    GAMESHELL *s2 = s;
    GAMESHELL *shell = s2;
    s32 done = 0;

    if (!GMesStatGet(-1)) {
        u32 idle = shell->mode <= 0;

        if ((u8)idle) {
            done = 1;
        }
    }
    return done;
}
#pragma dont_inline reset
#pragma dont_inline on
void GameShell_MesFinish(void)
{
    GAMESHELL *s = ShellInst;
    GAMESHELL *s2 = s;
    GAMESHELL *shell = s2;

    shell->mesId = GMesCreate(2, 1);
}
#pragma dont_inline reset
void GameShell_ShowResult(void)
{
    s32 tmp;
    GAMESHELL *s = ShellInst;
    GAMESHELL *s2 = s;
    GAMESHELL *shell = s2;
    s32 *winner;
    s32 chr[8];
    s32 n, i, j, k, m;

    shell->mode = ShellTimeB;
    winner = shell->winner;
    for (n = 0; n < 8; n++) {
        if (winner[n] < 0) {
            break;
        }
        winner[n] |= GwPlayerConf[winner[n]].grp << 16;
    }
    if (n == 0) {
        GMesCreate(2, 2);
        return;
    }
    for (i = 1; i < n; i++) {
        for (j = i; j >= 1 && winner[j - 1] > winner[j]; j--) {
            tmp = winner[j - 1];
            winner[j - 1] = winner[j];
            winner[j] = tmp;
        }
    }
    for (k = 0; k < n; k++) {
        winner[k] &= 0xFFFF;
    }
    for (m = 0; m < 8; m++) {
        s32 val;

        if (winner[m] < 0) {
            val = -1;
        } else {
            val = GwPlayerConf[winner[m]].charNo;
        }
        chr[m] = val;
    }
    GMesCreate(4, 3, chr[0], chr[1], chr[2], chr[3], chr[4], chr[5], chr[6], chr[7]);
}
/* The game thread functions below are in address order. */
void Game_RoundLoop(M708GAME *game);
void Game_FadeOutIn(M708GAME *game);
void Game_Wait(M708GAME *game, f32 sec);
/* The game data holder, as the thread functions read it. */
static M708HOLDER *Game_Holder(M708GAME *game)
{
    return (M708HOLDER *)game->holder;
}
/* Game thread body: intro, round loop, result message, then parks forever. */
void Game_Run(M708GAME *game)
{
    s32 bgm;
    M708HOLDER *h1 = (M708HOLDER *)game->holder;
    u8 *playing = &h1->playing;
    M708HOLDER *h2 = (M708HOLDER *)game->holder;
    u8 *done = &h2->done;

    WipeFadeIn();
    while ((u8)WipeStatGet()) {
        ThreadYield((THREADOBJ *)game->thread, 0);
    }
    fn_1_7070(0x536);
    SeqLog(0, 0, lbl_1_rodata_158);
    *playing = 1;
    Game_Wait(game, lbl_1_rodata_158);
    bgm = HuAudBGMPlay(0x33);
    GameShell_MesStart();
    while (!(u8)GameShell_MesDone()) {
        ThreadYield((THREADOBJ *)game->thread, 0);
    }
    fn_1_248F4(lbl_1_rodata_15C, lbl_1_rodata_160);
    Game_RoundLoop(game);
    HuAudSStreamFadeOut(bgm, 1000);
    GameShell_MesFinish();
    while (!(u8)GameShell_MesDone()) {
        ThreadYield((THREADOBJ *)game->thread, 0);
    }
    Game_FadeOutIn(game);
    GameShell_ShowResult();
    SeqLog(0, 8, lbl_1_rodata_158);
    HuAudJinglePlay((s16)(*done ? 0x68 : 0x6A));
    while (!(u8)GameShell_MesDone()) {
        ThreadYield((THREADOBJ *)game->thread, 0);
    }
    GameShell_Finish();
    while (1) {
        ThreadYield((THREADOBJ *)game->thread, -1);
    }
}
void Game_RoundLoop(M708GAME *game)
{
    M708HOLDER *h1 = (M708HOLDER *)game->holder;
    u8 *playing = &h1->playing;
    M708HOLDER *h2 = (M708HOLDER *)game->holder;
    M708TIMER *timer = &h2->timerWrap;
    s32 round;

    SeqLog(0, 1, lbl_1_rodata_158);
    for (round = 0; round < 9 && !Game_Holder(game)->done; round++) {
        SeqLog(0, 2, lbl_1_rodata_158);
        *playing = 1;
        Game_Wait(game, lbl_1_rodata_164);
        MgTimerWrap_ParamSet(timer, lbl_1_bss_3C, 0, 0);
        MgTimerWrap_ModeOnSet(timer, 1);
        SeqLog(0, 3, lbl_1_rodata_158);
        *playing = 1;
        while (*playing && !MgTimerWrap_DoneCheck(timer)) {
            ThreadYield((THREADOBJ *)game->thread, 0);
        }
        MgTimerWrap_Stop(timer);
        SeqLog(0, 4, lbl_1_rodata_158);
        Game_Wait(game, lbl_1_rodata_168);
    }
    SeqLog(0, 6, lbl_1_rodata_158);
}
void Game_FadeOutIn(M708GAME *game)
{
    u8 *t = (u8 *)game;
    u8 *t2;

    if (t != 0) {
        t += 0x30;
    }
    GameShell_FadeOutWait(t);
    fn_1_248F4(lbl_1_rodata_158, lbl_1_rodata_158);
    SeqLog(0, 7, lbl_1_rodata_158);
    t2 = (u8 *)game;
    if (t2 != 0) {
        t2 += 0x30;
    }
    GameShell_FadeInWait(t2);
}
/* Yields to the engine for the given time, or until holder.done is set. */
void Game_Wait(M708GAME *game, f32 sec)
{
    s32 i;

    for (i = 0; (f32)i < SecToFramesF32(sec); i++) {
        if (Game_Holder(game)->done) {
            return;
        }
        ThreadYield((THREADOBJ *)game->thread, 0);
    }
    while (Game_Holder(game)->playing) {
        if (Game_Holder(game)->done) {
            return;
        }
        ThreadYield((THREADOBJ *)game->thread, 0);
    }
}
/* Job r1p5: small constructors, destructors and thunks. */
extern f32 lbl_1_rodata_488;
extern f32 lbl_1_rodata_498;
extern f32 lbl_1_rodata_49C;
extern f32 lbl_1_rodata_4A0;
extern f32 lbl_1_rodata_4A4;
extern f32 lbl_1_rodata_4A8;
extern f64 lbl_1_rodata_180;
extern f64 lbl_1_rodata_198;
extern s32 lbl_1_bss_30;
extern s32 lbl_1_bss_34;
extern s32 lbl_1_bss_38;
extern s32 lbl_1_bss_48;
extern s32 lbl_1_bss_4C;
extern s32 lbl_1_bss_50;
extern s32 lbl_1_bss_58;

/* Owner of the game data (holder): destroys its parts, then frees it. */
void *Holder_dtor(M708HOLDERREF *ref, s16 del)
{
    M708HOLDER *h;

    if (ref != 0) {
        h = ref->h;
        if (h != 0) {
            fn_1_1404(&h->flags, -1);
            fn_1_25F44(&h->timerWrap.timer, -1);
            fn_1_163F4((M708REG *)&h->base[4], -1);
            fn_1_11288(h, -1);
            OpDelete(h);
        }
        if (del > 0) {
            OpDelete(ref);
        }
    }
    return ref;
}
/* Static constructor: frame counts of the intro, result and round times. */
void fn_1_1D60(void)
{
    lbl_1_bss_30 = SecToFrames(2);
    lbl_1_bss_34 = (s32)SecToFramesF(lbl_1_rodata_180);
    lbl_1_bss_38 = (s32)SecToFramesF(lbl_1_rodata_180);
    lbl_1_bss_3C = SecToFrames(20);
}
asm void fn_1_1DF4(void)
{
    nofralloc
    subi r3, r3, 0x30
    b Game_Run
}
asm void fn_1_1DFC(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_1688
}
asm void fn_1_1E04(void)
{
    nofralloc
    subi r3, r3, 0x368
    b Game_BroadcastMsg
}
asm void fn_1_1E0C(void)
{
    nofralloc
    subi r3, r3, 0x368
    b fn_1_1688
}
/* Static constructor: frame counts of the second time block. */
void fn_1_1E74(void)
{
    lbl_1_bss_48 = SecToFrames(2);
    lbl_1_bss_4C = (s32)SecToFramesF(lbl_1_rodata_198);
    lbl_1_bss_50 = (s32)SecToFramesF(lbl_1_rodata_198);
}
void fn_1_2188(M708CLOCK *self)
{
    Clock_Update(self);
}
asm void fn_1_25F0(void)
{
    nofralloc
    subi r3, r3, 0x10
    b Clock_Msg
}
asm void fn_1_25F8(void)
{
    nofralloc
    subi r3, r3, 0x10
    b Clock_dtor
}
/* Static constructor. */
void fn_1_25C0(void)
{
    lbl_1_bss_58 = SecToFrames(20);
}
void *fn_1_2564(void *self, s16 del)
{
    if (self != 0) {
        lbl_1_bss_24 = NULL;
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
void fn_1_3454(void)
{
}
/* Sets the state delegate to data_1AC. */
void fn_1_3494(M708PLAYEROBJ *self)
{
    M708PTMF st = *(M708PTMF *)lbl_1_data_1AC;

    self->state = st;
}
void fn_1_1AD5C(M708MODELREC *thisP)
{
    Hu3DModelShadowReset(thisP->model);
}
#pragma dont_inline on
void ModelRec_ShadowMapSet(M708MODELREC *self)
{
    Hu3DModelShadowMapSet(self->model);
}
#pragma dont_inline reset
/* Default viewport: sizes, margins, field of view and bias. */
void Vport_Default(M708VPORT *v)
{
    v->w = lbl_1_rodata_498;
    v->h = lbl_1_rodata_49C;
    v->mLeft = lbl_1_rodata_4A0;
    v->mRight = lbl_1_rodata_4A0;
    v->mTop = lbl_1_rodata_4A4;
    v->mBottom = lbl_1_rodata_4A4;
    v->fov = lbl_1_rodata_4A8;
    v->biasX = lbl_1_rodata_488;
    v->biasY = lbl_1_rodata_488;
}
/* Model record plus an empty motion cache, copied from another record. */
M708MODEL2 *fn_1_1B994(M708MODEL2 *m, M708MODELREC *volatile src)
{
    fn_1_1A110((M708MODELREC *)m, src);
    {
        M708VEC *m1 = &m->motions;
        M708VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return m;
}
#pragma dont_inline on
/* Vector with a model: destroys the vector part, then the model record. */
void *fn_1_1BA00(M708MODELVEC *self, s16 del)
{
    if (self != 0) {
        if (&self->vec != 0) {
            if (&self->vec != 0) {
                fn_1_1C784(&self->vec, 0);
            }
        }
        if (self != 0) {
            if (self != 0) {
                fn_1_1A1C4(&self->rec, -1);
            }
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma dont_inline reset
#pragma dont_inline on
void *fn_1_D0(M708MODELVEC *self, s16 del)
{
    if (self != 0) {
        fn_1_1BA00(self, 0);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma dont_inline reset
/* Vector of s32: frees the buffer, then the object. */
void *fn_1_3194(M708INTVEC *self, s16 del)
{
    if (self != 0) {
        if (self != 0) {
            s32 *const *p = &self->data;

            if (*p != 0) {
                s32 **q = &self->data;
                s32 *d = *q;

                OpDelete(d);
            }
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
void *fn_1_6414(M708INTVEC *self, s16 del)
{
    if (self != 0) {
        if (self != 0) {
            if (self != 0) {
                s32 *const *p = &self->data;

                if (*p != 0) {
                    s32 **q = &self->data;
                    s32 *d = *q;

                    OpDelete(d);
                }
            }
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
void *fn_1_D450(M708INTVEC *self, s16 del)
{
    if (self != 0) {
        if (self != 0) {
            if (self != 0) {
                s32 *const *p = &self->data;

                if (*p != 0) {
                    s32 **q = &self->data;
                    s32 *d = *q;

                    OpDelete(d);
                }
            }
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
/* vector<M708MOTENT> destructor shape: clear, free the buffer, free the object. */
#pragma dont_inline on
M708VEC *fn_1_10970(M708VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_109FC(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
M708VEC *fn_1_1C784(M708VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_1C810(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline reset
/* Player ranking: selection sort, median of three and quicksort of player pointers by score row. */
#define M708_SWAP(a, b)                \
    {                                  \
        M708PLAYEROBJ *swapTmp = *(a); \
        *(a) = *(b);                   \
        *(b) = swapTmp;                \
    }
/* In address order: the quicksort first, so its two helpers stay out of line. */
void Players_Sort(M708PLAYEROBJ **first, M708PLAYEROBJ **last, M708PLCMP cmp)
{
    /* The pivot candidates are shifted by a counter running over -4..4 (lbl_1_bss_8C). */
    const s32 range = 5;
    s32 n;
    M708PLAYEROBJ **piv;
    M708PLAYEROBJ **i;
    M708PLAYEROBJ **j;

    for (;;) {
        n = last - first;
        if (n <= 1) {
            break;
        }
        if (n <= 20) {
            Players_SelectSort(first, last, cmp);
            break;
        }
        if (lbl_1_bss_90 == 0) {
            lbl_1_bss_8C = -4;
            lbl_1_bss_90 = 1;
        }
        i = first + (n / 4 + lbl_1_bss_8C % range);
        if ((lbl_1_bss_8C = lbl_1_bss_8C + 1) >= 5) {
            lbl_1_bss_8C = -4;
        }
        j = first + (n * 3 / 4 + lbl_1_bss_8C % range);
        if ((lbl_1_bss_8C = lbl_1_bss_8C + 1) >= 5) {
            lbl_1_bss_8C = -4;
        }
        piv = last - 1;
        Players_Median3(i, j, piv, cmp);
        i = first;
        j = piv;
        while (cmp(*i, *piv)) {
            i++;
        }
        do {
            j--;
            if (i == j) {
                break;
            }
        } while (!cmp(*j, *piv));
        if (i < j) {
            M708_SWAP(i, j);
            i++;
            for (;;) {
                while (cmp(*i, *piv)) {
                    i++;
                }
                do {
                    j--;
                } while (!cmp(*j, *piv));
                if (i >= j) {
                    break;
                }
                M708_SWAP(i, j);
                i++;
            }
        }
        if (i == first) {
            M708_SWAP(i, piv);
            i++;
            j = last;
            if (!cmp(*first, *--j)) {
                for (; i != last && !cmp(*first, *i); i++) {
                }
                if (i < j) {
                    M708_SWAP(i, j);
                }
            }
            if (i < j) {
                for (;;) {
                    while (!cmp(*first, *i)) {
                        i++;
                    }
                    while (cmp(*first, *--j)) {
                    }
                    if (i >= j) {
                        break;
                    }
                    M708_SWAP(i, j);
                    i++;
                }
            }
            first = i;
        } else if (i - first < last - i) {
            Players_Sort(first, i, cmp);
            first = i;
        } else {
            Players_Sort(i, last, cmp);
            last = i;
        }
    }
}
void Players_Median3(M708PLAYEROBJ **a, M708PLAYEROBJ **b, M708PLAYEROBJ **c, M708PLCMP cmp)
{
    s32 ac;
    s32 cb;

    ac = !cmp(*c, *a);
    cb = !cmp(*b, *c);
    if ((u8)ac == 0 || (u8)cb == 0) {
        if ((u8)ac == 0 && (u8)cb == 0) {
            M708_SWAP(a, b);
        } else {
            if (cmp(*b, *a)) {
                M708_SWAP(a, b);
            }
            if ((u8)ac) {
                M708_SWAP(b, c);
            } else {
                M708_SWAP(a, c);
            }
        }
    }
}
void Players_SelectSort(M708PLAYEROBJ **first, M708PLAYEROBJ **last, M708PLCMP cmp)
{
    M708PLAYEROBJ **end;
    M708PLAYEROBJ **i;
    M708PLAYEROBJ **min;
    M708PLAYEROBJ **m2;
    M708PLAYEROBJ **m3;

    if (first != last) {
        end = last - 1;
        for (; first < end;) {
            i = first;
            min = i;
            if (i != last) {
                i++;
                for (; i != last;) {
                    if (cmp(*i, *min)) {
                        min = i;
                    }
                    i++;
                }
            }
            m2 = min;
            m3 = m2;
            if (m3 != first) {
                M708_SWAP(m3, first);
            }
            first++;
        }
    }
}
/* Adds a player to the first free winner slot of the shell. */
/* Exit stage: keep running the shell until the wipe ends, then onExit, delete it, free char models and return to the board. */
#pragma dont_inline off
#pragma cplusplus on
extern "C" void GameShell_ExitObjFunc(OMOBJ *obj)
{
    GAMESHELL *shell;
    GAMESHELL *del;
    s32 done;
    s32 ret;
    GAMESHELL *s = ShellInst;

    shell = s;
    if (WipeCheckEnd()) {
        ((GameShellV *)shell)->update();
        done = 0;
        if (shell->mode > 0 && --shell->mode == 0) {
            done = 1;
        }
        (void)done; // MATCH HACK
        return;
    }
    ((GameShellV *)shell)->onExit();
    del = shell;
    if (del != 0) {
        del = (GAMESHELL *)((GameShellV *)del)->vdtor(1);
    }
    CharModelKill(-1);
    if (ShellExitNormal == 0) {
        ret = 1;
    } else {
        ret = shell->retHis;
    }
    omOvlReturnEx(ret, 1);
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline on
void GameShell_WinnerAdd(s32 player)
{
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 i;

    s = ShellInst;
    s2 = s;
    shell = s2;
    winner = shell->winner;

    for (i = 0; i < 8; i++) {
        if (winner[i] < 0) {
            winner[i] = player;
            break;
        }
    }
}
#pragma dont_inline reset
/* Orders players by score; true when a is ahead of b (rows count as 0 when missing). */
/* The player's score row (NULL before the rows exist). */
static M708SBROW *Player_Row(M708PLAYEROBJ *p)
{
    return p->row;
}
s32 Player_ScoreGreater(M708PLAYEROBJ *a, M708PLAYEROBJ *b)
{
    s32 sa;
    s32 sb;
    s32 sa2;
    s32 sb2;

    if (Player_Row(a) == 0) {
        sa = 0;
    } else {
        sa = ScoreRow_Count(Player_Row(a));
    }
    sa2 = sa;
    if (Player_Row(b) == 0) {
        sb = 0;
    } else {
        sb = ScoreRow_Count(Player_Row(b));
    }
    sb2 = sb;
    return sa2 > sb2;
}
/* Per frame after the rows moved: sort players by score, find the lowest, and report every finished row as a winner. */
void Players_Rank(void)
{
    M708PLAYEROBJ *pl;
    s32 i;
    s32 score;
    s32 best;
    M708PLAYEROBJ **pp2;
    s32 idx;
    s32 n2;
    s32 bestIdx;
    M708PLAYEROBJ **end;
    M708PLAYEROBJ **end2;
    M708PLAYEROBJ **begin;
    M708PLAYEROBJ **begin2;
    s32 n;
    M708PLAYEROBJ **pp;
    M708SBROW *row;
    M708SBROW *row2;
    s32 slot;

    end = (M708PLAYEROBJ **)lbl_1_bss_7C.data + lbl_1_bss_7C.count;
    end2 = end;
    begin = (M708PLAYEROBJ **)lbl_1_bss_7C.data;
    begin2 = begin;
    Players_Sort(begin2, end2, (M708PLCMP)Player_ScoreGreater);
    n = lbl_1_bss_7C.count;
    n2 = n;
    best = 4;
    bestIdx = 3;
    for (i = 0; i < n2; i++) {
        pp = (M708PLAYEROBJ **)lbl_1_bss_7C.data + i;
        pp2 = pp;
        pl = *pp2;
        row = pl->row;
        score = ScoreRow_Count(row);
        if (best > score) {
            best = score;
            if (score > 0) {
                idx = i;
            } else {
                idx = 3;
            }
            bestIdx = idx;
        }
        row2 = pl->row;
        if ((u8)ScoreRow_Done(row2)) {
            lbl_1_bss_88++;
            slot = pl->chr.slot;
            GameShell_WinnerAdd(slot);
        }
    }
}
/* Clock object: advances its time by the scaled real time, then turns the three hands to the calendar time. */
extern f64 lbl_1_rodata_1A8;
extern f64 lbl_1_rodata_1B0;
extern f64 lbl_1_rodata_1B8;
extern f64 lbl_1_rodata_1C0;
extern f64 lbl_1_rodata_1C8;
extern f64 lbl_1_rodata_1D0;
extern f64 lbl_1_rodata_1D8;
extern f64 lbl_1_rodata_1E0;
void Clock_Update(M708CLOCK *self)
{
    OSCalendarTime ct;

    self->time = (u64)((f64)self->time + lbl_1_rodata_1A8 * (f64)OS_TIMER_CLOCK);
    OSTicksToCalendarTime(self->time, &ct);
    *self->hand0 = lbl_1_rodata_1B0 * ((f64)ct.sec / lbl_1_rodata_1B8);
    *self->hand1 = lbl_1_rodata_1B0 * ((f64)ct.min / lbl_1_rodata_1B8 + (f64)ct.sec / lbl_1_rodata_1C0);
    *self->hand2 = lbl_1_rodata_1C8 * ((f64)ct.sec / lbl_1_rodata_1D0 + ((f64)ct.hour / lbl_1_rodata_1D8 + (f64)ct.min / lbl_1_rodata_1E0));
}
/* Clock object destructor. */
void *Clock_dtor(M708CLOCK *self, s16 del)
{
    if (self != 0) {
        self->base.vtbl = (void **)lbl_1_data_F4;
        self->hubVtbl = lbl_1_data_F4 + 0x10;
        if (&self->mdlB != 0) {
            if (&self->mdlB != 0) {
                fn_1_1A1C4(&self->mdlB, -1);
            }
        }
        if (&self->mdlA != 0) {
            if (&self->mdlA != 0) {
                fn_1_1A1C4(&self->mdlA, -1);
            }
        }
        fn_1_118FC(&self->hubVtbl, 0);
        fn_1_16278(self, 0);
        if (self != 0) {
            lbl_1_bss_24 = NULL;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
/* Clock message handler: message 7 shows the second model and casts the shadow. */
void Clock_Msg(M708CLOCK *self, M708MSG *msg)
{
    switch (msg->type) {
        case 7:
            fn_1_1A20C(&self->mdlB, 1);
            Clock_CastShadow(self);
            break;
    }
}
extern char lbl_1_data_E7[];
extern f64 lbl_1_rodata_1F8;
extern f64 lbl_1_rodata_200;
extern f32 lbl_1_rodata_208;
extern f32 lbl_1_rodata_20C;
extern f32 lbl_1_rodata_210;
typedef struct M708ShadowCaster_s {
    /* 0x0 */ f32 a;
    /* 0x4 */ f32 b;
    /* 0x8 */ f32 c;
    /* 0xC */ f32 d;
} M708SHADOWCASTER;
/* Casts the clock model's shadow: builds a one-shot shadow wrapper from the global light, runs it, then frees it. */
#pragma cplusplus on
extern "C" void Clock_CastShadow(M708CLOCK *self)
{
    M708SHADOW sh;
    Vec dir;
    Vec pos;
    M708SHADOWCASTER caster;
    GXColor color;
    f64 bb;
    f32 dd;

    fn_1_1A65C(&self->mdlA, lbl_1_data_E7, &pos, &dir, &color);
    dir.y = dir.y - lbl_1_rodata_1F8;
    bb = lbl_1_rodata_200;
    caster.a = lbl_1_rodata_208;
    caster.b = bb;
    caster.c = lbl_1_rodata_208;
    dd = lbl_1_rodata_20C;
    caster.d = dd;
    Shadow_ctor(&sh, 0xF, &dir, lbl_1_rodata_210);
    Shadow_AddCaster(&sh, (s32)&caster, 0xFFFF);
    ((M708VNode *)&sh)->v0C();
    ModelRec_ShadowMapSet(&self->mdlA);
    Shadow_dtor(&sh, -1);
}
#pragma cplusplus reset
/* Runs the member function pointer f on every player of the player vector (bss_7C). */
#pragma cplusplus on
extern "C" void Players_CallState(M708PTMF *f)
{
    /* stack objects, highest slot first */
    M708PTMF ret;
    M708PTMF fn;
    M708PTMF c;
    M708PTMF a;
    M708PTMF b;
    void **it;
    M708PTMF *p2;
    void **end;
    void *obj;
    M708PTMF *pc;
    void **e0;
    void **e1;
    void **b0;
    void **b1;

    a = *f;
    b = a;
    c = b;
    pc = &c;
    p2 = &c;
    fn = *p2;
    e0 = (void **)lbl_1_bss_7C.data + lbl_1_bss_7C.count;
    e1 = e0;
    end = e1;
    b0 = (void **)lbl_1_bss_7C.data;
    b1 = b0;
    it = b1;
    (void)pc; // MATCH HACK
    for (; it != end; it++) {
        obj = *it;
        (((M708PtmfObj *)obj)->*(*(M708PTMFN0 *)&fn))();
    }
    ret = fn;
}
#pragma cplusplus reset
/* Runs the state delegate of the object. */
asm void fn_1_2D44(M708PLAYEROBJ *self)
{
    nofralloc
    stwu r1, -0x10(r1)
    mflr r0
    stw r0, 0x14(r1)
    stw r31, 0xc(r1)
    mr r31, r3
    mr r3, r31
    addi r12, r31, 0x2c
    bl __ptmf_scall
    nop
    lwz r31, 0xc(r1)
    lwz r0, 0x14(r1)
    mtlr r0
    addi r1, r1, 0x10
    blr
}
/* Player object destructor: virtual-deletes hook, score row and props, frees the model, then the bases. */
#pragma cplusplus on
extern "C" void *Player_dtor(M708PLAYEROBJ *p, s16 del)
{
    if (p != 0) {
        M708HOOK *hook;
        M708SBROW *row;
        M708PROPOBJ *prop;

        p->vtbl = lbl_1_data_230;
        p->node.vtbl = (void **)(lbl_1_data_230 + 8);
        if (&p->hook != 0) {
            hook = p->hook;
            if (hook != 0) {
                hook = (M708HOOK *)((M708VObj *)hook)->vdtor(1);
            }
        }
        if (&p->row != 0) {
            row = p->row;
            if (row != 0) {
                row = (M708SBROW *)((M708VNode *)row)->vdtor(1);
            }
        }
        if (&p->model != 0) {
            fn_1_D0((M708MODELVEC *)p->model, 1);
        }
        if (&p->prop != 0) {
            prop = p->prop;
            if (prop != 0) {
                prop = (M708PROPOBJ *)((M708VNode *)prop)->vdtor(1);
            }
        }
        fn_1_16278(&p->node, 0);
        fn_1_1D8D4(p, 0);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}
#pragma cplusplus reset
/* Char motion wrapper destructor: kills every cached motion, closes the data, destroys the cache and base. */
M708CHAR *fn_1_FA3C(M708CHAR *c, s16 del)
{
    if (c != 0) {
        void (*volatile kill)(s16, u32);
        M708KILLFN g;
        M708KILLFN f;
        M708KILLFN *pf2;
        M708KILLFN *pf4;
        M708MOTENT **pe;
        M708MOTENT **pb;
        s16 id;
        M708KILLFN *pf;
        M708KILLFN *pf3;
        M708KILLFN *pg;
        M708MOTENT *last;
        M708MOTENT *first;

        kill = (void (*)(s16, u32))CharMotionKill;
        id = (s16)c->id;
        f.fn = kill;
        pf = &f;
        pf2 = pf;
        f.id = (s16)id;
        pf3 = &f;
        pf4 = &f;
        g = *pf4;
        /* MATCH HACK */
        (void)pf2;
        (void)pf2;
        (void)pf3;
        pg = &g;
        pe = (M708MOTENT **)&c->motions.data;
        last = *pe + c->motions.count;
        pb = (M708MOTENT **)&c->motions.data;
        first = *pb;
        fn_1_102C0(first, last, pg);
        CharMotionDataClose((s16)c->id);
        if (&c->motions != 0) {
            if (&c->motions != 0) {
                fn_1_10970(&c->motions, 0);
            }
        }
        if (c != 0) {
            if (c != 0) {
                fn_1_1A1C4((M708MODELREC *)c, -1);
            }
        }
        if (del > 0) {
            OpDelete(c);
        }
    }
    return c;
}
#pragma dont_inline on
/* Shape motion finished? (1 when there is none) */
s32 ModelRec_ShapeDone(M708MODELREC *thisP)
{
    u32 attr;
    f32 mx;
    f32 t0;
    f32 t;
    f32 mx0;

    if (Hu3DMotionShapeIDGet((s16)thisP->model) < 0) {
        return 1;
    }
    attr = Hu3DModelMotionAttrGet((s16)thisP->model) & ~0x40000000;
    if (attr & 0x40000040) {
        return 0;
    }
    t0 = Hu3DMotionShapeTimeGet((s16)thisP->model);
    t = t0;
    if (attr & 0x40000100) {
        return t <= 0.0f;
    }
    mx0 = Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
    mx = mx0;
    return t >= mx;
}
#pragma dont_inline reset
extern f64 lbl_1_rodata_280;
/* Starts the prop's motion and arms its timer. */
#pragma dont_inline on
void Prop_Start(M708PROPOBJ *self)
{
    s32 frames;

    fn_1_1BE6C((M708MOTMODEL *)&self->mdl, 0x570004, 0);
    frames = (s32)SecToFramesF(lbl_1_rodata_280);
    self->s34 = frames;
}
#pragma dont_inline reset
void Player_StatePropStart(M708PLAYEROBJ *self)
{
    M708PROPOBJ *prop = self->prop;

    Prop_Start(prop);
}
#pragma dont_inline on
/* Motion model update: counts the timer down (plays the sound at zero), reports whether the shape motion finished. */
u8 MotModel_Update(M708MOTMODEL *self)
{
    u8 expired;

    if (self->flag14) {
        return 1;
    }
    expired = 0;
    if (self->timer > 0) {
        if (--self->timer == 0) {
            expired = 1;
        }
    }
    if (expired) {
        fn_1_7070(self->chr + 0x52A);
    }
    if (!(u8)ModelRec_ShapeDone((M708MODELREC *)self)) {
        return 0;
    }
    if (self->flag14b) {
        self->flag14b = 0;
        fn_1_1A20C((M708MODELREC *)self, 1);
    }
    return 1;
}
#pragma dont_inline reset
/* Player state: once the motion model finishes, switch to state data_1B8. */
void Player_StateWait(M708PLAYEROBJ *self)
{
    M708MOTMODEL *model = self->model;

    if ((u8)MotModel_Update(model)) {
        M708PTMF st = *(M708PTMF *)lbl_1_data_1B8;

        self->state = st;
    }
}
/* Player state: arm the hook (vtable slot 3), clear the flags, switch to state data_1C4. */
#pragma cplusplus on
extern "C" void Player_StateStart(M708PLAYEROBJ *self)
{
    M708HOOK *hook;
    M708PTMF st;

    self->f50 = 1;
    hook = self->hook;
    ((M708VObj *)hook)->v0C();
    self->f3C = 0;
    self->f38 = 0;
    st = *(M708PTMF *)lbl_1_data_1C4;
    self->state = st;
}
#pragma cplusplus reset
/* Player state: if the hook flag is set call hook slot 4, else switch to state data_1D0. */
#pragma cplusplus on
extern "C" void fn_1_3600(M708PLAYEROBJ *self)
{
    if (self->f50) {
        M708HOOK *hook = self->hook;

        ((M708VObj *)hook)->v10();
    } else {
        M708PTMF st = *(M708PTMF *)lbl_1_data_1D0;

        self->state = st;
    }
}
#pragma cplusplus reset
#pragma dont_inline on
/* Motion model: play shape motion 0x57000B/0x57000D, trigger its sound, set flag. */
void fn_1_200(M708MOTMODEL *thisP, u8 flag)
{
    if (flag) {
        fn_1_1BE6C(thisP, 0x57000B, 0);
        fn_1_7070(thisP->chr + 0x52E);
    } else {
        fn_1_1BE6C(thisP, 0x57000D, 0);
        fn_1_7070(thisP->chr + 0x532);
    }
    thisP->flag14b = 1;
}
#pragma dont_inline reset
/* Player state: after the motion ends either score a point (flag set) or wait 2 s. */
void fn_1_3830(M708PLAYEROBJ *self)
{
    s32 t;
    M708MOTMODEL *model = self->model;
    M708SBROW *row;
    M708SBROW *row2;
    M708MOTMODEL *m2;
    M708PTMF stA;
    M708PTMF stB;

    if ((u8)MotModel_Update(model)) {
        if (self->f38) {
            fn_1_1DA1C(&self->chr, 0, 0x18);
            row = self->row;
            fn_1_227D0(row);
            row2 = self->row;
            if ((u8)ScoreRow_Done(row2)) {
                SeqLog(0, 5, lbl_1_rodata_244);
            }
            m2 = self->model;
            fn_1_200(m2, 1);
            stA = *(M708PTMF *)lbl_1_data_1F4;
            self->state = stA;
        } else {
            t = SecToFrames(2);
            self->f3C = t;
            stB = *(M708PTMF *)lbl_1_data_200;
            self->state = stB;
        }
    }
}
/* Player state: countdown f3C, then (or if flag f50) reset the motion model and go to state data_20C. */
void fn_1_396C(M708PLAYEROBJ *self)
{
    u8 expired = 0;

    if (self->f3C > 0) {
        if (--self->f3C == 0) {
            expired = 1;
        }
    }
    if (expired || !self->f50) {
        M708MOTMODEL *model = self->model;
        M708PTMF st;

        fn_1_200(model, 0);
        st = *(M708PTMF *)lbl_1_data_20C;
        self->state = st;
    }
}
/* Player state: when the motion model finishes switch to state data_218. */
void fn_1_3A34(M708PLAYEROBJ *self)
{
    M708MOTMODEL *model = self->model;

    if ((u8)MotModel_Update(model)) {
        M708PTMF st = *(M708PTMF *)lbl_1_data_218;

        self->state = st;
    }
}
/* Clears the hook flag. */
void fn_1_3AB4(M708PLAYEROBJ *self)
{
    self->f50 = 0;
}
/* Prop object: set the model's attribute bit 1. */
#pragma dont_inline on
void fn_1_5C60(M708PROPOBJ *self)
{
    fn_1_1A20C((M708MODELREC *)&self->mdl, 1);
}
#pragma dont_inline reset
/* Enable the shadow of the character model. */
void fn_1_1A884(M708MODELREC *thisP, M708VEC *out)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            void **pd = (void **)&out->data;
            void **at = (void **)((u8 *)*pd + out->count * 4);

            VecInsert((M708INTVEC *)out, (s32 *)at, 1, (s32 *)obj);
        }
    }
}
void fn_1_1A930(M708MODELREC *thisP, M708VEC *out, char *name)
{
    M708VEC tmp;
    M708VEC *a = &tmp;
    M708VEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_4AD4(b, 1, (s32 *)&name);
    fn_1_1AAE8(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        OpDelete(d);
    }
}
M708INTVEC *fn_1_1A9C8(M708INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    OpDelete(d);
                }
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
M708INTVEC *fn_1_1AA5C(M708INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                OpDelete(d);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
void fn_1_1AAE8(M708MODELREC *thisP, M708VEC *out, M708VEC *names)
{
    /* stack objects, highest slot first */
    char **volatile b1;
    char **volatile b2;
    char **volatile pnv;
    char **volatile er;
    char **volatile e1;
    char **volatile e2;
    u32 volatile cnt;
    char **it;
    u32 k;
    HSF_DATA *hsf;
    s32 i;
    HSF_OBJECT *obj;
    void **pd;
    void **pb;
    void **pnd;
    char **pn;
    void **pe;
    HSF_OBJECT *o2;
    void **at;

    out->count = 0;
    if (thisP->model >= 0) {
        hsf = Hu3DData[thisP->model].hsf;
        obj = hsf->object;
        for (i = 0; i < hsf->objectNum; i++, obj++) {
            o2 = obj;
            pd = (void **)&out->data;
            at = (void **)((u8 *)*pd + out->count * 4);
            VecInsert((M708INTVEC *)out, (s32 *)at, 1, (s32 *)o2);
        }
    }
    if ((u32)out->count != 0 && (u32)names->count != 0) {
        k = 0;
        goto otest;
        do {
            pb = (void **)&out->data;
            b1 = *pb;
            b2 = b1;
            it = b2;
            goto itest;
            do {
                pnd = (void **)&names->data;
                pnv = (char **)((u8 *)*pnd + k * 4);
                pn = pnv;
                if (strcmp(*pn, *it) == 0) {
                    er = (char **)fn_1_4BCC(out, (void **)it);
                    it = er - 1;
                }
                it++;
            itest:
                pe = (void **)&out->data;
                e1 = (char **)((u8 *)*pe + out->count * 4);
                e2 = e1;
            } while (it != e2);
            k++;
        otest:
            cnt = names->count;
        } while (k < cnt);
    }
}
#pragma dont_inline on
void fn_1_1AC64(M708CHAR *c)
{
    Hu3DModelShadowSet(c->model);
}
#pragma dont_inline reset
/* Player state: show the model at the start pose; skipped while other players are still playing (bss_88 > 0) unless the row is done. */
void fn_1_3AC8(M708PLAYEROBJ *self)
{
    M708PROPOBJ *prop = self->prop;
    M708SBROW *row;
    Vec pos;

    fn_1_5C60(prop);
    row = self->row;
    if ((u8)ScoreRow_Done(row)) {
        fn_1_1A5D8((M708MODELREC *)&self->chr.ch, 1);
    } else if (lbl_1_bss_88 > 0) {
        return;
    }
    fn_1_FCDC(&self->chr.ch, 0xB00000, 0x40000001);
    pos = lbl_1_rodata_24C;
    fn_1_1A32C((M708MODELREC *)&self->chr.ch, &pos);
    fn_1_10088(&self->chr.ch);
    fn_1_1AC64(&self->chr.ch);
}
#pragma dont_inline on
/* Character motion switch: starts motion `anim` with a shifted blend unless it already plays. */
void fn_1_FDAC(M708CHAR *c, s32 anim, f32 a, f32 b, s32 flags)
{
    s16 shift;
    s16 mot;
    s16 t;
    s16 sel;
    s16 cur;
    s16 target;

    if (CharMotionEndCheck((s16)c->id)) {
        t = -1;
    } else {
        s16 mdl = (s16)(s32)c->model;

        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    shift = CharMotionShiftIDGet((s16)c->id);
    if (shift < 0) {
        sel = cur;
    } else {
        sel = shift;
    }
    target = sel;
    mot = fn_1_1012C(c, anim);
    if (mot != target) {
        CharModelAttrSet((s16)c->id, 0x40000002);
        CharMotionShiftSet((s16)c->id, (s16)mot, b, a, flags);
    }
}
#pragma dont_inline reset
/* Player state: play the lose/win motion, then switch to state data_224. */
void fn_1_3B98(M708PLAYEROBJ *self)
{
    M708SBROW *row = self->row;
    M708PTMF st;

    if ((u8)ScoreRow_Done(row)) {
        fn_1_FDAC(&self->chr.ch, 0xB00006, SecToFramesF(lbl_1_rodata_258), lbl_1_rodata_244, 0);
    } else if (lbl_1_bss_88 <= 0) {
        fn_1_FDAC(&self->chr.ch, 0xAA0031, SecToFramesF(lbl_1_rodata_258), lbl_1_rodata_244, 0);
    }
    st = *(M708PTMF *)lbl_1_data_224;
    self->state = st;
}
/* Controller object destructor (vtbl data_250). */
M708CTLOBJ *fn_1_3C98(M708CTLOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->hubVtbl = lbl_1_data_250;
        thisP->obj.vtbl = (void **)(lbl_1_data_250 + 0x10);
        fn_1_16278(&thisP->obj, 0);
        fn_1_118FC(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
/* Controller message handler (vtbl data_250): switches every player to the state named by the message type, and arms or clears the type-0 callback. */
#pragma cplusplus on
extern "C" void fn_1_3D18(M708CTLOBJ *ctl, M708CTLMSG *volatile msg)
{
    /* the original keeps every struct copy and iterator in its own stack home: declaration order sets the frame layout */
    M708PTMF t1_0;
    M708PTMF t1_1;
    M708DELEGATE tmp;
    M708PTMF t1_2;
    M708PTMF t1_3;
    M708PTMF t1_4;
    M708PTMF t1_6;
    M708PTMF t1_7;
    M708PTMF t1_8;
    M708PTMF x_0, y_0, f_0, ret_0;
    M708PTMF x_1, y_1, f_1, ret_1;
    M708PTMF x_2, y_2, f_2, ret_2;
    M708PTMF x_3, y_3, f_3, ret_3;
    M708PTMF x_4, y_4, f_4, ret_4;
    M708PTMF x_6, y_6, f_6, ret_6;
    M708PTMF x_7, y_7, f_7, ret_7;
    M708PTMF x_8, y_8, f_8, ret_8;
    M708PTMF t2_0;
    M708PTMF t2_1;
    M708PTMF t2_2;
    M708PTMF t2_3;
    M708PTMF t2_4;
    M708PTMF t2_6;
    M708PTMF t2_7;
    M708PTMF t2_8;
    s32 volatile bestIdx;
    s32 volatile n2;
    void **volatile e_0;
    void **volatile e_1;
    void **volatile e_2;
    void **volatile e_3;
    void **volatile e_4;
    s32 volatile iv;
    void **volatile e_6;
    void **volatile e_7;
    void **volatile e_8;
    void *volatile obj_0;
    void *volatile obj_1;
    void *volatile obj_2;
    void *volatile obj_3;
    void *volatile obj_4;
    void *volatile obj_6;
    void *volatile obj_7;
    void *volatile obj_8;
    M708PTMF *volatile p1_0;
    M708PTMF *volatile p2_0;
    void **volatile ce0_0;
    void **volatile ce1_0;
    void **volatile cb0_0;
    void **volatile cb1_0;
    M708PTMF *volatile p1_1;
    M708PTMF *volatile p2_1;
    void **volatile ce0_1;
    void **volatile ce1_1;
    void **volatile cb0_1;
    void **volatile cb1_1;
    M708PTMF *volatile p1_2;
    M708PTMF *volatile p2_2;
    void **volatile ce0_2;
    void **volatile ce1_2;
    void **volatile cb0_2;
    void **volatile cb1_2;
    M708PTMF *volatile p1_3;
    M708PTMF *volatile p2_3;
    void **volatile ce0_3;
    void **volatile ce1_3;
    void **volatile cb0_3;
    void **volatile cb1_3;
    M708PTMF *volatile p1_4;
    M708PTMF *volatile p2_4;
    void **volatile ce0_4;
    void **volatile ce1_4;
    void **volatile cb0_4;
    void **volatile cb1_4;
    M708PLAYEROBJ **volatile end0;
    M708PLAYEROBJ **volatile end1;
    M708PLAYEROBJ **volatile begin0;
    M708PLAYEROBJ **volatile begin1;
    s32 volatile n;
    M708PLAYEROBJ **volatile pv1;
    M708PLAYEROBJ **volatile pv2;
    M708PLAYEROBJ **volatile pv3;
    M708SBROW *volatile rv1;
    M708SBROW *volatile rv2;
    s32 volatile idx;
    M708SBROW *volatile rv3;
    M708SBROW *volatile rv4;
    s32 volatile cv1;
    s32 volatile cv2;
    M708PTMF *volatile p1_6;
    M708PTMF *volatile p2_6;
    void **volatile ce0_6;
    void **volatile ce1_6;
    void **volatile cb0_6;
    void **volatile cb1_6;
    M708PTMF *volatile p1_7;
    M708PTMF *volatile p2_7;
    void **volatile ce0_7;
    void **volatile ce1_7;
    void **volatile cb0_7;
    void **volatile cb1_7;
    M708PTMF *volatile p1_8;
    M708PTMF *volatile p2_8;
    void **volatile ce0_8;
    void **volatile ce1_8;
    void **volatile cb0_8;
    void **volatile cb1_8;
    s32 i;
    void **q_0;
    void **q_1;
    void **q_2;
    void **q_3;
    void **q_4;
    void **q_6;
    void **q_7;
    void **q_8;
    s32 score;
    M708PLAYEROBJ *pl;
    s32 best;
    M708SBROW **rp;
    M708SBROW **rp2;
    M708CHROBJ *ch;

    switch (msg->type) {
    case 0:
        t1_0 = *(M708PTMF *)lbl_1_data_118;
        x_0 = t1_0;
        t2_0 = x_0;
        y_0 = t2_0;
        p1_0 = &y_0;
        p2_0 = &y_0;
        f_0 = *p2_0;
        ce0_0 = (void **)lbl_1_bss_7C.data + lbl_1_bss_7C.count;
        ce1_0 = ce0_0;
        e_0 = ce1_0;
        cb0_0 = (void **)lbl_1_bss_7C.data;
        cb1_0 = cb0_0;
        q_0 = cb1_0;
        for (; q_0 != e_0; q_0++) {
            obj_0 = *q_0;
            (((M708PtmfObj *)obj_0)->*(*(M708PTMFN0 *)&f_0))();
        }
        ret_0 = f_0;
        break;
    case 1:
        t1_1 = *(M708PTMF *)fn_1_C320(4, (M708DELEGATE *)lbl_1_data_124, &tmp);
        x_1 = t1_1;
        t2_1 = x_1;
        y_1 = t2_1;
        p1_1 = &y_1;
        p2_1 = &y_1;
        f_1 = *p2_1;
        ce0_1 = (void **)lbl_1_bss_7C.data + lbl_1_bss_7C.count;
        ce1_1 = ce0_1;
        e_1 = ce1_1;
        cb0_1 = (void **)lbl_1_bss_7C.data;
        cb1_1 = cb0_1;
        q_1 = cb1_1;
        for (; q_1 != e_1; q_1++) {
            obj_1 = *q_1;
            (((M708PtmfObj *)obj_1)->*(*(M708PTMFN0 *)&f_1))();
        }
        ret_1 = f_1;
        break;
    case 2:
        t1_2 = *(M708PTMF *)lbl_1_data_130;
        x_2 = t1_2;
        t2_2 = x_2;
        y_2 = t2_2;
        p1_2 = &y_2;
        p2_2 = &y_2;
        f_2 = *p2_2;
        ce0_2 = (void **)lbl_1_bss_7C.data + lbl_1_bss_7C.count;
        ce1_2 = ce0_2;
        e_2 = ce1_2;
        cb0_2 = (void **)lbl_1_bss_7C.data;
        cb1_2 = cb0_2;
        q_2 = cb1_2;
        for (; q_2 != e_2; q_2++) {
            obj_2 = *q_2;
            (((M708PtmfObj *)obj_2)->*(*(M708PTMFN0 *)&f_2))();
        }
        ret_2 = f_2;
        fn_1_16B60(0, fn_1_3220);
        break;
    case 3:
        t1_3 = *(M708PTMF *)lbl_1_data_13C;
        x_3 = t1_3;
        t2_3 = x_3;
        y_3 = t2_3;
        p1_3 = &y_3;
        p2_3 = &y_3;
        f_3 = *p2_3;
        ce0_3 = (void **)lbl_1_bss_7C.data + lbl_1_bss_7C.count;
        ce1_3 = ce0_3;
        e_3 = ce1_3;
        cb0_3 = (void **)lbl_1_bss_7C.data;
        cb1_3 = cb0_3;
        q_3 = cb1_3;
        for (; q_3 != e_3; q_3++) {
            obj_3 = *q_3;
            (((M708PtmfObj *)obj_3)->*(*(M708PTMFN0 *)&f_3))();
        }
        ret_3 = f_3;
        fn_1_16B60(0, fn_1_2D7C);
        break;
    case 4:
        t1_4 = *(M708PTMF *)lbl_1_data_148;
        x_4 = t1_4;
        t2_4 = x_4;
        y_4 = t2_4;
        p1_4 = &y_4;
        p2_4 = &y_4;
        f_4 = *p2_4;
        ce0_4 = (void **)lbl_1_bss_7C.data + lbl_1_bss_7C.count;
        ce1_4 = ce0_4;
        e_4 = ce1_4;
        cb0_4 = (void **)lbl_1_bss_7C.data;
        cb1_4 = cb0_4;
        q_4 = cb1_4;
        for (; q_4 != e_4; q_4++) {
            obj_4 = *q_4;
            (((M708PtmfObj *)obj_4)->*(*(M708PTMFN0 *)&f_4))();
        }
        ret_4 = f_4;
        fn_1_16B60(0, fn_1_3220);
        break;
    case 6:
        end0 = (M708PLAYEROBJ **)lbl_1_bss_7C.data + lbl_1_bss_7C.count;
        end1 = end0;
        begin0 = (M708PLAYEROBJ **)lbl_1_bss_7C.data;
        begin1 = begin0;
        Players_Sort((M708PLAYEROBJ **)begin1, (M708PLAYEROBJ **)end1, (M708PLCMP)Player_ScoreGreater);
        n = lbl_1_bss_7C.count;
        n2 = n;
        best = 4;
        bestIdx = 3;
        for (i = 0; i < n2; i++) {
            iv = i;
            pv1 = (M708PLAYEROBJ **)lbl_1_bss_7C.data + iv;
            pv2 = pv1;
            pv3 = pv2;
            pl = *pv3;
            rp = &pl->row;
            rv1 = *rp;
            rv2 = rv1;
            score = ScoreRow_Count(rv2);
            if (best > score) {
                best = score;
                if (score > 0) {
                    idx = i;
                } else {
                    idx = 3;
                }
                bestIdx = idx;
            }
            rp2 = &pl->row;
            rv3 = *rp2;
            rv4 = rv3;
            if ((u8)ScoreRow_Done(rv4)) {
                lbl_1_bss_88++;
                ch = &pl->chr;
                cv1 = ch->slot;
                cv2 = cv1;
                GameShell_WinnerAdd(cv2);
            }
        }
        t1_6 = *(M708PTMF *)lbl_1_data_154;
        x_6 = t1_6;
        t2_6 = x_6;
        y_6 = t2_6;
        p1_6 = &y_6;
        p2_6 = &y_6;
        f_6 = *p2_6;
        ce0_6 = (void **)lbl_1_bss_7C.data + lbl_1_bss_7C.count;
        ce1_6 = ce0_6;
        e_6 = ce1_6;
        cb0_6 = (void **)lbl_1_bss_7C.data;
        cb1_6 = cb0_6;
        q_6 = cb1_6;
        for (; q_6 != e_6; q_6++) {
            obj_6 = *q_6;
            (((M708PtmfObj *)obj_6)->*(*(M708PTMFN0 *)&f_6))();
        }
        ret_6 = f_6;
        break;
    case 7:
        t1_7 = *(M708PTMF *)lbl_1_data_160;
        x_7 = t1_7;
        t2_7 = x_7;
        y_7 = t2_7;
        p1_7 = &y_7;
        p2_7 = &y_7;
        f_7 = *p2_7;
        ce0_7 = (void **)lbl_1_bss_7C.data + lbl_1_bss_7C.count;
        ce1_7 = ce0_7;
        e_7 = ce1_7;
        cb0_7 = (void **)lbl_1_bss_7C.data;
        cb1_7 = cb0_7;
        q_7 = cb1_7;
        for (; q_7 != e_7; q_7++) {
            obj_7 = *q_7;
            (((M708PtmfObj *)obj_7)->*(*(M708PTMFN0 *)&f_7))();
        }
        ret_7 = f_7;
        break;
    case 8:
        t1_8 = *(M708PTMF *)lbl_1_data_16C;
        x_8 = t1_8;
        t2_8 = x_8;
        y_8 = t2_8;
        p1_8 = &y_8;
        p2_8 = &y_8;
        f_8 = *p2_8;
        ce0_8 = (void **)lbl_1_bss_7C.data + lbl_1_bss_7C.count;
        ce1_8 = ce0_8;
        e_8 = ce1_8;
        cb0_8 = (void **)lbl_1_bss_7C.data;
        cb1_8 = cb0_8;
        q_8 = cb1_8;
        for (; q_8 != e_8; q_8++) {
            obj_8 = *q_8;
            (((M708PtmfObj *)obj_8)->*(*(M708PTMFN0 *)&f_8))();
        }
        ret_8 = f_8;
        break;
    }
}
#pragma cplusplus reset
/* Player vibration pulse by strength class. */
void fn_1_1DA1C(M708CHROBJ *self, s32 type, s32 time)
{
    s32 player;

    if (lbl_1_data_1398 != 0) {
        player = self->slot;
        if (player >= 0) {
            switch (type) {
            case 0:
                omVibrate(player, time, 4, 4);
                break;
            case 1:
                omVibrate(player, time, 7, 3);
                break;
            case 2:
                omVibrate(player, time, 20, 0);
                break;
            default:
                (void)0; // MATCH HACK
                break;
            }
        }
    }
}
#pragma dont_inline off
typedef struct RegIt_s {
    REGNODE *n;
} REGIT;
static u8 RegEq(REGIT *a, REGIT *b)
{
    return a->n == b->n;
}
static u8 RegNe(REGIT *a, REGIT *b)
{
    u8 r = RegEq(a, b);

    return !r;
}
/* Set (or with fn == 0 erase) the pre hook of a type key. */
void fn_1_16A58(s32 key, void (*fn)(void))
{
    REGINS res;
    REGPAIR p2;
    REGPAIR p1;
    REGNODE *volatile end;
    REGNODE *volatile it;
    REGNODE *tmp;
    M708REG *reg;
    REGNODE *volatile *pe;
    REGNODE *volatile *pi;
    void **pv;
    s32 k;
    void (*f)(void);
    REGNODE *e1;
    M708REG *r1;
    M708REG *r2;
    REGNODE *e0;
    REGNODE *volatile *pi2;
    s32 eq;
    s32 eq2;
    u8 ne;

    r1 = lbl_1_bss_40;
    r2 = r1;
    reg = r2;
    if (fn == 0) {
        fn_1_172C8(&reg->pre, &key);
    } else {
        e0 = (REGNODE *)&reg->pre.root;
        e1 = e0;
        end = e1;
        pe = &end;
        fn_1_1740C(&tmp, &reg->pre, &key);
        it = tmp;
        pi = &it;
        pi2 = &it;
        /* MATCH HACK */
        (void)pe;
        (void)pi;
        (void)pe;
        (void)pi;
        (void)pi2;
        eq = it == end;
        eq2 = eq;
        ne = !(u8)eq2;
        if (ne == 0) {
            f = fn;
            k = key;
            p1.key = k;
            p1.val = f;
            p2.key = p1.key;
            p2.val = p1.val;
            fn_1_17F84(&res, &reg->pre, &p2);
        } else {
            pv = (void **)&fn_1_171A0(&reg->pre, &key)->val;
            *pv = fn;
        }
    }
}
void fn_1_16B60(s32 key, void (*fn)(void))
{
    REGINS res;
    REGPAIR p2;
    REGPAIR p1;
    REGNODE *volatile end;
    REGNODE *volatile it;
    REGNODE *tmp;
    M708REG *reg;
    REGNODE *volatile *pe;
    REGNODE *volatile *pi;
    void **pv;
    s32 k;
    void (*f)(void);
    REGNODE *e1;
    M708REG *r1;
    M708REG *r2;
    REGNODE *e0;
    REGNODE *volatile *pi2;
    s32 eq;
    s32 eq2;
    u8 ne;

    r1 = lbl_1_bss_40;
    r2 = r1;
    reg = r2;
    if (fn == 0) {
        fn_1_172C8(&reg->post, &key);
    } else {
        e0 = (REGNODE *)&reg->post.root;
        e1 = e0;
        end = e1;
        pe = &end;
        fn_1_1740C(&tmp, &reg->post, &key);
        it = tmp;
        pi = &it;
        pi2 = &it;
        /* MATCH HACK */
        (void)pe;
        (void)pi;
        (void)pe;
        (void)pi;
        (void)pi2;
        eq = it == end;
        eq2 = eq;
        ne = !(u8)eq2;
        if (ne == 0) {
            f = fn;
            k = key;
            p1.key = k;
            p1.val = f;
            p2.key = p1.key;
            p2.val = p1.val;
            fn_1_17F84(&res, &reg->post, &p2);
        } else {
            pv = (void **)&fn_1_171A0(&reg->post, &key)->val;
            *pv = fn;
        }
    }
}
u8 fn_1_172C8(REGMAP *m, s32 *key)
{
    REGITER res2;
    REGITER res;
    REGITER endit;
    REGITER it;
    REGNODE *cur;
    REGNODE *best;
    s32 *ka;
    s32 *kb;
    REGNODE **rp;
    REGNODE *best2;
    REGNODE *e4;
    REGNODE *e2;
    REGNODE **ra;
    REGNODE **ba;
    u8 *cp;
    REGNODE **ea;
    u8 *cp2;
    u8 *volatile c;
    u8 *volatile c2;
    REGNODE *volatile e;
    REGNODE *volatile e3;
    REGITER *volatile pit;

    ra = &m->root;
    rp = ra;
    cur = *rp;
    ba = &m->root;
    best = (REGNODE *)ba;
    while (cur != 0) {
        ka = &cur->pair.key;
        cp = &m->cmp;
        c = cp;
        if ((u8)(*ka < *key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    ea = &m->root;
    if (best == (REGNODE *)ea || (kb = &best->pair.key, cp2 = &m->cmp, c2 = cp2, (u8)(*key < *kb) != 0)) {
        e = (REGNODE *)&m->root;
        e2 = e;
        res.n = e2;
    } else {
        best2 = best;
        res.n = best2;
    }
    res2 = res;
    e3 = (REGNODE *)&m->root;
    e4 = e3;
    endit.n = e4;
    if (res2.n == endit.n) {
        return 0;
    }
    it = res2;
    pit = &it;
    fn_1_183E8(m, &pit->n);
    return 1;
}
void fn_1_183E8(REGMAP *m, REGNODE **it)
{
    REGNODE *volatile bg;
    REGNODE *volatile a;
    REGNODE *volatile b;
    REGNODE *volatile vg;
    REGNODE *volatile e;
    REGNODE *volatile f;
    REGNODE **volatile rp;
    REGNODE *x;
    REGNODE *node;
    REGNODE **pbeg;
    REGNODE **src;
    u32 *pp;
    u32 *pq;
    u32 *pp2;
    REGNODE **pb;
    REGNODE *g;
    REGNODE **rp2;
    s32 *sp;
    REGNODE *b0;
    REGNODE *y;

    node = *it;
    pb = &m->begin;
    b0 = *pb;
    bg = b0;
    if (*it == bg) {
        pbeg = &m->begin;
        if ((*it)->right != 0) {
            x = (*it)->right;
            while (x->left != 0) {
                x = x->left;
            }
            y = x;
            *it = y;
        } else {
            goto test;
        body:
            pp = &(*it)->parent;
            a = (REGNODE *)(*pp & ~1);
            b = a;
            *it = b;
        test:
            pq = &(*it)->parent;
            vg = (REGNODE *)(*pq & ~1);
            g = vg;
            if (*it != g->left) {
                goto body;
            }
            pp2 = &(*it)->parent;
            e = (REGNODE *)(*pp2 & ~1);
            f = e;
            *it = f;
        }
        src = it;
        *pbeg = *src;
    }
    rp = &m->root;
    rp2 = rp;
    fn_1_13FA0((FNNODE *)node, (FNNODE *)*rp2);
    (void)node; // MATCH HACK
    OpDelete(node);
    sp = &m->size;
    (*sp)--;
}
void fn_1_1740C(REGNODE **volatile out, REGMAP *m, s32 *key)
{
    u8 *volatile c;
    u8 *volatile c2;
    u8 *volatile c1;
    REGNODE *volatile e;
    REGNODE **volatile ot;
    REGNODE **volatile otb;
    REGNODE *cur;
    REGNODE *best;
    REGNODE **ob;
    REGNODE **o;
    REGNODE **rp;
    REGNODE **o2;
    REGNODE **volatile *po;
    REGNODE **o2b;
    REGNODE *e2;
    REGNODE **ra;
    REGNODE **ba;
    u8 *cp;
    REGNODE **ea;

    ra = &m->root;
    rp = ra;
    cur = *rp;
    ba = &m->root;
    best = (REGNODE *)ba;
    while (cur != 0) {
        cp = &m->cmp;
        c = cp;
        if ((u8)(cur->pair.key < *key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    ea = &m->root;
    if (best == (REGNODE *)ea || (c1 = &m->cmp, c2 = c1, (u8)(*key < best->pair.key) != 0)) {
        e = (REGNODE *)&m->root;
        e2 = e;
        o = out;
        *o = e2;
        ot = o;
        o2 = ot;
        (void)o2; /* MATCH HACK */
        (void)o2;
        po = (REGNODE ***)&out;
        /* MATCH HACK */
        (void)po;
        (void)po;
        asm { opword 0x80790000 }
    } else {
        ob = out;
        *ob = best;
        otb = ob;
        o2b = otb;
        (void)o2b; /* MATCH HACK */
    }
}
REGINS *fn_1_17F84(REGINS *out, REGMAP *m, REGPAIR *pair)
{
    REGNODE *pred = NULL;
    REGNODE **ra = &m->root;
    REGNODE *parent = (REGNODE *)ra;
    u8 left;
    u8 upd;
    REGNODE **cr = &m->root;
    REGNODE **cr2 = cr;
    REGNODE *cur = *cr2;
    REGNODE *volatile vt;
    REGNODE *volatile vp;
    u8 *cp;
    u8 *volatile c;
    u8 *cp2;
    u8 *volatile c2;

    left = 1;
    upd = 1;
    while (cur != 0) {
        parent = cur;
        cp = &m->cmp;
        c = cp;
        if ((u8)(pair->key < cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || (cp2 = &m->cmp, c2 = cp2, (u8)(pred->pair.key < pair->key) != 0)) {
        cur = fn_1_18280(m, parent, left, upd, pair);
        vt = cur;
        out->it = vt;
        out->ok = (u8)(lbl_1_data_129C & 0xFF); /* MATCH HACK */
        return out;
    }
    vp = pred;
    out->it = vp;
    out->ok = (u8)(lbl_1_data_129D & 0xFF); /* MATCH HACK */
    return out;
}
static REGPAIR *RegPairInit(REGPAIR *p, s32 *k, void **v)
{
    p->key = *k;
    p->val = *v;
    return p;
}

REGPAIR *fn_1_171A0(REGMAP *m, s32 *key)
{
    REGNODE *pred = NULL;
    REGNODE **ra = &m->root;
    REGNODE *parent = (REGNODE *)ra;
    u8 left;
    u8 upd;
    REGNODE **cr = &m->root;
    REGNODE **cr2 = cr;
    REGNODE *cur = *cr2;
    void *volatile nv; /* MATCH HACK */
    u8 *cp;
    u8 *volatile c;
    u8 *cp2;
    u8 *volatile c2;
    REGPAIR pair;

    left = 1;
    upd = 1;
    while (cur != 0) {
        parent = cur;
        cp = &m->cmp;
        c = cp;
        if ((u8)(*key < cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || (cp2 = &m->cmp, c2 = cp2, (u8)(pred->pair.key < *key) != 0)) {
        nv = NULL;
        return &fn_1_18280(m, parent, left, upd, RegPairInit(&pair, key, (void **)&nv))->pair;
    }
    return &pred->pair;
}
REGNODE *fn_1_18280(REGMAP *m, REGNODE *parent, volatile u8 left, volatile u8 upd, REGPAIR *pair)
{
    REGNODE *n;
    REGNODE *n2;
    REGNODE *n3;
    REGMAP *ms;
    s32 maxn = -1;
    u32 sz;

    ms = m;
    sz = ms->size;
    if (sz > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_12D7);
        fn_800F6464();
    }
    {
        REGNODE **ra = &m->root;
        REGNODE **volatile rv = ra;
    }
    n = OpNew(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_12BD);
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        REGPAIR *volatile dst = &n3->pair;
        REGPAIR *d = dst;

        if (d != 0) {
            REGPAIR *d2 = d;
            REGPAIR *volatile r1;
            REGPAIR *volatile r2;

            d2->key = pair->key;
            d2->val = pair->val;
            r1 = d2;
            r2 = r1;
            d = r2;
        }
        (void)d; // MATCH HACK
    }
    n3->left = n3->right = NULL;
    n3->parent = (u32)parent | (n3->parent & 1);
    if (left != 0) {
        parent->left = n3;
    } else {
        parent->right = n3;
    }
    {
        s32 *sp = &m->size;

        (*sp)++;
    }
    {
        REGNODE **volatile rp = &m->root;
        REGNODE **r = rp;

        fn_1_B9C4((SPRNODE *)n3, (SPRNODE *)*r);
    }
    if (upd != 0) {
        REGNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}


#pragma dont_inline on
/* Player state: reset the prop and motion model to the idle pose, wait in state data_1E8. */
void fn_1_37A4(M708PLAYEROBJ *self)
{
    M708PROPOBJ *prop = self->prop;
    M708MOTMODEL *model;
    M708PTMF st;

    fn_1_5C54(prop);
    model = self->model;
    fn_1_128(model, 1);
    st = *(M708PTMF *)lbl_1_data_1E8;
    self->state = st;
}
#pragma dont_inline reset
/* When every player is in the end state: log message 9 and clear the registered callback of type 0. */
void fn_1_3220(void)
{
    if ((u8)fn_1_33A8()) {
        SeqLog(0, 9, lbl_1_rodata_244);
        fn_1_16B60(0, 0);
    }
}

/* Checks that every player object is in state data_1A0. */
s32 fn_1_33A8(void)
{
    s32 cnt;
    M708PLAYEROBJ *p;
    s32 n = lbl_1_bss_7C.count;
    s32 i;

    cnt = n;
    for (i = 0; i < cnt; i++) {
        M708PLAYEROBJ **pp = (M708PLAYEROBJ **)lbl_1_bss_7C.data + i;
        M708PLAYEROBJ **p2 = pp;
        M708DELEGATE d;

        p = *p2;
        d = *(M708DELEGATE *)lbl_1_data_1A0;
        if (fn_1_C22C((M708DELEGATE *)&p->state, &d)) {
            return 0;
        }
    }
    return 1;
}
#pragma dont_inline on
void fn_1_4AD4(M708VEC *v, u32 n, s32 *valp)
{
    M708VEC *volatile vv;
    s32 *it;
    u32 k;
    void **pd;
    s32 *p;
    M708VEC *v3;
    void **pd2;
    s32 *q;
    M708VEC *v2;
    u32 m1;
    u32 m2;
    u32 m3;
    M708VEC *va;

    if (n != 0) {
        v2 = v;
        (void)v2; // MATCH HACK
        m1 = 0x3FFFFFFF;
        m2 = m1;
        m3 = m2;
        if (n > m3) {
            fprintf(&__files[2], lbl_1_data_298);
            fn_800F6464();
        }
        pd = &v->data;
        va = v;
        vv = va;
        p = OpNew(n * 4);
        if (p == 0) {
            fprintf(&__files[2], lbl_1_data_2AD);
            fn_800F6464();
        }
        q = p;
        *pd = q;
        v3 = v;
        v->count = n;
        v3->unk0 = n;
        k = n;
        pd2 = &v->data;
        it = *pd2;
        while (k != 0) {
            (void)it; // MATCH HACK
            *it = *valp;
            it++;
            k--;
        }
    }
}
#pragma dont_inline reset

void fn_1_4880(void)
{
}
#pragma cplusplus on
extern "C" M708OBJHOLDER *fn_1_4900(M708OBJHOLDER *self, s16 del)
{
    if (self != 0) {
        M708OBJ *c = self->obj;

        if (c != 0) {
            c = (M708OBJ *)((M708VNode *)c)->vdtor(1);
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset
M708MODELHOLDER *fn_1_497C(M708MODELHOLDER *self, s16 del)
{
    if (self != 0) {
        fn_1_D0(self->p, 1);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus on
extern "C" M708OBJHOLDER *fn_1_49D4(M708OBJHOLDER *self, s16 del)
{
    if (self != 0) {
        M708OBJ *c = self->obj;

        if (c != 0) {
            c = (M708OBJ *)((M708VNode *)c)->vdtor(1);
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset
M708INTVEC *fn_1_4A50(M708INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_55D0(void)
{
    M708INTVEC *v;
    M708INTVEC *a;
    M708INTVEC *b;

    lbl_1_bss_60 = 0x4B0;
    lbl_1_bss_64 = 0x78;
    lbl_1_bss_68 = 0xD2;
    lbl_1_bss_6C = 0xD2;
    v = &lbl_1_bss_7C;
    a = v;
    a->unk0 = 0;
    a->count = 0;
    a->data = 0;
    b = v;
    fn_1_C174(b, fn_1_3100, (void **)lbl_1_bss_70);
}
void fn_1_C174(void *obj, void *dtor, void **regmem)
{
    regmem[0] = lbl_1_bss_B8;
    regmem[1] = dtor;
    regmem[2] = obj;
    lbl_1_bss_B8 = regmem;
}
M708INTVEC *fn_1_3100(M708INTVEC *self, s16 del)
{
    if (self != 0) {
        if (self != 0) {
            if (self != 0) {
                s32 *const *p = &self->data;

                if (*p != 0) {
                    s32 **q = &self->data;
                    s32 *d = *q;

                    OpDelete(d);
                }
            }
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
M708INTVEC *fn_1_59DC(M708INTVEC *self, s16 del)
{
    if (self != 0) {
        if (self != 0) {
            if (self != 0) {
                s32 *const *p = &self->data;

                if (*p != 0) {
                    s32 **q = &self->data;
                    s32 *d = *q;

                    OpDelete(d);
                }
            }
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
M708INTVEC *fn_1_5A70(M708INTVEC *self, s16 del)
{
    if (self != 0) {
        if (self != 0) {
            s32 *const *p = &self->data;

            if (*p != 0) {
                s32 **q = &self->data;
                s32 *d = *q;

                OpDelete(d);
            }
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
M708INTVEC *fn_1_64A8(M708INTVEC *self, s16 del)
{
    if (self != 0) {
        if (self != 0) {
            s32 *const *p = &self->data;

            if (*p != 0) {
                s32 **q = &self->data;
                s32 *d = *q;

                OpDelete(d);
            }
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
void fn_1_57DC(void)
{
    RandMod(3);
}
void fn_1_6B7C(void)
{
    lbl_1_bss_98 = SecToFrames(20);
}
M708SPRQHOLDER *fn_1_6BAC(M708SPRQHOLDER *self, s16 del)
{
    if (self != 0) {
        fn_1_24544(self->p, 1);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
void *fn_1_6C04(void *self, s16 del)
{
    if (self != 0) {
        lbl_1_bss_18 = 0;
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
asm void fn_1_5684(void)
{
    nofralloc
    subi r3, r3, 4
    b fn_1_4880
}
asm void fn_1_568C(void)
{
    nofralloc
    subi r3, r3, 4
    b fn_1_3C98
}
asm void fn_1_5694(void)
{
    nofralloc
    subi r3, r3, 0x18
    b fn_1_2D44
}
asm void fn_1_569C(void)
{
    nofralloc
    subi r3, r3, 0x18
    b Player_dtor
}
asm void fn_1_6C60(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_689C
}
asm void fn_1_6C68(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_6534
}

#pragma dont_inline off
f32 fn_1_6D38(Vec *pos, Vec *out, HU3D_CAMERA *cam, M708SNDVIEW *view)
{
    Vec tmp;
    Mtx m;
    f32 t;
    f32 h;
    f32 w;

    C_MTXLookAt(m, &cam->pos, &cam->up, &cam->target);
    PSMTXMultVec(m, pos, &tmp);
    t = tan(0.017453292f * (cam->fov / 2));
    h = t * fabs(tmp.z);
    w = h * view->aspect;
    out->x = tmp.x / w;
    out->y = tmp.y / h;
    out->z = -tmp.z;
    PSVECSubtract(pos, &cam->pos, &tmp);
    return PSVECMag(&tmp);
}

s16 fn_1_6E8C(f32 dist)
{
    M708RANGE *r = &lbl_1_data_450;
    f32 t;
    s16 v;

    if (dist < r->near) {
        dist = r->near;
    }
    if (dist > r->far) {
        dist = r->far;
    }
    t = 1.0 - (dist - r->near) / (r->far - r->near);
    t = t * t;
    v = (f32)r->lo + t * (f32)(r->hi - r->lo);
    return v;
}

s16 fn_1_6F80(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}

s16 fn_1_7578(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_6C70(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_6E8C(PSVECMag(&d));
}

s16 fn_1_76FC(u16 mask, Vec *pos)
{
    M708SNDVIEW *view = fn_1_6CD4(mask);
    Vec out;

    fn_1_6D38(pos, &out, fn_1_6C70(mask), view);
    return fn_1_6F80(&out.x, (s32 *)view);
}

/* Volume and pan of a sound at a position, written to *vol and *pan. */
void fn_1_7994(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M708SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_6CD4(mask);
    dist = fn_1_6D38(pos, &out, fn_1_6C70(mask), view);
    *vol = fn_1_6E8C(dist);
    *pan = fn_1_6F80(&out.x, (s32 *)view);
}

void fn_1_7D74(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_76FC(mask, pos));
}

void fn_1_8034(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_76FC(mask, pos), delay);
}

void fn_1_82FC(u16 mask, s32 id, Vec *pos)
{
    s32 vol;
    s32 pan;

    fn_1_7994(mask, pos, &vol, &pan);
    HuAudFXPlayVolPan(id, vol, pan);
}

void fn_1_86F4(u16 mask, s32 id, Vec *pos, u16 delay)
{
    s32 vol;
    s32 pan;

    fn_1_7994(mask, pos, &vol, &pan);
    HuAudFXPlayDelayVolPan(id, vol, pan, delay);
}

s16 fn_1_8AF4(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_76FC(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}

void fn_1_8DC4(u16 mask, s32 charNo, Vec *pos)
{
    CharModelVoicePanSet(charNo, fn_1_76FC(mask, pos));
}

s32 fn_1_9084(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_6C70(mask);
    Vec d;
    s16 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_6E8C(PSVECMag(&d));
    return HuAudFXVolSet(id, (s32)vol) == 0;
}

void fn_1_9224(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_6C70(mask);
    Vec d;
    s16 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_6E8C(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, (s32)vol);
}

/* Pan and volume of a character voice at a position. */
void fn_1_93BC(u16 mask, s32 charNo, Vec *pos)
{
    CharModelVoicePanSet(charNo, fn_1_76FC(mask, pos));
    CharModelVoiceVolSet(charNo, fn_1_7578(mask, pos));
}

void fn_1_70EC(void)
{
}
/* The two backdrop sprite records of the shuffle object. */
static M708SPRQ *Shuf_RecA(M708SHUFOBJ *o)
{
    return o->recA;
}
static M708SPRQ *Shuf_RecB(M708SHUFOBJ *o)
{
    return o->recB;
}
/* Backdrop pair shrinks toward the idle scale (case 6 of the message handler). */
void fn_1_66DC(M708SHUFOBJ *thisP)
{
    fn_1_2483C(Shuf_RecA(thisP), lbl_1_rodata_29C, lbl_1_rodata_2B4);
    fn_1_2483C(Shuf_RecB(thisP), lbl_1_rodata_29C, lbl_1_rodata_2B8);
}
/* Backdrop pair grows (case 1 of the message handler). */
void fn_1_675C(M708SHUFOBJ *thisP)
{
    fn_1_2483C(Shuf_RecA(thisP), lbl_1_rodata_2A0, lbl_1_rodata_2B8);
    fn_1_2483C(Shuf_RecB(thisP), lbl_1_rodata_2A0, lbl_1_rodata_2B4);
}
/* Shuffled-sprite object: update (shows the sprite picked by the counter). */
void fn_1_67DC(M708SHUFOBJ *thisP)
{
    u8 held;
    u32 idx;
    s32 **pd;
    s32 *e2;
    u32 i;
    u32 n;
    s32 *e;

    if (thisP->s2C > 0) {
        thisP->s2C++;
    }
    n = thisP->order.count;
    held = 0;
    if (thisP->s2C <= 0 && thisP->s28 >= 0) {
        held = 1;
    }
    if (held) {
        idx = thisP->s28;
    } else {
        idx = thisP->s2C / 2;
    }
    i = idx % n;
    pd = &thisP->order.data;
    e = *pd + i;
    e2 = e;
    fn_1_247B8(Shuf_RecA(thisP), *e2);
}
/* Shuffled-sprite object: message handler (1 = show, 2 = start sound, 3 = stop sound, 6 = hide). */
void fn_1_689C(M708SHUFOBJ *thisP, M708MSG *msg)
{
    switch (msg->type) {
    case 1:
        fn_1_675C(thisP);
        break;
    case 2:
        fn_1_6A08(thisP);
        break;
    case 3:
        fn_1_69A8(thisP);
        break;
    case 6:
        fn_1_66DC(thisP);
        break;
    }
}
/* Counts a spin and starts the spin sound. */
void fn_1_6A08(M708SHUFOBJ *thisP)
{
    thisP->s2C++;
    thisP->s30 = fn_1_7070(0x528);
}
/* Counts a stop, silences the spin sound and plays the stop sound. */
void fn_1_69A8(M708SHUFOBJ *thisP)
{
    thisP->s28++;
    thisP->s2C = 0;
    if (thisP->s30 != -1) {
        fn_1_7098(thisP->s30);
        thisP->s30 = -1;
    }
    fn_1_7070(0x529);
}
void fn_1_7098(s32 id)
{
    HuAudFXStop(id);
}
/* Prop object destructor (vtbl data_328). */
M708PROPOBJ *fn_1_576C(M708PROPOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (void **)lbl_1_data_328;
        fn_1_1BA00((M708MODELVEC *)&thisP->mdl, 0);
        fn_1_16278(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
/* Shuffled-sprite object destructor (vtbl data_304): frees the order list and both sprite records. */
M708SHUFOBJ *fn_1_6534(M708SHUFOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (void **)lbl_1_data_304;
        thisP->hubVtbl = lbl_1_data_304 + 0x10;
        if (&thisP->order != 0) {
            if (&thisP->order != 0) {
                if (&thisP->order != 0) {
                    s32 *const *p = &thisP->order.data;

                    if (*p != 0) {
                        s32 **q = &thisP->order.data;
                        s32 *d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        if (&thisP->recB != 0) {
            fn_1_24544(thisP->recB, 1);
        }
        if (&thisP->recA != 0) {
            fn_1_24544(thisP->recA, 1);
        }
        fn_1_118FC(&thisP->hubVtbl, 0);
        fn_1_16278(thisP, 0);
        if (thisP != 0) {
            lbl_1_bss_18 = 0;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
/* Prop object update: counts the sound timer down, and once the shape motion ends steps the animation index one slot toward the target. */
void fn_1_5C98(M708PROPOBJ *self)
{
    s32 se;
    s32 d;
    s32 ad;
    u8 expired = 0;

    if (self->s34 > 0) {
        if (--self->s34 == 0) {
            expired = 1;
        }
    }
    if (expired) {
        fn_1_7070(0x51F);
    }
    if ((u8)ModelRec_ShapeDone((M708MODELREC *)&self->mdl)) {
        d = self->s2C - self->s28;
        if (d == 0) {
            self->s30 = 1;
            return;
        }
        if (d > 0) {
            self->s28++;
            Hu3DAnmNoSet(self->s24, (u16)(self->s28 - 1));
            Hu3DAnmNoSet(self->s26, (u16)self->s28);
            fn_1_1BE6C((M708MOTMODEL *)&self->mdl, 0x570005, 0);
        } else {
            self->s28--;
            Hu3DAnmNoSet(self->s24, (u16)self->s28);
            Hu3DAnmNoSet(self->s26, (u16)(self->s28 + 1));
            fn_1_1BE6C((M708MOTMODEL *)&self->mdl, 0x570005, 0x40000100);
        }
        fn_1_1B470((M708MODELREC *)&self->mdl, (f32)self->s30, 1);
        if (d < 0) {
            ad = -d;
        } else {
            ad = d;
        }
        if (ad > 1) {
            se = 0x524;
        } else {
            se = 0x520;
        }
        fn_1_7070(self->chr + se);
    }
}
extern u8 lbl_1_data_184[];
extern u8 lbl_1_data_190[];
extern u8 lbl_1_data_19C[];
/* Picks a random candidate among the players whose flag is set: it keeps the pick for the next state and puts the rest back to the idle state, then broadcasts state data_190 to every player and logs message 9. */
/* Picks a random candidate among the players whose flag is set: it keeps the pick for the next state and puts the rest back to the idle state, then broadcasts state data_190 to every player and logs message 9. */
#pragma cplusplus on
extern "C" void fn_1_2D7C(void)
{
    /* stack objects, highest slot first */
    M708INTVEC cand;
    M708PTMF st;
    M708PTMF a;
    M708PTMF b;
    M708PTMF d;
    M708PTMF f;
    M708PTMF ret;
    M708PTMF c;
    M708PLAYEROBJ *pl;
    volatile s32 nv;
    M708PLAYEROBJ **volatile pv;
    s32 *volatile ev;
    volatile s32 cv;
    s32 *volatile dv;
    s32 *volatile dd;
    s32 *volatile b0;
    s32 *volatile b1;
    M708PROPOBJ *volatile pr;
    M708PROPOBJ *volatile pr2;
    M708MOTMODEL *volatile mv;
    M708MOTMODEL *volatile mv2;
    s32 *volatile e0;
    s32 *volatile e1;
    M708PTMF *volatile p1;
    void **volatile ce0;
    void **volatile ce1;
    void **volatile cb0;
    void **volatile cb1;
    s32 *it;
    M708INTVEC *pc;
    void **q;
    s32 i;
    s32 n;
    M708PROPOBJ **ppr;
    M708MOTMODEL **pmm;
    M708PLAYEROBJ *t;
    M708PLAYEROBJ **pp;
    M708PTMF *p2;
    M708INTVEC *pt;
    void **e;
    void *obj;
    s32 *dt1;
    s32 *dt2;

    nv = lbl_1_bss_7C.count;
    n = nv;
    pt = &cand;
    pc = pt;
    pc->unk0 = 0;
    pc->count = 0;
    pc->data = 0;
    fn_1_4AD4((M708VEC *)pc, n, (s32 *)lbl_1_data_19C);
    cand.count = 0;
    for (i = 0; i < n; i++) {
        pv = (M708PLAYEROBJ **)lbl_1_bss_7C.data + i;
        pp = pv;
        pl = *pp;
        if (pl->f38) {
            ev = cand.data + cand.count;
            VecInsert(&cand, ev, 1, (s32 *)&pl);
        }
    }
    if ((u32)cand.count == 0) {
        if (cand.data != 0) {
            dt1 = cand.data;
            OpDelete(dt1);
        }
        return;
    }
    cv = cand.count;
    dv = cand.data;
    dd = dv;
    it = (s32 *)dd + RandMod(cv);
    fn_1_37A4((M708PLAYEROBJ *)*it);
    fn_1_4BCC((M708VEC *)&cand, (void **)it);
    b0 = cand.data;
    b1 = b0;
    it = b1;
    goto test;
    do {
        ((M708PLAYEROBJ *)*it)->f38 = 0;
        ppr = &((M708PLAYEROBJ *)*it)->prop;
        pr = *ppr;
        pr2 = pr;
        fn_1_5C54(pr2);
        pmm = &((M708PLAYEROBJ *)*it)->model;
        mv = *pmm;
        mv2 = mv;
        fn_1_128(mv2, 0);
        st = *(M708PTMF *)lbl_1_data_184;
        t = (M708PLAYEROBJ *)*it;
        t->state = st;
        it++;
    test:
        e0 = cand.data + cand.count;
        e1 = e0;
    } while (it != (s32 *)e1);
    a = *(M708PTMF *)lbl_1_data_190;
    b = a;
    c = b;
    d = c;
    p1 = &d;
    p2 = &d;
    f = *p2;
    ce0 = (void **)lbl_1_bss_7C.data + lbl_1_bss_7C.count;
    ce1 = ce0;
    e = ce1;
    cb0 = (void **)lbl_1_bss_7C.data;
    cb1 = cb0;
    q = cb1;
    for (; q != e; q++) {
        obj = *q;
        (((M708PtmfObj *)obj)->*(*(M708PTMFN0 *)&f))();
    }
    ret = f;
    SeqLog(0, 9, lbl_1_rodata_244);
    fn_1_16B60(0, 0);
    if (cand.data != 0) {
        dt2 = cand.data;
        OpDelete(dt2);
    }
}
#pragma cplusplus reset

#pragma dont_inline off
static FNNODE *RbPar(FNNODE *n)
{
    return (FNNODE *)(n->parent & ~1);
}

static FNNODE *RbParV(FNNODE *n)
{
    u32 *volatile p = &n->parent;

    return (FNNODE *)(*p & ~1);
}

#define RbPar2 RbParV

static u8 RbRed(FNNODE *n)
{
    u8 volatile a = (n->parent & 1) != 0;

    return a;
}

static u8 RbRedS(FNNODE *n)
{
    FNNODE *volatile pn = n;
    u8 volatile a = (pn->parent & 1) != 0;

    return a;
}

static void RbSetPar(FNNODE *n, FNNODE *p)
{
    n->parent = (u32)p | (n->parent & 1);
}

static void RbSetParP(u32 *q, FNNODE *p)
{
    u32 *volatile pq = q;

    *pq = (u32)p | (*pq & 1);
}

static void RbCopyPar(FNNODE *n, FNNODE *src)
{
    u32 *volatile pq = &n->parent;

    *pq = (src->parent & ~1) | (*pq & 1);
}

static void RbSetParPV(u32 *volatile q, FNNODE *volatile p)
{
    *q = (u32)p | (*q & 1);
}

static void RbSetRed(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}

static FNNODE *RbMin(FNNODE *x)
{
    while (x->left != 0) {
        x = x->left;
    }
    return x;
}

static FNNODE *RbChild(FNNODE *y)
{
    if (y->left != 0) {
        return y->left;
    }
    return y->right;
}

static void RbRotL(FNNODE *x, FNNODE **root)
{
    FNNODE *y = x->right;

    if (*root == x) {
        *root = y;
    }
    x->right = y->left;
    if (y->left != 0) {
        RbSetParP(&y->left->parent, x);
    }
    RbCopyPar(y, x);
    if (x == RbPar(x)->left) {
        RbPar(x)->left = y;
    } else {
        RbPar(x)->right = y;
    }
    y->left = x;
    RbSetPar(x, y);
}

static void RbRotR(FNNODE *x, FNNODE **root)
{
    FNNODE *y = x->left;

    if (*root == x) {
        *root = y;
    }
    x->left = y->right;
    if (y->right != 0) {
        RbSetParP(&y->right->parent, x);
    }
    RbCopyPar(y, x);
    if (x == RbPar(x)->left) {
        RbPar(x)->left = y;
    } else {
        RbPar(x)->right = y;
    }
    y->right = x;
    RbSetPar(x, y);
}

#define RED(n) (RbRed(n) != 0)
#define REDS(n) (RbRedS(n) != 0)

/* MSL red-black tree erase: unlinks `z` from the tree under `root` and rebalances (the same code
 * is in every REL built on this framework). The body below was produced from the target listing
 * by m708dll_lift_rbtree.py. Roles: n28 = y (the node actually unlinked: z or its successor), n27
 * = x (y's only child, may be 0), n31 = x's parent, b2d = "x is a left child", b2c = "y was
 * black"; from L_00014394 on, the fixup loop walks x up while it is black (n30 / n29 = the
 * sibling w on either side, n26..n19 = the rotation pivots), and the last statement paints x
 * black. */
#pragma cplusplus on
extern "C" void fn_1_13FA0(FNNODE *z, FNNODE *root)
{
    /* stack objects, highest slot first */
    u32 *volatile s184;
    u32 *volatile s180;
    u32 *volatile s17c;
    u32 *volatile s178;
    FNNODE *volatile s174;
    u32 *volatile s170;
    u32 *volatile s16c;
    u32 *volatile s168;
    u32 *volatile s164;
    u32 *volatile s160;
    FNNODE *volatile s15c;
    u32 *volatile s158;
    FNNODE *volatile s154;
    FNNODE *volatile s150;
    FNNODE *volatile s14c;
    FNNODE *volatile s148;
    FNNODE *volatile s144;
    FNNODE *volatile s140;
    FNNODE *volatile s13c;
    FNNODE *volatile s138;
    FNNODE *volatile s134;
    FNNODE *volatile s130;
    FNNODE *volatile s12c;
    FNNODE *volatile s128;
    u32 *volatile s124;
    u32 *volatile s120;
    u32 *volatile s11c;
    u32 *volatile s118;
    u32 *volatile s114;
    FNNODE *volatile s110;
    u32 *volatile s10c;
    u32 *volatile s108;
    FNNODE *volatile s104;
    u32 *volatile s100;
    u32 *volatile sfc;
    FNNODE *volatile sf8;
    u32 *volatile sf4;
    u32 *volatile sf0;
    FNNODE *volatile sec;
    u32 *volatile se8;
    u32 *volatile se4;
    FNNODE *volatile se0;
    u32 *volatile sdc;
    u32 *volatile sd8;
    FNNODE *volatile sd4;
    FNNODE *volatile sd0;
    FNNODE *volatile scc;
    FNNODE *volatile sc8;
    FNNODE *volatile sc4;
    FNNODE *volatile sc0;
    FNNODE *volatile sbc;
    FNNODE *volatile sb8;
    FNNODE *volatile sb4;
    FNNODE *volatile sb0;
    FNNODE *volatile sac;
    FNNODE *volatile sa8;
    FNNODE *volatile sa4;
    FNNODE *volatile sa0;
    FNNODE *volatile s9c;
    FNNODE *volatile s98;
    FNNODE *volatile s94;
    FNNODE *volatile s90;
    FNNODE *volatile s8c;
    FNNODE *volatile s88;
    FNNODE *volatile s84;
    FNNODE *volatile s80;
    FNNODE *volatile s7c;
    FNNODE *volatile s78;
    FNNODE *volatile s74;
    FNNODE *volatile s70;
    FNNODE *volatile s6c;
    FNNODE *volatile s68;
    FNNODE *volatile s64;
    FNNODE *volatile s60;
    FNNODE *volatile s5c;
    FNNODE *volatile s58;
    FNNODE *volatile s54;
    FNNODE *volatile s50;
    FNNODE *volatile s4c;
    FNNODE *volatile s48;
    FNNODE *volatile s44;
    FNNODE *volatile s40;
    FNNODE *volatile s3c;
    FNNODE *volatile s38;
    FNNODE *volatile s34;
    FNNODE *volatile s30;
    bool volatile b2d; /* x is the left child */
    bool volatile b2c; /* y was black */
    u8 volatile b2b;
    u8 volatile b2a;
    u8 volatile b29;
    u8 volatile b28;
    u8 volatile b27;
    u8 volatile b26;
    u8 volatile b25;
    u8 volatile b24;
    u8 volatile b23;
    u8 volatile b22;
    u8 volatile b21;
    u8 volatile b20;
    u8 volatile b1f;
    u8 volatile b1e;
    u8 volatile b1d;
    u8 volatile b1c;
    u8 volatile b1b;
    u8 volatile b1a;
    u8 volatile b19;
    u8 volatile b18;
    u8 volatile b17;
    u8 volatile b16;
    u8 volatile b15;
    u8 volatile b14;
    u8 volatile b13;
    u8 volatile b12;
    u8 volatile b11;
    u8 volatile b10;
    u8 volatile bf;
    u8 volatile be;
    u8 volatile bd;
    u8 volatile bc;
    u8 volatile bb;
    u8 volatile ba;
    u8 volatile b9;
    u8 volatile b8;
    FNNODE *n31;
    FNNODE *n30;
    FNNODE *n29;
    FNNODE *n28;
    FNNODE *n27;
    FNNODE *n26;
    FNNODE *n25;
    FNNODE *n24;
    FNNODE *n23;
    FNNODE *n22;
    FNNODE *n21;
    FNNODE *n20;
    FNNODE *n19;

    n28 = z;
    if (z->left == 0) {
        goto L_0001408C;
    }
    if (z->right == 0) {
        goto L_0001408C;
    }
    if (n28->right == 0) {
        goto L_00014038;
    }
    s128 = n28->right;
    goto L_00013FF4;
L_00013FE8:
    s128 = s128->left;
L_00013FF4:
    if (s128->left != 0) {
        goto L_00013FE8;
    }
    s12c = s128;
    n28 = s12c;
    goto L_0001408C;
L_00014014:
    s124 = &n28->parent;
    sd0 = (FNNODE *)(*s124 & ~1);
    scc = sd0;
    n28 = scc;
L_00014038:
    s120 = &n28->parent;
    sc8 = (FNNODE *)(*s120 & ~1);
    sc4 = sc8;
    if (n28 != sc4->left) {
        goto L_00014014;
    }
    s11c = &n28->parent;
    sc0 = (FNNODE *)(*s11c & ~1);
    sbc = sc0;
    n28 = sbc;
L_0001408C:
    if (n28->left == 0) {
        goto L_000140A4;
    }
    sb8 = n28->left;
    goto L_000140AC;
L_000140A4:
    sb8 = n28->right;
L_000140AC:
    n27 = sb8;
    s184 = &n28->parent;
    sb4 = (FNNODE *)(*s184 & ~1);
    sb0 = sb4;
    n31 = sb0;
    if (n27 == 0) {
        goto L_000140EC;
    }
    n27->parent = (u32)n31 | (n27->parent & 1);
L_000140EC:
    s180 = &n28->parent;
    sac = (FNNODE *)(*s180 & ~1);
    sa8 = sac;
    if (n28 != sa8->left) {
        goto L_00014150;
    }
    s17c = &n28->parent;
    sa4 = (FNNODE *)(*s17c & ~1);
    sa0 = sa4;
    sa0->left = n27;
    b2d = 1;
    goto L_00014180;
L_00014150:
    s178 = &n28->parent;
    s9c = (FNNODE *)(*s178 & ~1);
    s98 = s9c;
    s98->right = n27;
    b2d = 0;
L_00014180:
    s174 = n28;
    b28 = (u8)((s174->parent & 1) != 0);
    b27 = (u8)(b28 & 0xFF);
    b26 = b27;
    b2c = ((u8)(b26 & 0xFF)) == 0;
    if (n28 == z) {
        goto L_0001437C;
    }
    s170 = &n28->parent;
    *s170 = (u32)((FNNODE *)(z->parent & ~1)) | (*s170 & 1);
    s16c = &n28->parent;
    s94 = (FNNODE *)(*s16c & ~1);
    s90 = s94;
    if (z != s90->left) {
        goto L_00014258;
    }
    s168 = &n28->parent;
    s8c = (FNNODE *)(*s168 & ~1);
    s88 = s8c;
    s88->left = n28;
    goto L_00014280;
L_00014258:
    s164 = &n28->parent;
    s84 = (FNNODE *)(*s164 & ~1);
    s80 = s84;
    s80->right = n28;
L_00014280:
    n28->left = z->left;
    if (n28->left == 0) {
        goto L_000142C4;
    }
    s15c = n28;
    s160 = &(n28->left)->parent;
    *s160 = (u32)s15c | (*s160 & 1);
    goto L_000142C8;
L_000142C4:
    n31 = n28;
L_000142C8:
    n28->right = z->right;
    if (n28->right == 0) {
        goto L_0001430C;
    }
    s154 = n28;
    s158 = &(n28->right)->parent;
    *s158 = (u32)s154 | (*s158 & 1);
    goto L_00014310;
L_0001430C:
    n31 = n28;
L_00014310:
    b25 = (u8)((z->parent & 1) != 0);
    b24 = (u8)(b25 & 0xFF);
    b2b = b24;
    n20 = n28;
    if (b2b == 0) {
        goto L_00014360;
    }
    n20->parent = n20->parent | 1;
    goto L_0001436C;
L_00014360:
    n20->parent = (u32)((FNNODE *)(n20->parent & ~1));
L_0001436C:
    if (root != z) {
        goto L_00014394;
    }
    root = n28;
    goto L_00014394;
L_0001437C:
    if (n27 != 0) {
        goto L_00014394;
    }
    if (z != root) {
        goto L_00014394;
    }
    b2c = 0;
L_00014394:
    if (b2c == 0) {
        goto L_00014D68;
    }
    goto L_00014D10;
L_000143A4:
    if (b2d == 0) {
        goto L_0001485C;
    }
    n30 = n31->right;
    b23 = (u8)((n30->parent & 1) != 0);
    b22 = (u8)(b23 & 0xFF);
    if (b22 != 1) {
        goto L_000144D8;
    }
    n30->parent = (u32)((FNNODE *)(n30->parent & ~1));
    n31->parent = n31->parent | 1;
    n26 = n31->right;
    if (root != n31) {
        goto L_00014410;
    }
    root = n26;
L_00014410:
    n31->right = n26->left;
    if (n26->left == 0) {
        goto L_00014448;
    }
    s118 = &(n26->left)->parent;
    *s118 = (u32)n31 | (*s118 & 1);
L_00014448:
    s114 = &n26->parent;
    *s114 = (u32)((FNNODE *)(n31->parent & ~1)) | (*s114 & 1);
    s7c = (FNNODE *)(n31->parent & ~1);
    if (n31 != s7c->left) {
        goto L_000144A4;
    }
    s78 = (FNNODE *)(n31->parent & ~1);
    s78->left = n26;
    goto L_000144B8;
L_000144A4:
    s74 = (FNNODE *)(n31->parent & ~1);
    s74->right = n26;
L_000144B8:
    n26->left = n31;
    s110 = n26;
    n31->parent = (u32)s110 | (n31->parent & 1);
    n30 = n31->right;
L_000144D8:
    if (n30->left == 0) {
        goto L_0001452C;
    }
    s150 = n30->left;
    b21 = (u8)((s150->parent & 1) != 0);
    b20 = (u8)(b21 & 0xFF);
    b1f = b20;
    if (b1f != 0) {
        goto L_000145B8;
    }
L_0001452C:
    if (n30->right == 0) {
        goto L_00014580;
    }
    s14c = n30->right;
    b1e = (u8)((s14c->parent & 1) != 0);
    b1d = (u8)(b1e & 0xFF);
    b1c = b1d;
    if (b1c != 0) {
        goto L_000145B8;
    }
L_00014580:
    n30->parent = n30->parent | 1;
    n27 = n31;
    s70 = (FNNODE *)(n27->parent & ~1);
    n31 = s70;
    b2d = n27 == n31->left;
    goto L_00014D10;
L_000145B8:
    if (n30->right == 0) {
        goto L_0001460C;
    }
    s148 = n30->right;
    b1b = (u8)((s148->parent & 1) != 0);
    b1a = (u8)(b1b & 0xFF);
    b19 = b1a;
    if (b19 != 0) {
        goto L_00014700;
    }
L_0001460C:
    n19 = n30->left;
    n19->parent = (u32)((FNNODE *)(n19->parent & ~1));
    n30->parent = n30->parent | 1;
    n25 = n30->left;
    if (root != n30) {
        goto L_00014638;
    }
    root = n25;
L_00014638:
    n30->left = n25->right;
    if (n25->right == 0) {
        goto L_00014670;
    }
    s10c = &(n25->right)->parent;
    *s10c = (u32)n30 | (*s10c & 1);
L_00014670:
    s108 = &n25->parent;
    *s108 = (u32)((FNNODE *)(n30->parent & ~1)) | (*s108 & 1);
    s6c = (FNNODE *)(n30->parent & ~1);
    if (n30 != s6c->left) {
        goto L_000146CC;
    }
    s68 = (FNNODE *)(n30->parent & ~1);
    s68->left = n25;
    goto L_000146E0;
L_000146CC:
    s64 = (FNNODE *)(n30->parent & ~1);
    s64->right = n25;
L_000146E0:
    n25->right = n30;
    s104 = n25;
    n30->parent = (u32)s104 | (n30->parent & 1);
    n30 = n31->right;
L_00014700:
    b18 = (u8)((n31->parent & 1) != 0);
    b17 = (u8)(b18 & 0xFF);
    b2a = b17;
    if (b2a == 0) {
        goto L_0001474C;
    }
    n30->parent = n30->parent | 1;
    goto L_00014758;
L_0001474C:
    n30->parent = (u32)((FNNODE *)(n30->parent & ~1));
L_00014758:
    n31->parent = (u32)((FNNODE *)(n31->parent & ~1));
    s144 = n30->right;
    s144->parent = (u32)((FNNODE *)(s144->parent & ~1));
    n24 = n31->right;
    if (root != n31) {
        goto L_00014790;
    }
    root = n24;
L_00014790:
    n31->right = n24->left;
    if (n24->left == 0) {
        goto L_000147C8;
    }
    s100 = &(n24->left)->parent;
    *s100 = (u32)n31 | (*s100 & 1);
L_000147C8:
    sfc = &n24->parent;
    *sfc = (u32)((FNNODE *)(n31->parent & ~1)) | (*sfc & 1);
    s60 = (FNNODE *)(n31->parent & ~1);
    if (n31 != s60->left) {
        goto L_00014824;
    }
    s5c = (FNNODE *)(n31->parent & ~1);
    s5c->left = n24;
    goto L_00014838;
L_00014824:
    s58 = (FNNODE *)(n31->parent & ~1);
    s58->right = n24;
L_00014838:
    n24->left = n31;
    sf8 = n24;
    n31->parent = (u32)sf8 | (n31->parent & 1);
    n27 = root;
    goto L_00014D10;
L_0001485C:
    n29 = n31->left;
    b16 = (u8)((n29->parent & 1) != 0);
    b15 = (u8)(b16 & 0xFF);
    if (b15 != 1) {
        goto L_00014984;
    }
    n29->parent = (u32)((FNNODE *)(n29->parent & ~1));
    n31->parent = n31->parent | 1;
    n23 = n31->left;
    if (root != n31) {
        goto L_000148BC;
    }
    root = n23;
L_000148BC:
    n31->left = n23->right;
    if (n23->right == 0) {
        goto L_000148F4;
    }
    sf4 = &(n23->right)->parent;
    *sf4 = (u32)n31 | (*sf4 & 1);
L_000148F4:
    sf0 = &n23->parent;
    *sf0 = (u32)((FNNODE *)(n31->parent & ~1)) | (*sf0 & 1);
    s54 = (FNNODE *)(n31->parent & ~1);
    if (n31 != s54->left) {
        goto L_00014950;
    }
    s50 = (FNNODE *)(n31->parent & ~1);
    s50->left = n23;
    goto L_00014964;
L_00014950:
    s4c = (FNNODE *)(n31->parent & ~1);
    s4c->right = n23;
L_00014964:
    n23->right = n31;
    sec = n23;
    n31->parent = (u32)sec | (n31->parent & 1);
    n29 = n31->left;
L_00014984:
    if (n29->left == 0) {
        goto L_000149D8;
    }
    s140 = n29->left;
    b14 = (u8)((s140->parent & 1) != 0);
    b13 = (u8)(b14 & 0xFF);
    b12 = b13;
    if (b12 != 0) {
        goto L_00014A64;
    }
L_000149D8:
    if (n29->right == 0) {
        goto L_00014A2C;
    }
    s13c = n29->right;
    b11 = (u8)((s13c->parent & 1) != 0);
    b10 = (u8)(b11 & 0xFF);
    bf = b10;
    if (bf != 0) {
        goto L_00014A64;
    }
L_00014A2C:
    n29->parent = n29->parent | 1;
    n27 = n31;
    s48 = (FNNODE *)(n27->parent & ~1);
    n31 = s48;
    b2d = n27 == n31->left;
    goto L_00014D10;
L_00014A64:
    if (n29->left == 0) {
        goto L_00014AB8;
    }
    s138 = n29->left;
    be = (u8)((s138->parent & 1) != 0);
    bd = (u8)(be & 0xFF);
    bc = bd;
    if (bc != 0) {
        goto L_00014BB8;
    }
L_00014AB8:
    s134 = n29->right;
    s134->parent = (u32)((FNNODE *)(s134->parent & ~1));
    n29->parent = n29->parent | 1;
    n22 = n29->right;
    if (root != n29) {
        goto L_00014AF0;
    }
    root = n22;
L_00014AF0:
    n29->right = n22->left;
    if (n22->left == 0) {
        goto L_00014B28;
    }
    se8 = &(n22->left)->parent;
    *se8 = (u32)n29 | (*se8 & 1);
L_00014B28:
    se4 = &n22->parent;
    *se4 = (u32)((FNNODE *)(n29->parent & ~1)) | (*se4 & 1);
    s44 = (FNNODE *)(n29->parent & ~1);
    if (n29 != s44->left) {
        goto L_00014B84;
    }
    s40 = (FNNODE *)(n29->parent & ~1);
    s40->left = n22;
    goto L_00014B98;
L_00014B84:
    s3c = (FNNODE *)(n29->parent & ~1);
    s3c->right = n22;
L_00014B98:
    n22->left = n29;
    se0 = n22;
    n29->parent = (u32)se0 | (n29->parent & 1);
    n29 = n31->left;
L_00014BB8:
    bb = (u8)((n31->parent & 1) != 0);
    ba = (u8)(bb & 0xFF);
    b29 = ba;
    if (b29 == 0) {
        goto L_00014C04;
    }
    n29->parent = n29->parent | 1;
    goto L_00014C10;
L_00014C04:
    n29->parent = (u32)((FNNODE *)(n29->parent & ~1));
L_00014C10:
    n31->parent = (u32)((FNNODE *)(n31->parent & ~1));
    s130 = n29->left;
    s130->parent = (u32)((FNNODE *)(s130->parent & ~1));
    n21 = n31->left;
    if (root != n31) {
        goto L_00014C48;
    }
    root = n21;
L_00014C48:
    n31->left = n21->right;
    if (n21->right == 0) {
        goto L_00014C80;
    }
    sdc = &(n21->right)->parent;
    *sdc = (u32)n31 | (*sdc & 1);
L_00014C80:
    sd8 = &n21->parent;
    *sd8 = (u32)((FNNODE *)(n31->parent & ~1)) | (*sd8 & 1);
    s38 = (FNNODE *)(n31->parent & ~1);
    if (n31 != s38->left) {
        goto L_00014CDC;
    }
    s34 = (FNNODE *)(n31->parent & ~1);
    s34->left = n21;
    goto L_00014CF0;
L_00014CDC:
    s30 = (FNNODE *)(n31->parent & ~1);
    s30->right = n21;
L_00014CF0:
    n21->right = n31;
    sd4 = n21;
    n31->parent = (u32)sd4 | (n31->parent & 1);
    n27 = root;
L_00014D10:
    if (n27 == root) {
        goto L_00014D54;
    }
    if (n27 == 0) {
        goto L_000143A4;
    }
    b9 = (u8)((n27->parent & 1) != 0);
    b8 = (u8)(b9 & 0xFF);
    if (b8 == 0) {
        goto L_000143A4;
    }
L_00014D54:
    if (n27 == 0) {
        goto L_00014D68;
    }
    n27->parent = (u32)((FNNODE *)(n27->parent & ~1));
L_00014D68:;
}
#pragma cplusplus reset
