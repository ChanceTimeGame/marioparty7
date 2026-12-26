#include "dolphin.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgactor.h"
#include "game/mgdata.h"
#include "game/mgtimer.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/wipe.h"
#include "game/window.h"
#include "math.h"

#include "game/m781/m781dll.h"
#define STD_DELETE OpDelete
#define STD_NEW OpNew
#include "REL/std_views.h"

/* Real member function pointer views of a delegate, for calls from C++ regions (emit __ptmf_scall). */
#pragma cplusplus on
struct M781Cls;
typedef void (M781Cls::*M781PMF)(void);
typedef void (M781Cls::*M781PMFARG)(void *);
/* C++ view of an engine object (M781VOBJ): two list links, then the vtable whose first entry is the deleting destructor. */
class M781VObjV {
public:
    void *link[2];
    virtual M781VObjV *vdtor(s16 del);
};
/* The same object as an owned pointer: `delete p` calls the deleting destructor through the vtable. */
class M781VObjD {
public:
    void *link[2];
    virtual ~M781VObjD();
};
#pragma cplusplus reset

/* m781DLL main unit (0x0-0x23124): C++ style minigame on the m784DLL engine. */

/* Overlay entry: builds the game object and starts the shell. */
void ObjectSetup(void)
{
    M781GAME *game = OpNew(0x370);
    GAMESHELL *shell;

    if (game != 0) {
        game = fn_1_F48(game);
    }
    shell = &game->shell;
    GameShell_Start(shell, 1, 0x2000);
}

/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_60(void)
{
    lbl_1_bss_0 = SecToFrames(2);
    lbl_1_bss_4 = (s32)SecToFramesF(3.5);
    lbl_1_bss_8 = (s32)SecToFramesF(3.5);
}

#pragma dont_inline on
f64 SecToFramesF(f64 sec)
{
    return 60.0 * sec;
}

s32 SecToFrames(s32 sec)
{
    return sec * 60;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Game state object ctor (0xD4 bytes): registry, zeroed words, default look, tween; becomes the singleton. */
M781STATE *fn_1_FC(M781STATE *thisP)
{
    fn_1_1B038(&thisP->reg);
    thisP->models[0] = 0;
    thisP->models[1] = 0;
    thisP->models[2] = 0;
    thisP->models[3] = 0;
    thisP->models[4] = 0;
    thisP->models[5] = 0;
    thisP->obj48 = 0;
    fn_1_157CC(&thisP->look);
    thisP->objBC = 0;
    fn_1_2AE0(&thisP->tween, lbl_1_rodata_28, 0);
    lbl_1_bss_90 = thisP;
    return thisP;
}
#pragma dont_inline reset


/* Replaces the model in a state slot: new model for dataNum, the old one is deleted. */
#define M781_NEW_MODEL(slot, dataNum, n, nv, old) \
    n = (M781MODEL *)OpNew(sizeof(M781MODEL)); \
    if (n != 0) { \
        n = fn_1_1EE10(n, (dataNum)); \
    } \
    nv = n; \
    if ((slot) != nv) { \
        old = (slot); \
        if (old != 0) { \
            if (old != 0) { \
                fn_1_1F274(old, -1); \
            } \
            OpDelete(old); \
        } \
        (slot) = nv; \
    }

/* Replaces an owned engine object: the old one goes through its deleting destructor. */
#define M781_REPLACE_OBJ(slot, nv, old) \
    if ((slot) != (M781OBJ *)nv) { \
        old = (M781VObjV *)(slot); \
        if (old != 0) { \
            old = old->vdtor(1); \
        } \
        (slot) = (M781OBJ *)nv; \
    }

/* Scene setup: loads the arena models and their light / fog / shadow, builds the spark effect object and the shadow caster. */
#pragma cplusplus on
extern "C" void fn_1_19C(M781STATE *self)
{
    /* Locals in the target's order. */
    M781MODEL *old0;
    M781MODEL *old3;
    M781MODEL *old4;
    M781MODEL *old1;
    M781MODEL *old2;
    M781MODEL *old5;
    s16 id;
    M781MODEL *n0;
    M781MODEL *n3;
    M781MODEL *n4;
    M781MODEL *n1;
    M781MODEL *n2;
    M781SMOBJ *sp;
    M781SHADOW *sh;
    Vec dir;
    Vec lpos;
    Vec pos;
    Vec up;
    Vec gdir;
    Vec gpos;
    GXColor lcol;
    GXColor gcol;
    M781MODEL *nv0;
    M781MODEL *nv3;
    M781MODEL *nv4;
    M781MODEL *mv2;
    Vec *pb;
    M781MODEL *nv1;
    M781MODEL *nv2;
    M781SMOBJ *nvsp;
    M781SHADOW *nvsh;
    M781MODEL *nv5;
    M781MODEL *mA;
    M781MODEL *mB;
    Vec *pa;
    M781MODEL *mC;
    M781MODEL *mD;
    M781MODEL *mE;
    M781MODEL *mF;
    M781MODEL *a1;
    M781MODEL *a2;
    M781VObjV *o1;
    M781MODEL *mG;
    M781VObjV *o2;
    M781SHADOW *sA;
    M781SHADOW *sB;
    M781SHADOW *sC;
    M781MODEL *n5;
    M781MODEL *mH;
    M781MODEL *mI;
    M781MODEL *mJ;
    s16 lt;
    s16 id1;
    s16 id2;
    f64 ly;

    M781_NEW_MODEL(self->models[0], 0x9F0000, n0, nv0, old0)
    mA = self->models[0];
    fn_1_1F774(mA, 0);
    fn_1_1398C(&self->cur, &lbl_1_data_0);
    fn_1_1398C(&self->goal, &lbl_1_data_1C);
    fn_1_11C04((M781CAMENT *)&self->cur, 1);
    M781_NEW_MODEL(self->models[3], 0x9F0002, n3, nv3, old3)
    M781_NEW_MODEL(self->models[4], 0x9F0003, n4, nv4, old4)
    mB = self->models[3];
    mv2 = mB;
    id1 = (s16)mv2->id; // MATCH HACK
    id2 = id1;
    id = id2;
    Hu3DModelLightBitReset(id, 0);
    Hu3DCameraPosGet(1, &pos, &up, &dir);
    PSVECSubtract(&pos, &dir, &dir);
    pa = &dir;
    pb = pa;
    PSVECNormalize(pb, pb);
    ly = lbl_1_rodata_30;
    lpos.x = lbl_1_rodata_28;
    lpos.y = ly;
    lpos.z = lbl_1_rodata_28;
    lcol.r = 0xCC;
    lcol.g = 0xCC;
    lcol.b = 0xCC;
    lcol.a = 0xFF;
    lt = Hu3DLLightCreateV(id, &lpos, &dir, &lcol);
    Hu3DLLightStaticSet(id, lt, 1);
    Hu3DLLightPointSet(id, lt, lbl_1_rodata_38, lbl_1_rodata_3C, (GXDistAttnFn)3);
    *(s16 *)lbl_1_bss_94 = lt;
    M781_NEW_MODEL(self->models[1], 0x9F000C, n1, nv1, old1)
    mC = self->models[1];
    fn_1_1F2BC(mC, 8);
    mD = self->models[1];
    fn_1_1FD14(mD);
    fn_1_24DCC(0);
    M781_NEW_MODEL(self->models[2], 0x9F0001, n2, nv2, old2)
    mE = self->models[2];
    fn_1_1F650(mE, 2);
    mF = self->models[2];
    fn_1_1F2BC(mF, 0x40000001);
    sp = (M781SMOBJ *)OpNew(sizeof(M781SMOBJ));
    if (sp != 0) {
        a1 = self->models[4];
        a2 = self->models[3];
        sp = fn_1_A3D8(sp, a2, a1);
    }
    nvsp = (M781SMOBJ *)(lbl_1_bss_88 = (M781ARENA *)sp);
    M781_REPLACE_OBJ(self->objBC, nvsp, o1)
    mG = self->models[3];
    fn_1_1FE3C(mG);
    Hu3DFogSet(lbl_1_rodata_40, lbl_1_rodata_44, 0, 0, 0);
    Hu3DGLightParamGet(0, &gpos, &gdir, &gcol);
    sh = (M781SHADOW *)OpNew(sizeof(M781SHADOW));
    if (sh != 0) {
        sh = fn_1_23F14(sh, 1, &gdir, lbl_1_rodata_48);
    }
    nvsh = sh;
    M781_REPLACE_OBJ(self->obj48, nvsh, o2)
    sA = (M781SHADOW *)self->obj48;
    fn_1_242D4(sA, 0x20, 0x20, 0x30, 0x64);
    sB = (M781SHADOW *)self->obj48;
    fn_1_241E8(sB, 1);
    sC = (M781SHADOW *)self->obj48;
    fn_1_241C0(sC);
    M781_NEW_MODEL(self->models[5], 0x9F000E, n5, nv5, old5)
    mH = self->models[5];
    fn_1_1F2BC(mH, 0x40000002);
    mI = self->models[5];
    fn_1_1F2BC(mI, 1);
    mJ = self->models[5];
    lbl_1_bss_8C = mJ;
}
#pragma cplusplus reset

/* Deletes the model in a state slot and clears the slot. */
#define M781_CLEAR_MODEL(slot) \
    { \
        M781MODEL **sp = &(slot); \
\
        if (*sp != 0) { \
            M781MODEL *old = *sp; \
\
            if (old != 0) { \
                if (old != 0) { \
                    fn_1_1F274(old, -1); \
                } \
                OpDelete(old); \
            } \
            *sp = 0; \
        } \
    }

/* Game thread body: the whole round. Intro camera move, countdown message and BGM, play until the timer ends or enough
   entities are down (>= 7 of 8, or >= 3 of 4 groups), result jingle and message, then Finish and park forever. */
#pragma cplusplus on
extern "C" void fn_1_1CD0(M781GAME *self)
{
    s32 bgm;
    s32 r;
    s32 m;
    M781FOCUS *foc2;
    M781MODEL **sp;
    M781OBJ **sp2;
    s32 k;
    s32 l;
    s32 j;
    M781MODEL *old;
    M781FOCUS *foc;
    THREADOBJ *t1;
    THREADOBJ *t2;
    u8 over;
    s32 cnt2;
    s32 cnt;
    s32 nx;
    u8 grp[4];
    s32 n;
    M781ENT *e1;
    M781ENT *e2;
    M781ENT *e3;
    M781ENT *e4;
    M781STATE *s1;
    M781STATE *s2;
    M781STATE *s3;
    M781VObjV *o;
    M781STATE *s4;
    u8 a;
    u8 b;
    u8 d1;
    u8 d2;
    u8 c;
    u8 d3;
    u8 d4;
    f32 end;
    f32 dt;
    f32 end2;
    f32 end3;
    f32 w;

    lbl_1_bss_44[0] = 0;
    ThreadYield(&self->thread, 0);
    WipeFadeIn();
    fn_1_AC08((M781SMOBJ *)lbl_1_bss_88);
    lbl_1_bss_98 = &lbl_1_data_0;
    lbl_1_bss_9C = &lbl_1_data_1C;
    s1 = self->state;
    fn_1_2B24(&s1->tween, lbl_1_rodata_28, lbl_1_rodata_90, SecToFrames(2));
    foc = (M781FOCUS *)OpNew(sizeof(M781FOCUS));
    if (foc != 0) {
        foc = fn_1_13D10(foc, 0);
    }
    foc2 = foc;
    fn_1_141E4(foc2);
    foc2->pos.z = lbl_1_rodata_94;
    end = lbl_1_rodata_8C + lbl_1_bss_20[0];
    while (lbl_1_bss_20[0] < end) {
        dt = end - lbl_1_bss_20[0];
        w = dt * lbl_1_rodata_98;
        foc2->w = w;
        ThreadYield(&self->thread, 0);
    }
    fn_1_13FA4(foc2, 1);
    s2 = self->state;
    sp = &s2->models[1];
    if (*sp != (void *)0) {
        old = *sp;
        if (old != 0) {
            if (old != 0) {
                fn_1_1F274(old, -1);
            }
            OpDelete(old);
        }
        *sp = 0;
    }
    s3 = self->state;
    sp2 = &s3->obj48;
    if (*sp2 != (void *)0) {
        o = (M781VObjV *)*sp2;
        if (o != 0) {
            o = o->vdtor(1);
        }
        *sp2 = 0;
    }
    lbl_1_bss_98 = &lbl_1_data_1C;
    lbl_1_bss_9C = (M781POSE *)lbl_1_data_38;
    s4 = self->state;
    fn_1_2B24(&s4->tween, lbl_1_rodata_28, lbl_1_rodata_90, (s32)SecToFramesF(lbl_1_rodata_A0));
    GameShell_MesStart();
    bgm = HuAudSStreamPlay(0x3A);
    fn_1_5BEC();
    while ((u8)GameShell_MesDone() == 0) {
        ThreadYield(&self->thread, 0);
    }
    fn_1_263B8(&self->timer, SecToFrames(30), 0, 0);
    fn_1_26470(&self->timer, 1, 1);
    fn_1_26560(&self->timer, 1);
    fn_1_ACDC((M781SMOBJ *)lbl_1_bss_88);
    lbl_1_bss_44[0] = 1;
    while (1) {
        if ((u8)fn_1_266AC(&self->timer) != 0) {
            break;
        }
        if (lbl_1_bss_46 != 0) {
            cnt = 0;
            for (l = 0; l < 8; l++) {
                if (lbl_1_bss_68[l] != 0) {
                    e1 = lbl_1_bss_68[l];
                    if ((u8)e1->done != 0) {
                        cnt++;
                    }
                }
            }
            if (cnt >= 7) {
                over = 1;
                goto check;
            }
        } else {
            for (m = 0; m < 8; m += 2) {
                nx = m + 1;
                a = 0;
                b = 0;
                if (lbl_1_bss_68[m] != 0) {
                    e2 = lbl_1_bss_68[m];
                    d1 = (u8)e2->done;
                    d2 = d1;
                    if (d2 != 0) {
                        b = 1;
                    }
                }
                if (b != 0) {
                    c = 0;
                    if (lbl_1_bss_68[nx] != 0) {
                        e3 = lbl_1_bss_68[nx];
                        d3 = (u8)e3->done;
                        d4 = d3;
                        if (d4 != 0) {
                            c = 1;
                        }
                    }
                    if (c != 0) {
                        a = 1;
                    }
                }
                grp[m / 2] = a;
            }
            cnt2 = 0;
            for (k = 0; k < 4; k++) {
                if (grp[k] != 0) {
                    cnt2++;
                }
            }
            if (cnt2 >= 3) {
                over = 1;
                goto check;
            }
        }
        over = 0;
    check: /* both modes fall into the one `over = 0` (the round-over test with early exits) */
        if (over != 0) {
            break;
        }
        ThreadYield(&self->thread, 0);
    }
    lbl_1_bss_45[0] = 1;
    lbl_1_bss_44[0] = 0;
    ThreadYield(&self->thread, 0);
    lbl_1_bss_45[0] = 0;
    HuAudSStreamFadeOut(bgm, 1000);
    GameShell_MesFinish();
    fn_1_26614(&self->timer);
    fn_1_ADB0((M781SMOBJ *)lbl_1_bss_88);
    end2 = lbl_1_rodata_8C + lbl_1_bss_20[0];
    while (lbl_1_bss_20[0] < end2) {
        ThreadYield(&self->thread, 0);
    }
    n = 0;
    for (j = 0; j < 8; j++) {
        if (lbl_1_bss_68[j] != 0) {
            e4 = lbl_1_bss_68[j];
            if ((u8)e4->done != 0) {
                n++;
            }
        }
    }
    if (n != 8) {
        t1 = (THREADOBJ *)self;
        if (t1 != 0) {
            t1 = (THREADOBJ *)((u8 *)t1 + 0x30);
        }
        GameShell_FadeOutWait(t1);
        fn_1_55D4();
        t2 = (THREADOBJ *)self;
        if (t2 != 0) {
            t2 = (THREADOBJ *)((u8 *)t2 + 0x30);
        }
        GameShell_FadeInWait(t2);
    }
    r = fn_1_1A3C();
    HuAudJinglePlay(r == 0 ? 0x6A : 0x68);
    fn_1_4B0C(r == 0 ? 1 : 0);
    fn_1_5B34();
    GameShell_ShowResult();
    end3 = lbl_1_rodata_88 + lbl_1_bss_20[0];
    while (lbl_1_bss_20[0] < end3) {
        ThreadYield(&self->thread, 0);
    }
    while ((u8)GameShell_MesDone() == 0) {
        ThreadYield(&self->thread, 0);
    }
    GameShell_Finish();
    while (1) {
        ThreadYield(&self->thread, -1);
    }
}
#pragma cplusplus reset

/* Radius of the start circle (a constant getter: the call keeps cos / sin as the first factor). */
static inline f64 M781_StartRadius(void)
{
    return 600.0;
}

/* Scene objects: 8 position holders (one per character slot) on a circle, then 8 entities that follow them. */
void fn_1_810(void)
{
    M781CHROBJ *objs[8];
    Vec pos;
    s32 i;
    s32 j;
    M781ENT *e;
    M781CHROBJ *p;
    M781CHROBJ *q;
    s32 t;
    M781CHROBJ *r;
    s32 slot;
    f32 ang;
    f32 x;
    f32 z;

    fn_1_4F18();
    for (i = 0; i < 8; i++) {
        p = OpNew(sizeof(M781CHROBJ));
        if (p != 0) {
            slot = lbl_1_bss_48[i];
            q = p;
            fn_1_21A90(q, slot, 4);
            r = q;
            p = r;
        }
        objs[i] = p;
    }
    for (j = 0; j < 8; j++) {
        t = lbl_1_data_54[j];
        ang = lbl_1_rodata_50 * (t / 2) / 4.0;
        ang = ang - lbl_1_rodata_60;
        if ((j & 1) == 0) {
            ang = ang - lbl_1_rodata_68;
        } else {
            ang = ang + lbl_1_rodata_68;
        }
        x = cos(ang) * M781_StartRadius();
        z = sin(ang) * M781_StartRadius();
        pos.x = x;
        pos.y = lbl_1_rodata_78;
        pos.z = z;
        fn_1_1F3DC((M781MODEL *)&objs[j]->ch, &pos);
        e = OpNew(sizeof(M781ENT));
        if (e != 0) {
            e = fn_1_2C94(e, objs[j], j);
        }
        lbl_1_bss_68[j] = e;
    }
}

f32 fn_1_A48(f32 t)
{
    f32 t2 = t * t;
    f32 t3 = t2 * t;

    return 3.0f * t2 - 2.0f * t3;
}

/* Camera update: solves the camera over the focus nodes of group 0, stores it as both poses and blends the live camera between them. */
void fn_1_AA0(M781STATE *thisP)
{
    M781GVEC list;
    M781GVEC *lp = &list;
    M781GVEC *lq = lp;
    M781VPORT vp;
    f32 t;
    f32 t2;
    f32 t3;
    f32 s;
    f32 blend;

    lq->unk0 = 0;
    lq->count = 0;
    lq->data = NULL;
    fn_1_12C2C(&vp);
    fn_1_13FF8((M781INTVEC *)&list, 0);
    fn_1_11CBC(&thisP->goal, &vp, &list);
    fn_1_13A2C(&thisP->goal, &lbl_1_data_0);
    fn_1_13A2C(&thisP->goal, &lbl_1_data_1C);
    t = fn_1_2B58(&thisP->tween);
    t2 = t * t;
    t3 = t2 * t;
    s = 3.0f * t2 - 2.0f * t3;
    blend = s;
    fn_1_13A90(&thisP->cur, lbl_1_bss_98, lbl_1_bss_9C, blend);
    fn_1_11C04((M781CAMENT *)&thisP->cur, 1);
    fn_1_15830(&thisP->look, 0, 1);
    if (list.data != 0) {
        void *d = list.data;

        OpDelete(d);
    }
}

M781INTVEC *fn_1_C28(M781INTVEC *thisP, s16 del)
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

M781INTVEC *fn_1_CBC(M781INTVEC *thisP, s16 del)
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

#define M781_DEL_MODEL(s, f) \
    if (&(s)->f != 0) { \
        M781MODEL *m = (s)->f; \
        \
        if (m != 0) { \
            if (m != 0) { \
                fn_1_1F274(m, -1); \
            } \
            OpDelete(m); \
        } \
    }

/* Owned engine object member (a smart pointer member: its destructor checks itself, then deletes through the vtable). */
#define M781_DEL_OBJ(s, f) if (&(s)->f != 0) { delete (M781VObjD *)(s)->f; }

/* Game state dtor: deletes the two objects and six models it owns, then the registry. */
#pragma cplusplus on
extern "C" void *fn_1_D48(M781STATE *self, s16 del)
{
    if (self != 0) {
        M781_DEL_OBJ(self, objBC)
        M781_DEL_OBJ(self, obj48)
        M781_DEL_MODEL(self, models[5])
        M781_DEL_MODEL(self, models[4])
        M781_DEL_MODEL(self, models[3])
        M781_DEL_MODEL(self, models[2])
        M781_DEL_MODEL(self, models[1])
        M781_DEL_MODEL(self, models[0])
        fn_1_1B148((M781REG *)self, -1);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset

/* Game object ctor: shell, game thread (0x10000 byte stack), state object (singleton), MgTimer wrapper. */
M781GAME *fn_1_F48(M781GAME *game)
{
    s32 i;
    M781STATE *st2;
    M781STATE *st;
    M781STATE *st4;
    M781STATE *st3;

    GameShell_ctor(&game->shell);
    ThreadCtor(&game->thread, 0x10000);
    game->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_84;
    game->thread.vtbl = (void **)(lbl_1_data_84 + 0x18);
    if ((st = OpNew(sizeof(M781STATE))) != 0) {
        st2 = st;
        fn_1_1B038(&st2->reg);
        st2->models[0] = 0;
        st2->models[1] = 0;
        st2->models[2] = 0;
        st2->models[3] = 0;
        st2->models[4] = 0;
        st2->models[5] = 0;
        st2->obj48 = 0;
        fn_1_157CC(&st2->look);
        st2->objBC = 0;
        fn_1_2AE0(&st2->tween, lbl_1_rodata_28, 0);
        lbl_1_bss_90 = st2;
        st3 = st2;
        st = st3;
    }
    st4 = st;
    game->state = st4;
    fn_1_262CC(&game->timer, 0);
    fn_1_208F8();
    lbl_1_bss_20[0] = lbl_1_rodata_28;
    lbl_1_bss_45[0] = 0;
    lbl_1_bss_44[0] = 0;
    fn_1_C50C(lbl_1_bss_48);
    for (i = 0; i < 8; i += 2) {
    }
    lbl_1_bss_46 = _CheckFlag(0x30005) != 0;
    return game;
}

/* Game dtor (vtable +8): timer, state object, thread, then the shell base. */
#pragma cplusplus on
extern "C" void *fn_1_10D8(M781GAME *self, s16 del)
{
    if (self != 0) {
        self->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_84;
        self->thread.vtbl = (void **)(lbl_1_data_84 + 0x18);
        fn_1_26364(&self->timer, -1);
        if (&self->state != 0) {
            M781STATE *st = self->state;

            if (st != 0) {
                M781_DEL_OBJ(st, objBC)
                M781_DEL_OBJ(st, obj48)
                M781_DEL_MODEL(st, models[5])
                M781_DEL_MODEL(st, models[4])
                M781_DEL_MODEL(st, models[3])
                M781_DEL_MODEL(st, models[2])
                M781_DEL_MODEL(st, models[1])
                M781_DEL_MODEL(st, models[0])
                fn_1_1B148((M781REG *)st, -1);
                OpDelete(st);
            }
        }
        ThreadDtor(&self->thread, 0);
        GameShell_dtor(&self->shell, 0);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset

/* Game_Setup (shell vtable +0xC): seeds the RNG, creates the camera and the scene, points the pose pointers at the two default poses. */
void fn_1_1338(void)
{
    M781CHROBJ *objs[8];
    Vec pos;
    s32 i;
    s32 j;
    M781ENT *e;
    M781CHROBJ *p;
    M781CHROBJ *q;
    s32 t;
    M781CHROBJ *r;
    s32 slot;
    f32 ang;
    f32 z;
    f32 x;

    RandSeed(OSGetTick());
    fn_1_FF00();
    Hu3DCameraCreate(1);
    fn_1_19C(lbl_1_bss_90);
    /* fn_1_810, expanded here by the original's inliner */
    fn_1_4F18();
    for (i = 0; i < 8; i++) {
        p = OpNew(sizeof(M781CHROBJ));
        if (p != 0) {
            slot = lbl_1_bss_48[i];
            q = p;
            fn_1_21A90(q, slot, 4);
            r = q;
            p = r;
        }
        objs[i] = p;
    }
    for (j = 0; j < 8; j++) {
        t = lbl_1_data_54[j];
        ang = lbl_1_rodata_50 * (t / 2) / 4.0;
        ang = ang - lbl_1_rodata_60;
        if ((j & 1) == 0) {
            ang = ang - lbl_1_rodata_68;
        } else {
            ang = ang + lbl_1_rodata_68;
        }
        x = cos(ang) * M781_StartRadius();
        z = sin(ang) * M781_StartRadius();
        pos.x = x;
        pos.y = lbl_1_rodata_78;
        pos.z = z;
        fn_1_1F3DC((M781MODEL *)&objs[j]->ch, &pos);
        e = OpNew(sizeof(M781ENT));
        if (e != 0) {
            e = fn_1_2C94(e, objs[j], j);
        }
        lbl_1_bss_68[j] = e;
    }
    lbl_1_bss_98 = &lbl_1_data_0;
    lbl_1_bss_9C = &lbl_1_data_1C;
}

/* Game_Update (shell vtable +0x10): resumes the game thread, ticks the engine, updates the camera
 * and the sequence time. */
void fn_1_15BC(M781GAME *thisP)
{
    M781STATE *s;
    M781GVEC *lq;
    M781GVEC *lp;
    void *d;
    M781STATE *st;
    M781GVEC list;
    M781VPORT vp;
    f32 t;
    f32 t2;
    f32 t3;
    f32 sm;
    f32 blend;

    ThreadResume(&thisP->thread, 0);
    fn_1_1B5FC();
    st = thisP->state;
    s = st;
    lp = &list;
    lq = lp;
    lq->unk0 = 0;
    lq->count = 0;
    lq->data = NULL;
    fn_1_12C2C(&vp);
    fn_1_13FF8((M781INTVEC *)&list, 0);
    fn_1_11CBC(&s->goal, &vp, &list);
    fn_1_13A2C(&s->goal, &lbl_1_data_0);
    fn_1_13A2C(&s->goal, &lbl_1_data_1C);
    t = fn_1_2B58(&s->tween);
    t2 = t * t;
    t3 = t2 * t;
    sm = 3.0f * t2 - 2.0f * t3;
    blend = sm;
    fn_1_13A90(&s->cur, lbl_1_bss_98, lbl_1_bss_9C, blend);
    fn_1_11C04((M781CAMENT *)&s->cur, 1);
    fn_1_15830(&s->look, 0, 1);
    if (list.data != 0) {
        d = list.data;
        OpDelete(d);
    }
    if (lbl_1_bss_A4 == 0) {
        lbl_1_bss_A0 = 0;
        lbl_1_bss_A4 = 1;
    }
    lbl_1_bss_20[0] = fn_1_2C7C(++lbl_1_bss_A0);
}

/* True when every entity has its done flag set. */
#define M781_EntDone(e) ((u8)(e)->done)

s32 fn_1_17D4(void)
{
    s32 n = 0;
    s32 i;

    for (i = 0; i < 8; i++) {
        if (lbl_1_bss_68[i] != 0) {
            M781ENT *e = lbl_1_bss_68[i];

            if (M781_EntDone(e) != 0) {
                n++;
            }
        }
    }
    return n == 8;
}

/* Round over check: 7 of 8 entities done (flag 0x30005 set) or 3 of the 4 pairs done. */

/* Registers the survivors (entities that are missing or not done; in pair mode both members of a pair with a survivor) as winners.
   Returns the survivor count (0 when everyone survived, so nobody wins). */
/* The entity behind a slot of the entity table (the slot's operator->). */
static inline M781ENT *M781_SlotEnt(M781ENT **slot)
{
    return *slot;
}

s32 fn_1_1A3C(void)
{
    s32 n = 0;
    s32 i;
    s32 k;
    s32 m;
    s32 l;
    s32 j2;
    s32 j;

    if (lbl_1_bss_46 != 0) {
        for (l = 0; l < 8; l++) {
            if (lbl_1_bss_68[l] == 0 || M781_EntDone(M781_SlotEnt(&lbl_1_bss_68[l])) == 0) {
                n++;
            }
        }
        if (n == 8) {
            return 0;
        }
        for (k = 0; k < 8; k++) {
            if (lbl_1_bss_68[k] == 0 || M781_EntDone(M781_SlotEnt(&lbl_1_bss_68[k])) == 0) {
                GameShell_WinnerAdd(lbl_1_bss_48[k]);
            }
        }
    } else {
        for (m = 0; m < 8; m += 2) {
            j = m + 1;
            if ((lbl_1_bss_68[m] != 0 && M781_EntDone(M781_SlotEnt(&lbl_1_bss_68[m])) == 0) || (lbl_1_bss_68[j] != 0 && M781_EntDone(M781_SlotEnt(&lbl_1_bss_68[j])) == 0)) {
                n += 2;
            }
        }
        if (n == 8) {
            return 0;
        }
        for (i = 0; i < 8; i += 2) {
            j2 = i + 1;
            if ((lbl_1_bss_68[i] != 0 && M781_EntDone(M781_SlotEnt(&lbl_1_bss_68[i])) == 0) || (lbl_1_bss_68[j2] != 0 && M781_EntDone(M781_SlotEnt(&lbl_1_bss_68[j2])) == 0)) {
                GameShell_WinnerAdd(lbl_1_bss_48[i]);
                GameShell_WinnerAdd(lbl_1_bss_48[j2]);
            }
        }
    }
    return n;
}

void fn_1_244C(void)
{
    CharModelKill(-1);
}

/* Spawns a spark effect at pos (sound 0x796, at most 5 alive). */
void fn_1_2470(Vec *pos)
{
    M781FX *p;
    M781FX *thisP;
    M781FX *x;

    fn_1_E75C(1, 0x796, pos);
    if (lbl_1_bss_A8 <= 4) {
        p = OpNew(sizeof(M781FX));
        if (p != 0) {
            thisP = p;
            fn_1_1AEF0(&thisP->base, 3);
            thisP->base.vtbl = (void **)lbl_1_data_74;
            fn_1_1F110(&thisP->model, lbl_1_bss_8C);
            fn_1_1F3DC(&thisP->model, pos);
            fn_1_1F2F4(&thisP->model, 0x40000002);
            fn_1_1F2F4(&thisP->model, 1);
            lbl_1_bss_A8++;
            x = thisP;
            p = x;
        }
    }
}

/* Model record dtor (kills the model). */
void *fn_1_2564(M781MODEL *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            fn_1_1F274(thisP, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Spark effect dtor: one live effect less, kills the model, then the base object. */
void *fn_1_25C4(M781FX *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (void **)lbl_1_data_74;
        lbl_1_bss_A8--;
        if ((u8 *)thisP + 0x10 != 0) {
            if ((u8 *)thisP + 0x10 != 0) {
                fn_1_1F274(&thisP->model, -1);
            }
        }
        fn_1_1AFCC(&thisP->base, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Spark effect tick: deletes itself once its model motion ended. */
#pragma cplusplus on
extern "C" void fn_1_2668(M781FX *fx)
{
    if (fn_1_205C0(&fx->model) != 0) {
        M781VObjV *self = (M781VObjV *)fx;

        if (self != 0) {
            self = self->vdtor(1);
        }
    }
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_26D4 {
struct ScoreDisplay {
    void *link[2];
    virtual ~ScoreDisplay();
};
struct ScoreDisplaySlot {
    ScoreDisplay *display;
};
extern "C" ScoreDisplaySlot *fn_1_26D4(ScoreDisplaySlot *self, s16 mode)
{
    if (self) {
        delete self->display;
        if (mode > 0) {
            STD_DELETE(self);
        }
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_2750 {
struct ScoreDisplay {
    void *link[2];
    virtual ~ScoreDisplay();
};
struct ScoreDisplaySlot {
    ScoreDisplay *display;
};
extern "C" ScoreDisplaySlot *fn_1_2750(ScoreDisplaySlot *self, s16 mode)
{
    if (self) {
        delete self->display;
        if (mode > 0) {
            STD_DELETE(self);
        }
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Holder of one model (pointer at +0): deletes the model, then itself. */
void *fn_1_27CC(M781OWNER2 *thisP, s16 del)
{
    if (thisP != 0) {
        M781MODEL *m = thisP->model;

        if (m != 0) {
            if (m != 0) {
                fn_1_1F274(m, -1);
            }
            OpDelete(m);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Holder of a state object, then the holder itself. */
#pragma cplusplus on
extern "C" void *fn_1_2848(M781STATEHOLDER *holder, s16 del)
{
    if (holder != 0) {
        M781STATE *st = holder->state;

        if (st != 0) {
            M781_DEL_OBJ(st, objBC)
            M781_DEL_OBJ(st, obj48)
            M781_DEL_MODEL(st, models[5])
            M781_DEL_MODEL(st, models[4])
            M781_DEL_MODEL(st, models[3])
            M781_DEL_MODEL(st, models[2])
            M781_DEL_MODEL(st, models[1])
            M781_DEL_MODEL(st, models[0])
            fn_1_1B148((M781REG *)st, -1);
            OpDelete(st);
        }
        if (del > 0) {
            OpDelete(holder);
        }
    }
    return holder;
}
#pragma cplusplus reset

/* Holder of a buffer (pointer at +8). */
void *fn_1_2A5C(M781BUFHOLDER *thisP, s16 del)
{
    if (thisP != 0) {
        void *const *p = &thisP->data;

        if (*p != 0) {
            void **q = &thisP->data;
            void *d = *q;

            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* Restarts the tween from its current value toward `to`. */
void fn_1_2AE0(M781TWEEN *t, f32 to, s32 mode)
{
    fn_1_2B24(t, t->cur, to, mode);
}
#pragma dont_inline reset


#pragma dont_inline on
/* Starts a tween: limit steps from `from` to `to` (limit 0 jumps to `to`). */
void fn_1_2B24(M781TWEEN *t, f32 from, f32 to, s32 limit)
{
    t->limit = limit;
    t->count = 0;
    if (limit == 0) {
        t->cur = to;
        t->from = to;
        t->to = to;
    } else {
        t->cur = from;
        t->from = from;
        t->to = to;
    }
}
#pragma dont_inline reset


#pragma dont_inline on
f32 fn_1_2B58(M781TWEEN *r)
{
    f32 v = r->cur;

    if (r->count <= r->limit) {
        f64 num;
        f64 t;

        num = (f64)(r->count = r->count + 1);
        t = num / (f64)(r->limit + 1);
        v = r->from * (1.0 - t) + r->to * t;
        r->cur = v;
    }
    return v;
}
#pragma dont_inline reset

/* Static initializer: 2 s and 3.5 s as frame counts. */
void fn_1_2C38(void)
{
    lbl_1_bss_10 = 120;
    lbl_1_bss_14 = 210;
    lbl_1_bss_18 = 210;
}

/* Adjustor thunk: secondary base at +0x30 of the game object. */
asm void fn_1_2C6C(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_1CD0
}

asm void fn_1_2C74(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_10D8
}

/* frames to seconds */
f32 fn_1_2C7C(f32 frames)
{
    return frames * (1.0 / 60.0);
}

extern f64 lbl_1_rodata_160; /* 32768 / pi */
extern f64 lbl_1_rodata_168; /* pi / 32768 */

/* Radians to 16 bit angle units. */
static s32 M781_AngToFix(f64 a)
{
    return (s32)(lbl_1_rodata_160 * a);
}

/* Wrapped difference of two 16 bit angles. */
static s32 M781_FixDiff(s32 a, s32 b)
{
    return ((a - b - 0x8000) & 0xFFFF) - 0x8000;
}

/* 16 bit angle units back to radians. */
static f32 M781_FixToAng(s32 w)
{
    return lbl_1_rodata_168 * w;
}

/* Shortest signed angle difference a - b in radians (angles go through 16 bit units). */
f32 fn_1_360C(f64 a, f64 b)
{
    s32 ia = M781_AngToFix(a);
    s32 ib = M781_AngToFix(b);
    s32 d = M781_FixDiff(ia, ib);

    return M781_FixToAng(d);
}

/* Angle difference a - b clamped to +-limit. */
f64 fn_1_36C4(f64 a, f64 b, f64 limit)
{
    f32 d = fn_1_360C(a, b);
    f64 r;

    if (d < -limit) {
        r = -limit;
    } else if (d > limit) {
        r = limit;
    } else {
        r = d;
    }
    return r;
}

/* State table entry: name pointer and the update / enter / exit delegates (the 0x28 byte map value). */
typedef struct M781FsmState_s {
    char *name;
    M781DELEGATE update;
    M781DELEGATE enter;
    M781DELEGATE exit;
} M781FSMSTATE;

/* map[id] = {name, update, enter, exit} for the entity state machine. */
static void M781Ent_AddState(M781ENT *thisP, s32 id, char *nm, M781DELEGATE dUpd, M781DELEGATE dEnter, M781DELEGATE dExit)
{
    s32 key = id;
    M781FSMSTATE st = {0};
    M781FSMSTATE *pv;
    M781FSMSTATE *dst;

    st.name = nm;
    st.update = dUpd;
    st.enter = dEnter;
    st.exit = dExit;
    pv = (M781FSMSTATE *)&fn_1_6024(&thisP->smMap, &key)->val;
    dst = pv;
    dst->name = st.name;
    dst->update = st.update;
    dst->enter = st.enter;
    dst->exit = st.exit;
}

/* State map iterator: a one-pointer class, so it lives on the stack. */
typedef struct M781SmIt_s {
    /* 0x00 */ SPRBNODE *node;
} M781SMIT;

/* Map element of the state table: key = state id. */
typedef struct M781FsmPair_s {
    /* 0x00 */ s32 key;
    /* 0x04 */ M781FSMSTATE val;
} M781FSMPAIR;

#pragma cplusplus on
/* map[key] and *it of the state table. */
static inline M781FSMSTATE *M781EntMap_At(SPRBMAP *m, s32 *key)
{
    return (M781FSMSTATE *)&fn_1_6024(m, key)->val;
}

static inline M781FSMPAIR *M781SmIt_Deref(M781SMIT *it)
{
    return (M781FSMPAIR *)&it->node->pair;
}

static void M781Ent_Switch(M781ENT *self, s32 id)
{
    s32 next;
    M781SMIT it;
    M781SMIT found;
    M781DELEGATE d;
    M781DELEGATE d2;

    next = id;
    fn_1_618C(&found.node, &self->smMap, &next);
    it = found;
    if (self->smCur >= 0) {
        d = M781EntMap_At(&self->smMap, &self->smCur)->exit;
        (((M781Cls *)self->smSelf)->*(*(M781PMF *)&d))();
    }
    d2 = M781SmIt_Deref(&it)->val.enter;
    (((M781Cls *)self->smSelf)->*(*(M781PMF *)&d2))();
    self->smCur = next;
}
#pragma cplusplus reset

/* Entity constructor: two models (body, helper), two focus nodes, the state machine (idle, walk, fall, wait), char motions, start position. */
M781ENT *fn_1_2C94(M781ENT *thisP, M781CHROBJ *holder, s32 index)
{
    u8 flagB;
    u8 flagA;
    s32 i;
    void **p;
    SPRBMAP *mp;
    f32 w1;
    f32 w2;
    f32 ty;
    f32 x;
    f32 y;
    f32 z;

    fn_1_1AEF0(&thisP->base, 1);
    thisP->base.vtbl = (void **)lbl_1_data_154;
    thisP->slot = index;
    thisP->player = holder;
    fn_1_1EE10(&thisP->mdlA, index + 0x9F0004);
    fn_1_1EE10(&thisP->mdlB, 0x9F000D);
    fn_1_13D10(&thisP->focusA, 0);
    fn_1_13D10(&thisP->focusB, 0);
    p = &thisP->smSelf;
    p[0] = thisP;
    ((s32 *)p)[1] = -1;
    mp = (SPRBMAP *)(p + 2);
    fn_1_6704((M781TREE *)mp, &flagA, &flagB);
    thisP->fsm = 0;
    fn_1_14990(&holder->ch, lbl_1_rodata_CC, 4);
    fn_1_1F424((M781MODEL *)&holder->ch, &thisP->pos);
    fn_1_1FD14(&thisP->mdlA);
    fn_1_1F3DC(&thisP->mdlA, &thisP->pos);
    fn_1_1FD14(&thisP->mdlB);
    fn_1_1F2BC(&thisP->mdlB, 8);
    thisP->push.x = lbl_1_rodata_154;
    thisP->push.y = lbl_1_rodata_154;
    thisP->push.z = lbl_1_rodata_154;
    thisP->vel.x = lbl_1_rodata_154;
    thisP->vel.y = lbl_1_rodata_154;
    thisP->vel.z = lbl_1_rodata_154;
    w1 = lbl_1_rodata_158;
    thisP->focusA.w = w1;
    w2 = lbl_1_rodata_158;
    thisP->focusB.w = w2;
    M781Ent_AddState(thisP, 0, (char *)lbl_1_data_140, *(M781DELEGATE *)lbl_1_data_B0, *(M781DELEGATE *)lbl_1_data_BC, *(M781DELEGATE *)lbl_1_data_C8);
    M781Ent_AddState(thisP, 1, (char *)lbl_1_data_145, *(M781DELEGATE *)lbl_1_data_D4, *(M781DELEGATE *)lbl_1_data_E0, *(M781DELEGATE *)lbl_1_data_EC);
    M781Ent_AddState(thisP, 2, (char *)lbl_1_data_14A, *(M781DELEGATE *)lbl_1_data_F8, *(M781DELEGATE *)lbl_1_data_104, *(M781DELEGATE *)lbl_1_data_110);
    M781Ent_AddState(thisP, 3, (char *)lbl_1_data_14E, *(M781DELEGATE *)lbl_1_data_11C, *(M781DELEGATE *)lbl_1_data_128, *(M781DELEGATE *)lbl_1_data_134);
    M781Ent_Switch(thisP, 0);
    thisP->done = 0;
    thisP->yaw = lbl_1_rodata_154;
    thisP->curYaw = thisP->yaw;
    ty = lbl_1_rodata_15C;
    PSMTXTrans(thisP->mtx, lbl_1_rodata_154, ty, lbl_1_rodata_154);
    for (i = 0; i < 5; i++) {
        if (lbl_1_rodata_DC[i].id == fn_1_21BC0((s32 *)thisP->player)) {
            z = lbl_1_rodata_DC[i].z;
            y = lbl_1_rodata_DC[i].y;
            x = lbl_1_rodata_DC[i].x;

            PSMTXTransApply(thisP->mtx, thisP->mtx, x, y, z);
            break;
        }
    }
    thisP->vx = lbl_1_rodata_154;
    thisP->vz = lbl_1_rodata_154;
    return thisP;
}

/* Entity update (vtable +0xC): stick input, speed, integrate pos with push/gravity, state delegate, focus node, model turn. */
/* Scales v down to length max if it is longer. */
static inline f32 M781_VecLen(Vec *v)
{
    return PSVECMag(v);
}

static inline f32 M781_VecDot(Vec *a, Vec *b)
{
    return PSVECDotProduct(a, b);
}

static inline void M781_VecScaleTo(Vec *src, Vec *dst, f32 s)
{
    PSVECScale(src, dst, s);
}

static inline void M781_VecCopy(Vec *dst, Vec *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

/* Signed distance of p from the plane. */
static inline f32 M781_PlaneDist(M781PLANE *pl, Vec *p)
{
    return pl->d + M781_VecDot(&pl->n, p);
}

static inline void M781_VecTruncate(Vec *v)
{
    f32 s;
    f32 len;
    f32 max = lbl_1_rodata_190;

    len = M781_VecLen(v);
    s = (len > max) ? max / len : lbl_1_rodata_194;

    PSVECScale(v, v, s);
}

/* Physics helpers of the entity update: x squared, meters to world units (x100), the focus node weight. */
static inline f64 M781_SqD(f64 x)
{
    return x * x;
}

static inline f64 M781_ToUnits(f64 m)
{
    return lbl_1_rodata_1A0 * m;
}

static inline f64 M781_FallUnits(f64 m)
{
    return (f64)M781_ToUnits(m); // MATCH HACK
}

static inline f32 M781_FocusW(M781FOCUS *f)
{
    return f->w;
}

#pragma cplusplus on
extern "C" void fn_1_3828(M781ENT *self)
{
    f32 a;
    f32 b;
    f64 g2;
    SPRBVAL *pv;
    s32 st;

    if (lbl_1_bss_44[0] != 0 && (u8)fn_1_21BF8((s32 *)self->player) == 0) {
        if ((self->slot & 1) == 0) {
            self->vx = fn_1_221F8((s32 *)self->player);
            self->vz = -fn_1_222C0((s32 *)self->player);
        } else {
            self->vx = fn_1_22388((s32 *)self->player);
            self->vz = -fn_1_22450((s32 *)self->player);
        }
    }
    a = self->vx * self->vx;
    b = self->vz * self->vz;
    self->speed = sqrtf(a + b);
    self->prevPos.x = self->pos.x;
    self->prevPos.y = self->pos.y;
    self->prevPos.z = self->pos.z;
    M781_VecTruncate(&self->vel);
    PSVECAdd(&self->vel, &self->push, &self->push);
    self->vel.x = lbl_1_rodata_154;
    self->vel.y = lbl_1_rodata_154;
    self->vel.z = lbl_1_rodata_154;
    PSVECAdd(&self->push, &self->pos, &self->pos);
    g2 = lbl_1_rodata_198 * M781_SqD(lbl_1_rodata_178); /* g * dt * dt */
    self->push.y = self->push.y - M781_FallUnits(g2);
    if (self->smCur >= 0) {
        pv = &fn_1_6024(&self->smMap, &self->smCur)->val;
        M781DELEGATE d = *(M781DELEGATE *)&pv->w[1];

        (((M781Cls *)self->smSelf)->*(*(M781PMF *)&d))();
    }
    self->focusA.pos.x = self->pos.x;
    self->focusA.pos.y = self->pos.y + M781_FocusW(&self->focusA) / 2.0f;
    self->focusA.pos.z = self->pos.z;
    fn_1_13EFC(&self->focusB, &self->focusA);
    st = self->smCur;
    if (st == 3) {
        fn_1_3EF8(self);
    } else {
        fn_1_3C60(self);
    }
    self->vx = lbl_1_rodata_154;
    self->vz = lbl_1_rodata_154;
}
#pragma cplusplus reset

extern f64 lbl_1_rodata_1B8; /* 220.0 */
extern f32 lbl_1_rodata_1AC; /* -0.20943952 (12 degrees) */
extern f32 lbl_1_rodata_1B0; /* 0.20943952 */
extern Vec lbl_1_rodata_C0; /* (0, 1, 0) */

/* Model handle of the entity's character wrapper (M781CHAR at +4 of the char object, model id first). */
#define M781_ENT_CHRMDL(e) ((M781MODEL *)((u8 *)(e)->player + 4))

/* Entity model placement: foot position (z pulled back by 220) and the three model handles at the entity position. */

void fn_1_3EF8(M781ENT *thisP)
{
    Vec p = thisP->pos;

    p.z = p.z - lbl_1_rodata_1B8;
    fn_1_13F88((f32 *)&thisP->focusB.pos, (f32 *)&p);
    fn_1_1F3DC(M781_ENT_CHRMDL(thisP), &thisP->pos);
    fn_1_1F3DC(&thisP->mdlA, &p);
    fn_1_1F3DC(&thisP->mdlB, &p);
}

/* Turn step limit: +-12 degrees. */
static f32 M781_ClampTurn(f32 v)
{
    f32 r;

    if (v < lbl_1_rodata_1AC) {
        r = lbl_1_rodata_1AC;
    } else if (v > lbl_1_rodata_1B0) {
        r = lbl_1_rodata_1B0;
    } else {
        r = v;
    }
    return r;
}

/* Entity turn: places the models, turns curYaw toward yaw by at most 12 degrees, rebuilds the orientation. */
void fn_1_3C60(M781ENT *thisP)
{
    Quaternion rot;
    Quaternion q;
    f32 step;
    f32 target;
    f32 cur;
    f32 yaw;

    fn_1_1F3DC(M781_ENT_CHRMDL(thisP), &thisP->pos);
    fn_1_1F3DC(&thisP->mdlA, &thisP->pos);
    fn_1_1F3DC(&thisP->mdlB, &thisP->pos);
    cur = thisP->curYaw;
    target = thisP->yaw;
    /* the call's value is both stored and passed on, so the clamp works on its own copy */
    thisP->curYaw = thisP->curYaw + M781_ClampTurn(step = fn_1_360C(target, cur));
    (void)step; // MATCH HACK
    yaw = thisP->curYaw;
    C_QUATRotAxisRad(&rot, &lbl_1_rodata_C0, yaw);
    PSQUATMultiply(&thisP->quat, &rot, &q);
    {
        M781MODEL *cm;
        Mtx *m1;
        Mtx *m2;
        Mtx *m3;

        /* null-preserving base cast (C++ upcast of the player to its model) */
        cm = (M781MODEL *)thisP->player;
        if (cm != 0) {
            cm = (M781MODEL *)&((M781CHROBJ *)cm)->ch;
        }
        m1 = fn_1_1F81C(cm);
        m2 = fn_1_1F81C(&thisP->mdlA);
        m3 = fn_1_1F81C(&thisP->mdlB);
        PSMTXQuat(*m1, &q);
        PSMTXQuat(*m2, &q);
        PSMTXQuat(*m3, &q);
        PSMTXConcat(*m1, thisP->mtx, *m1);
    }
}

/* Ground contact: projects the entity onto the ground plane, applies gravity, removes the push along the normal, tilts to the normal. */
void fn_1_3F88(M781ENT *thisP)
{
    M781ARENA *arena = lbl_1_bss_88;
    M781PLANE *p1 = &arena->plane;
    M781PLANE *p2 = p1;
    M781PLANE *pl = p2;
    f32 dot;
    f32 dist;
    f64 g2;
    Vec t2;
    Vec t1;

    dist = M781_PlaneDist(pl, &thisP->pos);
    PSVECScale(&pl->n, &t1, -dist);
    PSVECAdd(&thisP->pos, &t1, &thisP->pos);
    if (lbl_1_bss_44[0] != 0) {
        g2 = lbl_1_rodata_198 * M781_SqD(lbl_1_rodata_178); /* g * dt * dt */
        thisP->push.y = thisP->push.y - lbl_1_rodata_1C0 * M781_FallUnits(g2);
        dot = M781_VecDot(&pl->n, &thisP->push);
        M781_VecScaleTo(&pl->n, &t2, -dot);
        PSVECAdd(&t2, &thisP->push, &thisP->push);
    }
    fn_1_1E99C(&thisP->quat, &lbl_1_rodata_C0, &pl->n);
    M781_VecCopy(&thisP->nrm, &pl->n);
}

/* Enters state 3: switches the delegates exactly like fn_1_AC08. */
#pragma cplusplus on
extern "C" void fn_1_4170(M781ENT *self)
{
    M781DELEGATE d2;
    M781DELEGATE d;
    SPRBNODE *found;
    SPRBNODE *volatile it;
    s32 next = 3;

    fn_1_618C(&found, &self->smMap, &next);
    it = found;
    if (self->smCur >= 0) {
        SPRBVAL *pv = &fn_1_6024(&self->smMap, &self->smCur)->val;

        d = *(M781DELEGATE *)&pv->w[7];
        (((M781Cls *)self->smSelf)->*(*(M781PMF *)&d))();
    }
    {
        SPRBPAIR *pr2 = &it->pair;

        d2 = *(M781DELEGATE *)&pr2->val.w[4];
        (((M781Cls *)self->smSelf)->*(*(M781PMF *)&d2))();
    }
    self->smCur = next;
}
#pragma cplusplus reset

/* State handler: plays motion 0xAA001F and clears the push vector. */
void fn_1_4244(M781ENT *thisP)
{
    fn_1_14B18(&thisP->player->ch, 0xAA001F, lbl_1_rodata_1C8, lbl_1_rodata_154, 0x40000001);
    thisP->push.x = lbl_1_rodata_154;
    thisP->push.y = lbl_1_rodata_154;
    thisP->push.z = lbl_1_rodata_154;
}

/* Ground state handler (delegate data_B0): like fn_1_3F88, then leaves for state 2 outside the arena, else turns toward the input and nudges the push vector. */
#pragma cplusplus on
extern "C" void fn_1_42D0(M781ENT *self)
{
    /* Locals in the target's order: saved registers by reference count (a dereference counts double, ties in this order), then the
       stack objects from the top down. */
    M781PLANE *nsrc;
    M781PLANE *pl;
    M781PLANE *pc;
    M781FSMSTATE *pv;
    M781FSMPAIR *pr2p;
    Vec *src1;
    Vec *src2;
    M781ARENA *arena;
    M781PLANE *pd;
    M781PLANE *ps;
    M781PLANE *p1;
    M781PLANE *p2;
    f32 vx;
    f32 vz;
    f32 pr;
    f32 thr;
    f32 dot4;
    f32 dist;
    f64 g2;
    f32 neg;
    f32 dot1;
    f32 sum;
    f64 g1;
    f64 g3;
    f64 g4;
    f32 dot2;
    Vec dir;
    Vec proj;
    Vec side;
    Vec delta;
    Vec delta2;
    Vec t2;
    M781DELEGATE d2;
    M781DELEGATE d;
    Vec d1;
    Vec t1;
    Vec d2v;
    M781SMIT found;
    M781SMIT it;
    s32 next;
    f32 volatile dot3; // MATCH HACK
    f32 volatile pr1;
    f32 volatile pr2;

    arena = lbl_1_bss_88;
    p1 = &arena->plane;
    p2 = p1;
    pl = p2;
    pc = pl;
    dot1 = PSVECDotProduct(&pc->n, &self->pos);
    sum = pc->d + dot1;
    dist = sum;
    PSVECScale(&pc->n, &t1, -dist);
    PSVECAdd(&self->pos, &t1, &self->pos);
    if (lbl_1_bss_44[0] != 0) {
        g1 = lbl_1_rodata_178 * lbl_1_rodata_178;
        g2 = lbl_1_rodata_198 * g1;
        g3 = lbl_1_rodata_1A0 * g2;
        g4 = g3;
        self->push.y = self->push.y - lbl_1_rodata_1C0 * g4;
        pd = pl;
        dot2 = PSVECDotProduct(&pd->n, &self->push);
        dot3 = dot2;
        dot4 = dot3;
        neg = -dot4;
        ps = pl;
        PSVECScale(&ps->n, &t2, neg);
        PSVECAdd(&t2, &self->push, &self->push);
    }
    fn_1_1E99C(&self->quat, &lbl_1_rodata_C0, &pl->n);
    nsrc = pl;
    self->nrm.x = nsrc->n.x;
    self->nrm.y = nsrc->n.y;
    self->nrm.z = nsrc->n.z;
    if ((u8)fn_1_B2E8(lbl_1_bss_88, &self->pos) == 0) {
        next = 2;
        fn_1_618C(&found.node, &self->smMap, &next);
        it = found;
        if (self->smCur >= 0) {
            pv = (M781FSMSTATE *)&fn_1_6024(&self->smMap, &self->smCur)->val;
            d = pv->exit;
            (((M781Cls *)self->smSelf)->*(*(M781PMF *)&d))();
        }
        pr2p = (M781FSMPAIR *)&it.node->pair;
        d2 = pr2p->val.enter;
        (((M781Cls *)self->smSelf)->*(*(M781PMF *)&d2))();
        self->smCur = next;
    } else {
        vx = self->vx;
        vz = self->vz;
        if (lbl_1_bss_44[0] == 0) {
            PSVECScale(&self->push, &self->push, lbl_1_rodata_1CC);
        } else if (!(self->speed < lbl_1_rodata_1D0)) { /* target: fcmpo; blt skip (true for NaN too) */
            self->yaw = atan2(vx, vz);
            dir.x = vx;
            dir.y = lbl_1_rodata_154;
            dir.z = vz;
            PSVECNormalize(&dir, &dir);
            thr = lbl_1_rodata_1D8;
            PSVECSubtract(&self->pos, &self->prevPos, &d1);
            src1 = &d1;
            delta = *src1;
            pr1 = PSVECDotProduct(&dir, &delta);
            pr2 = pr1;
            pr = pr2;
            if (pr < thr) {
                PSVECScale(&dir, &proj, pr);
                PSVECSubtract(&self->pos, &self->prevPos, &d2v);
                src2 = &d2v;
                delta2 = *src2;
                PSVECSubtract(&delta2, &proj, &side);
                PSVECScale(&side, &side, lbl_1_rodata_1DC);
                PSVECAdd(&side, &self->push, &self->push);
                PSVECScale(&dir, &dir, lbl_1_rodata_1E0);
                PSVECAdd(&dir, &self->push, &self->push);
            }
        }
    }
}
#pragma cplusplus reset

void fn_1_4760(void)
{
}

void fn_1_4764(void)
{
}

void fn_1_4768(void)
{
}

void fn_1_476C(void)
{
}

/* Fall state enter: marks the entity done, drops its shadow, keeps the current velocity as push and spins it around the axis perpendicular to its position. */
void fn_1_4770(M781ENT *thisP)
{
    Vec axis;
    Vec c;
    Vec d;
    Vec *pd;

    thisP->done = 1;
    fn_1_1FE0C(&thisP->mdlA);
    fn_1_1420C(&thisP->focusA);
    PSVECSubtract(&thisP->pos, &thisP->prevPos, &d);
    pd = &d;
    c = *pd;
    thisP->push.x = c.x;
    thisP->push.y = c.y;
    thisP->push.z = c.z;
    axis.x = thisP->pos.z;
    axis.y = lbl_1_rodata_154;
    axis.z = -thisP->pos.x;
    C_QUATRotAxisRad(&thisP->spin, &axis, lbl_1_rodata_1E4);
}

/* Fall state update: spins the model, pushes the entity back in when it is over the edge of the ring, and keeps it from rising. */
void fn_1_4838(M781ENT *thisP)
{
    f32 x;
    f32 z;
    f32 d;
    Vec n;
    Vec t;

    PSQUATMultiply(&thisP->spin, &thisP->quat, &thisP->quat);
    fn_800A7FB0(&thisP->quat, &thisP->quat);
    if (lbl_1_bss_BC == 0) {
        lbl_1_bss_B8 = lbl_1_rodata_1E8;
        lbl_1_bss_BC = 1;
    }
    x = thisP->pos.x;
    z = thisP->pos.z;
    d = sqrtf(x * x + z * z);
    d = d + lbl_1_rodata_1F0;
    if (d > lbl_1_bss_B8) {
        n.x = -thisP->pos.x;
        n.y = lbl_1_rodata_154;
        n.z = -thisP->pos.z;
        PSVECNormalize(&n, &n);
        d = M781_VecDot(&n, &thisP->push); /* the distance variable is reused for the push component */
        if (d <= lbl_1_rodata_154) {
            PSVECScale(&n, &t, lbl_1_rodata_1F8 * d);
            PSVECAdd(&t, &thisP->push, &thisP->push);
        }
    }
    if (thisP->push.y > lbl_1_rodata_154) {
        thisP->push.y = lbl_1_rodata_154;
    }
}

void fn_1_4B08(void)
{
}

/* Idle state enter: clears the push, plays motion 0xB00000; for a finished entity hides the helper models and resets the matrices. */
void fn_1_4B48(M781ENT *thisP)
{
    thisP->push.x = lbl_1_rodata_154;
    thisP->push.y = lbl_1_rodata_154;
    thisP->push.z = lbl_1_rodata_154;
    fn_1_14A48(&thisP->player->ch, 0xB00000, 0x40000001);
    if (M781_EntDone(thisP) != 0) {
        fn_1_1F2BC(&thisP->mdlA, 1);
        fn_1_1F2BC(&thisP->mdlB, 1);
    }
    fn_1_1FD14((M781MODEL *)&thisP->player->ch);
    {
        M781MODEL *cm;
        Mtx *m1;
        Mtx *m2;
        Mtx *m3;

        /* null-preserving base cast (C++ upcast of the player to its model) */
        cm = (M781MODEL *)thisP->player;
        if (cm != 0) {
            cm = (M781MODEL *)&((M781CHROBJ *)cm)->ch;
        }
        m1 = fn_1_1F81C(cm);
        m2 = fn_1_1F81C(&thisP->mdlA);
        m3 = fn_1_1F81C(&thisP->mdlB);
        PSMTXIdentity(*m1);
        PSMTXIdentity(*m2);
        PSMTXIdentity(*m3);
    }
}

/* Waiting state update: like fn_1_3F88; when the sequence time reaches the entity delay, starts the motion in bss_C0. */
void fn_1_4C40(M781ENT *thisP)
{
    M781PLANE *nrm;
    M781PLANE *pl;
    M781PLANE *pl1;
    M781ARENA *arena;
    M781PLANE *pd;
    M781PLANE *ps;
    M781PLANE *p1;
    M781PLANE *p2;
    f32 dot4;
    f32 dist;
    f64 g2;
    f32 neg;
    f32 dot1;
    f32 sum;
    f64 g1;
    f64 g3;
    f64 g4;
    f32 dot2;
    f32 dot3;
    Vec t2;
    Vec t1;

    arena = lbl_1_bss_88;
    p1 = &arena->plane;
    p2 = p1;
    pl = p2;
    pl1 = pl;
    dot1 = PSVECDotProduct(&pl1->n, &thisP->pos);
    sum = pl1->d + dot1;
    dist = sum;
    PSVECScale(&pl1->n, &t1, -dist);
    PSVECAdd(&thisP->pos, &t1, &thisP->pos);
    if (lbl_1_bss_44[0] != 0) {
        g1 = lbl_1_rodata_178 * lbl_1_rodata_178;
        g2 = lbl_1_rodata_198 * g1;
        g3 = lbl_1_rodata_1A0 * g2;
        g4 = g3;
        thisP->push.y = thisP->push.y - lbl_1_rodata_1C0 * g4;
        pd = pl;
        dot2 = PSVECDotProduct(&pd->n, &thisP->push);
        dot3 = dot2;
        dot4 = dot3;
        neg = -dot4;
        ps = pl;
        PSVECScale(&ps->n, &t2, neg);
        PSVECAdd(&t2, &thisP->push, &thisP->push);
    }
    fn_1_1E99C(&thisP->quat, &lbl_1_rodata_C0, &pl->n);
    nrm = pl;
    thisP->nrm.x = nrm->n.x;
    thisP->nrm.y = nrm->n.y;
    thisP->nrm.z = nrm->n.z;
    if (lbl_1_bss_20[0] >= thisP->delay) {
        thisP->delay = lbl_1_rodata_1FC + lbl_1_bss_20[0];
        fn_1_14A48(&thisP->player->ch, lbl_1_bss_C0, 0);
    }
}

void fn_1_4EB8(void)
{
}

/* Sets the result code (0xB00006 / 0xB00007 by flag) used by the round-end sequence. */
void fn_1_4B0C(s32 a0)
{
    s32 v;

    if (a0 == 0) {
        v = 0xB00006;
    } else {
        v = 0xB00007;
    }
    lbl_1_bss_C0 = v;
}

/* Moves pos back toward prevPos: pos = prevPos + (pos - prevPos) * t. */
void fn_1_4EBC(M781ENT *e, f32 t)
{
    Vec d;

    PSVECSubtract(&e->pos, &e->prevPos, &d);
    PSVECScale(&d, &d, t);
    PSVECAdd(&e->prevPos, &d, &e->pos);
}

/* Registers the per frame hooks of type 1 (the players): pre = AI tick, post = fn_1_5164. */
void fn_1_4F18(void)
{
    fn_1_1B7AC(1, fn_1_4F54);
    fn_1_1B8B4(1, fn_1_5164);
}

static s32 M781_VecCount(M781GVEC *v)
{
    return v->count;
}

static void **M781_VecAt(M781GVEC *v, s32 i)
{
    return (void **)v->data + i;
}

static void *M781_VecBegin(M781GVEC *v)
{
    return v->data;
}

/* Typed begin() of the entity pointer list (casts the generic begin). */
static s32 *M781_VecBeginI(M781GVEC *v)
{
    return (s32 *)M781_VecBegin(v);
}

/* Runs the AI tick of every computer-controlled entity (objects of type 1). */
void fn_1_4F54(void)
{
    M781INTVEC *pv;
    s32 i;
    M781ENT *e;
    s32 count;
    s32 *pp2;
    M781INTVEC *t;
    s32 *d;
    M781INTVEC vec;

    t = &vec;
    pv = t;
    pv->unk0 = 0;
    pv->count = 0;
    pv->data = 0;
    fn_1_1BB3C(1, &vec);
    count = M781_VecCount((M781GVEC *)&vec);
    lbl_1_bss_C4 = M781_VecBeginI((M781GVEC *)&vec);
    lbl_1_bss_C8 = count;
    for (i = 0; i < count; i++) {
        pp2 = (s32 *)M781_VecAt((M781GVEC *)&vec, i);
        e = *(M781ENT **)pp2;
        if (lbl_1_bss_44[0] != 0 && (u8)fn_1_21BF8((s32 *)e->player) != 0) {
            fn_1_94F4(e);
        }
    }
    if (vec.data != 0) {
        d = vec.data;
        OpDelete(d);
    }
}


M781INTVEC *fn_1_5044(M781INTVEC *thisP, s16 del)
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

M781INTVEC *fn_1_50D8(M781INTVEC *thisP, s16 del)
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

#pragma dont_inline on
/* Post hook of type 1: shuffles the entities, then pushes every overlapping pair apart (spark effect, bounce). */
/* MATCH HACK */
void fn_1_5164(void)
{
    M781INTVEC vec;
    Vec diff;
    Vec mid;
    Vec dir;
    Vec tmp;
    Vec ca;
    Vec cb;
    Vec va;
    Vec vb;
    Vec *volatile tp2;
    Vec *volatile tq2;
    s32 volatile nv;
    s32 volatile t;
    s32 *volatile dd;
    M781ENT *a;
    M781ENT *b;
    s32 *first;
    M781INTVEC *pv2;
    s32 i;
    s32 j;
    s32 n;
    s32 *last;
    s32 *p;
    s32 count;
    M781ENT **ap2;
    M781ENT **bp2;
    M781INTVEC *pv;
    f32 d;
    f32 over;
    f32 dist;
    f32 r1;
    f32 d1;
    f32 r2;
    f32 d2;

    pv = &vec;
    pv2 = pv;
    pv2->unk0 = 0;
    pv2->count = 0;
    pv2->data = 0;
    fn_1_1BB3C(1, &vec);
    {
        s32 *volatile lv = vec.data + vec.count;
        s32 *volatile lv2 = lv;

        last = lv2;
    }
    {
        s32 *volatile fv = vec.data;
        s32 *volatile fv2 = fv;

        first = fv2;
    }
    n = last - first;
    if (n > 1) {
        last--;
        while (first < last) {
            {
                s32 volatile kv;
                s32 volatile kv2;

                nv = n;
                kv = RandMod(nv);
                kv2 = kv;
                p = first + kv2;
            }
            {
                t = *first;

                *first = *p;
                *p = t;
            }
            first++;
            n--;
        }
    }
    {
        s32 volatile cv = vec.count;

        count = cv;
    }
    for (i = 0; i < count - 1; i++) {
        s32 *volatile ap = vec.data + i;

        ap2 = (M781ENT **)ap;
        a = *ap2;
        if (M781_EntDone(a) != 0) {
            continue;
        }
        for (j = i + 1; j < count; j++) {
            s32 *volatile bp = vec.data + j;

            bp2 = (M781ENT **)bp;
            b = *bp2;
            if (M781_EntDone(b) != 0) {
                continue;
            }
            PSVECSubtract(&b->pos, &a->pos, &diff);
            dist = PSVECMag(&diff);
            over = lbl_1_rodata_200 - dist;
            if (over < lbl_1_rodata_154) {
                continue;
            }
            PSVECAdd(&b->pos, &a->pos, &mid);
            PSVECScale(&mid, &mid, lbl_1_rodata_1A8);
            mid.y += lbl_1_rodata_204;
            fn_1_2470(&mid);
            PSVECNormalize(&diff, &dir);
            PSVECScale(&dir, &tmp, over * lbl_1_rodata_1A8);
            {
                Vec *volatile tp = &tmp;

                tp2 = tp;

                PSVECAdd(tp2, &b->pos, &b->pos);
            }
            PSVECScale(&dir, &tmp, -over * lbl_1_rodata_1A8);
            {
                Vec *volatile tq = &tmp;

                tq2 = tq;

                PSVECAdd(tq2, &a->pos, &a->pos);
            }
            PSVECSubtract(&a->pos, &a->prevPos, &va);
            {
                Vec *srcA = &va;

                ca = *srcA;
                r1 = PSVECDotProduct(&dir, &ca);
                d1 = r1;
            }
            d = d1;
            if (d > lbl_1_rodata_154) {
                PSVECScale(&dir, &tmp, lbl_1_rodata_208 * d);
                PSVECAdd(&tmp, &b->vel, &b->vel);
                PSVECScale(&tmp, &tmp, lbl_1_rodata_20C);
                PSVECAdd(&tmp, &a->vel, &a->vel);
            }
            PSVECSubtract(&b->pos, &b->prevPos, &vb);
            {
                Vec *srcB = &vb;

                cb = *srcB;
                r2 = PSVECDotProduct(&dir, &cb);
                d2 = r2;
            }
            d = d2;
            if (d < lbl_1_rodata_154) {
                PSVECScale(&dir, &tmp, lbl_1_rodata_208 * d);
                PSVECAdd(&tmp, &a->vel, &a->vel);
                PSVECScale(&tmp, &tmp, lbl_1_rodata_20C);
                PSVECAdd(&tmp, &b->vel, &b->vel);
            }
        }
    }
    if (vec.data != 0) {
        dd = vec.data;

        OpDelete(dd);
    }
}
#pragma dont_inline reset

#pragma dont_inline off
static SPRNODE **SprRoot(SPRCACHE *m)
{
    return &m->root;
}

static SPRBNODE **SprBRoot(SPRBMAP *m)
{
    return &m->root;
}

/* Key comparator (std::less<int>). */
static u8 SprLess(u8 *self, s32 *a, s32 *b)
{
    u8 *volatile s = self; // MATCH HACK

    return *a < *b;
}
#pragma dont_inline reset

/* vector::size() */
/* Turns every type 1 entity to face the origin. */
void fn_1_5BEC(void)
{
    M781ENT *e;
    M781GVEC *p;
    s32 i;
    M781ENT **it2;
    s32 n;
    M781GVEC *t;
    void *d;
    M781GVEC list;

    t = &list;
    p = t;
    p->unk0 = 0;
    p->count = 0;
    p->data = 0;
    fn_1_1BB3C(1, (M781INTVEC *)&list);
    n = M781_VecCount(&list);
    for (i = 0; i < n; i++) {
        it2 = (M781ENT **)M781_VecAt(&list, i);
        e = *it2;
        e->yaw = atan2(-e->pos.x, -e->pos.z);
    }
    if (list.data != 0) {
        d = list.data;
        OpDelete(d);
    }
}

extern f64 lbl_1_rodata_218;

/* Staggers the entities of the last list (bss_D8): entity i gets start time bss_20[0] + 218 * i in +0xFC. */
void fn_1_5B34(void)
{
    s32 i;
    M781ENT *e;
    M781ENT **it2;
    s32 n;

    n = M781_VecCount(&lbl_1_bss_D8);
    for (i = 0; i < n; i++) {
        it2 = (M781ENT **)M781_VecAt(&lbl_1_bss_D8, i);
        e = *it2;
        e->delay = lbl_1_bss_20[0] + lbl_1_rodata_218 * i;
    }
}

extern f32 lbl_1_rodata_210; /* 220: winner spacing */
extern f32 lbl_1_rodata_1FC; /* 1000 */

/* Delegate call on the entity. */
#define M781_ENT_CALL(e, dg) (((M781Cls *)(e)->smSelf)->*(*(M781PMF *)&(dg)))();

/* Entity state machine switch to state `st`: exit delegate of the current state, enter delegate
 * of the new one. The temporaries are passed in by name: fn_1_55D4 declares them at function
 * level in the target's order. */
#define M781_ENT_SETSTATE(e, st, next, found, it, pv, d, pr2, d2) \
    next = (st); \
    fn_1_618C(&found, &(e)->smMap, &next); \
    it = found; \
    if ((e)->smCur >= 0) { \
        pv = (M781FSMSTATE *)&fn_1_6024(&(e)->smMap, &(e)->smCur)->val; \
        d = pv->exit; \
        M781_ENT_CALL(e, d) \
    } \
    pr2 = (M781FSMPAIR *)&it->pair; \
    d2 = pr2->val.enter; \
    M781_ENT_CALL(e, d2) \
    (e)->smCur = next;

/* Appends *val to the winner list bss_D8. */
#define M781_WINNER_ADD(val, end) \
    end = (s32 *)lbl_1_bss_D8.data + lbl_1_bss_D8.count; \
    VecInsert((M781INTVEC *)&lbl_1_bss_D8, end, 1, (s32 *)(val));

#pragma dont_inline on
/* Round end: survivors (not done entities, in pair mode both members of a pair with a survivor) go to state 3 and into the winner list
   bss_D8; the winners are then lined up in a row (220 apart, centered) with a start delay of 1000 + bss_20[0]. */
#pragma cplusplus on
extern "C" void fn_1_55D4(void)
{
    /* Locals in the target's order. */
    M781ENT *e2;
    M781ENT *ea;
    M781ENT *eb;
    M781ENT *w;
    M781GVEC *lq;
    s32 j;
    s32 k;
    s32 i;
    s32 n;
    s32 cnt;
    M781ENT *ed;
    M781ENT *da;
    M781ENT *db;
    M781ENT **it2;
    M781FSMSTATE *pv;
    M781GVEC list;
    M781DELEGATE d2;
    M781DELEGATE d;
    M781DELEGATE d2a;
    M781DELEGATE da1;
    M781DELEGATE d2b;
    M781DELEGATE db1;
    M781ENT *e;
    M781ENT *a;
    M781ENT *b;
    M781GVEC *lp;
    SPRBNODE *found;
    SPRBNODE *sit;
    s32 next;
    SPRBNODE *foundA;
    SPRBNODE *sitA;
    s32 nextA;
    SPRBNODE *foundB;
    SPRBNODE *sitB;
    s32 nextB;
    void *del;
    s32 nv;
    M781ENT **it;
    M781FSMPAIR *pr2;
    s32 *end;
    M781ENT **t1;
    M781ENT **t2;
    M781ENT **t3;
    M781ENT **t4;
    M781FSMSTATE *pvA;
    M781FSMPAIR *pr2A;
    M781FSMSTATE *pvB;
    M781FSMPAIR *pr2B;
    s32 *endA;
    s32 *endB;
    s32 cntv;
    M781ENT **pp;
    M781ENT **pp2;
    f32 step;
    f32 span;
    f32 x0;

    lp = &list;
    lq = lp;
    lq->unk0 = 0;
    lq->count = 0;
    lq->data = 0;
    fn_1_1BB3C(1, (M781INTVEC *)&list);
    nv = list.count;
    n = nv;
    if (lbl_1_bss_46 != 0) {
        for (i = 0; i < n; i++) {
            it = (M781ENT **)list.data + i;
            it2 = it;
            e = *it2;
            ed = e;
            if (M781_EntDone(ed) == 0) {
                e2 = e;
                M781_ENT_SETSTATE(e2, 3, next, found, sit, pv, d, pr2, d2)
                M781_WINNER_ADD(&e, end)
            }
        }
    } else {
        for (j = 0; j < n; j += 2) {
            t1 = (M781ENT **)list.data + j;
            t2 = t1;
            a = *t2;
            t3 = (M781ENT **)list.data + (j + 1);
            t4 = t3;
            b = *t4;
            da = a;
            if (M781_EntDone(da) != 0) {
                db = b;
                if (M781_EntDone(db) != 0) {
                    continue; /* both members of the pair are out */
                }
            }
            ea = a;
            M781_ENT_SETSTATE(ea, 3, nextA, foundA, sitA, pvA, da1, pr2A, d2a)
            eb = b;
            M781_ENT_SETSTATE(eb, 3, nextB, foundB, sitB, pvB, db1, pr2B, d2b)
            M781_WINNER_ADD(&a, endA)
            M781_WINNER_ADD(&b, endB)
        }
    }
    cntv = lbl_1_bss_D8.count;
    cnt = cntv;
    step = lbl_1_rodata_210;
    span = step * (cnt - 1);
    x0 = -span * lbl_1_rodata_1A8;
    for (k = 0; k < cnt; k++) {
        pp = (M781ENT **)lbl_1_bss_D8.data + k;
        pp2 = pp;
        w = *pp2;
        w->pos.x = x0 + step * k;
        w->pos.y = lbl_1_rodata_154;
        w->pos.z = lbl_1_rodata_200;
        w->delay = lbl_1_rodata_1FC + lbl_1_bss_20[0];
    }
    if (list.data != 0) {
        del = list.data;
        OpDelete(del);
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
/* Same pair (slot >> 1)? Never in the mode where bss_46 is set. */
s32 fn_1_5CA8(M781ENT *a, M781ENT *b)
{
    if (lbl_1_bss_46 != 0) {
        return 0;
    }
    return (a->slot >> 1) == (b->slot >> 1);
}
#pragma dont_inline reset

void *fn_1_5CE4(M781ENT *thisP, s16 del)
{
    if (thisP != 0) {
        ((M781OBJ *)thisP)->vtbl = (void **)lbl_1_data_154;
        if (&thisP->fsm != 0) {
            OpDelete(thisP->fsm);
        }
        if (&thisP->smSelf != 0) {
            if (&thisP->smMap != 0) {
                if (&thisP->smMap != 0) {
                    SPRBNODE **p = SprBRoot(&thisP->smMap);

                    if (*p != 0) {
                        SPRBNODE **q = SprBRoot(&thisP->smMap);

                        fn_1_6298(&thisP->smMap, *q);
                    }
                }
            }
        }
        fn_1_13FA4(&thisP->focusB, -1);
        fn_1_13FA4(&thisP->focusA, -1);
        if (&thisP->mdlB != 0) {
            if (&thisP->mdlB != 0) {
                fn_1_1F274(&thisP->mdlB, -1);
            }
        }
        if (&thisP->mdlA != 0) {
            if (&thisP->mdlA != 0) {
                fn_1_1F274(&thisP->mdlA, -1);
            }
        }
        fn_1_1AFCC((M781OBJ *)thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_5E10(void **thisP, s16 del)
{
    if (thisP != 0) {
        OpDelete(*thisP);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M781SETPAIR *fn_1_5E64(M781SETPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                SPRBNODE **r = &p->set.root;
                SPRBNODE **r1 = r;

                if (*r1 != 0) {
                    SPRBNODE **q = &p->set.root;
                    SPRBNODE **q1 = q;

                    fn_1_6298(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

SPRBMAP *fn_1_5EF8(SPRBMAP *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRBNODE **p = SprBRoot(m);

            if (*p != 0) {
                SPRBNODE **q = SprBRoot(m);

                fn_1_6298(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

void fn_1_5F7C(void *unused, void *ptr, s32 flag)
{
    OpDelete(ptr);
}

void fn_1_5FA4(void *m, void *pair)
{
}

M781VEC *fn_1_5FA8(M781VEC *thisP, s16 del)
{
    if (thisP != 0) {
        void **p1 = &thisP->data;
        void **end = p1;
        void **p2;
        void **end2;

        if (*end != 0) {
            p2 = &thisP->data;
            end2 = p2;
            fn_1_6298((SPRBMAP *)thisP, *end2);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* map[key] for the 0x28 byte value map (inserts a default entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_6024 {
/* map<int, 40-byte value>::operator[] helper: finds the key or inserts a default entry, returns the pair. */
/* the mapped value: plain words, default-constructed without initialisation */
struct __raw40 {
    u32 w[10];
};
struct __val40 : __raw40 {
    __val40() {}
};
typedef pair<s32, __raw40> __pair40;
typedef __tree<__pair40, __map_compare<s32, __pair40> > __map40;
/* the node insert below (fn_1_6744), seen with its C++ parameter types */
extern "C" __map40::node *fn_1_6744(__map40 *self, __node_base *parent, bool left, bool update_front, const __pair40 &value);
extern "C" __pair40 *fn_1_6024(__map40 *self, const s32 &key)
{
    __map40::node *pred = 0;
    __node_base *parent = reinterpret_cast<__node_base *>(&self->tail());
    __node_base *cur = self->root();
    bool left = true;
    bool update_front = true;

    while (cur) {
        parent = cur;
        if (self->comp()(key, static_cast<__map40::node *>(cur)->value)) {
            cur = cur->left;
            left = true;
        } else {
            pred = static_cast<__map40::node *>(parent);
            cur = cur->right;
            left = false;
            update_front = false;
        }
    }
    if (pred == 0 || self->comp()(pred->value, key)) {
        return &fn_1_6744(self, parent, left, update_front, __pair40(key, __val40()))->value;
    }
    return &pred->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_618C {
extern "C" __iterator fn_1_618C(__int_map *self, const s32 &key)
{
    __node_base *p = self->root();
    __node_base *found = reinterpret_cast<__node_base *>(&self->node_root.second());
    while (p) {
        if (!self->comp()(static_cast<__int_map::node *>(p)->value, key)) {
            found = p;
            p = p->left;
        } else {
            p = p->right;
        }
    }
    if (found == reinterpret_cast<__node_base *>(&self->node_root.second())
        || self->comp()(key, static_cast<__int_map::node *>(found)->value)) {
        return self->end();
    }
    return found;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
/* Tree erase (recursive template of the 0x28 byte value map). */
#define SPRB6_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_6298(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_6298(m, (c)->right); \
    } \
    fn_1_6700(m); \
    fn_1_5FA4(m, &(c)->pair); \
    fn_1_5F7C(fn_1_66F8(m), (c), 1);

#define SPRB6_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRBNODE *c = (b)->left; \
        SPRB6_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRBNODE *c = (b)->right; \
        SPRB6_ERASE3(c) \
    } \
    fn_1_6700(m); \
    fn_1_66F8(m); \
    OpDelete(b);

#define SPRB6_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRBNODE *b = (a)->left; \
        SPRB6_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRBNODE *b = (a)->right; \
        SPRB6_ERASE2(b) \
    } \
    fn_1_7414(m); \
    fn_1_7410(&m->root); \
    OpDelete(a);

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_6298 {
struct Element {
    s32 key;
    void *data;
};
struct TreeNode {
    TreeNode *left;
    TreeNode *right;
    u32 parent;
    Element value;
};
struct Tree {
    u32 count;
    TreeNode *root;
};
extern "C" void *fn_1_6700(Tree *self);
extern "C" void *fn_1_66F8(Tree *self);
extern "C" void fn_1_5FA4(void *allocator, Element *element);
extern "C" void fn_1_5F7C(void *allocator, TreeNode *node, u32 count);
extern "C" void *fn_1_7414(Tree *self);
extern "C" void *fn_1_7410(TreeNode **root);
extern "C" void fn_1_6298(Tree *self, TreeNode *node);
inline void destroyElement(void *, Element *element) { element->~Element(); }
inline void deallocateNode(void *, TreeNode *node, u32) { STD_DELETE(node); }
inline void destroy3(Tree *self, TreeNode *node)
{
    if (node->left) {
        fn_1_6298(self, node->left);
    }
    if (node->right) {
        fn_1_6298(self, node->right);
    }
    fn_1_5FA4(fn_1_6700(self), &node->value);
    fn_1_5F7C(fn_1_66F8(self), node, 1);
}
inline void destroy2(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy3(self, node->left);
    }
    if (node->right) {
        destroy3(self, node->right);
    }
    destroyElement(fn_1_6700(self), &node->value);
    deallocateNode(fn_1_66F8(self), node, 1);
}
inline void destroy1(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy2(self, node->left);
    }
    if (node->right) {
        destroy2(self, node->right);
    }
    destroyElement(fn_1_7414(self), &node->value);
    deallocateNode(fn_1_7410(&self->root), node, 1);
}
extern "C" void fn_1_6298(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy1(self, node->left);
    }
    if (node->right) {
        destroy1(self, node->right);
    }
    destroyElement(self, &node->value);
    deallocateNode(&self->root, node, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset

void *fn_1_66F8(void *p)
{
    return (u8 *)p + 4;
}

void fn_1_6700(void *a)
{
}

M781TREE *fn_1_6704(M781TREE *thisP, u8 *flag, u8 *flag2)
{
    void **end;
    void ***head;

    thisP->begin = 0;
    thisP->end = 0;
    thisP->flag = *flag;
    end = &thisP->end;
    head = &thisP->head;
    *head = end;
    return thisP;
}

#pragma dont_inline off
static SPRNODE *SprParentOf(SPRNODE *n)
{
    return (SPRNODE *)(n->parent & ~1);
}

/* Grandparent: the second hop goes through a field pointer. */
static SPRNODE *SprGrand(SPRNODE *n)
{
    u32 *pp = &SprParentOf(n)->parent;

    return (SPRNODE *)(*pp & ~1);
}

/* Red-black insert fixup. */
static u8 SprIsRed(SPRNODE *n)
{
    return (n->parent & 1) != 0;
}

/* Allocates a node under `parent`, links it and rebalances. */
#pragma cplusplus on
namespace std {
namespace __fn_1_6744 {
/* map<int, 40-byte value> node insert (same shape as fn_1_10A8C): allocates a node under `parent`, links it and rebalances. */
extern "C" char lbl_1_data_181[];
extern "C" void fn_1_68F4(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_19B[];
struct __raw40 {
    u32 w[10];
};
typedef pair<s32, __raw40> __pair40;
typedef __tree<__pair40, __map_compare<s32, __pair40>, lbl_1_data_181> __map40;
extern "C" __map40::node *fn_1_6744(__map40 *self, __map40::node *parent, bool left, bool first, const __pair40 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_19B);
    }
    __map40::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_68F4(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_68F4 {
extern "C" void fn_1_6DFC(__node_base *p, __node_base *&root);
extern "C" void fn_1_6D34(__node_base *p, __node_base *&root);
extern "C" void fn_1_68F4(__node_base *p, __node_base *root)
{
    p->set_color(red);
    while (p != root && p->parent->color() == red) {
        if (p->parent == p->parent->parent->left) {
            __node_base *uncle = p->parent->parent->right;
            if (uncle && uncle->color() == red) {
                p->parent->set_color(black);
                uncle->set_color(black);
                p = p->parent->parent;
                p->set_color(red);
            } else {
                if (p == p->parent->right) {
                    p = p->parent;
                    fn_1_6DFC(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_6D34(p->parent->parent, root);
            }
        } else {
            __node_base *uncle = p->parent->parent->left;
            if (uncle && uncle->color() == red) {
                p->parent->set_color(black);
                uncle->set_color(black);
                p = p->parent->parent;
                p->set_color(red);
            } else {
                if (p == p->parent->left) {
                    p = p->parent;
                    fn_1_6D34(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_6DFC(p->parent->parent, root);
            }
        }
    }
    root->set_color(black);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


#pragma dont_inline on
#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))
/* Right rotation: the left child moves up. */
void fn_1_6D34(SPRNODE *x, SPRNODE **root)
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
#pragma dont_inline reset


#pragma dont_inline on
/* Left rotation: the right child moves up. */
void fn_1_6DFC(SPRNODE *x, SPRNODE **root)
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
#pragma dont_inline reset


#define M781_VEC_MAX 0x3FFFFFFF

static u32 VecAllocMax(void)
{
    return M781_VEC_MAX;
}

static u32 VecMaxSize2(M781INTVEC *vec)
{
    return VecAllocMax();
}

static u32 VecMaxSize(M781INTVEC *vec)
{
    return VecMaxSize2(vec);
}

static u32 VecCapacity(M781INTVEC *vec)
{
    return vec->unk0;
}

static s32 *VecEnd(M781INTVEC *vec)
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

static void VecFill(s32 *dst, s32 n, s32 *val)
{
    while (n != 0) {
        *dst = *val;
        dst++;
        n--;
    }
}

void fn_1_6EC4(void)
{
    M781GVEC *a = &lbl_1_bss_D8;
    M781GVEC *b = a;
    M781GVEC *c;

    b->unk0 = 0;
    b->count = 0;
    b->data = 0;
    c = a;
    fn_1_10DD4(c, fn_1_6F38, (void **)lbl_1_bss_CC);
}

M781INTVEC *fn_1_6F38(M781INTVEC *thisP, s16 del)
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

M781INTVEC *fn_1_6FCC(M781INTVEC *thisP, s16 del)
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

/* std::vector<int>::insert(pos, n, value): +0 capacity, +4 size, +8 buffer. Errors print to stderr and abort. */
void VecInsert(M781INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val)
{
    u32 cap;
    s32 *vl;
    s32 *old;
    s32 *end;
    s32 *src;
    s32 *src2;
    u32 max;
    s32 idx;
    s32 *dst;
    s32 *fill;
    s32 *d;
    s32 *d2;
    u32 k;
    volatile u32 elemsAfter;
    volatile u32 newCount;
    s32 **volatile apd;
    M781INTVEC *volatile av;
    s32 *volatile ap2;
    s32 *volatile ap;
    volatile u32 kk;
    s32 *volatile nd;
    s32 *volatile oldEnd;
    s32 *volatile nd2;
    s32 *volatile bs;
    s32 *volatile bd;

    if (n == 0) {
        return;
    }
    {
        M781INTVEC *volatile vt = vec;
        volatile u32 m1 = 0x3FFFFFFF;
        volatile u32 m2 = m1;
        volatile u32 m3 = m2;

        max = m3;
    }
    if (n > max || (u32)vec->count > max - n) {
        fprintf(&__files[2], (char *)lbl_1_data_164);
        fn_800F6464();
    }
    {
        M781INTVEC *volatile cv = vec;
        volatile u32 vcap = cv->unk0;

        if (vec->count + n <= vcap) {
            {
                s32 **volatile epd = &vec->data;
                s32 *volatile ev = *epd + vec->count;

                end = ev;
            }
            elemsAfter = end - pos;
            vl = val;
            if (end - (elemsAfter - n) <= vl && vl < end) {
                vl += n;
            }
            if (elemsAfter != 0) {
                bd = end + n;
                bs = end;
                while (bs > pos) {
                    *--bd = *--bs;
                }
            }
            k = n;
            dst = pos;
            while (k != 0) {
                *dst = *vl;
                dst++;
                k--;
            }
            vec->count += n;
            return;
        }
    }
    {
        s32 **volatile bpd = &vec->data;
        s32 *volatile bv = *bpd;

        idx = pos - bv;
    }
    {
        s32 **volatile opd = &vec->data;

        old = *opd;
    }
    newCount = vec->count + n;
    {
        M781INTVEC *volatile ca = vec;
        M781INTVEC *volatile cb;
        volatile u32 ct;

        if ((u32)ca->unk0 != 0) {
            cb = vec;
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
    apd = &vec->data;
    {
        M781INTVEC *volatile av0 = vec;

        av = av0;
    }
    ap = OpNew(cap * 4);
    if (ap == 0) {
        fprintf(&__files[2], (char *)lbl_1_data_181);
        fn_800F6464();
    }
    ap2 = ap;
    *apd = ap2;
    kk = n;
    {
        s32 **volatile fpd = &vec->data;

        fill = *fpd + idx;
    }
    while (kk != 0) {
        *fill = *val;
        fill++;
        kk--;
    }
    if (old != 0) {
        {
            s32 **volatile pd = &vec->data;

            nd = *pd;
        }
        d = nd;
        for (src = old; src < old + idx;) {
            *d = *src;
            src++;
            d++;
        }
        {
            s32 **volatile pd2 = &vec->data;

            nd2 = *pd2 + idx + n;
        }
        oldEnd = old + vec->count;
        d2 = nd2;
        for (src2 = old + idx; src2 < oldEnd;) {
            *d2 = *src2;
            src2++;
            d2++;
        }
        OpDelete(old);
    }
    vec->count = newCount;
    {
        M781INTVEC *volatile cp = vec;

        cp->unk0 = cap;
    }
}


void fn_1_7410(void *a)
{
}

void fn_1_7414(void *a)
{
}

M781SETPAIR *fn_1_7BB4(M781SETPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                SPRBNODE **r = &p->set.root;
                SPRBNODE **r1 = r;

                if (*r1 != 0) {
                    SPRBNODE **q = &p->set.root;
                    SPRBNODE **q1 = q;

                    fn_1_9D48(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

SPRBMAP *fn_1_7C48(SPRBMAP *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRBNODE **p = SprBRoot(m);

            if (*p != 0) {
                SPRBNODE **q = SprBRoot(m);

                fn_1_9D48(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* map[id] = {name, update, enter, exit}. */
static void M781Fsm_AddState(M781FSM *thisP, s32 id, char *nm, M781DELEGATE dUpd, M781DELEGATE dEnter, M781DELEGATE dExit)
{
    s32 key = id;
    M781FSMSTATE st = {0};
    M781FSMSTATE *pv;
    M781FSMSTATE *dst;

    st.name = nm;
    st.update = dUpd;
    st.enter = dEnter;
    st.exit = dExit;
    pv = (M781FSMSTATE *)&fn_1_9AD4(&thisP->map, &key)->val;
    dst = pv;
    dst->name = st.name;
    dst->update = st.update;
    dst->enter = st.enter;
    dst->exit = st.exit;
}

#pragma cplusplus on
/* map[key] of the state machine's own state table (see M781EntMap_At). */
static inline M781FSMSTATE *M781FsmMap_At(SPRBMAP *m, s32 *key)
{
    return (M781FSMSTATE *)&fn_1_9AD4(m, key)->val;
}

static void M781Fsm_Switch(M781FSM *self, s32 id)
{
    s32 next;
    M781SMIT it;
    M781SMIT found;

    next = id;
    fn_1_9C3C(&found.node, &self->map, &next);
    it = found;
    if (self->cur >= 0) {
        M781DELEGATE d;

        d = M781FsmMap_At(&self->map, &self->cur)->exit;
        (((M781Cls *)self->self)->*(*(M781PMF *)&d))();
    }
    {
        M781DELEGATE d2;

        d2 = M781SmIt_Deref(&it)->val.enter;
        (((M781Cls *)self->self)->*(*(M781PMF *)&d2))();
    }
    self->cur = next;
}
#pragma cplusplus reset

/* Entity state machine constructor: registers the four states (initial, yabai, kaihi, totsugeki),
 * enters state 0, picks the circling direction at random. */
#pragma cplusplus on
extern "C" M781FSM *fn_1_7418(M781FSM *self, M781ENT *ent)
{
    u8 flagB;
    u8 flagA;
    void **p;
    SPRBMAP *mp;

    self->ent = ent;
    p = &self->self;
    p[0] = self;
    ((s32 *)p)[1] = -1;
    mp = (SPRBMAP *)(p + 2);
    fn_1_A1B4((M781TREE *)mp, &flagA, &flagB);
    self->enabled = fn_1_21C24((s32 *)ent->player);
    self->speed = (self->enabled + 1) / 4.0;
    self->rest = 1.0 - self->enabled / 4.0;
    M781Fsm_AddState(self, 0, (char *)lbl_1_data_248, *(M781DELEGATE *)lbl_1_data_1B8, *(M781DELEGATE *)lbl_1_data_1C4, *(M781DELEGATE *)lbl_1_data_1D0);
    M781Fsm_AddState(self, 1, (char *)lbl_1_data_250, *(M781DELEGATE *)lbl_1_data_1DC, *(M781DELEGATE *)lbl_1_data_1E8, *(M781DELEGATE *)lbl_1_data_1F4);
    M781Fsm_AddState(self, 2, (char *)lbl_1_data_256, *(M781DELEGATE *)lbl_1_data_200, *(M781DELEGATE *)lbl_1_data_20C, *(M781DELEGATE *)lbl_1_data_218);
    M781Fsm_AddState(self, 3, (char *)lbl_1_data_25C, *(M781DELEGATE *)lbl_1_data_224, *(M781DELEGATE *)lbl_1_data_230, *(M781DELEGATE *)lbl_1_data_23C);
    M781Fsm_Switch(self, 0);
    *(bool *)&self->dir = fn_1_23048() > 0.5; /* C++ bool member: stored without a mask */
    return self;
}
#pragma cplusplus reset

/* Distance helper. */
static inline f32 M781_Abs(f32 x)
{
    return fabsf(x);
}

static inline void M781_VecScale(Vec *v, f32 s)
{
    PSVECScale(v, v, s);
}

/* Is `other` a valid target: not done, not the owner or its partner, at least as far out as the owner and within 100 of the owner's tangent line? */
#pragma cplusplus on
extern "C" bool fn_1_7CCC(M781FSM *self, M781ENT *other)
{
    Vec dir;
    Vec o;
    f32 len;
    f32 olen;

    if ((u8)other->done != 0) {
        return 0;
    }
    if (other == self->ent) {
        return 0;
    }
    if ((u8)fn_1_5CA8(other, self->ent) != 0) {
        return 0;
    }
    dir.x = -self->ent->pos.z;
    dir.z = self->ent->pos.x;
    dir.y = lbl_1_rodata_268;
    len = M781_VecLen(&dir);
    if (lbl_1_rodata_268 == len) {
        return 0;
    }
    M781_VecScale(&dir, 1.0f / len);
    o = other->pos;
    o.y = lbl_1_rodata_268;
    olen = M781_VecLen(&o);
    if (olen < len) {
        return 0;
    }
    return M781_Abs(M781_VecDot(&dir, &other->pos)) < lbl_1_rodata_270;
}
#pragma cplusplus reset

/* First entity for which fn_1_7CCC holds, or null (also null while the state machine is disabled). */
M781ENT *fn_1_7ED0(M781FSM *thisP)
{
    s32 i;

    if (thisP->enabled == 0) {
        return 0;
    }
    for (i = 0; i < lbl_1_bss_C8; i++) {
        M781ENT *e = ((M781ENT **)lbl_1_bss_C4)[i];

        if (fn_1_7CCC(thisP, e) != 0) {
            return e;
        }
    }
    return 0;
}

/* Nearest entity that is not finished and not the owner of the state machine. */
M781ENT *fn_1_8154(M781FSM *f)
{
    M781ENT *best = 0;
    f32 minD = lbl_1_rodata_268;
    s32 i;

    for (i = 0; i < lbl_1_bss_C8; i++) {
        M781ENT *e = ((M781ENT **)lbl_1_bss_C4)[i];

        if ((u8)e->done == 0 && e != f->ent) {
            Vec *fp = &f->ent->pos;
            f32 t1 = PSVECSquareDistance(fp, &e->pos);
            f32 t2 = t1;
            f32 d = t2;

            if (best == 0 || minD > d) {
                best = e;
                minD = d;
            }
        }
    }
    return best;
}

/* Runs the update delegate of the current state. */
#pragma cplusplus on
extern "C" void fn_1_8260(M781FSM *self)
{
    if (self->cur >= 0) {
        SPRBVAL *pv = &fn_1_9AD4(&self->map, &self->cur)->val;
        M781DELEGATE d = *(M781DELEGATE *)&pv->w[1];

        (((M781Cls *)self->self)->*(*(M781PMF *)&d))();
    }
}
#pragma cplusplus reset

#define M781_FSM_SWITCH(thisP, id) M781Fsm_Switch((thisP), (id));

/* Distance of the owner entity from the arena center. */
static inline f32 M781_FsmDist(M781FSM *f)
{
    return (f32)M781_VecLen(&f->ent->pos); // MATCH HACK
}

/* Switches to state 1 when the entity is further than 600 from the center. */
#pragma cplusplus on
extern "C" bool fn_1_82D4(M781FSM *self)
{
    if (self->enabled == 0) {
        return 0;
    }
    if (M781_FsmDist(self) > lbl_1_rodata_274) {
        M781_FSM_SWITCH(self, 1)
        return 1;
    }
    return 0;
}
#pragma cplusplus reset

s32 fn_1_8430(void)
{
    return 0;
}

/* Picks a target entity and switches to state 3 when there is one. */
#pragma cplusplus on
extern "C" bool fn_1_8438(M781FSM *self)
{
    self->target = fn_1_7ED0(self);
    if (self->target != 0) {
        M781_FSM_SWITCH(self, 3)
        return 1;
    }
    return 0;
}
#pragma cplusplus reset

void fn_1_8768(void)
{
}

static inline void M781_VecSubTo(Vec *a, Vec *b, Vec *dst)
{
    PSVECSubtract(a, b, dst);
}

/* Idle state update: leaves for state 1 when far out, for state 3 when a target exists, otherwise
 * heads for the center and circles it. */
void fn_1_876C(M781FSM *thisP)
{
    Vec v;

    if (fn_1_82D4(thisP)) {
        return;
    }
    if (fn_1_8438(thisP)) {
        return;
    }
    M781_VecScaleTo(&thisP->ent->pos, &v, -1.0f);
    PSVECNormalize(&v, &v);
    if (thisP->enabled >= 2) {
        thisP->ent->vx = v.x;
        thisP->ent->vz = v.z;
        if (M781_FsmDist(thisP) > lbl_1_rodata_27C) {
            if (thisP->dir != 0) {
                thisP->ent->vx += -v.z;
                thisP->ent->vz += v.x;
            } else {
                thisP->ent->vx += v.z;
                thisP->ent->vz += -v.x;
            }
        }
    } else {
        if (M781_FsmDist(thisP) > lbl_1_rodata_274) {
            thisP->ent->vx = v.x;
            thisP->ent->vz = v.z;
            if (thisP->dir != 0) {
                thisP->ent->vx += -v.z;
                thisP->ent->vz += v.x;
            } else {
                thisP->ent->vx += v.z;
                thisP->ent->vz += -v.x;
            }
        }
    }
}

void fn_1_8D94(void)
{
}

void fn_1_8D98(void)
{
}

/* State update: inside 500 of the center switch to state 0; otherwise run along the tangent (direction by `dir`) once outside 710. */
void fn_1_8D9C(M781FSM *thisP)
{
    Vec v;

    if (M781_FsmDist(thisP) < lbl_1_rodata_280) {
        M781_FSM_SWITCH(thisP, 0)
    }
    M781_VecScaleTo(&thisP->ent->pos, &v, -1.0f);
    PSVECNormalize(&v, &v);
    thisP->ent->vx = v.x;
    thisP->ent->vz = v.z;
    if (M781_FsmDist(thisP) > lbl_1_rodata_284) {
        if (thisP->dir != 0) {
            thisP->ent->vx += -v.z;
            thisP->ent->vz += v.x;
        } else {
            thisP->ent->vx += v.z;
            thisP->ent->vz += -v.x;
        }
    }
}

void fn_1_8FD4(void)
{
}

void fn_1_8FD8(void)
{
}

void fn_1_8FDC(void)
{
}

void fn_1_8FE0(void)
{
}

/* Picks the next time stamp: sequence time + speed * random(2..5). */
void fn_1_8FE4(M781FSM *thisP)
{
    thisP->timer = lbl_1_bss_20[0] + thisP->speed * fn_1_230A8(lbl_1_rodata_288, lbl_1_rodata_28C);
}

/* State update: leave for state 1 when too far out. */
void fn_1_9044(M781FSM *thisP)
{
    Vec d;

    if (fn_1_82D4(thisP)) {
        return;
    }
    M781_VecSubTo(&thisP->target->pos, &thisP->ent->pos, &d);
    thisP->ent->vx = d.x;
    thisP->ent->vz = d.z;
    if (fn_1_7CCC(thisP, thisP->target)) {
        thisP->timer += lbl_1_rodata_290;
    }
    if (lbl_1_bss_20[0] > thisP->timer) {
        M781_FSM_SWITCH(thisP, 0)
    }
}

void fn_1_9498(void)
{
}

/* Adds `v * s` to the accumulator vector at +4 (v is scaled in place). */
void fn_1_949C(M781ACC *thisP, Vec *v, f32 s)
{
    PSVECScale(v, v, s);
    PSVECAdd(v, &thisP->v, &thisP->v);
}

#pragma dont_inline off
#pragma cplusplus on
/* Entity AI tick: creates the state machine object on first use, otherwise runs the delegate registered for the current state; then clamps the (x, z) velocity to unit length. */
extern "C" void fn_1_94F4(M781ENT *e)
{
    f32 vx;
    f32 vz;
    f32 len2;
    SPRBVAL *pv;
    M781FSM *fsm = e->fsm;

    if (fsm == 0) {
        M781FSM *n = (M781FSM *)OpNew(sizeof(M781FSM));
        M781FSM *n2;

        if (n != 0) {
            n = fn_1_7418(n, e);
        }
        n2 = n;
        if (e->fsm != n2) {
            M781FSM *old = e->fsm;

            if (old != 0) {
                if (&old->self != 0) {
                    if (&old->map != 0) {
                        if (&old->map != 0) {
                            SPRBNODE **p1 = &old->map.root;
                            SPRBNODE **r1 = p1;

                            if (*r1 != 0) {
                                SPRBNODE **p2 = &old->map.root;
                                SPRBNODE **r2 = p2;

                                fn_1_9D48(&old->map, *r2);
                            }
                        }
                    }
                }
                OpDelete(old);
            }
            e->fsm = n2;
        }
    } else {
        M781FSM *s = e->fsm;
        M781FSM *s2 = s;

        if (s2->cur >= 0) {
            pv = &fn_1_9AD4(&s2->map, &s2->cur)->val;
            M781DELEGATE d = *(M781DELEGATE *)&pv->w[1];

            (((M781Cls *)s2->self)->*(*(M781PMF *)&d))();
        }
    }
    vx = e->vx;
    vz = e->vz;
    len2 = vx * vx + vz * vz;
    if (len2 > lbl_1_rodata_26C) {
        len2 = lbl_1_rodata_26C / sqrtf(len2); /* len2 reused as the scale */
        vx *= len2;
        vz *= len2;
        e->vx = vx;
        e->vz = vz;
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

static inline f32 M781_Sq(f32 x)
{
    return x * x;
}

/* Is t inside the unit interval? */
static inline s32 M781_InUnit(f32 t)
{
    s32 hit = 0;

    if (t >= lbl_1_rodata_268 && t <= lbl_1_rodata_26C) {
        hit = 1;
    }
    return hit;
}

/* Time of first contact of two moving spheres (start, end, radius each) over one step: *out = t, returns 1 when 0 <= t <= 1. */
s32 fn_1_9764(f32 *out, Vec *p0, Vec *p1, f32 r0, Vec *q0, Vec *q1, f32 r1)
{
    Vec dp;
    Vec dq;
    Vec w;
    Vec rel;
    f32 disc;
    f32 a;
    f32 b;
    u8 degenerate;

    PSVECSubtract(p1, p0, &dp);
    PSVECSubtract(q1, q0, &dq);
    PSVECSubtract(&dp, &dq, &rel);
    a = M781_VecDot(&rel, &rel);
    degenerate = 0;
    if (a < lbl_1_rodata_2A0 && a > lbl_1_rodata_2A4) {
        degenerate = 1;
    }
    if (degenerate != 0) {
        return 0;
    }
    PSVECSubtract(p0, q0, &w);
    b = M781_VecDot(&w, &rel);
    disc = M781_Sq(b) - a * (M781_VecDot(&w, &w) - M781_Sq(r0 + r1));
    *out = (-b - sqrtf(disc)) / a;
    return M781_InUnit(*out);
}

M781VEC *fn_1_9A58(M781VEC *thisP, s16 del)
{
    if (thisP != 0) {
        void **p1 = &thisP->data;
        void **end = p1;
        void **p2;
        void **end2;

        if (*end != 0) {
            p2 = &thisP->data;
            end2 = p2;
            fn_1_9D48((SPRBMAP *)thisP, (SPRBNODE *)*end2);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* map[key] for the 0x28 byte value map (inserts a default entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_9AD4 {
/* map<int, 40-byte value>::operator[] helper: finds the key or inserts a default entry, returns the pair. */
/* the mapped value: plain words, default-constructed without initialisation */
struct __raw40 {
    u32 w[10];
};
struct __val40 : __raw40 {
    __val40() {}
};
typedef pair<s32, __raw40> __pair40;
typedef __tree<__pair40, __map_compare<s32, __pair40> > __map40;
/* the node insert below (fn_1_A1F4), seen with its C++ parameter types */
extern "C" __map40::node *fn_1_A1F4(__map40 *self, __node_base *parent, bool left, bool update_front, const __pair40 &value);
extern "C" __pair40 *fn_1_9AD4(__map40 *self, const s32 &key)
{
    __map40::node *pred = 0;
    __node_base *parent = reinterpret_cast<__node_base *>(&self->tail());
    __node_base *cur = self->root();
    bool left = true;
    bool update_front = true;

    while (cur) {
        parent = cur;
        if (self->comp()(key, static_cast<__map40::node *>(cur)->value)) {
            cur = cur->left;
            left = true;
        } else {
            pred = static_cast<__map40::node *>(parent);
            cur = cur->right;
            left = false;
            update_front = false;
        }
    }
    if (pred == 0 || self->comp()(pred->value, key)) {
        return &fn_1_A1F4(self, parent, left, update_front, __pair40(key, __val40()))->value;
    }
    return &pred->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


#pragma dont_inline off
/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_9C3C {
extern "C" __iterator fn_1_9C3C(__int_map *self, const s32 &key)
{
    __node_base *p = self->root();
    __node_base *found = reinterpret_cast<__node_base *>(&self->node_root.second());
    while (p) {
        if (!self->comp()(static_cast<__int_map::node *>(p)->value, key)) {
            found = p;
            p = p->left;
        } else {
            p = p->right;
        }
    }
    if (found == reinterpret_cast<__node_base *>(&self->node_root.second())
        || self->comp()(key, static_cast<__int_map::node *>(found)->value)) {
        return self->end();
    }
    return found;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


#pragma dont_inline on
/* Child deleters of the tree erase. */
#define SPRB_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_9D48(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_9D48(m, (c)->right); \
    } \
    fn_1_A1B0(m); \
    fn_1_A3D4(m, &(c)->pair); \
    fn_1_A3AC(fn_1_A1A8(m), (c), 1);

#define SPRB_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRBNODE *c = (b)->left; \
        SPRB_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRBNODE *c = (b)->right; \
        SPRB_ERASE3(c) \
    } \
    fn_1_A1B0(m); \
    fn_1_A1A8(m); \
    OpDelete(b);

#define SPRB_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRBNODE *b = (a)->left; \
        SPRB_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRBNODE *b = (a)->right; \
        SPRB_ERASE2(b) \
    } \
    fn_1_A3A8(m); \
    fn_1_A3A4(&m->root); \
    OpDelete(a);

/* Frees a subtree (post order). The caller checks for null. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_9D48 {
struct Element {
    s32 key;
    void *data;
};
struct TreeNode {
    TreeNode *left;
    TreeNode *right;
    u32 parent;
    Element value;
};
struct Tree {
    u32 count;
    TreeNode *root;
};
extern "C" void *fn_1_A1B0(Tree *self);
extern "C" void *fn_1_A1A8(Tree *self);
extern "C" void fn_1_A3D4(void *allocator, Element *element);
extern "C" void fn_1_A3AC(void *allocator, TreeNode *node, u32 count);
extern "C" void *fn_1_A3A8(Tree *self);
extern "C" void *fn_1_A3A4(TreeNode **root);
extern "C" void fn_1_9D48(Tree *self, TreeNode *node);
inline void destroyElement(void *, Element *element) { element->~Element(); }
inline void deallocateNode(void *, TreeNode *node, u32) { STD_DELETE(node); }
inline void destroy3(Tree *self, TreeNode *node)
{
    if (node->left) {
        fn_1_9D48(self, node->left);
    }
    if (node->right) {
        fn_1_9D48(self, node->right);
    }
    fn_1_A3D4(fn_1_A1B0(self), &node->value);
    fn_1_A3AC(fn_1_A1A8(self), node, 1);
}
inline void destroy2(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy3(self, node->left);
    }
    if (node->right) {
        destroy3(self, node->right);
    }
    destroyElement(fn_1_A1B0(self), &node->value);
    deallocateNode(fn_1_A1A8(self), node, 1);
}
inline void destroy1(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy2(self, node->left);
    }
    if (node->right) {
        destroy2(self, node->right);
    }
    destroyElement(fn_1_A3A8(self), &node->value);
    deallocateNode(fn_1_A3A4(&self->root), node, 1);
}
extern "C" void fn_1_9D48(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy1(self, node->left);
    }
    if (node->right) {
        destroy1(self, node->right);
    }
    destroyElement(self, &node->value);
    deallocateNode(&self->root, node, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset


void *fn_1_A1A8(void *p)
{
    return (u8 *)p + 4;
}

void fn_1_A1B0(void *a)
{
}

M781TREE *fn_1_A1B4(M781TREE *thisP, u8 *flag, u8 *flag2)
{
    void **end;
    void ***head;

    thisP->begin = 0;
    thisP->end = 0;
    thisP->flag = *flag;
    end = &thisP->end;
    head = &thisP->head;
    *head = end;
    return thisP;
}

/* Allocates a node under `parent`, links it and rebalances. */
#pragma cplusplus on
namespace std {
namespace __fn_1_A1F4 {
/* map<int, 40-byte value> node insert (same shape as fn_1_10A8C): allocates a node under `parent`, links it and rebalances. */
extern "C" char lbl_1_data_281[];
extern "C" void fn_1_68F4(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_266[];
struct __raw40 {
    u32 w[10];
};
typedef pair<s32, __raw40> __pair40;
typedef __tree<__pair40, __map_compare<s32, __pair40>, lbl_1_data_281> __map40;
extern "C" __map40::node *fn_1_A1F4(__map40 *self, __map40::node *parent, bool left, bool first, const __pair40 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_266);
    }
    __map40::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_68F4(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


void fn_1_A3A4(void *a)
{
}

void fn_1_A3A8(void *a)
{
}

void fn_1_A3AC(void *unused, void *ptr, s32 flag)
{
    OpDelete(ptr);
}

void fn_1_A3D4(void *m, void *pair)
{
}

/* map[id] = {name, update, enter, exit} on the spark object's state map. */
static void M781SmObj_AddState(M781SMOBJ *thisP, s32 id, char *nm, M781DELEGATE dUpd, M781DELEGATE dEnter, M781DELEGATE dExit)
{
    s32 key = id;
    M781FSMSTATE st = {0};
    M781FSMSTATE *pv;
    M781FSMSTATE *dst;

    st.name = nm;
    st.update = dUpd;
    st.enter = dEnter;
    st.exit = dExit;
    pv = (M781FSMSTATE *)&fn_1_B8AC(&thisP->map, &key)->val;
    dst = pv;
    dst->name = st.name;
    dst->update = st.update;
    dst->enter = st.enter;
    dst->exit = st.exit;
}

/* M781SMOBJ constructor (this, mtx model, pos model): base object, three tweens, the 3 states (data_30C/311/316) and zeroed position. */
M781SMOBJ *fn_1_A3D8(M781SMOBJ *thisP, M781MODEL *mdlMtx, M781MODEL *mdlPos)
{
    u8 flagB;
    u8 flagA;
    void **p;
    M781TWEEN tmp;
    s32 tmpTimer;
    SPRBMAP *mp;

    fn_1_1AEF0(&thisP->base, 0);
    *(void **)&thisP->base.vtbl = lbl_1_data_31C;
    thisP->mdlMtx = mdlMtx;
    thisP->mdlPos = mdlPos;
    thisP->timer = 0;
    fn_1_2AE0(&thisP->twDir, lbl_1_rodata_2D0, 0);
    fn_1_2AE0(&thisP->twRise, lbl_1_rodata_2D0, 0);
    fn_1_2AE0(&thisP->twAlt, lbl_1_rodata_2D0, 0);
    p = &thisP->self;
    p[0] = thisP;
    ((s32 *)p)[1] = -1;
    mp = (SPRBMAP *)(p + 2);
    fn_1_BF8C((M781TREE *)mp, &flagA, &flagB);
    tmpTimer = SecToFrames(1);
    thisP->timer = tmpTimer;
    thisP->dir0.x = lbl_1_rodata_2D0;
    thisP->dir0.y = lbl_1_rodata_2D4;
    thisP->dir0.z = lbl_1_rodata_2D0;
    thisP->dir1.x = lbl_1_rodata_2D0;
    thisP->dir1.y = lbl_1_rodata_2D4;
    thisP->dir1.z = lbl_1_rodata_2D0;
    thisP->quat.x = lbl_1_rodata_2D0;
    thisP->quat.y = lbl_1_rodata_2D0;
    thisP->quat.z = lbl_1_rodata_2D0;
    thisP->quat.w = lbl_1_rodata_2D4;
    fn_1_2AE0(&tmp, lbl_1_rodata_2D0, 0);
    thisP->twDir.limit = tmp.limit;
    thisP->twDir.count = tmp.count;
    thisP->twDir.cur = tmp.cur;
    thisP->twDir.from = tmp.from;
    thisP->twDir.to = tmp.to;
    M781SmObj_AddState(thisP, 0, (char *)lbl_1_data_30C, *(M781DELEGATE *)lbl_1_data_2A0, *(M781DELEGATE *)lbl_1_data_2AC, *(M781DELEGATE *)lbl_1_data_2B8);
    M781SmObj_AddState(thisP, 1, (char *)lbl_1_data_311, *(M781DELEGATE *)lbl_1_data_2C4, *(M781DELEGATE *)lbl_1_data_2D0, *(M781DELEGATE *)lbl_1_data_2DC);
    M781SmObj_AddState(thisP, 2, (char *)lbl_1_data_316, *(M781DELEGATE *)lbl_1_data_2E8, *(M781DELEGATE *)lbl_1_data_2F4, *(M781DELEGATE *)lbl_1_data_300);
    thisP->pos.x = lbl_1_rodata_2D0;
    thisP->pos.y = lbl_1_rodata_2D0;
    thisP->pos.z = lbl_1_rodata_2D0;
    return thisP;
}

#pragma dont_inline on
/* Key comparator on values (the std::less<int> call of the lower_bound style find). */
static u8 SprLessV(u8 *self, s32 a, s32 b)
{
    u8 *volatile s = self;

    return a < b;
}

#pragma dont_inline off
/* lower_bound-style find on the 0x38 byte node map: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_BA14 {
extern "C" __iterator fn_1_BA14(__int_map *self, const s32 &key)
{
    __node_base *p = self->root();
    __node_base *found = reinterpret_cast<__node_base *>(&self->node_root.second());
    while (p) {
        if (!self->comp()(static_cast<__int_map::node *>(p)->value, key)) {
            found = p;
            p = p->left;
        } else {
            p = p->right;
        }
    }
    if (found == reinterpret_cast<__node_base *>(&self->node_root.second())
        || self->comp()(key, static_cast<__int_map::node *>(found)->value)) {
        return self->end();
    }
    return found;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* Map value dtor: frees the set at +8. */
M781EVPAIR *fn_1_AA38(M781EVPAIR *thisP, s16 del)
{
    if (thisP != 0) {
        if (&thisP->set != 0) {
            if (&thisP->set != 0) {
                SPRBNODE **r = &thisP->set.root;
                SPRBNODE **r1 = r;

                if (*r1 != 0) {
                    SPRBNODE **q = &thisP->set.root;
                    SPRBNODE **q1 = q;

                    fn_1_BB20(&thisP->set, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Map dtor. */
SPRBMAP *fn_1_AACC(SPRBMAP *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRBNODE **p1 = &m->root;
            SPRBNODE **p = p1;

            if (*p != 0) {
                SPRBNODE **q1 = &m->root;
                SPRBNODE **q = q1;

                fn_1_BB20(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* State machine object dtor (vtbl data_31C): frees the state map, then the base object. */
M781SMOBJ *fn_1_AB50(M781SMOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (void **)lbl_1_data_31C;
        if (&thisP->self != 0) {
            if (&thisP->map != 0) {
                if (&thisP->map != 0) {
                    SPRBNODE **p1 = &thisP->map.root;
                    SPRBNODE **p = p1;

                    if (*p != 0) {
                        SPRBNODE **q1 = &thisP->map.root;
                        SPRBNODE **q = q1;

                        fn_1_BB20(&thisP->map, *q);
                    }
                }
            }
        }
        fn_1_1AFCC(&thisP->base, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* State machine: switches to state 0 (runs the exit delegate of the current state, then the enter delegate of the new one). */
#pragma cplusplus on
extern "C" void fn_1_AC08(M781SMOBJ *self)
{
    M781DELEGATE d2;
    M781DELEGATE d;
    SPRBNODE *found;
    SPRBNODE *volatile it;
    s32 next = 0;

    fn_1_BA14(&found, &self->map, &next);
    it = found;
    if (self->cur >= 0) {
        SPRBVAL *pv = &fn_1_B8AC(&self->map, &self->cur)->val;

        d = *(M781DELEGATE *)&pv->w[7];
        (((M781Cls *)self->self)->*(*(M781PMF *)&d))();
    }
    {
        SPRBPAIR *pr2 = &it->pair;

        d2 = *(M781DELEGATE *)&pr2->val.w[4];
        (((M781Cls *)self->self)->*(*(M781PMF *)&d2))();
    }
    self->cur = next;
}
#pragma cplusplus reset

/* State machine: switches to state 1 (runs the exit delegate of the current state, then the enter delegate of the new one). */
#pragma cplusplus on
extern "C" void fn_1_ACDC(M781SMOBJ *self)
{
    M781DELEGATE d2;
    M781DELEGATE d;
    SPRBNODE *found;
    SPRBNODE *volatile it;
    s32 next = 1;

    fn_1_BA14(&found, &self->map, &next);
    it = found;
    if (self->cur >= 0) {
        SPRBVAL *pv = &fn_1_B8AC(&self->map, &self->cur)->val;

        d = *(M781DELEGATE *)&pv->w[7];
        (((M781Cls *)self->self)->*(*(M781PMF *)&d))();
    }
    {
        SPRBPAIR *pr2 = &it->pair;

        d2 = *(M781DELEGATE *)&pr2->val.w[4];
        (((M781Cls *)self->self)->*(*(M781PMF *)&d2))();
    }
    self->cur = next;
}
#pragma cplusplus reset

/* State machine: switches to state 2 (runs the exit delegate of the current state, then the enter delegate of the new one). */
#pragma cplusplus on
extern "C" void fn_1_ADB0(M781SMOBJ *self)
{
    M781DELEGATE d2;
    M781DELEGATE d;
    SPRBNODE *found;
    SPRBNODE *volatile it;
    s32 next = 2;

    fn_1_BA14(&found, &self->map, &next);
    it = found;
    if (self->cur >= 0) {
        SPRBVAL *pv = &fn_1_B8AC(&self->map, &self->cur)->val;

        d = *(M781DELEGATE *)&pv->w[7];
        (((M781Cls *)self->self)->*(*(M781PMF *)&d))();
    }
    {
        SPRBPAIR *pr2 = &it->pair;

        d2 = *(M781DELEGATE *)&pr2->val.w[4];
        (((M781Cls *)self->self)->*(*(M781PMF *)&d2))();
    }
    self->cur = next;
}
#pragma cplusplus reset

/* Starts a shot: dir0 = current direction, dir1 = random vector in a cone of half angle `ang` degrees around up, blended over `sec` seconds. */
#define M781_SHOT(thisP, sec, ang) \
    { \
        Vec *d; \
        f32 rad; \
        f32 s; \
        f32 m1; \
        f32 m2; \
        f32 k; \
        f32 k2; \
\
        (thisP)->dir0.x = (thisP)->plane.n.x; \
        (thisP)->dir0.y = (thisP)->plane.n.y; \
        (thisP)->dir0.z = (thisP)->plane.n.z; \
        d = &(thisP)->dir1; \
        d->y = lbl_1_rodata_2D0; \
        d->x = fn_1_230A8(lbl_1_rodata_2D8, lbl_1_rodata_2D4); \
        d->z = fn_1_230A8(lbl_1_rodata_2D8, lbl_1_rodata_2D4); \
        rad = lbl_1_rodata_2DC * (ang); \
        s = sin(rad); \
        m1 = PSVECMag(d); \
        m2 = m1; \
        if (m2 > s) { \
            k = s / m2; \
        } else { \
            k = lbl_1_rodata_2D4; \
        } \
        k2 = k; \
        PSVECScale(d, d, k2); \
        d->y = cos(rad); \
        PSVECNormalize(d, d); \
        fn_1_2B24(&(thisP)->twDir, lbl_1_rodata_2D0, lbl_1_rodata_2D4, (s32)SecToFramesF32(sec)); \
    }

void fn_1_AE84(M781SMOBJ *thisP, f32 sec, f32 ang)
{
    Vec *d;
    f32 rad;
    f32 m2;
    f32 s;
    f32 k;
    f32 k2;
    f32 m1;

    (thisP)->dir0.x = (thisP)->plane.n.x;
    (thisP)->dir0.y = (thisP)->plane.n.y;
    (thisP)->dir0.z = (thisP)->plane.n.z;
    d = &(thisP)->dir1;
    d->y = lbl_1_rodata_2D0;
    d->x = fn_1_230A8(lbl_1_rodata_2D8, lbl_1_rodata_2D4);
    d->z = fn_1_230A8(lbl_1_rodata_2D8, lbl_1_rodata_2D4);
    rad = lbl_1_rodata_2DC * (ang);
    s = sin(rad);
    m1 = PSVECMag(d);
    m2 = m1;
    if (m2 > s) {
        k = s / m2;
    } else {
        k = lbl_1_rodata_2D4;
    }
    k2 = k;
    PSVECScale(d, d, k2);
    d->y = cos(rad);
    PSVECNormalize(d, d);
    fn_1_2B24(&(thisP)->twDir, lbl_1_rodata_2D0, lbl_1_rodata_2D4, (s32)SecToFramesF32(sec));
}

/* Update (vtbl +0xC... data_31C entry 1): runs the state update, blends the direction, orients the models. */
#pragma dont_inline reset
static inline f32 M781_Lerp(f32 a, f32 b, f32 t)
{
    return (1.0 - t) * a + (f64)t * b;
}

/* Applies a translation to m in place. */
static inline void M781_MtxTrans(Mtx m, f32 x, f32 y, f32 z)
{
    PSMTXTransApply(m, m, x, y, z);
}

#pragma cplusplus on
extern "C" void fn_1_B038(M781SMOBJ *self)
{
    Vec v;
    Vec p;
    f32 s;
    Mtx *mtx;

    if (self->cur >= 0) {
        SPRBVAL *pv = &fn_1_B8AC(&self->map, &self->cur)->val;
        M781DELEGATE d = *(M781DELEGATE *)&pv->w[1];

        (((M781Cls *)self->self)->*(*(M781PMF *)&d))();
    }
    s = fn_1_B360(fn_1_2B58(&self->twDir));
    v.x = M781_Lerp(self->dir0.x, self->dir1.x, s);
    v.y = M781_Lerp(self->dir0.y, self->dir1.y, s);
    v.z = M781_Lerp(self->dir0.z, self->dir1.z, s);
    PSVECNormalize(&v, &v);
    fn_1_1E99C(&self->quat, &lbl_1_rodata_2E0, &v);
    mtx = fn_1_1F81C(self->mdlMtx);
    PSMTXQuat(*mtx, &self->quat);
    M781_MtxTrans(*mtx, self->pos.x, self->pos.y, self->pos.z);
    p = self->pos;
    p.y = p.y - lbl_1_rodata_2F8;
    fn_1_1F3DC(self->mdlPos, &p);
    fn_1_21A34(&self->plane, &v, &self->pos);
}
#pragma cplusplus reset

/* Is the position inside the arena (squared distance from the arena center below 925 squared)? */
s32 fn_1_B2E8(M781ARENA *a, Vec *p)
{
    f32 d2;
    f32 d1;
    volatile f64 r;
    f64 rr1;
    f64 rr2;

    d1 = PSVECSquareDistance(p, &a->center);
    d2 = d1;
    r = lbl_1_rodata_300;
    rr1 = r * r;
    rr2 = rr1;
    return d2 < rr2;
}

#pragma dont_inline on
f32 fn_1_B360(f32 t)
{
    f32 t2 = t * t;
    f32 t3 = t2 * t;

    return 3.0f * t2 - 2.0f * t3;
}
#pragma dont_inline reset

/* Enter handler: starts the 2 s rise tween and plays sound 0x794. */
void fn_1_B3B8(M781SMOBJ *thisP)
{
    fn_1_2B24(&thisP->twRise, lbl_1_rodata_2D0, lbl_1_rodata_2D4, SecToFrames(2));
    fn_1_D4D0(0x794);
}

/* Update handler: smoothstep of the rise tween moves pos.y from -4000 to -200. */
void fn_1_B410(M781SMOBJ *thisP)
{
    f32 t = fn_1_2B58(&thisP->twRise);
    f32 t2 = t * t;
    f32 t3 = t2 * t;
    f32 k = lbl_1_rodata_308 * t2 - lbl_1_rodata_30C * t3;
    f32 k2 = k;

    t = k2;
    thisP->pos.y = t * lbl_1_rodata_310 + (1.0f - t) * lbl_1_rodata_314;
}

void fn_1_B500(void)
{
}

/* Enter handler: starts the 0.5 s tween (10 to 25) of twAlt. */
void fn_1_B504(M781SMOBJ *thisP)
{
    fn_1_2B24(&thisP->twAlt, lbl_1_rodata_318, lbl_1_rodata_31C, SecToFrames(30));
}

/* Frame countdown: true on the frame it reaches 0. */
static inline u8 M781_CountDown(s32 *t)
{
    u8 hit = 0;

    if (*t > 0) {
        if (--*t == 0) {
            hit = 1;
        }
    }
    return hit;
}

/* Shot timer of the object, reached through two accessor levels (the countdown flag ranks below the vector helper temps in the target). */
static inline u8 M781SmObj_TimerTick(M781SMOBJ *o)
{
    return M781_CountDown(&o->timer);
}

static inline u8 M781SmObj_ShotDue(M781SMOBJ *o)
{
    return M781SmObj_TimerTick(o);
}

static inline void M781SmObj_SetTimer(M781SMOBJ *o, s32 frames)
{
    o->timer = frames;
}

/* Scales src to at most max length into dst. */
static inline void M781_VecClampTo(Vec *src, Vec *dst, f32 max)
{
    f32 len = M781_VecLen(src);
    f32 s = (len > max) ? max / len : lbl_1_rodata_2D4;

    PSVECScale(src, dst, s);
}

static inline void M781_VecNormalizeSelf(Vec *v)
{
    PSVECNormalize(v, v);
}

/* New shot direction: dir0 = current normal, dir1 = a random direction inside the cone of half angle `deg` around +y. */
static inline void M781SmObj_Aim(M781SMOBJ *o, f32 deg)
{
    Vec *d;
    f32 rad;

    o->dir0.x = o->plane.n.x;
    o->dir0.y = o->plane.n.y;
    o->dir0.z = o->plane.n.z;
    d = &o->dir1;
    d->y = lbl_1_rodata_2D0;
    d->x = fn_1_230A8(lbl_1_rodata_2D8, lbl_1_rodata_2D4);
    d->z = fn_1_230A8(lbl_1_rodata_2D8, lbl_1_rodata_2D4);
    rad = lbl_1_rodata_2DC * deg;
    M781_VecClampTo(d, d, sin(rad));
    d->y = cos(rad);
    M781_VecNormalizeSelf(d);
}

/* Update handler: counts the shot timer down; when it hits 0 re-arms it (2.5 s), starts a shot with a cone angle from twAlt and plays sound 0x795. */
void fn_1_B554(M781SMOBJ *thisP)
{
    f32 a = fn_1_2B58(&thisP->twAlt);

    if (M781SmObj_ShotDue(thisP)) {
        M781SmObj_SetTimer(thisP, (s32)SecToFramesF32(lbl_1_rodata_320));
        M781SmObj_Aim(thisP, a);
        fn_1_2B24(&thisP->twDir, lbl_1_rodata_2D0, lbl_1_rodata_2D4, (s32)SecToFramesF32(lbl_1_rodata_324));
        fn_1_D4D0(0x795);
    }
}

void fn_1_B788(void)
{
}

/* Enter handler: dir0 = current direction, dir1 = up, blended over 1 s. */
void fn_1_B78C(M781SMOBJ *thisP)
{
    thisP->dir0.x = thisP->plane.n.x;
    thisP->dir0.y = thisP->plane.n.y;
    thisP->dir0.z = thisP->plane.n.z;
    thisP->dir1.x = lbl_1_rodata_2D0;
    thisP->dir1.y = lbl_1_rodata_2D4;
    thisP->dir1.z = lbl_1_rodata_2D0;
    fn_1_2B24(&thisP->twDir, lbl_1_rodata_2D0, lbl_1_rodata_2D4, SecToFrames(1));
}

void fn_1_B828(void)
{
}

void fn_1_B82C(void)
{
}

M781VEC *fn_1_B830(M781VEC *thisP, s16 del)
{
    if (thisP != 0) {
        void **p1 = &thisP->data;
        void **end = p1;
        void **p2;
        void **end2;

        if (*end != 0) {
            p2 = &thisP->data;
            end2 = p2;
            fn_1_BB20((SPRBMAP *)thisP, (SPRBNODE *)*end2);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* map[key] for the 0x28 byte value map (inserts a default entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_B8AC {
/* map<int, 40-byte value>::operator[] helper: finds the key or inserts a default entry, returns the pair. */
/* the mapped value: plain words, default-constructed without initialisation */
struct __raw40 {
    u32 w[10];
};
struct __val40 : __raw40 {
    __val40() {}
};
typedef pair<s32, __raw40> __pair40;
typedef __tree<__pair40, __map_compare<s32, __pair40> > __map40;
/* the node insert below (fn_1_BFCC), seen with its C++ parameter types */
extern "C" __map40::node *fn_1_BFCC(__map40 *self, __node_base *parent, bool left, bool update_front, const __pair40 &value);
extern "C" __pair40 *fn_1_B8AC(__map40 *self, const s32 &key)
{
    __map40::node *pred = 0;
    __node_base *parent = reinterpret_cast<__node_base *>(&self->tail());
    __node_base *cur = self->root();
    bool left = true;
    bool update_front = true;

    while (cur) {
        parent = cur;
        if (self->comp()(key, static_cast<__map40::node *>(cur)->value)) {
            cur = cur->left;
            left = true;
        } else {
            pred = static_cast<__map40::node *>(parent);
            cur = cur->right;
            left = false;
            update_front = false;
        }
    }
    if (pred == 0 || self->comp()(pred->value, key)) {
        return &fn_1_BFCC(self, parent, left, update_front, __pair40(key, __val40()))->value;
    }
    return &pred->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
/* Same erase for the second map instantiation (value destructor fn_1_C1C0). */
#define SPRB2_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_BB20(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_BB20(m, (c)->right); \
    } \
    fn_1_C1C0(fn_1_BF88(m), &(c)->pair); \
    fn_1_C198(fn_1_BF80(m), (c), 1);

#define SPRB2_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRBNODE *c = (b)->left; \
        SPRB2_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRBNODE *c = (b)->right; \
        SPRB2_ERASE3(c) \
    } \
    fn_1_BF88(m); \
    fn_1_BF80(m); \
    OpDelete(b);

#define SPRB2_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRBNODE *b = (a)->left; \
        SPRB2_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRBNODE *b = (a)->right; \
        SPRB2_ERASE2(b) \
    } \
    fn_1_C194(m); \
    fn_1_C190(&m->root); \
    OpDelete(a);

/* Frees a subtree (post order). The caller checks for null. */
void fn_1_BB20(SPRBMAP *m, SPRBNODE *volatile n)
{
    if (n->left != 0) {
        SPRBNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRBNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRBNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_BB20(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_BB20(m, (c)->right);      }      fn_1_C1C0(fn_1_BF88(m), &(c)->pair);      fn_1_C198(fn_1_BF80((void *)((SPRBMAP *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRBNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_BB20(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_BB20(m, (c)->right);      }      fn_1_C1C0(fn_1_BF88(m), &(c)->pair);      fn_1_C198(fn_1_BF80((void *)((SPRBMAP *)m)), (c), 1);      }      fn_1_BF88(m);      fn_1_BF80((void *)((SPRBMAP *)m));      OpDelete(b);      }      if ((a)->right != 0) {          SPRBNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRBNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_BB20(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_BB20(m, (c)->right);      }      fn_1_C1C0(fn_1_BF88(m), &(c)->pair);      fn_1_C198(fn_1_BF80((void *)((SPRBMAP *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRBNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_BB20(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_BB20(m, (c)->right);      }      fn_1_C1C0(fn_1_BF88(m), &(c)->pair);      fn_1_C198(fn_1_BF80((void *)((SPRBMAP *)m)), (c), 1);      }      fn_1_BF88(m);      fn_1_BF80((void *)((SPRBMAP *)m));      OpDelete(b);      }      fn_1_C194(m);      fn_1_C190(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRBNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRBNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRBNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_BB20(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_BB20(m, (c)->right);      }      fn_1_C1C0(fn_1_BF88(m), &(c)->pair);      fn_1_C198(fn_1_BF80((void *)((SPRBMAP *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRBNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_BB20(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_BB20(m, (c)->right);      }      fn_1_C1C0(fn_1_BF88(m), &(c)->pair);      fn_1_C198(fn_1_BF80((void *)((SPRBMAP *)m)), (c), 1);      }      fn_1_BF88(m);      fn_1_BF80((void *)((SPRBMAP *)m));      OpDelete(b);      }      if ((a)->right != 0) {          SPRBNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRBNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_BB20(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_BB20(m, (c)->right);      }      fn_1_C1C0(fn_1_BF88(m), &(c)->pair);      fn_1_C198(fn_1_BF80((void *)((SPRBMAP *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRBNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_BB20(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_BB20(m, (c)->right);      }      fn_1_C1C0(fn_1_BF88(m), &(c)->pair);      fn_1_C198(fn_1_BF80((void *)((SPRBMAP *)m)), (c), 1);      }      fn_1_BF88(m);      fn_1_BF80((void *)((SPRBMAP *)m));      OpDelete(b);      }      fn_1_C194(m);      fn_1_C190(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}
#pragma dont_inline reset

void *fn_1_BF80(void *p)
{
    return (u8 *)p + 4;
}

void *fn_1_BF88(void *a)
{
    return a;
}

M781TREE *fn_1_BF8C(M781TREE *thisP, u8 *flag, u8 *flag2)
{
    void **end;
    void ***head;

    thisP->begin = 0;
    thisP->end = 0;
    thisP->flag = *flag;
    end = &thisP->end;
    head = &thisP->head;
    *head = end;
    return thisP;
}

/* Allocates a node under `parent`, links it and rebalances. */
#pragma cplusplus on
namespace std {
namespace __fn_1_BFCC {
/* map<int, 40-byte value> node insert (same shape as fn_1_10A8C): allocates a node under `parent`, links it and rebalances. */
extern "C" char lbl_1_data_347[];
extern "C" void fn_1_68F4(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_32C[];
struct __raw40 {
    u32 w[10];
};
typedef pair<s32, __raw40> __pair40;
typedef __tree<__pair40, __map_compare<s32, __pair40>, lbl_1_data_347> __map40;
extern "C" __map40::node *fn_1_BFCC(__map40 *self, __map40::node *parent, bool left, bool first, const __pair40 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_32C);
    }
    __map40::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_68F4(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on /* the functions up to the next reset stay out of line, as before */

f32 SecToFramesF32(f32 sec)
{
    return 60.0f * sec;
}
#pragma dont_inline reset

void fn_1_C190(void *a)
{
}

void fn_1_C194(void *a)
{
}

void fn_1_C198(void *alloc, void *ptr, s32 n)
{
    OpDelete(ptr);
}

void fn_1_C1C0(void *alloc, void *p)
{
}

/* ===== Sort of s32 arrays (introsort-like quicksort, selection sort below 21), job r1p6 ===== */


void fn_1_C5C8(s32 *first, s32 *last);
void fn_1_C82C(s32 *a, s32 *b, s32 *c);
s32 *fn_1_C91C(s32 *first, s32 *last, M781CMP *cmp);
s32 *fn_1_CC48(s32 *first, s32 *last, M781CMP *cmp);
void fn_1_D030(s32 *first, s32 *last);

/* Sorts the first n player slots by group (slot | grp << 16), then keeps only the slot numbers. */
void fn_1_C1C4(s32 *arr, s32 n)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < n; i++) {
        arr[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_C5C8(arr, arr + n);
    for (j = 0; j < n; j++) {
        arr[j] &= 7;
    }
    for (k = 0; k < n; k++) {
    }
}

/* Sorts the 4 slots by group and returns the first two. */
void fn_1_C278(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_C5C8(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 2; l++) {
        out[l] = tmp[l];
    }
}

/* Sorts the 4 slots by group and returns all four. */
void fn_1_C354(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_C5C8(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

/* Same, keeps all 4 (third identical copy). */
void fn_1_C430(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_C5C8(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

/* Sorts the 8 character slots by group (slot | grp << 16), then keeps only the slot numbers. */
void fn_1_C50C(s32 *out)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 8; i++) {
        out[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_C5C8(out, out + 8);
    for (j = 0; j < 8; j++) {
        out[j] &= 7;
    }
    for (k = 0; k < 8; k++) {
    }
}

#define M781_SWAP(a, b)     \
    {                       \
        s32 swapTmp = *(a); \
        *(a) = *(b);        \
        *(b) = swapTmp;     \
    }

/* Quicksort of an s32 array (n <= 20: selection sort); the pivot offset cycles through bss_E8. */
#pragma cplusplus on
namespace std {
namespace __fn_1_C5C8 {
struct sort_less {
    bool operator()(const s32 &a, const s32 &b) const { return bool(a < b); }
};
/* x < *pivot */
struct before_pivot {
    sort_less op;
    const s32 *pivot;
    before_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(x, *pivot); }
};
/* *pivot < x */
struct after_pivot {
    sort_less op;
    const s32 *pivot;
    after_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(*pivot, x); }
};
struct not_after_pivot {
    after_pivot pred;
    explicit not_after_pivot(const after_pivot &p) : pred(p) {}
    bool operator()(const s32 &x) const { return bool(!pred(x)); }
};
inline not_after_pivot not1(const after_pivot &p) { return not_after_pivot(p); }
inline void iter_swap(s32 *a, s32 *b)
{
    s32 saved = *a;
    *a = *b;
    *b = saved;
}
extern "C" void fn_1_D030(s32 *first, s32 *last);
extern "C" void fn_1_C82C(s32 *first, s32 *second, s32 *third);
extern "C" s32 *fn_1_C91C(s32 *first, s32 *last, const before_pivot &pred);
extern "C" s32 *fn_1_CC48(s32 *first, s32 *last, const not_after_pivot &pred);
extern "C" s32 lbl_1_bss_E8;
extern "C" s8 lbl_1_bss_EC;
extern "C" void fn_1_C5C8(s32 *first, s32 *last)
{
    for (;;) {
        s32 length = last - first;
        if (length <= 1) {
            return;
        }
        if (length <= 20) {
            fn_1_D030(first, last);
            return;
        }
        if (!lbl_1_bss_EC) { /* the static sample offset is set on the first use */
            lbl_1_bss_E8 = -4;
            lbl_1_bss_EC = 1;
        }
        s32 *left = first + (length / 4 + lbl_1_bss_E8 % 5);
        if (++lbl_1_bss_E8 >= 5) {
            lbl_1_bss_E8 = -4;
        }
        const s32 cycle = 5;
        s32 *right = first + (length * 3 / 4 + lbl_1_bss_E8 % cycle);
        if (++lbl_1_bss_E8 >= 5) {
            lbl_1_bss_E8 = -4;
        }
        s32 *pivot = last - 1;
        fn_1_C82C(left, right, pivot);
        sort_less before;
        left = fn_1_C91C(first, pivot, before_pivot(before, *pivot));
        if (left == first) {
            iter_swap(left, pivot);
            ++left;
            sort_less after;
            left = fn_1_CC48(left, last, not1(after_pivot(after, *first)));
            first = left;
        } else if (left - first < last - left) {
            fn_1_C5C8(first, left);
            first = left;
        } else {
            fn_1_C5C8(left, last);
            last = left;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Median of three: orders a, b, c around the pivot c. */
void fn_1_C82C(s32 *a, s32 *b, s32 *c)
{
    s32 ac;
    s32 cb;

    ac = !(*c < *a);
    cb = !(*b < *c);
    if ((u8)ac == 0 || (u8)cb == 0) {
        if ((u8)ac == 0 && (u8)cb == 0) {
            M781_SWAP(a, b);
        } else {
            if (*b < *a) {
                M781_SWAP(a, b);
            }
            if ((u8)ac) {
                M781_SWAP(b, c);
            } else {
                M781_SWAP(a, c);
            }
        }
    }
}

#pragma dont_inline off
static u8 M781_Lt0(s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 M781_Lt1(M781CMP *c, s32 *a)
{
    s32 *volatile p = c->piv;

    return M781_Lt0(a, p);
}

static u8 M781_Gt0(s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 M781_Gt1(M781CMP *c, s32 *a)
{
    s32 *volatile p = c->piv;

    return M781_Gt0(p, a);
}

/* Partition with the predicate x < *piv. */
#pragma cplusplus on
namespace std {
namespace __fn_1_C91C {
struct sort_less {
    bool operator()(const s32 &a, const s32 &b) const { return bool(a < b); }
};
/* x < *pivot */
struct before_pivot {
    sort_less op;
    const s32 *pivot;
    before_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(x, *pivot); }
};
/* *pivot < x */
struct after_pivot {
    sort_less op;
    const s32 *pivot;
    after_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(*pivot, x); }
};
struct not_after_pivot {
    after_pivot pred;
    explicit not_after_pivot(const after_pivot &p) : pred(p) {}
    bool operator()(const s32 &x) const { return bool(!pred(x)); }
};
inline not_after_pivot not1(const after_pivot &p) { return not_after_pivot(p); }
struct random_access_tag {
    random_access_tag() {}
};
inline void iter_swap(s32 *a, s32 *b)
{
    swap(*a, *b);
}
template <class Predicate>
inline s32 *__partition_guarded(s32 *first, s32 *last, const Predicate &pred, random_access_tag)
{
    for (;;) {
        while (pred(*first)) {
            ++first;
        }
        while (!pred(*--last)) {
        }
        if (first < last) {
            iter_swap(first, last);
            ++first;
        } else {
            return first;
        }
    }
}
template <class Predicate> inline s32 *partition(s32 *first, s32 *last, const Predicate &pred)
{
    if (first == last) {
        return first;
    }
    bool firstBelongs = pred(*first);
    bool lastBelongs = !pred(*--last);
    if (firstBelongs && lastBelongs) {
        return __partition_guarded(++first, last, pred, random_access_tag());
    }
    if (lastBelongs) {
        if (first == last) {
            return first;
        }
        do {
            --last;
        } while (first != last && !pred(*last));
        if (first == last) {
            return first;
        }
    } else if (firstBelongs) {
        ++last;
        ++first;
        while (first != last && pred(*first)) {
            ++first;
        }
        if (first == last) {
            return first;
        }
        --last;
    }
    iter_swap(first, last);
    return __partition_guarded(++first, last, pred, random_access_tag());
}
extern "C" s32 *fn_1_C91C(s32 *first, s32 *last, const before_pivot &pred)
{
    if (first == last) {
        return first;
    }
    bool firstBelongs = pred(*first);
    bool lastBelongs = !pred(*--last);
    if (firstBelongs && lastBelongs) {
        return __partition_guarded(++first, last, pred, random_access_tag());
    }
    if (lastBelongs) {
        if (first == last) {
            return first;
        }
        do {
            --last;
        } while (first != last && !pred(*last));
        if (first == last) {
            return first;
        }
    } else if (firstBelongs) {
        ++last;
        ++first;
        while (first != last && pred(*first)) {
            ++first;
        }
        if (first == last) {
            return first;
        }
        --last;
    }
    iter_swap(first, last);
    return __partition_guarded(++first, last, pred, random_access_tag());
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Same partition with the predicate !(*piv < x). */
#pragma cplusplus on
namespace std {
namespace __fn_1_CC48 {
struct sort_less {
    bool operator()(const s32 &a, const s32 &b) const { return bool(a < b); }
};
/* x < *pivot */
struct before_pivot {
    sort_less op;
    const s32 *pivot;
    before_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(x, *pivot); }
};
/* *pivot < x */
struct after_pivot {
    sort_less op;
    const s32 *pivot;
    after_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(*pivot, x); }
};
struct not_after_pivot {
    after_pivot pred;
    explicit not_after_pivot(const after_pivot &p) : pred(p) {}
    bool operator()(const s32 &x) const { return bool(!pred(x)); }
};
inline not_after_pivot not1(const after_pivot &p) { return not_after_pivot(p); }
struct random_access_tag {
    random_access_tag() {}
};
inline void iter_swap(s32 *a, s32 *b)
{
    swap(*a, *b);
}
template <class Predicate>
inline s32 *__partition_guarded(s32 *first, s32 *last, const Predicate &pred, random_access_tag)
{
    for (;;) {
        while (pred(*first)) {
            ++first;
        }
        while (!pred(*--last)) {
        }
        if (first < last) {
            iter_swap(first, last);
            ++first;
        } else {
            return first;
        }
    }
}
template <class Predicate> inline s32 *partition(s32 *first, s32 *last, const Predicate &pred)
{
    if (first == last) {
        return first;
    }
    bool firstBelongs = pred(*first);
    bool lastBelongs = !pred(*--last);
    if (firstBelongs && lastBelongs) {
        return __partition_guarded(++first, last, pred, random_access_tag());
    }
    if (lastBelongs) {
        if (first == last) {
            return first;
        }
        do {
            --last;
        } while (first != last && !pred(*last));
        if (first == last) {
            return first;
        }
    } else if (firstBelongs) {
        ++last;
        ++first;
        while (first != last && pred(*first)) {
            ++first;
        }
        if (first == last) {
            return first;
        }
        --last;
    }
    iter_swap(first, last);
    return __partition_guarded(++first, last, pred, random_access_tag());
}
extern "C" s32 *fn_1_CC48(s32 *first, s32 *last, const not_after_pivot &pred)
{
    if (first == last) {
        return first;
    }
    bool firstBelongs = pred(*first);
    bool lastBelongs = !pred(*--last);
    if (firstBelongs && lastBelongs) {
        return __partition_guarded(++first, last, pred, random_access_tag());
    }
    if (lastBelongs) {
        if (first == last) {
            return first;
        }
        do {
            --last;
        } while (first != last && !pred(*last));
        if (first == last) {
            return first;
        }
    } else if (firstBelongs) {
        ++last;
        ++first;
        while (first != last && pred(*first)) {
            ++first;
        }
        if (first == last) {
            return first;
        }
        --last;
    }
    iter_swap(first, last);
    return __partition_guarded(++first, last, pred, random_access_tag());
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on

/* Selection sort. */
void fn_1_D030(s32 *first, s32 *last)
{
    s32 *end;
    s32 *i;
    s32 *min;
    s32 *m2;
    s32 *m3;

    if (first != last) {
        end = last - 1;
        for (; first < end;) {
            i = first;
            min = i;
            if (i != last) {
                i++;
                for (; i != last;) {
                    if (*i < *min) {
                        min = i;
                    }
                    i++;
                }
            }
            m2 = min;
            m3 = m2;
            if (m3 != first) {
                M781_SWAP(m3, first);
            }
            first++;
        }
    }
}

#pragma dont_inline off
/* First camera whose bit is set in mask. */
HU3D_CAMERA *fn_1_D0D0(u16 mask)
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

M781SNDVIEW *fn_1_D134(u16 mask)
{
    s32 i;
    M781SNDVIEW *v;

    v = lbl_1_data_368;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_368;
}

#pragma dont_inline off
/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */
f32 fn_1_D198(Vec *pos, Vec *out, HU3D_CAMERA *cam, M781SNDVIEW *view)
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

/* Distance to a position -> an eased value in [lo, hi] (squared falloff between near and far). */
s32 fn_1_D2EC(f32 dist)
{
    M781RANGE *r = &lbl_1_data_428;
    f32 t;
    s32 v;

    if (dist < r->near) {
        dist = r->near;
    }
    if (dist > r->far) {
        dist = r->far;
    }
    t = 1.0 - (dist - r->near) / (r->far - r->near);
    t = t * t;
    v = (s32)((f32)r->lo + t * (f32)(r->hi - r->lo));
    return v;
}

/* Maps a -1..1 screen position to lo..hi, clamped. */
s16 fn_1_D3E0(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}

#pragma dont_inline reset

void fn_1_D4D0(s32 id)
{
    HuAudFXPlay(id);
}

void fn_1_D4F8(s32 id)
{
    HuAudFXStop(id);
}

/* Sets the distance range table (data_428). */
void fn_1_D520(s32 lo, s32 hi, f32 far, f32 near)
{
    M781RANGE *r = &lbl_1_data_428;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}

void fn_1_D54C(void)
{
}

/* Sets the view entries of every camera bit in mask. */
void fn_1_D550(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M781SNDVIEW *v;
    s32 i;

    v = lbl_1_data_368;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}

/* View layouts by player count / split mode. */
void fn_1_D5B0(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_D550(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_D550(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_D550(1, 0x30, 0x40, 0.59999996f);
        fn_1_D550(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_D550(5, 0x30, 0x40, 1.2f);
        fn_1_D550(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_D550(1, 0x30, 0x38, 0.29999998f);
        fn_1_D550(2, 0x38, 0x40, 0.29999998f);
        fn_1_D550(4, 0x40, 0x48, 0.29999998f);
        fn_1_D550(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}

/* Volume of a sound for a position seen by the cameras in mask. */
s32 fn_1_D9D8(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_D0D0(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_D2EC(PSVECMag(&d));
}

f32 M781_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M781SNDVIEW *view)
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

typedef struct M784SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M784SNDVIEW;

s16 fn_1_DB5C(u16 mask, Vec *pos)
{
    M784SNDVIEW *view = (M784SNDVIEW *)fn_1_D134(mask);
    Vec out;

    M781_Proj(pos, &out, fn_1_D0D0(mask), (M781SNDVIEW *)view);
    return fn_1_D3E0(&out.x, (s32 *)view);
}

/* Volume and pan of a sound at a position, written to *vol and *pan. */
void fn_1_DDF4(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M784SNDVIEW *view;
    Vec out;
    f32 dist;

    view = (M784SNDVIEW *)fn_1_D134(mask);
    dist = M781_Proj(pos, &out, fn_1_D0D0(mask), (M781SNDVIEW *)view);
    *vol = (s16)fn_1_D2EC(dist);
    *pan = fn_1_D3E0(&out.x, (s32 *)view);
}

/* Plays a sound panned by the position (view of the cameras in mask). */
void fn_1_E1D4(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_DB5C(mask, pos));
}

void fn_1_E494(u16 mask, s32 id, Vec *pos, u16 delay)
{
    extern void HuAudFXPlayDelayPan(); /* MATCH HACK */

    HuAudFXPlayDelayPan(id, fn_1_DB5C(mask, pos), delay);
}

/* Plays a sound at a world position with volume, pan from the cameras in mask. */
#pragma cplusplus on
namespace std {
namespace __fn_1_E75C {
struct Vec {
    f32 x, y, z;
};
struct HU3D_CAMERA {
    f32 fov;
    f32 nnear;
    f32 ffar;
    f32 aspect;
    f32 upRot;
    Vec pos;
    Vec up;
    Vec target;
    u8 pad38[0x20];
};
struct CameraSoundParam {
    s32 minimum;
    s32 maximum;
    f32 horizontalScale;
};
struct SoundVolumeCurve {
    s32 farVolume;
    s32 nearVolume;
    f32 farDistance;
    f32 nearDistance;
};
extern "C" HU3D_CAMERA Hu3DCamera[16];
extern "C" CameraSoundParam lbl_1_data_368[16];
extern "C" SoundVolumeCurve lbl_1_data_428;
extern "C" double tan(double x);
inline double magnitude(double x) { return __fabs(x); }
extern "C" void C_MTXLookAt(f32 (*m)[4], const Vec *position, const Vec *up, const Vec *target);
extern "C" void PSMTXMultVec(f32 (*m)[4], const Vec *in, Vec *out);
extern "C" void PSVECSubtract(const Vec *a, const Vec *b, Vec *out);
extern "C" f32 PSVECMag(const Vec *v);
inline HU3D_CAMERA *soundCamera(u16 mask)
{
    s32 i;
    HU3D_CAMERA *camera = Hu3DCamera;
    for (i = 0; i < 16; i++, camera++) {
        if (mask & (1U << i)) {
            return camera;
        }
    }
    return Hu3DCamera;
}
inline CameraSoundParam *soundCameraParam(u16 mask)
{
    s32 i;
    CameraSoundParam *param = lbl_1_data_368;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_368;
}
inline f32 soundProject(const Vec *source, Vec *result, HU3D_CAMERA *camera, CameraSoundParam *param)
{
    f32 look[3][4];
    Vec transformed;
    f32 tangent;
    f32 depth;
    f32 width;
    C_MTXLookAt(look, &camera->pos, &camera->up, &camera->target);
    PSMTXMultVec(look, source, &transformed);
    tangent = tan(0.017453292f * (camera->fov / 2.0f));
    depth = tangent * magnitude(transformed.z);
    width = depth * param->horizontalScale;
    result->x = transformed.x / width;
    result->y = transformed.y / depth;
    result->z = -transformed.z;
    PSVECSubtract(source, &camera->pos, &transformed);
    return PSVECMag(&transformed);
}
inline s16 soundVolume(f32 value)
{
    SoundVolumeCurve *param = &lbl_1_data_428;
    f32 curve;
    s16 result;
    if (value < param->nearDistance) {
        value = param->nearDistance;
    }
    if (value > param->farDistance) {
        value = param->farDistance;
    }
    curve = 1.0 - (value - param->nearDistance) / (param->farDistance - param->nearDistance);
    curve *= curve;
    result = (f32)param->farVolume + curve * (f32)(param->nearVolume - param->farVolume);
    return result;
}
inline s16 soundPan(const f32 *fraction, CameraSoundParam *param)
{
    s32 midpoint = (param->maximum + param->minimum) / 2;
    s32 halfRange = (param->maximum - param->minimum) / 2;
    s32 value = (f32)midpoint + (f32)halfRange * *fraction;
    return value < param->minimum ? param->minimum : value > param->maximum ? param->maximum : value;
}
inline void soundVolumeAndPan(u16 mask, const Vec *source, s16 *volume, s32 *pan)
{
    CameraSoundParam *param = soundCameraParam(mask);
    Vec projected;
    f32 distance = soundProject(source, &projected, soundCamera(mask), param);
    *volume = soundVolume(distance);
    *pan = soundPan(&projected.x, param);
}
extern "C" s32 HuAudFXPlayVolPan(s32 id, s16 volume, s32 pan);
extern "C" void fn_1_E75C(u16 mask, s32 id, const Vec *source)
{
    s16 volume;
    s32 pan;
    soundVolumeAndPan(mask, source, &volume, &pan);
    HuAudFXPlayVolPan(id, volume, pan);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_EB54 {
struct Vec {
    f32 x, y, z;
};
struct HU3D_CAMERA {
    f32 fov;
    f32 nnear;
    f32 ffar;
    f32 aspect;
    f32 upRot;
    Vec pos;
    Vec up;
    Vec target;
    u8 pad38[0x20];
};
struct CameraSoundParam {
    s32 minimum;
    s32 maximum;
    f32 horizontalScale;
};
struct SoundVolumeCurve {
    s32 farVolume;
    s32 nearVolume;
    f32 farDistance;
    f32 nearDistance;
};
extern "C" HU3D_CAMERA Hu3DCamera[16];
extern "C" CameraSoundParam lbl_1_data_368[16];
extern "C" SoundVolumeCurve lbl_1_data_428;
extern "C" double tan(double x);
inline double magnitude(double x) { return __fabs(x); }
extern "C" void C_MTXLookAt(f32 (*m)[4], const Vec *position, const Vec *up, const Vec *target);
extern "C" void PSMTXMultVec(f32 (*m)[4], const Vec *in, Vec *out);
extern "C" void PSVECSubtract(const Vec *a, const Vec *b, Vec *out);
extern "C" f32 PSVECMag(const Vec *v);
inline HU3D_CAMERA *soundCamera(u16 mask)
{
    s32 i;
    HU3D_CAMERA *camera = Hu3DCamera;
    for (i = 0; i < 16; i++, camera++) {
        if (mask & (1U << i)) {
            return camera;
        }
    }
    return Hu3DCamera;
}
inline CameraSoundParam *soundCameraParam(u16 mask)
{
    s32 i;
    CameraSoundParam *param = lbl_1_data_368;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_368;
}
inline f32 soundProject(const Vec *source, Vec *result, HU3D_CAMERA *camera, CameraSoundParam *param)
{
    f32 look[3][4];
    Vec transformed;
    f32 tangent;
    f32 depth;
    f32 width;
    C_MTXLookAt(look, &camera->pos, &camera->up, &camera->target);
    PSMTXMultVec(look, source, &transformed);
    tangent = tan(0.017453292f * (camera->fov / 2.0f));
    depth = tangent * magnitude(transformed.z);
    width = depth * param->horizontalScale;
    result->x = transformed.x / width;
    result->y = transformed.y / depth;
    result->z = -transformed.z;
    PSVECSubtract(source, &camera->pos, &transformed);
    return PSVECMag(&transformed);
}
inline s16 soundVolume(f32 value)
{
    SoundVolumeCurve *param = &lbl_1_data_428;
    f32 curve;
    s16 result;
    if (value < param->nearDistance) {
        value = param->nearDistance;
    }
    if (value > param->farDistance) {
        value = param->farDistance;
    }
    curve = 1.0 - (value - param->nearDistance) / (param->farDistance - param->nearDistance);
    curve *= curve;
    result = (f32)param->farVolume + curve * (f32)(param->nearVolume - param->farVolume);
    return result;
}
inline s16 soundPan(const f32 *fraction, CameraSoundParam *param)
{
    s32 midpoint = (param->maximum + param->minimum) / 2;
    s32 halfRange = (param->maximum - param->minimum) / 2;
    s32 value = (f32)midpoint + (f32)halfRange * *fraction;
    return value < param->minimum ? param->minimum : value > param->maximum ? param->maximum : value;
}
inline void soundVolumeAndPan(u16 mask, const Vec *source, s16 *volume, s32 *pan)
{
    CameraSoundParam *param = soundCameraParam(mask);
    Vec projected;
    f32 distance = soundProject(source, &projected, soundCamera(mask), param);
    *volume = soundVolume(distance);
    *pan = soundPan(&projected.x, param);
}
extern "C" s32 HuAudFXPlayDelayVolPan(s32 id, s16 volume, s32 pan, u16 delay);
extern "C" void fn_1_EB54(u16 mask, s32 id, const Vec *source, u16 delay)
{
    s16 volume;
    s32 pan;
    soundVolumeAndPan(mask, source, &volume, &pan);
    HuAudFXPlayDelayVolPan(id, volume, pan, delay);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

s16 fn_1_EF54(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_DB5C(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}

void fn_1_F224(u16 mask, s32 charNo, Vec *pos)
{
    extern void CharModelVoicePanSet(); /* MATCH HACK */

    CharModelVoicePanSet(charNo, fn_1_DB5C(mask, pos));
}

s32 fn_1_F4E4(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_D0D0(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_D2EC(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}

void fn_1_F684(u16 mask, s32 charNo, Vec *pos)
{
    extern void CharModelVoiceVolSet(); /* MATCH HACK */

    CharModelVoiceVolSet(charNo, (s16)fn_1_D9D8(mask, pos));
}

/* Pan and volume of a character voice at a position. */
#pragma cplusplus on
namespace std {
namespace __fn_1_F81C {
struct Vec {
    f32 x, y, z;
};
struct HU3D_CAMERA {
    f32 fov;
    f32 nnear;
    f32 ffar;
    f32 aspect;
    f32 upRot;
    Vec pos;
    Vec up;
    Vec target;
    u8 pad38[0x20];
};
struct CameraSoundParam {
    s32 minimum;
    s32 maximum;
    f32 horizontalScale;
};
struct SoundVolumeCurve {
    s32 farVolume;
    s32 nearVolume;
    f32 farDistance;
    f32 nearDistance;
};
extern "C" HU3D_CAMERA Hu3DCamera[16];
extern "C" CameraSoundParam lbl_1_data_368[16];
extern "C" SoundVolumeCurve lbl_1_data_428;
extern "C" double tan(double x);
inline double magnitude(double x) { return __fabs(x); }
extern "C" void C_MTXLookAt(f32 (*m)[4], const Vec *position, const Vec *up, const Vec *target);
extern "C" void PSMTXMultVec(f32 (*m)[4], const Vec *in, Vec *out);
extern "C" void PSVECSubtract(const Vec *a, const Vec *b, Vec *out);
extern "C" f32 PSVECMag(const Vec *v);
inline HU3D_CAMERA *soundCamera(u16 mask)
{
    s32 i;
    HU3D_CAMERA *camera = Hu3DCamera;
    for (i = 0; i < 16; i++, camera++) {
        if (mask & (1U << i)) {
            return camera;
        }
    }
    return Hu3DCamera;
}
inline CameraSoundParam *soundCameraParam(u16 mask)
{
    s32 i;
    CameraSoundParam *param = lbl_1_data_368;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_368;
}
inline f32 soundProject(const Vec *source, Vec *result, HU3D_CAMERA *camera, CameraSoundParam *param)
{
    f32 look[3][4];
    Vec transformed;
    f32 tangent;
    f32 depth;
    f32 width;
    C_MTXLookAt(look, &camera->pos, &camera->up, &camera->target);
    PSMTXMultVec(look, source, &transformed);
    tangent = tan(0.017453292f * (camera->fov / 2.0f));
    depth = tangent * magnitude(transformed.z);
    width = depth * param->horizontalScale;
    result->x = transformed.x / width;
    result->y = transformed.y / depth;
    result->z = -transformed.z;
    PSVECSubtract(source, &camera->pos, &transformed);
    return PSVECMag(&transformed);
}
inline s16 soundVolume(f32 value)
{
    SoundVolumeCurve *param = &lbl_1_data_428;
    f32 curve;
    s16 result;
    if (value < param->nearDistance) {
        value = param->nearDistance;
    }
    if (value > param->farDistance) {
        value = param->farDistance;
    }
    curve = 1.0 - (value - param->nearDistance) / (param->farDistance - param->nearDistance);
    curve *= curve;
    result = (f32)param->farVolume + curve * (f32)(param->nearVolume - param->farVolume);
    return result;
}
inline s16 soundPan(const f32 *fraction, CameraSoundParam *param)
{
    s32 midpoint = (param->maximum + param->minimum) / 2;
    s32 halfRange = (param->maximum - param->minimum) / 2;
    s32 value = (f32)midpoint + (f32)halfRange * *fraction;
    return value < param->minimum ? param->minimum : value > param->maximum ? param->maximum : value;
}
inline void soundVolumeAndPan(u16 mask, const Vec *source, s16 *volume, s32 *pan)
{
    CameraSoundParam *param = soundCameraParam(mask);
    Vec projected;
    f32 distance = soundProject(source, &projected, soundCamera(mask), param);
    *volume = soundVolume(distance);
    *pan = soundPan(&projected.x, param);
}
extern "C" void CharModelVoicePanSet(s32 character, s16 pan);
extern "C" void CharModelVoiceVolSet(s32 character, s16 volume);
inline s16 soundPanAt(u16 mask, const Vec *source)
{
    CameraSoundParam *param = soundCameraParam(mask);
    Vec projected;
    soundProject(source, &projected, soundCamera(mask), param);
    return soundPan(&projected.x, param);
}
inline s16 soundVolumeAt(u16 mask, const Vec *source)
{
    HU3D_CAMERA *camera = soundCamera(mask);
    Vec difference;
    PSVECSubtract(&camera->pos, source, &difference);
    return soundVolume(PSVECMag(&difference));
}
extern "C" void fn_1_F81C(u16 mask, s32 character, const Vec *source)
{
    CharModelVoicePanSet(character, soundPanAt(mask, source));
    CharModelVoiceVolSet(character, soundVolumeAt(mask, source));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

s32 fn_1_FC68(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}

void fn_1_FCA0(void)
{
    M781TREE *self;
    M781TREE *n;
    M781TREE *res;
    M781TREE *base;
    M781TREE *m;
    u8 cmp[2];

    m = lbl_1_bss_F0;
    if (m == 0) {
        n = OpNew(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_F0 = self;
            base = self;
            fn_1_10A4C(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

SPRCACHE *fn_1_FD20(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_105E0(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

void fn_1_FDA4(void)
{
    SPRCACHE *t = (SPRCACHE *)lbl_1_bss_F0;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_105E0(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_F0 = NULL;
        }
        OpDelete(m);
    }
}

#pragma dont_inline off
typedef struct SprIter_s {
    SPRNODE *n;
} SPRITER;

static SPRPAIR *SprDeref(SPRITER *it)
{
    return &it->n->pair;
}

/* Returns the cached sprite for a data number, loading and locking it on first use. */
ANIMDATA *fn_1_FE40(s32 id)
{
    SPRCACHE *m;
    ANIMDATA *anim;
    SPRPAIR *pr;
    void **vp;
    SPRNODE **er;
    SPRCACHE *a;
    SPRCACHE *b;
    SPRITER cur;
    SPRITER it;
    SPRITER end;

    a = (SPRCACHE *)lbl_1_bss_F0;
    b = a;
    m = b;
    fn_1_104D4(&it.n, m, &id);
    cur = it;
    er = SprRoot(m);
    end.n = (SPRNODE *)er;
    if (cur.n != end.n) {
        pr = &cur.n->pair;
        return pr->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    vp = &fn_1_103AC(m, &id)->val;
    *vp = anim;
    HuSprAnimLock(anim);
    return anim;
}
#pragma dont_inline reset

void fn_1_FF00(void)
{
    M781TREE *self;
    M781TREE *n;
    M781TREE *res;
    M781TREE *base;
    M781TREE *m;
    u8 cmp[2];

    m = lbl_1_bss_F0;
    if (m == 0) {
        n = OpNew(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_F0 = self;
            base = self;
            fn_1_10A4C(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
void fn_1_FF80(void)
{
    SPRCACHE *t = (SPRCACHE *)lbl_1_bss_F0;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_105E0(m, *q);
                }
            }
        }
        if (m != 0) {
            (SPRCACHE *)lbl_1_bss_F0 = NULL;
        }
        OpDelete(m);
    }
}
#pragma dont_inline reset

/* Preloads a list of sprite data numbers. */
#pragma dont_inline off
static void **SprValRef(SPRCACHE *m, s32 *key);
static void **SprValRef(SPRCACHE *m, s32 *key)
{
    return &fn_1_103AC(m, key)->val;
}

void fn_1_1001C(s32 *ids, s32 count)
{
    SPRCACHE *m;
    ANIMDATA *anim;
    void **vp2;
    s32 *end;
    SPRCACHE *m3;
    SPRCACHE *m2;
    SPRCACHE *em;
    SPRNODE **er;
    SPRCACHE *a;
    SPRCACHE *b;
    SPRITER e;
    SPRITER it;
    SPRITER cur;
    s32 k;

    end = ids + count;
    while (ids != end) {
        k = *ids++;
        a = (SPRCACHE *)lbl_1_bss_F0;
        b = a;
        m = b;
        m2 = m;
        fn_1_104D4(&it.n, m2, &k);
        cur = it;
        em = m;
        er = SprRoot(em);
        e.n = (SPRNODE *)er;
        if (cur.n != e.n) {
            (void)SprDeref(&cur);
        } else {
            anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
            m3 = m;
            vp2 = SprValRef(m3, &k);
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline off
ANIMDATA *fn_1_1010C(s32 id)
{
    ANIMDATA *anim;
    SPRCACHE *m;
    ANIMDATA *ret;
    SPRPAIR *pr;
    void **vp2;
    SPRCACHE *m3;
    SPRCACHE *m2;
    SPRCACHE *e;
    SPRNODE **er;
    SPRCACHE *a;
    SPRCACHE *b;
    SPRITER end;
    SPRITER it;
    SPRITER cur;
    s32 k;

    k = id;
    a = (SPRCACHE *)lbl_1_bss_F0;
    b = a;
    m = b;
    m2 = m;
    fn_1_104D4(&it.n, m2, &k);
    cur = it;
    e = m;
    er = SprRoot(e);
    end.n = (SPRNODE *)er;
    if (cur.n != end.n) {
        pr = &cur.n->pair;
        ret = pr->val;
    } else {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
        m3 = m;
        vp2 = SprValRef(m3, &k);
        *vp2 = anim;
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}
#pragma dont_inline reset

/* Loads one bitmap of a cached sprite into a texture map slot (bmp is clamped to the sprite range). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_101E8 {
struct ANIMDATA {
    s16 bankNum;
    s16 patNum;
    s16 bmpNum;
};
typedef pair<const s32, ANIMDATA *> __anim_entry;
typedef __tree<__anim_entry, __map_compare<s32, __anim_entry> > __anim_map;
extern "C" __iterator fn_1_104D4(__anim_map *self, const s32 &key);
extern "C" __anim_entry &fn_1_103AC(__anim_map *self, const s32 &key);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" ANIMDATA *HuSprAnimRead(void *data);
extern "C" void HuSprAnimLock(ANIMDATA *anim);
extern "C" void HuSprTexLoad(ANIMDATA *anim, s16 bmp, s16 texMap, s32 wrapS, s32 wrapT, s32 filter);
struct AnimCache {
    __anim_map entries;
    __iterator find(const s32 &key) { return fn_1_104D4(&entries, key); }
    __iterator end() { return entries.end(); }
    ANIMDATA *&operator[](const s32 &key) { return fn_1_103AC(&entries, key).second; }
};
extern "C" AnimCache *lbl_1_bss_F0;
inline AnimCache *animCache()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_F0;
}
inline __anim_entry &__anim_of(const __iterator &p)
{
    return static_cast<__anim_map::node *>(const_cast<__node_base *>(p.position))->value;
}
inline ANIMDATA *readAnim(s32 id)
{
    AnimCache *cache = animCache();
    __iterator position = cache->find(id);
    if (!(position == cache->end())) {
        return __anim_of(position).second;
    }
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, 2));
    (*cache)[id] = anim;
    HuSprAnimLock(anim);
    return anim;
}
extern "C" void fn_1_101E8(s32 id, s32 bitmap, s32 texMap, s32 wrapS, s32 wrapT)
{
    ANIMDATA *anim = readAnim(id);
    s32 index = bitmap < 0 ? 0 : (bitmap >= anim->bmpNum ? anim->bmpNum - 1 : bitmap);
    HuSprTexLoad(anim, index, texMap, wrapS, wrapT, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

M781VEC *fn_1_10330(M781VEC *thisP, s16 del)
{
    if (thisP != 0) {
        void **p1 = &thisP->data;
        void **end = p1;
        void **p2;
        void **end2;

        if (*end != 0) {
            p2 = &thisP->data;
            end2 = p2;
            fn_1_105E0((SPRCACHE *)thisP, (SPRNODE *)*end2);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Key comparators (std::less<int>) called through key_comp(). */
#pragma dont_inline off
static u8 SprCmp1(u8 *self, s32 *a, s32 *b)
{
    u8 *volatile s = self;

    return *a < *b;
}

static u8 SprCmp2(u8 *self, s32 *a, s32 *b)
{
    u8 *volatile s = self;
    u8 *volatile t = s;

    return *a < *b;
}
#pragma dont_inline reset

#pragma dont_inline off
/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_103AC {
extern "C" __int_map::node *fn_1_10A8C(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_103AC(__int_map *self, const s32 &key)
{
    __int_map::node *before = 0;
    __int_map::node *parent = reinterpret_cast<__int_map::node *>(&self->node_root.second());
    __int_map::node *p = static_cast<__int_map::node *>(self->root());
    bool left = true;
    bool first = true;
    while (p) {
        parent = p;
        if (self->comp()(key, p->value)) {
            p = static_cast<__int_map::node *>(p->left);
            left = true;
        } else {
            before = parent;
            p = static_cast<__int_map::node *>(p->right);
            left = false;
            first = false;
        }
    }
    if (!before || self->comp()(before->value, key)) {
        return fn_1_10A8C(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_104D4 {
extern "C" __iterator fn_1_104D4(__int_map *self, const s32 &key)
{
    __node_base *p = self->root();
    __node_base *found = reinterpret_cast<__node_base *>(&self->node_root.second());
    while (p) {
        if (!self->comp()(static_cast<__int_map::node *>(p)->value, key)) {
            found = p;
            p = p->left;
        } else {
            p = p->right;
        }
    }
    if (found == reinterpret_cast<__node_base *>(&self->node_root.second())
        || self->comp()(key, static_cast<__int_map::node *>(found)->value)) {
        return self->end();
    }
    return found;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_105E0(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_105E0(m, (c)->right); \
    } \
    fn_1_10A48(m); \
    fn_1_10C80(m, &(c)->pair); \
    fn_1_10C58(fn_1_10A40(m), (c), 1);

#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_10A48(m); \
    fn_1_10A40(m); \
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
    fn_1_10C54(m); \
    fn_1_10C50(&m->root); \
    OpDelete(a);

/* Frees a subtree (post order). The caller checks for null. */
#pragma cplusplus on
namespace std {
namespace __fn_1_105E0 {
struct Element {
    s32 key;
    void *data;
};
struct TreeNode {
    TreeNode *left;
    TreeNode *right;
    u32 parent;
    Element value;
};
struct Tree {
    u32 count;
    TreeNode *root;
};
extern "C" void *fn_1_10A48(Tree *self);
extern "C" void *fn_1_10A40(Tree *self);
extern "C" void fn_1_10C80(void *allocator, Element *element);
extern "C" void fn_1_10C58(void *allocator, TreeNode *node, u32 count);
extern "C" void *fn_1_10C54(Tree *self);
extern "C" void *fn_1_10C50(TreeNode **root);
extern "C" void fn_1_105E0(Tree *self, TreeNode *node);
inline void destroyElement(void *, Element *element) { element->~Element(); }
inline void deallocateNode(void *, TreeNode *node, u32) { STD_DELETE(node); }
inline void destroy3(Tree *self, TreeNode *node)
{
    if (node->left) {
        fn_1_105E0(self, node->left);
    }
    if (node->right) {
        fn_1_105E0(self, node->right);
    }
    fn_1_10C80(fn_1_10A48(self), &node->value);
    fn_1_10C58(fn_1_10A40(self), node, 1);
}
inline void destroy2(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy3(self, node->left);
    }
    if (node->right) {
        destroy3(self, node->right);
    }
    destroyElement(fn_1_10A48(self), &node->value);
    deallocateNode(fn_1_10A40(self), node, 1);
}
inline void destroy1(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy2(self, node->left);
    }
    if (node->right) {
        destroy2(self, node->right);
    }
    destroyElement(fn_1_10C54(self), &node->value);
    deallocateNode(fn_1_10C50(&self->root), node, 1);
}
extern "C" void fn_1_105E0(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy1(self, node->left);
    }
    if (node->right) {
        destroy1(self, node->right);
    }
    destroyElement(self, &node->value);
    deallocateNode(&self->root, node, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void *fn_1_10A40(void *p)
{
    return (u8 *)p + 4;
}

void fn_1_10A48(void *a)
{
}

M781TREE *fn_1_10A4C(M781TREE *thisP, u8 *flag, u8 *flag2)
{
    void **end;
    void ***head;

    thisP->begin = 0;
    thisP->end = 0;
    thisP->flag = *flag;
    end = &thisP->end;
    head = &thisP->head;
    *head = end;
    return thisP;
}

/* Allocates a node under `parent`, links it and rebalances. */
#pragma cplusplus on
namespace std {
namespace __fn_1_10A8C {
extern "C" char lbl_1_data_453[];
extern "C" void fn_1_68F4(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_438[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_453> __map_lbl_1_data_453;
extern "C" __map_lbl_1_data_453::node *fn_1_10A8C(__map_lbl_1_data_453 *self, __map_lbl_1_data_453::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_438);
    }
    __map_lbl_1_data_453::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_68F4(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void *fn_1_10BF4(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_F0 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_10C50(void *a)
{
}

void fn_1_10C54(void *a)
{
}

void fn_1_10C58(void *unused, void *ptr, s32 n)
{
    OpDelete(ptr);
}

void fn_1_10C80(void *alloc, void *p)
{
}

/* operator new: heap 0 for mode 0, otherwise heap 2. */
void *fn_1_10C84(s32 size)
{
    void *p;

    switch (lbl_1_rodata_3B8) {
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

#pragma dont_inline on
/* Creates the operator new heap on first use. */
void fn_1_10D08(void)
{
    if (lbl_1_bss_F8 == 0) {
        s32 size = lbl_1_rodata_10;
        void *mem;

        switch (lbl_1_rodata_3B8) {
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
            void *m1;

            m1 = mem;
            m2 = m1;
            lbl_1_bss_F8 = fn_1_11200(m2, size);
        }
    }
}
#pragma dont_inline reset


void fn_1_10DD4(void *obj, void *dtor, void **node)
{
    node[0] = lbl_1_bss_100;
    node[1] = dtor;
    node[2] = obj;
    lbl_1_bss_100 = node;
}

/* Static destructor: runs the global destructor chain. */
void fn_1_10DFC(void)
{
    void **node;

    while ((node = lbl_1_bss_100) != 0) {
        lbl_1_bss_100 = (void **)node[0];
        ((void (*)(void *, s32))node[1])(node[2], -1);
    }
}

#pragma optimization_level 4
#pragma push
#pragma optimization_level reset
asm u8 fn_1_10E5C(M781DELEGATE *m)
{
    nofralloc
    lwz r5, 0(r3)
    lwz r6, 4(r3)
    lwz r7, 8(r3)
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
#pragma pop

#pragma dont_inline on
asm u8 fn_1_10E8C(M781DELEGATE *a, M781DELEGATE *b)
{
    nofralloc
    lwz r5, 0(r3)
    lwz r6, 0(r4)
    lwz r7, 4(r3)
    lwz r8, 4(r4)
    lwz r9, 8(r3)
    lwz r10, 8(r4)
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
#pragma optimization_level reset

/* Member call thunks. */
asm void fn_1_10EC8(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r3, r3, r0
    blt lbl_skip
    lwzx r12, r3, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r3, r3, r0
lbl_skip:
    mtctr r12
    bctr
}

asm void fn_1_10EFC(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r4, r4, r0
    blt lbl_skip
    lwzx r12, r4, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r4, r4, r0
lbl_skip:
    mtctr r12
    bctr
}

/* Calls the member function pointer {adj. */
asm void __ptmf_scall(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r3, r3, r0
    cmpwi r11, 0
    blt lbl_skip
    lwzx r12, r3, r12
    lwzx r12, r12, r11
lbl_skip:
    mtctr r12
    bctr
}


asm void fn_1_10F58(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r4, r4, r0
    cmpwi r11, 0
    blt lbl_skip
    lwzx r12, r4, r12
    lwzx r12, r12, r11
lbl_skip:
    mtctr r12
    bctr
}

/* Binds a ptmf to an object adjustment. */
M781DELEGATE *fn_1_10F80(s32 adj, M781DELEGATE *src, M781DELEGATE *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}

#pragma dont_inline on
void *OpNew(u32 size)
{
    void *ptr;

    if (lbl_1_bss_F8 == 0) {
        fn_1_10D08();
    }
    ptr = fn_1_113F0(lbl_1_bss_F8, size);
    (ptr != 0) ? (void)0 : __msl_assertion_failed((char *)lbl_1_data_470, (char *)lbl_1_data_47C, 0x20);
    return ptr;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_11024(u32 size)
{
    void *ptr;

    if (lbl_1_bss_F8 == 0) {
        fn_1_10D08();
    }
    ptr = fn_1_113F0(lbl_1_bss_F8, size);
    (ptr != 0) ? (void)0 : __msl_assertion_failed((char *)lbl_1_data_470, (char *)lbl_1_data_47C, 0x20);
    return ptr;
}
#pragma dont_inline reset

#pragma dont_inline on
void OpDelete(void *ptr)
{
    (lbl_1_bss_F8 != 0) ? (void)0 : __msl_assertion_failed((char *)lbl_1_data_484, (char *)lbl_1_data_47C, 0x26);
    fn_1_11250(lbl_1_bss_F8, ptr);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_11108(void *ptr)
{
    (lbl_1_bss_F8 != 0) ? (void)0 : __msl_assertion_failed((char *)lbl_1_data_484, (char *)lbl_1_data_47C, 0x26);
    fn_1_11250(lbl_1_bss_F8, ptr);
}
#pragma dont_inline reset

/* Takes a block from the free list: splits it when the remainder can hold a header. */
void *fn_1_1116C(OPHEAP *h, HEAPBLK *blk, s32 size)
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


#pragma dont_inline on
OPHEAP *fn_1_11200(void *mem, s32 size)
{
    OPHEAP *h = mem;

    size -= 0xC;
    fn_1_11378(h, (u8 *)h + 0xC, size);
    return h;
}
#pragma dont_inline reset


#pragma dont_inline on
/* Frees a block and merges it with free neighbours. */
typedef struct M781Blk_s M781BLK;

struct M781Blk_s {
    /* 0x00 */ M781BLK *prev;
    /* 0x04 */ M781BLK *next;
    /* 0x08 */ M781BLK *nextFree;
    /* 0x0C */ s32 size;
    /* 0x10 */ u8 pad[0x10];
};

typedef struct M782Heap_s {
    /* 0x00 */ M781BLK *freeHead;
    /* 0x04 */ M781BLK *last;
    /* 0x08 */ s32 count;
} M781HEAP;

void fn_1_11250(OPHEAP *h, void *p)
{
    M781BLK *b0;
    M781BLK *blk;
    M781BLK *prev;
    M781BLK *next;

    if (p == 0) {
        return;
    }
    b0 = (M781BLK *)((u8 *)p - 0x20);
    blk = b0;
    blk->size = -blk->size;
    blk->nextFree = ((M781HEAP *)h)->freeHead;
    ((M781HEAP *)h)->freeHead = blk;
    prev = blk->prev;
    if (prev->size > 0 && prev > blk) {
        blk->size += prev->size;
        blk->prev = prev->prev;
        prev->prev->next = blk;
        fn_1_11334((OPHEAP *)((M781HEAP *)h), (HEAPBLK *)prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_11334((OPHEAP *)((M781HEAP *)h), (HEAPBLK *)blk);
    }
}
#pragma dont_inline reset


#pragma dont_inline on
/* Unlinks a block from the free list. */
void fn_1_11334(OPHEAP *h, HEAPBLK *blk)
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


/* Heap init: one free block covering the 0x20 aligned part of [base, base + size). */
void fn_1_11378(OPHEAP *h, void *base0, s32 size)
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


#pragma dont_inline on
void *fn_1_113F0(OPHEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_1116C(h, fn_1_11458(h, n), n);
}
#pragma dont_inline reset


/* First fit search of the free list. */
HEAPBLK *fn_1_11458(OPHEAP *h, s32 size)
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


/* Orbits: pitch around the camera's right axis, then yaw around world Y. */
void fn_1_114B0(M781LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_11894(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, lbl_1_rodata_430 * pitch);
    PSMTXRotRad(my, 'Y', lbl_1_rodata_430 * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

/* Sets the camera pitch to an absolute angle (degrees). */
#pragma dont_inline off
void fn_1_11574(M781LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_11894(look, &x, &y, &z);
    pitch = lbl_1_rodata_430 * pitch;
    xx = z.x * z.x;
    zz = z.z * z.z;
    pitch = pitch - atan2(-z.y, sqrt(xx + zz));
    PSMTXRotAxisRad(m, &x, pitch);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}
#pragma dont_inline reset

/* Rolls the up vector around the view direction. */
void fn_1_117CC(M781LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, lbl_1_rodata_430 * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}

/* Levels the camera: up = forward x right with right flattened to the ground plane. */
void fn_1_11838(M781LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_11894(look, &x, &y, &z);
    x.y = lbl_1_rodata_450;
    PSVECCrossProduct(&z, &x, &look->up);
}

/* Camera basis (rows of the view matrix) into x, y, z. */
void fn_1_11894(M781LOOK *look, Vec *x, Vec *y, Vec *z)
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

#pragma dont_inline on
/* Camera to world matrix. */
void fn_1_1193C(M781LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}

/* Moves the camera by v given in view space. */
void fn_1_11990(M781LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_119F8(look, &d);
}

/* Translates position and target by d. */
void fn_1_119F8(M781LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}

/* Default look: at (0, 0, 5000) looking at the origin, up = +Y. */
void fn_1_11A4C(M781LOOK *look)
{
    look->up.x = lbl_1_rodata_450;
    look->up.y = lbl_1_rodata_454;
    look->up.z = lbl_1_rodata_450;
    look->pos.x = lbl_1_rodata_450;
    look->pos.y = lbl_1_rodata_450;
    look->pos.z = lbl_1_rodata_458;
    look->target.x = lbl_1_rodata_450;
    look->target.y = lbl_1_rodata_450;
    look->target.z = lbl_1_rodata_450;
}
#pragma dont_inline reset


#pragma dont_inline off
static f32 M781_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}

static f32 M781_Min2(f32 a, f32 b)
{
    return M781_Min1(a, b);
}

static f32 M781_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}

static f32 M781_Max2(f32 a, f32 b)
{
    return M781_Max1(a, b);
}
#pragma dont_inline reset

/* Moves the camera to pos, dragging the target along. */
void fn_1_11AE0(M781LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}

/* Moves the camera to lerp(a, b, t), dragging the target along. */
void fn_1_11B4C(M781LOOK *look, Vec *a, Vec *b, f32 t)
{
    Vec q;
    Vec p;
    Vec d;

    PSVECScale(a, &q, lbl_1_rodata_454 - t);
    PSVECScale(b, &p, t);
    PSVECAdd(&q, &p, &p);
    PSVECSubtract(&p, &look->pos, &d);
    look->pos.x = p.x;
    look->pos.y = p.y;
    look->pos.z = p.z;
    PSVECAdd(&look->target, &d, &look->target);
}

void fn_1_11C04(M781CAMENT *e, u16 bit)
{
    Hu3DCameraPosSetV(bit, &e->a, &e->b, &e->c);
}

void fn_1_11C44(M781CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}

void fn_1_11C84(M781LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}

/* Runs the camera solver over a list of targets; returns its result. */
f32 fn_1_11CBC(M781LOOK *look, void *b, M781GVEC *list)
{
    M781SOLVE s;
    M781SOLVE *sp = &s;
    M781GVEC *va = &sp->a;
    M781GVEC *va2 = va;
    M781GVEC *vb;
    M781GVEC *vb2;
    f32 res;

    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_120B0(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        OpDelete(d);
    }
    fn_1_138E8(&s.a, 0);
    return res;
}

M781SOLVE *fn_1_11D88(M781SOLVE *s, s16 del)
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
                fn_1_138E8(&s->a, 0);
            }
        }
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}

/* Vector buffer owners: free the buffer, then the object itself. */
M781INTVEC *fn_1_11E54(M781INTVEC *thisP, s16 del)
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

M781INTVEC *fn_1_11EE8(M781INTVEC *thisP, s16 del)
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

/* Single target version of fn_1_11CBC. */
f32 fn_1_11F74(M781LOOK *look, void *b, void *target)
{
    M781SOLVE s;
    M781GVEC list;
    M781GVEC *lp = &list;
    M781GVEC *lp2;
    M781SOLVE *sp;
    M781GVEC *va;
    M781GVEC *va2;
    M781GVEC *vb;
    M781GVEC *vb2;
    f32 ret;
    f32 res2;
    f32 res;
    void *d2;
    void *d;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_12E48(lp2, 1, (s32 *)&target);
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
    fn_1_120B0(&s, look, b, &list);
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;

        OpDelete(d);
    }
    fn_1_138E8(&s.a, 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;

        OpDelete(d2);
    }
    return ret;
}

/* Builds the solver state for a look and target list; runs the passes when the list is non-empty. */
void fn_1_120B0(M781SOLVE *s, M781LOOK *look, void *b, M781GVEC *arr)
{
    if (fn_1_12140(s, look, arr) > 0) {
        fn_1_12308(s, b);
        fn_1_124A8(s);
        fn_1_12780(s);
        fn_1_12854(s, b);
        fn_1_12B64(s, look);
    }
}

/* Collects the sphere centers and radii into the solver and moves them into view space. */
s32 fn_1_12140(M781SOLVE *s, M781LOOK *look, M781GVEC *arr)
{
    f32 r;
    M781SPHERE **volatile ptmp;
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
    M781SPHERE *sp;
    M781SPHERE ***pd;
    M781SPHERE **pp;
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
    fn_1_1388C(&s->a);
    s->b.count = 0;
    fn_1_13668(&s->a, cnt);
    fn_1_12F40(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M781SPHERE ***)&arr->data;
        ptmp = (M781SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_49C) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_13074(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        VecInsert((M781INTVEC *)&s->b, (s32 *)dstB, 1, (s32 *)&r);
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

/* Nearest depth over all spheres (z minus radius), then the projection factors of the layout. */
#pragma cplusplus on
namespace std {
namespace __fn_1_12308 {
extern "C" double tan(double x);
extern "C" const f32 lbl_1_rodata_4A0; /* one half */
template <class T> inline T cameraMin(T first, T second) { return first < second ? first : second; }
struct CameraPerspective {
    f32 width;
    f32 height;
    f32 marginLeft;
    f32 marginRight;
    f32 marginTop;
    f32 marginBottom;
    f32 fovRadians;
};
template <class T> struct CameraList {
    u32 capacity;
    u32 count;
    T *data;
    u32 size() const { return count; }
    T *&storage_ref() { return data; }
    T &operator[](u32 index) { return storage_ref()[index]; }
};
/* The library keeps vectors of words in one shared class. */
struct FloatList {
    CameraList<u32> words;
    f32 &operator[](u32 index) { return reinterpret_cast<f32 &>(words[index]); }
};
struct CameraFitter {
    f32 distance;
    f32 view[3][4];
    CameraList<__vec3> centers;
    FloatList radii;
    f32 targetDepth;
    f32 aspect;
    f32 halfFovTangent;
    f32 horizontalSlope;
    f32 verticalSlope;
};
extern "C" void fn_1_12308(CameraFitter *self, CameraPerspective *perspective)
{
    s32 centerCount = self->centers.size();
    self->targetDepth = self->centers[0].z - self->radii[0];
    for (s32 index = 1; index < centerCount; ++index) {
        self->targetDepth = cameraMin(self->targetDepth, self->centers[index].z - self->radii[index]);
    }
    self->aspect = perspective->width / perspective->height;
    self->halfFovTangent = tan(perspective->fovRadians * lbl_1_rodata_4A0);
    self->horizontalSlope = self->aspect * (self->halfFovTangent *
        ((perspective->width - (perspective->marginLeft + perspective->marginRight)) / perspective->width));
    self->verticalSlope = self->halfFovTangent *
        ((perspective->height - (perspective->marginTop + perspective->marginBottom)) / perspective->height);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Bounding box (in view space at the nearest depth) of all spheres. */
#pragma optimization_level 0
#pragma optimization_level reset
#pragma cplusplus on
namespace std {
namespace __fn_1_124A8 {
struct Vec3 {
    f32 x;
    f32 y;
    f32 z;
};
template <class T> struct __span {
    u32 capacity;
    u32 size_;
    T *data;
    T *&storage() { return data; }
    u32 size() const { return size_; }
    T &operator[](u32 index) { return storage()[index]; }
};
struct __float_span : __span<u32> {
    f32 &operator[](u32 index) { return reinterpret_cast<f32 &>(__span<u32>::operator[](index)); }
};
struct CameraFitter {
    f32 distance;
    f32 view[3][4];
    __span<Vec3> centers;
    __float_span radii;
    f32 targetDepth;
    f32 aspect;
    f32 halfFovTangent;
    f32 horizontalSlope;
    f32 verticalSlope;
    f32 left;
    f32 right;
    f32 top;
    f32 bottom;
};
template <class T> inline T cameraMin(T first, T second) { return first < second ? first : second; }
template <class T> inline T cameraMax(T first, T second) { return first > second ? first : second; }
extern "C" void fn_1_124A8(CameraFitter *self)
{
    s32 centerCount = self->centers.size();
    self->left = self->centers[0].x;
    self->right = self->centers[0].x;
    self->top = self->centers[0].y;
    self->bottom = self->centers[0].y;
    for (s32 index = 0; index < centerCount; ++index) {
        Vec3 &center = self->centers[index];
        f32 depth = center.z - self->targetDepth;
        if (!(depth < 0.0f)) {
            f32 horizontalRadius = self->horizontalSlope * depth + self->radii[index];
            f32 verticalRadius = self->verticalSlope * depth + self->radii[index];
            self->left = cameraMin(self->left, center.x - horizontalRadius);
            self->right = cameraMax(self->right, center.x + horizontalRadius);
            self->top = cameraMax(self->top, center.y + verticalRadius);
            self->bottom = cameraMin(self->bottom, center.y - verticalRadius);
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma optimization_level 0
#pragma optimization_level reset

/* Scale needed on each axis; the larger one is the solver result (the camera distance). */
void fn_1_12780(M781SOLVE *s)
{

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M781_Max2(s->sx, s->sy);
}


#pragma dont_inline off
static f32 M781_Clamp01(f32 x)
{
    if (x < 0.0f) {
        return 0.0f;
    }
    if (x > 1.0f) {
        return 1.0f;
    }
    return x;
}

/* Pads the box to the layout aspect ratio (split by the bias values) and adds the layout margins. */
void fn_1_12854(M781SOLVE *s, void *b)
{
#define vp ((M781VPORT *)b)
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
        k = M781_Clamp01(vp->biasY);
        s->ymax = s->ymax + (1.0 - k) * extra;
        s->ymin = s->ymin - k * extra;
    } else if (s->sy > s->sx) {
        f32 extra;
        f32 k;

        s->sy = s->ymax - s->ymin;
        s->sx = s->sy * (mx / my);
        extra = s->sx - (s->xmax - s->xmin);
        k = M781_Clamp01(vp->biasX);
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

/* Final look: target at the box center and nearest depth, camera result units in front, back to world space. */
void fn_1_12B64(M781SOLVE *s, M781LOOK *look)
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

/* Default screen layout: 576 x 480, margins 16 / 40, fov pi / 4, bias 0.5. */
void fn_1_12C2C(M781VPORT *vp)
{
    vp->w = lbl_1_rodata_4B0;
    vp->h = lbl_1_rodata_4B4;
    vp->mLeft = lbl_1_rodata_4B8;
    vp->mRight = lbl_1_rodata_4B8;
    vp->mTop = lbl_1_rodata_4BC;
    vp->mBottom = lbl_1_rodata_4BC;
    vp->fov = lbl_1_rodata_4C0;
    vp->biasX = lbl_1_rodata_4A0;
    vp->biasY = lbl_1_rodata_4A0;
}

/* Applies the layout fov (radians to degrees) and aspect to a camera, keeping its clip planes. */
void fn_1_12CC0(M781VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_4C4 * v->fov, near, far, v->w / v->h);
}

/* Reads the camera fov into the layout, converted to radians. */
void fn_1_12D38(M781VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_4C8 * v->fov;
}

void *fn_1_12D90(void *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            fn_1_138E8(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_12DF0(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_138E8(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* vector<T*>(n, value): n copies of *valp. */
#pragma cplusplus on
namespace std {
namespace __fn_1_12E48 {
extern "C" char lbl_1_data_4AD[];
extern "C" char lbl_1_data_498[];
extern "C" void fn_1_12E48(__vector<u32, lbl_1_data_4AD> *self, u32 count, const u32 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_498);
        }
        self->storage_ref() = self->allocator_ref().allocate(count);
        self->capacity_ref() = self->size_ = count;
        u32 *out;
        u32 remaining = count;
        out = self->storage_ref();
        for (; remaining != 0; ++out, --remaining) {
            *out = value;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* vector<float>::reserve(n); the elements are moved as plain words. */
#pragma cplusplus on
namespace std {
namespace __fn_1_12F40 {
extern "C" char lbl_1_data_4AD[];
extern "C" char lbl_1_data_4E4[];
extern "C" void fn_1_12F40(__vector<u32, lbl_1_data_4AD> *self, u32 count)
{
    if (count <= self->capacity_ref()) {
        return;
    }
    if (count > self->max_size()) {
        __msl_error(lbl_1_data_4E4);
    }
    u32 *old = self->storage_ref();
    self->storage_ref() = self->allocator_ref().allocate(count);
    if (old) {
        copy(old, old + self->size_, self->storage_ref());
        self->allocator_ref().deallocate(old, self->capacity_ref());
    }
    self->capacity_ref() = count;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* vector<Vec>::insert(pos, n, value) from the MSL headers. */
#pragma cplusplus on
namespace std {
namespace __fn_1_13074 {
extern "C" char lbl_1_data_4AD[];
extern "C" char lbl_1_data_4C7[];
extern "C" void fn_1_13074(__vector<__vec3, lbl_1_data_4AD> *self, __vec3 *position, u32 count, const __vec3 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_4C7);
        }
        if (self->size_ + count <= self->capacity()) {
            __vec3 *last = self->end();
            u32 tail = last - position;
            const __vec3 *source = &value;
            if (count > tail) {
                __vec3 *out = last;
                while (count > tail) {
                    self->allocator_ref().construct(out, value);
                    ++out;
                    --count;
                    ++self->size_;
                }
                __vec3 *in = position;
                while (in < last) {
                    self->allocator_ref().construct(out, *in);
                    ++in;
                    ++out;
                    ++self->size_;
                }
            } else {
                __vec3 *in = last - count;
                __vec3 *out = last;
                while (in < last) {
                    self->allocator_ref().construct(out, *in);
                    ++in;
                    ++out;
                    ++self->size_;
                }
                if (last - (tail - count) <= source && source < last) {
                    source += count;
                }
                copy_backward(position, position + (tail - count), last);
            }
            fill_n(position, count, *source);
        } else {
            __vector<__vec3, lbl_1_data_4AD> temporary(self->allocator_ref());
            u32 newSize = self->size_ + count;
            u32 newCapacity = self->capacity_ref() != 0 ? self->capacity_ref() : 1;
            while (newSize > newCapacity) {
                if (newCapacity < limit / 2) {
                    newCapacity *= 2;
                } else {
                    newCapacity = limit;
                }
            }
            temporary.storage_ref() = temporary.allocator_ref().allocate(newCapacity);
            temporary.capacity_ref() = newCapacity;
            __vec3 *out = temporary.storage_ref();
            __vec3 *in = self->begin();
            __vec3 *last = self->end();
            while (in < position) {
                temporary.allocator_ref().construct(out, *in);
                ++in;
                ++out;
                ++temporary.size_;
            }
            while (count != 0) {
                temporary.allocator_ref().construct(out, value);
                ++out;
                --count;
                ++temporary.size_;
            }
            while (in < last) {
                temporary.allocator_ref().construct(out, *in);
                ++in;
                ++out;
                ++temporary.size_;
            }
            temporary.swap(*self);
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* vector<Vec>::reserve(n). */
#pragma cplusplus on
namespace std {
namespace __fn_1_13668 {
extern "C" char lbl_1_data_4AD[];
extern "C" char lbl_1_data_4E4[];
extern "C" void fn_1_13668(__vector<__vec3, lbl_1_data_4AD> *self, u32 count)
{
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_4E4);
        }
        __vector<__vec3, lbl_1_data_4AD> temporary(self->allocator_ref());
        temporary.data_ = temporary.allocator_ref().allocate(count);
        temporary.capacity_ref() = count;
        __vec3 *out = temporary.storage_ref();
        __vec3 *first = self->begin();
        __vec3 *last = self->end();
        while (first < last) {
            temporary.allocator_ref().construct(out, *first);
            ++first;
            ++out;
            ++temporary.size_;
        }
        temporary.swap(*self);
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline off
/* Element destructor of a trivial type: nothing to do, but the original keeps the pointer in a register. */
static Vec *M781_VecDtor(Vec *x)
{
    return x;
}

/* vector<Vec>::clear (Vec has no destructor). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1388C {
extern "C" void fn_1_1388C(__vector<__vec3> *self)
{
    __vec3 *first = self->storage_ref();
    __vec3 *last = first + self->size_;
    while (last > first) {
        self->allocator_ref().destroy(--last);
    }
    self->size_ = 0;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


/* vector<Vec> dtor shape: clear, free the buffer, free the object. */
#pragma cplusplus on
namespace std {
namespace __fn_1_138E8 {
extern "C" __vector<__vec3> *fn_1_138E8(__vector<__vec3> *self, s16 flags)
{
    if (self) {
        self->clear();
        if (self->storage_ref()) {
            self->allocator_ref().deallocate(self->storage_ref(), self->capacity_ref());
        }
        if (flags > 0) {
            STD_DELETE(self);
        }
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline off
/* Sets the look from a pose: up = view Y axis, target = pos minus the view Z axis. */
void fn_1_1398C(M781LOOK *look, M781POSE *pose)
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

/* Pose of a look. */
void fn_1_13A2C(M781LOOK *look, M781POSE *pose)
{
    Mtx m;

    fn_1_1193C(look, m);
    pose->pos.x = look->pos.x;
    pose->pos.y = look->pos.y;
    pose->pos.z = look->pos.z;
    C_QUATMtx(&pose->q, m);
}

/* Blends two poses (slerp for the orientation, lerp for the position) into a look. */
void fn_1_13A90(M781LOOK *out, M781POSE *a, M781POSE *b, f32 t)
{
    Mtx m;
    Quaternion q;
    Vec p;
    Vec s1;
    Vec s2;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_50C - t);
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
#pragma dont_inline reset

/* MATCH HACK */
static inline void M781_PoseBlendInl(M781LOOK *out, M781POSE *a, M781POSE *b, f32 t)
{
    Mtx m;
    Vec s1;
    Vec s2;
    Vec p;
    Quaternion q;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_50C - t);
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

/* Blends two looks. */
void fn_1_13BA0(M781LOOK *out, M781LOOK *a, M781LOOK *b, f32 t)
{
    M781POSE pa;
    M781POSE pb;

    fn_1_13A2C(a, &pa);
    fn_1_13A2C(b, &pb);
    M781_PoseBlendInl(out, &pa, &pb, t);
}

/* Camera focus node ctor. */
M781FOCUS *fn_1_13D10(M781FOCUS *p, s32 v)
{
    p->val = v;
    p->flagA = 1;
    p->flagB = 1;
    fn_1_14178(p);
    p->w = lbl_1_rodata_510;
    return p;
}

/* Focus node copy ctor. */
M781FOCUS *fn_1_13D88(M781FOCUS *p, M781FOCUS *src)
{
    fn_1_13EFC(p, src);
    fn_1_14178(p);
    return p;
}

/* Focus node ctor from a position and weight (f32 x, y, z, w). */
M781FOCUS *fn_1_13DCC(M781FOCUS *p, f32 *v, s32 val)
{
    p->val = val;
    p->flagA = 1;
    p->flagB = 1;
    p->pos.x = v[0];
    p->pos.y = v[1];
    p->pos.z = v[2];
    p->w = v[3];
    fn_1_14178(p);
    return p;
}

/* Focus node ctor from a position (default weight). */
M781FOCUS *fn_1_13E60(M781FOCUS *p, Vec *v, s32 val)
{
    p->val = val;
    p->flagA = 1;
    p->flagB = 1;
    p->pos.x = v->x;
    p->pos.y = v->y;
    p->pos.z = v->z;
    fn_1_14178(p);
    p->w = lbl_1_rodata_510;
    return p;
}

/* Copies a focus node (position, weight, value and flags). */
void fn_1_13EFC(M781FOCUS *dst, M781FOCUS *src)
{
    dst->pos.x = src->pos.x;
    dst->pos.y = src->pos.y;
    dst->pos.z = src->pos.z;
    dst->w = src->w;
    dst->val = src->val;
    dst->flagA = (u8)src->flagA;
    dst->flagB = (u8)src->flagB;
}

void fn_1_13F64(f32 *dst, f32 *src)
{
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
}

void fn_1_13F88(f32 *dst, f32 *src)
{
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
}

void fn_1_14220(M781FOCUS *p)
{
    p->flagB = 1;
}

/* Camera motion ctor: loads motion data `dataNum`, binds it to camera `bit`. */
M781CAMMOTION *fn_1_14234(M781CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_1AEF0(&thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_540;
    thisP->base.vtbl = (void **)(lbl_1_data_540 + 8);
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_1435C(thisP, bit);
    fn_1_1F2BC((M781MODEL *)thisP, 0x40000002);
    return thisP;
}

M781CAMMOTION *fn_1_142CC(M781CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_540;
        thisP->base.vtbl = (void **)(lbl_1_data_540 + 8);
        Hu3DMotionKill(thisP->motion);
        fn_1_1AFCC(&thisP->base, 0);
        if (thisP != 0) {
            fn_1_1F274((M781MODEL *)thisP, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_1435C(M781CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_1F274((M781MODEL *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_1F650((M781MODEL *)thisP, 0);
    fn_1_20418((M781MODEL *)thisP, lbl_1_rodata_518, 1);
}

void fn_1_143E8(M781CAMMOTION *thisP, u16 bit)
{
    s16 m;

    if ((u8)fn_1_14498(thisP)) {
        m = (s16)(s32)((M781MODEL *)thisP)->id;
        Hu3DCameraMotionOn(m, bit);
    }
}

void fn_1_14444(M781CAMMOTION *thisP)
{
    s16 m;

    if ((u8)fn_1_14498(thisP)) {
        m = (s16)(s32)((M781MODEL *)thisP)->id;
        Hu3DCameraMotionOff(m);
    }
}

s32 fn_1_14498(M781CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}

/* Progress of the camera motion (time / length), 0 when there is none. */
f32 fn_1_144CC(M781CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return lbl_1_rodata_51C;
    }
    return fn_1_20290((M781MODEL *)thisP) / fn_1_2037C((M781MODEL *)thisP);
}

/* Releases the model once the motion is done. */
void fn_1_14544(M781CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_205C0((M781MODEL *)thisP)) {
        fn_1_1F274((M781MODEL *)thisP, -1);
    }
}

M781MODEL *fn_1_145B4(M781MODEL *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1F274(thisP, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

asm void fn_1_145A4(void)
{
    nofralloc
    subi r3, r3, 4
    b fn_1_14544
}

asm void fn_1_145AC(void)
{
    nofralloc
    subi r3, r3, 4
    b fn_1_142CC
}

#pragma dont_inline on
/* Focus node dtor: unlinks it from the list, frees it when del > 0. */
void *fn_1_13FA4(void *p, s16 del)
{
    if (p != 0) {
        fn_1_14198(p);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Collects every flagged focus node whose value equals id into the vector. */
void fn_1_13FF8(M781INTVEC *vec, s32 id)
{
    M781FOCUS *n;
    s32 **pd;
    s32 *end;

    n = lbl_1_bss_108;
    while (n != 0) {
        if (n->flagA && n->val == id) {
            pd = &vec->data;
            end = *pd + vec->count;
            VecInsert(vec, end, 1, (s32 *)&n);
        }
        n = n->next;
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* Same as fn_1_13FF8 for the nodes with flagB set. */
void fn_1_140B8(M781INTVEC *vec, s32 id)
{
    M781FOCUS *n;
    s32 **pd;
    s32 *end;

    n = lbl_1_bss_108;
    while (n != 0) {
        if (n->flagB && n->val == id) {
            pd = &vec->data;
            end = *pd + vec->count;
            VecInsert(vec, end, 1, (s32 *)&n);
        }
        n = n->next;
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* Pushes the node on the free list. */
void fn_1_14178(M781FOCUS *p)
{
    p->next = lbl_1_bss_108;
    lbl_1_bss_108 = p;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Unlinks a node from the focus list. */
void fn_1_14198(M781FOCUS *p)
{
    M781FOCUS **link = &lbl_1_bss_108;

    while (*link != p) {
        link = &(*link)->next;
    }
    *link = p->next;
}

void fn_1_141D4(M781FOCUS *p, s32 v)
{
    p->val = v;
}

/* Clears the flagA bit (node no longer collected). */
void fn_1_141E4(M781FOCUS *p)
{
    p->flagA = 0;
}
#pragma dont_inline reset

void fn_1_141F8(M781FOCUS *p)
{
    p->flagA = 1;
}

void fn_1_1420C(M781FOCUS *p)
{
    p->flagB = 0;
}

#pragma dont_inline on
/* Char motion wrapper ctor: model ctor, then an empty motion cache. */
M781CHAR *fn_1_1460C(M781CHAR *c, s32 id, s32 arg)
{
    fn_1_1EFFC((M781MODEL *)c, id, arg);
    c->id = id;
    {
        M781INTVEC *m1 = &c->motions;
        M781INTVEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    CharMotionDataClose((s16)c->id);
    return c;
}
#pragma dont_inline reset

void *fn_1_14698(void *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            fn_1_156DC(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_146F8(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_156DC(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Default char wrapper: no model, no char id, empty motion cache. */
void fn_1_14750(M781CHAR *c)
{
    M781CHAR *self = c;

    self->model = -1;
    c->id = -1;
    {
        M781INTVEC *m1 = &c->motions;
        M781INTVEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
}

#pragma dont_inline on
/* Char motion wrapper dtor: kills every cached motion, closes the data, destroys the cache and base. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_147A8 {
typedef pair<u32, s16> MotionRecord;
template <class T> struct RecordList {
    u32 capacity;
    u32 count;
    T *data;
    T *&storage_ref() { return data; }
    T *begin() { return storage_ref(); }
    T *end() { return storage_ref() + count; }
    T &back() { return *(storage_ref() + count - 1); }
    void push_back(const T &value);
};
template <class T, class Second> struct RecordTest {
    u8 (*test)(const T &, Second);
    explicit RecordTest(u8 (*function)(const T &, Second)) : test(function) {}
    u8 operator()(const T &first, Second second) const { return test(first, second); }
};
template <class T, class Second> inline RecordTest<T, Second> record_test(u8 (*function)(const T &, Second))
{
    return RecordTest<T, Second>(function);
}
template <class T, class Second> struct BoundTest {
    RecordTest<T, Second> op;
    Second value;
    BoundTest(const RecordTest<T, Second> &operation, const Second second) : op(operation), value(second) {}
    u8 operator()(const T &first) const { return op(first, value); }
};
template <class T, class Second, class V>
inline BoundTest<T, Second> bind_second(const RecordTest<T, Second> &operation, const V &second)
{
    return BoundTest<T, Second>(operation, second);
}
template <class I, class Predicate> inline I find_if(I first, I last, Predicate predicate)
{
    for (; first != last && !predicate(*first); ++first) {
    }
    return first;
}
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
template <class First, class Second, class Result> class binder1st {
public:
    pointer_to_binary_function<First, Second, Result> op;
    First value;
    binder1st(const pointer_to_binary_function<First, Second, Result> &operation, const First first)
        : op(operation), value(first) {}
};
template <class First, class Second, class Result, class T>
inline binder1st<First, Second, Result> bind1st(
    const pointer_to_binary_function<First, Second, Result> &operation, const T &first)
{
    return binder1st<First, Second, Result>(operation, first);
}
typedef binder1st<s16, u32, void> MotionCleanup;
extern "C" void fn_1_1502C(MotionRecord *first, MotionRecord *last, MotionCleanup cleanup);
extern "C" void fn_1_156DC(RecordList<MotionRecord> *self, s16 mode);
extern "C" void CharMotionKill(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
extern "C" MotionOwner *fn_1_147A8(MotionOwner *self, s16 mode)
{
    if (self) {
        fn_1_1502C(self->motions.begin(), self->motions.end(), bind1st(ptr_fun(CharMotionKill), self->charNo));
        CharMotionDataClose(self->charNo);
        if (&self->motions) {
            if (&self->motions) {
                fn_1_156DC(&self->motions, 0);
            }
        }
        if (self) {
            if (self) {
                fn_1_1F274((M781MODEL *)self, -1);
            }
        }
        if (mode > 0) {
            STD_DELETE(self);
        }
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset

void fn_1_148BC(M781CHAR *c, s16 del, s32 id)
{
    fn_1_1F274((M781MODEL *)c, del);
    c->id = id;
}

/* Creates the char motion for key and caches it. */
void fn_1_14900(M781CHAR *c, u32 key)
{
    void **pd;
    s16 mot;
    u32 k2;
    s16 m2;
    M781MOTENT *pos;
    M781MOTENT ent;

    mot = CharMotionCreate((s16)c->id, key);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = (void **)&c->motions.data;
    pos = (M781MOTENT *)*pd + c->motions.count;
    fn_1_150A4(&c->motions, pos, 1, &ent);
    CharMotionDataClose((s16)c->id);
}

/* Creates the motions for a list of keys and caches them. */
void fn_1_14990(M781CHAR *c, u32 *keys, s32 n)
{
    u32 *end = keys + n;
    u32 *p;

    for (p = keys; p != end; p++) {
        u32 key = *p;
        s32 **pd;
        s16 mot;
        u32 k2;
        s16 m2;
        M781MOTENT *pos;
        M781MOTENT ent;

        mot = CharMotionCreate((s16)c->id, key);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M781MOTENT *)*pd + c->motions.count;
        fn_1_150A4(&c->motions, pos, 1, &ent);
        CharMotionDataClose((s16)c->id);
    }
}

/* Sets the motion for key (and the attr bits) unless it is already current. */
void fn_1_14A48(M781CHAR *c, u32 key, u32 attr)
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
    mot = fn_1_14E98(c, key);
    if (mot != cur) {
        CharMotionSet((s16)c->id, (s16)mot);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_1F2F4((M781MODEL *)c, resetBits);
        fn_1_1F2BC((M781MODEL *)c, setBits);
    }
}

/* Blends into the motion for key unless it is already current or being shifted to. */
void fn_1_14B18(M781CHAR *c, u32 anim, f32 a, f32 b, s32 flags)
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
    mot = fn_1_14E98(c, anim);
    if (mot != target) {
        CharModelAttrSet((s16)c->id, 0x40000002);
        CharMotionShiftSet((s16)c->id, (s16)mot, b, a, flags);
    }
}

void fn_1_14C08(M781CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_14E98(c, key), attr);
}

void fn_1_14C44(M781CHAR *c, f32 time)
{
    CharMotionTimeSet((s16)c->id, time);
}

/* Current motion time, or the shift time minus one frame while blending. */
f32 fn_1_14C80(M781CHAR *c)
{
    if (CharMotionShiftIDGet((s16)c->id) >= 0) {
        return CharMotionShiftTimeGet((s16)c->id) - lbl_1_rodata_560;
    }
    return CharMotionTimeGet((s16)c->id);
}

f32 fn_1_14CEC(M781CHAR *c)
{
    return CharMotionMaxTimeGet((s16)c->id);
}

u8 fn_1_14D20(M781CHAR *c)
{
    return CharMotionEndCheck((s16)c->id) != 0;
}

s32 fn_1_14D64(M781CHAR *c)
{
    return CharMotionShiftIDGet((s16)c->id) < 0;
}

typedef struct M784ModelRec_s {
    /* 0x00 */ s16 model;
} M781MODELREC;

#pragma dont_inline on
void fn_1_14DA0(M781CHAR *c, u32 key)
{
    s16 model = (s16)(s32)((M781MODELREC *)c)->model;

    Hu3DMotionOverlaySet(model, fn_1_14E98((M781CHAR *)((struct M784Char_s *)c), key));
}
#pragma dont_inline off

void fn_1_14DF4(M781CHAR *c)
{
    CharModelAttrReset((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 1);
}

void fn_1_14E3C(M781CHAR *c)
{
    CharModelAttrSet((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 0);
}

/* Predicate for the motion cache search: entry key equals the wanted key. */
u32 fn_1_14E84(M781MOTENT *e, u32 key)
{
    return e->key == key;
}

/* bind2nd(fn, key) as copied around by find_if. */
typedef struct M781Bind_s {
    /* 0x0 */ u8 (*fn)(M781MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M781BIND;

/* Motion id for a key; creates and caches the char motion on first use. */
#pragma cplusplus on
namespace std {
namespace __fn_1_14E98 {
typedef pair<u32, s16> MotionRecord;
template <class T> struct RecordList {
    u32 capacity;
    u32 count;
    T *data;
    T *&storage_ref() { return data; }
    T *begin() { return storage_ref(); }
    T *end() { return storage_ref() + count; }
    T &back() { return *(storage_ref() + count - 1); }
    void push_back(const T &value);
};
template <class T, class Second> struct RecordTest {
    u8 (*test)(const T &, Second);
    explicit RecordTest(u8 (*function)(const T &, Second)) : test(function) {}
    u8 operator()(const T &first, Second second) const { return test(first, second); }
};
template <class T, class Second> inline RecordTest<T, Second> record_test(u8 (*function)(const T &, Second))
{
    return RecordTest<T, Second>(function);
}
template <class T, class Second> struct BoundTest {
    RecordTest<T, Second> op;
    Second value;
    BoundTest(const RecordTest<T, Second> &operation, const Second second) : op(operation), value(second) {}
    u8 operator()(const T &first) const { return op(first, value); }
};
template <class T, class Second, class V>
inline BoundTest<T, Second> bind_second(const RecordTest<T, Second> &operation, const V &second)
{
    return BoundTest<T, Second>(operation, second);
}
template <class I, class Predicate> inline I find_if(I first, I last, Predicate predicate)
{
    for (; first != last && !predicate(*first); ++first) {
    }
    return first;
}
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }

extern "C" void fn_1_150A4(RecordList<MotionRecord> *self, MotionRecord *position, u32 number, const MotionRecord &value);
extern "C" u8 fn_1_14E84(const MotionRecord &record, u32 dataNum);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_10DC[];
extern "C" const char *lbl_1_data_DCC[];
extern "C" s16 CharMotionCreate(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
template <> inline void RecordList<MotionRecord>::push_back(const MotionRecord &value) { fn_1_150A4(this, end(), 1, value); }
inline void createCharacterMotion(MotionOwner *character, u32 dataNum)
{
    s16 motionId = CharMotionCreate(character->charNo, dataNum);
    character->motions.push_back(make_pair(dataNum, s16(motionId)));
    CharMotionDataClose(character->charNo);
}
extern "C" s16 fn_1_14E98(MotionOwner *character, u32 dataNum)
{
    MotionRecord *record = character->motions.begin();
    MotionRecord *last = character->motions.end();
    record = find_if(record, last, bind_second(record_test(fn_1_14E84), dataNum));
    if (record == last) {
        printf(lbl_1_data_10DC, lbl_1_data_DCC[u16(dataNum)]);
        createCharacterMotion(character, dataNum);
        return character->motions.back().second;
    }
    return s32(record->second);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline off
static M781MOTENT *M781_MotDtor(M781MOTENT *x)
{
    return x;
}
#pragma dont_inline reset

#pragma dont_inline on
/* for_each over the motion cache: fn(id, entry->mot). */
void fn_1_1502C(M781MOTENT *it, M781MOTENT *last, M781KILLFN *f)
{
    s32 volatile mot;
    s16 id;

    for (; it != last; it++) {
        mot = it->mot;
        id = (s16)f->id;
        f->fn(id, mot);
    }
}
#pragma dont_inline reset

#define MOT_COPY(dst, src)     do {         M781MOTENT *c0 = (dst);         M781MOTENT *c1 = c0;         if (c1 != 0) {             M781MOTENT *c2 = c1;             M781MOTENT *c3;             M781MOTENT *c4;             c2->key = (src)->key;             c2->mot = (src)->mot;             c3 = c2;             c4 = c3;             c1 = c4;         }     } while (0)

#define M781_MOTENT_CONSTRUCT(P, S, ta, tb, tc, td, R)     do {                                                       ta = (P);                                              tb = ta;                                               if (tb != 0) {                                             R = tb;                                                R->key = (S)->key;                                     R->mot = (S)->mot;                                     tc = R;                                                td = tc;                                               tb = td;                                           }                                                  } while (0)

/* vector<M781MOTENT>::insert(pos, n, value) from the MSL headers. */
void fn_1_150A4(M781INTVEC *v, M781MOTENT *volatile pos, u32 n, M781MOTENT *val)
{
    M781MOTENT *val2;
    M781MOTENT *end;
    M781MOTENT *p;
    M781MOTENT *p1;
    M781MOTENT *q1;
    M781MOTENT *q2;
    M781MOTENT *pf;
    M781MOTENT *r19;
    M781MOTENT *r18;
    M781MOTENT *r17;
    M781MOTENT *q;
    M781INTVEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M781MOTENT *volatile pe;
    volatile u32 newCount;
    M781MOTENT *volatile oldEnd;
    volatile u32 kk;
    M781INTVEC *volatile vp;
    M781INTVEC *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M781MOTENT *volatile bs;
    M781MOTENT *volatile bd;


    M781MOTENT *volatile rl1;
    M781MOTENT *volatile rl2;
    M781MOTENT *volatile rl3;
    void *volatile dl;
    M781MOTENT *volatile t_c0;
    M781MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M781INTVEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M781INTVEC *volatile t_9c;
    volatile s32 t_98;
    s32 **volatile t_94;
    M781MOTENT *volatile t_90;
    M781MOTENT *volatile t_8c;
    M781MOTENT *volatile t_88;
    M781MOTENT *volatile t_84;
    M781MOTENT *volatile t_80;
    M781MOTENT *volatile t_7c;
    M781MOTENT *volatile t_78;
    M781MOTENT *volatile t_74;
    M781MOTENT *volatile t_70;
    M781MOTENT *volatile t_6c;
    M781MOTENT *volatile t_68;
    M781MOTENT *volatile t_64;
    M781MOTENT *volatile t_60;
    M781INTVEC *volatile t_5c;
    M781INTVEC *volatile t_58;
    M781INTVEC *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    s32 **volatile t_48;
    M781MOTENT *volatile t_44;
    s32 **volatile t_40;
    M781MOTENT *volatile t_3c;
    M781MOTENT *volatile t_38;
    M781MOTENT *volatile t_34;
    M781MOTENT *volatile t_30;
    M781MOTENT *volatile t_2c;
    M781MOTENT *volatile t_28;
    M781MOTENT *volatile t_24;
    M781MOTENT *volatile t_20;
    M781MOTENT *volatile t_1c;
    M781MOTENT *volatile t_18;
    M781MOTENT *volatile t_14;
    M781MOTENT *volatile t_10;
    M781MOTENT *volatile t_0c; /* MATCH HACK */

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], (char *)lbl_1_data_1104);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = &v->data;
        t_90 = (M781MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                M781_MOTENT_CONSTRUCT(p1, val, t_8c, t_88, t_84, t_80, r19);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                M781_MOTENT_CONSTRUCT(p1, q1, t_7c, t_78, t_74, t_70, r18);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                M781_MOTENT_CONSTRUCT(pe, q2, t_6c, t_68, t_64, t_60, r17);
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
            fprintf(&__files[2], (char *)lbl_1_data_1121);
            fn_800F6464();
        }
        nb2 = nb1;
        tmp.data = (s32 *)nb2;
        t_4c = &tmp.unk0;
        *t_4c = cap;
        p = (M781MOTENT *)tmp.data;
        t_48 = &v->data;
        t_44 = (M781MOTENT *)*t_48;
        q = t_44;
        t_40 = &v->data;
        t_3c = (M781MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            M781_MOTENT_CONSTRUCT(p, q, t_38, t_34, t_30, t_2c, rl1);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            M781_MOTENT_CONSTRUCT(p, val, t_28, t_24, t_20, t_1c, rl2);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            M781_MOTENT_CONSTRUCT(p, q, t_18, t_14, t_10, t_0c, rl3);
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
            v->data = (s32 *)sw_b8;
            sw_b4 = tmp.count;
            tmp.count = v->count;
            v->count = sw_b4;
        }
        fn_1_15768(&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            OpDelete(dl);
        }
    }
}

/* vector<M781MOTENT> dtor shape: clear, free the buffer, free the object. */
M781GVEC *fn_1_156DC(M781GVEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_15768((M781INTVEC *)v);
        p2 = (void **)&v->data;
        if (*p2 != 0) {
            p3 = (void **)&v->data;
            d = *p3;
            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* Destroys every cached motion entry (trivial) and empties the vector. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_15768 {
extern "C" void fn_1_15768(__vector<__words<2> > *self)
{
    __words<2> *first = self->storage_ref();
    __words<2> *last = first + self->size_;
    while (last > first) {
        self->allocator_ref().destroy(--last);
    }
    self->size_ = 0;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

void fn_1_157C4(void)
{
}

void fn_1_157C8(void)
{
}

#pragma dont_inline on
/* Look holder ctor: flags 0/0/1 and the default look. */
M781LOOKEX *fn_1_157CC(M781LOOKEX *thisP)
{
    thisP->f0 = 0;
    thisP->f1 = 0;
    thisP->f2 = 1;
    fn_1_11A4C(&thisP->look);
    return thisP;
}
#pragma dont_inline reset


void fn_1_15830(M781LOOKEX *look, s32 a, s32 b)
{
}

/* Look copy. */
void fn_1_15834(M781LOOK *dst, M781LOOK *src)
{
    M781LOOK *self = dst;

    self->pos = src->pos;
    self->up = src->up;
    self->target = src->target;
}

/* World/event class ctor: base, two temporaries, registers itself in bss_110, clears +0x20/+0x24. */

#pragma dont_inline off
void *fn_1_1594C(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_19E84(p, 0);
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}
#pragma dont_inline reset

void *fn_1_159B4(void *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            fn_1_19E84(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_15A14(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_19E84(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on

#pragma dont_inline off
static EVNODE **EvRoot(EVMAP *m)
{
    return &m->root;
}

static FNNODE **FnRoot(FNSET *s)
{
    return &s->root;
}

/* std::less<T *>. */
static u8 FnLessR(u8 *self, M781FUNCTOR **a, M781FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}

EVMAP *fn_1_15A6C(EVMAP *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            EVNODE **p = EvRoot(m);

            if (*p != 0) {
                EVNODE **q = EvRoot(m);

                fn_1_1707C(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline reset

/* Event hub dtor (the map and the queue). */
u8 *fn_1_15AF0(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_110 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_19E84((M781GVEC *)(p + 0x10), 0);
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

                    fn_1_1707C((EVMAP *)p, (EVNODE *)*q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* Add functor f to the set for key, creating the set first when the key is new. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_15BBC {
extern "C" void fn_1_179F0(__ptr_set *self, void *node);
struct __listener_less {
    __listener_less() {}
};
extern "C" void fn_1_18090(void *self, const __listener_less &compare, const allocator<u32> &alloc);
extern "C" void fn_1_17F8C(void *self, const void *other);
extern "C" pair<__iterator, bool> fn_1_17E50(void *self, const u32 &value);
struct __set_iterator {
    __iterator cursor;
    __set_iterator(const __iterator &p) : cursor(p) {}
};
struct ReceiverTree {
    u32 words[3];
    __ptr_set &tree() { return reinterpret_cast<__ptr_set &>(*this); }
    ReceiverTree() { fn_1_18090(this, __listener_less(), allocator<u32>()); }
    ReceiverTree(const ReceiverTree &other) { fn_1_17F8C(this, &other); }
    ~ReceiverTree()
    {
        if (tree().root()) {
            fn_1_179F0(&tree(), tree().root());
        }
    }
};
struct EventReceivers {
    ReceiverTree entries;
    EventReceivers() : entries() {}
    pair<__set_iterator, bool> insert(const u32 &value)
    {
        pair<__iterator, bool> result = fn_1_17E50(&entries, value);
        return pair<__set_iterator, bool>(result.first, result.second);
    }
};
typedef pair<const s32, EventReceivers> __channel;
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
extern "C" pair<s32, EventReceivers> fn_1_19AEC(s32 channel, EventReceivers receivers);
extern "C" __iterator fn_1_16EB8(__channel_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1785C(__channel_map *self, const __channel &value);
struct CEventBroadcaster : __channel_map {
    __iterator find(const s32 &key) { return fn_1_16EB8(this, key); }
    pair<__iterator, bool> insert(const __channel &value) { return fn_1_1785C(this, value); }
};
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_15BBC(CEventBroadcaster *self, s32 channel, u32 listener)
{
    __iterator position = self->find(channel);
    if (position == self->end()) {
        position = self->insert(fn_1_19AEC(channel, EventReceivers())).first;
    }
    __channel_of(position).second.insert(listener);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* map<s32, set>::value_type dtor (two identical copies, 15D68 and 15DFC). */
EVPAIR *fn_1_15D68(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_179F0(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

EVPAIR *fn_1_15DFC(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_179F0(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}
#pragma dont_inline reset

/* Remove a listener functor from every key's set. */
#pragma dont_inline on
void fn_1_15E90(EVMAP *m, M781FUNCTOR *f)
{
    EVNODE *it;
    EVNODE *volatile end;
    EVNODE *volatile b;
    EVNODE *volatile e1;
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    EVNODE *e0;
    EVPAIR *pr;

    bp = &m->begin;
    b0 = *bp;
    b = b0;
    it = b;
    e0 = (EVNODE *)&m->root;
    e2 = e0;
    e1 = e2;
    end = e1;
    while (it != end) {
        pr = &it->pair;
        s = &pr->set;
        fn_1_16E1C(s, &f);
        fn_1_16FC4(&it);
    }
}
#pragma dont_inline off

/* Hub holder ctor: registers itself in bss_114 and news the event hub (bss_110). */

/* Hub holder dtor. */
void *fn_1_15FF4(void *self, s16 del)
{
    if (self != 0) {
        EVHUB *tmp = lbl_1_bss_110;
        EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_110 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_19E84((M781GVEC *)&hub->queue, 0);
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

                        fn_1_1707C(&hub->map, *q1);
                    }
                }
            }
            OpDelete(hub);
        }
        if (self != 0) {
            lbl_1_bss_114 = NULL;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

#pragma dont_inline on
/* Per-frame: advance the hub clock and fire every queued event that is due. */
void fn_1_160F8(void)
{
    EVHUB *tmp = lbl_1_bss_110;
    EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M781PQ *q;

        t = fn_1_2C7C((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = (void **)&q->data;
            M781QENT *e1 = (M781QENT *)*dp;
            M781QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_161C8(hub, (M781QMSG *)e);
            fn_1_1A7F0(q);
        }
    }
}
#pragma dont_inline reset

/* Calls the functor's vfunc 3. */
#pragma cplusplus on
class M781FunctorV {
public:
    virtual ~M781FunctorV() = 0;
    virtual void receive(void *packet) = 0;
};
#pragma cplusplus reset

#pragma cplusplus on
extern "C" s32 fn_1_16390(M781FUNCTOR *volatile f, void *volatile arg)
{
    ((M781FunctorV *)f)->receive(arg);
    return 0;
}
#pragma cplusplus off

/* Fire an event now: call every functor registered for its key. */
#define EV_FIRE(hub, mp) \
    { \
        EVNODE *volatile it; \
        EVNODE *tmp; \
        EVNODE *volatile end; \
        EVNODE *volatile e0; \
        EVNODE *volatile e2; \
        EVPAIR *volatile pr; \
        FNSET *set; \
        \
        fn_1_16EB8(&tmp, &(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        e2 = e0; \
        end = e2; \
        if (it != end && (pr = &it->pair, set = &pr->set, set->size) != 0) { \
            M781CALLER f; \
            M781CALLER g; \
            M781CALLER ret; \
            void *volatile fv; \
            FNNODE *volatile b1; \
            FNNODE *volatile b2; \
            FNNODE *volatile b3; \
            FNNODE *volatile i; \
            FNNODE *volatile l1; \
            FNNODE *volatile l2; \
            FNNODE *volatile l3; \
            FNNODE *volatile l4; \
            FNNODE *volatile last; \
            \
            fv = (void *)fn_1_16390; \
            f.fn = fv; \
            f.arg = (mp); \
            g = f; \
            b1 = set->begin; \
            b2 = b1; \
            b3 = b2; \
            i = b3; \
            l1 = (FNNODE *)&set->root; \
            l2 = l1; \
            l3 = l2; \
            l4 = l3; \
            last = l4; \
            while (i != last) { \
                M781FUNCTOR **volatile kp = &i->key; \
                void *volatile a = g.arg; \
                M781FUNCTOR *volatile k = *kp; \
                \
                g.fn(k, a); \
                fn_1_16FC4((void *)&i); \
            } \
            ret = g; \
        } else { \
            printf((char *)lbl_1_data_1140, (mp)->key); \
        } \
    }

#pragma cplusplus on
namespace std {
namespace __fn_1_161C8 {
extern "C" void fn_1_16FC4(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_16390(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1140[];
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_16FC4(cursor.position);
        return *this;
    }
    bool operator!=(const __receiver_iterator &other) const { return cursor.position != other.cursor.position; }
};
struct EventReceivers {
    __ptr_set entries;
    __receiver_iterator begin() { return entries.begin(); }
    __receiver_iterator end() { return entries.end(); }
    bool empty() const { return entries.empty(); }
};
struct __channel {
    s32 first;
    EventReceivers second;
};
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
struct CEventBroadcaster : __channel_map {
    __vector<EventEntry> queue;
    s32 compare;
    s32 tick_count;
    f32 current_time;
    iterator end() { return __channel_map::end(); }
};
extern "C" __iterator fn_1_16EB8(__channel_map *self, const s32 &key);
extern "C" void fn_1_161C8(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_16EB8(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_16390), packet));
            return;
        }
    }
    printf(lbl_1_data_1140, packet.channel);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Post an event: delayed when delay > 0, else fired immediately. */
#pragma cplusplus on
namespace std {
namespace __fn_1_163D0 {
extern "C" void fn_1_16FC4(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_16390(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1140[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1A874(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_110;
extern "C" const f32 lbl_1_rodata_5D8;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_16FC4(cursor.position);
        return *this;
    }
    bool operator!=(const __receiver_iterator &other) const { return cursor.position != other.cursor.position; }
};
struct EventReceivers {
    __ptr_set entries;
    __receiver_iterator begin() { return entries.begin(); }
    __receiver_iterator end() { return entries.end(); }
    bool empty() const { return entries.empty(); }
};
struct __channel {
    s32 first;
    EventReceivers second;
};
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
struct CEventBroadcaster : __channel_map {
    EventQueue queue;
    s32 tick_count;
    f32 current_time;
    iterator end() { return __channel_map::end(); }
};
extern "C" __iterator fn_1_16EB8(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_16EB8(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_16390), packet));
            return;
        }
    }
    printf(lbl_1_data_1140, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_110; }
extern "C" void fn_1_163D0(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_5D8) {
            fn_1_1A874(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void fn_1_1664C(u32 *obj)
{
    *obj = (u32)lbl_1_data_1188;
    *obj = (u32)lbl_1_data_1178;
}

/* Listener base dtor: unregister from every key. */
void *fn_1_16668(void *p, s16 del)
{
#define self ((M781FUNCTOR *)p)
    if (self != 0) {
        EVHUB *hub;
        EVNODE **bp;
        FNSET *s;
        EVNODE *b0;
        EVNODE *e2;
        EVHUB *tmp;
        EVNODE *e0;
        EVPAIR *pr;

        self->vtbl = lbl_1_data_1178;
        tmp = lbl_1_bss_110;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile e1;
            EVNODE *volatile b;
            EVNODE *volatile end;
            EVNODE *it;
            M781FUNCTOR *fp;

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
                fn_1_16E1C(s, &fp);
                fn_1_16FC4(&it);
            }
        }
        if (self != 0) {
            self->vtbl = lbl_1_data_1188;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return p;
#undef self
}

/* Register functor f for event key on the hub. */
void fn_1_16754(void *f, s32 key)
{
    EVHUB *hub;
    EVHUB *tmp = lbl_1_bss_110;

    hub = tmp;
    fn_1_15BBC(&hub->map, key, (M781FUNCTOR *)f);
}

#pragma cplusplus on
namespace std {
namespace __fn_1_167A8 {
extern "C" void fn_1_16FC4(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_16390(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1140[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1A874(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_110;
extern "C" const f32 lbl_1_rodata_5D8;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_16FC4(cursor.position);
        return *this;
    }
    bool operator!=(const __receiver_iterator &other) const { return cursor.position != other.cursor.position; }
};
struct EventReceivers {
    __ptr_set entries;
    __receiver_iterator begin() { return entries.begin(); }
    __receiver_iterator end() { return entries.end(); }
    bool empty() const { return entries.empty(); }
};
struct __channel {
    s32 first;
    EventReceivers second;
};
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
struct CEventBroadcaster : __channel_map {
    EventQueue queue;
    s32 tick_count;
    f32 current_time;
    iterator end() { return __channel_map::end(); }
};
extern "C" __iterator fn_1_16EB8(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_16EB8(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_16390), packet));
            return;
        }
    }
    printf(lbl_1_data_1140, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_110; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_5D8) {
            fn_1_1A874(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_167A8(s32 channel, u32 value, void *context, f32 delay)
{
    EventPacket packet = {};
    packet.channel = channel;
    packet.type = value;
    packet.context = context;
    sendEvent(packet, delay);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_16A6C {
extern "C" void fn_1_16FC4(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_16390(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1140[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1A874(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_110;
extern "C" const f32 lbl_1_rodata_5D8;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_16FC4(cursor.position);
        return *this;
    }
    bool operator!=(const __receiver_iterator &other) const { return cursor.position != other.cursor.position; }
};
struct EventReceivers {
    __ptr_set entries;
    __receiver_iterator begin() { return entries.begin(); }
    __receiver_iterator end() { return entries.end(); }
    bool empty() const { return entries.empty(); }
};
struct __channel {
    s32 first;
    EventReceivers second;
};
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
struct CEventBroadcaster : __channel_map {
    EventQueue queue;
    s32 tick_count;
    f32 current_time;
    iterator end() { return __channel_map::end(); }
};
extern "C" __iterator fn_1_16EB8(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_16EB8(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_16390), packet));
            return;
        }
    }
    printf(lbl_1_data_1140, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_110; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_5D8) {
            fn_1_1A874(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_16A6C(s32 channel, u32 value, f32 delay)
{
    EventPacket packet = {};
    packet.channel = channel;
    packet.type = value;
    sendEvent(packet, delay);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

M781VEC *fn_1_16D24(M781VEC *thisP, s16 del)
{
    if (thisP != 0) {
        void **p1 = &thisP->data;
        void **end = p1;
        void **p2;
        void **end2;

        if (*end != 0) {
            p2 = &thisP->data;
            end2 = p2;
            fn_1_1707C((EVMAP *)thisP, *end2);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M781VEC *fn_1_16DA0(M781VEC *thisP, s16 del)
{
    if (thisP != 0) {
        void **p1 = &thisP->data;
        void **end = p1;
        void **p2;
        void **end2;

        if (*end != 0) {
            p2 = &thisP->data;
            end2 = p2;
            fn_1_179F0((FNSET *)thisP, *end2);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Tree iterator ++ (works for both node types). */
#define IT ((SPRNODE **)itp)
/* Remove a functor from a listener set; true if it was there. */
u8 fn_1_16E1C(FNSET *s, M781FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_180D0(&tmp, s, key);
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

        fn_1_18BD0(s, px);
    }
    return 1;
}

#pragma dont_inline off
/* Event map find: *out = the node holding key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_16EB8 {
extern "C" __iterator fn_1_16EB8(__int_map *self, const s32 &key)
{
    __node_base *p = self->root();
    __node_base *found = reinterpret_cast<__node_base *>(&self->node_root.second());
    while (p) {
        if (!self->comp()(static_cast<__int_map::node *>(p)->value, key)) {
            found = p;
            p = p->left;
        } else {
            p = p->right;
        }
    }
    if (found == reinterpret_cast<__node_base *>(&self->node_root.second())
        || self->comp()(key, static_cast<__int_map::node *>(found)->value)) {
        return self->end();
    }
    return found;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

typedef struct SprNode_s_781 SPRNODE_781;

typedef struct SprPair_s_781 {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} SPRPAIR_781;

struct SprNode_s_781 {
    /* 0x00 */ SPRNODE_781 *left;
    /* 0x04 */ SPRNODE_781 *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ SPRPAIR_781 pair;
};

void (*M782Vec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}
void fn_1_16FC4(void *itp)
{
    if ((*(SPRNODE_781 **)itp)->right != 0) {
        SPRNODE_781 *x = (*(SPRNODE_781 **)itp)->right;
        SPRNODE_781 *y;

        while (x->left != 0) {
            x = x->left;
        }
        y = x;
        *(SPRNODE_781 **)itp = y;
    } else {
        u32 *pp;
        SPRNODE_781 *a;
        SPRNODE_781 *b;
        u32 *pq;
        SPRNODE_781 *g;
        u32 *pe;
        SPRNODE_781 *h;
        SPRNODE_781 *e;
        SPRNODE_781 *f;

        goto test;
    body:
        pp = &(*(SPRNODE_781 **)itp)->parent;
        a = (SPRNODE_781 *)(*pp & ~1);
        b = a;
        *(SPRNODE_781 **)itp = b;
    test:
        pq = &(*(SPRNODE_781 **)itp)->parent;
        g = (SPRNODE_781 *)(*pq & ~1);
        h = g;
        if (*(SPRNODE_781 **)itp != h->left) {
            goto body;
        }
        pe = &(*(SPRNODE_781 **)itp)->parent;
        e = (SPRNODE_781 *)(*pe & ~1);
        f = e;
        *(SPRNODE_781 **)itp = f;
    }
}
#undef IT

#pragma dont_inline on
#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_179F0(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_179F0(s, (c)->right); \
    } \
    fn_1_19CB8(fn_1_1784C(s), &(c)->key); \
    fn_1_19C90(fn_1_17844(s), (c), 1);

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
    fn_1_1784C(s); \
    (void)(b); \
    fn_1_17844(s); \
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
    fn_1_19C80(s); \
    (void)(a); \
    fn_1_19C7C(&s->root); \
    OpDelete(a);

#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1707C(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1707C(m, (c)->right); \
    } \
    fn_1_19CE4(fn_1_17858(m), &(c)->pair); \
    fn_1_19CBC(fn_1_17850(m), (c), 1);

#define EV_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        EV_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        EV_ERASE3(C1) \
    } \
    fn_1_17858(m); \
    fn_1_15D68(&(b)->pair, -1); \
    fn_1_17850(m); \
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
    fn_1_19C8C(m); \
    if (&(a)->pair != 0) { \
        fn_1_19B44(&(a)->pair.set, -1); \
    } \
    fn_1_19C88(&m->root); \
    OpDelete(a);

#define s (&n->pair.set)
void fn_1_1707C(EVMAP *m, EVNODE *n)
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
                    tc = fn_1_19C84(&(&n->pair.set)->root);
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

#pragma dont_inline reset

void *fn_1_17844(void *p)
{
    return (u8 *)p + 4;
}

void *fn_1_1784C(void *a)
{
    return a;
}

void *fn_1_17850(void *p)
{
    return (u8 *)p + 4;
}

void *fn_1_17858(void *a)
{
    return a;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_1785C {
extern "C" const bool lbl_1_data_119A;
extern "C" const bool lbl_1_data_119B;
extern "C" __int_map::node *fn_1_181B8(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1785C(__int_map *self, const __int_pair &value)
{
    __node_base *before = 0;
    __node_base *parent = reinterpret_cast<__node_base *>(&self->node_root.second());
    __node_base *p = self->root();
    bool left = true;
    bool first = true;
    while (p) {
        parent = p;
        if (self->comp()(value, static_cast<__int_map::node *>(p)->value)) {
            p = p->left;
            left = true;
        } else {
            before = parent;
            p = p->right;
            left = false;
            first = false;
        }
    }
    if (!before || self->comp()(static_cast<__int_map::node *>(before)->value, value)) {
        p = fn_1_181B8(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_119A);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_119B);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_17E50 {
extern "C" const bool lbl_1_data_1198;
extern "C" const bool lbl_1_data_1199;
extern "C" __ptr_set::node *fn_1_182F8(__ptr_set *self, __ptr_set::node *parent, bool left, bool first, const u32 &value);
extern "C" pair<__iterator, bool> fn_1_17E50(__ptr_set *self, const u32 &value)
{
    __node_base *before = 0;
    __node_base *parent = reinterpret_cast<__node_base *>(&self->node_root.second());
    __node_base *p = self->root();
    bool left = true;
    bool first = true;
    while (p) {
        parent = p;
        if (self->comp()(value, static_cast<__ptr_set::node *>(p)->value)) {
            p = p->left;
            left = true;
        } else {
            before = parent;
            p = p->right;
            left = false;
            first = false;
        }
    }
    if (!before || self->comp()(static_cast<__ptr_set::node *>(before)->value, value)) {
        p = fn_1_182F8(self, static_cast<__ptr_set::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1198);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1199);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_182F8 {
extern "C" char lbl_1_data_11B1[];
extern "C" void fn_1_68F4(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_11CB[];
typedef __tree<u32, less<u32>, lbl_1_data_11B1> __set_lbl_1_data_11B1;
extern "C" __set_lbl_1_data_11B1::node *fn_1_182F8(__set_lbl_1_data_11B1 *self, __set_lbl_1_data_11B1::node *parent, bool left, bool first, const u32 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_11CB);
    }
    __set_lbl_1_data_11B1::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_68F4(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on
#pragma dont_inline reset

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_181B8 {
extern "C" char lbl_1_data_11B1[];
extern "C" void fn_1_68F4(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_11CB[];
struct __event_pair {
    s32 first;
    __ptr_set second;
};
extern "C" void fn_1_19D10(void *self, __event_pair *storage, const __event_pair &value);
typedef __tree<__event_pair, __map_compare<s32, __event_pair >, lbl_1_data_11B1> __map_lbl_1_data_11B1;
extern "C" __map_lbl_1_data_11B1::node *fn_1_181B8(__map_lbl_1_data_11B1 *self, __map_lbl_1_data_11B1::node *parent, bool left, bool first, const __event_pair &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_11CB);
    }
    __map_lbl_1_data_11B1::node *added = self->node_alloc().allocate(1);
    fn_1_19D10(&self->alloc(), &added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_68F4(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset

M781TREE *fn_1_179B0(M781TREE *thisP, u8 *flag, u8 *flag2)
{
    void **end;
    void ***head;

    thisP->begin = 0;
    thisP->end = 0;
    thisP->flag = *flag;
    end = &thisP->end;
    head = &thisP->head;
    *head = end;
    return thisP;
}

#pragma dont_inline on

/* Frees a subtree of a std::set<M781FUNCTOR *> (post order). The caller checks for null. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_179F0 {
struct Element {
    s32 key;
    void *data;
};
struct TreeNode {
    TreeNode *left;
    TreeNode *right;
    u32 parent;
    Element value;
};
struct Tree {
    u32 count;
    TreeNode *root;
};
extern "C" void *fn_1_1784C(Tree *self);
extern "C" void *fn_1_17844(Tree *self);
extern "C" void fn_1_19CB8(void *allocator, Element *element);
extern "C" void fn_1_19C90(void *allocator, TreeNode *node, u32 count);
extern "C" void *fn_1_19C80(Tree *self);
extern "C" void *fn_1_19C7C(TreeNode **root);
extern "C" void fn_1_179F0(Tree *self, TreeNode *node);
inline void destroyElement(void *, Element *element) { element->~Element(); }
inline void deallocateNode(void *, TreeNode *node, u32) { STD_DELETE(node); }
inline void destroy3(Tree *self, TreeNode *node)
{
    if (node->left) {
        fn_1_179F0(self, node->left);
    }
    if (node->right) {
        fn_1_179F0(self, node->right);
    }
    fn_1_19CB8(fn_1_1784C(self), &node->value);
    fn_1_19C90(fn_1_17844(self), node, 1);
}
inline void destroy2(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy3(self, node->left);
    }
    if (node->right) {
        destroy3(self, node->right);
    }
    destroyElement(fn_1_1784C(self), &node->value);
    deallocateNode(fn_1_17844(self), node, 1);
}
inline void destroy1(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy2(self, node->left);
    }
    if (node->right) {
        destroy2(self, node->right);
    }
    destroyElement(fn_1_19C80(self), &node->value);
    deallocateNode(fn_1_19C7C(&self->root), node, 1);
}
extern "C" void fn_1_179F0(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy1(self, node->left);
    }
    if (node->right) {
        destroy1(self, node->right);
    }
    destroyElement(self, &node->value);
    deallocateNode(&self->root, node, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset

#pragma dont_inline on
/* Copy ctor of a std::set of functors: duplicates the tree (fn_1_18444). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_17F8C {
extern "C" __ptr_set::node *fn_1_18444(__ptr_set *self, const __ptr_set::node *p);
extern "C" __ptr_set *fn_1_17F8C(__ptr_set *self, const __ptr_set &other)
{
    self->allocation_count.second_ = other.allocation_count.second_;
    self->node_root.second_ = other.node_root.second_;
    self->ordering_first.second_ = other.ordering_first.second_;
    if (other.root() != 0) {
        self->root() = fn_1_18444(self, other.root());
        self->root()->parent = reinterpret_cast<__node_base *>(&self->tail());
        self->front() = static_cast<__ptr_set::node *>(__leftmost(self->root()));
    } else {
        self->front() = reinterpret_cast<__ptr_set::node *>(&self->tail());
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_18090(FNSET *s, u8 *a, u8 *b)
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

#pragma cplusplus on
namespace std {
namespace __fn_1_180D0 {
extern "C" __iterator fn_1_180D0(__ptr_set *self, const u32 &key)
{
    __node_base *p = self->root();
    __node_base *found = reinterpret_cast<__node_base *>(&self->node_root.second());
    while (p) {
        if (!self->comp()(static_cast<__ptr_set::node *>(p)->value, key)) {
            found = p;
            p = p->left;
        } else {
            p = p->right;
        }
    }
    if (found == reinterpret_cast<__node_base *>(&self->node_root.second())
        || self->comp()(key, static_cast<__ptr_set::node *>(found)->value)) {
        return self->end();
    }
    return found;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
#define FN_COPY3(c, s, par, fld) \
    c = fn_1_19E20(fn_1_17844(dst), 1, 0); \
    c->right = c->left = 0; \
    if ((s)->left != 0) { \
        c->left = fn_1_18444(dst, (s)->left); \
        fn_1_18BBC(&c->left->parent, (u32)c); \
    } \
    if ((s)->right != 0) { \
        c->right = fn_1_18444(dst, (s)->right); \
        fn_1_18BBC(&c->right->parent, (u32)c); \
    } \
    fn_1_19DEC(fn_1_1784C(dst), (s32 *)&c->key, (s32 *)&(s)->key); \
    fn_1_18B60(c, fn_1_18B8C(s)); \
    { \
        FNNODE *t = c; \
        u32 *q; \
        par->fld = t; \
        q = &par->fld->parent; \
        *q = (u32)par | (*q & 1); \
    }

/* Copy a level 2 node (children are level 3). */
#define FN_COPY2(p, s, par, fld, ca, cb) \
    { \
        FNNODE *tmp = OpNew(0x10); \
        if (tmp == 0) { \
            fn_1_1AEB4((char *)lbl_1_data_11B1); \
        } \
        p = tmp; \
    } \
    p->right = p->left = 0; \
    if ((s)->left != 0) { \
        FNNODE *ls = (s)->left; \
        FN_COPY3(ca, ls, p, left) \
    } \
    if ((s)->right != 0) { \
        FNNODE *rs = (s)->right; \
        FN_COPY3(cb, rs, p, right) \
    } \
    { \
        M781FUNCTOR **kp = &p->key; \
        fn_1_1784C(dst); \
        kp = fn_1_1AEAC(4, kp); \
        if (kp != 0) { \
            *kp = (s)->key; \
        } \
    } \
    { \
        u8 red = fn_1_18B8C(s); \
        fn_1_18B34(&p->parent, red != 0); \
    } \
    { \
        FNNODE *t = p; \
        u32 *q; \
        par->fld = t; \
        q = &par->fld->parent; \
        *q = (u32)par | (*q & 1); \
    }

/* Deep copy of a std::set<M781FUNCTOR *> subtree (unrolled three levels, recursion below). */
FNNODE *fn_1_18444(FNSET *dst, FNNODE *src)
{
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M781FUNCTOR **volatile vb0;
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
    M781FUNCTOR **volatile v80;
    M781FUNCTOR **volatile v7c;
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
    M781FUNCTOR **volatile v50;
    M781FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M781FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M781FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M781FUNCTOR **volatile v10;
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
        fprintf(&__files[2], (char *)lbl_1_data_11B1);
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
            fn_1_1AEB4((char *)lbl_1_data_11B1);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_19E20(fn_1_17844((SPRCACHE *)dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_18444(dst, ls1->left);
                fn_1_18BBC(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_18444(dst, ls1->right);
                fn_1_18BBC(&c3a->right->parent, (u32)c3a);
            }
            fn_1_19DEC(fn_1_1784C(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_18B60(c3a, fn_1_18B8C(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_19E20(fn_1_17844((SPRCACHE *)dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_18444(dst, ls2->left);
                fn_1_18BBC(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_18444(dst, ls2->right);
                fn_1_18BBC(&c3b->right->parent, (u32)c3b);
            }
            fn_1_19DEC(fn_1_1784C(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_18B60(c3b, fn_1_18B8C(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_1784C(dst);
        if ((v80 = fn_1_1AEAC(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M781FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_18B8C(s2a);
        v2c = v78 = p2a;
        fn_1_18B34(&v78->parent, v0b != 0);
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
            fn_1_1AEB4((char *)lbl_1_data_11B1);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_19E20(fn_1_17844((SPRCACHE *)dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_18444(dst, ls3->left);
                fn_1_18BBC(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_18444(dst, ls3->right);
                fn_1_18BBC(&c3c->right->parent, (u32)c3c);
            }
            fn_1_19DEC(fn_1_1784C(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_18B60(c3c, fn_1_18B8C(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_19E20(fn_1_17844((SPRCACHE *)dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_18444(dst, ls4->left);
                fn_1_18BBC(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_18444(dst, ls4->right);
                fn_1_18BBC(&c3d->right->parent, (u32)c3d);
            }
            fn_1_19DEC(fn_1_1784C(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_18B60(c3d, fn_1_18B8C(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_1784C(dst);
        if ((v50 = fn_1_1AEAC(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M781FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_18B8C(s2b);
        v14 = v48 = p2b;
        fn_1_18B34(&v48->parent, v0a != 0);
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

#pragma dont_inline on
void fn_1_18B34(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_18B60(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}
#pragma dont_inline reset

#pragma dont_inline on
u8 fn_1_18B8C(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_18BBC(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}
#pragma dont_inline reset

#pragma cplusplus on
namespace std {
namespace __fn_1_18BD0 {
extern "C" void fn_1_18D0C(__node_base *removed, __node_base *root);
extern "C" void fn_1_18BD0(__ptr_set *self, __iterator p)
{
    __ptr_set::node *victim = static_cast<__ptr_set::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__ptr_set::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_18D0C(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

SPRNODE *RbParV(SPRNODE *n)
{
    return (SPRNODE *)(n->parent & ~1u);
}

SPRNODE *RbParRaw(SPRNODE *n)
{
    u32 *p = &n->parent;

    return (SPRNODE *)(*p & ~1u);
}

SPRNODE *RbPar(SPRNODE *n)
{
    return RbParRaw(n);
}

u8 RbRedRaw(SPRNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}

u8 RbRed(SPRNODE *n)
{
    u8 r = RbRedRaw(n);

    return r;
}

void RbSetParRaw(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}

void RbSetColor(SPRNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}

SPRNODE *RbMin(SPRNODE *volatile n)
{
    while (n->left != 0) {
        n = n->left;
    }
    return n;
}

#define RB_PARRAW(n) ((SPRNODE *)((n)->parent & ~1u))
#define RB_PAR(n) RbParRaw(n)
#define RB_RED(n) RbRedRaw(n)
#define RB_SETPAR(n, p) RbSetParRaw(&(n)->parent, (u32)(p))
#define RB_SETRED(n) ((n)->parent |= 1)
#define RB_SETBLK(n) ((n)->parent &= ~1u)

/* Left rotation around xp (w = xp->right). */
#define RB_ROTL(xp, w) \
    (xp)->right = (w)->left; \
    if ((w)->left != 0) { \
        RB_SETPAR((w)->left, xp); \
    } \
    RB_SETPAR(w, RB_PARRAW(xp)); \
    if ((xp) == RbParV(xp)->left) { \
        RbParV(xp)->left = (w); \
    } else { \
        RbParV(xp)->right = (w); \
    } \
    (w)->left = (xp); \
    RB_SETPAR(xp, w);

/* Right rotation around xp (w = xp->left). */
#define RB_ROTR(xp, w) \
    (xp)->left = (w)->right; \
    if ((w)->right != 0) { \
        RB_SETPAR((w)->right, xp); \
    } \
    RB_SETPAR(w, RB_PARRAW(xp)); \
    if ((xp) == RbParV(xp)->right) { \
        RbParV(xp)->right = (w); \
    } else { \
        RbParV(xp)->left = (w); \
    } \
    (w)->right = (xp); \
    RB_SETPAR(xp, w);

#pragma cplusplus on
namespace std {
namespace __fn_1_18D0C {
extern "C" void fn_1_18D0C(__node_base *removed, __node_base *root)
{
    __node_base *moved = removed;
    if (removed->left && removed->right) __increment(const_cast<const __node_base *&>(moved));
    __node_base *child = moved->left ? moved->left : moved->right;
    __node_base *parent = moved->parent;
    if (child) child->parent = parent;
    bool left;
    if (moved == moved->parent->left) {
        moved->parent->left = child;
        left = true;
    }
    else {
        moved->parent->right = child;
        left = false;
    }
    bool repair = moved->color() == black;
    if (moved != removed) {
        moved->parent = removed->parent;
        if (removed == moved->parent->left) moved->parent->left = moved;
        else moved->parent->right = moved;
        moved->left = removed->left;
        if (moved->left) moved->left->parent = moved;
        else parent = moved;
        moved->right = removed->right;
        if (moved->right) moved->right->parent = moved;
        else parent = moved;
        moved->set_color(removed->color());
        if (root == removed) root = moved;
    } else if (!child && removed == root) repair = false;
    if (repair) {
        while (child != root && (!child || child->color() == black)) {
            if (left) {
                __node_base *sibling = parent->right;
                if (sibling->color() == red) {
                    sibling->set_color(black);
                    parent->set_color(red);
                    __rotate_left(parent, root);
                    sibling = parent->right;
                }
                if ((!sibling->left || sibling->left->color() == black)
                    && (!sibling->right || sibling->right->color() == black)) {
                    sibling->set_color(red);
                    child = parent;
                    parent = child->parent;
                    left = child == parent->left;
                } else {
                    if (!sibling->right || sibling->right->color() == black) {
                        sibling->left->set_color(black);
                        sibling->set_color(red);
                        __rotate_right(sibling, root);
                        sibling = parent->right;
                    }
                    sibling->set_color(parent->color());
                    parent->set_color(black);
                    sibling->right->set_color(black);
                    __rotate_left(parent, root);
                    child = root;
                }
            } else {
                __node_base *sibling = parent->left;
                if (sibling->color() == red) {
                    sibling->set_color(black);
                    parent->set_color(red);
                    __rotate_right(parent, root);
                    sibling = parent->left;
                }
                if ((!sibling->left || sibling->left->color() == black)
                    && (!sibling->right || sibling->right->color() == black)) {
                    sibling->set_color(red);
                    child = parent;
                    parent = child->parent;
                    left = child == parent->left;
                } else {
                    if (!sibling->left || sibling->left->color() == black) {
                        sibling->right->set_color(black);
                        sibling->set_color(red);
                        __rotate_left(sibling, root);
                        sibling = parent->left;
                    }
                    sibling->set_color(parent->color());
                    parent->set_color(black);
                    sibling->left->set_color(black);
                    __rotate_right(parent, root);
                    child = root;
                }
            }
        }
        if (child) child->set_color(black);
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


#pragma dont_inline on
EVPAIR *fn_1_19AEC(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_17F8C(dst, set);
    return self;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Functor base dtor: restores the base vtable. */
void *fn_1_19C24(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = lbl_1_data_1188;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_19D10(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_19D64(p, srcv);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
EVPAIR *fn_1_19D64(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_19DB0(&dst->set, &src->set);
    return dst;
}
#pragma dont_inline reset

#pragma dont_inline on
FNSET *fn_1_19DB0(FNSET *dst, FNSET *src)
{
    fn_1_17F8C(dst, src);
    return dst;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_19DEC(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_19E20(void *alloc, u32 n, void *hint)
{
    void *p = OpNew(n << 4);

    if (p == 0) {
        fprintf(&__files[2], (char *)lbl_1_data_11B1);
        fn_800F6464();
    }
    return p;
}
#pragma dont_inline reset

void fn_1_19CE4(void *alloc, EVPAIR *elem)
{
    fn_1_15D68(elem, -1);
}

#pragma dont_inline off
FNSET *fn_1_19B44(FNSET *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            FNNODE **p = FnRoot(m);

            if (*p != 0) {
                FNNODE **q = FnRoot(m);

                fn_1_179F0(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline reset

void *fn_1_19BC8(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_114 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_19C7C(void *a)
{
}

void fn_1_19C80(void *a)
{
}

void *fn_1_19C84(void *a)
{
    return a;
}

void fn_1_19C88(void *a)
{
}

void fn_1_19C8C(void *a)
{
}

void fn_1_19C90(void *unused, void *ptr, s32 n)
{
    OpDelete(ptr);
}

void fn_1_19CB8(void *a, void *b)
{
}

void fn_1_19CBC(void *unused, void *ptr, s32 n)
{
    OpDelete(ptr);
}

/* vector<M781QENT> dtor shape: clear, free the buffer, free the object. */
M781GVEC *fn_1_19E84(M781GVEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_19F10(v);
        p2 = (void **)&v->data;
        if (*p2 != 0) {
            p3 = (void **)&v->data;
            d = *p3;
            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma dont_inline off
static M781QENT *M781_QEntDtor(M781QENT *x)
{
    return x;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_19F10 {
extern "C" void fn_1_19F10(__vector<__words<4> > *self)
{
    __words<4> *first = self->storage_ref();
    __words<4> *last = first + self->size_;
    while (last > first) {
        self->allocator_ref().destroy(--last);
    }
    self->size_ = 0;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;

/* greater<>: the entry due earlier is the top. */
static u8 QEntGt(M781QENT *a, M781QENT *b)
{
    s32 r = a->time > b->time;

    return r;
}

/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMP(t, s) \
    (t).msg = (s)->msg; \
    (t).time = (s)->time;

#pragma dont_inline on
/* vector<M781QENT> range construction: allocate and copy [first, last). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_19F6C {
extern "C" char lbl_1_data_119C[];
extern "C" char lbl_1_data_11B1[];
extern "C" void fn_1_19F6C(__vector<EventEntry, lbl_1_data_11B1> *self, const EventEntry *first, const EventEntry *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (self->size_ > self->max_size()) {
        __msl_error(lbl_1_data_119C);
    }
    if (count != 0) {
        self->storage_ref() = self->allocator_ref().allocate(count);
        self->capacity_ref() = count;
        EventEntry *out;
        out = self->begin();
        for (; first != last; ++first) {
            self->allocator_ref().construct(out, *first);
            ++out;
            ++self->size_;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline off

/* Placement new of a copied entry. */
#define QCONSTRUCT(ptr, src)     {         M781QENT *volatile c0 = (ptr);         M781QENT *volatile c1 = c0;         if (c1 != 0) {             M781QENT *c2 = c1;             QENT_COPY(c2, src)             {                 M781QENT *volatile c3 = c2;                 M781QENT *volatile c4 = c3;                 c1 = c4;             }         }     }

#pragma dont_inline off

/* vector<M781QENT>::insert(pos, n, value) from the MSL headers. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1A0EC {
extern "C" char lbl_1_data_11B1[];
extern "C" char lbl_1_data_11E6[];
extern "C" void fn_1_1A0EC(__vector<EventEntry, lbl_1_data_11B1> *self, EventEntry *position, u32 count, const EventEntry &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_11E6);
        }
        if (self->size_ + count <= self->capacity()) {
            EventEntry *last = self->end();
            u32 tail = last - position;
            const EventEntry *source = &value;
            if (count > tail) {
                EventEntry *out = last;
                while (count > tail) {
                    self->allocator_ref().construct(out, value);
                    ++out;
                    --count;
                    ++self->size_;
                }
                EventEntry *in = position;
                while (in < last) {
                    self->allocator_ref().construct(out, *in);
                    ++in;
                    ++out;
                    ++self->size_;
                }
            } else {
                EventEntry *in = last - count;
                EventEntry *out = last;
                while (in < last) {
                    self->allocator_ref().construct(out, *in);
                    ++in;
                    ++out;
                    ++self->size_;
                }
                if (last - (tail - count) <= source && source < last) {
                    source += count;
                }
                copy_backward(position, position + (tail - count), last);
            }
            fill_n(position, count, *source);
        } else {
            __vector<EventEntry, lbl_1_data_11B1> temporary(self->allocator_ref());
            u32 newSize = self->size_ + count;
            u32 newCapacity = self->capacity_ref() != 0 ? self->capacity_ref() : 1;
            while (newSize > newCapacity) {
                if (newCapacity < limit / 2) {
                    newCapacity *= 2;
                } else {
                    newCapacity = limit;
                }
            }
            temporary.storage_ref() = temporary.allocator_ref().allocate(newCapacity);
            temporary.capacity_ref() = newCapacity;
            EventEntry *out = temporary.storage_ref();
            EventEntry *in = self->begin();
            EventEntry *last = self->end();
            while (in < position) {
                temporary.allocator_ref().construct(out, *in);
                ++in;
                ++out;
                ++temporary.size_;
            }
            while (count != 0) {
                temporary.allocator_ref().construct(out, value);
                ++out;
                --count;
                ++temporary.size_;
            }
            while (in < last) {
                temporary.allocator_ref().construct(out, *in);
                ++in;
                ++out;
                ++temporary.size_;
            }
            temporary.swap(*self);
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* pop: pop_heap then drop the last element. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1A7F0 {
struct __queue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1AB14(EventEntry *first, EventEntry *last, less<EventEntry> compare);
extern "C" void fn_1_1A7F0(__queue *self)
{
    fn_1_1AB14(self->c.begin(), self->c.end(), self->comp);
    self->c.pop_back();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* push: append at the end, then push_heap. */
void fn_1_1A874(M781PQ *q, M781QENT *volatile ent)
{
    M781QENT **pd = &q->data;
    M781QENT *end = *pd + q->count;
    u8 c;
    u8 *pc;
    M781QENT **pd2;
    M781QENT *last;
    M781QENT **pd3;
    M781QENT *first;

    fn_1_1A0EC((M781GVEC *)q, end, 1, ent);
    c = q->cmp;
    pc = &c;
    pd2 = &q->data;
    last = *pd2 + q->count;
    pd3 = &q->data;
    first = *pd3;
    fn_1_1A9EC(first, last, pc);
}

/* push_heap. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1A9EC {
struct HeapPacket {
    s32 channel;
    s32 type;
    s32 context;
};
struct HeapEntry : HeapPacket {
    f32 time;
    HeapEntry(const HeapEntry &other) : HeapPacket(other), time(other.time) {}
    HeapEntry &operator=(const HeapEntry &other)
    {
        channel = other.channel;
        type = other.type;
        context = other.context;
        time = other.time;
        return *this;
    }
};
inline bool operator<(const HeapEntry &a, const HeapEntry &b) { return a.time > b.time; }
template <class T> struct heap_less {
    bool operator()(const T &a, const T &b) const { return bool(a < b); }
};
extern "C" void fn_1_1A9EC(HeapEntry *first, HeapEntry *last, heap_less<HeapEntry> compare)
{
    s32 count = last - first;
    if (count < 2) {
        return;
    }
    --count;
    s32 parent = (count - 1) / 2;
    HeapEntry *ancestor = first + parent;
    HeapEntry *position = first + count;
    if (compare(*ancestor, *position)) {
        HeapEntry saved(*position);
        do {
            *position = *ancestor;
            position = ancestor;
            if (position == first) {
                break;
            }
            --parent;
            parent /= 2;
            ancestor = first + parent;
        } while (compare(*ancestor, saved));
        *position = saved;
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* pop_heap. */
void fn_1_1AB14(M781QENT *first, M781QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    M781QENT t2;
    M781QENT t1;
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
            fn_1_1ADC0(first, n, 0, &t2, pc);
        }
    }
}

/* priority_queue ctor from a vector: copy the elements, then make_heap. */
M781PQ *fn_1_1A908(M781PQ *v, u8 *volatile cmp, M781PQ *src) /* MATCH HACK */
{
    M781QENT **pd1;
    M781QENT **pd2;
    M781QENT **pd3;
    M781QENT **pd4;
    M781PQ *self = v;
    M781PQ *self2 = self;
    M781PQ *srcv = src;
    M781PQ *volatile src2 = srcv; /* MATCH HACK */
    u8 *pc1;
    M781QENT *last;
    M781QENT *first;
    u8 *pc2;
    M781QENT *mlast;
    M781QENT *mfirst;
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
    fn_1_19F6C((M781GVEC *)self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = &v->data;
    mlast = *pd3 + v->count;
    pd4 = &v->data;
    mfirst = *pd4;
    fn_1_1AC38(mfirst, mlast, pc2);
    return v;
}

/* Sift-down call with the comparator copy. */
static inline void M781HeapAdjust(M781QENT *first, s32 len, s32 hole, M781QENT *val, u8 cmp)
{
    u8 *pc = &cmp;

    fn_1_1ADC0(first, len, hole, val, pc);
}

/* make_heap. */
void fn_1_1AC38(M781QENT *first, M781QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M781QENT *pp;
    M781QENT *cr;
    M781QENT *cl;
    s32 ci;
    s32 child;
    M781QENT *cp;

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
                M781QENT tmp;

                QENT_TMP(tmp, pp)
                QENT_COPY(pp, cp)
                M781HeapAdjust(first, n, child, &tmp, *cmp);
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

/* adjust_heap (sift down), the comparator is unused. */
static u8 QEntGt_783(M781QENT *a, M781QENT *b)
{
    u32 r = a->time > b->time;

    return r;
}
void fn_1_1ADC0(M781QENT *first, s32 len, s32 hole, M781QENT *val, u8 *cmp)
{
    M781QENT *dst = first + hole;
    s32 child = (hole + 1) * 2;
    M781QENT *cp;

    while (child <= len) {
        cp = first + child;
        if (child == len || QEntGt_783(cp, cp - 1)) {
            child--;
            cp--;
        }
        if (QEntGt_783(val, cp)) {
            (dst)->msg.key = (cp)->msg.key;      (dst)->msg.b = (cp)->msg.b;      (dst)->msg.c = (cp)->msg.c;      (dst)->time = (cp)->time;
            dst = cp;
            child++;
            child *= 2;
        } else {
            break;
        }
    }
    (dst)->msg.key = (val)->msg.key;      (dst)->msg.b = (val)->msg.b;      (dst)->msg.c = (val)->msg.c;      (dst)->time = (val)->time;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_1AEAC(s32 size, void *p)
{
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Print the message and abort (allocation failure). */
void fn_1_1AEB4(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}
#pragma dont_inline reset

/* Base object ctor: list node, vtable (data_1208), type; registers itself under its type. */
M781OBJ *fn_1_1AEF0(M781OBJ *thisP, s32 type)
{
    M781OBJ *base = thisP;
    M781REG *tmp;
    M781REG *reg;

    fn_1_1D484(&base->node);
    thisP->vtbl = (void **)lbl_1_data_1208;
    thisP->type = type;
    tmp = lbl_1_bss_B0;
    reg = tmp;
    fn_1_1B374(reg, thisP);
    return thisP;
}

void *fn_1_1AF74(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1D490(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* Registry ctor: becomes the singleton, builds the three maps. */
M781REG *fn_1_1B038(M781REG *thisP)
{
    M781REG *self;
    SPRCACHE *p1;
    SPRCACHE *p2;
    u8 types[2];
    u8 pre[2];
    u8 post[2];

    lbl_1_bss_B0 = thisP;
    self = thisP;
    fn_1_1C82C((M781TREE *)self, &types[0], &types[1]);
    p1 = &thisP->pre;
    fn_1_1CE2C((M781TREE *)p1, &pre[0], &pre[1]);
    p2 = &thisP->post;
    fn_1_1CE2C((M781TREE *)p2, &post[0], &post[1]);
    return thisP;
}
#pragma dont_inline reset


#pragma dont_inline off
static u8 ItEq(SPRNODE **a, SPRNODE **b)
{
    u8 e = *a == *b;

    return e;
}

static u8 ItNe(SPRNODE **a, SPRNODE **b)
{
    return !ItEq(a, b);
}

/* Base object dtor: reset the vtable, unlink from the type list. */
void *fn_1_1AFCC(M781OBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = (void **)lbl_1_data_1208;
        if (thisP != 0) {
            fn_1_1D490(&thisP->node, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

SPRCACHE *fn_1_1B0C4(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1C86C(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* Set (fn != 0) or clear the pre hook of a type. */
#pragma dont_inline on
/* Registry dtor: delete every object of every type (their dtors unlink them), free the list heads and the maps. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1B148 {
struct GameObject;
struct Node {
    Node *link0;
    Node *link4;
};
struct GameObject : Node {
    virtual ~GameObject();
    virtual void update() = 0;
    s32 category;
    s32 getCategory() const { return category; }
    Node *getNext() { return link0; }
    GameObject *next() { return static_cast<GameObject *>(link0); }
};
struct GameObjectGroup : Node {
    Node *getNext() { return link0; }
    Node *getPrevious() { return link4; }
    GameObject *begin() { return static_cast<GameObject *>(getNext()); }
    GameObject *back() { return static_cast<GameObject *>(getPrevious()); }
    GameObject *end() { return reinterpret_cast<GameObject *>(this); }
    bool empty() const { return link0 == this && link0 == link4; }
    s32 size()
    {
        s32 count = 0;
        GameObject *object = begin();
        while (object != end()) {
            ++count;
            object = object->next();
        }
        return count;
    }
};
typedef pair<const s32, GameObjectGroup *> __group_entry;
typedef __tree<__group_entry, __map_compare<s32, __group_entry> > __group_map;
typedef void (*Hook)();
typedef pair<const s32, Hook> __hook_entry;
typedef __tree<__hook_entry, __map_compare<s32, __hook_entry> > __hook_map;
extern "C" __iterator fn_1_1C3C8(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1C3C8(&entries, key); }
    __iterator begin() { return entries.begin(); }
    __iterator end() { return entries.end(); }
};
extern "C" __iterator fn_1_1C740(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1C4D4(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1C5FC(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1D2B8(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1D2B8(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1C740(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1C4D4(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_B0;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_B0;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void STD_DELETE(void *p);
extern "C" void fn_1_16FC4(const __node_base *&position);
extern "C" void fn_1_1D490(Node *self, s16 mode);
extern "C" void fn_1_1C86C(__hook_map *self, void *node);
extern "C" void fn_1_1C26C(__group_map *self, void *node);
extern "C" GameObjectManager *fn_1_1B148(GameObjectManager *self, s16 mode)
{
    if (self) {
        __iterator position = self->groups.begin();
        __iterator finish = self->groups.end();
        for (; !(position == finish); fn_1_16FC4(position.position)) {
            GameObjectGroup *group = __group_of(position).second;
            while (!group->empty()) {
                delete group->back();
            }
            GameObjectGroup *old = __group_of(position).second;
            if (old) {
                fn_1_1D490(old, 0);
                STD_DELETE(old);
            }
        }
        if (&self->postUpdate) {
            if (&self->postUpdate) {
                if (self->postUpdate.root()) {
                    fn_1_1C86C(&self->postUpdate, self->postUpdate.root());
                }
            }
        }
        if (&self->preUpdate) {
            if (&self->preUpdate) {
                if (self->preUpdate.root()) {
                    fn_1_1C86C(&self->preUpdate, self->preUpdate.root());
                }
            }
        }
        if (&self->groups) {
            if (&self->groups) {
                if (self->groups.entries.root()) {
                    fn_1_1C26C(&self->groups.entries, self->groups.entries.root());
                }
            }
        }
        if (self) {
            lbl_1_bss_B0 = 0;
        }
        if (mode > 0) {
            STD_DELETE(self);
        }
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Add an object to the list of its type; creates the list (and map entry) the first time. */
void fn_1_1B374(M781REG *reg, M781OBJ *obj)
{
    REGINS ins;
    SPRPAIR pair;
    REGITER it;
    REGITER found;
    s32 key;
    SPRNODE *volatile end; /* MATCH HACK */
    volatile s32 tmpk; /* MATCH HACK */
    LNODE *volatile hv; /* MATCH HACK */
    REGINS *pi;
    LNODE *head;
    LNODE *h2;
    SPRPAIR *pp;
    LNODE *lst;
    s32 kt2;
    LNODE *h3;
    SPRNODE *e2;
    s32 kt;
    SPRNODE **e1;

    kt = obj->type;
    key = kt;
    fn_1_1BDE8(&found.n, &reg->types, &key);
    it = found;
    e1 = &reg->types.root;
    e2 = (SPRNODE *)e1;
    end = e2;
    if (it.n == end) {
        head = OpNew(8);
        if (head != 0) {
            h2 = head;
            fn_1_1D484(h2);
            h3 = h2;
            head = h3;
        }
        hv = head;
        kt2 = obj->type;
        tmpk = kt2;
        pair.key = tmpk;
        pair.val = hv;
        fn_1_1C6D8(&ins, &reg->types, &pair);
        pi = &ins;
        it.n = pi->it;
    }
    pp = &it.n->pair;
    lst = (LNODE *)pp->val;
    (void)obj; // MATCH HACK
    fn_1_1D548(&obj->node, lst);
}
#pragma dont_inline reset

#pragma dont_inline on

typedef struct M781Bound_s {
    M781DELEGATE mfn;
    void *obj;
} M781BOUND;

#pragma dont_inline on
/* for_each callback: runs the object update (vtable +0xC). */
#pragma cplusplus on
class M781ObjV {
public:
    void *link[2];
    virtual ~M781ObjV() = 0;
    virtual void update() = 0;
};
#pragma cplusplus reset

#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_1B45C(M781UPDOBJ *obj)
{
    ((M781ObjV *)obj)->update();
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset

/* The list head of a type, or NULL. */
LNODE *fn_1_1B9BC(s32 key)
{
    M781REG *reg;
    SPRPAIR *pp;
    SPRNODE *e2;
    M781REG *tmp;
    M781REG *tmp2;
    SPRNODE *e1;
    SPRNODE *volatile it;
    SPRNODE *found;
    SPRNODE *volatile end;

    tmp = lbl_1_bss_B0;
    tmp2 = tmp;
    reg = tmp2;
    fn_1_1BDE8(&found, &reg->types, &key);
    it = found;
    e1 = (SPRNODE *)&reg->types.root;
    e2 = e1;
    end = e2;
    if (it == end) {
        return NULL;
    }
    pp = &it->pair;
    return (LNODE *)pp->val;
}

/* Number of live objects of a type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1BA48 {
struct GameObject;
struct Node {
    Node *link0;
    Node *link4;
};
struct GameObject : Node {
    virtual ~GameObject();
    virtual void update() = 0;
    s32 category;
    s32 getCategory() const { return category; }
    Node *getNext() { return link0; }
    GameObject *next() { return static_cast<GameObject *>(link0); }
};
struct GameObjectGroup : Node {
    Node *getNext() { return link0; }
    Node *getPrevious() { return link4; }
    GameObject *begin() { return static_cast<GameObject *>(getNext()); }
    GameObject *back() { return static_cast<GameObject *>(getPrevious()); }
    GameObject *end() { return reinterpret_cast<GameObject *>(this); }
    bool empty() const { return link0 == this && link0 == link4; }
    s32 size()
    {
        s32 count = 0;
        GameObject *object = begin();
        while (object != end()) {
            ++count;
            object = object->next();
        }
        return count;
    }
};
typedef pair<const s32, GameObjectGroup *> __group_entry;
typedef __tree<__group_entry, __map_compare<s32, __group_entry> > __group_map;
typedef void (*Hook)();
typedef pair<const s32, Hook> __hook_entry;
typedef __tree<__hook_entry, __map_compare<s32, __hook_entry> > __hook_map;
extern "C" __iterator fn_1_1BDE8(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1BDE8(&entries, key); }
    __iterator begin() { return entries.begin(); }
    __iterator end() { return entries.end(); }
};
extern "C" __iterator fn_1_1C740(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1C4D4(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1C5FC(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1D2B8(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1D2B8(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1C740(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1C4D4(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_B0;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_B0;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
inline GameObjectGroup *findGameObjectGroup(s32 category)
{
    GameObjectManager *manager = GameObjectManager::instance();
    __iterator position = manager->groups.find(category);
    if (position == manager->groups.end()) {
        return 0;
    }
    return __group_of(position).second;
}
extern "C" s32 fn_1_1BA48(s32 category)
{
    GameObjectGroup *group = findGameObjectGroup(category);
    if (group == 0) {
        return 0;
    }
    return group->size();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Tick one type: pre hook, update of every object of the type, post hook. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1B490 {
struct GameObject;
struct Node {
    Node *link0;
    Node *link4;
};
struct GameObject : Node {
    virtual ~GameObject();
    virtual void update() = 0;
    s32 category;
    s32 getCategory() const { return category; }
    Node *getNext() { return link0; }
    GameObject *next() { return static_cast<GameObject *>(link0); }
};
struct GameObjectGroup : Node {
    Node *getNext() { return link0; }
    Node *getPrevious() { return link4; }
    GameObject *begin() { return static_cast<GameObject *>(getNext()); }
    GameObject *back() { return static_cast<GameObject *>(getPrevious()); }
    GameObject *end() { return reinterpret_cast<GameObject *>(this); }
    bool empty() const { return link0 == this && link0 == link4; }
    s32 size()
    {
        s32 count = 0;
        GameObject *object = begin();
        while (object != end()) {
            ++count;
            object = object->next();
        }
        return count;
    }
};
typedef pair<const s32, GameObjectGroup *> __group_entry;
typedef __tree<__group_entry, __map_compare<s32, __group_entry> > __group_map;
typedef void (*Hook)();
typedef pair<const s32, Hook> __hook_entry;
typedef __tree<__hook_entry, __map_compare<s32, __hook_entry> > __hook_map;
extern "C" __iterator fn_1_1C3C8(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1C3C8(&entries, key); }
    __iterator begin() { return entries.begin(); }
    __iterator end() { return entries.end(); }
};
extern "C" __iterator fn_1_1C160(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1BEF4(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1C5FC(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1D2B8(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1D2B8(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1C160(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1BEF4(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_C;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_C;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" s32 fn_1_1BA48(s32 category);
extern "C" void fn_1_1B45C(GameObject *object);
extern "C" void fn_1_1D2D4(GameObjectGroup *group, void (*callback)(GameObject *));
extern "C" void fn_1_1B490(GameObjectManager *self, const __group_entry &entry)
{
    s32 category = entry.first;
    if (fn_1_1BA48(category) == 0) {
        return;
    }
    if (self->preUpdate.count(category) != 0) {
        self->preUpdate[category]();
    }
    fn_1_1D2D4(entry.second, fn_1_1B45C);
    if (self->postUpdate.count(category) != 0) {
        self->postUpdate[category]();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Per-frame engine tick: runs the per-type tick (fn_1_1B490) for every registered type. */
#pragma cplusplus on
extern "C" void fn_1_1B5FC(void)
{
    M781BOUND b3;
    M781BOUND b2;
    M781BOUND b;
    M781DELEGATE m3;
    M781DELEGATE m1;
    M781DELEGATE m2;
    SPRNODE *volatile it;
    SPRNODE *volatile it0;
    SPRNODE *volatile end;
    SPRNODE *volatile end0;
    M781REG *volatile t1;
    M781REG *volatile t2;
    M781DELEGATE *volatile pm3;
    M781BOUND *volatile pb0;
    M781BOUND *volatile pb1;
    SPRNODE *volatile e0;
    SPRNODE *volatile *volatile pe1;
    SPRNODE *volatile *volatile pi1;
    SPRPAIR *volatile pp0;
    M781REG *reg;
    M781BOUND *pb;
    M781BOUND *pb2;
    SPRNODE *volatile *pe;
    SPRNODE *volatile *pe2;
    SPRNODE **pbeg;
    SPRNODE *volatile *pi;
    SPRNODE *volatile *pi2;
    M781REG *ra;
    M781REG *rb;
    SPRPAIR *pp;
    M781REG *rc;
    void *o;
    SPRNODE *e1;
    SPRNODE *b0;

    t1 = lbl_1_bss_B0;
    t2 = t1;
    reg = t2;
    m1 = *(M781DELEGATE *)lbl_1_data_1218;
    m2 = m1;
    m3 = m2;
    pm3 = &m3;
    rc = reg;
    b.mfn = m3;
    pb0 = &b;
    pb = pb0;
    b.obj = rc;
    pb1 = &b;
    pb2 = &b;
    b2 = *pb2;
    ra = reg;
    e0 = (SPRNODE *)&ra->types.root;
    e1 = e0;
    end0 = e1;
    pe = &end0;
    pe1 = &end0;
    pe2 = &end0;
    end = *pe2;
    rb = reg;
    pbeg = &rb->types.begin;
    b0 = *pbeg;
    it0 = b0;
    pi = &it0;
    pi1 = &it0;
    pi2 = &it0;
    it = *pi2;
    (void)pb; /* MATCH HACK */
    (void)pe; /* MATCH HACK */
    (void)pi; /* MATCH HACK */
    (void)pb; /* MATCH HACK */
    (void)pe; /* MATCH HACK */
    (void)pi; /* MATCH HACK */
    while (it != end) {
        pp0 = &it->pair;
        pp = pp0;
        o = b2.obj;
        (((M781Cls *)o)->*(*(M781PMFARG *)&b2.mfn))(pp);
        fn_1_16FC4((void *)&it);
    }
    b3.mfn = b2.mfn;
    b3.obj = b2.obj;
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma cplusplus on
namespace std {
namespace __fn_1_1B7AC {
struct GameObject;
struct Node {
    Node *link0;
    Node *link4;
};
struct GameObject : Node {
    virtual ~GameObject();
    virtual void update() = 0;
    s32 category;
    s32 getCategory() const { return category; }
    Node *getNext() { return link0; }
    GameObject *next() { return static_cast<GameObject *>(link0); }
};
struct GameObjectGroup : Node {
    Node *getNext() { return link0; }
    Node *getPrevious() { return link4; }
    GameObject *begin() { return static_cast<GameObject *>(getNext()); }
    GameObject *back() { return static_cast<GameObject *>(getPrevious()); }
    GameObject *end() { return reinterpret_cast<GameObject *>(this); }
    bool empty() const { return link0 == this && link0 == link4; }
    s32 size()
    {
        s32 count = 0;
        GameObject *object = begin();
        while (object != end()) {
            ++count;
            object = object->next();
        }
        return count;
    }
};
typedef pair<const s32, GameObjectGroup *> __group_entry;
typedef __tree<__group_entry, __map_compare<s32, __group_entry> > __group_map;
typedef void (*Hook)();
typedef pair<const s32, Hook> __hook_entry;
typedef __tree<__hook_entry, __map_compare<s32, __hook_entry> > __hook_map;
extern "C" __iterator fn_1_1C3C8(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1C3C8(&entries, key); }
    __iterator begin() { return entries.begin(); }
    __iterator end() { return entries.end(); }
};
extern "C" __iterator fn_1_1C160(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1BEF4(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1C01C(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCD8(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1CCD8(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1C160(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1BEF4(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_B0;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_B0;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_1B7AC(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_1C01C(&manager->preUpdate, category);
        return;
    }
    if (manager->preUpdate.count(category) == 0) {
        manager->preUpdate.insert(make_pair(category, hook));
        return;
    }
    manager->preUpdate[category] = hook;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


#pragma dont_inline off
/* Set (fn != 0) or clear the post hook of a type. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1B8B4 {
struct GameObject;
struct Node {
    Node *link0;
    Node *link4;
};
struct GameObject : Node {
    virtual ~GameObject();
    virtual void update() = 0;
    s32 category;
    s32 getCategory() const { return category; }
    Node *getNext() { return link0; }
    GameObject *next() { return static_cast<GameObject *>(link0); }
};
struct GameObjectGroup : Node {
    Node *getNext() { return link0; }
    Node *getPrevious() { return link4; }
    GameObject *begin() { return static_cast<GameObject *>(getNext()); }
    GameObject *back() { return static_cast<GameObject *>(getPrevious()); }
    GameObject *end() { return reinterpret_cast<GameObject *>(this); }
    bool empty() const { return link0 == this && link0 == link4; }
    s32 size()
    {
        s32 count = 0;
        GameObject *object = begin();
        while (object != end()) {
            ++count;
            object = object->next();
        }
        return count;
    }
};
typedef pair<const s32, GameObjectGroup *> __group_entry;
typedef __tree<__group_entry, __map_compare<s32, __group_entry> > __group_map;
typedef void (*Hook)();
typedef pair<const s32, Hook> __hook_entry;
typedef __tree<__hook_entry, __map_compare<s32, __hook_entry> > __hook_map;
extern "C" __iterator fn_1_1C3C8(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1C3C8(&entries, key); }
    __iterator begin() { return entries.begin(); }
    __iterator end() { return entries.end(); }
};
extern "C" __iterator fn_1_1C160(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1BEF4(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1C01C(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCD8(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1CCD8(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1C160(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1BEF4(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_B0;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_B0;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_1B8B4(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_1C01C(&manager->postUpdate, category);
        return;
    }
    if (manager->postUpdate.count(category) == 0) {
        manager->postUpdate.insert(make_pair(category, hook));
        return;
    }
    manager->postUpdate[category] = hook;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


#pragma dont_inline on
/* Collects the objects of a type into out (a vector of pointers). */
void fn_1_1BB3C(s32 key, M781INTVEC *out)
{
    struct { LNODE *n; } cur;
    SPRNODE *volatile end; /* MATCH HACK */
    SPRNODE *found;
    SPRNODE *volatile it;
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
    M781REG *tmp3;
    LNODE *q2;
    SPRPAIR *pp;
    s32 **pd;
    LNODE *hd2;
    M781REG *reg;
    M781REG *r23;
    SPRNODE *e2;
    M781REG *tmp;
    M781REG *tmp2;
    SPRNODE *e1;

    out->count = 0;
    keyc = key;
    tmp = lbl_1_bss_B0;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_1BDE8(&found, &reg->types, &keyc);
    it = found;
    r23 = tmp3;
    e1 = (SPRNODE *)&r23->types.root;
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


M781VEC *fn_1_1BC6C(M781VEC *thisP, s16 del)
{
    if (thisP != 0) {
        void **p1 = &thisP->data;
        void **end = p1;
        void **p2;
        void **end2;

        if (*end != 0) {
            p2 = &thisP->data;
            end2 = p2;
            fn_1_1C86C((SPRCACHE *)thisP, (SPRNODE *)*end2);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M781VEC *fn_1_1BCE8(M781VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            void **p1 = &thisP->data;
            void **end = p1;
            void **p2;
            void **end2;

            if (*end != 0) {
                p2 = &thisP->data;
                end2 = p2;
                fn_1_1C26C((SPRCACHE *)thisP, (SPRNODE *)*end2);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M781VEC *fn_1_1BD6C(M781VEC *thisP, s16 del)
{
    if (thisP != 0) {
        void **p1 = &thisP->data;
        void **end = p1;
        void **p2;
        void **end2;

        if (*end != 0) {
            p2 = &thisP->data;
            end2 = p2;
            fn_1_1C26C((SPRCACHE *)thisP, (SPRNODE *)*end2);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1BDE8 {
extern "C" __iterator fn_1_1BDE8(__int_map *self, const s32 &key)
{
    __node_base *p = self->root();
    __node_base *found = reinterpret_cast<__node_base *>(&self->node_root.second());
    while (p) {
        if (!self->comp()(static_cast<__int_map::node *>(p)->value, key)) {
            found = p;
            p = p->left;
        } else {
            p = p->right;
        }
    }
    if (found == reinterpret_cast<__node_base *>(&self->node_root.second())
        || self->comp()(key, static_cast<__int_map::node *>(found)->value)) {
        return self->end();
    }
    return found;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


#pragma dont_inline off
/* map[key] (inserts a null entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1BEF4 {
extern "C" __int_map::node *fn_1_1CFD4(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_1BEF4(__int_map *self, const s32 &key)
{
    __int_map::node *before = 0;
    __int_map::node *parent = reinterpret_cast<__int_map::node *>(&self->node_root.second());
    __int_map::node *p = static_cast<__int_map::node *>(self->root());
    bool left = true;
    bool first = true;
    while (p) {
        parent = p;
        if (self->comp()(key, p->value)) {
            p = static_cast<__int_map::node *>(p->left);
            left = true;
        } else {
            before = parent;
            p = static_cast<__int_map::node *>(p->right);
            left = false;
            first = false;
        }
    }
    if (!before || self->comp()(before->value, key)) {
        return fn_1_1CFD4(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


#pragma dont_inline off
/* map::erase(key): returns 1 if the key was present. */
u8 fn_1_1C01C(SPRCACHE *m, s32 *key)
{
    REGITER res2;
    REGITER res;
    REGITER endit;
    REGITER it;
    SPRNODE *cur;
    SPRNODE *best;
    s32 *ka;
    s32 *kb;
    SPRNODE **rp;
    SPRNODE *best2;
    SPRNODE *e4;
    SPRNODE *e2;
    SPRNODE **ra;
    SPRNODE **ba;
    u8 *cp;
    SPRNODE **ea;
    u8 *cp2;
    u8 *volatile c; /* MATCH HACK */
    u8 *volatile c2;
    SPRNODE *volatile e;
    SPRNODE *volatile e3;
    REGITER *volatile pit;

    ra = &m->root;
    rp = ra;
    cur = *rp;
    ba = &m->root;
    best = (SPRNODE *)ba;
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
    if (best == (SPRNODE *)ea || (kb = &best->pair.key, cp2 = &m->cmp, c2 = cp2, (u8)(*key < *kb) != 0)) {
        e = (SPRNODE *)&m->root;
        e2 = e;
        res.n = e2;
    } else {
        best2 = best;
        res.n = best2;
    }
    res2 = res;
    e3 = (SPRNODE *)&m->root;
    e4 = e3;
    endit.n = e4;
    if (res2.n == endit.n) {
        return 0;
    }
    it = res2;
    pit = &it;
    fn_1_1D13C(m, &pit->n);
    return 1;
}
#pragma dont_inline reset


#pragma dont_inline off
/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1C160 {
extern "C" __iterator fn_1_1C160(__int_map *self, const s32 &key)
{
    __node_base *p = self->root();
    __node_base *found = reinterpret_cast<__node_base *>(&self->node_root.second());
    while (p) {
        if (!self->comp()(static_cast<__int_map::node *>(p)->value, key)) {
            found = p;
            p = p->left;
        } else {
            p = p->right;
        }
    }
    if (found == reinterpret_cast<__node_base *>(&self->node_root.second())
        || self->comp()(key, static_cast<__int_map::node *>(found)->value)) {
        return self->end();
    }
    return found;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


#pragma dont_inline on
#define SPRP_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1C26C(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1C26C(m, (c)->right); \
    } \
    fn_1_1C6D4(m); \
    fn_1_1D454(m, &(c)->pair); \
    fn_1_1D42C(fn_1_1C6CC(m), (c), 1);

#define SPRP_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPRP_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPRP_ERASE3(c) \
    } \
    fn_1_1C6D4(m); \
    fn_1_1C6CC(m); \
    OpDelete(b);

#define SPRP_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPRP_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPRP_ERASE2(b) \
    } \
    fn_1_1D420(m); \
    fn_1_1D41C(&m->root); \
    OpDelete(a);

/* Frees a subtree (post order). The caller checks for null. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1C26C {
struct Element {
    s32 key;
    void *data;
};
struct TreeNode {
    TreeNode *left;
    TreeNode *right;
    u32 parent;
    Element value;
};
struct Tree {
    u32 count;
    TreeNode *root;
};
extern "C" void *fn_1_1C6D4(Tree *self);
extern "C" void *fn_1_1C6CC(Tree *self);
extern "C" void fn_1_1D454(void *allocator, Element *element);
extern "C" void fn_1_1D42C(void *allocator, TreeNode *node, u32 count);
extern "C" void *fn_1_1D420(Tree *self);
extern "C" void *fn_1_1D41C(TreeNode **root);
extern "C" void fn_1_1C26C(Tree *self, TreeNode *node);
inline void destroyElement(void *, Element *element) { element->~Element(); }
inline void deallocateNode(void *, TreeNode *node, u32) { STD_DELETE(node); }
inline void destroy3(Tree *self, TreeNode *node)
{
    if (node->left) {
        fn_1_1C26C(self, node->left);
    }
    if (node->right) {
        fn_1_1C26C(self, node->right);
    }
    fn_1_1D454(fn_1_1C6D4(self), &node->value);
    fn_1_1D42C(fn_1_1C6CC(self), node, 1);
}
inline void destroy2(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy3(self, node->left);
    }
    if (node->right) {
        destroy3(self, node->right);
    }
    destroyElement(fn_1_1C6D4(self), &node->value);
    deallocateNode(fn_1_1C6CC(self), node, 1);
}
inline void destroy1(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy2(self, node->left);
    }
    if (node->right) {
        destroy2(self, node->right);
    }
    destroyElement(fn_1_1D420(self), &node->value);
    deallocateNode(fn_1_1D41C(&self->root), node, 1);
}
extern "C" void fn_1_1C26C(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy1(self, node->left);
    }
    if (node->right) {
        destroy1(self, node->right);
    }
    destroyElement(self, &node->value);
    deallocateNode(&self->root, node, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset

void *fn_1_1C6CC(void *p)
{
    return (u8 *)p + 4;
}

void fn_1_1C6D4(void *m)
{
}

#pragma dont_inline off
/* map::insert(pair): returns the node and whether it was new. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1C6D8 {
extern "C" const bool lbl_1_data_1226;
extern "C" const bool lbl_1_data_1227;
extern "C" __int_map::node *fn_1_1CE6C(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1C6D8(__int_map *self, const __int_pair &value)
{
    __node_base *before = 0;
    __node_base *parent = reinterpret_cast<__node_base *>(&self->node_root.second());
    __node_base *p = self->root();
    bool left = true;
    bool first = true;
    while (p) {
        parent = p;
        if (self->comp()(value, static_cast<__int_map::node *>(p)->value)) {
            p = p->left;
            left = true;
        } else {
            before = parent;
            p = p->right;
            left = false;
            first = false;
        }
    }
    if (!before || self->comp()(static_cast<__int_map::node *>(before)->value, value)) {
        p = fn_1_1CE6C(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1226);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1227);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

M781TREE *fn_1_1C82C(M781TREE *thisP, u8 *flag, u8 *flag2)
{
    void **end;
    void ***head;

    thisP->begin = 0;
    thisP->end = 0;
    thisP->flag = *flag;
    end = &thisP->end;
    head = &thisP->head;
    *head = end;
    return thisP;
}

#pragma dont_inline on
#define SPRQ_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1C86C(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1C86C(m, (c)->right); \
    } \
    fn_1_1CCD4(m); \
    fn_1_1D480(m, &(c)->pair); \
    fn_1_1D458(fn_1_1CCCC(m), (c), 1);

#define SPRQ_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPRQ_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPRQ_ERASE3(c) \
    } \
    fn_1_1CCD4(m); \
    fn_1_1CCCC(m); \
    OpDelete(b);

#define SPRQ_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPRQ_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPRQ_ERASE2(b) \
    } \
    fn_1_1D428(m); \
    fn_1_1D424(&m->root); \
    OpDelete(a);

/* Frees a subtree (post order). The caller checks for null. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1C86C {
struct Element {
    s32 key;
    void *data;
};
struct TreeNode {
    TreeNode *left;
    TreeNode *right;
    u32 parent;
    Element value;
};
struct Tree {
    u32 count;
    TreeNode *root;
};
extern "C" void *fn_1_1CCD4(Tree *self);
extern "C" void *fn_1_1CCCC(Tree *self);
extern "C" void fn_1_1D480(void *allocator, Element *element);
extern "C" void fn_1_1D458(void *allocator, TreeNode *node, u32 count);
extern "C" void *fn_1_1D428(Tree *self);
extern "C" void *fn_1_1D424(TreeNode **root);
extern "C" void fn_1_1C86C(Tree *self, TreeNode *node);
inline void destroyElement(void *, Element *element) { element->~Element(); }
inline void deallocateNode(void *, TreeNode *node, u32) { STD_DELETE(node); }
inline void destroy3(Tree *self, TreeNode *node)
{
    if (node->left) {
        fn_1_1C86C(self, node->left);
    }
    if (node->right) {
        fn_1_1C86C(self, node->right);
    }
    fn_1_1D480(fn_1_1CCD4(self), &node->value);
    fn_1_1D458(fn_1_1CCCC(self), node, 1);
}
inline void destroy2(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy3(self, node->left);
    }
    if (node->right) {
        destroy3(self, node->right);
    }
    destroyElement(fn_1_1CCD4(self), &node->value);
    deallocateNode(fn_1_1CCCC(self), node, 1);
}
inline void destroy1(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy2(self, node->left);
    }
    if (node->right) {
        destroy2(self, node->right);
    }
    destroyElement(fn_1_1D428(self), &node->value);
    deallocateNode(fn_1_1D424(&self->root), node, 1);
}
extern "C" void fn_1_1C86C(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy1(self, node->left);
    }
    if (node->right) {
        destroy1(self, node->right);
    }
    destroyElement(self, &node->value);
    deallocateNode(&self->root, node, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset

void *fn_1_1CCCC(void *p)
{
    return (u8 *)p + 4;
}

void fn_1_1CCD4(void *m)
{
}

#pragma dont_inline off
/* map::insert(pair): returns the node and whether it was new. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1CCD8 {
extern "C" const bool lbl_1_data_1224;
extern "C" const bool lbl_1_data_1225;
extern "C" __int_map::node *fn_1_1CFD4(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1CCD8(__int_map *self, const __int_pair &value)
{
    __node_base *before = 0;
    __node_base *parent = reinterpret_cast<__node_base *>(&self->node_root.second());
    __node_base *p = self->root();
    bool left = true;
    bool first = true;
    while (p) {
        parent = p;
        if (self->comp()(value, static_cast<__int_map::node *>(p)->value)) {
            p = p->left;
            left = true;
        } else {
            before = parent;
            p = p->right;
            left = false;
            first = false;
        }
    }
    if (!before || self->comp()(static_cast<__int_map::node *>(before)->value, value)) {
        p = fn_1_1CFD4(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1224);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1225);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


M781TREE *fn_1_1CE2C(M781TREE *thisP, u8 *flag, u8 *flag2)
{
    void **end;
    void ***head;

    thisP->begin = 0;
    thisP->end = 0;
    thisP->flag = *flag;
    end = &thisP->end;
    head = &thisP->head;
    *head = end;
    return thisP;
}

#pragma dont_inline on
/* Allocates a node under `parent`, links it and rebalances. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1CE6C {
extern "C" char lbl_1_data_1245[];
extern "C" void fn_1_68F4(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_125F[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_1245> __map_lbl_1_data_1245;
extern "C" __map_lbl_1_data_1245::node *fn_1_1CE6C(__map_lbl_1_data_1245 *self, __map_lbl_1_data_1245::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_125F);
    }
    __map_lbl_1_data_1245::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_68F4(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on
#pragma dont_inline reset

#pragma dont_inline on
/* Allocates a node under `parent`, links it and rebalances. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1CFD4 {
extern "C" char lbl_1_data_1245[];
extern "C" void fn_1_68F4(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_125F[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_1245> __map_lbl_1_data_1245;
extern "C" __map_lbl_1_data_1245::node *fn_1_1CFD4(__map_lbl_1_data_1245 *self, __map_lbl_1_data_1245::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_125F);
    }
    __map_lbl_1_data_1245::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_68F4(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on
#pragma dont_inline reset


#pragma dont_inline on
/* map::erase(iterator): *it is the node; unlinks, rebalances and frees it. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1D13C {
extern "C" void fn_1_18D0C(__node_base *removed, __node_base *root);
extern "C" void fn_1_1D13C(__int_map *self, __iterator p)
{
    __int_map::node *victim = static_cast<__int_map::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__int_map::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_18D0C(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on
#pragma dont_inline reset


void *fn_1_1D278(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_B0 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* for_each over a live list: moves each node to a temp list and back, calling fn(node) in
 * between. */
void fn_1_1D2D4(LNODE *list, void (*fn)(void *obj))
{
    u8 e0 = 0;

    if (list->next == list && list->next == list->prev) {
        e0 = 1;
    }
    if (e0 == 0) {
        LNODE tmp;
        LNODE *t = &tmp;
        u8 e1;

        fn_1_1D484(t);
        fn_1_1D578(list, &tmp);
        goto test;
    body: {
        LNODE *a = tmp.next;
        LNODE *b = a;
        LNODE *n = b;

        fn_1_1D4F4(n);
        fn_1_1D548(n, list);
        fn(n);
    }
    test:
        e1 = 0;
        if (tmp.next == &tmp && tmp.next == tmp.prev) {
            e1 = 1;
        }
        if (e1 == 0) {
            goto body;
        }
        fn_1_1D490(&tmp, 0);
    }
}

/* Unlink and self-link. */
void fn_1_1D4F4(LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Moves every node of the list before another list. */
void fn_1_1D578(LNODE *thisP, LNODE *other)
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
#pragma dont_inline reset

void *fn_1_1D3C4(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1D490(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_1D41C(void *root)
{
}

void fn_1_1D420(void *m)
{
}

void fn_1_1D424(void *root)
{
}

void fn_1_1D428(void *m)
{
}

void fn_1_1D42C(void *unused, void *ptr, s32 del)
{
    OpDelete(ptr);
}

void fn_1_1D454(void *m, void *pair)
{
}

void fn_1_1D458(void *unused, void *ptr, s32 del)
{
    OpDelete(ptr);
}

void fn_1_1D480(void *m, void *pair)
{
}

void fn_1_1D484(LNODE *n)
{
    n->next = n;
    n->prev = n;
}

/* Unlink (and optionally delete). */
void *fn_1_1D490(LNODE *n, s16 del)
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

/* Insert n after pos. */
void fn_1_1D518(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}

/* Insert n before pos. */
void fn_1_1D548(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}

inline GAMESHELL *ShellGet(void)
{
    return ShellInst;
}

/* list::sort(cmp): sort the next chain, then rebuild the prev links. */
void fn_1_1D600(LNODE *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->prev->next = NULL;
        n = fn_1_1D6B8(cmp, (LSN *)thisP->next);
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

#pragma dont_inline reset
/* list::sort merge sort: split, sort both halves recursively, merge. */
LSN *fn_1_1D6B8(LSNCMP cmp, LSN *head)
{
    LSN *first;
    LSN *second;

    if (head == 0) {
        return 0;
    }
    if (((LSN *)head)->next == 0) { // MATCH HACK
        return head;
    }
    first = head;
    second = fn_1_1DD60(first);
    first = fn_1_1D6B8(cmp, first);
    second = fn_1_1D6B8(cmp, second);
    return fn_1_1DDB4(cmp, first, second);
}

/* Splits the chain in half: returns the second half and terminates the first. */
#pragma dont_inline on
LSN *fn_1_1DD60(LSN *a)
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

/* Merges two sorted chains. */
LSN *fn_1_1DDB4(LSNCMP cmp, LSN *a, LSN *b)
{
    LSN *head[5];
    LSN **tail = &head[0];

    while (a != 0 && b != 0) {
        if (cmp(a, b)) {
            *tail = a;
            tail = (LSN **)a;
            a = a->next;
        } else {
            *tail = b;
            tail = (LSN **)b;
            b = b->next;
        }
    }
    if (a == 0) {
        *tail = b;
    } else {
        *tail = a;
    }
    return head[0];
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

GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = &ShellBaseVtbl;
        if (MgDataTbl[GwSystem.mgNo].type != MG_TYPE_BATTLE) {
            GAMESHELL *a = ShellInst;
            GAMESHELL *b = a;
            GAMESHELL *shell = b;
            s32 i;

            for (i = 0; i < 8; i++) {
                s32 player = shell->winner[i];

                if (player >= 0 && !_CheckFlag(GAME_FLAG_BATTLE_MG)) {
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

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __GameShell_Start {
struct OMOBJ;
struct OMOBJMAN;
extern "C" u8 lbl_1_bss_FC;
class MinigameCore {
public:
    virtual ~MinigameCore();
    virtual void setupObjects(OMOBJMAN *manager) = 0;
    virtual void updateGame();
    virtual void finishGame() = 0;
    s32 winners[4];
    u32 pad14[4];
    s32 returnHistory;
    s32 messageId;
    s32 messageFrames;
    s32 decrementMessageFrames()
    {
        s32 expired = 0;
        if (messageFrames > 0) {
            if ((messageFrames -= 1) == 0) {
                expired = 1;
            }
        }
        return expired;
    }
    s32 returnLevel() { if (lbl_1_bss_FC == 0) { return 1; } return returnHistory; }
};
extern "C" OMOBJMAN *omInitObjMan(s16 objMax, int prio);
extern "C" void omGameSysInit(OMOBJMAN *manager);
extern "C" OMOBJ *omAddObjEx(OMOBJMAN *manager, s16 prio, u16 modelCount, u16 motionCount, s16 group, void (*callback)(OMOBJ *));
extern "C" void GameShell_ObjFunc(OMOBJ *object);
extern "C" void GameShell_Start(MinigameCore *self, s32 objectLimit, s32 priority)
{
    OMOBJMAN *manager = omInitObjMan(objectLimit, priority);
    omGameSysInit(manager);
    self->setupObjects(manager);
    omAddObjEx(manager, 0, 0, 0, -1, GameShell_ObjFunc);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset

#pragma cplusplus on
class GameShellV {
public:
    virtual GameShellV *vdtor(s16 del);
    virtual void setup(OMOBJMAN *objman);
    virtual void update();
    virtual void onExit();
};
#pragma cplusplus reset

#pragma cplusplus on
extern "C" void GameShell_StartActor(GAMESHELL *shell)
{
    OMOBJMAN *objman = MgActorObjectSetup();

    ((GameShellV *)shell)->setup(objman);
    omAddObjEx(objman, 0, 0, 0, -1, GameShell_ObjFunc);
}
#pragma cplusplus off

void GameShell_SetNoFade(void)
{
    ShellNoFade = 1;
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
        GAMESHELL *shell;
        GAMESHELL *s;

        s = ShellInst;
        shell = s;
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

s32 GameShell_IsWinner(s32 player)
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
        if (player == winner[i]) {
            return 1;
        }
    }
    return 0;
}

void GameShell_MesStart(void)
{
    GAMESHELL *a = ShellInst;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 0);
}

void GameShell_MesFinish(void)
{
    GAMESHELL *a = ShellInst;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 1);
}

#pragma push
#pragma cplusplus reset
#pragma pop

#pragma push
#pragma cplusplus reset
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
#pragma pop

void GameShell_ShowRecord(s32 record)
{
    if (!_CheckFlag(GAME_FLAG_BATTLE_MG)) {
        GAMESHELL *a = ShellInst;
        GAMESHELL *b = a;
        GAMESHELL *shell = b;

        shell->mesId = GMesCreate(14, record);
        HuAudJinglePlay(0x67);
    }
}

void WipeFadeIn(void)
{
    WipeCreate(1, 5, 60);
}

void WipeFadeOut(void)
{
    WipeCreate(2, 0, 60);
}

void GameShell_Finish(void)
{
    ShellExitNormal = 1;
    omSysExitReq = 1;
}

void fn_1_1E7F8(void)
{
}

void GameShell_FadeOutWait(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
    while (WipeCheckEnd()) {
        ThreadYield(thread, 0);
    }
}

void GameShell_FadeInWait(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(1, 5, 60);
    while (WipeCheckEnd()) {
        ThreadYield(thread, 0);
    }
}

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

void fn_1_1E998(void)
{
}

/* Quaternion rotating direction a onto direction b (half angle via sqrt(2 + 2 dot)). */
void fn_1_1E99C(Quaternion *q, Vec *a, Vec *b)
{
    Vec na;
    Vec nb;
    Vec cross;
    f32 d1;
    f32 d2;
    f64 s;

    PSVECNormalize(a, &na);
    PSVECNormalize(b, &nb);
    d1 = PSVECDotProduct(&na, &nb);
    d2 = d1;
    s = sqrt(2.0 + 2.0 * d2);
    q->w = s / 2.0;
    s = 1.0 / s;
    PSVECCrossProduct(&na, &nb, &cross);
    q->x = cross.x * s;
    q->y = cross.y * s;
    q->z = cross.z * s;
}

#pragma dont_inline off
/* Default attributes applied to every new model (flags set by the two bss bytes). */
void fn_1_1ECF8(M781MODEL *thisP)
{
    if (lbl_1_bss_128 != 0) {
        fn_1_1F2BC(thisP, 0x4000);
    }
    if (lbl_1_bss_129 != 0) {
        fn_1_1F2BC(thisP, 0x40000040);
        fn_1_1F2BC(thisP, 0x40000001);
    }
}

M781MODEL *fn_1_1ED74(M781MODEL *thisP, void *data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->id = id;
    fn_1_1ECF8(thisP);
    return thisP;
}

M781MODEL *fn_1_1EE10(M781MODEL *thisP, s32 dataNum)
{

    thisP->id = -1;
    fn_1_1EE54(thisP, dataNum);
    return thisP;
}

void fn_1_1EE54(M781MODEL *thisP, s32 dataNum)
{
    fn_1_1F274(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_1ECF8(thisP);
}

M781MODEL *fn_1_1EEF4(M781MODEL *thisP, void *fn)
{
    s16 id = Hu3DHookFuncCreate(fn);

    thisP->id = id;
    fn_1_1ECF8(thisP);
    return thisP;
}

/* Maps a character slot (0..4) to its CharModel flag bit. */
s32 fn_1_1EF90(s32 n)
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

M781MODEL *fn_1_1EFFC(M781MODEL *thisP, s32 charNo, s32 kind)
{
    s16 id = CharModelCreate(charNo, fn_1_1EF90(kind));

    thisP->id = id;
    fn_1_1ECF8(thisP);
    return thisP;
}

/* Copy constructor: link to the source model. */
M781MODEL *fn_1_1F110(M781MODEL *thisP, M781MODEL *volatile src)
{
    s16 link;
    s16 id = (s16)src->id;

    link = Hu3DModelLink(id);

    thisP->id = link;
    fn_1_1ECF8(thisP);
    return thisP;
}
#pragma dont_inline reset

M781MODEL *fn_1_1F1C0(M781MODEL *thisP, M781MODEL *src)
{
    s16 link;
    s16 id = (s16)src->id;
    link = Hu3DModelLink(id);

    thisP->id = link;
    fn_1_1ECF8(thisP);
    return thisP;
}

/* Replaces the held model id, killing the previous model. */
s16 fn_1_1F274(M781MODEL *m, s16 id)
{
    if (m->id >= 0) {
        Hu3DModelKill(m->id);
    }
    return m->id = id;
}

void fn_1_1F2BC(M781MODEL *m, u32 attr)
{
    Hu3DModelAttrSet(m->id, attr);
}

void fn_1_1F2F4(M781MODEL *m, u32 attr)
{
    Hu3DModelAttrReset(m->id, attr);
}

u32 fn_1_1F32C(M781MODEL *m)
{
    return Hu3DModelAttrGet((s16)m->id);
}

/* Applies position (+0x18), rotation (+0x24) and scale (+0x30) of a transform record. */
void fn_1_1F360(M781MODEL *m, f32 *xf)
{
    s16 id = m->id;

    Hu3DModelPosSet(id, xf[6], xf[7], xf[8]);
    Hu3DModelRotSet(id, xf[9], xf[10], xf[11]);
    Hu3DModelScaleSet(id, xf[12], xf[13], xf[14]);
}

void fn_1_1F3DC(M781MODEL *m, Vec *pos)
{
    Hu3DModelPosSet(m->id, pos->x, pos->y, pos->z);
}

Vec *fn_1_1F424(M781MODEL *m, Vec *pos)
{
    Hu3DModelPosGet((s16)m->id, pos);
    return pos;
}

void fn_1_1F46C(M781MODEL *m, Vec *rot)
{
    Hu3DModelRotSet(m->id, rot->x, rot->y, rot->z);
}

Vec *fn_1_1F4B4(M781MODEL *m, Vec *rot)
{
    Hu3DModelRotGet((s16)m->id, rot);
    return rot;
}

/* Y rotation only. */
void fn_1_1F4FC(M781MODEL *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->id, lbl_1_rodata_780, y, lbl_1_rodata_780);
}

/* Y rotation. */
f32 fn_1_1F54C(M781MODEL *m)
{
    Vec rot;

    Hu3DModelRotGet((s16)m->id, &rot);
    return rot.y;
}

void fn_1_1F588(M781MODEL *m, Vec *scale)
{
    Hu3DModelScaleSet(m->id, scale->x, scale->y, scale->z);
}

void fn_1_1F5D0(M781MODEL *m, f32 scale)
{
    Hu3DModelScaleSet(m->id, scale, scale, scale);
}

void fn_1_1F618(M781MODEL *m, f32 level)
{
    Hu3DModelTPLvlSet(m->id, level);
}

void fn_1_1F650(M781MODEL *m, s16 layer)
{
    Hu3DModelLayerSet(m->id, layer);
}

void fn_1_1F688(M781MODEL *m, u16 camBit)
{
    Hu3DModelCameraSet(m->id, camBit);
}

u8 fn_1_1F6C0(M781MODEL *m, u16 camBit)
{
    return Hu3DModelCameraInfoSet((s16)m->id, camBit) != 0;
}

void fn_1_1F70C(M781MODEL *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)thisP->id, objName);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}

void fn_1_1F774(M781MODEL *m, u8 dynamic)
{
    Hu3DModelLightInfoSet(m->id, (u8)!dynamic);
}

void fn_1_1F7B8(M781MODEL *m, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[m->id];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}

void fn_1_1F7FC(M781MODEL *thisP, void *p)
{

    Hu3DData[thisP->id].hookData = p;
}

Mtx *fn_1_1F81C(M781MODEL *m)
{
    return &Hu3DData[m->id].mtx;
}

void fn_1_1F83C(M781MODEL *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->id].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);

}

void fn_1_1F8A4(M781MODEL *m, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)m->id, objName, mtx);
}

HSF_OBJECT *fn_1_1F8E8(M781MODEL *m, char *objName)
{
    HSF_OBJECT *obj = Hu3DModelObjPtrGet((s16)m->id, objName);

    return obj;
}

/* Collects the name of every HSF object of the model into out (vector of char *). */
void fn_1_1F934(M781MODEL *thisP, M781GVEC *out)
{
    out->count = 0;
    if (thisP->id >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->id].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            void **pd = (void **)&out->data;
            void **at = (void **)((u8 *)*pd + out->count * 4);

            VecInsert((M781INTVEC *)out, (s32 *)at, 1, (s32 *)obj);
        }
    }
}

#pragma dont_inline on
/* Same list minus the given name. */
void fn_1_1F9E0(M781MODEL *thisP, M781GVEC *out, char *name)
{
    M781GVEC tmp;
    M781GVEC *a = &tmp;
    M781GVEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_12E48(b, 1, (s32 *)&name);
    fn_1_1FB98(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        OpDelete(d);
    }
}
#pragma dont_inline reset

M781INTVEC *fn_1_1FA78(M781INTVEC *thisP, s16 del)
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

M781INTVEC *fn_1_1FB0C(M781INTVEC *thisP, s16 del)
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

/* Collects the object names like fn_1_1F934, then removes every name that is in `names`. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1FB98 {
struct HSF_OBJECT {
    char *name;
    u8 pad4[0x140];
};
struct HSF_DATA {
    u8 pad0[0x4C];
    HSF_OBJECT *object;
    u8 pad50[0x1C];
    s16 objectNum;
};
struct HU3D_MODEL {
    u8 pad0[0xC4];
    HSF_DATA *hsf;
    u8 padC8[0x6C];
};
extern "C" HU3D_MODEL *Hu3DData;
extern "C" int strcmp(const char *a, const char *b);
template <class T> struct PointerList {
    u32 capacity;
    u32 count;
    T *data;
    T *&storage_ref() { return data; }
    u32 size() const { return count; }
    bool empty() const { return count == 0; }
    T *begin() { return storage_ref(); }
    T *end() { return storage_ref() + count; }
    T &operator[](u32 index) { return storage_ref()[index]; }
    void clear() { count = 0; }
    void push_back(const T &value);
};
typedef PointerList<u32> WordList;
extern "C" void VecInsert(WordList *self, u32 *position, u32 number, const u32 &value);
extern "C" u32 *fn_1_20920(WordList *self, u32 *position);
template <> inline void PointerList<u32>::push_back(const u32 &value) { VecInsert(this, end(), 1, value); }
struct NameList {
    WordList words;
    typedef char **iterator;
    iterator begin() { return reinterpret_cast<iterator>(words.begin()); }
    iterator end() { return reinterpret_cast<iterator>(words.end()); }
    u32 size() const { return words.size(); }
    bool empty() const { return words.empty(); }
    char *&operator[](u32 index) { return reinterpret_cast<char *&>(words[index]); }
    void clear() { words.clear(); }
    void push_back(char *const &name)
    {
        const u32 &word = reinterpret_cast<const u32 &>(name);
        VecInsert(&words, words.end(), 1, word);
    }
    iterator erase(iterator position)
    {
        return reinterpret_cast<iterator>(fn_1_20920(&words, reinterpret_cast<u32 *>(position)));
    }
};
extern "C" void fn_1_1FB98(s16 *model, NameList *found, NameList *names)
{
    u32 n;
    found->clear();
    if (*model >= 0) {
        HSF_DATA *hsf = Hu3DData[*model].hsf;
        s32 i;
        HSF_OBJECT *object = hsf->object;
        for (i = 0; i < hsf->objectNum; i++, object++) {
            found->push_back(object->name);
        }
    }
    if (!found->empty() && !names->empty()) {
        for (n = 0; n < names->size(); n++) {
            for (NameList::iterator it = found->begin(); it != found->end(); ++it) {
                if (strcmp((*names)[n], *it) == 0) {
                    it = found->erase(it) - 1;
                }
            }
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void fn_1_1FD14(M781MODEL *m)
{
    Hu3DModelShadowSet(m->id);
}

/* Object flags live in the const data (+8). Show / hide bits. */
void fn_1_1FD44(M781MODEL *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->id, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}

void fn_1_1FDA8(M781MODEL *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->id, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}

void fn_1_1FE0C(M781MODEL *m)
{
    Hu3DModelShadowReset(m->id);
}

void fn_1_1FE3C(M781MODEL *m)
{
    Hu3DModelShadowMapSet(m->id);
}

void fn_1_1FE6C(M781MODEL *m, char *objName)
{
    Hu3DModelShadowMapObjSet(m->id, objName);
}

void fn_1_1FEA4(M781MODEL *m)
{
    Hu3DModelShadowMapReset(m->id);
}

void fn_1_1FED4(M781MODEL *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->id, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}

void fn_1_1FF38(M781MODEL *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->id, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}

void fn_1_1FF98(M781MODEL *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->id, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}

/* Hide an object: flag 0x400 and zero scale. */
void fn_1_1FFF8(M781MODEL *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->id, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    HSF_TRANSFORM *t;

    obj->flags |= 0x400;
    t = &obj->mesh.base;
    t->scale.x = lbl_1_rodata_780;
    t->scale.y = lbl_1_rodata_780;
    t->scale.z = lbl_1_rodata_780;
}

/* Show an object: clear flag 0x400 and reset the scale to 1. */
void fn_1_2008C(M781MODEL *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->id, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    HSF_TRANSFORM *t;

    obj->flags &= ~0x400;
    t = &obj->mesh.base;
    t->scale.x = lbl_1_rodata_784;
    t->scale.y = lbl_1_rodata_784;
    t->scale.z = lbl_1_rodata_784;
}

Vec *fn_1_20120(M781MODEL *m, char *objName, Vec *pos)
{
    Hu3DModelObjPosGet((s16)m->id, objName, pos);
    return pos;
}

void fn_1_20170(M781MODEL *m, f32 time)
{
    Hu3DMotionTimeSet(m->id, time);
}

void fn_1_201A8(M781MODEL *m, f32 time)
{
    Hu3DMotionOverlayTimeSet(m->id, time);
}

void fn_1_201E0(M781MODEL *m, f32 time)
{
    Hu3DMotionShapeTimeSet(m->id, time);
}

void fn_1_20218(M781MODEL *m, f32 start, f32 end)
{
    if ((s16)Hu3DMotionShiftIDGet(m->id) < 0) {
        Hu3DMotionStartEndSet(m->id, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(m->id, start, end);
    }
}

f32 fn_1_20290(M781MODEL *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->id) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->id);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->id) - lbl_1_rodata_784;
    }
    return t;
}

f32 fn_1_20314(M781MODEL *m)
{
    return Hu3DMotionOverlayTimeGet((s16)m->id);
}

f32 fn_1_20348(M781MODEL *m)
{
    return Hu3DMotionShapeTimeGet((s16)m->id);
}

f32 fn_1_2037C(M781MODEL *m)
{
    return Hu3DMotionMaxTimeGet((s16)m->id);
}

f32 fn_1_203B0(M781MODEL *m)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)m->id);
}

f32 fn_1_203E4(M781MODEL *m)
{
    return Hu3DMotionShapeMaxTimeGet((s16)m->id);
}

/* Motion speed (flag: value is in frames, convert to the engine unit) for main, shift and cluster motions. */
void fn_1_20418(M781MODEL *thisP, f32 speed, u8 inFrames)
{
    f64 s;
    f32 sf;
    s32 i;

    if (inFrames != 0) {
        s = lbl_1_rodata_788 * (lbl_1_rodata_790 * speed);
    } else {
        s = speed;
    }
    sf = s;
    Hu3DMotionSpeedSet(thisP->id, sf);
    Hu3DMotionShiftSpeedSet(thisP->id, sf);
    for (i = 0; i < 4; i++) {
        if (Hu3DData[thisP->id].motIdCluster[i] >= 0) {
            Hu3DMotionClusterSpeedSet(thisP->id, i, sf);
        }
    }
}

void fn_1_20520(M781MODEL *thisP, f32 speed, u8 inFrames)
{
    f64 s;

    if (inFrames != 0) {
        s = lbl_1_rodata_788 * (lbl_1_rodata_790 * speed);
    } else {
        s = speed;
    }
    {
        s16 id = (s16)thisP->id;

        Hu3DMotionShapeSpeedSet(id, s);
    }
}

/* True when the main motion has ended (and no shift is running). */
u8 fn_1_205C0(M781MODEL *m)
{
    u8 done = 0;

    if ((s16)Hu3DMotionShiftIDGet((s16)m->id) < 0 && Hu3DMotionEndCheck((s16)m->id)) {
        done = 1;
    }
    return done;
}

/* Shape motion finished? (1 when there is none) */
#pragma dont_inline on
s32 fn_1_20628(M781MODEL *thisP)
{
    u32 attr;
    f32 t;
    f32 max;
    f32 t0;
    f32 max0;

    if (Hu3DMotionShapeIDGet((s16)thisP->id) < 0) {
        return 1;
    }
    attr = Hu3DModelMotionAttrGet((s16)thisP->id) & 0xBFFFFFFF;
    if ((attr & 0x40000040) != 0) {
        return 0;
    }
    t0 = Hu3DMotionShapeTimeGet((s16)thisP->id);
    t = t0;
    if ((attr & 0x40000100) != 0) {
        return t <= 0.0f;
    }
    max0 = Hu3DMotionShapeMaxTimeGet((s16)thisP->id);
    max = max0;
    return t >= max;
}
#pragma dont_inline off

u8 fn_1_20750(M781MODEL *m)
{
    return Hu3DMotionOverlayEndCheck((s16)m->id) != 0;
}

void fn_1_20794(M781MODEL *m)
{
    Hu3DMotionCalc(m->id);
}

void fn_1_207C4(M781MODEL *m)
{
    Hu3DMotionOverlayReset(m->id);
}

void fn_1_207F4(M781MODEL *m, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(m->id, objName, attr);
}

void fn_1_20834(M781MODEL *m, char *objName, s16 hookId)
{
    Hu3DModelHookSet(m->id, objName, hookId);
}

void fn_1_20874(M781MODEL *m)
{
    Hu3DModelHookReset(m->id);
}

/* Moves model `hookId` to the world position of one of this model's objects. */
void fn_1_208A4(M781MODEL *m, char *objName, s16 hookId)
{
    Vec pos;

    Hu3DModelObjPosGet(m->id, objName, &pos);
    Hu3DModelPosSet(hookId, pos.x, pos.y, pos.z);
}

void fn_1_208F8(void)
{
    lbl_1_bss_128 = 1;
}

void fn_1_2090C(void)
{
    lbl_1_bss_129 = 1;
}

#pragma dont_inline off
static u32 MtNext(M781MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_7D0[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_7D0[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_7D0[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}

void **fn_1_20920(M781GVEC *v, void **it)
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

/* init_genrand. */
void fn_1_209B0(M781MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}

/* init_by_array. */
void fn_1_20A24(M781MT *r, u32 *key, u32 len)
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

/* genrand_int32 (the standalone copy). */
u32 fn_1_20BE8(M781MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_7D0[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_7D0[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_7D0[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}

/* genrand_int31: the tempered word >> 1. */
s32 fn_1_20D74(M781MT *r)
{
    return MtNext(r) >> 1;
}

/* genrand_real1-like: the tempered word scaled by 2^-32. */
f32 fn_1_20F0C(M781MT *r)
{
    return lbl_1_rodata_7D8 * MtNext(r);
}

/* genrand_real2-like: tempered word * 2^-32. */
f32 fn_1_210D0(M781MT *r)
{
    return fn_1_20BE8(r) * lbl_1_rodata_7D8;
}

/* genrand_real3-like: (word + 0.5) * 2^-32. */
f32 fn_1_21294(M781MT *r)
{
    return (lbl_1_rodata_7E8 + fn_1_20BE8(r)) * lbl_1_rodata_7D8;
}

/* genrand_res53: 53 random bits from two tempered words. */
f64 fn_1_21468(M781MT *r)
{
    u32 a = fn_1_20BE8(r) >> 5;
    u32 b = fn_1_20BE8(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}

/* genrand_res24: 23 random bits scaled to [0, 1). */
f32 fn_1_217E0(M781MT *r)
{
    u32 v = MtNext(r) >> 9;

    return lbl_1_rodata_800 * v;
}
#pragma dont_inline reset


/* Plane through three points: normal = (p0 - p1) x (p1 - p2), through p0. */
void fn_1_219B0(M781PLANE *pl, Vec *p0, Vec *p1, Vec *p2)
{
    Vec a;
    Vec b;

    PSVECSubtract(p0, p1, &a);
    PSVECSubtract(p1, p2, &b);
    PSVECCrossProduct(&a, &b, &pl->n);
    fn_1_21A34(pl, &pl->n, p0);
}

/* Plane from a direction and a point: n = normalize(dir), d = -dot(n, point). */
void fn_1_21A34(M781PLANE *pl, Vec *dir, Vec *pt)
{
    f32 dot;

    PSVECNormalize(dir, &pl->n);
    dot = PSVECDotProduct(&pl->n, pt);
    pl->d = -dot;
}

/* Char object ctor: slot, then the char wrapper for that slot's character. */
void *fn_1_21A90(void *p, s32 slot, s32 arg)
{
#define CHROBJ ((M781CHROBJ *)p)
    fn_1_21B50(&CHROBJ->slot, slot);
    fn_1_1460C(&CHROBJ->ch, GwPlayerConf[slot].charNo, arg);
    return p;
#undef CHROBJ
}

void *fn_1_21AF8(void *p, s16 del)
{
#define CHROBJ ((M781CHROBJ *)p)
    if (CHROBJ != 0) {
        fn_1_147A8(&CHROBJ->ch, 0);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
#undef CHROBJ
}

#pragma dont_inline on
void fn_1_21B50(s32 *p, s32 v)
{
    *p = v;
}
#pragma dont_inline reset

/* Pad number of the player of a char object (-1 for a COM). */
s32 fn_1_21B58(void *p)
{
#define CHROBJ ((M781CHROBJ *)p)
    s32 pad;

    if ((u8)fn_1_21BF8((s32 *)p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
#undef CHROBJ
}

s32 fn_1_21BC0(s32 *p)
{
    return GwPlayerConf[*p].charNo;
}

s32 fn_1_21BDC(s32 *p)
{
    return GwPlayerConf[*p].grp;
}

s32 fn_1_21BF8(s32 *p)
{
    return GwPlayerConf[*p].iscom != 0;
}

s32 fn_1_21C24(s32 *p)
{
    return GwPlayerConf[*p].dif;
}

#pragma dont_inline off
/* Input layer: a COM player (iscom != 0) has no pad (-1). */
static s32 M781_ChrIsCom(s32 *p)
{
    return GwPlayerConf[*p].iscom != 0;
}

static s32 M781_ChrPad(s32 *p)
{
    return (u8)M781_ChrIsCom(p) ? -1 : GwPlayerConf[*p].padNo;
}

/* Rumble request (type 0..2) for player *self, only when rumble is enabled. */
void fn_1_21C40(s32 *self, s32 type, s32 time)
{
    s32 player;

    if (lbl_1_data_12E8[0] != 0) {
        player = *self;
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
                return;
            }
        }
    }
}

/* True when every human player's pad is connected and has rumble. */
s32 fn_1_21D10(void)
{
    M781S16VEC *pv2;
    s32 i;
    s32 j;
    s32 n;
    s32 cnt;
    s16 pad;
    s16 *pp2;
    s32 ok;
    s32 ok2;
    M781S16VEC *pv;
    u16 *old;
    u16 *old2;
    u16 *at;
    s32 t;
    s16 *pp;
    M781S16VEC v;

    if ((s32)GwCommon.vibrateF == 0) {
        return 0;
    }
    pv = &v;
    pv2 = pv;
    pv2->unk0 = 0;
    pv2->count = 0;
    pv2->data = 0;
    fn_1_22AE8(pv2, 4, (u16 *)lbl_1_data_12EA);
    v.count = 0;
    for (i = 0; i < 4; i++) {
        if (GwPlayerConf[i].iscom == 0) {
            at = v.data + v.count;
            fn_1_22BE4(&v, at, 1, (u16 *)&GwPlayerConf[i].padNo);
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
        pp = (s16 *)(v.data + j);
        pp2 = pp;
        pad = (s16)*pp2;
        if ((s16)HuPadStatGet(pad) != 0 || (HuPadRumbleGet() & lbl_1_rodata_840[(s16)pad]) != 0) {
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

/* Vector buffer owners (3 nested / 2 nested destructor shapes). */
M781INTVEC *fn_1_21EC8(M781INTVEC *thisP, s16 del)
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

M781INTVEC *fn_1_21F5C(M781INTVEC *thisP, s16 del)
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

#define M781_PAD_READER(NAME, TYPE, ARR, ZERO) \
    TYPE NAME(s32 *p) \
    { \
        s32 pad = M781_ChrPad(p); \
        return pad < 0 ? (TYPE)ZERO : ARR[pad]; \
    }

/* button state of the player's pad (0 for COM players). */
M781_PAD_READER(fn_1_21FE8, u16, HuPadBtn, 0)
M781_PAD_READER(fn_1_22098, u16, HuPadBtnDown, 0)
M781_PAD_READER(fn_1_22148, u16, HuPadBtnRep, 0)

/* main stick x of the player's pad (0 for COM players). */
f32 fn_1_221F8(s32 *p)
{
    s32 pad = M781_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadStkXf[pad];
    }

    return v;
}

/* main stick y of the player's pad (0 for COM players). */
#pragma cplusplus on
namespace std {
namespace __fn_1_222C0 {
struct PlayerConfig {
    s16 character;
    s16 pad;
    s16 difficulty;
    s16 group;
    s16 type;
};
extern "C" PlayerConfig GwPlayerConf[];
struct PlayerInfo {
    s32 playerNo;
    bool isComputer() { return GwPlayerConf[playerNo].type != 0; }
    s32 padNo() { return isComputer() ? -1 : GwPlayerConf[playerNo].pad; }
};
extern "C" f32 HuPadStkYf[4];
extern "C" f32 fn_1_222C0(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0.0f : HuPadStkYf[pad];
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* sub stick x of the player's pad (0 for COM players). */
#pragma cplusplus on
namespace std {
namespace __fn_1_22388 {
struct PlayerConfig {
    s16 character;
    s16 pad;
    s16 difficulty;
    s16 group;
    s16 type;
};
extern "C" PlayerConfig GwPlayerConf[];
struct PlayerInfo {
    s32 playerNo;
    bool isComputer() { return GwPlayerConf[playerNo].type != 0; }
    s32 padNo() { return isComputer() ? -1 : GwPlayerConf[playerNo].pad; }
};
extern "C" f32 HuPadSubStkXf[4];
extern "C" f32 fn_1_22388(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0.0f : HuPadSubStkXf[pad];
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* sub stick y of the player's pad (0 for COM players). */
#pragma cplusplus on
namespace std {
namespace __fn_1_22450 {
struct PlayerConfig {
    s16 character;
    s16 pad;
    s16 difficulty;
    s16 group;
    s16 type;
};
extern "C" PlayerConfig GwPlayerConf[];
struct PlayerInfo {
    s32 playerNo;
    bool isComputer() { return GwPlayerConf[playerNo].type != 0; }
    s32 padNo() { return isComputer() ? -1 : GwPlayerConf[playerNo].pad; }
};
extern "C" f32 HuPadSubStkYf[4];
extern "C" f32 fn_1_22450(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0.0f : HuPadSubStkYf[pad];
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* left / right trigger of the player's pad (0 for COM players). */
M781_PAD_READER(fn_1_22518, f32, HuPadTrigLf, 0.0f)
M781_PAD_READER(fn_1_225E0, f32, HuPadTrigRf, 0.0f)

/* digital stick state of the player's pad (0 for COM players). */
M781_PAD_READER(fn_1_226A8, u8, HuPadDStk, 0)
M781_PAD_READER(fn_1_22754, u8, HuPadDStkRep, 0)
M781_PAD_READER(fn_1_22800, u8, HuPadDStkDown, 0)

u16 fn_1_228AC(s32 *p)
{
    s32 pad = M781_ChrPad(p);

    return pad < 0 ? (u16)0 : (u16)HuPadStkDirGet(pad);
}

#pragma cplusplus on
namespace std {
namespace __fn_1_22958 {
struct PlayerConfig {
    s16 character;
    s16 pad;
    s16 difficulty;
    s16 group;
    s16 type;
};
extern "C" PlayerConfig GwPlayerConf[];
struct PlayerInfo {
    s32 playerNo;
    bool isComputer() { return GwPlayerConf[playerNo].type != 0; }
    s32 padNo() { return isComputer() ? -1 : GwPlayerConf[playerNo].pad; }
};
extern "C" u16 HuPadSubStkDirGet(s16 pad);
extern "C" s32 fn_1_22958(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0 : HuPadSubStkDirGet(pad);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#undef M781_PAD_READER

#pragma dont_inline on
f32 fn_1_22A04(s32 *p)
{
    s32 ch = GwPlayerConf[*p].charNo;

    return CharModelHeightGet(ch);
}

void fn_1_22A54(u8 v)
{
    lbl_1_data_12E8[0] = v;
}

M781INTVEC *fn_1_22A64(M781INTVEC *thisP, s16 del)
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
#pragma dont_inline reset

/* vector<s16>(n, value). */
#pragma cplusplus on
namespace std {
namespace __fn_1_22AE8 {
extern "C" char lbl_1_data_1301[];
extern "C" char lbl_1_data_12EC[];
extern "C" void fn_1_22AE8(__vector<u16, lbl_1_data_1301> *self, u32 count, const u16 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_12EC);
        }
        self->storage_ref() = self->allocator_ref().allocate(count);
        self->capacity_ref() = self->size_ = count;
        u16 *out;
        u32 remaining = count;
        out = self->storage_ref();
        for (; remaining != 0; ++out, --remaining) {
            *out = value;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

extern void *memmove(void *dst, const void *src, u32 n);
extern void *memcpy(void *dst, const void *src, u32 n);

/* MSL vector<s16>::insert helpers. */
#pragma dont_inline off
static u32 S16V_AllocMax(void)
{
    return 0x7FFFFFFF;
}

static u32 S16V_MaxSize2(M781S16VEC *v)
{
    return S16V_AllocMax();
}

static u32 S16V_MaxSize(M781S16VEC *v)
{
    return S16V_MaxSize2(v);
}

static u32 S16V_Capacity(M781S16VEC *v)
{
    return v->unk0;
}

static u16 *S16V_End(M781S16VEC *v)
{
    u16 **p = &v->data;

    return *p + v->count;
}

static u16 *S16V_Begin(M781S16VEC *v)
{
    u16 **p = &v->data;

    return *p;
}

/* vector<s16>::insert(pos, n, value). */
#pragma cplusplus on
namespace std {
namespace __fn_1_22BE4 {
extern "C" char lbl_1_data_1301[];
extern "C" char lbl_1_data_131B[];
extern "C" void fn_1_22BE4(__vector<u16, lbl_1_data_1301> *self, u16 *position, u32 count, const u16 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_131B);
        }
        if (self->size_ + count <= self->capacity()) {
            u16 *last = self->end();
            u32 tail = last - position;
            const u16 *source = &value;
            if (last - (tail - count) <= source && source < last) {
                source += count;
            }
            if (tail != 0) {
                copy_backward(position, last, last + count);
            }
            fill_n(position, count, *source);
            self->size_ += count;
        } else {
            u32 index = position - self->begin();
            u16 *old = self->storage_ref();
            u32 newSize = self->size_ + count;
            u32 newCapacity = self->capacity_ref() != 0 ? self->capacity_ref() : 1;
            while (newSize > newCapacity) {
                if (newCapacity < limit / 2) {
                    newCapacity *= 2;
                } else {
                    newCapacity = limit;
                }
            }
            self->storage_ref() = self->allocator_ref().allocate(newCapacity);
            fill_n(self->storage_ref() + index, count, value);
            if (old) {
                copy(old, old + index, self->storage_ref());
                copy(old + index, old + self->size_, self->storage_ref() + index + count);
                self->allocator_ref().deallocate(old, self->capacity_ref());
            }
            self->size_ = newSize;
            self->capacity_ref() = newCapacity;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

#pragma dont_inline on
void RandSeed(s32 seed)
{
    fn_1_209B0(&lbl_1_bss_130, seed);
}

s32 RandNext(void)
{
    return fn_1_20D74(&lbl_1_bss_130);
}

s32 RandMod(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = fn_1_20D74(&lbl_1_bss_130) % n;
    }
    return r;
}

f32 fn_1_23048(void)
{
    return fn_1_217E0(&lbl_1_bss_130);
}

/* Random float in [0, range). */
f32 fn_1_23070(f32 range)
{
    return range * fn_1_21468(&lbl_1_bss_130);
}

/* Random float in [lo, hi). */
f32 fn_1_230A8(f32 lo, f32 hi)
{
    return lo + (hi - lo) * fn_1_20F0C(&lbl_1_bss_130);
}
#pragma dont_inline reset

/* Static initializer: seeds the random generator. */
void fn_1_230F8(void)
{
    fn_1_209B0(&lbl_1_bss_130, 0x1571);
}
s32 fn_1_1864(void)
{
    s32 i2;
    s32 i1;
    s32 i3;
    s32 n1;
    s32 n2;
    s32 j;
    M781ENT *e;
    M781ENT *ea;
    M781ENT *eb;
    u8 both;
    u8 a;
    u8 b;
    u8 f;
    u8 f2;
    u8 f3;
    volatile u8 g;
    u8 pair[4];

    if (lbl_1_bss_46 != 0) {
        n1 = 0;
        for (i1 = 0; i1 < 8; i1++) {
            if (lbl_1_bss_68[i1] != 0) {
                e = lbl_1_bss_68[i1];
                if (M781_EntDone(e) != 0) {
                    n1++;
                }
            }
        }
        if (n1 >= 7) {
            return 1;
        }
    } else {
        for (i2 = 0; i2 < 8; i2 += 2) {
            j = i2 + 1;
            both = 0;
            a = 0;
            if (lbl_1_bss_68[i2] != 0) {
                ea = lbl_1_bss_68[i2];
                f = M781_EntDone(ea);
                f2 = f;
                if (f2 != 0) {
                    a = 1;
                }
            }
            if (a != 0) {
                b = 0;
                if (lbl_1_bss_68[j] != 0) {
                    eb = lbl_1_bss_68[j];
                    f3 = M781_EntDone(eb);
                    g = f3;
                    if (g != 0) {
                        b = 1;
                    }
                }
                if (b != 0) {
                    both = 1;
                }
            }
            pair[i2 / 2] = both;
        }
        n2 = 0;
        for (i3 = 0; i3 < 4; i3++) {
            if (pair[i3] != 0) {
                n2++;
            }
        }
        if (n2 >= 3) {
            return 1;
        }
    }
    return 0;
}
void *fn_1_15894(EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M781GVEC vec;
    EVHUB *self = p;
    M781GVEC *v1;
    M781GVEC *v2;

    fn_1_179B0((M781TREE *)&self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_1A908((M781PQ *)&p->queue, &t2, (M781PQ *)&vec);
    fn_1_19E84(&vec, 0);
    lbl_1_bss_110 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_5D8;
    return p;
}
void *fn_1_15F20(void *self)
{
    EVHUB *hub;

    lbl_1_bss_114 = self;
    hub = OpNew(sizeof(EVHUB));
    if (hub != 0) {
        EVHUB *h = hub;
        M781GVEC vec;
        u8 t2;
        u8 t1;
        u8 t0;
        EVHUB *h3;
        EVHUB *h2;
        M781GVEC *v;
        M781GVEC *v2;

        h2 = h;
        fn_1_179B0((M781TREE *)h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_1A908((M781PQ *)&h->queue, &t2, (M781PQ *)&vec);
        fn_1_19E84(&vec, 0);
        lbl_1_bss_110 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_5D8;
        h3 = h;
        hub = h3;
    }
    return self;
}
s32 GameShell_MesDone(void)
{
    GAMESHELL *shell;
    s32 done;
    GAMESHELL *s0;
    GAMESHELL *s1;

    s0 = ShellInst;
    s1 = s0;
    shell = s1;
    done = 0;
    if (!GMesStatGet(-1)) {
        s32 idle = shell->mode <= 0;

        if ((u8)idle) { // MATCH HACK
            done = 1;
        }
    }
    return done;
}
