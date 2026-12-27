#define M732DLL_IMPL
#include "REL/m732dll.h"
#include "game/mic.h"

/* ===== Trivial functions (empty bodies, adjustor thunks, field accessors) ===== */

void fn_1_CB4(void)
{

}

void fn_1_2ED8(void)
{

}

s32 fn_1_3B2C(void)
{
    return 0;
}

void fn_1_3E54(void)
{

}

void fn_1_40F0(void)
{

}

void fn_1_4BB4(MODELMGR *mgr)
{

}

void fn_1_4BB8(MODELMGR *mgr)
{

}

void fn_1_4C34(void *thisP, s32 *msg)
{

}

void fn_1_4C38(void *thisP, s32 *msg)
{

}

void fn_1_58C4(void)
{

}

asm void fn_1_5A2C(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_54B0
}

asm void fn_1_5A34(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_5288
}

void fn_1_7384(void)
{

}

/* Actor manager state enter: sets the flag byte. */
void fn_1_8FCC(ACTORMGR *p)
{
    p->f14 = 1;
}

void fn_1_91D4(s32 *p, s32 v)
{
    *p = v;
}

void fn_1_91DC(s32 *p, s32 v)
{
    *p = v;
}

asm void fn_1_9438(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_8FF4
}

asm void fn_1_9440(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_684C
}

asm void fn_1_9448(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_66B8
}

void fn_1_989C(void)
{

}

void fn_1_98A0(void)
{

}

void fn_1_A538(void)
{

}

void fn_1_A53C(void)
{

}

void fn_1_AE78(void)
{

}

void fn_1_C5A8(void)
{

}

void fn_1_CA9C(u8 *p)
{
    p[0x5C] = 1;
}

void fn_1_D654(void)
{

}

void fn_1_DA1C(void)
{

}

asm void fn_1_DB68(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_D60C
}

asm void fn_1_DB70(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_D57C
}

asm void fn_1_DB78(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_D9D4
}

asm void fn_1_DB80(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_D944
}

void fn_1_EF10(void)
{

}

void *fn_1_12404(SPRMAP *m)
{
    return &m->root;
}

void fn_1_1240C(SPRMAP *m)
{

}

void fn_1_12BE4(void *a)
{

}

void fn_1_12BE8(void *a)
{

}

void fn_1_12C14(void *alloc, void *p)
{

}

f32 fn_1_13AF4(f32 *p)
{
    return p[3];
}

asm void fn_1_167E4(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_16784
}

asm void fn_1_167EC(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_1650C
}

s32 fn_1_170C4(s32 *p, s32 v)
{
    return *p == v;
}

void fn_1_17A04(void)
{

}

void fn_1_17A08(void)
{

}

void fn_1_17A70(void)
{

}

void * fn_1_19A84(void *thisP)
{
    return (u8 *)thisP + 4;
}

void *fn_1_19A8C(void *a)
{
    return a;
}

void * fn_1_19A90(void *thisP)
{
    return (u8 *)thisP + 4;
}

void fn_1_19A98(void *a)
{

}

void fn_1_1BE7C(void *a)
{

}

void fn_1_1BE80(void *a)
{

}

void *fn_1_1BE84(void *a)
{
    return a;
}

void fn_1_1BE88(void *a)
{

}

void fn_1_1BE8C(void *a)
{

}

void fn_1_1BEB8(void *a, void *b)
{

}

s32 fn_1_1D0AC(s32 a, s32 b)
{
    return b;
}

void fn_1_1D520(void *a, void *b)
{

}

void * fn_1_1DB30(void *thisP)
{
    return (u8 *)thisP + 4;
}

void *fn_1_1DB38(void *a)
{
    return a;
}

void fn_1_1DDB8(void *a)
{

}

void fn_1_1DDBC(void *a)
{

}

void * fn_1_1F59C(void *thisP)
{
    return (u8 *)thisP + 4;
}

void *fn_1_1F5A4(void *a)
{
    return a;
}

void * fn_1_1FB9C(void *thisP)
{
    return (u8 *)thisP + 4;
}

void *fn_1_1FBA4(void *a)
{
    return a;
}

void fn_1_202EC(void *a)
{

}

void fn_1_202F0(void *a)
{

}

void fn_1_202F4(void *a)
{

}

void fn_1_202F8(void *a)
{

}

void fn_1_20324(void *alloc, void *p)
{

}

void fn_1_20350(void *alloc, void *p)
{

}

/* ---- intrusive circular list (LNODE) ---- */

#pragma dont_inline off
/* Circular list is empty (sentinel points at itself). */
static u8 LnEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->prev == l && l->prev == l->next) {
        r = 1;
    }
    return r;
}

/* for_each over a live list: moves each node to a temp list and back, calling fn(node) in between. */
void fn_1_201A4(LNODE *list, void (*fn)(void *obj))
{
    if (LnEmpty(list) == 0) {
        LNODE tmp;
        LNODE *t = &tmp;

        fn_1_20460((s32 *)t);
        fn_1_20554(list, &tmp);
        while (LnEmpty(&tmp) == 0) {
            LNODE *a = tmp.prev;
            LNODE *b = a;
            LNODE *n = b;

            fn_1_204D0(n);
            fn_1_20524(n, list);
            fn(n);
        }
        fn_1_2046C(&tmp, 0);
    }
}
#pragma dont_inline on

void fn_1_20460(s32 *p)
{
    p[0] = (s32)p;
    p[1] = (s32)p;
}

void fn_1_217D4(void)
{

}

void fn_1_21974(void)
{

}

void fn_1_23578(void)
{
    lbl_1_bss_A8 = 1;
}

void fn_1_2358C(void)
{
    lbl_1_bss_A9[0] = 1;
}

s32 fn_1_23CEC(s32 *p, s32 v)
{
    return *p == v;
}

void fn_1_2565C(s32 *p, s32 v)
{
    *p = v;
}

void fn_1_26440(u8 v)
{
    lbl_1_data_16B0 = v;
}

/* ===== Foundation: functions written by the foundation job ===== */

/* Overlay entry: builds the 0x370 byte game object (ctor fn_1_5170) and starts the shell on the actor object manager. */
void ObjectSetup(void)
{
    GAMESHELL *game = OpNew(0x370);
    GAMESHELL *shell;

    if (game != 0) {
        game = (GAMESHELL *)fn_1_5170((GAMEOBJ *)game);
    }
    shell = game;
    GameShell_StartActor(shell);
}

/* Static initializers (listed in .ctors): per-class frame counts 2 s, 3.5 s, 3.5 s. */
void fn_1_2304(void)
{
    lbl_1_bss_0 = SecToFrames(2);
    lbl_1_bss_4 = (s32)SecToFramesF(3.5);
    lbl_1_bss_8 = (s32)SecToFramesF(3.5);
}

void fn_1_59AC(void)
{
    lbl_1_bss_38 = SecToFrames(2);
    lbl_1_bss_3C = (s32)SecToFramesF(3.5);
    lbl_1_bss_40 = (s32)SecToFramesF(3.5);
}

void fn_1_94A8(void)
{
    lbl_1_bss_58 = SecToFrames(2);
    lbl_1_bss_5C = (s32)SecToFramesF(3.5);
    lbl_1_bss_60[0] = (s32)SecToFramesF(3.5);
}

void fn_1_D2D8(void)
{
    lbl_1_bss_68 = SecToFrames(2);
    lbl_1_bss_6C = (s32)SecToFramesF(3.5);
    lbl_1_bss_70[0] = (s32)SecToFramesF(3.5);
}

/* Static initializer: seeds the global random generator (Rng, 0x9C8 bytes) with 0x1571. */
void fn_1_266B0(void)
{
    fn_1_2459C(&Rng, 0x1571);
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

GAMESHELL *ShellGet(void)
{
    return ShellInst;
}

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

void GameShell_ObjFunc(OMOBJ *obj);
void GameShell_IsFinal(GAMESHELL *shell);
void GameShell_ExitObjFunc(OMOBJ *obj);

#pragma dont_inline on
void GameShell_Start(GAMESHELL *shell, s16 objMax, s32 prio)
{
    OMOBJMAN *objMan = omInitObjMan(objMax, prio);

    omGameSysInit(objMan);
    shell->vtbl->setup(shell, objMan);
    omAddObjEx(objMan, 0, 0, 0, -1, GameShell_ObjFunc);
}
#pragma dont_inline reset

void GameShell_StartActor(GAMESHELL *shell)
{
    OMOBJMAN *objMan = MgActorObjectSetup();

    shell->vtbl->setup(shell, objMan);
    omAddObjEx(objMan, 0, 0, 0, -1, GameShell_ObjFunc);
}

void GameShell_SetNoFade(void)
{
    ShellNoFade = 1;
}

void WipeFadeOut(void);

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

void GameShell_IsFinal(GAMESHELL *shell)
{
    s32 done;

    VCALL(shell, update);
    done = 0;
    if (shell->mode > 0 && --shell->mode == 0) {
        done = 1;
    }
}

void GameShell_ExitObjFunc(OMOBJ *obj)
{
    GAMESHELL *shell = ShellGet();
    GAMESHELL *del;
    s32 ret;

    if (WipeCheckEnd()) {
        GameShell_IsFinal(shell);
        return;
    }
    shell->vtbl->onExit(shell);
    del = shell;
    if (del != 0) {
        del = del->vtbl->dtor(del, 1);
    }
    CharModelKill(-1);
    if (ShellExitNormal == 0) {
        ret = 1;
    } else {
        ret = shell->retHis;
    }
    omOvlReturnEx(ret, 1);
}

void GameShell_WinnerAdd(s32 player)
{
    GAMESHELL *shell;
    GAMESHELL *a = ShellInst;
    GAMESHELL *b = a;
    s32 *winner;
    s32 i;

    shell = b;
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
    GAMESHELL *shell = ShellGet();
    s32 *winner = shell->winner;
    s32 i;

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

s32 GameShell_MesDone(void)
{
    GAMESHELL *shell = ShellGet();
    s32 done = 0;

    if (!GMesStatGet(-1)) {
        s32 idle = shell->mode == 0;

        if (idle) {
            done = 1;
        }
    }
    return done;
}

void GameShell_ShowResult(void)
{
    GAMESHELL *shell = ShellGet();
    s32 *winner = shell->winner;
    s32 chr[8];
    s32 n, i, j, k, m;

    shell->mode = ShellTimeB;
    for (n = 0; n < 8; n++) {
        if (winner[n] < 0) {
            break;
        }
        winner[n] = winner[n] | (GwPlayerConf[winner[n]].grp << 16);
    }
    if (n == 0) {
        GMesCreate(2, 2);
        return;
    }
    for (i = 1; i < n; i++) {
        for (j = i; j >= 1; j--) {
            s32 tmp;

            if (winner[j - 1] > winner[j]) {
                tmp = winner[j - 1];
                winner[j - 1] = winner[j];
                winner[j] = tmp;
            } else {
                break;
            }
        }
    }
    for (k = 0; k < n; k++) {
        winner[k] = winner[k] & 0xFFFF;
    }
    for (m = 0; m < 8; m++) {
        if (winner[m] < 0) {
            chr[m] = -1;
        } else {
            chr[m] = GwPlayerConf[winner[m]].charNo;
        }
    }
    GMesCreate(4, 3, chr[0], chr[1], chr[2], chr[3], chr[4], chr[5], chr[6], chr[7]);
}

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

/* ===== Job r1p1: operator new / delete heap ===== */

extern char lbl_1_data_7F0[];
extern char lbl_1_data_7FC[];
extern s32 lbl_1_rodata_270;
extern s32 lbl_1_rodata_528;

#pragma dont_inline on
void fn_1_13284(OPHEAP *h, void *base0, s32 size)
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

OPHEAP *fn_1_1310C(void *mem, s32 size)
{
    OPHEAP *h;

    h = mem;
    size = size - 0xC;
    fn_1_13284(h, (u8 *)h + 0xC, size);
    return h;
}

/* Creates the operator new heap on first use. */
void fn_1_12C9C(void)
{
    if (lbl_1_bss_88 == 0) {
        s32 size = lbl_1_rodata_270;
        void *mem;

        switch (lbl_1_rodata_528) {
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
            lbl_1_bss_88 = fn_1_1310C(m2, size);
        }
    }
}

/* First fit search of the free list. */
HEAPBLK *fn_1_13364(OPHEAP *h, s32 size)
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

/* Takes a block from the free list: splits it when the remainder can hold a header. */
void *fn_1_13078(OPHEAP *h, HEAPBLK *blk, s32 size)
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

void *fn_1_132FC(OPHEAP *h, s32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_13078(h, fn_1_13364(h, n), n);
}

void *OpNew(u32 size)
{
    void *p;

    if (lbl_1_bss_88 == 0) {
        fn_1_12C9C();
    }
    p = fn_1_132FC(lbl_1_bss_88, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_7F0, lbl_1_data_7FC, 0x20);
    return p;
}

/* operator new[] (same body as OpNew). */
void *fn_1_12F30(u32 size)
{
    void *p;

    if (lbl_1_bss_88 == 0) {
        fn_1_12C9C();
    }
    p = fn_1_132FC(lbl_1_bss_88, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_7F0, lbl_1_data_7FC, 0x20);
    return p;
}

/* Unlinks a block from the free list. */
void fn_1_13240(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}

/* Frees a block and merges it with free neighbours. */
void fn_1_1315C(OPHEAP *h, void *p)
{
    HEAPBLK *raw;
    HEAPBLK *blk;
    HEAPBLK *prev;
    HEAPBLK *next;

    if (p == 0) {
        return;
    }
    raw = (HEAPBLK *)((u8 *)p - 0x20);
    blk = raw;
    blk->size = -blk->size;
    blk->nextFree = h->freeHead;
    h->freeHead = blk;
    prev = blk->prev;
    if (prev->size > 0 && prev > blk) {
        blk->size += prev->size;
        blk->prev = prev->prev;
        prev->prev->next = blk;
        fn_1_13240(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_13240(h, blk);
    }
}

void OpDelete(void *ptr)
{
    lbl_1_bss_88 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_804, lbl_1_data_7FC, 0x26);
    fn_1_1315C(lbl_1_bss_88, ptr);
}

/* ===== angle range helpers ===== */

FRANGE *fn_1_13AFC(FRANGE *r, f32 a, f32 b, f32 v)
{
    f32 lo = a < b ? a : b;
    f32 hi;
    f32 val;

    r->min = lo;
    hi = a > b ? a : b;
    r->max = hi;
    r->len = r->max - r->min;
    if (v < r->min) {
        val = r->max - (f32)fmod(r->min - v, r->len);
    } else if (v >= r->max) {
        val = r->min + (f32)fmod(v - r->max, r->len);
    } else {
        val = v;
    }
    r->val = val;
    return r;
}

ANGLEOBJ *fn_1_133BC(ANGLEOBJ *o, u16 id, f32 v)
{
    o->id = (u16)id;
    fn_1_13AFC(&o->range, -3.1415927f, 3.1415927f, v);
    o->f14 = 0.0f;
    o->f18 = 0.0f;
    o->btnDown = 0;
    o->btn = 0;
    return o;
}

/* ===== Event hub containers: map<s32, set<FUNCTOR *>> ===== */

extern char lbl_1_data_1503[];
extern char lbl_1_data_14E9[];

#pragma dont_inline off
static EVNODE **EvRoot(EVMAP *m)
{
    return &m->root;
}

static FNNODE **FnRoot(FNSET *s)
{
    return &s->root;
}

static FNNODE **FnBeginP(FNSET *s)
{
    return &s->begin;
}

static u8 EvLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}

static u8 EvLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 FnLess(u8 *self, u32 a, u32 b)
{
    return a < b;
}

static u8 FnLessR(u8 *self, FUNCTOR **a, FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}

/* Event map find: *out = the node holding key, or end() (= &m->root). */
EVNODE *fn_1_190F8(EVNODE **out, EVMAP *m, s32 *key)
{
    EVNODE **cr = EvRoot(m);
    EVNODE *cur = *cr;
    EVNODE *best = (EVNODE *)EvRoot(m);

    while (cur != 0) {
        if (EvLess(&m->cmp, cur->pair.key, *key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    if (best == (EVNODE *)&m->root || EvLess(&m->cmp, *key, best->pair.key) != 0) {
        *out = (EVNODE *)&m->root;
    } else {
        *out = best;
    }
    return *out;
}
#pragma dont_inline on

void fn_1_1A2D0(FNSET *s, u8 *a, u8 *b)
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

void fn_1_1DC10(EVMAP *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        EVNODE *r = (EVNODE *)&m->root;
        EVNODE **bp = &m->begin;

        *bp = r;
    }
}

void fn_1_1AD74(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}

void fn_1_1ADA0(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}

u8 fn_1_1ADCC(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}

void fn_1_1ADFC(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}

void fn_1_1BE90(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_1BFEC(void *alloc, void *dst, s32 *src)
{
    void *a = dst;
    void *volatile b = a;

    a != 0 ? (void)(*(s32 *)b = *src) : (void)0;
}

#pragma dont_inline off
void *fn_1_1C020(void *alloc, u32 n, void *hint)
{
    void *p = OpNew(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_14E9);
        fn_800F6464();
    }
    return p;
}
#pragma dont_inline on

#pragma dont_inline off
FNSET *fn_1_1A1CC(FNSET *dst, FNSET *src)
{
    dst->size = src->size;
    dst->root = src->root;
    dst->begin = src->begin;
    if (*(&src->root) != 0) {
        FNNODE *copy;
        FNNODE **rp = FnRoot(dst);

        copy = fn_1_1A684(dst, *(&src->root));
        *rp = copy;
        {
            u32 *par = &(*FnRoot(dst))->parent;

            *par = (u32)FnRoot(dst) | (*par & 1);
        }
        {
            FNNODE **bp = FnBeginP(dst);
            FNNODE *x = *FnRoot(dst);

            while (x->left != 0) {
                x = x->left;
            }
            *bp = x;
        }
    } else {
        FNNODE **rp = FnRoot(dst);
        FNNODE **bp = &dst->begin;

        *bp = (FNNODE *)rp;
    }
    return dst;
}
#pragma dont_inline on

EVPAIR *fn_1_1BD2C(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_1A1CC(dst, set);
    return self;
}

FNSET *fn_1_1BFB0(FNSET *dst, FNSET *src)
{
    fn_1_1A1CC(dst, src);
    return dst;
}

EVPAIR *fn_1_1BF64(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_1BFB0(&dst->set, &src->set);
    return dst;
}

void fn_1_1BF10(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_1BF64(p, srcv);
    }
}

#pragma dont_inline off
#pragma dont_inline off
/* Listener set find: *out = the node holding key, or end(). */
FNNODE *fn_1_1A310(FNNODE **out, FNSET *s, FUNCTOR **key)
{
    FNNODE **cr = FnRoot(s);
    FNNODE *cur = *cr;
    FNNODE *best = (FNNODE *)FnRoot(s);

    while (cur != 0) {
        if (FnLess((u8 *)&s->begin, (u32)cur->key, (u32)*key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    if (best == (FNNODE *)&s->root || FnLess((u8 *)&s->begin, (u32)*key, (u32)best->key) != 0) {
        FNNODE *volatile root = (FNNODE *)&s->root;

        *out = root;
    } else {
        FNNODE *volatile hit = best;

        *out = hit;
    }
    return *out;
}
#pragma dont_inline on

/* Tree iterator ++ (works for both node types). */
#define IT ((FNNODE **)itp)
void fn_1_19204(void *itp)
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
        u32 *pq;
        FNNODE *g;
        FNNODE *h;

        goto test;
    body: {
            u32 *pp = &(*IT)->parent;
            FNNODE *a = (FNNODE *)(*pp & ~1);
            FNNODE *b = a;

            *IT = b;
        }
    test:
        pq = &(*IT)->parent;
        g = (FNNODE *)(*pq & ~1);
        h = g;
        if (*IT != h->left) {
            goto body;
        }
        {
            u32 *pp = &(*IT)->parent;
            FNNODE *e = (FNNODE *)(*pp & ~1);
            FNNODE *f = e;

            *IT = f;
        }
    }
}
#undef IT

u8 fn_1_1905C(FNSET *s, FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_1A310(&tmp, s, key);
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

        fn_1_1AE10(s, px);
    }
    return 1;
}

void fn_1_18994(void *f, s32 key)
{
    EVHUB *tmp = lbl_1_bss_90;
    EVHUB *hub;

    hub = tmp;
    fn_1_17DFC(&hub->map, key, f);
}

/* ===== Red-black tree rebalance (shared by both node types; nodes are cast to FNNODE) ===== */

#pragma dont_inline off
static FNNODE *RbParentOf(FNNODE *n)
{
    return (FNNODE *)(n->parent & ~1);
}

static u8 RbIsRed(FNNODE *n)
{
    return (n->parent & 1) != 0;
}

#define RB_PARR(n) ((FNNODE *)((n)->parent & ~1))

/* Red-black insert fixup. */
void fn_1_125B8(FNNODE *x, FNNODE *root)
{
    x->parent |= 1;
    while (x != root && RbIsRed(RbParentOf(x)) == 1) {
        if (RbParentOf(x) == RbParentOf(RbParentOf(x))->left) {
            FNNODE *u = RbParentOf(RbParentOf(x))->right;

            if (u != 0 && RbIsRed(u) == 1) {
                FNNODE *t = RbParentOf(x);

                t->parent &= ~1;
                u->parent &= ~1;
                x = RbParentOf(RbParentOf(x));
                x->parent |= 1;
            } else {
                if (x == RbParentOf(x)->right) {
                    x = RbParentOf(x);
                    fn_1_12AC0(x, &root);
                }
                {
                    FNNODE *t = RbParentOf(x);

                    t->parent &= ~1;
                }
                {
                    FNNODE *t = RbParentOf(RbParentOf(x));

                    t->parent |= 1;
                }
                fn_1_129F8(RbParentOf(RbParentOf(x)), &root);
            }
        } else {
            FNNODE *u = RbParentOf(RbParentOf(x))->left;

            if (u != 0 && RbIsRed(u) == 1) {
                FNNODE *t = RbParentOf(x);

                t->parent &= ~1;
                u->parent &= ~1;
                x = RbParentOf(RbParentOf(x));
                x->parent |= 1;
            } else {
                if (x == RbParentOf(x)->left) {
                    x = RbParentOf(x);
                    fn_1_129F8(x, &root);
                }
                {
                    FNNODE *t = RbParentOf(x);

                    t->parent &= ~1;
                }
                {
                    FNNODE *t = RbParentOf(RbParentOf(x));

                    t->parent |= 1;
                }
                fn_1_12AC0(RbParentOf(RbParentOf(x)), &root);
            }
        }
    }
    {
        FNNODE *r = root;

        r->parent &= ~1;
    }
}

/* Right rotation: the left child moves up. */
void fn_1_129F8(FNNODE *x, FNNODE **root)
{
    FNNODE *y = x->left;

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
        FNNODE *p1 = RB_PARR(x);

        if (x == p1->left) {
            FNNODE *p2 = RB_PARR(x);

            p2->left = y;
        } else {
            FNNODE *p3 = RB_PARR(x);

            p3->right = y;
        }
    }
    y->right = x;
    x->parent = (u32)y | (x->parent & 1);
}

/* Left rotation: the right child moves up. */
void fn_1_12AC0(FNNODE *x, FNNODE **root)
{
    FNNODE *y = x->right;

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
        FNNODE *p1 = RB_PARR(x);

        if (x == p1->left) {
            FNNODE *p2 = RB_PARR(x);

            p2->left = y;
        } else {
            FNNODE *p3 = RB_PARR(x);

            p3->right = y;
        }
    }
    y->left = x;
    x->parent = (u32)y | (x->parent & 1);
}
#pragma dont_inline on

/* ===== Event hub: insert / erase / add listener ===== */

FNNODE *fn_1_1A538(FNSET *s, FNNODE *parent, u8 left, u8 upd, FUNCTOR **key)
{
    FNNODE *nn;
    FNNODE *nn2;
    s32 maxn = -1;

    if ((u32)s->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_1503);
        fn_800F6464();
    }
    nn = OpNew(sizeof(FNNODE));
    if (nn == 0) {
        fprintf(&__files[2], lbl_1_data_14E9);
        fn_800F6464();
    }
    nn2 = nn;
    {
        FUNCTOR **dst = &nn2->key;

        if (dst != 0) {
            *dst = *key;
        }
    }
    nn2->right = NULL;
    nn2->left = NULL;
    nn2->parent = (u32)parent | (nn2->parent & 1);
    if (left != 0) {
        parent->left = nn2;
    } else {
        parent->right = nn2;
    }
    {
        u32 *sp = &s->size;

        (*sp)++;
    }
    {
        FNNODE **rp = &s->root;

        fn_1_125B8(nn2, *rp);
    }
    if (upd != 0) {
        FNNODE **bp = &s->begin;

        *bp = nn2;
    }
    return nn2;
}

#define FN_NEW1(out, tA, tB, tP, tQ) \
    { \
        FNNODE **volatile tA = &dst->root; \
        FNNODE **volatile tB = tA; \
        FNNODE *volatile tP = OpNew(0x10); \
        if (tP == 0) { \
            fprintf(&__files[2], lbl_1_data_14E9); \
            fn_800F6464(); \
        } \
        { \
            FNNODE *volatile tQ = tP; \
            out = tQ; \
        } \
    }

#define FN_NEW2(out, tA, tB, tP, tQ) \
    { \
        FNNODE **volatile tA = &dst->root; \
        FNNODE **volatile tB = tA; \
        FNNODE *volatile tP = OpNew(0x10); \
        if (tP == 0) { \
            fn_1_1D0B4(lbl_1_data_14E9); \
        } \
        { \
            FNNODE *volatile tQ = tP; \
            out = tQ; \
        } \
    }

#define FN_COPY3(c, s, par, fld) \
    c = fn_1_1C020(fn_1_19A84(dst), 1, 0); \
    c->left = c->right = 0; \
    if ((s)->left != 0) { \
        c->left = fn_1_1A684(dst, (s)->left); \
        fn_1_1ADFC(&c->left->parent, (u32)c); \
    } \
    if ((s)->right != 0) { \
        c->right = fn_1_1A684(dst, (s)->right); \
        fn_1_1ADFC(&c->right->parent, (u32)c); \
    } \
    fn_1_1BFEC(fn_1_19A8C(dst), (s32 *)&c->key, (s32 *)&(s)->key); \
    fn_1_1ADA0(c, fn_1_1ADCC(s)); \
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
        FN_NEW2(p, t1b, t2b, t3b, t4b) \
    } \
    p->left = p->right = 0; \
    if ((s)->left != 0) { \
        FNNODE *ls = (s)->left; \
        FN_COPY3(ca, ls, p, left) \
    } \
    if ((s)->right != 0) { \
        FNNODE *rs = (s)->right; \
        FN_COPY3(cb, rs, p, right) \
    } \
    { \
        FUNCTOR **kp = &p->key; \
        fn_1_19A8C(dst); \
        kp = (FUNCTOR **)fn_1_1D0AC(4, (s32)kp); \
        if (kp != 0) { \
            *kp = (s)->key; \
        } \
    } \
    { \
        u8 red = fn_1_1ADCC(s); \
        fn_1_1AD74(&p->parent, red != 0); \
    } \
    { \
        FNNODE *t = p; \
        u32 *q; \
        par->fld = t; \
        q = &par->fld->parent; \
        *q = (u32)par | (*q & 1); \
    }

FNNODE *fn_1_1A684(FNSET *dst, FNNODE *src)
{
    FNNODE *top;
    FNNODE *a1, *a2, *a3, *a4, *a5, *a6;
    FNNODE *b1, *b2, *b3, *b4, *b5, *b6;
    FNNODE *n;

    {
        FN_NEW1(top, t1a, t2a, t3a, t4a)
        top->left = top->right = 0;
    }
    if (src->left != 0) {
        FNNODE *s1 = src->left;

        FN_COPY2(a1, s1, top, left, a2, a3)
    }
    if (src->right != 0) {
        FNNODE *s1 = src->right;

        FN_COPY2(b1, s1, top, right, b2, b3)
    }
    {
        FUNCTOR **kp = &top->key;

        if (kp != 0) {
            *kp = src->key;
        }
    }
    if (fn_1_1ADCC(src) != 0) {
        top->parent |= 1;
    } else {
        top->parent &= ~1;
    }
    return top;
}

EVNODE *fn_1_1A3F8(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair)
{
    EVNODE *nn;
    EVNODE *nn2;
    s32 maxn = -1;

    if ((u32)m->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_1503);
        fn_800F6464();
    }
    nn = OpNew(sizeof(EVNODE));
    if (nn == 0) {
        fprintf(&__files[2], lbl_1_data_14E9);
        fn_800F6464();
    }
    nn2 = nn;
    fn_1_1BF10(m, &nn2->pair, pair);
    nn2->right = NULL;
    nn2->left = NULL;
    nn2->parent = (u32)parent | (nn2->parent & 1);
    if (left != 0) {
        parent->left = nn2;
    } else {
        parent->right = nn2;
    }
    {
        s32 *sp = &m->size;

        (*sp)++;
    }
    {
        EVNODE **rp = &m->root;

        fn_1_125B8((FNNODE *)nn2, (FNNODE *)*rp);
    }
    if (upd != 0) {
        EVNODE **bp = &m->begin;

        *bp = nn2;
    }
    return nn2;
}

#pragma dont_inline off
FNINS *fn_1_1A090(FNINS *out, FNSET *s, FUNCTOR **key)
{
    FNNODE *pred = NULL;
    FNNODE *parent = (FNNODE *)FnRoot(s);
    FNNODE **cr = FnRoot(s);
    FNNODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;

    while (cur != 0) {
        parent = cur;
        if (FnLessR((u8 *)&s->begin, key, &cur->key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || FnLessR((u8 *)&s->begin, &pred->key, key) != 0) {
        FNNODE *volatile nn = fn_1_1A538(s, parent, left, upd, key);

        out->it = nn;
        out->ok = lbl_1_data_14D0;
        return out;
    }
    {
        FNNODE *volatile it = pred;

        out->it = it;
    }
    out->ok = lbl_1_data_14D1;
    return out;
}
#pragma dont_inline on

#pragma dont_inline off
EVINS *fn_1_19A9C(EVINS *out, EVMAP *m, EVPAIR *pair)
{
    EVNODE *pred = NULL;
    EVNODE *parent = (EVNODE *)EvRoot(m);
    EVNODE **cr = EvRoot(m);
    EVNODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;

    while (cur != 0) {
        parent = cur;
        if (EvLessR(&m->cmp, &pair->key, &cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || EvLessR(&m->cmp, &pred->pair.key, &pair->key) != 0) {
        EVNODE *volatile nn = fn_1_1A3F8(m, parent, left, upd, pair);

        out->it = nn;
        out->ok = lbl_1_data_14D2;
        return out;
    }
    {
        EVNODE *volatile it = pred;

        out->it = it;
    }
    out->ok = lbl_1_data_14D3;
    return out;
}
#pragma dont_inline on

void fn_1_1AE10(FNSET *s, FNNODE **it)
{
    FNNODE *node = *it;
    FNNODE **pb = &s->begin;
    FNNODE *volatile bg = *pb;

    if (*it == bg) {
        FNNODE **pbeg = &s->begin;

        if ((*it)->right != 0) {
            FNNODE *x = (*it)->right;
            FNNODE *y;

            while (x->left != 0) {
                x = x->left;
            }
            y = x;
            *it = y;
        } else {
            u32 *pq;
            FNNODE *g;
            FNNODE *vg;

            pq = &(*it)->parent;
            vg = (FNNODE *)(*pq & ~1);
            g = vg;
            while (*it != g->left) {
                u32 *pp = &(*it)->parent;
                FNNODE *a = (FNNODE *)(*pp & ~1);
                FNNODE *b = a;

                *it = b;
                pq = &(*it)->parent;
                vg = (FNNODE *)(*pq & ~1);
                g = vg;
            }
            {
                u32 *pp = &(*it)->parent;
                FNNODE *e = (FNNODE *)(*pp & ~1);
                FNNODE *f = e;

                *it = f;
            }
        }
        {
            FNNODE **src = it;

            *pb = *src;
        }
    }
    {
        FNNODE **rp = &s->root;

        fn_1_1AF4C((FNNODE *)node, (FNNODE *)*rp);
    }
    OpDelete(node);
    {
        u32 *sp = &s->size;

        (*sp)--;
    }
}
#pragma dont_inline off
static u8 FnIsRed(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}

static void FnSetColor(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}

static void FnSetPar(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}


/* Parent pointer, three temporaries (parent word address kept in a local). */
static FNNODE *FnPar3(FNNODE *n)
{
    u32 *pp = &n->parent;

    return (FNNODE *)(*pp & ~1u);
}

static FNNODE *FnParP(u32 *pp)
{
    return (FNNODE *)(*pp & ~1u);
}


#define FnPar1(n) FnParP(&(n)->parent)
#define RB_RAW(n) ((n)->parent & ~1u)

static FNNODE *FnMin(FNNODE *x)
{
    while (x->left != 0) {
        x = x->left;
    }
    return x;
}

static FNNODE *FnKid(FNNODE *n)
{
    if (n->left != 0) {
        return n->left;
    }
    return n->right;
}

/* Left rotation around xp; rt is the tree root variable. */
#define RB_ROTL(xp, rt) \
    { \
        FNNODE *y_ = (xp)->right; \
        if ((rt) == (xp)) { \
            (rt) = y_; \
        } \
        (xp)->right = y_->left; \
        if (y_->left != 0) { \
            FnSetPar(&y_->left->parent, (u32)(xp)); \
        } \
        FnSetPar(&y_->parent, (u32)RB_RAW(xp)); \
        if ((xp) == FnPar1(xp)->left) { \
            FnPar1(xp)->left = y_; \
        } else { \
            FnPar1(xp)->right = y_; \
        } \
        y_->left = (xp); \
        FnSetPar(&(xp)->parent, (u32)y_); \
    }

/* Right rotation around xp. */
#define RB_ROTR(xp, rt) \
    { \
        FNNODE *y_ = (xp)->left; \
        if ((rt) == (xp)) { \
            (rt) = y_; \
        } \
        (xp)->left = y_->right; \
        if (y_->right != 0) { \
            FnSetPar(&y_->right->parent, (u32)(xp)); \
        } \
        FnSetPar(&y_->parent, (u32)RB_RAW(xp)); \
        if ((xp) == FnPar1(xp)->right) { \
            FnPar1(xp)->right = y_; \
        } else { \
            FnPar1(xp)->left = y_; \
        } \
        y_->right = (xp); \
        FnSetPar(&(xp)->parent, (u32)y_); \
    }

#define RB_RED(n) (FnIsRed(n) != 0)
#define RB_SETRED(n) FnSetColor((n), 1)
#define RB_SETBLK(n) FnSetColor((n), 0)

/* Red-black delete fixup (rebalance_for_erase): unlinks z from the tree rooted at root. */
void fn_1_1AF4C(FNNODE *z, FNNODE *root)
{
    FNNODE *y = z;
    FNNODE *x;
    FNNODE *xp;
    FNNODE *w;
    u8 left;
    u8 black;

    if (z->left != 0 && z->right != 0) {
        if (y->right != 0) {
            y = FnMin(y->right);
        } else {
            while (y != FnPar3(y)->left) {
                y = FnPar3(y);
            }
            y = FnPar3(y);
        }
    }
    x = FnKid(y);
    xp = FnPar3(y);
    if (x != 0) {
        FnSetPar(&x->parent, (u32)xp);
    }
    if (y == FnPar3(y)->left) {
        FnPar3(y)->left = x;
        left = 1;
    } else {
        FnPar3(y)->right = x;
        left = 0;
    }
    black = !FnIsRed(y);
    if (y != z) {
        FnSetPar(&y->parent, (u32)RB_RAW(z));
        if (z == FnPar3(z)->left) {
            FnPar3(z)->left = y;
        } else {
            FnPar3(z)->right = y;
        }
        y->left = z->left;
        if (y->left != 0) {
            FnSetPar(&y->left->parent, (u32)y);
        } else {
            xp = y;
        }
        y->right = z->right;
        if (y->right != 0) {
            FnSetPar(&y->right->parent, (u32)y);
        } else {
            xp = y;
        }
        FnSetColor(y, FnIsRed(z));
        if (root == z) {
            root = y;
        }
    } else if (x == 0 && z == root) {
        black = 0;
    }
    if (!black) {
        return;
    }
    while (x != root && (x == 0 || !RB_RED(x))) {
        if (left) {
            w = xp->right;
            if (FnIsRed(w) == 1) {
                RB_SETBLK(w);
                RB_SETRED(xp);
                RB_ROTL(xp, root)
                w = xp->right;
            }
            if ((w->left == 0 || !RB_RED(w->left)) && (w->right == 0 || !RB_RED(w->right))) {
                RB_SETRED(w);
                x = xp;
                xp = FnPar1(xp);
                left = (x == xp->left);
            } else {
                if (w->right == 0 || !RB_RED(w->right)) {
                    FNNODE *wl = w->left;

                    RB_SETBLK(wl);
                    RB_SETRED(w);
                    RB_ROTR(w, root)
                    w = xp->right;
                }
                FnSetColor(w, FnIsRed(xp));
                RB_SETBLK(xp);
                if (w->right != 0) {
                    RB_SETBLK(w->right);
                }
                RB_ROTL(xp, root)
                x = root;
                break;
            }
        } else {
            w = xp->left;
            if (FnIsRed(w) == 1) {
                RB_SETBLK(w);
                RB_SETRED(xp);
                RB_ROTR(xp, root)
                w = xp->left;
            }
            if ((w->right == 0 || !RB_RED(w->right)) && (w->left == 0 || !RB_RED(w->left))) {
                RB_SETRED(w);
                x = xp;
                xp = FnPar1(xp);
                left = (x == xp->left);
            } else {
                if (w->left == 0 || !RB_RED(w->left)) {
                    FNNODE *wr = w->right;

                    RB_SETBLK(wr);
                    RB_SETRED(w);
                    RB_ROTL(w, root)
                    w = xp->left;
                }
                FnSetColor(w, FnIsRed(xp));
                RB_SETBLK(xp);
                if (w->left != 0) {
                    RB_SETBLK(w->left);
                }
                RB_ROTR(xp, root)
                x = root;
                break;
            }
        }
    }
    if (x != 0) {
        RB_SETBLK(x);
    }
}
#pragma dont_inline on

/* Listener set subtree erase. */
#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_19C30(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_19C30(s, (c)->right); \
    } \
    fn_1_1BEB8(fn_1_19A8C(s), &(c)->key); \
    fn_1_1BE90(fn_1_19A84(s), (c), 1);

#define FN_ERASE2(b) \
    if ((b)->left != 0) { \
        FNNODE *c = (b)->left; \
        FN_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        FNNODE *c = (b)->right; \
        FN_ERASE3(c) \
    } \
    fn_1_19A8C(s); \
    fn_1_19A84(s); \
    OpDelete(b);

#define FN_ERASE1(a) \
    if ((a)->left != 0) { \
        FNNODE *b = (a)->left; \
        FN_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        FNNODE *b = (a)->right; \
        FN_ERASE2(b) \
    } \
    fn_1_1BE80(s); \
    fn_1_1BE7C(&s->root); \
    OpDelete(a);

/* Frees a subtree (post order). The caller checks for null. */
void fn_1_19C30(FNSET *s, FNNODE *n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        FN_ERASE1(a)
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        FN_ERASE1(a)
    }
    OpDelete(n);
}

/* Event map subtree erase. */
#define EV_ERASE3(c)     if ((c)->left != 0) {         fn_1_192BC(m, (c)->left);     }     if ((c)->right != 0) {         fn_1_192BC(m, (c)->right);     }     fn_1_19A98(m);     fn_1_1BEE4(m, &(c)->pair);     fn_1_19A90(m);     fn_1_1BEBC(m, (c), 1);

#define EV_ERASE2(b)     if ((b)->left != 0) {         EVNODE *c = (b)->left;         EV_ERASE3(c)     }     if ((b)->right != 0) {         EVNODE *c = (b)->right;         EV_ERASE3(c)     }     fn_1_19A98(m);     fn_1_17FA8(&(b)->pair, -1);     fn_1_19A90(m);     OpDelete(b);

#define EV_ERASE1(a)     if ((a)->left != 0) {         EVNODE *b = (a)->left;         EV_ERASE2(b)     }     if ((a)->right != 0) {         EVNODE *b = (a)->right;         EV_ERASE2(b)     }     fn_1_1BE8C(m);     if (&(a)->pair != 0) {         fn_1_1BD84(&(a)->pair.set, -1);     }     fn_1_1BE88(&m->root);     OpDelete(a);

/* Frees an event map subtree (post order), including each node's listener set. */
void fn_1_192BC(EVMAP *m, EVNODE *n)
{
    if (n->left != 0) {
        EVNODE *a = n->left;
        EV_ERASE1(a)
    }
    if (n->right != 0) {
        EVNODE *a = n->right;
        EV_ERASE1(a)
    }
    if (&n->pair != 0) {
        if (&n->pair.set != 0) {
            if (&n->pair.set != 0) {
                FNSET *s = &n->pair.set;
                FNNODE **rp = &s->root;

                if (*rp != 0) {
                    FNNODE **rr = (FNNODE **)fn_1_1BE84(&s->root);
                    FNNODE *root = *rr;

                    FN_ERASE1(root)
                }
            }
        }
    }
    OpDelete(n);
}

/* Adds a listener to the set for `key`, creating the set on first use. */
void fn_1_17DFC(EVMAP *m, s32 key, FUNCTOR *f)
{
    EVNODE *volatile it;
    EVNODE *tmp;
    EVNODE *volatile end;
    EVNODE *e1;

    fn_1_190F8(&tmp, m, &key);
    it = tmp;
    e1 = (EVNODE *)&m->root;
    end = e1;
    if (it == end) {
        u8 cb;
        u8 ca;
        FNSET s;
        EVPAIR p;
        EVPAIR q;
        EVINS res;

        fn_1_1A2D0(&s, &ca, &cb);
        fn_1_1BD2C(&p, key, &s);
        q.key = p.key;
        fn_1_1A1CC(&q.set, &p.set);
        fn_1_19A9C(&res, m, &q);
        it = res.it;
        {
            FNNODE **volatile rp = &q.set.root;

            if (*rp != 0) {
                FNNODE **rq = &q.set.root;

                fn_1_19C30(&q.set, *rq);
            }
        }
        {
            FNNODE **volatile rp = &p.set.root;

            if (*rp != 0) {
                FNNODE **rq = &p.set.root;

                fn_1_19C30(&p.set, *rq);
            }
        }
        {
            FNNODE **volatile rp = &s.root;

            if (*rp != 0) {
                FNNODE **rq = &s.root;

                fn_1_19C30(&s, *rq);
            }
        }
    }
    {
        EVPAIR *pr = &it->pair;
        FNSET *vs = &pr->set;
        FNINS r;
        FNINS r2;

        fn_1_1A090(&r, vs, &f);
        r2 = r;
    }
}

/* ===== Listener / callback map ===== */

extern char lbl_1_data_1550[];

void fn_1_1888C(void *thisP)
{
    *(void **)thisP = lbl_1_data_124;
    *(void **)thisP = lbl_1_data_14C0;
}

void fn_1_1D0B4(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}

void fn_1_1D4F8(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1D6D0(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1D6D0(m, (c)->right); \
    } \
    fn_1_1D520(fn_1_1DB38(m), &(c)->pair); \
    fn_1_1D4F8(fn_1_1DB30(m), (c), 1);

#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_1DB38(m); \
    fn_1_1DB30(m); \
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
    fn_1_1DDBC(m); \
    fn_1_1DDB8(&m->root); \
    OpDelete(a);

/* Frees a subtree (post order). The caller checks for null. */
void fn_1_1D6D0(SPRMAP *m, SPRNODE *n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        SPR_ERASE1(a)
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        SPR_ERASE1(a)
    }
    OpDelete(n);
}

/* Allocates a node under `parent`, links it and rebalances. */
SPRNODE *fn_1_1DC50(SPRMAP *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair)
{
    SPRNODE *n;
    SPRNODE *n2;
    SPRNODE *n3;
    s32 maxn = -1;

    if ((u32)m->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_1550);
        fn_800F6464();
    }
    {
        void *volatile alloc = &m->root;
    }
    n = OpNew(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_156B);
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        SPRPAIR *volatile dst = &n3->pair;

        if (dst != 0) {
            SPRPAIR *d2 = dst;

            d2->key = pair->key;
            d2->val = pair->val;
        }
    }
    n3->right = NULL;
    n3->left = NULL;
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

        fn_1_125B8((FNNODE *)n3, (FNNODE *)*rp);
    }
    if (upd != 0) {
        SPRNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

#pragma dont_inline off
static SPRNODE **SprRoot(SPRMAP *m)
{
    return &m->root;
}

static u8 SprLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}
#pragma dont_inline on

/* Unconditional (multimap style) insert of `pair`. */
#pragma dont_inline off
SPRNODE *fn_1_1DB3C(SPRNODE **out, SPRMAP *m, SPRPAIR *pair)
{
    SPRNODE *parent = (SPRNODE *)SprRoot(m);
    SPRNODE **cr = SprRoot(m);
    SPRNODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;
    SPRNODE *n;
    SPRNODE **it;
    SPRNODE **it2;

    while (cur != 0) {
        parent = cur;
        if (SprLess(&m->cmp, pair->key, cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    n = fn_1_1DC50(m, parent, left, upd, pair);
    *out = n;
    it = out;
    it2 = it;
    return n;
}
#pragma dont_inline on

void fn_1_1D2C4(LISTENER *thisP, void *obj, s32 key)
{
    SPRPAIR pair;
    SPRNODE *it;
    SPRMAP *m2;
    SPRMAP *m;

    pair.key = key;
    pair.val = obj;
    m = thisP->map;
    m2 = m;
    fn_1_1DB3C(&it, m2, &pair);
}

LISTENER *fn_1_1D0F0(LISTENER *thisP, s32 key)
{
    fn_1_1888C(thisP);
    thisP->vtbl = lbl_1_data_1540;
    {
        void *p = OpNew(0x10);
        void *mp;

        if (p != 0) {
            u8 c2;
            u8 c1;
            EVMAP *self = p;
            EVMAP *res;
            EVMAP *base = self;

            fn_1_1DC10(base, &c1, &c2);
            res = self;
            p = res;
        }
        mp = p;
        thisP->map = (SPRMAP *)mp;
    }
    fn_1_18994(thisP, key);
    return thisP;
}

/* Registers a delegate: heap-copies the bound delegate and inserts it under `key`. */
void fn_1_41D8(LISTENER *thisP, BOUND *b, s32 key)
{
    BOUNDOBJ *o = OpNew(0x14);

    if (o != 0) {
        BOUNDOBJ *self = o;
        BOUNDOBJ *res;

        *(void **)self = lbl_1_data_124;
        *(void **)self = lbl_1_data_22C;
        self->b.f = b->f;
        self->b.obj = b->obj;
        res = self;
        o = res;
    }
    fn_1_1D2C4(thisP, o, key);
}

INTVEC *fn_1_6F0(INTVEC *thisP, s16 del)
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

INTVEC *fn_1_784(INTVEC *thisP, s16 del)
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

/* ===== Player controllers ===== */

PADCTRL *fn_1_2874(PADCTRL *thisP, CTRLOWNER *owner)
{
    CTRLBASE *base = &thisP->base;
    s32 pno;

    base->vtbl = lbl_1_data_1F8;
    base->owner = owner;
    fn_1_133BC(&base->ang, 1, 0.0f);
    thisP->base.vtbl = lbl_1_data_1D4;
    pno = owner->playerNo;
    thisP->padNo = GwPlayerConf[pno].padNo;
    return thisP;
}

#define BIND_G(bindfn, lisp, tbl, key) \
    { \
        PTMF a = *(PTMF *)(tbl); \
        PTMF b = a; \
        PTMF c = b; \
        PTMF *pc = &c; \
        BOUND bd; \
        BOUND *p1; \
        BOUND *p2; \
        BOUND *p3; \
        bd.f = c; \
        p1 = &bd; \
        bd.obj = thisP; \
        p2 = &bd; \
        p3 = &bd; \
        bindfn(lisp, p3, key); \
    }
#define BIND_F(bindfn, tbl, key) BIND_G(bindfn, &thisP->lis, tbl, key)
#define BIND(tbl, key) BIND_F(fn_1_41D8, tbl, key)

COMCTRL *fn_1_2B74(COMCTRL *thisP, CTRLOWNER *owner, s32 dif)
{
    CTRLBASE *base = &thisP->base;
    Vec dir;

    base->vtbl = lbl_1_data_1F8;
    base->owner = owner;
    fn_1_133BC(&base->ang, 1, 0.0f);
    thisP->base.vtbl = lbl_1_data_1C0;
    thisP->dif = dif;
    thisP->f60 = 0;
    thisP->f64 = 0.0f;
    thisP->n68 = 6;
    fn_1_1D0F0(&thisP->lis, 0);
    BIND(lbl_1_data_138, 1)
    BIND(lbl_1_data_144, 4)
    dir = thisP->base.owner->pos;
    thisP->dir.x = dir.x;
    thisP->dir.y = dir.y;
    thisP->dir.z = dir.z;
    thisP->vel.x = 0.0f;
    thisP->vel.y = 0.0f;
    thisP->vel.z = 0.0f;
    thisP->cb = *(PTMF *)lbl_1_data_150;
    return thisP;
}

void *fn_1_0(CTRLOWNER *owner, s32 idx)
{
    if (GwPlayerConf[idx].iscom != 0) {
        void *p = OpNew(0x80);

        if (p != 0) {
            p = fn_1_2B74(p, owner, GwPlayerConf[idx].dif);
        }
        return p;
    } else {
        void *p = OpNew(0x48);

        if (p != 0) {
            p = fn_1_2874(p, owner);
        }
        return p;
    }
}

/* ===== Job r1p2: player controller states ===== */

#pragma dont_inline off
/* Landing state: stomps actors under the player (see fn_1_1A18), bounces and plays a sound. */
void fn_1_CB8(PLAYEROBJ *thisP)
{
    MgActorPosGet(thisP->player->actor, &thisP->cur);
    if (thisP->cnt > 0) {
        thisP->cnt--;
        return;
    }
    if (thisP->state == 3) {
        s32 r = fn_1_1A18(thisP, &thisP->cur);

        if (r == 2) {
            f32 vel;

            CharModelLandDustCreate(thisP->model, &thisP->cur);
            if (thisP->player->actor->gravity != 0.0f) {
                f32 q = 1.0f + 8.0f * (10000.0f / thisP->player->actor->gravity);

                vel = thisP->player->actor->gravity
                    + thisP->player->actor->gravity * ((-1.0f + sqrtf(q)) * 0.5f);
            } else {
                vel = 0.0f;
            }
            MgActorVelYSet(thisP->player->actor, vel);
            fn_1_FB98(1, 0x5F9, &thisP->cur);
        }
    }
    if (thisP->mode != 1) {
        thisP->mode = 1;
        MgPlayerModeSet(thisP->player, 1);
    }
}
#pragma dont_inline on

/* ===== Job r1p2: listener / object teardown ===== */

/* Listener base dtor: unregisters `this` from every set in the event hub. */
void *fn_1_188A8(LISTENER *thisP, s16 del)
{
    if (thisP != 0) {
        EVHUB *tmp;
        EVHUB *hub;

        thisP->vtbl = lbl_1_data_14C0;
        tmp = lbl_1_bss_90;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile t2;
            EVNODE *volatile t1;
            EVNODE *volatile end;
            EVNODE *it;
            FUNCTOR *key;
            EVNODE *b0;
            EVNODE **pb;
            EVNODE **pe;
            EVNODE **pe2;

            key = (FUNCTOR *)thisP;
            pb = &hub->map.begin;
            b0 = *pb;
            t1 = b0;
            it = t1;
            pe = &hub->map.root;
            pe2 = pe;
            t2 = (EVNODE *)pe2;
            end = t2;
            while (it != end) {
                EVPAIR *pr = &it->pair;
                FNSET *st = &pr->set;

                fn_1_1905C(st, &key);
                fn_1_19204(&it);
            }
        }
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_124;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Listener dtor: deletes every registered delegate, frees the map, then runs the base dtor. */
void *fn_1_1D184(LISTENER *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_1540;
        {
            SPRNODE *volatile it;
            SPRNODE *volatile end;
            SPRNODE *volatile tb;
            SPRNODE *volatile te;
            SPRMAP *m;
            SPRMAP *m2;
            SPRNODE **pb;
            SPRNODE *b0;
            SPRNODE **pe;
            SPRNODE **pe2;

            m = thisP->map;
            m2 = m;
            pb = &m2->begin;
            b0 = *pb;
            tb = b0;
            it = tb;
            pe = &m2->root;
            pe2 = pe;
            te = (SPRNODE *)pe2;
            end = te;
            while (it != end) {
                SPRPAIR *pr = &it->pair;
                VOBJ *vp = pr->val;

                if (vp != 0) {
                    vp = vp->vtbl->dtor(vp, 1);
                }
                fn_1_19204((void *)&it);
            }
        }
        if (&thisP->map != 0) {
            SPRMAP *mm = thisP->map;

            if (mm != 0) {
                if (mm != 0) {
                    SPRNODE **rp;
                    SPRNODE **rp2;
                    SPRNODE **rq;
                    SPRNODE **rq2;

                    if (mm != 0) {
                        rq = &mm->root;
                        rp = rq;
                        if (*rp != 0) {
                            rq2 = &mm->root;
                            rp2 = rq2;
                            fn_1_1D6D0(mm, *rp2);
                        }
                    }
                }
                OpDelete(mm);
            }
        }
        fn_1_188A8(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* List node unlink. */
void *fn_1_2046C(LNODE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->prev->next = thisP->next;
        thisP->next->prev = thisP->prev;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Base object dtor (vtbl data_1588 at +8): unlinks itself from the object list. */
void *fn_1_1DE9C(LNODE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_1588;
        if (thisP != 0) {
            fn_1_2046C(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_810(PLAYEROBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->node.vtbl = lbl_1_data_AC;
        MgPlayerColDisable(thisP->player->actor);
        if (&thisP->motions != 0) {
            if (&thisP->motions != 0) {
                if (&thisP->motions != 0) {
                    s16 *const *p = &thisP->motions.data;

                    if (*p != 0) {
                        s16 **q = &thisP->motions.data;
                        s16 *d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        fn_1_1D184(&thisP->lis, -1);
        if (&thisP->sub != 0) {
            CTRLIN *o = thisP->sub;

            if (o != 0) {
                o = o->vtbl->dtor(o, 1);
            }
        }
        fn_1_1DE9C(&thisP->node, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* ===== Job r1p2: vectors, motion table, controller input ===== */

s16 *fn_1_1CA0(S16VEC *v, u32 idx)
{
    s16 *const *p;

    if (idx >= v->size) {
        fprintf(&__files[2], lbl_1_data_BC);
        fn_800F6464();
    }
    p = &v->data;
    return *p + idx;
}

#pragma dont_inline off
void fn_1_9AC(PLAYEROBJ *thisP, u32 idx, u8 loop, f32 time)
{
    if (thisP->motCur != idx) {
        s16 *p = fn_1_1CA0(&thisP->motions, idx);
        s16 mot = *p;
        u32 attr;

        CharModelAttrSet(thisP->model, 0x40000002);
        if (loop != 0) {
            attr = 0x40000001;
        } else {
            attr = 0;
        }
        CharMotionShiftSet(thisP->model, mot, 0.0f, time, attr);
        thisP->motCur = idx;
    }
}
#pragma dont_inline on

void fn_1_A58(PLAYEROBJ *thisP, u32 dataNum)
{
    s16 mot = CharMotionCreate(thisP->model, dataNum);
    s16 **pd = &thisP->motions.data;
    s16 *end = *pd + thisP->motions.size;

    fn_1_1D18(&thisP->motions, end, 1, &mot);
}

void fn_1_2544(CTRLIN *thisP)
{
    thisP->f4 = 0.0f;
    thisP->f8 = 0.0f;
    thisP->n10 = 0;
    thisP->fC = 0.0f;
    thisP->vtbl->update(thisP, &thisP->f4);
}

/* Returns 1 when the member function pointer is set. */
asm s32 fn_1_12D68(PTMF *cb)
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

asm void fn_1_12E3C(void)
{
    nofralloc
    lwz r0, 0x0(r12)
    lwz r11, 0x4(r12)
    lwz r12, 0x8(r12)
    add r3, r3, r0
    cmpwi r11, 0
    blt L_skip
    lwzx r12, r3, r12
    lwzx r12, r12, r11
L_skip:
    mtctr r12
    bctr
}

void fn_1_C34(register PLAYEROBJ *thisP)
{
    CTRLIN *c2;
    CTRLIN *c = thisP->sub;

    c2 = c;
    fn_1_2544(c2);
    if (fn_1_12D68(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x74
            bl fn_1_12E3C
            nop
        }
    }
    thisP->prev.x = thisP->cur.x;
    thisP->prev.y = thisP->cur.y;
    thisP->prev.z = thisP->cur.z;
}

/* std::vector<s16>::insert(pos, n, value): +0 capacity, +4 size, +8 buffer. */
#define S16VEC_MAX 0x7FFFFFFF

#pragma dont_inline off

static u32 VecAllocMax(void)
{
    return S16VEC_MAX;
}

static u32 VecMaxSize2(void)
{
    return VecAllocMax();
}

static u32 VecMaxSize(S16VEC *vec)
{
    return VecMaxSize2();
}

static u32 VecCapacity(S16VEC *vec)
{
    return vec->cap;
}

static s16 *VecEnd(S16VEC *vec)
{
    s16 **p = &vec->data;

    return *p + vec->size;
}

static void VecFill(u16 *dst, u32 n, u16 *val)
{
    while (n != 0) {
        *dst = *val;
        dst++;
        n--;
    }
}

void fn_1_1D18(S16VEC *vec, s16 *pos, u32 n, s16 *val)
{
    s16 *end;
    s32 elems;
    s32 idx;
    u32 newCount;
    u32 cap;
    s16 *old;
    s16 *buf;
    u32 max;

    if (n == 0) {
        return;
    }
    max = VecMaxSize(vec);
    if (n > max || vec->size > max - n) {
        fprintf(&__files[2], lbl_1_data_DA);
        fn_800F6464();
    }
    if (vec->size + n <= VecCapacity(vec)) {
        end = VecEnd(vec);
        elems = end - pos;
        if (end - (elems - n) <= val && val < end) {
            val += n;
        }
        if (elems != 0) {
            memmove(end + n - (end - pos), pos, (end - pos) * 2);
        }
        VecFill((u16 *)pos, n, (u16 *)val);
        vec->size += n;
        return;
    }
    {
        s16 **pd = &vec->data;

        idx = pos - *pd;
    }
    {
        s16 **pd = &vec->data;

        old = *pd;
    }
    newCount = vec->size + n;
    cap = (VecCapacity(vec) != 0) ? VecCapacity(vec) : 1;
    while (newCount > cap) {
        if (cap < (max >> 1)) {
            cap <<= 1;
        } else {
            cap = max;
        }
    }
    {
        s16 **pd = &vec->data;

        buf = OpNew(cap * 2);
        if (buf == 0) {
            fprintf(&__files[2], (const char *)lbl_1_data_F7);
            fn_800F6464();
        }
        *pd = buf;
    }
    {
        s16 **pd = &vec->data;

        VecFill((u16 *)(*pd + idx), n, (u16 *)val);
    }
    if (old != 0) {
        s16 **pd = &vec->data;

        memcpy(*pd, old, ((old + idx) - old) * 2);
        pd = &vec->data;
        memcpy(*pd + idx + n, old + idx, ((old + vec->size) - (old + idx)) * 2);
        OpDelete(old);
    }
    vec->size = newCount;
    vec->cap = cap;
}
#pragma dont_inline on

/* Falling / stomped state: despawns the player when it drops out of the stage or is hit from the side
 * (fn_1_1A18 == 1), bounces on a stomp (== 2), clamps the position and writes it back to the actor. */
#pragma dont_inline off
void fn_1_F24(PLAYEROBJ *thisP)
{
    Vec pos;
    f32 rotY;
    s32 r;
    Vec tmp;

    MgActorPosGet(thisP->player->actor, &pos);
    MgActorRotYGet(thisP->player->actor, &rotY);
    if (pos.y <= -1000.0f) {
        PTMF cb;

        thisP->f34 = 0;
        thisP->f35 = 1;
        MgPlayerVibrateKill(thisP->player);
        MgPlayerDespawn(thisP->player);
        cb = *(PTMF *)lbl_1_data_3C;
        thisP->cb = cb;
    }
    r = fn_1_1A18(thisP, &pos);
    if (r == 1) {
        PTMF cb;

        thisP->f34 = 0;
        thisP->f35 = 1;
        Hu3DModelShadowReset(thisP->shadow);
        if (thisP->motCur != 2) {
            s16 *p = fn_1_1CA0(&thisP->motions, 2);
            s16 mot = *p;

            CharModelAttrSet(thisP->model, 0x40000002);
            CharMotionShiftSet(thisP->model, mot, 0.0f, 8.0f, 0x40000001);
            thisP->motCur = 2;
        }
        Hu3DModelAttrReset(thisP->shadow, 1);
        MgPlayerVibrateKill(thisP->player);
        MgPlayerDespawn(thisP->player);
        cb = *(PTMF *)lbl_1_data_48;
        thisP->cb = cb;
    } else if (r == 2) {
        f32 vel;

        CharModelLandDustCreate(thisP->model, &pos);
        if (thisP->player->actor->gravity != 0.0f) {
            f32 q = 1.0f + 8.0f * (10000.0f / thisP->player->actor->gravity);

            vel = thisP->player->actor->gravity + thisP->player->actor->gravity * ((-1.0f + sqrtf(q)) * 0.5f);
        } else {
            vel = 0.0f;
        }
        MgActorVelYSet(thisP->player->actor, vel);
        fn_1_FB98(1, 0x5F9, &thisP->cur);
    }
    if (pos.x > 1000.0f) {
        pos.x = 1000.0f;
    }
    if (pos.x < -1000.0f) {
        pos.x = -1000.0f;
    }
    pos.z = 0.0f;
    thisP->cur.x = pos.x;
    thisP->cur.y = pos.y;
    thisP->cur.z = pos.z;
    thisP->rotY = rotY;
    MgActorPosSetRaw(thisP->player->actor, &pos);
    MgActorRotYSet(thisP->player->actor, rotY);
}
#pragma dont_inline on

/* ===== Job r1p2: player state enter / message handlers ===== */

#define SET_CB(dst, src)     do {         PTMF cbTmp = *(PTMF *)(src);         (dst) = cbTmp;     } while (0)

void fn_1_1838(PLAYEROBJ *thisP)
{
    SET_CB(thisP->cb, lbl_1_data_88);
}

void fn_1_187C(PLAYEROBJ *thisP)
{
    MgPlayerAttrReset(thisP->player, 1);
    SET_CB(thisP->cb, lbl_1_data_94);
}

void fn_1_18E8(PLAYEROBJ *thisP)
{
    if (thisP->f34 != 0) {
        MgPlayerAttrSet(thisP->player, 1);
        SET_CB(thisP->cb, lbl_1_data_A0);
    }
}

/* Message handler: for the first three slots, plays motion 3 once and registers a winner. */
void fn_1_1960(PLAYEROBJ *thisP, STATEMSG *msg)
{
    s32 slot = *msg->arg;

    if (slot < 3) {
        if (thisP->f34 != 0 && thisP->motCur != 3) {
            s16 *p = fn_1_1CA0(&thisP->motions, 3);
            s16 mot = *p;

            CharModelAttrSet(thisP->model, 0x40000002);
            CharMotionShiftSet(thisP->model, mot, 0.0f, 8.0f, 0);
            thisP->motCur = 3;
        }
        GameShell_WinnerAdd(thisP->playerNo);
    }
}

void fn_1_9CAC(Vec *dst, void *src)
{
    *dst = *(Vec *)((u8 *)src + 0x14);
}

/* Yaw angle in degrees of a direction vector (atan2(x, z)). */
f32 fn_1_CCF8(Vec *v)
{
    return 180.0 * atan2(v->x, v->z) / 3.141592653589793;
}

#pragma dont_inline off
/* Turns `*cur` (degrees) toward `*tgt` by at most rate * (distance / 180, min 0.2) degrees.
 * Returns 1 once the target angle is reached. */
s32 fn_1_CD50(f32 *cur, f32 *tgt, f32 *rate)
{
    f32 t;
    f32 ad;
    f32 k;
    f32 step;
    s32 dir;

    *cur = fmod(*cur, 360.0);
    if (*cur > 180.0f) {
        *cur = *cur - 360.0f;
    } else if (*cur <= -180.0f) {
        *cur = *cur + 360.0f;
    }
    t = fmod(*tgt, 360.0);
    if (t > 180.0f) {
        t = t - 360.0f;
    } else if (t <= -180.0f) {
        t = t + 360.0f;
    }
    if (*cur == t) {
        return 1;
    }
    ad = fabs(*cur - t);
    dir = 1;
    if (*cur < t) {
        dir *= -1;
    }
    if (ad > 180.0f) {
        dir *= -1;
    }
    k = 0.0f;
    if (ad > 180.0f) {
        k = (360.0 - fabs(*cur - t)) / 180.0;
    } else {
        k = fabs(*cur - t) / 180.0;
    }
    if (k < 0.2f) {
        k = 0.2f;
    }
    step = *rate * k;
    if (ad > step) {
        *cur = *cur - step * dir;
    } else {
        *cur = t;
        return 1;
    }
    return 0;
}
#pragma dont_inline on

/* Turning state: faces the object in bss_10; once the yaw is reached, switches state and plays motion 0. */
#pragma dont_inline off
void fn_1_16C8(PLAYEROBJ *thisP)
{
    f32 rotY;
    Vec target;
    Vec diff;
    Vec tmp;
    f32 yaw;
    void *obj3;
    void *obj2;
    void *obj;

    MgActorRotYGet(thisP->player->actor, &rotY);
    obj = lbl_1_bss_10;
    obj2 = obj;
    obj3 = obj2;
    fn_1_9CAC(&tmp, obj3);
    target.x = tmp.x;
    target.y = tmp.y;
    target.z = tmp.z;
    PSVECSubtract(&target, &thisP->cur, &diff);
    yaw = fn_1_CCF8(&diff);
    if ((u8)fn_1_CD50(&rotY, &yaw, &lbl_1_data_78)) {
        thisP->f35 = 1;
        SET_CB(thisP->cb, lbl_1_data_7C);
        if (thisP->motCur != 0) {
            s16 *p = fn_1_1CA0(&thisP->motions, 0);
            s16 mot = *p;

            CharModelAttrSet(thisP->model, 0x40000002);
            CharMotionShiftSet(thisP->model, mot, 0.0f, 8.0f, 0x40000001);
            thisP->motCur = 0;
        }
    }
    thisP->rotY = rotY;
    MgActorRotYSet(thisP->player->actor, rotY);
}
#pragma dont_inline on

/* Falling state of the shadow model: wraps z, applies gravity until the model drops below -1000. */
void fn_1_1358(PLAYEROBJ *thisP)
{
    Vec pos;

    Hu3DModelPosGet(thisP->shadow, &pos);
    if (pos.z > -300.0f) {
        pos.z = pos.z - 6.666666666666667;
    }
    if (thisP->vibrated == 0) {
        omVibrate(thisP->playerNo, 20, 20, 0);
        thisP->vibrated = 1;
    }
    if (pos.y > -1000.0f) {
        pos.y = pos.y + thisP->fallVel;
        if (thisP->fallVel > -33.333333333333336) {
            thisP->fallVel = thisP->fallVel - 2.2222222222222223;
        }
    } else {
        PTMF cb;

        Hu3DModelAttrSet(thisP->shadow, 1);
        cb = *(PTMF *)lbl_1_data_54;
        thisP->cb = cb;
    }
    thisP->cur.x = pos.x;
    thisP->cur.y = pos.y;
    thisP->cur.z = pos.z;
    Hu3DModelPosSetV(thisP->shadow, &pos);
    MgActorPosSetRaw(thisP->player->actor, &pos);
}

/* Hurt / recovery state: waits out cnt50, then plays motion 1; despawns the player below -1000. */
#pragma dont_inline off
void fn_1_14C4(PLAYEROBJ *thisP)
{
    Vec pos;
    f32 rotY;

    MgActorPosGet(thisP->player->actor, &pos);
    MgActorRotYGet(thisP->player->actor, &rotY);
    if ((u16)MgPlayerModeAttrCheck(thisP->player, 0x10) == 0) {
        MgPlayerAttrSet(thisP->player, 1);
        if (thisP->cnt50 > 0) {
            thisP->cnt50--;
        } else {
            if (thisP->motCur != 1) {
                s16 *p = fn_1_1CA0(&thisP->motions, 1);
                s16 mot = *p;

                CharModelAttrSet(thisP->model, 0x40000002);
                CharMotionShiftSet(thisP->model, mot, 0.0f, 8.0f, 0x40000001);
                thisP->motCur = 1;
            }
            SET_CB(thisP->cb, lbl_1_data_60);
        }
    }
    if (pos.y <= -1000.0f) {
        thisP->f34 = 0;
        thisP->f35 = 1;
        MgPlayerVibrateKill(thisP->player);
        MgPlayerDespawn(thisP->player);
        Hu3DModelAttrSet(thisP->shadow, 1);
        SET_CB(thisP->cb, lbl_1_data_6C);
    }
    pos.z = 0.0f;
    thisP->cur.x = pos.x;
    thisP->cur.y = pos.y;
    thisP->cur.z = pos.z;
    thisP->rotY = rotY;
    MgActorPosSetRaw(thisP->player->actor, &pos);
    MgActorRotYSet(thisP->player->actor, rotY);
}
#pragma dont_inline on

/* ===== Job r1p2: actor manager accessors ===== */

s32 fn_1_8AAC(ACTORMGR *thisP, Vec *out, s32 idx)
{
    ACTOR **it;
    ACTOR **end;
    ACTOR ***pb;
    ACTOR **b0;
    ACTOR **b1;
    ACTOR ***pe;
    ACTOR **e0;
    ACTOR **e1;
    s32 i;

    pb = (ACTOR ***)&thisP->list.data;
    b0 = *pb;
    b1 = b0;
    it = b1;
    pe = (ACTOR ***)&thisP->list.data;
    e0 = *pe + thisP->list.size;
    e1 = e0;
    end = e1;
    i = 0;
    while (it != end) {
        ACTOR *a = *it;

        if (i == idx) {
            Vec v = a->pos;

            out->x = v.x;
            out->y = v.y;
            out->z = v.z;
            return 1;
        }
        it++;
        i++;
    }
    return 0;
}

s32 fn_1_8B64(ACTORMGR *thisP, Vec *out, s32 idx)
{
    ACTOR **it;
    ACTOR **end;
    ACTOR ***pb;
    ACTOR **b0;
    ACTOR **b1;
    ACTOR ***pe;
    ACTOR **e0;
    ACTOR **e1;
    s32 i;

    pb = (ACTOR ***)&thisP->list.data;
    b0 = *pb;
    b1 = b0;
    it = b1;
    pe = (ACTOR ***)&thisP->list.data;
    e0 = *pe + thisP->list.size;
    e1 = e0;
    end = e1;
    i = 0;
    while (it != end) {
        ACTOR *a = *it;

        if (i == idx) {
            Vec v = a->target;

            out->x = v.x;
            out->y = v.y;
            out->z = v.z;
            return 1;
        }
        it++;
        i++;
    }
    return 0;
}

s32 fn_1_8C1C(ACTORMGR *thisP, u8 *out, s32 idx)
{
    ACTOR **it;
    ACTOR **end;
    ACTOR ***pb;
    ACTOR **b0;
    ACTOR **b1;
    ACTOR ***pe;
    ACTOR **e0;
    ACTOR **e1;
    s32 i;

    pb = (ACTOR ***)&thisP->list.data;
    b0 = *pb;
    b1 = b0;
    it = b1;
    pe = (ACTOR ***)&thisP->list.data;
    e0 = *pe + thisP->list.size;
    e1 = e0;
    end = e1;
    i = 0;
    while (it != end) {
        ACTOR *a = *it;

        if (i == idx) {
            u8 f = a->flag;

            *out = f;
            return 1;
        }
        it++;
        i++;
    }
    return 0;
}

s32 fn_1_8CAC(ACTORMGR *thisP, s32 idx)
{
    ACTOR **it;
    ACTOR **end;
    ACTOR ***pb;
    ACTOR **b0;
    ACTOR **b1;
    ACTOR ***pe;
    ACTOR **e0;
    ACTOR **e1;
    s32 i;

    pb = (ACTOR ***)&thisP->list.data;
    b0 = *pb;
    b1 = b0;
    it = b1;
    pe = (ACTOR ***)&thisP->list.data;
    e0 = *pe + thisP->list.size;
    e1 = e0;
    end = e1;
    i = 0;
    while (it != end) {
        ACTOR *a = *it;

        if (i == idx) {
            PTMF cb;

            a->flag = 0;
            a->f34 = 16.666666f;
            a->target.x = 0.0f;
            a->target.y = -1.0f;
            a->target.z = 0.0f;
            cb = *(PTMF *)lbl_1_data_354;
            a->cb = cb;
            return 1;
        }
        it++;
        i++;
    }
    return 0;
}

/* Checks the actors of the manager against `pos`: 0 = nothing, 1 = overlap, 2 = overlap from above
 * (the actor is then reset by fn_1_8CAC). */
s32 fn_1_1A18(PLAYEROBJ *thisP, Vec *pos)
{
    ACTORMGR *mgr;
    ACTORMGR *m2;
    ACTORMGR *m3;
    s32 ret;
    s32 i;

    mgr = lbl_1_bss_14;
    m2 = mgr;
    m3 = m2;
    ret = 0;
    i = 0;
    while (1) {
        Vec p;
        u8 flag;
        Vec tgt;
        Vec scaled;
        Vec diff;
        f32 dist;

        if (!(u8)fn_1_8AAC(m3, &p, i)) {
            break;
        }
        fn_1_8C1C(m3, &flag, i);
        if (flag != 0) {
            fn_1_8B64(m3, &tgt, i);
            PSVECScale(&tgt, &scaled, lbl_1_rodata_A0);
            PSVECAdd(&scaled, &p, &p);
            PSVECSubtract(pos, &p, &diff);
            dist = PSVECMag(&diff);
            if (!(dist > lbl_1_rodata_A4) && !(p.x + lbl_1_rodata_88.z < pos->x - lbl_1_rodata_94.x)
                && !(p.x - lbl_1_rodata_88.z > pos->x + lbl_1_rodata_94.x)
                && !(p.y + lbl_1_rodata_88.y < pos->y)
                && !(p.y - lbl_1_rodata_88.y > pos->y + lbl_1_rodata_94.y)) {
                if (thisP->prev.y > p.y + lbl_1_rodata_88.y * lbl_1_rodata_A8) {
                    fn_1_8CAC(m3, i);
                    ret = 2;
                } else {
                    ret = 1;
                }
            }
        }
        i++;
    }
    return ret;
}

/* ===== Job r1p2: positional sound effect ===== */

#pragma dont_inline off
/* First camera whose bit is set in mask. */
static HU3D_CAMERA *SndCamera(u16 mask)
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

static SNDVIEW *SndView(u16 mask)
{
    s32 i;
    SNDVIEW *v;

    v = lbl_1_data_6E8;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_6E8;
}

/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */
static f32 SndProject(Vec *pos, Vec *out, HU3D_CAMERA *cam, SNDVIEW *view)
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

/* Maps a -1..1 screen position to lo..hi, clamped. */
static s16 SndPan(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);
    s32 r;
    s32 r2;

    if (v < range[0]) {
        r = range[0];
    } else {
        if (v > range[1]) {
            r2 = range[1];
        } else {
            r2 = v;
        }
        r = r2;
    }
    return r;
}

void fn_1_FB98(u16 mask, s32 id, Vec *pos)
{
    SNDVIEW *view;
    SNDVIEW *v;
    Vec out;
    f32 dist;
    s16 pan;

    v = SndView(mask);
    view = v;
    dist = SndProject(pos, &out, SndCamera(mask), view);
    pan = SndPan(&out.x, (s32 *)view);
    HuAudFXPlayPan(id, pan);
}
#pragma dont_inline on

/* ===== Job r1p2: small dtors and ctors ===== */

INTVEC *fn_1_1C1C(INTVEC *thisP, s16 del)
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

void *fn_1_20C8(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = lbl_1_data_114;
        if (thisP != 0) {
            *thisP = lbl_1_data_124;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

CTRLHOLDER *fn_1_2134(CTRLHOLDER *thisP, s16 del)
{
    CTRLIN *c;

    if (thisP != 0) {
        c = thisP->ctrl;
        if (c != 0) {
            c = c->vtbl->dtor(c, 1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_2260(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = lbl_1_data_124;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Calls the bound member function pointer with `arg` on the bound object. */
void fn_1_22B8(BOUNDOBJ *thisP, void *arg)
{
    register BOUNDOBJ *self = thisP;
    register void *obj = self->b.obj;

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, self, 4
        bl fn_1_12E3C
        nop
    }
}

void fn_1_23A0(FUNCTOR1C *thisP, s32 val)
{
    thisP->vtbl = lbl_1_data_20C;
    thisP->val = val;
}

void *fn_1_23B4(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = lbl_1_data_20C;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

CTRLBASE *fn_1_2484(CTRLBASE *thisP, CTRLOWNER *owner)
{
    thisP->vtbl = lbl_1_data_1F8;
    thisP->owner = owner;
    fn_1_133BC(&thisP->ang, 1, 0.0f);
    return thisP;
}

void *fn_1_13450(void *thisP, s16 del)
{
    if (thisP != 0) {
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

CTRLBASE *fn_1_24E0(CTRLBASE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_1F8;
        fn_1_13450(&thisP->ang, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* ===== Job r1p2: input slot queries, COM controller dtor ===== */

s32 fn_1_25704(INSLOT *inp)
{
    return GwPlayerConf[inp->slot].iscom != 0;
}

/* Pad number of the slot, -1 for COM players. */
s32 fn_1_25664(INSLOT *inp)
{
    s32 pad;

    if ((u8)fn_1_25704(inp)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[inp->slot].padNo;
    }
    return pad;
}

void fn_1_13920(ANGLEOBJ *o)
{
    o->f14 *= 0.9;
    o->f18 *= 0.9;
    o->btnDown = 0;
    o->btn = 0;
}

COMCTRL *fn_1_2DD4(COMCTRL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_1C0;
        fn_1_1D184(&thisP->lis, -1);
        if (&thisP->base != 0) {
            thisP->base.vtbl = lbl_1_data_1F8;
            fn_1_13450(&thisP->base.ang, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Samples the owner's stick and buttons (the owner holds the player slot at +0x10). */
#pragma dont_inline off
void fn_1_25DC(PADCTRL *thisP, PADIN *out)
{
    s32 pad = fn_1_25664((INSLOT *)((u8 *)thisP->base.owner + 0x10));
    f32 x = HuPadStkXf[pad];
    f32 y = HuPadSubStkYf[pad];
    f64 len = sqrt(x * x + y * y);

    out->x = x;
    out->y = y;
    out->len = len;
    out->btnDown = HuPadBtnDown[pad];
    out->btn = HuPadBtn[pad];
}
#pragma dont_inline on

#pragma dont_inline off
void fn_1_2910(PADCTRL *thisP, PADIN *out)
{
    s32 pad = thisP->padNo;
    f32 x = HuPadStkXf[pad];
    f32 y = HuPadStkYf[pad];
    f64 len = sqrt(x * x + y * y);

    out->x = x;
    out->y = y;
    out->len = len;
    out->btnDown = HuPadBtnDown[pad];
    out->btn = HuPadBtn[pad];
}
#pragma dont_inline on

/* ===== Job r1p3 ===== */

/* Converts the virtual stick (+-10 range) to pad values and feeds the player. */
void fn_1_13784(ANGLEOBJ *o, MGPLAYER *player)
{
    f32 cx;
    f32 x;
    f32 cy;
    f32 y;
    s32 ix;
    s32 iy;

    x = o->f14 / 10.0f;
    if (x < -1.0f) {
        cx = -1.0f;
    } else if (x > 1.0f) {
        cx = 1.0f;
    } else {
        cx = x;
    }
    ix = 56.0f * cx;
    y = o->f18 / 10.0f;
    if (y < -1.0f) {
        cy = -1.0f;
    } else if (y > 1.0f) {
        cy = 1.0f;
    } else {
        cy = y;
    }
    iy = 56.0f * cy;
    MgPlayerPadSet(player, ix, iy, o->btnDown, o->btn | o->btnDown);
    fn_1_13920(o);
}

/* COM controller update: sample the stick into the player, then run the callback. */
void fn_1_2E58(register COMCTRL *thisP, void *arg)
{
    CTRLOWNER *owner = thisP->base.owner;
    MGPLAYER *player = owner->player;
    MGPLAYER *p2 = player;

    fn_1_13784(&thisP->base.ang, p2);
    if (fn_1_12D68(&thisP->cb)) {
        asm {
            mr r3, thisP
            lwz r4, arg
            addi r12, thisP, 0x74
            bl fn_1_12E3C
            nop
        }
    }
}

void fn_1_13534(ANGLEOBJ *o)
{
    o->btnDown |= 0x100;
}

void fn_1_13544(ANGLEOBJ *o)
{
    o->btn |= 0x100;
}

#pragma dont_inline off
/* genrand_int32. */
static u32 MtNext(MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_930[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_930[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_930[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}

/* genrand_int31. */
u32 fn_1_24960(MT *r)
{
    return MtNext(r) >> 1;
}
#pragma dont_inline on

void RandSeed(u32 seed)
{
    fn_1_2459C(&Rng, seed);
}

u32 RandNext(void)
{
    return fn_1_24960(&Rng);
}

s32 RandMod(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_24960(&Rng) % n;
    }
    return r;
}

#pragma dont_inline off
/* genrand_real: a tempered word scaled to [0, 1). */
f32 fn_1_24AF8(MT *r)
{
    return lbl_1_rodata_938 * MtNext(r);
}
#pragma dont_inline on

f32 fn_1_26660(f32 a, f32 b)
{
    return a + (b - a) * fn_1_24AF8(&Rng);
}

/* Shortest signed distance from a to b on the wrapped range. */
f32 fn_1_13C60(FRANGE *r, f32 a, f32 b)
{
    f32 d;
    f32 x;
    f32 y;
    f32 ad;
    f32 t;
    f32 res;
    s32 sgn;

    WRAP_INTO(x, r, b);
    WRAP_INTO(y, r, a);
    d = x - y;
    if (d < lbl_1_rodata_570) {
        t = -d;
    } else {
        t = d;
    }
    ad = t;
    if (ad < r->len * lbl_1_rodata_580) {
        res = d;
    } else {
        if (d < lbl_1_rodata_570) {
            sgn = 1;
        } else {
            sgn = -1;
        }
        res = (r->len - ad) * sgn;
    }
    return res;
}

f32 fn_1_139A8(FRANGE *r, f32 target)
{
    return fn_1_13C60(r, r->val, target);
}

/* Wraps v into the range. */
f32 fn_1_13A58(FRANGE *r, f32 v)
{
    if (v < r->min) {
        return r->max - (f32)fmod(r->min - v, r->len);
    } else if (v >= r->max) {
        return r->min + (f32)fmod(v - r->max, r->len);
    }
    return v;
}

/* Turns the value toward target by rate times the shortest distance. */
void fn_1_139E4(FRANGE *r, f32 target, f64 rate)
{
    f32 d = fn_1_13C60(r, r->val, target);

    r->val = fn_1_13A58(r, r->val + rate * d);
}

/* COM stick: converts a world direction into a stick vector relative to the camera and steers the angle. */
void fn_1_13554(ANGLEOBJ *o, Vec *dir, f32 speed)
{
    Vec v = lbl_1_rodata_574;
    Vec pos;
    Vec up;
    Vec target;
    Mtx mtx;
    f32 angle;
    f32 k;
    f32 diff;
    f32 t;
    f32 absDiff;
    f32 mag;
    f32 len;
    f32 rate;

    v.x = dir->x;
    v.z = dir->z;
    Hu3DCameraPosGet(o->id, &pos, &up, &target);
    target.y = pos.y;
    C_MTXLookAt(mtx, &pos, &up, &target);
    PSMTXMultVecSR(mtx, &v, &v);
    angle = atan2(v.x, v.z);
    diff = 0.5f * fn_1_139A8(&o->range, angle);
    t = __fabsf(diff);
    absDiff = t;
    k = 1.0 - absDiff / 3.141592653589793;
    mag = PSVECMag(&v);
    len = k * mag;
    if (speed < 0.1f) {
        rate = 0.1f;
    } else if (speed > 1.0f) {
        rate = 1.0f;
    } else {
        rate = speed;
    }
    fn_1_139E4(&o->range, angle, rate);
    o->f14 = len * sin(fn_1_13AF4(&o->range.min));
    o->f18 = -len * cos(fn_1_13AF4(&o->range.min));
}

/* ===== state enter handlers and small state objects ===== */

#pragma dont_inline off
static ACTORMGR *ComActorMgr(void)
{
    return lbl_1_bss_14;
}

static CTRLOWNER *ComOwner(COMCTRL *c)
{
    return c->base.owner;
}

static s32 OwnerCnt(CTRLOWNER *o)
{
    return o->f48;
}

static STAGEOBJ *Stage(void)
{
    return (STAGEOBJ *)lbl_1_bss_28[0];
}

static f32 StageDirY(STAGEOBJ *s)
{
    return s->dir.y;
}

/* COM controller brain: picks a horizontal move direction (vel.x) and A presses from the actor
 * list. Branch 1 (player mode attr 0x10 clear): looks for actors to stomp (state 1, above) or
 * avoid (state 2), presses A depending on the difficulty. Branch 2 (attr 0x10 set). Then clamps
 * to the stage and feeds the steering fn_1_13554. */
void fn_1_2EDC(COMCTRL *thisP)
{
    ACTORMGR *mgr;
    CTRLOWNER *owner;
    STAGEOBJ *st;
    Vec dir;
    Vec tmp;
    Vec pos;
    Vec near2;
    Vec best;
    Vec sub;
    Vec v2;
    s32 state[10];
    u8 flag;
    s32 i;
    s32 j;
    s32 kind;
    s32 found;
    s32 any;
    s32 go;
    f32 dy;
    f32 dx;
    f32 adx;
    f32 lim;
    f32 sc;
    f32 best1;
    f32 best2;
    f32 d;
    f32 ad;
    Vec near1;

    mgr = ComActorMgr();
    dir = ComOwner(thisP)->pos;
    thisP->dir.x = dir.x;
    thisP->dir.y = dir.y;
    thisP->dir.z = dir.z;
    thisP->vel.x = 0.0f;
    thisP->vel.y = 0.0f;
    thisP->vel.z = 0.0f;
    if (!MgPlayerModeAttrCheck(ComOwner(thisP)->player, 0x10)) {
        found = 0;
        best2 = 1000.0f;
        best1 = 1000.0f;
        for (i = 0; i < 10; i++) {
            state[i] = -1;
        }
        for (i = 0;; i++) {
            if (!(u8)fn_1_8AAC(mgr, &pos, i)) {
                break;
            }
            fn_1_8C1C(mgr, &flag, i);
            if (flag == 0) {
                continue;
            }
            dy = pos.y - thisP->dir.y;
            dx = pos.x - thisP->dir.x;
            adx = __fabs(dx);
            if (dy > 450.0f) {
                continue;
            }
            if (dy < -40.0f) {
                continue;
            }
            st = Stage();
            if (StageDirY(st) == 1.0f) {
                sc = 2.0f;
            } else {
                sc = 1.5f;
            }
            lim = 100.0f * sc;
            fn_1_8B64(mgr, &v2, i);
            if (dy > lim) {
                if (adx > 200.0f) {
                    continue;
                }
                if (dy < best1 && dy > 150.0f) {
                    best1 = dy;
                    near1.x = pos.x;
                    near1.y = pos.y;
                    near1.z = pos.z;
                }
                state[i] = 1;
            } else {
                if (adx > 300.0f) {
                    continue;
                }
                if (adx < best2) {
                    best2 = adx;
                    near2.x = pos.x;
                    near2.y = pos.y;
                    near2.z = pos.z;
                }
                state[i] = 2;
                found = 1;
            }
        }
        if (found) {
            any = 0;
            for (j = 0; j < 10; j++) {
                if (state[j] == 1) {
                    any = 1;
                    break;
                }
            }
            if (any) {
                if (thisP->dif == 0) {
                    fn_1_13534(&thisP->base.ang);
                } else if (thisP->dir.x > near2.x && thisP->dir.x <= 400.0f) {
                    thisP->vel.x = 1.0f;
                } else if (thisP->dir.x < near2.x && thisP->dir.x >= -400.0f) {
                    thisP->vel.x = -1.0f;
                }
                if (thisP->dir.x > 400.0f || thisP->dir.x < -400.0f) {
                    fn_1_13534(&thisP->base.ang);
                }
            } else {
                go = 1;
                switch (thisP->dif) {
                case 0:
                    if ((s32)RandNext() % 10 < 7) {
                        go = 0;
                    }
                    break;
                case 1:
                    if ((s32)RandNext() % 10 < 4) {
                        go = 0;
                    }
                    break;
                case 2:
                    if ((s32)RandNext() % 10 == 0) {
                        go = 0;
                    }
                    break;
                }
                d = near2.x - thisP->dir.x;
                if (d > 0.0f && v2.x == -1.0f) {
                    go = 0;
                }
                if (d < 0.0f && v2.x == 1.0f) {
                    go = 0;
                }
                if (go) {
                    fn_1_13534(&thisP->base.ang);
                }
            }
        } else {
            any = 0;
            for (j = 0; j < 10; j++) {
                if (state[j] == 1) {
                    any = 1;
                    break;
                }
            }
            if (any && thisP->dif != 0 && thisP->dif != 1) {
                if (v2.x >= 0.0f) {
                    thisP->vel.x = -1.0f;
                } else {
                    thisP->vel.x = 1.0f;
                }
            } else if (!any) {
                if (thisP->f60) {
                    d = thisP->f64 - thisP->dir.x;
                    ad = __fabs(d);
                    if (ad >= 20.0f) {
                        if (thisP->f64 > thisP->dir.x) {
                            thisP->vel.x = 1.0f;
                        } else {
                            thisP->vel.x = -1.0f;
                        }
                        i = (s32)(12.0f + RandMod(30));
                        if (OwnerCnt(ComOwner(thisP)) > i) {
                            owner = thisP->base.owner;
                            owner->f44 = 0;
                            owner->f48 = 0;
                            thisP->f64 = fn_1_26660(-400.0f, 400.0f);
                        }
                    } else {
                        thisP->f60 = 0;
                        thisP->n68 = (s32)(60.0f + RandMod(60));
                    }
                } else if (thisP->n68 > 0) {
                    thisP->n68--;
                } else {
                    thisP->f60 = 1;
                    thisP->f64 = fn_1_26660(-400.0f, 400.0f);
                }
            }
            if (thisP->dir.x > 400.0f) {
                thisP->vel.x = -1.0f;
            }
            if (thisP->dir.x < -400.0f) {
                thisP->vel.x = 1.0f;
            }
        }
    } else {
        kind = 0;
        for (i = 0;; i++) {
            s32 dist = 300;

            if (!(u8)fn_1_8AAC(mgr, &pos, i)) {
                break;
            }
            fn_1_8C1C(mgr, &flag, i);
            if (flag == 0) {
                continue;
            }
            PSVECSubtract(&pos, &thisP->dir, &sub);
            if (PSVECMag(&sub) > dist) {
                continue;
            }
            dy = pos.y - thisP->dir.y;
            if (dy > 300.0f) {
                continue;
            }
            if (dy < -100.0f) {
                continue;
            }
            if (dy < -50.0f) {
                kind = 1;
            } else {
                kind = 2;
            }
            dist = (s32)PSVECMag(&sub);
            best.x = pos.x;
            best.y = pos.y;
            best.z = pos.z;
        }
        if (kind == 1) {
            if (best.x > thisP->dir.x) {
                thisP->vel.x = 1.0f;
            } else {
                thisP->vel.x = -1.0f;
            }
        } else if (kind == 2) {
            if (best.x > thisP->dir.x) {
                thisP->vel.x = -1.0f;
            } else {
                thisP->vel.x = 1.0f;
            }
        } else {
            if (thisP->f60) {
                d = thisP->f64 - thisP->dir.x;
                ad = __fabs(d);
                if (ad >= 20.0f) {
                    if (thisP->f64 > thisP->dir.x) {
                        thisP->vel.x = 1.0f;
                    } else {
                        thisP->vel.x = -1.0f;
                    }
                } else {
                    thisP->f60 = 0;
                    thisP->n68 = (s32)(60.0f + RandMod(60));
                }
            } else if (thisP->n68 > 0) {
                thisP->n68--;
            } else {
                thisP->f60 = 1;
                thisP->f64 = fn_1_26660(-350.0f, 350.0f);
            }
        }
        fn_1_13544(&thisP->base.ang);
    }
    if (thisP->dir.x > 420.0f) {
        thisP->vel.x = -1.0f;
    }
    if (thisP->dir.x < -420.0f) {
        thisP->vel.x = 1.0f;
    }
    if (thisP->vel.x != 0.0f) {
        PSVECNormalize(&thisP->vel, &thisP->vel);
    }
    PSVECScale(&thisP->vel, &tmp, 9.333333f);
    fn_1_13554(&thisP->base.ang, &tmp, 0.1f);
}
#pragma dont_inline on

void fn_1_3B34(COMCTRL *thisP)
{
    SET_CB(thisP->cb, lbl_1_data_15C);
}

void fn_1_3B78(COMCTRL *thisP)
{
    SET_CB(thisP->cb, lbl_1_data_168);
}

void fn_1_40AC(FSMOBJ *thisP)
{
    SET_CB(thisP->cb, lbl_1_data_1A4);
}

FSMOBJ *fn_1_3D8C(FSMOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_1B0;
        fn_1_1D184(&thisP->lis, -1);
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_20C;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_3E04(register FSMOBJ *thisP, void *arg)
{
    if (fn_1_12D68(&thisP->cb)) {
        asm {
            mr r3, thisP
            lwz r4, arg
            addi r12, thisP, 0x34
            bl fn_1_12E3C
            nop
        }
    }
}

/* ===== delayed event queue and event send ===== */

#pragma dont_inline off
#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;

/* greater<>: the entry due earlier is the top. */
static u8 QEntGt(QENT *a, QENT *b)
{
    u8 r = a->time > b->time;

    return r;
}

/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMP(t, s) \
    (t).msg = (s)->msg; \
    (t).time = (s)->time;

/* push_heap: sift the last element up. */
void fn_1_1CBEC(QENT *first, QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    QENT *pp;
    QENT *cp;

    if (n >= 2) {
        n--;
        parent = (n - 1) / 2;
        pp = first + parent;
        cp = first + n;
        if (QEntGt(pp, cp)) {
            QENT tmp;

            QENT_TMP(tmp, cp)
            do {
                QENT_COPY(cp, pp)
                cp = pp;
                if (cp == first) {
                    break;
                }
                parent = (parent - 1) / 2;
                pp = first + parent;
            } while (QEntGt(pp, &tmp));
            QENT_COPY(cp, &tmp)
        }
    }
}
#pragma dont_inline on

/* vector<QENT>::insert(pos, n, val). */
void fn_1_1C2EC(PQ *v, QENT *pos, u32 n, QENT *val)
{
    QENT *end;
    QENT *old;
    QENT *nbuf;
    QENT *p;
    QENT *q;
    PQ tmp;
    s32 after;
    u32 cap;
    u32 newCount;
    u32 k;
    u32 maxn;

    if (n == 0) {
        return;
    }
    maxn = 0x0FFFFFFF;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], (char *)lbl_1_data_151E);
        fn_800F6464();
    }
    if (v->count + n <= (u32)v->cap) {
        end = v->data + v->count;
        after = end - pos;
        if (n > (u32)after) {
            p = end;
            k = n;
            while (k > (u32)after) {
                QENT_COPY(p, val)
                p++;
                k--;
                v->count++;
            }
            for (q = pos; q < end; q++) {
                QENT_COPY(p, q)
                p++;
                v->count++;
            }
            for (p = pos, k = after; k != 0; k--) {
                QENT_COPY(p, val)
                p++;
            }
        } else {
            p = end;
            for (q = end - n; q < end; q++) {
                QENT_COPY(p, q)
                p++;
                v->count++;
            }
            if (end - (after - n) <= val && val < end) {
                val += n;
            }
            p = end;
            q = pos + (after - n);
            while (q > pos) {
                --q;
                --p;
                QENT_COPY(p, q)
            }
            for (p = pos, k = n; k != 0; k--) {
                QENT_COPY(p, val)
                p++;
            }
        }
    } else {
        old = v->data;
        newCount = v->count + n;
        tmp.cap = 0;
        tmp.count = 0;
        tmp.data = NULL;
        cap = (v->cap != 0) ? (u32)v->cap : 1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        nbuf = OpNew(cap << 4);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_14E9);
            fn_800F6464();
        }
        tmp.data = nbuf;
        tmp.cap = cap;
        p = nbuf;
        for (q = old; q < pos; q++) {
            QENT_COPY(p, q)
            p++;
            tmp.count++;
        }
        for (k = n; k != 0; k--) {
            QENT_COPY(p, val)
            p++;
            tmp.count++;
        }
        for (q = pos; q < old + v->count; q++) {
            QENT_COPY(p, q)
            p++;
            tmp.count++;
        }
        {
            s32 t0 = tmp.cap;
            void *t1 = tmp.data;
            s32 t2 = tmp.count;

            tmp.cap = v->cap;
            tmp.data = v->data;
            tmp.count = v->count;
            v->cap = t0;
            v->data = t1;
            v->count = t2;
        }
        fn_1_1C110(&tmp);
        if (tmp.data != 0) {
            OpDelete(tmp.data);
        }
    }
}

/* priority_queue::push. */
void fn_1_1CA74(PQ *q, QENT *ent)
{
    QENT **pd = &q->data;
    QENT *end = *pd + q->count;
    u8 c;
    u8 *pc;
    QENT **pd2;
    QENT *last;
    QENT **pd3;
    QENT *first;

    fn_1_1C2EC(q, end, 1, ent);
    c = q->cmp;
    pc = &c;
    pd2 = &q->data;
    last = *pd2 + q->count;
    pd3 = &q->data;
    first = *pd3;
    fn_1_1CBEC(first, last, pc);
}

/* for_each callback: virtual call at slot 3 of the functor. */
s32 fn_1_185D0(FUNCTOR *volatile f, void *volatile arg)
{
    ((void (*)(FUNCTOR *, void *))(*(void ***)f)[3])(f, arg);
    return 0;
}

/* Fire an event now: call every functor registered for its key. */
#define EV_FIRE(hub, mp) \
    { \
        EVNODE *it; \
        EVNODE *tmp; \
        EVNODE *end; \
        EVNODE *e0; \
        \
        fn_1_190F8(&tmp, &(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        end = e0; \
        if (it != end && (it->pair.set.size != 0)) { \
            FNSET *set = &it->pair.set; \
            CALLER f; \
            CALLER g; \
            CALLER ret; \
            FNNODE *i; \
            FNNODE *i0; \
            FNNODE *last; \
            \
            f.fn = (void *)fn_1_185D0; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_19204(kp); \
            } \
            ret = g; \
        } else { \
            printf(lbl_1_data_1488, (mp)->key); \
        } \
    }

/* Sends an event: delayed ones go to the queue, others fire right away. */
void fn_1_189E8(volatile s32 a, volatile s32 b, s32 *volatile c, f32 delay)
{
    EVMSG msg = { 0, 0, 0 };
    EVHUB *volatile hubt;
    EVHUB *hub;

    msg.key = a;
    msg.b = b;
    msg.c = c;
    hubt = lbl_1_bss_90;
    hub = hubt;
    if (hub != 0) {
        if (delay > lbl_1_rodata_758) {
            f32 t = hub->time + delay;
            QENT ent;
            QENT *volatile qp;

            ent.msg = msg;
            ent.time = t;
            qp = &ent;
            fn_1_1CA74(&hub->queue, qp);
        } else {
            EVMSG *mp = &msg;

            EV_FIRE(hub, mp)
        }
    }
}

/* Blink timer: counts down, then toggles the phase, broadcasts it and rearms. */
void fn_1_3E58(FSMOBJ *thisP)
{
    s32 *t = (s32 *)lbl_1_bss_18;
    s32 *p = t;
    s32 *volatile hold = p;
    s32 ev;
    s32 range;

    if (thisP->timer > 0) {
        thisP->timer--;
    } else if (thisP->timer == 0) {
        ev = thisP->phase;
        if (thisP->phase == 0) {
            thisP->phase = 1;
        } else if (thisP->phase == 1) {
            thisP->phase = 0;
        } else if ((s32)RandNext() % 2 == 0) {
            ev = 1;
            thisP->phase = 0;
        } else {
            ev = 0;
            thisP->phase = 1;
        }
        fn_1_189E8(1, 0, &ev, lbl_1_rodata_C0);
        range = lbl_1_rodata_148[thisP->kind] - lbl_1_rodata_158[thisP->kind];
        thisP->timer = lbl_1_rodata_158[thisP->kind] + RandMod(range);
    }
}

/* Blink timer init: first delay and the idle state delegate. */
void fn_1_3FC4(FSMOBJ *thisP)
{
    s32 range = lbl_1_rodata_148[thisP->kind] - lbl_1_rodata_158[thisP->kind];

    thisP->timer = lbl_1_rodata_168 + RandMod(range);
    SET_CB(thisP->cb, lbl_1_data_198);
}

/* ===== small dtors and call thunks ===== */

PADCTRL *fn_1_40F4(PADCTRL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_1D4;
        if (&thisP->base != 0) {
            thisP->base.vtbl = lbl_1_data_1F8;
            fn_1_13450(&thisP->base.ang, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_416C(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = lbl_1_data_1E8;
        if (thisP != 0) {
            *thisP = lbl_1_data_20C;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_4338(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = lbl_1_data_21C;
        if (thisP != 0) {
            *thisP = lbl_1_data_124;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_43A4(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = lbl_1_data_22C;
        if (thisP != 0) {
            *thisP = lbl_1_data_124;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_4410(BOUNDOBJ *thisP, void *arg)
{
    register BOUNDOBJ *self = thisP;
    register void *obj = self->b.obj;

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, self, 4
        bl fn_1_12E3C
        nop
    }
}

void fn_1_445C(BOUNDOBJ *thisP, void *arg)
{
    register BOUNDOBJ *self = thisP;
    register void *obj = self->b.obj;

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, self, 4
        bl fn_1_12E3C
        nop
    }
}

/* Reads an animation from the data pack and locks it. */
ANIMDATA *fn_1_44A8(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    HuSprAnimLock(anim);
    return anim;
}

/* ===== vector dtors, model list ===== */

INTVEC *fn_1_45BC(INTVEC *thisP, s16 del)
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

INTVEC *fn_1_4650(INTVEC *thisP, s16 del)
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

INTVEC *fn_1_4C3C(INTVEC *thisP, s16 del)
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

/* Position of the slot among the players that have a nonzero group (0 when its own group is 0). */
s32 fn_1_4A00(s32 slot)
{
    s32 n = 0;
    s32 i;

    if (GwPlayerConf[slot].grp == 0) {
        n = 0;
    } else {
        for (i = 0; i <= slot; i++) {
            if (GwPlayerConf[i].grp != 0) {
                n++;
            }
        }
    }
    return n;
}

void fn_1_4BBC(void *thisP, s32 *msg)
{
    switch (msg[0]) {
    case 0:
        fn_1_4C34(thisP, msg);
        break;
    case 2:
        fn_1_4C38(thisP, msg);
        break;
    }
}

void *fn_1_5078(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_30 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_21EF4(MODELREC *thisP, s16 id)
{
    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    thisP->model = id;
}

/* Kills and frees every model record in the list. */
void fn_1_50D4(PTRVEC *v)
{
    void ***p1 = &v->data;
    void **b0 = *p1;
    void **b1 = b0;
    void **it = b1;
    void ***p2 = &v->data;
    void **e0 = *p2 + v->size;
    void **e1 = e0;
    void **end = e1;

    while (it != end) {
        MODELREC *m = *it++;

        if (m != 0) {
            if (m != 0) {
                fn_1_21EF4(m, -1);
            }
            OpDelete(m);
        }
    }
    v->size = 0;
}

MODELMGR *fn_1_46DC(MODELMGR *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_240;
        fn_1_50D4(&thisP->vec);
        if (&thisP->vec != 0) {
            if (&thisP->vec != 0) {
                if (&thisP->vec != 0) {
                    void ***p = &thisP->vec.data;

                    if (*p != 0) {
                        void ***q = &thisP->vec.data;
                        void **d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        fn_1_188A8((LISTENER *)thisP, 0);
        if (thisP != 0) {
            lbl_1_bss_30 = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* ===== map<int, T> subtree erase and the object registry ===== */

void fn_1_20328(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_202FC(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* Frees a subtree (post order); the caller checks for null. */
void fn_1_1F73C(SPRMAP *m, SPRNODE *volatile n)
{
    SPRNODE *a1, *a2, *b1, *b2, *b3, *b4, *c1, *c2, *c3, *c4, *c5, *c6, *c7, *c8;

    if (n->left != 0) {
        a1 = n->left;
        if (a1->left != 0) {
            b1 = a1->left;
            if (b1->left != 0) {
                c1 = b1->left;
                if (c1->left != 0) {
                    fn_1_1F73C(m, c1->left);
                }
                if (c1->right != 0) {
                    fn_1_1F73C(m, c1->right);
                }
                fn_1_20350(fn_1_1FBA4(m), &c1->pair);
                fn_1_20328(fn_1_1FB9C(m), c1, 1);
            }
            if (b1->right != 0) {
                c2 = b1->right;
                if (c2->left != 0) {
                    fn_1_1F73C(m, c2->left);
                }
                if (c2->right != 0) {
                    fn_1_1F73C(m, c2->right);
                }
                fn_1_20350(fn_1_1FBA4(m), &c2->pair);
                fn_1_20328(fn_1_1FB9C(m), c2, 1);
            }
            fn_1_1FBA4(m);
            fn_1_1FB9C(m);
            OpDelete(b1);
        }
        if (a1->right != 0) {
            b2 = a1->right;
            if (b2->left != 0) {
                c3 = b2->left;
                if (c3->left != 0) {
                    fn_1_1F73C(m, c3->left);
                }
                if (c3->right != 0) {
                    fn_1_1F73C(m, c3->right);
                }
                fn_1_20350(fn_1_1FBA4(m), &c3->pair);
                fn_1_20328(fn_1_1FB9C(m), c3, 1);
            }
            if (b2->right != 0) {
                c4 = b2->right;
                if (c4->left != 0) {
                    fn_1_1F73C(m, c4->left);
                }
                if (c4->right != 0) {
                    fn_1_1F73C(m, c4->right);
                }
                fn_1_20350(fn_1_1FBA4(m), &c4->pair);
                fn_1_20328(fn_1_1FB9C(m), c4, 1);
            }
            fn_1_1FBA4(m);
            fn_1_1FB9C(m);
            OpDelete(b2);
        }
        fn_1_202F8(m);
        fn_1_202F4(&m->root);
        OpDelete(a1);
    }
    if (n->right != 0) {
        a2 = n->right;
        if (a2->left != 0) {
            b3 = a2->left;
            if (b3->left != 0) {
                c5 = b3->left;
                if (c5->left != 0) {
                    fn_1_1F73C(m, c5->left);
                }
                if (c5->right != 0) {
                    fn_1_1F73C(m, c5->right);
                }
                fn_1_20350(fn_1_1FBA4(m), &c5->pair);
                fn_1_20328(fn_1_1FB9C(m), c5, 1);
            }
            if (b3->right != 0) {
                c6 = b3->right;
                if (c6->left != 0) {
                    fn_1_1F73C(m, c6->left);
                }
                if (c6->right != 0) {
                    fn_1_1F73C(m, c6->right);
                }
                fn_1_20350(fn_1_1FBA4(m), &c6->pair);
                fn_1_20328(fn_1_1FB9C(m), c6, 1);
            }
            fn_1_1FBA4(m);
            fn_1_1FB9C(m);
            OpDelete(b3);
        }
        if (a2->right != 0) {
            b4 = a2->right;
            if (b4->left != 0) {
                c7 = b4->left;
                if (c7->left != 0) {
                    fn_1_1F73C(m, c7->left);
                }
                if (c7->right != 0) {
                    fn_1_1F73C(m, c7->right);
                }
                fn_1_20350(fn_1_1FBA4(m), &c7->pair);
                fn_1_20328(fn_1_1FB9C(m), c7, 1);
            }
            if (b4->right != 0) {
                c8 = b4->right;
                if (c8->left != 0) {
                    fn_1_1F73C(m, c8->left);
                }
                if (c8->right != 0) {
                    fn_1_1F73C(m, c8->right);
                }
                fn_1_20350(fn_1_1FBA4(m), &c8->pair);
                fn_1_20328(fn_1_1FB9C(m), c8, 1);
            }
            fn_1_1FBA4(m);
            fn_1_1FB9C(m);
            OpDelete(b4);
        }
        fn_1_202F8(m);
        fn_1_202F4(&m->root);
        OpDelete(a2);
    }
    OpDelete(n);
}

/* Frees a subtree (post order); the caller checks for null. */
void fn_1_1F13C(SPRMAP *m, SPRNODE *volatile n)
{
    SPRNODE *a1, *a2, *b1, *b2, *b3, *b4, *c1, *c2, *c3, *c4, *c5, *c6, *c7, *c8;

    if (n->left != 0) {
        a1 = n->left;
        if (a1->left != 0) {
            b1 = a1->left;
            if (b1->left != 0) {
                c1 = b1->left;
                if (c1->left != 0) {
                    fn_1_1F13C(m, c1->left);
                }
                if (c1->right != 0) {
                    fn_1_1F13C(m, c1->right);
                }
                fn_1_20324(fn_1_1F5A4(m), &c1->pair);
                fn_1_202FC(fn_1_1F59C(m), c1, 1);
            }
            if (b1->right != 0) {
                c2 = b1->right;
                if (c2->left != 0) {
                    fn_1_1F13C(m, c2->left);
                }
                if (c2->right != 0) {
                    fn_1_1F13C(m, c2->right);
                }
                fn_1_20324(fn_1_1F5A4(m), &c2->pair);
                fn_1_202FC(fn_1_1F59C(m), c2, 1);
            }
            fn_1_1F5A4(m);
            fn_1_1F59C(m);
            OpDelete(b1);
        }
        if (a1->right != 0) {
            b2 = a1->right;
            if (b2->left != 0) {
                c3 = b2->left;
                if (c3->left != 0) {
                    fn_1_1F13C(m, c3->left);
                }
                if (c3->right != 0) {
                    fn_1_1F13C(m, c3->right);
                }
                fn_1_20324(fn_1_1F5A4(m), &c3->pair);
                fn_1_202FC(fn_1_1F59C(m), c3, 1);
            }
            if (b2->right != 0) {
                c4 = b2->right;
                if (c4->left != 0) {
                    fn_1_1F13C(m, c4->left);
                }
                if (c4->right != 0) {
                    fn_1_1F13C(m, c4->right);
                }
                fn_1_20324(fn_1_1F5A4(m), &c4->pair);
                fn_1_202FC(fn_1_1F59C(m), c4, 1);
            }
            fn_1_1F5A4(m);
            fn_1_1F59C(m);
            OpDelete(b2);
        }
        fn_1_202F0(m);
        fn_1_202EC(&m->root);
        OpDelete(a1);
    }
    if (n->right != 0) {
        a2 = n->right;
        if (a2->left != 0) {
            b3 = a2->left;
            if (b3->left != 0) {
                c5 = b3->left;
                if (c5->left != 0) {
                    fn_1_1F13C(m, c5->left);
                }
                if (c5->right != 0) {
                    fn_1_1F13C(m, c5->right);
                }
                fn_1_20324(fn_1_1F5A4(m), &c5->pair);
                fn_1_202FC(fn_1_1F59C(m), c5, 1);
            }
            if (b3->right != 0) {
                c6 = b3->right;
                if (c6->left != 0) {
                    fn_1_1F13C(m, c6->left);
                }
                if (c6->right != 0) {
                    fn_1_1F13C(m, c6->right);
                }
                fn_1_20324(fn_1_1F5A4(m), &c6->pair);
                fn_1_202FC(fn_1_1F59C(m), c6, 1);
            }
            fn_1_1F5A4(m);
            fn_1_1F59C(m);
            OpDelete(b3);
        }
        if (a2->right != 0) {
            b4 = a2->right;
            if (b4->left != 0) {
                c7 = b4->left;
                if (c7->left != 0) {
                    fn_1_1F13C(m, c7->left);
                }
                if (c7->right != 0) {
                    fn_1_1F13C(m, c7->right);
                }
                fn_1_20324(fn_1_1F5A4(m), &c7->pair);
                fn_1_202FC(fn_1_1F59C(m), c7, 1);
            }
            if (b4->right != 0) {
                c8 = b4->right;
                if (c8->left != 0) {
                    fn_1_1F13C(m, c8->left);
                }
                if (c8->right != 0) {
                    fn_1_1F13C(m, c8->right);
                }
                fn_1_20324(fn_1_1F5A4(m), &c8->pair);
                fn_1_202FC(fn_1_1F59C(m), c8, 1);
            }
            fn_1_1F5A4(m);
            fn_1_1F59C(m);
            OpDelete(b4);
        }
        fn_1_202F0(m);
        fn_1_202EC(&m->root);
        OpDelete(a2);
    }
    OpDelete(n);
}


/* Registry dtor: destroys every registered object, then frees the three maps. */
void *fn_1_1E018(REGISTRY *thisP, s16 del)
{
    if (thisP != 0) {
        SPRNODE **pb = &thisP->types.begin;
        SPRNODE *volatile t1 = *pb;
        SPRNODE *it = t1;
        SPRNODE *volatile e1 = (SPRNODE *)&thisP->types.root;
        SPRNODE *volatile e2 = e1;
        SPRNODE *volatile e3 = e2;
        SPRNODE *volatile end = e3;

        while (it != end) {
            SPRPAIR *pp = &it->pair;
            LNODE *head = (LNODE *)pp->val;
            LNODE *h2;
            SPRPAIR *pp2;

            while (!(head->prev == head && head->prev == head->next)) {
                LNODE *volatile t2 = head->next;
                LNODE *volatile t3 = t2;
                LNODE *o = t3;

                if (o != 0) {
                    o = ((void *(*)(LNODE *, s32))((void **)o->vtbl)[2])(o, 1);
                }
            }
            pp2 = &it->pair;
            h2 = (LNODE *)pp2->val;
            if (h2 != 0) {
                fn_1_2046C(h2, 0);
                OpDelete(h2);
            }
            fn_1_19204(&it);
        }
        if (&thisP->post != 0) {
            if (&thisP->post != 0) {
                SPRNODE **volatile p = &thisP->post.root;

                if (*p != 0) {
                    SPRNODE **volatile q = &thisP->post.root;

                    fn_1_1F73C(&thisP->post, *q);
                }
            }
        }
        if (&thisP->pre != 0) {
            if (&thisP->pre != 0) {
                SPRNODE **volatile p = &thisP->pre.root;

                if (*p != 0) {
                    SPRNODE **volatile q = &thisP->pre.root;

                    fn_1_1F73C(&thisP->pre, *q);
                }
            }
        }
        if (thisP != 0) {
            if (thisP != 0) {
                SPRNODE **volatile p = &thisP->types.root;

                if (*p != 0) {
                    SPRNODE **volatile q = &thisP->types.root;

                    fn_1_1F13C(&thisP->types, *q);
                }
            }
        }
        if (thisP != 0) {
            lbl_1_bss_1C = 0;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* ===== event hub teardown, priority queue and set dtors ===== */

void fn_1_13014(void *ptr)
{
    lbl_1_bss_88 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_804, lbl_1_data_7FC, 0x26);
    fn_1_1315C(lbl_1_bss_88, ptr);
}

#pragma dont_inline off
static QENT *QEntDtor(QENT *x)
{
    return x;
}

/* Destroys every queued entry (back to front) and empties the queue. */
void fn_1_1C110(PQ *q)
{
    QENT *it;
    QENT *begin;
    QENT *dd;
    QENT **pd;

    pd = &q->data;
    begin = *pd;
    it = begin + q->count;
    while (it > begin) {
        --it;
        dd = QEntDtor(it);
    }
    q->count = 0;
}
#pragma dont_inline on

PQ *fn_1_1C084(PQ *q, s16 del)
{
    if (q != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_1C110(q);
        p2 = (void **)&q->data;
        if (*p2 != 0) {
            p3 = (void **)&q->data;
            d = *p3;
            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(q);
        }
    }
    return q;
}

/* Set of listeners inside a map pair (key at 0, set at +4). */
EVPAIR *fn_1_17FA8(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_19C30(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

FNSET *fn_1_1BD84(FNSET *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            FNNODE **r = &thisP->root;
            FNNODE **r1 = r;

            if (*r1 != 0) {
                FNNODE **q = &thisP->root;
                FNNODE **q1 = q;

                fn_1_19C30(thisP, *q1);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_1BEBC(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_1BEE4(void *alloc, void *p)
{
    fn_1_17FA8(p, -1);
}

/* Event hub owner dtor: frees the hub (queue and listener map) and clears the singleton. */
void *fn_1_18234(void *self, s16 del)
{
    if (self != 0) {
        EVHUB *tmp = lbl_1_bss_90;
        EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_90 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_1C084(&hub->queue, 0);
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

                        fn_1_192BC((EVMAP *)hub, *q1);
                    }
                }
            }
            OpDelete(hub);
        }
        if (self != 0) {
            lbl_1_bss_20 = NULL;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

/* ===== Job r1p4 ===== */


/* Derived game dtor (vtbl data_288[2]): resets the vtables, frees the holder (model list, registry, hub), timer and thread. */
GAMEOBJ *fn_1_5288(GAMEOBJ *game, s16 del)
{
    if (game != 0) {
        u8 *holder;

        game->base.vtbl = (GAMESHELLVTBL *)lbl_1_data_288;
        game->threadVtbl = &lbl_1_data_288[0x18];
        if (&game->holder != 0) {
            holder = game->holder;
            if (holder != 0) {
                fn_1_46DC((MODELMGR *)(holder + 0x34), -1);
                fn_1_1E018((REGISTRY *)(holder + 4), -1);
                fn_1_18234(holder, -1);
                OpDelete(holder);
            }
        }
        if (&game->timer != 0) {
            fn_1_2792C(game->timer, 1);
        }
        fn_1_27268((void **)&game->threadVtbl, 0);
        GameShell_dtor(&game->base, 0);
        if (del > 0) {
            OpDelete(game);
        }
    }
    return game;
}

/* ModelRec wrappers: the record is a single s16 Hu3D model id. */
void fn_1_21F3C(MODELREC *thisP, s32 attr)
{
    Hu3DModelAttrSet(thisP->model, attr);
}

void fn_1_21AD4(MODELREC *thisP, s32 dataNum)
{
    fn_1_21EF4(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    if (lbl_1_bss_A8 != 0) {
        fn_1_21F3C(thisP, 0x4000);
    }
    if (lbl_1_bss_A9[0] != 0) {
        fn_1_21F3C(thisP, 0x40000040);
        fn_1_21F3C(thisP, 0x40000001);
    }
}

MODELREC *fn_1_21A90(MODELREC *thisP, s32 dataNum)
{
    thisP->model = -1;
    fn_1_21AD4(thisP, dataNum);
    return thisP;
}

void fn_1_223F4(MODELREC *thisP, u8 dynamicF)
{
    Hu3DModelLightInfoSet(thisP->model, (u8)!dynamicF);
}

void fn_1_222D0(MODELREC *thisP, s16 layer)
{
    Hu3DModelLayerSet(thisP->model, layer);
}

void fn_1_22308(MODELREC *thisP, u16 bit)
{
    Hu3DModelCameraSet(thisP->model, bit);
}

void fn_1_47BC(s16 layer)
{
    Hu3DZClear();
}

#define IVEC_MAX 0x3FFFFFFF

#pragma dont_inline reset

static u32 IVecAllocMax(INTVEC *vec)
{
    return IVEC_MAX;
}

static u32 IVecMaxSize2(INTVEC *vec)
{
    return IVecAllocMax(vec);
}

static u32 IVecMaxSize(INTVEC *vec)
{
    return IVecMaxSize2(vec);
}

static u32 IVecCapacity(INTVEC *vec)
{
    return vec->a;
}

static s32 *IVecEnd(INTVEC *vec)
{
    s32 **p = &vec->data;

    return *p + vec->b;
}

static s32 *IVecCopyBackward(s32 *first, s32 *last, s32 *result)
{
    while (last > first) {
        last--;
        result--;
        *result = *last;
    }
    return result;
}

static void IVecFill(s32 *dst, u32 n, s32 *val)
{
    while (n != 0) {
        *dst = *val;
        dst++;
        n--;
    }
}

/* std::vector<int>::insert(pos, n, value): +0 capacity, +4 size, +8 buffer. Errors print to stderr and abort. */
void fn_1_4CC0(INTVEC *vec, s32 *pos, u32 n, s32 *val)
{
    s32 *end;
    s32 *src;
    s32 *dst;
    s32 elemsAfter;
    s32 idx;
    s32 newCount;
    s32 cap;
    s32 *old;
    s32 *buf;
    u32 max;

    if (n == 0) {
        return;
    }
    max = IVecMaxSize(vec);
    if (n > max || vec->b > max - n) {
        fprintf(&__files[2], lbl_1_data_250);
        fn_800F6464();
    }
    if (vec->b + n <= IVecCapacity(vec)) {
        end = IVecEnd(vec);
        elemsAfter = end - pos;
        if (end - (elemsAfter - n) <= val && val < end) {
            val += n;
        }
        if (elemsAfter != 0) {
            IVecCopyBackward(pos, end, end + n);
        }
        IVecFill(pos, n, val);
        vec->b += n;
        return;
    }
    idx = pos - vec->data;
    old = vec->data;
    newCount = vec->b + n;
    cap = (vec->a != 0) ? vec->a : 1;
    while (newCount > cap) {
        if (cap < (max >> 1)) {
            cap <<= 1;
        } else {
            cap = max;
        }
    }
    buf = OpNew(cap * 4);
    if (buf == 0) {
        fprintf(&__files[2], (char *)lbl_1_data_26D);
        fn_800F6464();
    }
    vec->data = buf;
    IVecFill(buf + idx, n, val);
    if (old != 0) {
        dst = vec->data;
        for (src = old; src < old + idx;) {
            *dst = *src;
            src++;
            dst++;
        }
        dst = vec->data + (idx + n);
        for (src = old + idx; src < old + vec->b;) {
            *dst = *src;
            src++;
            dst++;
        }
        OpDelete(old);
    }
    vec->b = newCount;
    vec->a = cap;
}
#pragma dont_inline on

/* Stage lighting setup: creates the background model (registered in the model manager's list),
 * the black clear colour and one directional shadow light looking at the origin from above. */
void fn_1_47DC(MODELMGR *thisP)
{
    MODELREC *m;

    m = OpNew(2);
    if (m != 0) {
        m = fn_1_21A90(m, 0x6E0000);
    }
    {
        MODELREC *model = m;
        void ***pd;
        void **at;

        fn_1_223F4(model, 0);
        fn_1_222D0(model, 4);
        fn_1_22308(model, 1);
        pd = &thisP->vec.data;
        at = *pd + thisP->vec.size;
        fn_1_4CC0((INTVEC *)&thisP->vec, (s32 *)at, 1, (s32 *)&model);
    }
    Hu3DBGColorSet(0, 0, 0);
    {
        Vec lightPos = { 0.0f, 4500.0f, 0.1f };
        Vec target = { 0.0f, 0.0f, 0.0f };
        GXColor col = { 0xFF, 0xFF, 0xFF, 0xFF };
        Vec dir;
        Vec pos;
        Vec up;

        PSVECSubtract(&target, &lightPos, &dir);
        PSVECNormalize(&dir, &dir);
        Hu3DShadowMultiCreate(40.0f, 100.0f, 8000.0f, 1);
        PSVECScale(&dir, &pos, -2000.0f);
        PSVECAdd(&pos, &target, &pos);
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        Hu3DShadowMultiPosSet(&pos, &up, &target, 1);
        Hu3DShadowMultiColSet(0, 0, 0x40, 1);
        Hu3DShadowMultiTPLvlSet(0.4f, 1);
        Hu3DShadowMultiSizeSet(0x80, 1);
        Hu3DLayerHookSet(5, fn_1_47BC);
    }
}

/* Registry map plumbing (type -> list head). The keys are s32 compared with std::less<s32>. */


/* Allocates a node under `parent`, links it and rebalances (same code as fn_1_1DC50 with the other strings). */
SPRNODE *fn_1_1FD3C(SPRMAP *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair)
{
    SPRNODE *n;
    SPRNODE *n2;
    SPRNODE *n3;
    s32 maxn = -1;

    if ((u32)m->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], (char *)lbl_1_data_15DF);
        fn_800F6464();
    }
    n = OpNew(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_15C5);
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        SPRPAIR *volatile dst = &n3->pair;

        if (dst != 0) {
            SPRPAIR *d2 = dst;

            d2->key = pair->key;
            d2->val = pair->val;
        }
    }
    n3->right = NULL;
    n3->left = NULL;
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

        fn_1_125B8((FNNODE *)n3, (FNNODE *)*rp);
    }
    if (upd != 0) {
        SPRNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma dont_inline off
SPRNODE *fn_1_1ECB8(SPRNODE **out, SPRMAP *m, s32 *key)
{
    SPRNODE **cr = SprRoot(m);
    SPRNODE *cur = *cr;
    SPRNODE *best = (SPRNODE *)SprRoot(m);

    while (cur != 0) {
        if (SprLess(&m->cmp, cur->pair.key, *key) != 0) {
            cur = cur->right;
        } else {
            best = cur;
            cur = cur->left;
        }
    }
    if (best == (SPRNODE *)&m->root || SprLess(&m->cmp, *key, best->pair.key) != 0) {
        *out = (SPRNODE *)&m->root;
    } else {
        *out = best;
    }
    return *out;
}

/* Unique insert: returns the existing node (ok = 0) or a new one (ok = 1). */
SPRINS *fn_1_1F5A8(SPRINS *out, SPRMAP *m, SPRPAIR *pair)
{
    SPRNODE *pred = NULL;
    SPRNODE *parent = (SPRNODE *)SprRoot(m);
    SPRNODE **cr = SprRoot(m);
    SPRNODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;

    while (cur != 0) {
        parent = cur;
        if (EvLessR(&m->cmp, &pair->key, &cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || EvLessR(&m->cmp, &pred->pair.key, &pair->key) != 0) {
        SPRNODE *nn = fn_1_1FD3C(m, parent, left, upd, pair);

        out->it = nn;
        out->ok = lbl_1_data_15A6;
        return out;
    }
    out->it = pred;
    out->ok = lbl_1_data_15A7[0];
    return out;
}
#pragma dont_inline on

/* Insert n after pos in a circular list. */
void fn_1_20524(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}

/* Add an object to the list of its type; creates the list (and map entry) the first time. */
#pragma dont_inline on
void fn_1_1E244(REGISTRY *reg, OBJBASE *obj)
{
    s32 key = obj->type;
    SPRNODE *found;
    SPRNODE *it;
    SPRNODE *end;

    fn_1_1ECB8(&found, &reg->types, &key);
    it = found;
    end = (SPRNODE *)&reg->types.root;
    if (it == end) {
        LNODE *head = OpNew(8);
        SPRPAIR pair;
        SPRINS ins;

        if (head != 0) {
            LNODE *h2 = head;

            fn_1_20460((s32 *)h2);
            head = h2;
        }
        pair.key = obj->type;
        pair.val = head;
        fn_1_1F5A8(&ins, &reg->types, &pair);
        it = ins.it;
    }
    fn_1_20524(&obj->node, (LNODE *)it->pair.val);
}

/* Base object ctor: list node, vtable (data_1588), type; registers itself under its type. */
OBJBASE *fn_1_1DDC0(OBJBASE *obj, s32 type)
{
    OBJBASE *thisP = obj;
    OBJBASE *base = thisP;
    REGISTRY *tmp;
    REGISTRY *reg;

    fn_1_20460((s32 *)base);
    thisP->node.vtbl = lbl_1_data_1588;
    thisP->type = type;
    tmp = lbl_1_bss_1C;
    reg = tmp;
    fn_1_1E244(reg, thisP);
    return thisP;
}

/* ModelRec position / rotation setters taking a Vec. */
void fn_1_2205C(MODELREC *thisP, Vec *v)
{
    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}

void fn_1_220EC(MODELREC *thisP, Vec *v)
{
    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}

/* genrand_res53: two tempered words (>> 5 and >> 6) as a double in [0, 1). */
#pragma dont_inline off
f64 fn_1_25054(MT *r)
{
    u32 a = MtNext(r) >> 5;
    u32 b = MtNext(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}

/* genrand_real with 24 bits: tempered word >> 9 scaled to [0, 1). */
f32 fn_1_253CC(MT *r)
{
    u32 v = MtNext(r) >> 9;

    return v * 1.1920929e-7f;
}
#pragma dont_inline on

f32 fn_1_26600(void)
{
    return fn_1_253CC(&Rng);
}

f32 fn_1_26628(f32 scale)
{
    return scale * fn_1_25054(&Rng);
}

/* Scenery model object (0x40): model record, registered base object (type 6), pose, phase angle in degrees,
 * vtable and a state delegate. D358 and D738 differ only in the pose formula. */
typedef struct Scenery_s {
    /* 0x00 */ MODELREC rec;
    /* 0x04 */ OBJBASE obj;
    /* 0x14 */ Vec pos;
    /* 0x20 */ Vec rot;
    /* 0x2C */ f32 phase;
    /* 0x30 */ void *vtbl;
    /* 0x34 */ PTMF cb;
} SCENERY;

/* Scenery on the right: bobs up and down on a sine of a random phase. */
SCENERY *fn_1_D358(SCENERY *thisP, s32 dataNum)
{
    PTMF cb;

    fn_1_21A90(&thisP->rec, dataNum);
    fn_1_1DDC0(&thisP->obj, 6);
    thisP->vtbl = lbl_1_data_6C8;
    thisP->obj.node.vtbl = &lbl_1_data_6C8[8];
    thisP->phase = fn_1_26628(360.0f);
    thisP->pos.x = 0.0f;
    thisP->pos.y = 0.0f;
    thisP->pos.z = 0.0f;
    thisP->rot.x = 0.0f;
    thisP->rot.y = 0.0f;
    thisP->rot.z = 0.0f;
    thisP->pos.x = 500.0f;
    thisP->pos.y = 100.0 * (5.0 * sin(3.141592653589793 * thisP->phase / 180.0));
    thisP->pos.z = -1600.0f;
    thisP->rot.y = 90.0f;
    fn_1_222D0(&thisP->rec, 4);
    fn_1_2205C(&thisP->rec, &thisP->pos);
    fn_1_220EC(&thisP->rec, &thisP->rot);
    fn_1_21F3C(&thisP->rec, 0x40000001);
    cb = *(PTMF *)lbl_1_data_690;
    thisP->cb = cb;
    return thisP;
}

/* Scenery that circles: sine on x, cosine on z. */
SCENERY *fn_1_D738(SCENERY *thisP, s32 dataNum)
{
    PTMF cb;

    fn_1_21A90(&thisP->rec, dataNum);
    fn_1_1DDC0(&thisP->obj, 6);
    thisP->vtbl = lbl_1_data_6A8;
    thisP->obj.node.vtbl = &lbl_1_data_6A8[8];
    thisP->phase = fn_1_26628(360.0f);
    thisP->pos.x = 0.0f;
    thisP->pos.y = 0.0f;
    thisP->pos.z = 0.0f;
    thisP->rot.x = 0.0f;
    thisP->rot.y = 0.0f;
    thisP->rot.z = 0.0f;
    thisP->pos.x = 100.0 * (5.0 * sin(3.141592653589793 * thisP->phase / 180.0));
    thisP->pos.y = 800.0f;
    thisP->pos.z = 100.0 * cos(3.141592653589793 * thisP->phase / 180.0) - 2000.0;
    thisP->rot.y = 90.0f + thisP->phase;
    fn_1_222D0(&thisP->rec, 4);
    fn_1_2205C(&thisP->rec, &thisP->pos);
    fn_1_220EC(&thisP->rec, &thisP->rot);
    fn_1_21F3C(&thisP->rec, 0x40000001);
    cb = *(PTMF *)lbl_1_data_69C;
    thisP->cb = cb;
    return thisP;
}

/* Creates the two scenery objects (both register themselves; the pointers are not kept). */
void fn_1_4B38(MODELMGR *mgr)
{
    SCENERY *a = OpNew(sizeof(SCENERY));
    SCENERY *b;

    if (a != 0) {
        a = fn_1_D358(a, 0x6E0005);
    }
    b = OpNew(sizeof(SCENERY));
    if (b != 0) {
        b = fn_1_D738(b, 0x6E0005);
    }
}

/* Delegate registration (same as fn_1_41D8 with the vtable of the owning class). */
void fn_1_4288(LISTENER *thisP, BOUND *b, s32 key)
{
    BOUNDOBJ *o = OpNew(0x14);

    if (o != 0) {
        BOUNDOBJ *self = o;
        BOUNDOBJ *res;

        *(void **)self = lbl_1_data_124;
        *(void **)self = lbl_1_data_21C;
        self->b.f = b->f;
        self->b.obj = b->obj;
        res = self;
        o = res;
    }
    fn_1_1D2C4(thisP, o, key);
}

void fn_1_B764(LISTENER *thisP, BOUND *b, s32 key)
{
    BOUNDOBJ *o = OpNew(0x14);

    if (o != 0) {
        BOUNDOBJ *self = o;
        BOUNDOBJ *res;

        *(void **)self = lbl_1_data_124;
        *(void **)self = lbl_1_data_5A4;
        self->b.f = b->f;
        self->b.obj = b->obj;
        res = self;
        o = res;
    }
    fn_1_1D2C4(thisP, o, key);
}

void fn_1_D170(LISTENER *thisP, BOUND *b, s32 key)
{
    BOUNDOBJ *o = OpNew(0x14);

    if (o != 0) {
        BOUNDOBJ *self = o;
        BOUNDOBJ *res;

        *(void **)self = lbl_1_data_124;
        *(void **)self = lbl_1_data_680;
        self->b.f = b->f;
        self->b.obj = b->obj;
        res = self;
        o = res;
    }
    fn_1_1D2C4(thisP, o, key);
}

/* ===== Sort of s32 arrays (introsort-like quicksort, selection sort below 21) ===== */

/* Comparator functor: compares against the pivot the pointer refers to. */
typedef struct SortCmp_s {
    /* 0x0 */ u8 pad;
    /* 0x4 */ s32 *piv;
} SORTCMP;

void fn_1_DF8C(s32 *first, s32 *last);
void fn_1_E1F0(s32 *a, s32 *b, s32 *c);
s32 *fn_1_E2E0(s32 *first, s32 *last, SORTCMP *cmp);
s32 *fn_1_E60C(s32 *first, s32 *last, SORTCMP *cmp);
void fn_1_E9F4(s32 *first, s32 *last);

#define SORT_SWAP(a, b)     \
    {                       \
        s32 swapTmp = *(a); \
        *(a) = *(b);        \
        *(b) = swapTmp;     \
    }

/* Quicksort (n <= 20: selection sort); the pivot offset cycles through bss_78. */
void fn_1_DF8C(s32 *first, s32 *last)
{
    s32 n;
    s32 *piv;
    s32 *i;
    s32 *j;
    s32 *k;
    SORTCMP cmp;
    SORTCMP cmp2;
    SORTCMP tmp;
    u8 lt1;
    u8 lt2;

    for (;;) {
        n = last - first;
        if (n <= 1) {
            break;
        }
        if (n <= 20) {
            fn_1_E9F4(first, last);
            break;
        }
        if (lbl_1_bss_7C == 0) {
            lbl_1_bss_78 = -4;
            lbl_1_bss_7C = 1;
        }
        i = first + (n / 4 + lbl_1_bss_78 % 5);
        if ((lbl_1_bss_78 = lbl_1_bss_78 + 1) >= 5) {
            lbl_1_bss_78 = -4;
        }
        j = first + (n * 3 / 4 + lbl_1_bss_78 % 5);
        if ((lbl_1_bss_78 = lbl_1_bss_78 + 1) >= 5) {
            lbl_1_bss_78 = -4;
        }
        piv = last - 1;
        fn_1_E1F0(i, j, piv);
        cmp.pad = lt1;
        cmp.piv = piv;
        k = fn_1_E2E0(first, piv, &cmp);
        if (k == first) {
            SORT_SWAP(k, first);
            k++;
            tmp.pad = lt2;
            tmp.piv = first;
            cmp2 = tmp;
            k = fn_1_E60C(k, last, &cmp2);
            first = k;
        } else if (k - first < last - k) {
            fn_1_DF8C(first, k);
            first = k;
        } else {
            fn_1_DF8C(k, last);
            last = k;
        }
    }
}

/* Median of three: orders a, b, c around the pivot c. */
void fn_1_E1F0(s32 *a, s32 *b, s32 *c)
{
    s32 ac;
    s32 cb;

    ac = !(*c < *a);
    cb = !(*b < *c);
    if ((u8)ac == 0 || (u8)cb == 0) {
        if ((u8)ac == 0 && (u8)cb == 0) {
            SORT_SWAP(a, b);
        } else {
            if (*b < *a) {
                SORT_SWAP(a, b);
            }
            if ((u8)ac) {
                SORT_SWAP(b, c);
            } else {
                SORT_SWAP(a, c);
            }
        }
    }
}

#pragma dont_inline off
static u8 SORT_Lt0(s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 SORT_Lt1(SORTCMP *c, s32 *a)
{
    return SORT_Lt0(a, c->piv);
}

static u8 SORT_Gt0(s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 SORT_Gt1(SORTCMP *c, s32 *a)
{
    return SORT_Gt0(c->piv, a);
}

/* Partition with the predicate x < *piv. */
s32 *fn_1_E2E0(s32 *first, s32 *last, SORTCMP *cmp)
{
    u8 a;
    u8 b;
    s32 *i;
    s32 *j;

    if (first == last) {
        return first;
    }
    a = SORT_Lt1(cmp, first);
    last--;
    b = !SORT_Lt1(cmp, last);
    if (a && b) {
        j = last;
        first++;
        i = first;
        for (;;) {
            while (SORT_Lt1(cmp, i)) {
                i++;
            }
            do {
                j--;
            } while (!(SORT_Lt1(cmp, j)));
            if (i < j) {
                SORT_SWAP(i, j);
                i++;
            } else {
                return i;
            }
        }
    } else if (b) {
        if (first == last) {
            return first;
        }
        do {
            last--;
            if (first == last) {
                break;
            }
        } while (!(SORT_Lt1(cmp, last)));
        if (first == last) {
            return first;
        }
    } else if (a) {
        last++;
        first++;
        while (first != last && SORT_Lt1(cmp, first)) {
            first++;
        }
        if (first == last) {
            return first;
        }
        last--;
    }
    SORT_SWAP(first, last);
    j = last;
    first++;
    i = first;
    for (;;) {
        while (SORT_Lt1(cmp, i)) {
            i++;
        }
        do {
            j--;
        } while (!(SORT_Lt1(cmp, j)));
        if (i < j) {
            SORT_SWAP(i, j);
            i++;
        } else {
            return i;
        }
    }
}

/* Same partition with the predicate !(*piv < x). */
s32 *fn_1_E60C(s32 *first, s32 *last, SORTCMP *cmp)
{
    u8 a;
    u8 b;
    s32 *i;
    s32 *j;

    if (first == last) {
        return first;
    }
    a = !SORT_Gt1(cmp, first);
    last--;
    b = !!SORT_Gt1(cmp, last);
    if (a && b) {
        j = last;
        first++;
        i = first;
        for (;;) {
            while (!(SORT_Gt1(cmp, i))) {
                i++;
            }
            do {
                j--;
            } while ((SORT_Gt1(cmp, j)));
            if (i < j) {
                SORT_SWAP(i, j);
                i++;
            } else {
                return i;
            }
        }
    } else if (b) {
        if (first == last) {
            return first;
        }
        do {
            last--;
            if (first == last) {
                break;
            }
        } while ((SORT_Gt1(cmp, last)));
        if (first == last) {
            return first;
        }
    } else if (a) {
        last++;
        first++;
        while (first != last && !(SORT_Gt1(cmp, first))) {
            first++;
        }
        if (first == last) {
            return first;
        }
        last--;
    }
    SORT_SWAP(first, last);
    j = last;
    first++;
    i = first;
    for (;;) {
        while (!(SORT_Gt1(cmp, i))) {
            i++;
        }
        do {
            j--;
        } while ((SORT_Gt1(cmp, j)));
        if (i < j) {
            SORT_SWAP(i, j);
            i++;
        } else {
            return i;
        }
    }
}

#pragma dont_inline on

/* Selection sort. */
void fn_1_E9F4(s32 *first, s32 *last)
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
                SORT_SWAP(m3, first);
            }
            first++;
        }
    }
}

/* Sorts the 4 player slots by group (group in the high half) and returns the slot numbers in order. */
void fn_1_DD18(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_DF8C(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

/* ===== Character model wrapper ===== */


/* Char object: GwPlayerConf slot at +0, then the char model wrapper. */
typedef struct CharObj_s {
    /* 0x0 */ s32 slot;
    /* 0x4 */ CHARMOD ch;
} CHAROBJ;

/* Maps a slot kind (0..4) to its CharModel flag bit. */
#pragma dont_inline off
static s32 CharKindFlag(s32 n)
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

/* CharModel record ctor: creates the model and applies the shared attribute flags. */
MODELREC *fn_1_21C7C(MODELREC *thisP, s32 charNo, s32 kind)
{
    s16 id = CharModelCreate(charNo, CharKindFlag(kind));

    thisP->model = id;
    if (lbl_1_bss_A8 != 0) {
        fn_1_21F3C(thisP, 0x4000);
    }
    if (lbl_1_bss_A9[0] != 0) {
        fn_1_21F3C(thisP, 0x40000040);
        fn_1_21F3C(thisP, 0x40000001);
    }
    return thisP;
}
#pragma dont_inline on

/* Char motion wrapper ctor: base model ctor, then an empty motion cache. */
CHARMOD *fn_1_1684C(CHARMOD *c, s32 id, s32 arg)
{
    fn_1_21C7C(&c->rec, id, arg);
    c->id = id;
    {
        MOTVEC *m1 = &c->motions;
        MOTVEC *m2 = m1;

        m2->cap = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    CharMotionDataClose((s16)c->id);
    return c;
}

void *fn_1_2559C(void *p, s32 slot, s32 arg)
{
    fn_1_2565C(&((CHAROBJ *)p)->slot, slot);
    fn_1_1684C(&((CHAROBJ *)p)->ch, GwPlayerConf[slot].charNo, arg);
    return p;
}

/* Destroys every cached motion entry (back to front) and empties the vector. */
#pragma dont_inline off
static MOTENT *MotEntDtor(MOTENT *x)
{
    return x;
}

void fn_1_179A8(MOTVEC *v)
{
    MOTENT *it;
    MOTENT *dd;
    MOTENT *begin;
    MOTENT **pd;

    pd = (MOTENT **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        --it;
        dd = MotEntDtor(it);
    }
    v->count = 0;
}
#pragma dont_inline on

/* Creates the motions for a list of keys and caches them (key, motion id) in the wrapper. */
void fn_1_16BD0(void *model, u32 *keys, s32 n)
{
#define c ((CHARMOD *)model)
    u32 *end = keys + n;
    u32 *p;

    for (p = keys; p != end; p++) {
        void **pd;
        u32 key = *p;
        s16 mot;
        u32 k2;
        s16 m2;
        MOTENT *pos;
        MOTENT ent;

        mot = CharMotionCreate((s16)c->id, key);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (MOTENT *)*pd + c->motions.count;
        fn_1_172E4(&c->motions, pos, 1, &ent);
        CharMotionDataClose((s16)c->id);
    }
#undef c
}


#define BIND_ON(lisp, tbl, key) \
    { \
        PTMF a = *(PTMF *)(tbl); \
        PTMF b = a; \
        PTMF c = b; \
        PTMF *pc = &c; \
        BOUND bd; \
        BOUND *p1; \
        BOUND *p2; \
        BOUND *p3; \
        bd.f = c; \
        p1 = &bd; \
        bd.obj = thisP; \
        p2 = &bd; \
        p3 = &bd; \
        fn_1_B764(lisp, p3, key); \
    }

#pragma dont_inline off
static MODELREC *StageModel(MODELREC **p)
{
    return *p;
}
#pragma dont_inline on

/* Replaces the owned model record (deleting the old one). */
#define RESET_MODEL(field, m) \
    if ((field) != (m)) { \
        MODELREC *old = (field); \
        if (old != 0) { \
            if (old != 0) { \
                fn_1_21EF4(old, -1); \
            } \
            OpDelete(old); \
        } \
        (field) = (m); \
    }

STAGEOBJ *fn_1_A7EC(STAGEOBJ *thisP)
{
    s32 i;
    MODELREC *m1;
    MODELREC *m2;
    MODELREC *r1;
    MODELREC *r2;

    lbl_1_bss_28[0] = (s32)thisP;
    fn_1_1DDC0(&thisP->obj, 1);
    thisP->obj.node.vtbl = lbl_1_data_594;
    thisP->floor = NULL;
    thisP->wall = NULL;
    fn_1_1D0F0(&thisP->lisA, 0);
    fn_1_1D0F0(&thisP->lisB, 1);
    BIND_ON(&thisP->lisA, lbl_1_data_510, 0)
    BIND_ON(&thisP->lisA, lbl_1_data_51C, 1)
    BIND_ON(&thisP->lisA, lbl_1_data_528, 2)
    BIND_ON(&thisP->lisB, lbl_1_data_534, 0)
    m1 = OpNew(2);
    if (m1 != 0) {
        m1 = fn_1_21A90(m1, 0x6E0001);
    }
    r1 = m1;
    RESET_MODEL(thisP->floor, r1)
    m2 = OpNew(2);
    if (m2 != 0) {
        m2 = fn_1_21A90(m2, 0x6E0002);
    }
    r2 = m2;
    RESET_MODEL(thisP->wall, r2)
    thisP->pos.x = 0.0f;
    thisP->pos.y = -600.0f;
    thisP->pos.z = 0.0f;
    thisP->dir.x = 0.0f;
    thisP->dir.y = 1.0f;
    thisP->dir.z = 0.0f;
    PSVECNormalize(&thisP->dir, &thisP->dir);
    thisP->f28 = 5.0f;
    fn_1_2205C(StageModel(&thisP->floor), &thisP->pos);
    fn_1_222D0(StageModel(&thisP->floor), 2);
    fn_1_2205C(StageModel(&thisP->wall), &thisP->pos);
    fn_1_21F3C(StageModel(&thisP->wall), 1);
    {
        s16 mdl[1] = { 0 };
        s16 id1;
        s16 id2;

        id1 = StageModel(&thisP->wall)->model;
        id2 = id1;
        mdl[0] = id2;
        MgActorColMapInit(mdl, 1, 0x28);
    }
    for (i = 0; i < 1; i++) {
        MgActorColMapMaskSet(i, 1 << i);
    }
    thisP->n2C = -1;
    thisP->n30 = -1;
    return thisP;
}

/* ===== Job r1p5 ===== */

/* Model record plus a cache of created joint motions (key -> motion id). */
typedef struct Model2_s {
    /* 0x0 */ MODELREC m;
    /* 0x4 */ MOTVEC motions;
} MODEL2;

/* Base ctor of the small state objects: vtbl data_20C, then the derived data_1E8 (25BC). */
FUNCTOR1C *fn_1_25BC(FUNCTOR1C *thisP, s32 val)
{
    thisP->vtbl = lbl_1_data_20C;
    thisP->val = val;
    thisP->vtbl = lbl_1_data_1E8;
    return thisP;
}

/* FSMOBJ ctor: base part, listener with two delegates, initial state delegate. */
FSMOBJ *fn_1_3BBC(FSMOBJ *thisP, s32 val, s32 kind)
{
    thisP->vtbl = lbl_1_data_20C;
    thisP->val = val;
    thisP->vtbl = lbl_1_data_1B0;
    thisP->kind = kind;
    thisP->timer = 0;
    thisP->phase = -1;
    fn_1_1D0F0(&thisP->lis, 0);
    BIND_F(fn_1_4288, lbl_1_data_174, 1)
    BIND_F(fn_1_4288, lbl_1_data_180, 2)
    SET_CB(thisP->cb, lbl_1_data_18C);
    return thisP;
}

/* Char id of a GwPlayerConf slot. */
s16 fn_1_256CC(INSLOT *p)
{
    return GwPlayerConf[p->slot].charNo;
}

void fn_1_2217C(MODELREC *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->model, 0.0f, y, 0.0f);
}

MODEL2 *fn_1_235A0(MODEL2 *thisP, s32 dataNum)
{
    fn_1_21A90(&thisP->m, dataNum);
    {
        MOTVEC *m1 = &thisP->motions;
        MOTVEC *m2 = m1;

        m2->cap = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return thisP;
}

#pragma dont_inline off
static MOTENT *MotEntDtor2(MOTENT *x)
{
    return x;
}

void fn_1_24540(MOTVEC *v)
{
    MOTENT *it;
    MOTENT *dd;
    MOTENT *begin;
    MOTENT **pd;

    pd = (MOTENT **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        --it;
        dd = MotEntDtor2(it);
    }
    v->count = 0;
}
#pragma dont_inline on

MOTVEC *fn_1_244B4(MOTVEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_24540(v);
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

MODEL2 *fn_1_23730(MODEL2 *m, s16 del)
{
    if (m != 0) {
        if (&m->motions != 0) {
            if (&m->motions != 0) {
                fn_1_244B4(&m->motions, 0);
            }
        }
        if (m != 0) {
            if (m != 0) {
                fn_1_21EF4(&m->m, -1);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* bind2nd(compare, key) as copied around by find_if. */
typedef struct MotBind_s {
    /* 0x0 */ u8 (*fn)(MOTENT *, u32);
    /* 0x4 */ u32 arg;
} MOTBIND;

/* Finds the cached motion of a key, creating (and caching) it when missing. */
s16 fn_1_170D8(CHARMOD *c, u32 key)
{
    MOTBIND b2;
    MOTBIND b1;
    MOTENT ent;
    u8 (*volatile fnslot)(MOTENT *, u32);
    u32 volatile kslot;
    MOTENT *volatile first0;
    MOTENT *volatile last0;
    MOTENT *volatile pos0;
    s16 volatile motslot;
    MOTENT *first;
    MOTENT *last;
    MOTENT *it;
    MOTENT *found;
    MOTENT *found2;
    MOTENT **pd1;
    MOTENT **pd2;
    MOTENT **pd3;
    MOTENT **pd4;
    u32 k1;
    u32 k2;
    s16 mot;

    pd1 = (MOTENT **)&c->motions.data;
    first0 = *pd1;
    first = first0;
    pd2 = (MOTENT **)&c->motions.data;
    last0 = *pd2 + c->motions.count;
    last = last0;
    fnslot = (u8 (*)(MOTENT *, u32))fn_1_170C4;
    k1 = key;
    b1.fn = fnslot;
    b1.arg = k1;
    b2 = b1;
    for (it = first; it != last && b2.fn(it, b2.arg) == 0; it++) {
    }
    found = it;
    found2 = found;
    if (found2 == last) {
        printf(lbl_1_data_1424, ((char **)lbl_1_data_1114)[(u16)key]);
        k2 = key;
        mot = CharMotionCreate((s16)c->id, k2);
        motslot = (s16)mot;
        kslot = k2;
        ent.key = kslot;
        ent.mot = (s16)motslot;
        pd3 = (MOTENT **)&c->motions.data;
        pos0 = *pd3 + c->motions.count;
        fn_1_172E4(&c->motions, pos0, 1, &ent);
        CharMotionDataClose((s16)c->id);
        pd4 = (MOTENT **)&c->motions.data;
        return (*pd4 + (c->motions.count - 1))->mot;
    }
    return found2->mot;
}

/* Switches a char model to the motion of a key (shifted in) unless it is already playing/shifting to it. */
void fn_1_16D58(CHARMOD *c, u32 anim, f32 a, f32 b, s32 flags)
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
        s16 mdl = (s16)(s32)c->rec.model;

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
    mot = fn_1_170D8(c, anim);
    if (mot != target) {
        CharModelAttrSet((s16)c->id, 0x40000002);
        CharMotionShiftSet((s16)c->id, (s16)mot, b, a, flags);
    }
}

/* Object with a char model at +0x14 and the key of the motion it is on at +0x38. */
typedef struct CharAct_s {
    /* 0x00 */ u8 pad0[0x14];
    /* 0x14 */ CHARMOD ch;
    /* 0x28 */ u8 pad28[0x10];
    /* 0x38 */ u32 mot;
} CHARACT;

extern f32 lbl_1_rodata_398;

void fn_1_C2D4(CHARACT *thisP, u32 mot, u8 loop, f32 time)
{
    if (thisP->mot != mot) {
        s32 flags;

        if (loop != 0) {
            flags = 0x40000001;
        } else {
            flags = 0;
        }
        fn_1_16D58(&thisP->ch, mot, time, lbl_1_rodata_398, flags);
        thisP->mot = mot;
    }
}

void fn_1_21B0(LISTENER *thisP, BOUND *b, s32 key)
{
    BOUNDOBJ *o = OpNew(0x14);

    if (o != 0) {
        BOUNDOBJ *self = o;
        BOUNDOBJ *res;

        *(void **)self = lbl_1_data_124;
        *(void **)self = lbl_1_data_114;
        self->b.f = b->f;
        self->b.obj = b->obj;
        res = self;
        o = res;
    }
    fn_1_1D2C4(thisP, o, key);
}

void fn_1_933C(LISTENER *thisP, BOUND *b, s32 key)
{
    BOUNDOBJ *o = OpNew(0x14);

    if (o != 0) {
        BOUNDOBJ *self = o;
        BOUNDOBJ *res;

        *(void **)self = lbl_1_data_124;
        *(void **)self = lbl_1_data_410;
        self->b.f = b->f;
        self->b.obj = b->obj;
        res = self;
        o = res;
    }
    fn_1_1D2C4(thisP, o, key);
}

void fn_1_9DAC(LISTENER *thisP, BOUND *b, s32 key)
{
    BOUNDOBJ *o = OpNew(0x14);

    if (o != 0) {
        BOUNDOBJ *self = o;
        BOUNDOBJ *res;

        *(void **)self = lbl_1_data_124;
        *(void **)self = lbl_1_data_474;
        self->b.f = b->f;
        self->b.obj = b->obj;
        res = self;
        o = res;
    }
    fn_1_1D2C4(thisP, o, key);
}

void fn_1_A6F0(LISTENER *thisP, BOUND *b, s32 key)
{
    BOUNDOBJ *o = OpNew(0x14);

    if (o != 0) {
        BOUNDOBJ *self = o;
        BOUNDOBJ *res;

        *(void **)self = lbl_1_data_124;
        *(void **)self = lbl_1_data_500;
        self->b.f = b->f;
        self->b.obj = b->obj;
        res = self;
        o = res;
    }
    fn_1_1D2C4(thisP, o, key);
}

#pragma dont_inline off
static void AddMotInl(PLAYEROBJ *thisP, u32 dataNum)
{
    s16 mot = CharMotionCreate(thisP->model, dataNum);
    s16 **pd = &thisP->motions.data;
    s16 *end = *pd + thisP->motions.size;

    fn_1_1D18(&thisP->motions, end, 1, &mot);
}

/* Player brain motion setup: creates the five motions it switches between. */
void fn_1_ACC(PLAYEROBJ *thisP)
{
    thisP->motions.size = 0;
    AddMotInl(thisP, 0xB00000);
    AddMotInl(thisP, 0xB00001);
    AddMotInl(thisP, 0xB0001B);
    AddMotInl(thisP, 0xB0001F);
    AddMotInl(thisP, 0xAA0031);
    CharMotionDataClose(thisP->model);
}
#pragma dont_inline on

/* Player record: a flag byte at +0x44 and a counter at +0x48 (set when the player's message arrives). */
typedef struct PlayRec_s {
    /* 0x00 */ u8 pad0[0x44];
    /* 0x44 */ u8 flag;
    /* 0x45 */ u8 pad45[3];
    /* 0x48 */ s32 cnt;
} PLAYREC;

/* Game-wide player manager (bss_18, type 8): a snapshot of the three type-3 players (state, position, flags) and
 * of the type-2 player, plus a vector of pointers to each. */
typedef struct PlayMgr_s {
    /* 0x00 */ OBJBASE obj;
    /* 0x10 */ s32 state[3];
    /* 0x1C */ Vec pos[3];
    /* 0x40 */ u8 f34[3];
    /* 0x43 */ u8 f35[3];
    /* 0x46 */ u8 f46;
    /* 0x47 */ u8 pad47;
    /* 0x48 */ s32 f48;
    /* 0x4C */ s32 f4C;
    /* 0x50 */ s32 f50;
    /* 0x54 */ PTRVEC list;
    /* 0x60 */ PTRVEC list2;
} PLAYMGR;

/* Bounds-checked element address of a pointer vector. */
void **fn_1_6450(PTRVEC *thisP, u32 idx)
{
    if (idx >= thisP->size) {
        fprintf(&__files[2], (char *)lbl_1_data_2C8);
        fn_800F6464();
    }
    {
        void ***dp = &thisP->data;

        return *dp + idx;
    }
}

/* Record of player n (1-based); NULL when n is above 3. */
PLAYREC *fn_1_63EC(PLAYMGR *thisP, s32 n)
{
    s32 idx = n - 1;

    if (idx >= 3) {
        return NULL;
    } else {
        void **pp = fn_1_6450(&thisP->list, idx);

        return (PLAYREC *)*pp;
    }
}

void fn_1_994(PLAYREC *rec)
{
    rec->flag = 1;
    rec->cnt++;
}

/* Message handler: marks player msg->b as done. Returns 1 when handled. */
s32 fn_1_90C(void *thisP, EVMSG *msg)
{
    PLAYMGR *m1;
    PLAYMGR *m2;
    PLAYMGR *m3;
    PLAYREC *rec;
    s32 n;

    if ((s32)msg->c != 0) {
        return 0;
    }
    n = msg->b;
    if (n == 0) {
        return 0;
    }
    m1 = lbl_1_bss_18;
    m2 = m1;
    m3 = m2;
    rec = fn_1_63EC(m3, n);
    fn_1_994(rec);
    return 1;
}

/* LOOK followed by three camera flag bits. */
typedef struct LookEx_s {
    /* 0x00 */ LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} LOOKEX;

/* Resets a LOOK to the default view: up +Y, camera 5000 units back on +Z, looking at the origin. */
void fn_1_14414(LOOK *thisP)
{
    thisP->up.x = 0.0f;
    thisP->up.y = 1.0f;
    thisP->up.z = 0.0f;
    thisP->pos.x = 0.0f;
    thisP->pos.y = 0.0f;
    thisP->pos.z = 5000.0f;
    thisP->target.x = 0.0f;
    thisP->target.y = 0.0f;
    thisP->target.z = 0.0f;
}

LOOKEX *fn_1_17A0C(LOOKEX *thisP)
{
    thisP->f0 = 0;
    thisP->f1 = 0;
    thisP->f2 = 1;
    fn_1_14414(&thisP->look);
    return thisP;
}

/* Type-3 player object (C8 class): the COM or pad controller, a listener with five delegates, and the
 * MgPlayer for this slot. Slot idx 1..3 is stored in `state`, `order` is the player number. */
PLAYEROBJ *fn_1_C8(PLAYEROBJ *thisP, s32 idx, s32 order)
{
    MGACTOR_PARAM param;
    CTRLIN *ctrl;
    s32 i;

    fn_1_1DDC0((OBJBASE *)&thisP->node, 3);
    thisP->node.vtbl = lbl_1_data_AC;
    thisP->f34 = 1;
    thisP->f35 = 0;
    thisP->playerNo = order;
    thisP->state = idx;
    ((u8 *)thisP)[0x44] = 0;
    *(s32 *)((u8 *)thisP + 0x48) = 0;
    thisP->motCur = -1;
    thisP->cnt50 = 30;
    thisP->fallVel = (33.333332f);
    thisP->vibrated = 0;
    thisP->mode = 0;
    thisP->sub = 0;
    fn_1_1D0F0(&thisP->lis, 0);
    thisP->motions.cap = 0;
    thisP->motions.size = 0;
    thisP->motions.data = 0;
    BIND_G(fn_1_21B0, &thisP->lis, lbl_1_data_0, 0)
    BIND_G(fn_1_21B0, &thisP->lis, lbl_1_data_C, 1)
    BIND_G(fn_1_21B0, &thisP->lis, lbl_1_data_18, 2)
    BIND_G(fn_1_21B0, &thisP->lis, lbl_1_data_24, 4)
    thisP->cur.x = 0.0f;
    thisP->cur.y = 0.0f;
    thisP->cur.z = 0.0f;
    thisP->prev.x = 0.0f;
    thisP->prev.y = 0.0f;
    thisP->prev.z = 0.0f;
    thisP->cur.x = 100.0f * (2.0f * (f32)(thisP->state - 2));
    thisP->cur.y = -600.0f;
    thisP->prev.x = thisP->cur.x;
    thisP->prev.y = thisP->cur.y;
    thisP->prev.z = thisP->cur.z;
    if (thisP->state == 1) {
        thisP->cnt = 0x72;
    } else if (thisP->state == 2) {
        thisP->cnt = 0x87;
    } else {
        thisP->cnt = 0x90;
    }
    if (GwPlayerConf[order].iscom != 0) {
        COMCTRL *p = OpNew(0x80);

        if (p != 0) {
            p = fn_1_2B74(p, (CTRLOWNER *)thisP, GwPlayerConf[order].dif);
        }
        ctrl = (CTRLIN *)p;
    } else {
        PADCTRL *p = OpNew(0x48);

        if (p != 0) {
            p = fn_1_2874(p, (CTRLOWNER *)thisP);
        }
        ctrl = (CTRLIN *)p;
    }
    if (thisP->sub != ctrl) {
        CTRLIN *old = thisP->sub;

        if (old != 0) {
            old = old->vtbl->dtor(old, 1);
        }
        thisP->sub = ctrl;
    }
    param.height = 150.0f;
    param.radius = 60.000004f;
    param.param = order;
    param.type = 0;
    param.attr = 0;
    param.correctHookParam = 0;
    param.narrowHook = (COL_NARROW_HOOK)fn_1_90C;
    param.correctHook = 0;
    thisP->player = MgPlayerCreate(order, &param, 2, 1, 0x23, 0);
    thisP->shadow = thisP->player->actor->mdlId;
    thisP->model = thisP->player->charNo;
    Hu3DModelShadowSet(thisP->shadow);
    CharEffectLayerSet(4);
    Hu3DModelLayerSet(thisP->shadow, 4);
    fn_1_ACC(thisP);
    Hu3DModelPosSetV(thisP->shadow, &thisP->cur);
    MgActorPosSet(thisP->player->actor, &thisP->cur);
    MgPlayerVibrateCreate(thisP->player);
    MgPlayerAttrSet(thisP->player, 1);
    thisP->cb = *(PTMF *)lbl_1_data_30;
    return thisP;
}

/* Creates the four player objects: slot 0 is the 0x90 byte B99C class, slots 1..3 the 0x8C byte C8 class. */
void fn_1_4A7C(MODELMGR *mgr)
{
    s32 order[4];
    s32 i;

    fn_1_DD18(order);
    for (i = 0; i < 4; i++) {
        if (i == 0) {
            void *o = OpNew(0x90);

            if (o != 0) {
                o = fn_1_B99C(o, i, order[i]);
            }
        } else {
            void *o = OpNew(0x8C);

            if (o != 0) {
                o = fn_1_C8(o, i, order[i]);
            }
        }
    }
}

/* Camera pose: position, up vector, look target, plus the saved copies of position and target. */
typedef struct CamView_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
    /* 0x24 */ Vec savedPos;
    /* 0x30 */ Vec savedTarget;
    /* 0x3C */ u8 pad3C[0x10];
} CAMVIEW;

/* Game camera object (type 8, singleton bss_10): camera 1 pose, its backup, a default LOOK and a listener. */
typedef struct CamObj_s {
    /* 0x00 */ OBJBASE obj;
    /* 0x10 */ u8 f10;
    /* 0x11 */ u8 pad11[3];
    /* 0x14 */ CAMVIEW view;
    /* 0x60 */ u8 viewFlag;
    /* 0x61 */ u8 pad61[3];
    /* 0x64 */ CAMVIEW backup;
    /* 0xB0 */ u8 backupFlag;
    /* 0xB1 */ u8 padB1[3];
    /* 0xB4 */ LOOKEX look;
    /* 0xDC */ Vec follow; /* point the camera chases (z offset 100) */
    /* 0xE8 */ PTMF cb;
    /* 0xF4 */ LISTENER lis;
} CAMOBJ;

/* Camera object ctor: creates camera 1 (640x480), attaches it to the first model of the model list, reads its pose
 * and aims it straight down -Z. */
CAMOBJ *fn_1_9528(CAMOBJ *thisP)
{
    MODELMGR *m1;
    MODELMGR *m2;
    MODELMGR *m3;
    void **pp;
    MODELREC *rec;
    CAMVIEW *v;
    s16 id1;
    s16 id2;

    lbl_1_bss_10 = thisP;
    fn_1_1DDC0(&thisP->obj, 8);
    thisP->obj.node.vtbl = lbl_1_data_444;
    thisP->f10 = 0;
    fn_1_17A0C(&thisP->look);
    fn_1_1D0F0(&thisP->lis, 0);
    BIND_F(fn_1_9DAC, lbl_1_data_420, 4)
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 0x280, 0x1E0);
    m1 = lbl_1_bss_30;
    m2 = m1;
    m3 = m2;
    pp = fn_1_6450(&m3->vec, 0);
    rec = *pp;
    Hu3DCameraCreate(1);
    id1 = rec->model;
    Hu3DModelCameraInfoSet(id1, 1);
    v = &thisP->view;
    Hu3DCameraPosGet(1, &v->pos, &v->up, &v->target);
    v->target.x = v->pos.x;
    v->target.y = v->pos.y;
    v->target.z = v->pos.z;
    v->target.z -= 100.0f;
    v->savedPos.x = v->pos.x;
    v->savedPos.y = v->pos.y;
    v->savedPos.z = v->pos.z;
    v->savedTarget.x = v->target.x;
    v->savedTarget.y = v->target.y;
    v->savedTarget.z = v->target.z;
    thisP->viewFlag = 0;
    thisP->backup = thisP->view;
    thisP->backupFlag = thisP->viewFlag;
    fn_1_14414(&thisP->look.look);
    id2 = rec->model;
    Hu3DCameraMotionOff(id2);
    SET_CB(thisP->cb, lbl_1_data_42C);
    return thisP;
}

/* Collects every registered object of a type into `out` (list head -> pointers appended to the int vector). */
void fn_1_1EA0C(s32 key, INTVEC *out)
{
    s32 key2;
    REGISTRY *t1;
    REGISTRY *t2;
    REGISTRY *t3;
    REGISTRY *t4;
    REGISTRY *t5;
    SPRNODE *found;
    SPRNODE *volatile found2;
    SPRNODE *e1;
    SPRNODE *e2;
    SPRNODE *volatile end;
    SPRPAIR *pp;
    LNODE *head;
    LNODE *h1;
    LNODE *volatile hd;
    LNODE *volatile it;
    LNODE *volatile n1;
    LNODE *volatile n2;
    LNODE *volatile n3;
    LNODE *volatile n4;
    LNODE *volatile n5;
    s32 **pd;
    s32 *volatile pos;

    out->b = 0;
    key2 = key;
    t1 = lbl_1_bss_1C;
    t2 = t1;
    t3 = t2;
    t4 = t3;
    fn_1_1ECB8(&found, &t4->types, &key2);
    found2 = found;
    t5 = t3;
    e1 = (SPRNODE *)&t5->types.root;
    e2 = e1;
    end = e2;
    if (found2 == end) {
        head = NULL;
    } else {
        pp = &found2->pair;
        head = (LNODE *)pp->val;
    }
    h1 = head;
    if (h1 != 0) {
        LNODE *h2 = h1;

        n1 = h2->prev;
        n2 = n1;
        n3 = n2;
        it = n3;
        hd = h2;
        while (it != hd) {
            pd = &out->data;
            pos = *pd + out->b;
            fn_1_4CC0(out, pos, 1, (s32 *)&it);
            n4 = it->prev;
            n5 = n4;
            it = n5;
        }
    }
}

/* Type-2 player object (B99C class): only the fields the manager copies. */
typedef struct Type2Obj_s {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ s32 f28;
    /* 0x2C */ u8 pad2C[8];
    /* 0x34 */ s32 f34;
    /* 0x38 */ u8 pad38[0x1C];
    /* 0x54 */ s32 f54;
    /* 0x58 */ u8 pad58[4];
    /* 0x5C */ u8 f5C;
} TYPE2OBJ;

/* Snapshots the three type-3 players into the manager and remembers pointers to them. */
void fn_1_5E7C(PLAYMGR *thisP)
{
    INTVEC v;
    INTVEC *pv = &v;
    s32 i;

    pv->a = 0;
    pv->b = 0;
    pv->data = 0;
    fn_1_1EA0C(3, &v);
    for (i = 0; i < 3; i++) {
        PLAYEROBJ **pp = (PLAYEROBJ **)v.data + i;
        PLAYEROBJ *volatile cur = *pp;
        s32 st1;
        s32 st2;
        Vec pv3;
        volatile u8 b34;
        volatile u8 b35a;
        volatile u8 b35b;
        s32 **pd;
        s32 *volatile pos;

        st1 = cur->state;
        st2 = st1;
        thisP->state[i] = st2;
        pv3 = cur->cur;
        thisP->pos[i].x = pv3.x;
        thisP->pos[i].y = pv3.y;
        thisP->pos[i].z = pv3.z;
        b34 = cur->f34;
        thisP->f34[i] = b34;
        b35a = cur->f35;
        b35b = b35a;
        thisP->f35[i] = b35b;
        pd = (s32 **)&thisP->list.data;
        pos = *pd + thisP->list.size;
        fn_1_4CC0((INTVEC *)&thisP->list, pos, 1, (s32 *)&cur);
    }
    if (v.data != 0) {
        OpDelete(v.data);
    }
}

/* Snapshots the type-2 player into the manager and remembers a pointer to it. */
void fn_1_610C(PLAYMGR *thisP)
{
    INTVEC v;
    INTVEC *a;
    INTVEC *pv;
    TYPE2OBJ **d1;
    TYPE2OBJ **d2;
    TYPE2OBJ *volatile cur;
    u8 x1;
    u8 x2;
    s32 y1;
    s32 y2;
    volatile s32 t1;
    volatile s32 t2;
    volatile u8 b1;
    volatile u8 b2;
    s32 **pd;
    s32 *volatile pos;

    a = &v;
    pv = a;
    pv->a = 0;
    pv->b = 0;
    pv->data = 0;
    fn_1_1EA0C(2, &v);
    d1 = (TYPE2OBJ **)v.data;
    d2 = d1;
    cur = *d2;
    x1 = (cur->f54 != 0);
    x2 = x1;
    thisP->f46 = x2;
    y1 = cur->f28;
    y2 = y1;
    thisP->f48 = y2;
    t1 = cur->f34;
    t2 = t1;
    thisP->f4C = t2;
    b1 = cur->f5C;
    b2 = b1;
    thisP->f50 = b2;
    pd = (s32 **)&thisP->list2.data;
    pos = *pd + thisP->list2.size;
    fn_1_4CC0((INTVEC *)&thisP->list2, pos, 1, (s32 *)&cur);
    if (v.data != 0) {
        OpDelete(v.data);
    }
}

/* Player manager ctor (type 8, becomes bss_18): empty vectors, then snapshots the players. */
PLAYMGR *fn_1_5A3C(PLAYMGR *thisP)
{
    PTRVEC *a1;
    PTRVEC *a2;
    PTRVEC *v1;
    PTRVEC *v2;
    u8 *base;

    fn_1_1DDC0(&thisP->obj, 8);
    base = (u8 *)thisP->state;
    if (base != 0) {
        base -= 0x10;
    }
    lbl_1_bss_18 = (PLAYMGR *)base;
    thisP->obj.node.vtbl = lbl_1_data_2B8;
    a1 = &thisP->list;
    v1 = a1;
    v1->cap = 0;
    v1->size = 0;
    v1->data = 0;
    a2 = &thisP->list2;
    v2 = a2;
    v2->cap = 0;
    v2->size = 0;
    v2->data = 0;
    fn_1_5E7C(thisP);
    fn_1_610C(thisP);
    return thisP;
}

/* ModelRec ctor from a Hu3D hook function (same attribute setup as the data ctors). */
MODELREC *fn_1_21B74(MODELREC *thisP, HU3D_MODEL_HOOK hook)
{
    s16 id = Hu3DHookFuncCreate(hook);

    thisP->model = id;
    if (lbl_1_bss_A8 != 0) {
        fn_1_21F3C(thisP, 0x4000);
    }
    if (lbl_1_bss_A9[0] != 0) {
        fn_1_21F3C(thisP, 0x40000040);
        fn_1_21F3C(thisP, 0x40000001);
    }
    return thisP;
}

/* Hook object: Hu3D hook model id at +0, vtable at +4 (+8 dtor, +0xC draw). */
typedef struct Hook_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ void **vtbl;
} HOOK;

void fn_1_2247C(MODELREC *thisP, void *p)
{
    Hu3DData[thisP->model].hookData = p;
}

/* Hu3D hook callback: forwards the draw to the hook object's virtual draw. */
void fn_1_2041C(HU3D_MODEL *model, Mtx *mtx)
{
    ((void (*)(void *, Mtx *))((HOOK *)model->hookData)->vtbl[3])(model->hookData, mtx);
}

HOOK *fn_1_20354(HOOK *thisP)
{
    fn_1_21B74((MODELREC *)thisP, fn_1_2041C);
    thisP->vtbl = (void **)lbl_1_data_1600;
    fn_1_2247C((MODELREC *)thisP, thisP);
    return thisP;
}

/* Creates the joint motions for a list of data numbers and caches them (key, motion id). */
void fn_1_23858(MODEL2 *c, u32 *keys, s32 n)
{
    u32 *end = keys + n;
    u32 *p;

    for (p = keys; p != end; p++) {
        void **pd;
        void *d;
        u32 key = *p;
        s16 mid;
        s16 mot;
        u32 k2;
        s16 m2;
        MOTENT *pos;
        MOTENT ent;

        d = HuDataSelHeapReadNum(key, 0x10000000, 2);
        mid = (s16)c->m.model;
        mot = Hu3DJointMotion(mid, d);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (MOTENT *)*pd + c->motions.count;
        fn_1_23E7C(&c->motions, pos, 1, &ent);
    }
}

/* Motion id for a data number: looks it up in the cache, loading and caching it when missing. */
s16 fn_1_23D00(MODEL2 *c, u32 key)
{
    MOTBIND b2;
    MOTBIND b1;
    MOTENT ent;
    u8 (*volatile fnslot)(MOTENT *, u32);
    u32 volatile kslot;
    MOTENT *volatile first0;
    MOTENT *volatile last0;
    MOTENT *volatile pos0;
    s16 volatile motslot;
    s16 volatile midslot;
    MOTENT *first;
    MOTENT *last;
    MOTENT *it;
    MOTENT *found;
    MOTENT *found2;
    MOTENT **pd;
    void *d;
    u32 k1;
    u32 k2;
    s16 mot;

    pd = (MOTENT **)&c->motions.data;
    first0 = *pd;
    first = first0;
    pd = (MOTENT **)&c->motions.data;
    last0 = *pd + c->motions.count;
    last = last0;
    fnslot = (u8 (*)(MOTENT *, u32))fn_1_23CEC;
    k1 = key;
    b1.fn = fnslot;
    b1.arg = k1;
    b2 = b1;
    for (it = first; it != last && b2.fn(it, b2.arg) == 0; it++) {
    }
    found = it;
    found2 = found;
    if (found2 == last) {
        k2 = key;
        d = HuDataSelHeapReadNum(k2, 0x10000000, 2);
        midslot = (s16)c->m.model;
        mot = Hu3DJointMotion(midslot, d);
        motslot = (s16)mot;
        kslot = k2;
        ent.key = kslot;
        ent.mot = (s16)motslot;
        pd = (MOTENT **)&c->motions.data;
        pos0 = *pd + c->motions.count;
        fn_1_23E7C(&c->motions, pos0, 1, &ent);
        pd = (MOTENT **)&c->motions.data;
        return (*pd + (c->motions.count - 1))->mot;
    }
    return found2->mot;
}

/* Switches a model to the motion of a key (shifted in) unless it is already playing/shifting to it. */
void fn_1_23A10(MODEL2 *c, u32 key, f32 a, f32 b, u32 flags)
{
    s16 shift;
    s16 mot;
    s16 t;
    s16 sel;
    s16 cur;
    s16 target;
    s16 e0;
    s16 e2;
    s16 e3;
    s16 e4;

    e0 = (s16)(s32)c->m.model;
    if (Hu3DMotionEndCheck(e0)) {
        t = -1;
    } else {
        s16 mdl = (s16)(s32)c->m.model;

        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    e2 = (s16)(s32)c->m.model;
    shift = Hu3DMotionShiftIDGet(e2);
    if (shift > 0) {
        sel = shift;
    } else {
        sel = cur;
    }
    target = sel;
    mot = fn_1_23D00(c, key);
    if (mot != target) {
        fn_1_21F3C(&c->m, 0x40000002);
        e3 = (s16)(s32)c->m.model;
        Hu3DMotionShiftSet(e3, (s16)mot, b, a, flags);
        e4 = (s16)(s32)c->m.model;
        Hu3DMotionShiftSpeedSet(e4, 1.0f);
    }
}

extern void __destroy_arr(void *ptr, void *dtor, u32 size, u32 count);

void fn_1_91A8(s32 *p)
{
    fn_1_91D4(p, 0);
}

void fn_1_90F0(s32 *p)
{
    fn_1_91DC(p, 0);
}

/* Holder of one object with a vtable at +8 (list node layout); deleted through vtable slot 2. */
typedef struct NodeHolder_s {
    /* 0x0 */ LNODE *node;
} NODEHOLDER;

NODEHOLDER *fn_1_9074(NODEHOLDER *thisP, s16 del)
{
    if (thisP != 0) {
        LNODE *c = thisP->node;

        if (c != 0) {
            c = ((LNODE * (**)(LNODE *, s32)) c->vtbl)[2](c, 1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Model with ten controller holders at +0x4C. */
typedef struct SlotObj_s {
    /* 0x00 */ MODEL2 mdl;
    /* 0x10 */ Vec pos;
    /* 0x1C */ Vec rot;
    /* 0x28 */ Vec vel;
    /* 0x34 */ f32 f34;
    /* 0x38 */ u8 f38;
    /* 0x3C */ s32 f3C;
    /* 0x40 */ u8 f40;
    /* 0x44 */ s32 f44;
    /* 0x48 */ f32 f48;
    /* 0x4C */ NODEHOLDER ctrls[10]; /* SprFx effects */
    /* 0x74 */ PTMF cb;
} SLOTOBJ;

typedef struct SlotHolder_s {
    /* 0x0 */ SLOTOBJ *obj;
} SLOTHOLDER;

SLOTHOLDER *fn_1_911C(SLOTHOLDER *thisP, s16 del)
{
    if (thisP != 0) {
        SLOTOBJ *o = thisP->obj;

        if (o != 0) {
            __destroy_arr(o->ctrls, fn_1_9074, 4, 10);
            fn_1_23730(&o->mdl, 0);
            OpDelete(o);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Game_Setup (vtbl data_288[3]): builds the scene objects from the model manager: backdrop and scenery, stage,
 * the four players, camera, player manager, the 0x48 byte object (9F14) and the 0xAC byte object (7994). */
void fn_1_536C(GAMEOBJ *game, OMOBJMAN *objMan)
{
    MODELMGR *m1;
    MODELMGR *m2;
    MODELMGR *mgr;
    void *o1;
    void *o2;
    void *o3;
    void *o4;
    void *o5;

    m1 = lbl_1_bss_30;
    m2 = m1;
    mgr = m2;
    fn_1_47DC(mgr);
    fn_1_4B38(mgr);
    fn_1_4BB4(mgr);
    fn_1_4BB8(mgr);
    o1 = OpNew(0x58);
    if (o1 != 0) {
        o1 = fn_1_A7EC(o1);
    }
    fn_1_4A7C(mgr);
    o2 = OpNew(0xFC);
    if (o2 != 0) {
        o2 = fn_1_9528(o2);
    }
    o3 = OpNew(0x6C);
    if (o3 != 0) {
        o3 = fn_1_5A3C(o3);
    }
    o4 = OpNew(0x48);
    if (o4 != 0) {
        o4 = fn_1_9F14(o4);
    }
    o5 = OpNew(0xAC);
    if (o5 != 0) {
        o5 = fn_1_7994(o5);
    }
}

/* ===== event hub update, heap pop, sequence log ===== */

f32 fn_1_1BE64(f32 x)
{
    return 0.016666666666666666 * x;
}

/* Fires one queued event (same body as the immediate path of fn_1_189E8). */
void fn_1_18408(EVHUB *hub, EVMSG *msg)
{
    EV_FIRE(hub, msg)
}

#pragma dont_inline off
/* pop_heap: moves the top to the back and restores the heap on the rest. */
void fn_1_1CD14(QENT *first, QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    QENT t2;
    QENT t1;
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
            fn_1_1CFC0(first, n, 0, &t2);
        }
    }
}

/* make_heap sift: the 5th argument of the sift-down call is the comparator byte (c). */
void fn_1_1CE38(QENT *first, QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    QENT *pp;
    QENT *cr;
    QENT *cl;
    s32 child;
    s32 ci;
    QENT *cp;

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
                QENT tmp;
                u8 c;
                u8 *pc;

                QENT_TMP(tmp, pp)
                QENT_COPY(pp, cp)
                c = *cmp;
                pc = &c;
                fn_1_1CFC0(first, n, child, &tmp);
            }
            if (parent == 0) {
                break;
            }
            parent--;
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

/* pop_heap sift-down: moves `val` into the hole at `hole`, pulling the smaller child up. */
void fn_1_1CFC0(QENT *first, s32 len, s32 hole, QENT *val)
{
    QENT *dst = first + hole;
    s32 child = (hole + 1) * 2;
    QENT *cp;

    while (child <= len) {
        cp = first + child;
        if (child == len || QEntGt(cp, cp - 1)) {
            child--;
            cp--;
        }
        if (QEntGt(val, cp)) {
            QENT_COPY(dst, cp)
            dst = cp;
            child = (child + 1) * 2;
        } else {
            break;
        }
    }
    QENT_COPY(dst, val)
}
#pragma dont_inline on

/* priority_queue::pop. */
void fn_1_1C9F0(PQ *q)
{
    u8 c = q->cmp;
    u8 *pc = &c;
    QENT **pd = &q->data;
    QENT *last = *pd + q->count;
    QENT **pd2 = &q->data;
    QENT *first = *pd2;
    QENT **pd3;
    QENT *e;

    fn_1_1CD14(first, last, pc);
    pd3 = &q->data;
    e = *pd3 + --q->count;
}

/* Per-frame hub update: advances the frame clock and fires every queued event that is due. */
void fn_1_18338(void)
{
    EVHUB *tmp = lbl_1_bss_90;
    EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        PQ *q;

        t = fn_1_1BE64((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            QENT **dp = &q->data;
            QENT *e1 = *dp;
            QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_18408(hub, &e->msg);
            fn_1_1C9F0(q);
        }
    }
}

/* Per-frame registry update: runs the registry's per-type update delegate (data_1598) over every type entry. */
void fn_1_1E4CC(void)
{
    REGISTRY *tmp = lbl_1_bss_1C;
    REGISTRY *tmp2 = tmp;
    REGISTRY *reg = tmp2;
    BOUND b;
    SPRNODE *it;
    SPRNODE *end;

    b.f = *(PTMF *)lbl_1_data_1598;
    b.obj = reg;
    it = reg->types.begin;
    end = (SPRNODE *)&reg->types.root;
    while (it != end) {
        register void *o = b.obj;
        register SPRPAIR *pp = &it->pair;
        register PTMF *mp = &b.f;

        asm {
            mr r3, o
            mr r4, pp
            mr r12, mp
            bl fn_1_12E3C
            nop
        }
        fn_1_19204(&it);
    }
}

/* Sequence log: sends event (a, b) now, or after `delay` frames through the queue. */
void fn_1_18CAC(s32 a, s32 b, f32 delay)
{
    EVMSG msg = { 0, 0, 0 };
    EVHUB *volatile hubt;
    EVHUB *hub;

    msg.key = a;
    msg.b = b;
    hubt = lbl_1_bss_90;
    hub = hubt;
    if (hub != 0) {
        if (delay > lbl_1_rodata_758) {
            f32 t = hub->time + delay;
            QENT ent;
            QENT *volatile qp;

            ent.msg = msg;
            ent.time = t;
            qp = &ent;
            fn_1_1CA74(&hub->queue, qp);
        } else {
            EVMSG *mp = &msg;

            EV_FIRE(hub, mp)
        }
    }
}

/* Game_Update (vtbl data_288[4]): resumes the sequencer thread, runs the hub and registry updates, then actors. */
void fn_1_5474(GAMEOBJ *game)
{
    ThreadResume((u8 *)game + 0x30, 0);
    fn_1_18338();
    fn_1_1E4CC();
    MgActorExec();
}

/* Memory card word-list object (type 5, singleton bss_4C): a card context for this player's pad, selection window
 * items and a listener pair that receives delegates from tables 488..4A0. */
typedef struct McObj_s {
    /* 0x00 */ OBJBASE obj;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ s32 padNo;
    /* 0x18 */ s32 f18;
    /* 0x1C */ u8 f1C;
    /* 0x1D */ u8 pad1D[3];
    /* 0x20 */ LISTENER lisA;
    /* 0x28 */ LISTENER lisB;
    /* 0x30 */ PTMF cb;
    /* 0x3C */ S16VEC ctxs;
} MCOBJ;

#pragma dont_inline off
static void AddCtxInl(MCOBJ *thisP, s16 ctx)
{
    s16 **pd = &thisP->ctxs.data;
    s16 *end = *pd + thisP->ctxs.size;

    fn_1_1D18(&thisP->ctxs, end, 1, &ctx);
}

MCOBJ *fn_1_9F14(MCOBJ *thisP)
{
    S16VEC *v1;
    S16VEC *v2;
    PLAYMGR *m1;
    PLAYMGR *m2;
    PLAYMGR *m3;
    s32 slot;
    char path[0x14] = "/mic/ctx/m732_words";
    s16 mc;
    s16 ctx;

    lbl_1_bss_4C = thisP;
    fn_1_1DDC0(&thisP->obj, 5);
    thisP->obj.node.vtbl = lbl_1_data_4B8;
    thisP->f18 = 0;
    thisP->f1C = 1;
    fn_1_1D0F0(&thisP->lisA, 0);
    fn_1_1D0F0(&thisP->lisB, 1);
    v1 = &thisP->ctxs;
    v2 = v1;
    v2->cap = 0;
    v2->size = 0;
    v2->data = NULL;
    BIND_G(fn_1_A6F0, &thisP->lisA, lbl_1_data_488, 1)
    BIND_G(fn_1_A6F0, &thisP->lisA, lbl_1_data_494, 2)
    BIND_G(fn_1_A6F0, &thisP->lisB, lbl_1_data_4A0, 0)
    m1 = lbl_1_bss_18;
    m2 = m1;
    m3 = m2;
    slot = m3->f48;
    thisP->padNo = GwPlayerConf[slot].padNo;
    mc = HuMCInit(0);
    HuMCSelWinCreate(-10000.0f, -10003.0f);
    ctx = HuMCContextCreate(path);
    AddCtxInl(thisP, ctx);
    HuMCSessionSet(thisP->padNo);
    HuMCSelWinItemSet(0x2D001A, 2, thisP->padNo);
    SET_CB(thisP->cb, lbl_1_data_4AC);
    return thisP;
}
#pragma dont_inline on

/* ===== Job r1p6 ===== */

/* End test of the round: true when the MgTimer ran out or all three type-3 players have their +0x40 flag set. */
u8 fn_1_56C4(GAMEOBJ *game)
{
    MGTIMER **t;
    PLAYMGR *m1;
    PLAYMGR *m2;
    PLAYMGR *m3;
    s32 n;
    s32 i;

    if (lbl_1_bss_48 == 0) {
        lbl_1_bss_44 = 0.0f;
        lbl_1_bss_48 = 1;
    }
    lbl_1_bss_44 += 1.0 / 60.0;
    t = game->timer;
    if (fn_1_27C74(t)) {
        return 1;
    }
    n = 0;
    m1 = lbl_1_bss_18;
    m2 = m1;
    m3 = m2;
    for (i = 0; i < 3; i++) {
        if (m3->f34[i] == 0) {
            n++;
        }
    }
    if (n == 3) {
        return 1;
    }
    return 0;
}

/* True once the type-2 player flag is set and all three type-3 players have their +0x43 flag. */
u8 fn_1_57D4(GAMEOBJ *game)
{
    PLAYMGR *m1;
    PLAYMGR *m2;
    PLAYMGR *m3;
    u8 ok;
    s32 i;

    m1 = lbl_1_bss_18;
    m2 = m1;
    m3 = m2;
    ok = 1;
    if (m3->f50 == 0) {
        ok = 0;
    }
    for (i = 0; i < 3; i++) {
        if (m3->f35[i] == 0) {
            ok = 0;
        }
    }
    return ok;
}

/* Number of type-3 players whose +0x40 flag is clear. */
s32 fn_1_5854(GAMEOBJ *game)
{
    PLAYMGR *m1;
    PLAYMGR *m2;
    PLAYMGR *m3;
    s32 n;
    s32 i;

    n = 0;
    m1 = lbl_1_bss_18;
    m2 = m1;
    m3 = m2;
    for (i = 0; i < 3; i++) {
        if (m3->f34[i] == 0) {
            n++;
        }
    }
    return n;
}

/* Game_Run (thread entry, vtbl data_288[10]): intro, 30 s round, result messages, then park forever. */
void fn_1_54B0(GAMEOBJ *game)
{
    s32 bgm;
    s32 cnt;
    s32 i;
    s32 j;
    s32 k;
    MGTIMER **t1;
    MGTIMER **t2;
    MGTIMER **t3;

    WipeFadeIn();
    fn_1_18CAC(0, 0, 0.0f);
    for (i = 0; i < 240; i++) {
        ThreadYield((u8 *)game + 0x30, 0);
    }
    bgm = HuAudBGMPlay(0x37);
    GameShell_MesStart();
    while (!(u8)GameShell_MesDone()) {
        ThreadYield((u8 *)game + 0x30, 0);
    }
    fn_1_18CAC(0, 1, 0.0f);
    t1 = game->timer;
    fn_1_27980(t1, 0x708, 0, 0);
    t2 = game->timer;
    fn_1_27B28(t2, 1);
    while (!fn_1_56C4(game)) {
        ThreadYield((u8 *)game + 0x30, 0);
    }
    HuAudSStreamFadeOut(bgm, 1000);
    fn_1_18CAC(0, 2, 0.0f);
    t3 = game->timer;
    fn_1_27BDC(t3);
    GameShell_MesFinish();
    while (!fn_1_57D4(game)) {
        ThreadYield((u8 *)game + 0x30, 0);
    }
    cnt = fn_1_5854(game);
    fn_1_189E8(0, 3, &cnt, 0.0f);
    for (j = 0; (f64)j < 120.0; j++) {
        ThreadYield((u8 *)game + 0x30, 0);
    }
    HuAudJinglePlay(0x68);
    fn_1_189E8(0, 4, &cnt, 0.0f);
    GameShell_ShowResult();
    for (k = 0; k < 240; k++) {
        ThreadYield((u8 *)game + 0x30, 0);
    }
    GameShell_Finish();
    while (1) {
        ThreadYield((u8 *)game + 0x30, -1);
    }
}

/* Holder pointer wrapper dtor: tears down the game data holder it points to (same teardown as Game dtor 5288). */
u8 **fn_1_58C8(u8 **thisP, s16 del)
{
    u8 *holder;

    if (thisP != 0) {
        holder = *thisP;
        if (holder != 0) {
            fn_1_46DC((MODELMGR *)(holder + 0x34), -1);
            fn_1_1E018((REGISTRY *)(holder + 4), -1);
            fn_1_18234(holder, -1);
            OpDelete(holder);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Dtor of an object that owns the MgTimer wrapper. */
MGTIMER ***fn_1_5954(MGTIMER ***thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_2792C(*thisP, 1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Vector buffer owners: free the buffer, then the object itself. */
INTVEC *fn_1_5AF4(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 **p = &thisP->data;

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

INTVEC *fn_1_5B88(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 **p = &thisP->data;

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

INTVEC *fn_1_5C14(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 **p = &thisP->data;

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

INTVEC *fn_1_5CA8(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 **p = &thisP->data;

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

/* PLAYMGR dtor (vtbl data_2B8[2]): frees both pointer lists, clears bss_18, base object dtor. */
PLAYMGR *fn_1_5D34(PLAYMGR *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.node.vtbl = lbl_1_data_2B8;
        if (&thisP->list2 != 0) {
            if (&thisP->list2 != 0) {
                if (&thisP->list2 != 0) {
                    void ***p = &thisP->list2.data;

                    if (*p != 0) {
                        void ***q = &thisP->list2.data;
                        void **d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        if (&thisP->list != 0) {
            if (&thisP->list != 0) {
                if (&thisP->list != 0) {
                    void ***p = &thisP->list.data;

                    if (*p != 0) {
                        void ***q = &thisP->list.data;
                        void **d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        if ((u8 *)thisP->state != 0) {
            lbl_1_bss_18 = NULL;
        }
        fn_1_1DE9C(&thisP->obj.node, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Refresh of the three type-3 player snapshots (state, position, flags). */
void fn_1_6224(PLAYMGR *thisP)
{
    INTVEC v;
    INTVEC *a = &v;
    INTVEC *pv = a;
    s32 i;
    s32 *d;

    pv->a = 0;
    pv->b = 0;
    pv->data = 0;
    fn_1_1EA0C(3, &v);
    for (i = 0; i < 3; i++) {
        PLAYEROBJ **pp = (PLAYEROBJ **)v.data + i;
        PLAYEROBJ **pp2 = pp;
        PLAYEROBJ *cur = *pp2;
        s32 st1;
        Vec pv3;
        u8 b34;
        u8 b35;

        st1 = cur->state;
        thisP->state[i] = st1;
        pv3 = cur->cur;
        thisP->pos[i].x = pv3.x;
        *(f32 *)((u8 *)&thisP->pos[i] + 4) = pv3.y;
        *(f32 *)((u8 *)&thisP->pos[i] + 8) = pv3.z;
        b34 = cur->f34;
        thisP->f34[i] = b34;
        b35 = cur->f35;
        thisP->f35[i] = b35;
    }
    if (v.data != 0) {
        d = v.data;
        OpDelete(d);
    }
}

/* Refresh of the type-2 player snapshot (+0x46..+0x50). */
void fn_1_6338(PLAYMGR *thisP)
{
    INTVEC v;
    INTVEC *a = &v;
    INTVEC *pv = a;
    s32 *d;
    TYPE2OBJ **d1;
    TYPE2OBJ **d2;
    TYPE2OBJ *cur;
    u8 x1;
    s32 y1;
    s32 y2;
    u8 b1;

    pv->a = 0;
    pv->b = 0;
    pv->data = 0;
    fn_1_1EA0C(2, &v);
    d1 = (TYPE2OBJ **)v.data;
    d2 = d1;
    cur = *d2;
    x1 = (cur->f54 != 0);
    thisP->f46 = x1;
    y1 = cur->f28;
    thisP->f48 = y1;
    y2 = cur->f34;
    thisP->f4C = y2;
    b1 = cur->f5C;
    thisP->f50 = b1;
    if (v.data != 0) {
        d = v.data;
        OpDelete(d);
    }
}

/* PLAYMGR update (vtbl data_2B8[3]): refreshes both snapshots every frame. */
void fn_1_5E44(PLAYMGR *thisP)
{
    fn_1_6224(thisP);
    fn_1_6338(thisP);
}

INTVEC *fn_1_5FEC(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 **p = &thisP->data;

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

INTVEC *fn_1_6080(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 **p = &thisP->data;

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

/* Release of the player manager base: clears the bss_18 singleton. */
PLAYMGR *fn_1_64C8(PLAYMGR *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_18 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Loads a sprite file and locks it in memory. */
ANIMDATA *fn_1_6524(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    HuSprAnimLock(anim);
    return anim;
}

/* Sprite effect object (type 7, vtbl data_394 over data_3B8): a Hu3D hook model drawing the sprite `anim`. */
typedef struct SprFx_s {
    /* 0x00 */ OBJBASE obj;
    /* 0x10 */ HOOK hook;
    /* 0x18 */ ANIMDATA *anim;
    /* 0x1C */ f32 f1C[5];
    /* 0x30 */ f32 angle; /* degrees, wraps at 360 */
    /* 0x34 */ f32 fade; /* 1 -> 0 over 0.75 s */
    /* 0x38 */ f32 timer; /* seconds left */
    /* 0x3C */ u8 active;
} SPRFX;

#pragma dont_inline off
SPRFX *fn_1_6570(SPRFX *thisP)
{
    SPRFX *self = thisP;
    ANIMDATA *spr;
    ANIMDATA *a;
    ANIMDATA *b;

    fn_1_1DDC0(&self->obj, 7);
    fn_1_20354(&self->hook);
    self->obj.node.vtbl = lbl_1_data_3B8;
    *(void **)((u8 *)self + 0x14) = lbl_1_data_3B8 + 0x10;
    thisP->obj.node.vtbl = lbl_1_data_394;
    *(void **)((u8 *)thisP + 0x14) = lbl_1_data_394 + 0x10;
    spr = HuSprAnimRead(HuDataSelHeapReadNum(0x6E0007, 0x10000000, 2));
    HuSprAnimLock(spr);
    a = spr;
    b = a;
    thisP->anim = b;
    thisP->f1C[0] = 0.0f;
    thisP->f1C[1] = 0.0f;
    thisP->f1C[2] = 0.0f;
    thisP->f1C[3] = 0.0f;
    thisP->f1C[4] = 0.0f;
    thisP->angle = 0.0f;
    thisP->fade = 0.0f;
    thisP->timer = 0.0f;
    thisP->active = 0;
    fn_1_222D0((MODELREC *)&thisP->hook, 6);
    return thisP;
}
#pragma dont_inline on

/* Hook dtor (vtbl data_1600[2]): kills the hook model. */
HOOK *fn_1_203A8(HOOK *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = (void **)lbl_1_data_1600;
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_21EF4((MODELREC *)thisP, -1);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* SprFx dtor (vtbl data_394[2]). */
SPRFX *fn_1_66B8(SPRFX *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.node.vtbl = lbl_1_data_394;
        *(void **)((u8 *)thisP + 0x14) = lbl_1_data_394 + 0x10;
        if (thisP != 0) {
            thisP->obj.node.vtbl = lbl_1_data_3B8;
            *(void **)((u8 *)thisP + 0x14) = lbl_1_data_3B8 + 0x10;
            fn_1_203A8(&thisP->hook, 0);
            fn_1_1DE9C(&thisP->obj.node, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* SprFx update (vtbl data_394[3]): spins, fades out over 0.75 s and switches off after the timer ends. */
void fn_1_675C(SPRFX *thisP)
{
    if (thisP->active != 0) {
        thisP->angle += 1.0;
        if (thisP->angle > 360.0f) {
            thisP->angle -= 360.0f;
        }
        thisP->fade -= 0.013333333532015483;
        if (thisP->fade < 0.0f) {
            thisP->fade = 0.0f;
        }
        thisP->timer -= 1.0 / 60.0;
        if (thisP->timer <= 0.0f) {
            thisP->timer = 0.0f;
            thisP->active = 0;
        }
    }
}

#pragma dont_inline off
/* SprFx draw (Hu3D hook callback via vtbl data_394[8]): a spinning, fading 100x100 textured quad at f1C. */
void fn_1_684C(SPRFX *thisP, Mtx mtx)
{
    Mtx mView;
    Mtx mTrans;
    Mtx mScale;
    Mtx mRes;
    Mtx mRot;
    Vec pos;
    GXColor c1;
    f64 x;
    f64 y;
    f64 z;

    if (thisP->active != 0) {
        PSMTXTranspose(mtx, mView);
        GXLoadPosMtxImm(mtx, 0);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
        HuSprTexLoad(thisP->anim, 0, 0, GX_REPEAT, GX_REPEAT, GX_LINEAR);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_A0, GX_CA_TEXA, GX_CA_ZERO);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
        GXSetCullMode(GX_CULL_BACK);
        GXSetColorUpdate(GX_TRUE);
        GXSetAlphaUpdate(GX_TRUE);
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
        GXSetZCompLoc(GX_TRUE);
        GXSetNumTexGens(1);
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
        z = thisP->f1C[2];
        y = thisP->f1C[1];
        x = thisP->f1C[0];
        pos.x = x;
        pos.y = y;
        pos.z = z;
        PSMTXScale(mScale, thisP->fade, thisP->fade, 1.0f);
        PSMTXTrans(mTrans, pos.x, pos.y, pos.z);
        PSMTXRotRad(mRot, 'z', 0.017453292f * thisP->angle);
        PSMTXConcat(mtx, mTrans, mRes);
        PSMTXConcat(mRes, mView, mRes);
        PSMTXConcat(mRes, mScale, mRes);
        PSMTXConcat(mRes, mRot, mRes);
        c1 = lbl_1_rodata_208;
        c1.a = 255.0f * thisP->timer;
        GXSetTevColor(GX_TEVREG0, c1);
        GXLoadPosMtxImm(mRes, 0);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(-50.0f, 50.0f, 0.0f);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition3f32(50.0f, 50.0f, 0.0f);
        GXTexCoord2f32(1.0f, 0.0f);
        GXPosition3f32(50.0f, -50.0f, 0.0f);
        GXTexCoord2f32(1.0f, 1.0f);
        GXPosition3f32(-50.0f, -50.0f, 0.0f);
        GXTexCoord2f32(0.0f, 1.0f);
    }
}
#pragma dont_inline on

/* SprFx start: random scale, position scattered around `center`, random spin, timer 1 s, on. */
#pragma dont_inline off
void fn_1_6D4C(SPRFX *thisP, Vec *center)
{
    f64 x;
    f64 y;
    f64 z;
    f64 ang;

    thisP->fade = fn_1_26660(0.8f, 1.0f);
    z = center->z + fn_1_26660(-10.0f, 10.0f);
    y = center->y + (1.0f / thisP->fade) * fn_1_26660(-10.0f, 10.0f);
    x = center->x;
    thisP->f1C[0] = x;
    thisP->f1C[1] = y;
    thisP->f1C[2] = z;
    ang = fn_1_26628(360.0f);
    thisP->f1C[3] = 0.0f;
    thisP->f1C[4] = 0.0f;
    thisP->angle = ang;
    thisP->timer = 1.0f;
    thisP->active = 1;
}
#pragma dont_inline on

/* SprFx timer scale (decays the remaining time by `mul` while active). */
#pragma dont_inline off
void fn_1_6EB0(SPRFX *thisP, f32 mul)
{
    if (thisP->active != 0) {
        thisP->timer = thisP->timer * mul;
    }
}
#pragma dont_inline on

extern void *__construct_array(void *ptr, void *ctor, void *dtor, u32 size, u32 count);

/* SlotObj ctor (model `dataNum` plus ten SprFx effect slots); registers the motion list once. */
#pragma dont_inline off
SLOTOBJ *fn_1_6ECC(SLOTOBJ *thisP, s32 dataNum)
{
    s32 i;

    fn_1_235A0(&thisP->mdl, dataNum);
    thisP->f34 = 8.333333f;
    thisP->f38 = 0;
    thisP->f3C = -1;
    thisP->f40 = 0;
    thisP->f44 = 0;
    thisP->f48 = 1.0f;
    __construct_array(thisP->ctrls, fn_1_90F0, fn_1_9074, 4, 10);
    thisP->pos.x = 0.0f;
    thisP->pos.y = 0.0f;
    thisP->pos.z = 0.0f;
    thisP->rot.x = 0.0f;
    thisP->rot.y = 0.0f;
    thisP->rot.z = 0.0f;
    for (i = 0; i < 10; i++) {
        SPRFX *o = OpNew(0x40);
        SPRFX *n;
        LNODE *old;

        if (o != 0) {
            o = fn_1_6570(o);
        }
        n = o;
        if ((SPRFX *)thisP->ctrls[i].node != n) {
            old = thisP->ctrls[i].node;
            if (old != 0) {
                old = ((LNODE * (**)(LNODE *, s32)) old->vtbl)[2](old, 1);
            }
            thisP->ctrls[i].node = (LNODE *)n;
        }
    }
    fn_1_222D0(&thisP->mdl.m, 6);
    fn_1_2205C(&thisP->mdl.m, &thisP->pos);
    fn_1_21F3C(&thisP->mdl.m, 1);
    if (lbl_1_bss_50[0] == 0) {
        lbl_1_data_320 = dataNum;
        lbl_1_bss_50[0] = 1;
    }
    SET_CB(thisP->cb, lbl_1_data_324);
    fn_1_23858(&thisP->mdl, (u32 *)&lbl_1_data_320, 1);
    fn_1_23A10(&thisP->mdl, dataNum, 0.0f, 8.0f, 0x40000001);
    return thisP;
}
#pragma dont_inline on

/* ModelRec attribute reset. */
void fn_1_21F74(MODELREC *thisP, s32 attr)
{
    Hu3DModelAttrReset(thisP->model, attr);
}

/* SlotObj dtor: the ten effect slots, then the model base. */
SLOTOBJ *fn_1_723C(SLOTOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        __destroy_arr(thisP->ctrls, fn_1_9074, 4, 10);
        fn_1_23730(&thisP->mdl, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* SlotObj update: runs the state callback, then (while the speed factor is not 1) scales the timer of the first
 * active effect. */
#pragma dont_inline off
void fn_1_72AC(register SLOTOBJ *thisP)
{
    s32 i;

    if (fn_1_12D68(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x74
            bl fn_1_12E3C
            nop
        }
    }
    if (1.0f != thisP->f48) {
        for (i = 0; i < 10; i++) {
            SPRFX *s0 = (SPRFX *)thisP->ctrls[i].node;
            SPRFX *s = s0;

            if (s->active != 0) {
                f32 mul = thisP->f48;
                SPRFX *s1 = (SPRFX *)thisP->ctrls[i].node;
                SPRFX *s2 = s1;

                fn_1_6EB0(s2, mul);
                break;
            }
        }
    }
}
#pragma dont_inline on

/* Falling state update (vtbl data_354[2]): integrates the velocity; below the floor it stops and switches state. */
void fn_1_7684(SLOTOBJ *thisP)
{
    Vec step;
    f32 t = thisP->f34;

    PSVECScale(&thisP->vel, &step, t);
    PSVECAdd(&thisP->pos, &step, &thisP->pos);
    fn_1_2205C(&thisP->mdl.m, &thisP->pos);
    if (!(thisP->pos.y >= -1000.0f)) {
        thisP->f38 = 0;
        thisP->vel.x = 0.0f;
        thisP->vel.y = 0.0f;
        thisP->vel.z = 0.0f;
        fn_1_21F3C(&thisP->mdl.m, 1);
        SET_CB(thisP->cb, lbl_1_data_33C);
    }
}

/* Enter the falling state: gravity velocity (0, -1, 0), time scale 16.67. */
void fn_1_7908(SLOTOBJ *thisP)
{
    thisP->f40 = 0;
    thisP->f34 = 16.666666f;
    thisP->vel.x = 0.0f;
    thisP->vel.y = -1.0f;
    thisP->vel.z = 0.0f;
    SET_CB(thisP->cb, lbl_1_data_354);
}

/* Spawning drift update (vtbl data_348[2]): while enabled (f3C != -1) emits an effect from the first free slot every
 * 12 frames, moves along vel and stops (switching state) once |x| passes 1300. */
#pragma dont_inline off
void fn_1_7388(SLOTOBJ *thisP)
{
    Vec c;
    SPRFX *t0;
    SPRFX *t;
    Vec step;
    s32 i;
    f32 sc;
    f32 px;
    f64 ax;

    if (thisP->f3C != -1) {
        if (thisP->f44 > 0) {
            thisP->f44 = thisP->f44 - 1;
        } else {
            for (i = 0; i < 10; i++) {
                SPRFX *s0 = (SPRFX *)thisP->ctrls[i].node;
                SPRFX *s = s0;

                if (s->active == 0) {
                    c = thisP->pos;
                    t0 = (SPRFX *)thisP->ctrls[i].node;
                    t = t0;
                    fn_1_6D4C(t, &c);
                    break;
                }
            }
            thisP->f44 = 12;
        }
        sc = thisP->f34;
        PSVECScale(&thisP->vel, &step, sc);
        PSVECAdd(&thisP->pos, &step, &thisP->pos);
        fn_1_2205C(&thisP->mdl.m, &thisP->pos);
        px = thisP->pos.x;
        ax = fabs(px);
        if (ax > 1300.0) {
            thisP->f38 = 0;
            thisP->vel.x = 0.0f;
            thisP->vel.y = 0.0f;
            thisP->vel.z = 0.0f;
            fn_1_21F3C(&thisP->mdl.m, 1);
            SET_CB(thisP->cb, lbl_1_data_330);
        }
    }
}
#pragma dont_inline on

/* Launches the actor at `start` with player/slot id `id`: it flies in from the side of the screen it starts on
 * (towards -x when starting at x > 0) and the move state (data_348) takes over. */
#pragma dont_inline off
void fn_1_7784(SLOTOBJ *thisP, Vec *start, s32 id)
{
    thisP->pos.x = start->x;
    thisP->pos.y = start->y;
    thisP->pos.z = start->z;
    thisP->f38 = 1;
    thisP->f3C = id;
    thisP->f40 = 1;
    thisP->f34 = 8.333333f;
    thisP->f44 = 12;
    if (start->x > 0.0f) {
        thisP->vel.x = -1.0f;
        thisP->vel.y = 0.0f;
        thisP->vel.z = 0.0f;
        thisP->rot.y = -90.0f;
    } else {
        thisP->vel.x = 1.0f;
        thisP->vel.y = 0.0f;
        thisP->vel.z = 0.0f;
        thisP->rot.y = 90.0f;
    }
    PSVECNormalize(&thisP->vel, &thisP->vel);
    fn_1_220EC(&thisP->mdl.m, &thisP->rot);
    fn_1_2205C(&thisP->mdl.m, &thisP->pos);
    SET_CB(thisP->cb, lbl_1_data_348);
    fn_1_21F74(&thisP->mdl.m, 1);
}
#pragma dont_inline on

INTVEC *fn_1_8094(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 **p = &thisP->data;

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

INTVEC *fn_1_8128(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 **p = &thisP->data;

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

/* ACTORMGR ctor (Game_Setup, size 0xAC): registers bss_14, picks a random 6..29 frame timer,
 * builds 20 slot objects, clears the slot id table and binds three delegates (keys 0..2). */
#pragma dont_inline off
ACTORMGR *fn_1_7994(ACTORMGR *thisP)
{
    s32 i;
    s32 j;
    PTRVEC *volatile vv;
    PTRVEC *v;

    lbl_1_bss_14 = thisP;
    fn_1_1DDC0((OBJBASE *)&thisP->node, 4);
    thisP->node.vtbl = lbl_1_data_384;
    thisP->timer = (s32)(6.0f + (f32)RandMod(0x18));
    thisP->f14 = 0;
    thisP->f18 = 1.0f;
    thisP->f1C = 0.0f;
    __construct_array(thisP->slots, fn_1_91A8, fn_1_911C, 4, 20);
    vv = &thisP->list;
    v = vv;
    v->cap = 0;
    v->size = 0;
    v->data = 0;
    fn_1_1D0F0(&thisP->lis, 0);
    BIND_G(fn_1_933C, &thisP->lis, lbl_1_data_360, 0)
    BIND_G(fn_1_933C, &thisP->lis, lbl_1_data_36C, 1)
    BIND_G(fn_1_933C, &thisP->lis, lbl_1_data_378, 2)
    for (i = 0; i < 20; i++) {
        SLOTOBJ *o = OpNew(0x80);
        SLOTOBJ *n;
        SLOTOBJ *old;

        if (o != 0) {
            SLOTOBJ *self = o;
            s32 k;

            fn_1_235A0(&self->mdl, 0x6E0003);
            self->f34 = 8.333333f;
            self->f38 = 0;
            self->f3C = -1;
            self->f40 = 0;
            self->f44 = 0;
            self->f48 = 1.0f;
            __construct_array(self->ctrls, fn_1_90F0, fn_1_9074, 4, 10);
            self->pos.x = 0.0f;
            self->pos.y = 0.0f;
            self->pos.z = 0.0f;
            self->rot.x = 0.0f;
            self->rot.y = 0.0f;
            self->rot.z = 0.0f;
            for (k = 0; k < 10; k++) {
                SPRFX *e = OpNew(0x40);
                SPRFX *en;
                LNODE *eo;

                if (e != 0) {
                    e = fn_1_6570(e);
                }
                en = e;
                if ((SPRFX *)self->ctrls[k].node != en) {
                    eo = self->ctrls[k].node;
                    if (eo != 0) {
                        eo = ((LNODE * (**)(LNODE *, s32)) eo->vtbl)[2](eo, 1);
                    }
                    self->ctrls[k].node = (LNODE *)en;
                }
            }
            fn_1_222D0(&self->mdl.m, 6);
            fn_1_2205C(&self->mdl.m, &self->pos);
            fn_1_21F3C(&self->mdl.m, 1);
            if (lbl_1_bss_50[0] == 0) {
                lbl_1_data_320 = 0x6E0003;
                lbl_1_bss_50[0] = 1;
            }
            SET_CB(self->cb, lbl_1_data_324);
            fn_1_23858(&self->mdl, (u32 *)&lbl_1_data_320, 1);
            fn_1_23A10(&self->mdl, 0x6E0003, 0.0f, 8.0f, 0x40000001);
            o = self;
        }
        n = o;
        if (thisP->slots[i] != n) {
            old = thisP->slots[i];
            if (old != 0) {
                __destroy_arr(old->ctrls, fn_1_9074, 4, 10);
                fn_1_23730(&old->mdl, 0);
                OpDelete(old);
            }
            thisP->slots[i] = n;
        }
    }
    for (j = 0; j < 10; j++) {
        thisP->slotId[j] = -1;
    }
    return thisP;
}
#pragma dont_inline on

/* ACTORMGR dtor (vtbl data_384[2]): listener, actor list, the 20 slot holders, base node, clears bss_14. */
ACTORMGR *fn_1_81B4(ACTORMGR *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->node.vtbl = lbl_1_data_384;
        fn_1_1D184(&thisP->lis, -1);
        if (&thisP->list != 0) {
            if (&thisP->list != 0) {
                if (&thisP->list != 0) {
                    void ***p = &thisP->list.data;

                    if (*p != 0) {
                        void ***q = &thisP->list.data;
                        void **d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        __destroy_arr(thisP->slots, fn_1_911C, 4, 20);
        fn_1_1DE9C(&thisP->node, 0);
        if (thisP != 0) {
            lbl_1_bss_14 = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* ACTORMGR update (vtbl data_384[3]). */
#pragma dont_inline off
void fn_1_82B0(register ACTORMGR *thisP)
{
    SLOTOBJ **it;
    SLOTOBJ **end;
    s32 i;
    s32 j;
    s32 k;
    s32 cnt;
    s32 side;
    s32 ids[10];
    s32 a;
    s32 b;
    s32 t;
    Vec p;
    register SLOTOBJ *o;
    SLOTOBJ *s;
    SLOTOBJ *tmp;
    STAGEOBJ *stage;
    struct PlayMgr_s *pm;
    f32 f;

    end = (SLOTOBJ **)(thisP->list.data + thisP->list.size);
    for (it = (SLOTOBJ **)thisP->list.data; it != end; it++) {
        o = *it;
        if (fn_1_12D68(&o->cb)) {
            asm {
                mr r3, o
                addi r12, o, 0x74
                bl fn_1_12E3C
                nop
            }
        }
        if (1.0f != o->f48) {
            for (i = 0; i < 10; i++) {
                if (((SPRFX *)o->ctrls[i].node)->active != 0) {
                    f32 mul = o->f48;
                    SPRFX *s1 = (SPRFX *)o->ctrls[i].node;

                    fn_1_6EB0(s1, mul);
                    break;
                }
            }
        }
    }
    end = (SLOTOBJ **)(thisP->list.data + thisP->list.size);
    for (it = (SLOTOBJ **)thisP->list.data; it != end; it++) {
        o = *it;
        if (o->f38 == 0) {
            k = o->f3C;
            if (k != -1) {
                thisP->slotId[k] = -1;
                o->f3C = -1;
                fn_1_91E4(&thisP->list, (void **)it);
            }
        }
    }
    if (0.0f != thisP->f1C) {
        thisP->f18 = thisP->f18 - thisP->f1C;
        if (thisP->f18 < 0.0f) {
            thisP->f18 = 0.0f;
            thisP->f1C = 0.0f;
        }
        end = (SLOTOBJ **)(thisP->list.data + thisP->list.size);
        for (it = (SLOTOBJ **)thisP->list.data; it != end; it++) {
            o = *it;
            f = thisP->f18;
            o->f48 = f;
            fn_1_22298(&o->mdl.m, f);
        }
    }
    if (thisP->f14 != 0) {
        if (thisP->timer > 0) {
            thisP->timer--;
        } else if (thisP->list.size >= 20) {
            thisP->timer = (s32)(30.0f + (f64)RandMod(60));
        } else {
            for (i = 0; i < 20; i++) {
                if (thisP->slots[i]->f38 == 0) {
                    break;
                }
            }
            for (j = 0; j < 10; j++) {
                ids[j] = j;
            }
            for (k = 0; k < 20; k++) {
                a = (s32)RandNext() % 10;
                b = (s32)RandNext() % 10;
                t = ids[a];
                ids[a] = ids[b];
                ids[b] = t;
            }
            stage = (STAGEOBJ *)lbl_1_bss_28[0];
            for (j = 0; j < 10; j++) {
                if (thisP->slotId[j] != -1) {
                    continue;
                }
                if (j == 4 && 0.0f != stage->pos.y) {
                    continue;
                }
                side = (s32)RandNext() % 2;
                thisP->slotId[j] = side;
                p.x = 1300.0f;
                p.y = (f64)((j - 3) * 100);
                p.z = 0.0f;
                if (side == 1) {
                    p.x = p.x * -1.0f;
                }
                s = thisP->slots[i];
                s->pos = p;
                s->f38 = 1;
                s->f3C = j;
                s->f40 = 1;
                s->f34 = 8.333333f;
                s->f44 = 12;
                if (p.x > 0.0f) {
                    s->vel.x = -1.0f;
                    s->vel.y = 0.0f;
                    s->vel.z = 0.0f;
                    s->rot.y = -90.0f;
                } else {
                    s->vel.x = 1.0f;
                    s->vel.y = 0.0f;
                    s->vel.z = 0.0f;
                    s->rot.y = 90.0f;
                }
                PSVECNormalize(&s->vel, &s->vel);
                fn_1_220EC(&s->mdl.m, &s->rot);
                fn_1_2205C(&s->mdl.m, &s->pos);
                SET_CB(s->cb, lbl_1_data_348);
                fn_1_21F74(&s->mdl.m, 1);
                tmp = thisP->slots[i];
                fn_1_4CC0((INTVEC *)&thisP->list, (s32 *)(thisP->list.data + thisP->list.size), 1, (s32 *)&tmp);
                break;
            }
            cnt = 0;
            pm = lbl_1_bss_18;
            for (k = 0; k < 3; k++) {
                if (((PLAYMGR *)pm)->f34[k] != 0) {
                    cnt++;
                }
            }
            if (cnt == 1) {
                thisP->timer = RandMod(60);
            } else {
                thisP->timer = (s32)(30.0f + (f64)RandMod(60));
            }
        }
    }
}
#pragma dont_inline on

/* Erases the element at `it` from a pointer vector (shifts the tail down); returns `it`. */
void **fn_1_91E4(PTRVEC *v, void **it)
{
    void **end;
    void **dst;
    void **src;
    void ***pd;
    u32 n;
    void **e0;

    pd = &v->data;
    e0 = *pd + v->size;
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
    v->size = v->size - 1;
    return it;
}

/* ModelRec transparency level. */
void fn_1_22298(MODELREC *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->model, lvl);
}

/* Starts the first actor slot at the left edge for slot id 3 (list entry added at the end). */
#pragma dont_inline off
void fn_1_8DB4(ACTORMGR *thisP)
{
    s32 id = 3;
    Vec p;
    SLOTOBJ *s;
    SLOTOBJ *s0;
    SLOTOBJ *t0;
    SLOTOBJ *t;
    void ***pd;
    void **end;

    thisP->slotId[id] = 0;
    p.x = -1300.0f;
    p.y = (f64)((id - 3) * 100);
    p.z = 0.0f;
    s0 = thisP->slots[0];
    s = s0;
    fn_1_7784(s, &p, id);
    t0 = thisP->slots[0];
    t = t0;
    pd = &thisP->list.data;
    end = *pd + thisP->list.size;
    fn_1_4CC0((INTVEC *)&thisP->list, (s32 *)end, 1, (s32 *)&t);
}
#pragma dont_inline on

/* Object with a flag byte at +0x14 and a float at +0x1C (state enter: clears the flag, sets the float). */
typedef struct FlagObj_s {
    /* 0x00 */ u8 pad0[0x14];
    /* 0x14 */ u8 f14;
    /* 0x15 */ u8 pad15[7];
    /* 0x1C */ f32 f1C;
} FLAGOBJ;

void fn_1_8FD8(FLAGOBJ *thisP)
{
    thisP->f1C = 0.025f;
    thisP->f14 = 0;
}

/* SprFx base dtor (vtbl data_3B8[2]): hook, then the registry node. */
SPRFX *fn_1_8FF4(SPRFX *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.node.vtbl = lbl_1_data_3B8;
        *(void **)((u8 *)thisP + 0x14) = lbl_1_data_3B8 + 0x10;
        fn_1_203A8(&thisP->hook, 0);
        fn_1_1DE9C(&thisP->obj.node, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Delegate holder dtor (vtbl data_410[2]): base vtbl data_124 only. */
void **fn_1_9274(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = lbl_1_data_410;
        if (thisP != 0) {
            *thisP = lbl_1_data_124;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Release of the actor manager base: clears the bss_14 singleton. */
ACTORMGR *fn_1_92E0(ACTORMGR *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_14 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Bound functor call (vtbl data_410[3]): (obj->*cb)(arg). */
void fn_1_93EC(BOUNDOBJ *thisP, s32 arg)
{
    register BOUNDOBJ *ff = thisP;
    volatile s32 a = arg;
    register void *obj = ff->b.obj;

    asm {
        mr r3, obj
        lwz r4, a
        addi r12, ff, 4
        bl fn_1_12E3C
        nop
    }
}

/* Applies a camera pose to Hu3D camera `bit`. */
void fn_1_145CC(CAMVIEW *e, u16 bit)
{
    Hu3DCameraPosSetV(bit, &e->pos, &e->up, &e->target);
}

/* Camera update (vtbl data_444[3]): runs the state callback, then applies camera 1. */
void fn_1_9848(register CAMOBJ *thisP)
{
    if (fn_1_12D68(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0xE8
            bl fn_1_12E3C
            nop
        }
    }
    fn_1_145CC(&thisP->view, 1);
}

/* Camera follow: moves toward `follow` (100 behind in z) at a speed that scales with the distance (at least 3.33). */
void fn_1_9994(CAMOBJ *thisP)
{
    Vec pos;
    Vec tgt;
    Vec d;
    Vec tmp;
    Vec dir;
    Vec goal;
    CAMVIEW *view = &thisP->view;
    f32 speed;
    f32 mag;
    f32 m1;
    f32 m2;

    pos = view->pos;
    tgt = view->target;
    goal = thisP->follow;
    dir.x = 0.0f;
    dir.y = 0.0f;
    dir.z = 0.0f;
    goal.z += 100.0f;
    PSVECSubtract(&goal, &pos, &d);
    mag = PSVECMag(&d);
    speed = 133.33333333333334 * (mag / 1000.0f);
    if (speed < 3.3333333333333335) {
        speed = 3.3333333f;
    }
    m1 = PSVECMag(&d);
    if (0.0f != m1) {
        m2 = PSVECMag(&d);
        if (m2 > speed) {
            PSVECNormalize(&d, &dir);
            PSVECScale(&dir, &tmp, speed);
            PSVECAdd(&pos, &tmp, &pos);
        } else {
            pos.x = goal.x;
            pos.y = goal.y;
            pos.z = goal.z;
        }
        tgt.x = pos.x;
        tgt.y = pos.y;
        tgt.z = pos.z;
        tgt.z -= 100.0f;
        view->pos.x = pos.x;
        view->pos.y = pos.y;
        view->pos.z = pos.z;
        view->target.x = tgt.x;
        view->target.y = tgt.y;
        view->target.z = tgt.z;
    }
}

void fn_1_98A4(CAMOBJ *thisP)
{
    fn_1_9994(thisP);
}

/* ===== Job r1p7 ===== */

/* Camera state enter (data_420[2]): msg payload 3 = chase from far at y 550 with flag set, else y 270. */
void fn_1_98CC(CAMOBJ *thisP, STATEMSG *msg)
{
    s32 kind = *msg->arg;
    Vec *unused = &thisP->view.pos;

    thisP->follow.x = 0.0f;
    thisP->follow.y = 0.0f;
    thisP->follow.z = 1800.0f;
    if (kind == 3) {
        thisP->follow.y = 550.0f;
        thisP->f10 = 1;
    } else {
        thisP->follow.y = 270.0f;
        thisP->f10 = 0;
    }
    SET_CB(thisP->cb, lbl_1_data_438);
}

/* Camera: eases the view position and target towards the saved ones by factor t. */
void fn_1_9BD4(CAMOBJ *thisP, f32 t)
{
    CAMVIEW *v;
    Vec *q;
    Vec *p;

    v = &thisP->view;
    p = &v->pos;
    q = &v->target;

    p->x = p->x + t * (v->savedPos.x - p->x);
    p->y = p->y + t * (v->savedPos.y - p->y);
    p->z = p->z + t * (v->savedPos.z - p->z);
    q->x = q->x + t * (v->savedTarget.x - q->x);
    q->y = q->y + t * (v->savedTarget.y - q->y);
    q->z = q->z + t * (v->savedTarget.z - q->z);
}

/* Camera dtor (data_444[2]). */
CAMOBJ *fn_1_9CC8(CAMOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.node.vtbl = lbl_1_data_444;
        fn_1_1D184(&thisP->lis, -1);
        fn_1_1DE9C(&thisP->obj.node, 0);
        if (thisP != 0) {
            lbl_1_bss_10 = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Releases the bss_10 singleton and deletes. */
void *fn_1_9D50(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_10 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Delegate call: runs the bound member function on the bound object (BOUNDOBJ at this). */
void fn_1_9E5C(BOUNDOBJ *f, s32 arg)
{
    register BOUNDOBJ *ff = f;
    volatile s32 a = arg;
    register void *obj = ff->b.obj;

    asm {
        mr r3, obj
        lwz r4, a
        addi r12, ff, 4
        bl fn_1_12E3C
        nop
    }
}

/* Bound-object dtor (data_474[2]). */
void *fn_1_9EA8(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_474;
        if (thisP != 0) {
            *(void **)thisP = lbl_1_data_124;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Memory card dtor (data_4B8[2]): closes the card, frees the context vector, kills both listeners, clears bss_4C. */
MCOBJ *fn_1_A308(MCOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.node.vtbl = lbl_1_data_4B8;
        HuMCClose();
        if (&thisP->ctxs != 0) {
            if (&thisP->ctxs != 0) {
                if (&thisP->ctxs != 0) {
                    s16 **p2 = &thisP->ctxs.data;

                    if (*p2 != 0) {
                        s16 **p3 = &thisP->ctxs.data;
                        s16 *d = *p3;

                        OpDelete(d);
                    }
                }
            }
        }
        fn_1_1D184(&thisP->lisB, -1);
        fn_1_1D184(&thisP->lisA, -1);
        fn_1_1DE9C(&thisP->obj.node, 0);
        if (thisP != 0) {
            lbl_1_bss_4C = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Memory card update (data_4B8[3]). */
void fn_1_A4CC(register MCOBJ *thisP)
{
    if (fn_1_12D68(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x30
            bl fn_1_12E3C
            nop
        }
    }
    if (thisP->f18 > 0) {
        thisP->f18--;
    } else {
        thisP->f1C = 1;
    }
}

/* Memory card response handed to the listener callbacks. */
typedef struct McCtx_s {
    /* 0x0 */ s16 a;
    /* 0x2 */ u8 pad2[2];
    /* 0x4 */ s16 b;
    /* 0x6 */ u8 pad6[2];
    /* 0x8 */ s16 *p;
} MCCTX;

/* Memory card callback: when the card state and the button agree, posts event 1 with payload 0/1 from the response. */
void fn_1_A3FC(MCCTX *ctx)
{
    s32 payload;

    if (ctx->a == 0 && ctx->b != 0) {
        payload = 0;
        if (((HuMCProbe(0) == 0 || HuMCProbe(1) == 0) && HuMCButtonGet() != 0) || HuMCButtonGet() == 0) {
            switch (ctx->p[0]) {
            case 0:
                payload = 0;
                break;
            case 1:
                payload = 1;
                break;
            }
            fn_1_189E8(1, 0, &payload, 0.0f);
        }
    }
}

/* Memory card state (data_488[2]): once the type-2 player's f46 is 0, starts listening on the first context. */
void fn_1_A540(MCOBJ *thisP)
{
    PLAYMGR *m1 = lbl_1_bss_18;
    PLAYMGR *m2 = m1;
    PLAYMGR *m3 = m2;

    if ((f32)m3->f46 == lbl_1_rodata_2E4) {
        s16 **pd = &thisP->ctxs.data;
        s16 *d = *pd;
        s16 *d2 = d;

        HuMCListenerCreate(d2[0], (void *)fn_1_A3FC, (u8)thisP->padNo);
    }
}

/* Memory card state (data_494[2]): closes session, selection window and listener. */
void fn_1_A5E0(void)
{
    HuMCSessionClose();
    HuMCSelWinKill();
    HuMCListenerKill();
}

/* Memory card state (data_4A0[2]): once f1C is set, restarts the countdown at 18 frames. */
void fn_1_A608(MCOBJ *thisP)
{
    if (thisP->f1C != 0) {
        thisP->f18 = 18;
        thisP->f1C = 0;
    }
}

/* Bound-object dtor (data_500[2]). */
void *fn_1_A628(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_500;
        if (thisP != 0) {
            *(void **)thisP = lbl_1_data_124;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Releases the bss_10 singleton and deletes. */
void *fn_1_A694(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_10 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Delegate call (data_500[3]). */
void fn_1_A7A0(BOUNDOBJ *f, s32 arg)
{
    register BOUNDOBJ *ff = f;
    volatile s32 a = arg;
    register void *obj = ff->b.obj;

    asm {
        mr r3, obj
        lwz r4, a
        addi r12, ff, 4
        bl fn_1_12E3C
        nop
    }
}

/* Stage object dtor (data_594[2]): kills both listeners and both model records, clears bss_28. */
STAGEOBJ *fn_1_ACD4(STAGEOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.node.vtbl = lbl_1_data_594;
        fn_1_1D184(&thisP->lisB, -1);
        fn_1_1D184(&thisP->lisA, -1);
        if (&thisP->wall != 0) {
            MODELREC *w = thisP->wall;

            if (w != 0) {
                if (w != 0) {
                    fn_1_21EF4(w, -1);
                }
                OpDelete(w);
            }
        }
        if (&thisP->floor != 0) {
            MODELREC *f = thisP->floor;

            if (f != 0) {
                if (f != 0) {
                    fn_1_21EF4(f, -1);
                }
                OpDelete(f);
            }
        }
        fn_1_1DE9C(&thisP->obj.node, 0);
        if (thisP != 0) {
            lbl_1_bss_28[0] = 0;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Stage object update (data_594[3]): runs the state callback; once the stage has stopped (dir.y == 0) stops both sounds. */
void fn_1_ADE0(register STAGEOBJ *thisP)
{
    if (fn_1_12D68(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x4C
            bl fn_1_12E3C
            nop
        }
    }
    if (0.0f == thisP->dir.y) {
        if (thisP->n2C != -1) {
            HuAudFXStop(thisP->n2C);
            thisP->n2C = -1;
        }
        if (thisP->n30 != -1) {
            HuAudFXStop(thisP->n30);
            thisP->n30 = -1;
        }
    }
}

/* Stage rising state (data_558[2]): moves up by dir * speed; at y >= 0 snaps to 0, stops and switches to data_540. */
void fn_1_AE7C(STAGEOBJ *thisP)
{
    f32 speed = thisP->f28;
    Vec step;
    MODELREC *m1;
    MODELREC *m2;

    PSVECScale(&thisP->dir, &step, speed);
    PSVECAdd(&thisP->pos, &step, &thisP->pos);
    if (thisP->pos.y >= 0.0f) {
        thisP->pos.y = 0.0f;
        thisP->dir.x = 0.0f;
        thisP->dir.y = 0.0f;
        thisP->dir.z = 0.0f;
        SET_CB(thisP->cb, lbl_1_data_540);
    }
    m1 = thisP->floor;
    fn_1_2205C(m1, &thisP->pos);
    m2 = thisP->wall;
    fn_1_2205C(m2, &thisP->pos);
}

/* Stage moving state (data_564[2]): while dir.y is nonzero moves by dir * speed, clamped to y in [-400, 500]. */
void fn_1_AF9C(STAGEOBJ *thisP)
{
    f32 speed;
    Vec step;
    MODELREC *m1;
    MODELREC *m2;

    if (0.0f != thisP->dir.y) {
        speed = thisP->f28;
        PSVECScale(&thisP->dir, &step, speed);
        PSVECAdd(&thisP->pos, &step, &thisP->pos);
        if (thisP->pos.y < -400.0f) {
            thisP->pos.y = -400.0f;
            thisP->dir.x = 0.0f;
            thisP->dir.y = 0.0f;
            thisP->dir.z = 0.0f;
        } else if (thisP->pos.y > 500.0f) {
            thisP->pos.y = 500.0f;
            thisP->dir.x = 0.0f;
            thisP->dir.y = 0.0f;
            thisP->dir.z = 0.0f;
        }
        m1 = thisP->floor;
        fn_1_2205C(m1, &thisP->pos);
        m2 = thisP->wall;
        fn_1_2205C(m2, &thisP->pos);
    }
}

/* Stage state (data_57C[2], data_588[2]): returns to y 0 along dir; on arrival stops the sounds, snaps to 0 and
 * switches to data_54C. */
void fn_1_B0F4(STAGEOBJ *thisP)
{
    Vec zero = lbl_1_rodata_314;
    Vec d;
    Vec step;
    f32 speed;
    f32 mag;
    MODELREC *a1, *a2, *a3, *a4, *a5, *a6;

    PSVECSubtract(&thisP->pos, &zero, &d);
    mag = PSVECMag(&d);
    if (mag < thisP->f28) {
        if (thisP->n2C != -1) {
            HuAudFXStop(thisP->n2C);
            thisP->n2C = -1;
        }
        if (thisP->n30 != -1) {
            HuAudFXStop(thisP->n30);
            thisP->n30 = -1;
        }
        thisP->pos.y = 0.0f;
        SET_CB(thisP->cb, lbl_1_data_54C);
        a1 = thisP->floor;
        fn_1_2205C(a1, &thisP->pos);
        a2 = thisP->wall;
        fn_1_2205C(a2, &thisP->pos);
        a3 = thisP->floor;
        fn_1_2205C(a3, &thisP->pos);
        a4 = thisP->wall;
        fn_1_2205C(a4, &thisP->pos);
    } else {
        speed = thisP->f28;
        PSVECScale(&thisP->dir, &step, speed);
        PSVECAdd(&thisP->pos, &step, &thisP->pos);
        a5 = thisP->floor;
        fn_1_2205C(a5, &thisP->pos);
        a6 = thisP->wall;
        fn_1_2205C(a6, &thisP->pos);
    }
}

/* Stage state enter (data_510[2]): starts the rising sound and switches to data_558. */
void fn_1_B294(STAGEOBJ *thisP)
{
    thisP->n2C = HuAudFXPlay(lbl_1_rodata_2F0[0]);
    SET_CB(thisP->cb, lbl_1_data_558);
}

/* Stage state enter (data_51C[2]): switches to data_564. */
void fn_1_B308(STAGEOBJ *thisP)
{
    SET_CB(thisP->cb, lbl_1_data_564);
}

/* Stage state (data_528[2]): moves back towards y 0 along dir. */
void fn_1_B34C(STAGEOBJ *thisP)
{
    Vec origin = lbl_1_rodata_320;
    Vec d;
    f32 mag;
    MODELREC *a1, *a2;

    PSVECSubtract(&origin, &thisP->pos, &d);
    mag = PSVECMag(&d);
    if (mag <= thisP->f28) {
        thisP->pos.y = 0.0f;
        SET_CB(thisP->cb, lbl_1_data_570);
        a1 = thisP->floor;
        fn_1_2205C(a1, &thisP->pos);
        a2 = thisP->wall;
        fn_1_2205C(a2, &thisP->pos);
    } else if (thisP->pos.y > origin.y) {
        thisP->dir.y = -1.0f;
        SET_CB(thisP->cb, lbl_1_data_57C);
        if (thisP->n2C != -1) {
            HuAudFXStop(thisP->n2C);
            thisP->n2C = -1;
        }
        thisP->n30 = HuAudFXPlay(lbl_1_rodata_2F0[1]);
    } else if (thisP->pos.y < origin.y) {
        thisP->dir.y = 1.0f;
        SET_CB(thisP->cb, lbl_1_data_588);
        if (thisP->n30 != -1) {
            HuAudFXStop(thisP->n30);
            thisP->n30 = -1;
        }
        thisP->n2C = HuAudFXPlay(lbl_1_rodata_2F0[0]);
    }
}

/* Stage message handler (data_534[2]): payload 0 raises the stage (until y 500), otherwise lowers it (until y -400);
 * only while the memory card object is idle (f1C). */
void fn_1_B560(STAGEOBJ *thisP, STATEMSG *msg)
{
    s32 kind;
    MCOBJ *m1 = lbl_1_bss_4C;
    MCOBJ *m2 = m1;
    MCOBJ *mc = m2;

    if (mc->f1C != 0) {
        kind = *msg->arg;
        if (kind == 0) {
            if (thisP->pos.y >= 500.0f) {
                return;
            }
            thisP->dir.y = 1.0f;
            if (thisP->n30 != -1) {
                HuAudFXStop(thisP->n30);
                thisP->n30 = -1;
            }
            thisP->n2C = HuAudFXPlay(lbl_1_rodata_2F0[0]);
        } else {
            if (thisP->pos.y <= -400.0f) {
                return;
            }
            thisP->dir.y = -1.0f;
            if (thisP->n2C != -1) {
                HuAudFXStop(thisP->n2C);
                thisP->n2C = -1;
            }
            thisP->n30 = HuAudFXPlay(lbl_1_rodata_2F0[1]);
        }
        PSVECNormalize(&thisP->dir, &thisP->dir);
    }
}

/* Owner of one model record (pointer at +0): kills and frees it, then deletes itself. */
void *fn_1_B68C(MODELREC **thisP, s16 del)
{
    if (thisP != 0) {
        MODELREC *r = *thisP;

        if (r != 0) {
            if (r != 0) {
                fn_1_21EF4(r, -1);
            }
            OpDelete(r);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Releases the bss_28 singleton and deletes. */
void *fn_1_B708(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_28[0] = 0;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Bound-object dtor (data_5A4[2]). */
void *fn_1_B814(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_5A4;
        if (thisP != 0) {
            *(void **)thisP = lbl_1_data_124;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Delegate call (data_5A4[3]). */
void fn_1_B880(BOUNDOBJ *f, s32 arg)
{
    register BOUNDOBJ *ff = f;
    volatile s32 a = arg;
    register void *obj = ff->b.obj;

    asm {
        mr r3, obj
        lwz r4, a
        addi r12, ff, 4
        bl fn_1_12E3C
        nop
    }
}

/* Creates the controller of GwPlayerConf slot idx for an owner: a COM brain (0x40 bytes, also flags the owner) or a
 * human one (0x24 bytes). */
void *fn_1_B8CC(s32 *owner, s32 idx)
{
    if (GwPlayerConf[idx].iscom != 0) {
        void *p;

        owner[0x54 / 4] = 1;
        p = OpNew(0x40);
        if (p != 0) {
            p = fn_1_3BBC(p, (s32)owner, GwPlayerConf[idx].dif);
        }
        return p;
    } else {
        void *p = OpNew(0x24);

        if (p != 0) {
            p = fn_1_25BC(p, (s32)owner);
        }
        return p;
    }
}

/* One entry kill call: fn(id, motion). */
typedef struct KillFn_s {
    /* 0x0 */ void (*fn)(s16, u32);
    /* 0x4 */ s16 id;
} KILLFN;

/* Calls f->fn(f->id, motion) for every cached motion in [it, last). */
void (*M720AnimVec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}
void fn_1_1726C(MOTENT *it, MOTENT *volatile last, KILLFN *f)
{
    volatile s32 mot;
    s16 id;

    for (; it != last; it++) {
        mot = it->mot;
        id = (s16)(s32)f->id;
        f->fn(id, mot);
    }
}

/* std::vector<MotEnt>::insert(pos, n, value) from the MSL headers. */
void fn_1_172E4(MOTVEC *v, void *posp, u32 n, void *valp)
{
    MOTENT *pos = posp;
    MOTENT *val = valp;
    MOTENT *end;
    MOTENT *old;
    MOTENT *nbuf;
    MOTENT *p;
    MOTENT *q;
    MOTVEC tmp;
    s32 after;
    u32 cap;
    u32 newCount;
    u32 k;
    u32 maxn;

    if (n == 0) {
        return;
    }
    maxn = 0x1FFFFFFF;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_144C);
        fn_800F6464();
    }
    if (v->count + n <= (u32)v->cap) {
        end = (MOTENT *)v->data + v->count;
        after = end - pos;
        if (n > (u32)after) {
            p = end;
            k = n;
            while (k > (u32)after) {
                p->key = val->key;
                p->mot = val->mot;
                p++;
                k--;
                v->count++;
            }
            for (q = pos; q < end; q++) {
                p->key = q->key;
                p->mot = q->mot;
                p++;
                v->count++;
            }
            for (p = pos, k = after; k != 0; k--) {
                p->key = val->key;
                p->mot = val->mot;
                p++;
            }
        } else {
            p = end;
            for (q = end - n; q < end; q++) {
                p->key = q->key;
                p->mot = q->mot;
                p++;
                v->count++;
            }
            if (end - (after - n) <= val && val < end) {
                val += n;
            }
            p = end;
            q = pos + (after - n);
            while (q > pos) {
                --q;
                --p;
                p->key = q->key;
                p->mot = q->mot;
            }
            for (p = pos, k = n; k != 0; k--) {
                p->key = val->key;
                p->mot = val->mot;
                p++;
            }
        }
    } else {
        old = v->data;
        newCount = v->count + n;
        tmp.cap = 0;
        tmp.count = 0;
        tmp.data = NULL;
        cap = (v->cap != 0) ? (u32)v->cap : 1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        nbuf = OpNew(cap * 8);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_1469);
            fn_800F6464();
        }
        tmp.data = nbuf;
        tmp.cap = cap;
        p = nbuf;
        for (q = old; q < pos; q++) {
            p->key = q->key;
            p->mot = q->mot;
            p++;
            tmp.count++;
        }
        for (k = n; k != 0; k--) {
            p->key = val->key;
            p->mot = val->mot;
            p++;
            tmp.count++;
        }
        for (q = pos; q < old + v->count; q++) {
            p->key = q->key;
            p->mot = q->mot;
            p++;
            tmp.count++;
        }
        {
            s32 t0 = tmp.cap;
            void *t1 = tmp.data;
            s32 t2 = tmp.count;

            tmp.cap = v->cap;
            tmp.data = v->data;
            tmp.count = v->count;
            v->cap = t0;
            v->data = t1;
            v->count = t2;
        }
        fn_1_179A8(&tmp);
        if (tmp.data != 0) {
            OpDelete(tmp.data);
        }
    }
}
/* Motion cache vector dtor. */
MOTVEC *fn_1_1791C(MOTVEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_179A8(v);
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

/* Char model wrapper dtor: kills every cached motion, closes the char motion data and frees the model record. */
CHARMOD *fn_1_169E8(CHARMOD *c, s16 del)
{
    if (c != 0) {
        void (*kill)(s16, u32);
        s16 id;
        KILLFN f;
        KILLFN *pf;
        KILLFN *pf2;
        KILLFN *pf3;
        KILLFN *pf4;
        KILLFN g;
        KILLFN *pg;
        MOTENT **pe;
        MOTENT **pb;
        MOTENT *first;
        MOTENT *last;

        kill = (void (*)(s16, u32))CharMotionKill;
        id = (s16)c->id;
        f.fn = kill;
        pf = &f;
        pf2 = pf;
        f.id = (s16)id;
        pf3 = &f;
        pf4 = &f;
        g = *pf4;
        pg = &g;
        pe = (MOTENT **)&c->motions.data;
        last = *pe + c->motions.count;
        pb = (MOTENT **)&c->motions.data;
        first = *pb;
        fn_1_1726C(first, last, pg);
        CharMotionDataClose((s16)c->id);
        if (&c->motions != 0) {
            if (&c->motions != 0) {
                fn_1_1791C(&c->motions, 0);
            }
        }
        if (c != 0) {
            if (c != 0) {
                fn_1_21EF4(&c->rec, -1);
            }
        }
        if (del > 0) {
            OpDelete(c);
        }
    }
    return c;
}

/* Char object dtor: destroys the char model wrapper at +4. */
CHAROBJ *fn_1_25604(CHAROBJ *p, s16 del)
{
    if (p != 0) {
        fn_1_169E8(&p->ch, 0);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* ===== Slot-0 player object (0x90 bytes, type 2, vtbl data_670): a floating character with two model records ===== */

typedef struct ChrSlot_s {
    /* 0x00 */ LNODE node;
    /* 0x0C */ s32 type;
    /* 0x10 */ CHAROBJ chr; /* slot at +0x10, char model wrapper at +0x14 */
    /* 0x28 */ s32 slot;
    /* 0x2C */ s32 f2C;
    /* 0x30 */ s32 f30;
    /* 0x34 */ s32 charNo;
    /* 0x38 */ u32 curMot;
    /* 0x3C */ Vec pos;
    /* 0x48 */ f32 yaw;
    /* 0x4C */ u8 f4C;
    /* 0x4D */ u8 pad4D[7];
    /* 0x54 */ s32 f54;
    /* 0x58 */ f32 spin;
    /* 0x5C */ u8 flag;
    /* 0x5D */ u8 pad5D[3];
    /* 0x60 */ s32 cnt;
    /* 0x64 */ s32 sel;
    /* 0x68 */ MODEL2 *mdlA;
    /* 0x6C */ MODEL2 *mdlB;
    /* 0x70 */ CTRLIN *ctrl;
    /* 0x74 */ LISTENER lisA;
    /* 0x7C */ LISTENER lisB;
    /* 0x84 */ PTMF cb;
} CHRSLOT;

/* Plays char motion `mot` (looping when flags has 0x40000001) unless it is already the current one. */
#define PLAY_MOT(o, m, flg) \
    if ((o)->curMot != (m)) { \
        fn_1_16D58(&(o)->chr.ch, (m), 8.0f, 0.0f, (flg)); \
        (o)->curMot = (m); \
    }

extern f32 lbl_1_rodata_39C;
extern f32 lbl_1_rodata_3A0;
extern f32 lbl_1_rodata_3A4;
extern f32 lbl_1_rodata_3A8;
extern f32 lbl_1_rodata_3AC;
extern u32 lbl_1_rodata_330[5];
extern Vec lbl_1_rodata_380;
extern Vec lbl_1_rodata_38C;

/* Replaces the model record in *slot with a fresh MODEL2 (kills the old one). */
#define NEW_MODEL2(slot, id) \
    { \
        MODEL2 *nm = OpNew(0x10); \
        MODEL2 *nm2; \
        if (nm != 0) { \
            nm = fn_1_235A0(nm, (id)); \
        } \
        nm2 = nm; \
        if ((slot) != nm2) { \
            fn_1_23730((slot), 1); \
            (slot) = nm2; \
        } \
    }

/* Slot-0 player ctor: char model, two decoration models, controller (COM brain or human) and the intro state. */
CHRSLOT *fn_1_B99C(CHRSLOT *thisP, s32 idx, s32 order)
{
    s32 savedIdx = idx;
    void *ctrl;
    CTRLIN *nc;
    MODEL2 *t;
    Vec v;
    s16 m0;
    s16 m1;
    s16 m2;
    MODELREC *r;

    fn_1_1DDC0((OBJBASE *)&thisP->node, 2);
    fn_1_2559C(&thisP->chr, order, 3);
    thisP->node.vtbl = lbl_1_data_670;
    thisP->slot = order;
    thisP->f2C = savedIdx;
    thisP->curMot = -1;
    thisP->f4C = 0;
    thisP->f54 = 0;
    thisP->spin = lbl_1_rodata_398;
    thisP->flag = 0;
    thisP->mdlA = 0;
    thisP->mdlB = 0;
    thisP->ctrl = 0;
    fn_1_1D0F0(&thisP->lisA, 0);
    fn_1_1D0F0(&thisP->lisB, 1);
    BIND_G(fn_1_D170, &thisP->lisA, lbl_1_data_5B8, 0)
    BIND_G(fn_1_D170, &thisP->lisA, lbl_1_data_5C4, 1)
    BIND_G(fn_1_D170, &thisP->lisA, lbl_1_data_5D0, 2)
    BIND_G(fn_1_D170, &thisP->lisA, lbl_1_data_5DC, 3)
    BIND_G(fn_1_D170, &thisP->lisA, lbl_1_data_5E8, 4)
    BIND_G(fn_1_D170, &thisP->lisB, lbl_1_data_5F4, 0)
    fn_1_16BD0(&thisP->chr.ch, lbl_1_rodata_330, 5);
    if (GwPlayerConf[order].iscom != 0) {
        void *p;

        thisP->f54 = 1;
        p = OpNew(0x40);
        if (p != 0) {
            p = fn_1_3BBC(p, (s32)thisP, GwPlayerConf[order].dif);
        }
        ctrl = p;
    } else {
        void *p = OpNew(0x24);

        if (p != 0) {
            p = fn_1_25BC(p, (s32)thisP);
        }
        ctrl = p;
    }
    nc = ctrl;
    if (thisP->ctrl != nc) {
        CTRLIN *old = thisP->ctrl;

        if (old != 0) {
            old = old->vtbl->dtor(old, 1);
        }
        thisP->ctrl = nc;
    }
    thisP->charNo = fn_1_256CC((INSLOT *)&thisP->chr);
    r = &thisP->chr.ch.rec;
    m0 = r->model;
    m1 = m0;
    m2 = m1;
    thisP->f30 = m2;
    thisP->pos.x = lbl_1_rodata_39C;
    thisP->pos.y = lbl_1_rodata_3A0;
    thisP->pos.z = lbl_1_rodata_398;
    thisP->yaw = lbl_1_rodata_3A4;
    v = thisP->pos;
    v.x = lbl_1_rodata_3A8;
    fn_1_2205C(&thisP->chr.ch.rec, &v);
    fn_1_2217C(&thisP->chr.ch.rec, thisP->yaw);
    NEW_MODEL2(thisP->mdlA, 0x6E0004)
    t = thisP->mdlA;
    fn_1_222D0(&t->m, 4);
    t = thisP->mdlA;
    fn_1_21F3C(&t->m, 0x40000001);
    v = lbl_1_rodata_380;
    PSVECAdd(&thisP->pos, &v, &v);
    t = thisP->mdlA;
    fn_1_2205C(&t->m, &v);
    NEW_MODEL2(thisP->mdlB, 0x6E0006)
    t = thisP->mdlB;
    fn_1_222D0(&t->m, 4);
    t = thisP->mdlB;
    fn_1_21F3C(&t->m, 0x40000001);
    t = thisP->mdlB;
    fn_1_21F3C(&t->m, 0x40000002);
    v = lbl_1_rodata_38C;
    v.y = lbl_1_rodata_344[thisP->charNo];
    PSVECAdd(&thisP->pos, &v, &v);
    t = thisP->mdlB;
    fn_1_2205C(&t->m, &v);
    t = thisP->mdlB;
    fn_1_2217C(&t->m, thisP->yaw);
    thisP->sel = -1;
    Hu3DModelShadowSet((s16)thisP->f30);
    fn_1_222D0(&thisP->chr.ch.rec, 4);
    SET_CB(thisP->cb, lbl_1_data_600);
    fn_1_C2D4((CHARACT *)thisP, 0xB00000, 1, lbl_1_rodata_3AC);
    return thisP;
}

/* Slot-0 player dtor (data_670[2]). */
CHRSLOT *fn_1_C1E0(CHRSLOT *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->node.vtbl = lbl_1_data_670;
        fn_1_1D184(&thisP->lisB, -1);
        fn_1_1D184(&thisP->lisA, -1);
        if (&thisP->ctrl != 0) {
            VOBJ *c = (VOBJ *)thisP->ctrl;

            if (c != 0) {
                c = c->vtbl->dtor(c, 1);
            }
        }
        if (&thisP->mdlB != 0) {
            fn_1_23730(thisP->mdlB, 1);
        }
        if (&thisP->mdlA != 0) {
            fn_1_23730(thisP->mdlA, 1);
        }
        fn_1_25604(&thisP->chr, 0);
        fn_1_1DE9C(&thisP->node, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Slot-0 player update (data_670[3]): runs the state callback, spins the figure and hovers the model records around it. */
void fn_1_C364(register CHRSLOT *thisP)
{
    Vec off;
    Vec sum;
    Vec p20;
    Vec v14;
    Vec v8;
    MODEL2 *a;
    MODEL2 *b;
    MODEL2 *c;

    if (fn_1_12D68(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x84
            bl fn_1_12E3C
            nop
        }
    }
    off = lbl_1_rodata_3B0;
    thisP->spin += 1.5;
    if (thisP->spin >= 360.0f) {
        thisP->spin -= 360.0f;
    }
    off.y = 100.0 * (0.2 * sin(3.141592653589793 * thisP->spin / 180.0));
    PSVECAdd(&thisP->pos, &off, &sum);
    fn_1_2217C(&thisP->chr.ch.rec, thisP->yaw);
    p20 = sum;
    p20.x -= 30.000002f;
    fn_1_2205C(&thisP->chr.ch.rec, &p20);
    v14 = lbl_1_rodata_3BC;
    PSVECAdd(&sum, &v14, &v14);
    a = thisP->mdlA;
    fn_1_2205C(&a->m, &v14);
    if (thisP->cnt >= 0) {
        thisP->cnt--;
    } else {
        b = thisP->mdlB;
        fn_1_21F3C(&b->m, 0x40000002);
    }
    v8 = lbl_1_rodata_3C8;
    v8.y = lbl_1_rodata_344[thisP->charNo];
    PSVECAdd(&sum, &v8, &v8);
    c = thisP->mdlB;
    fn_1_2205C(&c->m, &v8);
}

/* Slot-0 player state (data_640[2]): slides in along +x at 6.67 per frame; at x >= -800 clamps and switches to data_60C. */
void fn_1_C5AC(CHRSLOT *thisP)
{
    thisP->pos.x += 6.666666666666667;
    if (thisP->pos.x >= -800.0f) {
        thisP->pos.x = -800.0f;
        SET_CB(thisP->cb, lbl_1_data_60C);
    }
}

/* Resets a controller input source (same as fn_1_2544). */
void fn_1_240C(CTRLIN *thisP)
{
    thisP->f4 = 0.0f;
    thisP->f8 = 0.0f;
    thisP->n10 = 0;
    thisP->fC = 0.0f;
    thisP->vtbl->update(thisP, &thisP->f4);
}

/* Slot-0 player state (data_64C[2]): clears the controller; once the 0xAA007B motion ends goes back to motion 0xB00000. */
void fn_1_C638(CHRSLOT *thisP)
{
    CTRLIN *c2;
    CTRLIN *c1 = thisP->ctrl;

    c2 = c1;
    fn_1_240C(c2);
    if (thisP->curMot == 0xAA007B) {
        if (CharMotionEndCheck((s16)thisP->charNo)) {
            PLAY_MOT(thisP, 0xB00000, 0x40000001)
        }
    }
}

/* Slot-0 player state (data_658[2]): walks to x = 0 at 6.67 per frame, then idles (motion 0xB00001) and switches to data_618. */
void fn_1_C6E8(CHRSLOT *thisP)
{
    f32 d;
    f32 dx;
    f64 a;
    f64 b;

    dx = -thisP->pos.x;
    a = __fabs(dx);
    b = a;
    d = b;

    if (d >= 10.0) {
        thisP->pos.x += 10.0;
    } else {
        thisP->pos.x = 0.0f;
        PLAY_MOT(thisP, 0xB00001, 0x40000001)
        SET_CB(thisP->cb, lbl_1_data_618);
    }
}

/* Slot-0 player state (data_664[2]): idle motion 0xB00001 and switch to data_624. */
void fn_1_C830(CHRSLOT *thisP)
{
    PLAY_MOT(thisP, 0xB00001, 0x40000001)
    SET_CB(thisP->cb, lbl_1_data_624);
}

/* Slot-0 player state (data_618[2], data_624[2]): turns to face the camera; when done sets the flag and idles. */
void fn_1_C8DC(CHRSLOT *thisP)
{
    CAMOBJ *cam;
    CAMOBJ *c0;
    CAMOBJ *c1;
    Vec target;
    Vec diff;
    Vec camPos;
    f32 yaw;

    c0 = lbl_1_bss_10;
    c1 = c0;
    cam = c1;
    fn_1_9CAC(&camPos, cam);
    target.x = camPos.x;
    target.y = camPos.y;
    target.z = camPos.z;
    PSVECSubtract(&target, &thisP->pos, &diff);
    yaw = fn_1_CCF8(&diff);
    if ((u8)fn_1_CD50(&thisP->yaw, &yaw, (f32 *)&lbl_1_data_630)) {
        thisP->flag = 1;
        SET_CB(thisP->cb, lbl_1_data_634);
        PLAY_MOT(thisP, 0xB00000, 0x40000001)
    }
}

/* Slot-0 player state (data_5B8[2]): switches to data_640. */
void fn_1_CA14(CHRSLOT *thisP)
{
    SET_CB(thisP->cb, lbl_1_data_640);
}

/* Slot-0 player state (data_5C4[2]): switches to data_64C. */
void fn_1_CA58(CHRSLOT *thisP)
{
    SET_CB(thisP->cb, lbl_1_data_64C);
}

/* Slot-0 player message handler (data_5DC[2]): payload 3 -> data_658, otherwise data_664. */
void fn_1_CAA8(CHRSLOT *thisP, STATEMSG *msg)
{
    s32 kind = *msg->arg;

    if (kind == 3) {
        SET_CB(thisP->cb, lbl_1_data_658);
    } else {
        SET_CB(thisP->cb, lbl_1_data_664);
    }
}

/* Slot-0 player message handler (data_5E8[2]): payload 3 = won (motion 0xB0001F, registers as winner), else lost (0xAA0031). */
void fn_1_CB40(CHRSLOT *thisP, STATEMSG *msg)
{
    s32 kind = *msg->arg;

    if (kind == 3) {
        PLAY_MOT(thisP, 0xB0001F, 0)
        GameShell_WinnerAdd(thisP->slot);
    } else {
        PLAY_MOT(thisP, 0xAA0031, 0)
    }
}

/* Slot-0 player message handler (data_5F4[2]): while the memory card object is idle, a new selection restarts the
 * 19 frame countdown, hides model B and plays motion 0xAA007B. */
void fn_1_CC28(CHRSLOT *thisP, STATEMSG *msg)
{
    MCOBJ *m1 = lbl_1_bss_4C;
    MCOBJ *m2 = m1;
    MCOBJ *mc = m2;
    s32 v;
    MODEL2 *b;

    if (mc->f1C != 0) {
        v = *msg->arg;
        if (thisP->sel != v) {
            thisP->sel = v;
            thisP->cnt = 0x13;
            b = thisP->mdlB;
            fn_1_21F74(&b->m, 0x40000002);
            PLAY_MOT(thisP, 0xAA007B, 0)
        }
    }
}

/* ===== Scenery objects, sort helpers and misc ===== */

/* Holder of one controller: deletes it through its vtable, then itself. */
CTRLHOLDER *fn_1_D09C(CTRLHOLDER *thisP, s16 del)
{
    if (thisP != 0) {
        CTRLIN *c = thisP->ctrl;

        if (c != 0) {
            c = c->vtbl->dtor(c, 1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Holder of one model wrapper: deletes it (MODEL2 dtor), then itself. */
void *fn_1_D118(MODEL2 **p, s16 del)
{
    if (p != 0) {
        fn_1_23730(*p, 1);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* Bound-object dtor (data_680[2]). */
void *fn_1_D220(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_680;
        if (thisP != 0) {
            *(void **)thisP = lbl_1_data_124;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Delegate call (data_680[3]). */
void fn_1_D28C(BOUNDOBJ *f, s32 arg)
{
    register BOUNDOBJ *ff = f;
    volatile s32 a = arg;
    register void *obj = ff->b.obj;

    asm {
        mr r3, obj
        lwz r4, a
        addi r12, ff, 4
        bl fn_1_12E3C
        nop
    }
}

/* Model record owner: kills the model (-1), deletes itself. */
MODELREC *fn_1_D51C(MODELREC *r, s16 del)
{
    if (r != 0) {
        if (r != 0) {
            fn_1_21EF4(r, -1);
        }
        if (del > 0) {
            OpDelete(r);
        }
    }
    return r;
}

/* Scenery dtor (data_6C8[7], bobbing one). */
SCENERY *fn_1_D57C(SCENERY *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_6C8;
        thisP->obj.node.vtbl = &lbl_1_data_6C8[8];
        fn_1_1DE9C(&thisP->obj.node, 0);
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_21EF4(&thisP->rec, -1);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Scenery update (data_6C8[6]): runs the state delegate. */
void fn_1_D60C(register SCENERY *thisP)
{
    if (fn_1_12D68(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x34
            bl fn_1_12E3C
            nop
        }
    }
}

/* Bobbing scenery state (data_690[2]): advances the phase 1.5 degrees (wraps at 360) and bobs y on a sine. */
void fn_1_D658(SCENERY *thisP)
{
    thisP->phase += 0.5;
    if (thisP->phase >= 360.0f) {
        thisP->phase -= 360.0f;
    }
    thisP->pos.y = 100.0 * (5.0 * sin(3.141592653589793 * thisP->phase / 180.0));
    fn_1_2205C(&thisP->rec, &thisP->pos);
    fn_1_220EC(&thisP->rec, &thisP->rot);
}

/* Scenery dtor (data_6A8[7], circling one). */
SCENERY *fn_1_D944(SCENERY *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_6A8;
        thisP->obj.node.vtbl = &lbl_1_data_6A8[8];
        fn_1_1DE9C(&thisP->obj.node, 0);
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_21EF4(&thisP->rec, -1);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Scenery update (data_6A8[6]): runs the state delegate. */
void fn_1_D9D4(register SCENERY *thisP)
{
    if (fn_1_12D68(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x34
            bl fn_1_12E3C
            nop
        }
    }
}

/* Circling scenery state (data_69C[2]): phase advances 1.5 degrees; x on a sine, z on a cosine, yaw follows the phase. */
void fn_1_DA20(SCENERY *thisP)
{
    thisP->phase += 0.5;
    if (thisP->phase >= 360.0f) {
        thisP->phase -= 360.0f;
    }
    thisP->pos.x = 100.0 * (5.0 * sin(3.141592653589793 * thisP->phase / 180.0));
    thisP->pos.z = 100.0 * cos(3.141592653589793 * thisP->phase / 180.0) - 2000.0;
    thisP->rot.y = 90.0f + thisP->phase;
    fn_1_2205C(&thisP->rec, &thisP->pos);
    fn_1_220EC(&thisP->rec, &thisP->rot);
}

/* Sort helpers: assigns each of n players the key (slot | grp << 16), sorts, then keeps only the low 3 bits. */
void fn_1_DB88(s32 *arr, s32 n)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < n; i++) {
        arr[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_DF8C(arr, arr + n);
    for (j = 0; j < n; j++) {
        arr[j] &= 7;
    }
    for (k = 0; k < n; k++) {
    }
}

/* Orders the 4 players by their group and returns the first two slots in out. */
void fn_1_DC3C(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_DF8C(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 2; l++) {
        out[l] = tmp[l];
    }
}

/* Orders the 4 players by their group and returns all four slots in out. */
void fn_1_DDF4(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_DF8C(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

/* Orders all 8 slots by group, in place. */
void fn_1_DED0(s32 *out)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 8; i++) {
        out[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_DF8C(out, out + 8);
    for (j = 0; j < 8; j++) {
        out[j] &= 7;
    }
    for (k = 0; k < 8; k++) {
    }
}

#pragma dont_inline on
/* First camera whose bit is set in mask (out-of-line copy of SndCamera). */
HU3D_CAMERA *fn_1_EA94(u16 mask)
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

/* First sound view whose bit is set in mask (out-of-line copy of SndView). */
SNDVIEW *fn_1_EAF8(u16 mask)
{
    s32 i;
    SNDVIEW *v;

    v = lbl_1_data_6E8;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_6E8;
}

/* Out-of-line copy of SndProject. */
f32 fn_1_EB5C(Vec *pos, Vec *out, HU3D_CAMERA *cam, SNDVIEW *view)
{
    Vec tmp;
    Mtx m;
    f32 t;
    f32 h;
    f32 w;
    f32 z;
    f64 a;
    f64 b;

    C_MTXLookAt(m, &cam->pos, &cam->up, &cam->target);
    PSMTXMultVec(m, pos, &tmp);
    t = tan(0.017453292f * (cam->fov / 2));
    z = tmp.z;
    a = __fabs(z);
    b = a;
    h = t * b;
    w = h * view->aspect;
    out->x = tmp.x / w;
    out->y = tmp.y / h;
    out->z = -tmp.z;
    PSVECSubtract(pos, &cam->pos, &tmp);
    return PSVECMag(&tmp);
}

/* Volume for a source at distance dist: quadratic falloff between the near and far distances of data_7A8. */
s32 fn_1_ECB0(f32 dist)
{
    SNDRANGE *r = &lbl_1_data_7A8;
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

/* Out-of-line copy of SndPan: maps a -1..1 screen position to lo..hi, clamped. */
s16 fn_1_EDA4(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);
    s32 r;
    s32 r2;

    if (v < range[0]) {
        r = range[0];
    } else {
        if (v > range[1]) {
            r2 = range[1];
        } else {
            r2 = v;
        }
        r = r2;
    }
    return r;
}

/* Plays sound effect id (spilled argument). */
s32 fn_1_EE94(volatile s32 id)
{
    return HuAudFXPlay(id);
}

/* Stops sound effect id (spilled argument). */
void fn_1_EEBC(volatile s32 id)
{
    HuAudFXStop(id);
}

/* ===== Job r1p8: positional sound wrappers and the sprite/listener map singleton ===== */


#pragma dont_inline off
static f32 SndProjB(Vec *pos, Vec *out, HU3D_CAMERA *cam, SNDVIEW *view)
{
    Vec tmp;
    Mtx m;
    f32 t;
    f32 h;
    f32 w;
    f32 z;
    f64 a;
    f64 b;

    C_MTXLookAt(m, &cam->pos, &cam->up, &cam->target);
    PSMTXMultVec(m, pos, &tmp);
    t = tan(0.017453292f * (cam->fov / 2));
    z = tmp.z;
    a = __fabs(z);
    b = a;
    h = t * b;
    w = h * view->aspect;
    out->x = tmp.x / w;
    out->y = tmp.y / h;
    out->z = -tmp.z;
    PSVECSubtract(pos, &cam->pos, &tmp);
    return PSVECMag(&tmp);
}
#pragma dont_inline off
/* Inlinable copy of fn_1_ECB0. */
static s32 SndVol(f32 dist)
{
    SNDRANGE *r = &lbl_1_data_7A8;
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

/* Sets the volume curve of data_7A8. */
void fn_1_EEE4(s32 lo, s32 hi, f32 far, f32 near)
{
    SNDRANGE *r = &lbl_1_data_7A8;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}

/* Sets the view entries of every camera bit in mask. */
static void SndViewSet(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    SNDVIEW *v;
    s32 i;

    v = lbl_1_data_6E8;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}

/* View layouts by player count / split mode. */
void fn_1_EF74(s32 layout)
{
    switch (layout) {
    case 0:
        SndViewSet(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        SndViewSet(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        SndViewSet(1, 0x30, 0x40, 0.59999996f);
        SndViewSet(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        SndViewSet(5, 0x30, 0x40, 1.2f);
        SndViewSet(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        SndViewSet(1, 0x30, 0x38, 0.29999998f);
        SndViewSet(2, 0x38, 0x40, 0.29999998f);
        SndViewSet(4, 0x40, 0x48, 0.29999998f);
        SndViewSet(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}

/* Volume of a sound for a position seen by the cameras in mask. */
s32 fn_1_F39C(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = SndCamera(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return SndVol(PSVECMag(&d));
}

s16 fn_1_F520(u16 mask, Vec *pos)
{
    SNDVIEW *view = SndView(mask);
    HU3D_CAMERA *cam = SndCamera(mask);
    Vec out;

    SndProjB(pos, &out, cam, view);
    return SndPan(&out.x, (s32 *)view);
}

/* Volume and pan of a sound at a position, written to *vol and *pan. */
void fn_1_F7B8(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    SNDVIEW *view;
    Vec out;
    f32 dist;

    view = SndView(mask);
    dist = SndProjB(pos, &out, SndCamera(mask), view);
    *vol = SndVol(dist);
    *pan = SndPan(&out.x, (s32 *)view);
}

#define SND_PREP0 \
    SNDVIEW *view; \
    SNDVIEW *v; \
    Vec out; \
    v = SndView(mask); \
    view = v; \
    SndProjB(pos, &out, SndCamera(mask), view);

#define SND_PREP \
    SNDVIEW *view; \
    SNDVIEW *v; \
    Vec out; \
    f32 dist; \
    v = SndView(mask); \
    view = v; \
    dist = SndProjB(pos, &out, SndCamera(mask), view);

void fn_1_FE58(u16 mask, s32 id, Vec *pos, u16 delay)
{
    s16 pan;

    SND_PREP0
    pan = SndPan(&out.x, (s32 *)view);
    HuAudFXPlayDelayPan(id, pan, delay);
}

void fn_1_10120(u16 mask, s32 id, Vec *pos)
{
    s16 vol;
    s32 pan;

    SND_PREP
    vol = SndVol(dist);
    pan = SndPan(&out.x, (s32 *)view);
    HuAudFXPlayVolPan(id, vol, pan);
}

void fn_1_10518(u16 mask, s32 id, Vec *pos, u16 delay)
{
    s16 vol;
    s32 pan;

    SND_PREP
    vol = SndVol(dist);
    pan = SndPan(&out.x, (s32 *)view);
    HuAudFXPlayDelayVolPan(id, vol, pan, delay);
}

s16 fn_1_10918(u16 mask, s32 id, Vec *pos)
{
    s16 pan;

    SND_PREP0
    pan = SndPan(&out.x, (s32 *)view);
    HuAudFXPanning(id, pan);
    return pan;
}

/* Pan of a character voice at a position. */
void fn_1_10BE8(u16 mask, s32 charNo, Vec *pos)
{
    s16 pan;

    SND_PREP0
    pan = SndPan(&out.x, (s32 *)view);
    CharModelVoicePanSet(charNo, pan);
}

s32 fn_1_10EA8(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = SndCamera(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = SndVol(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}

void fn_1_11048(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = SndCamera(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = SndVol(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}

/* Pan and volume of a character voice at a position. */
void fn_1_111E0(u16 mask, s32 charNo, Vec *pos)
{
    s16 pan;
    s16 vol;
    HU3D_CAMERA *cam;
    HU3D_CAMERA *c;
    Vec d;

    SND_PREP
    pan = SndPan(&out.x, (s32 *)view);
    CharModelVoicePanSet(charNo, pan);
    cam = SndCamera(mask);
    c = cam;
    PSVECSubtract(&c->pos, pos, &d);
    vol = SndVol(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}

s32 fn_1_1162C(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}

/* ---- Map singleton (bss_80): lazily created ---- */

#pragma dont_inline on
void fn_1_11664(void)
{
    SPRMAP *m = lbl_1_bss_80;

    if (m == 0) {
        SPRMAP *n = OpNew(0x10);
        u8 cmp[2];

        if (n != 0) {
            SPRMAP *self = n;
            SPRMAP *base;
            SPRMAP *res;

            lbl_1_bss_80 = self;
            base = self;
            fn_1_12410(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
SPRMAP *fn_1_116E4(SPRMAP *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_11FA4(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline on
#pragma dont_inline off
void fn_1_11768(void)
{
    SPRMAP *t = lbl_1_bss_80;
    SPRMAP *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_11FA4(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_80 = NULL;
        }
        OpDelete(m);
    }
}

/* Find or insert: returns the pair for key, creating an empty one. */
SPRPAIR *fn_1_11D70(SPRMAP *m, s32 *key)
{
    SPRNODE *pred = NULL;
    SPRNODE *parent = (SPRNODE *)SprRoot(m);
    SPRNODE **cr = SprRoot(m);
    SPRNODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;
    SPRPAIR pair;

    while (cur != 0) {
        parent = cur;
        if (EvLessR(&m->cmp, key, &cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || EvLessR(&m->cmp, &pred->pair.key, key) != 0) {
        pair.val = NULL;
        pair.key = *key;
        return &fn_1_12450(m, parent, left, upd, &pair)->pair;
    }
    return &pred->pair;
}

static u8 SprLessV(u8 *volatile self, s32 *a, s32 *b)
{
    return *a < *b;
}

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
SPRNODE *fn_1_11E98(SPRNODE **out, SPRMAP *m, s32 *key)
{
    SPRNODE **cr = SprRoot(m);
    SPRNODE *cur = *cr;
    SPRNODE *best = (SPRNODE *)SprRoot(m);
    SPRNODE **volatile it;

    while (cur != 0) {
        if (SprLessV(&m->cmp, &cur->pair.key, key) != 0) {
            cur = cur->right;
        } else {
            best = cur;
            cur = cur->left;
        }
    }
    if (best == (SPRNODE *)&m->root || SprLessV(&m->cmp, key, &best->pair.key) != 0) {
        SPRNODE *volatile e = (SPRNODE *)&m->root;

        *out = e;
        it = out;
    } else {
        *out = best;
        it = out;
    }
    return *(SPRNODE **)&out;
}
#pragma dont_inline on

#define SPR2_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_11FA4(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_11FA4(m, (c)->right); \
    } \
    fn_1_1240C(m); \
    fn_1_12C14(m, &(c)->pair); \
    fn_1_12BEC(fn_1_12404(m), (c), 1);

#define SPR2_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR2_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR2_ERASE3(c) \
    } \
    fn_1_1240C(m); \
    fn_1_12404(m); \
    OpDelete(b);

#define SPR2_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR2_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR2_ERASE2(b) \
    } \
    fn_1_12BE8(m); \
    fn_1_12BE4(&m->root); \
    OpDelete(a);

/* Frees a subtree (post order). The caller checks for null. */
void fn_1_11FA4(SPRMAP *m, SPRNODE *n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        SPR2_ERASE1(a)
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        SPR2_ERASE1(a)
    }
    OpDelete(n);
}

void fn_1_12410(SPRMAP *m, u8 *cmp, u8 *cmp2)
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

/* Allocates a node under `parent`, links it and rebalances. */
SPRNODE *fn_1_12450(SPRMAP *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair)
{
    SPRNODE *n;
    SPRNODE *n2;
    SPRNODE *n3;
    s32 maxn = -1;

    if ((u32)m->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_7B8);
        fn_800F6464();
    }
    n = OpNew(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_7D3);
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        SPRPAIR *volatile dst = &n3->pair;

        if (dst != 0) {
            SPRPAIR *d2 = dst;

            d2->key = pair->key;
            d2->val = pair->val;
        }
    }
    n3->right = NULL;
    n3->left = NULL;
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

        fn_1_125B8((FNNODE *)n3, (FNNODE *)*rp);
    }
    if (upd != 0) {
        SPRNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

/* operator delete(allocator, ptr). */
void fn_1_12BEC(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* ===== Sprite cache, camera look helpers, camera solver, vector templates (r1p9) ===== */

#pragma dont_inline on
typedef struct SprIter_s {
    SPRNODE *n;
} SPRITER;

#define SprDeref(it) (&(it)->n->pair)
#define SprRoot(m) (&(m)->root)

/* Returns the cached sprite for a data number, loading and locking it on first use. */
ANIMDATA *fn_1_11804(s32 id)
{
    SPRMAP *a = lbl_1_bss_80;
    SPRMAP *b = a;
    SPRMAP *m = b;
    SPRITER cur;
    SPRITER it;
    SPRITER end;
    ANIMDATA *anim;

    fn_1_11E98(&it.n, m, &id);
    cur = it;
    {
        SPRNODE **er0 = &m->root;
        SPRNODE **er = er0;

        end.n = (SPRNODE *)er;
    }
    if (cur.n != end.n) {
        SPRPAIR *pp = &cur.n->pair;

        return pp->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    {
        void **vp = &fn_1_11D70(m, &id)->val;

        *vp = anim;
    }
    HuSprAnimLock(anim);
    return anim;
}

/* Creates the map singleton bss_80 on first use. */
void fn_1_118C4(void)
{
    SPRMAP *m = lbl_1_bss_80;

    if (m == 0) {
        SPRMAP *n = OpNew(0x10);
        u8 cmp[2];

        if (n != 0) {
            SPRMAP *self = n;
            SPRMAP *base;
            SPRMAP *res;

            lbl_1_bss_80 = self;
            base = self;
            fn_1_12410(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#undef SprRoot
#pragma dont_inline off
void fn_1_11944(void)
{
    SPRMAP *t = lbl_1_bss_80;
    SPRMAP *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_11FA4(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_80 = NULL;
        }
        OpDelete(m);
    }
}
#pragma dont_inline on
#define SprRoot(m) (&(m)->root)

/* Preloads a list of sprite data numbers. */
void fn_1_119E0(s32 *ids, s32 count)
{
    s32 *end = ids + count;

    while (ids != end) {
        SPRITER e;
        SPRITER it;
        SPRITER cur;
        s32 k;
        SPRMAP *a;
        SPRMAP *b;
        SPRMAP *m;
        SPRMAP *m2;

        k = *ids++;
        a = lbl_1_bss_80;
        b = a;
        m = b;
        m2 = m;
        fn_1_11E98(&it.n, m2, &k);
        cur = it;
        {
            SPRMAP *em = m;
            SPRNODE **er0 = &em->root;
            SPRNODE **er = er0;

            e.n = (SPRNODE *)er;
        }
        if (cur.n != e.n) {
            SPRPAIR *pp = &cur.n->pair;
        } else {
            ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
            SPRMAP *m3 = m;
            void **vp = &fn_1_11D70(m3, &k)->val;
            void **vp2 = vp;

            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}

ANIMDATA *fn_1_11AD0(s32 id)
{
    s32 k = id;
    SPRMAP *a = lbl_1_bss_80;
    SPRMAP *b = a;
    SPRMAP *m = b;
    SPRMAP *m2 = m;
    SPRITER cur;
    SPRITER it;
    SPRITER end;
    ANIMDATA *anim;
    ANIMDATA *ret;

    fn_1_11E98(&it.n, m2, &k);
    cur = it;
    {
        SPRMAP *e = m;
        SPRNODE **er = SprRoot(e);

        end.n = (SPRNODE *)er;
    }
    if (cur.n != end.n) {
        ret = SprDeref(&cur)->val;
    } else {
        SPRMAP *m3;

        anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
        m3 = m;
        {
            void **vp = &fn_1_11D70(m3, &k)->val;
            void **vp2 = vp;

            *vp2 = anim;
        }
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}

/* Loads one bitmap of a cached sprite into a texture map slot (bmp is clamped to the sprite's range). */
void fn_1_11BAC(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT)
{
    SPRMAP *a;
    SPRMAP *volatile b;
    SPRMAP *m;
    SPRMAP *m2;
    SPRITER cur;
    SPRITER it;
    SPRITER end;
    s32 k;
    ANIMDATA *anim;
    ANIMDATA *ret;
    s32 idx;
    s32 t;
    s32 idx2;

    k = id;
    a = lbl_1_bss_80;
    b = a;
    m = b;
    m2 = m;
    fn_1_11E98(&it.n, m2, &k);
    cur = it;
    {
        SPRMAP *e = m;
        SPRNODE **volatile er = &e->root;
        SPRNODE **er2 = er;

        end.n = (SPRNODE *)er2;
    }
    if (cur.n != end.n) {
        ret = SprDeref(&cur)->val;
    } else {
        SPRMAP *m3;

        anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
        m3 = m;
        {
            void **volatile vp = &fn_1_11D70(m3, &k)->val;
            void **vp2 = vp;

            *vp2 = anim;
        }
        HuSprAnimLock(anim);
        ret = anim;
    }
    anim = ret;
    if (bmp < 0) {
        idx = 0;
    } else {
        if (bmp >= anim->bmpNum) {
            t = anim->bmpNum - 1;
        } else {
            t = bmp;
        }
        idx = t;
    }
    idx2 = idx;
    HuSprTexLoad(anim, (s16)idx2, (s16)texMap, wrapS, wrapT, 1);
}

#undef SprRoot
#pragma dont_inline off
SPRMAP *fn_1_11CF4(SPRMAP *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_11FA4((SPRMAP *)((FNSET *)m), (SPRNODE *)((FNNODE *)*q));
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on

/* Releases the bss_80 singleton and deletes. */
void *fn_1_12B88(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_80 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* operator new: heap 0 for mode 0, otherwise heap 2. */
void *fn_1_12C18(s32 size)
{
    void *p;

    switch (lbl_1_rodata_528) {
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

/* Returns 1 when the two member function pointers differ. */
asm u8 fn_1_12D98(PTMF *a, PTMF *b)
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

/* Member call thunks. */
asm void fn_1_12DD4(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r3, r3, r0
    blt L_skip
    lwzx r12, r3, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r3, r3, r0
L_skip:
    mtctr r12
    bctr
}

asm void fn_1_12E08(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r4, r4, r0
    blt L_skip
    lwzx r12, r4, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r4, r4, r0
L_skip:
    mtctr r12
    bctr
}

asm void fn_1_12E64(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r4, r4, r0
    cmpwi r11, 0
    blt L_skip
    lwzx r12, r4, r12
    lwzx r12, r12, r11
L_skip:
    mtctr r12
    bctr
}

/* Binds a ptmf to an object adjustment. */
PTMF *fn_1_12E8C(s32 adj, PTMF *src, PTMF *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}

/* Resets the angle tracker to a value: stick and buttons cleared. */
void fn_1_1349C(ANGLEOBJ *o, f32 v)
{
    fn_1_1396C(&o->range, v);
    o->f14 = 0.0f;
    o->f18 = 0.0f;
    o->btnDown = 0;
    o->btn = 0;
}

void fn_1_13504(ANGLEOBJ *o, u32 bits)
{
    o->btn |= bits;
}

void fn_1_13514(ANGLEOBJ *o, u32 bits)
{
    o->btnDown |= bits;
}

void fn_1_13524(ANGLEOBJ *o)
{
    o->btnDown |= 0x200;
}

/* Sets the value, wrapped into the range. */
void fn_1_1396C(FRANGE *r, f32 v)
{
    r->val = fn_1_13A58(r, v);
}

/* Orbits: pitch around the camera's right axis, then yaw around world Y. */
void fn_1_13E78(LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_1425C(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

/* Sets the camera pitch to an absolute angle (degrees). */
#pragma dont_inline off
void fn_1_13F3C(LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_1425C(look, &x, &y, &z);
    pitch = 0.017453292f * pitch;
    xx = z.x * z.x;
    zz = z.z * z.z;
    pitch = pitch - atan2(-z.y, sqrt(xx + zz));
    PSMTXRotAxisRad(m, &x, pitch);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

/* Rolls the up vector around the view direction. */
void fn_1_14194(LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}

/* Levels the camera: up = forward x right with right flattened to the ground plane. */
void fn_1_14200(LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_1425C(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}

/* Camera basis (rows of the view matrix) into x, y, z. */
void fn_1_1425C(LOOK *look, Vec *x, Vec *y, Vec *z)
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

/* Camera to world matrix. */
void fn_1_14304(LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}

/* Moves the camera by v given in view space. */
void fn_1_14358(LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_143C0(look, &d);
}

/* Translates position and target by d. */
void fn_1_143C0(LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}

/* Moves the camera to pos, dragging the target along. */
void fn_1_144A8(LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}

/* Moves the camera to lerp(a, b, t), dragging the target along. */
void fn_1_14514(LOOK *look, Vec *a, Vec *b, f32 t)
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

void fn_1_1460C(CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}

void fn_1_1464C(LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}

/* Runs the camera solver over a list of targets; returns its result. */
f32 fn_1_14684(LOOK *look, void *b, CAMVEC *list)
{
    CAMSOLVE s;
    CAMSOLVE *sp = &s;
    CAMVEC *va = &sp->a;
    CAMVEC *va2 = va;
    CAMVEC *vb;
    CAMVEC *vb2;
    f32 res;

    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_14B98(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        OpDelete(d);
    }
    fn_1_163D0(&s.a, 0);
    return res;
}

CAMSOLVE *fn_1_14750(CAMSOLVE *s, s16 del)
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
                fn_1_163D0(&s->a, 0);
            }
        }
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}

/* Vector buffer owners: free the buffer, then the object itself. */
INTVEC *fn_1_1481C(INTVEC *thisP, s16 del)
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

INTVEC *fn_1_148B0(INTVEC *thisP, s16 del)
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

/* Single target version of fn_1_14684. */
typedef struct M732Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M732VEC;
typedef struct M732Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M732VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M732VEC b; /* f32[] sphere radii */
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
} M732SOLVE;
f32 fn_1_1493C(LOOK *look, void *b, void *target)
{
    M732SOLVE s;
    M732VEC list;
    M732VEC *lp = &list;
    M732VEC *lp2;
    M732SOLVE *sp;
    M732VEC *va;
    M732VEC *va2;
    M732VEC *vb;
    M732VEC *vb2;
    f32 ret;
    f32 res2;
    f32 res;
    void *d2;
    void *d;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_15930((CAMVEC *)lp2, 1, (s32 *)&target);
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
    fn_1_14B98((CAMSOLVE *)(&s), look, b, (CAMVEC *)(&list));
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;

        OpDelete(d);
    }
    fn_1_163D0((CAMVEC *)(&s.a), 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;

        OpDelete(d2);
    }
    return ret;
}

/* Vector buffer owners: free the buffer, then the object itself. */
INTVEC *fn_1_14A78(INTVEC *thisP, s16 del)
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

INTVEC *fn_1_14B0C(INTVEC *thisP, s16 del)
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

/* Builds the solver state for a look and target list; runs the passes when the list is non-empty. */
void fn_1_14B98(CAMSOLVE *s, LOOK *look, void *b, CAMVEC *arr)
{
    if (fn_1_14C28(s, look, arr) > 0) {
        fn_1_14DF0(s, b);
        fn_1_14F90(s);
        fn_1_15268(s);
        fn_1_1533C(s, b);
        fn_1_1564C(s, look);
    }
}

/* Collects the sphere centers and radii into the solver and moves them into view space. */
typedef struct M732Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M732SPHERE;
typedef struct M732IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M732INTVEC;
s32 fn_1_14C28(CAMSOLVE *s, LOOK *look, CAMVEC *arr)
{
    f32 r;
    M732SPHERE **volatile ptmp;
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
    M732SPHERE *sp;
    M732SPHERE ***pd;
    M732SPHERE **pp;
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
    fn_1_16374(&s->a);
    s->b.count = 0;
    fn_1_16150(&s->a, cnt);
    fn_1_15A28(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M732SPHERE ***)&arr->data;
        ptmp = (M732SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_664) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_15B5C(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        fn_1_4CC0((INTVEC *)((M732INTVEC *)&s->b), (s32 *)dstB, 1, (s32 *)&r);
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
static f32 Cam_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}

static f32 Cam_Min2(f32 a, f32 b)
{
    return Cam_Min1(a, b);
}

static f32 Cam_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}

static f32 Cam_Max2(f32 a, f32 b)
{
    return Cam_Max1(a, b);
}

/* Nearest depth over all spheres (z minus radius), then the projection factors of the layout. */
void fn_1_14DF0(CAMSOLVE *s, void *b)
{
    CAMVPORT *vp = b;
    s32 n = s->a.count;
    s32 cnt = n;
    s32 i;
    f32 *radii = s->b.data;
    Vec *pts = s->a.data;

    s->zmin = pts[0].z - radii[0];
    for (i = 1; i < cnt; i++) {
        f32 t = ((Vec *)s->a.data)[i].z - ((f32 *)s->b.data)[i];
        f32 cur = s->zmin;
        f32 m;

        m = Cam_Min2(cur, t);
        s->zmin = m;
    }
    s->aspect = vp->w / vp->h;
    s->tanHalf = (f32)tan(vp->fov / 2);
    s->halfW = s->aspect * (s->tanHalf * ((vp->w - (vp->mLeft + vp->mRight)) / vp->w));
    s->halfH = s->tanHalf * ((vp->h - (vp->mTop + vp->mBottom)) / vp->h);
}

/* Bounding box (in view space at the nearest depth) of all spheres. */
void fn_1_14F90(CAMSOLVE *s)
{
    s32 cnt = s->a.count;
    s32 i;
    Vec *first = s->a.data;

    s->xmin = first->x;
    s->xmax = ((Vec *)s->a.data)->x;
    s->ymax = ((Vec *)s->a.data)->y;
    s->ymin = ((Vec *)s->a.data)->y;
    for (i = 0; i < cnt; i++) {
        Vec *p = (Vec *)s->a.data + i;
        f32 dz = p->z - s->zmin;
        f32 ex;
        f32 ey;
        f32 cur;
        f32 v;
        f32 t1;
        volatile f32 t2;
        volatile f32 t3;

        if (dz < lbl_1_rodata_664) {
            continue;
        }
        ex = s->halfW * dz + ((f32 *)s->b.data)[i];
        ey = s->halfH * dz + ((f32 *)s->b.data)[i];
        v = p->x - ex;
        cur = s->xmin;
        t1 = Cam_Min2(cur, v);
        t2 = t1;
        t3 = t2;
        s->xmin = t3;
        v = p->x + ex;
        cur = s->xmax;
        t1 = Cam_Max2(cur, v);
        t2 = t1;
        t3 = t2;
        s->xmax = t3;
        v = p->y + ey;
        cur = s->ymax;
        t1 = Cam_Max2(cur, v);
        t2 = t1;
        t3 = t2;
        s->ymax = t3;
        v = p->y - ey;
        cur = s->ymin;
        t1 = Cam_Min2(cur, v);
        t2 = t1;
        t3 = t2;
        s->ymin = t3;
    }
}

/* Scale needed on each axis; the larger one is the solver result (the camera distance). */
void fn_1_15268(CAMSOLVE *s)
{
    f32 sx;
    f32 sy;
    f32 m;

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    sy = s->sy;
    sx = s->sx;
    m = Cam_Max2(sx, sy);
    s->result = m;
}

#pragma dont_inline on
#pragma dont_inline off
static f32 Cam_Clamp01(f32 x)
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
void fn_1_1533C(CAMSOLVE *s, void *b)
{
#define vp ((CAMVPORT *)b)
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
        k = Cam_Clamp01(vp->biasY);
        s->ymax = s->ymax + (1.0 - k) * extra;
        s->ymin = s->ymin - k * extra;
    } else if (s->sy > s->sx) {
        f32 extra;
        f32 k;

        s->sy = s->ymax - s->ymin;
        s->sx = s->sy * (mx / my);
        extra = s->sx - (s->xmax - s->xmin);
        k = Cam_Clamp01(vp->biasX);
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
void fn_1_1564C(CAMSOLVE *s, LOOK *look)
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

/* Default look: at (0, 0, 5000) looking at the origin, up = +Y. */
void fn_1_15714(CAMVPORT *v)
{
    v->w = lbl_1_rodata_678;
    v->h = lbl_1_rodata_67C;
    v->mLeft = lbl_1_rodata_680;
    v->mRight = lbl_1_rodata_680;
    v->mTop = lbl_1_rodata_684;
    v->mBottom = lbl_1_rodata_684;
    v->fov = lbl_1_rodata_688;
    v->biasX = lbl_1_rodata_668;
    v->biasY = lbl_1_rodata_668;
}

/* Default layout: 576x480, 16/40 margins, fov 45 degrees, 0.5 biases. */
void fn_1_157A8(CAMVPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_68C * v->fov, near, far, v->w / v->h);
}

/* Applies the layout fov (radians to degrees) and aspect to a camera, keeping its clip planes. */
void fn_1_15820(CAMVPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_690 * v->fov;
}

CAMVEC *fn_1_15878(CAMVEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_163D0(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

CAMVEC *fn_1_158D8(CAMVEC *v, s16 del)
{
    if (v != 0) {
        fn_1_163D0(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* vector<T*>(n, value): n copies of *valp. */
void fn_1_15930(CAMVEC *v, u32 n, s32 *valp)
{
    s32 *p;
    u32 k;
    s32 *it;

    if (n != 0) {
        if ((u32)n > 0x3FFFFFFF) {
            fprintf(&__files[2], lbl_1_data_818);
            fn_800F6464();
        }
        p = OpNew(n * 4);
        if (p == 0) {
            fprintf(&__files[2], lbl_1_data_82D);
            fn_800F6464();
        }
        v->data = p;
        v->count = n;
        v->unk0 = n;
        k = n;
        it = v->data;
        while (k != 0) {
            *it = *valp;
            it++;
            k--;
        }
    }
}

/* vector<float>::reserve(n); the elements are moved as plain words. */
void fn_1_15A28(CAMVEC *v, u32 n)
{
    s32 *old;
    s32 *nbuf;
    s32 *src;
    s32 *dst;
    s32 *end;
    s32 *nb;

    if (n > (u32)v->unk0) {
        if (n > 0x3FFFFFFF) {
            fprintf(&__files[2], lbl_1_data_864);
            fn_800F6464();
        }
        old = v->data;
        nbuf = OpNew(n * 4);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_82D);
            fn_800F6464();
        }
        v->data = nbuf;
        if (old != 0) {
            nb = v->data;
            end = old + v->count;
            dst = nb;
            for (src = old; src < end; src++) {
                *dst = *src;
                dst++;
            }
            OpDelete(old);
        }
        v->unk0 = n;
    }
}

/* vector<Vec>::insert(pos, n, value) from the MSL headers. */
void fn_1_15B5C(CAMVEC *v, Vec *pos, u32 n, Vec *val)
{
    Vec *end;
    Vec *old;
    Vec *nbuf;
    Vec *p;
    Vec *q;
    s32 after;
    u32 cap;
    u32 newCount;
    u32 k;
    u32 maxn;

    if (n == 0) {
        return;
    }
    maxn = 0x15555555;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_847);
        fn_800F6464();
    }
    if (v->count + n <= (u32)v->unk0) {
        end = (Vec *)v->data + v->count;
        after = end - pos;
        if (n > (u32)after) {
            p = end;
            k = n;
            while (k > (u32)after) {
                *p = *val;
                p++;
                k--;
                v->count++;
            }
            for (q = pos; q < end; q++) {
                *p = *q;
                p++;
                v->count++;
            }
            for (p = pos, k = after; k != 0; k--) {
                *p = *val;
                p++;
            }
        } else {
            p = end;
            for (q = end - n; q < end; q++) {
                *p = *q;
                p++;
                v->count++;
            }
            if (end - (after - n) <= val && val < end) {
                val += n;
            }
            p = end;
            q = pos + (after - n);
            while (q > pos) {
                --q;
                --p;
                *p = *q;
            }
            for (p = pos, k = n; k != 0; k--) {
                *p = *val;
                p++;
            }
        }
    } else {
        CAMVEC tmp;

        old = v->data;
        newCount = v->count + n;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = NULL;
        cap = (v->unk0 != 0) ? (u32)v->unk0 : 1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        nbuf = OpNew(cap * 12);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_82D);
            fn_800F6464();
        }
        tmp.data = nbuf;
        tmp.unk0 = cap;
        p = nbuf;
        for (q = old; q < pos; q++) {
            *p = *q;
            p++;
            tmp.count++;
        }
        for (k = n; k != 0; k--) {
            *p = *val;
            p++;
            tmp.count++;
        }
        for (q = pos; q < old + v->count; q++) {
            *p = *q;
            p++;
            tmp.count++;
        }
        {
            s32 t0 = tmp.unk0;
            void *t1 = tmp.data;
            s32 t2 = tmp.count;

            tmp.unk0 = v->unk0;
            tmp.data = v->data;
            tmp.count = v->count;
            v->unk0 = t0;
            v->data = t1;
            v->count = t2;
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            OpDelete(tmp.data);
        }
    }
}

/* vector<Vec>::reserve(n). */
void fn_1_16150(CAMVEC *v, u32 n)
{
    CAMVEC tmp;
    Vec *nbuf;
    Vec *src;
    Vec *dst;

    if (n > (u32)v->unk0) {
        if (n > 0x15555555) {
            fprintf(&__files[2], lbl_1_data_864);
            fn_800F6464();
        }
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = NULL;
        nbuf = OpNew(n * 12);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_82D);
            fn_800F6464();
        }
        tmp.data = nbuf;
        tmp.unk0 = n;
        dst = tmp.data;
        for (src = v->data; src < (Vec *)v->data + v->count; src++) {
            *dst = *src;
            dst++;
            tmp.count++;
        }
        {
            s32 t0 = tmp.unk0;
            void *t1 = tmp.data;
            s32 t2 = tmp.count;

            tmp.unk0 = v->unk0;
            tmp.data = v->data;
            tmp.count = v->count;
            v->unk0 = t0;
            v->data = t1;
            v->count = t2;
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            OpDelete(tmp.data);
        }
    }
}

#pragma dont_inline off
/* Element destructor of a trivial type: nothing to do, but the original keeps the pointer in a register. */
static Vec *Cam_VecDtor(Vec *x)
{
    return x;
}

/* vector<Vec>::clear (Vec has no destructor). */
void fn_1_16374(CAMVEC *v)
{
    Vec *it;
    Vec *begin;
    Vec **pd;

    pd = (Vec **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        --it;
        Cam_VecDtor(it);
    }
    v->count = 0;
}

/* vector<Vec> dtor shape: clear, free the buffer, free the object. */
CAMVEC *fn_1_163D0(CAMVEC *v, s16 del)
{
    if (v != 0) {
        Vec *it;
        Vec *begin;
        Vec **pd;

        pd = (Vec **)&v->data;
        begin = *pd;
        it = begin + v->count;
        while (it > begin) {
            --it;
            Cam_VecDtor(it);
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

typedef struct M732ModelRec_s {
    /* 0x00 */ s16 model;
} M732MODELREC;
void fn_1_1659C(CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_21EF4((MODELREC *)((M732MODELREC *)thisP), Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_222D0((MODELREC *)((M732MODELREC *)thisP), 0);
    fn_1_23098((MODELREC *)((M732MODELREC *)thisP), lbl_1_rodata_698, 1);
}

/* Motion speed (flag: value is in frames, convert to the engine unit) for main, shift and cluster motions. */
void fn_1_23098(MODELREC *thisP, f32 speed, u8 inFrames)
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


/* ===== Job r1p10 ===== */

#pragma dont_inline on

CAMMOTION *fn_1_16474(CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_1DDC0((OBJBASE *)thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_888;
    thisP->vtbl = lbl_1_data_888 + 8;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_1659C(thisP, bit);
    fn_1_21F3C((MODELREC *)thisP, 0x40000002);
    return thisP;
}

CAMMOTION *fn_1_1650C(CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_888;
        thisP->vtbl = lbl_1_data_888 + 8;
        Hu3DMotionKill(thisP->motion);
        fn_1_1DE9C((LNODE *)thisP->base, 0);
        if (thisP != 0) {
            fn_1_21EF4((MODELREC *)thisP, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_16628(CAMMOTION *thisP, u16 bit)
{
    s16 m;

    if ((u8)fn_1_166D8(thisP)) {
        m = (s16)(s32)thisP->model;

        Hu3DCameraMotionOn(m, bit);
    }
}

void fn_1_16684(CAMMOTION *thisP)
{
    s16 m;

    if ((u8)fn_1_166D8(thisP)) {
        m = (s16)(s32)thisP->model;

        Hu3DCameraMotionOff(m);
    }
}

s32 fn_1_166D8(CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}

f32 fn_1_1670C(CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return lbl_1_rodata_69C;
    }
    return fn_1_22F10((MODELREC *)thisP) / fn_1_22FFC((MODELREC *)thisP);
}

void fn_1_16784(CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_23240((MODELREC *)thisP)) {
        fn_1_21EF4((MODELREC *)thisP, -1);
    }
}

MODELREC *fn_1_167F4(MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_21EF4((MODELREC *)thisP, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
void *fn_1_168D8(MOTVEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_1791C(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline on

void *fn_1_16938(MOTVEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1791C(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

CHARMOD *fn_1_16990(CHARMOD *c)
{
    CHARMOD *self = c;

    self->rec.model = -1;
    c->id = -1;
    {
        MOTVEC *m1 = &c->motions;
        MOTVEC *m2 = m1;

        m2->cap = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return c;
}

void fn_1_16AFC(CHARMOD *c, s16 del, s32 id)
{
    fn_1_21EF4((MODELREC *)c, del);
    c->id = id;
}

void fn_1_16B40(CHARMOD *c, u32 key)
{
    void **pd;
    s16 mot;
    u32 k2;
    s16 m2;
    MOTENT *pos;
    MOTENT ent;

    mot = CharMotionCreate((s16)c->id, key);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (MOTENT *)*pd + c->motions.count;
    fn_1_172E4(&c->motions, pos, 1, &ent);
    CharMotionDataClose((s16)c->id);
}

void fn_1_16C88(CHARMOD *c, u32 key, u32 attr)
{
    s16 mot;
    s16 t;
    s16 cur;
    u32 setBits;
    u32 resetBits;

    if (CharMotionEndCheck((s16)c->id)) {
        t = -1;
    } else {
        s16 mdl = (s16)(s32)c->rec.model;

        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    mot = fn_1_170D8(c, key);
    if (mot != cur) {
        CharMotionSet((s16)c->id, (s16)mot);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_21F74((MODELREC *)c, resetBits);
        fn_1_21F3C((MODELREC *)c, setBits);
    }
}

void fn_1_16E48(CHARMOD *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_170D8(c, key), attr);
}

void fn_1_16E84(CHARMOD *c, f32 time)
{
    CharMotionTimeSet((s16)c->id, time);
}

f32 fn_1_16EC0(CHARMOD *c)
{
    if (CharMotionShiftIDGet((s16)c->id) >= 0) {
        return CharMotionShiftTimeGet((s16)c->id) - lbl_1_rodata_6E0;
    }
    return CharMotionTimeGet((s16)c->id);
}

f32 fn_1_16F2C(CHARMOD *c)
{
    return CharMotionMaxTimeGet((s16)c->id);
}

u8 fn_1_16F60(CHARMOD *c)
{
    return CharMotionEndCheck((s16)c->id) != 0;
}

s32 fn_1_16FA4(CHARMOD *c)
{
    return CharMotionShiftIDGet((s16)c->id) < 0;
}

void fn_1_16FE0(CHARMOD *c, u32 key)
{
    s16 model;

    model = (s16)(s32)c->rec.model;

    Hu3DMotionOverlaySet(model, fn_1_170D8(c, key));
}

void fn_1_17034(CHARMOD *c)
{
    CharModelAttrReset((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 1);
}

void fn_1_1707C(CHARMOD *c)
{
    CharModelAttrSet((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 0);
}

void fn_1_17A74(LOOK *dst, LOOK *src)
{
    LOOK *self = dst;

    self->pos = src->pos;
    self->up = src->up;
    self->target = src->target;
}

EVHUB *fn_1_17AD4(EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    MOTVEC vec;
    EVHUB *self = p;
    MOTVEC *v1;
    MOTVEC *v2;

    fn_1_19BF0(&self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->cap = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_1CB08(&p->queue, &t2, &vec);
    fn_1_1C084((PQ *)&vec, 0);
    lbl_1_bss_90 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_758;
    return p;
}

#pragma dont_inline off
PQ *fn_1_17B8C(PQ *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_1C084(p, 0);
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}
#pragma dont_inline on

#pragma dont_inline off
PQ *fn_1_17BF4(PQ *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_1C084(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline on

PQ *fn_1_17C54(PQ *v, s16 del)
{
    if (v != 0) {
        fn_1_1C084(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma dont_inline off
EVMAP *fn_1_17CAC(EVMAP *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            EVNODE **p = EvRoot(m);

            if (*p != 0) {
                EVNODE **q = EvRoot(m);

                fn_1_192BC(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on

u8 *fn_1_17D30(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_90 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_1C084((PQ *)(p + 0x10), 0);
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

                    fn_1_192BC((EVMAP *)p, (EVNODE *)*q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

EVPAIR *fn_1_1803C(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_19C30(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

void fn_1_180D0(EVMAP *m, FUNCTOR *f)
{
    EVNODE *it;
    EVNODE *volatile end;
    EVNODE *volatile b;
    EVNODE *volatile e1;
    EVNODE **bp;
    EVNODE *b0;
    EVNODE *e0;
    EVNODE *e2;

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
        FNSET *s = &pr->set;

        fn_1_1905C(s, &f);
        fn_1_19204(&it);
    }
}

void fn_1_18610(EVMSG *msg, f32 delay)
{
    EVHUB *volatile hubt = lbl_1_bss_90;
    EVHUB *hub = hubt;

    if (hub != 0) {
        if (delay > lbl_1_rodata_758) {
            f32 t = hub->time + delay;
            QENT ent;
            QENT *volatile qp;

            ent.msg = *msg;
            ent.time = t;
            qp = &ent;
            fn_1_1CA74(&hub->queue, qp);
        } else {
            EV_FIRE(hub, msg)
        }
    }
}

#pragma dont_inline off
EVMAP *fn_1_18F64(EVMAP *m, s16 del)
{
    if (m != 0) {
        EVNODE **p = EvRoot(m);

        if (*p != 0) {
            EVNODE **q = EvRoot(m);

            fn_1_192BC(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on

#pragma dont_inline off
SPRMAP *fn_1_18FE0(SPRMAP *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_19C30((FNSET *)m, (FNNODE *)*q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on

void fn_1_19BF0(EVMAP *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        EVNODE *r = (EVNODE *)&m->root;
        EVNODE **bp = &m->begin;

        *bp = r;
    }
}

void *fn_1_1BE08(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_20 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_1C16C(MOTVEC *qv, QENT *first, QENT *last, u8 *a)
{
    PQ *q = (PQ *)qv;
    u32 n = last - first;
    QENT *buf;
    QENT *dst;
    s32 maxn = 0x0FFFFFFF;

    if ((u32)q->count > (u32)maxn) {
        fprintf(&__files[2], lbl_1_data_14D4);
        fn_800F6464();
    }
    if (n != 0) {
        buf = OpNew(n << 4);
        if (buf == 0) {
            fprintf(&__files[2], lbl_1_data_14E9);
            fn_800F6464();
        }
        q->data = buf;
        q->cap = n;
        dst = q->data;
        for (; first != last; first++) {
            QENT *p = dst;

            if (p != 0) {
                QENT_COPY(p, first)
            }
            dst++;
            q->count++;
        }
    }
}

PQ *fn_1_1CB08(PQ *v, u8 *cmp, MOTVEC *src)
{
    PQ *self = v;
    MOTVEC *self2 = (MOTVEC *)self;
    MOTVEC *src2 = src;
    u8 c1;
    u8 *pc1;
    u8 c2;
    u8 *pc2;
    QENT *last;
    QENT *first;
    QENT *mfirst;
    QENT *mlast;
    QENT **pd;

    self2->cap = 0;
    self2->count = 0;
    self2->data = 0;
    pc1 = &c1;
    pd = (QENT **)&src->data;
    last = *pd + src->count;
    pd = (QENT **)&src->data;
    first = *pd;
    fn_1_1C16C(self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd = &v->data;
    mlast = *pd + v->count;
    pd = &v->data;
    mfirst = *pd;
    fn_1_1CE38(mfirst, mlast, pc2);
    return v;
}

/* Listener update: calls vtbl[3](callback, msg) for every callback registered under msg->b. */
void fn_1_1D32C(LISTENER *thisP, EVMSG *msg)
{
    SPRMAP *m = thisP->map;
    SPRNODE *lo;
    SPRNODE *hi;
    SPRMAP *mm = m;

    fn_1_1D5A0(&lo, mm, &msg->b);
    fn_1_1D638(&hi, mm, &msg->b);
    while (lo != hi) {
        SPRPAIR *pr = &lo->pair;
        void *cb = pr->val;

        ((void (*)(void *, EVMSG *))((void **)((VOBJ *)cb)->vtbl)[3])(cb, msg);
        fn_1_19204(&lo);
    }
}

/* Holder of a SPRMAP *: frees the map (nodes first) and itself. */
#pragma dont_inline off
SPRMAP **fn_1_1D3D4(SPRMAP **thisP, s16 del)
{
    if (thisP != 0) {
        SPRMAP *m = *thisP;

        if (m != 0) {
            if (m != 0) {
                if (m != 0) {
                    SPRNODE **p = SprRoot(m);

                    if (*p != 0) {
                        SPRNODE **q = SprRoot(m);

                        fn_1_1D6D0(m, *q);
                    }
                }
            }
            OpDelete(m);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline on

#pragma dont_inline off
SPRMAP *fn_1_1D474(SPRMAP *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1D6D0(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on

#pragma dont_inline off
SPRMAP *fn_1_1D524(SPRMAP *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1D6D0(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on

/* lower_bound on the listener map (first node whose key is not less than *key). */
#pragma dont_inline off
static s32 SprLessW(u8 *self, s32 *a, s32 *b)
{
    u8 *volatile s = self;

    return *a < *b;
}

void fn_1_1D5A0(SPRNODE **out, SPRMAP *m, s32 *key)
{
    SPRNODE **cr = SprRoot(m);
    SPRNODE *cur = *cr;
    SPRNODE *best = (SPRNODE *)SprRoot(m);

    while (cur != 0) {
        if ((u8)SprLessW(&m->cmp, &cur->pair.key, key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    *out = best;
}

/* upper_bound on the listener map (first node whose key is greater than *key). */
void fn_1_1D638(SPRNODE **out, SPRMAP *m, s32 *key)
{
    SPRNODE **cr = SprRoot(m);
    SPRNODE *cur = *cr;
    SPRNODE *best = (SPRNODE *)SprRoot(m);

    while (cur != 0) {
        if ((u8)SprLessW(&m->cmp, key, &cur->pair.key) != 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    *out = best;
}
#pragma dont_inline on

void *fn_1_1DE44(LNODE *v, s16 del)
{
    if (v != 0) {
        fn_1_2046C(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma dont_inline off
SPRMAP *fn_1_1DF94(SPRMAP *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1F73C(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on

void fn_1_1E32C(void *obj)
{
    ((void (*)(void *))((void **)((LNODE *)obj)->vtbl)[3])(obj);
}

void fn_1_1E360(REGISTRY *reg, SPRPAIR *pair)
{
    s32 key = pair->key;
    SPRNODE *it;
    SPRNODE *end;

    if (fn_1_1E918(key) != 0) {
        fn_1_1F030(&it, &reg->pre, &key);
        end = (SPRNODE *)&reg->pre.root;
        if (it != end) {
            ((void (*)(void))fn_1_1EDC4(&reg->pre, &key)->val)();
        }
        fn_1_201A4((LNODE *)pair->val, fn_1_1E32C);
        fn_1_1F030(&it, &reg->post, &key);
        end = (SPRNODE *)&reg->post.root;
        if (it != end) {
            ((void (*)(void))fn_1_1EDC4(&reg->post, &key)->val)();
        }
    }
}

void fn_1_1E67C(s32 key, void (*fn)(void))
{
    REGISTRY *tmp = lbl_1_bss_1C;
    REGISTRY *tmp2 = tmp;
    REGISTRY *reg = tmp2;
    SPRNODE *found;
    SPRNODE *it;
    SPRNODE *end;

    if (fn == 0) {
        fn_1_1EEEC(&reg->pre, &key);
    } else {
        fn_1_1F030(&found, &reg->pre, &key);
        it = found;
        end = (SPRNODE *)&reg->pre.root;
        if (it == end) {
            SPRPAIR pair;
            SPRINS ins;

            pair.key = key;
            pair.val = fn;
            fn_1_1FBA8(&ins, &reg->pre, &pair);
        } else {
            fn_1_1EDC4(&reg->pre, &key)->val = fn;
        }
    }
}

void fn_1_1E784(s32 key, void (*fn)(void))
{
    REGISTRY *tmp = lbl_1_bss_1C;
    REGISTRY *tmp2 = tmp;
    REGISTRY *reg = tmp2;
    SPRNODE *found;
    SPRNODE *it;
    SPRNODE *end;

    if (fn == 0) {
        fn_1_1EEEC(&reg->post, &key);
    } else {
        fn_1_1F030(&found, &reg->post, &key);
        it = found;
        end = (SPRNODE *)&reg->post.root;
        if (it == end) {
            SPRPAIR pair;
            SPRINS ins;

            pair.key = key;
            pair.val = fn;
            fn_1_1FBA8(&ins, &reg->post, &pair);
        } else {
            fn_1_1EDC4(&reg->post, &key)->val = fn;
        }
    }
}

LNODE *fn_1_1E88C(s32 key)
{
    SPRNODE *volatile end;
    SPRNODE *found;
    SPRNODE *volatile it;
    REGISTRY *tmp = lbl_1_bss_1C;
    REGISTRY *tmp2 = tmp;
    REGISTRY *reg = tmp2;
    SPRNODE *e1;
    SPRNODE *e2;
    SPRPAIR *pp;

    fn_1_1ECB8(&found, &reg->types, &key);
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

s32 fn_1_1E918(s32 key)
{
    SPRNODE *volatile end;
    SPRNODE *found;
    SPRNODE *volatile it;
    s32 keyc;
    LNODE *volatile t1;
    LNODE *volatile t2;
    LNODE *volatile hd;
    REGISTRY *tmp = lbl_1_bss_1C;
    REGISTRY *tmp2 = tmp;
    REGISTRY *tmp3 = tmp2;
    REGISTRY *reg = tmp3;
    REGISTRY *r23;
    SPRNODE *e1;
    SPRNODE *e2;
    SPRPAIR *pp;
    LNODE *head;
    LNODE *p;
    LNODE *p1;
    LNODE *p2;
    s32 n;

    keyc = key;
    fn_1_1ECB8(&found, &reg->types, &keyc);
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
    if (head == 0) {
        return 0;
    }
    n = 0;
    p1 = head->next;
    p2 = p1;
    p = p2;
    hd = head;
    while (p != hd) {
        n++;
        t1 = p->next;
        t2 = t1;
        p = t2;
    }
    return n;
}

#pragma dont_inline off
SPRMAP *fn_1_1EB3C(SPRMAP *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1F73C(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on

#pragma dont_inline off
SPRMAP *fn_1_1EBB8(SPRMAP *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1F13C(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on

#pragma dont_inline off
SPRMAP *fn_1_1EC3C(SPRMAP *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1F13C(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on

#pragma dont_inline off
SPRPAIR *fn_1_1EDC4(SPRMAP *m, s32 *key)
{
    SPRNODE *pred = NULL;
    SPRNODE *parent = (SPRNODE *)SprRoot(m);
    SPRNODE **cr = SprRoot(m);
    SPRNODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;
    SPRPAIR pair;

    while (cur != 0) {
        parent = cur;
        if ((u8)SprLessW(&m->cmp, key, &cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || (u8)SprLessW(&m->cmp, &pred->pair.key, key) != 0) {
        pair.val = NULL;
        pair.key = *key;
        return &fn_1_1FEA4(m, parent, left, upd, &pair)->pair;
    }
    return &pred->pair;
}
#pragma dont_inline on

#pragma dont_inline off
u8 fn_1_1EEEC(SPRMAP *m, s32 *key)
{
    SPRNODE **cr = SprRoot(m);
    SPRNODE *cur = *cr;
    SPRNODE *best = (SPRNODE *)SprRoot(m);
    SPRNODE *res;
    SPRNODE *it;

    while (cur != 0) {
        if ((u8)SprLessW(&m->cmp, &cur->pair.key, key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    if (best == (SPRNODE *)&m->root || (u8)SprLessW(&m->cmp, key, &best->pair.key) != 0) {
        res = (SPRNODE *)&m->root;
    } else {
        res = best;
    }
    if (res == (SPRNODE *)&m->root) {
        return 0;
    }
    it = res;
    fn_1_2000C(m, &it);
    return 1;
}
#pragma dont_inline on

#pragma dont_inline off
SPRNODE *fn_1_1F030(SPRNODE **out, SPRMAP *m, s32 *key)
{
    SPRNODE **cr = SprRoot(m);
    SPRNODE *cur = *cr;
    SPRNODE *best = (SPRNODE *)SprRoot(m);
    SPRNODE **volatile it;

    while (cur != 0) {
        if (SprLessV(&m->cmp, &cur->pair.key, key) != 0) {
            cur = cur->right;
        } else {
            best = cur;
            cur = cur->left;
        }
    }
    if (best == (SPRNODE *)&m->root || SprLessV(&m->cmp, key, &best->pair.key) != 0) {
        SPRNODE *volatile e = (SPRNODE *)&m->root;

        *out = e;
        it = out;
    } else {
        *out = best;
        it = out;
    }
    return *(SPRNODE **)&out;
}
#pragma dont_inline on

#pragma dont_inline off
SPRINS *fn_1_1FBA8(SPRINS *out, SPRMAP *m, SPRPAIR *pair)
{
    SPRNODE *pred = NULL;
    SPRNODE *parent = (SPRNODE *)SprRoot(m);
    SPRNODE **cr = SprRoot(m);
    SPRNODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;

    while (cur != 0) {
        parent = cur;
        if (EvLessR(&m->cmp, &pair->key, &cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || EvLessR(&m->cmp, &pred->pair.key, &pair->key) != 0) {
        SPRNODE *nn = fn_1_1FEA4(m, parent, left, upd, pair);

        out->it = nn;
        out->ok = lbl_1_data_15A4;
        return out;
    }
    out->it = pred;
    out->ok = lbl_1_data_15A5;
    return out;
}
#pragma dont_inline on

SPRNODE *fn_1_1FEA4(SPRMAP *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair)
{
    SPRNODE *n;
    SPRNODE *n2;
    SPRNODE *n3;
    s32 maxn = -1;

    if ((u32)m->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], (char *)lbl_1_data_15DF);
        fn_800F6464();
    }
    n = OpNew(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_15C5);
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        SPRPAIR *volatile dst = &n3->pair;

        if (dst != 0) {
            SPRPAIR *d2 = dst;

            d2->key = pair->key;
            d2->val = pair->val;
        }
    }
    n3->right = NULL;
    n3->left = NULL;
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

        fn_1_125B8((FNNODE *)n3, (FNNODE *)*rp);
    }
    if (upd != 0) {
        SPRNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

void fn_1_2000C(SPRMAP *m, SPRNODE **it)
{
    SPRNODE *node = *it;
    SPRNODE **pb = &m->begin;
    SPRNODE *volatile bg = *pb;

    if (*it == bg) {
        SPRNODE **pbeg = &m->begin;

        if ((*it)->right != 0) {
            SPRNODE *x = (*it)->right;
            SPRNODE *y;

            while (x->left != 0) {
                x = x->left;
            }
            y = x;
            *it = y;
        } else {
            u32 *pq;
            SPRNODE *g;
            SPRNODE *vg;

            pq = &(*it)->parent;
            vg = (SPRNODE *)(*pq & ~1);
            g = vg;
            while (*it != g->left) {
                u32 *pp = &(*it)->parent;
                SPRNODE *a = (SPRNODE *)(*pp & ~1);
                SPRNODE *b = a;

                *it = b;
                pq = &(*it)->parent;
                vg = (SPRNODE *)(*pq & ~1);
                g = vg;
            }
            {
                u32 *pp = &(*it)->parent;
                SPRNODE *e = (SPRNODE *)(*pp & ~1);
                SPRNODE *f = e;

                *it = f;
            }
        }
        {
            SPRNODE **src = it;

            *pb = *src;
        }
    }
    {
        SPRNODE **rp = &m->root;

        fn_1_1AF4C((FNNODE *)node, (FNNODE *)*rp);
    }
    OpDelete(node);
    {
        s32 *sp = &m->size;

        (*sp)--;
    }
}

void *fn_1_20148(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_1C = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_20294(LNODE *v, s16 del)
{
    if (v != 0) {
        fn_1_2046C(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void fn_1_204D0(LNODE *n)
{
    n->prev->next = n->next;
    n->next->prev = n->prev;
    n->prev = n;
    n->next = n;
}

void fn_1_204F4(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}

void fn_1_20554(LNODE *thisP, LNODE *other)
{
    u8 empty = 0;

    if (thisP->prev == thisP && thisP->prev == thisP->next) {
        empty = 1;
    }
    if (empty == 0) {
        LNODE *o = other;
        LNODE *first = thisP->prev;
        LNODE *last = thisP->next;

        thisP->prev = thisP;
        thisP->next = thisP;
        first->next = o->next;
        last->prev = o;
        o->next->prev = first;
        o->next = last;
    }
}

void fn_1_205DC(LNODE *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->prev == thisP && thisP->prev == thisP->next) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->next->prev = NULL;
        n = fn_1_20694(cmp, (LSN *)thisP->prev);
        thisP->prev = (LNODE *)n;
        p = thisP;
        while (n != 0) {
            ((LNODE *)n)->next = p;
            p = (LNODE *)n;
            n = n->next;
        }
        thisP->next = p;
        p->prev = thisP;
    }
}

#pragma dont_inline on
LSN *fn_1_20D3C(LSN *a);
LSN *fn_1_20D90(LSNCMP cmp, LSN *a, LSN *b);
#pragma dont_inline off

/* Merge sort of the next chain (recursive split and merge). */
LSN *fn_1_20694(LSNCMP cmp, LSN *volatile head)
{
    LSN *a;
    LSN *second;

    if (head == 0) {
        return NULL;
    }
    if (head->next == 0) {
        return head;
    }
    a = head;
    second = fn_1_20D3C(a);
    a = fn_1_20694(cmp, a);
    second = fn_1_20694(cmp, second);
    return fn_1_20D90(cmp, a, second);
}

#pragma dont_inline on
LSN *fn_1_20D3C(LSN *a)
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

#pragma dont_inline on
LSN *fn_1_20D90(LSNCMP cmp, LSN *a, LSN *b)
{
    LSN *head;
    LSN **tail = &head;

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
    return head;
}

f32 fn_1_22F10(MODELREC *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - 1.0f;
    }
    return t;
}

f32 fn_1_22FFC(MODELREC *thisP)
{

    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}

u8 fn_1_23240(MODELREC *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}

#pragma dont_inline off
void fn_1_21978(MODELREC *thisP)
{
    if (lbl_1_bss_A8 != 0) {
        fn_1_21F3C(thisP, 0x4000);
    }
    if (lbl_1_bss_A9[0] != 0) {
        fn_1_21F3C(thisP, 0x40000040);
        fn_1_21F3C(thisP, 0x40000001);
    }
}

MODELREC *fn_1_219F4(MODELREC *thisP, void *data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->model = id;
    fn_1_21978(thisP);
    return thisP;
}

s32 fn_1_21C10(s32 n)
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

MODELREC *fn_1_21D90(MODELREC *thisP, MODELREC *volatile src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_21978(thisP);
    return thisP;
}

MODELREC *fn_1_21E40(MODELREC *thisP, MODELREC *src)
{
    s16 link;
    s16 id = (s16)src->model;
    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_21978(thisP);
    return thisP;
}

#pragma dont_inline on

u32 fn_1_21FAC(MODELREC *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->model);
}

void fn_1_21FE0(MODELREC *thisP, f32 *src)
{
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}

Vec *fn_1_220A4(MODELREC *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}

Vec *fn_1_22134(MODELREC *thisP, Vec *v)
{
    Hu3DModelRotGet((s16)thisP->model, v);
    return v;
}

f32 fn_1_221CC(MODELREC *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}

void fn_1_22208(MODELREC *thisP, Vec *v)
{

    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
}

void fn_1_22250(MODELREC *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->model, s, s, s);
}

u8 fn_1_22340(MODELREC *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}

void fn_1_2238C(MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)thisP->model, objName);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}

void fn_1_22438(MODELREC *thisP, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[thisP->model];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}

Mtx *fn_1_2249C(MODELREC *thisP)
{
    return &Hu3DData[thisP->model].mtx;
}

void fn_1_224BC(MODELREC *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->model].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);

}

void fn_1_22524(MODELREC *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}

HSF_OBJECT *fn_1_22568(MODELREC *thisP, const char *name)
{
    HSF_OBJECT *obj = (HSF_OBJECT *)Hu3DModelObjPtrGet((s16)thisP->model, (char *)name);

    return obj;
}

void fn_1_225B4(MODELREC *thisP, INTVEC *out)
{
    out->b = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            void **pd = (void **)&out->data;
            void **at = (void **)((u8 *)*pd + out->b * 4);

            fn_1_4CC0(out, (s32 *)at, 1, (s32 *)obj);
        }
    }
}

void fn_1_22660(MODELREC *thisP, INTVEC *out, char *name)
{
    INTVEC tmp;
    INTVEC *a = &tmp;
    INTVEC *b = a;

    b->a = 0;
    b->b = 0;
    b->data = NULL;
    fn_1_15930((CAMVEC *)b, 1, (s32 *)&name);
    fn_1_22818(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        OpDelete(d);
    }
}

INTVEC *fn_1_226F8(INTVEC *thisP, s16 del)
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

INTVEC *fn_1_2278C(INTVEC *thisP, s16 del)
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

void fn_1_22818(MODELREC *thisP, INTVEC *out, INTVEC *names)
{
    out->b = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            HSF_OBJECT *o2 = obj;
            void **pd = (void **)&out->data;
            void **at = (void **)((u8 *)*pd + out->b * 4);

            fn_1_4CC0(out, (s32 *)at, 1, (s32 *)o2);
        }
    }
    if ((u32)out->b != 0 && (u32)names->b != 0) {
        u32 i;
        u32 volatile cnt;

        /* the original passes every iterator through stack temps */
        for (i = 0; i < (cnt = names->b); i++) {
            char **volatile b1;
            char **volatile b2;
            char **volatile e1;
            char **volatile e2;
            void **pe = (void **)&out->data;
            char **volatile pn;
            void **pnd = (void **)&names->data;
            char **volatile er;
            char **it;
            void **pb = (void **)&out->data;

            b1 = *pb;
            b2 = b1;
            it = b2;

            while (it != (e1 = (char **)((u8 *)*pe + out->b * 4), e2 = e1)) {
                pn = (char **)((u8 *)*pnd + i * 4);
                if (strcmp(*pn, *it) == 0) {
                    er = (char **)fn_1_91E4((PTRVEC *)out, (void **)it);
                    it = er - 1;
                }
                it++;
            }
        }
    }
}

void fn_1_22994(MODELREC *thisP)
{

    Hu3DModelShadowSet(thisP->model);
}

void fn_1_229C4(MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}

void fn_1_22A28(MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}

void fn_1_22A8C(MODELREC *thisP)
{
    Hu3DModelShadowReset(thisP->model);
}

void fn_1_22ABC(MODELREC *thisP)
{

    Hu3DModelShadowMapSet(thisP->model);
}

void fn_1_22AEC(MODELREC *thisP, char *objName)
{
    Hu3DModelShadowMapObjSet(thisP->model, objName);
}

void fn_1_22B24(MODELREC *thisP)
{
    Hu3DModelShadowMapReset(thisP->model);
}

void fn_1_22B54(MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}

void fn_1_22BB8(MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}

void fn_1_22C18(MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}

void fn_1_22C78(MODELREC *thisP, char *objName)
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

void fn_1_22D0C(MODELREC *thisP, char *objName)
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

Vec *fn_1_22DA0(MODELREC *thisP, char *objName, Vec *out)
{

    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}

void fn_1_22DF0(MODELREC *thisP, f32 t)
{
    Hu3DMotionTimeSet(thisP->model, t);
}

void fn_1_22E28(MODELREC *thisP, f32 t)
{
    Hu3DMotionOverlayTimeSet(thisP->model, t);
}

void fn_1_22E60(MODELREC *thisP, f32 t)
{
    Hu3DMotionShapeTimeSet(thisP->model, t);
}

void fn_1_22E98(MODELREC *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}

f32 fn_1_22F94(MODELREC *thisP)
{
    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}

f32 fn_1_22FC8(MODELREC *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}

f32 fn_1_23030(MODELREC *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}

f32 fn_1_23064(MODELREC *thisP)
{
    return Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
}

void fn_1_231A0(MODELREC *thisP, f32 speed, u8 inFrames)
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

s32 fn_1_232A8(MODELREC *thisP)
{
    u32 attr;
    f32 t0;
    f32 t;
    f32 mx0;
    f32 mx;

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

u8 fn_1_233D0(MODELREC *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}

void fn_1_23414(MODELREC *thisP)
{
    Hu3DMotionCalc(thisP->model);
}

void fn_1_23444(MODELREC *thisP)
{
    Hu3DMotionOverlayReset(thisP->model);
}

void fn_1_23474(MODELREC *thisP, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(thisP->model, objName, attr);
}

void fn_1_234B4(MODELREC *thisP, char *objName, s16 hookModel)
{
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}

void fn_1_234F4(MODELREC *thisP)
{
    Hu3DModelHookReset(thisP->model);
}

void fn_1_23524(MODELREC *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}


MOTVEC *fn_1_2360C(MOTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            fn_1_244B4(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

MOTVEC *fn_1_2366C(MOTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_244B4(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Copy of a model record with an empty motion cache. */
MODEL2 *fn_1_236C4(MODEL2 *thisP, MODEL2 *volatile src)
{
    MOTVEC *mv;
    MOTVEC *mv2;

    fn_1_21E40(&thisP->m, &src->m);
    mv = &thisP->motions;
    mv2 = mv;
    mv2->cap = 0;
    mv2->count = 0;
    mv2->data = NULL;
    return thisP;
}

/* Creates the joint motion of one data number and caches it (key, motion id). */
void fn_1_237BC(MODEL2 *c, u32 key)
{
    void **pd;
    void *d;
    s16 mid;
    s16 mot;
    s16 m2;
    u32 k2;
    MOTENT *pos;
    MOTENT ent;

    d = HuDataSelHeapReadNum(key, 0x10000000, 2);
    mid = (s16)c->m.model;
    mot = Hu3DJointMotion(mid, d);
    m2 = mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (MOTENT *)*pd + c->motions.count;
    fn_1_23E7C(&c->motions, pos, 1, &ent);
}

/* Starts the motion of a key unless it already plays; attr bits in 0x40000007 are set, the others cleared. */
void fn_1_2391C(MODEL2 *c, u32 volatile key, u32 attr)
{
    s16 e0;
    s16 e2;
    s16 e3;
    s16 t;
    s16 cur;
    s16 mot;
    u32 on;
    u32 off;

    e0 = (s16)c->m.model;
    t = (Hu3DMotionEndCheck(e0)) ? -1 : (s16)Hu3DMotionIDGet(((s16)c->m.model));
    cur = t;
    mot = fn_1_23D00(c, key);
    if (mot != cur) {
        e2 = (s16)c->m.model;
        Hu3DMotionSet(e2, mot);
        e3 = (s16)c->m.model;
        Hu3DMotionSpeedSet(e3, 1.0f);
        on = attr & 0x40000007;
        off = (0x40000007 & ~attr) | 0x40000000;
        fn_1_21F74(&c->m, off);
        fn_1_21F3C(&c->m, on);
    }
}

void fn_1_23B24(MODEL2 *c, u32 volatile key)
{
    s16 e0;
    s16 e1;

    e0 = (s16)c->m.model;
    Hu3DMotionOverlaySet(e0, fn_1_23D00(c, key));
    e1 = (s16)c->m.model;
    Hu3DMotionOverlaySpeedSet(e1, 1.0f);
}

void fn_1_23B9C(MODEL2 *c, u32 volatile key, u32 attr)
{
    s16 e0;
    s16 e1;

    e0 = (s16)c->m.model;
    Hu3DMotionShapeSet(e0, fn_1_23D00(c, key));
    e1 = (s16)c->m.model;
    Hu3DMotionShapeSpeedSet(e1, 1.0f);
    fn_1_21F74(&c->m, 0x400001C0);
    fn_1_21F3C(&c->m, attr & 0x400001C0);
    if (((attr & ~0x40000000) & 0x40000100) != 0) {
        fn_1_22E60(&c->m, fn_1_23064(&c->m));
    }
}

void fn_1_23C6C(MODEL2 *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_23D00(c, key), attr);
}

s32 fn_1_23CA8(MODELREC *volatile thisP)
{
    s16 id = (s16)thisP->model;

    return Hu3DMotionShiftIDGet(id) < 0;
}

#pragma dont_inline on
/* init_genrand. */
void fn_1_2459C(MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}

#pragma dont_inline on
void fn_1_24610(MT *r, u32 *key, u32 len)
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
u32 fn_1_247D4(MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_930[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_930[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_930[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}

f32 fn_1_24CBC(MT *r)
{
    return fn_1_247D4(r) * 2.3283064e-10f;
}

f32 fn_1_24E80(MT *r)
{
    return (0.5f + fn_1_247D4(r)) * 2.3283064e-10f;
}

#pragma dont_inline on

/* Player pad readers: the char object's GwPlayerConf slot is its first word. */
typedef struct ChrObjSlot_s {
    /* 0x0 */ s32 slot;
} CHROBJSLOT;

#define CHROBJ ((CHROBJSLOT *)p)

s16 fn_1_256E8(void *p)
{
    return GwPlayerConf[CHROBJ->slot].grp;
}

s16 fn_1_25730(void *p)
{
    return GwPlayerConf[CHROBJ->slot].dif;
}

void fn_1_2574C(s32 *self, s32 type, s32 time)
{
    s32 player;

    if (lbl_1_data_16B0 != 0) {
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
                break;
            }
        }
    }
}

void fn_1_26450(S16VEC *v, u32 n, u16 *valp)
{
    u16 *p;
    u16 *p2;
    u16 **pd;
    S16VEC *vv;
    S16VEC *volatile v3;
    S16VEC *v2;
    u32 k;
    u16 *it;
    u16 **pd2;
    u32 a;
    u32 b;
    u32 c;

    if (n != 0) {
        vv = v;
        a = 0x7FFFFFFF;
        b = a;
        c = b;
        if (n > c) {
            fprintf(&__files[2], lbl_1_data_16B4);
            fn_800F6464();
        }
        pd = (u16 **)&v->data;
        v3 = vv;
        p = OpNew(n * 2);
        if (p == 0) {
            fprintf(&__files[2], (char *)lbl_1_data_16C9);
            fn_800F6464();
        }
        p2 = p;
        *pd = p2;
        v2 = v;
        v->size = n;
        v2->cap = n;
        k = n;
        pd2 = (u16 **)&v->data;
        it = *pd2;
        while (k != 0) {
            *it = (u16)(s32)*valp;
            it++;
            k--;
        }
    }
}

s32 fn_1_2581C(void)
{
    S16VEC v;
    S16VEC *pv;
    S16VEC *pv2;
    s32 i;
    s32 j;
    s32 n;
    s32 cnt;
    s32 ok;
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
    pv2->cap = 0;
    pv2->size = 0;
    pv2->data = 0;
    fn_1_26450(pv2, 4, (u16 *)&lbl_1_data_16B2);
    v.size = 0;
    for (i = 0; i < 4; i++) {
        if (GwPlayerConf[i].iscom == 0) {
            at = (u16 *)v.data + v.size;
            fn_1_1D18(&v, (s16 *)at, 1, (s16 *)&GwPlayerConf[i].padNo);
        }
    }
    t = v.size;
    n = t;
    if (n <= 0) {
        ok = 1;
        if (v.data != 0) {
            old = (u16 *)v.data;
            OpDelete(old);
        }
        return ok;
    }
    cnt = 0;
    for (j = 0; j < n; j++) {
        s16 *pp = (s16 *)(v.data + j);
        s16 *pp2 = pp;

        pad = *pp2;
        if ((s16)HuPadStatGet(pad) == 0) {
            if ((HuPadRumbleGet() & lbl_1_rodata_968[(s16)pad]) != 0) {
                cnt++;
            }
        }
    }
    ok = (n - cnt) == 0;
    if (v.data != 0) {
        old2 = (u16 *)v.data;
        OpDelete(old2);
    }
    return ok;
}

#pragma dont_inline off
static s32 ChrIsCom(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}

static s32 ChrPad(void *p)
{
    s32 pad;

    if ((u8)ChrIsCom(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}

u16 fn_1_259D4(void *p)
{
    s32 pad = ChrPad(p);
    u16 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadBtn[pad];
    }

    return v;
}

u16 fn_1_25A84(void *p)
{
    s32 pad = ChrPad(p);
    u16 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadBtnDown[pad];
    }

    return v;
}

u16 fn_1_25B34(void *p)
{
    s32 pad = ChrPad(p);
    u16 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadBtnRep[pad];
    }

    return v;
}

f32 fn_1_25BE4(void *p)
{
    s32 pad = ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadStkXf[pad];
    }

    return v;
}

f32 fn_1_25CAC(void *p)
{
    s32 pad = ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadStkYf[pad];
    }

    return v;
}

f32 fn_1_25D74(void *p)
{
    s32 pad = ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadSubStkXf[pad];
    }

    return v;
}

f32 fn_1_25E3C(void *p)
{
    s32 pad = ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadSubStkYf[pad];
    }

    return v;
}

f32 fn_1_25F04(void *p)
{
    s32 pad = ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadTrigLf[pad];
    }

    return v;
}

f32 fn_1_25FCC(void *p)
{
    s32 pad = ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadTrigRf[pad];
    }

    return v;
}


u8 fn_1_26094(void *p)
{
    s32 pad = ChrPad(p);
    u8 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadDStk[pad];
    }

    return v;
}

u8 fn_1_26140(void *p)
{
    s32 pad = ChrPad(p);
    u8 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadDStkRep[pad];
    }

    return v;
}

u8 fn_1_261EC(void *p)
{
    s32 pad = ChrPad(p);
    u8 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadDStkDown[pad];
    }

    return v;
}

u16 fn_1_26298(void *p)
{
    s32 pad = ChrPad(p);
    u16 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = (u16)(s32)HuPadStkDirGet(pad);
    }

    return v;
}

u16 fn_1_26344(void *p)
{
    u16 v;
    s32 pad;
    pad = ChrPad(p);

    if (pad < 0) {
        v = 0;
    } else {
        v = (u16)(s32)HuPadSubStkDirGet(pad);
    }

    return v;
}

f32 fn_1_263F0(CHAROBJ *o)
{
    s32 ch = GwPlayerConf[o->slot].charNo;

    return CharModelHeightGet(ch);
}

/* ===== Job r1p12 ===== */

#pragma dont_inline off
/* std::map ctor (object registry maps; two instantiations with the same body). */
void fn_1_1F6FC(SPRMAP *m, u8 *cmp, u8 *cmp2)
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

void fn_1_1FCFC(SPRMAP *m, u8 *cmp, u8 *cmp2)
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
#pragma dont_inline on

/* Registry ctor: becomes the singleton, builds the three maps. */
REGISTRY *fn_1_1DF08(REGISTRY *thisP)
{
    REGISTRY *self;
    SPRMAP *m1;
    SPRMAP *m2;
    u8 types[2];
    u8 pre[2];
    u8 post[2];

    lbl_1_bss_1C = thisP;
    self = thisP;
    fn_1_1F6FC(&self->types, &types[0], &types[1]);
    m1 = &thisP->pre;
    fn_1_1FCFC(m1, &pre[0], &pre[1]);
    m2 = &thisP->post;
    fn_1_1FCFC(m2, &post[0], &post[1]);
    return thisP;
}

/* Hub holder ctor: registers itself in bss_20 and news the event hub (bss_90). */
void *fn_1_18160(void *self)
{
    EVHUB *hub;

    lbl_1_bss_20 = self;
    hub = OpNew(sizeof(EVHUB));
    if (hub != 0) {
        EVHUB *h = hub;
        MOTVEC vec;
        u8 t2;
        u8 t1;
        u8 t0;
        EVHUB *h3;
        EVHUB *h2;
        MOTVEC *v;
        MOTVEC *v2;

        h2 = h;
        fn_1_19BF0(&h2->map, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->cap = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_1CB08(&h->queue, &t2, &vec);
        fn_1_1C084((PQ *)&vec, 0);
        lbl_1_bss_90 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_758;
        h3 = h;
        hub = h3;
    }
    return self;
}

/* Model owner list ctor (bss_30 = this): empty vector, marks every listed model and registers keys 0 and 2. */
MODELMGR *fn_1_44F4(MODELMGR *thisP)
{
    s32 i;
    s32 n2;
    PTRVEC *v;
    PTRVEC *v2;
    s32 n;

    lbl_1_bss_30 = thisP;
    fn_1_1888C(thisP);
    thisP->vtbl = lbl_1_data_240;
    v = &thisP->vec;
    v2 = v;
    v2->cap = 0;
    v2->size = 0;
    v2->data = 0;
    n = thisP->vec.size;
    n2 = n;
    for (i = 0; i < n2; i++) {
        void ***pd = &thisP->vec.data;
        void **pe = *pd + i;
        void **pe2 = pe;

        fn_1_21F3C(*pe2, 1);
    }
    fn_1_18994(thisP, 0);
    fn_1_18994(thisP, 2);
    return thisP;
}

#pragma dont_inline off
/* Sets the sound view entries of every camera bit in mask. */
void fn_1_EF14(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    SNDVIEW *v;
    s32 i;

    v = lbl_1_data_6E8;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}
#pragma dont_inline on

/* Game object ctor: shell, thread (0x10000 byte stack), MgTimer wrapper and the 0x44 byte holder
 * (hub holder, registry at +4, model list at +0x34). Seeds the RNG from the tick. */
#pragma dont_inline on
GAMEOBJ *fn_1_5170(GAMEOBJ *thisP)
{
    u8 *holder2;
    void *timer;
    u8 *holder;
    void *timer2;
    u8 *holder4;
    u8 *holder3;
    MGTIMER **tm;

    GameShell_ctor(&thisP->base);
    fn_1_271EC(&thisP->threadVtbl, 0x10000);
    thisP->base.vtbl = (GAMESHELLVTBL *)lbl_1_data_288;
    thisP->threadVtbl = lbl_1_data_288 + 0x18;
    timer = OpNew(4);
    if (timer != 0) {
        timer = fn_1_27894(timer, 0);
    }
    timer2 = timer;
    thisP->timer = timer2;
    holder = OpNew(0x44);
    if (holder != 0) {
        holder2 = holder;
        fn_1_18160(holder2);
        fn_1_1DF08((REGISTRY *)(holder2 + 4));
        fn_1_44F4((MODELMGR *)(holder2 + 0x34));
        holder3 = holder2;
        holder = holder3;
    }
    holder4 = holder;
    thisP->holder = holder4;
    tm = thisP->timer;
    fn_1_279F8(tm, lbl_1_rodata_1A8, lbl_1_rodata_1AC);
    RandSeed(OSGetTick());
    fn_1_EF14(1, 0x30, 0x50, lbl_1_rodata_1B0);
    return thisP;
}

#pragma dont_inline off
/* Placement-new copy construct of a MotEnt (null checked). */
static MOTENT *MotConstructB(MOTENT *p, MOTENT *v)
{
    if (p != 0) {
        p->key = v->key;
        p->mot = v->mot;
    }
    return p;
}

static MOTENT *MotConstructA(MOTENT *p, MOTENT *v)
{
    MOTENT *r = MotConstructB(p, v);
    return r;
}

static u32 MotLimit3(void)
{
    return 0x1FFFFFFF;
}

static u32 MotLimit2(void)
{
    u32 r = MotLimit3();
    return r;
}

static u32 MotVecMaxSize(MOTVEC *v)
{
    return MotLimit2();
}

static void MotAssign(MOTENT *dst, MOTENT *src)
{
    dst->key = src->key;
    dst->mot = src->mot;
}

/* std::vector<MotEnt>::insert(pos, n, value), second instantiation (used by the model2 motion cache). */
void fn_1_23E7C(MOTVEC *v, MOTENT *pos, s32 nn, MOTENT *val)
{
    u32 n = nn;
    MOTENT *end;
    MOTENT *old;
    MOTENT *nbuf;
    MOTENT *p;
    MOTENT *q;
    MOTVEC tmp;
    s32 after;
    u32 cap;
    u32 newCount;
    u32 k;
    u32 maxn;

    if (n == 0) {
        return;
    }
    maxn = MotVecMaxSize(v);
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], (char *)lbl_1_data_1678);
        fn_800F6464();
    }
    if (v->count + n <= (u32)v->cap) {
        end = (MOTENT *)v->data + v->count;
        after = end - pos;
        if (n > (u32)after) {
            p = end;
            k = n;
            while (k > (u32)after) {
                MotConstructA(p, val);
                p++;
                k--;
                v->count++;
            }
            for (q = pos; q < end; q++) {
                MotConstructA(p, q);
                p++;
                v->count++;
            }
            for (p = pos, k = after; k != 0; k--) {
                MotAssign(p, val);
                p++;
            }
        } else {
            p = end;
            for (q = end - n; q < end; q++) {
                MotConstructA(p, q);
                p++;
                v->count++;
            }
            if (end - (after - n) <= val && val < end) {
                val += n;
            }
            p = end;
            q = pos + (after - n);
            while (q > pos) {
                --q;
                --p;
                MotAssign(p, q);
            }
            for (p = pos, k = n; k != 0; k--) {
                MotAssign(p, val);
                p++;
            }
        }
    } else {
        old = v->data;
        newCount = v->count + n;
        tmp.cap = 0;
        tmp.count = 0;
        tmp.data = NULL;
        cap = (v->cap != 0) ? (u32)v->cap : 1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        nbuf = OpNew(cap * 8);
        if (nbuf == 0) {
            fprintf(&__files[2], (char *)lbl_1_data_1695);
            fn_800F6464();
        }
        tmp.data = nbuf;
        tmp.cap = cap;
        p = nbuf;
        for (q = old; q < pos; q++) {
            MotConstructA(p, q);
            p++;
            tmp.count++;
        }
        for (k = n; k != 0; k--) {
            MotConstructA(p, val);
            p++;
            tmp.count++;
        }
        for (q = pos; q < old + v->count; q++) {
            MotConstructA(p, q);
            p++;
            tmp.count++;
        }
        {
            s32 t0 = tmp.cap;
            void *t1 = tmp.data;
            s32 t2 = tmp.count;

            tmp.cap = v->cap;
            tmp.data = v->data;
            tmp.count = v->count;
            v->cap = t0;
            v->data = t1;
            v->count = t2;
        }
        fn_1_24540(&tmp);
        if (tmp.data != 0) {
            OpDelete(tmp.data);
        }
    }
}
