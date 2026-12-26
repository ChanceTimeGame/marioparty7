#define M722DLL_IMPL
#include "game/mg/m722dll.h"
#define STD_DELETE OpDelete
#define STD_NEW OpNew
#include "REL/std_views.h"
void fn_1_2BA0C(M781SHADOW *s, u8 lowRes);
void fn_1_2BAF8(M781SHADOW *s, u8 r, u8 g, u8 b, u8 a);


#pragma mpwc_relax on

#pragma dont_inline reset
void ObjectSetup(void)
{
    M783GAME *game = OpNew(0x370);
    GAMESHELL_r1 *shell;

    if (game != 0) {
        game = fn_1_1094(game);
    }
    shell = &game->shell;
    GameShell_Start(shell, 1, 0x2000);
}

void GameShell_InitTimes(void)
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

#pragma optimization_level reset
void fn_1_194(s32 cam, s32 layer, void *tex)
{
    fn_1_5F68(tex, 1);
}

void fn_1_1C0(s32 cam, s32 layer, void *tex)
{
    fn_1_5F68(tex, 0);
}

/* Marker list object of the root scene: M702LISTOWNER plus the render texture it samples. */
typedef struct M722ListOwner_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ u8 hook[4];
    /* 0x14 */ void *vtbl14;
    /* 0x18 */ void *tex;
    /* 0x1C */ M702LIST list;
} M722LISTOWNER;
void *fn_1_9210(M722LISTOWNER *thisP, void *tex);

#pragma cplusplus on
/* Polymorphic object with its vptr at 0x8 (deleted through the virtual destructor, vtable slot 0x8). */
struct M722VOBJ {
    void *link[2];
    virtual ~M722VOBJ();
    virtual void start();
};
#pragma cplusplus reset

#pragma dont_inline off
#pragma cplusplus on
/* Owning pointer members of the root scene: reset() deletes the old object. */
struct M722ObjPtr {
    M722VOBJ *ptr;
    M722VOBJ *get() const { return ptr; }
    void reset(M722VOBJ *p)
    {
        if (ptr != p) {
            delete ptr;
            ptr = p;
        }
    }
};
struct M722TexPtr {
    M722RENDERTEX *ptr;
    M722RENDERTEX *get() const { return ptr; }
    void reset(M722RENDERTEX *p)
    {
        if (ptr != p) {
            fn_1_5F14(ptr, 1);
            ptr = p;
        }
    }
};

/* The owning members of the root scene object. */
struct M722Root {
    /* 0x00 */ u8 head[0x3E];
    /* 0x3E */ M739MODEL mdlA[3]; /* per opponent */
    /* 0x44 */ M739MODEL mdlB[3];
    /* 0x4A */ M739MODEL mdlC[3];
    /* 0x50 */ u8 unk50[0x94];
    /* 0xE4 */ M722ObjPtr markers;
    /* 0xE8 */ M722ObjPtr ring;
    /* 0xEC */ M722ObjPtr shadow;
    /* 0xF0 */ M722ObjPtr flock;
    /* 0xF4 */ M722TexPtr texA;
    /* 0xF8 */ M722TexPtr texB;
    /* 0xFC */ u8 oppModel[4];
    /* 0x100 */ M722ObjPtr opp[3];
};

/* Constructor views of the objects the root scene owns (the constructors carry these mangled names). */
void *operator new(u32 size);
struct M722RenderTex {
    M722RENDERTEX tex;
    M722RenderTex();
};
struct M722Follow {
    u8 body[0x7C];
    M722Follow(u8 *a, u8 *b);
};
struct M722Flock {
    u8 body[0x38];
    M722Flock(s32 n, f32 x, f32 z, f32 radius);
};
struct M722Ring {
    u8 body[0xA50];
    M722Ring(s32 a, s32 b, s32 c, s32 d);
};
struct M722Markers {
    u8 body[0x28];
    M722Markers(void *tex);
};
struct M722Shadow {
    u8 body[0x1C4];
    M722Shadow(s32 mask, void *direction, f32 fov);
};
struct M722Opponent {
    u8 body[0x5C];
    M722Opponent(M784MODELREC *src, s32 idx);
};

/* Root scene setup: models, render textures, camera layer callbacks, the player objects and the light. */
extern "C" void fn_1_4E0(M722Root *self)
{
    Vec ldir;
    Vec lpos;
    GXColor lcol;
    s32 i;

    fn_1_244DC((M739MODEL *)((u8 *)self + 0x32), 0x640000);
    fn_1_244DC((M739MODEL *)((u8 *)self + 0x38), 0x640001);
    fn_1_244DC((M739MODEL *)((u8 *)self + 0x36), 0x640002);
    fn_1_244DC((M739MODEL *)((u8 *)self + 0x3A), 0x640004);
    fn_1_244DC((M739MODEL *)((u8 *)self + 0x3C), 0x640005);
    fn_1_244DC((M739MODEL *)((u8 *)self + 0x34), 0x640003);
    fn_1_24D10((M784MODELREC *)((u8 *)self + 0x32), 4);
    fn_1_24944((M784MODELREC *)((u8 *)self + 0x32), 0x40000040);
    fn_1_254F4((M784MODELREC *)((u8 *)self + 0x32), (char *)lbl_1_data_4);
    fn_1_24DFC((M784MODELREC *)((u8 *)self + 0x32), 0);
    fn_1_24D10((M784MODELREC *)((u8 *)self + 0x34), 2);
    fn_1_24944((M784MODELREC *)((u8 *)self + 0x34), 0x40000040);
    fn_1_24D10((M784MODELREC *)((u8 *)self + 0x3A), 4);
    fn_1_254C4((M784MODELREC *)((u8 *)self + 0x3A));
    fn_1_24D10((M784MODELREC *)((u8 *)self + 0x3C), 1);
    fn_1_24D10((M784MODELREC *)((u8 *)self + 0x38), 1);
    fn_1_254C4((M784MODELREC *)((u8 *)self + 0x38));
    fn_1_24D10((M784MODELREC *)((u8 *)self + 0x36), 2);

    self->texA.reset((M722RENDERTEX *)new M722RenderTex());
    self->texB.reset((M722RENDERTEX *)new M722RenderTex());
    fn_1_20814(1, 0, (s32)Hu3DZClear, 0);
    fn_1_20814(1, 0, (s32)fn_1_FC, (s32)self->texA.get());
    fn_1_20814(2, 0, (s32)fn_1_194, (s32)self->texB.get());
    fn_1_20814(2, 1, (s32)fn_1_1EC, 0);
    fn_1_20814(2, 2, (s32)fn_1_2BC, 0);
    fn_1_20814(2, 6, (s32)fn_1_1C0, (s32)self->texA.get());

    lbl_1_bss_38 = (u8 *)new M722Follow((u8 *)self + 0x3A, (u8 *)self + 0x3C);

    self->flock.reset((M722VOBJ *)new M722Flock(3, -592.0f, 597.0f, 200.0f));

    self->ring.reset((M722VOBJ *)new M722Ring(0x640017, (s32)self->texA.get(),
        (s32)self->texB.get(), 0x640016));

    self->markers.reset((M722VOBJ *)new M722Markers(self->texA.get()));

    Hu3DGLightParamGet(0, &lpos, &ldir, &lcol);
    self->shadow.reset((M722VOBJ *)new M722Shadow(4, &ldir, 5.0f));
    fn_1_2BAF8((M781SHADOW *)self->shadow.get(), 0x20, 0x20, 0x30, 0x64);
    fn_1_2BA0C((M781SHADOW *)self->shadow.get(), 1);

    fn_1_244DC((M739MODEL *)((u8 *)self + 0xFC), 0x640019);
    fn_1_24D10((M784MODELREC *)((u8 *)self + 0xFC), 4);
    fn_1_24CD8((M784MODELREC *)((u8 *)self + 0xFC), 1);
    fn_1_24944((M784MODELREC *)((u8 *)self + 0xFC), 1);
    for (i = 0; i < 3; i++) {
        self->opp[i].reset((M722VOBJ *)new M722Opponent((M784MODELREC *)((u8 *)self + 0xFC), i));
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
/* Constructor views of the three player classes (the constructors carry these mangled names). */
struct M722PlayerObj {
    u8 body[0x18];
    M722PlayerObj(s32 charNo, s32 arg);
};
struct M722StateObj {
    u8 body[0xC8];
    M722StateObj(M722PlayerObj *pl);
};
struct M722AiObj {
    u8 body[0x164];
    M722AiObj(M722PlayerObj *pl, M739MODEL *mA, M739MODEL *mB, M739MODEL *mC, s32 perm);
};

extern "C" void fn_1_24C58(M784MODELREC *this_, f32 scale);
/* The random number source of the shuffle. */
static inline s32 M722Rand(s32 n) { return RandMod(n); }
template <class It> inline void M722IterSwap(It a, It b) { std::swap(*a, *b); }
/* std::random_shuffle(first, last, rand) */
template <class It, class Rand> inline void M722RandomShuffle(It first, It last, Rand rand)
{
    s32 n = last - first;

    if (n > 1) {
        for (--last; first < last; ++first, --n) {
            M722IterSwap(first, first + rand(n));
        }
    }
}
/* The start directions of the three opponents (shuffled). */
struct M722Perm {
    s32 v[3];
};

/* Per-player setup: models for the three opponents, a random order for them, and the player objects. */
extern "C" void fn_1_A80(M722Root *self)
{
    fn_1_362C();
    fn_1_CC64();
    fn_1_EAD4(lbl_1_bss_28);
    for (s32 i = 0; i < 3; i++) {
        s32 base = lbl_1_bss_28[i + 1]; /* GC addis adds it unshifted */

        fn_1_244DC(&self->mdlA[i], base + 0x640006);
        fn_1_244DC(&self->mdlB[i], base + 0x64000A);
        fn_1_244DC(&self->mdlC[i], base + 0x64000E);
        fn_1_24D10((M784MODELREC *)&self->mdlA[i], 6);
        fn_1_24D10((M784MODELREC *)&self->mdlB[i], 1);
        fn_1_24D10((M784MODELREC *)&self->mdlC[i], 4);
    }
    M722Perm perm = *(M722Perm *)lbl_1_rodata_54;

    M722RandomShuffle(perm.v, perm.v + 3, M722Rand);
    for (s32 k = 0; k < 4; k++) {
        M722PlayerObj *obj = new M722PlayerObj(lbl_1_bss_28[k], 4);

        lbl_1_bss_3C[k] = obj;
        switch (k) {
        case 0:
            lbl_1_bss_4C = (M722STATE *)new M722StateObj(obj);
            fn_1_24C58((M784MODELREC *)((u8 *)obj + 4), 0.9f);
            fn_1_2539C((M784MODELREC *)((u8 *)obj + 4));
            fn_1_24D10((M784MODELREC *)((u8 *)obj + 4), 6);
            break;
        case 1:
        case 2:
        case 3:
            lbl_1_bss_50[k - 1] = new M722AiObj(obj, &self->mdlA[k - 1], &self->mdlB[k - 1], &self->mdlC[k - 1], perm.v[k - 1]);
            fn_1_24D10((M784MODELREC *)((u8 *)obj + 4), 4);
            break;
        }
    }
}
class __done_A80; /* instantiates the templates above */
#pragma cplusplus reset
#pragma dont_inline reset

#pragma optimization_level reset
#pragma dont_inline reset
M725GAME *fn_1_117C(M725GAME *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_10;
        *(void **)thisP->thread = lbl_1_data_10 + 0x18;
        Hu3DCameraReflectKill(2);
        fn_1_2E0B0((MGTIMER **)((u8 *)thisP + 0x36C), -1);
        fn_1_1B4C(&thisP->events, -1);
        fn_1_2D9EC(thisP->thread, 0);
        GameShell_dtor(&thisP->shell, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_121C(void)
{
}

#pragma dont_inline off
#pragma cplusplus on
/* The local player's round-over flag and its negation (the player survived). */
static inline u8 M722StateOver(M722STATE *st) { return st->over; }

/* Game thread body (runs on the game's own OS thread; every ThreadYield hands the frame back to the om object). */
extern "C" void Game_Run(M722GAME *game)
{
    f32 limit0;
    f32 limit1;
    f32 limit2;
    s32 bgm;
    bool alive;

    ThreadYield((struct ThreadObj_s_r17 *)game->thread, 0);
    WipeFadeIn();
    limit0 = 4.0f + lbl_1_bss_20;
    while (lbl_1_bss_20 < limit0) {
        ThreadYield((struct ThreadObj_s_r17 *)game->thread, 0);
    }
    GameShell_MesStart();
    bgm = HuAudSStreamPlay(0x35);
    while (!(u8)GameShell_MesDone()) {
        ThreadYield((struct ThreadObj_s_r17 *)game->thread, 0);
    }
    fn_1_2E104(&game->timer, SecToFrames(30), 0, 0);
    fn_1_2E1BC(&game->timer, 1, 0);
    fn_1_2E2AC(&game->timer, 1);
    lbl_1_bss_24 = 1;
    for (;;) {
        if (fn_1_2E3F8(&game->timer) || M722StateOver(lbl_1_bss_4C)) {
            break;
        }
        ThreadYield((struct ThreadObj_s_r17 *)game->thread, 0);
    }
    lbl_1_bss_25 = 1;
    lbl_1_bss_24 = 0;
    ThreadYield((struct ThreadObj_s_r17 *)game->thread, 0);
    lbl_1_bss_25 = 0;
    HuAudSStreamFadeOut(bgm, 1000);
    GameShell_MesFinish();
    fn_1_2E360(&game->timer);
    fn_1_A874(lbl_1_bss_38, 1.0f);
    limit1 = 3.0f + lbl_1_bss_20;
    while (lbl_1_bss_20 < limit1) {
        ThreadYield((struct ThreadObj_s_r17 *)game->thread, 0);
    }
    alive = !M722StateOver(lbl_1_bss_4C);
    if (alive) {
        GameShell_WinnerAdd(lbl_1_bss_28[0]);
        fn_1_3F08(lbl_1_bss_4C);
        fn_1_DB94((M722AI *)lbl_1_bss_50[0]);
        fn_1_DB94((M722AI *)lbl_1_bss_50[1]);
        fn_1_DB94((M722AI *)lbl_1_bss_50[2]);
    } else {
        GameShell_WinnerAdd(lbl_1_bss_28[1]);
        GameShell_WinnerAdd(lbl_1_bss_28[2]);
        GameShell_WinnerAdd(lbl_1_bss_28[3]);
        fn_1_3F60(lbl_1_bss_4C);
        fn_1_DB3C((M722AI *)lbl_1_bss_50[0]);
        fn_1_DB3C((M722AI *)lbl_1_bss_50[1]);
        fn_1_DB3C((M722AI *)lbl_1_bss_50[2]);
    }
    HuAudJinglePlay(0x68);
    GameShell_ShowResult();
    limit2 = 3.0f + lbl_1_bss_20;
    while (lbl_1_bss_20 < limit2) {
        ThreadYield((struct ThreadObj_s_r17 *)game->thread, 0);
    }
    while (!(u8)GameShell_MesDone()) {
        ThreadYield((struct ThreadObj_s_r17 *)game->thread, 0);
    }
    GameShell_Finish();
    while (1) {
        ThreadYield((struct ThreadObj_s_r17 *)game->thread, -1);
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

void fn_1_1684(void)
{
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_171C {
struct ScoreDisplay {
    void *link[2];
    virtual ~ScoreDisplay();
};
struct ScoreDisplaySlot {
    ScoreDisplay *display;
};
extern "C" ScoreDisplaySlot *fn_1_171C(ScoreDisplaySlot *self, s16 mode)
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

#pragma dont_inline reset
void fn_1_1844(void *p)
{
    fn_1_1E44(p, 0);
}

#pragma dont_inline on
void *fn_1_1870(void **p, s16 del)
{
    if (p != 0) {
        fn_1_5F14(*p, 1);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_18C8 {
struct ScoreDisplay {
    void *link[2];
    virtual ~ScoreDisplay();
};
struct ScoreDisplaySlot {
    ScoreDisplay *display;
};
extern "C" ScoreDisplaySlot *fn_1_18C8(ScoreDisplaySlot *self, s16 mode)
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
namespace __fn_1_1944 {
struct ScoreDisplay {
    void *link[2];
    virtual ~ScoreDisplay();
};
struct ScoreDisplaySlot {
    ScoreDisplay *display;
};
extern "C" ScoreDisplaySlot *fn_1_1944(ScoreDisplaySlot *self, s16 mode)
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
namespace __fn_1_19C0 {
struct ScoreDisplay {
    void *link[2];
    virtual ~ScoreDisplay();
};
struct ScoreDisplaySlot {
    ScoreDisplay *display;
};
extern "C" ScoreDisplaySlot *fn_1_19C0(ScoreDisplaySlot *self, s16 mode)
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
namespace __fn_1_1AD0 {
struct ScoreDisplay {
    void *link[2];
    virtual ~ScoreDisplay();
};
struct ScoreDisplaySlot {
    ScoreDisplay *display;
};
extern "C" ScoreDisplaySlot *fn_1_1AD0(ScoreDisplaySlot *self, s16 mode)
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

#pragma dont_inline on
void fn_1_1E44(M784CHROBJ_r4 *o, s32 slot)
{
    o->slot = slot;
}

#pragma optimization_level reset
M784MODELREC *fn_1_1E58(M784MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_248FC((M784MODELREC *)thisP, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

f32 fn_1_1EB0(f32 x)
{
    return lbl_1_rodata_78 * x;
}

#pragma optimization_level reset
#pragma dont_inline reset
void fn_1_1EC8(void)
{
    lbl_1_bss_10 = 120;
    lbl_1_bss_14 = (s32)SecToFramesF(3.5);
    lbl_1_bss_18 = (s32)SecToFramesF(3.5);
}

void fn_1_2984(M722STATE *S)
{
    fn_1_16F54((u8 *)&S->pl->ch, 0xB00000, lbl_1_rodata_118, lbl_1_rodata_BC, 0x40000001);
    S->scale.x = lbl_1_rodata_BC;
    S->scale.y = lbl_1_rodata_BC;
    S->scale.z = lbl_1_rodata_BC;
}

void fn_1_2B20(void)
{
}

void fn_1_2B24(void)
{
}

void fn_1_2D80(void)
{
}

#pragma mpwc_relax on
#pragma dont_inline off
/* Switches the controller FSM (+0xAC, current state +0xBC, enter time +0x14) to `id`: exit of the old state, enter of
 * the new one. */
/* Local player controller constructor (size 0xC8, vtable data_E8, built by fn_1_A80 for slot 0). `pl` is the
 * character object (+0x10). Registers the FSM states 0 idle / 1 walk / 2 die (hit reaction) / 3 demo, starts in
 * state 3 and clears the round-over flag at +0x9C that Game_Run polls. */
#pragma cplusplus on
/* A bound member function call `(obj->*fn)()`. */
class M722PtmfObj {};
typedef void (M722PtmfObj::*M722PTMFN)();
/* The state table entries are member function pointers passed by value. */
#define M722_PTMF(label) (*(M722PTMFN *)&(label))
namespace m722fsm {
extern "C" void fn_1_22DC(M722STATE *self, s32 id, char *name, M722PTMFN update, M722PTMFN enter, M722PTMFN exit);
extern "C" void fn_1_288C(M722STATE *self, s32 id);
}

/* The state map's constructor (empty tree; the two bytes are its empty comparison and allocator objects). */
static inline void M722FsmCtor(M739FSMMAP *m)
{
    M739FSMMAP *self = m;
    u8 cmp;
    u8 alloc;

    fn_1_48E4((SPRCACHE *)self, &cmp, &alloc);
}

static inline void M722VecAssign(Vec *dst, const Vec *src)
{
    const Vec *from = src;

    dst->x = from->x;
    dst->y = from->y;
    dst->z = from->z;
}

static inline void M722VecCopy(Vec *dst, const Vec *src)
{
    const Vec *from = src;

    M722VecAssign(dst, from);
}

static inline void M722NodeRadiusSet(M783BITNODE *n, f32 radius)
{
    n->radius = radius;
}

extern "C" M722STATE *fn_1_1F54(M722STATE *self, M784CHROBJ *pl)
{
    fn_1_1D32C(&self->base, 0);
    self->base.vtbl = (void **)lbl_1_data_E8;
    self->pl = pl;
    fn_1_161A4(&self->node, 0);
    fn_1_5B18((u8 *)&self->heading);
    M722FsmCtor(&self->fsm);
    self->com = 0;
    fn_1_16DCC(&pl->ch, (u32 *)lbl_1_rodata_90, 0xB);
    fn_1_24AAC((M784MODELREC *)&pl->ch, &self->cur);
    self->prev.x = self->cur.x;
    self->prev.y = self->cur.y;
    self->prev.z = self->cur.z;
    M722VecCopy(&self->pos18, &self->prev);
    self->scale.x = lbl_1_rodata_BC;
    self->scale.y = lbl_1_rodata_BC;
    self->scale.z = lbl_1_rodata_BC;
    M722NodeRadiusSet(&self->node, lbl_1_rodata_C0);
    m722fsm::fn_1_22DC(self, 0, lbl_1_data_D4, M722_PTMF(lbl_1_data_44), M722_PTMF(lbl_1_data_50), M722_PTMF(lbl_1_data_5C));
    m722fsm::fn_1_22DC(self, 1, lbl_1_data_D9, M722_PTMF(lbl_1_data_68), M722_PTMF(lbl_1_data_74), M722_PTMF(lbl_1_data_80));
    m722fsm::fn_1_22DC(self, 2, lbl_1_data_DE, M722_PTMF(lbl_1_data_8C), M722_PTMF(lbl_1_data_98), M722_PTMF(lbl_1_data_A4));
    m722fsm::fn_1_22DC(self, 3, lbl_1_data_E2, M722_PTMF(lbl_1_data_B0), M722_PTMF(lbl_1_data_BC), M722_PTMF(lbl_1_data_C8));
    self->state = -1;
    m722fsm::fn_1_288C(self, 3);
    self->over = 0;
    return self;
}
#pragma cplusplus reset

/* Iterator of a state map (by value). */
typedef struct M722FsmIter_s {
    /* 0x0 */ M739FSMNODE *n;
} M722FSMITER;

#pragma cplusplus on
/* map[key]: the state record (inserted when missing). */
static inline M739RSTATE &M722FsmAt(M739FSMMAP *m, s32 *key)
{
    return fn_1_4204(m, key)->val;
}

/* *it of a state map iterator */
static inline M739FSMPAIR &M722FsmPair(M722FSMITER &it)
{
    return *(M739FSMPAIR *)&it.n->pair;
}

extern "C" void fn_1_288C(M722STATE *self, s32 id)
{
    M722FSMITER it;
    M722FSMITER found;
    M739PTMF fe;
    M739PTMF fn;

    fn_1_436C((SPRNODE **)&found, (SPRCACHE *)&self->fsm, &id);
    it = found;
    if (self->state >= 0) {
        fe = M722FsmAt(&self->fsm, &self->state).exit;
        (((M722PtmfObj *)self)->*M722_PTMF(fe))();
    }
    fn = M722FsmPair(it).val.enter;
    self->enterTime = lbl_1_bss_20;
    (((M722PtmfObj *)self)->*M722_PTMF(fn))();
    self->state = id;
}
#pragma cplusplus reset

#pragma dont_inline off
#pragma cplusplus on
/* The field plane (normal xyz, distance w) kept in the shot object. */
static inline f32 *M722PlaneOf(u8 *shot)
{
    return (f32 *)(shot + 0x4C);
}

static inline f32 M722NodeRadius(M783BITNODE *n)
{
    return n->radius;
}

static inline f32 M722PlaneDot(f32 *plane, Vec *p)
{
    return PSVECDotProduct((Vec *)plane, p);
}

/* Signed distance of a point from the plane. */
static inline f32 M722PlaneDist(f32 *plane, Vec *p)
{
    return plane[3] + M722PlaneDot(plane, p);
}

extern "C" void fn_1_2430(M722STATE *self)
{
    f32 sx;
    f32 sy;
    f32 scale;
    f32 dist;
    f32 *plane;
    M739PTMF fn;
    Vec move;
    Vec proj;

    if (lbl_1_bss_24 && !(u8)fn_1_2941C(self->pl)) {
        self->unk90 = fn_1_29A1C(self->pl);
        self->unk94 = fn_1_29AE4(self->pl);
    }
    sx = self->unk90 * self->unk90;
    sy = self->unk94 * self->unk94;
    self->unk98 = sqrtf(sx + sy);
    if (self->state >= 0) {
        fn = M722FsmAt(&self->fsm, &self->state).update;
        (((M722PtmfObj *)self)->*M722_PTMF(fn))();
    }
    self->prev.x = self->cur.x;
    self->prev.y = self->cur.y;
    self->prev.z = self->cur.z;
    PSVECAdd(&self->scale, &self->cur, &self->cur);
    plane = M722PlaneOf(lbl_1_bss_38);
    move = *(Vec *)plane;
    move.y = lbl_1_rodata_BC;
    scale = lbl_1_rodata_100;
    PSVECScale(&move, &move, scale);
    PSVECAdd(&move, &self->cur, &self->cur);
    dist = M722PlaneDist(plane, &self->cur);
    PSVECScale((Vec *)plane, &proj, -dist);
    PSVECAdd(&self->cur, &proj, &self->cur);
    fn_1_3374((u8 *)self);
    self->node.pos.x = self->cur.x;
    self->node.pos.y = self->cur.y + M722NodeRadius(&self->node);
    self->node.pos.z = self->cur.z;
    self->heading.pos.x = self->cur.x;
    self->heading.pos.y = self->cur.y;
    self->heading.pos.z = self->cur.z;
    fn_1_5B8C(&self->heading, lbl_1_rodata_104);
    fn_1_5E08(&self->heading, (M739MODEL *)&self->pl->ch);
    self->unk90 = lbl_1_rodata_BC;
    self->unk94 = lbl_1_rodata_BC;
    if (lbl_1_bss_25 && self->state != 2) {
        fn_1_5CE4((u8 *)&self->heading, lbl_1_rodata_BC, 0);
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_2A0C(M722STATE *self)
{
    if (self->unk98 > lbl_1_rodata_11C) {
        if ((u8)fn_1_171A0(&self->pl->ch)) {
            fn_1_288C(self, 1);
        }
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
/* The facing helper's target direction. */
static inline const Vec *M722HeadingTarget(const M739HEADING *h)
{
    return &h->targetDir;
}

static inline Vec *M722StateFacing(M722STATE *self)
{
    return (Vec *)M722HeadingTarget(&self->heading);
}

static inline void M722VecScaleInto(const Vec *src, Vec *dst, f32 scale)
{
    PSVECScale(src, dst, scale);
}

extern "C" void fn_1_2B28(M722STATE *self)
{
    f32 speed = self->unk98;

    if (speed < lbl_1_rodata_11C) {
        if ((u8)fn_1_171A0(&self->pl->ch)) {
            fn_1_288C(self, 0);
        }
        return;
    }

    fn_1_5CE4((u8 *)&self->heading, (f32)(180.0 * (atan2(self->unk90, -self->unk94) / 3.141592653589793)), 1);
    if (!fn_1_2D84((M722HYST *)self, speed)) {
        if ((u8)fn_1_171A0(&self->pl->ch)) {
            fn_1_16F54(&self->pl->ch, 0xB00001, lbl_1_rodata_118, lbl_1_rodata_BC, 0x40000001);
        }
        speed = lbl_1_rodata_120;
    } else {
        if ((u8)fn_1_171A0(&self->pl->ch)) {
            fn_1_16F54(&self->pl->ch, 0xB00002, lbl_1_rodata_118, lbl_1_rodata_BC, 0x40000001);
        }
        speed = lbl_1_rodata_124;
    }
    speed *= 6.666666666666667;
    M722VecScaleInto(M722HeadingTarget(&self->heading), &self->scale, speed);
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Seconds since the current state was entered. */
static f32 M722StateTime(M722STATE *self)
{
    return lbl_1_bss_20 - self->enterTime;
}

/* State 2 (hit reaction): after 0.5 s plays the fall motion picked by unkA0, then returns to state 0 when it ends. */
#pragma cplusplus on
extern "C" void fn_1_2EBC(M722STATE *self)
{
    switch (self->unkA8) {
    case 0:
        if (M722StateTime(self) < lbl_1_rodata_138) {
            break;
        }
        self->unkA8++;
        switch (self->unkA0) {
        case 0:
            fn_1_16F54(&self->pl->ch, 0xB0000F, lbl_1_rodata_118, lbl_1_rodata_BC, 0);
            break;
        case 1:
            fn_1_16F54(&self->pl->ch, 0xB00012, lbl_1_rodata_118, lbl_1_rodata_BC, 0);
            break;
        }
        /* fall through */
    case 1:
        if (fn_1_1715C(&self->pl->ch)) {
            fn_1_288C(self, 0);
            fn_1_5CE4((u8 *)&self->heading, lbl_1_rodata_BC, 0);
        }
        break;
    }
}
#pragma cplusplus reset

#pragma mpwc_relax reset
#pragma dont_inline reset
void fn_1_30B0(void)
{
}

#pragma mpwc_relax on
#pragma dont_inline off
void fn_1_30B4(M722STATE *S)
{
    fn_1_16E84(&S->pl->ch, 0xB00017, 0x40000001);
    S->unkA8 = 0;
}

/* State 3: waits 0.5 s, plays motion 0x18, then loops motion 2 squashed for 1 s and returns to state 0. */
#pragma cplusplus on
extern "C" void fn_1_3100(M722STATE *self)
{
    switch (self->unkA8) {
    case 0:
        if (M722StateTime(self) < lbl_1_rodata_138) {
            break;
        }
        self->unkA8++;
        self->enterTime = lbl_1_bss_20;
        /* fall through */
    case 1:
        fn_1_16F54(&self->pl->ch, 0xB00018, lbl_1_rodata_118, lbl_1_rodata_BC, 0);
        self->unkA8++;
        /* fall through */
    case 2:
        if (!fn_1_1715C(&self->pl->ch)) {
            break;
        }
        fn_1_16F54(&self->pl->ch, 0xB00002, lbl_1_rodata_118, lbl_1_rodata_BC, 0x40000001);
        self->unkA8++;
        self->enterTime = lbl_1_bss_20;
        /* fall through */
    case 3:
        self->scale.x = lbl_1_rodata_13C;
        self->scale.y = lbl_1_rodata_BC;
        self->scale.z = lbl_1_rodata_140;
        if (M722StateTime(self) < lbl_1_rodata_11C) {
            break;
        }
        fn_1_288C(self, 0);
        break;
    }
}
#pragma cplusplus reset

#pragma dont_inline off
#pragma cplusplus on
static inline Vec *M722AiPrev(M722AI *ai)
{
    return &ai->prev;
}

static inline const Vec *M722AiVelRaw(const M722AI *ai)
{
    return &ai->vel;
}

static inline Vec *M722AiVel(M722AI *ai)
{
    return (Vec *)M722AiVelRaw(ai);
}

static inline f32 M722VecDot(const Vec *a, const Vec *b)
{
    return PSVECDotProduct(a, b);
}

/* Hit by an opponent: shoe hit effect at the opponent, remembers whether it came from the front, rumbles the pad
   and switches to state 2 unless already in it. */
extern "C" void fn_1_3494(M722STATE *self, M722AI *other)
{
    if (self->state != 2) {
        Vec off = *(Vec *)lbl_1_rodata_154;
        CharEffectShoeHitCreate(4, M722AiPrev(other), &off);
        self->unkA0 = (M722VecDot(M722HeadingTarget(&self->heading), M722AiVelRaw(other)) > lbl_1_rodata_BC) ? 1 : 0;
        fn_1_29464((s32 *)self->pl, 2, 0x18);
        fn_1_288C(self, 2);
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma mpwc_relax reset
#pragma dont_inline reset
void fn_1_3370(void)
{
}

#pragma mpwc_relax on
#pragma dont_inline off
void fn_1_3668(void)
{
    M739VEC list;
    s32 n;
    s32 i;
    M739RACER *r;
    M739VEC *t;
    M739VEC *p;
    void *d;

    t = &list;
    p = t;
    p->unk0 = 0;
    p->count = 0;
    p->data = 0;
    fn_1_1DF78(0, &list);
    {
        s32 cnt = list.count;

        n = cnt;
    }
    for (i = 0; i < n; i++) {
        M739RACER **pa = (M739RACER **)list.data + i;
        M739RACER **pb = pa;
        r = *pb;
        if (lbl_1_bss_24 && (u8)fn_1_2941C(&r->chr->slot)) {
            fn_1_591C((M722STATE *)r);
        }
    }
    if (list.data != 0) {
        d = list.data;
        OpDelete(d);
    }
}

#pragma mpwc_relax reset
#pragma dont_inline reset
M784INTVEC *fn_1_3738(M784INTVEC *thisP, s16 del)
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

M784INTVEC *fn_1_37CC(M784INTVEC *thisP, s16 del)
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

#pragma mpwc_relax on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_3FB8 {
/* Player controller destructor: frees the COM helper, the state map, the hit node and the engine object base. */
extern "C" void *fn_1_3FB8(M722STATE *self, s16 del)
{
    if (self != 0) {
        self->base.vtbl = (void **)lbl_1_data_E8;
        if (&self->com != 0) {
            OpDelete(self->com);
        }
        if (&self->fsm != 0) {
            if (&self->fsm != 0) {
                if (((__int_map *)&self->fsm)->root() != 0) {
                    fn_1_4478((SPRCACHE *)&self->fsm, (SPRNODE *)((__int_map *)&self->fsm)->root());
                }
            }
        }
        fn_1_16438(&self->node, -1);
        fn_1_1D408(self, 0);
        if (del > 0) {
            OpDelete((void *)self);
        }
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void **fn_1_4084(void **p, s16 del)
{
    if (p != 0) {
        OpDelete(*p);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

#pragma mpwc_relax reset
SPRCACHE *fn_1_40D8(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_4478(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline on
void fn_1_415C(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_4184(void *alloc, void *p)
{
}

#pragma dont_inline off
SPRCACHE *fn_1_4188(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_4478(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline off
#pragma mpwc_relax on
#pragma cplusplus on
namespace std {
namespace __fn_1_4204 {
/* map<int, 40-byte state>::operator[] helper: finds the key or inserts a default entry, returns the pair. */
/* the mapped value: plain words, default-constructed without initialisation */
struct __raw40 {
    u32 w[10];
};
struct __val40 : __raw40 {
    __val40() {}
};
typedef pair<s32, __raw40> __pair40;
typedef __tree<__pair40, __map_compare<s32, __pair40> > __map40;
/* the node insert (fn_1_4924), seen with its C++ parameter types */
extern "C" __map40::node *fn_1_4924(__map40 *self, __node_base *parent, bool left, bool update_front, const __pair40 &value);
extern "C" __pair40 *fn_1_4204(__map40 *self, const s32 &key)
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
        return &fn_1_4924(self, parent, left, update_front, __pair40(key, __val40()))->value;
    }
    return &pred->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma mpwc_relax reset
#pragma dont_inline off

#pragma push

#pragma cplusplus on
namespace std {
namespace __fn_1_436C {
extern "C" __iterator fn_1_436C(__int_map *self, const s32 &key)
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
#pragma pop
#pragma dont_inline off

#pragma dont_inline on
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_4478 {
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
extern "C" void *fn_1_48E0(Tree *self);
extern "C" void *fn_1_48D8(Tree *self);
extern "C" void fn_1_4184(void *allocator, Element *element);
extern "C" void fn_1_415C(void *allocator, TreeNode *node, u32 count);
extern "C" void *fn_1_512C(Tree *self);
extern "C" void *fn_1_5128(TreeNode **root);
extern "C" void fn_1_4478(Tree *self, TreeNode *node);
inline void destroyElement(void *, Element *element) { element->~Element(); }
inline void deallocateNode(void *, TreeNode *node, u32) { STD_DELETE(node); }
inline void destroy3(Tree *self, TreeNode *node)
{
    if (node->left) {
        fn_1_4478(self, node->left);
    }
    if (node->right) {
        fn_1_4478(self, node->right);
    }
    fn_1_4184(fn_1_48E0(self), &node->value);
    fn_1_415C(fn_1_48D8(self), node, 1);
}
inline void destroy2(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy3(self, node->left);
    }
    if (node->right) {
        destroy3(self, node->right);
    }
    destroyElement(fn_1_48E0(self), &node->value);
    deallocateNode(fn_1_48D8(self), node, 1);
}
inline void destroy1(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy2(self, node->left);
    }
    if (node->right) {
        destroy2(self, node->right);
    }
    destroyElement(fn_1_512C(self), &node->value);
    deallocateNode(fn_1_5128(&self->root), node, 1);
}
extern "C" void fn_1_4478(Tree *self, TreeNode *node)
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

void *fn_1_48D8(SPRCACHE *m)
{
    return &m->root;
}

void *fn_1_48E0(void *a)
{
    return a;
}

void fn_1_48E4(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

#pragma mpwc_relax on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_4924 {
/* map<int, 40-byte state> node insert: allocates a node under `parent`, links it and rebalances. */
extern "C" char lbl_1_data_F8[];
extern "C" void fn_1_4AD4(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_113[];
struct __raw40 {
    u32 w[10];
};
typedef pair<s32, __raw40> __pair40;
typedef __tree<__pair40, __map_compare<s32, __pair40>, lbl_1_data_113> __map40;
extern "C" __map40::node *fn_1_4924(__map40 *self, __map40::node *parent, bool left, bool first, const __pair40 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_F8);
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
    fn_1_4AD4(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma mpwc_relax reset

#pragma cplusplus on
namespace std {
namespace __fn_1_4AD4 {
extern "C" void fn_1_4FDC(__node_base *p, __node_base *&root);
extern "C" void fn_1_4F14(__node_base *p, __node_base *&root);
extern "C" void fn_1_4AD4(__node_base *p, __node_base *root)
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
                    fn_1_4FDC(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_4F14(p->parent->parent, root);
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
                    fn_1_4F14(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_4FDC(p->parent->parent, root);
            }
        }
    }
    root->set_color(black);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void fn_1_4F14(SPRNODE *x, SPRNODE **root)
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

void fn_1_4FDC(SPRNODE *x, SPRNODE **root)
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
M784INTVEC *fn_1_50A4(M784INTVEC *thisP, s16 del)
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

#pragma dont_inline on
void fn_1_5128(void *a)
{
}

void fn_1_512C(void *a)
{
}

#pragma dont_inline reset
void fn_1_522C(M781ACC *thisP, Vec *v, f32 s)
{
    PSVECScale(v, v, s);
    PSVECAdd(v, &thisP->v, &thisP->v);
}

M784INTVEC *fn_1_540C(M784INTVEC *thisP, s16 del)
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

M784INTVEC *fn_1_54A0(M784INTVEC *thisP, s16 del)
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

#pragma mpwc_relax on
#pragma dont_inline off
#pragma cplusplus on
/* Two-term power law force at distance x (in units of scale): attraction a / x^n minus repulsion b / x^m. */
static inline f64 M722FlockForce(f64 x, f64 scale, f64 b, f64 m, f64 a, f64 n)
{
    return -b / pow(x / scale, m) + a / pow(x / scale, n);
}

static inline f32 M722Clamp(f32 x, const f32 &lo, const f32 &hi)
{
    if (x < lo) {
        return lo;
    }
    if (x > hi) {
        return hi;
    }
    return x;
}

/* A speed given per second, as a per frame step. */
static inline f32 M722PerFrame(f32 v)
{
    return v / 60.0f;
}

static inline void M722VecAddTo(const Vec &a, Vec &dst)
{
    PSVECAdd(&a, &dst, &dst);
}

static inline void M722QuatMul(const Quaternion &a, const Quaternion &b, Quaternion &out)
{
    PSQUATMultiply(&a, &b, &out);
}

static inline void M722QuatMtx(Mtx m, const Quaternion &q)
{
    PSMTXQuat(m, &q);
}

static inline void M722MtxTrans(Mtx m, f32 x, f32 y, f32 z)
{
    PSMTXTransApply(m, m, x, y, z);
}

static inline void M722MtxTransV(Mtx m, const Vec &v)
{
    M722MtxTrans(m, v.x, v.y, v.z);
}

static inline f32 M722VecMagR(const Vec &v)
{
    return PSVECMag(&v);
}

static inline M739BIRD *&M722BirdBuf(M739BIRDVEC &v)
{
    return v.data;
}

static inline s32 M722BirdCount(M739BIRDVEC &v)
{
    return v.count;
}

static inline M739BIRD &M722BirdAt(M739BIRDVEC &v, s32 i)
{
    return M722BirdBuf(v)[i];
}

static inline M739MODEL *&M722ModelBuf(M739MODELVEC &v)
{
    return v.data;
}

static inline M739MODEL &M722ModelAt(M739MODELVEC &v, s32 i)
{
    return M722ModelBuf(v)[i];
}

static inline s32 M722SVecCount(M739SVEC &v)
{
    return v.count;
}

static inline void *&M722SVecBuf(M739SVEC &v)
{
    return v.data;
}

static inline void *&M722SVecElt(M739SVEC &v, s32 i)
{
    return ((void **)M722SVecBuf(v))[i];
}

static inline Vec *&M722SVecAt(M739SVEC &v, s32 i)
{
    return (Vec *&)M722SVecElt(v, i);
}

extern "C" void fn_1_57B4(Vec *acc, M739SVEC *points, Vec *pos)
{
    s32 n = M722SVecCount(*points);
    s32 i;

    for (i = 0; i < n; i++) {
        Vec *p = M722SVecAt(*points, i);
        Vec d;
        f32 mag;
        f64 f;

        PSVECSubtract(pos, p, &d);
        mag = M722VecMagR(d);
        f = M722FlockForce(mag, 250.0, 0.0, 0.0, 2.0, 3.0);
        PSVECScale(&d, &d, f / mag);
        PSVECAdd(&d, acc, acc);
    }
}
#pragma cplusplus reset

void fn_1_5A88(f32 deg, Vec *out)
{
    deg = lbl_1_rodata_1E0 * deg / lbl_1_rodata_1E8;
    out->x = (f32)sin(deg);
    out->z = (f32)cos(deg);
    out->y = lbl_1_rodata_1F0;
}

void fn_1_5B8C(M739HEADING *h, f32 dt)
{
    h->angle += fn_1_23C8C(h->targetAngle, h->angle, 720.0f * dt);
    fn_1_5A88(h->angle, &h->dir);
}

void fn_1_5E08(M739HEADING *h, M739MODEL *m)
{
    fn_1_24A64(m, &h->pos);
    fn_1_24B84(m, h->angle);
}

#pragma optimization_level reset
#pragma mpwc_relax reset
M784MODELREC *fn_1_6344(M784MODELREC *r, s16 del)
{
    if (r != 0) {
        if (r != 0) {
            fn_1_248FC((M784MODELREC *)r, -1);
        }
        if (del > 0) {
            OpDelete(r);
        }
    }
    return r;
}

#pragma cplusplus on
/* GXColor as the C++ class the game code uses: built by a constructor and passed by value (the argument copy then
   goes through a pointer to the temporary). The GX calls that take a color are declared with it in gxcolor. */
struct M722Color {
    /* 0x0 */ u8 r;
    /* 0x1 */ u8 g;
    /* 0x2 */ u8 b;
    /* 0x3 */ u8 a;
    M722Color() {}
    M722Color(u8 r_, u8 g_, u8 b_, u8 a_)
    {
        r = r_;
        g = g_;
        b = b_;
        a = a_;
    }
};
namespace gxcolor {
extern "C" void GXSetCopyClear(M722Color color, u32 z);
extern "C" void GXSetTevColor(GXTevRegID id, M722Color color);
}
#pragma dont_inline off
/* Water-surface style effect draw (called from fn_1_6684 with the effect object at +0x120 of the owner): binds the two
 * textures (+0xA1C / +0xA20 as maps 0/1, +0xA14 / +0xA18 as maps 2/3), sets up three projected texgens (camera
 * light-perspective, a rotated copy by the angle at +0xA28, and its transposed / scaled copy), a 4-stage TEV chain
 * with indirect warps, then draws 64 triangle-strip pairs from the cached display list at +0xA38 (vertex arrays at
 * +0x14 and +0x614). `mtx` is the model position matrix. */
extern "C" void fn_1_66CC(u8 *self, void *unused, Mtx mtx)
{
    Mtx m;
    f32 half;
    HU3D_CAMERA *cam;
    s32 i;

    GXLoadPosMtxImm(mtx, 0);
    fn_1_1FB2C(*(GXTexObj **)(self + 0xA1C), GX_TEXMAP0);
    fn_1_1FB2C(*(GXTexObj **)(self + 0xA20), GX_TEXMAP1);
    fn_1_12968(*(s32 *)(self + 0xA14), 0, 2, 1, 1);
    fn_1_12968(*(s32 *)(self + 0xA18), 0, 3, 1, 1);
    GXSetCullMode(GX_CULL_NONE);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_NOOP);
    GXSetZCompLoc(1);
    GXSetZMode(1, GX_LEQUAL, 1);
    GXSetNumChans(0);
    GXSetNumTexGens(3);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_POS, GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX3x4, GX_TG_TEX0, GX_TEXMTX1, GX_FALSE, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD2, GX_TG_MTX3x4, GX_TG_TEX0, GX_TEXMTX2, GX_FALSE, GX_PTIDENTITY);
    cam = &Hu3DCamera[Hu3DCameraNo];
    C_MTXLightPerspective(m, cam->fov, cam->aspect, 0.5f, -0.5f, 0.5f, 0.5f);
    PSMTXConcat(m, mtx, m);
    GXLoadTexMtxImm(m, GX_TEXMTX0, GX_MTX3x4);
    half = 0.5f;
    PSMTXRotRad(m, 'Z', *(f32 *)(self + 0xA28));
    GXLoadTexMtxImm(m, GX_TEXMTX1, GX_MTX3x4);
    PSMTXTranspose(m, m);
    PSMTXScaleApply(m, m, 3.0f, 3.0f, 1.0f);
    GXLoadTexMtxImm(m, GX_TEXMTX2, GX_MTX3x4);
    GXSetNumIndStages(1);
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD1, GX_TEXMAP2);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetIndTexMtx(GX_ITM_0, (f32(*)[3])lbl_1_rodata_248, 0);
    GXSetNumTevStages(4);
    gxcolor::GXSetTevColor(GX_TEVREG1, M722Color(0, 0, 0, 0x80));
    gxcolor::GXSetTevColor(GX_TEVREG2, M722Color(0xD0, 0xD0, 0xF0, 0x10));
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD0, GX_TEXMAP1, GX_COLOR_NULL);
    GXSetTevOrder(GX_TEVSTAGE2, GX_TEXCOORD0, GX_TEXMAP1, GX_COLOR_NULL);
    GXSetTevOrder(GX_TEVSTAGE3, GX_TEXCOORD2, GX_TEXMAP3, GX_COLOR_NULL);
    GXSetTevIndWarp(GX_TEVSTAGE0, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C2, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0);
    GXSetTevIndWarp(GX_TEVSTAGE1, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_0);
    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_TEXC, GX_CC_C1, GX_CC_A1, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_COMP_BGR24_GT, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevIndWarp(GX_TEVSTAGE2, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_0);
    GXSetTevColorIn(GX_TEVSTAGE2, GX_CC_C0, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevIndWarp(GX_TEVSTAGE3, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_0);
    GXSetTevColorIn(GX_TEVSTAGE3, GX_CC_ZERO, GX_CC_TEXC, GX_CC_A2, GX_CC_CPREV);
    GXSetTevColorOp(GX_TEVSTAGE3, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXClearVtxDesc();
    GXSetVtxDescv((GXVtxDescList *)lbl_1_rodata_260);
    GXSetVtxAttrFmtv(GX_VTXFMT0, (GXVtxAttrFmtList *)lbl_1_rodata_278);
    GXSetArray(GX_VA_POS, self + 0x14, 0xC);
    GXSetArray(GX_VA_TEX0, self + 0x614, 8);
    if (fn_1_1FD64((M739DLCACHE *)(self + 0xA38), 0)) {
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, 0x82);
        for (i = 0; i < 0x40; i++) {
            GXWGFifo.u16 = (u16)(i * 2);
            GXWGFifo.u16 = (u16)(i * 2);
            GXWGFifo.u16 = (u16)(i * 2 + 1);
            GXWGFifo.u16 = (u16)(i * 2 + 1);
        }
        GXWGFifo.u16 = 0;
        GXWGFifo.u16 = 0;
        GXWGFifo.u16 = 1;
        GXWGFifo.u16 = 1;
        fn_1_1FE90((M739DLCACHE *)(self + 0xA38));
    }
    fn_1_6C50();
}
#pragma cplusplus reset
/* fn_1_66CC (it builds class temporaries) is only generated at the next declaration: keep one before the pragma. */
void fn_1_6C50(void);
#pragma dont_inline reset

#pragma optimization_level reset
#pragma dont_inline reset
/* Resets the indirect texture state: no indirect stages, every TEV stage direct. */
void fn_1_6C50(void)
{
    s32 i;

    GXSetNumIndStages(0);
    for (i = 0; i < 16; i++) {
        GXSetTevDirect(i);
    }
}

#pragma dont_inline on
f64 fn_1_6C98(f64 sec)
{
    return 3.141592653589793 * sec;
}

#pragma dont_inline reset
void fn_1_6CAC(void)
{
    lbl_1_bss_80 = 365.0f;
    lbl_1_bss_84 = 625.0f;
}

#pragma dont_inline on
void fn_1_6E98(M739SVEC *out)
{
    /* Collects &pos of every shot (group 4) into the vector `out`. */
    M784INTVEC vec;
    s32 val;
    M784INTVEC *p;
    s32 i;
    s32 *it2;
    s32 n;
    s32 obj;
    M784INTVEC *t;
    void *d;
    s32 cnt;
    s32 *it;
    s32 *endp;

    t = &vec;
    p = t;
    p->unk0 = 0;
    p->count = 0;
    p->data = 0;
    fn_1_1DF78(4, &vec);
    cnt = vec.count;
    n = cnt;
    for (i = 0; i < n; i++) {
        s32 *const *pe;

        it = vec.data + i;
        it2 = it;
        obj = *it2;
        val = obj + 0x20;
        pe = (s32 *const *)&out->data;
        endp = *pe + out->count;
        VecInsert((M781INTVEC *)out, endp, 1, &val);
    }
    if (vec.data != 0) {
        d = vec.data;
        OpDelete(d);
    }
}


#pragma dont_inline off
void *fn_1_751C(void *obj, s16 del)
{
#define thisP ((M783MODELOBJ *)obj)
    if (thisP != 0) {
        thisP->base.vtbl = (void **)lbl_1_data_154;
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_248FC(&thisP->model, -1);
            }
        }
        fn_1_1D408(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
#undef thisP
}

#pragma dont_inline reset
#pragma dont_inline off
/* vector<4-byte>::insert(pos, n, value) on {cap, count, data}: the value is copied n times at pos; a value that sits in
   the moved tail is shifted with it. Grows when count + n exceeds the capacity (doubling, then the max size). */
#pragma cplusplus on
namespace std {
namespace __VecInsert {
extern "C" char lbl_1_data_181[];
extern "C" char lbl_1_data_164[];
extern "C" void VecInsert(__vector<u32, lbl_1_data_181> *self, u32 *position, u32 count, const u32 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_164);
        }
        if (self->size_ + count <= self->capacity()) {
            u32 *last = self->end();
            u32 tail = last - position;
            const u32 *source = &value;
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
            u32 *old = self->storage_ref();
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

#pragma dont_inline reset

void fn_1_7C14(void)
{
    lbl_1_bss_88 = 40.0f;
    lbl_1_bss_8C = 50.0f;
    lbl_1_bss_90 = 625.0f;
    lbl_1_bss_94 = -80.0f;
}

#pragma optimization_level reset
#pragma dont_inline on
f32 fn_1_7C78(f32 x)
{
    return lbl_1_rodata_338 * x;
}

#pragma optimization_level reset
#pragma dont_inline off
u8 *fn_1_8000(M702LIST *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                M702LISTNODE *h;
                M702LISTNODE *b;
                M702LISTNODE *n1;
                M702LISTNODE *n0;
                M702LISTNODE *end;
                M702LISTNODE **pe;
                M702LISTNODE *begin;
                M702LISTNODE **pb;
                M702LISTNODE *out;

                n0 = &thisP->head;
                n1 = n0;
                end = n1;
                pe = &end;
                h = &thisP->head;
                b = h->next;
                begin = b;
                pb = &begin;

                fn_1_89A8((u8 **)&out, (u8 *)thisP, (u8 **)pb, (u8 **)pe);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_8098 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
extern "C" __list_iterator fn_1_89A8(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
struct __pointer_list {
    struct node : __link {
        void *value;
    };
    u32 count;
    __link anchor;
    __link &tail() { return anchor; }
    u32 &sz() { return count; }
    void destroy(void **element)
    {
        typedef void *T;
        element->~T();
    }
    __link *begin() { return tail().next; }
    __link *end() { return &tail(); }
    void clear() { fn_1_89A8(this, tail().next, end()); }
};
extern "C" __list_iterator fn_1_89A8(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
extern "C" __pointer_list *fn_1_8098(__pointer_list *self, s16 mode)
{
    if (self) {
        if (self) {
            self->clear();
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
M702LISTOWNER *fn_1_8128(M702LISTOWNER *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_1A4;
        thisP->vtbl14 = lbl_1_data_1A4 + 0x10;
        if (&thisP->list != 0) {
            if (&thisP->list != 0) {
                if (&thisP->list != 0) {
                    M702LISTNODE *b;
                    M702LISTNODE *n1;
                    M702LISTNODE *n0;
                    M702LISTNODE *end;
                    M702LISTNODE **pe;
                    M702LISTNODE *h;
                    M702LISTNODE *begin;
                    M702LISTNODE **pb;
                    M702LISTNODE *out;

                    n0 = &thisP->list.head;
                    n1 = n0;
                    end = n1;
                    pe = &end;
                    h = &thisP->list.head;
                    b = h->next;
                    begin = b;
                    pb = &begin;
                    fn_1_89A8(&out, &thisP->list, pb, pe);
                }
            }
        }
        if (&thisP->list != 0) {
            lbl_1_bss_6C = NULL;
        }
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_1C8;
            thisP->vtbl14 = lbl_1_data_1C8 + 0x10;
            fn_1_1F914((M702HOOK *)thisP->hook, 0);
            fn_1_1D408(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_8920 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
extern "C" __list_iterator fn_1_89A8(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
struct __pointer_list {
    struct node : __link {
        void *value;
    };
    u32 count;
    __link anchor;
    __link &tail() { return anchor; }
    u32 &sz() { return count; }
    void destroy(void **element)
    {
        typedef void *T;
        element->~T();
    }
    __link *begin() { return tail().next; }
    __link *end() { return &tail(); }
    void clear() { fn_1_89A8(this, tail().next, end()); }
};
extern "C" __list_iterator fn_1_89A8(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
extern "C" __pointer_list *fn_1_8920(__pointer_list *self, s16 mode)
{
    if (self) {
        fn_1_89A8(self, self->tail().next, self->end());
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

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_89A8 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
struct __pointer_list {
    struct node : __link {
        void *value;
    };
    u32 count;
    __link anchor;
    __link &tail() { return anchor; }
    u32 &sz() { return count; }
    void destroy(void **element)
    {
        typedef void *T;
        element->~T();
    }
    __list_iterator begin() { return tail().next; }
    __list_iterator end() { return &tail(); }
};
inline void *&__value_of(const __list_iterator &p) { return static_cast<__pointer_list::node *>(p.position)->value; }
inline void **__value_at(const __list_iterator &p) { return &static_cast<__pointer_list::node *>(p.position)->value; }
extern "C" __list_iterator fn_1_89A8(__pointer_list *self, __list_iterator first, __list_iterator last)
{
    if (first.position == last.position) {
        return last;
    }
    __link *front;
    __link *back = last.position->prev;
    front = first.position;
    front->prev->next = back->next;
    back->next->prev = front->prev;
    while (first.position != last.position) {
        self->destroy(&__value_of(first));
        __link *old = first.position;
        first.position = first.position->next;
        STD_DELETE(old);
        --self->sz();
    }
    return last;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_8A84 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list {
    u32 count;
    __link anchor;
    u32 &sz() { return count; }
};
extern "C" __list_iterator fn_1_8A84(__pointer_list *self, __list_iterator position)
{
    __link *old = position.position;
    position.position = position.position->next;
    old->prev->next = old->next;
    old->next->prev = old->prev;
    STD_DELETE(old);
    --self->sz();
    return position;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

#pragma dont_inline on
/* std::list<quad>::insert(where, element): the same MSL text as fn_1_211D8 with the dust quad as element. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_8B0C {
template <class T, T Value> struct number {
    operator T() const { return Value; }
};
template <class First, class Second> class __ref_pair {
public:
    First &first_;
    Second second_;
    __ref_pair(First &a, const Second &b) : first_(a), second_(b) {}
    First &first() { return first_; }
    Second &second() { return second_; }
    const Second &second() const { return second_; }
};
template <class First, class Second> class __empty_pair : private First {
public:
    Second second_;
    __empty_pair() {}
    __empty_pair(const First &a, const Second &b) : First(a), second_(b) {}
    First &first() { return *this; }
    const First &first() const { return *this; }
    Second &second() { return second_; }
    const Second &second() const { return second_; }
};
template <class T, class Allocator, class Count> class alloc_ptr {
public:
    __ref_pair<Allocator, __empty_pair<Count, T *> > allocation_state;
    alloc_ptr(T *pointer, Allocator &a, Count count) : allocation_state(a, __empty_pair<Count, T *>(count, pointer)) {}
    ~alloc_ptr()
    {
        if (get() != 0) {
            allocation_state.first().deallocate(get(), capacity());
        }
    }
    u32 capacity() const { return count(); }
    const Count &count() const { return allocation_state.second().first(); }
    T *get() const { return allocation_state.second().second(); }
    T *operator->() const { return get(); }
    T *release()
    {
        T *result = get();
        allocation_state.second().second() = 0;
        return result;
    }
};
struct node_base {
    node_base *previous;
    node_base *next;
};
template <class T> struct node : node_base {
    T value;
};
struct iterator {
    node_base *position;
    iterator(node_base *p = 0) : position(p) {}
    iterator(const iterator &other) : position(other.position) {}
};
typedef number<u32, 1> one;
extern "C" one lbl_1_bss_A0;
template <class T, char *Text> class __list {
public:
    __empty_pair<allocator<T, Text>, u32> allocation_count_;
    __empty_pair<allocator<node<T>, Text>, node_base> storage_;
    static void insert_nodes(node_base *following, node_base *head, node_base *tail)
    {
        following->previous->next = head;
        head->previous = following->previous;
        following->previous = tail;
        tail->next = following;
    }
    u32 &count() { return allocation_count_.second(); }
    const u32 &count() const { return allocation_count_.second(); }
    bool empty() const { return count() == 0; }
    node_base *end_node() { return &storage_.second(); }
    iterator begin() { return iterator(end_node()->next); }
    iterator end() { return iterator(end_node()); }
    allocator<T, Text> &allocator_ref() { return allocation_count_.first(); }
    static void unlink_nodes(node_base *first, node_base *last)
    {
        first->previous->next = last->next;
        last->next->previous = first->previous;
    }
    static void destroy_value(T *value) {}
    iterator erase(iterator first, iterator last)
    {
        if (first.position == last.position) {
            return last;
        }
        unlink_nodes(first.position, last.position->previous);
        while (first.position != last.position) {
            destroy_value(&static_cast<node<T> *>(first.position)->value);
            node<T> *victim = static_cast<node<T> *>(first.position);
            first.position = first.position->next;
            node_alloc().deallocate(victim, 1);
            --count();
        }
        return last;
    }
    allocator<node<T>, Text> &node_alloc() { return storage_.first(); }
};
extern "C" char lbl_1_data_1E8[];
/* The dust quad as the list's element. */
struct __quad {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 half;
    /* 0x10 */ f32 alpha;
    __quad(const __quad &other) : pos(other.pos), half(other.half), alpha(other.alpha) {}
};
typedef __list<__quad, lbl_1_data_1E8> __quad_list;
extern "C" iterator fn_1_8B0C(__quad_list *self, iterator where, const __quad &element)
{
    alloc_ptr<node<__quad>, allocator<node<__quad>, lbl_1_data_1E8>, one> added(self->node_alloc().allocate(1),
                                                                               self->node_alloc(), one(lbl_1_bss_A0));
    allocator<__quad, lbl_1_data_1E8>().construct(&added->value, element);
    node<__quad> *new_node = added.release();
    __quad_list::insert_nodes(where.position, new_node, new_node);
    ++self->count();
    return iterator(new_node);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline reset
void fn_1_8CB8(u8 *thisP)
{
    u8 *node;
    u8 *n2;

    *(s32 *)thisP = 0;
    node = thisP + 4;
    n2 = node;
    *(u8 **)(n2 + 4) = n2;
    *(u8 **)n2 = n2;
}

void fn_1_8CEC(void)
{
    lbl_1_bss_98 = 365.0f;
    lbl_1_bss_9C = 625.0f;
}

M784VIEW *fn_1_8D38(M784VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_6C = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M784MARK *fn_1_8D94(M784MARK *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_1C8;
        thisP->vtbl14 = lbl_1_data_1C8 + 0x10;
        fn_1_1F914((struct M784Hook_s *)thisP->sub10, 0);
        fn_1_1D408(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M735BUFOWNER *fn_1_8E14(M735BUFOWNER *thisP, s16 del)
{
    void *v2;
    void **a2;
    void **b2;
    void **a1;
    void **a3;
    void **a4;
    void *c;
    void **b00;
    void **volatile b0;
    void **b1;
    void **b3;
    void *v;
    void **b4;
    if (thisP != 0) {
        a1 = &thisP->buf;
        a2 = a1;
        a3 = a2;
        a4 = a3;
        c = *a4;

        if (c != 0) {
            b00 = &thisP->buf;
            b0 = b00; /* MATCH HACK */
            b1 = &thisP->buf;
            b2 = b1;
            b3 = b2;
            b4 = b3;
            v = *b4;
            v2 = v;

            OpDelete(v2);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_9210(M722LISTOWNER *thisP, void *tex)
{
    M722LISTOWNER *b;
    M702LIST *l1;
    M702LIST *l2;

    lbl_1_bss_68 = thisP;
    b = thisP;
    fn_1_1D32C((M702OBJ *)b, 5);
    fn_1_1F8C0((M702HOOK *)b->hook);
    b->vtbl = lbl_1_data_1C8;
    b->vtbl14 = lbl_1_data_1C8 + 0x10;
    thisP->vtbl = lbl_1_data_20C;
    thisP->vtbl14 = lbl_1_data_20C + 0x10;
    thisP->tex = tex;
    l1 = &thisP->list;
    l2 = l1;
    fn_1_A244(l2);
    fn_1_24D10((M702MODELREC *)thisP->hook, 4);
    fn_1_24CD8((M702MODELREC *)thisP->hook, 6);
    {
        M702LISTNODE *bb;
        M702LISTNODE *n1;
        M702LISTNODE *n0;
        M702LISTNODE *end;
        M702LISTNODE **pe;
        M702LISTNODE *h;
        M702LISTNODE *begin;
        M702LISTNODE **pb;
        M702LISTNODE *out;

        n0 = &thisP->list.head;
        n1 = n0;
        end = n1;
        pe = &end;
        h = &thisP->list.head;
        bb = h->next;
        begin = bb;
        pb = &begin;
        fn_1_9F24(&out, &thisP->list, pb, pe);
    }
    return thisP;
}

#pragma dont_inline off
u8 *fn_1_9308(M702LIST *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                M702LISTNODE *h;
                M702LISTNODE *b;
                M702LISTNODE *n1;
                M702LISTNODE *n0;
                M702LISTNODE *end;
                M702LISTNODE **pe;
                M702LISTNODE *begin;
                M702LISTNODE **pb;
                M702LISTNODE *out;

                n0 = &thisP->head;
                n1 = n0;
                end = n1;
                pe = &end;
                h = &thisP->head;
                b = h->next;
                begin = b;
                pb = &begin;

                fn_1_9F24((u8 **)&out, (u8 *)thisP, (u8 **)pb, (u8 **)pe);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_93A0 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
extern "C" __list_iterator fn_1_9F24(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
struct __pointer_list {
    struct node : __link {
        void *value;
    };
    u32 count;
    __link anchor;
    __link &tail() { return anchor; }
    u32 &sz() { return count; }
    void destroy(void **element)
    {
        typedef void *T;
        element->~T();
    }
    __link *begin() { return tail().next; }
    __link *end() { return &tail(); }
    void clear() { fn_1_9F24(this, tail().next, end()); }
};
extern "C" __list_iterator fn_1_9F24(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
extern "C" __pointer_list *fn_1_93A0(__pointer_list *self, s16 mode)
{
    if (self) {
        if (self) {
            self->clear();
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
void fn_1_9D04(void *thisP)
{
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_TEXC, GX_CC_RASC, GX_CC_RASA, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetCullMode(GX_CULL_NONE);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetZCompLoc(GX_TRUE);
    GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_LEQUAL, 255);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXClearVtxDesc();
    GXSetVtxDescv(lbl_1_rodata_424);
    GXSetVtxAttrFmtv(GX_VTXFMT0, lbl_1_rodata_43C);
    GXSetArray(GX_VA_POS, lbl_1_rodata_480, 3);
    GXSetArray(GX_VA_CLR0, lbl_1_rodata_4C0, 2);
}

void fn_1_9E70(void *thisP)
{
    GXCallDisplayList(lbl_1_rodata_4E0, 32);
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_9E9C {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
extern "C" __list_iterator fn_1_9F24(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
struct __pointer_list {
    struct node : __link {
        void *value;
    };
    u32 count;
    __link anchor;
    __link &tail() { return anchor; }
    u32 &sz() { return count; }
    void destroy(void **element)
    {
        typedef void *T;
        element->~T();
    }
    __link *begin() { return tail().next; }
    __link *end() { return &tail(); }
    void clear() { fn_1_9F24(this, tail().next, end()); }
};
extern "C" __list_iterator fn_1_9F24(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
extern "C" __pointer_list *fn_1_9E9C(__pointer_list *self, s16 mode)
{
    if (self) {
        fn_1_9F24(self, self->tail().next, self->end());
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

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_9F24 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
struct __pointer_list {
    struct node : __link {
        void *value;
    };
    u32 count;
    __link anchor;
    __link &tail() { return anchor; }
    u32 &sz() { return count; }
    void destroy(void **element)
    {
        typedef void *T;
        element->~T();
    }
    __list_iterator begin() { return tail().next; }
    __list_iterator end() { return &tail(); }
};
inline void *&__value_of(const __list_iterator &p) { return static_cast<__pointer_list::node *>(p.position)->value; }
inline void **__value_at(const __list_iterator &p) { return &static_cast<__pointer_list::node *>(p.position)->value; }
extern "C" __list_iterator fn_1_9F24(__pointer_list *self, __list_iterator first, __list_iterator last)
{
    if (first.position == last.position) {
        return last;
    }
    __link *front;
    __link *back = last.position->prev;
    front = first.position;
    front->prev->next = back->next;
    back->next->prev = front->prev;
    while (first.position != last.position) {
        self->destroy(&__value_of(first));
        __link *old = first.position;
        first.position = first.position->next;
        STD_DELETE(old);
        --self->sz();
    }
    return last;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_A000 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list {
    u32 count;
    __link anchor;
    u32 &sz() { return count; }
};
extern "C" __list_iterator fn_1_A000(__pointer_list *self, __list_iterator position)
{
    __link *old = position.position;
    position.position = position.position->next;
    old->prev->next = old->next;
    old->next->prev = old->prev;
    STD_DELETE(old);
    --self->sz();
    return position;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

#pragma dont_inline on
/* std::list<particle>::insert(where, element): the same MSL text as fn_1_211D8 with the particle as element. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_A088 {
template <class T, T Value> struct number {
    operator T() const { return Value; }
};
template <class First, class Second> class __ref_pair {
public:
    First &first_;
    Second second_;
    __ref_pair(First &a, const Second &b) : first_(a), second_(b) {}
    First &first() { return first_; }
    Second &second() { return second_; }
    const Second &second() const { return second_; }
};
template <class First, class Second> class __empty_pair : private First {
public:
    Second second_;
    __empty_pair() {}
    __empty_pair(const First &a, const Second &b) : First(a), second_(b) {}
    First &first() { return *this; }
    const First &first() const { return *this; }
    Second &second() { return second_; }
    const Second &second() const { return second_; }
};
template <class T, class Allocator, class Count> class alloc_ptr {
public:
    __ref_pair<Allocator, __empty_pair<Count, T *> > allocation_state;
    alloc_ptr(T *pointer, Allocator &a, Count count) : allocation_state(a, __empty_pair<Count, T *>(count, pointer)) {}
    ~alloc_ptr()
    {
        if (get() != 0) {
            allocation_state.first().deallocate(get(), capacity());
        }
    }
    u32 capacity() const { return count(); }
    const Count &count() const { return allocation_state.second().first(); }
    T *get() const { return allocation_state.second().second(); }
    T *operator->() const { return get(); }
    T *release()
    {
        T *result = get();
        allocation_state.second().second() = 0;
        return result;
    }
};
struct node_base {
    node_base *previous;
    node_base *next;
};
template <class T> struct node : node_base {
    T value;
};
struct iterator {
    node_base *position;
    iterator(node_base *p = 0) : position(p) {}
    iterator(const iterator &other) : position(other.position) {}
};
typedef number<u32, 1> one;
extern "C" one lbl_1_bss_DC;
template <class T, char *Text> class __list {
public:
    __empty_pair<allocator<T, Text>, u32> allocation_count_;
    __empty_pair<allocator<node<T>, Text>, node_base> storage_;
    static void insert_nodes(node_base *following, node_base *head, node_base *tail)
    {
        following->previous->next = head;
        head->previous = following->previous;
        following->previous = tail;
        tail->next = following;
    }
    u32 &count() { return allocation_count_.second(); }
    const u32 &count() const { return allocation_count_.second(); }
    bool empty() const { return count() == 0; }
    node_base *end_node() { return &storage_.second(); }
    iterator begin() { return iterator(end_node()->next); }
    iterator end() { return iterator(end_node()); }
    allocator<T, Text> &allocator_ref() { return allocation_count_.first(); }
    static void unlink_nodes(node_base *first, node_base *last)
    {
        first->previous->next = last->next;
        last->next->previous = first->previous;
    }
    static void destroy_value(T *value) {}
    iterator erase(iterator first, iterator last)
    {
        if (first.position == last.position) {
            return last;
        }
        unlink_nodes(first.position, last.position->previous);
        while (first.position != last.position) {
            destroy_value(&static_cast<node<T> *>(first.position)->value);
            node<T> *victim = static_cast<node<T> *>(first.position);
            first.position = first.position->next;
            node_alloc().deallocate(victim, 1);
            --count();
        }
        return last;
    }
    allocator<node<T>, Text> &node_alloc() { return storage_.first(); }
};
extern "C" char lbl_1_data_230[];
/* The dust particle as the list's element. */
struct __dust {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec vel;
    /* 0x18 */ f64 size;
    __dust(const __dust &other) : pos(other.pos), vel(other.vel), size(other.size) {}
};
typedef __list<__dust, lbl_1_data_230> __dust_list;
extern "C" iterator fn_1_A088(__dust_list *self, iterator where, const __dust &element)
{
    alloc_ptr<node<__dust>, allocator<node<__dust>, lbl_1_data_230>, one> added(self->node_alloc().allocate(1),
                                                                               self->node_alloc(), one(lbl_1_bss_DC));
    allocator<__dust, lbl_1_data_230>().construct(&added->value, element);
    node<__dust> *new_node = added.release();
    __dust_list::insert_nodes(where.position, new_node, new_node);
    ++self->count();
    return iterator(new_node);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline reset
void fn_1_A244(u8 *thisP)
{
    u8 *node;
    u8 *n2;

    *(s32 *)thisP = 0;
    node = thisP + 4;
    n2 = node;
    *(u8 **)(n2 + 4) = n2;
    *(u8 **)n2 = n2;
}

M784VIEW *fn_1_A2F0(M784VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_68 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M735BUFOWNER *fn_1_A34C(M735BUFOWNER *thisP, s16 del)
{
    void *v2;
    void **a2;
    void **b2;
    void **a1;
    void **a3;
    void **a4;
    void *c;
    void **b00;
    void **volatile b0;
    void **b1;
    void **b3;
    void *v;
    void **b4;
    if (thisP != 0) {
        a1 = &thisP->buf;
        a2 = a1;
        a3 = a2;
        a4 = a3;
        c = *a4;

        if (c != 0) {
            b00 = &thisP->buf;
            b0 = b00; /* MATCH HACK */
            b1 = &thisP->buf;
            b2 = b1;
            b3 = b2;
            b4 = b3;
            v = *b4;
            v2 = v;

            OpDelete(v2);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
void fn_1_A5F0(M781SMOBJ *thisP, f32 sec, f32 ang)
{
    Vec d;
    Quaternion q;
    Vec up;
    f32 rad;
    f32 m2;
    f32 s;
    f32 k;
    f32 k2;
    f32 m1;

    d.y = lbl_1_rodata_524;
    d.x = fn_1_2A8CC(lbl_1_rodata_52C, lbl_1_rodata_528);
    d.z = fn_1_2A8CC(lbl_1_rodata_52C, lbl_1_rodata_528);
    rad = lbl_1_rodata_530 * ang;
    s = sin(rad);
    m1 = PSVECMag(&d);
    m2 = m1;
    if (m2 > s) {
        k = s / m2;
    } else {
        k = lbl_1_rodata_528;
    }
    k2 = k;
    PSVECScale(&d, &d, k2);
    d.y = cos(rad);
    fn_800A7FB0((Quaternion *)((u8 *)thisP + 0x3C), (Quaternion *)((u8 *)thisP + 0x1C));
    fn_1_23DF0(&up, (Quaternion *)((u8 *)thisP + 0x1C), 0x59);
    fn_1_24024(&q, &up, &d);
    PSQUATMultiply(&q, (Quaternion *)((u8 *)thisP + 0x1C), (Quaternion *)((u8 *)thisP + 0x2C));
    fn_800A7FB0((Quaternion *)((u8 *)thisP + 0x2C), (Quaternion *)((u8 *)thisP + 0x2C));
    fn_1_AC90((M783RAMP *)((u8 *)thisP + 0x68), (s32)SecToFramesF32(sec), lbl_1_rodata_524, lbl_1_rodata_528);
}

#pragma dont_inline reset
void fn_1_A874(u8 *thisP, f32 sec)
{
    *(f32 *)(thisP + 0x1C) = *(f32 *)(thisP + 0x3C);
    *(f32 *)(thisP + 0x20) = *(f32 *)(thisP + 0x40);
    *(f32 *)(thisP + 0x24) = *(f32 *)(thisP + 0x44);
    *(f32 *)(thisP + 0x28) = *(f32 *)(thisP + 0x48);
    *(f32 *)(thisP + 0x2C) = lbl_1_rodata_524;
    *(f32 *)(thisP + 0x30) = lbl_1_rodata_524;
    *(f32 *)(thisP + 0x34) = lbl_1_rodata_524;
    *(f32 *)(thisP + 0x38) = lbl_1_rodata_528;
    fn_1_AC90((M783RAMP *)(thisP + 0x68), (s32)SecToFramesF32(sec), lbl_1_rodata_524, lbl_1_rodata_528);
}

#pragma mpwc_relax on
#pragma dont_inline off
f32 fn_1_AB14(f32 t)
{
    f32 t2 = t * t;
    f32 t3 = t2 * t;

    return 3.0f * t2 - 2.0f * t3;
}

#pragma mpwc_relax reset
#pragma dont_inline reset
f32 fn_1_AB6C(M783RAMP *r)
{
    f32 v = r->value;

    if (r->cur <= r->total) {
        f64 num;
        f64 t;

        num = (f64)(r->cur = r->cur + 1);
        t = num / (f64)(r->total + 1);
        v = r->from * (1.0 - t) + r->to * t;
        r->value = v;
    }
    return v;
}

#pragma dont_inline on
void fn_1_AC4C(M783RAMP *r, f32 volatile to, s32 volatile total)
{
    void fn_1_AC90(M783RAMP *r, f32 v, f32 to, s32 total);

    fn_1_AC90(r, r->value, to, total);
}

void fn_1_AC90(M783RAMP *r, s32 total, f32 a, f32 b)
{
    r->total = total;
    r->cur = 0;
    if (total == 0) {
        r->value = b;
        r->from = b;
        r->to = b;
    } else {
        r->value = a;
        r->from = a;
        r->to = b;
    }
}

f32 SecToFramesF32(f32 sec)
{
    return 60.0f * sec;
}

#pragma optimization_level reset
#pragma dont_inline off
void *fn_1_B480(M784VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_C304(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_B4E0(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_C304(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_B538(M784VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_C278(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_B598(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_C278(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma mpwc_relax on
#pragma optimization_level reset
M739FLOCK *fn_1_B5F0(M739FLOCK *f, s16 del)
{
    if (f != 0) {
        f->base.vtbl = (M739SOBJVTBL *)lbl_1_data_268;
        if (&f->birds != 0) {
            if (&f->birds != 0) {
                fn_1_C304((M739VECV *)&f->birds, 0);
            }
        }
        if (&f->models != 0) {
            if (&f->models != 0) {
                fn_1_C278((M739VECV *)&f->models, 0);
            }
        }
        fn_1_1D408(f, 0);
        if (del > 0) {
            OpDelete(f);
        }
    }
    return f;
}

static f32 M722VecMag(Vec *v)
{
    return PSVECMag(v);
}

static void M722VecScale(Vec *src, Vec *dst, f32 scale)
{
    PSVECScale(src, dst, scale);
}

f32 fn_1_B69C(Vec *in, Vec *out, f32 max)
{
    f32 mag = M722VecMag(in);

    if (mag < 0.000001f) {
        out->x = in->x;
        out->y = in->y;
        out->z = in->z;
        return mag;
    }
    if (mag > max) {
        M722VecScale(in, out, max / mag);
    } else {
        out->x = in->x;
        out->y = in->y;
        out->z = in->z;
    }
    return mag;
}

#pragma cplusplus on
extern "C" void fn_1_B780(M739FLOCK *self)
{
    Mtx m;
    s32 n;
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    n = M722BirdCount(self->birds);
    for (i = 0; i < n; i++) {
        Vec &pos = M722BirdAt(self->birds, i).pos;
        Vec &vel = M722BirdAt(self->birds, i).vel;
        f32 radius = self->radius;
        f32 inner = 0.8f * self->radius;
        Vec d;
        f32 dist;

        PSVECSubtract(&pos, &self->center, &d);
        d.y = 0.0f;
        dist = M722VecMagR(d);
        if (dist > inner) {
            f64 over = radius - dist;
            f64 f;

            if (over < 10.0) {
                over = 10.0;
            }
            f = M722FlockForce(over, 100.0, 0.0, 0.0, 0.05, 2.0);
            PSVECScale(&d, &d, -f / dist);
            PSVECAdd(&d, &vel, &vel);
        }
    }
    for (j = 0; j < n; j++) {
        Vec &pos = M722BirdAt(self->birds, j).pos;
        Vec &vel = M722BirdAt(self->birds, j).vel;

        for (k = 0; k < n; k++) {
            if (j != k) {
                Vec &other = M722BirdAt(self->birds, k).pos;
                Vec d;
                f32 dist;
                f64 f;

                PSVECSubtract(&pos, &other, &d);
                dist = M722VecMagR(d);
                PSVECScale(&d, &d, 1.0 / dist);
                f = M722FlockForce(dist, 150.0, 1.8, 1.3, 1.8, 3.0);
                PSVECScale(&d, &d, f);
                PSVECAdd(&d, &vel, &vel);
            }
        }
    }
    for (l = 0; l < n; l++) {
        Vec step;
        Vec axis;
        Quaternion rot;

        {
            M739BIRD &dst = M722BirdAt(self->birds, l);
            const M739BIRD &src = M722BirdAt(self->birds, l);

            dst.vel.y = M722Clamp(src.vel.y, -10.0f, 10.0f);
        }
        {
            M739BIRD &dst = M722BirdAt(self->birds, l);
            const M739BIRD &src = M722BirdAt(self->birds, l);

            dst.pos.y = M722Clamp(src.pos.y, lbl_1_bss_E0, lbl_1_bss_E4);
        }
        fn_1_B69C(&M722BirdAt(self->birds, l).vel, &step, M722PerFrame(130.0f));
        M722VecAddTo(step, M722BirdAt(self->birds, l).pos);
        fn_1_23DF0(&axis, (f32 *)&M722BirdAt(self->birds, l).rot, -'Z');
        fn_1_24024(&rot, &axis, &step);
        M722QuatMul(rot, M722BirdAt(self->birds, l).rot, M722BirdAt(self->birds, l).rot);
        fn_1_B69C(&M722BirdAt(self->birds, l).vel, &M722BirdAt(self->birds, l).vel, M722PerFrame(1300.0f));
        M722QuatMtx(m, M722BirdAt(self->birds, l).rot);
        M722MtxTransV(m, M722BirdAt(self->birds, l).pos);
        fn_1_24EC4(&M722ModelAt(self->models, l), m);
    }
}
#pragma cplusplus reset

#pragma dont_inline off
#pragma cplusplus on
static inline f64 M722DegToRad(f64 deg) { return fn_1_6C98(deg); }

/* vector<model>(n): empty, then filled with n default (unloaded) models. */
static inline void M722ModelVecFill(M739MODELVEC *v, u32 n)
{
    M739MODEL none;

    v->cap = 0;
    v->count = 0;
    v->data = 0;
    none.id = -1;
    fn_1_BFC0(v, n, &none);
    fn_1_248FC((M784MODELREC *)&none, -1);
}
static inline void M722ModelVecCtor(M739MODELVEC *v, u32 n)
{
    M739MODELVEC *self = v;

    M722ModelVecFill(self, n);
}

/* M739BIRD as a C++ class (default copy constructor). */
struct M722BirdInit {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec vel;
    /* 0x18 */ Quaternion rot;
};
/* vector<bird>(n): empty, then filled with n copies of the zero bird. */
static inline void M722BirdVecFill(M739BIRDVEC *v, u32 n)
{
    v->cap = 0;
    v->count = 0;
    v->data = 0;
    fn_1_C100(v, n, (M739BIRD *)&(const M722BirdInit &)M722BirdInit(*(const M722BirdInit *)&lbl_1_bss_E8));
}
static inline void M722BirdVecCtor(M739BIRDVEC *v, u32 n)
{
    M739BIRDVEC *self = v;

    M722BirdVecFill(self, n);
}

static inline void M722VecSet(Vec &dst, const Vec &src)
{
    dst.x = src.x;
    dst.y = src.y;
    dst.z = src.z;
}

static inline void M722QuatIdentity(Quaternion &q)
{
    q.x = 0.0f;
    q.y = 0.0f;
    q.z = 0.0f;
    q.w = 1.0f;
}

/* Bird flock constructor: n birds circling over (x, z) within radius. */
extern "C" M739FLOCK *fn_1_B000(M739FLOCK *self, s32 n, f32 x, f32 z, f32 radius)
{
    Vec off;
    s32 i;

    fn_1_1D32C((struct M784Obj_s *)self, 6);
    self->base.vtbl = (M739SOBJVTBL *)lbl_1_data_268;
    self->radius = radius;
    M722ModelVecCtor(&self->models, n);
    M722BirdVecCtor(&self->birds, n);
    self->center.x = x;
    self->center.z = z;
    self->center.y = 0.0f;
    for (i = 0; i < n; i++) {
        f32 a = fn_1_2A8CC(-M722DegToRad(1.0), M722DegToRad(1.0));
        f32 radius = fn_1_2A8CC(0.1f * radius, radius); // MATCH HACK

        off.x = radius * cos(a);
        off.y = fn_1_2A8CC(200.0f, 280.0f);
        off.z = radius * sin(a);
        PSVECAdd(&self->center, &off, &off);
        fn_1_244DC(&M722ModelAt(self->models, i), 0x64001F);
        fn_1_24944((M784MODELREC *)&M722ModelAt(self->models, i), 0x40000001);
        fn_1_257F8((M784MODELREC *)&M722ModelAt(self->models, i), fn_1_2A8CC(0.0f, 20.0f));
        M722VecSet(M722BirdAt(self->birds, i).pos, off);
        M722BirdAt(self->birds, i).vel.x = (1.0 / 60.0) * fn_1_2A8CC(-100.0f, 100.0f);
        M722BirdAt(self->birds, i).vel.y = (1.0 / 60.0) * fn_1_2A8CC(-100.0f, 100.0f);
        M722BirdAt(self->birds, i).vel.z = (1.0 / 60.0) * fn_1_2A8CC(-100.0f, 100.0f);
        M722QuatIdentity(M722BirdAt(self->birds, i).rot);
        fn_1_24D10((M784MODELREC *)&M722ModelAt(self->models, i), 4);
    }
    return self;
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
/* vector<model>(n, value) and vector<bird>(n, value): the m749 fn_1_C978 / fn_1_CAB8 code. */
#pragma cplusplus on
#pragma dont_inline off
extern "C" char lbl_1_data_288[], lbl_1_data_29D[];
/* The vector keeps its allocator and capacity in its first member object and its buffer in the third. */
template <class V> static inline void *M722VecAlloc(V *v)
{
    return &v->cap;
}

template <class V> static inline void *M722VecAllocRef(V *v)
{
    return M722VecAlloc(v);
}

template <class V> static inline u32 &M722VecCap(V *v)
{
    return *(u32 *)&v->cap;
}

static inline void M722VecLengthError(void)
{
    std::fprintf(&std::__files[2], lbl_1_data_288);
    fn_800F6464();
}

/* The model as the vector's element type: its copy constructor copies the model id. */
struct M722ModelV {
    s16 id;
    M722ModelV(M722ModelV &o) { id = o.id; }
};

/* allocator<model>: max_size and allocate. */
static inline u32 M722ModelAllocMax(void *alloc)
{
    return 0x7FFFFFFF;
}

static inline M722ModelV *M722ModelAllocate(void *alloc, u32 n)
{
    M722ModelV *p = (M722ModelV *)OpNew(n * sizeof(M722ModelV));

    if (p == 0) {
        std::fprintf(&std::__files[2], lbl_1_data_29D);
        fn_800F6464();
    }
    return p;
}

static inline s32 M722ModelVecImpMaxSize(M739MODELVEC *v)
{
    return M722ModelAllocMax(M722VecAlloc(v));
}

static inline u32 M722ModelVecMaxSize(M739MODELVEC *v)
{
    return M722ModelVecImpMaxSize(v);
}

static inline void *&M722ModelVecBuf(M739MODELVEC &v)
{
    return *(void **)&v.data;
}

static inline M722ModelV *M722ModelVecBegin(M739MODELVEC *v)
{
    return (M722ModelV *)M722ModelVecBuf(*v);
}

static inline void M722ModelConstruct(M722ModelV *p, M722ModelV &val)
{
    new (p) M722ModelV(val);
}

extern "C" void fn_1_BFC0(M739MODELVEC *v, u32 n, M739MODEL *value)
{
    if (n != 0) {
        M722ModelV *end;
        M722ModelV *it;

        if (n > M722ModelVecMaxSize(v)) {
            M722VecLengthError();
        }
        M722ModelVecBuf(*v) = M722ModelAllocate(M722VecAllocRef(v), n);
        M722VecCap(v) = n;
        end = (M722ModelV *)M722ModelVecBuf(*v) + n;
        for (it = M722ModelVecBegin(v); it < end; it++, v->count++) {
            M722ModelConstruct(&*it, *(M722ModelV *)value);
        }
    }
}
/* allocator<bird>: max_size and allocate. */
struct M722BirdV { /* M739BIRD as a C++ class (default copy constructor) */
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec vel;
    /* 0x18 */ Quaternion rot;
};

static inline u32 M722BirdAllocMax(void *alloc)
{
    return 0x6666666;
}

static inline M722BirdV *M722BirdAllocate(void *alloc, u32 n)
{
    M722BirdV *p = (M722BirdV *)OpNew(n * sizeof(M722BirdV));

    if (p == 0) {
        std::fprintf(&std::__files[2], lbl_1_data_29D);
        fn_800F6464();
    }
    return p;
}

static inline s32 M722BirdVecImpMaxSize(M739BIRDVEC *v)
{
    return M722BirdAllocMax(M722VecAlloc(v));
}

static inline u32 M722BirdVecMaxSize(M739BIRDVEC *v)
{
    return M722BirdVecImpMaxSize(v);
}

static inline void *&M722BirdVecBuf(M739BIRDVEC &v)
{
    return *(void **)&v.data;
}

static inline M722BirdV *M722BirdVecBegin(M739BIRDVEC *v)
{
    return (M722BirdV *)M722BirdVecBuf(*v);
}

static inline void M722BirdConstruct(M722BirdV *p, const M722BirdV &val)
{
    new (p) M722BirdV(val);
}

#pragma dont_inline off
extern "C" void fn_1_C100(M739BIRDVEC *v, u32 n, M739BIRD *value)
{
    if (n != 0) {
        M722BirdV *end;
        M722BirdV *it;

        if (n > M722BirdVecMaxSize(v)) {
            M722VecLengthError();
        }
        M722BirdVecBuf(*v) = M722BirdAllocate(M722VecAllocRef(v), n);
        M722VecCap(v) = n;
        end = (M722BirdV *)M722BirdVecBuf(*v) + n;
        for (it = M722BirdVecBegin(v); it < end; it++, v->count++) {
            M722BirdConstruct(&*it, *(const M722BirdV *)value);
        }
    }
}
#pragma cplusplus reset
/* fn_1_C100 (it builds a class temporary) is only generated at the next declaration: keep one before the pragma. */
M739VECV *fn_1_C278(M739VECV *v, s16 del);
#pragma dont_inline reset

#pragma dont_inline on
M739VECV *fn_1_C278(M739VECV *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_C390(v);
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

M739VECV *fn_1_C304(M739VECV *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_C404(v);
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

void fn_1_C390(M739MODELVEC *v)
{
    M739MODEL *last;
    M739MODEL *p;
    M739MODEL *first;
    M739MODEL **pdata;

    pdata = &v->data;
    first = *pdata;
    last = first + v->count;
    while (last > first) {
        p = --last;
        if (p != 0) {
            fn_1_248FC(p, -1);
        }
    }
    v->count = 0;
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_C404 {
/* vector<bird>::clear (0x28-byte elements) */
extern "C" void fn_1_C404(__vector<__words<10> > *self)
{
    __words<10> *first = self->storage_ref();
    __words<10> *last = first + self->size_;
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

#pragma mpwc_relax reset
#pragma dont_inline reset
void fn_1_C460(void)
{
    lbl_1_bss_E0 = 200.0f;
    lbl_1_bss_E4 = 280.0f;
}

#pragma dont_inline off
#pragma cplusplus on
namespace m722ai {
extern "C" void fn_1_CA18(M722AI *self, s32 id, char *name, M722PTMFN update, M722PTMFN enter, M722PTMFN exit);
extern "C" void fn_1_CB6C(M722AI *self, s32 id);
}

/* The opponent state map's constructor (empty tree; the two bytes are its empty comparison and allocator objects). */
static inline void M722AiFsmCtor(M739FSMMAP *m)
{
    M739FSMMAP *self = m;
    u8 cmp;
    u8 alloc;

    fn_1_E348((SPRCACHE *)self, &cmp, &alloc);
}

static inline s16 M722ModelId(M784MODELREC *m) { return (s32)m->model; } // MATCH HACK
/* Places the third model at its rest offset. */
static inline void M722AiPlaceModelC(M722AI *ai)
{
    Mtx *m;

    fn_1_24944(ai->mC, 0x40000040);
    m = fn_1_24EA4(ai->mC);
    PSMTXTrans(*m, lbl_1_rodata_64C, lbl_1_rodata_650, lbl_1_rodata_64C);
}
static inline void M722MtxConcat(Mtx a, Mtx b, Mtx ab) { PSMTXConcat(a, b, ab); }
static inline Mtx &M722TrackMtx(M739TRACKNODE *n) { return *(Mtx *)((u8 *)n + 4); }
static inline void M722AiRadiusSet(M722AI *ai, f32 radius) { ai->radius = radius; }

/* Opponent controller: sets up its track nodes, the aim matrices and the start direction chosen by `perm`. */
extern "C" M722AI *fn_1_C494(M722AI *self, M784CHROBJ *pl, M784MODELREC *mA, M784MODELREC *mB, M784MODELREC *mC, s32 perm)
{
    Mtx rot;
    Mtx *plMtx;
    u8 *plModel;
    f32 rad;

    fn_1_1D32C(&self->base, 1);
    self->base.vtbl = (void **)lbl_1_data_32C;
    self->helper = 0;
    fn_1_AC4C(&self->ramp, lbl_1_rodata_64C, 0);
    self->pl = pl;
    fn_1_161A4(&self->node, 0);
    self->mA = mA;
    self->mB = mB;
    self->mC = mC;
    fn_1_27034(&self->trackA, M722ModelId(mA), (char *)lbl_1_data_304);
    fn_1_27034(&self->trackB, M722ModelId(mA), (char *)lbl_1_data_310);
    M722AiFsmCtor(&self->fsm);
    M722AiPlaceModelC(self);
    fn_1_25E1C(mA);
    fn_1_27350(&self->trackA);
    plModel = (u8 *)pl;
    if (plModel != 0) {
        plModel += 4;
    }
    plMtx = fn_1_24EA4((M784MODELREC *)plModel);
    rad = M722DegToRad(lbl_1_rodata_658);
    PSMTXRotAxisRad(rot, (Vec *)lbl_1_rodata_630, rad);
    PSMTXScaleApply(rot, *plMtx, lbl_1_rodata_660, lbl_1_rodata_660, lbl_1_rodata_660);
    M722MtxConcat(M722TrackMtx(&self->trackA), *plMtx, *plMtx);
    fn_1_27214(&self->trackA, *plMtx);
    fn_1_16DCC(&pl->ch, (u32 *)lbl_1_rodata_63C, 4);
    fn_1_16E84(&pl->ch, 0xAA003A, 0x40000001);
    M722NodeRadiusSet(&self->node, lbl_1_rodata_664);
    M722AiRadiusSet(self, lbl_1_rodata_668);
    m722ai::fn_1_CA18(self, 0, (char *)lbl_1_data_31F, M722_PTMF(lbl_1_data_2BC), M722_PTMF(lbl_1_data_2C8), M722_PTMF(lbl_1_data_2D4));
    m722ai::fn_1_CA18(self, 3, (char *)lbl_1_data_324, M722_PTMF(lbl_1_data_2E0), M722_PTMF(lbl_1_data_2EC), M722_PTMF(lbl_1_data_2F8));
    self->state = -1;
    switch (perm) {
    case 0:
        m722ai::fn_1_CB6C(self, 3);
        self->pos.x = -(f64)lbl_1_bss_110;
        self->pos.y = lbl_1_rodata_64C;
        self->pos.z = lbl_1_rodata_64C;
        break;
    case 1:
        m722ai::fn_1_CB6C(self, 0);
        self->pos.x = lbl_1_rodata_64C;
        self->pos.y = lbl_1_rodata_64C;
        self->pos.z = -(f64)lbl_1_bss_110;
        break;
    case 2:
        m722ai::fn_1_CB6C(self, 3);
        self->pos.x = (f64)lbl_1_bss_110;
        self->pos.y = lbl_1_rodata_64C;
        self->pos.z = lbl_1_rodata_64C;
        break;
    }
    self->start.x = self->pos.x;
    self->start.y = self->pos.y;
    self->start.z = self->pos.z;
    self->unk44 = lbl_1_rodata_64C;
    self->unk48 = lbl_1_rodata_64C;
    self->unk4C = lbl_1_rodata_64C;
    self->unk50 = lbl_1_rodata_64C;
    self->ready = 0;
    self->unk54 = lbl_1_rodata_64C;
    return self;
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
SPRCACHE *fn_1_C994(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_DEDC(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline reset
void fn_1_CC64(void)
{
    fn_1_1DBE8(1, fn_1_D288);
    fn_1_1DCF0(1, fn_1_D358);
}

#pragma cplusplus on
namespace std {
namespace __fn_1_CCA0 {
/* Opponent AI destructor: the state map, both track nodes, the hit node and the owned helper. */
extern "C" void *fn_1_CCA0(M722AI *self, s16 del)
{
    if (self != 0) {
        self->base.vtbl = (void **)lbl_1_data_32C;
        if (&self->fsm != 0) {
            if (&self->fsm != 0) {
                if (((__int_map *)&self->fsm)->root() != 0) {
                    fn_1_DEDC((SPRCACHE *)&self->fsm, (SPRNODE *)((__int_map *)&self->fsm)->root());
                }
            }
        }
        fn_1_27120(&self->trackB, -1);
        fn_1_27120(&self->trackA, -1);
        fn_1_16438(&self->node, -1);
        if (&self->helper != 0) {
            ::OpDelete(self->helper);
        }
        fn_1_1D408(self, 0);
        if (del > 0) {
            ::OpDelete(self);
        }
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Opponent per-frame update. */
#pragma dont_inline off
#pragma cplusplus on
/* map[key] of the opponent's state map (inserted when missing). */
static inline M739RSTATE &M722AiFsmAt(M739FSMMAP *m, s32 *key)
{
    return fn_1_DC68(m, key)->val;
}

extern "C" void fn_1_CD84(M722AI *self)
{
    volatile f64 radius;
    f64 radiusSq;
    f64 limitSq;
    f32 distSq;
    M722PTMFN fn;

    self->unk4C = self->unk48;
    if (lbl_1_bss_24) {
        if (!(u8)fn_1_2941C(self->pl)) {
            self->ready = (fn_1_2980C(self->pl) & 0x100) != 0;
            self->unk48 = -fn_1_29D3C(self->pl) + fn_1_29E04(self->pl);
        }
    }
    if (!lbl_1_bss_24 || lbl_1_bss_20 < self->unk54) {
        self->unk48 = lbl_1_rodata_64C;
        self->ready = 0;
    }
    if (self->state >= 0) {
        fn = *(M722PTMFN *)&M722AiFsmAt(&self->fsm, &self->state).update;
        (((M722PtmfObj *)self)->*fn)();
    }
    fn_1_D898(self);
    fn_1_DA80((u8 *)self);
    if (self->ready) {
        fn_1_CF7C((u8 *)self);
    }
    fn_1_D074((u8 *)self);
    fn_1_273B8(&self->trackA);
    fn_1_273B8(&self->trackB);
    radius = 50.0;
    radiusSq = radius * radius;
    limitSq = radiusSq;
    distSq = PSVECSquareDistance(&self->start, &self->pos);
    if (distSq > limitSq) {
        self->start.x = self->pos.x;
        self->start.y = self->pos.y;
        self->start.z = self->pos.z;
        fn_1_8248(&self->pos);
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

void fn_1_D1E8(void)
{
}

void fn_1_D1EC(void)
{
}

void fn_1_D1F0(void)
{
}

void fn_1_D284(void)
{
}

#pragma mpwc_relax on
#pragma dont_inline off
void fn_1_D288(void)
{
    M739VEC list;
    s32 n;
    s32 i;
    M739RACER *r;
    M739VEC *t;
    M739VEC *p;
    void *d;

    t = &list;
    p = t;
    p->unk0 = 0;
    p->count = 0;
    p->data = 0;
    fn_1_1DF78(1, &list);
    {
        s32 cnt = list.count;

        n = cnt;
    }
    for (i = 0; i < n; i++) {
        M739RACER **pa = (M739RACER **)list.data + i;
        M739RACER **pb = pa;
        r = *pb;
        if (lbl_1_bss_24 && (u8)fn_1_2941C(*(void **)((u8 *)r + 0x74)) /* this list holds the 0x74-chr objects of fn_1_E77C */) {
            fn_1_E77C((M722AI *)r);
        }
    }
    if (list.data != 0) {
        d = list.data;
        OpDelete(d);
    }
}

#pragma mpwc_relax reset
SPRCACHE *fn_1_DBEC(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_DEDC(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma mpwc_relax on
#pragma cplusplus on
namespace std {
namespace __fn_1_DC68 {
/* map<int, 40-byte state>::operator[] helper: finds the key or inserts a default entry, returns the pair. */
/* the mapped value: plain words, default-constructed without initialisation */
struct __raw40 {
    u32 w[10];
};
struct __val40 : __raw40 {
    __val40() {}
};
typedef pair<s32, __raw40> __pair40;
typedef __tree<__pair40, __map_compare<s32, __pair40> > __map40;
/* the node insert (fn_1_E388), seen with its C++ parameter types */
extern "C" __map40::node *fn_1_E388(__map40 *self, __node_base *parent, bool left, bool update_front, const __pair40 &value);
extern "C" __pair40 *fn_1_DC68(__map40 *self, const s32 &key)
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
        return &fn_1_E388(self, parent, left, update_front, __pair40(key, __val40()))->value;
    }
    return &pred->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma mpwc_relax reset

#pragma cplusplus on
namespace std {
namespace __fn_1_DDD0 {
extern "C" __iterator fn_1_DDD0(__int_map *self, const s32 &key)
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
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_DEDC {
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
extern "C" void *fn_1_E344(Tree *self);
extern "C" void *fn_1_E33C(Tree *self);
extern "C" void fn_1_E5D0(void *allocator, Element *element);
extern "C" void fn_1_E5A8(void *allocator, TreeNode *node, u32 count);
extern "C" void *fn_1_E5D8(Tree *self);
extern "C" void *fn_1_E5D4(TreeNode **root);
extern "C" void fn_1_DEDC(Tree *self, TreeNode *node);
inline void destroyElement(void *, Element *element) { element->~Element(); }
inline void deallocateNode(void *, TreeNode *node, u32) { STD_DELETE(node); }
inline void destroy3(Tree *self, TreeNode *node)
{
    if (node->left) {
        fn_1_DEDC(self, node->left);
    }
    if (node->right) {
        fn_1_DEDC(self, node->right);
    }
    fn_1_E5D0(fn_1_E344(self), &node->value);
    fn_1_E5A8(fn_1_E33C(self), node, 1);
}
inline void destroy2(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy3(self, node->left);
    }
    if (node->right) {
        destroy3(self, node->right);
    }
    destroyElement(fn_1_E344(self), &node->value);
    deallocateNode(fn_1_E33C(self), node, 1);
}
inline void destroy1(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy2(self, node->left);
    }
    if (node->right) {
        destroy2(self, node->right);
    }
    destroyElement(fn_1_E5D8(self), &node->value);
    deallocateNode(fn_1_E5D4(&self->root), node, 1);
}
extern "C" void fn_1_DEDC(Tree *self, TreeNode *node)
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

void *fn_1_E33C(SPRCACHE *m)
{
    return &m->root;
}

void *fn_1_E344(void *a)
{
    return a;
}

void fn_1_E348(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

#pragma mpwc_relax on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_E388 {
/* map<int, 40-byte state> node insert: allocates a node under `parent`, links it and rebalances. */
extern "C" char lbl_1_data_33C[];
extern "C" void fn_1_4AD4(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_357[];
struct __raw40 {
    u32 w[10];
};
typedef pair<s32, __raw40> __pair40;
typedef __tree<__pair40, __map_compare<s32, __pair40>, lbl_1_data_357> __map40;
extern "C" __map40::node *fn_1_E388(__map40 *self, __map40::node *parent, bool left, bool first, const __pair40 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_33C);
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
    fn_1_4AD4(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void **fn_1_E554(void **p, s16 del)
{
    if (p != 0) {
        OpDelete(*p);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

#pragma mpwc_relax reset
#pragma dont_inline on
void fn_1_E5A8(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_E5D0(void *alloc, void *p)
{
}

void fn_1_E5D4(void *a)
{
}

void fn_1_E5D8(void *a)
{
}

#pragma dont_inline off
void fn_1_E944(s32 *arr, s32 n)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < n; i++) {
        arr[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_ED48(arr, arr + n);
    for (j = 0; j < n; j++) {
        arr[j] &= 7;
    }
    for (k = 0; k < n; k++) {
    }
}

void fn_1_E9F8(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_ED48(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 2; l++) {
        out[l] = tmp[l];
    }
}

void fn_1_EAD4(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_ED48(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

void fn_1_EBB0(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_ED48(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

#pragma dont_inline on
void fn_1_EC8C(s32 *out)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 8; i++) {
        out[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_ED48(out, out + 8);
    for (j = 0; j < 8; j++) {
        out[j] &= 7;
    }
    for (k = 0; k < 8; k++) {
    }
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_ED48 {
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
extern "C" void fn_1_F7B0(s32 *first, s32 *last);
extern "C" void fn_1_EFAC(s32 *first, s32 *second, s32 *third);
extern "C" s32 *fn_1_F09C(s32 *first, s32 *last, const before_pivot &pred);
extern "C" s32 *fn_1_F3C8(s32 *first, s32 *last, const not_after_pivot &pred);
extern "C" s32 lbl_1_bss_118;
extern "C" s8 lbl_1_bss_11C;
extern "C" void fn_1_ED48(s32 *first, s32 *last)
{
    for (;;) {
        s32 length = last - first;
        if (length <= 1) {
            return;
        }
        if (length <= 20) {
            fn_1_F7B0(first, last);
            return;
        }
        if (!lbl_1_bss_11C) { /* the static sample offset is set on the first use */
            lbl_1_bss_118 = -4;
            lbl_1_bss_11C = 1;
        }
        s32 *left = first + (length / 4 + lbl_1_bss_118 % 5);
        if (++lbl_1_bss_118 >= 5) {
            lbl_1_bss_118 = -4;
        }
        const s32 cycle = 5;
        s32 *right = first + (length * 3 / 4 + lbl_1_bss_118 % cycle);
        if (++lbl_1_bss_118 >= 5) {
            lbl_1_bss_118 = -4;
        }
        s32 *pivot = last - 1;
        fn_1_EFAC(left, right, pivot);
        sort_less before;
        left = fn_1_F09C(first, pivot, before_pivot(before, *pivot));
        if (left == first) {
            iter_swap(left, pivot);
            ++left;
            sort_less after;
            left = fn_1_F3C8(left, last, not1(after_pivot(after, *first)));
            first = left;
        } else if (left - first < last - left) {
            fn_1_ED48(first, left);
            first = left;
        } else {
            fn_1_ED48(left, last);
            last = left;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

void fn_1_EFAC(s32 *a, s32 *b, s32 *c)
{
    s32 ac;
    s32 cb;

    ac = !(*c < *a);
    cb = !(*b < *c);
    if ((u8)ac == 0 || (u8)cb == 0) {
        if ((u8)ac == 0 && (u8)cb == 0) {
            M783_SWAP(a, b);
        } else {
            if (*b < *a) {
                M783_SWAP(a, b);
            }
            if ((u8)ac) {
                M783_SWAP(b, c);
            } else {
                M783_SWAP(a, c);
            }
        }
    }
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_F09C {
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
extern "C" s32 *fn_1_F09C(s32 *first, s32 *last, const before_pivot &pred)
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

#pragma cplusplus on
namespace std {
namespace __fn_1_F3C8 {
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
extern "C" s32 *fn_1_F3C8(s32 *first, s32 *last, const not_after_pivot &pred)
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
void fn_1_F7B0(s32 *first, s32 *last)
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
                M783_SWAP(m3, first);
            }
            first++;
        }
    }
}

#pragma dont_inline off
HU3D_CAMERA *fn_1_F850(u16 mask)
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

M784SNDVIEW *fn_1_F8B4(u16 mask)
{
    s32 i;
    M784SNDVIEW *v;

    v = lbl_1_data_378;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_378;
}

f32 fn_1_F918(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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

s32 fn_1_FA6C(f32 dist)
{
    M784RANGE *r = &lbl_1_data_438;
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

s16 fn_1_FB60(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}

s32 fn_1_FC50(s32 id)
{
    return HuAudFXPlay(id);
}

void fn_1_FC78(s32 id)
{
    HuAudFXStop(id);
}

void fn_1_FCA0(s32 lo, s32 hi, f32 far, f32 near)
{
    M784RANGE *r = &lbl_1_data_438;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}

#pragma dont_inline reset
void fn_1_FCCC(void)
{
}

#pragma dont_inline off
void fn_1_FCD0(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M784SNDVIEW *v;
    s32 i;

    v = lbl_1_data_378;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}

void fn_1_FD30(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_FCD0(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_FCD0(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_FCD0(1, 0x30, 0x40, 0.59999996f);
        fn_1_FCD0(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_FCD0(5, 0x30, 0x40, 1.2f);
        fn_1_FCD0(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_FCD0(1, 0x30, 0x38, 0.29999998f);
        fn_1_FCD0(2, 0x38, 0x40, 0.29999998f);
        fn_1_FCD0(4, 0x40, 0x48, 0.29999998f);
        fn_1_FCD0(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}

s32 fn_1_10158(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_F850(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_FA6C(PSVECMag(&d));
}

s16 fn_1_102DC(u16 mask, Vec *pos)
{
    M784SNDVIEW *view = fn_1_F8B4(mask);
    Vec out;

    M784_Proj(pos, &out, fn_1_F850(mask), view);
    return fn_1_FB60(&out.x, (s32 *)view);
}

void fn_1_10574(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M784SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_F8B4(mask);
    dist = M784_Proj(pos, &out, fn_1_F850(mask), view);
    *vol = (s16)fn_1_FA6C(dist);
    *pan = fn_1_FB60(&out.x, (s32 *)view);
}

void fn_1_10954(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_102DC(mask, pos));
}

void fn_1_10C14(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_102DC(mask, pos), delay);
}

#pragma cplusplus on
namespace std {
namespace __fn_1_10EDC {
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
extern "C" CameraSoundParam lbl_1_data_378[16];
extern "C" SoundVolumeCurve lbl_1_data_438;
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
    CameraSoundParam *param = lbl_1_data_378;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_378;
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
    SoundVolumeCurve *param = &lbl_1_data_438;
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
extern "C" void fn_1_10EDC(u16 mask, s32 id, const Vec *source)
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
namespace __fn_1_112D4 {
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
extern "C" CameraSoundParam lbl_1_data_378[16];
extern "C" SoundVolumeCurve lbl_1_data_438;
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
    CameraSoundParam *param = lbl_1_data_378;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_378;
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
    SoundVolumeCurve *param = &lbl_1_data_438;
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
extern "C" void fn_1_112D4(u16 mask, s32 id, const Vec *source, u16 delay)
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

typedef struct M720SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M722SNDVIEW;

s16 fn_1_116D4(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_102DC(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}

void fn_1_119A4(u16 mask, s32 charNo, Vec *pos)
{
    CharModelVoicePanSet(charNo, fn_1_102DC(mask, pos));
}

s32 fn_1_11C64(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_F850(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_FA6C(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}

void fn_1_11E04(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_F850(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_FA6C(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}

#pragma cplusplus on
namespace std {
namespace __fn_1_11F9C {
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
extern "C" CameraSoundParam lbl_1_data_378[16];
extern "C" SoundVolumeCurve lbl_1_data_438;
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
    CameraSoundParam *param = lbl_1_data_378;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_378;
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
    SoundVolumeCurve *param = &lbl_1_data_438;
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
extern "C" void fn_1_11F9C(u16 mask, s32 character, const Vec *source)
{
    CharModelVoicePanSet(character, soundPanAt(mask, source));
    CharModelVoiceVolSet(character, soundVolumeAt(mask, source));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
s32 fn_1_123E8(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}

void fn_1_12420(void)
{
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *m;

    m = lbl_1_bss_120;
    if (m == 0) {
        u8 cmp[2];

        n = OpNew(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_120 = self;
            base = self;
            fn_1_131CC(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
SPRCACHE *fn_1_124A0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_12D60(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

void fn_1_12524(void)
{
    SPRCACHE *t = lbl_1_bss_120;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_12D60(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_120 = NULL;
        }
        OpDelete(m);
    }
}

ANIMDATA *fn_1_125C0(s32 id)
{
    SPRCACHE *m;
    ANIMDATA *anim;
    SPRPAIR *pr;
    ANIMDATA **vp;
    SPRNODE **er;
    SPRCACHE *a = lbl_1_bss_120;
    SPRCACHE *b = a;
    SPRITER cur;
    SPRITER it;
    SPRITER end;

    m = b;
    fn_1_12C54(&it.n, m, &id);
    cur = it;
    er = SprRoot(m);
    end.n = (SPRNODE *)er;
    if (cur.n != end.n) {
        pr = &cur.n->pair;
        return pr->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    vp = (ANIMDATA **)&(REGPAIR *)fn_1_12B2C((SPRCACHE *)((REGMAP *)m), (s32 *)&id)->val;
    *vp = anim;
    HuSprAnimLock(anim);
    return anim;
}

#pragma dont_inline on
void fn_1_12680(void)
{
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *m;

    m = lbl_1_bss_120;
    if (m == 0) {
        u8 cmp[2];

        n = OpNew(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_120 = self;
            base = self;
            fn_1_131CC(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
void fn_1_12700(void)
{
    SPRCACHE *t = lbl_1_bss_120;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_12D60(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_120 = NULL;
        }
        OpDelete(m);
    }
}

void fn_1_1279C(s32 *ids, s32 volatile count)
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
        a = lbl_1_bss_120;
        b = a;
        m = b;
        m2 = m;
        fn_1_12C54(&it.n, m2, &k);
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
            vp = &fn_1_12B2C(m3, &k)->val;
            vp2 = vp;
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}

ANIMDATA *fn_1_1288C(s32 id)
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
        SPRCACHE *a = lbl_1_bss_120;
        SPRCACHE *b = a;

        m = b;
    }
    m2 = m;
    (struct M783TNode_s *)fn_1_12C54((SPRNODE * *)(&it.n), (SPRCACHE *)m2, &k);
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
            ANIMDATA **vp = (ANIMDATA **)&(struct M783TPair_s *)fn_1_12B2C((SPRCACHE *)m3, &k)->val;

            vp2 = vp;
        }
        *vp2 = anim;
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_12968 {
struct ANIMDATA {
    s16 bankNum;
    s16 patNum;
    s16 bmpNum;
};
typedef pair<const s32, ANIMDATA *> __anim_entry;
typedef __tree<__anim_entry, __map_compare<s32, __anim_entry> > __anim_map;
extern "C" __iterator fn_1_12C54(__anim_map *self, const s32 &key);
extern "C" __anim_entry &fn_1_12B2C(__anim_map *self, const s32 &key);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" ANIMDATA *HuSprAnimRead(void *data);
extern "C" void HuSprAnimLock(ANIMDATA *anim);
extern "C" void HuSprTexLoad(ANIMDATA *anim, s16 bmp, s16 texMap, s32 wrapS, s32 wrapT, s32 filter);
struct AnimCache {
    __anim_map entries;
    __iterator find(const s32 &key) { return fn_1_12C54(&entries, key); }
    __iterator end() { return entries.end(); }
    ANIMDATA *&operator[](const s32 &key) { return fn_1_12B2C(&entries, key).second; }
};
extern "C" AnimCache *lbl_1_bss_120;
inline AnimCache *animCache()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_120;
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
extern "C" void fn_1_12968(s32 id, s32 bitmap, s32 texMap, s32 wrapS, s32 wrapT)
{
    ANIMDATA *anim = readAnim(id);
    s32 index = bitmap < 0 ? 0 : (bitmap >= anim->bmpNum ? anim->bmpNum - 1 : bitmap);
    HuSprTexLoad(anim, index, texMap, wrapS, wrapT, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

SPRCACHE *fn_1_12AB0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_12D60(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_12B2C {
extern "C" __int_map::node *fn_1_1320C(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_12B2C(__int_map *self, const s32 &key)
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
        return fn_1_1320C(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_12C54 {
extern "C" __iterator fn_1_12C54(__int_map *self, const s32 &key)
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
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_12D60 {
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
extern "C" void *fn_1_131C8(Tree *self);
extern "C" void *fn_1_131C0(Tree *self);
extern "C" void fn_1_13400(void *allocator, Element *element);
extern "C" void fn_1_133D8(void *allocator, TreeNode *node, u32 count);
extern "C" void *fn_1_133D4(Tree *self);
extern "C" void *fn_1_133D0(TreeNode **root);
extern "C" void fn_1_12D60(Tree *self, TreeNode *node);
inline void destroyElement(void *, Element *element) { element->~Element(); }
inline void deallocateNode(void *, TreeNode *node, u32) { STD_DELETE(node); }
inline void destroy3(Tree *self, TreeNode *node)
{
    if (node->left) {
        fn_1_12D60(self, node->left);
    }
    if (node->right) {
        fn_1_12D60(self, node->right);
    }
    fn_1_13400(fn_1_131C8(self), &node->value);
    fn_1_133D8(fn_1_131C0(self), node, 1);
}
inline void destroy2(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy3(self, node->left);
    }
    if (node->right) {
        destroy3(self, node->right);
    }
    destroyElement(fn_1_131C8(self), &node->value);
    deallocateNode(fn_1_131C0(self), node, 1);
}
inline void destroy1(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy2(self, node->left);
    }
    if (node->right) {
        destroy2(self, node->right);
    }
    destroyElement(fn_1_133D4(self), &node->value);
    deallocateNode(fn_1_133D0(&self->root), node, 1);
}
extern "C" void fn_1_12D60(Tree *self, TreeNode *node)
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

void *fn_1_131C0(SPRCACHE *m)
{
    return &m->root;
}

void *fn_1_131C8(void *a)
{
    return a;
}

void fn_1_131CC(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1320C {
extern "C" char lbl_1_data_463[];
extern "C" void fn_1_4AD4(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_448[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_463> __map_lbl_1_data_463;
extern "C" __map_lbl_1_data_463::node *fn_1_1320C(__map_lbl_1_data_463 *self, __map_lbl_1_data_463::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_448);
    }
    __map_lbl_1_data_463::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_4AD4(added, self->root());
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
M784VIEW *fn_1_13374(M784VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_120 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
void fn_1_133D0(void *a)
{
}

void fn_1_133D4(void *a)
{
}

void fn_1_133D8(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_13400(void *alloc, void *p)
{
}

void *fn_1_13404(s32 size)
{
    void *p;

    switch (lbl_1_rodata_7B8) {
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

void fn_1_13488(void)
{
    if (lbl_1_bss_128 == 0) {
        s32 size = lbl_1_rodata_10;
        void *mem;

        switch (lbl_1_rodata_7B8) {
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

            lbl_1_bss_128 = fn_1_138F8(m2, size);
        }
    }
}

#pragma optimization_level 4
asm u8 fn_1_13554(M784DELEGATE *m)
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

asm u8 fn_1_13584(M784DELEGATE *a, M784DELEGATE *b)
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

#pragma optimization_level reset
M784DELEGATE *fn_1_13678(s32 adj, M784DELEGATE *src, M784DELEGATE *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}

void *fn_1_13864(OPHEAP *h, HEAPBLK *blk, s32 size)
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

OPHEAP *fn_1_138F8(void *mem, s32 size)
{
    OPHEAP *h = mem;

    size -= 0xC;
    fn_1_13A70(h, (u8 *)h + 0xC, size);
    return h;
}

void fn_1_13948(OPHEAP *h, void *p)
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
        fn_1_13A2C(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_13A2C(h, blk);
    }
}

void fn_1_13A2C(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}

void fn_1_13A70(OPHEAP *h, void *base0, s32 size)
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

void *fn_1_13AE8(OPHEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_13864(h, fn_1_13B50(h, n), n);
}

HEAPBLK *fn_1_13B50(OPHEAP *h, s32 size)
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

void fn_1_13BA8(M784LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_13F8C(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

#pragma dont_inline off
void fn_1_13C6C(M784LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_13F8C(look, &x, &y, &z);
    pitch = 0.017453292f * pitch;
    xx = z.x * z.x;
    zz = z.z * z.z;
    pitch = pitch - atan2(-z.y, sqrt(xx + zz));
    PSMTXRotAxisRad(m, &x, pitch);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

#pragma dont_inline on
void fn_1_13EC4(M784LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}

void fn_1_13F30(M784LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_13F8C(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}

void fn_1_13F8C(M784LOOK *look, Vec *x, Vec *y, Vec *z)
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

void fn_1_14034(M784LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}

void fn_1_14088(M784LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_140F0(look, &d);
}

void fn_1_140F0(M784LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}

void fn_1_14144(void *p)
{
#define LK ((M784LOOK *)p)
    LK->up.x = lbl_1_rodata_850;
    LK->up.y = lbl_1_rodata_854;
    LK->up.z = lbl_1_rodata_850;
    LK->pos.x = lbl_1_rodata_850;
    LK->pos.y = lbl_1_rodata_850;
    LK->pos.z = lbl_1_rodata_858;
    LK->target.x = lbl_1_rodata_850;
    LK->target.y = lbl_1_rodata_850;
    LK->target.z = lbl_1_rodata_850;
#undef LK
}

void fn_1_141D8(M784LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}

void fn_1_14244(M784LOOK *look, Vec *a, Vec *b, f32 t)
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

void fn_1_142FC(M784CAMENT *e, u16 bit)
{
    Hu3DCameraPosSetV(bit, &e->a, &e->b, &e->c);
}

void fn_1_1433C(M784CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}

void fn_1_1437C(M784LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}

#pragma dont_inline reset
f32 fn_1_143B4(M781LOOK *look, void *b, M781GVEC *list)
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
    fn_1_148C8(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        OpDelete(d);
    }
    fn_1_16100(&s.a, 0);
    return res;
}

#pragma dont_inline on
M784SOLVE *fn_1_14480(M784SOLVE *s, s16 del)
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
                fn_1_16100(&s->a, 0);
            }
        }
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}

#pragma optimization_level reset
#pragma dont_inline reset
M784INTVEC *fn_1_1454C(M784INTVEC *thisP, s16 del)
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

M784INTVEC *fn_1_145E0(M784INTVEC *thisP, s16 del)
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

#pragma optimization_level reset
#pragma dont_inline on
struct M722Vec_s;
typedef struct M722Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M722VEC;
typedef struct M722Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M722VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M722VEC b; /* f32[] sphere radii */
    /* 0x4C */ f32 zmin;
    /* 0x50 */ f32 aspect;
    /* 0x54 */ f32 tanHalf;
    /* 0x58 */ f32 halfW;
    /* 0x5C */ f32 halfH;
    /* 0x60 */ f32 xmin;
    /* 0x64 */ f32 xmax;
    /* 0x68 */ f32 ymax;
    /* 0x6C */ f32 ymin;
    /* 0x70 */ f32 sx;
    /* 0x74 */ f32 sy;
} M722SOLVE;
f32 fn_1_1466C(M784LOOK *look, void *b, void *target)
{
    M722SOLVE s;
    M722VEC list;
    M722VEC *lp = &list;
    M722VEC *lp2;
    M722SOLVE *sp;
    M722VEC *va;
    M722VEC *va2;
    M722VEC *vb;
    M722VEC *vb2;
    void *d2;
    void *d;
    f32 ret;
    f32 res2;
    f32 res;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_15660(lp2, 1, (s32 *)&target);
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
    fn_1_148C8(&s, look, b, &list);
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;
        OpDelete(d);
    }
    fn_1_16100(&s.a, 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;
        OpDelete(d2);
    }
    return ret;
}

#pragma optimization_level reset
#pragma dont_inline reset
M781INTVEC *fn_1_147A8(M781INTVEC *thisP, s16 del)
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

M784INTVEC *fn_1_1483C(M784INTVEC *thisP, s16 del)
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

#pragma optimization_level reset
#pragma dont_inline on
void fn_1_148C8(M784SOLVE *s, M784LOOK *look, void *b, M784VEC *arr)
{
    if (fn_1_14958(s, look, arr) > 0) {
        fn_1_14B20(s, b);
        fn_1_14CC0(s);
        fn_1_14F98(s);
        fn_1_1506C(s, b);
        fn_1_1537C(s, look);
    }
}

typedef struct M722Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M722SPHERE;
typedef struct M722IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M722INTVEC;
s32 fn_1_14958(M784SOLVE *s, M784LOOK *look, M784VEC *arr)
{
    f32 r;
    M722SPHERE **volatile ptmp;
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
    M722SPHERE *sp;
    M722SPHERE ***pd;
    M722SPHERE **pp;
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
    fn_1_160A4(&s->a);
    s->b.count = 0;
    fn_1_15E80(&s->a, cnt);
    fn_1_15758(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M722SPHERE ***)&arr->data;
        ptmp = (M722SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_89C) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_1588C(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        VecInsert((M722INTVEC *)&s->b, (s32 *)dstB, 1, (s32 *)&r);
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

#pragma cplusplus on
namespace std {
namespace __fn_1_14B20 {
extern "C" double tan(double x);
extern "C" const f32 lbl_1_rodata_8A0; /* one half */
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
extern "C" void fn_1_14B20(CameraFitter *self, CameraPerspective *perspective)
{
    s32 centerCount = self->centers.size();
    self->targetDepth = self->centers[0].z - self->radii[0];
    for (s32 index = 1; index < centerCount; ++index) {
        self->targetDepth = cameraMin(self->targetDepth, self->centers[index].z - self->radii[index]);
    }
    self->aspect = perspective->width / perspective->height;
    self->halfFovTangent = tan(perspective->fovRadians * lbl_1_rodata_8A0);
    self->horizontalSlope = self->aspect * (self->halfFovTangent *
        ((perspective->width - (perspective->marginLeft + perspective->marginRight)) / perspective->width));
    self->verticalSlope = self->halfFovTangent *
        ((perspective->height - (perspective->marginTop + perspective->marginBottom)) / perspective->height);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma optimization_level 0
#pragma optimization_level reset

#pragma cplusplus on
namespace std {
namespace __fn_1_14CC0 {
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
extern "C" void fn_1_14CC0(CameraFitter *self)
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

static f32 M748_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}
static f32 M748_Max2(f32 a, f32 b)
{
    return M748_Max1(a, b);
}
void fn_1_14F98(M784SOLVE *s)
{

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M748_Max2(s->sx, s->sy);
}

void fn_1_1506C(M784SOLVE *s, void *b)
{
#define vp ((M784VPORT *)b)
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
        k = M784_Clamp01(vp->biasY);
        s->ymax = s->ymax + (1.0 - k) * extra;
        s->ymin = s->ymin - k * extra;
    } else if (s->sy > s->sx) {
        f32 extra;
        f32 k;

        s->sy = s->ymax - s->ymin;
        s->sx = s->sy * (mx / my);
        extra = s->sx - (s->xmax - s->xmin);
        k = M784_Clamp01(vp->biasX);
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
void fn_1_1537C(M784SOLVE *s, M784LOOK *look)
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
void fn_1_15444(M781VPORT *vp)
{
    vp->w = lbl_1_rodata_8B0;
    vp->h = lbl_1_rodata_8B4;
    vp->mLeft = lbl_1_rodata_8B8;
    vp->mRight = lbl_1_rodata_8B8;
    vp->mTop = lbl_1_rodata_8BC;
    vp->mBottom = lbl_1_rodata_8BC;
    vp->fov = lbl_1_rodata_8C0;
    vp->biasX = lbl_1_rodata_8A0;
    vp->biasY = lbl_1_rodata_8A0;
}

#pragma dont_inline on
void fn_1_154D8(M784VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_8C4 * v->fov, near, far, v->w / v->h);
}

void fn_1_15550(M784VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_8C8 * v->fov;
}

#pragma dont_inline off
void *fn_1_155A8(M784VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_16100(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_15608(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_16100(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma dont_inline on
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_15660 {
extern "C" char lbl_1_data_4BD[];
extern "C" char lbl_1_data_4A8[];
extern "C" void fn_1_15660(__vector<u32, lbl_1_data_4BD> *self, u32 count, const u32 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_4A8);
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

#pragma dont_inline on


#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_15758 {
extern "C" char lbl_1_data_4BD[];
extern "C" char lbl_1_data_4F4[];
extern "C" void fn_1_15758(__vector<u32, lbl_1_data_4BD> *self, u32 count)
{
    if (count <= self->capacity_ref()) {
        return;
    }
    if (count > self->max_size()) {
        __msl_error(lbl_1_data_4F4);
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

#pragma dont_inline on

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1588C {
extern "C" char lbl_1_data_4BD[];
extern "C" char lbl_1_data_4D7[];
extern "C" void fn_1_1588C(__vector<__vec3, lbl_1_data_4BD> *self, __vec3 *position, u32 count, const __vec3 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_4D7);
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
            __vector<__vec3, lbl_1_data_4BD> temporary(self->allocator_ref());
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

#pragma dont_inline reset

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_15E80 {
extern "C" char lbl_1_data_4BD[];
extern "C" char lbl_1_data_4F4[];
extern "C" void fn_1_15E80(__vector<__vec3, lbl_1_data_4BD> *self, u32 count)
{
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_4F4);
        }
        __vector<__vec3, lbl_1_data_4BD> temporary(self->allocator_ref());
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

#pragma dont_inline reset

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_160A4 {
extern "C" void fn_1_160A4(__vector<__vec3> *self)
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

#pragma cplusplus on
namespace std {
namespace __fn_1_16100 {
extern "C" __vector<__vec3> *fn_1_16100(__vector<__vec3> *self, s16 flags)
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

#pragma optimization_level reset
#pragma dont_inline on
M783BITNODE *fn_1_161A4(M783BITNODE *n, s32 v)
{
    n->value = v;
    n->flagA = 1;
    n->flagB = 1;
    fn_1_1660C(n);
    n->radius = lbl_1_rodata_8D0;
    return n;
}

#pragma optimization_level reset
#pragma dont_inline off
M783BITNODE *fn_1_1621C(M783BITNODE *n, M783BITNODE *o)
{
    fn_1_16390(n, o);
    fn_1_1660C(n);
    return n;
}

M783BITNODE *fn_1_16260(M783BITNODE *n, Vec *p, s32 v)
{
    n->value = v;
    n->flagA = 1;
    n->flagB = 1;
    n->pos.x = p->x;
    n->pos.y = p->y;
    n->pos.z = p->z;
    n->radius = ((f32 *)p)[3];
    fn_1_1660C(n);
    return n;
}

M783BITNODE *fn_1_162F4(M783BITNODE *n, Vec *p, s32 v)
{
    n->value = v;
    n->flagA = 1;
    n->flagB = 1;
    n->pos.x = p->x;
    n->pos.y = p->y;
    n->pos.z = p->z;
    fn_1_1660C(n);
    n->radius = lbl_1_rodata_8D0;
    return n;
}

#pragma dont_inline on
void fn_1_16390(M783BITNODE *n, M783BITNODE *o)
{
    n->pos.x = o->pos.x;
    n->pos.y = o->pos.y;
    n->pos.z = o->pos.z;
    n->radius = o->radius;
    n->value = o->value;
    n->flagA = (u8)o->flagA;
    n->flagB = (u8)o->flagB;
}

#pragma dont_inline off
void fn_1_163F8(M783BITNODE *n, M783BITNODE *o)
{
    n->pos.x = o->pos.x;
    n->pos.y = o->pos.y;
    n->pos.z = o->pos.z;
    n->radius = o->radius;
}

#pragma optimization_level reset
#pragma dont_inline on
void fn_1_1641C(Vec *dst, Vec *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

void *fn_1_16438(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1662C(thisP);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_1648C(M783INTVEC *vec, s32 id)
{
    M783BITNODE *n;
    s32 **pd;
    s32 *end;

    n = lbl_1_bss_130;
    while (n != 0) {
        if (n->flagA && n->value == id) {
            pd = &vec->data;
            end = *pd + vec->count;
            VecInsert(vec, end, 1, (s32 *)&n);
        }
        n = n->next;
    }
}

#pragma optimization_level reset
void fn_1_1654C(M781INTVEC *vec, s32 id)
{
    M781FOCUS *n;
    s32 **pd;
    s32 *end;

    n = lbl_1_bss_130;
    while (n != 0) {
        if (n->flagB && n->val == id) {
            pd = &vec->data;
            end = *pd + vec->count;
            VecInsert(vec, end, 1, (s32 *)&n);
        }
        n = n->next;
    }
}

#pragma optimization_level reset
void fn_1_1660C(M783BITNODE *n)
{
    n->next = lbl_1_bss_130;
    lbl_1_bss_130 = n;
}

void fn_1_1662C(M783BITNODE *p)
{
    M783BITNODE **link = &lbl_1_bss_130;

    while (*link != p) {
        link = &(*link)->next;
    }
    *link = p->next;
}

#pragma dont_inline reset
void fn_1_16668(M783BITA *obj, u32 val)
{
    obj->value = val;
}

void fn_1_16678(M783BITA *obj)
{
    obj->flagA = 0;
}

void fn_1_1668C(M783BITA *obj)
{
    obj->flagA = 1;
}

void fn_1_166A0(M783BITA *obj)
{
    obj->flagB = 0;
}

void fn_1_166B4(M783BITA *obj)
{
    obj->flagB = 1;
}

#pragma optimization_level reset
#pragma dont_inline on
M784CAMMOTION *fn_1_166C8(M784CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_1D32C(thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_550;
    thisP->vtbl = lbl_1_data_550 + 8;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_167F0(thisP, bit);
    fn_1_24944((M784MODELREC *)thisP, 0x40000002);
    return thisP;
}

M784CAMMOTION *fn_1_16760(M784CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_550;
        thisP->vtbl = lbl_1_data_550 + 8;
        Hu3DMotionKill(thisP->motion);
        fn_1_1D408(thisP->base, 0);
        if (thisP != 0) {
            fn_1_248FC((M784MODELREC *)thisP, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_167F0(M784CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_248FC((M784MODELREC *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_24CD8((M784MODELREC *)thisP, 0);
    fn_1_25AA0((M784MODELREC *)thisP, lbl_1_rodata_8D8, 1);
}

void fn_1_1687C(M784CAMMOTION *thisP, u16 bit)
{
    s16 m;

    if ((u8)fn_1_1692C(thisP)) {
        m = (s16)(s32)((M784MODELREC *)thisP)->model;
        Hu3DCameraMotionOn(m, bit);
    }
}

void fn_1_168D8(M784CAMMOTION *thisP)
{
    s16 m;

    if ((u8)fn_1_1692C(thisP)) {
        m = (s16)(s32)((M784MODELREC *)thisP)->model;
        Hu3DCameraMotionOff(m);
    }
}

s32 fn_1_1692C(M784CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}

f32 fn_1_16960(M784CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return lbl_1_rodata_8DC;
    }
    return fn_1_25918((M784MODELREC *)thisP) / fn_1_25A04((M784MODELREC *)thisP);
}

void fn_1_169D8(M784CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_25C48((M784MODELREC *)thisP)) {
        fn_1_248FC((M784MODELREC *)thisP, -1);
    }
}

M784CHAR *fn_1_16A48(M784CHAR *c, s32 id, s32 arg)
{
    fn_1_24684((M784MODELREC *)c, id, arg);
    c->id = id;
    {
        M784VEC *m1 = &c->motions;
        M784VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    CharMotionDataClose((s16)c->id);
    return c;
}

#pragma dont_inline off
void *fn_1_16AD4(M784VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_17B18(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_16B34(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_17B18(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma dont_inline on
M784CHAR *fn_1_16B8C(M784CHAR *c)
{
    M784CHAR *s = c;

    s->model = -1;
    c->id = -1;
    {
        M784VEC *m1 = &c->motions;
        M784VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return c;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_16BE4 {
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
extern "C" void fn_1_17468(MotionRecord *first, MotionRecord *last, MotionCleanup cleanup);
extern "C" void fn_1_17B18(RecordList<MotionRecord> *self, s16 mode);
extern "C" s16 fn_1_248FC(void *self, s16 mode);
extern "C" void CharMotionKill(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
extern "C" MotionOwner *fn_1_16BE4(MotionOwner *self, s16 mode)
{
    if (self) {
        fn_1_17468(self->motions.begin(), self->motions.end(), bind1st(ptr_fun(CharMotionKill), self->charNo));
        CharMotionDataClose(self->charNo);
        if (&self->motions) {
            if (&self->motions) {
                fn_1_17B18(&self->motions, 0);
            }
        }
        if (self) {
            if (self) {
                fn_1_248FC(self, -1);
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

void fn_1_16CF8(M784CHAR *c, s16 del, s32 id)
{
    fn_1_248FC((M784MODELREC *)c, del);
    c->id = id;
}

void fn_1_16D3C(M784CHAR *c, u32 key)
{
    void **pd;
    s16 mot;
    u32 k2;
    s16 m2;
    M784MOTENT *pos;
    M784MOTENT ent;

    mot = CharMotionCreate((s16)c->id, key);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M784MOTENT *)*pd + c->motions.count;
    fn_1_174E0(&c->motions, pos, 1, &ent);
    CharMotionDataClose((s16)c->id);
}

void fn_1_16DCC(M784CHAR *c, u32 *keys, s32 n)
{
    u32 *p;
    u32 *end = keys + n;

    for (p = keys; p != end; p++) {
        u32 key = *p;
        void **pd;
        s16 mot;
        u32 k2;
        s16 m2;
        M784MOTENT *pos;
        M784MOTENT ent;

        mot = CharMotionCreate((s16)c->id, key);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M784MOTENT *)*pd + c->motions.count;
        fn_1_174E0(&c->motions, pos, 1, &ent);
        CharMotionDataClose((s16)c->id);
    }
}

void fn_1_16E84(M784CHAR *c, u32 key, u32 attr)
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
    mot = fn_1_172D4(c, key);
    if (mot != cur) {
        CharMotionSet((s16)c->id, (s16)mot);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_2497C((M784MODELREC *)c, resetBits);
        fn_1_24944((M784MODELREC *)c, setBits);
    }
}

void fn_1_16F54(void *model, s32 anim, f32 a, f32 b, s32 flags)
{
#define c ((M784CHAR *)model)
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
    mot = fn_1_172D4(c, anim);
    if (mot != target) {
        CharModelAttrSet((s16)c->id, 0x40000002);
        CharMotionShiftSet((s16)c->id, (s16)mot, b, a, flags);
    }
#undef c
}

void fn_1_17044(M784CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_172D4(c, key), attr);
}

void fn_1_17080(M784CHAR *c, f32 time)
{
    CharMotionTimeSet((s16)c->id, time);
}

f32 fn_1_170BC(M784CHAR *c)
{
    if (CharMotionShiftIDGet((s16)c->id) >= 0) {
        return CharMotionShiftTimeGet((s16)c->id) - lbl_1_rodata_920;
    }
    return CharMotionTimeGet((s16)c->id);
}

f32 fn_1_17128(M784CHAR *c)
{
    return CharMotionMaxTimeGet((s16)c->id);
}

u8 fn_1_1715C(M784CHAR *c)
{
    return CharMotionEndCheck((s16)c->id) != 0;
}

s32 fn_1_171A0(M784CHAR *c)
{
    return CharMotionShiftIDGet((s16)c->id) < 0;
}

typedef struct M782Model_s {
    /* 0x0 */ s16 id;
} M722MODEL;

void fn_1_171DC(M784CHAR *c, u32 key)
{
    s16 model = (s16)(s32)((M722MODEL *)c)->id;

    Hu3DMotionOverlaySet(model, fn_1_172D4(c, key));
}

void fn_1_17230(M784CHAR *c)
{
    CharModelAttrReset((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 1);
}

void fn_1_17278(M784CHAR *c)
{
    CharModelAttrSet((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 0);
}

u32 fn_1_172C0(M784MOTENT *e, u32 key)
{
    return e->key == key;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_172D4 {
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

extern "C" void fn_1_174E0(RecordList<MotionRecord> *self, MotionRecord *position, u32 number, const MotionRecord &value);
extern "C" u8 fn_1_172C0(const MotionRecord &record, u32 dataNum);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_10EC[];
extern "C" const char *lbl_1_data_DDC[];
extern "C" s16 CharMotionCreate(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
template <> inline void RecordList<MotionRecord>::push_back(const MotionRecord &value) { fn_1_174E0(this, end(), 1, value); }
inline void createCharacterMotion(MotionOwner *character, u32 dataNum)
{
    s16 motionId = CharMotionCreate(character->charNo, dataNum);
    character->motions.push_back(make_pair(dataNum, s16(motionId)));
    CharMotionDataClose(character->charNo);
}
extern "C" s16 fn_1_172D4(MotionOwner *character, u32 dataNum)
{
    MotionRecord *record = character->motions.begin();
    MotionRecord *last = character->motions.end();
    record = find_if(record, last, bind_second(record_test(fn_1_172C0), dataNum));
    if (record == last) {
        printf(lbl_1_data_10EC, lbl_1_data_DDC[u16(dataNum)]);
        createCharacterMotion(character, dataNum);
        return character->motions.back().second;
    }
    return s32(record->second);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

void (*M720AnimVec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}
void fn_1_17468(M784MOTENT *it, M784MOTENT *last, M784KILLFN *f)
{
    volatile s32 mot;
    s16 id;

    for (; it != last; it++) {
        mot = it->mot;
        id = (s16)(s32)f->id;
        f->fn(id, mot);
    }
}

/* MATCH HACK: volatile temp chain ported from m708 fn_1_10338 (every inlined MSL accessor keeps its stack slot). */
#define M784_MOTENT_CONSTRUCT(P, S, ta, tb, tc, td, R) \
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

void fn_1_174E0(M784VEC *v, M784MOTENT *volatile pos, u32 n, M784MOTENT *val)
{
    extern int fprintf(FILESTUB *file, const char *fmt, ...);
    M784MOTENT *val2;
    M784MOTENT *end;
    M784MOTENT *p;
    M784MOTENT *p1;
    M784MOTENT *q1;
    M784MOTENT *q2;
    M784MOTENT *pf;
    M784MOTENT *r19;
    M784MOTENT *r18;
    M784MOTENT *r17;
    M784MOTENT *q;
    M784VEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M784MOTENT *volatile pe;
    volatile u32 newCount;
    M784MOTENT *volatile oldEnd;
    volatile u32 kk;
    M784VEC *volatile vp;
    M784VEC *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M784MOTENT *volatile bs;
    M784MOTENT *volatile bd;


    M784MOTENT *volatile rl1;
    M784MOTENT *volatile rl2;
    M784MOTENT *volatile rl3;
    void *volatile dl;
    M784MOTENT *volatile t_c0;
    M784MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M784VEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M784VEC *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M784MOTENT *volatile t_90;
    M784MOTENT *volatile t_8c;
    M784MOTENT *volatile t_88;
    M784MOTENT *volatile t_84;
    M784MOTENT *volatile t_80;
    M784MOTENT *volatile t_7c;
    M784MOTENT *volatile t_78;
    M784MOTENT *volatile t_74;
    M784MOTENT *volatile t_70;
    M784MOTENT *volatile t_6c;
    M784MOTENT *volatile t_68;
    M784MOTENT *volatile t_64;
    M784MOTENT *volatile t_60;
    M784VEC *volatile t_5c;
    M784VEC *volatile t_58;
    M784VEC *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M784MOTENT *volatile t_44;
    void **volatile t_40;
    M784MOTENT *volatile t_3c;
    M784MOTENT *volatile t_38;
    M784MOTENT *volatile t_34;
    M784MOTENT *volatile t_30;
    M784MOTENT *volatile t_2c;
    M784MOTENT *volatile t_28;
    M784MOTENT *volatile t_24;
    M784MOTENT *volatile t_20;
    M784MOTENT *volatile t_1c;
    M784MOTENT *volatile t_18;
    M784MOTENT *volatile t_14;
    M784MOTENT *volatile t_10;
    M784MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_1114);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = &v->data;
        t_90 = (M784MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                M784_MOTENT_CONSTRUCT(p1, val, t_8c, t_88, t_84, t_80, r19);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                M784_MOTENT_CONSTRUCT(p1, q1, t_7c, t_78, t_74, t_70, r18);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                M784_MOTENT_CONSTRUCT(pe, q2, t_6c, t_68, t_64, t_60, r17);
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
            fprintf(&__files[2], lbl_1_data_1131);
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
        t_3c = (M784MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            M784_MOTENT_CONSTRUCT(p, q, t_38, t_34, t_30, t_2c, rl1);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            M784_MOTENT_CONSTRUCT(p, val, t_28, t_24, t_20, t_1c, rl2);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            M784_MOTENT_CONSTRUCT(p, q, t_18, t_14, t_10, t_0c, rl3);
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
        fn_1_17BA4(&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            OpDelete(dl);
        }
    }
}

M784VEC *fn_1_17B18(M784VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_17BA4(v);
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

#pragma cplusplus on
namespace std {
namespace __fn_1_17BA4 {
extern "C" void fn_1_17BA4(__vector<__words<2> > *self)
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

#pragma optimization_level reset
#pragma dont_inline reset
void fn_1_17C00(void)
{
}

void fn_1_17C04(void)
{
}

#pragma optimization_level reset
#pragma dont_inline on
void *fn_1_17C08(void *p)
{
#define P ((M784LOOKEX *)p)
    P->f0 = 0;
    P->f1 = 0;
    P->f2 = 1;
    fn_1_14144(p);
    return p;
#undef P
}

#pragma optimization_level reset
#pragma dont_inline reset
void fn_1_17C6C(void)
{
}

#pragma optimization_level reset
#pragma dont_inline on
void fn_1_17C70(M784LOOK *dst, M784LOOK *src)
{
    M784LOOK *self = dst;

    self->pos = src->pos;
    self->up = src->up;
    self->target = src->target;
}

void *fn_1_17CD0(M722EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M784VEC vec;
    M722EVHUB *self = p;
    M784VEC *v1;
    M784VEC *v2;

    fn_1_19DEC(&self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_1CD44(&p->queue, &t2, &vec);
    fn_1_1C2C0(&vec, 0);
    lbl_1_bss_138 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_998;
    return p;
}

#pragma dont_inline off
void *fn_1_17D88(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_1C2C0(p, 0);
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

void *fn_1_17DF0(M784VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_1C2C0(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_17E50(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1C2C0(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma optimization_level reset
SPRCACHE *fn_1_17EA8(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_194B8(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma optimization_level reset
#pragma dont_inline on
u8 *fn_1_17F2C(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_138 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_1C2C0((M784VEC *)(p + 0x10), 0);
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

                    fn_1_194B8((struct M784EvMap_s *)p, (struct M784EvNode_s *)*q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_17FF8 {
extern "C" void fn_1_19E2C(__ptr_set *self, void *node);
struct __listener_less {
    __listener_less() {}
};
extern "C" void fn_1_1A4CC(void *self, const __listener_less &compare, const allocator<u32> &alloc);
extern "C" void fn_1_1A3C8(void *self, const void *other);
extern "C" pair<__iterator, bool> fn_1_1A28C(void *self, const u32 &value);
struct __set_iterator {
    __iterator cursor;
    __set_iterator(const __iterator &p) : cursor(p) {}
};
struct ReceiverTree {
    u32 words[3];
    __ptr_set &tree() { return reinterpret_cast<__ptr_set &>(*this); }
    ReceiverTree() { fn_1_1A4CC(this, __listener_less(), allocator<u32>()); }
    ReceiverTree(const ReceiverTree &other) { fn_1_1A3C8(this, &other); }
    ~ReceiverTree()
    {
        if (tree().root()) {
            fn_1_19E2C(&tree(), tree().root());
        }
    }
};
struct EventReceivers {
    ReceiverTree entries;
    EventReceivers() : entries() {}
    pair<__set_iterator, bool> insert(const u32 &value)
    {
        pair<__iterator, bool> result = fn_1_1A28C(&entries, value);
        return pair<__set_iterator, bool>(result.first, result.second);
    }
};
typedef pair<const s32, EventReceivers> __channel;
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
extern "C" pair<s32, EventReceivers> fn_1_1BF28(s32 channel, EventReceivers receivers);
extern "C" __iterator fn_1_192F4(__channel_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_19C98(__channel_map *self, const __channel &value);
struct CEventBroadcaster : __channel_map {
    __iterator find(const s32 &key) { return fn_1_192F4(this, key); }
    pair<__iterator, bool> insert(const __channel &value) { return fn_1_19C98(this, value); }
};
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_17FF8(CEventBroadcaster *self, s32 channel, u32 listener)
{
    __iterator position = self->find(channel);
    if (position == self->end()) {
        position = self->insert(fn_1_1BF28(channel, EventReceivers())).first;
    }
    __channel_of(position).second.insert(listener);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

EVPAIR *fn_1_181A4(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_19E2C(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

EVPAIR *fn_1_18238(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_19E2C(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

void fn_1_182CC(EVMAP *m, M784FUNCTOR *f)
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
        fn_1_19258(s, &f);
        fn_1_19400(&it);
    }
}

void *fn_1_1835C(void *self)
{
    M722EVHUB *hub;

    lbl_1_bss_13C = self;
    hub = OpNew(sizeof(M722EVHUB));
    if (hub != 0) {
        M722EVHUB *h = hub;
        M784VEC vec;
        u8 t2;
        u8 t1;
        u8 t0;
        M722EVHUB *h3;
        M722EVHUB *h2;
        M784VEC *v;
        M784VEC *v2;

        h2 = h;
        fn_1_19DEC((SPRCACHE *)h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_1CD44((M784VEC *)&h->queue, &t2, &vec);
        fn_1_1C2C0(&vec, 0);
        lbl_1_bss_138 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_998;
        h3 = h;
        hub = h3;
    }
    return self;
}

void *fn_1_18430(void *self, s16 del)
{
    if (self != 0) {
        M784EVHUB *tmp = lbl_1_bss_138;
        M784EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_138 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_1C2C0(&hub->queue, 0);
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

                        fn_1_194B8((struct M784EvMap_s *)hub, *q1);
                    }
                }
            }
            OpDelete(hub);
        }
        if (self != 0) {
            lbl_1_bss_13C = NULL;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

void EngineUpdateA(void)
{
    M784EVHUB *tmp = lbl_1_bss_138;
    M784EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M784VEC *q;

        t = fn_1_1EB0((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M784QENT *e1 = (M784QENT *)*dp;
            M784QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_18604(hub, (M784EVMSG *)e);
            fn_1_1CC2C(q);
        }
    }
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_18604 {
extern "C" void fn_1_19400(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_187CC(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1150[];
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_19400(cursor.position);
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
extern "C" __iterator fn_1_192F4(__channel_map *self, const s32 &key);
extern "C" void fn_1_18604(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_192F4(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_187CC), packet));
            return;
        }
    }
    printf(lbl_1_data_1150, packet.channel);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

#pragma cplusplus on
class M722FunctorV {
public:
    virtual ~M722FunctorV() = 0;
    virtual void receive(void *packet) = 0;
};
#pragma cplusplus reset

#pragma dont_inline off

#pragma cplusplus on
extern "C" s32 fn_1_187CC(M784FUNCTOR *f, void *arg)
{
    ((M722FunctorV *)f)->receive(arg);
    return 0;
}
#pragma cplusplus off

#pragma dont_inline on

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1880C {
extern "C" void fn_1_19400(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_187CC(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1150[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1CCB0(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_138;
extern "C" const f32 lbl_1_rodata_998;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_19400(cursor.position);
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
extern "C" __iterator fn_1_192F4(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_192F4(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_187CC), packet));
            return;
        }
    }
    printf(lbl_1_data_1150, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_138; }
extern "C" void fn_1_1880C(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_998) {
            fn_1_1CCB0(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

void fn_1_18A88(void *p)
{
    *(void **)p = &lbl_1_data_1198;
    *(void **)p = &lbl_1_data_1188;
}

void *fn_1_18AA4(void *p, s16 del)
{
#define self ((M784FUNCTOR *)p)
    M722EVHUB *hub;
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    M722EVHUB *tmp;
    EVNODE *e0;
    EVPAIR *pr;

    if (self != 0) {

        self->vtbl = (void *)&lbl_1_data_1188;
        tmp = lbl_1_bss_138;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile e1;
            EVNODE *volatile b;
            EVNODE *volatile end;
            EVNODE *it;
            M784FUNCTOR *fp;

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
                fn_1_19258(s, &fp);
                fn_1_19400(&it);
            }
        }
        if (self != 0) {
            self->vtbl = (void *)&lbl_1_data_1198;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return p;
#undef self
}

void fn_1_18B90(void *f, s32 key)
{
    M784EVHUB *tmp;
    M784EVHUB *hub = lbl_1_bss_138;

    tmp = hub;
    fn_1_17FF8(&tmp->map, key, f);
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_18BE4 {
extern "C" void fn_1_19400(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_187CC(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1150[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1CCB0(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_138;
extern "C" const f32 lbl_1_rodata_998;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_19400(cursor.position);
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
extern "C" __iterator fn_1_192F4(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_192F4(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_187CC), packet));
            return;
        }
    }
    printf(lbl_1_data_1150, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_138; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_998) {
            fn_1_1CCB0(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_18BE4(s32 channel, u32 value, void *context, f32 delay)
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

#pragma dont_inline reset

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __SeqLog {
extern "C" void fn_1_19400(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_187CC(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1150[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1CCB0(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_138;
extern "C" const f32 lbl_1_rodata_998;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_19400(cursor.position);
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
extern "C" __iterator fn_1_192F4(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_192F4(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_187CC), packet));
            return;
        }
    }
    printf(lbl_1_data_1150, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_138; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_998) {
            fn_1_1CCB0(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void SeqLog(s32 channel, u32 value, f32 delay)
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

#pragma dont_inline reset

#pragma optimization_level reset
#pragma dont_inline off
SPRCACHE *fn_1_19160(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_194B8(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_191DC(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_19E2C(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma optimization_level reset
#pragma dont_inline on
u8 fn_1_19258(FNSET *s, M784FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_1A50C(&tmp, s, key);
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

        fn_1_1B00C(s, px);
    }
    return 1;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_192F4 {
extern "C" __iterator fn_1_192F4(__int_map *self, const s32 &key)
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


#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_19400 {
/* Tree iterator ++ (works for every node type). */
extern "C" void fn_1_19400(const __node_base *&position)
{
    __increment(position);
}
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline on

/* EVMAP subtree erase (post order). */
#define XFN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_19E2C(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_19E2C(s, (c)->right); \
    } \
    fn_1_1C0F4(fn_1_19C88(s), &(c)->key); \
    fn_1_1C0CC(fn_1_19C80(s), (c), 1);

/* MATCH HACK */
#define XFN_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        XFN_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        XFN_ERASE3(C1) \
    } \
    fn_1_19C88(s); \
    (void)(b); \
    fn_1_19C80(s); \
    OpDelete(b);

#define XFN_ERASE1(a, B0, B1, C0, C1, C2, C3) \
    if ((a)->left != 0) { \
        B0 = (a)->left; \
        XFN_ERASE2(B0, C0, C1) \
    } \
    if ((a)->right != 0) { \
        B1 = (a)->right; \
        XFN_ERASE2(B1, C2, C3) \
    } \
    fn_1_1C0BC(s); \
    (void)(a); \
    fn_1_1C0B8(&s->root); \
    OpDelete(a);

#define XEV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_194B8(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_194B8(m, (c)->right); \
    } \
    fn_1_1C120(fn_1_19C94(m), &(c)->pair); \
    fn_1_1C0F8(fn_1_19C8C(m), (c), 1);

#define XEV_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        XEV_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        XEV_ERASE3(C1) \
    } \
    fn_1_19C94(m); \
    fn_1_181A4(&(b)->pair, -1); \
    fn_1_19C8C(m); \
    OpDelete(b);

#define XEV_ERASE1(a, B0, B1, C0, C1, C2, C3) \
    if ((a)->left != 0) { \
        B0 = (a)->left; \
        XEV_ERASE2(B0, C0, C1) \
    } \
    if ((a)->right != 0) { \
        B1 = (a)->right; \
        XEV_ERASE2(B1, C2, C3) \
    } \
    fn_1_1C0C8(m); \
    if (&(a)->pair != 0) { \
        fn_1_1BF80(&(a)->pair.set, -1); \
    } \
    fn_1_1C0C4(&m->root); \
    OpDelete(a);

#define s (&n->pair.set)
void fn_1_194B8(EVMAP *m, EVNODE *n)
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
        XEV_ERASE1(a, lb0, lb1, lc0, lc1, lc2, lc3)
    }
    if (n->right != 0) {
        EVNODE *a = n->right;
        XEV_ERASE1(a, rb0, rb1, rc0, rc1, rc2, rc3)
    }
    t18 = m;
    if (&n->pair != 0) {
        if (&n->pair.set != 0) {
            if (&n->pair.set != 0) {
                t14 = &(&n->pair.set)->root;
                t10 = t14;
                if (*t10 != 0) {
                    tc = fn_1_1C0C0(&(&n->pair.set)->root);
                    t8 = (FNNODE **)tc;
                    root = *t8;
                    XFN_ERASE1(root, fb0, fb1, fc0, fc1, fc2, fc3)
                }
            }
        }
    }
    OpDelete(n);
}
#undef s
#undef XFN_ERASE1
#undef XFN_ERASE2
#undef XFN_ERASE3
#undef XEV_ERASE1
#undef XEV_ERASE2
#undef XEV_ERASE3

void *fn_1_19C80(void *p)
{
    return (u8 *)p + 4;
}

void *fn_1_19C88(void *p)
{
    return p;
}

void *fn_1_19C8C(void *p)
{
    return (u8 *)p + 4;
}

void *fn_1_19C94(void *p)
{
    return p;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_19C98 {
extern "C" const bool lbl_1_data_11AA;
extern "C" const bool lbl_1_data_11AB;
extern "C" __int_map::node *fn_1_1A5F4(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_19C98(__int_map *self, const __int_pair &value)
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
        p = fn_1_1A5F4(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_11AA);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_11AB);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


#pragma dont_inline on
void fn_1_19DEC(void *pv, u8 *a, u8 *b)
{
#define P ((EVMAP *)pv)
    P->size = 0;
    P->root = NULL;
    P->cmp = *a;
    {
        EVNODE *r = (EVNODE *)&P->root;
        EVNODE **bp = &P->begin;

        *bp = r;
    }
#undef P
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_19E2C {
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
extern "C" void *fn_1_19C88(Tree *self);
extern "C" void *fn_1_19C80(Tree *self);
extern "C" void fn_1_1C0F4(void *allocator, Element *element);
extern "C" void fn_1_1C0CC(void *allocator, TreeNode *node, u32 count);
extern "C" void *fn_1_1C0BC(Tree *self);
extern "C" void *fn_1_1C0B8(TreeNode **root);
extern "C" void fn_1_19E2C(Tree *self, TreeNode *node);
inline void destroyElement(void *, Element *element) { element->~Element(); }
inline void deallocateNode(void *, TreeNode *node, u32) { STD_DELETE(node); }
inline void destroy3(Tree *self, TreeNode *node)
{
    if (node->left) {
        fn_1_19E2C(self, node->left);
    }
    if (node->right) {
        fn_1_19E2C(self, node->right);
    }
    fn_1_1C0F4(fn_1_19C88(self), &node->value);
    fn_1_1C0CC(fn_1_19C80(self), node, 1);
}
inline void destroy2(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy3(self, node->left);
    }
    if (node->right) {
        destroy3(self, node->right);
    }
    destroyElement(fn_1_19C88(self), &node->value);
    deallocateNode(fn_1_19C80(self), node, 1);
}
inline void destroy1(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy2(self, node->left);
    }
    if (node->right) {
        destroy2(self, node->right);
    }
    destroyElement(fn_1_1C0BC(self), &node->value);
    deallocateNode(fn_1_1C0B8(&self->root), node, 1);
}
extern "C" void fn_1_19E2C(Tree *self, TreeNode *node)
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

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1A28C {
extern "C" const bool lbl_1_data_11A8;
extern "C" const bool lbl_1_data_11A9;
extern "C" __ptr_set::node *fn_1_1A734(__ptr_set *self, __ptr_set::node *parent, bool left, bool first, const u32 &value);
extern "C" pair<__iterator, bool> fn_1_1A28C(__ptr_set *self, const u32 &value)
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
        p = fn_1_1A734(self, static_cast<__ptr_set::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_11A8);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_11A9);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


#pragma dont_inline on
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1A3C8 {
extern "C" __ptr_set::node *fn_1_1A880(__ptr_set *self, const __ptr_set::node *p);
extern "C" __ptr_set *fn_1_1A3C8(__ptr_set *self, const __ptr_set &other)
{
    self->allocation_count.second_ = other.allocation_count.second_;
    self->node_root.second_ = other.node_root.second_;
    self->ordering_first.second_ = other.ordering_first.second_;
    if (other.root() != 0) {
        self->root() = fn_1_1A880(self, other.root());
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

void fn_1_1A4CC(FNSET *s, u8 *a, u8 *b)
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

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1A50C {
extern "C" __iterator fn_1_1A50C(__ptr_set *self, const u32 &key)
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
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1A5F4 {
extern "C" char lbl_1_data_11C1[];
extern "C" void fn_1_4AD4(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_11DB[];
struct __event_pair {
    s32 first;
    __ptr_set second;
};
extern "C" void fn_1_1C14C(void *self, __event_pair *storage, const __event_pair &value);
typedef __tree<__event_pair, __map_compare<s32, __event_pair >, lbl_1_data_11C1> __map_lbl_1_data_11C1;
extern "C" __map_lbl_1_data_11C1::node *fn_1_1A5F4(__map_lbl_1_data_11C1 *self, __map_lbl_1_data_11C1::node *parent, bool left, bool first, const __event_pair &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_11DB);
    }
    __map_lbl_1_data_11C1::node *added = self->node_alloc().allocate(1);
    fn_1_1C14C(&self->alloc(), &added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_4AD4(added, self->root());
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

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1A734 {
extern "C" char lbl_1_data_11C1[];
extern "C" void fn_1_4AD4(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_11DB[];
typedef __tree<u32, less<u32>, lbl_1_data_11C1> __set_lbl_1_data_11C1;
extern "C" __set_lbl_1_data_11C1::node *fn_1_1A734(__set_lbl_1_data_11C1 *self, __set_lbl_1_data_11C1::node *parent, bool left, bool first, const u32 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_11DB);
    }
    __set_lbl_1_data_11C1::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_4AD4(added, self->root());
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

FNNODE *fn_1_1A880(FNSET *dst, FNNODE *src)
{
    extern int fprintf(FILESTUB *file, const char *fmt, ...);
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M784FUNCTOR **volatile vb0;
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
    M784FUNCTOR **volatile v80;
    M784FUNCTOR **volatile v7c;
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
    M784FUNCTOR **volatile v50;
    M784FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M784FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M784FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M784FUNCTOR **volatile v10;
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
        fprintf(&__files[2], lbl_1_data_11C1);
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
            fn_1_1D2F0(lbl_1_data_11C1);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_1C25C(fn_1_19C80((SPRCACHE *)dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_1A880(dst, ls1->left);
                fn_1_1AFF8(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_1A880(dst, ls1->right);
                fn_1_1AFF8(&c3a->right->parent, (u32)c3a);
            }
            fn_1_1C228(fn_1_19C88(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_1AF9C(c3a, fn_1_1AFC8(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_1C25C(fn_1_19C80((SPRCACHE *)dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_1A880(dst, ls2->left);
                fn_1_1AFF8(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_1A880(dst, ls2->right);
                fn_1_1AFF8(&c3b->right->parent, (u32)c3b);
            }
            fn_1_1C228(fn_1_19C88(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_1AF9C(c3b, fn_1_1AFC8(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_19C88(dst);
        if ((v80 = fn_1_1D2E8(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M784FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_1AFC8(s2a);
        v2c = v78 = p2a;
        fn_1_1AF70(&v78->parent, v0b != 0);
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
            fn_1_1D2F0(lbl_1_data_11C1);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_1C25C(fn_1_19C80((SPRCACHE *)dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_1A880(dst, ls3->left);
                fn_1_1AFF8(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_1A880(dst, ls3->right);
                fn_1_1AFF8(&c3c->right->parent, (u32)c3c);
            }
            fn_1_1C228(fn_1_19C88(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_1AF9C(c3c, fn_1_1AFC8(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_1C25C(fn_1_19C80((SPRCACHE *)dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_1A880(dst, ls4->left);
                fn_1_1AFF8(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_1A880(dst, ls4->right);
                fn_1_1AFF8(&c3d->right->parent, (u32)c3d);
            }
            fn_1_1C228(fn_1_19C88(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_1AF9C(c3d, fn_1_1AFC8(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_19C88(dst);
        if ((v50 = fn_1_1D2E8(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M784FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_1AFC8(s2b);
        v14 = v48 = p2b;
        fn_1_1AF70(&v48->parent, v0a != 0);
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

void fn_1_1AF70(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}

void fn_1_1AF9C(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}

u8 fn_1_1AFC8(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}

void fn_1_1AFF8(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1B00C {
extern "C" void fn_1_1B148(__node_base *removed, __node_base *root);
extern "C" void fn_1_1B00C(__ptr_set *self, __iterator p)
{
    __ptr_set::node *victim = static_cast<__ptr_set::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__ptr_set::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_1B148(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1B148 {
extern "C" void fn_1_1B148(__node_base *removed, __node_base *root)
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

#pragma dont_inline reset

EVPAIR *fn_1_1BF28(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_1A3C8(dst, set);
    return self;
}

#pragma dont_inline off
void *fn_1_1BF80(void *sv, s16 del)
{
#define S ((FNSET *)sv)
    if (S != 0) {
        if (S != 0) {
            FNNODE **p = FnRoot(S);

            if (*p != 0) {
                FNNODE **q = FnRoot(S);

                fn_1_19E2C(S, *q);
            }
        }
        if (del > 0) {
            OpDelete(S);
        }
    }
    return S;
#undef S
}

#pragma optimization_level reset
#pragma dont_inline reset
M784VIEW *fn_1_1C004(M784VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_13C = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma optimization_level reset
#pragma dont_inline on
void *fn_1_1C060(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_1198;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_1C0B8(void *p)
{
}

void fn_1_1C0BC(void *p)
{
}

void *fn_1_1C0C0(void *p)
{
    return p;
}

void fn_1_1C0C4(void *p)
{
}

void fn_1_1C0C8(void *p)
{
}

void fn_1_1C0CC(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_1C0F4(void *alloc, void *p)
{
}

void fn_1_1C0F8(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_1C120(void *alloc, void *elem)
{
    fn_1_181A4(elem, -1);
}

void fn_1_1C14C(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_1C1A0(p, srcv);
    }
}

EVPAIR *fn_1_1C1A0(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_1C1EC(&dst->set, &src->set);
    return dst;
}

FNSET *fn_1_1C1EC(FNSET *dst, FNSET *src)
{
    fn_1_1A3C8(dst, src);
    return dst;
}

void fn_1_1C228(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}

void *fn_1_1C25C(void *alloc, u32 n, void *hint)
{
    extern int fprintf(FILESTUB *file, const char *fmt, ...);
    void *p = OpNew(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_11C1);
        fn_800F6464();
    }
    return p;
}

M784VEC *fn_1_1C2C0(M784VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_1C34C(v);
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

#pragma cplusplus on
namespace std {
namespace __fn_1_1C34C {
extern "C" void fn_1_1C34C(__vector<__words<4> > *self)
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


#pragma dont_inline on
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1C3A8 {
extern "C" char lbl_1_data_11AC[];
extern "C" char lbl_1_data_11C1[];
extern "C" void fn_1_1C3A8(__vector<EventEntry, lbl_1_data_11C1> *self, const EventEntry *first, const EventEntry *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (self->size_ > self->max_size()) {
        __msl_error(lbl_1_data_11AC);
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

#pragma cplusplus on
namespace std {
namespace __fn_1_1C528 {
extern "C" char lbl_1_data_11C1[];
extern "C" char lbl_1_data_11F6[];
extern "C" void fn_1_1C528(__vector<EventEntry, lbl_1_data_11C1> *self, EventEntry *position, u32 count, const EventEntry &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_11F6);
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
            __vector<EventEntry, lbl_1_data_11C1> temporary(self->allocator_ref());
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

#pragma dont_inline reset

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1CC2C {
struct __queue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1CF50(EventEntry *first, EventEntry *last, less<EventEntry> compare);
extern "C" void fn_1_1CC2C(__queue *self)
{
    fn_1_1CF50(self->c.begin(), self->c.end(), self->comp);
    self->c.pop_back();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

typedef struct M720PQ_s {
    /* 0x0 */ u32 cap;
    /* 0x4 */ u32 count;
    /* 0x8 */ struct M720QEnt_s *data;
    /* 0xC */ u8 cmp;
} M722PQ;

typedef struct M720EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M722EVMSG;

typedef struct M720QEnt_s {
    /* 0x0 */ M722EVMSG msg;
    /* 0xC */ f32 time;
} M722QENT;

void fn_1_1CCB0(M784VEC *qv, M784QENT *volatile ent)
{
#define Q ((M784PQ *)qv)
    M784QENT **pd = &Q->data;
    M784QENT *end = *pd + Q->count;
    u8 c;
    u8 *pc;
    M784QENT **pd2;
    M784QENT *last;
    M784QENT **pd3;
    M784QENT *first;

    fn_1_1C528(qv, end, 1, ent);
    c = Q->cmp;
    pc = &c;
    pd2 = &Q->data;
    last = *pd2 + Q->count;
    pd3 = &Q->data;
    first = *pd3;
    fn_1_1CE28(first, last, pc);
#undef Q
}

void *fn_1_1CD44(M784PQ *v, u8 *volatile cmp, M784PQ *src)
{
    M784QENT **pd1;
    M784QENT **pd2;
    M784QENT **pd3;
    M784QENT **pd4;
    M784PQ *self = v;
    M784PQ *self2 = self;
    M784PQ *srcv = src;
    M784PQ *volatile src2 = srcv;
    u8 *pc1;
    M784QENT *last;
    M784QENT *first;
    u8 *pc2;
    M784QENT *mlast;
    M784QENT *mfirst;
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
    fn_1_1C3A8(self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = &v->data;
    mlast = *pd3 + v->count;
    pd4 = &v->data;
    mfirst = *pd4;
    fn_1_1D074(mfirst, mlast, pc2);
    return v;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1CE28 {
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
extern "C" void fn_1_1CE28(HeapEntry *first, HeapEntry *last, heap_less<HeapEntry> compare)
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


void fn_1_1CF50(M784QENT *first, M784QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    M784QENT t2;
    M784QENT t1;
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
            fn_1_1D1FC(first, n, 0, &t2, pc);
        }
    }
}

static inline void M722HeapAdjust(M784QENT *first, s32 len, s32 hole, M784QENT *val, u8 cmp)
{
    u8 *pc = &cmp;

    fn_1_1D1FC(first, len, hole, val, pc);
}

void fn_1_1D074(M784QENT *first, M784QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M784QENT *pp;
    M784QENT *cr;
    M784QENT *cl;
    s32 ci;
    s32 child;
    M784QENT *cp;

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
                M784QENT tmp;

                QENT_TMP(tmp, pp)
                QENT_COPY(pp, cp)
                M722HeapAdjust(first, n, child, &tmp, *cmp);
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

#pragma dont_inline on
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1D1FC {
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
extern "C" void fn_1_1D1FC(HeapEntry *first, s32 length, s32 hole, const HeapEntry &value, heap_less<HeapEntry> compare)
{
    HeapEntry *position = first + hole;
    s32 child = 2 * (hole + 1);
    while (child <= length) {
        HeapEntry *candidate = first + child;
        if (child == length || compare(*candidate, *(candidate - 1))) {
            --child;
            --candidate;
        }
        if (!compare(value, *candidate)) {
            break;
        }
        *position = *candidate;
        position = candidate;
        ++child;
        child *= 2;
    }
    *position = value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

void *fn_1_1D2E8(s32 size, void *p)
{
    return p;
}

void fn_1_1D2F0(char *msg)
{
    extern int fprintf(void *stream, const char *fmt, ...);

    fprintf(&__files[2], msg);
    fn_800F6464();
}

void *fn_1_1D32C(M784OBJ *thisP, s32 type)
{
    M784OBJ *base = thisP;
    M784REG *tmp;
    M784REG *reg;

    fn_1_226BC((LNODE *)base);
    thisP->vtbl = (void **)lbl_1_data_1218;
    thisP->type = type;
    tmp = lbl_1_bss_78;
    reg = tmp;
    fn_1_1D7B0(reg, thisP);
    return thisP;
}

#pragma dont_inline off
void *fn_1_1D3B0(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_226C8(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma dont_inline on
void *fn_1_1D408(void *obj, s16 del)
{
    if (obj != 0) {
        ((M784OBJ *)obj)->vtbl = (void **)lbl_1_data_1218;
        if (obj != 0) {
            fn_1_226C8((LNODE *)((LNODE *)obj), 0);
        }
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

M784REG *fn_1_1D474(M784REG *thisP)
{
    M784REG *self;
    REGMAP *pre;
    REGMAP *post;
    u8 types[2];
    u8 preCmp[2];
    u8 postCmp[2];

    lbl_1_bss_78 = thisP;
    self = thisP;
    fn_1_1EC68((SPRCACHE *)&self->types, &types[0], &types[1]);
    pre = &thisP->pre;
    fn_1_1F268((SPRCACHE *)pre, &preCmp[0], &preCmp[1]);
    post = &thisP->post;
    fn_1_1F268((SPRCACHE *)post, &postCmp[0], &postCmp[1]);
    return thisP;
}

#pragma optimization_level reset
#pragma dont_inline off
SPRCACHE *fn_1_1D500(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1ECA8(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma optimization_level reset
#pragma dont_inline on
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1D584 {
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
extern "C" GameObjectManager *lbl_1_bss_78;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_78;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void STD_DELETE(void *p);
extern "C" void fn_1_19400(const __node_base *&position);
extern "C" void fn_1_226C8(Node *self, s16 mode);
extern "C" void fn_1_1ECA8(__hook_map *self, void *node);
extern "C" void fn_1_1E6A8(__group_map *self, void *node);
extern "C" GameObjectManager *fn_1_1D584(GameObjectManager *self, s16 mode)
{
    if (self) {
        __iterator position = self->groups.begin();
        __iterator finish = self->groups.end();
        for (; !(position == finish); fn_1_19400(position.position)) {
            GameObjectGroup *group = __group_of(position).second;
            while (!group->empty()) {
                delete group->back();
            }
            GameObjectGroup *old = __group_of(position).second;
            if (old) {
                fn_1_226C8(old, 0);
                STD_DELETE(old);
            }
        }
        if (&self->postUpdate) {
            if (&self->postUpdate) {
                if (self->postUpdate.root()) {
                    fn_1_1ECA8(&self->postUpdate, self->postUpdate.root());
                }
            }
        }
        if (&self->preUpdate) {
            if (&self->preUpdate) {
                if (self->preUpdate.root()) {
                    fn_1_1ECA8(&self->preUpdate, self->preUpdate.root());
                }
            }
        }
        if (&self->groups) {
            if (&self->groups) {
                if (self->groups.entries.root()) {
                    fn_1_1E6A8(&self->groups.entries, self->groups.entries.root());
                }
            }
        }
        if (self) {
            lbl_1_bss_78 = 0;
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

/* Iterator of a registry map (by value). */
typedef struct M722RegIter_s {
    /* 0x0 */ REGNODE *n;
} REGITER;

void fn_1_1D7B0(M784REG *reg, M784OBJ *obj)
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
    fn_1_1E224(&found.n, &reg->types, &key);
    it = found;
    e1 = &reg->types.root;
    e2 = (REGNODE *)e1;
    end = e2;
    if (it.n == end) {
        head = OpNew(8);
        if (head != 0) {
            h2 = head;
            fn_1_226BC(h2);
            h3 = h2;
            head = h3;
        }
        hv = head;
        kt2 = obj->type;
        tmpk = kt2;
        pair.key = tmpk;
        pair.val = hv;
        fn_1_1EB14(&ins, &reg->types, &pair);
        pi = &ins;
        it.n = pi->it;
    }
    pp = &it.n->pair;
    lst = (LNODE *)pp->val;
    (void)obj; // MATCH HACK
    fn_1_22780((LNODE *)obj, lst);
}

#pragma cplusplus on
class M722ObjV {
public:
    void *link[2];
    virtual ~M722ObjV() = 0;
    virtual void update() = 0;
};
#pragma cplusplus reset

#pragma dont_inline off

#pragma cplusplus on
extern "C" void fn_1_1D898(void *obj)
{
    ((M722ObjV *)obj)->update();
}
#pragma cplusplus off

#pragma dont_inline on

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1D8CC {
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
extern "C" __iterator fn_1_1E59C(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1E330(__hook_map *self, const s32 &key);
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
    __const_iterator find(const s32 &key) const { return fn_1_1E59C(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1E330(this, key).second; }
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
extern "C" s32 fn_1_1DE84(s32 category);
extern "C" void fn_1_1D898(GameObject *object);
extern "C" void fn_1_1F710(GameObjectGroup *group, void (*callback)(GameObject *));
extern "C" void fn_1_1D8CC(GameObjectManager *self, const __group_entry &entry)
{
    s32 category = entry.first;
    if (fn_1_1DE84(category) == 0) {
        return;
    }
    if (self->preUpdate.count(category) != 0) {
        self->preUpdate[category]();
    }
    fn_1_1F710(entry.second, fn_1_1D898);
    if (self->postUpdate.count(category) != 0) {
        self->postUpdate[category]();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

#pragma cplusplus on
typedef void (M722PtmfObj::*M722PTMFN1)(void *);
/* Per-frame: call the registered per-type handler on every type of the engine registry (m708DLL twin). */
extern "C" void EngineUpdateB(void)
{
    /* stack objects, highest slot first: for_each(types.begin(), types.end(), bind(&Registry::update, reg)) with
       every functor and iterator copy in memory */
    M784BOUND ret;
    M784BOUND bc;
    M784BOUND b;
    M784PTMF m3;
    M784PTMF m1;
    M784PTMF m2;
    REGNODE *i;
    REGNODE *bvar;
    REGNODE *volatile last2;
    REGNODE *last;
    M784REG *volatile t1;
    M784REG *volatile t2;
    M784PTMF *volatile pm3;
    M784BOUND *volatile pb1;
    M784BOUND *volatile pb2;
    REGNODE *volatile e1;
    REGNODE **volatile pl;
    REGNODE **volatile pbv;
    REGPAIR *volatile kp;
    M784REG *reg;
    M784BOUND *rb1;
    M784BOUND *rb3;
    REGNODE **rl1;
    REGNODE **rl2;
    REGNODE **pd;
    REGNODE **rv1;
    REGNODE **rv2;
    M784REG *rg2;
    M784REG *rg3;
    REGPAIR *kr;
    M784REG *rg1;
    void *o;
    REGNODE *e;
    REGNODE *b0;

    t1 = lbl_1_bss_78;
    t2 = t1;
    reg = t2;
    m1 = *(M784PTMF *)&lbl_1_data_1228;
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
        (((M722PtmfObj *)o)->*(*(M722PTMFN1 *)&bc.mfn))(kr);
        fn_1_19400(&i);
    }
    ret.mfn = bc.mfn;
    ret.obj = bc.obj;
}
#pragma cplusplus reset

#pragma dont_inline reset

#pragma cplusplus on
namespace std {
namespace __fn_1_1DBE8 {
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
extern "C" __iterator fn_1_1E59C(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1E330(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1E458(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1F114(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1F114(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1E59C(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1E330(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_78;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_78;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_1DBE8(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_1E458(&manager->preUpdate, category);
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


#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1DCF0 {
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
extern "C" __iterator fn_1_1E59C(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1E330(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1E458(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1F114(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1F114(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1E59C(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1E330(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_78;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_78;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_1DCF0(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_1E458(&manager->postUpdate, category);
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


#pragma dont_inline on
LNODE *fn_1_1DDF8(s32 key)
{
    M784REG *reg;
    REGPAIR *pp;
    REGNODE *e1;
    M784REG *tmp;
    M784REG *tmp2;
    REGNODE *e0;
    REGNODE *volatile it;
    REGNODE *found;
    REGNODE *volatile end;

    tmp = lbl_1_bss_78;
    tmp2 = tmp;
    reg = tmp2;
    fn_1_1E224((SPRNODE **)&found, (SPRCACHE *)&reg->types, &key);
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

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1DE84 {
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
extern "C" __iterator fn_1_1E224(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1E224(&entries, key); }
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
extern "C" GameObjectManager *lbl_1_bss_78;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_78;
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
extern "C" s32 fn_1_1DE84(s32 category)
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

void fn_1_1DF78(s32 key, M784INTVEC *out)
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
    M784REG *tmp3;
    LNODE *q2;
    REGPAIR *pp;
    s32 **pd;
    LNODE *hd2;
    M784REG *reg;
    M784REG *r23;
    REGNODE *e2;
    M784REG *tmp;
    M784REG *tmp2;
    REGNODE *e1;

    out->count = 0;
    keyc = key;
    tmp = lbl_1_bss_78;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_1E224((SPRNODE * *)(&found), (SPRCACHE *)(&reg->types), &keyc);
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

#pragma optimization_level reset
#pragma dont_inline off
SPRCACHE *fn_1_1E0A8(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1ECA8(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_1E124(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1E6A8(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_1E1A8(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1E6A8(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma optimization_level reset

#pragma cplusplus on
namespace std {
namespace __fn_1_1E224 {
extern "C" __iterator fn_1_1E224(__int_map *self, const s32 &key)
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

#pragma cplusplus on
namespace std {
namespace __fn_1_1E330 {
extern "C" __int_map::node *fn_1_1F410(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_1E330(__int_map *self, const s32 &key)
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
        return fn_1_1F410(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


u8 fn_1_1E458(REGMAP *m, s32 *key)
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
    fn_1_1F578(m, &pit->n);
    return 1;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_1E59C {
extern "C" __iterator fn_1_1E59C(__int_map *self, const s32 &key)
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

#pragma optimization_level reset
#pragma dont_inline on
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1E6A8 {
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
extern "C" void *fn_1_1EB10(Tree *self);
extern "C" void *fn_1_1EB08(Tree *self);
extern "C" void fn_1_1F890(void *allocator, Element *element);
extern "C" void fn_1_1F868(void *allocator, TreeNode *node, u32 count);
extern "C" void *fn_1_1F85C(Tree *self);
extern "C" void *fn_1_1F858(TreeNode **root);
extern "C" void fn_1_1E6A8(Tree *self, TreeNode *node);
inline void destroyElement(void *, Element *element) { element->~Element(); }
inline void deallocateNode(void *, TreeNode *node, u32) { STD_DELETE(node); }
inline void destroy3(Tree *self, TreeNode *node)
{
    if (node->left) {
        fn_1_1E6A8(self, node->left);
    }
    if (node->right) {
        fn_1_1E6A8(self, node->right);
    }
    fn_1_1F890(fn_1_1EB10(self), &node->value);
    fn_1_1F868(fn_1_1EB08(self), node, 1);
}
inline void destroy2(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy3(self, node->left);
    }
    if (node->right) {
        destroy3(self, node->right);
    }
    destroyElement(fn_1_1EB10(self), &node->value);
    deallocateNode(fn_1_1EB08(self), node, 1);
}
inline void destroy1(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy2(self, node->left);
    }
    if (node->right) {
        destroy2(self, node->right);
    }
    destroyElement(fn_1_1F85C(self), &node->value);
    deallocateNode(fn_1_1F858(&self->root), node, 1);
}
extern "C" void fn_1_1E6A8(Tree *self, TreeNode *node)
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

void *fn_1_1EB08(SPRCACHE *m)
{
    return &m->root;
}

void *fn_1_1EB10(void *a)
{
    return a;
}

#pragma optimization_level reset
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1EB14 {
extern "C" const bool lbl_1_data_1236;
extern "C" const bool lbl_1_data_1237;
extern "C" __int_map::node *fn_1_1F2A8(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1EB14(__int_map *self, const __int_pair &value)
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
        p = fn_1_1F2A8(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1236);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1237);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void fn_1_1EC68(REGMAP *m, u8 *cmp, u8 *cmp2)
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

#pragma optimization_level reset
#pragma dont_inline on
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1ECA8 {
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
extern "C" void *fn_1_1F110(Tree *self);
extern "C" void *fn_1_1F108(Tree *self);
extern "C" void fn_1_1F8BC(void *allocator, Element *element);
extern "C" void fn_1_1F894(void *allocator, TreeNode *node, u32 count);
extern "C" void *fn_1_1F864(Tree *self);
extern "C" void *fn_1_1F860(TreeNode **root);
extern "C" void fn_1_1ECA8(Tree *self, TreeNode *node);
inline void destroyElement(void *, Element *element) { element->~Element(); }
inline void deallocateNode(void *, TreeNode *node, u32) { STD_DELETE(node); }
inline void destroy3(Tree *self, TreeNode *node)
{
    if (node->left) {
        fn_1_1ECA8(self, node->left);
    }
    if (node->right) {
        fn_1_1ECA8(self, node->right);
    }
    fn_1_1F8BC(fn_1_1F110(self), &node->value);
    fn_1_1F894(fn_1_1F108(self), node, 1);
}
inline void destroy2(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy3(self, node->left);
    }
    if (node->right) {
        destroy3(self, node->right);
    }
    destroyElement(fn_1_1F110(self), &node->value);
    deallocateNode(fn_1_1F108(self), node, 1);
}
inline void destroy1(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy2(self, node->left);
    }
    if (node->right) {
        destroy2(self, node->right);
    }
    destroyElement(fn_1_1F864(self), &node->value);
    deallocateNode(fn_1_1F860(&self->root), node, 1);
}
extern "C" void fn_1_1ECA8(Tree *self, TreeNode *node)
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

void *fn_1_1F108(SPRCACHE *m)
{
    return &m->root;
}

void *fn_1_1F110(void *a)
{
    return a;
}

#pragma optimization_level reset
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1F114 {
extern "C" const bool lbl_1_data_1234;
extern "C" const bool lbl_1_data_1235;
extern "C" __int_map::node *fn_1_1F410(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1F114(__int_map *self, const __int_pair &value)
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
        p = fn_1_1F410(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1234);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1235);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset
void fn_1_1F268(REGMAP *m, u8 *a, u8 *b)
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

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1F2A8 {
extern "C" char lbl_1_data_1255[];
extern "C" void fn_1_4AD4(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_126F[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_1255> __map_lbl_1_data_1255;
extern "C" __map_lbl_1_data_1255::node *fn_1_1F2A8(__map_lbl_1_data_1255 *self, __map_lbl_1_data_1255::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_126F);
    }
    __map_lbl_1_data_1255::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_4AD4(added, self->root());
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

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1F410 {
extern "C" char lbl_1_data_1255[];
extern "C" void fn_1_4AD4(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_126F[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_1255> __map_lbl_1_data_1255;
extern "C" __map_lbl_1_data_1255::node *fn_1_1F410(__map_lbl_1_data_1255 *self, __map_lbl_1_data_1255::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_126F);
    }
    __map_lbl_1_data_1255::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_4AD4(added, self->root());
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

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1F578 {
extern "C" void fn_1_1B148(__node_base *removed, __node_base *root);
extern "C" void fn_1_1F578(__int_map *self, __iterator p)
{
    __int_map::node *victim = static_cast<__int_map::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__int_map::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_1B148(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

#pragma optimization_level reset
M784VIEW *fn_1_1F6B4(M784VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_78 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma optimization_level reset
typedef struct M722LNode_s M722LNODE;

struct M722LNode_s {
    /* 0x0 */ struct M722LNode_s *prev;
    /* 0x4 */ struct M722LNode_s *next;
};

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1F710 {
struct Node {
    Node *link0;
    Node *link4;
    bool empty() const
    {
        bool result = false;
        if (link0 == this && link0 == link4) {
            result = true;
        }
        return result;
    }
};
struct GameObject;
extern "C" void fn_1_226BC(Node *self);
extern "C" void fn_1_227B0(Node *self, Node *other);
extern "C" void fn_1_2272C(GameObject *self);
extern "C" void fn_1_22780(GameObject *self, Node *group);
extern "C" void fn_1_226C8(Node *self, s16 mode);
struct GameObject : Node {
    virtual ~GameObject();
};
struct GameObjectGroup : Node {
    GameObjectGroup() { Node *self = this; fn_1_226BC(self); }
    ~GameObjectGroup() { fn_1_226C8(this, 0); }
    Node *first_node() { return link0; }
    GameObject *front() { return static_cast<GameObject *>(first_node()); }
};
extern "C" void fn_1_1F710(GameObjectGroup *group, void (*callback)(GameObject *))
{
    if (!group->empty()) {
        GameObjectGroup pending;
        fn_1_227B0(group, &pending);
        while (!pending.empty()) {
            GameObject *object = pending.front();
            fn_1_2272C(object);
            fn_1_22780(object, group);
            callback(object);
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off

#pragma dont_inline off
void *fn_1_1F800(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_226C8(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma optimization_level reset
#pragma dont_inline on
void fn_1_1F858(void *a)
{
}

void fn_1_1F85C(void *a)
{
}

void fn_1_1F860(void *a)
{
}

void fn_1_1F864(void *a)
{
}

void fn_1_1F868(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_1F890(void *alloc, void *p)
{
}

void fn_1_1F894(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_1F8BC(void *alloc, void *p)
{
}

#pragma optimization_level reset
#pragma dont_inline reset
void *fn_1_1F8C0(M784HOOK *thisP)
{

    fn_1_2457C((M784MODELREC *)thisP, fn_1_1F988);
    thisP->vtbl = lbl_1_data_1290;
    fn_1_24E84((M784MODELREC *)thisP, thisP);
    return thisP;
}

void *fn_1_1F914(M784HOOK *thisP, s16 del)
{

    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_1290;
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_248FC((M784MODELREC *)thisP, -1);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_1F988 {
struct HookOwner {
    u32 word;
    virtual ~HookOwner();
    virtual void draw(f32 (*matrix)[4]);
};
struct HU3D_MODEL {
    u8 pad0[0x120];
    HookOwner *hookData;
};
extern "C" void fn_1_1F988(HU3D_MODEL *model, f32 (*matrix)[4])
{
    model->hookData->draw(matrix);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma optimization_level reset
#pragma dont_inline on
void fn_1_1F9CC(void *obj, void *img, u16 w, u16 h, GXTexFmt fmt, GXTexWrapMode ws, GXTexWrapMode wt, s32 mips, GXAnisotropy aniso)
{
    s32 mipmap = mips > 1;

    GXInitTexObj(obj, img, w, h, fmt, ws, wt, mipmap);
    if ((u8)mipmap) {
        f32 maxLod = (f32)(mips - 1);

        GXInitTexObjLOD(obj, GX_LIN_MIP_LIN, GX_LINEAR, 0.0f, maxLod, 0.0f, 0, (aniso == GX_ANISO_1) ? GX_FALSE : GX_TRUE, aniso);
    } else {
        GXInitTexObjLOD(obj, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    }
}

#pragma dofft_inline reset
#pragma dont_inline reset
void fn_1_1FB2C(GXTexObj *obj, GXTexMapID id)
{
    GXLoadTexObj(obj, id);
}

GXTexFmt fn_1_1FB5C(GXTexObj *obj)
{
    return GXGetTexObjFmt(obj);
}

void fn_1_1FB84(void)
{
}

#pragma mpwc_relax on
#pragma dont_inline off
#pragma cplusplus on
/* Display list cache constructor: `buffer(new u8[size]), next(buffer.get()), remain(size)`, then
   std::fill(next, next + size, 0) (the 0 is an int constant passed by reference). */
static inline void M722DLBufInit(u8 **buffer, u8 *p)
{
    *buffer = p;
}

static inline u8 *M722DLBufGet(u8 **buffer)
{
    return *buffer;
}

static inline void M722DLVecInit(M739SVEC *v)
{
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
}
static inline void M722DLVecCtor(M739SVEC *v)
{
    M739SVEC *self = v;

    M722DLVecInit(self);
}

template <class I, class T> static inline void M722Fill(I first, I last, const T &value)
{
    for (; first != last; ++first) {
        *first = value;
    }
}

extern "C" M739DLCACHE *fn_1_1FB88(M739DLCACHE *c, u32 size)
{
    M722DLBufInit(&c->buf, (u8 *)fn_1_1371C(size));
    M722DLVecCtor(&c->entries);
    c->cur = M722DLBufGet(&c->buf);
    c->left = size;
    M722Fill(c->cur, c->cur + size, lbl_1_data_12A0);
    return c;
}
#pragma cplusplus reset

#pragma optimization_level reset
#pragma mpwc_relax reset
void *fn_1_1FC2C(M784VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_206AC(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_1FC8C(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_206AC(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma mpwc_relax on
#pragma optimization_level reset
#pragma dont_inline on
M739DLCACHE *fn_1_1FCE4(M739DLCACHE *c, s16 del)
{
    if (c != 0) {
        if (&c->entries != 0 && &c->entries != 0) {
            fn_1_206AC((M722VEC *)&c->entries, 0);
        }
        if (c != 0) {
            OpDelete(c->buf);
        }
        if (del > 0) {
            OpDelete(c);
        }
    }
    return c;
}

/* DisplayListCache::begin / end (the MP6 framework gxdl.cpp code): a draw caller replays a cached key and gets
   false, or gets true to record new commands and then call end(). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1FD64 {
typedef pair<u8 *, u32> DisplayList;
typedef pair<u32, DisplayList> DisplayListEntry;
extern "C" char lbl_1_data_12A8[];
typedef __vector<DisplayListEntry, lbl_1_data_12A8> DisplayListVector;
struct DisplayListCache {
    /* 0x00 */ u8 *buffer; /* command bytes */
    /* 0x04 */ DisplayListVector lists; /* cached keys in recording order, the newest list last */
    /* 0x10 */ u8 *next; /* start of the unused part of the buffer */
    /* 0x14 */ u32 remain; /* free bytes */
};
extern "C" void fn_1_1FE5C(const DisplayList &list); /* callDisplayList */
extern "C" void fn_1_1FF60(DisplayListVector *self, DisplayListEntry *position, u32 count, const DisplayListEntry &value);
inline void push_back(DisplayListVector &v, const DisplayListEntry &value) { fn_1_1FF60(&v, v.end(), 1, value); }
inline DisplayListEntry &back(DisplayListVector &v) { return *(&v.storage_ref()[v.size_] - 1); }
extern "C" bool fn_1_1FD64(DisplayListCache *self, u32 key)
{
    DisplayListEntry *entry = self->lists.begin();
    DisplayListEntry *limit = self->lists.end();
    for (; entry != limit; ++entry) {
        if (entry->first == key) {
            fn_1_1FE5C(entry->second);
            return false;
        }
    }
    push_back(self->lists, DisplayListEntry(key, DisplayList(self->next, lbl_1_data_12A4)));
    DCInvalidateRange(self->next, self->remain);
    GXBeginDisplayList(self->next, self->remain);
    GXResetWriteGatherPipe();
    return true;
}
}
}
#pragma cplusplus reset
/* begin() (it builds class temporaries) is only generated at the next declaration: before callDisplayList exists. */
void fn_1_1FE90(M739DLCACHE *c);
#pragma cplusplus on
namespace std {
namespace __fn_1_1FD64 {
/* Submits a recorded command range to GX without recording it again. */
extern "C" void fn_1_1FE5C(const DisplayList &list)
{
    GXCallDisplayList(list.first, list.second);
}

/* After begin() returns true and the caller emits commands: finishes, stores and submits that list. */
extern "C" void fn_1_1FE90(DisplayListCache *self)
{
    u32 size_of_used = GXEndDisplayList();
    DisplayList &list = back(self->lists).second;
    list.second = size_of_used;
    self->next += size_of_used;
    self->remain -= size_of_used;
    fn_1_1FE5C(list);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


void **fn_1_1FF0C(void **p, s16 del)
{
    if (p != 0) {
        OpDelete(*p);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* vector<DisplayListEntry>::insert(position, count, value) (MSL, out of line). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
/* pair<key, pair<list, size>>: one cached display list */
typedef pair<u32, pair<u8 *, u32> > __dl_entry;
extern "C" char lbl_1_data_12A8[];
extern "C" char lbl_1_data_12C5[];
/* this vector's clear() is the out-of-line fn_1_20738 */
extern "C" void fn_1_20738(__vector<__dl_entry, lbl_1_data_12C5> *self);
template <> inline void __vector<__dl_entry, lbl_1_data_12C5>::clear() { fn_1_20738(this); }
namespace __fn_1_1FF60 {
extern "C" void fn_1_1FF60(__vector<__dl_entry, lbl_1_data_12C5> *self, __dl_entry *position, u32 count, const __dl_entry &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_12A8);
        }
        if (self->size_ + count <= self->capacity()) {
            __dl_entry *last = self->end();
            u32 tail = last - position;
            const __dl_entry *source = &value;
            if (count > tail) {
                __dl_entry *out = last;
                while (count > tail) {
                    self->allocator_ref().construct(out, value);
                    ++out;
                    --count;
                    ++self->size_;
                }
                __dl_entry *in = position;
                while (in < last) {
                    self->allocator_ref().construct(out, *in);
                    ++in;
                    ++out;
                    ++self->size_;
                }
            } else {
                __dl_entry *in = last - count;
                __dl_entry *out = last;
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
            __vector<__dl_entry, lbl_1_data_12C5> temporary(self->allocator_ref());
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
            __dl_entry *out = temporary.storage_ref();
            __dl_entry *in = self->begin();
            __dl_entry *last = self->end();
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
#pragma dont_inline reset

#pragma dont_inline on
M739VECV *fn_1_206AC(M739VECV *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_20738(v);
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

#pragma cplusplus on
namespace std {
namespace __fn_1_20738 {
extern "C" void fn_1_20738(__vector<__vec3> *self)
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

#pragma optimization_level reset
#pragma mpwc_relax reset
#pragma dont_inline reset
void fn_1_20794(void)
{
    void *obj = OpNew(0x10);

    if (obj != 0) {
        obj = fn_1_20EF0(obj);
    }
}

void fn_1_20814(s32 slot, s32 cam, s32 a, s32 b)
{
    s32 *rec;
    void *holder;
    void *t1;
    void *t2;

    Hu3DCameraLayerHookSet((s16)(1 << slot), (s16)cam, fn_1_20AFC);
    rec = OpNew(8);
    rec[0] = a;
    rec[1] = b;
    t1 = lbl_1_bss_70;
    t2 = t1;
    holder = t2;
    fn_1_208B0(holder, slot, cam, rec);
}

#pragma optimization_level reset
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_20A6C {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
extern "C" __list_iterator fn_1_210FC(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
struct __pointer_list {
    struct node : __link {
        void *value;
    };
    u32 count;
    __link anchor;
    __link &tail() { return anchor; }
    u32 &sz() { return count; }
    void destroy(void **element)
    {
        typedef void *T;
        element->~T();
    }
    __link *begin() { return tail().next; }
    __link *end() { return &tail(); }
    void clear() { fn_1_210FC(this, tail().next, end()); }
};
extern "C" __list_iterator fn_1_210FC(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
extern "C" __pointer_list *fn_1_20A6C(__pointer_list *self, s16 mode)
{
    if (self) {
        if (self) {
            self->clear();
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

#pragma optimization_level reset
#pragma dont_inline reset
u8 *fn_1_20EF0(u8 *thisP)
{
    u8 flags[2];
    u8 *p;

    lbl_1_bss_70 = (GAMESHELL *)thisP;
    p = thisP;
    fn_1_21C50(p, &flags[0], &flags[1]);
    return thisP;
}

#pragma optimization_level reset
#pragma dont_inline off
SPRCACHE *fn_1_20F44(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_21690(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_20FC8(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        fn_1_20C6C(m);
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_21690(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_70 = NULL;
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline reset
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_21074 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
extern "C" __list_iterator fn_1_210FC(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
struct __pointer_list {
    struct node : __link {
        void *value;
    };
    u32 count;
    __link anchor;
    __link &tail() { return anchor; }
    u32 &sz() { return count; }
    void destroy(void **element)
    {
        typedef void *T;
        element->~T();
    }
    __link *begin() { return tail().next; }
    __link *end() { return &tail(); }
    void clear() { fn_1_210FC(this, tail().next, end()); }
};
extern "C" __list_iterator fn_1_210FC(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
extern "C" __pointer_list *fn_1_21074(__pointer_list *self, s16 mode)
{
    if (self) {
        fn_1_210FC(self, self->tail().next, self->end());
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

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_210FC {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
struct __pointer_list {
    struct node : __link {
        void *value;
    };
    u32 count;
    __link anchor;
    __link &tail() { return anchor; }
    u32 &sz() { return count; }
    void destroy(void **element)
    {
        typedef void *T;
        element->~T();
    }
    __list_iterator begin() { return tail().next; }
    __list_iterator end() { return &tail(); }
};
inline void *&__value_of(const __list_iterator &p) { return static_cast<__pointer_list::node *>(p.position)->value; }
inline void **__value_at(const __list_iterator &p) { return &static_cast<__pointer_list::node *>(p.position)->value; }
extern "C" __list_iterator fn_1_210FC(__pointer_list *self, __list_iterator first, __list_iterator last)
{
    if (first.position == last.position) {
        return last;
    }
    __link *front;
    __link *back = last.position->prev;
    front = first.position;
    front->prev->next = back->next;
    back->next->prev = front->prev;
    while (first.position != last.position) {
        self->destroy(&__value_of(first));
        __link *old = first.position;
        first.position = first.position->next;
        STD_DELETE(old);
        --self->sz();
    }
    return last;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

#pragma dont_inline on
/* std::list<void *>::insert(where, element) (MSL, out of line; the m735 fn_1_ECEC text): allocates a node,
   copies element into it, links it before where, count++ and returns the node as the iterator. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_211D8 {
template <class T, T Value> struct number {
    operator T() const { return Value; }
};
template <class First, class Second> class __ref_pair {
public:
    First &first_;
    Second second_;
    __ref_pair(First &a, const Second &b) : first_(a), second_(b) {}
    First &first() { return first_; }
    Second &second() { return second_; }
    const Second &second() const { return second_; }
};
template <class First, class Second> class __empty_pair : private First {
public:
    Second second_;
    __empty_pair() {}
    __empty_pair(const First &a, const Second &b) : First(a), second_(b) {}
    First &first() { return *this; }
    const First &first() const { return *this; }
    Second &second() { return second_; }
    const Second &second() const { return second_; }
};
template <class T, class Allocator, class Count> class alloc_ptr {
public:
    __ref_pair<Allocator, __empty_pair<Count, T *> > allocation_state;
    alloc_ptr(T *pointer, Allocator &a, Count count) : allocation_state(a, __empty_pair<Count, T *>(count, pointer)) {}
    ~alloc_ptr()
    {
        if (get() != 0) {
            allocation_state.first().deallocate(get(), capacity());
        }
    }
    u32 capacity() const { return count(); }
    const Count &count() const { return allocation_state.second().first(); }
    T *get() const { return allocation_state.second().second(); }
    T *operator->() const { return get(); }
    T *release()
    {
        T *result = get();
        allocation_state.second().second() = 0;
        return result;
    }
};
struct node_base {
    node_base *previous;
    node_base *next;
};
template <class T> struct node : node_base {
    T value;
};
struct iterator {
    node_base *position;
    iterator(node_base *p = 0) : position(p) {}
    iterator(const iterator &other) : position(other.position) {}
};
typedef number<u32, 1> one;
extern "C" one lbl_1_bss_140;
template <class T, char *Text> class __list {
public:
    __empty_pair<allocator<T, Text>, u32> allocation_count_;
    __empty_pair<allocator<node<T>, Text>, node_base> storage_;
    static void insert_nodes(node_base *following, node_base *head, node_base *tail)
    {
        following->previous->next = head;
        head->previous = following->previous;
        following->previous = tail;
        tail->next = following;
    }
    u32 &count() { return allocation_count_.second(); }
    const u32 &count() const { return allocation_count_.second(); }
    bool empty() const { return count() == 0; }
    node_base *end_node() { return &storage_.second(); }
    iterator begin() { return iterator(end_node()->next); }
    iterator end() { return iterator(end_node()); }
    allocator<T, Text> &allocator_ref() { return allocation_count_.first(); }
    static void unlink_nodes(node_base *first, node_base *last)
    {
        first->previous->next = last->next;
        last->next->previous = first->previous;
    }
    static void destroy_value(T *value) {}
    iterator erase(iterator first, iterator last)
    {
        if (first.position == last.position) {
            return last;
        }
        unlink_nodes(first.position, last.position->previous);
        while (first.position != last.position) {
            destroy_value(&static_cast<node<T> *>(first.position)->value);
            node<T> *victim = static_cast<node<T> *>(first.position);
            first.position = first.position->next;
            node_alloc().deallocate(victim, 1);
            --count();
        }
        return last;
    }
    allocator<node<T>, Text> &node_alloc() { return storage_.first(); }
};
extern "C" char lbl_1_data_12E4[];
typedef __list<void *, lbl_1_data_12E4> __pointer_list;
extern "C" iterator fn_1_211D8(__pointer_list *self, iterator where, void *const &element)
{
    alloc_ptr<node<void *>, allocator<node<void *>, lbl_1_data_12E4>, one> added(self->node_alloc().allocate(1),
                                                                                 self->node_alloc(), one(lbl_1_bss_140));
    allocator<void *, lbl_1_data_12E4>().construct(&added->value, element);
    node<void *> *new_node = added.release();
    __pointer_list::insert_nodes(where.position, new_node, new_node);
    ++self->count();
    return iterator(new_node);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline reset
void fn_1_2134C(u8 *thisP)
{
    u8 *node;
    u8 *n2;

    *(s32 *)thisP = 0;
    node = thisP + 4;
    n2 = node;
    *(u8 **)(n2 + 4) = n2;
    *(u8 **)n2 = n2;
}

#pragma dont_inline off
SPRCACHE *fn_1_21380(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_21C90(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_213FC(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_21690(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_21478 {
extern "C" __iterator fn_1_21478(__int_map *self, const s32 &key)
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

#pragma cplusplus on
namespace std {
namespace __fn_1_21584 {
extern "C" __iterator fn_1_21584(__int_map *self, const s32 &key)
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
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_21690 {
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
extern "C" void *fn_1_21AF8(Tree *self);
extern "C" void *fn_1_21AF0(Tree *self);
extern "C" void fn_1_2268C(void *allocator, Element *element);
extern "C" void fn_1_22664(void *allocator, TreeNode *node, u32 count);
extern "C" void *fn_1_22658(Tree *self);
extern "C" void *fn_1_22654(TreeNode **root);
extern "C" void fn_1_21690(Tree *self, TreeNode *node);
inline void destroyElement(void *, Element *element) { element->~Element(); }
inline void deallocateNode(void *, TreeNode *node, u32) { STD_DELETE(node); }
inline void destroy3(Tree *self, TreeNode *node)
{
    if (node->left) {
        fn_1_21690(self, node->left);
    }
    if (node->right) {
        fn_1_21690(self, node->right);
    }
    fn_1_2268C(fn_1_21AF8(self), &node->value);
    fn_1_22664(fn_1_21AF0(self), node, 1);
}
inline void destroy2(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy3(self, node->left);
    }
    if (node->right) {
        destroy3(self, node->right);
    }
    destroyElement(fn_1_21AF8(self), &node->value);
    deallocateNode(fn_1_21AF0(self), node, 1);
}
inline void destroy1(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy2(self, node->left);
    }
    if (node->right) {
        destroy2(self, node->right);
    }
    destroyElement(fn_1_22658(self), &node->value);
    deallocateNode(fn_1_22654(&self->root), node, 1);
}
extern "C" void fn_1_21690(Tree *self, TreeNode *node)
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

void *fn_1_21AF0(SPRCACHE *m)
{
    return &m->root;
}

void *fn_1_21AF8(void *a)
{
    return a;
}

#pragma optimization_level reset
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_21AFC {
extern "C" const bool lbl_1_data_12E2;
extern "C" const bool lbl_1_data_12E3;
extern "C" __int_map::node *fn_1_22290(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_21AFC(__int_map *self, const __int_pair &value)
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
        p = fn_1_22290(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_12E2);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_12E3);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


#pragma dont_inline on
void fn_1_21C50(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

#pragma optimization_level reset
#pragma dont_inline off

void fn_1_226B8(void *alloc, void *p);
void fn_1_22690(void *alloc, void *p, s32 n);
void fn_1_22660(void *a);
void fn_1_2265C(void *a);
#pragma cplusplus on
namespace std {
namespace __fn_1_21C90 {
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
extern "C" void *fn_1_220F8(Tree *self);
extern "C" void *fn_1_220F0(Tree *self);
extern "C" void fn_1_226B8(void *allocator, Element *element);
extern "C" void fn_1_22690(void *allocator, TreeNode *node, u32 count);
extern "C" void *fn_1_22660(Tree *self);
extern "C" void *fn_1_2265C(TreeNode **root);
extern "C" void fn_1_21C90(Tree *self, TreeNode *node);
inline void destroyElement(void *, Element *element) { element->~Element(); }
inline void deallocateNode(void *, TreeNode *node, u32) { STD_DELETE(node); }
inline void destroy3(Tree *self, TreeNode *node)
{
    if (node->left) {
        fn_1_21C90(self, node->left);
    }
    if (node->right) {
        fn_1_21C90(self, node->right);
    }
    fn_1_226B8(fn_1_220F8(self), &node->value);
    fn_1_22690(fn_1_220F0(self), node, 1);
}
inline void destroy2(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy3(self, node->left);
    }
    if (node->right) {
        destroy3(self, node->right);
    }
    destroyElement(fn_1_220F8(self), &node->value);
    deallocateNode(fn_1_220F0(self), node, 1);
}
inline void destroy1(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy2(self, node->left);
    }
    if (node->right) {
        destroy2(self, node->right);
    }
    destroyElement(fn_1_22660(self), &node->value);
    deallocateNode(fn_1_2265C(&self->root), node, 1);
}
extern "C" void fn_1_21C90(Tree *self, TreeNode *node)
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

void *fn_1_220F0(SPRCACHE *m)
{
    return &m->root;
}

void *fn_1_220F8(void *a)
{
    return a;
}

#pragma optimization_level reset
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_220FC {
extern "C" const bool lbl_1_data_12E0;
extern "C" const bool lbl_1_data_12E1;
extern "C" __int_map::node *fn_1_223F8(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_220FC(__int_map *self, const __int_pair &value)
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
        p = fn_1_223F8(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_12E0);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_12E1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


#pragma optimization_level reset
#pragma dont_inline on
void fn_1_22250(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_22290 {
extern "C" char lbl_1_data_12E4[];
extern "C" void fn_1_4AD4(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_12FE[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_12E4> __map_lbl_1_data_12E4;
extern "C" __map_lbl_1_data_12E4::node *fn_1_22290(__map_lbl_1_data_12E4 *self, __map_lbl_1_data_12E4::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_12FE);
    }
    __map_lbl_1_data_12E4::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_4AD4(added, self->root());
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

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_223F8 {
extern "C" char lbl_1_data_12E4[];
extern "C" void fn_1_4AD4(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_12FE[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_12E4> __map_lbl_1_data_12E4;
extern "C" __map_lbl_1_data_12E4::node *fn_1_223F8(__map_lbl_1_data_12E4 *self, __map_lbl_1_data_12E4::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_12FE);
    }
    __map_lbl_1_data_12E4::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_4AD4(added, self->root());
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
M784VIEW *fn_1_22560(M784VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_70 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M735BUFOWNER *fn_1_225BC(M735BUFOWNER *thisP, s16 del)
{
    void *v2;
    void **a2;
    void **b2;
    void **a1;
    void **a3;
    void **a4;
    void *c;
    void **b00;
    void **volatile b0;
    void **b1;
    void **b3;
    void *v;
    void **b4;
    if (thisP != 0) {
        a1 = &thisP->buf;
        a2 = a1;
        a3 = a2;
        a4 = a3;
        c = *a4;

        if (c != 0) {
            b00 = &thisP->buf;
            b0 = b00; /* MATCH HACK */
            b1 = &thisP->buf;
            b2 = b1;
            b3 = b2;
            b4 = b3;
            v = *b4;
            v2 = v;

            OpDelete(v2);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
void fn_1_22654(void *a)
{
}

void fn_1_22658(void *a)
{
}

void fn_1_2265C(void *a)
{
}

void fn_1_22660(void *a)
{
}

void fn_1_22664(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_2268C(void *alloc, void *p)
{
}

void fn_1_22690(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_226B8(void *alloc, void *p)
{
}

#pragma optimization_level reset
#pragma dont_inline reset
void fn_1_226BC(LNODE *n)
{

    n->next = n;
    n->prev = n;
}

void *fn_1_226C8(LNODE *n, s16 del)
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

void fn_1_2272C(LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}

void fn_1_22750(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}

void fn_1_22780(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}

void fn_1_227B0(LNODE *thisP, LNODE *other)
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

void fn_1_22838(LNODE *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->prev->next = NULL;
        n = fn_1_228F0(cmp, (LSN *)thisP->next);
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

LSN *fn_1_228F0(LSNCMP cmp, LSN *head)
{
    LSN *first;
    LSN *second;

    if (head == 0) {
        return 0;
    }
    if (((LSN *)head)->next == 0) { // the original downcasts the link base here
        return head;
    }
    first = head;
    second = fn_1_22F98(first);
    first = fn_1_228F0(cmp, first);
    second = fn_1_228F0(cmp, second);
    return fn_1_22FEC(cmp, first, second);
}

#pragma dont_inline on
LSN *fn_1_22F98(LSN *a)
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

LSN *fn_1_22FEC(LSNCMP cmp, LSN *a, LSN *b)
{
    struct {
        LSN *next;
        LSN *prev;
    } head; /* sentinel node */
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

#pragma optimization_level reset
#pragma dont_inline reset
GAMESHELL *GameShell_ctor(GAMESHELL *thisP)
{
    s32 i;

    lbl_1_bss_C = thisP;
    thisP->vtbl = &lbl_1_data_1320;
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
        thisP->vtbl = &lbl_1_data_1320;
        if (MgDataTbl[GwSystem.mgNo].type != MG_TYPE_BATTLE) {
            GAMESHELL *a = lbl_1_bss_C;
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
            lbl_1_bss_C = NULL;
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
    virtual ~GameShellV() = 0;
    virtual void setup(OMOBJMAN *objman) = 0;
    virtual void update() = 0;
    virtual void onExit() = 0;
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
    lbl_1_bss_155 = 1;
}

void GameShell_ObjFunc(OMOBJ *obj)
{
    if (omSysExitReq != 0 && !WipeCheckEnd()) {
        WipeFadeOut();
        if (lbl_1_bss_155 == 0) {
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
    (void)done; // MATCH HACK
}

extern "C" void GameShell_ExitObjFunc(OMOBJ *obj)
{
    GAMESHELL *shell = ShellGet();

    if (WipeCheckEnd()) {
        GameShell_IsFinal(shell);
        return;
    }
    ((GameShellV *)shell)->onExit();
    delete (GameShellV *)shell;
    CharModelKill(-1);
    omOvlReturnEx((lbl_1_bss_154 == 0) ? 1 : shell->retHis, 1);
}
#pragma cplusplus reset

void GameShell_WinnerAdd(s32 player)
{
    GAMESHELL *shell;
    GAMESHELL *tmp;
    GAMESHELL *tmp2;
    s32 *winner;
    s32 i;

    tmp = lbl_1_bss_C;
    tmp2 = tmp;
    shell = tmp2;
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
    GAMESHELL *a;
    GAMESHELL *b;
    s32 *winner;
    s32 i;

    a = lbl_1_bss_C;
    b = a;
    shell = b;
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
    GAMESHELL *a = lbl_1_bss_C;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 0);
}

void GameShell_MesFinish(void)
{
    GAMESHELL *a = lbl_1_bss_C;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 1);
}

#pragma cplusplus on
extern "C" s32 GameShell_MesDone(void)
{
    GAMESHELL *tmp = lbl_1_bss_C;
    GAMESHELL *tmp2 = tmp;
    GAMESHELL *shell = tmp2;
    s32 done = 0;

    if (!GMesStatGet(-1)) {
        bool idle = shell->mode <= 0;

        if (idle) {
            done = 1;
        }
    }
    return done;
}
#pragma cplusplus reset

void GameShell_ShowResult(void)
{
    s32 tmp;
    GAMESHELL *s = lbl_1_bss_C;
    GAMESHELL *s2 = s;
    GAMESHELL *shell = s2;
    s32 *winner;
    s32 chr[8];
    s32 n, i, j, k, m;

    shell->mode = lbl_1_bss_14C;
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

void GameShell_ShowRecord(s32 record)
{
    if (!_CheckFlag(GAME_FLAG_BATTLE_MG)) {
        GAMESHELL *a = lbl_1_bss_C;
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
    lbl_1_bss_154 = 1;
    omSysExitReq = 1;
}

void fn_1_23A30(void)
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

M784VIEW *fn_1_23AF4(M784VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_C = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_23B50(void)
{
    lbl_1_bss_148 = SecToFrames(2);
    lbl_1_bss_14C = (s32)SecToFramesF(3.5);
    lbl_1_bss_150 = (s32)SecToFramesF(3.5);
}

void fn_1_23BD0(void)
{
}

#pragma mpwc_relax on
#pragma dont_inline off
extern f64 lbl_1_rodata_B60;
extern f64 lbl_1_rodata_B68;
static f32 M781_FixToAng(s32 w)
{
    return lbl_1_rodata_B68 * w;
}
static s32 M781_FixDiff(s32 a, s32 b)
{
    return ((a - b - 0x8000) & 0xFFFF) - 0x8000;
}
static s32 M781_AngToFix(f64 a)
{
    return (s32)(lbl_1_rodata_B60 * a);
}
f32 fn_1_23BD4(f32 a, f32 b)
{
    s32 ia = M781_AngToFix(a);
    s32 ib = M781_AngToFix(b);
    s32 d = M781_FixDiff(ia, ib);

    return M781_FixToAng(d);
}

f32 fn_1_23C8C(f32 target, f32 cur, f32 maxStep)
{
    f32 d = fn_1_23BD4(target, cur);
    f32 r;

    if (d < -maxStep) {
        r = -maxStep;
    } else if (d > maxStep) {
        r = maxStep;
    } else {
        r = d;
    }
    return r;
}

void fn_1_23DF0(Vec *out, f32 *q, s32 axis)
{
    f64 x = q[0];
    f64 y = q[1];
    f64 z = q[2];
    f64 w = q[3];
    f64 a;
    f64 b;
    f64 c;
    u32 neg = (u32)axis >> 31;
    s32 ax;

    if ((u8)neg != 0) { // MATCH HACK
        ax = -axis;
    } else {
        ax = axis;
    }
    switch (ax) {
    case 0x58:
    case 0x78:
        a = w * w + x * x - y * y - z * z;
        b = 2.0 * (x * y + w * z);
        c = 2.0 * (x * z - w * y);
        break;
    case 0x59:
    case 0x79:
        a = 2.0 * (x * y - w * z);
        b = y * y + (w * w - x * x) - z * z;
        c = 2.0 * (y * z + w * x);
        break;
    case 0x5A:
    case 0x7A:
        a = 2.0 * (x * z + w * y);
        b = 2.0 * (y * z - w * x);
        c = z * z + (w * w - x * x - y * y);
        break;
    default:
        return;
    }
    if ((u8)neg != 0) { // MATCH HACK
        a = -a;
        b = -b;
        c = -c;
    }
    out->x = a;
    out->y = b;
    out->z = c;
}

void fn_1_24024(Quaternion *out, Vec *from, Vec *to)
{
    Vec na;
    Vec nb;
    Vec cross;
    f32 d1;
    f32 d2;
    f64 s;

    PSVECNormalize(from, &na);
    PSVECNormalize(to, &nb);
    d1 = PSVECDotProduct(&na, &nb);
    d2 = d1;
    s = sqrt(2.0 + 2.0 * d2);
    out->w = s / 2.0;
    s = 1.0 / s;
    PSVECCrossProduct(&na, &nb, &cross);
    out->x = cross.x * s;
    out->y = cross.y * s;
    out->z = cross.z * s;
}

#pragma optimization_level reset
#pragma mpwc_relax reset
#pragma dont_inline reset
void fn_1_24380(M784MODELREC *thisP)
{
    if (lbl_1_bss_158 != 0) {
        fn_1_24944(thisP, 0x4000);
    }
    if (lbl_1_bss_159 != 0) {
        fn_1_24944(thisP, 0x40000040);
        fn_1_24944(thisP, 0x40000001);
    }
}

M784MODELREC *fn_1_243FC(M784MODELREC *thisP, void *data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->model = id;
    fn_1_24380(thisP);
    return thisP;
}

#pragma mpwc_relax on
#pragma optimization_level reset
#pragma dont_inline on
M739MODEL *fn_1_24498(M739MODEL *m, s32 arg)
{
    m->id = -1;
    fn_1_244DC(m, arg);
    return m;
}

#pragma dont_inline off
void fn_1_244DC(M739MODEL *m, s32 dataNum)
{
    fn_1_248FC(m, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_24380((M784MODELREC *)m);
}

#pragma optimization_level reset
#pragma mpwc_relax reset
#pragma dont_inline reset
#pragma dont_inline off
#pragma dont_inline on
void *fn_1_2457C(M784MODELREC *thisP, void *fn)
{
    s16 id = Hu3DHookFuncCreate(fn);

    thisP->model = id;
    if (lbl_1_bss_158 != 0) {
        fn_1_24944(thisP, 0x4000);
    }
    if (lbl_1_bss_159 != 0) {
        fn_1_24944(thisP, 0x40000040);
        fn_1_24944(thisP, 0x40000001);
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline reset

s32 fn_1_24618(s32 n)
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

typedef struct M722ModelRec_s {
    /* 0x00 */ s16 model;
} M722MODELREC;
M784MODELREC *fn_1_24684(M784MODELREC *thisP, s32 charNo, s32 kind)
{
    s32 flags = 0;
    s16 id;
    s32 f;

    switch (kind) {
        case 0:
            flags = 1;
            break;
        case 1:
            flags = 2;
            break;
        case 2:
            flags = 4;
            break;
        case 3:
            flags = 8;
            break;
        case 4:
            flags = 0x10;
            break;
    }
    f = flags;
    id = CharModelCreate(charNo, f);
    *(s16 *)thisP = id;
    if (lbl_1_bss_158 != 0) {
        fn_1_24944((M784MODELREC *)((M722MODELREC *)thisP), 0x4000);
    }
    if (lbl_1_bss_159 != 0) {
        fn_1_24944((M784MODELREC *)((M722MODELREC *)thisP), 0x40000040);
        fn_1_24944((M784MODELREC *)((M722MODELREC *)thisP), 0x40000001);
    }
    return thisP;
}

#pragma dont_inline off

#pragma dont_inline on
M784MODELREC *fn_1_24798(M784MODELREC *thisP, M784MODELREC *volatile src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    if (lbl_1_bss_158 != 0) {
        fn_1_24944(thisP, 0x4000);
    }
    if (lbl_1_bss_159 != 0) {
        fn_1_24944(thisP, 0x40000040);
        fn_1_24944(thisP, 0x40000001);
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline reset

#pragma dont_inline off

#pragma dont_inline on
M784MODELREC *fn_1_24848(M784MODELREC *thisP, M784MODELREC *src)
{
    s16 link;
    s16 id = (s16)src->model;
    link = Hu3DModelLink(id);

    thisP->model = link;
    if (lbl_1_bss_158 != 0) {
        fn_1_24944(thisP, 0x4000);
    }
    if (lbl_1_bss_159 != 0) {
        fn_1_24944(thisP, 0x40000040);
        fn_1_24944(thisP, 0x40000001);
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline reset

s16 fn_1_248FC(M784MODELREC *thisP, s16 id)
{
    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    return thisP->model = id;
}

void fn_1_24944(M784MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrSet(thisP->model, attr);
}

#pragma mpwc_relax on
#pragma optimization_level reset
#pragma dont_inline on
void fn_1_2497C(M739MODEL *m, u32 attr)
{
    Hu3DModelAttrReset(m->id, attr);
}

#pragma optimization_level reset
#pragma mpwc_relax reset
#pragma dont_inline reset
u32 fn_1_249B4(M784MODELREC *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->model);
}

void fn_1_249E8(M784MODELREC *thisP, f32 *src)
{
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}

#pragma mpwc_relax on
#pragma optimization_level reset
#pragma dont_inline on
void fn_1_24A64(M739MODEL *m, Vec *v)
{
    Hu3DModelPosSet(m->id, v->x, v->y, v->z);
}

#pragma optimization_level reset
#pragma mpwc_relax reset
#pragma dont_inline reset
Vec *fn_1_24AAC(M784MODELREC *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}

void fn_1_24AF4(M784MODELREC *thisP, Vec *v)
{

    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}

Vec *fn_1_24B3C(M784MODELREC *thisP, Vec *v)
{
    Hu3DModelRotGet((s16)thisP->model, v);
    return v;
}

#pragma mpwc_relax on
#pragma optimization_level reset
#pragma dont_inline on
void fn_1_24B84(M739MODEL *m, f32 y)
{
    Hu3DModelRotSet(m->id, 0.0f, y, 0.0f);
}

#pragma optimization_level reset
#pragma mpwc_relax reset
#pragma dont_inline reset
f32 fn_1_24BD4(M784MODELREC *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}

void fn_1_24C10(M784MODELREC *thisP, Vec *v)
{

    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
}

void fn_1_24C58(M784MODELREC *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->model, s, s, s);
}

void fn_1_24CA0(M784MODELREC *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->model, lvl);
}

void fn_1_24CD8(M784MODELREC *thisP, s16 layer)
{

    Hu3DModelLayerSet(thisP->model, layer);
}

void fn_1_24D10(M784MODELREC *thisP, u16 bit)
{

    Hu3DModelCameraSet(thisP->model, bit);
}

u8 fn_1_24D48(M784MODELREC *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}

void fn_1_24D94(M784MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)thisP->model, objName);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}

void fn_1_24DFC(M784MODELREC *thisP, u8 dynamicF)
{
    Hu3DModelLightInfoSet(thisP->model, (u8)!dynamicF);
}

void fn_1_24E40(M784MODELREC *thisP, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[thisP->model];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}

void fn_1_24E84(M784MODELREC *thisP, void *p)
{

    Hu3DData[thisP->model].hookData = p;
}

Mtx *fn_1_24EA4(M784MODELREC *thisP)
{
    return &Hu3DData[thisP->model].mtx;
}

#pragma mpwc_relax on
#pragma optimization_level reset
#pragma dont_inline on
void fn_1_24EC4(M739MODEL *m, Mtx mtx)
{
    Mtx *q;
    Mtx *p = &Hu3DData[m->id].mtx;

    q = p;
    PSMTXCopy(mtx, *q);
}

#pragma optimization_level reset
#pragma mpwc_relax reset
#pragma dont_inline reset
void fn_1_24F2C(M784MODELREC *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}

M784NODE *fn_1_24F70(M784MODELREC *thisP, const char *name)
{
    M784NODE *obj = (M784NODE *)Hu3DModelObjPtrGet((s16)thisP->model, (char *)name);

    return obj;
}

void fn_1_24FBC(M784MODELREC *thisP, M784VEC *out)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum;) {
            void **pd = (void **)&out->data;
            void **endp = (void **)*pd + out->count;

            VecInsert((M781INTVEC *)((M722INTVEC *)out), (s32 *)endp, 1, (s32 *)((void **)obj));
            i++;
            obj += 1;
        }
    }
}

void fn_1_25068(M784MODELREC *thisP, M784VEC *out, char *name)
{
    M784VEC tmp;
    M784VEC *a = &tmp;
    M784VEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_15660(b, 1, (s32 *)&name);
    fn_1_25220(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        OpDelete(d);
    }
}

#pragma optimization_level reset
M784INTVEC *fn_1_25100(M784INTVEC *thisP, s16 del)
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

M784INTVEC *fn_1_25194(M784INTVEC *thisP, s16 del)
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

#pragma optimization_level reset
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_25220 {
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
extern "C" u32 *fn_1_25FA8(WordList *self, u32 *position);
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
        return reinterpret_cast<iterator>(fn_1_25FA8(&words, reinterpret_cast<u32 *>(position)));
    }
};
extern "C" void fn_1_25220(s16 *model, NameList *found, NameList *names)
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

#pragma dont_inline reset

void fn_1_2539C(M784MODELREC *thisP)
{

    Hu3DModelShadowSet(thisP->model);
}

void fn_1_253CC(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}

void fn_1_25430(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}

void fn_1_25494(M784MODELREC *thisP)
{
    Hu3DModelShadowReset(thisP->model);
}

void fn_1_254C4(M784MODELREC *thisP)
{

    Hu3DModelShadowMapSet(thisP->model);
}

void fn_1_254F4(M784MODELREC *thisP, char *objName)
{
    Hu3DModelShadowMapObjSet(thisP->model, objName);
}

void fn_1_2552C(M784MODELREC *thisP)
{
    Hu3DModelShadowMapReset(thisP->model);
}

void fn_1_2555C(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}

void fn_1_255C0(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}

void fn_1_25620(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}

void fn_1_25680(M784MODELREC *thisP, char *objName)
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

void fn_1_25714(M784MODELREC *thisP, char *objName)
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

Vec *fn_1_257A8(M784MODELREC *thisP, char *objName, Vec *out)
{

    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}

void fn_1_257F8(M784MODELREC *thisP, f32 t)
{
    Hu3DMotionTimeSet(thisP->model, t);
}

void fn_1_25830(M784MODELREC *thisP, f32 t)
{
    Hu3DMotionOverlayTimeSet(thisP->model, t);
}

#pragma mpwc_relax on
#pragma optimization_level reset
#pragma dont_inline on
void fn_1_25868(M739MODEL *m, f32 time)
{
    Hu3DMotionShapeTimeSet(m->id, time);
}

#pragma optimization_level reset
#pragma mpwc_relax reset
#pragma dont_inline reset
void fn_1_258A0(M784MODELREC *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}

f32 fn_1_25918(M784MODELREC *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - 1.0f;
    }
    return t;
}

f32 fn_1_2599C(M784MODELREC *thisP)
{
    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}

f32 fn_1_259D0(M784MODELREC *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}

f32 fn_1_25A04(M784MODELREC *thisP)
{

    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}

f32 fn_1_25A38(M784MODELREC *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}

#pragma mpwc_relax on
#pragma optimization_level reset
#pragma dont_inline on
f32 fn_1_25A6C(M739MODEL *m)
{
    return Hu3DMotionShapeMaxTimeGet((s16)m->id);
}

#pragma optimization_level reset
#pragma mpwc_relax reset
#pragma dont_inline reset
void fn_1_25AA0(M784MODELREC *thisP, f32 speed, u8 inFrames)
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

void fn_1_25BA8(M784MODELREC *thisP, f32 speed, u8 inFrames)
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

u8 fn_1_25C48(M784MODELREC *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}

s32 fn_1_25CB0(M784MODELREC *thisP)
{
    u32 attr;
    f32 mx;
    f32 t;
    f32 t0;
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

u8 fn_1_25DD8(M784MODELREC *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}

void fn_1_25E1C(M784MODELREC *thisP)
{
    Hu3DMotionCalc(thisP->model);
}

void fn_1_25E4C(M784MODELREC *thisP)
{
    Hu3DMotionOverlayReset(thisP->model);
}

void fn_1_25E7C(M784MODELREC *thisP, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(thisP->model, objName, attr);
}

void fn_1_25EBC(M784MODELREC *thisP, char *objName, s16 hookModel)
{
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}

void fn_1_25EFC(M784MODELREC *thisP)
{
    Hu3DModelHookReset(thisP->model);
}

void fn_1_25F2C(M784MODELREC *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}

#pragma optimization_level reset
void fn_1_25F80(void)
{
    lbl_1_bss_158 = 1;
}

void fn_1_25F94(void)
{
    lbl_1_bss_159 = 1;
}

#pragma optimization_level reset
#pragma dont_inline off
void **fn_1_25FA8(M784VEC *v, void **it)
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

#pragma mpwc_relax on
#pragma optimization_level reset
#pragma dont_inline on
M739MODEL2 *fn_1_26038(M739MODEL2 *m, u32 id)
{
    fn_1_24498(&m->m, id);
    {
        M739VECV *m1 = &m->motions;
        M739VECV *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return m;
}

#pragma optimization_level reset
#pragma mpwc_relax reset
#pragma dont_inline off
void *fn_1_260A4(M784VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_26F4C(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_26104(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_26F4C(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma mpwc_relax on
#pragma optimization_level reset
#pragma dont_inline on
void *fn_1_261C8(M739MODEL2 *m, s16 del)
{
    if (m != 0) {
        if (&m->motions != 0) {
            if (&m->motions != 0) {
                fn_1_26F4C(&m->motions, 0);
            }
        }
        if (m != 0) {
            if (m != 0) {
                fn_1_248FC(&m->m, -1);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

typedef struct M722MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M722MOTENT;
void fn_1_26254(M739MODEL2 *c, u32 key)
{
    void **pd;
    void *d;
    s16 mot;
    u32 k2;
    s16 m2;
    s16 mid;
    M722MOTENT *pos;
    M722MOTENT ent;

    d = HuDataSelHeapReadNum(key, 0x10000000, 2);
    mid = (s16)c->m.id;
    mot = Hu3DJointMotion(mid, d);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M722MOTENT *)*pd + c->motions.count;
    fn_1_26914((M722VEC *)&c->motions, pos, 1, &ent);
}

void fn_1_262F0(M739MODEL2 *c, u32 *keys, s32 n)
{
    u32 *end = keys + n;
    u32 *p;

    for (p = keys; p != end; p++) {
        u32 key = *p;
        s16 mot;
        M739MOTENT ent;
        void *d;
        u32 k2;
        void **pd;
        s16 m2;
        s16 mid;
        M739MOTENT *pos;

        d = HuDataSelHeapReadNum(key, 0x10000000, 2);
        mid = (s16)c->m.id;
        mot = Hu3DJointMotion(mid, d);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M739MOTENT *)*pd + c->motions.count;
        fn_1_26914(&c->motions, pos, 1, &ent);
    }
}

void fn_1_263B4(M739MODEL2 *c, u32 key, s32 attr)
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

    e0 = (s16)(s32)c->m.id;
    if (Hu3DMotionEndCheck(e0)) {
        t = -1;
    } else {
        mdl = (s16)(s32)c->m.id;
        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    mot = fn_1_26798(c, key);
    if (mot != cur) {
        e1 = (s16)(s32)c->m.id;
        Hu3DMotionSet(e1, (s16)mot);
        e2 = (s16)(s32)c->m.id;
        Hu3DMotionSpeedSet(e2, lbl_1_rodata_C48);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_2497C(&c->m, resetBits);
        fn_1_24944(&c->m, setBits);
    }
}

typedef struct M726VecV_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void *data;
} M722VECV;

struct M722Model2_s;

typedef struct M722Model2_s {
    /* 0x00 */ M722MODEL m;
    /* 0x04 */ M722VECV motions;
    /* 0x10 */ f32 unk10;
} M722MODEL2;

void fn_1_264A8(M739MODEL2 *c, u32 key, f32 a, f32 b, u32 flags)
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

    e0 = (s16)(s32)((M722MODELREC *)c)->model;
    if (Hu3DMotionEndCheck(e0)) {
        t = -1;
    } else {
        mdl = (s16)(s32)((M722MODELREC *)c)->model;
        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    e2 = (s16)(s32)((M722MODELREC *)c)->model;
    shift = Hu3DMotionShiftIDGet(e2);
    if (shift > 0) {
        sel = shift;
    } else {
        sel = cur;
    }
    target = sel;
    mot = fn_1_26798((M739MODEL2 *)((M722MODEL2 *)((M722MODELREC *)c)), key);
    if (mot != target) {
        fn_1_24944((M784MODELREC *)((M722MODELREC *)((M722MODELREC *)c)), 0x40000002);
        e3 = (s16)(s32)((M722MODELREC *)c)->model;
        Hu3DMotionShiftSet(e3, (s16)mot, b, a, flags);
        e4 = (s16)(s32)((M722MODELREC *)c)->model;
        Hu3DMotionShiftSpeedSet(e4, lbl_1_rodata_C48);
    }
}

void fn_1_265BC(M739MODEL2 *c, u32 key)
{
    s16 mdl = (s16)(s32)c->m.id;
    s16 mdl2;

    Hu3DMotionOverlaySet(mdl, fn_1_26798(c, key));
    mdl2 = (s16)(s32)c->m.id;
    Hu3DMotionOverlaySpeedSet(mdl2, lbl_1_rodata_C48);
}

void fn_1_26634(M739MODEL2 *c, u32 key, u32 attr)
{
    s16 mdl = (s16)(s32)c->m.id;
    s16 mdl2;

    Hu3DMotionShapeSet(mdl, fn_1_26798(c, key));
    mdl2 = (s16)(s32)c->m.id;
    Hu3DMotionShapeSpeedSet(mdl2, lbl_1_rodata_C48);
    fn_1_2497C(&c->m, 0x400001C0);
    fn_1_24944(&c->m, attr & 0x400001C0);
    if (((attr & ~0x40000000U) & 0x40000100U) != 0) {
        fn_1_25868(&c->m, fn_1_25A6C(&c->m));
    }
}

#pragma optimization_level reset
#pragma mpwc_relax reset
void fn_1_26704(M784CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_26798(c, key), attr);
}

#pragma mpwc_relax on
#pragma optimization_level reset
s32 fn_1_26740(M739MODEL2 *volatile c)
{
    s16 mdl = (s16)(s32)c->m.id;

    return Hu3DMotionShiftIDGet(mdl) < 0;
}

s32 fn_1_26784(s32 *p, s32 v)
{
    return *p == v;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_26798 {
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

extern "C" void fn_1_26914(RecordList<MotionRecord> *self, MotionRecord *position, u32 number, const MotionRecord &value);
extern "C" u8 fn_1_26784(const MotionRecord &record, u32 dataNum);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" s16 Hu3DJointMotion(s16 model, void *data);
struct MotionModel {
    s16 model;
    s16 modelId() { return s32(model); }
    RecordList<MotionRecord> motions;
};
template <> inline void RecordList<MotionRecord>::push_back(const MotionRecord &value) { fn_1_26914(this, end(), 1, value); }
inline void createModelMotion(MotionModel *owner, u32 dataNum)
{
    void *data = HuDataSelHeapReadNum(dataNum, 0x10000000, 2);
    s16 motionId = Hu3DJointMotion(owner->modelId(), data);
    owner->motions.push_back(make_pair(dataNum, s16(motionId)));
}
extern "C" s16 fn_1_26798(MotionModel *owner, u32 dataNum)
{
    MotionRecord *record = owner->motions.begin();
    MotionRecord *last = owner->motions.end();
    record = find_if(record, last, bind_second(record_test(fn_1_26784), dataNum));
    if (record == last) {
        createModelMotion(owner, dataNum);
        return owner->motions.back().second;
    }
    return s32(record->second);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

void fn_1_26914(M739VECV *v, M739MOTENT *volatile pos, u32 n, M739MOTENT *val)
{
    extern int fprintf(FILESTUB *file, const char *fmt, ...);
    M739MOTENT *val2;
    M739MOTENT *end;
    M739MOTENT *p;
    M739MOTENT *p1;
    M739MOTENT *q1;
    M739MOTENT *q2;
    M739MOTENT *pf;
    M739MOTENT *r19;
    M739MOTENT *r18;
    M739MOTENT *r17;
    M739MOTENT *q;
    M739VECV tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M739MOTENT *volatile pe;
    volatile u32 newCount;
    M739MOTENT *volatile oldEnd;
    volatile u32 kk;
    M739VECV *volatile vp;
    M739VECV *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M739MOTENT *volatile bs;
    M739MOTENT *volatile bd;


    M739MOTENT *volatile rl1;
    M739MOTENT *volatile rl2;
    M739MOTENT *volatile rl3;
    void *volatile dl;
    M739MOTENT *volatile t_c0;
    M739MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M739VECV *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M739VECV *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M739MOTENT *volatile t_90;
    M739MOTENT *volatile t_8c;
    M739MOTENT *volatile t_88;
    M739MOTENT *volatile t_84;
    M739MOTENT *volatile t_80;
    M739MOTENT *volatile t_7c;
    M739MOTENT *volatile t_78;
    M739MOTENT *volatile t_74;
    M739MOTENT *volatile t_70;
    M739MOTENT *volatile t_6c;
    M739MOTENT *volatile t_68;
    M739MOTENT *volatile t_64;
    M739MOTENT *volatile t_60;
    M739VECV *volatile t_5c;
    M739VECV *volatile t_58;
    M739VECV *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M739MOTENT *volatile t_44;
    void **volatile t_40;
    M739MOTENT *volatile t_3c;
    M739MOTENT *volatile t_38;
    M739MOTENT *volatile t_34;
    M739MOTENT *volatile t_30;
    M739MOTENT *volatile t_2c;
    M739MOTENT *volatile t_28;
    M739MOTENT *volatile t_24;
    M739MOTENT *volatile t_20;
    M739MOTENT *volatile t_1c;
    M739MOTENT *volatile t_18;
    M739MOTENT *volatile t_14;
    M739MOTENT *volatile t_10;
    M739MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_1388);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = &v->data;
        t_90 = (M739MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                M784_MOTENT_CONSTRUCT(p1, val, t_8c, t_88, t_84, t_80, r19);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                M784_MOTENT_CONSTRUCT(p1, q1, t_7c, t_78, t_74, t_70, r18);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                M784_MOTENT_CONSTRUCT(pe, q2, t_6c, t_68, t_64, t_60, r17);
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
            fprintf(&__files[2], lbl_1_data_13A5);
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
        t_3c = (M739MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            M784_MOTENT_CONSTRUCT(p, q, t_38, t_34, t_30, t_2c, rl1);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            M784_MOTENT_CONSTRUCT(p, val, t_28, t_24, t_20, t_1c, rl2);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            M784_MOTENT_CONSTRUCT(p, q, t_18, t_14, t_10, t_0c, rl3);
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
        fn_1_26FD8(&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            OpDelete(dl);
        }
    }
}

M739VECV *fn_1_26F4C(M739VECV *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_26FD8(v);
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

#pragma cplusplus on
namespace std {
namespace __fn_1_26FD8 {
extern "C" void fn_1_26FD8(__vector<__words<2> > *self)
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


M739TRACKNODE *fn_1_27034(M739TRACKNODE *n, s16 model, char *name)
{
    u8 alloc;
    u8 cmp2;
    u8 cmp;

    SPRCACHE *ca;

    n->model = model;
    fn_1_27F84(&n->name, name, &alloc);
    ca = (SPRCACHE *)&n->attached;
    fn_1_27D00(ca, &cmp, &cmp2);
    return n;
}

#pragma mpwc_relax reset
SPRCACHE *fn_1_2709C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_2760C(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma cplusplus on
namespace std {
/* map<Mtx *, Mtx *> of a track node: attached matrix -> its matrix relative to the node (keys compare as unsigned
   addresses). */
typedef pair<Mtx *, Mtx *> __mtx_pair;
typedef __tree<__mtx_pair, __map_compare<Mtx *, __mtx_pair> > __mtx_map;
extern "C" void fn_1_19400(const __node_base *&position); /* tree iterator increment */
struct __mtx_iterator {
    __iterator cursor;
    __mtx_iterator(const __iterator &p) : cursor(p) {}
    __mtx_pair &operator*() const
    {
        return static_cast<__mtx_map::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __mtx_pair *operator->() const { return &**this; }
    __mtx_iterator &operator++()
    {
        fn_1_19400(cursor.position);
        return *this;
    }
    bool operator!=(const __mtx_iterator &other) const { return cursor.position != other.cursor.position; }
};
/* The node's name: a reference counted string. */
struct __string_rep {
    /* 0x0 */ u32 size_;
    /* 0x4 */ u32 capacity_;
    /* 0x8 */ u32 refs_;
    /* 0xC */ char *data_;
    const char *data() const { return data_; }
};
struct __track_name {
    __string_rep *rep;
    const char *c_str() const { return rep->data(); }
};
/* M739TRACKNODE with its C++ members. */
struct TrackNode {
    /* 0x00 */ s16 model;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ Vec pos;
    /* 0x40 */ __track_name name;
    /* 0x44 */ __mtx_map attached;
    /* target = node matrix * local */
    void place(Mtx *local, Mtx *target) { PSMTXConcat(mtx, *local, *target); }
};
}
#pragma cplusplus reset

#pragma mpwc_relax on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_27120 {
extern "C" void fn_1_2760C(__mtx_map *self, __mtx_map::node *p); /* destroys a subtree */
extern "C" void *fn_1_27EA8(__track_name *s, s16 del); /* string destructor */
/* Track node destructor: frees every attached matrix's relative copy, then the map and the name. */
extern "C" TrackNode *fn_1_27120(TrackNode *self, s16 del)
{
    if (self != 0) {
        __mtx_iterator it = self->attached.begin();
        __mtx_iterator end = self->attached.end();
        for (; it != end; ++it) {
            OpDelete(it->second);
        }
        if (&self->attached != 0) {
            if (&self->attached != 0) {
                if (self->attached.root() != 0) {
                    fn_1_2760C(&self->attached, self->attached.root());
                }
            }
        }
        fn_1_27EA8(&self->name, -1);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_27214 {
extern "C" pair<__iterator, bool> fn_1_27BB4(__mtx_map *self, const __mtx_pair &value);
inline pair<__iterator, bool> __insert(__mtx_map &m, const __mtx_pair &value) { return fn_1_27BB4(&m, value); }
inline Mtx &__matrix(TrackNode *n) { return n->mtx; }
inline void __inverse(const Mtx src, Mtx inv) { PSMTXInverse(src, inv); }
inline void __concat(const Mtx a, const Mtx b, Mtx ab) { PSMTXConcat(a, b, ab); }
extern "C" void fn_1_27214(TrackNode *self, Mtx *target)
{
    Mtx *local = (Mtx *)OpNew(sizeof(Mtx));
    __insert(self->attached, __mtx_pair(target, local));
    __inverse(__matrix(self), *local);
    __concat(*local, *target, *local);
}
class __done;
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_272A0 {
extern "C" __iterator fn_1_27508(__mtx_map *self, Mtx *const &key);
extern "C" void fn_1_27A78(__mtx_map *self, __iterator position); /* erase */
inline void __erase(__mtx_map &m, __mtx_iterator position) { fn_1_27A78(&m, position.cursor); }
/* Detaches a matrix: leaves it at its current world placement and forgets it. */
extern "C" void fn_1_272A0(TrackNode *self, Mtx *target)
{
    __mtx_iterator end = self->attached.end();
    __mtx_iterator found = fn_1_27508(&self->attached, target);
    if (found != end) {
        self->place(found->second, target);
        __erase(self->attached, found);
    }
}
class __done;
}
}
#pragma cplusplus reset
#pragma dont_inline reset

void fn_1_27350(M739TRACKNODE *n)
{
    M739STRREP *rep = n->name.rep;
    char *d0 = rep->data;
    char *d1 = d0;
    char *d2 = d1;

    Hu3DModelObjMtxGet(n->model, d2, n->mtx);
    n->pos.x = n->mtx[0][3];
    n->pos.y = n->mtx[1][3];
    n->pos.z = n->mtx[2][3];
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_273B8 {
/* Per-frame update: reads the hook matrix of the named model object, then places every attached matrix. */
extern "C" void fn_1_273B8(TrackNode *self)
{
    Hu3DModelObjMtxGet(self->model, (char *)self->name.c_str(), self->mtx);
    self->pos.x = self->mtx[0][3];
    self->pos.y = self->mtx[1][3];
    self->pos.z = self->mtx[2][3];
    __mtx_iterator it = self->attached.begin();
    __mtx_iterator end = self->attached.end();
    for (; it != end; ++it) {
        self->place(it->second, it->first);
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma mpwc_relax reset
SPRCACHE *fn_1_2748C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_2760C(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma mpwc_relax on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_27508 {
/* map<Mtx *, Mtx *>::find(key) */
extern "C" __iterator fn_1_27508(__mtx_map *self, Mtx *const &key)
{
    __node_base *p = self->root();
    __node_base *found = reinterpret_cast<__node_base *>(&self->node_root.second());
    while (p) {
        if (!self->comp()(static_cast<__mtx_map::node *>(p)->value, key)) {
            found = p;
            p = p->left;
        } else {
            p = p->right;
        }
    }
    if (found == reinterpret_cast<__node_base *>(&self->node_root.second())
        || self->comp()(key, static_cast<__mtx_map::node *>(found)->value)) {
        return self->end();
    }
    return found;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma mpwc_relax reset
#pragma dont_inline on
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_2760C {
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
extern "C" void *fn_1_27A74(Tree *self);
extern "C" void *fn_1_27A6C(Tree *self);
extern "C" void fn_1_281D0(void *allocator, Element *element);
extern "C" void fn_1_281A8(void *allocator, TreeNode *node, u32 count);
extern "C" void *fn_1_281A4(Tree *self);
extern "C" void *fn_1_281A0(TreeNode **root);
extern "C" void fn_1_2760C(Tree *self, TreeNode *node);
inline void destroyElement(void *, Element *element) { element->~Element(); }
inline void deallocateNode(void *, TreeNode *node, u32) { STD_DELETE(node); }
inline void destroy3(Tree *self, TreeNode *node)
{
    if (node->left) {
        fn_1_2760C(self, node->left);
    }
    if (node->right) {
        fn_1_2760C(self, node->right);
    }
    fn_1_281D0(fn_1_27A74(self), &node->value);
    fn_1_281A8(fn_1_27A6C(self), node, 1);
}
inline void destroy2(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy3(self, node->left);
    }
    if (node->right) {
        destroy3(self, node->right);
    }
    destroyElement(fn_1_27A74(self), &node->value);
    deallocateNode(fn_1_27A6C(self), node, 1);
}
inline void destroy1(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy2(self, node->left);
    }
    if (node->right) {
        destroy2(self, node->right);
    }
    destroyElement(fn_1_281A4(self), &node->value);
    deallocateNode(fn_1_281A0(&self->root), node, 1);
}
extern "C" void fn_1_2760C(Tree *self, TreeNode *node)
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

void *fn_1_27A6C(SPRCACHE *m)
{
    return &m->root;
}

void *fn_1_27A74(void *a)
{
    return a;
}

#pragma mpwc_relax on
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_27A78 {
extern "C" void fn_1_1B148(__node_base *removed, __node_base *root);
extern "C" void fn_1_27A78(__int_map *self, __iterator p)
{
    __int_map::node *victim = static_cast<__int_map::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__int_map::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_1B148(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_27BB4 {
/* map<Mtx *, Mtx *>::insert(value) (keys compare as unsigned addresses): pair<iterator, inserted>. */
extern "C" const bool lbl_1_data_13C0;
extern "C" const bool lbl_1_data_13C1;
extern "C" __mtx_map::node *fn_1_27D40(__mtx_map *self, __mtx_map::node *parent, bool left, bool first, const __mtx_pair &value);
extern "C" pair<__iterator, bool> fn_1_27BB4(__mtx_map *self, const __mtx_pair &value)
{
    __node_base *before = 0;
    __node_base *parent = reinterpret_cast<__node_base *>(&self->node_root.second());
    __node_base *p = self->root();
    bool left = true;
    bool first = true;
    while (p) {
        parent = p;
        if (self->comp()(value, static_cast<__mtx_map::node *>(p)->value)) {
            p = p->left;
            left = true;
        } else {
            before = parent;
            p = p->right;
            left = false;
            first = false;
        }
    }
    if (!before || self->comp()(static_cast<__mtx_map::node *>(before)->value, value)) {
        p = fn_1_27D40(self, static_cast<__mtx_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_13C0);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_13C1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
void fn_1_27D00(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_27D40 {
extern "C" char lbl_1_data_13E5[];
extern "C" void fn_1_4AD4(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_13FF[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_13E5> __map_lbl_1_data_13E5;
extern "C" __map_lbl_1_data_13E5::node *fn_1_27D40(__map_lbl_1_data_13E5 *self, __map_lbl_1_data_13E5::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_13FF);
    }
    __map_lbl_1_data_13E5::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_4AD4(added, self->root());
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

#pragma dont_inline off
/* allocator::deallocate(p, n) */
static void M722StrDeallocate(void *p, u32 n)
{
    OpDelete(p);
}

/* The rep's destructor: frees the characters (capacity + terminator). */
static void M722StrRepDestroy(M739STRREP *r)
{
    M722StrDeallocate(r->data, r->cap + 1);
}

/* Reference counted string destructor. */
M739STRING *fn_1_27EA8(M739STRING *s, s16 del)
{
    M739STRREP *rep;
    M739STRREP *last;

    if (s != 0) {
        rep = s->rep;
        if (rep->refs == 0) {
            rep->refs = (rep->refs != 0) ? rep->refs : 1;
        }
        last = (--rep->refs == 0) ? rep : 0;
        s->rep = last;
        if (s->rep != 0) {
            M739STRREP *r = s->rep;

            if (r != 0) {
                M722StrRepDestroy(r);
            }
            M722StrDeallocate(s->rep, 1);
        }
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_27F84 {
extern "C" char lbl_1_data_13C2[];
extern "C" u32 strlen(const char *s);
struct __char_traits {
    static u32 length(const char *s) { return strlen(s); }
};
extern "C" char lbl_1_data_13E5[];
extern "C" void *memcpy(void *dst, const void *src, u32 n);
/* The capacity member: constructed from a reference. */
struct __rep_capacity {
    u32 value;
    __rep_capacity(const u32 &v) : value(v) {}
};
/* The shared representation: size, capacity, reference count and the characters. */
struct __rep {
    /* 0x0 */ u32 size_;
    /* 0x4 */ __rep_capacity capacity_;
    /* 0x8 */ u32 refs_;
    /* 0xC */ void *data_;
    static u32 round(u32 n) { return n + 3 - (n & 3); }
    __rep(u32 n) : capacity_(round(n)), refs_(1), data_(allocator<s8, lbl_1_data_13E5>().allocate(capacity_.value + 1)) {}
    s8 *data() const { return (s8 *)data_; }
};
struct __traits {
    static void assign(s8 &to, const s8 &from) { to = from; }
    static void copy(s8 *to, const char *from, u32 n) { memcpy(to, from, n); }
};
struct __string {
    __rep *rep;
    u32 max_size() const { return __max_u32::max(); }
    __rep *get() const { return rep; }
};
extern "C" void fn_1_2802C(__string *self, const char *first, const char *last, void *alloc, __forward_tag tag);
extern "C" __string *fn_1_27F84(__string *self, const char *s, void *alloc)
{
    self->rep = 0;
    u32 n = __char_traits::length(s);
    if (n > self->max_size() - 1) {
        __msl_error(lbl_1_data_13C2);
    }
    fn_1_2802C(self, s, s + n, alloc, __forward_tag());
    return self;
}
class __done;

/* basic_string::init(first, last): allocates the representation, copies the characters and terminates them. */
extern "C" void fn_1_2802C(__string *self, const char *first, const char *last, void *alloc, __forward_tag tag)
{
    self->rep = allocator<__rep, lbl_1_data_13E5>().allocate(1);
    u32 n = last - first;
    new (self->rep) __rep(n);
    __traits::copy(self->rep->data(), first, n);
    self->rep->size_ = n;
    __traits::assign(self->rep->data()[n], *(const s8 *)&lbl_1_data_13E4);
}
class __done_2802C;
}
}
#pragma cplusplus reset
#pragma dont_inline reset


#pragma mpwc_relax reset
#pragma dont_inline on
void fn_1_281A0(void *a)
{
}

void fn_1_281A4(void *a)
{
}

void fn_1_281A8(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_281D0(void *alloc, void *p)
{
}

#pragma optimization_level reset
void fn_1_281D4(M784MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}

void fn_1_28248(M784MT *r, u32 *key, u32 len)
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

#pragma dont_inline off
u32 fn_1_2840C(M784MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_C88[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_C88[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_C88[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}

u32 fn_1_28598(M784MT *r)
{
    return fn_1_2840C(r) >> 1;
}

f32 fn_1_28730(M784MT *r)
{
    return fn_1_2840C(r) * 2.3283064e-10f;
}

f32 fn_1_288F4(M784MT *r)
{
    return fn_1_2840C(r) * 2.3283064e-10f;
}

f32 fn_1_28AB8(M784MT *r)
{
    return (0.5f + fn_1_2840C(r)) * 2.3283064e-10f;
}

f64 fn_1_28C8C(M784MT *r)
{
    u32 a = fn_1_2840C(r) >> 5;
    u32 b = fn_1_2840C(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}

f32 fn_1_29004(M784MT *r)
{
    u32 v = fn_1_2840C(r) >> 9;

    return v * 1.1920929e-7f;
}

#pragma dont_inline on
void fn_1_291D4(M783PLANE *pl, Vec *a, Vec *b, Vec *volatile c)
{
    Vec ab;
    Vec bc;

    PSVECSubtract(a, b, &ab);
    PSVECSubtract(b, c, &bc);
    PSVECCrossProduct(&ab, &bc, &pl->n);
    fn_1_29258(pl, &pl->n, a);
}

#pragma optimization_level reset
#pragma dont_inline off
void fn_1_29258(M783PLANE *pl, Vec *dir, Vec *pt)
{
    f32 dot;

    PSVECNormalize(dir, &pl->n);
    dot = PSVECDotProduct(&pl->n, pt);
    pl->d = -dot;
}

#pragma optimization_level reset
#pragma dont_inline on
void *fn_1_292B4(void *p, s32 slot, s32 arg)
{
    fn_1_29374(CHROBJ, slot);
    fn_1_16A48(&CHROBJ->ch, GwPlayerConf[slot].charNo, arg);
    return p;
}

void *fn_1_2931C(void *p, s16 del)
{
    if (CHROBJ != 0) {
        fn_1_16BE4(&CHROBJ->ch, 0);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

void fn_1_29374(M784CHROBJ *o, s32 slot)
{
    o->slot = slot;
}

s32 fn_1_2937C(void *p)
{
    s32 pad;

    if ((u8)fn_1_2941C(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}

s32 fn_1_293E4(void *p)
{
    return GwPlayerConf[CHROBJ->slot].charNo;
}

s16 fn_1_29400(void *p)
{
    return GwPlayerConf[CHROBJ->slot].grp;
}

s32 fn_1_2941C(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}

s16 fn_1_29448(void *p)
{
    return GwPlayerConf[CHROBJ->slot].dif;
}

void fn_1_29464(s32 *self, s32 type, s32 time)
{
    s32 player;

    if (lbl_1_data_1420 != 0) {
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

typedef struct M727S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M722S16VEC;

s32 fn_1_29534(void)
{
    M722S16VEC v;
    M722S16VEC *pv2;
    s32 i;
    s32 j;
    s32 n;
    s32 cnt;
    s16 pad;
    s16 *pp2;
    s32 ok;
    s32 allOk;
    M722S16VEC *pv;
    u16 *old;
    u16 *old2;
    u16 *at;
    s32 t;
    s16 *pp;

    if ((s32)GwCommon.vibrateF == 0) {
        return 0;
    }
    pv = &v;
    pv2 = pv;
    pv2->unk0 = 0;
    pv2->count = 0;
    pv2->data = 0;
    fn_1_2A30C((M784S16VEC *)pv2, 4, &lbl_1_data_1422);
    v.count = 0;
    for (i = 0; i < 4; i++) {
        if (GwPlayerConf[i].iscom == 0) {
            at = v.data + v.count;
            fn_1_2A408((M784S16VEC *)(&v), at, 1, (u16 *)&GwPlayerConf[i].padNo);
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
        if ((s16)HuPadStatGet(pad) != 0 || (HuPadRumbleGet() & lbl_1_rodata_CF8[(s16)pad]) != 0) {
            cnt++;
        }
    }
    allOk = (n - cnt) == 0;
    if (v.data != 0) {
        old2 = v.data;
        OpDelete(old2);
    }
    return allOk;
}

#pragma optimization_level reset
#pragma dont_inline reset
M784INTVEC *fn_1_296EC(M784INTVEC *thisP, s16 del)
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

M784INTVEC *fn_1_29780(M784INTVEC *thisP, s16 del)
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

#pragma optimization_level reset
#pragma dont_inline off
typedef struct M727Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M722VEC motions;
} M722CHAR;

typedef struct M727CharObj_s {
    /* 0x0 */ s32 slot;
    /* 0x4 */ M722CHAR ch;
} M722CHROBJ;

u32 fn_1_2980C(void *p)
{
    s32 com;
    s32 t;
    s32 idx;
    s32 pad;
    u32 v;

    com = GwPlayerConf[((M722CHROBJ *)p)->slot].iscom != 0;
    if ((u8)com) {
        pad = -1;
    } else {
        pad = GwPlayerConf[((M722CHROBJ *)p)->slot].padNo;
    }
    t = pad;
    idx = t;

    if (idx < 0) {
        v = 0;
    } else {
        v = HuPadBtn[idx];
    }

    return v;
}

u16 fn_1_298BC(void *p)
{
    s32 com;
    s32 t;
    s32 idx;
    s32 pad;
    u16 v;

    com = GwPlayerConf[((M722CHROBJ *)p)->slot].iscom != 0;
    if ((u8)com) {
        pad = -1;
    } else {
        pad = GwPlayerConf[((M722CHROBJ *)p)->slot].padNo;
    }
    t = pad;
    idx = t;

    if (idx < 0) {
        v = 0;
    } else {
        v = HuPadBtnDown[idx];
    }

    return v;
}

u16 fn_1_2996C(void *p)
{
    s32 com;
    s32 t;
    s32 idx;
    s32 pad;
    u16 v;

    com = GwPlayerConf[((M722CHROBJ *)p)->slot].iscom != 0;
    if ((u8)com) {
        pad = -1;
    } else {
        pad = GwPlayerConf[((M722CHROBJ *)p)->slot].padNo;
    }
    t = pad;
    idx = t;

    if (idx < 0) {
        v = 0;
    } else {
        v = HuPadBtnRep[idx];
    }

    return v;
}

f32 fn_1_29A1C(void *p)
{
    s32 pad;
    s32 tmp;
    s32 c;
    s32 ret;
    f32 v;

    c = GwPlayerConf[((M722CHROBJ *)p)->slot].iscom != 0;
    if ((u8)c) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[((M722CHROBJ *)p)->slot].padNo;
    }
    ret = tmp;
    pad = ret;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadStkXf[pad];
    }

    return v;
}

f32 fn_1_29AE4(void *p)
{
    s32 pad;
    s32 tmp;
    s32 c;
    s32 ret;
    f32 v;

    c = GwPlayerConf[((M722CHROBJ *)p)->slot].iscom != 0;
    if ((u8)c) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[((M722CHROBJ *)p)->slot].padNo;
    }
    ret = tmp;
    pad = ret;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadStkYf[pad];
    }

    return v;
}

f32 fn_1_29BAC(void *p)
{
    s32 pad;
    s32 tmp;
    s32 c;
    s32 ret;
    f32 v;

    c = GwPlayerConf[((M722CHROBJ *)p)->slot].iscom != 0;
    if ((u8)c) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[((M722CHROBJ *)p)->slot].padNo;
    }
    ret = tmp;
    pad = ret;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadSubStkXf[pad];
    }

    return v;
}

f32 fn_1_29C74(void *p)
{
    s32 pad;
    s32 tmp;
    s32 c;
    s32 ret;
    f32 v;

    c = GwPlayerConf[((M722CHROBJ *)p)->slot].iscom != 0;
    if ((u8)c) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[((M722CHROBJ *)p)->slot].padNo;
    }
    ret = tmp;
    pad = ret;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadSubStkYf[pad];
    }

    return v;
}

f32 fn_1_29D3C(void *p)
{
    s32 pad;
    s32 tmp;
    s32 c;
    s32 ret;
    f32 v;

    c = GwPlayerConf[((M722CHROBJ *)p)->slot].iscom != 0;
    if ((u8)c) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[((M722CHROBJ *)p)->slot].padNo;
    }
    ret = tmp;
    pad = ret;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadTrigLf[pad];
    }

    return v;
}

f32 fn_1_29E04(void *p)
{
    s32 pad;
    s32 tmp;
    s32 c;
    s32 ret;
    f32 v;

    c = GwPlayerConf[((M722CHROBJ *)p)->slot].iscom != 0;
    if ((u8)c) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[((M722CHROBJ *)p)->slot].padNo;
    }
    ret = tmp;
    pad = ret;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadTrigRf[pad];
    }

    return v;
}

u8 fn_1_29ECC(void *p)
{
    s32 com;
    s32 pad;
    s32 t;
    s32 idx;
    u8 v;

    com = GwPlayerConf[((M722CHROBJ *)p)->slot].iscom != 0;
    if ((u8)com) {
        pad = -1;
    } else {
        pad = GwPlayerConf[((M722CHROBJ *)p)->slot].padNo;
    }
    t = pad;
    idx = t;

    if (idx < 0) {
        v = 0;
    } else {
        v = HuPadDStk[idx];
    }

    return v;
}

u8 fn_1_29F78(void *p)
{
    s32 com;
    s32 pad;
    s32 t;
    s32 idx;
    u8 v;

    com = GwPlayerConf[((M722CHROBJ *)p)->slot].iscom != 0;
    if ((u8)com) {
        pad = -1;
    } else {
        pad = GwPlayerConf[((M722CHROBJ *)p)->slot].padNo;
    }
    t = pad;
    idx = t;

    if (idx < 0) {
        v = 0;
    } else {
        v = HuPadDStkRep[idx];
    }

    return v;
}

u8 fn_1_2A024(void *p)
{
    s32 com;
    s32 pad;
    s32 t;
    s32 idx;
    u8 v;

    com = GwPlayerConf[((M722CHROBJ *)p)->slot].iscom != 0;
    if ((u8)com) {
        pad = -1;
    } else {
        pad = GwPlayerConf[((M722CHROBJ *)p)->slot].padNo;
    }
    t = pad;
    idx = t;

    if (idx < 0) {
        v = 0;
    } else {
        v = HuPadDStkDown[idx];
    }

    return v;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_2A0D0 {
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
extern "C" u16 HuPadStkDirGet(s16 pad);
extern "C" s32 fn_1_2A0D0(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0 : HuPadStkDirGet(pad);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_2A17C {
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
extern "C" s32 fn_1_2A17C(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0 : HuPadSubStkDirGet(pad);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
f32 fn_1_2A228(M784CHROBJ *o)
{
    s32 ch = GwPlayerConf[o->slot].charNo;

    return CharModelHeightGet(ch);
}

void fn_1_2A278(u8 v)
{
    lbl_1_data_1420 = v;
}

#pragma optimization_level reset
#pragma dont_inline reset
M784INTVEC *fn_1_2A288(M784INTVEC *thisP, s16 del)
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

#pragma optimization_level reset
#pragma dont_inline on
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_2A30C {
extern "C" char lbl_1_data_1439[];
extern "C" char lbl_1_data_1424[];
extern "C" void fn_1_2A30C(__vector<u16, lbl_1_data_1439> *self, u32 count, const u16 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_1424);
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

#pragma dont_inline on

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_2A408 {
extern "C" char lbl_1_data_1439[];
extern "C" char lbl_1_data_1453[];
extern "C" void fn_1_2A408(__vector<u16, lbl_1_data_1439> *self, u16 *position, u32 count, const u16 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_1453);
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
void RandSeed(u32 seed)
{
    fn_1_281D4(&lbl_1_bss_160, seed);
}

s32 RandNext(void)
{
    return fn_1_28598(&lbl_1_bss_160);
}

s32 RandMod(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_28598(&lbl_1_bss_160) % n;
    }
    return r;
}

f32 fn_1_2A86C(void)
{
    return fn_1_29004(&lbl_1_bss_160);
}

f32 fn_1_2A894(f32 scale)
{
    return scale * fn_1_28C8C(&lbl_1_bss_160);
}

f32 fn_1_2A8CC(f32 a, f32 b)
{
    return a + (b - a) * fn_1_28730(&lbl_1_bss_160);
}

void fn_1_2A91C(void)
{
    fn_1_281D4(&lbl_1_bss_160, 5489);
}

asm unsigned long long fn_1_2AB9C(unsigned long long dividend, unsigned long long divisor) {
	nofralloc
	cmpwi   cr0,r3,0
	cntlzw  r0,r3
	cntlzw  r9,r4
	bne     cr0,lab1
	addi    r0,r9,32
lab1:
	cmpwi   cr0,r5,0
	cntlzw  r9,r5
	cntlzw  r10,r6
	bne     cr0,lab2
	addi    r9,r10,32
lab2:
	cmpw    cr0,r0,r9
	subfic  r10,r0,64
	bgt     cr0,lab9
	addi    r9,r9,1
	subfic  r9,r9,64
	add     r0,r0,r9
	subf    r9,r9,r10
	mtctr   r9
	cmpwi   cr0,r9,32
	addi    r7,r9,-32
	blt     cr0,lab3
	srw     r8,r3,r7
	li      r7,0
	b       lab4
lab3:
	srw     r8,r4,r9
	subfic  r7,r9,32
	slw     r7,r3,r7
	or      r8,r8,r7
	srw     r7,r3,r9
lab4:
	cmpwi   cr0,r0,32
	addic   r9,r0,-32
	blt     cr0,lab5
	slw     r3,r4,r9
	li      r4,0
	b       lab6
lab5:
	slw     r3,r3,r0
	subfic  r9,r0,32
	srw     r9,r4,r9
	or      r3,r3,r9
	slw     r4,r4,r0
lab6:
	li      r10,-1
	addic   r7,r7,0
lab7:
	adde    r4,r4,r4
	adde    r3,r3,r3
	adde    r8,r8,r8
	adde    r7,r7,r7
	subfc   r0,r6,r8
	subfe.  r9,r5,r7
	blt     cr0,lab8
	mr      r8,r0
	mr      r7,r9
	addic   r0,r10,1
lab8:
	bdnz    lab7
	adde    r4,r4,r4
	adde    r3,r3,r3
	blr
lab9:
	li      r4,0
	li      r3,0
	blr
}

asm long long fn_1_2AC88(long long dividend, long long divisor) {
	nofralloc
	stwu    r1,-16(r1)
	rlwinm. r9,r3,0,0,0
	beq     cr0,positive1
	subfic  r4,r4,0
	subfze  r3,r3
positive1:
	stw     r9,8(r1)
	rlwinm. r10,r5,0,0,0
	beq     cr0,positive2
	subfic  r6,r6,0
	subfze  r5,r5
positive2:
	stw     r10,12(r1)
	cmpwi   cr0,r3,0
	cntlzw  r0,r3
	cntlzw  r9,r4
	bne     cr0,lab1
	addi    r0,r9,32
lab1:
	cmpwi   cr0,r5,0
	cntlzw  r9,r5
	cntlzw  r10,r6
	bne     cr0,lab2
	addi    r9,r10,32
lab2:
	cmpw    cr0,r0,r9
	subfic  r10,r0,64
	bgt     cr0,lab9
	addi    r9,r9,1
	subfic  r9,r9,64
	add     r0,r0,r9
	subf    r9,r9,r10
	mtctr   r9
	cmpwi   cr0,r9,32
	addi    r7,r9,-32
	blt     cr0,lab3
	srw     r8,r3,r7
	li      r7,0
	b       lab4
lab3:
	srw     r8,r4,r9
	subfic  r7,r9,32
	slw     r7,r3,r7
	or      r8,r8,r7
	srw     r7,r3,r9
lab4:
	cmpwi   cr0,r0,32
	addic   r9,r0,-32
	blt     cr0,lab5
	slw     r3,r4,r9
	li      r4,0
	b       lab6
lab5:
	slw     r3,r3,r0
	subfic  r9,r0,32
	srw     r9,r4,r9
	or      r3,r3,r9
	slw     r4,r4,r0
lab6:
	li      r10,-1
	addic   r7,r7,0
lab7:
	adde    r4,r4,r4
	adde    r3,r3,r3
	adde    r8,r8,r8
	adde    r7,r7,r7
	subfc   r0,r6,r8
	subfe.  r9,r5,r7
	blt     cr0,lab8
	mr      r8,r0
	mr      r7,r9
	addic   r0,r10,1
lab8:
	bdnz    lab7
	adde    r4,r4,r4
	adde    r3,r3,r3
	lwz     r9,8(r1)
	lwz     r10,12(r1)
	xor.    r7,r9,r10
	beq     cr0,no_adjust
	cmpwi   cr0,r9,0
	subfic  r4,r4,0
	subfze  r3,r3
no_adjust:
	b       func_end
lab9:
	li      r4,0
	li      r3,0
func_end:
	addi    r1,r1,16
	blr
}

asm unsigned long long fn_1_2ADC0(unsigned long long dividend, unsigned long long divisor) {
	nofralloc
	cmpwi   cr0,r3,0
	cntlzw  r0,r3
	cntlzw  r9,r4
	bne     cr0,lab1
	addi    r0,r9,32
lab1:
	cmpwi   cr0,r5,0
	cntlzw  r9,r5
	cntlzw  r10,r6
	bne     cr0,lab2
	addi    r9,r10,32
lab2:
	cmpw    cr0,r0,r9
	subfic  r10,r0,64
	bgt     cr0,lab9
	addi    r9,r9,1
	subfic  r9,r9,64
	add     r0,r0,r9
	subf    r9,r9,r10
	mtctr   r9
	cmpwi   cr0,r9,32
	addi    r7,r9,-32
	blt     cr0,lab3
	srw     r8,r3,r7
	li      r7,0
	b       lab4
lab3:
	srw     r8,r4,r9
	subfic  r7,r9,32
	slw     r7,r3,r7
	or      r8,r8,r7
	srw     r7,r3,r9
lab4:
	cmpwi   cr0,r0,32
	addic   r9,r0,-32
	blt     cr0,lab5
	slw     r3,r4,r9
	li      r4,0
	b       lab6
lab5:
	slw     r3,r3,r0
	subfic  r9,r0,32
	srw     r9,r4,r9
	or      r3,r3,r9
	slw     r4,r4,r0
lab6:
	li      r10,-1
	addic   r7,r7,0
lab7:
	adde    r4,r4,r4
	adde    r3,r3,r3
	adde    r8,r8,r8
	adde    r7,r7,r7
	subfc   r0,r6,r8
	subfe.  r9,r5,r7
	blt     cr0,lab8
	mr      r8,r0
	mr      r7,r9
	addic   r0,r10,1
lab8:
	bdnz    lab7
	mr      r4,r8
	mr      r3,r7
	blr
lab9:
	blr
}

asm long long fn_1_2AEA4(long long dividend, long long divisor) {
	nofralloc

	cmpwi   cr7,r3,0
	bge     cr7,positive1
	subfic  r4,r4,0
	subfze  r3,r3
positive1:
	cmpwi   cr0,r5,0
	bge     cr0,positive2
	subfic   r6,r6,0
	subfze   r5,r5
positive2:
	cmpwi   cr0,r3,0
	cntlzw  r0,r3
	cntlzw  r9,r4
	bne     cr0,lab1
	addi    r0,r9,32
lab1:
	cmpwi   cr0,r5,0
	cntlzw  r9,r5
	cntlzw  r10,r6
	bne     cr0,lab2
	addi    r9,r10,32
lab2:
	cmpw    cr0,r0,r9
	subfic  r10,r0,64
	bgt     cr0,lab9
	addi    r9,r9,1
	subfic  r9,r9,64
	add     r0,r0,r9
	subf    r9,r9,r10
	mtctr   r9
	cmpwi   cr0,r9,32
	addi    r7,r9,-32
	blt     cr0,lab3
	srw     r8,r3,r7
	li      r7,0
	b       lab4
lab3:
	srw     r8,r4,r9
	subfic  r7,r9,32
	slw     r7,r3,r7
	or      r8,r8,r7
	srw     r7,r3,r9
lab4:
	cmpwi   cr0,r0,32
	addic   r9,r0,-32
	blt     cr0,lab5
	slw     r3,r4,r9
	li      r4,0
	b       lab6
lab5:
	slw     r3,r3,r0
	subfic  r9,r0,32
	srw     r9,r4,r9
	or      r3,r3,r9
	slw     r4,r4,r0
lab6:
	li      r10,-1
	addic   r7,r7,0
lab7:
	adde    r4,r4,r4
	adde    r3,r3,r3
	adde    r8,r8,r8
	adde    r7,r7,r7
	subfc   r0,r6,r8
	subfe.  r9,r5,r7
	blt     cr0,lab8
	mr      r8,r0
	mr      r7,r9
	addic   r0,r10,1
lab8:
	bdnz    lab7
	mr      r4,r8
	mr      r3,r7
lab9:
	bge     cr7,no_adjust
	subfic  r4,r4,0
	subfze  r3,r3
no_adjust:
	blr
}

/* fn_1_2AFB0: runtime __shl2i (statically linked copy). */
asm long long fn_1_2AFB0(long long value, int shift) {
	nofralloc
	subfic  r8,r5,32
	subic   r9,r5,32
	slw     r3,r3,r5
	srw     r10,r4,r8
	or      r3,r3,r10
	slw     r10,r4,r9
	or      r3,r3,r10
	slw     r4,r4,r5
	blr
}

/* fn_1_2AFD4: runtime __shr2u (statically linked copy). */
asm unsigned long long fn_1_2AFD4(unsigned long long value, int shift) {
	nofralloc
	subfic  r8,r5,32
	subic   r9,r5,32
	srw     r4,r4,r5
	slw     r10,r3,r8
	or      r4,r4,r10
	srw     r10,r3,r9
	or      r4,r4,r10
	srw     r3,r3,r5
	blr
}

/* fn_1_2AFF8: runtime __shr2i (statically linked copy). */
asm long long fn_1_2AFF8(long long value, int shift) {
	nofralloc
	subfic  r8, r5, 0x20
	addic.  r9, r5, -0x20
	srw     r4, r4, r5
	slw     r10, r3, r8
	or      r4, r4, r10
	sraw    r10, r3, r9
	ble     around
	or      r4, r4, r10
around:
	sraw    r3, r3, r5
	blr
}

/* fn_1_2B020: runtime __cvt_sll_dbl (statically linked copy). */
asm double fn_1_2B020(long long value) {
	nofralloc
	stwu     r1, -16(r1)
	rlwinm.  r5, r3, 0, 0, 0
	beq      positive
	subfic   r4, r4, 0
	subfze   r3, r3
positive:
	or.      r7, r3, r4
	li       r6, 0
	beq      zero
	cntlzw   r7, r3
	cntlzw   r8, r4
	rlwinm   r9, r7, 26, 0, 4
	srawi    r9, r9, 31
	and      r9, r9, r8
	add      r7, r7, r9
	subfic   r8, r7, 32
	subic    r9, r7, 32
	slw      r3, r3, r7
	srw      r10, r4, r8
	or       r3, r3, r10
	slw      r10, r4, r9
	or       r3, r3, r10
	slw      r4, r4, r7
	sub      r6, r6, r7
	rlwinm   r7, r4, 0, 21, 31
	cmpwi    r7, 0x400
	addi     r6, r6, 1086
	blt      noround
	bgt      round
	rlwinm.  r7, r4, 0, 20, 20
	beq      noround
round:
	addic    r4, r4, 0x800
	addze    r3, r3
	addze    r6, r6
noround:
	rlwinm   r4, r4, 21, 0, 31
	rlwimi   r4, r3, 21, 0, 10
	rlwinm   r3, r3, 21, 12, 31
	rlwinm   r6, r6, 20, 0, 11
	or       r3, r6, r3
	or       r3, r5, r3
zero:
	stw      r3, 8(r1)
	stw      r4, 12(r1)
	lfd      f1, 8(r1)
	addi     r1, r1, 16
	blr
}


/* fn_1_2B0D0: runtime __cvt_ull_dbl (statically linked copy). */
asm double fn_1_2B0D0(unsigned long long value) {
	nofralloc
	stwu     r1, -16(r1)
	or.      r7, r3, r4
	li       r6, 0
	beq      zero
	cntlzw   r7, r3
	cntlzw   r8, r4
	rlwinm   r9, r7, 26, 0, 4
	srawi    r9, r9, 31
	and      r9, r9, r8
	add      r7, r7, r9
	subfic   r8, r7, 32
	subic    r9, r7, 32
	slw      r3, r3, r7
	srw      r10, r4, r8
	or       r3, r3, r10
	slw      r10, r4, r9
	or       r3, r3, r10
	slw      r4, r4, r7
	subf     r6, r7, r6
	rlwinm   r7, r4, 0, 21, 31
	cmpwi    r7, 0x400
	addi     r6, r6, 1086
	blt      noround
	bgt      round
	rlwinm.  r7, r4, 0, 20, 20
	beq      noround
round:
	addic    r4, r4, 0x800
	addze    r3, r3
	addze    r6, r6
noround:
	rlwinm   r4, r4, 21, 0, 31
	rlwimi   r4, r3, 21, 0, 10
	rlwinm   r3, r3, 21, 12, 31
	rlwinm   r6, r6, 20, 0, 11
	or       r3, r6, r3
zero:
	stw      r3, 8(r1)
	stw      r4, 12(r1)
	lfd      f1, 8(r1)
	addi     r1, r1, 16
	blr
}

/* fn_1_2B16C: runtime __cvt_sll_flt (statically linked copy). */
asm float fn_1_2B16C(long long value)
{
	nofralloc
	stwu     r1, -0x10(r1)
	rlwinm. r5, r3, 0, 0, 0
	beq      magnitude
	subfic   r4, r4, 0
	subfze   r3, r3
magnitude:
	or. r7, r3, r4
	li       r6, 0
	beq      zero
	cntlzw   r7, r3
	cntlzw   r8, r4
	rlwinm   r9, r7, 0x1a, 0, 4
	srawi    r9, r9, 0x1f
	and      r9, r9, r8
	add      r7, r7, r9
	subfic   r8, r7, 0x20
	addic    r9, r7, -32
	slw      r3, r3, r7
	srw      r10, r4, r8
	or       r3, r3, r10
	slw      r10, r4, r9
	or       r3, r3, r10
	slw      r4, r4, r7
	subf     r6, r7, r6
	rlwinm   r7, r4, 0, 0x15, 0x1f
	cmpwi    r7, 0x400
	addi     r6, r6, 0x43e
	blt      noround
	bgt      round
	rlwinm. r7, r4, 0, 0x14, 0x14
	beq      noround
round:
	addic    r4, r4, 0x800
	addze    r3, r3
	addze    r6, r6
noround:
	rlwinm   r4, r4, 0x15, 0, 0x1f
	rlwimi   r4, r3, 0x15, 0, 0xa
	rlwinm   r3, r3, 0x15, 0xc, 0x1f
	rlwinm   r6, r6, 0x14, 0, 0xb
	or       r3, r6, r3
	or       r3, r5, r3
zero:
	stw      r3, 8(r1)
	stw      r4, 0xc(r1)
	lfd      f1, 8(r1)
	frsp     f1, f1
	addi     r1, r1, 0x10
	blr
}

/* fn_1_2B220: runtime __cvt_ull_flt (statically linked copy). */
asm float fn_1_2B220(unsigned long long value) {
	nofralloc
	stwu     r1, -16(r1)
	or.      r7, r3, r4
	li       r6, 0
	beq      zero
	cntlzw   r7, r3
	cntlzw   r8, r4
	rlwinm   r9, r7, 26, 0, 4
	srawi    r9, r9, 31
	and      r9, r9, r8
	add      r7, r7, r9
	subfic   r8, r7, 32
	subic    r9, r7, 32
	slw      r3, r3, r7
	srw      r10, r4, r8
	or       r3, r3, r10
	slw      r10, r4, r9
	or       r3, r3, r10
	slw      r4, r4, r7
	subf     r6, r7, r6
	rlwinm   r7, r4, 0, 21, 31
	cmpwi    r7, 0x400
	addi     r6, r6, 1086
	blt      noround
	bgt      round
	rlwinm.  r7, r4, 0, 20, 20
	beq      noround
round:
	addic    r4, r4, 0x800
	addze    r3, r3
	addze    r6, r6
noround:
	rlwinm   r4, r4, 21, 0, 31
	rlwimi   r4, r3, 21, 0, 10
	rlwinm   r3, r3, 21, 12, 31
	rlwinm   r6, r6, 20, 0, 11
	or       r3, r6, r3
zero:
	stw      r3, 8(r1)
	stw      r4, 12(r1)
	lfd      f1, 8(r1)
	frsp     f1, f1
	addi     r1, r1, 16
	blr
}

/* fn_1_2B2C0: runtime __cvt_dbl_usll (statically linked copy). */
asm long long fn_1_2B2C0(double value)
{
	nofralloc
	stwu    r1,-16(r1)
	stfd    f1,8(r1)
	lwz     r3,8(r1)
	lwz     r4,12(r1)
	rlwinm  r5,r3,12,21,31
	cmpli   cr0,0,r5,1023
	bge     cr0,not_fraction
	li      r3,0
	li      r4,0
	b       func_end
not_fraction:
	mr      r6,r3
	rlwinm  r3,r3,0,12,31
	oris    r3,r3,0x0010
	addi    r5,r5,-1075
	cmpwi   cr0,r5,0
	bge     cr0,left
	neg     r5,r5
	subfic  r8,r5,32
	subic   r9,r5,32
	srw     r4,r4,r5
	slw     r10,r3,r8
	or      r4,r4,r10
	srw     r10,r3,r9
	or      r4,r4,r10
	srw     r3,r3,r5
	b       around
left:
	cmpwi   cr0,r5,10
	ble+    no_overflow
	rlwinm. r6,r6,0,0,0
	beq     cr0,max_positive
	lis     r3,0x8000
	li      r4,0
	b       func_end
max_positive:
	lis     r3,0x7FFF
	ori     r3,r3,0xFFFF
	li      r4,-1
	b       func_end
no_overflow:
	subfic  r8,r5,32
	subic   r9,r5,32
	slw     r3,r3,r5
	srw     r10,r4,r8
	or      r3,r3,r10
	slw     r10,r4,r9
	or      r3,r3,r10
	slw     r4,r4,r5
around:
	rlwinm. r6,r6,0,0,0
	beq     cr0,positive
	subfic  r4,r4,0
	subfze  r3,r3
positive:
func_end:
	addi    r1,r1,16
	blr
}

/* ===== hand-written functions ===== */

#pragma dont_inline on


void fn_1_1E4C(s16 *p)
{
    *p = -1;
}

void fn_1_2BC(void)
{
    Hu3DFogClear();
}

f32 fn_1_296C(u8 *thisP)
{
    return lbl_1_bss_20 - *(f32 *)(thisP + 0x14);
}

f32 fn_1_CC4C(u8 *thisP)
{
    return lbl_1_bss_20 - *(f32 *)(thisP + 0x160);
}

void fn_1_D1F4(u8 *thisP)
{
    *(s32 *)(thisP + 0x15C) = 0;
}

void fn_1_E538(void)
{
    lbl_1_bss_110 = lbl_1_rodata_718;
}

u8 fn_1_2D84(M722HYST *thisP, f32 v)
{
    if (thisP->on) {
        if (v < lbl_1_rodata_130) {
            thisP->on = 0;
        }
    } else if (v > lbl_1_rodata_134) {
        thisP->on = 1;
    }
    return thisP->on;
}

void fn_1_3438(M722LERP *thisP, f32 t)
{
    Vec d;

    PSVECSubtract(&thisP->cur, &thisP->target, &d);
    PSVECScale(&d, &d, t);
    PSVECAdd(&thisP->target, &d, &thisP->cur);
}

void fn_1_3B78(M722STATE *thisP)
{
    fn_1_2A228(thisP->pl);
}

void fn_1_3F08(M722STATE *thisP)
{
    fn_1_16F54((u8 *)thisP->pl + 4, 0xB00006, lbl_1_rodata_118, lbl_1_rodata_BC, 0);
}

void fn_1_3F60(M722STATE *thisP)
{
    fn_1_16F54((u8 *)thisP->pl + 4, 0xB00007, lbl_1_rodata_118, lbl_1_rodata_BC, 0);
}

void fn_1_DB3C(M722AI *thisP)
{
    fn_1_16F54((u8 *)thisP->pl + 4, 0xB0001F, 10.0f, 0.0f, 0);
}

void fn_1_DB94(M722AI *thisP)
{
    fn_1_16F54((u8 *)thisP->pl + 4, 0xAA0031, 10.0f, 0.0f, 0);
}

u8 *fn_1_5130(u8 *thisP, u8 *owner)
{
    void *fn_1_29448(void *);

    *(u8 **)thisP = owner;
    *(void **)(thisP + 0x1C) = fn_1_29448(*(void **)(owner + 0x10));
    *(s32 *)(thisP + 0x20) = 0;
    return thisP;
}

u8 *fn_1_E5DC(u8 *thisP, u8 *owner)
{
    void *fn_1_29448(void *);

    *(u8 **)thisP = owner;
    *(s32 *)(thisP + 0x10) = (s32)fn_1_29448(*(void **)(owner + 0x74));
    *(s32 *)(thisP + 0x14) = 0;
    *(f32 *)(thisP + 0x18) = lbl_1_rodata_720;
    return thisP;
}

void fn_1_2850(u8 *thisP, Vec *a, u8 b)
{
    fn_1_5C4C(thisP + 0x58, a, b);
}

/* Hu3D model hook: draws the effect object stored as the model's hook data. */
void fn_1_6684(HU3DMODEL *model, Mtx *mtx)
{
    u8 *effect = model->hookData;
    fn_1_66CC(effect, model, *mtx);
}

void fn_1_6FF4(u8 *thisP, s32 a)
{
    fn_1_75A4(*(u8 **)(*(u8 **)thisP + 0x120), thisP, (u8 *)a);
}

void fn_1_6FB4(u8 *thisP)
{
    *(u8 *)(thisP + 0x1C) = 1;
    fn_1_10EDC(1, 0x59C, (Vec *)(thisP + 0x20));
}

void fn_1_6F6C(u8 *thisP, Vec *a, Vec *b, f32 t)
{
    *(f32 *)(thisP + 0x20) = a->x;
    *(f32 *)(thisP + 0x24) = a->y;
    *(f32 *)(thisP + 0x28) = a->z;
    *(f32 *)(thisP + 0x2C) = b->x;
    *(f32 *)(thisP + 0x30) = b->y;
    *(f32 *)(thisP + 0x34) = b->z;
    *(f32 *)(thisP + 0x38) = lbl_1_bss_20 + t;
}

/* Adjustor thunks: secondary-base entry points that rewind this and tail call the primary. */
#pragma mpwc_relax off
asm void fn_1_1F44(void)
{
    nofralloc
    subi r3, r3, 0x30
    b Game_Run
}

asm void fn_1_1F4C(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_117C
}

asm void fn_1_8D20(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_8D94
}

#pragma cplusplus on
/* Intrusive list view (MSL std::list): element count, then the anchor link; nodes hold the value after the links. */
struct M722Link {
    M722Link *prev;
    M722Link *next;
};
template <class T> struct M722List {
    struct node : M722Link {
        T value;
    };
    struct iterator {
        M722Link *position;
        iterator(M722Link *p) : position(p) {}
        T &operator*() const { return static_cast<node *>(position)->value; }
        iterator &operator++()
        {
            position = position->next;
            return *this;
        }
        bool operator!=(const iterator &other) const { return position != other.position; }
    };
    /* 0x0 */ u32 count;
    /* 0x4 */ M722Link anchor;
    M722Link &tail() { return anchor; }
    u32 &sz() { return count; }
    u32 size() { return sz(); }
    iterator begin() { return iterator(tail().next); }
    iterator end() { return iterator(&tail()); }
};

/* Dust quad: center, half size and opacity. */
struct M722Quad {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
    /* 0x0C */ f32 half;
    /* 0x10 */ f32 alpha;
};

template <class I, class Function> inline Function M722ForEach(I first, I last, Function function)
{
    for (; first != last; ++first) {
        function(*first);
    }
    return function;
}

/* Dust quad list object (vtable data_1A4). */
struct M722QuadList {
    /* 0x00 */ u8 head[0x18];
    /* 0x18 */ M722List<M722Quad> list;
    /* 0x24 */ s32 tex;
};

extern "C" void fn_1_7CF4(M722Quad &quad);
extern "C" void fn_1_8414(M722QuadList *self, Mtx mtx);
extern "C" void fn_1_82F8(M722QuadList *self);
#pragma cplusplus reset

asm void fn_1_8D28(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_8414
}

asm void fn_1_8D30(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_8128
}

asm void fn_1_A2E0(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_9AF8
}

asm void fn_1_A2E8(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_9430
}

asm void fn_1_16A38(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_169D8
}

asm void fn_1_16A40(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_16760
}

/* Member function pointer call stubs. */
asm void fn_1_135C0(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r3, r3, r0
    blt lbl_a
    lwzx r12, r3, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r3, r3, r0
lbl_a:
    mtctr r12
    bctr
}

asm void fn_1_135F4(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r4, r4, r0
    blt lbl_b
    lwzx r12, r4, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r4, r4, r0
lbl_b:
    mtctr r12
    bctr
}

asm void __ptmf_scall(...)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r3, r3, r0
    cmpwi r11, 0
    blt lbl_c
    lwzx r12, r3, r12
    lwzx r12, r12, r11
lbl_c:
    mtctr r12
    bctr
}

asm void fn_1_13650(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r4, r4, r0
    cmpwi r11, 0
    blt lbl_d
    lwzx r12, r4, r12
    lwzx r12, r12, r11
lbl_d:
    mtctr r12
    bctr
}
#pragma mpwc_relax on

M722GAME *fn_1_1094(M722GAME *thisP)
{
    u8 *root;
    u8 *owned;

    GameShell_ctor(&thisP->shell);
    fn_1_2D970(thisP->thread, 0x8000);
    thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_10;
    *(void **)thisP->thread = lbl_1_data_10 + 0x18;
    root = OpNew(0x118);
    if (root != 0) {
        root = fn_1_2DC(root);
    }
    owned = root;
    thisP->root = owned;
    fn_1_2E018(&thisP->timer, 0);
    fn_1_FD30(0);
    fn_1_25F80();
    lbl_1_bss_20 = lbl_1_rodata_38;
    lbl_1_bss_25 = 0;
    lbl_1_bss_24 = 0;
    return thisP;
}

#pragma dont_inline off
/* The root scene object of the game. */
static inline u8 *M722GameRoot(M722GAME *game)
{
    return game->root;
}

/* Per-frame update (shell vtable slot 0x10): resume the game thread, then run the frame counter. */
void fn_1_1220(M722GAME *thisP)
{
    u8 *root;

    ThreadResume(thisP->thread, 0);
    EngineUpdateB();
    root = M722GameRoot(thisP);
    if ((u8)fn_1_1692C((M784CAMMOTION *)(root + 0x50))) {
        fn_1_1433C(root + 0x6C, 1);
    } else {
        fn_1_142FC(root + 0x6C, 7);
    }
    if (lbl_1_bss_64 == 0) {
        lbl_1_bss_60 = 0;
        lbl_1_bss_64 = 1;
    }
    lbl_1_bss_20 = fn_1_1EB0((f32)++lbl_1_bss_60);
}
#pragma dont_inline reset

void fn_1_D58(u8 *root)
{
    if ((u8)fn_1_1692C(root + 0x50)) {
        fn_1_1433C(root + 0x6C, 1);
    } else {
        fn_1_142FC(root + 0x6C, 7);
    }
}

u8 *fn_1_1688(void)
{
    u8 *obj = OpNew(0x60);

    if (obj != 0) {
        s32 *pk = (s32 *)(lbl_1_bss_5C + 0xF4);
        s32 k = *pk;
        s32 k2 = k;

        obj = fn_1_6CE0(obj, lbl_1_bss_5C + 0xB8, 0x640017, k2);
    }
    return obj;
}

u8 *fn_1_1798(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)(thisP + 8) = lbl_1_data_278;
        fn_1_16438(thisP + 0x40, -1);
        if (thisP + 0x22 != 0) {
            fn_1_248FC((M784MODELREC *)(thisP + 0x22), -1);
        }
        if (thisP + 0x20 != 0) {
            fn_1_248FC((M784MODELREC *)(thisP + 0x20), -1);
        }
        fn_1_261C8((M739MODEL2 *)(thisP + 0x10), -1);
        fn_1_1D408(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

u8 *fn_1_1A3C(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)(thisP + 8) = lbl_1_data_13C;
        fn_1_1FCE4((M739DLCACHE *)(thisP + 0xA38), -1);
        if (thisP + 0x10 != 0) {
            if (thisP + 0x10 != 0) {
                fn_1_248FC((M784MODELREC *)(thisP + 0x10), -1);
            }
        }
        fn_1_1D408(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Root object (size 0x118): owns the camera setup, the background models and the per-player objects. */
u8 *fn_1_2DC(u8 *thisP)
{
    fn_1_1D474(thisP);
    *(s16 *)(thisP + 0x30) = -1;
    *(s16 *)(thisP + 0x32) = -1;
    *(s16 *)(thisP + 0x34) = -1;
    *(s16 *)(thisP + 0x36) = -1;
    *(s16 *)(thisP + 0x38) = -1;
    *(s16 *)(thisP + 0x3A) = -1;
    *(s16 *)(thisP + 0x3C) = -1;
    __construct_array(thisP + 0x3E, fn_1_1E4C, fn_1_1E58, 2, 3);
    __construct_array(thisP + 0x44, fn_1_1E4C, fn_1_1E58, 2, 3);
    __construct_array(thisP + 0x4A, fn_1_1E4C, fn_1_1E58, 2, 3);
    fn_1_166C8((M784CAMMOTION *)(thisP + 0x50), 0x640012, 7);
    fn_1_17C08(thisP + 0x90);
    *(s16 *)(thisP + 0xB8) = -1;
    fn_1_7F2C(thisP + 0xBC, 0x640023);
    *(s32 *)(thisP + 0xE4) = 0;
    *(s32 *)(thisP + 0xE8) = 0;
    *(s32 *)(thisP + 0xEC) = 0;
    *(s32 *)(thisP + 0xF0) = 0;
    *(s32 *)(thisP + 0xF4) = 0;
    *(s32 *)(thisP + 0xF8) = 0;
    *(s16 *)(thisP + 0xFC) = -1;
    __construct_array(thisP + 0x100, fn_1_1844, fn_1_171C, 4, 6);
    lbl_1_bss_5C = thisP;
    fn_1_2A7B8(OSGetTick());
    fn_1_20794();
    fn_1_12680();
    fn_1_1279C((s32 *)lbl_1_rodata_30, 2);
    Hu3DCameraCreate(7);
    Hu3DCameraReflectCreate(2, lbl_1_rodata_38, lbl_1_rodata_3C, lbl_1_rodata_38, lbl_1_rodata_40);
    fn_1_167F0((M784CAMMOTION *)(thisP + 0x50), 7);
    fn_1_4E0(thisP);
    fn_1_A80(thisP);
    fn_1_244DC((M739MODEL *)(thisP + 0xB8), 0x640018);
    fn_1_24944((M784MODELREC *)(thisP + 0xB8), 1);
    fn_1_2539C((M784MODELREC *)(thisP + 0xB8));
    return thisP;
}


#define M722_ROOT_DTOR_BODY(r) \
    delete (M722VOBJ *)lbl_1_bss_38; \
    fn_1_207D8(); \
    __destroy_arr((r) + 0x100, (void *)fn_1_171C, 4, 6); \
    if ((r) + 0xFC != 0) { \
        fn_1_248FC((M784MODELREC *)((r) + 0xFC), -1); \
    } \
    if ((r) + 0xF8 != 0) { \
        fn_1_5F14(*(struct M722RenderTex_s **)((r) + 0xF8), 1); \
    } \
    if ((r) + 0xF4 != 0) { \
        fn_1_5F14(*(struct M722RenderTex_s **)((r) + 0xF4), 1); \
    } \
    if ((r) + 0xF0 != 0) { \
        delete *(M722VOBJ **)((r) + 0xF0); \
    } \
    if ((r) + 0xEC != 0) { \
        delete *(M722VOBJ **)((r) + 0xEC); \
    } \
    if ((r) + 0xE8 != 0) { \
        delete *(M722VOBJ **)((r) + 0xE8); \
    } \
    if ((r) + 0xE4 != 0) { \
        delete *(M722VOBJ **)((r) + 0xE4); \
    } \
    fn_1_8128((struct M702ListOwner_s *)((r) + 0xBC), -1); \
    if ((r) + 0xB8 != 0) { \
        fn_1_248FC((M784MODELREC *)((r) + 0xB8), -1); \
    } \
    fn_1_16760((M784CAMMOTION *)((r) + 0x50), -1); \
    __destroy_arr((r) + 0x4A, (void *)fn_1_1E58, 2, 3); \
    __destroy_arr((r) + 0x44, (void *)fn_1_1E58, 2, 3); \
    __destroy_arr((r) + 0x3E, (void *)fn_1_1E58, 2, 3); \
    if ((r) + 0x3C != 0) { \
        fn_1_248FC((M784MODELREC *)((r) + 0x3C), -1); \
    } \
    if ((r) + 0x3A != 0) { \
        fn_1_248FC((M784MODELREC *)((r) + 0x3A), -1); \
    } \
    if ((r) + 0x38 != 0) { \
        fn_1_248FC((M784MODELREC *)((r) + 0x38), -1); \
    } \
    if ((r) + 0x36 != 0) { \
        fn_1_248FC((M784MODELREC *)((r) + 0x36), -1); \
    } \
    if ((r) + 0x34 != 0) { \
        fn_1_248FC((M784MODELREC *)((r) + 0x34), -1); \
    } \
    if ((r) + 0x32 != 0) { \
        fn_1_248FC((M784MODELREC *)((r) + 0x32), -1); \
    } \
    if ((r) + 0x30 != 0) { \
        fn_1_248FC((M784MODELREC *)((r) + 0x30), -1); \
    } \
    fn_1_1D584((void *)(r), -1);

#pragma dont_inline on
#pragma cplusplus on
extern "C" u8 *fn_1_DB0(u8 *self, s16 del)
{
    if (self != 0) {
        M722_ROOT_DTOR_BODY(self)
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

/* Owner of the root object: deletes it, then itself. */
extern "C" u8 **fn_1_1B4C(u8 **self, s16 del)
{
    if (self != 0) {
        u8 *r = *self;

        if (r != 0) {
            M722_ROOT_DTOR_BODY(r)
            OpDelete(r);
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset

/* Copies the frame buffer into a texture and clears the EFB to black. */
#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_5F68(GXTexObj *tex, u8 clear)
{
    GXBool doClear;

    GXSetTexCopySrc(0, 0, 640, 480);
    GXSetTexCopyDst(GXGetTexObjWidth(tex), GXGetTexObjHeight(tex), GXGetTexObjFmt(tex), GX_TRUE);
    if (clear != 0) {
        doClear = GX_TRUE;
    } else {
        doClear = GX_FALSE;
    }
    GXCopyTex(GXGetTexObjData(tex), doClear);
    GXPixModeSync();
    gxcolor::GXSetCopyClear(M722Color(0, 0, 0, 0), 0xFFFFFF);
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma cplusplus on
#pragma dont_inline off
/* fn_1_5F68 sits after this function in the original. */
namespace m722rt {
extern "C" void fn_1_5F68(GXTexObj *tex, u8 clear);
}
/* Render-target clear hook: black copy-clear color, then binds the texture. */
extern "C" void fn_1_FC(s32 a, s32 b, GXTexObj *tex)
{
    Hu3DFogClear();
    gxcolor::GXSetCopyClear(M722Color(0, 0, 0, 0), 0xFFFFFF);
    m722rt::fn_1_5F68(tex, 1);
}
#pragma dont_inline reset
#pragma cplusplus reset

void fn_1_1EC(void)
{
    HU3D_CAMERA *cam;

    Hu3DFogSet(lbl_1_rodata_28, lbl_1_rodata_2C, 255, 255, 255);
    cam = &Hu3DCamera[Hu3DCameraNo];
    GXSetFog(FogData.fogType, FogData.fogStart, FogData.fogEnd, cam->near, cam->far, FogData.fogColor);
}

void fn_1_27E8(u8 *thisP)
{
    fn_1_5CE4(thisP + 0x58, (f32)(180.0 * (atan2(*(f32 *)(thisP + 0x90), -*(f32 *)(thisP + 0x94)) / 3.141592653589793)), 1);
}

void fn_1_2DD4(u8 *thisP)
{
    switch (*(s32 *)(thisP + 0xA0)) {
    case 0:
        fn_1_16F54(*(u8 **)(thisP + 0x10) + 4, 0xB0000E, 10.0f, 0.0f, 0);
        break;
    case 1:
        fn_1_16F54(*(u8 **)(thisP + 0x10) + 4, 0xB00011, 10.0f, 0.0f, 0);
        break;
    }
    *(f32 *)(thisP + 0x84) = 0.0f;
    *(f32 *)(thisP + 0x88) = 0.0f;
    *(f32 *)(thisP + 0x8C) = 0.0f;
    *(s32 *)(thisP + 0xA8) = 0;
    *(u8 *)(thisP + 0x9C) = 1;
}

/* Pulls the object back inside a radius of 300 (on the xz plane) around the origin. */
void fn_1_3374(u8 *thisP)
{
    Vec d;
    f32 len;
    f32 mag;
    f32 limit = 300.0f;

    PSVECSubtract((Vec *)(thisP + 0x24), (Vec *)lbl_1_rodata_144, &d);
    d.y = 0.0f;
    mag = PSVECMag(&d);
    len = mag;
    if (!(len < limit)) {
        PSVECScale(&d, &d, (limit - len) / len);
        PSVECAdd(&d, (Vec *)(thisP + 0x24), (Vec *)(thisP + 0x24));
    }
}

void fn_1_59C0(u8 *thisP, Vec *dir)
{
    f32 mag;
    f32 len;

    dir->y = 0.0f;
    mag = PSVECMag(dir);
    len = mag;
    if (len > 1.0f) {
        PSVECScale(dir, dir, 1.0f / len);
        len = 1.0f;
    }
    *(f32 *)(thisP + 0x90) = dir->x;
    *(f32 *)(thisP + 0x94) = -dir->z;
    *(f32 *)(thisP + 0x98) = len;
}

/* Head of the COM steering object: its character and the summed steering force. */
typedef struct M722ComHead_s {
    /* 0x0 */ void *chr;
    /* 0x4 */ Vec force;
} M722COMHEAD;

void fn_1_5180(M722COMHEAD *thisP)
{
    thisP->force.x = 0.0f;
    thisP->force.y = 0.0f;
    thisP->force.z = 0.0f;
    {
        Vec zero = *(Vec *)lbl_1_rodata_168;
    }
    fn_1_5284((u8 *)thisP, 1.0f);
    fn_1_552C((u8 *)thisP, 1.0f);
    fn_1_59C0(thisP->chr, &thisP->force);
}

u8 *fn_1_5B18(u8 *thisP)
{
    *(f32 *)(thisP + 0) = 0.0f;
    *(f32 *)(thisP + 4) = 0.0f;
    *(f32 *)(thisP + 8) = 0.0f;
    fn_1_5CE4(thisP, lbl_1_rodata_1F0, 1);
    return thisP;
}

/* Turns the object at `this` (x, z at +0 / +8) to face `target`. */
void fn_1_5C4C(Vec *thisP, Vec *target, u8 flag)
{
    f32 ang = atan2(target->x - thisP->x, target->z - thisP->z);

    fn_1_5CE4(thisP, (f32)(lbl_1_rodata_1E8 * (ang / lbl_1_rodata_1E0)), flag);
}

void fn_1_A278(void)
{
    f64 k = lbl_1_rodata_500 * lbl_1_rodata_500;

    lbl_1_bss_A8 = (f32)(lbl_1_rodata_508 * (lbl_1_rodata_510 * k));
}

/* Render target texture (320x240 RGB565) used for the copy-out in fn_1_5F68. */
M722RENDERTEX *fn_1_5E54(M722RENDERTEX *thisP)
{
    u32 size = GXGetTexBufferSize(320, 240, 4, 0, 0);

    thisP->data = fn_1_1371C(size);
    GXInitTexObj(&thisP->obj, thisP->data, 320, 240, 4, 0, 0, 0);
    GXInitTexObjLOD(&thisP->obj, 1, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    return thisP;
}

M722RENDERTEX *fn_1_5F14(M722RENDERTEX *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_13800(thisP->data);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Ring object (vtable data_13C): a fan of 64 segments drawn with a display list. */
typedef struct M722RingObj_s {
    /* 0x000 */ u8 head[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ M784MODELREC model;
    /* 0x014 */ Vec pos[128];
    /* 0x614 */ HuVec2f uv[128];
    /* 0xA14 */ s32 unkA14;
    /* 0xA18 */ s32 unkA18;
    /* 0xA1C */ s32 texA;
    /* 0xA20 */ s32 texB;
    /* 0xA24 */ f32 unkA24;
    /* 0xA28 */ f32 unkA28;
    /* 0xA2C */ f32 unkA2C;
    /* 0xA30 */ f32 unkA30;
    /* 0xA34 */ f32 unkA34;
    /* 0xA38 */ M739DLCACHE dl;
} M722RINGOBJ;

#pragma dont_inline off
/* Converts turns to radians. */
static inline f64 M722TurnToRad(f64 turn)
{
    return fn_1_6C98(turn);
}

u8 *fn_1_6064(M722RINGOBJ *thisP, s32 a, s32 b, s32 c, s32 d)
{
    extern M739DLCACHE *fn_1_1FB88(M739DLCACHE *c, u32 size); /* another source file's */
    f32 ratio;
    s32 i;

    fn_1_1D32C(thisP, 3);
    fn_1_2457C(&thisP->model, fn_1_6684);
    thisP->vtbl = lbl_1_data_13C;
    thisP->unkA14 = a;
    thisP->unkA18 = d;
    thisP->texA = b;
    thisP->texB = c;
    fn_1_1FB88(&thisP->dl, 0x1000);
    fn_1_24E84(&thisP->model, thisP);
    fn_1_24D10(&thisP->model, 4);
    fn_1_24CD8(&thisP->model, 3);
    thisP->unkA2C = 0.0f;
    thisP->unkA30 = 0.0f;
    thisP->unkA34 = 0.0f;
    thisP->unkA24 = 0.0f;
    thisP->unkA28 = 0.0f;
    ratio = lbl_1_bss_80 / lbl_1_bss_84;
    for (i = 0; i < 0x40; i++) {
        f32 ang = M722TurnToRad(2.0 * (f64)i / 64.0);
        f32 s = sin(ang);
        f32 co = cos(ang);
        HuVec2f *uv0 = &thisP->uv[i * 2];
        HuVec2f *uv1 = &thisP->uv[i * 2 + 1];
        Vec *p0;
        Vec *p1;

        uv0->x = s * ratio;
        uv0->y = co * ratio;
        uv1->x = s;
        uv1->y = co;
        p0 = &thisP->pos[i * 2];
        p1 = &thisP->pos[i * 2 + 1];
        p0->x = (f64)(s * lbl_1_bss_80);
        p0->y = 0.0f;
        p0->z = (f64)(co * lbl_1_bss_80);
        p1->x = (f64)(s * lbl_1_bss_84);
        p1->y = 0.0f;
        p1->z = (f64)(co * lbl_1_bss_84);
    }
    DCStoreRangeNoSync(thisP->uv, 0x400);
    return (u8 *)thisP;
}
#pragma dont_inline reset


#pragma dont_inline off
/* Moves `cur` away from or toward `target` by a distance-dependent amount (only when far enough apart). */
static inline f32 M722AbsF(f32 x)
{
    if (x < lbl_1_rodata_64C) {
        return -x;
    }
    return x;
}

f32 fn_1_D7DC(f32 cur, f32 target, f32 unused, f32 scale, f32 gain, f32 range)
{
    f32 diff = cur - target;
    f32 dist = M722AbsF(diff);
    f32 k;

    if (dist < lbl_1_rodata_6E4) {
        return cur;
    }
    k = gain * (range - dist);
    if (diff > lbl_1_rodata_64C) {
        cur += k * scale;
    } else {
        cur -= k * scale;
    }
    return cur;
}
#pragma dont_inline reset

/* Deletes the old value of an owned object slot through its virtual destructor and stores the new one. */
#define M722_SLOT_SET(slot, val) \
    do { \
        void *tmp_ = (val); \
        if (*(void **)(slot) != tmp_) { \
            if (*(void **)(slot) != 0) { \
                M722_VDEL(*(void **)(slot)); \
            } \
            *(void **)(slot) = tmp_; \
        } \
    } while (0)

/* Root scene setup: models, render textures, camera layer callbacks, the player objects and the light. */


/* ---- operator new / delete on the free-list heap ---- */

void *OpNew(u32 size)
{
    void *p;

    if (lbl_1_bss_128 == 0) {
        fn_1_13488();
    }
    p = fn_1_13AE8(lbl_1_bss_128, size);
    p != 0 ? (void)0 : __msl_assertion_failed((char *)lbl_1_data_480, (char *)lbl_1_data_48C, 0x20);
    return p;
}

void *fn_1_1371C(u32 size)
{
    void *p;

    if (lbl_1_bss_128 == 0) {
        fn_1_13488();
    }
    p = fn_1_13AE8(lbl_1_bss_128, size);
    p != 0 ? (void)0 : __msl_assertion_failed((char *)lbl_1_data_480, (char *)lbl_1_data_48C, 0x20);
    return p;
}

void OpDelete(void *ptr)
{
    lbl_1_bss_128 != 0 ? (void)0 : __msl_assertion_failed((char *)lbl_1_data_494, (char *)lbl_1_data_48C, 0x26);
    fn_1_13948(lbl_1_bss_128, ptr);
}

void fn_1_13800(void *ptr)
{
    lbl_1_bss_128 != 0 ? (void)0 : __msl_assertion_failed((char *)lbl_1_data_494, (char *)lbl_1_data_48C, 0x26);
    fn_1_13948(lbl_1_bss_128, ptr);
}

/* Registers the two per-frame callbacks. */
void fn_1_362C(void)
{
    fn_1_1DBE8(0, (void (*)(void))fn_1_3668);
    fn_1_1DCF0(0, (void (*)(void))fn_1_3BA8);
}

void fn_1_207D8(void)
{
    SPRCACHE *cache;

    cache = (SPRCACHE *)lbl_1_bss_70;
    fn_1_20FC8(cache, 1);
}

void fn_1_ACD8(M784MODELREC *thisP)
{
    fn_1_24D10(thisP, 4);
    fn_1_24CD8(thisP, 1);
}

/* Countdown tick: returns 1 once the timer at +0x10 has run out. */
u8 fn_1_7C90(u8 *thisP)
{
    *(f32 *)(thisP + 0x10) = (f32)(*(f32 *)(thisP + 0x10) - lbl_1_rodata_350);
    if (*(f32 *)(thisP + 0x10) <= lbl_1_rodata_358) {
        return 1;
    }
    *(f32 *)(thisP + 0xC) = (f32)(*(f32 *)(thisP + 0xC) + lbl_1_rodata_360);
    return 0;
}

u8 *fn_1_A58C(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)(thisP + 8) = lbl_1_data_250;
        fn_1_1D408(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

u8 *fn_1_2615C(u8 *thisP, M784MODELREC *src)
{
    M722VEC *a;
    M722VEC *v;

    fn_1_24848((M784MODELREC *)((M722MODELREC *)thisP), src);
    a = (M722VEC *)((u8 *)thisP + 4);
    v = a;
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
    return thisP;
}

void fn_1_D200(u8 *thisP)
{
    f32 dt;

    switch (*(s32 *)(thisP + 0x15C)) {
    case 0:
        dt = lbl_1_bss_20 - *(f32 *)(thisP + 0x160);
        if (!(dt < lbl_1_rodata_6BC)) {
            *(u8 *)(thisP + 0x58) = 1;
            *(s32 *)(thisP + 0x15C) += 1;
            *(f32 *)(thisP + 0x160) = lbl_1_bss_20;
        }
        break;
    case 1:
        break;
    }
}

void fn_1_A7BC(u8 *thisP)
{
    Vec target;
    Quaternion rot;
    Vec axis;
    Vec *src;
    u8 *base;
    Vec *pos;

    base = (u8 *)lbl_1_bss_4C;
    pos = (Vec *)(base + 0x24);
    src = pos;
    target = *src;
    target.y = lbl_1_rodata_534;
    fn_1_23DF0(&axis, (Quaternion *)(thisP + 0x3C), 0x59);
    fn_1_24024(&rot, &axis, &target);
    PSQUATMultiply(&rot, (Quaternion *)(thisP + 0x3C), (Quaternion *)(thisP + 0x3C));
    fn_800A7FB0((Quaternion *)(thisP + 0x3C), (Quaternion *)(thisP + 0x3C));
}

void fn_1_DA80(u8 *thisP)
{
    f32 ang = atan2(*(f32 *)(thisP + 0x10), *(f32 *)(thisP + 0x18));

    *(f32 *)(thisP + 0x10) = lbl_1_bss_110 * sin(ang);
    *(f32 *)(thisP + 0x18) = lbl_1_bss_110 * cos(ang);
    ang = lbl_1_rodata_700 * ang;
    fn_1_24B84(*(M739MODEL **)(thisP + 0x94), ang);
    fn_1_24B84(*(M739MODEL **)(thisP + 0x98), ang);
    fn_1_24B84(*(M739MODEL **)(thisP + 0x9C), ang);
}

/* Sets the facing angle (degrees) and its direction vectors; `both` also updates the secondary pair at +0xC. */
#pragma dont_inline off
void fn_1_5CE4(u8 *thisP, f32 ang, u8 both)
{
    *(f32 *)(thisP + 0x28) = ang;
    fn_1_5A88(*(f32 *)(thisP + 0x28), (Vec *)(thisP + 0x18));
    if (both) {
        *(f32 *)(thisP + 0x24) = ang;
        fn_1_5A88(ang, (Vec *)(thisP + 0xC));
    }
}
#pragma dont_inline reset

#pragma dont_inline off
/* Every 100 frames picks a new random wobble amount and refreshes the "ready" flag of the owner. */
#pragma cplusplus on
extern "C" void fn_1_E63C(M722AIHELPER *self)
{
    if (++self->count == 100) {
        self->count = 0;
        self->owner->unk48 = fn_1_2A8CC(-1.0f, 1.0f);
        switch (self->level) {
        case 0:
            self->wait = fn_1_2A8CC(4.0f, 6.0f);
            break;
        case 1:
            self->wait = fn_1_2A8CC(2.0f, 4.0f);
            break;
        case 2:
            self->wait = fn_1_2A8CC(1.0f, 2.0f);
            break;
        case 3:
        default:
            self->wait = 0.0f;
            break;
        }
    }
    self->owner->ready = (self->owner->unk44 + self->wait) <= lbl_1_bss_20;
}
#pragma cplusplus reset

#pragma dont_inline on
/* Draw callback: loads the object's transformed position matrix and a texture matrix for the shadow projection. */
void fn_1_9118(u8 *thisP, Mtx view, Mtx base)
{
    Mtx m;
    Mtx s;
    f32 scale = (f32) * (f64 *)(thisP + 0x18);

    PSMTXTransApply(base, m, *(f32 *)(thisP + 0), *(f32 *)(thisP + 4), *(f32 *)(thisP + 8));
    PSMTXScale(s, scale, scale, scale);
    PSMTXConcat(m, s, m);
    PSMTXConcat(view, m, m);
    GXLoadPosMtxImm(m, 0);
    scale = scale * lbl_1_rodata_400;
    PSMTXScale(s, scale, scale, scale);
    PSMTXConcat(m, s, m);
    PSMTXConcat((MtxPtr)lbl_1_bss_AC, m, m);
    GXLoadTexMtxImm(m, 0x1E, GX_MTX3x4);
}

/* Per-frame orientation update: aim at the target while the aim flag is set, slerp, push to the model matrices. */
void fn_1_A934(u8 *thisP)
{
    Vec up;
    Vec axis;
    Quaternion rot;
    Vec target;
    MtxPtr mA;
    Vec *src;
    MtxPtr mB;
    M722STATE *st;
    Vec *cur;

    if (lbl_1_bss_24) {
        st = lbl_1_bss_4C;
        cur = &st->cur;
        src = cur;
        target = *src;
        target.y = lbl_1_rodata_534;
        fn_1_23DF0(&axis, (Quaternion *)(thisP + 0x3C), 0x59);
        fn_1_24024(&rot, &axis, &target);
        PSQUATMultiply(&rot, (Quaternion *)(thisP + 0x3C), (Quaternion *)(thisP + 0x3C));
        fn_800A7FB0((Quaternion *)(thisP + 0x3C), (Quaternion *)(thisP + 0x3C));
    }
    if (*(s32 *)(thisP + 0x6C) <= *(s32 *)(thisP + 0x68)) {
        C_QUATSlerp((Quaternion *)(thisP + 0x1C), (Quaternion *)(thisP + 0x2C), (Quaternion *)(thisP + 0x3C),
                    fn_1_AB14(fn_1_AB6C((M783RAMP *)(thisP + 0x68))));
    }
    mA = (MtxPtr)fn_1_24EA4(*(M784MODELREC **)(thisP + 0x5C));
    PSMTXQuat(mA, (Quaternion *)(thisP + 0x3C));
    mB = (MtxPtr)fn_1_24EA4(*(M784MODELREC **)(thisP + 0x60));
    PSMTXCopy(mA, mB);
    fn_1_23DF0(&up, (Quaternion *)(thisP + 0x3C), 0x59);
    fn_1_29258((M783PLANE *)(thisP + 0x4C), &up, (Vec *)lbl_1_rodata_518);
}

/* Per-frame update of a model that faces its movement direction and flips its flag when an animation ends. */
void fn_1_AEB4(u8 *thisP)
{
    f32 ang;
    f32 k;

    *(f32 *)(thisP + 0x24) = *(f32 *)(thisP + 0x30);
    *(f32 *)(thisP + 0x28) = *(f32 *)(thisP + 0x34);
    *(f32 *)(thisP + 0x2C) = *(f32 *)(thisP + 0x38);
    fn_1_257A8((M784MODELREC *)(thisP + 0x20), (char *)lbl_1_data_260, (Vec *)(thisP + 0x30));
    ang = atan2(*(f32 *)(thisP + 0x30) - *(f32 *)(thisP + 0x24), *(f32 *)(thisP + 0x38) - *(f32 *)(thisP + 0x2C));
    fn_1_24A64((M784MODELREC *)(thisP + 0x10), (Vec *)(thisP + 0x30));
    fn_1_24A64((M784MODELREC *)(thisP + 0x22), (Vec *)(thisP + 0x30));
    k = lbl_1_rodata_584 * ang;
    fn_1_24B84((M739MODEL *)(thisP + 0x10), k);
    fn_1_24B84((M739MODEL *)(thisP + 0x22), k);
    if (fn_1_25C48((M784MODELREC *)(thisP + 0x20))) {
        if (++*(s32 *)(thisP + 0x3C) & 1) {
            fn_1_24944((M784MODELREC *)(thisP + 0x20), 0x40000004);
        } else {
            fn_1_2497C((M784MODELREC *)(thisP + 0x20), 0x40000004);
        }
        fn_1_25AA0((M784MODELREC *)(thisP + 0x20), fn_1_2A8CC(lbl_1_rodata_57C, lbl_1_rodata_580), 1);
    }
}

/* Ring/arrow object bound to a model: hooks the model matrix callback fn_1_6FF4 and zeroes its state. */
u8 *fn_1_6CE0(u8 *thisP, M784MODELREC *src, s32 a, s32 b)
{
    s16 model;

    fn_1_1D32C(thisP, 4);
    *(void **)(thisP + 8) = lbl_1_data_154;
    fn_1_24848((M784MODELREC *)(thisP + 0x10), src);
    *(s32 *)(thisP + 0x14) = a;
    *(s32 *)(thisP + 0x18) = b;
    model = (s16)*(s16 *)(thisP + 0x10);
    Hu3DModelMatHookSet(model, (void *)fn_1_6FF4);
    fn_1_24D10((M784MODELREC *)(thisP + 0x10), 6);
    fn_1_24CD8((M784MODELREC *)(thisP + 0x10), 6);
    fn_1_2539C((M784MODELREC *)(thisP + 0x10));
    fn_1_24E84((M784MODELREC *)(thisP + 0x10), thisP);
    fn_1_2539C((M784MODELREC *)(thisP + 0x10));
    fn_1_2497C((M739MODEL *)(thisP + 0x10), 1);
    fn_1_24C58((M784MODELREC *)(thisP + 0x10), lbl_1_bss_88 / lbl_1_bss_8C);
    *(f32 *)(thisP + 0x20) = 0.0f;
    *(f32 *)(thisP + 0x24) = 0.0f;
    *(f32 *)(thisP + 0x28) = 0.0f;
    *(f32 *)(thisP + 0x44) = 0.0f;
    *(f32 *)(thisP + 0x48) = 0.0f;
    *(f32 *)(thisP + 0x4C) = 0.0f;
    *(f32 *)(thisP + 0x50) = 0.0f;
    *(f32 *)(thisP + 0x54) = 0.0f;
    *(f32 *)(thisP + 0x58) = 0.0f;
    *(f32 *)(thisP + 0x5C) = lbl_1_rodata_2D0;
    *(f32 *)(thisP + 0x3C) = lbl_1_rodata_2D4;
    *(f32 *)(thisP + 0x40) = 0.0f;
    *(u8 *)(thisP + 0x1C) = 0;
    return thisP;
}

#pragma dont_inline off
extern f32 lbl_1_rodata_578; /* 80.0f, passed as a non-literal */
/* Per-opponent marker object (dtor fn_1_1798): a model with two child models and a random animation speed. */
u8 *fn_1_AD18(u8 *thisP, M784MODELREC *src, s32 idx)
{
    extern void fn_1_244DC(M739MODEL *m, s32 dataNum); /* another source file's */

    fn_1_1D32C(thisP, 6);
    *(void **)(thisP + 8) = lbl_1_data_278;
    fn_1_2615C(thisP + 0x10, src);
    *(s16 *)(thisP + 0x20) = -1;
    *(s16 *)(thisP + 0x22) = -1;
    fn_1_161A4((M783BITNODE *)(thisP + 0x40), 0);
    fn_1_262F0((M739MODEL2 *)(thisP + 0x10), lbl_1_rodata_560, 5);
    fn_1_263B4((M739MODEL2 *)(thisP + 0x10), 0x64001B, 0x40000001);
    fn_1_2497C((M739MODEL *)(thisP + 0x10), 1);
    fn_1_24D10((M784MODELREC *)(thisP + 0x10), 4);
    fn_1_24CD8((M784MODELREC *)(thisP + 0x10), 1);
    fn_1_244DC((M739MODEL *)(thisP + 0x22), 0x640020 + idx /* GC addis: data number + idx */);
    fn_1_244DC((M739MODEL *)(thisP + 0x20), 0x640013 + idx);
    fn_1_24D10((M784MODELREC *)(thisP + 0x22), 4);
    fn_1_24CD8((M784MODELREC *)(thisP + 0x22), 1);
    fn_1_24D10((M784MODELREC *)(thisP + 0x20), 4);
    fn_1_24CD8((M784MODELREC *)(thisP + 0x20), 1);
    *(f32 *)(thisP + 0x40) = 0.0f;
    *(f32 *)(thisP + 0x44) = 0.0f;
    *(f32 *)(thisP + 0x48) = 0.0f;
    M722NodeRadiusSet((M783BITNODE *)(thisP + 0x40), lbl_1_rodata_578);
    fn_1_25AA0((M784MODELREC *)(thisP + 0x20), fn_1_2A8CC(0.1f, 0.7f), 1);
    *(s32 *)(thisP + 0x3C) = 0;
    return thisP;
}
#pragma dont_inline reset

/* Follow object for the opponent shot (dtor fn_1_A58C): holds two targets and an interpolation ramp. */
#pragma cplusplus on
extern "C" u8 *fn_1_A3E4(u8 *self, u8 *a, u8 *b)
{
    M783RAMP ramp;

    fn_1_1D32C((struct M784Obj_s *)self, 2);
    *(void **)(self + 8) = lbl_1_data_250;
    *(u8 **)(self + 0x5C) = a;
    *(u8 **)(self + 0x60) = b;
    *(s32 *)(self + 0x64) = 0;
    fn_1_AC4C((M783RAMP *)(self + 0x68), 0.0f, 0);
    {
        s32 frames = SecToFrames(1);

        *(s32 *)(self + 0x64) = frames;
    }
    *(f32 *)(self + 0x1C) = 0.0f;
    *(f32 *)(self + 0x20) = 0.0f;
    *(f32 *)(self + 0x24) = 0.0f;
    *(f32 *)(self + 0x28) = 1.0f;
    *(f32 *)(self + 0x2C) = 0.0f;
    *(f32 *)(self + 0x30) = 0.0f;
    *(f32 *)(self + 0x34) = 0.0f;
    *(f32 *)(self + 0x38) = 1.0f;
    *(f32 *)(self + 0x3C) = 0.0f;
    *(f32 *)(self + 0x40) = 0.0f;
    *(f32 *)(self + 0x44) = 0.0f;
    *(f32 *)(self + 0x48) = 1.0f;
    fn_1_AC4C(&ramp, 0.0f, 0);
    ((M783RAMP *)(self + 0x68))->total = ramp.total;
    ((M783RAMP *)(self + 0x68))->cur = ramp.cur;
    ((M783RAMP *)(self + 0x68))->value = ramp.value;
    ((M783RAMP *)(self + 0x68))->from = ramp.from;
    ((M783RAMP *)(self + 0x68))->to = ramp.to;
    ((M722VOBJ *)self)->start();
    return self;
}
#pragma cplusplus reset

/* Spawns a hit marker at the owner's position when its timer elapsed. */
void fn_1_CF7C(u8 *thisP)
{
    u8 *q;
    Vec dir;
    f32 k;
    Vec *src;
    u8 *marker;
    Vec *srcAlias;
    u8 *qAlias;

    if (!(*(f32 *)(thisP + 0x44) > lbl_1_bss_20)) {
        fn_1_8248(thisP + 0x10);
        srcAlias = (Vec *)(thisP + 0xF8);
        src = srcAlias;
        qAlias = thisP + 0x128;
        q = qAlias;
        dir.x = *(f32 *)((u8 *)src + 8);
        dir.y = *(f32 *)((u8 *)src + 0x18);
        dir.z = *(f32 *)((u8 *)src + 0x28);
        marker = fn_1_1688();
        k = lbl_1_rodata_6A0;
        PSVECScale(&dir, &dir, k);
        fn_1_6F6C(marker, (Vec *)q, &dir, lbl_1_rodata_6A4);
        *(f32 *)(thisP + 0x44) = lbl_1_rodata_6A8 + lbl_1_bss_20;
        fn_1_10EDC(1, 0x59B, (Vec *)(thisP + 0x10));
    }
}

void fn_1_D6F8(u8 *thisP, u8 *other)
{
    Vec rot = { 0.0f, 0.0f, 0.0f };
    u8 *pos = other + 0x20;

    CharEffectShoeHitCreate(4, (HuVecF *)pos, (HuVecF *)&rot);
    fn_1_29464(*(s32 **)(thisP + 0x74), 2, 0x18);
    *(f32 *)(thisP + 0x54) = (f32)(2.0 + lbl_1_bss_20);
    fn_1_AC90((M783RAMP *)(thisP + 0x60), SecToFrames(2), lbl_1_rodata_6E0, lbl_1_rodata_64C);
    fn_1_8248(thisP + 0x10);
    fn_1_10EDC(1, 0x59D, (Vec *)(thisP + 0x10));
}

#pragma dont_inline off
#pragma cplusplus on
namespace m722quad {
/* list.insert(position, value) and list.erase(position) */
extern "C" M722List<M722Quad>::iterator fn_1_8B0C(M722List<M722Quad> *self, const M722List<M722Quad>::iterator &position,
    const M722Quad &value);
extern "C" M722List<M722Quad>::iterator fn_1_8A84(M722List<M722Quad> *self, M722List<M722Quad>::iterator position);
}
/* The marker list object. */
static inline void *M722QuadListInstance(void) { return lbl_1_bss_6C; }
static inline M722QuadList *M722QuadListGet(void) { return (M722QuadList *)M722QuadListInstance(); }
static inline void M722QuadPushBack(M722List<M722Quad> *list, const M722Quad &value)
{
    m722quad::fn_1_8B0C(list, list->end(), value);
}

/* Adds a hit marker at `at` to the marker list. */
extern "C" void fn_1_8248(Vec *at)
{
    M722Quad part;

    *(Vec *)&part.x = *at;
    part.half = 100.0f;
    part.alpha = 1.0f;
    part.y = -90.0f;
    M722QuadPushBack(&M722QuadListGet()->list, part);
}
class __done_8248; /* instantiates the templates above */
#pragma cplusplus reset
#pragma dont_inline reset

/* Marker list owner (singleton lbl_1_bss_6C): base object, a model at +0x10 and the marker list at +0x18. */
u8 *fn_1_7F2C(u8 *thisP, s32 arg)
{
    u8 *b;
    u8 *sub;
    u8 *l1;
    u8 *l2;

    b = thisP;
    fn_1_1D32C(b, 3);
    fn_1_1F8C0((M784MODELREC *)(b + 0x10));
    *(void **)(b + 8) = lbl_1_data_1C8;
    *(void **)(b + 0x14) = lbl_1_data_1C8 + 0x10;
    sub = thisP + 0x18;
    if (sub != 0) {
        sub -= 0x18;
    }
    lbl_1_bss_6C = sub;
    *(void **)(thisP + 8) = lbl_1_data_1A4;
    *(void **)(thisP + 0x14) = lbl_1_data_1A4 + 0x10;
    l1 = thisP + 0x18;
    l2 = l1;
    fn_1_8CB8(l2);
    *(s32 *)(thisP + 0x24) = arg;
    fn_1_24D10((M784MODELREC *)(thisP + 0x10), 1);
    fn_1_24CD8((M784MODELREC *)(thisP + 0x10), 1);
    return thisP;
}

/* Lazily creates the input helper at +0xC4 (ctor body is fn_1_5130), otherwise refreshes it. */
#pragma dont_inline off
static u8 *M722HitInit(u8 *self, u8 *owner)
{
    s32 fn_1_29448(void *);

    u8 *p = self;

    *(u8 **)p = owner;
    *(s32 *)(p + 0x1C) = fn_1_29448(*(void **)(owner + 0x10));
    *(s32 *)(p + 0x20) = 0;
    return p;
}

#pragma dont_inline off
#pragma cplusplus on
namespace m722com {
extern "C" s32 fn_1_29448(void *chr); /* the level getter, seen here with an int result */
}
/* The COM steering object as a class. */
struct M722ComObj {
    /* 0x00 */ M722STATE *owner;
    /* 0x04 */ u8 body[0x18];
    /* 0x1C */ s32 level;
    /* 0x20 */ s32 count;
    M722ComObj(M722STATE *st) : owner(st), level(m722com::fn_1_29448(st->pl)), count(0) {}
};
/* The owning COM pointer of the controller. */
static inline M722ComObj *M722StateComGet(M722STATE *st) { return (M722ComObj *)st->com; }
static inline void M722StateComReset(M722STATE *st, M722ComObj *p)
{
    if (st->com != p) {
        OpDelete(st->com);
        st->com = p;
    }
}

/* Lazily creates the COM steering object, otherwise runs it (fn_1_5180). */
extern "C" void fn_1_591C(M722STATE *self)
{
    if (M722StateComGet(self) == 0) {
        M722StateComReset(self, new M722ComObj(self));
    } else {
        fn_1_5180((M722COMHEAD *)M722StateComGet(self));
    }
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset


/* Frees the value of every node of the callback map. */
void fn_1_20E54(u8 *m)
{
    M735LIT it;
    M735LIT end;
    M735LIT bt2;
    M735LIT et2;
    M735LIT bt1;
    M735LIT et1;
    M735LINK *head;
    void **pp;
    u8 *first;
    u8 *h2;
    u8 *head2;
    u8 *pv;

    head = (M735LINK *)(m + 4);
    first = (u8 *)head->next;
    bt1.node = first;
    bt2 = bt1;
    it = bt2;
    head2 = m + 4;
    h2 = head2;
    et1.node = h2;
    et2 = et1;
    end = et2;
    while (it.node != end.node) {
        pv = it.node + 8;
        pp = (void **)pv;
        OpDelete(*pp);
        it.node = *(u8 **)(it.node + 4);
    }
}

#pragma dont_inline off
#pragma cplusplus on
/* Fades a marker and grows it; true once it has faded out. */
static inline bool M722QuadStep(M722Quad *q)
{
    q->alpha = q->alpha - lbl_1_rodata_350;
    if (q->alpha <= lbl_1_rodata_358) {
        return 1;
    }
    q->half = q->half + lbl_1_rodata_360;
    return 0;
}

/* Ages every marker of the list and removes the expired ones. */
extern "C" void fn_1_82F8(M722QuadList *self)
{
    if (self->list.size()) {
        for (M722List<M722Quad>::iterator it = self->list.begin(); it != self->list.end();) {
            if (M722QuadStep(&*it)) {
                it = m722quad::fn_1_8A84(&self->list, it);
            } else {
                ++it;
            }
        }
    }
}
class __done_82F8; /* instantiates the templates above */
#pragma cplusplus reset
#pragma dont_inline reset

u8 *fn_1_9430(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)(thisP + 8) = lbl_1_data_20C;
        *(void **)(thisP + 0x14) = lbl_1_data_20C + 0x10;
        if (thisP + 0x1C != 0) {
            if (thisP + 0x1C != 0) {
                if (thisP + 0x1C != 0) {
                    u8 *hdr;
                    u8 *fv;
                    u8 *h2;
                    u8 *h;
                    u8 **pl;
                    u8 **pf;
                    u8 *last;
                    u8 *first;
                    u8 *out;

                    h = thisP + 0x20;
                    h2 = h;
                    last = h2;
                    pl = &last;
                    hdr = thisP + 0x20;
                    fv = *(u8 **)(hdr + 4);
                    first = fv;
                    pf = &first;
                    fn_1_9F24(&out, thisP + 0x1C, pf, pl);
                }
            }
        }
        if (thisP != 0) {
            *(void **)(thisP + 8) = lbl_1_data_1C8;
            *(void **)(thisP + 0x14) = lbl_1_data_1C8 + 0x10;
            fn_1_1F914((M784HOOK *)(thisP + 0x10), 0);
            fn_1_1D408(thisP, 0);
        }
        if (thisP != 0) {
            lbl_1_bss_68 = 0;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Clears one camera layer's callback map: frees every value, then resets the layer hook. */
void fn_1_20D50(u8 *map, s32 mask)
{
    /* Same shape as fn_1_23870: iterator objects in memory, then the register temps in the target's rank order. */
    M735LIT it;
    M735LIT end;
    M735LIT bt1;
    M735LIT et1;
    M735LIT endp;
    M735LIT firstp;
    u8 *res;
    u8 *val;
    u8 **hb;
    SPRPAIR *pv;
    SPRPAIR *pv2;
    M735LINK *f0;
    SPRPAIR *pk;
    u8 *first;
    u8 *e1;
    u8 *f1;
    u8 *e1b;
    u8 *e0;
    u8 *e0b;
    M735LIT *pe;
    M735LIT *pf;

    hb = (u8 **)(map + 0xC);
    first = *hb;
    bt1.node = first;
    it = bt1;
    e0 = map + 4;
    e1 = e0;
    et1.node = e1;
    end = et1;
    while (it.node != end.node) {
        pv = (SPRPAIR *)(it.node + 0xC);
        fn_1_20E54((u8 *)pv->val);
        pv2 = (SPRPAIR *)(it.node + 0xC);
        val = (u8 *)pv2->val;
        if (val != 0) {
            if (val != 0) {
                if (val != 0) {
                    e0b = val + 4;
                    e1b = e0b;
                    endp.node = e1b;
                    pe = &endp;
                    f0 = (M735LINK *)(val + 4);
                    f1 = (u8 *)f0->next;
                    firstp.node = f1;
                    pf = &firstp;
                    fn_1_210FC((u8 **)&res, val, (u8 **)pf, (u8 **)pe);
                }
            }
            OpDelete(val);
        }
        pk = (SPRPAIR *)(it.node + 0xC);
        Hu3DCameraLayerHookReset((s16)mask, (s16)pk->key);
        fn_1_19400((u8 **)&it);
    }
}

/* Clears every layer of the registry. */
void fn_1_20C6C(u8 *map)
{
    /* The iterators are one word objects in memory. */
    M735LIT it;
    M735LIT end;
    M735LIT bt1;
    M735LIT et1;
    u8 *val;
    u8 **hb;
    SPRPAIR *pk;
    SPRPAIR *pv;
    SPRPAIR *pv2;
    SPRNODE **q;
    SPRNODE **q2;
    u8 *first;
    u8 *e1;
    u8 *e0;
    u8 *q0;
    u8 *q20;

    hb = (u8 **)(map + 0xC);
    first = *hb;
    bt1.node = first;
    it = bt1;
    e0 = map + 4;
    e1 = e0;
    et1.node = e1;
    end = et1;
    while (it.node != end.node) {
        pk = (SPRPAIR *)(it.node + 0xC);
        pv = (SPRPAIR *)(it.node + 0xC);
        fn_1_20D50((u8 *)pv->val, 1 << pk->key);
        pv2 = (SPRPAIR *)(it.node + 0xC);
        val = (u8 *)pv2->val;
        if (val != 0) {
            if (val != 0) {
                q0 = val + 4;
                q = (SPRNODE **)q0;
                if (*q != 0) {
                    q20 = val + 4;
                    q2 = (SPRNODE **)q20;
                    fn_1_21C90((SPRCACHE *)val, *q2);
                }
            }
            OpDelete(val);
        }
        fn_1_19400((u8 **)&it);
    }
}

/* Shakes the three models at +0x94..+0x9C by a random vector whose size follows the ramp at +0x60. */
void fn_1_D074(u8 *thisP)
{
    f32 amp = fn_1_AB6C((M783RAMP *)(thisP + 0x60));
    Vec jitter;

    if (amp > lbl_1_rodata_64C) {
        f32 len;
        f32 scale;
        f32 k;
        f32 mag;

        jitter.x = fn_1_2A8CC(-amp, amp);
        jitter.y = fn_1_2A8CC(-amp, amp);
        jitter.z = fn_1_2A8CC(-amp, amp);
        mag = PSVECMag(&jitter);
        len = mag;
        if (len > amp) {
            scale = amp / len;
        } else {
            scale = lbl_1_rodata_6B8;
        }
        k = scale;
        PSVECScale(&jitter, &jitter, k);
        fn_1_24A64(*(M739MODEL **)(thisP + 0x94), &jitter);
        fn_1_24A64(*(M739MODEL **)(thisP + 0x98), &jitter);
        fn_1_24A64(*(M739MODEL **)(thisP + 0x9C), &jitter);
    } else {
        Vec zero = *(Vec *)lbl_1_rodata_6AC;

        fn_1_24A64(*(M739MODEL **)(thisP + 0x94), &zero);
        fn_1_24A64(*(M739MODEL **)(thisP + 0x98), &zero);
        fn_1_24A64(*(M739MODEL **)(thisP + 0x9C), &zero);
    }
}

/* Calls a member function pointer {adj, vidx, fn}: adjusts `this`, then goes through the vtable when vidx >= 0. */
static void M722_CallDelegate(u8 *obj, s32 *cb)
{
    void (*fn)(void *) = (void (*)(void *))cb[2];

    obj += cb[0];
    if (cb[1] >= 0) {
        u8 *vtbl = *(u8 **)(obj + (s32)fn);

        fn = *(void (**)(void *))(vtbl + cb[1]);
    }
    fn(obj);
}

#pragma dont_inline off
#pragma cplusplus on
namespace m722ai {
extern "C" s32 fn_1_29448(void *chr); /* the level getter, seen here with an int result */
}
/* The AI helper as a class. */
struct M722AiHelperObj {
    /* 0x00 */ M722AI *owner;
    /* 0x04 */ u8 pad4[0xC];
    /* 0x10 */ s32 level;
    /* 0x14 */ s32 count;
    /* 0x18 */ f32 wait;
    M722AiHelperObj(M722AI *ai) : owner(ai), level(m722ai::fn_1_29448(ai->pl)), count(0), wait(lbl_1_rodata_720) {}
};
/* The owning helper pointer of the AI. */
static inline M722AiHelperObj *M722AiHelperGet(M722AI *ai) { return (M722AiHelperObj *)ai->helper; }
static inline void M722AiHelperReset(M722AI *ai, M722AiHelperObj *p)
{
    if (ai->helper != p) {
        OpDelete(ai->helper);
        ai->helper = p;
    }
}

/* Lazily creates the helper at +0x5C, otherwise ticks it (fn_1_E63C). */
extern "C" void fn_1_E77C(M722AI *self)
{
    if (M722AiHelperGet(self) == 0) {
        M722AiHelperReset(self, new M722AiHelperObj(self));
    } else {
        fn_1_E63C((M722AIHELPER *)M722AiHelperGet(self));
    }
}
#pragma cplusplus reset
#pragma dont_inline on

/* Opponent per-frame update. */

#pragma dont_inline off
#pragma cplusplus on
/* The x axis (first column) of a matrix. */
static inline void M722MtxAxisX(Mtx m, Vec *out)
{
    out->x = m[0][0];
    out->y = m[1][0];
    out->z = m[2][0];
}

/* Eases the side speed (unk50) toward the stick input (unk48) and moves the object along its local x axis by it. */
extern "C" void fn_1_D898(M722AI *self)
{
    Vec v;
    f32 speed;

    M722MtxAxisX(M722TrackMtx(&self->trackA), &v);
    speed = fn_1_D7DC(self->unk50, self->unk48, 0.0f, 0.016666668f, 1.5f, 0.001f);
    self->unk50 = speed;
    M722VecScaleInto(&v, &v, speed * lbl_1_rodata_6F8);
    PSVECAdd(&v, &self->pos, &self->pos);
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
/* Controller state change: moving fast enough and the character motion allows it, so switch to state 1 (runs
 * the old state's exit and the new state's enter delegates). */

/* Controller move update. */

/* Hit reaction: spawns the shoe hit effect at the other object, remembers whether it came from the front
 * (dot of the move vector with the other's +0x2C vector), rumbles the pad and switches to state 2 unless already in it. */

/* Controller per-frame update: reads the stick (while input is enabled and not locked), runs the current state's
 * update delegate, integrates the move vector, pushes the position back onto the field plane (plane at the shot
 * object +0x4C: normal xyz, distance w), clamps it to the arena and refreshes the heading and model. */

#pragma dont_inline off
/* Wave amplitude of the water surface. */
static inline f64 M722WaveAmp(void)
{
    return 5.0;
}

/* Water surface update (vtable data_13C): sets the height of each of the 0x40 strip vertex pairs from a sine wave of
 * the running phase at +0xA24, uploads the vertices, then advances the two phases (+0xA24 wave, +0xA28 scroll, both
 * wrapped) and caches sin/cos of the scroll phase at +0xA2C / +0xA30. */
void fn_1_63A4(M722RINGOBJ *thisP)
{
    s32 i;
    f32 h;
    f32 scroll;
    f32 base = -80.0f;
    f32 ang;
    f32 s;
    f32 c;

    for (i = 0; i < 0x40; i++) {
        Vec *p0;
        Vec *p1;

        ang = M722TurnToRad(2.0 * (f64)i / 64.0);
        h = base + sin(16.0f * ang + thisP->unkA24) * M722WaveAmp();
        p0 = &thisP->pos[i * 2];
        p1 = &thisP->pos[i * 2 + 1];
        p0->y = h;
        p1->y = h;
    }
    DCStoreRangeNoSync(thisP->pos, 0x600);
    thisP->unkA24 += M722TurnToRad(lbl_1_rodata_230);
    if (thisP->unkA24 > M722TurnToRad(1.0)) {
        thisP->unkA24 -= M722TurnToRad(2.0);
    }
    thisP->unkA28 += M722TurnToRad(lbl_1_rodata_240);
    if (thisP->unkA28 > M722TurnToRad(1.0)) {
        thisP->unkA28 -= M722TurnToRad(2.0);
    }
    scroll = thisP->unkA28;
    s = sin(scroll);
    c = cos(scroll);
    thisP->unkA2C = s;
    thisP->unkA30 = c;
}
#pragma dont_inline reset


#pragma dont_inline off
#pragma cplusplus on
/* Thrown ring/arrow object (vtable data_154, built by fn_1_6CE0). */
struct M722RingShot {
    /* 0x00 */ M784OBJ base;
    /* 0x10 */ M784MODELREC model;
    /* 0x12 */ u8 unk12[0xA];
    /* 0x1C */ u8 done;
    /* 0x20 */ Vec pos;
    /* 0x2C */ Vec vel;
    /* 0x38 */ f32 unk38;
    /* 0x3C */ f32 scale;
    /* 0x40 */ f32 phase;
    /* 0x44 */ f32 unk44;
    /* 0x48 */ f32 unk48;
    /* 0x4C */ f32 unk4C;
    /* 0x50 */ Quaternion rot;
};

/* Defined in another source file of the original. */
namespace m722ring {
extern "C" void fn_1_24024(Quaternion *out, Vec *from, Vec *to);
}
static inline f32 M722VecLen(const Vec *v) { return PSVECMag(v); }
static inline void M722VecScaled(const Vec *src, Vec *dst, f32 scale) { PSVECScale(src, dst, scale); }
/* v += dir * scale, through a scratch vector. */
static inline void M722VecPush(Vec *v, const Vec *dir, Vec *tmp, f32 scale)
{
    M722VecScaled(dir, tmp, scale);
    PSVECAdd(tmp, v, v);
}
/* Bounce: adds the normal scaled by the (negated, damped) normal speed. */
static inline void M722VecBounce(Vec *vel, const Vec *normal, Vec *tmp, f32 vn)
{
    M722VecScaled(normal, tmp, vn * lbl_1_rodata_2E0);
    PSVECAdd(tmp, vel, vel);
}
static inline f64 M722Sq(f64 x) { return x * x; }
static inline void M722MtxFromQuat(Mtx m, const Quaternion *q) { PSMTXQuat(m, q); }
static inline void M722MtxScale(Mtx src, Mtx dst, f32 s) { PSMTXScaleApply(src, dst, s, s, s); }

/* Per-frame update of a thrown ring/arrow object. It dies (puffs dust with fn_1_954C and deletes itself) when
 * flagged done, when it flies out of the arena or when the game ends; otherwise it falls under gravity, bounces on
 * the field plane (bss_38 + 0x4C), splashes when it drops below the field outside the circle, tumbles around its
 * velocity and pulses its scale. */
extern "C" void fn_1_7034(M722RingShot *self)
{
    f32 dist;
    f32 pulse;
    f32 vn;
    f32 *plane;
    Vec spin;
    Vec burst;
    Vec corr;
    Vec axis;
    Quaternion turn;

    PSVECScale(&self->vel, &spin, lbl_1_rodata_2E0);
    spin.y = spin.y + lbl_1_rodata_2E4 * M722VecLen(&self->vel);
    if (self->done != 0 || M722VecLen(&self->pos) > lbl_1_bss_90 || lbl_1_bss_25) {
    die:
        PSVECScale(&self->vel, &burst, lbl_1_rodata_2CC);
        fn_1_954C(&self->pos, &burst, 0x3C);
        delete (M722VOBJ *)self;
        return;
    }
    self->scale = self->scale + lbl_1_rodata_2E8;
    if (self->scale > lbl_1_rodata_2D0) {
        self->scale = lbl_1_rodata_2D0;
    }
    self->vel.y = self->vel.y - lbl_1_rodata_2F0 * M722Sq(lbl_1_rodata_2D8);
    plane = M722PlaneOf(lbl_1_bss_38);
    if (fn_1_AA70(lbl_1_bss_38, &self->pos)) {
        dist = M722PlaneDist(plane, &self->pos);
        if (dist < lbl_1_bss_88) {
            vn = M722VecDot((Vec *)plane, &self->vel);
            M722VecBounce(&self->vel, (Vec *)plane, &corr, vn);
            dist = lbl_1_bss_88 - dist;
            M722VecPush(&self->pos, (Vec *)plane, &corr, dist);
            M722VecScaled((Vec *)plane, &corr, lbl_1_rodata_2F8);
        }
    } else if (self->pos.y - lbl_1_bss_88 < lbl_1_bss_94) {
        fn_1_10EDC(1, 0x59E, &self->pos);
        goto die;
    }
    PSVECAdd(&self->vel, &self->pos, &self->pos);
    fn_1_23DF0(&axis, (f32 *)&self->rot, 0x59);
    m722ring::fn_1_24024(&turn, &axis, &self->vel);
    PSQUATMultiply(&turn, &self->rot, &self->rot);
    fn_800A7FB0(&self->rot, &self->rot);
    M722MtxFromQuat(*fn_1_24EA4(&self->model), &self->rot);
    pulse = self->scale + lbl_1_rodata_300 * sin(self->phase);
    M722MtxScale(*fn_1_24EA4(&self->model), *fn_1_24EA4(&self->model), pulse);
    self->unk48 = self->unk48 - lbl_1_rodata_308;
    if (self->unk48 < lbl_1_rodata_2CC) {
        self->unk48 = self->unk48 + lbl_1_rodata_2D0;
    }
    fn_1_24A64((M739MODEL *)&self->model, &self->pos);
    self->phase = self->phase + M722DegToRad(lbl_1_rodata_310);
    if (self->phase > fn_1_7C78(lbl_1_rodata_2D0)) {
        self->phase = self->phase - fn_1_7C78(lbl_1_rodata_2E4);
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
/* Emits the four vertices of a flat white quad (position, color with alpha = 255 * this[0x10], texcoord 0/1) centered at
 * (x, y, z) = this[0..2] with half size this[3]; the caller has already done GXBegin. */
#pragma cplusplus on
extern "C" void fn_1_7CF4(M722Quad &quad)
{
    f32 x0 = quad.x - quad.half;
    f32 x1 = quad.x + quad.half;
    f32 y = quad.y;
    f32 z0 = quad.z - quad.half;
    f32 z1 = quad.z + quad.half;
    u8 a = (u8)(lbl_1_rodata_368 * quad.alpha);

    GXPosition3f32(x0, y, z0);
    GXColor4u8(255, 255, 255, a);
    GXWGFifo.u8 = 0;
    GXWGFifo.u8 = 0;
    GXPosition3f32(x1, y, z0);
    GXColor4u8(255, 255, 255, a);
    GXWGFifo.u8 = 1;
    GXWGFifo.u8 = 0;
    GXPosition3f32(x1, y, z1);
    GXColor4u8(255, 255, 255, a);
    GXWGFifo.u8 = 1;
    GXWGFifo.u8 = 1;
    GXPosition3f32(x0, y, z1);
    GXColor4u8(255, 255, 255, a);
    GXWGFifo.u8 = 0;
    GXWGFifo.u8 = 1;
}
#pragma cplusplus reset
#pragma dont_inline on

/* Material hook of the ring/arrow model (called as hook(drawObj, material) through fn_1_6FF4): sets up a projected
 * shadow texture (tex unit 0, tint 0xAABEFF40, indirect-warped by a second texture scrolled by the holder's +0x44
 * vector) and applies the light settings. `holder` is the object stored at the model's +0x120. */
/* The three arguments of the ring's material hook. */
typedef struct M722RingHolder_s {
    /* 0x00 */ u8 head[0x14];
    /* 0x14 */ s32 anim;
    /* 0x18 */ GXTexObj *tex;
    /* 0x1C */ u8 unk1C[0x28];
    /* 0x44 */ Vec scroll;
} M722RINGHOLDER;
typedef struct M722DrawObj_s {
    /* 0x00 */ HU3D_MODEL *model;
    /* 0x04 */ u8 unk4[8];
    /* 0x0C */ Mtx mtx;
} M722DRAWOBJ;
typedef struct M722MatInfo_s {
    /* 0x00 */ u8 head[0x14];
    /* 0x14 */ f32 light;
} M722MATINFO;
#pragma dont_inline off
#pragma cplusplus on
/* Defined in another source file of the original. */
namespace m722mat {
extern "C" void fn_1_1FB2C(GXTexObj *tex, GXTexMapID id);
}
extern "C" void fn_1_75A4(M722RINGHOLDER *holder, M722DRAWOBJ *drawObj, M722MATINFO *mat)
{
    Mtx proj;
    Mtx scroll;
    HU3D_CAMERA *cam;

    m722mat::fn_1_1FB2C(holder->tex, GX_TEXMAP0);
    fn_1_12968(holder->anim, 0, 1, 1, 1);
    GXSetZMode(1, GX_LESS, 1);
    GXSetNumTexGens(2);
    GXSetNumTevStages(1);
    cam = &Hu3DCamera[Hu3DCameraNo];
    C_MTXLightPerspective(proj, cam->fov, cam->aspect, lbl_1_rodata_330, lbl_1_rodata_334, lbl_1_rodata_330, lbl_1_rodata_330);
    PSMTXConcat(proj, drawObj->mtx, proj);
    GXLoadTexMtxImm(proj, GX_TEXMTX1, GX_MTX3x4);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_POS, GX_TEXMTX1, GX_FALSE, GX_PTIDENTITY);
    gxcolor::GXSetTevColor(GX_TEVREG0, M722Color(0xAA, 0xBE, 0xFF, 0x40));
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetNumIndStages(1);
    PSMTXScale(scroll, lbl_1_rodata_2D4, lbl_1_rodata_2D4, lbl_1_rodata_2D4);
    PSMTXTransApply(scroll, scroll, holder->scroll.x, holder->scroll.y, holder->scroll.z);
    GXLoadTexMtxImm(scroll, GX_TEXMTX0, GX_MTX2x4);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD1, GX_TEXMAP1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetTevIndWarp(GX_TEVSTAGE0, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_0);
    GXSetIndTexMtx(GX_ITM_0, lbl_1_rodata_318, -1);
    Hu3DMatLightSet(drawObj->model, 0, mat->light);
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
/* Draw hook of the dust/spray quad list (vtable data_1A4): draws every quad of the list as alpha-blended white
 * GX quads. */
extern "C" void fn_1_8414(M722QuadList *self, Mtx mtx)
{
    if (self->list.size()) {
        GXLoadPosMtxImm(mtx, 0);
        fn_1_12968(self->tex, 0, 0, 1, 1);
        GXSetCullMode(GX_CULL_NONE);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
        GXSetZCompLoc(1);
        GXSetZMode(0, GX_LEQUAL, 0);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetNumTexGens(1);
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
        GXClearVtxDesc();
        GXSetVtxDescv(lbl_1_rodata_378);
        GXSetVtxAttrFmtv(GX_VTXFMT0, lbl_1_rodata_398);
        GXBegin(GX_QUADS, GX_VTXFMT0, self->list.size() * 4);
        M722ForEach(self->list.begin(), self->list.end(), fn_1_7CF4);
    }
}
class __done_8414; /* instantiates the templates above */
#pragma cplusplus reset
#pragma dont_inline on

#pragma dont_inline off
#pragma cplusplus on
/* Dust particle: position, velocity and size. */
struct M722Dust {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec vel;
    /* 0x18 */ f64 size;
};

/* Moves the particle back onto the plane. */
static inline void M722DustLift(M722Dust *d, f32 *plane)
{
    f32 depth = M722PlaneDist(plane, &d->pos);
    Vec lift;

    PSVECScale((Vec *)plane, &lift, -depth);
    PSVECAdd(&d->pos, &lift, &d->pos);
}
/* Moves the particle away from the plane by `dist`. */
static inline void M722DustPush(M722Dust *d, f32 *plane, Vec *tmp, f32 dist)
{
    PSVECScale((Vec *)plane, tmp, dist);
    PSVECAdd(tmp, &d->pos, &d->pos);
}
/* Reflects the velocity on the plane. */
static inline void M722DustBounce(M722Dust *d, f32 *plane, Vec *tmp)
{
    f32 vn = M722VecDot((Vec *)plane, &d->vel);

    M722VecScaled((Vec *)plane, tmp, vn * lbl_1_rodata_3E0);
    PSVECAdd(tmp, &d->vel, &d->vel);
}

/* Steps one dust particle: falls under gravity (bss_A8), bounces off the field plane (bss_38 + 0x4C) while inside
 * the circle, and shrinks by 1% per frame. Returns true once the particle is dead (size below 1) or has fallen
 * below y = -90. */
extern "C" bool fn_1_8EAC(M722Dust *self)
{
    Vec push;
    f32 *plane;
    f32 dist;

    PSVECAdd(&self->vel, &self->pos, &self->pos);
    self->vel.y = self->vel.y - lbl_1_bss_A8;
    plane = M722PlaneOf(lbl_1_bss_38);
    if (fn_1_AA70(lbl_1_bss_38, &self->pos)) {
        dist = M722PlaneDist(plane, &self->pos);
        if (dist < self->size) {
            M722DustLift(self, plane);
            M722DustPush(self, plane, &push, self->size);
            M722DustBounce(self, plane, &push);
            PSVECScale(&self->vel, &self->vel, lbl_1_rodata_3E4);
        }
    }
    self->size = self->size * lbl_1_rodata_3E8;
    if (self->size < lbl_1_rodata_3F0) {
        return 1;
    }
    return self->pos.y < lbl_1_rodata_3F8;
}
#pragma cplusplus reset

#pragma cplusplus on
/* The dust particle list object (the marker list owner): base, hook, texture, then the particle list. */
struct M722DustList {
    /* 0x00 */ u8 head[0x18];
    /* 0x18 */ GXTexObj *tex;
    /* 0x1C */ M722List<M722Dust> list;
};
namespace m722dust {
/* list.erase(position): the iterator is passed by value. */
extern "C" M722List<M722Dust>::iterator fn_1_A000(M722List<M722Dust> *self, M722List<M722Dust>::iterator position);
}

/* Steps every particle of the list and erases the dead ones. */
extern "C" void fn_1_97D4(M722DustList *self)
{
    if (self->list.size()) {
        for (M722List<M722Dust>::iterator it = self->list.begin(); it != self->list.end();) {
            if (fn_1_8EAC(&*it)) {
                it = m722dust::fn_1_A000(&self->list, it);
            } else {
                ++it;
            }
        }
    }
}
class __done_97D4; /* instantiates the templates above */
#pragma cplusplus reset

#pragma cplusplus on
namespace m722dust {
/* list.insert(position, value) */
extern "C" M722List<M722Dust>::iterator fn_1_A088(M722List<M722Dust> *self, const M722List<M722Dust>::iterator &position,
    const M722Dust &value);
}
/* The dust particle list object, if it exists. */
static inline M722DustList *M722DustListGet(void) { return (M722DustList *)lbl_1_bss_68; }
static inline void M722DustPushBack(M722List<M722Dust> *list, const M722Dust &value)
{
    m722dust::fn_1_A088(list, list->end(), value);
}
/* Particle size for a random factor. */
static inline f32 M722DustScale(f32 r) { return lbl_1_rodata_41C * r; }
static inline f64 M722DustSizeOf(f32 r) { return M722DustScale(r); }

/* Spawns `count` dust particles near `origin` (within a 40 unit ball), each with the base velocity `vel` plus a random
 * jitter (always a little upward), into the particle list of the object in bss_68. */
extern "C" void fn_1_954C(Vec *origin, Vec *vel, s32 count)
{
    M722DustList *obj = M722DustListGet();

    if (obj != 0) {
        f32 jitter = lbl_1_rodata_404;

        for (s32 i = 0; i < count; i++) {
            Vec v = *vel;

            v.x += fn_1_2A8CC(-jitter, jitter);
            v.y += fn_1_2A8CC(jitter, lbl_1_rodata_408 * jitter);
            v.z += fn_1_2A8CC(-jitter, jitter);
            f32 big = lbl_1_rodata_40C;
            Vec dir;

            dir.x = fn_1_2A8CC(-big, big);
            dir.y = fn_1_2A8CC(-big, big);
            dir.z = fn_1_2A8CC(-big, big);
            f32 len = M722VecLen(&dir);
            f32 k = (len > big) ? big / len : lbl_1_rodata_410;
            PSVECScale(&dir, &dir, k);
            PSVECAdd(origin, &dir, &dir);
            M722Dust part;

            part.pos = dir;
            part.vel = v;
            f32 r = fn_1_2A8CC(lbl_1_rodata_414, lbl_1_rodata_418);
            part.size = M722DustSizeOf(r);
            M722DustPushBack(&obj->list, part);
        }
    }
}
class __done_954C; /* instantiates the templates above */
#pragma cplusplus reset

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
/* Defined in another source file of the original. */
namespace m722dust {
extern "C" void fn_1_1FB2C(GXTexObj *tex, GXTexMapID id);
}
/* Draw hook of the particle list (vtable data_20C): per particle builds the position matrix (view * translate *
 * scale) and a projective texture matrix, then draws it with fn_1_9E70 (setup in fn_1_9D04). */
extern "C" void fn_1_9AF8(M722DustList *self, Mtx view)
{
    Mtx viewT;
    Mtx scaleM;
    Mtx m;

    if (self->list.size()) {
        fn_1_9D04((u8 *)self);
        m722dust::fn_1_1FB2C(self->tex, GX_TEXMAP0);
        HU3D_CAMERA *cam = &Hu3DCamera[Hu3DCameraNo];
        C_MTXLightPerspective(lbl_1_bss_AC, cam->fov, cam->aspect, lbl_1_rodata_400, lbl_1_rodata_420, lbl_1_rodata_400, lbl_1_rodata_400);
        GXSetNumTexGens(1);
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_POS, GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
        PSMTXTranspose(view, viewT);
        for (M722List<M722Dust>::iterator it = self->list.begin(), end = self->list.end(); it != end; ++it) {
            M722Dust &part = *it;
            f32 size = part.size;

            PSMTXTransApply(viewT, m, part.pos.x, part.pos.y, part.pos.z);
            PSMTXScale(scaleM, size, size, size);
            PSMTXConcat(m, scaleM, m);
            PSMTXConcat(view, m, m);
            GXLoadPosMtxImm(m, 0);
            size = size * lbl_1_rodata_400;
            PSMTXScale(scaleM, size, size, size);
            PSMTXConcat(m, scaleM, m);
            PSMTXConcat(lbl_1_bss_AC, m, m);
            GXLoadTexMtxImm(m, GX_TEXMTX0, GX_MTX3x4);
            fn_1_9E70((u8 *)self);
        }
    }
}
class __done_9AF8; /* instantiates the templates above */
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
static inline f32 M722VecSqDist(const Vec *a, const Vec *b) { return PSVECSquareDistance(a, b); }
static inline f32 M722SqRef(const f32 &x) { return x * x; }
/* Radius of the round field. */
static inline f32 M722ArenaRadius(void) { return 375.0f; }

/* True if `pos` lies inside the circle of radius 375 around the field center (rodata_518). */
extern "C" bool fn_1_AA70(void *unused, Vec *pos)
{
    f32 distSq = M722VecSqDist(pos, (Vec *)lbl_1_rodata_518);

    return distSq < M722SqRef(M722ArenaRadius());
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline on

#pragma dont_inline on
/* Registers a layer callback record: holder is map<camera, map<layer, list<record *>>>; creates the missing inner
 * map / list on the way and appends `rec` to the list. */
void fn_1_208B0(SPRCACHE *holder, s32 cam, s32 layer, void *rec)
{
    /* Objects that live in memory: the insert results and pairs, the iterators (one word each) and the list
     * constructor's argument copy. */
    EVINS ins;
    SPRPAIR pair;
    EVINS ins2;
    SPRPAIR pair2;
    M735LIT itc;
    M735LIT itc2;
    SPRNODE *it;
    M735LIT e2;
    SPRNODE *it2;
    M735LIT g2;
    M735LIT v;
    M735LIT pos;
    u8 *out;
    SPRCACHE *inner;
    u8 *list;
    SPRCACHE *n;
    u8 *l;
    SPRCACHE *a;
    u8 *a2;
    u8 *lcopy;
    SPRPAIR *p;
    SPRPAIR *p2;
    SPRCACHE *built;
    u8 *built2;
    SPRCACHE *ic2;
    SPRCACHE *i2;
    SPRCACHE *ic3;
    /* These seven have no register left and spill. */
    u8 *e1;
    u8 *g1;
    u8 *f2;
    u8 *e0;
    u8 *g0;
    u8 *f1;
    u8 *ppos;
    u8 c2;
    u8 c1;

    fn_1_21478(&it, holder, &cam);
    itc.node = (u8 *)it;
    e0 = (u8 *)&holder->root;
    e1 = e0;
    e2.node = e1;
    if (itc.node == e2.node) {
        n = OpNew(0x10);
        if (n != 0) {
            a = n;
            fn_1_22250(a, &c1, &c2);
            built = a;
            n = built;
        }
        inner = n;
        pair.key = cam;
        pair.val = (ANIMDATA *)inner;
        fn_1_21AFC(&ins, (EVMAP *)holder, (EVPAIR *)&pair);
    } else {
        p = &((SPRNODE *)itc.node)->pair;
        inner = (SPRCACHE *)p->val;
    }
    i2 = inner;
    fn_1_21584(&it2, i2, &layer);
    itc2.node = (u8 *)it2;
    ic3 = inner;
    g0 = (u8 *)&ic3->root;
    g1 = g0;
    g2.node = g1;
    if (itc2.node == g2.node) {
        l = OpNew(0xC);
        if (l != 0) {
            a2 = l;
            v.node = a2;
            fn_1_2134C(v.node);
            built2 = a2;
            l = built2;
        }
        list = l;
        pair2.key = layer;
        pair2.val = (ANIMDATA *)list;
        ic2 = inner;
        fn_1_220FC(&ins2, (EVMAP *)ic2, (EVPAIR *)&pair2);
    } else {
        p2 = &((SPRNODE *)itc2.node)->pair;
        list = (u8 *)p2->val;
    }
    (void)list; // MATCH HACK
    lcopy = list;
    f1 = lcopy + 4;
    f2 = f1;
    pos.node = f2;
    ppos = (u8 *)&pos;
    fn_1_211D8((M735LISTNODE **)&out, (M735LIST *)lcopy, (M735LISTNODE **)ppos, (s32 *)&rec);
}

/* Camera layer hook: calls every callback record registered for the current camera and this layer as
 * fn(cameraNo, layer, arg). */
void fn_1_20AFC(s16 layer)
{
    /* Objects in memory: the iterators (one word each), the two find results and the two keys. */
    M735LIT itc;
    M735LIT itc2;
    M735LIT cur;
    M735LIT end;
    SPRNODE *it;
    s32 cam;
    M735LIT e2;
    SPRNODE *it2;
    s32 key;
    M735LIT g2;
    M735LIT bt2;
    M735LIT et2;
    M735LIT bt1;
    M735LIT et1;
    M735LAYERHOOK *r;
    SPRCACHE *holder;
    SPRCACHE *inner;
    u8 *list;
    SPRPAIR *p;
    SPRPAIR *p2;
    M735LINK *h;
    M735LAYERHOOK **pp;
    u8 *e1;
    u8 *g1;
    u8 *b;
    u8 *n1;
    void *t1;
    void *t2;
    u8 *e0;
    u8 *g0;
    u8 *n0;
    u8 *pv;

    t1 = lbl_1_bss_70;
    t2 = t1;
    holder = (SPRCACHE *)t2;
    cam = Hu3DCameraNo;
    fn_1_21478(&it, holder, &cam);
    itc.node = (u8 *)it;
    e0 = (u8 *)&holder->root;
    e1 = e0;
    e2.node = e1;
    if (itc.node != e2.node) {
        p = &((SPRNODE *)itc.node)->pair;
        inner = (SPRCACHE *)p->val;
        key = layer;
        fn_1_21584(&it2, inner, &key);
        itc2.node = (u8 *)it2;
        g0 = (u8 *)&inner->root;
        g1 = g0;
        g2.node = g1;
        if (itc2.node != g2.node) {
            p2 = &((SPRNODE *)itc2.node)->pair;
            list = (u8 *)p2->val;
            h = (M735LINK *)(list + 4);
            b = (u8 *)h->next;
            bt1.node = b;
            bt2 = bt1;
            cur = bt2;
            n0 = list + 4;
            n1 = n0;
            et1.node = n1;
            et2 = et1;
            end = et2;
            while (cur.node != end.node) {
                pv = cur.node + 8;
                pp = (M735LAYERHOOK **)pv;
                r = *pp;
                r->fn(Hu3DCameraNo, layer, r->arg);
                cur.node = (u8 *)((M735LINK *)cur.node)->next;
            }
        }
    }
}

#pragma optimization_level reset
#pragma dont_inline reset

/* Registers controller state `id` (name + update / enter / exit member functions) in the FSM map at +0xAC. */
void fn_1_22DC(u8 *thisP, s32 id, char *name, M739PTMF *update, M739PTMF *enter, M739PTMF *exit)
{
    M739RSTATE st = lbl_1_rodata_C4;
    M739RSTATE *dst;
    M739RSTATE *d2;

    st.name = name;
    st.update = *update;
    st.enter = *enter;
    st.exit = *exit;
    dst = &fn_1_4204((M739FSMMAP *)(thisP + 0xAC), &id)->val;
    d2 = dst;
    d2->name = st.name;
    d2->update = st.update;
    d2->enter = st.enter;
    d2->exit = st.exit;
}


/* Same as fn_1_22DC for the second FSM (map at +0x148). */
void fn_1_CA18(u8 *thisP, s32 id, char *name, M739PTMF *update, M739PTMF *enter, M739PTMF *exit)
{
    M739RSTATE st = lbl_1_rodata_66C;
    M739RSTATE *dst;
    M739RSTATE *d2;

    st.name = name;
    st.update = *update;
    st.enter = *enter;
    st.exit = *exit;
    dst = &fn_1_DC68((M739FSMMAP *)(thisP + 0x148), &id)->val;
    d2 = dst;
    d2->name = st.name;
    d2->update = st.update;
    d2->enter = st.enter;
    d2->exit = st.exit;
}

/* Same as fn_1_288C for the second FSM (map +0x148, state +0x158, enter time +0x160). */
#pragma cplusplus on
extern "C" void fn_1_CB6C(M722AI *self, s32 id)
{
    REGITER it;
    REGITER found;
    M739RSTATE *st;
    M739FSMPAIR *pp;
    M722PTMFN fe;
    M722PTMFN fn;

    fn_1_DDD0((SPRNODE **)&found, (SPRCACHE *)&self->fsm, &id);
    it = found;
    if (self->state >= 0) {
        st = &fn_1_DC68(&self->fsm, &self->state)->val;
        fe = *(M722PTMFN *)&st->exit;
        (((M722PtmfObj *)self)->*fe)();
    }
    pp = (M739FSMPAIR *)&it.n->pair;
    fn = *(M722PTMFN *)&pp->val.enter;
    self->enterTime = lbl_1_bss_20;
    (((M722PtmfObj *)self)->*fn)();
    self->state = id;
}
#pragma cplusplus reset

/* Pushes the object away from the four player positions (inverse-power repulsion from fn_1_57B4), capped to
 * `limit` per call, and adds the result to the drift vector at +4. this+0 = the character object (position +0x24). */
void fn_1_5284(u8 *thisP, f32 limit)
{
    M739SVEC pts;
    M739SVEC *t;
    M739SVEC *p;
    Vec acc;
    f32 scale;
    f32 m0;
    f32 mag;
    f32 s0;
    void *d;

    if (limit <= 0.0f) {
        return;
    }
    t = &pts;
    p = t;
    p->unk0 = 0;
    p->count = 0;
    p->data = 0;
    fn_1_6E98((M739SVEC *)&pts);
    acc = *(Vec *)lbl_1_rodata_17C;
    fn_1_57B4(&acc, &pts, (Vec *)(*(u8 **)thisP + 0x24));
    m0 = PSVECMag(&acc);
    mag = m0;
    if (mag > limit) {
        s0 = limit / mag;
    } else {
        s0 = 1.0f;
    }
    scale = s0;
    PSVECScale(&acc, &acc, scale);
    PSVECScale(&acc, &acc, 1.0f);
    PSVECAdd(&acc, (Vec *)(thisP + 4), (Vec *)(thisP + 4));
    if (pts.data != 0) {
        d = pts.data;
        OpDelete(d);
    }
}

/* Pushes the object back toward the arena centre: a tangential (rotated 20 degrees) force that grows as the
 * object nears the 280 unit boundary, capped to `limit`, added to the drift vector at +4. */
void fn_1_552C(u8 *thisP, f32 limit)
{
    Vec d;
    Mtx rot;
    Vec *p;
    f32 radius;
    f64 force;
    f32 scale;
    f32 m0;
    f64 f0;
    f32 m1;
    f32 dist;
    f64 inset;
    f32 mag;
    f32 s0;

    if (limit <= 0.0f) {
        return;
    }
    radius = 280.0f;
    p = (Vec *)(*(u8 **)thisP + 0x24);
    PSVECSubtract(p, (Vec *)lbl_1_rodata_188, &d);
    d.y = 0.0f;
    m0 = PSVECMag(&d);
    dist = m0;
    inset = radius - dist;
    if (inset < 0.01) {
        inset = 0.01;
    }
    f0 = -0.0 / pow(inset / 100.0, 0.0) + 0.05 / pow(inset / 100.0, 3.0);
    force = f0;
    PSMTXRotRad(rot, 'Y', 0.34906584f);
    PSMTXMultVec(rot, &d, &d);
    PSVECScale(&d, &d, -force / dist);
    m1 = PSVECMag(&d);
    mag = m1;
    if (mag > limit) {
        s0 = limit / mag;
    } else {
        s0 = 1.0f;
    }
    scale = s0;
    PSVECScale(&d, &d, scale);
    PSVECScale(&d, &d, 1.0f);
    PSVECAdd(&d, (Vec *)(thisP + 4), (Vec *)(thisP + 4));
}

#pragma dont_inline on
/* Capsule vs sphere test in the XZ plane: the capsule is the segment a..b with radius `capR`, the sphere sits at
 * `p` with radius `rad`. Returns 1 on overlap and writes the push-out vector (to move the sphere out) into `out`. */
u8 fn_1_3858(Vec *a, Vec *b, f32 capR, Vec *p, f32 rad, Vec *out)
{
    Vec dir;
    Vec proj;
    Vec diff;
    Vec back;
    Vec *end;
    f32 edge;
    f32 mid;
    f32 e2;
    f32 ta0;
    f32 tb0;
    f32 tp0;
    f32 d0;
    f32 ta;
    f32 tb;
    f32 tp;
    f32 dist;
    volatile f32 m0;
    f32 m;

    PSVECSubtract(b, a, &dir);
    PSVECNormalize(&dir, &dir);
    ta0 = PSVECDotProduct(&dir, a);
    ta = ta0;
    tb0 = PSVECDotProduct(&dir, b);
    tb = tb0;
    tp0 = PSVECDotProduct(&dir, p);
    tp = tp0;
    if (tp + rad < ta) {
        return 0;
    }
    if (tp - rad > tb) {
        return 0;
    }
    PSVECScale(&dir, &proj, tp - ta);
    PSVECAdd(a, &proj, &proj);
    PSVECSubtract(p, &proj, &diff);
    d0 = PSVECMag(&diff);
    dist = d0;
    if (dist > capR + rad) {
        return 0;
    }
    if (tp >= ta && tp <= tb && dist != 0.0f) {
        PSVECScale(&diff, out, (capR + rad - dist) / dist);
        return 1;
    }
    if (dist < capR) {
        mid = lbl_1_rodata_120 * (ta + tb);
        if (tp < mid) {
            edge = ta - rad;
        } else {
            edge = tb + rad;
        }
        e2 = edge;
        PSVECScale(&dir, out, e2 - tp);
        return 1;
    }
    PSVECScale(&diff, &diff, capR / dist);
    if (tp < ta) {
        end = a;
    } else {
        end = b;
    }
    PSVECAdd(end, &diff, &proj);
    PSVECSubtract(p, &proj, &back);
    m0 = PSVECMag(&back);
    m = m0;
    if (m > rad) {
        return 0;
    }
    if (m != 0.0f) {
        PSVECScale(&back, out, (rad - m) / m);
    }
    return 1;
}

#pragma dont_inline off
static void IV_Init(M784INTVEC *v)
{
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
}

static s32 IV_Size(M784INTVEC *v)
{
    return v->count;
}

static s32 *IV_At(M784INTVEC *v, s32 i)
{
    return v->data + i;
}

static void IV_Delete(void *p)
{
    OpDelete(p);
}

static void IV_Free(M784INTVEC *v)
{
    if (v->data != 0) {
        IV_Delete(v->data);
    }
}

#pragma dont_inline off
#pragma cplusplus on
/* The character object as a class: its model record is the second base (at +4). */
struct M722ChrHead {
    /* 0x0 */ u8 head[4];
};
struct M722ChrModel {
    /* 0x0 */ s16 model;
};
struct M722Chr : M722ChrHead, M722ChrModel {};

/* vector<object *>: constructor, element access and destructor of the lists returned by fn_1_1DF78. */
static inline void M722PtrVecInit(M739SVEC *v)
{
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
}
static inline void M722PtrVecCtor(M739SVEC *v)
{
    M739SVEC *self = v;

    M722PtrVecInit(self);
}
static inline void M722PtrVecFree(void *p) { OpDelete(p); }
static inline void M722PtrVecDtor(M739SVEC &v)
{
    if (v.data != 0) {
        M722PtrVecFree(v.data);
    }
}
static inline M722STATE *&M722StateVecAt(M739SVEC &v, s32 i) { return (M722STATE *&)M722SVecElt(v, i); }
static inline M722AI *&M722AiVecAt(M739SVEC &v, s32 i) { return (M722AI *&)M722SVecElt(v, i); }
static inline M722RingShot *&M722ShotVecAt(M739SVEC &v, s32 i) { return (M722RingShot *&)M722SVecElt(v, i); }

static inline Vec *M722ShotPos(M722RingShot *s) { return &s->pos; }
static inline Vec *M722ShotVel(M722RingShot *s) { return &s->vel; }
static inline M783SPHERE2 *M722AiSphere(M722AI *ai) { return (M783SPHERE2 *)&ai->pos; }
static inline void M722SphereRadiusSet(M783SPHERE2 *s, f32 radius) { s->radius = radius; }
static inline void M722VecStore(Vec *dst, const Vec *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}
static inline void M722VecCopyTo(Vec *dst, const Vec *src)
{
    Vec *to = dst;

    M722VecStore(to, src);
}
/* The z axis (third column) of a matrix. */
static inline void M722MtxAxisZ(Mtx m, Vec *out)
{
    out->x = m[0][2];
    out->y = m[1][2];
    out->z = m[2][2];
}

/* Per-frame hit test (registered by fn_1_362C): every controller (group 0) against every object of the second
 * group (lbl_1_rodata_2C8): a capsule from the controller's feet to its head against the other object's sphere.
 * On a hit the controller is knocked into state 2 (fn_1_3494) and the other object is dealt with by fn_1_6FB4. */
extern "C" void fn_1_3BA8(void)
{
    if (lbl_1_bss_24) {
        M739SVEC ctrls;
        M739SVEC others;

        M722PtrVecCtor(&ctrls);
        M722PtrVecCtor(&others);
        fn_1_1DF78(0, (M784INTVEC *)&ctrls);
        fn_1_1DF78(lbl_1_rodata_2C8, (M784INTVEC *)&others);
        s32 nc = M722SVecCount(ctrls);
        s32 no = M722SVecCount(others);
        for (s32 i = 0; i < nc; i++) {
            M722STATE *ctrl = M722StateVecAt(ctrls, i);
            Vec feet = ctrl->cur;
            Vec head = ctrl->cur;
            f32 height = fn_1_2A228(ctrl->pl);

            head.y += height;
            for (s32 j = 0; j < no; j++) {
                M722RingShot *other = M722ShotVecAt(others, j);
                Vec push;

                if ((u8)fn_1_3858(&feet, &head, lbl_1_rodata_124, M722ShotPos(other), lbl_1_rodata_160, &push)) {
                    fn_1_3494(ctrl, (M722AI *)other);
                    fn_1_6FB4((u8 *)other);
                }
            }
        }
        M722PtrVecDtor(others);
        M722PtrVecDtor(ctrls);
    }
}
#pragma cplusplus reset
#pragma dont_inline reset


#pragma dont_inline off
#pragma cplusplus on

/* Second controller class, per-frame update (registered by fn_1_CC64): separates the group 1 objects from each
 * other, refreshes each one's model position / matrices and velocity, then tests them against the group
 * lbl_1_rodata_2C8 objects; a hit calls fn_1_D6F8 on the controller and fn_1_6FB4 on the other object. */
extern "C" void fn_1_D358(void)
{
    M739SVEC ctrls;

    M722PtrVecCtor(&ctrls);
    fn_1_1DF78(1, (M784INTVEC *)&ctrls);
    s32 n = M722SVecCount(ctrls);
    for (s32 i = 0; i < n - 1; i++) {
        M722AI *a = M722AiVecAt(ctrls, i);

        for (s32 j = i + 1; j < n; j++) {
            M722AI *b = M722AiVecAt(ctrls, j);

            fn_1_2D424((M783SPHERE2 *)&a->pos, (M783SPHERE2 *)&b->pos, lbl_1_rodata_6C0, lbl_1_rodata_6B8);
        }
    }
    for (s32 i2 = 0; i2 < n; i2++) {
        M722AI *ctrl = M722AiVecAt(ctrls, i2);
        Mtx *m = fn_1_24EA4((M784MODELREC *)(M722ChrModel *)(M722Chr *)ctrl->pl);
        ctrl->node.pos.x = (*m)[0][3];
        ctrl->node.pos.y = (*m)[1][3];
        ctrl->node.pos.z = (*m)[2][3];
        fn_1_DA80((u8 *)ctrl);
        fn_1_273B8(&ctrl->trackA);
        fn_1_273B8(&ctrl->trackB);
        PSVECSubtract(&ctrl->pos, &ctrl->prev, &ctrl->vel);
        ctrl->prev.x = ctrl->pos.x;
        ctrl->prev.y = ctrl->pos.y;
        ctrl->prev.z = ctrl->pos.z;
    }
    M739SVEC others;

    M722PtrVecCtor(&others);
    fn_1_1DF78(lbl_1_rodata_2C8, (M784INTVEC *)&others);
    s32 no = M722SVecCount(others);
    M783SPHERE2 shot; /* the shot's center and lbl_1_rodata_6C4 as one sphere */

    M722SphereRadiusSet(&shot, lbl_1_rodata_6C4);
    for (s32 i3 = 0; i3 < n; i3++) {
        M722AI *ctrl3 = M722AiVecAt(ctrls, i3);
        Vec fwd;

        M722MtxAxisZ(M722TrackMtx(&ctrl3->trackB), &fwd);
        for (s32 j2 = 0; j2 < no; j2++) {
            M722RingShot *other = M722ShotVecAt(others, j2);

            M722VecCopyTo(&shot.pos, M722ShotPos(other));
            if (M722VecDot(&fwd, M722ShotVel(other)) > lbl_1_rodata_64C) {
                if ((u8)fn_1_2D37C(&shot, (M783SPHERE2 *)&ctrl3->pos)) {
                    fn_1_D6F8((u8 *)ctrl3, (u8 *)other);
                    fn_1_6FB4((u8 *)other);
                }
            }
        }
    }
    M722PtrVecDtor(others);
    M722PtrVecDtor(ctrls);
}
#pragma cplusplus reset

#pragma dont_inline on
